#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          DOCK DRAGGING
 *
 * While a floating window follows the mouse: the guides that show where it can
 * be docked and the preview of that place.
 * ===============================================================*/

/* ------------------------------------------------------------------ guides */

/* The group of tabs under the mouse, below the window that is moved. */
NK_INTERN int
nk_dock_group_at(const struct nk_dock *dock, struct nk_vec2 pos)
{
    const int moved = dock->action == NK_DOCK_MOVING ? dock->held : NK_DOCK_NONE;
    int i, home = NK_DOCK_NONE;
    for (i = 0; i < dock->float_count; ++i) {
        const struct nk_dock_float *window = &dock->floats[i];
        const struct nk_rect r = window->shown;
        if (i == moved || !nk_dock_float_is_visible(dock, i) ||
            !NK_INBOX(pos.x, pos.y, r.x, r.y, r.w, r.h)) continue;
        if (home == NK_DOCK_NONE || window->stack > dock->floats[home].stack)
            home = i;
    }
    for (i = 0; i < dock->node_count; ++i) {
        const struct nk_dock_node *node = &dock->nodes[i];
        if (node->used && node->visible && node->home == home &&
            node->child[0] == NK_DOCK_NONE &&
            NK_INBOX(pos.x, pos.y, node->bounds.x, node->bounds.y,
                node->bounds.w, node->bounds.h)) return i;
    }
    return NK_DOCK_NONE;
}
NK_INTERN nk_bool
nk_dock_is_empty(const struct nk_dock *dock)
{
    return dock->root == NK_DOCK_NONE || !dock->nodes[dock->root].visible;
}
/* A guide of the cross in the middle of a group. */
NK_INTERN struct nk_rect
nk_dock_cross_guide(const struct nk_dock *dock, const struct nk_style *style,
    int group, enum nk_dock_side side)
{
    const float size = style->dock.guide_size;
    const float step = size + style->dock.guide_spacing;
    const struct nk_rect in = dock->nodes[group].bounds;
    const int home = dock->nodes[group].home;
    const struct nk_rect all = home == NK_DOCK_NONE ?
        dock->inner : dock->floats[home].shown;
    const float reach = step + size / 2;
    /* in a small group at the border the cross must not stick out */
    float x = NK_CLAMP(all.x + reach, in.x + in.w / 2, all.x + all.w - reach);
    float y = NK_CLAMP(all.y + reach, in.y + in.h / 2, all.y + all.h - reach);
    if (side == NK_DOCK_LEFT) x -= step;
    if (side == NK_DOCK_RIGHT) x += step;
    if (side == NK_DOCK_TOP) y -= step;
    if (side == NK_DOCK_BOTTOM) y += step;
    return nk_rect((float)(int)(x - size / 2), (float)(int)(y - size / 2), size, size);
}
/* A guide at the border of the whole area, or in its middle if it is empty. */
NK_INTERN struct nk_rect
nk_dock_edge_guide(const struct nk_dock *dock, const struct nk_style *style,
    enum nk_dock_side side)
{
    const float size = style->dock.guide_size;
    const float gap = 2 * style->dock.guide_spacing;
    const struct nk_rect all = dock->inner;
    float x = all.x + (all.w - size) / 2, y = all.y + (all.h - size) / 2;
    if (side == NK_DOCK_LEFT) x = all.x + gap;
    if (side == NK_DOCK_RIGHT) x = all.x + all.w - gap - size;
    if (side == NK_DOCK_TOP) y = all.y + gap;
    if (side == NK_DOCK_BOTTOM) y = all.y + all.h - gap - size;
    return nk_rect((float)(int)x, (float)(int)y, size, size);
}
NK_INTERN nk_bool
nk_dock_has_edge_guide(const struct nk_dock *dock, enum nk_dock_side side)
{
    return nk_dock_is_empty(dock) == (side == NK_DOCK_CENTER);
}
/* Finds the guide under the mouse. */
NK_LIB void
nk_dock_find_target(struct nk_dock *dock, const struct nk_style *style,
    struct nk_vec2 mouse)
{
    const int group = nk_dock_group_at(dock, mouse);
    int i;
    dock->has_target = nk_false;
    for (i = 0; i < 10 && !dock->has_target; ++i) {
        const enum nk_dock_side side = (enum nk_dock_side)(i % 5);
        const nk_bool cross = i < 5;
        struct nk_rect r;
        if (cross ? group == NK_DOCK_NONE : !nk_dock_has_edge_guide(dock, side))
            continue;
        r = cross ? nk_dock_cross_guide(dock, style, group, side) :
            nk_dock_edge_guide(dock, style, side);
        if (!NK_INBOX(mouse.x, mouse.y, r.x, r.y, r.w, r.h)) continue;
        dock->has_target = nk_true;
        dock->target = cross ? group : NK_DOCK_NONE;
        dock->target_side = side;
    }
}
NK_INTERN float
nk_dock_target_share(const struct nk_dock *dock, const struct nk_style *style)
{
    return dock->target == NK_DOCK_NONE ? style->dock.edge_share : 0.5f;
}
/* Ends the movement: docks the window with all its panels if the mouse is on a
 * guide. */
NK_LIB void
nk_dock_drop(struct nk_dock *dock, const struct nk_style *style)
{
    if (dock->has_target && nk_dock_reserve_nodes(dock, 1)) {
        const int tree = dock->floats[dock->held].root;
        nk_dock_unlink_node(dock, tree);
        nk_dock_attach(dock, tree, dock->target, dock->target_side,
            nk_dock_target_share(dock, style));
    }
    dock->has_target = nk_false;
    dock->changed = nk_true;
}

/* ----------------------------------------------------------------- drawing */

NK_INTERN void
nk_dock_draw_guide(struct nk_command_buffer *out, const struct nk_style *style,
    struct nk_rect r, enum nk_dock_side side, nk_bool hovered)
{
    NK_STORAGE const enum nk_symbol_type arrows[] = {
        NK_SYMBOL_TRIANGLE_LEFT, NK_SYMBOL_TRIANGLE_RIGHT,
        NK_SYMBOL_TRIANGLE_UP, NK_SYMBOL_TRIANGLE_DOWN};
    const struct nk_style_dock *look = &style->dock;
    const struct nk_color back = hovered ? look->guide_hover : look->guide_normal;
    const struct nk_color front = hovered ? look->guide_normal : look->guide_symbol;
    const float unit = r.w / 8;
    struct nk_rect bar, arrow;
    nk_fill_rect(out, r, look->guide_rounding, back);
    nk_stroke_rect(out, r, look->guide_rounding, 1, look->guide_border);
    if (side == NK_DOCK_CENTER) { /* a window with two tabs */
        const struct nk_rect body = nk_rect(r.x + 2*unit, r.y + 3*unit, 4*unit, 3*unit);
        nk_soft_rect(out, nk_rect(body.x, body.y - unit, 1.8f*unit, 1.5f*unit), 2, front);
        nk_soft_rect(out, nk_rect(body.x + 2.1f*unit, body.y - unit, 1.8f*unit, 0.7f*unit),
            1, front);
        nk_soft_rect(out, body, 2, front);
        return;
    }
    /* the border and an arrow that points to it */
    bar = nk_rect(r.x + 1.5f*unit, r.y + 1.5f*unit, 5*unit, 5*unit);
    arrow = nk_rect(r.x + 2.75f*unit, r.y + 2.75f*unit, 2.5f*unit, 2.5f*unit);
    if (nk_dock_is_upright(side)) {
        if (side == NK_DOCK_RIGHT) bar.x += 4*unit;
        bar.w = unit;
    } else {
        if (side == NK_DOCK_BOTTOM) bar.y += 4*unit;
        bar.h = unit;
    }
    nk_soft_rect(out, bar, unit / 2, front);
    nk_draw_symbol(out, arrows[side], arrow, back, front, 1, style->font);
}
/* Draws above all windows. */
NK_LIB void
nk_dock_draw_guides(struct nk_context *ctx, const struct nk_dock *dock)
{
    const struct nk_style *style = &ctx->style;
    const int group = nk_dock_group_at(dock, ctx->input.mouse.pos);
    struct nk_command_buffer *out = &ctx->overlay;
    int i;
    nk_command_buffer_init(out, &ctx->memory, NK_CLIPPING_OFF);
    nk_start_buffer(ctx, out);
    nk_push_scissor(out, dock->windows ? nk_null_rect : dock->area);
    if (dock->has_target) {
        const int node = dock->target != NK_DOCK_NONE ? dock->target : dock->root;
        struct nk_rect r = dock->inner;
        if (dock->target != NK_DOCK_NONE || !nk_dock_is_empty(dock))
            r = nk_dock_cut(style, dock->nodes[node].bounds, dock->nodes[node].min,
                dock->target_side, nk_dock_target_share(dock, style));
        nk_fill_rect(out, r, 0, style->dock.preview);
        nk_stroke_rect(out, r, 0, 2, style->dock.preview_border);
    }
    /* the cross lies above the guides of the area */
    for (i = 0; i < 10; ++i) {
        const enum nk_dock_side side = (enum nk_dock_side)(i % 5);
        const nk_bool cross = i >= 5;
        if (cross ? group == NK_DOCK_NONE : !nk_dock_has_edge_guide(dock, side))
            continue;
        nk_dock_draw_guide(out, style, cross ?
            nk_dock_cross_guide(dock, style, group, side) :
            nk_dock_edge_guide(dock, style, side), side,
            dock->has_target && dock->target_side == side &&
            dock->target == (cross ? group : NK_DOCK_NONE));
    }
    nk_push_scissor(out, nk_null_rect);
    nk_finish_buffer(ctx, out);
}
