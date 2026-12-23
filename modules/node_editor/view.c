/* How the nodes look and what the mouse does with them. */

/* Changes the size of everything; the place under the mouse stays there. */
static void
nkne_zoom(struct nk_node_editor *editor, struct nk_vec2 mouse, float zoom)
{
    zoom = NK_CLAMP(0.25f, zoom, 3.0f);
    if (zoom > 0.97f && zoom < 1.03f) zoom = 1; /* sharp letters again */
    editor->scrolling.x += mouse.x / editor->zoom - mouse.x / zoom;
    editor->scrolling.y += mouse.y / editor->zoom - mouse.y / zoom;
    editor->zoom = zoom;
}

/* Middle of a connector on the screen. "node" is the node on the screen. */
static struct nk_vec2
nkne_connector(struct nk_rect node, int slot, int count, nk_bool output)
{
    return nk_vec2(output ? node.x + node.w : node.x,
        node.y + node.h * (float)(slot + 1) / (float)(count + 1));
}

/* Draws a connector and returns the place where the mouse can take it. */
static struct nk_rect
nkne_draw_connector(struct nk_command_buffer *canvas, struct nk_vec2 at,
    float zoom, nk_bool linked)
{
    const float r = 4 * zoom, reach = NK_MAX(2 * r, 8.0f);
    nk_fill_circle(canvas, nk_rect(at.x - r, at.y - r, 2 * r, 2 * r),
        linked ? nk_rgb(170, 170, 170) : nk_rgb(100, 100, 100));
    return nk_rect(at.x - reach, at.y - reach, 2 * reach, 2 * reach);
}

static void
nkne_draw_link(struct nk_command_buffer *canvas, struct nk_vec2 from,
    struct nk_vec2 to, float zoom)
{
    nk_stroke_curve(canvas, from.x, from.y, from.x + 50 * zoom, from.y,
        to.x - 50 * zoom, to.y, to.x, to.y, NK_MAX(1.5f * zoom, 1), nk_rgb(130, 130, 130));
}

/* What is drawn after this call looks larger or smaller: style, font and row height
 * follow the zoom. The program has to put its style back. */
static void
nkne_begin_zoom(struct nk_context *ctx, struct nk_node_editor *editor)
{
    if (editor->zoom == 1) return;
    editor->font = *ctx->style.font;
    editor->font.height *= editor->zoom;
    nk_style_scale(&ctx->style, editor->zoom);
    ctx->style.font = &editor->font;
}

static void
nkne_grid(struct nk_command_buffer *canvas, struct nk_rect space,
    const struct nk_node_editor *editor)
{
    const struct nk_color color = nk_rgb(50, 50, 50);
    float x, y, size = 32.0f * editor->zoom;
    float left, top;
    while (size < 16) size *= 4; /* not a grey area */
    left = (float)fmod(editor->scrolling.x * editor->zoom, size);
    top = (float)fmod(editor->scrolling.y * editor->zoom, size);
    for (x = left > 0 ? size - left : -left; x < space.w; x += size)
        nk_stroke_line(canvas, space.x + x, space.y, space.x + x, space.y + space.h, 1.0f, color);
    for (y = top > 0 ? size - top : -top; y < space.h; y += size)
        nk_stroke_line(canvas, space.x, space.y + y, space.x + space.w, space.y + y, 1.0f, color);
}

/* One node with its connectors. Returns nk_true when it was clicked. */
static nk_bool
nkne_node(struct nk_context *ctx, struct nk_node_editor *editor,
    struct nk_node *it, const struct nk_node_program *program, nk_bool usable)
{
    const struct nk_input *in = &ctx->input;
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    const float zoom = editor->zoom;
    const struct nk_rect place = nk_rect((it->bounds.x - editor->scrolling.x) * zoom,
        (it->bounds.y - editor->scrolling.y) * zoom, it->bounds.w * zoom, it->bounds.h * zoom);
    struct nk_rect screen = nk_layout_space_rect_to_screen(ctx, place);
    nk_bool clicked = nk_false;
    int n;

    nk_layout_space_push(ctx, place);
    if (nk_group_begin_titled(ctx, it->name, it->title,
        NK_WINDOW_MOVABLE|NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BORDER|NK_WINDOW_TITLE))
    {
        /* The panel holds the area for the content. Its upper left corner
         * tells how far the node was dragged by its title in this frame. */
        const struct nk_panel *panel = nk_window_get_panel(ctx);
        const float side = ctx->style.window.group_padding.x + panel->border;
        const float dx = panel->bounds.x - side - screen.x;
        const float dy = panel->bounds.y - panel->header_height - panel->border - screen.y;
        if (NK_ABS(dx) >= 0.5f || NK_ABS(dy) >= 0.5f) {
            it->bounds.x += dx / zoom;
            it->bounds.y += dy / zoom;
            screen.x += dx;
            screen.y += dy;
        }
        clicked = usable && nk_input_mouse_clicked(in, NK_BUTTON_LEFT, panel->bounds);
        if (program && program->content)
            program->content(ctx, it, zoom, program->userdata);
        nk_group_end(ctx);
    }

    for (n = 0; n < it->output_count; ++n) {
        const struct nk_vec2 at = nkne_connector(screen, n, it->output_count, nk_true);
        const struct nk_rect grip = nkne_draw_connector(canvas, at, zoom, nk_false);
        if (usable && !editor->linking && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT) &&
            nk_input_is_mouse_hovering_rect(in, grip)) {
            editor->linking = nk_true;
            editor->linking_id = it->id;
            editor->linking_slot = n;
        }
    }
    for (n = 0; n < it->input_count; ++n) {
        struct nk_node_link *link = nkne_find_link(editor, it->id, n);
        const struct nk_vec2 at = nkne_connector(screen, n, it->input_count, nk_false);
        const struct nk_rect grip = nkne_draw_connector(canvas, at, zoom, link != 0);
        if (!usable || !nk_input_is_mouse_hovering_rect(in, grip)) continue;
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
    return clicked;
}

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

static void
nkne_links(struct nk_context *ctx, struct nk_node_editor *editor)
{
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    int n;
    for (n = 0; n < editor->link_count; ++n) {
        const struct nk_node_link *link = &editor->links[n];
        const struct nk_node *from = nk_node_editor_find(editor, link->from_id);
        const struct nk_node *to = nk_node_editor_find(editor, link->to_id);
        nkne_draw_link(canvas,
            nkne_connector(nkne_on_screen(ctx, editor, from),
                link->from_slot, from->output_count, nk_true),
            nkne_connector(nkne_on_screen(ctx, editor, to),
                link->to_slot, to->input_count, nk_false), editor->zoom);
    }
    if (editor->linking) {
        const struct nk_node *from = nk_node_editor_find(editor, editor->linking_id);
        nkne_draw_link(canvas,
            nkne_connector(nkne_on_screen(ctx, editor, from),
                editor->linking_slot, from->output_count, nk_true),
            ctx->input.mouse.pos, editor->zoom);
    }
}

static void
nkne_menu(struct nk_context *ctx, struct nk_node_editor *editor,
    const struct nk_node_program *program, struct nk_rect space, struct nk_vec2 origin)
{
    char label[32];
    if (!nk_contextual_begin(ctx, 0, nk_vec2(120, 220), nk_window_get_bounds(ctx))) return;
    nk_layout_row_dynamic(ctx, 25, 1);
    if (program && program->menu) {
        const struct nk_vec2 at = ctx->input.mouse.buttons[NK_BUTTON_RIGHT].clicked_pos;
        program->menu(ctx, editor, nk_vec2(
            (at.x - origin.x) / editor->zoom + editor->scrolling.x,
            (at.y - origin.y) / editor->zoom + editor->scrolling.y), program->userdata);
    }
    if (nk_contextual_item_label(ctx, editor->show_grid ? "Hide Grid" : "Show Grid",
        NK_TEXT_CENTERED)) editor->show_grid = !editor->show_grid;
    sprintf(label, "Zoom %d%%", (int)(editor->zoom * 100 + 0.5f));
    if (nk_contextual_item_label(ctx, label, NK_TEXT_CENTERED))
        nkne_zoom(editor, nk_vec2(space.w / 2, space.h / 2), 1);
    nk_contextual_end(ctx);
}

NK_API void
nk_node_editor_show(struct nk_context *ctx, struct nk_node_editor *editor,
    const struct nk_node_program *program)
{
    struct nk_input *in = &ctx->input;
    const struct nk_rect total_space = nk_window_get_content_region(ctx);
    nk_layout_space_begin(ctx, NK_STATIC, total_space.h,
        NK_MAX(editor->node_count, 1));
    {
        const struct nk_rect space = nk_layout_space_bounds(ctx);
        /* where the nodes are counted from */
        const struct nk_vec2 origin = nk_layout_space_to_screen(ctx, nk_vec2(0, 0));
        /* not when another window or a menu lies above */
        const nk_bool usable = !(nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM);
        const nk_bool inside = usable && nk_input_is_mouse_hovering_rect(in, space);
        struct nk_style before; /* the program gets its own look back */
        struct nk_node *it, *updated = 0;

        if (inside && in->mouse.scroll_delta.y != 0) {
            nkne_zoom(editor, nk_vec2(in->mouse.pos.x - origin.x,
                in->mouse.pos.y - origin.y), editor->zoom *
                (float)pow(1.1, in->mouse.scroll_delta.y));
            in->mouse.scroll_delta.y = 0; /* used up */
        }
        if (inside && nk_input_is_mouse_down(in, NK_BUTTON_MIDDLE)) {
            editor->scrolling.x += in->mouse.delta.x / editor->zoom;
            editor->scrolling.y += in->mouse.delta.y / editor->zoom;
        }
        if (editor->show_grid)
            nkne_grid(nk_window_get_canvas(ctx), space, editor);

        /* execute each node as a movable group */
        before = ctx->style;
        nkne_begin_zoom(ctx, editor);
        for (it = editor->begin; it; it = it->next)
            if (nkne_node(ctx, editor, it, program, usable) && it != editor->end)
                updated = it;
        ctx->style = before;

        /* dropped beside the connectors: the link is gone */
        if (editor->linking && !nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
            editor->linking = nk_false;
        nkne_links(ctx, editor);

        if (updated) {
            /* the node that was clicked last lies on top */
            nkne_pop(editor, updated);
            nkne_push(editor, updated);
        }

        /* node selection */
        if (usable && nk_input_mouse_clicked(in, NK_BUTTON_LEFT, space)) {
            editor->selected = 0;
            for (it = editor->begin; it; it = it->next)
                if (nk_input_is_mouse_hovering_rect(in, nkne_on_screen(ctx, editor, it)))
                    editor->selected = it;
        }
        nkne_menu(ctx, editor, program, space, origin);
    }
    nk_layout_space_end(ctx);
}
