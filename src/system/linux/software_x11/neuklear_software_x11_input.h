/*
 * neuklear_software_x11_input.h - keys and mouse. neuklear_software_x11.h
 * includes this file itself, it is not meant to be included by programs.
 */

/* ------------------------------------------------------------------ keys */

/* The Latin letter of a key: from the active layout, otherwise from another
 * configured one, otherwise from the place on a US keyboard. */
static char
xl_latin_letter(struct nk_software_x11 *x, const XKeyEvent *key)
{
    /* key codes of the evdev driver, which all current X servers use */
    static const char rows[3][11] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    static const unsigned int first[3] = {24, 38, 52};
    const int active = XkbGroupForCoreState(key->state);
    int i;
    if (!key->keycode || key->keycode > 255) return 0;
    for (i = -1; i < XkbNumKbdGroups; ++i) {
        const KeySym s = XkbKeycodeToKeysym(x->display, (KeyCode)key->keycode,
            i < 0 ? active : i, 0);
        if (s >= XK_a && s <= XK_z) return (char)('a' + (s - XK_a));
        if (s >= XK_A && s <= XK_Z) return (char)('a' + (s - XK_A));
    }
    for (i = 0; i < 3; ++i)
        if (key->keycode >= first[i] &&
            key->keycode < first[i] + strlen(rows[i]))
            return rows[i][key->keycode - first[i]];
    return 0;
}

NK_API char
nk_software_x11_ctrl_letter(struct nk_software_x11 *x, const XEvent *event)
{
    if (event->type != KeyPress || !(event->xkey.state & ControlMask))
        return 0;
    return xl_latin_letter(x, &event->xkey);
}

/* Which Neuklear keys a key press stands for; up to two. */
static void
xl_translate(struct nk_software_x11 *x, XKeyEvent *key, unsigned char out[2])
{
    static const struct { KeySym symbol; unsigned char a, b; } plain[] = {
        {XK_Shift_L, NK_KEY_SHIFT, 0}, {XK_Shift_R, NK_KEY_SHIFT, 0},
        {XK_Control_L, NK_KEY_CTRL, 0}, {XK_Control_R, NK_KEY_CTRL, 0},
        {XK_Alt_L, NK_KEY_ALT, 0}, {XK_Alt_R, NK_KEY_ALT, 0},
        {XK_Delete, NK_KEY_DEL, 0}, {XK_KP_Delete, NK_KEY_DEL, 0},
        {XK_Return, NK_KEY_ENTER, 0}, {XK_KP_Enter, NK_KEY_ENTER, 0},
        {XK_Tab, NK_KEY_TAB, 0}, {XK_ISO_Left_Tab, NK_KEY_TAB, 0},
        {XK_BackSpace, NK_KEY_BACKSPACE, 0},
        {XK_Up, NK_KEY_UP, 0}, {XK_KP_Up, NK_KEY_UP, 0},
        {XK_Down, NK_KEY_DOWN, 0}, {XK_KP_Down, NK_KEY_DOWN, 0},
        {XK_Home, NK_KEY_TEXT_START, NK_KEY_SCROLL_START},
        {XK_KP_Home, NK_KEY_TEXT_START, NK_KEY_SCROLL_START},
        {XK_End, NK_KEY_TEXT_END, NK_KEY_SCROLL_END},
        {XK_KP_End, NK_KEY_TEXT_END, NK_KEY_SCROLL_END},
        {XK_Page_Up, NK_KEY_SCROLL_UP, 0},
        {XK_KP_Page_Up, NK_KEY_SCROLL_UP, 0},
        {XK_Page_Down, NK_KEY_SCROLL_DOWN, 0},
        {XK_KP_Page_Down, NK_KEY_SCROLL_DOWN, 0},
        {XK_Escape, NK_KEY_TEXT_RESET_MODE, 0}
    };
    const int ctrl = (key->state & ControlMask) != 0;
    KeySym s = XkbKeycodeToKeysym(x->display, (KeyCode)key->keycode,
        XkbGroupForCoreState(key->state), 0);
    size_t i;

    out[0] = out[1] = NK_KEY_NONE;
    if (IsKeypadKey(s)) { /* here Num Lock decides */
        char unused[8];
        XLookupString(key, unused, sizeof(unused), &s, 0);
    }
    for (i = 0; i < sizeof(plain) / sizeof(plain[0]); ++i) {
        if (plain[i].symbol != s) continue;
        out[0] = plain[i].a;
        out[1] = plain[i].b;
        return;
    }
    if (s >= XK_F1 && s <= XK_F12) {
        out[0] = (unsigned char)(NK_KEY_F1 + (s - XK_F1));
    } else if (s == XK_Left || s == XK_KP_Left) {
        out[0] = ctrl ? NK_KEY_TEXT_WORD_LEFT : NK_KEY_LEFT;
    } else if (s == XK_Right || s == XK_KP_Right) {
        out[0] = ctrl ? NK_KEY_TEXT_WORD_RIGHT : NK_KEY_RIGHT;
    } else if (s == XK_Insert || s == XK_KP_Insert) {
        out[0] = x->replace_mode ? NK_KEY_TEXT_REPLACE_MODE :
            NK_KEY_TEXT_INSERT_MODE;
        x->replace_mode = !x->replace_mode;
    } else if (ctrl) {
        switch (xl_latin_letter(x, key)) {
        case 'c': out[0] = NK_KEY_COPY; break;
        case 'v': out[0] = NK_KEY_PASTE; break;
        case 'x': out[0] = NK_KEY_CUT; break;
        case 'z': out[0] = NK_KEY_TEXT_UNDO; break;
        case 'r': out[0] = NK_KEY_TEXT_REDO; break;
        case 'a': out[0] = NK_KEY_TEXT_SELECT_ALL; break;
        case 'b': out[0] = NK_KEY_TEXT_LINE_START; break;
        case 'e': out[0] = NK_KEY_TEXT_LINE_END; break;
        default: break;
        }
    }
}

#include "neuklear_software_x11_scans.h"

static void
xl_key_down(struct nk_software_x11 *x, XKeyEvent *key,
    struct nk_software_context *r)
{
    unsigned char *held;
    int i;
    /* the letter first: a hotkey asks for it when the key goes down */
    { const char letter = xl_latin_letter(x, key);
    nk_input_scan_letter(&r->ctx, xl_scan(key->keycode), letter ?
        (enum nk_scans)(NK_SCAN_A + (letter - 'a')) : NK_SCAN_NONE); }
    nk_input_scan(&r->ctx, xl_scan(key->keycode), 1);
    if (key->keycode > 0 && key->keycode < 256) {
        held = x->held[key->keycode];
        /* already down: automatic repeat of the same action */
        if (!held[0]) xl_translate(x, key, held);
        for (i = 0; i < 2; ++i)
            if (held[i]) nk_input_key(&r->ctx, (enum nk_keys)held[i], 1);
    }
    xl_type(x, key, r);
}

static void
xl_key_up(struct nk_software_x11 *x, unsigned int code,
    struct nk_software_context *r)
{
    int i, other;
    if (code > 255) return;
    nk_input_scan(&r->ctx, xl_scan(code), 0);
    for (i = 0; i < 2; ++i) {
        const unsigned char action = x->held[code][i];
        x->held[code][i] = NK_KEY_NONE;
        if (!action) continue;
        /* the other Shift, say, may still be down */
        for (other = 0; other < 256; ++other)
            if (x->held[other][0] == action || x->held[other][1] == action)
                break;
        if (other == 256) nk_input_key(&r->ctx, (enum nk_keys)action, 0);
    }
}

/* ----------------------------------------------------------------- mouse */

static void
xl_motion(struct nk_software_x11 *x, unsigned long serial, int px, int py,
    struct nk_software_context *r)
{
    struct nk_mouse *m = &r->ctx.input.mouse;
    int dx, dy;
    if (x->warping && (long)(serial - x->warp_serial) >= 0) {
        /* The server has moved the pointer home by now. Movement counts from
         * there, so the jump itself is not seen as movement. */
        x->last_x = x->home_x;
        x->last_y = x->home_y;
        x->warping = 0;
    }
    dx = px - x->last_x;
    dy = py - x->last_y;
    x->last_x = px;
    x->last_y = py;
    if (!m->grabbed) {
        nk_input_motion(&r->ctx, px, py);
        return;
    }
    /* Grabbed: only the movement counts, the position stays where it is. A
     * frame may contain several events, so the movement is added up. */
    nk_input_motion(&r->ctx, (int)(m->prev.x + m->delta.x) + dx,
        (int)(m->prev.y + m->delta.y) + dy);
    m->pos = m->prev;
    x->home_x = (int)m->prev.x;
    x->home_y = (int)m->prev.y;
    /* One trip at a time: events sent before the pointer got home are still
     * relative to the old place. */
    if (!x->warping && (px != x->home_x || py != x->home_y)) {
        x->warping = 1;
        x->warp_serial = NextRequest(x->display);
        XWarpPointer(x->display, None, x->window, 0, 0, 0, 0,
            x->home_x, x->home_y);
        XFlush(x->display);
    }
}

static int
xl_button(const XButtonEvent *b, struct nk_software_context *r)
{
    const nk_bool down = b->type == ButtonPress;
    const struct nk_mouse *m = &r->ctx.input.mouse;
    const int px = m->grabbed ? (int)m->pos.x : b->x;
    const int py = m->grabbed ? (int)m->pos.y : b->y;
    enum nk_buttons id;
    switch (b->button) {
    case 1: id = NK_BUTTON_LEFT; break;
    case 2: id = NK_BUTTON_MIDDLE; break;
    case 3: id = NK_BUTTON_RIGHT; break;
    case 8: id = NK_BUTTON_X1; break;
    case 9: id = NK_BUTTON_X2; break;
    case 4: case 5: case 6: case 7:
        /* one notch of the wheel is a press and a release */
        if (down)
            nk_input_scroll(&r->ctx, nk_vec2(
                b->button == 6 ? 1.0f : b->button == 7 ? -1.0f : 0.0f,
                b->button == 4 ? 1.0f : b->button == 5 ? -1.0f : 0.0f));
        return 1;
    default: return 0;
    }
    nk_input_button(&r->ctx, id, px, py, down);
    return 1;
}
