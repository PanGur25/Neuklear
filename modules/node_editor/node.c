/* One node with its widgets and its connectors. */

/* What is drawn after this call looks larger or smaller: style, font and row height
 * follow the zoom. The program has to put its style back. */
static void
nkne_begin_zoom(struct nk_context *ctx, struct nk_node_editor *editor)
{
    ctx->style.window.rounding = editor->style.rounding;
    if (editor->zoom == 1) return;
    editor->font = *ctx->style.font;
    editor->font.height *= editor->zoom;
    nk_style_scale(&ctx->style, editor->zoom);
    ctx->style.font = &editor->font;
}

/* Draws a connector, with its name if it has one. Returns nk_true if the mouse is there. */
static nk_bool
nkne_slot(struct nk_context *ctx, const struct nk_node_editor *editor,
    const struct nk_node *node, struct nk_vec2 at, int slot, nk_bool output, nk_bool usable)
{
    const struct nk_node_editor_style *style = &editor->style;
    const char *const *names = output ? node->output_names : node->input_names;
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    float r = style->slot_radius * editor->zoom;
    const float reach = NK_MAX(r * NK_MAX(style->slot_hover_factor, 1), 8.0f);
    const nk_bool hovered = usable && nk_input_is_mouse_hovering_rect(&ctx->input,
        nk_rect(at.x - reach, at.y - reach, 2 * reach, 2 * reach));
    if (hovered) r *= style->slot_hover_factor;
    nk_fill_circle(canvas, nk_rect(at.x - r, at.y - r, 2 * r, 2 * r),
        nkne_slot_color(editor, node, slot, output));
    if (names && names[slot] && (hovered || !style->names_on_hover)) {
        const struct nk_user_font *font = ctx->style.font;
        const int length = (int)strlen(names[slot]);
        const float w = font->width(font->userdata, font->height, names[slot], length);
        const struct nk_rect text = nk_rect(output ? at.x + r + 4 : at.x - r - 4 - w,
            at.y - font->height / 2, w, font->height);
        nk_fill_rect(canvas, nk_rect(text.x - 2, text.y - 1, text.w + 4, text.h + 2), 2,
            style->background);
        nk_draw_text(canvas, text, names[slot], length, font, nk_rgba(0, 0, 0, 0),
            ctx->style.text.color);
    }
    return hovered;
}

static void
nkne_slots(struct nk_context *ctx, struct nk_node_editor *editor, struct nk_node *it,
    struct nk_rect screen, nk_bool usable)
{
    const struct nk_input *in = &ctx->input;
    int n;
    for (n = 0; n < it->output_count; ++n) {
        const struct nk_vec2 at = nkne_connector(screen, n, it->output_count, nk_true);
        if (nkne_slot(ctx, editor, it, at, n, nk_true, usable) && !editor->linking &&
            nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
            editor->linking = nk_true;
            editor->linking_id = it->id;
            editor->linking_slot = n;
        }
    }
    for (n = 0; n < it->input_count; ++n) {
        struct nk_node_link *link = nkne_find_link(editor, it->id, n);
        const struct nk_vec2 at = nkne_connector(screen, n, it->input_count, nk_false);
        if (!nkne_slot(ctx, editor, it, at, n, nk_false, usable)) continue;
        if (!editor->linking && link && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
            /* take the link off: its end hangs on the mouse now */
            editor->linking = nk_true;
            editor->linking_id = link->from_id;
            editor->linking_slot = link->from_slot;
            nk_node_editor_unlink(editor, it->id, n);
        } else if (editor->linking && nk_input_is_mouse_released(in, NK_BUTTON_LEFT) &&
            editor->linking_id != it->id) {
            editor->linking = nk_false;
            nk_node_editor_link(editor, editor->linking_id, editor->linking_slot,
                it->id, n);
        }
    }
}

/* "sees_mouse" is false if another node lies above at that place. */
static void
nkne_node(struct nk_context *ctx, struct nk_node_editor *editor, struct nk_node *it,
    const struct nk_node_program *program, nk_bool usable, nk_bool sees_mouse)
{
    const float zoom = editor->zoom;
    const struct nk_rect place = nk_rect((it->bounds.x - editor->scrolling.x) * zoom,
        (it->bounds.y - editor->scrolling.y) * zoom, it->bounds.w * zoom, it->bounds.h * zoom);
    const struct nk_rect screen = nk_layout_space_rect_to_screen(ctx, place);
    const struct nk_vec2 mouse = ctx->input.mouse.pos;

    nkne_node_border(nk_window_get_canvas(ctx), editor, screen, it->chosen);
    nk_layout_space_push(ctx, place);
    if (!sees_mouse) ctx->input.mouse.pos = nk_vec2(-1e6f, -1e6f);
    if (nk_group_begin_titled(ctx, it->name, it->title,
        NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BORDER|NK_WINDOW_TITLE)) {
        if (program && program->content)
            program->content(ctx, it, zoom, program->userdata);
        nk_group_end(ctx);
    }
    ctx->input.mouse.pos = mouse;
    nkne_slots(ctx, editor, it, screen, usable);
}
