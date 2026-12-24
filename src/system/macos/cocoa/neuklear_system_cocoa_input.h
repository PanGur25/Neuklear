/*
 * neuklear_system_cocoa_input.h - clipboard, keys and mouse.
 * neuklear_system_cocoa.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* -------------------------------------------------------------- clipboard */

static const char nkp_text_type[] = "public.utf8-plain-text";

static void
nkp_copy(nk_handle user, const char *text, int len)
{
    id board = nkp_send(NKP_CLASS("NSPasteboard"), "generalPasteboard");
    id type = nkp_string(nkp_text_type, sizeof(nkp_text_type) - 1);
    id string = nkp_string(text, (size_t)len);
    (void)user;
    if (string) {
        nkp_send(board, "clearContents");
        NKP_CALL(BOOL, (id, SEL, id, id))(board, NKP_SEL("setString:forType:"),
            string, type);
        nkp_send(string, "release");
    }
    nkp_send(type, "release");
}

static void
nkp_paste(nk_handle user, struct nk_text_edit *edit)
{
    id board = nkp_send(NKP_CLASS("NSPasteboard"), "generalPasteboard");
    id type = nkp_string(nkp_text_type, sizeof(nkp_text_type) - 1);
    const char *text = nkp_string_text(
        nkp_send_id(board, "stringForType:", type));
    (void)user;
    if (text) nk_textedit_paste(edit, text, (int)strlen(text));
    nkp_send(type, "release");
}

/* ------------------------------------------------------------------ keys */

enum { /* NSEventModifierFlags */
    NKP_SHIFT = 1 << 17,
    NKP_CONTROL = 1 << 18,
    NKP_OPTION = 1 << 19,
    NKP_COMMAND = 1 << 20
};

/* Which Neuklear keys a key stands for; up to two. "letter" is what it types
 * together with Command, in Latin letters in every keyboard layout. */
static void
nkp_translate(struct nk_system *p, unsigned int key, char letter,
    unsigned long modifiers, unsigned char out[2])
{
    static const struct { unsigned char key, a, b; } plain[] = {
        {36, NK_KEY_ENTER, 0}, {76, NK_KEY_ENTER, 0}, {48, NK_KEY_TAB, 0},
        {51, NK_KEY_BACKSPACE, 0}, {117, NK_KEY_DEL, 0},
        {53, NK_KEY_TEXT_RESET_MODE, 0},
        {126, NK_KEY_UP, 0}, {125, NK_KEY_DOWN, 0},
        {115, NK_KEY_TEXT_START, NK_KEY_SCROLL_START},
        {119, NK_KEY_TEXT_END, NK_KEY_SCROLL_END},
        {116, NK_KEY_SCROLL_UP, 0}, {121, NK_KEY_SCROLL_DOWN, 0},
        {122, NK_KEY_F1, 0}, {120, NK_KEY_F2, 0}, {99, NK_KEY_F3, 0},
        {118, NK_KEY_F4, 0}, {96, NK_KEY_F5, 0}, {97, NK_KEY_F6, 0},
        {98, NK_KEY_F7, 0}, {100, NK_KEY_F8, 0}, {101, NK_KEY_F9, 0},
        {109, NK_KEY_F10, 0}, {103, NK_KEY_F11, 0}, {111, NK_KEY_F12, 0}
    };
    const int command = (modifiers & NKP_COMMAND) != 0;
    const int option = (modifiers & NKP_OPTION) != 0;
    size_t i;

    out[0] = out[1] = NK_KEY_NONE;
    for (i = 0; i < sizeof(plain) / sizeof(plain[0]); ++i) {
        if (plain[i].key != key) continue;
        out[0] = plain[i].a;
        out[1] = plain[i].b;
        return;
    }
    if (key == 123) {
        out[0] = command ? NK_KEY_TEXT_LINE_START :
            option ? NK_KEY_TEXT_WORD_LEFT : NK_KEY_LEFT;
    } else if (key == 124) {
        out[0] = command ? NK_KEY_TEXT_LINE_END :
            option ? NK_KEY_TEXT_WORD_RIGHT : NK_KEY_RIGHT;
    } else if (key == 114) { /* Insert, called Help on some keyboards */
        out[0] = p->replace_mode ? NK_KEY_TEXT_REPLACE_MODE :
            NK_KEY_TEXT_INSERT_MODE;
        p->replace_mode = !p->replace_mode;
    } else if (command) {
        switch (letter) {
        case 'c': out[0] = NK_KEY_COPY; break;
        case 'v': out[0] = NK_KEY_PASTE; break;
        case 'x': out[0] = NK_KEY_CUT; break;
        case 'z': out[0] = (modifiers & NKP_SHIFT) ? NK_KEY_TEXT_REDO :
            NK_KEY_TEXT_UNDO; break;
        case 'a': out[0] = NK_KEY_TEXT_SELECT_ALL; break;
        case 'q': case 'w': p->closing = 1; break;
        default: break;
        }
    }
}

#include "neuklear_system_cocoa_scans.h"

NK_API const char*
nk_system_key_name(struct nk_system *p, enum nk_scans key)
{
    char name[NK_UTF_SIZE + 1];
    (void)p; (void)nkp_key_types;
    return nkp_key_name(name, key, 0);
}

static void
nkp_key_up(struct nk_system *p, unsigned int key)
{
    int i;
    if (key > 255) return;
    nk_input_scan(&p->gui->ctx, nkp_scan_from_code(key), 0);
    for (i = 0; i < 2; ++i) {
        const unsigned char action = p->held[key][i];
        p->held[key][i] = NK_KEY_NONE;
        if (action) nk_input_key(&p->gui->ctx, (enum nk_keys)action, 0);
    }
}

static void
nkp_key_down(struct nk_system *p, id event, unsigned int key,
    unsigned long modifiers)
{
    const char *text = nkp_string_text(nkp_send(event, "characters"));
    char letter = text ? text[0] : 0;
    unsigned char *held;
    int i;
    if (key > 255) return;
    if (letter >= 'A' && letter <= 'Z') letter = (char)(letter - 'A' + 'a');
    /* the letter first: a hotkey asks for it when the key goes down */
    nk_input_scan_letter(&p->gui->ctx, nkp_scan_from_code(key),
        letter >= 'a' && letter <= 'z' ?
        (enum nk_scans)(NK_SCAN_A + (letter - 'a')) : NK_SCAN_NONE);
    nk_input_scan(&p->gui->ctx, nkp_scan_from_code(key), 1);
    if (!(modifiers & (NKP_COMMAND | NKP_CONTROL)) &&
        !nkp_offer_key(p, event, text)) return;
    held = p->held[key];
    /* already down: automatic repeat of the same action */
    if (!held[0]) nkp_translate(p, key, letter, modifiers, held);
    for (i = 0; i < 2; ++i)
        if (held[i]) nk_input_key(&p->gui->ctx, (enum nk_keys)held[i], 1);
}

static void
nkp_modifiers(struct nk_system *p, unsigned long modifiers)
{
    struct nk_context *ctx = &p->gui->ctx;
    nk_input_key(ctx, NK_KEY_SHIFT, (modifiers & NKP_SHIFT) != 0);
    nk_input_key(ctx, NK_KEY_ALT, (modifiers & NKP_OPTION) != 0);
    /* Command does here what Ctrl does on the other systems */
    nk_input_key(ctx, NK_KEY_CTRL,
        (modifiers & (NKP_COMMAND | NKP_CONTROL)) != 0);
    nkp_scan_modifiers(ctx, modifiers);
}

/* ----------------------------------------------------------------- mouse */

/* Neuklear draws its own pointer, but only while the mouse is over us. Hiding
 * is counted by the system, so each time is made good exactly once. */
static void
nkp_show_pointer(struct nk_system *p, int inside)
{
    if (p->pointer_inside == inside) return;
    p->pointer_inside = inside;
    if (inside) {
        nkp_send(NKP_CLASS("NSCursor"), "hide");
        nk_style_show_cursor(&p->gui->ctx);
    } else {
        nkp_send(NKP_CLASS("NSCursor"), "unhide");
        nk_style_hide_cursor(&p->gui->ctx);
    }
}

/* While a value is dragged only the movement counts: the pointer is held in its
 * place, but its movements are still reported. */
static void
nkp_fix_pointer(struct nk_system *p)
{
    struct nk_mouse *m = &p->gui->ctx.input.mouse;
    const int fixed = m->grabbed != 0;
    if (p->pointer_fixed != fixed) {
        p->pointer_fixed = fixed;
        p->moved_x = p->moved_y = 0;
        CGAssociateMouseAndMouseCursorPosition(!fixed);
    }
    if (fixed) {
        const int x = (int)p->moved_x, y = (int)p->moved_y;
        nk_input_motion(&p->gui->ctx, (int)m->prev.x + x, (int)m->prev.y + y);
        m->pos = m->prev;
        p->moved_x -= x; /* parts of a pixel wait for the next frame */
        p->moved_y -= y;
    }
}

/* All methods of the view that are about the mouse. */
static void
nkp_mouse_event(id view, SEL method, id event)
{
    struct nk_system *p = nkp_of(view);
    const struct nkp_child *child;
    struct nk_context *ctx;
    long type, number;
    enum nk_buttons button = NK_BUTTON_LEFT;
    CGPoint at;
    int x, y, down, inside;
    (void)method;
    if (!p || !p->gui || p->family.blocked) return;
    ctx = &p->gui->ctx;
    type = nkp_get_long(event, "type");
    if (type == 9) { /* NSEventTypeMouseExited */
        nkp_show_pointer(p, 0);
        return;
    }
    if (type == 22) { /* NSEventTypeScrollWheel */
        double dx = nkp_get_double(event, "scrollingDeltaX");
        double dy = nkp_get_double(event, "scrollingDeltaY");
        if (nkp_get_bool(event, "hasPreciseScrollingDeltas")) {
            dx /= 10; /* a touchpad counts pixels, a wheel counts lines */
            dy /= 10;
        }
        nk_input_scroll(ctx, nk_vec2((float)dx, (float)dy));
        return;
    }

    child = nkp_find_child(p, view);
    if (child) {
        at = nkp_pointer_place(p);
    } else {
        at = NKP_CALL(CGPoint, (id, SEL))(event, NKP_SEL("locationInWindow"));
        at = NKP_CALL(CGPoint, (id, SEL, CGPoint, id))(view,
            NKP_SEL("convertPoint:fromView:"), at, (id)0);
    }
    x = (int)at.x;
    y = (int)at.y;
    if (child) {
        const int left = child->x - p->children.x;
        const int top = child->y - p->children.y;
        inside = x >= left && y >= top && x < left + child->width &&
            y < top + child->height;
    } else {
        inside = x >= 0 && y >= 0 && x < p->width && y < p->height;
    }
    switch (type) {
    case 5: case 6: case 7: case 8: case 27: /* moved, dragged, entered */
        if (inside) nkp_show_pointer(p, 1);
        if (type == 8) return;
        if (p->pointer_fixed) {
            p->moved_x += nkp_get_double(event, "deltaX");
            p->moved_y += nkp_get_double(event, "deltaY");
        } else {
            nk_input_motion(ctx, x, y);
        }
        return;
    case 1: case 2: break;
    case 3: case 4: button = NK_BUTTON_RIGHT; break;
    case 25: case 26:
        number = nkp_get_long(event, "buttonNumber");
        if (number < 2 || number > 4) return;
        button = number == 2 ? NK_BUTTON_MIDDLE :
            number == 3 ? NK_BUTTON_X1 : NK_BUTTON_X2;
        break;
    default: return;
    }
    if (p->pointer_fixed) {
        x = (int)ctx->input.mouse.pos.x;
        y = (int)ctx->input.mouse.pos.y;
    }
    down = type == 1 || type == 3 || type == 25;
    /* the windows of the dock leave the keyboard to the main one */
    if (down && child && !nkp_get_bool(p->window, "isKeyWindow")) {
        nkp_send(p->window, "makeKeyWindow");
        nkp_send_bool(nkp_send(NKP_CLASS("NSApplication"),
            "sharedApplication"), "activateIgnoringOtherApps:", YES);
    }
    if (button == NK_BUTTON_LEFT && (!down ||
        nkp_get_long(event, "clickCount") % 2 == 0))
        nk_input_button(ctx, NK_BUTTON_DOUBLE, x, y, down);
    nk_input_button(ctx, button, x, y, down);
}

/* Somebody else receives the releases from now on. */
static void
nkp_release_everything(struct nk_system *p)
{
    const struct nk_vec2 at = p->gui->ctx.input.mouse.pos;
    unsigned int key;
    int button;
    for (key = 0; key < 256; ++key) nkp_key_up(p, key);
    nkp_modifiers(p, 0);
    for (button = 0; button < NK_BUTTON_MAX; ++button)
        nk_input_button(&p->gui->ctx, (enum nk_buttons)button, (int)at.x,
            (int)at.y, 0);
    nkp_show_pointer(p, 0);
}
