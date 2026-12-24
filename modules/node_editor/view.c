/* What the mouse does with the view and the nodes, and everything together. */

enum nkne_hold {NKNE_NOTHING, NKNE_NODE, NKNE_CONTENT, NKNE_BOX, NKNE_MAP};

/* Changes the size of everything; the place under the mouse stays there. */
static void
nkne_zoom(struct nk_node_editor *editor, struct nk_vec2 mouse, float zoom)
{
    editor->scrolling.x += mouse.x / editor->zoom - mouse.x / zoom;
    editor->scrolling.y += mouse.y / editor->zoom - mouse.y / zoom;
    editor->zoom = zoom;
}

/* The wheel sets where the zoom should go, every frame brings it a part of the way. */
static void
nkne_follow_zoom(struct nk_node_editor *editor)
{
    const float lerp = editor->style.zoom_lerp_factor;
    float zoom;
    if (editor->zoom != editor->shown_zoom) /* the program has set another one */
        editor->wanted_zoom = editor->zoom;
    if (editor->zoom != editor->wanted_zoom) {
        zoom = editor->zoom + (editor->wanted_zoom - editor->zoom) *
            (lerp > 0 && lerp < 1 ? lerp : 1);
        if (NK_ABS(zoom - editor->wanted_zoom) < editor->wanted_zoom * 0.005f)
            zoom = editor->wanted_zoom;
        nkne_zoom(editor, editor->zoom_at, zoom);
    }
    editor->shown_zoom = editor->zoom;
}

static void
nkne_wheel(struct nk_node_editor *editor, struct nk_vec2 mouse, float steps)
{
    const struct nk_node_editor_style *style = &editor->style;
    float zoom = editor->wanted_zoom * (float)pow(1 + style->zoom_ratio, steps);
    if (zoom > 0.97f && zoom < 1.03f) zoom = 1; /* sharp letters again */
    editor->wanted_zoom = NK_CLAMP(style->zoom_min, zoom, style->zoom_max);
    editor->zoom_at = mouse;
}

static void
nkne_fit(struct nk_node_editor *editor, struct nk_rect space)
{
    const struct nk_rect all = nkne_everything(editor, 0);
    const float edge = 40;
    float zoom;
    editor->fit = nk_false;
    if (!editor->begin) return;
    zoom = NK_MIN(space.w / (all.w + 2 * edge), space.h / (all.h + 2 * edge));
    zoom = NK_CLAMP(editor->style.zoom_min, zoom, NK_MIN(editor->style.zoom_max, 1.0f));
    editor->zoom = editor->shown_zoom = editor->wanted_zoom = zoom;
    editor->scrolling.x = all.x + all.w / 2 - space.w / zoom / 2;
    editor->scrolling.y = all.y + all.h / 2 - space.h / zoom / 2;
}

/* ------------------------------------------------------------- choosing nodes */

static struct nk_node*
nkne_node_at(struct nk_context *ctx, struct nk_node_editor *editor)
{
    struct nk_node *node;
    for (node = editor->end; node; node = node->prev)
        if (nk_input_is_mouse_hovering_rect(&ctx->input, nkne_on_screen(ctx, editor, node)))
            return node;
    return 0;
}

static void
nkne_choose_only(struct nk_node_editor *editor, struct nk_node *chosen)
{
    struct nk_node *node;
    for (node = editor->begin; node; node = node->next) node->chosen = node == chosen;
    editor->selected = chosen;
}

/* The left button went down on a node or beside all of them. */
static void
nkne_press(struct nk_context *ctx, struct nk_node_editor *editor, struct nk_node *node)
{
    const nk_bool shift = nk_input_is_key_down(&ctx->input, NK_KEY_SHIFT);
    const struct nk_style *style = &ctx->style;
    struct nk_node *it;
    float title;
    editor->held_at = ctx->input.mouse.pos;
    if (!node) {
        if (!shift) nkne_choose_only(editor, 0);
        editor->held = editor->style.allow_box ? NKNE_BOX : NKNE_NOTHING;
        return;
    }
    if (shift && node->chosen) {
        node->chosen = nk_false;
        if (editor->selected == node) editor->selected = 0;
        return;
    }
    if (!shift && !node->chosen) nkne_choose_only(editor, node);
    node->chosen = nk_true;
    editor->selected = node;
    title = (style->font->height + 2 * (style->window.header.padding.y +
        style->window.header.label_padding.y)) * editor->zoom;
    editor->held = ctx->input.mouse.pos.y <
        nkne_on_screen(ctx, editor, node).y + title ? NKNE_NODE : NKNE_CONTENT;
    editor->held_id = node->id;
    for (it = editor->begin; it; it = it->next)
        it->dragged_from = nk_vec2(it->bounds.x, it->bounds.y);
}

/* All chosen nodes keep their distance, the one under the mouse stops at the grid. */
static void
nkne_drag(struct nk_node_editor *editor, struct nk_vec2 mouse)
{
    const struct nk_node *held = nk_node_editor_find(editor, editor->held_id);
    const float snap = editor->style.snap;
    struct nk_vec2 by = nk_vec2((mouse.x - editor->held_at.x) / editor->zoom,
        (mouse.y - editor->held_at.y) / editor->zoom);
    struct nk_node *it;
    if (!held || (by.x == 0 && by.y == 0)) return;
    if (snap > 0) {
        const struct nk_vec2 from = held->dragged_from;
        by.x = (float)floor((from.x + by.x) / snap + 0.5f) * snap - from.x;
        by.y = (float)floor((from.y + by.y) / snap + 0.5f) * snap - from.y;
    }
    for (it = editor->begin; it; it = it->next) if (it->chosen) {
        it->bounds.x = it->dragged_from.x + by.x;
        it->bounds.y = it->dragged_from.y + by.y;
    }
}

static struct nk_rect
nkne_box(const struct nk_node_editor *editor, struct nk_vec2 mouse)
{
    const struct nk_vec2 from = editor->held_at;
    return nk_rect(NK_MIN(from.x, mouse.x), NK_MIN(from.y, mouse.y),
        NK_ABS(from.x - mouse.x), NK_ABS(from.y - mouse.y));
}

static void
nkne_choose_box(struct nk_context *ctx, struct nk_node_editor *editor)
{
    const struct nk_rect box = nkne_box(editor, ctx->input.mouse.pos);
    struct nk_node *it;
    if (box.w < 3 && box.h < 3) return; /* only a click */
    for (it = editor->begin; it; it = it->next) {
        const struct nk_rect r = nkne_on_screen(ctx, editor, it);
        if (r.x > box.x + box.w || r.x + r.w < box.x || r.y > box.y + box.h ||
            r.y + r.h < box.y) continue;
        it->chosen = nk_true;
        editor->selected = it;
    }
}

/* What is held goes on, also outside of the window. */
static void
nkne_hold(struct nk_context *ctx, struct nk_node_editor *editor, struct nk_rect space,
    struct nk_rect map)
{
    const struct nk_input *in = &ctx->input;
    if (editor->held == NKNE_NODE) nkne_drag(editor, in->mouse.pos);
    if (editor->held == NKNE_MAP) nkne_minimap_go(editor, space, map, in->mouse.pos);
    if (nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) return;
    if (editor->held == NKNE_BOX) nkne_choose_box(ctx, editor);
    editor->held = NKNE_NOTHING;
}

/* ---------------------------------------------------------------- everything */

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
    if (nk_contextual_item_label(ctx, "Fit all nodes", NK_TEXT_CENTERED))
        nk_node_editor_fit(editor);
    nk_contextual_end(ctx);
}

static void
nkne_nodes(struct nk_context *ctx, struct nk_node_editor *editor,
    const struct nk_node_program *program, const struct nk_node *hovered, nk_bool usable)
{
    const struct nk_style before = ctx->style; /* the program gets its own look back */
    struct nk_node *it;
    nkne_begin_zoom(ctx, editor);
    for (it = editor->begin; it; it = it->next) {
        /* A widget that is held keeps the mouse, also beside its node. While a list
         * of a node is open, "usable" is false and nobody is in its way. */
        const nk_bool sees_mouse = !usable || (editor->held == NKNE_CONTENT ?
            it->id == editor->held_id : !editor->held && it == hovered);
        nkne_node(ctx, editor, it, program, usable && !editor->held, sees_mouse);
    }
    ctx->style = before;
}

NK_API void
nk_node_editor_show(struct nk_context *ctx, struct nk_node_editor *editor,
    const struct nk_node_program *program)
{
    struct nk_input *in = &ctx->input;
    const struct nk_rect total_space = nk_window_get_content_region(ctx);
    nk_style_own_follow(ctx, &nkne_style_own, &editor->style, &editor->last_style);
    nk_layout_space_begin(ctx, NK_STATIC, total_space.h,
        NK_MAX(editor->node_count, 1));
    {
        struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
        const struct nk_rect space = nk_layout_space_bounds(ctx);
        /* where the nodes are counted from */
        const struct nk_vec2 origin = nk_layout_space_to_screen(ctx, nk_vec2(0, 0));
        /* not when another window or a menu lies above */
        const nk_bool usable = !(nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM);
        const nk_bool inside = usable && nk_input_is_mouse_hovering_rect(in, space);
        const nk_bool pressed = inside && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT);
        const struct nk_rect map = nkne_minimap_place(editor, space);
        const nk_bool on_map = inside && nk_input_is_mouse_hovering_rect(in, map);
        struct nk_node *hovered;

        if (editor->fit) nkne_fit(editor, space);
        if (inside && in->mouse.scroll_delta.y != 0) {
            nkne_wheel(editor, nk_vec2(in->mouse.pos.x - origin.x,
                in->mouse.pos.y - origin.y), in->mouse.scroll_delta.y);
            in->mouse.scroll_delta.y = 0; /* used up */
        }
        nkne_follow_zoom(editor);
        if (inside && nk_input_is_mouse_down(in, NK_BUTTON_MIDDLE)) {
            editor->scrolling.x -= in->mouse.delta.x / editor->zoom;
            editor->scrolling.y -= in->mouse.delta.y / editor->zoom;
        }
        if (editor->held) nkne_hold(ctx, editor, space, map);
        hovered = inside && !on_map ? nkne_node_at(ctx, editor) : 0;

        nk_fill_rect(canvas, space, 0, editor->style.background);
        if (editor->show_grid) nkne_grid(canvas, space, editor);
        nkne_links(ctx, editor);
        nkne_nodes(ctx, editor, program, hovered, usable && !on_map);

        /* dropped beside the connectors: the link is gone */
        if (editor->linking && !nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
            editor->linking = nk_false;
        if (editor->linking) {
            nkne_new_link(ctx, editor);
        } else if (pressed && on_map) {
            editor->held = NKNE_MAP;
            nkne_minimap_go(editor, space, map, in->mouse.pos);
        } else if (pressed && !editor->held) {
            nkne_press(ctx, editor, hovered);
            if (hovered) { /* the node that was clicked last lies on top */
                nkne_pop(editor, hovered);
                nkne_push(editor, hovered);
            }
        }
        if (editor->held == NKNE_BOX) {
            const struct nk_rect box = nkne_box(editor, in->mouse.pos);
            nk_fill_rect(canvas, box, 0, editor->style.selection);
            nk_stroke_rect(canvas, box, 0, 1, editor->style.selection_border);
        }
        if (map.w > 0) nkne_minimap(ctx, editor, space, map);
        if (nk_window_has_focus(ctx))
            nk_stroke_rect(canvas, space, 0, 1, editor->style.focus_border);
        nkne_menu(ctx, editor, program, space, origin);
    }
    nk_layout_space_end(ctx);
}
