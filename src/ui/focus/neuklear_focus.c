#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                              FOCUS
 *
 * ===============================================================*/
NK_API void
nk_focus_enable(struct nk_context *ctx, nk_bool on)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    ctx->focus.off = !on;
    if (on) return;
    ctx->focus.shown = nk_false;
    nk_focus_forget(ctx);
}
NK_API nk_bool
nk_focus_is_shown(const struct nk_context *ctx)
{
    NK_ASSERT(ctx);
    return ctx ? ctx->focus.shown : nk_false;
}
NK_API nk_bool
nk_widget_has_focus(const struct nk_context *ctx)
{
    NK_ASSERT(ctx);
    return ctx ? ctx->focus.here : nk_false;
}
NK_API void
nk_focus_set(struct nk_context *ctx, nk_hash id)
{
    struct nk_window_focus *w;
    NK_ASSERT(ctx);
    NK_ASSERT(ctx->current);
    if (!ctx || !ctx->current) return;
    w = &ctx->current->focus;
    nk_item_pick(&w->item, id, 0, nk_true);
    w->item.fresh = nk_false; /* its place is not known, the first one counts */
    w->item.nth = 0;
    w->reveal = nk_true;
    w->adjust = nk_false;
}
NK_API void
nk_focus_default(struct nk_context *ctx, nk_hash id)
{
    NK_ASSERT(ctx);
    NK_ASSERT(ctx->current);
    if (!ctx || !ctx->current) return;
    ctx->current->focus.enter = id;
}
NK_API nk_bool
nk_focus_widget(struct nk_context *ctx, const char *name, struct nk_rect bounds,
    enum nk_widget_layout_states state)
{
    NK_ASSERT(ctx);
    NK_ASSERT(name);
    NK_ASSERT(ctx->current);
    NK_ASSERT(ctx->current->layout);
    if (!ctx || !name || !ctx->current || !ctx->current->layout) return nk_false;
    return nk_focus_item(ctx, nk_item_data(ctx, name, nk_strlen(name)), bounds, state);
}
/* The window that can become the active one, also for its popup. */
NK_LIB const struct nk_window*
nk_focus_root(const struct nk_window *win)
{
    while (win->parent) win = win->parent;
    return win;
}
/* Whether a value that is being changed or an open popup comes before the window. */
NK_LIB nk_bool
nk_focus_is_covered(const struct nk_context *ctx, const struct nk_window *win)
{
    const struct nk_popup_state *popup = &win->popup;
    if (win->focus.adjust) return nk_true;
    return popup->win && popup->active && popup->type != NK_PANEL_TOOLTIP &&
        popup->win->seq + 1 >= ctx->seq;
}
/* Whether Enter without a frame is meant for this element. */
NK_INTERN nk_bool
nk_focus_confirms(struct nk_context *ctx, nk_hash id, struct nk_rect bounds,
    enum nk_widget_layout_states state)
{
    const struct nk_window *win = ctx->current;
    if (!ctx->focus.confirm || !id || id != win->focus.enter ||
        state == NK_WIDGET_DISABLED || nk_focus_is_covered(ctx, win)) return nk_false;
    ctx->focus.confirm = nk_false;
    if (state != NK_WIDGET_INVALID) return nk_true;
    nk_focus_reveal(win->layout, bounds); /* nobody should press what they do not see */
    return nk_false;
}
/* Every element that can be used without a mouse passes here once per frame, also
 * those that are scrolled away. Returns true if it is pressed. */
NK_LIB nk_bool
nk_focus_item(struct nk_context *ctx, nk_hash id, struct nk_rect bounds,
    enum nk_widget_layout_states state)
{
    struct nk_window *win = ctx->current;
    struct nk_panel *layout = win->layout;
    struct nk_window_focus *w = &win->focus;
    struct nk_focus *f = &ctx->focus;
    struct nk_focus_target item;
    const nk_bool usable = state != NK_WIDGET_DISABLED;
    const nk_bool visible = state != NK_WIDGET_INVALID;
    nk_bool mine, confirmed;

    item.id = id;
    item.order = w->item.count;
    item.named = ctx->item_named;
    item.bounds = bounds;
    item.panel = layout->own_scope;
    mine = nk_item_find(&w->item, id);
    f->here = nk_false;
    if ((layout->flags & (nk_flags)NK_WINDOW_NOT_INTERACTIVE && !f->anyway) ||
        nk_focus_root(win) != ctx->active) return nk_false;
    confirmed = nk_focus_confirms(ctx, id, bounds, state);

    if ((state == NK_WIDGET_VALID &&
        nk_input_is_mouse_pressed(&ctx->input, NK_BUTTON_LEFT)) ||
        /* the first one, if the keyboard came into a window without a focus */
        (f->shown && usable && visible && !w->item.id && !w->bounds.w &&
        f->move == NK_FOCUS_STAY))
    {
        nk_item_pick(&w->item, id, item.order, item.named);
        w->adjust = nk_false;
        w->begin = nk_false; /* that was meant for the element before */
        mine = nk_true;
    }
    nk_focus_consider(ctx, win, &item, visible, usable, mine);
    if (!mine) return confirmed;

    f->here = nk_true;
    w->bounds = bounds;
    w->panel = layout->own_scope;
    f->list_offset = layout->list.row_height ? layout->offset_y : 0;
    f->list_row = layout->list.row_height;
    f->list_end = layout->list.total_height - (int)layout->bounds.h;
    if (f->press && usable && !visible) {
        /* nobody should press what they do not see */
        f->press = nk_false;
        w->reveal = nk_true;
    }
    if (f->fixed) w->scroll = 0;
    else if (w->reveal) nk_focus_reveal(layout, bounds);
    else if (w->scroll)
        nk_focus_scroll(layout, (float)w->scroll * 3 * ctx->style.font->height);
    w->reveal = nk_false;
    w->scroll = 0;
    if (f->shown && visible) {
        w->draw = nk_true;
        w->inside = f->fixed;
        w->clip = layout->clip;
    }
    if (!f->press || !usable) return confirmed;
    f->press = nk_false;
    return nk_true;
}
/* For buttons in a title and the like: they do not scroll and lie outside of what
 * the others are cut off at. */
NK_LIB nk_bool
nk_focus_fixed_item(struct nk_context *ctx, nk_hash id, struct nk_rect bounds,
    struct nk_rect clip)
{
    struct nk_panel *layout = ctx->current->layout;
    const struct nk_rect old_clip = layout->clip;
    nk_bool pressed;
    layout->clip = clip;
    layout->own_scope++; /* another area than the content */
    ctx->focus.fixed = nk_true;
    pressed = nk_focus_item(ctx, id, bounds, NK_WIDGET_ROM);
    ctx->focus.fixed = nk_false;
    layout->own_scope--;
    layout->clip = old_clip;
    return pressed;
}
NK_API nk_bool
nk_focus_adjust(struct nk_context *ctx, nk_bool pressed, int *x, int *y)
{
    struct nk_focus *f;
    struct nk_window_focus *w;
    NK_ASSERT(ctx);
    NK_ASSERT(x);
    NK_ASSERT(y);
    NK_ASSERT(ctx->current);
    if (!ctx || !x || !y || !ctx->current) return nk_false;
    f = &ctx->focus;
    w = &ctx->current->focus;
    *x = *y = 0;
    if (!f->here) return nk_false;
    if (pressed) w->adjust = !w->adjust;
    if (!w->adjust) return nk_false;
    if (f->cancel || !f->shown) {
        f->cancel = w->adjust = nk_false;
        return nk_false;
    }
    switch (f->move) {
    case NK_FOCUS_LEFT: *x = -1; break;
    case NK_FOCUS_RIGHT: *x = 1; break;
    case NK_FOCUS_UP: *y = -1; break;
    case NK_FOCUS_DOWN: *y = 1; break;
    default: return nk_true; /* Tab goes on */
    }
    f->move = NK_FOCUS_STAY;
    f->searching = 0;
    return nk_true;
}
/* For elements with a value: how many steps the last one has to go, -1, 0 or 1. */
NK_LIB int
nk_focus_step(struct nk_context *ctx)
{
    struct nk_focus *f = &ctx->focus;
    int step;
    if (!f->here || (f->move != NK_FOCUS_LEFT && f->move != NK_FOCUS_RIGHT))
        return 0;
    step = f->move == NK_FOCUS_LEFT ? -1 : 1;
    f->move = NK_FOCUS_STAY;
    f->searching = 0;
    return step;
}
NK_LIB float
nk_focus_step_value(struct nk_context *ctx, float min, float value, float max, float step)
{
    const int steps = nk_focus_step(ctx);
    if (!steps) return value;
    if (step <= 0) step = (max - min) * 0.05f;
    value += (float)steps * step;
    return NK_CLAMP(min, value, max);
}
/* Whether the last element, a field, has to start typing. */
NK_LIB nk_bool
nk_focus_begins(struct nk_context *ctx)
{
    struct nk_window_focus *w = &ctx->current->focus;
    nk_bool begins;
    if (!ctx->focus.here) return nk_false;
    begins = w->begin;
    w->begin = nk_false;
    return begins;
}
/* Whether the last element, a field, has to stop typing. */
NK_LIB nk_bool
nk_focus_leaves(struct nk_context *ctx)
{
    struct nk_focus *f = &ctx->focus;
    if (f->cancel && nk_focus_root(ctx->current) == ctx->active) {
        f->cancel = nk_false; /* also if the mouse or the program has chosen it */
        return nk_true;
    }
    if (!f->here) return nk_false;
    return f->move != NK_FOCUS_STAY;
}
/* Whether the menu of the right mouse button was asked for in this area. */
NK_LIB nk_bool
nk_focus_menu(struct nk_context *ctx, struct nk_rect area)
{
    const struct nk_rect b = ctx->current->focus.bounds;
    if (!ctx->focus.menu || !ctx->current->focus.item.id) return nk_false;
    if (!NK_INBOX(b.x + b.w * 0.5f, b.y + b.h * 0.5f, area.x, area.y, area.w, area.h))
        return nk_false;
    ctx->focus.menu = nk_false;
    return nk_true;
}
/* At the end of a window or popup, over everything else in it. */
NK_LIB void
nk_focus_end(struct nk_context *ctx, struct nk_window *win)
{
    const struct nk_style_focus *style = &ctx->style.focus;
    struct nk_window_focus *w = &win->focus;
    if (w->draw && ctx->focus.shown) {
        const struct nk_rect old_clip = win->buffer.clip;
        const struct nk_rect frame = nk_shrink_rect(w->bounds,
            w->inside ? style->border : -style->spacing);
        nk_push_scissor(&win->buffer, w->clip);
        nk_stroke_rect(&win->buffer, frame, style->rounding,
            w->adjust ? 2 * style->border : style->border, style->color);
        nk_push_scissor(&win->buffer, old_clip);
    }
    w->draw = nk_false;
    w->enter = 0;
    nk_focus_finish_move(ctx, win);
    nk_item_end(&w->item);
    nk_item_end(&win->edited[0]);
    nk_item_end(&win->edited[1]);
    if (!w->item.id) w->adjust = nk_false;
}
