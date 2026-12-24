#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                     FOCUS: KEYS AND THE GAMEPAD
 *
 * Turns them into wishes. The elements fulfil these while they are built, see
 * neuklear_focus.c, except for the change of the window.
 * ===============================================================*/
#define NK_FOCUS_REPEAT_DELAY 0.4f
#define NK_FOCUS_REPEAT_TIME 0.1f

NK_INTERN nk_bool
nk_focus_can_enter(const struct nk_window *win)
{
    const nk_flags no = (nk_flags)NK_WINDOW_HIDDEN | NK_WINDOW_CLOSED;
    if (win->flags & no || win->bounds.w <= 0) return nk_false;
    if (win->flags & NK_WINDOW_NO_INPUT && !win->focus.host) return nk_false;
    /* only its button is left */
    return !(win->flags & NK_WINDOW_MINIMIZED) || win->flags & NK_WINDOW_MINIMIZABLE;
}
/* The order of windows for the keyboard: from top to bottom, then from left to right.
 * Their order in the list changes with every choice, some would never have a turn. */
NK_INTERN nk_bool
nk_focus_is_before(const struct nk_window *a, const struct nk_window *b)
{
    if (a->bounds.y < b->bounds.y || a->bounds.y > b->bounds.y)
        return a->bounds.y < b->bounds.y;
    if (a->bounds.x < b->bounds.x || a->bounds.x > b->bounds.x)
        return a->bounds.x < b->bounds.x;
    if (a->focus.host != b->focus.host) return a->focus.host;
    return a->name < b->name;
}
NK_INTERN struct nk_window*
nk_focus_next_window(const struct nk_context *ctx, const struct nk_window *old, nk_bool back)
{
    struct nk_window *win, *next = 0, *around = 0;
    for (win = ctx->begin; win; win = win->next) {
        if (win == old || !nk_focus_can_enter(win)) continue;
        if (!around || nk_focus_is_before(win, around) != back) around = win;
        if (nk_focus_is_before(win, old) != back) continue;
        if (!next || nk_focus_is_before(win, next) != back) next = win;
    }
    return next ? next : around;
}
NK_INTERN void
nk_focus_change_window(struct nk_context *ctx, nk_bool back)
{
    /* the dock itself cares for the order of its windows */
    const nk_flags stays = (nk_flags)NK_WINDOW_BACKGROUND | NK_WINDOW_DOCKED;
    struct nk_window *win, *old = ctx->active;
    if (!old || (old->popup.win && old->popup.active)) return;
    win = nk_focus_next_window(ctx, old, back);
    if (!win) return;
    if (!(win->flags & stays) && ctx->end != win) {
        nk_remove_window(ctx, win);
        nk_insert_window(ctx, win, NK_INSERT_BACK);
    }
    win->flags &= ~(nk_flags)NK_WINDOW_ROM;
    /* the last one and those of the background are never locked, for the mouse could
     * not open them again; what was typed there has to end */
    if (old->flags & stays || ctx->end == old)
        old->edit.item.id = old->property.item.id = 0;
    else old->flags |= NK_WINDOW_ROM;
    ctx->active = win;
    ctx->focus.entered = nk_true;
}
NK_INTERN enum nk_focus_move
nk_focus_pad_direction(const struct nk_input *in)
{
    const struct nk_vec2 stick = in->pad.sticks[0];
    const float limit = 0.5f;
    if (nk_input_is_pad_down(in, NK_PAD_UP)) return NK_FOCUS_UP;
    if (nk_input_is_pad_down(in, NK_PAD_DOWN)) return NK_FOCUS_DOWN;
    if (nk_input_is_pad_down(in, NK_PAD_LEFT)) return NK_FOCUS_LEFT;
    if (nk_input_is_pad_down(in, NK_PAD_RIGHT)) return NK_FOCUS_RIGHT;
    if (NK_ABS(stick.x) > NK_ABS(stick.y)) {
        if (stick.x < -limit) return NK_FOCUS_LEFT;
        if (stick.x > limit) return NK_FOCUS_RIGHT;
    } else {
        if (stick.y < -limit) return NK_FOCUS_UP;
        if (stick.y > limit) return NK_FOCUS_DOWN;
    }
    return NK_FOCUS_STAY;
}
/* A direction that is held repeats, as the keyboard does by itself. */
NK_INTERN enum nk_focus_move
nk_focus_pad_move(struct nk_context *ctx)
{
    struct nk_focus *f = &ctx->focus;
    const enum nk_focus_move to = nk_focus_pad_direction(&ctx->input);
    if (to != f->held) {
        f->held = to;
        f->held_time = -NK_FOCUS_REPEAT_DELAY;
        return to;
    }
    if (to == NK_FOCUS_STAY) return to;
    f->held_time += ctx->delta_time_seconds;
    if (f->held_time < 0) return NK_FOCUS_STAY;
    f->held_time = -NK_FOCUS_REPEAT_TIME;
    return to;
}
/* A key that repeats while it is held counts only once. */
NK_INTERN nk_bool
nk_focus_key(const struct nk_input *in, enum nk_keys key, nk_bool *held)
{
    const nk_bool pressed = nk_input_is_key_pressed(in, key) && !*held;
    *held = in->keyboard.keys[key].down;
    return pressed;
}
NK_LIB void
nk_focus_read_input(struct nk_context *ctx)
{
    const struct nk_input *in = &ctx->input;
    struct nk_focus *f = &ctx->focus;
    const nk_bool typing = ctx->is_typing;
    const nk_bool shift = in->keyboard.keys[NK_KEY_SHIFT].down;
    const nk_bool ctrl = in->keyboard.keys[NK_KEY_CTRL].down;
    const nk_bool alt = in->keyboard.keys[NK_KEY_ALT].down;
    const nk_bool enter = nk_focus_key(in, NK_KEY_ENTER, &f->enter_held);
    const nk_bool escape = nk_focus_key(in, NK_KEY_TEXT_RESET_MODE, &f->escape_held);
    const nk_bool menu = nk_focus_key(in, NK_KEY_F10, &f->menu_held);
    enum nk_focus_move to;
    int i;

    if (f->off) return;
    for (i = 0; i < NK_BUTTON_MAX; ++i)
        if (in->mouse.buttons[i].down && in->mouse.buttons[i].clicked)
            f->shown = nk_false;

    /* keyboard */
    if (nk_input_is_key_pressed(in, NK_KEY_TAB) && !alt) {
        if (ctrl) {
            nk_focus_change_window(ctx, shift);
            f->shown = nk_true;
        } else if (!typing || !ctx->keeps_tab) {
            f->move = shift ? NK_FOCUS_PREVIOUS : NK_FOCUS_NEXT;
            f->shown = nk_true;
        }
    }
    if (f->shown && !typing && !ctrl && !alt) {
        if (nk_input_is_key_pressed(in, NK_KEY_UP)) f->move = NK_FOCUS_UP;
        if (nk_input_is_key_pressed(in, NK_KEY_DOWN)) f->move = NK_FOCUS_DOWN;
        if (nk_input_is_key_pressed(in, NK_KEY_LEFT)) f->move = NK_FOCUS_LEFT;
        if (nk_input_is_key_pressed(in, NK_KEY_RIGHT)) f->move = NK_FOCUS_RIGHT;
        if (enter || nk_input_is_scan_pressed(in, NK_SCAN_SPACE))
            f->press = nk_true;
    }
    /* a field with one line has no use for Enter */
    if (enter && !ctrl && !alt && (typing ? !ctx->keeps_enter : !f->shown))
        f->confirm = nk_true;
    if (escape || nk_input_is_scan_pressed(in, NK_SCAN_ESCAPE))
        f->cancel = nk_true;
    if (shift && f->shown && (menu || nk_input_is_scan_pressed(in, NK_SCAN_F10)))
        f->menu = nk_true;

    /* gamepad; the first press only shows where the focus is */
    to = nk_focus_pad_move(ctx);
    if (to != NK_FOCUS_STAY) {
        f->move = to;
        f->shown = nk_true;
    }
    if (nk_input_is_pad_pressed(in, NK_PAD_LEFT_SHOULDER) ||
        nk_input_is_pad_pressed(in, NK_PAD_RIGHT_SHOULDER)) {
        nk_focus_change_window(ctx,
            nk_input_is_pad_pressed(in, NK_PAD_LEFT_SHOULDER));
        f->shown = nk_true;
    }
    if (nk_input_is_pad_pressed(in, NK_PAD_SOUTH)) {
        if (typing) f->cancel = nk_true;
        else if (f->shown) f->press = nk_true;
        f->shown = nk_true;
    }
    if (nk_input_is_pad_pressed(in, NK_PAD_EAST)) f->cancel = nk_true;
    if (nk_input_is_pad_pressed(in, NK_PAD_WEST) && f->shown) f->menu = nk_true;

    if (!ctx->active) return;
    if (f->move == NK_FOCUS_STAY && f->shown) f->move = ctx->active->focus.again;
    ctx->active->focus.again = NK_FOCUS_STAY;
}
/* What nobody wanted is forgotten with the frame. */
NK_LIB void
nk_focus_forget(struct nk_context *ctx)
{
    struct nk_focus *f = &ctx->focus;
    f->move = NK_FOCUS_STAY;
    f->press = f->confirm = f->cancel = f->menu = f->here = f->entered = nk_false;
    f->searching = 0;
    f->list_offset = 0;
}
