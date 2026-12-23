/*
 * neuklear_system_card_vertices.h - the interface as triangles for the graphics
 * card. neuklear_system_card.h includes this file itself, it is not meant to be
 * included by programs.
 *
 * A floating window of a dock is drawn on the card and read back into memory:
 * this way it is shown like in a window without a graphics card.
 */

struct nkp_vertex {
    float at[2];
    float uv[2];
    nk_byte color[4]; /* red, green, blue, opacity; not multiplied */
};

static void
nkp_start_card(struct nkp_card *card)
{
    nk_buffer_init_default(&card->commands);
    nk_buffer_init_default(&card->corners);
    nk_buffer_init_default(&card->order);
    card->has_memory = 1;
}

/* Each way calls this first when it closes. */
static void
nkp_stop_card(struct nkp_card *card)
{
    nkp_delete_textures(card);
    if (!card->has_memory) return;
    nk_buffer_free(&card->commands);
    nk_buffer_free(&card->corners);
    nk_buffer_free(&card->order);
    card->has_memory = 0;
}

/* What the shader needs to turn a place of the interface into one of the card:
 * multiply by the first two, then add the other two. */
static void
nkp_get_place(const struct nkp_view *view, int is_first_row_low, float *place)
{
    const float up = is_first_row_low ? 1.0f : -1.0f;
    place[0] = 2.0f / (float)view->width;
    place[1] = up * 2.0f / (float)view->height;
    place[2] = -1.0f - (float)view->left * place[0];
    place[3] = -up - (float)view->top * place[1];
}

static void
nkp_convert(struct nkp_card *card, struct nk_software_context *gui)
{
    static const struct nk_draw_vertex_layout_element layout[] = {
        {NK_VERTEX_POSITION, NK_FORMAT_FLOAT,
            NK_OFFSETOF(struct nkp_vertex, at)},
        {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT,
            NK_OFFSETOF(struct nkp_vertex, uv)},
        {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8,
            NK_OFFSETOF(struct nkp_vertex, color)},
        {NK_VERTEX_LAYOUT_END}
    };
    struct nk_convert_config config;
    memset(&config, 0, sizeof(config));
    config.global_alpha = 1;
    config.line_AA = config.shape_AA = NK_ANTI_ALIASING_ON;
    config.circle_segment_count = 48;
    config.arc_segment_count = 48;
    config.curve_segment_count = 32;
    config.tex_null.uv = gui->atlas.white; /* its texture 0 are the letters */
    config.vertex_layout = layout;
    config.vertex_size = sizeof(struct nkp_vertex);
    config.vertex_alignment = NK_ALIGNOF(struct nkp_vertex);
    nk_buffer_clear(&card->commands);
    nk_buffer_clear(&card->corners);
    nk_buffer_clear(&card->order);
    nk_convert(&gui->ctx, &card->commands, &card->corners, &card->order,
        &config);
}

/* Puts one triangle that is larger than the view, in the colour of the
 * background, behind the others. Returns 0 without memory. */
static int
nkp_add_background(struct nkp_card *card, const struct nkp_view *view,
    struct nk_vec2 white, struct nk_color color)
{
    const nk_size count = card->corners.allocated / sizeof(struct nkp_vertex);
    struct nkp_vertex v[3];
    nk_draw_index order[3];
    int i;
    for (i = 0; i < 3; ++i) {
        order[i] = (nk_draw_index)(count + (nk_size)i);
        if (order[i] != count + (nk_size)i) return 0; /* too many for 16 bits */
        v[i].at[0] = (float)(view->left + (i == 1 ? view->width * 2 : 0));
        v[i].at[1] = (float)(view->top + (i == 2 ? view->height * 2 : 0));
        v[i].uv[0] = white.x;
        v[i].uv[1] = white.y;
        v[i].color[0] = color.r;
        v[i].color[1] = color.g;
        v[i].color[2] = color.b;
        v[i].color[3] = color.a;
    }
    nk_buffer_push(&card->corners, NK_BUFFER_FRONT, v, sizeof(v),
        NK_ALIGNOF(struct nkp_vertex));
    nk_buffer_push(&card->order, NK_BUFFER_FRONT, order, sizeof(order),
        NK_ALIGNOF(nk_draw_index));
    return card->corners.allocated == (count + 3) * sizeof(struct nkp_vertex);
}

static void
nkp_draw_parts(struct nkp_card *card, struct nk_software_context *gui,
    const struct nkp_view *view, int background)
{
    const struct rfb_box all = rfb_box(0, 0, view->width, view->height);
    const struct nk_draw_command *command;
    struct nkp_part part;
    memset(&part, 0, sizeof(part));
    if (card->letters.ptr && background >= 0) {
        part.texture = card->letters;
        part.box = all;
        part.first = (unsigned)background;
        part.count = 3;
        card->call->draw(card, &part);
    }
    part.first = 0;
    part.count = 0;
    nk_draw_foreach(command, &gui->ctx, &card->commands) {
        const struct nk_rect r = command->clip_rect;
        part.first += part.count;
        part.count = command->elem_count;
        if (!part.count) continue;
        part.box = rfb_common(all, rfb_box(
            rfb_int(r.x) - view->left, rfb_int(r.y) - view->top,
            rfb_int(r.x + r.w) - view->left, rfb_int(r.y + r.h) - view->top));
        if (rfb_is_empty(part.box)) continue;
        part.texture = nkp_find_texture(card, gui, command->texture,
            &part.straight);
        if (part.texture.ptr) card->call->draw(card, &part);
    }
}

/* Draws the selected surface. Returns 0 if the card could not. */
static int
nkp_draw_view(struct nkp_card *card, struct nk_software_context *gui,
    const struct nkp_view *view, struct nk_color background, void *pixels,
    unsigned pitch)
{
    struct nkp_mesh mesh;
    int at = -1; /* of the background in the order */
    nkp_convert(card, gui);
    if (background.a) {
        at = (int)(card->order.allocated / sizeof(nk_draw_index));
        if (!nkp_add_background(card, view, gui->atlas.white, background))
            at = -1;
    }
    mesh.corners = nk_buffer_memory_const(&card->corners);
    mesh.corners_size = card->corners.allocated;
    mesh.order = nk_buffer_memory_const(&card->order);
    mesh.order_size = card->order.allocated;
    if (!mesh.corners_size || !mesh.order_size ||
        !card->call->start_view(card, view, &mesh, pixels != 0)) return 0;
    nkp_delete_forgotten(card);
    nkp_update_letters(card, &gui->atlas);
    nkp_draw_parts(card, gui, view, at);
    card->call->end_view(card, pixels, pitch, gui->target.pl.rshift == 16);
    return 1;
}

static void
nkp_card_draw(struct nkp_renderer *r, struct nk_software_context *gui,
    struct nk_color background)
{
    struct nkp_view view;
    view.left = view.top = 0;
    view.width = gui->target.width;
    view.height = gui->target.height;
    if (view.width > 0 && view.height > 0)
        nkp_draw_view((struct nkp_card*)r, gui, &view, background, 0, 0);
    nk_clear(&gui->ctx);
}

static void
nkp_card_draw_surface(struct nkp_renderer *r, struct nk_software_context *gui,
    int surface, void *pixels, int width, int height, unsigned pitch, int left,
    int top, struct nk_color background)
{
    struct nkp_view view;
    view.left = left;
    view.top = top;
    view.width = width;
    view.height = height;
    background.a = 255; /* there is no picture of the program behind it */
    nk_select_surface(&gui->ctx, surface);
    if (!nkp_draw_view((struct nkp_card*)r, gui, &view, background, pixels,
        pitch))
        nk_software_draw_surface(gui, surface, pixels, (unsigned)width,
            (unsigned)height, pitch, left, top, background);
}
