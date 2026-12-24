#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                     FOCUS: WHERE IT MOVES TO
 *
 * Every element is looked at while it is built, at the end of the window the
 * best one gets the focus.
 * ===============================================================*/
/* How far apart two stretches are, 0 if they overlap. */
NK_INTERN float
nk_focus_gap(float a, float a_size, float b, float b_size)
{
    if (b >= a + a_size) return b - (a + a_size);
    if (a >= b + b_size) return a - (b + b_size);
    return 0;
}
/* The less the better, below 0: not on that side at all. */
NK_INTERN float
nk_focus_distance(struct nk_rect from, struct nk_rect to, enum nk_focus_move move)
{
    const nk_bool upright = move == NK_FOCUS_UP || move == NK_FOCUS_DOWN;
    const nk_bool ahead = move == NK_FOCUS_DOWN || move == NK_FOCUS_RIGHT;
    float along, across, middle;
    if (!upright) { /* turned, so that one calculation is enough */
        from = nk_rect(from.y, from.x, from.h, from.w);
        to = nk_rect(to.y, to.x, to.h, to.w);
    }
    along = (to.y + to.h * 0.5f) - (from.y + from.h * 0.5f);
    if (!ahead) along = -along;
    /* beside it does not count as above or below */
    if (along < 1.0f || along < NK_MIN(from.h, to.h) * 0.5f) return -1;
    along = nk_focus_gap(from.y, from.h, to.y, to.h);
    across = nk_focus_gap(from.x, from.w, to.x, to.w);
    /* the end of a row is the end, not the way into the next one */
    if (!upright && nk_focus_gap(from.x, from.w, to.x, to.w) > 0) return -1;
    middle = (to.x + to.w * 0.5f) - (from.x + from.w * 0.5f);
    return along + 2.0f * across + 0.01f * NK_ABS(middle);
}
NK_LIB void
nk_focus_consider(struct nk_context *ctx, struct nk_window *win,
    const struct nk_focus_target *item, nk_bool visible, nk_bool usable, nk_bool mine)
{
    struct nk_focus *f = &ctx->focus;
    const struct nk_window_focus *w = &win->focus;
    if (f->move == NK_FOCUS_STAY) return;
    if (f->searching != win) {
        f->searching = win;
        f->first.id = f->last.id = f->before.id = f->after.id = f->best.id = 0;
        f->passed = f->best_fixed = nk_false;
    }
    if (mine) f->passed = nk_true;
    if (!usable) return;
    if (!f->first.id) f->first = *item;
    f->last = *item;
    if (!f->passed) f->before = *item;
    else if (!mine && !f->after.id) f->after = *item;

    if (f->move == NK_FOCUS_NEXT || f->move == NK_FOCUS_PREVIOUS || mine) return;
    /* a title is only the next one if nothing else lies on the way */
    if (f->fixed && f->best.id && !f->best_fixed) return;
    if (f->fixed && f->move == NK_FOCUS_UP && win->layout->offset_y &&
        *win->layout->offset_y) return; /* first scroll up to it */
    if (!w->bounds.w) {
        if (visible && !f->best.id) f->best = *item;
    } else if (visible || win->layout->own_scope == w->panel) {
        /* what is scrolled away in another group only seems to be there */
        const float score = nk_focus_distance(w->bounds, item->bounds, f->move);
        if (score >= 0 && (!f->best.id || score < f->best_score)) {
            f->best = *item;
            f->best_score = score;
            f->best_fixed = f->fixed;
        }
    }
}
/* A list has more rows in this direction, but they are not built yet. */
NK_INTERN nk_bool
nk_focus_scroll_list(struct nk_focus *f, struct nk_window_focus *w, enum nk_focus_move move)
{
    int offset, first;
    if (!f->list_offset || (move != NK_FOCUS_UP && move != NK_FOCUS_DOWN) ||
        (f->best.id && f->best.panel == w->panel)) return nk_false;
    offset = (int)*f->list_offset;
    if (move == NK_FOCUS_UP ? offset <= 0 : offset >= f->list_end) return nk_false;
    first = offset / f->list_row;
    offset += move == NK_FOCUS_UP ? -f->list_row : f->list_row;
    offset = NK_MAX(0, NK_MIN(offset, f->list_end));
    *f->list_offset = (nk_uint)offset;
    /* where the element will be: the search compares with that */
    w->bounds.y += (float)((first - offset / f->list_row) * f->list_row);
    w->again = move;
    return nk_true;
}
/* At the end of a window or popup. */
NK_LIB void
nk_focus_finish_move(struct nk_context *ctx, struct nk_window *win)
{
    struct nk_focus *f = &ctx->focus;
    struct nk_window_focus *w = &win->focus;
    const struct nk_focus_target *to = &f->best;
    const enum nk_focus_move move = f->move;
    if (move == NK_FOCUS_STAY || f->searching != win) return;
    f->move = NK_FOCUS_STAY;
    f->searching = 0;
    if (nk_focus_scroll_list(f, w, move)) return;
    if (move == NK_FOCUS_NEXT) to = f->after.id ? &f->after : &f->first;
    if (move == NK_FOCUS_PREVIOUS)
        to = (f->passed && f->before.id) ? &f->before : &f->last;
    if (!to->id) {
        if (move == NK_FOCUS_UP) w->scroll = -1;
        if (move == NK_FOCUS_DOWN) w->scroll = 1;
        return;
    }
    nk_item_pick(&w->item, to->id, to->order, to->named);
    w->bounds = to->bounds;
    w->reveal = nk_true;
    w->adjust = nk_false;
    w->begin = move == NK_FOCUS_NEXT || move == NK_FOCUS_PREVIOUS;
}
NK_INTERN float
nk_focus_shift(float start, float size, float from, float length)
{
    if (size > length || start < from) return start - from;
    if (start + size > from + length) return start + size - (from + length);
    return 0;
}
NK_INTERN void
nk_focus_scroll_down(struct nk_panel *layout, float by)
{
    if (layout->list.row_height) layout->list.scroll_by += by;
    else *layout->offset_y = (nk_uint)NK_MAX(0.0f, (float)*layout->offset_y + by);
}
/* Scrolls the group of the element, then the group around that one and so on. */
NK_LIB void
nk_focus_reveal(struct nk_panel *layout, struct nk_rect bounds)
{
    const float margin = 4;
    bounds.y -= margin;
    bounds.h += 2 * margin;
    for (; layout; layout = layout->parent) {
        const struct nk_rect area = layout->bounds;
        if (!(layout->flags & NK_WINDOW_NO_SCROLLBAR) && layout->offset_y) {
            const float x = nk_focus_shift(bounds.x, bounds.w, area.x, area.w);
            const float y = nk_focus_shift(bounds.y, bounds.h, area.y, area.h);
            if (bounds.w <= area.w) {
                *layout->offset_x = (nk_uint)NK_MAX(0.0f, (float)*layout->offset_x + x);
                bounds.x -= x;
            }
            nk_focus_scroll_down(layout, y);
            bounds.y -= y;
        }
        if (layout->type != NK_PANEL_GROUP) break;
    }
}
NK_LIB void
nk_focus_scroll(struct nk_panel *layout, float by)
{
    while (layout->type == NK_PANEL_GROUP && layout->parent &&
        layout->flags & NK_WINDOW_NO_SCROLLBAR) layout = layout->parent;
    if (!(layout->flags & NK_WINDOW_NO_SCROLLBAR) && layout->offset_y)
        nk_focus_scroll_down(layout, by);
}
