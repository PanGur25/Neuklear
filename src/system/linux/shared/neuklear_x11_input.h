/*
 * neuklear_x11_input.h - keys and mouse, the same for Xlib and for Xlib with OpenGL 2
 * and 3. Their headers include this file themselves, it is not meant to be included by
 * programs.
 */
#ifndef NK_X11_INPUT_H_
#define NK_X11_INPUT_H_

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <sys/time.h>

#ifndef NK_X11_DOUBLE_CLICK_LO
#define NK_X11_DOUBLE_CLICK_LO 0.02
#endif
#ifndef NK_X11_DOUBLE_CLICK_HI
#define NK_X11_DOUBLE_CLICK_HI 0.20
#endif

NK_INTERN double
nk_get_time(void)
{
    struct timeval tv;
    if (gettimeofday(&tv, NULL) < 0) return 0;
    return ((double)tv.tv_sec + (double)tv.tv_usec/1000000);
}

/* An arrow goes by letters, together with Ctrl by words. Ctrl may be let go before the
 * arrow: then the one that is down has to come up. */
NK_INTERN void
nk_x11_arrow(struct nk_context *ctx, enum nk_keys letter, enum nk_keys word,
    int ctrl, int down)
{
    enum nk_keys key = ctrl ? word : letter;
    if (!down) key = ctx->input.keyboard.keys[word].down ? word : letter;
    nk_input_key(ctx, key, down);
}

NK_INTERN void
nk_x11_key(struct nk_context *ctx, Display *dpy, XKeyEvent *evt)
{
    static const struct { KeySym symbol; enum nk_keys key, second; } plain[] = {
        {XK_Shift_L, NK_KEY_SHIFT, NK_KEY_NONE}, {XK_Shift_R, NK_KEY_SHIFT, NK_KEY_NONE},
        {XK_Control_L, NK_KEY_CTRL, NK_KEY_NONE}, {XK_Control_R, NK_KEY_CTRL, NK_KEY_NONE},
        {XK_Alt_L, NK_KEY_ALT, NK_KEY_NONE}, {XK_Alt_R, NK_KEY_ALT, NK_KEY_NONE},
        {XK_Delete, NK_KEY_DEL, NK_KEY_NONE},
        {XK_Return, NK_KEY_ENTER, NK_KEY_NONE}, {XK_KP_Enter, NK_KEY_ENTER, NK_KEY_NONE},
        {XK_Tab, NK_KEY_TAB, NK_KEY_NONE},
        {XK_BackSpace, NK_KEY_BACKSPACE, NK_KEY_NONE},
        {XK_Escape, NK_KEY_TEXT_RESET_MODE, NK_KEY_NONE},
        {XK_Up, NK_KEY_UP, NK_KEY_NONE}, {XK_Down, NK_KEY_DOWN, NK_KEY_NONE},
        {XK_Page_Up, NK_KEY_SCROLL_UP, NK_KEY_NONE},
        {XK_Page_Down, NK_KEY_SCROLL_DOWN, NK_KEY_NONE},
        {XK_Home, NK_KEY_TEXT_START, NK_KEY_SCROLL_START},
        {XK_End, NK_KEY_TEXT_END, NK_KEY_SCROLL_END}
    };
    static const struct { char letter; enum nk_keys key; } with_ctrl[] = {
        {'c', NK_KEY_COPY}, {'v', NK_KEY_PASTE}, {'x', NK_KEY_CUT},
        {'z', NK_KEY_TEXT_UNDO}, {'r', NK_KEY_TEXT_REDO}, {'a', NK_KEY_TEXT_SELECT_ALL},
        {'b', NK_KEY_TEXT_LINE_START}, {'e', NK_KEY_TEXT_LINE_END}
    };
    static int insert_toggle = 0;
    const int down = evt->type == KeyPress;
    const int ctrl = (evt->state & ControlMask) != 0;
    KeySym code = NoSymbol;
    int i, count;

    KeySym *codes = XGetKeyboardMapping(dpy, (KeyCode)evt->keycode, 1, &count);
    if (codes) {
        if (count > 0) code = codes[0];
        XFree(codes);
    }
    for (i = 0; i < (int)(sizeof(plain)/sizeof(plain[0])); ++i) {
        if (plain[i].symbol != code) continue;
        nk_input_key(ctx, plain[i].key, down);
        if (plain[i].second != NK_KEY_NONE) nk_input_key(ctx, plain[i].second, down);
        return;
    }
    for (i = 0; ctrl && i < (int)(sizeof(with_ctrl)/sizeof(with_ctrl[0])); ++i) {
        if ((KeySym)with_ctrl[i].letter != code) continue;
        nk_input_key(ctx, with_ctrl[i].key, down);
        return;
    }
    if (code >= XK_F1 && code <= XK_F12) {
        nk_input_key(ctx, (enum nk_keys)(NK_KEY_F1 + (int)(code - XK_F1)), down);
    } else if (code == XK_Left) {
        nk_x11_arrow(ctx, NK_KEY_LEFT, NK_KEY_TEXT_WORD_LEFT, ctrl, down);
    } else if (code == XK_Right) {
        nk_x11_arrow(ctx, NK_KEY_RIGHT, NK_KEY_TEXT_WORD_RIGHT, ctrl, down);
    } else if (code == XK_Insert) {
        if (down) insert_toggle = !insert_toggle;
        nk_input_key(ctx, insert_toggle ? NK_KEY_TEXT_INSERT_MODE :
            NK_KEY_TEXT_REPLACE_MODE, down);
    } else if (down) {
        char buf[32];
        KeySym keysym = 0;
        if (XLookupString(evt, buf, 32, &keysym, NULL) != NoSymbol)
            nk_input_glyph(ctx, buf);
    }
}

NK_INTERN int
nk_x11_button(struct nk_context *ctx, const XButtonEvent *evt, double *last_click)
{
    const int down = evt->type == ButtonPress;
    const int x = evt->x, y = evt->y;
    switch (evt->button) {
    case Button1:
        if (down) { /* Double-Click Button handler */
            const double now = nk_get_time();
            const double dt = now - *last_click;
            if (dt > NK_X11_DOUBLE_CLICK_LO && dt < NK_X11_DOUBLE_CLICK_HI)
                nk_input_button(ctx, NK_BUTTON_DOUBLE, x, y, nk_true);
            *last_click = now;
        } else nk_input_button(ctx, NK_BUTTON_DOUBLE, x, y, nk_false);
        nk_input_button(ctx, NK_BUTTON_LEFT, x, y, down);
        return 1;
    case Button2: nk_input_button(ctx, NK_BUTTON_MIDDLE, x, y, down); return 1;
    case Button3: nk_input_button(ctx, NK_BUTTON_RIGHT, x, y, down); return 1;
    case Button4: nk_input_scroll(ctx, nk_vec2(0, 1.0f)); return 1;
    case Button5: nk_input_scroll(ctx, nk_vec2(0, -1.0f)); return 1;
    case 8: nk_input_button(ctx, NK_BUTTON_X1, x, y, down); return 1;
    case 9: nk_input_button(ctx, NK_BUTTON_X2, x, y, down); return 1;
    default: return 0;
    }
}

/* Returns 1 if the event was for the interface. */
NK_INTERN int
nk_x11_handle_input(struct nk_context *ctx, Display *dpy, Window win, Cursor hidden,
    double *last_click, XEvent *evt)
{
    struct nk_mouse *mouse = &ctx->input.mouse;

    /* optional grabbing behavior */
    if (mouse->grab) {
        XDefineCursor(dpy, win, hidden);
        mouse->grab = 0;
    } else if (mouse->ungrab) {
        XWarpPointer(dpy, None, win, 0, 0, 0, 0, (int)mouse->prev.x, (int)mouse->prev.y);
        XUndefineCursor(dpy, win);
        mouse->ungrab = 0;
    }

    switch (evt->type) {
    case KeyPress:
    case KeyRelease:
        nk_x11_key(ctx, dpy, &evt->xkey);
        return 1;
    case ButtonPress:
    case ButtonRelease:
        return nk_x11_button(ctx, &evt->xbutton, last_click);
    case MotionNotify:
        nk_input_motion(ctx, evt->xmotion.x, evt->xmotion.y);
        if (mouse->grabbed) {
            mouse->pos = mouse->prev;
            XWarpPointer(dpy, None, win, 0, 0, 0, 0, (int)mouse->pos.x, (int)mouse->pos.y);
        }
        return 1;
    case KeymapNotify:
        XRefreshKeyboardMapping(&evt->xmapping);
        return 1;
    default: return 0;
    }
}

#endif
