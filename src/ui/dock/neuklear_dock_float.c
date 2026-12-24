#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          DOCK FLOATING
 *
 * Floating windows: their place, their frame and their order. Each one has a
 * window that takes no input and carries frame, tabs and borders, like the
 * host behind the area. The windows of its panels lie directly above it.
 * ===============================================================*/

/* Finds out whether more than one group is visible. If not, the bar of the
 * only one is the title of the window. */
NK_LIB nk_bool
nk_dock_is_split(const struct nk_dock *dock, int index)
{
    const struct nk_dock_node *node = &dock->nodes[dock->floats[index].root];
    while (node->child[0] != NK_DOCK_NONE) {
        const struct nk_dock_node *a = &dock->nodes[node->child[0]];
        const struct nk_dock_node *b = &dock->nodes[node->child[1]];
        if (a->visible && b->visible) return nk_true;
        node = a->visible ? a : b;
    }
    return nk_false;
}
NK_LIB nk_bool
nk_dock_float_is_visible(const struct nk_dock *dock, int index)
{
    return dock->floats[index].used &&
        dock->nodes[dock->floats[index].root].visible;
}
/* The bar above a window with several groups. */
NK_LIB struct nk_rect
nk_dock_float_title(const struct nk_dock *dock, const struct nk_style *style,
    int index)
{
    struct nk_rect r = nk_shrink_rect(dock->floats[index].shown,
        style->dock.float_border);
    r.h = nk_dock_is_split(dock, index) ? nk_dock_tab_height(style) : 0;
    return r;
}
NK_INTERN struct nk_vec2
nk_dock_float_min(const struct nk_dock *dock, const struct nk_style *style,
    int index)
{
    struct nk_vec2 size = dock->nodes[dock->floats[index].root].min;
    size.x += 2 * style->dock.float_border;
    size.y += 2 * style->dock.float_border;
    if (nk_dock_is_split(dock, index)) size.y += nk_dock_tab_height(style);
    return size;
}
/* Decides where a window is shown. It always stays within reach, even if the
 * area has become smaller. */
NK_INTERN void
nk_dock_place_float(struct nk_dock *dock, const struct nk_style *style, int index)
{
    const struct nk_rect area = dock->area;
    const struct nk_rect all = dock->windows ? dock->screen : area;
    const struct nk_vec2 least = nk_dock_float_min(dock, style, index);
    const float reach = 2 * nk_dock_tab_height(style);
    struct nk_dock_float *window = &dock->floats[index];
    struct nk_rect r = window->bounds;
    const nk_bool fresh = !(r.w > 0) || !(r.h > 0);
    if (fresh) { /* it has never floated before */
        const float step = (float)(index % 8) * 30;
        r = nk_rect(40 + step, 40 + step, 320, 260);
    }
    r.w = NK_MAX(NK_MIN(r.w, all.w), least.x);
    r.h = NK_MAX(NK_MIN(r.h, all.h), least.y);
    r.x = NK_CLAMP(all.x + reach - r.w, area.x + r.x, all.x + all.w - reach);
    r.y = NK_CLAMP(all.y, area.y + r.y, all.y + all.h - reach / 2);
    window->shown = r;
    if (fresh) window->bounds = nk_rect(r.x - area.x, r.y - area.y, r.w, r.h);
}
NK_LIB void
nk_dock_arrange_float(struct nk_dock *dock, const struct nk_style *style, int index)
{
    const int root = dock->floats[index].root;
    struct nk_rect inner;
    int i;
    nk_dock_measure(dock, style, root);
    if (!dock->nodes[root].visible) return;
    nk_dock_place_float(dock, style, index);
    inner = nk_shrink_rect(dock->floats[index].shown, style->dock.float_border);
    if (nk_dock_is_split(dock, index)) {
        inner.y += nk_dock_tab_height(style);
        inner.h -= nk_dock_tab_height(style);
    }
    dock->nodes[root].home = index;
    nk_dock_arrange(dock, style, root, inner);
    /* a panel that floats alone remembers its size for the next time */
    for (i = dock->nodes[root].first; i != NK_DOCK_NONE; i = dock->panels[i].next)
        dock->panels[i].bounds = dock->floats[index].bounds;
}

/* ---------------------------------------------------------------- undocking */

/* Takes a panel, or its whole group, out of its place and puts it into a new
 * window under the mouse. Returns this window or NK_DOCK_NONE. */
NK_LIB int
nk_dock_undock(struct nk_context *ctx, struct nk_dock *dock, int panel,
    nk_bool whole_group)
{
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    const float border = ctx->style.dock.float_border;
    struct nk_rect old, tab, r;
    int node = dock->panels[panel].node, window;
    if (!nk_dock_reserve_nodes(dock, 1) || !nk_dock_reserve_float(dock))
        return NK_DOCK_NONE;
    old = dock->nodes[node].bounds;
    tab = dock->panels[panel].tab;
    r = dock->panels[panel].bounds;
    if (!(r.w > 0) || !(r.h > 0)) {
        r.w = NK_MIN(old.w, dock->area.w * 0.5f);
        r.h = NK_MIN(old.h, dock->area.h * 0.5f);
    }
    if (whole_group) {
        nk_dock_unlink_node(dock, node);
    } else {
        /* the mouse keeps the tab, which will be the first one */
        if (!dock->nodes[node].hidden) old.x = tab.x;
        nk_dock_detach(dock, panel);
        node = nk_dock_new_group(dock, panel);
    }
    window = nk_dock_new_float(dock, node, r);
    dock->grip.x = NK_CLAMP(10, dock->pressed.x - old.x, r.w * 0.8f) + border;
    dock->grip.y = nk_dock_tab_height(&ctx->style) / 2 + border;
    dock->floats[window].bounds.x = mouse.x - dock->grip.x - dock->area.x;
    dock->floats[window].bounds.y = mouse.y - dock->grip.y - dock->area.y;
    return window;
}

/* ----------------------------------------------------------------- resizing */

/* The edges of a window that would be moved from this position, one bit for
 * each side. A corner moves two of them. */
NK_LIB nk_flags
nk_dock_edges_at(const struct nk_dock *dock, int index, struct nk_vec2 pos)
{
    const float edge = 4, corner = 14;
    const struct nk_rect r = dock->floats[index].shown;
    const float left = pos.x - r.x, right = r.x + r.w - pos.x;
    const float top = pos.y - r.y, bottom = r.y + r.h - pos.y;
    const nk_bool frame = left < edge || right < edge || top < edge || bottom < edge;
    nk_flags edges = 0;
    if (!frame) return 0;
    if (left < corner) edges |= NK_FLAG(NK_DOCK_LEFT);
    else if (right < corner) edges |= NK_FLAG(NK_DOCK_RIGHT);
    if (top < corner) edges |= NK_FLAG(NK_DOCK_TOP);
    else if (bottom < corner) edges |= NK_FLAG(NK_DOCK_BOTTOM);
    return edges;
}
NK_LIB enum nk_style_cursor
nk_dock_edge_cursor(nk_flags edges)
{
    const nk_bool left = (edges & NK_FLAG(NK_DOCK_LEFT)) != 0;
    const nk_bool top = (edges & NK_FLAG(NK_DOCK_TOP)) != 0;
    const nk_bool sides = (edges & (NK_FLAG(NK_DOCK_LEFT)|NK_FLAG(NK_DOCK_RIGHT))) != 0;
    const nk_bool ends = (edges & (NK_FLAG(NK_DOCK_TOP)|NK_FLAG(NK_DOCK_BOTTOM))) != 0;
    if (sides && ends) return left == top ?
        NK_CURSOR_RESIZE_TOP_LEFT_DOWN_RIGHT : NK_CURSOR_RESIZE_TOP_RIGHT_DOWN_LEFT;
    return sides ? NK_CURSOR_RESIZE_HORIZONTAL : NK_CURSOR_RESIZE_VERTICAL;
}
/* The held edges follow the mouse, the others stay where they were. */
NK_LIB void
nk_dock_resize_float(struct nk_dock *dock, const struct nk_style *style,
    int index, struct nk_vec2 mouse)
{
    const struct nk_vec2 least = nk_dock_float_min(dock, style, index);
    const struct nk_rect old = dock->before;
    const float dx = mouse.x - dock->pressed.x, dy = mouse.y - dock->pressed.y;
    struct nk_rect r = old;
    if (dock->edges & NK_FLAG(NK_DOCK_LEFT)) {
        r.w = NK_MAX(old.w - dx, least.x);
        r.x = old.x + old.w - r.w;
    }
    if (dock->edges & NK_FLAG(NK_DOCK_RIGHT)) r.w = NK_MAX(old.w + dx, least.x);
    if (dock->edges & NK_FLAG(NK_DOCK_TOP)) {
        r.h = NK_MAX(old.h - dy, least.y);
        r.y = old.y + old.h - r.h;
    }
    if (dock->edges & NK_FLAG(NK_DOCK_BOTTOM)) r.h = NK_MAX(old.h + dy, least.y);
    r.x -= dock->area.x;
    r.y -= dock->area.y;
    if (dx != 0 || dy != 0) dock->changed = nk_true;
    dock->floats[index].bounds = r;
}

/* ------------------------------------------------------------------ windows */

/* The name of a window is that of its first panel. */
NK_LIB const char*
nk_dock_float_caption(const struct nk_dock *dock, int index)
{
    int node = dock->floats[index].root;
    while (dock->nodes[node].child[0] != NK_DOCK_NONE) {
        const int *child = dock->nodes[node].child;
        node = child[!dock->nodes[child[0]].visible];
    }
    node = nk_dock_shown_tab(dock, node);
    return node == NK_DOCK_NONE ? "" : dock->panels[node].name;
}
/* Writes the names of all panels that are shown in a tree. */
NK_INTERN void
nk_dock_join_names(const struct nk_dock *dock, int node, char *text, int size,
    int *len)
{
    const struct nk_dock_node *group = &dock->nodes[node];
    const char *c;
    if (!group->visible) return;
    if (group->child[0] != NK_DOCK_NONE) {
        nk_dock_join_names(dock, group->child[0], text, size, len);
        nk_dock_join_names(dock, group->child[1], text, size, len);
        return;
    }
    for (c = *len ? ", " : ""; *c && *len < size; ++c) text[(*len)++] = *c;
    for (c = dock->panels[nk_dock_shown_tab(dock, node)].name; *c && *len < size; ++c)
        text[(*len)++] = *c;
}
NK_LIB void
nk_dock_draw_float_title(const struct nk_dock *dock, const struct nk_style *style,
    struct nk_command_buffer *out, int index)
{
    const struct nk_rect r = nk_dock_float_title(dock, style, index);
    char names[4 * NK_WINDOW_MAX_NAME];
    int len = 0;
    struct nk_text text;
    text.padding = style->dock.tab_padding;
    text.background = style->dock.bar;
    text.text = style->dock.text_normal;
    nk_fill_rect(out, r, 0, text.background);
    nk_dock_join_names(dock, dock->floats[index].root, names, (int)sizeof(names), &len);
    nk_widget_text(out, r, names, len, &text, NK_TEXT_LEFT, style->font);
}

NK_LIB struct nk_window*
nk_dock_float_window(const struct nk_context *ctx, const struct nk_dock *dock,
    int index)
{
    char name[NK_WINDOW_MAX_NAME];
    nk_dock_float_name(dock, index, name);
    return nk_window_find(ctx, name);
}
/* The name of the window that carries the frame; `name` has to hold
 * NK_WINDOW_MAX_NAME characters. */
NK_LIB void
nk_dock_float_name(const struct nk_dock *dock, int index, char *name)
{
    char digits[NK_MAX_NUMBER_BUFFER];
    int len = nk_strlen(dock->name), i;
    len = NK_MIN(len, NK_WINDOW_MAX_NAME - 16);
    NK_MEMCPY(name, dock->name, (nk_size)len);
    name[len++] = '#';
    name[len++] = '#';
    nk_itoa(digits, index);
    for (i = 0; digits[i] && len < NK_WINDOW_MAX_NAME - 1; ++i)
        name[len++] = digits[i];
    name[len] = 0;
}
NK_INTERN void
nk_dock_put_window_after(struct nk_context *ctx, struct nk_window *win,
    struct nk_window *before)
{
    if (win->prev == before) return;
    nk_remove_window(ctx, win);
    win->prev = before;
    win->next = before->next;
    if (before->next) before->next->prev = win;
    else ctx->end = win;
    before->next = win;
    ctx->count++;
}
NK_LIB int
nk_dock_surface(const struct nk_dock *dock, int home)
{
    return dock->windows && home != NK_DOCK_NONE ? 2 * home + 2 : 0;
}
NK_API void
nk_dock_use_windows(struct nk_dock *dock, struct nk_rect screen)
{
    NK_ASSERT(dock);
    if (!dock) return;
    dock->windows = screen.w > 0 && screen.h > 0;
    dock->screen = screen;
}
NK_API nk_bool
nk_dock_get_window(const struct nk_context *ctx, const struct nk_dock *dock,
    int index, struct nk_dock_window *window)
{
    const struct nk_window *win;
    nk_uint stack = 0;
    int i;
    NK_ASSERT(ctx);
    NK_ASSERT(dock);
    NK_ASSERT(window);
    if (!ctx || !dock || !window || !dock->windows || index < 0) return nk_false;
    nk_zero(window, sizeof(*window));
    while ((i = nk_dock_next_float(dock, stack)) != NK_DOCK_NONE) {
        stack = dock->floats[i].stack;
        win = nk_dock_float_window(ctx, dock, i);
        /* without a surface it was still built inside of the area */
        if (!win || !win->surface || win->seq != ctx->seq || index--) continue;
        window->surface = win->surface;
        window->bounds = win->bounds;
        window->title = nk_dock_float_caption(dock, i);
        return nk_true;
    }
    for (win = ctx->begin; win; win = win->next) {
        if (!win->surface || win->seq != ctx->seq || !win->popup.win ||
            !win->popup.buf.active || index--) continue;
        window->surface = nk_popup_surface(win);
        window->popup = nk_true;
        window->bounds = win->popup.win->bounds;
        window->bounds.h = win->popup.drawn_h;
        window->title = "";
        return nk_true;
    }
    return nk_false;
}
NK_API void
nk_dock_move_windows(struct nk_dock *dock, struct nk_vec2 by)
{
    int i;
    NK_ASSERT(dock);
    if (!dock || (by.x == 0 && by.y == 0)) return;
    for (i = 0; i < dock->float_count; ++i) {
        dock->floats[i].bounds.x += by.x;
        dock->floats[i].bounds.y += by.y;
        if (dock->floats[i].used) dock->changed = nk_true;
    }
}
/* Brings raised windows to the top and the panels of each window directly
 * above it. Among ordinary windows the order stays as it is. */
NK_LIB void
nk_dock_order_floats(struct nk_context *ctx, struct nk_dock *dock)
{
    struct nk_window *active = ctx->active;
    const nk_flags bits = (nk_flags)NK_WINDOW_BACKGROUND|NK_WINDOW_DOCKED;
    nk_uint stack = 0;
    int index, i;
    while ((index = nk_dock_next_float(dock, stack)) != NK_DOCK_NONE) {
        struct nk_dock_float *window = &dock->floats[index];
        struct nk_window *last = nk_dock_float_window(ctx, dock, index);
        stack = window->stack;
        if (!last) continue;
        if (window->raised && last != ctx->end) {
            nk_remove_window(ctx, last);
            nk_insert_window(ctx, last, NK_INSERT_BACK);
        }
        window->raised = nk_false;
        for (i = 0; i < dock->panel_count; ++i) {
            struct nk_window *win;
            const int node = dock->panels[i].node;
            if (node == NK_DOCK_NONE || dock->nodes[node].home != index) continue;
            win = nk_window_find(ctx, dock->panels[i].name);
            if (!win || (win->flags & bits) != NK_WINDOW_DOCKED) continue;
            nk_dock_put_window_after(ctx, win, last);
            last = win;
        }
    }
    if (active && (active->flags & NK_WINDOW_DOCKED)) ctx->active = active;
}
