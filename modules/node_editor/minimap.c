/* The small map in a corner: all nodes and what is seen of them. */

/* The part of the drawing that has nodes; "also" is part of it too. */
static struct nk_rect
nkne_everything(const struct nk_node_editor *editor, const struct nk_rect *also)
{
    const struct nk_node *node;
    float left = 0, top = 0, right = 0, bottom = 0;
    nk_bool any = nk_false;
    if (also) {
        left = also->x;
        top = also->y;
        right = left + also->w;
        bottom = top + also->h;
        any = nk_true;
    }
    for (node = editor->begin; node; node = node->next) {
        const struct nk_rect b = node->bounds;
        left = any ? NK_MIN(left, b.x) : b.x;
        top = any ? NK_MIN(top, b.y) : b.y;
        right = any ? NK_MAX(right, b.x + b.w) : b.x + b.w;
        bottom = any ? NK_MAX(bottom, b.y + b.h) : b.y + b.h;
        any = nk_true;
    }
    return nk_rect(left, top, right - left, bottom - top);
}

/* Where it is on the screen; without width there is none. */
static struct nk_rect
nkne_minimap_place(const struct nk_node_editor *editor, struct nk_rect space)
{
    const struct nk_rect m = editor->style.minimap; /* w and h: right and bottom */
    if (!editor->style.show_minimap || !editor->begin || m.w <= m.x || m.h <= m.y)
        return nk_rect(0, 0, 0, 0);
    return nk_rect(space.x + m.x * space.w, space.y + m.y * space.h,
        (m.w - m.x) * space.w, (m.h - m.y) * space.h);
}

/* What the window shows of the drawing. */
static struct nk_rect
nkne_view(const struct nk_node_editor *editor, struct nk_rect space)
{
    return nk_rect(editor->scrolling.x, editor->scrolling.y, space.w / editor->zoom,
        space.h / editor->zoom);
}

/* From the drawing to the map: place = at * scale + offset. */
static float
nkne_minimap_scale(const struct nk_node_editor *editor, struct nk_rect space,
    struct nk_rect map, struct nk_vec2 *offset)
{
    const struct nk_rect view = nkne_view(editor, space);
    const struct nk_rect all = nkne_everything(editor, &view);
    const float scale = NK_MIN((map.w - 8) / NK_MAX(all.w, 1), (map.h - 8) / NK_MAX(all.h, 1));
    offset->x = map.x + map.w / 2 - (all.x + all.w / 2) * scale;
    offset->y = map.y + map.h / 2 - (all.y + all.h / 2) * scale;
    return scale;
}

/* The place under the mouse comes into the middle. */
static void
nkne_minimap_go(struct nk_node_editor *editor, struct nk_rect space, struct nk_rect map,
    struct nk_vec2 mouse)
{
    struct nk_vec2 offset;
    const float scale = nkne_minimap_scale(editor, space, map, &offset);
    if (scale <= 0) return;
    editor->scrolling.x = (mouse.x - offset.x) / scale - space.w / editor->zoom / 2;
    editor->scrolling.y = (mouse.y - offset.y) / scale - space.h / editor->zoom / 2;
}

static void
nkne_minimap(struct nk_context *ctx, const struct nk_node_editor *editor, struct nk_rect space,
    struct nk_rect map)
{
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    const struct nk_rect view = nkne_view(editor, space);
    struct nk_color back = editor->style.background;
    const struct nk_node *node;
    struct nk_vec2 offset;
    const float scale = nkne_minimap_scale(editor, space, map, &offset);
    if (scale <= 0) return;
    back.a = 220;
    nk_fill_rect(canvas, map, 2, back);
    nk_stroke_rect(canvas, map, 2, 1, editor->style.slot);
    for (node = editor->begin; node; node = node->next) {
        const struct nk_rect b = node->bounds;
        const struct nk_rect r = nk_rect(b.x * scale + offset.x, b.y * scale + offset.y,
            NK_MAX(b.w * scale, 2), NK_MAX(b.h * scale, 2));
        nk_fill_rect(canvas, r, 1, node->chosen ? editor->style.selected_node_border :
            editor->style.slot);
    }
    nk_stroke_rect(canvas, nk_rect(view.x * scale + offset.x, view.y * scale + offset.y,
        view.w * scale, view.h * scale), 0, 1, ctx->style.text.color);
}
