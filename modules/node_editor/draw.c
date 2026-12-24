/* The parts that are only drawn, and where they are. */

/* A node as it lies on the screen now. */
static struct nk_rect
nkne_on_screen(struct nk_context *ctx, const struct nk_node_editor *editor,
    const struct nk_node *node)
{
    const float zoom = editor->zoom;
    return nk_layout_space_rect_to_screen(ctx, nk_rect(
        (node->bounds.x - editor->scrolling.x) * zoom,
        (node->bounds.y - editor->scrolling.y) * zoom,
        node->bounds.w * zoom, node->bounds.h * zoom));
}

/* Middle of a connector on the screen. "node" is the node on the screen. */
static struct nk_vec2
nkne_connector(struct nk_rect node, int slot, int count, nk_bool output)
{
    return nk_vec2(output ? node.x + node.w : node.x,
        node.y + node.h * (float)(slot + 1) / (float)(count + 1));
}

static struct nk_color
nkne_slot_color(const struct nk_node_editor *editor, const struct nk_node *node, int slot,
    nk_bool output)
{
    const struct nk_color *colors = output ? node->output_colors : node->input_colors;
    return colors ? colors[slot] : editor->style.slot;
}

static void
nkne_draw_link(struct nk_command_buffer *canvas, const struct nk_node_editor *editor,
    struct nk_vec2 from, struct nk_vec2 to, struct nk_color color)
{
    const float thickness = NK_MAX(editor->style.line_thickness * editor->zoom, 1);
    const float bend = NK_MAX(50 * editor->zoom, NK_ABS(to.x - from.x) * 0.4f);
    if (editor->style.straight_links)
        nk_stroke_line(canvas, from.x, from.y, to.x, to.y, thickness, color);
    else nk_stroke_curve(canvas, from.x, from.y, from.x + bend, from.y, to.x - bend, to.y,
        to.x, to.y, thickness, color);
}

static void
nkne_links(struct nk_context *ctx, struct nk_node_editor *editor)
{
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    int n;
    for (n = 0; n < editor->link_count; ++n) {
        const struct nk_node_link *link = &editor->links[n];
        const struct nk_node *from = nk_node_editor_find(editor, link->from_id);
        const struct nk_node *to = nk_node_editor_find(editor, link->to_id);
        nkne_draw_link(canvas, editor,
            nkne_connector(nkne_on_screen(ctx, editor, from),
                link->from_slot, from->output_count, nk_true),
            nkne_connector(nkne_on_screen(ctx, editor, to),
                link->to_slot, to->input_count, nk_false),
            nkne_slot_color(editor, from, link->from_slot, nk_true));
    }
}

/* The one that hangs on the mouse. */
static void
nkne_new_link(struct nk_context *ctx, struct nk_node_editor *editor)
{
    const struct nk_node *from = nk_node_editor_find(editor, editor->linking_id);
    nkne_draw_link(nk_window_get_canvas(ctx), editor,
        nkne_connector(nkne_on_screen(ctx, editor, from),
            editor->linking_slot, from->output_count, nk_true),
        ctx->input.mouse.pos, nkne_slot_color(editor, from, editor->linking_slot, nk_true));
}

static void
nkne_grid(struct nk_command_buffer *canvas, struct nk_rect space,
    const struct nk_node_editor *editor)
{
    const struct nk_color color = editor->style.grid;
    float x, y, size = NK_MAX(editor->style.grid_size, 1) * editor->zoom;
    float left, top;
    while (size < 16) size *= 4; /* not a grey area */
    left = (float)fmod(editor->scrolling.x * editor->zoom, size);
    top = (float)fmod(editor->scrolling.y * editor->zoom, size);
    for (x = left > 0 ? size - left : -left; x < space.w; x += size)
        nk_stroke_line(canvas, space.x + x, space.y, space.x + x, space.y + space.h, 1.0f, color);
    for (y = top > 0 ? size - top : -top; y < space.h; y += size)
        nk_stroke_line(canvas, space.x, space.y + y, space.x + space.w, space.y + y, 1.0f, color);
}

/* Outside of the node, so that nothing in it is covered. */
static void
nkne_node_border(struct nk_command_buffer *canvas, const struct nk_node_editor *editor,
    struct nk_rect node, nk_bool chosen)
{
    const struct nk_node_editor_style *style = &editor->style;
    const float t = (chosen ? style->selected_border_thickness : style->border_thickness) *
        editor->zoom;
    const struct nk_rect r = nk_rect(node.x - t / 2, node.y - t / 2, node.w + t, node.h + t);
    if (t > 0) nk_stroke_rect(canvas, r, style->rounding * editor->zoom, NK_MAX(t, 1),
        chosen ? style->selected_node_border : style->node_border);
}
