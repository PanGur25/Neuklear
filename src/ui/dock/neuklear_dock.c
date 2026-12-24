#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                              DOCK
 *
 * One frame of a dock: input, the windows of the panels, drawing.
 *
 * Behind the panels lies the host, a window without input that carries tabs,
 * borders and strips. Docked panels are windows in the background. Above them
 * lie ordinary windows, the flyout and the floating windows, which consist of a
 * host and panels as well. nk_begin() is made for windows that do not lie on
 * each other, so for docked and floating ones the dock itself chooses which one
 * gets the input and which one is on top (NK_WINDOW_DOCKED).
 * ===============================================================*/
NK_INTERN void
nk_dock_arrange_all(struct nk_dock *dock, const struct nk_style *style)
{
    int i;
    nk_dock_arrange_strips(dock, style);
    if (dock->root != NK_DOCK_NONE) {
        nk_dock_measure(dock, style, dock->root);
        dock->nodes[dock->root].home = NK_DOCK_NONE;
        nk_dock_arrange(dock, style, dock->root, dock->inner);
    }
    for (i = 0; i < dock->float_count; ++i)
        if (dock->floats[i].used) nk_dock_arrange_float(dock, style, i);
    for (i = 0; i < dock->node_count; ++i) {
        const struct nk_dock_node *node = &dock->nodes[i];
        if (node->used && node->child[0] == NK_DOCK_NONE && !node->hidden)
            nk_dock_arrange_tabs(dock, style, i);
    }
}

/* ----------------------------------------------------------------- windows */

NK_LIB float
nk_dock_title_height(const struct nk_style *style)
{
    return style->font->height + 2 * style->window.header.padding.y +
        2 * style->window.header.label_padding.y;
}
NK_INTERN nk_bool
nk_dock_has_popup(const struct nk_context *ctx, const struct nk_window *win)
{
    return win->popup.win && win->popup.active && win->popup.win->seq + 1 >= ctx->seq;
}
/* The top window at a position, as it was in the last frame. Windows that take
 * no input do not count. */
NK_INTERN struct nk_window*
nk_dock_window_at(const struct nk_context *ctx, struct nk_vec2 pos,
    nk_bool *in_popup)
{
    struct nk_window *win;
    int pass;
    for (pass = 0; pass < 4; ++pass) {
        /* popups lie above all windows, but windows of the system above
         * everything in the main one */
        const nk_bool popups = pass % 2 == 0, main_surface = pass >= 2;
        *in_popup = popups;
        for (win = ctx->end; win; win = win->prev) {
            struct nk_rect r = win->bounds;
            if ((win->surface == 0) != main_surface) continue;
            if ((win->flags & (NK_WINDOW_HIDDEN|NK_WINDOW_CLOSED)) ||
                win->seq + 1 < ctx->seq) continue;
            if ((win->flags & NK_WINDOW_NO_INPUT) && !(win->flags & NK_WINDOW_DOCKED))
                continue;
            if (popups) {
                /* a menu that is built before the dock has already closed */
                if (win->popup.under_mouse) return win;
                if (!nk_dock_has_popup(ctx, win)) continue;
                r = win->popup.win->bounds;
                if (win->surface) r.h = win->popup.drawn_h;
            } else if (win->flags & NK_WINDOW_MINIMIZED)
                r.h = nk_dock_title_height(&ctx->style);
            if (NK_INBOX(pos.x, pos.y, r.x, r.y, r.w, r.h)) return win;
        }
    }
    *in_popup = nk_false;
    return 0;
}
/* Where the window of a panel lies. */
#define NK_DOCK_LAYER_AREA ((nk_flags)NK_WINDOW_BACKGROUND|NK_WINDOW_DOCKED)
#define NK_DOCK_LAYER_FLOAT ((nk_flags)NK_WINDOW_DOCKED)
#define NK_DOCK_LAYER_FLYOUT ((nk_flags)0)

NK_INTERN void
nk_dock_set_layer(struct nk_context *ctx, struct nk_window *win,
    nk_flags layer, nk_bool raise)
{
    const nk_flags bits = NK_DOCK_LAYER_AREA;
    const nk_bool active = ctx->active == win;
    if ((win->flags & bits) == layer && !raise) return;
    nk_remove_window(ctx, win);
    /* only the last window may take input, now it is another one */
    if (ctx->end && !nk_dock_has_popup(ctx, ctx->end))
        ctx->end->flags &= ~(nk_flags)NK_WINDOW_ROM;
    win->flags = (win->flags & ~bits) | layer;
    nk_insert_window(ctx, win, (layer & NK_WINDOW_BACKGROUND) ?
        NK_INSERT_FRONT : NK_INSERT_BACK);
    if (active) ctx->active = win;
}
/* Keeps a panel alive that is not shown: scroll position, open trees and the
 * like would otherwise be lost with every change of the tab. */
NK_INTERN void
nk_dock_keep_window(struct nk_context *ctx, struct nk_window *win)
{
    struct nk_table *table;
    nk_dock_set_layer(ctx, win, NK_DOCK_LAYER_AREA, nk_false);
    nk_start(ctx, win); /* nothing to draw */
    win->seq = ctx->seq;
    win->popup.active = nk_false;
    win->bounds = nk_rect(nk_null_rect.x, nk_null_rect.y, 0, 0);
    for (table = win->tables; table; table = table->next)
        table->seq = ctx->seq;
}

/* ------------------------------------------------------------------- input */

/* The mouse belongs to the dock now. Without this, widgets that come to lie
 * where the button went down would react to it. */
NK_INTERN void
nk_dock_take_mouse(struct nk_context *ctx)
{
    ctx->input.mouse.buttons[NK_BUTTON_LEFT].clicked_pos =
        nk_vec2(nk_null_rect.x, nk_null_rect.y);
}
/* The panel whose window this is. */
NK_INTERN int
nk_dock_panel_of(const struct nk_context *ctx, const struct nk_dock *dock,
    const struct nk_window *win)
{
    int i;
    for (i = 0; i < dock->panel_count; ++i)
        if (nk_window_find(ctx, dock->panels[i].name) == win) return i;
    return NK_DOCK_NONE;
}
/* The floating window that a window belongs to. */
NK_INTERN int
nk_dock_home_of(const struct nk_context *ctx, const struct nk_dock *dock,
    const struct nk_window *win)
{
    int i;
    if (!win || !(win->flags & NK_WINDOW_DOCKED) ||
        (win->flags & NK_WINDOW_BACKGROUND)) return NK_DOCK_NONE;
    for (i = 0; i < dock->float_count; ++i)
        if (dock->floats[i].used && nk_dock_float_window(ctx, dock, i) == win)
            return i;
    i = nk_dock_panel_of(ctx, dock, win);
    if (i == NK_DOCK_NONE || dock->panels[i].node == NK_DOCK_NONE)
        return NK_DOCK_NONE;
    return dock->nodes[dock->panels[i].node].home;
}
NK_INTERN void
nk_dock_hold(struct nk_dock *dock, enum nk_dock_grab grab, int held)
{
    dock->action = NK_DOCK_PRESSED;
    dock->grab = grab;
    dock->held = held;
}
/* The mouse went down in the title of the panel that has slid out. */
NK_INTERN void
nk_dock_press_flyout(struct nk_context *ctx, struct nk_dock *dock,
    const struct nk_window *win)
{
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    struct nk_rect title = win->bounds, pin;
    title.h = nk_dock_title_height(&ctx->style);
    if (!NK_INBOX(mouse.x, mouse.y, title.x, title.y, title.w, title.h)) return;
    pin = nk_dock_pin(title);
    if (NK_INBOX(mouse.x, mouse.y, pin.x, pin.y, pin.w, pin.h)) {
        nk_dock_toggle_pin(dock, dock->panels[dock->flyout].node);
        nk_dock_take_mouse(ctx);
    } else nk_dock_hold(dock, NK_DOCK_GRAB_FLYOUT, dock->flyout);
}
/* The mouse went down in the bar of a group. */
NK_INTERN void
nk_dock_press_bar(struct nk_context *ctx, struct nk_dock *dock, int index)
{
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    struct nk_dock_node *group = &dock->nodes[index];
    const struct nk_rect pin = nk_dock_pin(nk_dock_bar(&ctx->style, group));
    const nk_bool alone = group->home != NK_DOCK_NONE &&
        !nk_dock_is_split(dock, group->home);
    const int tab = nk_dock_tab_at(dock, index, mouse);
    int i, tabs = 0;
    if (group->home == NK_DOCK_NONE &&
        NK_INBOX(mouse.x, mouse.y, pin.x, pin.y, pin.w, pin.h)) {
        nk_dock_toggle_pin(dock, index);
        return;
    }
    if (tab != NK_DOCK_NONE && group->active != tab) {
        group->active = tab;
        dock->changed = nk_true;
    }
    for (i = group->first; i != NK_DOCK_NONE; i = dock->panels[i].next)
        tabs += dock->panels[i].present;
    if (tab != NK_DOCK_NONE && tabs > 1)
        nk_dock_hold(dock, NK_DOCK_GRAB_TAB, tab);
    else if (alone) nk_dock_hold(dock, NK_DOCK_GRAB_FLOAT, group->home);
    else nk_dock_hold(dock, NK_DOCK_GRAB_GROUP, nk_dock_shown_tab(dock, index));
}
/* The mouse went down in the area or in a floating window, but not in one of
 * the panels: bars, borders and the title are left. */
NK_INTERN void
nk_dock_press_host(struct nk_context *ctx, struct nk_dock *dock, int home)
{
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    int i;
    for (i = 0; i < dock->node_count; ++i) {
        const struct nk_dock_node *node = &dock->nodes[i];
        const struct nk_rect gap = node->splitter;
        const struct nk_rect bar = nk_dock_bar(&ctx->style, node);
        if (!node->used || !node->visible || node->home != home) continue;
        if (node->child[0] != NK_DOCK_NONE) {
            if (!NK_INBOX(mouse.x, mouse.y, gap.x, gap.y, gap.w, gap.h)) continue;
            dock->action = NK_DOCK_SPLITTING;
            dock->held = i;
            dock->grip = nk_vec2(mouse.x - gap.x, mouse.y - gap.y);
        } else {
            if (!NK_INBOX(mouse.x, mouse.y, bar.x, bar.y, bar.w, bar.h)) continue;
            nk_dock_press_bar(ctx, dock, i);
        }
        nk_dock_take_mouse(ctx);
        return;
    }
    if (home != NK_DOCK_NONE) nk_dock_hold(dock, NK_DOCK_GRAB_FLOAT, home);
}
NK_INTERN void
nk_dock_press_float(struct nk_context *ctx, struct nk_dock *dock, int index)
{
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    const struct nk_rect shown = dock->floats[index].shown;
    if (nk_dock_next_float(dock, dock->floats[index].stack) != NK_DOCK_NONE)
        dock->changed = nk_true;
    nk_dock_raise_float(dock, index);
    dock->edges = nk_dock_edges_at(dock, index, mouse);
    if (dock->edges) {
        dock->action = NK_DOCK_RESIZING;
        dock->held = index;
        dock->before = shown;
        nk_dock_take_mouse(ctx);
    } else if (dock->over == nk_dock_float_window(ctx, dock, index)) {
        nk_dock_press_host(ctx, dock, index);
    }
    if (dock->action == NK_DOCK_PRESSED && dock->grab == NK_DOCK_GRAB_FLOAT)
        dock->grip = nk_vec2(mouse.x - shown.x, mouse.y - shown.y);
}
/* Something is held: is it a click, a change of the order of tabs or the start
 * of a movement? */
NK_INTERN void
nk_dock_drag_start(struct nk_context *ctx, struct nk_dock *dock)
{
    const float limit = ctx->style.dock.drag_distance;
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    nk_bool moved = NK_ABS(mouse.x - dock->pressed.x) > limit ||
        NK_ABS(mouse.y - dock->pressed.y) > limit;
    if (dock->grab == NK_DOCK_GRAB_TAB) {
        /* inside of the bar a tab only changes its place */
        const struct nk_rect bar = nk_dock_bar(&ctx->style,
            &dock->nodes[dock->panels[dock->held].node]);
        moved = !NK_INBOX(mouse.x, mouse.y, bar.x - limit, bar.y - limit,
            bar.w + 2 * limit, bar.h + 2 * limit);
        if (!moved) nk_dock_slide_tab(dock, &ctx->style, dock->held, mouse.x);
    }
    if (!moved) return;
    if (dock->grab != NK_DOCK_GRAB_FLOAT)
        dock->held = nk_dock_undock(ctx, dock, dock->held,
            dock->grab == NK_DOCK_GRAB_GROUP);
    nk_dock_take_mouse(ctx);
    dock->action = dock->held == NK_DOCK_NONE ? NK_DOCK_IDLE : NK_DOCK_MOVING;
}
/* Gives the first part this width or height, as far as there is room. */
NK_LIB void
nk_dock_set_split(struct nk_context *ctx, struct nk_dock *dock, int index, float first)
{
    struct nk_dock_node *node = &dock->nodes[index];
    const struct nk_dock_node *a = &dock->nodes[node->child[0]];
    const struct nk_dock_node *b = &dock->nodes[node->child[1]];
    const float space = (node->stacked ? node->bounds.h : node->bounds.w) -
        ctx->style.dock.splitter_size;
    if (!a->visible || !b->visible || space < 1) return;
    first = nk_dock_divide(space, first / space,
        node->stacked ? a->min.y : a->min.x, node->stacked ? b->min.y : b->min.x);
    first = NK_CLAMP(0.0001f, first / space, 0.9999f);
    if (first != node->ratio) dock->changed = nk_true;
    node->ratio = first;
}
NK_INTERN void
nk_dock_move_splitter(struct nk_context *ctx, struct nk_dock *dock)
{
    const struct nk_dock_node *node = &dock->nodes[dock->held];
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    nk_dock_set_split(ctx, dock, dock->held, node->stacked ?
        mouse.y - dock->grip.y - node->bounds.y :
        mouse.x - dock->grip.x - node->bounds.x);
}
NK_INTERN void
nk_dock_input(struct nk_context *ctx, struct nk_dock *dock)
{
    const struct nk_mouse_button *left = &ctx->input.mouse.buttons[NK_BUTTON_LEFT];
    const struct nk_vec2 mouse = ctx->input.mouse.pos;
    /* two events in one frame: pressed and released again */
    const nk_bool pressed = left->clicked && (left->down || left->clicked > 1);
    nk_bool in_popup;
    struct nk_window *over = nk_dock_window_at(ctx, mouse, &in_popup);
    dock->over = over;
    dock->over_home = nk_dock_home_of(ctx, dock, over);
    dock->mouse_down = left->down;
    if (!left->down || pressed) dock->mouse_surface = over ? over->surface : 0;
    ctx->mouse_surface = dock->mouse_surface;

    if (dock->action == NK_DOCK_IDLE && pressed && !in_popup) {
        dock->pressed = mouse;
        if (dock->over_home != NK_DOCK_NONE)
            nk_dock_press_float(ctx, dock, dock->over_home);
        else if (!over) nk_dock_press_host(ctx, dock, NK_DOCK_NONE);
        else if (dock->flyout != NK_DOCK_NONE &&
            nk_dock_panel_of(ctx, dock, over) == dock->flyout)
            nk_dock_press_flyout(ctx, dock, over);
    }
    if (dock->action == NK_DOCK_PRESSED) nk_dock_drag_start(ctx, dock);
    if (dock->action == NK_DOCK_SPLITTING) nk_dock_move_splitter(ctx, dock);
    if (dock->action == NK_DOCK_RESIZING)
        nk_dock_resize_float(dock, &ctx->style, dock->held, mouse);
    if (dock->action == NK_DOCK_MOVING) {
        struct nk_rect *r = &dock->floats[dock->held].bounds;
        r->x = mouse.x - dock->grip.x - dock->area.x;
        r->y = mouse.y - dock->grip.y - dock->area.y;
        nk_dock_arrange_all(dock, &ctx->style);
        nk_dock_find_target(dock, &ctx->style, mouse);
        if (!left->down) nk_dock_drop(dock, &ctx->style);
    }
    if (!left->down) dock->action = NK_DOCK_IDLE;
    if (dock->action == NK_DOCK_IDLE || dock->action == NK_DOCK_PRESSED)
        nk_dock_update_flyout(ctx, dock, over);

    /* The wheel only works in the active window. nk_begin() cares for ordinary
     * windows except the last one. */
    if (over && (!left->down || pressed) && !nk_dock_mouse_rests(ctx) &&
        (over == ctx->end || (over->flags & NK_WINDOW_DOCKED))) {
        ctx->active = over;
        if (!nk_dock_has_popup(ctx, over)) over->flags &= ~(nk_flags)NK_WINDOW_ROM;
    }
}

/* ------------------------------------------------------------------- frame */

/* Bars and borders of the area or of a floating window. */
NK_INTERN void
nk_dock_draw_tree(struct nk_context *ctx, const struct nk_dock *dock, int home,
    struct nk_command_buffer *out)
{
    const struct nk_style *style = &ctx->style;
    /* tabs and borders do not light up below a window or during a drag */
    const nk_bool idle = dock->over_home == home && !dock->mouse_down &&
        (home != NK_DOCK_NONE || !dock->over) && dock->action == NK_DOCK_IDLE;
    const struct nk_vec2 mouse = idle ? ctx->input.mouse.pos :
        nk_vec2(nk_null_rect.x, nk_null_rect.y);
    int i;
    for (i = 0; i < dock->node_count; ++i) {
        const struct nk_dock_node *node = &dock->nodes[i];
        const struct nk_rect gap = node->splitter;
        nk_bool held;
        if (!node->used || !node->visible || node->home != home) continue;
        if (node->child[0] == NK_DOCK_NONE) {
            nk_fill_rect(out, node->bounds, 0, style->dock.border_color);
            nk_dock_draw_tabs(dock, style, out, i, mouse);
            continue;
        }
        held = dock->action == NK_DOCK_SPLITTING && dock->held == i;
        if (!held && !NK_INBOX(mouse.x, mouse.y, gap.x, gap.y, gap.w, gap.h)) continue;
        nk_fill_rect(out, gap, 0, held ?
            style->dock.splitter_active : style->dock.splitter_hover);
        nk_style_set_cursor(ctx, node->stacked ?
            NK_CURSOR_RESIZE_VERTICAL : NK_CURSOR_RESIZE_HORIZONTAL);
    }
}
NK_INTERN void
nk_dock_host_begin(struct nk_context *ctx, struct nk_dock *dock)
{
    const nk_flags flags = NK_WINDOW_NO_INPUT|NK_WINDOW_NO_SCROLLBAR;
    if (nk_begin(ctx, dock->name, dock->area, flags|NK_WINDOW_BACKGROUND)) {
        struct nk_command_buffer *out = nk_window_get_canvas(ctx);
        nk_push_scissor(out, dock->area);
        nk_fill_rect(out, dock->area, 0, ctx->style.dock.background);
        nk_dock_draw_tree(ctx, dock, NK_DOCK_NONE, out);
        nk_dock_draw_strips(dock, &ctx->style, out);
        nk_dock_focus_items(ctx, dock, NK_DOCK_NONE);
    }
    if (ctx->current) nk_end(ctx);
}
NK_INTERN void
nk_dock_float_begin(struct nk_context *ctx, struct nk_dock *dock, int index)
{
    const nk_flags flags = NK_WINDOW_NO_INPUT|NK_WINDOW_NO_SCROLLBAR;
    const struct nk_style_dock *look = &ctx->style.dock;
    const struct nk_rect r = dock->floats[index].shown;
    char name[NK_WINDOW_MAX_NAME];
    nk_dock_float_name(dock, index, name);
    if (nk_begin(ctx, name, r, flags|NK_DOCK_LAYER_FLOAT)) {
        struct nk_command_buffer *out = nk_window_get_canvas(ctx);
        const struct nk_rect title = nk_dock_float_title(dock, &ctx->style, index);
        const nk_bool held = dock->action == NK_DOCK_RESIZING && dock->held == index;
        nk_flags edges = held ? dock->edges : 0;
        nk_push_scissor(out, r);
        nk_fill_rect(out, r, 0, look->float_border_color);
        nk_fill_rect(out, nk_shrink_rect(r, look->float_border), 0, look->background);
        if (title.h > 0) nk_dock_draw_float_title(dock, &ctx->style, out, index);
        nk_dock_draw_tree(ctx, dock, index, out);
        if (dock->over_home == index && dock->action == NK_DOCK_IDLE &&
            !dock->mouse_down)
            edges = nk_dock_edges_at(dock, index, ctx->input.mouse.pos);
        if (edges) nk_style_set_cursor(ctx, nk_dock_edge_cursor(edges));
        nk_dock_focus_items(ctx, dock, index);
    }
    if (!ctx->current) return;
    ctx->current->surface = nk_dock_surface(dock, index);
    nk_end(ctx);
}
NK_API void
nk_dock_begin(struct nk_context *ctx, struct nk_dock *dock, const char *name,
    struct nk_rect area)
{
    nk_uint stack = 0;
    int i, len;
    NK_ASSERT(ctx);
    NK_ASSERT(dock);
    NK_ASSERT(name);
    NK_ASSERT(!ctx->current && "a dock cannot be inside of a window");
    if (!ctx || !dock || !name || ctx->current) return;

    len = nk_dock_name_length(name);
    NK_MEMCPY(dock->name, name, (nk_size)len);
    dock->name[len] = 0;
    dock->area = area;
    dock->area.w = NK_MAX(area.w, 0);
    dock->area.h = NK_MAX(area.h, 0);
    dock->current = NK_DOCK_NONE;
    dock->turns_text = ctx->turns_text;
    if (!dock->windows) dock->put_aside = nk_false; /* it is shown inside of the area */
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    if (ctx->style.font && ctx->style.font->query) dock->turns_text = nk_true;
#endif
    for (i = 0; i < dock->panel_count; ++i) {
        dock->panels[i].present = dock->panels[i].called;
        dock->panels[i].called = nk_false;
    }
    nk_dock_arrange_all(dock, &ctx->style);
    nk_dock_input(ctx, dock);
    if (ctx->focus.entered) nk_dock_focus_window(ctx, dock,
        nk_dock_home_of(ctx, dock, ctx->active));
    nk_dock_arrange_all(dock, &ctx->style);

    nk_dock_host_begin(ctx, dock);
    while ((i = nk_dock_next_float(dock, stack)) != NK_DOCK_NONE) {
        if (nk_dock_float_is_visible(dock, i)) nk_dock_float_begin(ctx, dock, i);
        stack = dock->floats[i].stack;
    }
    nk_dock_fulfil(ctx, dock);
}
NK_API void
nk_dock_end(struct nk_context *ctx, struct nk_dock *dock)
{
    struct nk_window *host;
    NK_ASSERT(ctx);
    NK_ASSERT(dock);
    if (!ctx || !dock) return;
    NK_ASSERT(dock->current == NK_DOCK_NONE &&
        "if this triggers you missed a `nk_dock_panel_end` call");

    /* new windows in the background are put at the very back */
    host = nk_window_find(ctx, dock->name);
    if (host && ctx->begin != host) {
        const nk_bool active = ctx->active == host;
        nk_remove_window(ctx, host);
        nk_insert_window(ctx, host, NK_INSERT_FRONT);
        if (active) ctx->active = host;
    }
    nk_dock_order_floats(ctx, dock);
    if (dock->action == NK_DOCK_MOVING) nk_dock_draw_guides(ctx, dock);
    dock->over = 0;
}
/* Finds out where a panel is shown. Returns nk_false if it is not visible. */
NK_INTERN nk_bool
nk_dock_locate(struct nk_context *ctx, struct nk_dock *dock, int index,
    struct nk_rect *bounds, nk_flags *flags)
{
    const struct nk_style *style = &ctx->style;
    const struct nk_dock_panel *panel = &dock->panels[index];
    const struct nk_dock_node *group;
    float bar, border;
    if (panel->node == NK_DOCK_NONE) { /* it gets a window in the next frame */
        nk_dock_float_panel(dock, index);
        return nk_false;
    }
    if (index == dock->flyout) {
        *bounds = nk_dock_flyout_bounds(dock, style);
        *flags |= NK_WINDOW_TITLE|NK_WINDOW_BORDER;
        return bounds->w > nk_dock_title_height(style) &&
            bounds->h > nk_dock_title_height(style);
    }
    group = &dock->nodes[panel->node];
    if (!group->visible || nk_dock_shown_tab(dock, panel->node) != index)
        return nk_false;
    bar = nk_dock_bar(style, group).h;
    border = style->dock.border;
    *bounds = group->bounds;
    bounds->x += border;
    bounds->y += bar;
    bounds->w -= 2 * border;
    bounds->h -= bar + border;
    *flags |= group->home == NK_DOCK_NONE ? NK_DOCK_LAYER_AREA : NK_DOCK_LAYER_FLOAT;
    return bounds->w > 0 && bounds->h > 0;
}
NK_API nk_bool
nk_dock_panel_begin(struct nk_context *ctx, struct nk_dock *dock,
    const char *name, nk_flags flags)
{
    const struct nk_mouse *mouse;
    struct nk_window *win;
    struct nk_rect bounds;
    nk_bool visible, blocked = nk_false;
    int index, home;
    NK_ASSERT(ctx);
    NK_ASSERT(dock);
    NK_ASSERT(name);
    if (!ctx || !dock || !name) return nk_false;
    NK_ASSERT(!ctx->current && dock->current == NK_DOCK_NONE &&
        "if this triggers you missed a `nk_dock_panel_end` call");
    if (ctx->current) return nk_false;

    index = nk_dock_get_panel(dock, name);
    if (index == NK_DOCK_NONE) return nk_false;
    dock->current = index;
    dock->panels[index].called = nk_true;
    name = dock->panels[index].name; /* perhaps shorter */
    win = nk_window_find(ctx, name);

    flags &= NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_SCROLL_AUTO_HIDE|NK_WINDOW_NO_INPUT;
    if (!nk_dock_locate(ctx, dock, index, &bounds, &flags)) {
        if (win) nk_dock_keep_window(ctx, win);
        return nk_false;
    }
    home = dock->nodes[dock->panels[index].node].home;
    if (flags & NK_WINDOW_DOCKED) {
        /* no input if another window lies between panel and mouse, but a
         * widget that is held keeps it */
        mouse = &ctx->input.mouse;
        if (dock->action == NK_DOCK_MOVING || dock->action == NK_DOCK_SPLITTING ||
            dock->action == NK_DOCK_RESIZING || (dock->over && dock->over != win &&
            (!dock->mouse_down || mouse->buttons[NK_BUTTON_LEFT].clicked) &&
            NK_INBOX(mouse->pos.x, mouse->pos.y, bounds.x, bounds.y, bounds.w, bounds.h)))
            blocked = nk_true;
        /* the button went down on a menu above the panel: it is not for the panel, even
         * if the menu has closed since */
        if (win && dock->mouse_down && nk_is_behind_popup(ctx, win)) blocked = nk_true;
    }
    if (win) {
        const nk_bool raise = index == dock->flyout && dock->raise;
        nk_dock_set_layer(ctx, win, flags & NK_DOCK_LAYER_AREA, raise);
        if ((flags & NK_WINDOW_DOCKED) && !nk_dock_has_popup(ctx, win))
            win->flags &= ~(nk_flags)NK_WINDOW_ROM;
        win->bounds = bounds;
    }
    /* somebody types there while the mouse lies elsewhere */
    if (win && win == ctx->active && nk_dock_mouse_rests(ctx) &&
        (win->edit.active || win->property.state)) blocked = nk_false;
    /* closed to the mouse, but the keyboard may work there */
    ctx->focus.anyway = blocked && !(flags & NK_WINDOW_NO_INPUT) &&
        !(win && nk_dock_has_popup(ctx, win));
    if (blocked) flags |= NK_WINDOW_NOT_INTERACTIVE;
    if (index == dock->flyout) dock->raise = nk_false;
    if (home != NK_DOCK_NONE && dock->windows) {
        /* popups may leave the window, but not the screen */
        dock->display = ctx->display_bounds;
        ctx->display_bounds = dock->screen;
        dock->in_window = nk_true;
    }
    visible = nk_begin(ctx, name, bounds, flags);
    if (ctx->current) ctx->current->surface = nk_dock_surface(dock, home);
    if (visible) nk_dock_enter_panel(ctx, dock);
    if (visible && index == dock->flyout) {
        const struct nk_vec2 pos = ctx->input.mouse.pos;
        struct nk_command_buffer *out = &ctx->current->buffer;
        struct nk_rect pin = bounds;
        pin.h = nk_dock_title_height(&ctx->style);
        pin = nk_dock_pin(pin);
        nk_push_scissor(out, bounds);
        nk_dock_draw_pin(out, pin, nk_true,
            NK_INBOX(pos.x, pos.y, pin.x, pin.y, pin.w, pin.h) ?
            ctx->style.dock.pin_hover : ctx->style.dock.pin_normal);
        nk_push_scissor(out, ctx->current->layout->clip);
    }
    return visible;
}
NK_API void
nk_dock_panel_end(struct nk_context *ctx, struct nk_dock *dock)
{
    nk_bool unpin = nk_false;
    NK_ASSERT(ctx);
    NK_ASSERT(dock);
    if (!ctx || !dock) return;
    if (ctx->current && ctx->current->layout && dock->current == dock->flyout)
        unpin = nk_dock_flyout_pressed(ctx, dock);
    if (ctx->current) nk_end(ctx);
    ctx->focus.anyway = nk_false;
    if (unpin) nk_dock_toggle_pin(dock, dock->panels[dock->current].node);
    if (dock->in_window) ctx->display_bounds = dock->display;
    dock->in_window = nk_false;
    dock->current = NK_DOCK_NONE;
}
NK_API nk_bool
nk_dock_has_changed(struct nk_dock *dock)
{
    NK_ASSERT(dock);
    if (!dock || !dock->changed) return nk_false;
    if (dock->action != NK_DOCK_IDLE || dock->mouse_down) return nk_false;
    dock->changed = nk_false;
    return nk_true;
}
