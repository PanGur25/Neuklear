#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                      DOCK WITHOUT A MOUSE
 *
 * The windows behind the panels take no input from the mouse, but tabs, pins and
 * borders can have the focus there. What they are asked for changes the tree, so it
 * is done after all of them were drawn.
 * ===============================================================*/
#define NK_DOCK_STEP 10.0f /* of a border, in pixels */

/* The mouse lies still while the keyboard is used: it decides nothing. */
NK_LIB nk_bool
nk_dock_mouse_rests(const struct nk_context *ctx)
{
    return ctx->focus.shown && !nk_input_is_mouse_moved(&ctx->input);
}
NK_INTERN void
nk_dock_wish(struct nk_dock *dock, enum nk_dock_wish wish, int index)
{
    dock->wish = wish;
    dock->wished = index;
}
NK_INTERN void
nk_dock_focus_group(struct nk_context *ctx, struct nk_dock *dock, int index)
{
    const struct nk_dock_node *group = &dock->nodes[index];
    const struct nk_rect clip = ctx->current->bounds;
    const struct nk_dock_panel *panel;
    int i;
    if (!group->visible && !group->hidden) return;
    for (i = group->first; i != NK_DOCK_NONE; i = panel->next) {
        panel = &dock->panels[i];
        if (!panel->present || !(panel->tab.w > 0)) continue;
        if (nk_focus_fixed_item(ctx, nk_item_data(ctx, panel->name,
            nk_strlen(panel->name)), panel->tab, clip))
            nk_dock_wish(dock, group->hidden ?
                NK_DOCK_WISH_FLYOUT : NK_DOCK_WISH_TAB, i);
    }
    if (group->hidden || group->home != NK_DOCK_NONE) return;
    nk_id_push_int(ctx, index);
    if (nk_focus_fixed_item(ctx, nk_item_data(ctx, "#pin", 4),
        nk_dock_pin(nk_dock_bar(&ctx->style, group)), clip))
        nk_dock_wish(dock, NK_DOCK_WISH_PIN, index);
    nk_id_pop(ctx);
}
NK_INTERN void
nk_dock_focus_node(struct nk_context *ctx, struct nk_dock *dock, int index)
{
    const struct nk_dock_node *node = &dock->nodes[index];
    int x, y;
    nk_bool pressed;
    if (node->child[0] == NK_DOCK_NONE) {
        nk_dock_focus_group(ctx, dock, index);
        return;
    }
    nk_dock_focus_node(ctx, dock, node->child[0]);
    if (node->visible && dock->nodes[node->child[0]].visible &&
        dock->nodes[node->child[1]].visible)
    {
        nk_id_push_int(ctx, index);
        pressed = nk_focus_fixed_item(ctx, nk_item_data(ctx, "#border", 7),
            node->splitter, ctx->current->bounds);
        nk_id_pop(ctx);
        nk_focus_adjust(ctx, pressed, &x, &y);
        if (node->stacked) x = y;
        if (x) {
            nk_dock_wish(dock, NK_DOCK_WISH_SPLIT, index);
            dock->wished_step = (float)x * NK_DOCK_STEP;
        }
    }
    nk_dock_focus_node(ctx, dock, node->child[1]);
}
/* Offers everything in the current window: the area or a floating window. */
NK_LIB void
nk_dock_focus_items(struct nk_context *ctx, struct nk_dock *dock, int home)
{
    const int root = home == NK_DOCK_NONE ? dock->root : dock->floats[home].root;
    struct nk_window_focus *w = &ctx->current->focus;
    ctx->focus.anyway = nk_true;
    if (root != NK_DOCK_NONE) nk_dock_focus_node(ctx, dock, root);
    ctx->focus.anyway = nk_false;
    w->host = w->item.count > 0;
}
NK_LIB void
nk_dock_fulfil(struct nk_context *ctx, struct nk_dock *dock)
{
    const enum nk_dock_wish wish = dock->wish;
    const int index = dock->wished;
    struct nk_dock_node *node;
    dock->wish = NK_DOCK_WISH_NONE;
    switch (wish) {
    default:
    case NK_DOCK_WISH_NONE: return;
    case NK_DOCK_WISH_TAB:
        node = &dock->nodes[dock->panels[index].node];
        if (nk_dock_shown_tab(dock, dock->panels[index].node) == index)
            dock->enter = index;
        else {
            node->active = index;
            dock->changed = nk_true;
        }
        break;
    case NK_DOCK_WISH_PIN:
        nk_dock_toggle_pin(dock, index);
        break;
    case NK_DOCK_WISH_FLYOUT:
        dock->enter = index;
        if (dock->flyout == index) break;
        dock->flyout = index;
        dock->nodes[dock->panels[index].node].active = index;
        dock->slide = dock->away = 0;
        dock->raise = nk_true;
        break;
    case NK_DOCK_WISH_SPLIT:
        node = &dock->nodes[index];
        nk_dock_set_split(ctx, dock, index, dock->wished_step + (node->stacked ?
            node->splitter.y - node->bounds.y : node->splitter.x - node->bounds.x));
        break;
    }
}
/* The keyboard went to another window: a floating one comes to the top. */
NK_LIB void
nk_dock_focus_window(struct nk_context *ctx, struct nk_dock *dock, int home)
{
    ctx->focus.entered = nk_false;
    if (home == NK_DOCK_NONE) return;
    if (nk_dock_next_float(dock, dock->floats[home].stack) != NK_DOCK_NONE)
        dock->changed = nk_true;
    nk_dock_raise_float(dock, home);
}
/* The current panel is the one the keyboard was sent to. */
NK_LIB void
nk_dock_enter_panel(struct nk_context *ctx, struct nk_dock *dock)
{
    if (dock->current != dock->enter) return;
    dock->enter = NK_DOCK_NONE;
    ctx->active = ctx->current;
    nk_focus_forget(ctx); /* the key was meant for the tab */
}
/* Back to the tab at the edge. */
NK_LIB void
nk_dock_leave_flyout(struct nk_context *ctx, struct nk_dock *dock)
{
    struct nk_window *host = nk_window_find(ctx, dock->name);
    dock->flyout = NK_DOCK_NONE;
    if (host) ctx->active = host;
}
/* What can be done with the panel that has slid out. Returns whether its pin was
 * pressed. */
NK_LIB nk_bool
nk_dock_flyout_pressed(struct nk_context *ctx, struct nk_dock *dock)
{
    struct nk_rect title = ctx->current->bounds;
    title.h = nk_dock_title_height(&ctx->style);
    if (nk_focus_fixed_item(ctx, nk_item_data(ctx, "#pin", 4), nk_dock_pin(title),
        ctx->current->bounds)) return nk_true;
    /* fields, lists and menus have had their turn */
    if (ctx->active == ctx->current && ctx->focus.shown && ctx->focus.cancel) {
        ctx->focus.cancel = nk_false;
        nk_dock_leave_flyout(ctx, dock);
    }
    return nk_false;
}
