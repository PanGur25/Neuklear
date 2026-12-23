/*
 * neuklear_xcb.h - Neuklear with XCB windows and Cairo drawing
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where a public domain dedication is not recognised, the MIT-0 licence
 * (MIT No Attribution) applies instead. No warranty of any kind.
 *
 * Two parts that work independently of each other:
 *   nk_xcb_*    a window and its events
 *   nk_cairo_*  draws Neuklear commands on any Cairo surface
 *
 * Include "neuklear.h" first, with NK_INCLUDE_FIXED_TYPES and
 * NK_INCLUDE_DEFAULT_ALLOCATOR. In exactly one .c file define
 * NK_XCB_CAIRO_IMPLEMENTATION before including this header. Libraries:
 * cairo, freetype2, xcb, xcb-xkb, xkbcommon, xkbcommon-x11.
 *
 * Start:  nk_xcb_init, nk_xcb_create_cairo_surface, nk_cairo_init, then
 *         nk_init_default with the font from nk_cairo_default_font.
 * Frame:  nk_xcb_handle_event; on PAINT nk_cairo_damage; on RESIZED
 *         nk_xcb_resize_cairo_surface; build the interface;
 *         nk_cairo_render; nk_xcb_render; nk_clear.
 * End:    nk_free, nk_cairo_free, nk_xcb_free.
 *
 * NK_XCB_FPS, if defined before the implementation, is the highest number of
 * frames per second (30 by default, 0 for no limit).
 */
#ifndef NK_XCB_CAIRO_H_
#define NK_XCB_CAIRO_H_

enum nk_xcb_event_type {
    NK_XCB_EVENT_PAINT = 0x02,   /* the window has to be drawn again */
    NK_XCB_EVENT_RESIZED = 0x04, /* width or height changed */
    NK_XCB_EVENT_STOP = 0x08,    /* window closed or connection lost */
    NK_XCB_CLIENT_MESSAGE = 0x10 /* see last_client_message */
};

struct nk_xcb_context;
struct nk_cairo_context;

/* All functions accept a NULL context. */

NK_API struct nk_xcb_context *nk_xcb_init(const char *title, int x, int y,
    int width, int height);
NK_API void nk_xcb_free(struct nk_xcb_context *xcb);
/* Waits for at least one event and handles all that have arrived. Calls
 * nk_input_begin() and nk_input_end(). Returns nk_xcb_event_type bits. */
NK_API int nk_xcb_handle_event(struct nk_xcb_context *xcb,
    struct nk_context *nk);
/* Sends the drawing to the server, not more often than NK_XCB_FPS. */
NK_API void nk_xcb_render(struct nk_xcb_context *xcb);
NK_API void nk_xcb_size(struct nk_xcb_context *xcb, int *width, int *height);
/* Returns a cairo_surface_t* for the window, NULL on failure. */
NK_API void *nk_xcb_create_cairo_surface(struct nk_xcb_context *xcb);
NK_API void nk_xcb_resize_cairo_surface(struct nk_xcb_context *xcb,
    void *surface);

/* background: read again for each drawn frame, has to stay valid.
 * font_file:  any font FreeType reads; NULL for the default font of Cairo.
 * font_size:  0 or less means 11.
 * surface:    a cairo_surface_t*. It belongs to the context afterwards; if
 *             this function returns NULL it still belongs to the caller. */
NK_API struct nk_cairo_context *nk_cairo_init(struct nk_color *background,
    const char *font_file, double font_size, void *surface);
NK_API void nk_cairo_free(struct nk_cairo_context *cairo);
NK_API struct nk_user_font *nk_cairo_default_font(
    struct nk_cairo_context *cairo);
NK_API void *nk_cairo_surface(struct nk_cairo_context *cairo);

/* Makes the next nk_cairo_render() draw in any case.
 *
 * A frame with the same commands as the last one is not drawn again. That
 * cannot take into account what the commands refer to: call this after
 * changing the pixels of an image, or when a custom drawing callback would
 * draw something else than before. */
NK_API void nk_cairo_damage(struct nk_cairo_context *cairo);

/* Returns 1 if the frame was drawn, 0 if nothing had changed.
 *
 * Images: img.handle.ptr points to img.w * img.h pixels in the format
 * CAIRO_FORMAT_ARGB32 with the row length that Cairo prescribes for it.
 * Custom commands: the callback gets a cairo_t* of its own as canvas. */
NK_API int nk_cairo_render(struct nk_cairo_context *cairo,
    struct nk_context *nk);

#endif /* NK_XCB_CAIRO_H_ */

#if defined(NK_XCB_CAIRO_IMPLEMENTATION) && !defined(NK_XCB_CAIRO_IMPLEMENTED_)
#define NK_XCB_CAIRO_IMPLEMENTED_

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <xcb/xcb.h>
#define explicit explicit_ /* a field in this header, a keyword in C++ */
#include <xcb/xkb.h>
#undef explicit
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-x11.h>
#include <cairo.h>
#include <cairo-xcb.h>
#include <cairo-ft.h>

#ifndef NK_XCB_FPS
#define NK_XCB_FPS 30
#endif

/* ==================================================================== XCB */

enum {
    XC_WM_PROTOCOLS, XC_WM_DELETE, XC_NET_WM_NAME, XC_UTF8, XC_ATOMS
};

struct nk_xcb_context {
    xcb_connection_t *connection;
    xcb_window_t window;
    xcb_visualtype_t *visual;
    xcb_atom_t atoms[XC_ATOMS];
    int width, height;
    cairo_device_t *device; /* what Cairo keeps about the connection */
    /* The last message that was not meant for this file. */
    xcb_client_message_event_t last_client_message;

    /* keyboard; "state" is NULL when the server has no usable XKB */
    struct xkb_context *xkb;
    struct xkb_keymap *keymap;
    struct xkb_state *state;
    int32_t keyboard;
    unsigned char xkb_event; /* type of all XKB events, 0 without XKB */
    unsigned char held[256][2]; /* what each key did when it went down */
    int replace_mode;
    char *text; /* typed, but not yet accepted by Neuklear */
    size_t text_len, text_room;

#ifdef CLOCK_MONOTONIC
    int has_drawn;
    struct timespec last_frame;
#endif
};

/* --------------------------------------------------------------- keyboard */

static void
xc_unload_keymap(struct nk_xcb_context *x)
{
    xkb_state_unref(x->state);
    xkb_keymap_unref(x->keymap);
    x->state = 0;
    x->keymap = 0;
}

/* Takes keymap and current state from the server. */
static void
xc_load_keymap(struct nk_xcb_context *x)
{
    struct xkb_keymap *keymap = xkb_x11_keymap_new_from_device(x->xkb,
        x->connection, x->keyboard, XKB_KEYMAP_COMPILE_NO_FLAGS);
    struct xkb_state *state;
    if (!keymap) return;
    state = xkb_x11_state_new_from_device(keymap, x->connection, x->keyboard);
    if (!state) {
        xkb_keymap_unref(keymap);
        return;
    }
    xc_unload_keymap(x);
    x->keymap = keymap;
    x->state = state;
}

static void
xc_open_keyboard(struct nk_xcb_context *x)
{
    const uint16_t events = XCB_XKB_EVENT_TYPE_NEW_KEYBOARD_NOTIFY |
        XCB_XKB_EVENT_TYPE_MAP_NOTIFY | XCB_XKB_EVENT_TYPE_STATE_NOTIFY;
    const uint16_t map_parts = XCB_XKB_MAP_PART_KEY_TYPES |
        XCB_XKB_MAP_PART_KEY_SYMS | XCB_XKB_MAP_PART_MODIFIER_MAP |
        XCB_XKB_MAP_PART_EXPLICIT_COMPONENTS | XCB_XKB_MAP_PART_KEY_ACTIONS |
        XCB_XKB_MAP_PART_VIRTUAL_MODS | XCB_XKB_MAP_PART_VIRTUAL_MOD_MAP;
    uint8_t first = 0;

    if (!xkb_x11_setup_xkb_extension(x->connection,
        XKB_X11_MIN_MAJOR_XKB_VERSION, XKB_X11_MIN_MINOR_XKB_VERSION,
        XKB_X11_SETUP_XKB_EXTENSION_NO_FLAGS, 0, 0, &first, 0)) return;
    x->xkb = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (!x->xkb) return;
    x->keyboard = xkb_x11_get_core_keyboard_device_id(x->connection);
    if (x->keyboard < 0) return;
    x->xkb_event = first;
    /* Select first, load afterwards: no change can slip through between. */
    xcb_xkb_select_events(x->connection, (uint16_t)x->keyboard, events, 0,
        events, map_parts, map_parts, 0);
    /* a key that is held down repeats only its press, not the release */
    free(xcb_xkb_per_client_flags_reply(x->connection,
        xcb_xkb_per_client_flags(x->connection, (uint16_t)x->keyboard,
            XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT,
            XCB_XKB_PER_CLIENT_FLAG_DETECTABLE_AUTO_REPEAT, 0, 0, 0), 0));
    xc_load_keymap(x);
}

static void
xc_xkb_event(struct nk_xcb_context *x, const xcb_generic_event_t *event)
{
    /* all XKB events share a type, the second byte tells them apart */
    switch (event->pad0) {
    case XCB_XKB_NEW_KEYBOARD_NOTIFY:
    case XCB_XKB_MAP_NOTIFY:
        xc_load_keymap(x);
        break;
    case XCB_XKB_STATE_NOTIFY: {
        const xcb_xkb_state_notify_event_t *s =
            (const xcb_xkb_state_notify_event_t*)(const void*)event;
        if (x->state)
            xkb_state_update_mask(x->state, s->baseMods, s->latchedMods,
                s->lockedMods, (xkb_layout_index_t)(int32_t)s->baseGroup,
                (xkb_layout_index_t)(int32_t)s->latchedGroup, s->lockedGroup);
    } break;
    default: break;
    }
}

static int
xc_ctrl_is_down(struct nk_xcb_context *x)
{
    return xkb_state_mod_name_is_active(x->state, XKB_MOD_NAME_CTRL,
        XKB_STATE_MODS_EFFECTIVE) > 0;
}

/* Symbol of a key without modifiers. */
static xkb_keysym_t
xc_plain_symbol(struct nk_xcb_context *x, xkb_keycode_t code,
    xkb_layout_index_t layout)
{
    const xkb_keysym_t *symbols = 0;
    const int n = xkb_keymap_key_get_syms_by_level(x->keymap, code, layout, 0,
        &symbols);
    return n == 1 ? symbols[0] : (xkb_keysym_t)XKB_KEY_NoSymbol;
}

static char
xc_letter_of(xkb_keysym_t s)
{
    if (s >= XKB_KEY_a && s <= XKB_KEY_z) return (char)('a' + (s - XKB_KEY_a));
    if (s >= XKB_KEY_A && s <= XKB_KEY_Z) return (char)('a' + (s - XKB_KEY_A));
    return 0;
}

/* The Latin letter of a key: from the active layout, otherwise from another
 * configured one, otherwise from the place on a US keyboard. */
static char
xc_latin_letter(struct nk_xcb_context *x, xkb_keycode_t code)
{
    static const struct { unsigned char code; char letter; } us[] = {
        /* evdev key codes of the letters that mean something here */
        {24, 'q'}, {26, 'e'}, {27, 'r'}, {38, 'a'}, {52, 'z'}, {53, 'x'},
        {54, 'c'}, {55, 'v'}, {56, 'b'}
    };
    const xkb_layout_index_t count =
        xkb_keymap_num_layouts_for_key(x->keymap, code);
    xkb_layout_index_t layout = xkb_state_key_get_layout(x->state, code);
    char letter;
    size_t i;
    if (layout != XKB_LAYOUT_INVALID) {
        letter = xc_letter_of(xc_plain_symbol(x, code, layout));
        if (letter) return letter;
    }
    for (layout = 0; layout < count; ++layout) {
        letter = xc_letter_of(xc_plain_symbol(x, code, layout));
        if (letter) return letter;
    }
    for (i = 0; i < sizeof(us) / sizeof(us[0]); ++i)
        if (us[i].code == code) return us[i].letter;
    return 0;
}

/* Which Neuklear keys a key press stands for; up to two. */
static void
xc_translate(struct nk_xcb_context *x, xkb_keycode_t code,
    unsigned char out[2])
{
    const int ctrl = xc_ctrl_is_down(x);
    const xkb_layout_index_t layout = xkb_state_key_get_layout(x->state, code);
    xkb_keysym_t s = XKB_KEY_NoSymbol;
    int a = NK_KEY_NONE, b = NK_KEY_NONE;

    if (layout != XKB_LAYOUT_INVALID) s = xc_plain_symbol(x, code, layout);
    if (s >= XKB_KEY_KP_Space && s <= XKB_KEY_KP_Equal) /* Num Lock decides */
        s = xkb_state_key_get_one_sym(x->state, code);
    switch (s) {
    case XKB_KEY_Shift_L: case XKB_KEY_Shift_R: a = NK_KEY_SHIFT; break;
    case XKB_KEY_Control_L: case XKB_KEY_Control_R: a = NK_KEY_CTRL; break;
    case XKB_KEY_Alt_L: case XKB_KEY_Alt_R: a = NK_KEY_ALT; break;
    case XKB_KEY_Delete: case XKB_KEY_KP_Delete: a = NK_KEY_DEL; break;
    case XKB_KEY_Return: case XKB_KEY_KP_Enter: a = NK_KEY_ENTER; break;
    case XKB_KEY_Tab: case XKB_KEY_ISO_Left_Tab: a = NK_KEY_TAB; break;
    case XKB_KEY_BackSpace: a = NK_KEY_BACKSPACE; break;
    case XKB_KEY_Up: case XKB_KEY_KP_Up: a = NK_KEY_UP; break;
    case XKB_KEY_Down: case XKB_KEY_KP_Down: a = NK_KEY_DOWN; break;
    case XKB_KEY_Left: case XKB_KEY_KP_Left:
        a = ctrl ? NK_KEY_TEXT_WORD_LEFT : NK_KEY_LEFT;
        break;
    case XKB_KEY_Right: case XKB_KEY_KP_Right:
        a = ctrl ? NK_KEY_TEXT_WORD_RIGHT : NK_KEY_RIGHT;
        break;
    case XKB_KEY_Home: case XKB_KEY_KP_Home:
        a = NK_KEY_TEXT_START; b = NK_KEY_SCROLL_START;
        break;
    case XKB_KEY_End: case XKB_KEY_KP_End:
        a = NK_KEY_TEXT_END; b = NK_KEY_SCROLL_END;
        break;
    case XKB_KEY_Page_Up: case XKB_KEY_KP_Page_Up:
        a = NK_KEY_SCROLL_UP;
        break;
    case XKB_KEY_Page_Down: case XKB_KEY_KP_Page_Down:
        a = NK_KEY_SCROLL_DOWN;
        break;
    case XKB_KEY_Escape: a = NK_KEY_TEXT_RESET_MODE; break;
    case XKB_KEY_Insert: case XKB_KEY_KP_Insert:
        a = x->replace_mode ? NK_KEY_TEXT_REPLACE_MODE :
            NK_KEY_TEXT_INSERT_MODE;
        x->replace_mode = !x->replace_mode;
        break;
    default:
        if (s >= XKB_KEY_F1 && s <= XKB_KEY_F12) {
            a = NK_KEY_F1 + (int)(s - XKB_KEY_F1);
        } else if (ctrl) {
            switch (xc_latin_letter(x, code)) {
            case 'a': a = NK_KEY_TEXT_SELECT_ALL; break;
            case 'b': a = NK_KEY_TEXT_LINE_START; break;
            case 'c': a = NK_KEY_COPY; break;
            case 'e': a = NK_KEY_TEXT_LINE_END; break;
            case 'r': a = NK_KEY_TEXT_REDO; break;
            case 'v': a = NK_KEY_PASTE; break;
            case 'x': a = NK_KEY_CUT; break;
            case 'z': a = NK_KEY_TEXT_UNDO; break;
            default: break;
            }
        }
        break;
    }
    out[0] = (unsigned char)a;
    out[1] = (unsigned char)b;
}

/* Hands over waiting text, as much as Neuklear takes in one frame. */
static void
xc_pass_text(struct nk_xcb_context *x, struct nk_context *nk)
{
    size_t at = 0;
    while (at < x->text_len) {
        nk_rune rune = 0;
        const size_t left = x->text_len - at;
        const int n = nk_utf_decode(x->text + at, &rune,
            left > 8 ? 8 : (int)left);
        if (n <= 0) {
            at = x->text_len;
            break;
        }
        if (nk->input.keyboard.text_len + n >= NK_INPUT_MAX) break;
        nk_input_unicode(nk, rune);
        at += (size_t)n;
    }
    x->text_len -= at;
    if (x->text_len) memmove(x->text, x->text + at, x->text_len);
}

static void
xc_type(struct nk_xcb_context *x, struct nk_context *nk, xkb_keycode_t code)
{
    const nk_rune first = xkb_state_key_get_utf32(x->state, code);
    int len;
    /* control characters come as keys, not as text */
    if (first < 0x20 || (first >= 0x7F && first < 0xA0)) {
        /* 0 also stands for a key that gives several characters */
        if (first || xkb_state_key_get_utf8(x->state, code, 0, 0) < 2) return;
    }
    if (xc_ctrl_is_down(x)) return;
    len = xkb_state_key_get_utf8(x->state, code, 0, 0);
    if (len <= 0) return;
    if (x->text_len + (size_t)len + 1 > x->text_room) {
        const size_t room = 2 * (x->text_len + (size_t)len + 1);
        char *bigger = (char*)realloc(x->text, room);
        if (!bigger) return;
        x->text = bigger;
        x->text_room = room;
    }
    xkb_state_key_get_utf8(x->state, code, x->text + x->text_len,
        (size_t)len + 1);
    x->text_len += (size_t)len;
    xc_pass_text(x, nk);
}

static void
xc_key_down(struct nk_xcb_context *x, struct nk_context *nk, unsigned int code)
{
    unsigned char *held = x->held[code & 255];
    int i;
    if (!x->state) return;
    /* already down: automatic repeat of the same action */
    if (!held[0]) xc_translate(x, code, held);
    for (i = 0; i < 2; ++i)
        if (held[i]) nk_input_key(nk, (enum nk_keys)held[i], 1);
    xc_type(x, nk, code);
}

static void
xc_key_up(struct nk_xcb_context *x, struct nk_context *nk, unsigned int code)
{
    int i, other;
    for (i = 0; i < 2; ++i) {
        const unsigned char action = x->held[code & 255][i];
        x->held[code & 255][i] = NK_KEY_NONE;
        if (!action) continue;
        /* another key with the same meaning may still be down */
        for (other = 0; other < 256; ++other)
            if (x->held[other][0] == action || x->held[other][1] == action)
                break;
        if (other == 256) nk_input_key(nk, (enum nk_keys)action, 0);
    }
}

/* ------------------------------------------------------------------ mouse */

static void
xc_button(struct nk_context *nk, const xcb_button_press_event_t *b, int down)
{
    switch (b->detail) {
    case 1: nk_input_button(nk, NK_BUTTON_LEFT, b->event_x, b->event_y, down);
        break;
    case 2: nk_input_button(nk, NK_BUTTON_MIDDLE, b->event_x, b->event_y, down);
        break;
    case 3: nk_input_button(nk, NK_BUTTON_RIGHT, b->event_x, b->event_y, down);
        break;
    case 8: nk_input_button(nk, NK_BUTTON_X1, b->event_x, b->event_y, down);
        break;
    case 9: nk_input_button(nk, NK_BUTTON_X2, b->event_x, b->event_y, down);
        break;
    /* one notch of the wheel is a press and a release */
    case 4: if (down) nk_input_scroll(nk, nk_vec2(0, 1)); break;
    case 5: if (down) nk_input_scroll(nk, nk_vec2(0, -1)); break;
    case 6: if (down) nk_input_scroll(nk, nk_vec2(1, 0)); break;
    case 7: if (down) nk_input_scroll(nk, nk_vec2(-1, 0)); break;
    default: break;
    }
}

/* ----------------------------------------------------------------- events */

static int
xc_handle(struct nk_xcb_context *x, struct nk_context *nk,
    const xcb_generic_event_t *event)
{
    const void *e = event;
    const int type = event->response_type & 0x7F; /* top bit: XSendEvent */
    if (type == 0) return 0; /* a failed request of the past */
    if (x->xkb_event && type == x->xkb_event) {
        xc_xkb_event(x, event);
        return 0;
    }
    switch (type) {
    case XCB_KEY_PRESS:
        xc_key_down(x, nk, ((const xcb_key_press_event_t*)e)->detail);
        return 0;
    case XCB_KEY_RELEASE:
        xc_key_up(x, nk, ((const xcb_key_release_event_t*)e)->detail);
        return 0;
    case XCB_BUTTON_PRESS:
    case XCB_BUTTON_RELEASE:
        xc_button(nk, (const xcb_button_press_event_t*)e,
            type == XCB_BUTTON_PRESS);
        return 0;
    case XCB_MOTION_NOTIFY: {
        const xcb_motion_notify_event_t *m =
            (const xcb_motion_notify_event_t*)e;
        nk_input_motion(nk, m->event_x, m->event_y);
        return 0;
    }
    case XCB_ENTER_NOTIFY: {
        const xcb_enter_notify_event_t *m = (const xcb_enter_notify_event_t*)e;
        nk_input_motion(nk, m->event_x, m->event_y);
        return 0;
    }
    case XCB_FOCUS_OUT: {
        /* somebody else receives the releases from now on */
        unsigned int code;
        for (code = 0; code < 256; ++code) xc_key_up(x, nk, code);
        return 0;
    }
    case XCB_EXPOSE:
    case XCB_MAP_NOTIFY:
    case XCB_REPARENT_NOTIFY:
        return NK_XCB_EVENT_PAINT;
    case XCB_CONFIGURE_NOTIFY: {
        const xcb_configure_notify_event_t *c =
            (const xcb_configure_notify_event_t*)e;
        if (c->width == x->width && c->height == x->height) return 0;
        x->width = c->width;
        x->height = c->height;
        return NK_XCB_EVENT_RESIZED;
    }
    case XCB_DESTROY_NOTIFY:
        return NK_XCB_EVENT_STOP;
    case XCB_CLIENT_MESSAGE: {
        const xcb_client_message_event_t *m =
            (const xcb_client_message_event_t*)e;
        if (m->type == x->atoms[XC_WM_PROTOCOLS] && m->format == 32 &&
            m->data.data32[0] == x->atoms[XC_WM_DELETE])
            return NK_XCB_EVENT_STOP;
        x->last_client_message = *m;
        return NK_XCB_CLIENT_MESSAGE;
    }
    default: return 0;
    }
}

NK_API int
nk_xcb_handle_event(struct nk_xcb_context *xcb, struct nk_context *nk)
{
    xcb_generic_event_t *event;
    int result = 0;
    if (!xcb || !nk) return NK_XCB_EVENT_STOP;
    memset(&xcb->last_client_message, 0, sizeof(xcb->last_client_message));
    /* sends what is still waiting: the server cannot answer otherwise */
    xcb_flush(xcb->connection);
    nk_input_begin(nk);
    /* text that did not fit into the last frame is as good as an event */
    if (xcb->text_len) {
        xc_pass_text(xcb, nk);
        event = xcb_poll_for_event(xcb->connection);
    } else {
        event = xcb_wait_for_event(xcb->connection);
    }
    while (event) {
        result |= xc_handle(xcb, nk, event);
        free(event);
        event = xcb_poll_for_event(xcb->connection);
    }
    nk_input_end(nk);
    if (xcb_connection_has_error(xcb->connection))
        result |= NK_XCB_EVENT_STOP;
    return result;
}

/* ----------------------------------------------------------------- window */

static void
xc_set_title(struct nk_xcb_context *x, const char *title)
{
    const uint32_t length = (uint32_t)strlen(title);
    xcb_atom_t type = XCB_ATOM_STRING; /* that is Latin-1 */
    uint32_t i;
    for (i = 0; i < length; ++i)
        if ((unsigned char)title[i] >= 0x80) type = x->atoms[XC_UTF8];
    xcb_change_property(x->connection, XCB_PROP_MODE_REPLACE, x->window,
        XCB_ATOM_WM_NAME, type, 8, length, title);
    xcb_change_property(x->connection, XCB_PROP_MODE_REPLACE, x->window,
        x->atoms[XC_NET_WM_NAME], x->atoms[XC_UTF8], 8, length, title);
}

static int
xc_load_atoms(struct nk_xcb_context *x)
{
    static const char *const names[XC_ATOMS] =
        {"WM_PROTOCOLS", "WM_DELETE_WINDOW", "_NET_WM_NAME", "UTF8_STRING"};
    xcb_intern_atom_cookie_t asked[XC_ATOMS];
    int i, ok = 1;
    for (i = 0; i < XC_ATOMS; ++i)
        asked[i] = xcb_intern_atom(x->connection, 0,
            (uint16_t)strlen(names[i]), names[i]);
    for (i = 0; i < XC_ATOMS; ++i) {
        xcb_intern_atom_reply_t *reply =
            xcb_intern_atom_reply(x->connection, asked[i], 0);
        if (reply) x->atoms[i] = reply->atom;
        else ok = 0;
        free(reply);
    }
    return ok;
}

static xcb_visualtype_t*
xc_find_visual(const xcb_screen_t *screen)
{
    xcb_depth_iterator_t d = xcb_screen_allowed_depths_iterator(screen);
    for (; d.rem; xcb_depth_next(&d)) {
        xcb_visualtype_iterator_t v = xcb_depth_visuals_iterator(d.data);
        for (; v.rem; xcb_visualtype_next(&v))
            if (v.data->visual_id == screen->root_visual) return v.data;
    }
    return 0;
}

NK_API struct nk_xcb_context*
nk_xcb_init(const char *title, int x, int y, int width, int height)
{
    struct nk_xcb_context *ctx;
    xcb_screen_iterator_t screen;
    xcb_generic_error_t *error;
    int number = 0;
    uint32_t values[2];

    ctx = (struct nk_xcb_context*)calloc(1, sizeof(*ctx));
    if (!ctx) return 0;
    ctx->width = width > 0 ? width : 1;
    ctx->height = height > 0 ? height : 1;
    /* never NULL, has to be disconnected even when it failed */
    ctx->connection = xcb_connect(0, &number);
    if (xcb_connection_has_error(ctx->connection)) goto failed;
    screen = xcb_setup_roots_iterator(xcb_get_setup(ctx->connection));
    for (; number > 0 && screen.rem > 1; --number) xcb_screen_next(&screen);
    if (!screen.rem) goto failed;
    ctx->visual = xc_find_visual(screen.data);
    if (!ctx->visual || !xc_load_atoms(ctx)) goto failed;

    ctx->window = xcb_generate_id(ctx->connection);
    values[0] = XCB_GRAVITY_NORTH_WEST; /* no flash while resizing */
    values[1] = XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_STRUCTURE_NOTIFY |
        XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE |
        XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE |
        XCB_EVENT_MASK_POINTER_MOTION | XCB_EVENT_MASK_ENTER_WINDOW |
        XCB_EVENT_MASK_FOCUS_CHANGE;
    error = xcb_request_check(ctx->connection, xcb_create_window_checked(
        ctx->connection, XCB_COPY_FROM_PARENT, ctx->window, screen.data->root,
        (int16_t)x, (int16_t)y, (uint16_t)ctx->width, (uint16_t)ctx->height,
        0, XCB_WINDOW_CLASS_INPUT_OUTPUT, screen.data->root_visual,
        XCB_CW_BIT_GRAVITY | XCB_CW_EVENT_MASK, values));
    if (error) {
        free(error);
        goto failed;
    }
    xc_set_title(ctx, title ? title : "");
    xcb_change_property(ctx->connection, XCB_PROP_MODE_REPLACE, ctx->window,
        ctx->atoms[XC_WM_PROTOCOLS], XCB_ATOM_ATOM, 32, 1,
        &ctx->atoms[XC_WM_DELETE]);
    xc_open_keyboard(ctx);
    xcb_map_window(ctx->connection, ctx->window);
    xcb_flush(ctx->connection);
    return ctx;

failed:
    xcb_disconnect(ctx->connection);
    free(ctx);
    return 0;
}

NK_API void
nk_xcb_free(struct nk_xcb_context *xcb)
{
    if (!xcb) return;
    /* Cairo would go on using the connection after it is closed */
    if (xcb->device) {
        cairo_device_finish(xcb->device);
        cairo_device_destroy(xcb->device);
    }
    xc_unload_keymap(xcb);
    xkb_context_unref(xcb->xkb);
    free(xcb->text);
    xcb_destroy_window(xcb->connection, xcb->window);
    xcb_flush(xcb->connection);
    xcb_disconnect(xcb->connection);
    free(xcb);
}

NK_API void
nk_xcb_size(struct nk_xcb_context *xcb, int *width, int *height)
{
    if (width) *width = xcb ? xcb->width : 0;
    if (height) *height = xcb ? xcb->height : 0;
}

NK_API void*
nk_xcb_create_cairo_surface(struct nk_xcb_context *xcb)
{
    cairo_surface_t *s;
    if (!xcb) return 0;
    s = cairo_xcb_surface_create(xcb->connection, xcb->window, xcb->visual,
        xcb->width, xcb->height);
    if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(s);
        return 0;
    }
    if (!xcb->device)
        xcb->device = cairo_device_reference(cairo_surface_get_device(s));
    return s;
}

NK_API void
nk_xcb_resize_cairo_surface(struct nk_xcb_context *xcb, void *surface)
{
    if (!xcb || !surface) return;
    cairo_xcb_surface_set_size((cairo_surface_t*)surface, xcb->width,
        xcb->height);
}

/* CLOCK_MONOTONIC is a macro wherever POSIX clocks and nanosleep() are
 * available; elsewhere the frame rate is not limited. */
#ifdef CLOCK_MONOTONIC
static void
xc_limit_rate(struct nk_xcb_context *x)
{
    const double shortest = NK_XCB_FPS > 0 ? 1.0 / (NK_XCB_FPS + 0.0) : 0;
    struct timespec now, pause;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return;
    while (x->has_drawn) {
        const double left = shortest -
            (difftime(now.tv_sec, x->last_frame.tv_sec) +
            (double)(now.tv_nsec - x->last_frame.tv_nsec) * 1e-9);
        if (!(left > 0) || left > shortest) break;
        pause.tv_sec = (time_t)left;
        pause.tv_nsec = (long)((left - (double)pause.tv_sec) * 1e9);
        nanosleep(&pause, 0); /* may end early because of a signal */
        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return;
        if (pause.tv_sec == 0 && pause.tv_nsec < 1000) break;
    }
    x->last_frame = now;
    x->has_drawn = 1;
}
#endif

NK_API void
nk_xcb_render(struct nk_xcb_context *xcb)
{
    if (!xcb) return;
#ifdef CLOCK_MONOTONIC
    xc_limit_rate(xcb);
#endif
    xcb_flush(xcb->connection);
}

/* ================================================================== Cairo */

struct nk_cairo_context {
    cairo_surface_t *surface;
    const struct nk_color *background;
    cairo_scaled_font_t *font;
    double ascent;
    struct nk_user_font nk_font;

    /* the last drawn frame: its commands, where they began, its size */
    nk_byte *seen;
    nk_size seen_len, seen_room, seen_first;
    double width, height;
    int damaged;
};

/* What the drawing of one frame needs. */
struct ca_frame {
    struct nk_cairo_context *owner;
    cairo_surface_t *canvas;
    cairo_t *pen;
    int clipped;
    double cx, cy, cw, ch;
};

/* ------------------------------------------------------------------- font */

/* Cairo may use a font face longer than we do, it has a cache. The FreeType
 * objects therefore belong to the face and go when Cairo drops it. */
struct ca_font_file {
    FT_Library library;
    FT_Face face;
};

static void
ca_close_font_file(void *data)
{
    struct ca_font_file *f = (struct ca_font_file*)data;
    if (f->face) FT_Done_Face(f->face);
    if (f->library) FT_Done_FreeType(f->library);
    free(f);
}

static cairo_font_face_t*
ca_open_font_file(const char *path)
{
    static const cairo_user_data_key_t key = {0};
    cairo_font_face_t *face;
    struct ca_font_file *f = (struct ca_font_file*)calloc(1, sizeof(*f));
    if (!f) return 0;
    if (FT_Init_FreeType(&f->library)) {
        f->library = 0;
        ca_close_font_file(f);
        return 0;
    }
    if (FT_New_Face(f->library, path, 0, &f->face)) {
        f->face = 0;
        ca_close_font_file(f);
        return 0;
    }
    face = cairo_ft_font_face_create_for_ft_face(f->face, 0);
    if (cairo_font_face_set_user_data(face, &key, f, ca_close_font_file)) {
        cairo_font_face_destroy(face);
        ca_close_font_file(f);
        return 0;
    }
    return face;
}

/* Copies text as valid UTF-8 with a terminating zero. Cairo puts a font out
 * of use when it meets a bad sequence. "small" is used if it is enough,
 * otherwise the result has to be freed. */
static char*
ca_clean_text(const char *text, int len, char *small, size_t small_size)
{
    char *out = small;
    size_t used = 0;
    int at = 0;
    if (len < 0) len = 0;
    /* a bad byte becomes U+FFFD, that is three bytes */
    if ((size_t)len * 3 + NK_UTF_SIZE + 1 > small_size) {
        out = (char*)malloc((size_t)len * 3 + NK_UTF_SIZE + 1);
        if (!out) return 0;
    }
    while (at < len) {
        nk_rune rune = 0;
        const int n = nk_utf_decode(text + at, &rune, len - at);
        if (n <= 0) break; /* cut off in the middle */
        if (rune < 0x20) rune = ' ';
        used += (size_t)nk_utf_encode(rune, out + used, NK_UTF_SIZE);
        at += n;
    }
    out[used] = 0;
    return out;
}

static float
ca_text_width(nk_handle handle, float height, const char *text, int len)
{
    const struct nk_cairo_context *c =
        (const struct nk_cairo_context*)handle.ptr;
    cairo_text_extents_t size;
    char small[256];
    char *clean;
    if (!c || !text || len <= 0) return 0;
    clean = ca_clean_text(text, len, small, sizeof(small));
    if (!clean) return 0;
    cairo_scaled_font_text_extents(c->font, clean, &size);
    if (clean != small) free(clean);
    return (float)(size.x_advance * height / c->nk_font.height);
}

/* ----------------------------------------------------------------- shapes */

static void
ca_color(cairo_t *cr, struct nk_color c)
{
    cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0,
        c.a / 255.0);
}

/* Prepares lines through whole coordinates. Odd widths go through the middle
 * of pixels and even ones between them, so upright lines stay sharp. */
static double
ca_line_style(cairo_t *cr, struct nk_color c, int thick)
{
    if (thick < 1) thick = 1;
    ca_color(cr, c);
    cairo_set_line_width(cr, thick);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(cr, thick == 1 ? CAIRO_LINE_CAP_SQUARE :
        CAIRO_LINE_CAP_ROUND);
    return (thick & 1) ? 0.5 : 0.0;
}

static void
ca_box_path(cairo_t *cr, double x, double y, double w, double h, double r)
{
    const double quarter = 1.57079632679489661923;
    const double most = (w < h ? w : h) / 2;
    if (r > most) r = most;
    if (r <= 0) {
        cairo_rectangle(cr, x, y, w, h);
        return;
    }
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -quarter, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, quarter);
    cairo_arc(cr, x + r, y + h - r, r, quarter, 2 * quarter);
    cairo_arc(cr, x + r, y + r, r, 2 * quarter, 3 * quarter);
    cairo_close_path(cr);
}

/* The scale is undone before the path is used, so an outline is equally wide
 * everywhere. Needs w > 0 and h > 0. */
static void
ca_ellipse_path(cairo_t *cr, double x, double y, double w, double h)
{
    cairo_matrix_t before;
    cairo_get_matrix(cr, &before);
    cairo_translate(cr, x + w / 2, y + h / 2);
    cairo_scale(cr, w / 2, h / 2);
    cairo_new_sub_path(cr);
    cairo_arc(cr, 0, 0, 1, 0, 6.28318530717958647692);
    cairo_close_path(cr);
    cairo_set_matrix(cr, &before);
}

/* Outlines of boxes and ellipses lie inside of the given area. */
static void
ca_outline(cairo_t *cr, int x, int y, int w, int h, int rounding, int thick,
    int ellipse, struct nk_color c)
{
    const double t = thick < 1 ? 1 : thick;
    if (w <= 0 || h <= 0) return;
    if (t >= w || t >= h) { /* no hole left */
        ca_color(cr, c);
        if (ellipse) ca_ellipse_path(cr, x, y, w, h);
        else ca_box_path(cr, x, y, w, h, rounding);
        cairo_fill(cr);
        return;
    }
    ca_line_style(cr, c, thick);
    if (ellipse) {
        ca_ellipse_path(cr, x + t / 2, y + t / 2, w - t, h - t);
    } else {
        if (rounding <= 0) cairo_set_line_join(cr, CAIRO_LINE_JOIN_MITER);
        ca_box_path(cr, x + t / 2, y + t / 2, w - t, h - t,
            rounding - t / 2);
    }
    cairo_stroke(cr);
}

static int
ca_sector_path(cairo_t *cr, double cx, double cy, double r, const float *a)
{
    const double turn = 6.28318530717958647692;
    const double from = a[0];
    double sweep = (double)a[1] - a[0];
    /* also false for NaN */
    if (!(fabs(from) < 1.0e6 && fabs(sweep) < 2.0e6)) return 0;
    if (sweep > turn) sweep = turn;
    if (sweep < -turn) sweep = -turn;
    cairo_move_to(cr, cx, cy);
    if (sweep >= 0) cairo_arc(cr, cx, cy, r, from, from + sweep);
    else cairo_arc_negative(cr, cx, cy, r, from, from + sweep);
    cairo_close_path(cr);
    return 1;
}

static void
ca_points(cairo_t *cr, const struct nk_vec2 *p, int count, double shift,
    int closed)
{
    int i;
    for (i = 0; i < count; ++i)
        cairo_line_to(cr, p[i].x + shift, p[i].y + shift);
    if (closed && count) cairo_close_path(cr);
}

static void
ca_gradient(cairo_t *cr, const struct nk_command_rect_multi_color *q)
{
    struct nk_color c[4];
    cairo_pattern_t *mesh;
    const double x = q->x, y = q->y, w = q->w, h = q->h;
    unsigned int i;
    if (!q->w || !q->h) return;
    /* clockwise from the upper left, like the path below */
    c[0] = q->left; c[1] = q->top; c[2] = q->right; c[3] = q->bottom;
    mesh = cairo_pattern_create_mesh();
    cairo_mesh_pattern_begin_patch(mesh);
    cairo_mesh_pattern_move_to(mesh, x, y);
    cairo_mesh_pattern_line_to(mesh, x + w, y);
    cairo_mesh_pattern_line_to(mesh, x + w, y + h);
    cairo_mesh_pattern_line_to(mesh, x, y + h);
    for (i = 0; i < 4; ++i)
        cairo_mesh_pattern_set_corner_color_rgba(mesh, i, c[i].r / 255.0,
            c[i].g / 255.0, c[i].b / 255.0, c[i].a / 255.0);
    cairo_mesh_pattern_end_patch(mesh);
    cairo_set_source(cr, mesh);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);
    cairo_pattern_destroy(mesh);
}

/* -------------------------------------------------------- text and images */

static void
ca_text(struct ca_frame *f, const struct nk_command_text *t)
{
    const struct nk_cairo_context *c = f->owner;
    const double scale = t->height / c->nk_font.height;
    char small[256];
    char *clean;
    if (t->length <= 0 || !t->foreground.a || !(scale > 0)) return;
    clean = ca_clean_text(t->string, t->length, small, sizeof(small));
    if (!clean) return;
    ca_color(f->pen, t->foreground);
    cairo_set_scaled_font(f->pen, c->font);
    cairo_translate(f->pen, t->x, t->y);
    if (scale != 1) cairo_scale(f->pen, scale, scale);
    cairo_move_to(f->pen, 0, c->ascent);
    cairo_show_text(f->pen, clean);
    if (clean != small) free(clean);
}

static void
ca_image(cairo_t *cr, const struct nk_command_image *i)
{
    const struct nk_image *img = &i->img;
    const nk_ushort *region = img->region;
    cairo_surface_t *pixels, *part;
    if (!img->handle.ptr || !img->w || !img->h || !region[2] || !region[3] ||
        !i->w || !i->h) return;
    pixels = cairo_image_surface_create_for_data(
        (unsigned char*)img->handle.ptr, CAIRO_FORMAT_ARGB32, img->w, img->h,
        cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, img->w));
    /* a surface of its own: smoothing must not mix in what is next to it */
    part = cairo_surface_create_for_rectangle(pixels, region[0], region[1],
        region[2], region[3]);
    cairo_rectangle(cr, i->x, i->y, i->w, i->h);
    cairo_clip(cr);
    cairo_translate(cr, i->x, i->y);
    cairo_scale(cr, (double)i->w / region[2], (double)i->h / region[3]);
    cairo_set_source_surface(cr, part, 0, 0);
    cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_PAD);
    cairo_paint_with_alpha(cr, i->col.a / 255.0);
    /* let go of the user's memory before the user gets it back */
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_surface_finish(part);
    cairo_surface_destroy(part);
    cairo_surface_finish(pixels);
    cairo_surface_destroy(pixels);
}

/* --------------------------------------------------------------- commands */

static cairo_t*
ca_new_pen(const struct ca_frame *f)
{
    cairo_t *cr = cairo_create(f->canvas);
    if (f->clipped) {
        cairo_rectangle(cr, f->cx, f->cy, f->cw, f->ch);
        cairo_clip(cr);
    }
    return cr;
}

static void
ca_execute(struct ca_frame *f, const struct nk_command *cmd)
{
    cairo_t *cr = f->pen;
    double shift;
    switch (cmd->type) {
    case NK_COMMAND_LINE: {
        const struct nk_command_line *l = (const struct nk_command_line*)cmd;
        shift = ca_line_style(cr, l->color, l->line_thickness);
        cairo_move_to(cr, l->begin.x + shift, l->begin.y + shift);
        cairo_line_to(cr, l->end.x + shift, l->end.y + shift);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_CURVE: {
        const struct nk_command_curve *q = (const struct nk_command_curve*)cmd;
        shift = ca_line_style(cr, q->color, q->line_thickness);
        cairo_move_to(cr, q->begin.x + shift, q->begin.y + shift);
        cairo_curve_to(cr, q->ctrl[0].x + shift, q->ctrl[0].y + shift,
            q->ctrl[1].x + shift, q->ctrl[1].y + shift,
            q->end.x + shift, q->end.y + shift);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_RECT: {
        const struct nk_command_rect *r = (const struct nk_command_rect*)cmd;
        ca_outline(cr, r->x, r->y, r->w, r->h, r->rounding,
            r->line_thickness, 0, r->color);
    } break;
    case NK_COMMAND_RECT_FILLED: {
        const struct nk_command_rect_filled *r =
            (const struct nk_command_rect_filled*)cmd;
        ca_color(cr, r->color);
        ca_box_path(cr, r->x, r->y, r->w, r->h, r->rounding);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_RECT_MULTI_COLOR:
        ca_gradient(cr, (const struct nk_command_rect_multi_color*)cmd);
        break;
    case NK_COMMAND_CIRCLE: {
        const struct nk_command_circle *c =
            (const struct nk_command_circle*)cmd;
        ca_outline(cr, c->x, c->y, c->w, c->h, 0, c->line_thickness, 1,
            c->color);
    } break;
    case NK_COMMAND_CIRCLE_FILLED: {
        const struct nk_command_circle_filled *c =
            (const struct nk_command_circle_filled*)cmd;
        if (!c->w || !c->h) break;
        ca_color(cr, c->color);
        ca_ellipse_path(cr, c->x, c->y, c->w, c->h);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_ARC: {
        const struct nk_command_arc *a = (const struct nk_command_arc*)cmd;
        shift = ca_line_style(cr, a->color, a->line_thickness);
        if (ca_sector_path(cr, a->cx + shift, a->cy + shift, a->r, a->a))
            cairo_stroke(cr);
    } break;
    case NK_COMMAND_ARC_FILLED: {
        const struct nk_command_arc_filled *a =
            (const struct nk_command_arc_filled*)cmd;
        ca_color(cr, a->color);
        if (ca_sector_path(cr, a->cx, a->cy, a->r, a->a))
            cairo_fill(cr);
    } break;
    case NK_COMMAND_TRIANGLE: {
        const struct nk_command_triangle *t =
            (const struct nk_command_triangle*)cmd;
        shift = ca_line_style(cr, t->color, t->line_thickness);
        ca_points(cr, &t->a, 1, shift, 0);
        ca_points(cr, &t->b, 1, shift, 0);
        ca_points(cr, &t->c, 1, shift, 1);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_TRIANGLE_FILLED: {
        const struct nk_command_triangle_filled *t =
            (const struct nk_command_triangle_filled*)cmd;
        ca_color(cr, t->color);
        ca_points(cr, &t->a, 1, 0, 0);
        ca_points(cr, &t->b, 1, 0, 0);
        ca_points(cr, &t->c, 1, 0, 1);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_POLYGON: {
        const struct nk_command_polygon *p =
            (const struct nk_command_polygon*)cmd;
        shift = ca_line_style(cr, p->color, p->line_thickness);
        ca_points(cr, p->points, p->point_count, shift, 1);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_POLYGON_FILLED: {
        const struct nk_command_polygon_filled *p =
            (const struct nk_command_polygon_filled*)cmd;
        ca_color(cr, p->color);
        cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
        ca_points(cr, p->points, p->point_count, 0, 1);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_POLYLINE: {
        const struct nk_command_polyline *p =
            (const struct nk_command_polyline*)cmd;
        shift = ca_line_style(cr, p->color, p->line_thickness);
        ca_points(cr, p->points, p->point_count, shift, 0);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_TEXT:
        ca_text(f, (const struct nk_command_text*)cmd);
        break;
    case NK_COMMAND_IMAGE:
        ca_image(cr, (const struct nk_command_image*)cmd);
        break;
    case NK_COMMAND_CUSTOM: {
        const struct nk_command_custom *c =
            (const struct nk_command_custom*)cmd;
        /* a separate pen: nothing the callback does can harm ours */
        cairo_t *own;
        if (!c->callback) break;
        own = ca_new_pen(f);
        c->callback(own, c->x, c->y, c->w, c->h, c->callback_data);
        cairo_destroy(own);
    } break;
    case NK_COMMAND_NOP:
    case NK_COMMAND_SCISSOR: /* see ca_draw() */
    default: break;
    }
}

/* Draws a complete frame. Returns 0 if the surface cannot be used. */
static int
ca_draw(struct nk_cairo_context *c, struct nk_context *nk, cairo_t *screen)
{
    const struct nk_color black = {0, 0, 0, 255};
    const struct nk_command *cmd;
    struct ca_frame f;
    int ok;
    /* off screen first, so that nobody sees a half finished frame */
    f.owner = c;
    f.clipped = 0;
    f.cx = f.cy = f.cw = f.ch = 0;
    f.canvas = cairo_surface_create_similar(c->surface,
        cairo_surface_get_content(c->surface),
        (int)ceil(c->width), (int)ceil(c->height));
    f.pen = cairo_create(f.canvas);
    cairo_set_operator(f.pen, CAIRO_OPERATOR_SOURCE);
    ca_color(f.pen, c->background ? *c->background : black);
    cairo_paint(f.pen);
    cairo_set_operator(f.pen, CAIRO_OPERATOR_OVER);

    nk_foreach(cmd, nk) {
        if (cmd->type == NK_COMMAND_SCISSOR) {
            const struct nk_command_scissor *s =
                (const struct nk_command_scissor*)cmd;
            /* one pixel more for the soft edges of frames */
            f.clipped = 1;
            f.cx = s->x - 1; f.cy = s->y - 1;
            f.cw = s->w + 2; f.ch = s->h + 2;
            cairo_reset_clip(f.pen);
            cairo_rectangle(f.pen, f.cx, f.cy, f.cw, f.ch);
            cairo_clip(f.pen);
        } else {
            cairo_save(f.pen);
            ca_execute(&f, cmd);
            cairo_restore(f.pen);
            cairo_new_path(f.pen);
        }
        if (cairo_status(f.pen) != CAIRO_STATUS_SUCCESS) {
            /* an error never leaves a cairo_t: go on with a new one */
            if (cairo_surface_status(f.canvas) != CAIRO_STATUS_SUCCESS) break;
            cairo_destroy(f.pen);
            f.pen = ca_new_pen(&f);
        }
    }
    cairo_destroy(f.pen);

    cairo_set_operator(screen, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(screen, f.canvas, 0, 0);
    cairo_paint(screen);
    ok = cairo_status(screen) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(f.canvas);
    cairo_surface_flush(c->surface);
    return ok;
}

/* ------------------------------------------------------------ public part */

NK_API int
nk_cairo_render(struct nk_cairo_context *cairo, struct nk_context *nk)
{
    const nk_byte *commands;
    const struct nk_command *first;
    nk_size len, start = 0;
    double x0, y0, x1, y1;
    cairo_t *screen;
    int drawn;
    if (!cairo || !nk) return 0;

    /* The first call completes the command list, which can move the buffer
     * in memory, yet it returns an address in the old one. */
    (void)nk__begin(nk);
    first = nk__begin(nk);
    commands = (const nk_byte*)nk->memory.memory.ptr;
    len = commands ? nk->memory.allocated : 0;
    if (first) start = (nk_size)((const nk_byte*)first - commands);

    screen = cairo_create(cairo->surface);
    cairo_clip_extents(screen, &x0, &y0, &x1, &y1);
    if (cairo_status(screen) != CAIRO_STATUS_SUCCESS || x1 <= x0 || y1 <= y0) {
        cairo_destroy(screen);
        return 0;
    }
    /* Bytes between the fields of commands are compared as well. They keep
     * their value from frame to frame; to have them defined, build Neuklear
     * with NK_ZERO_COMMAND_MEMORY. */
    if (!cairo->damaged && cairo->width == x1 && cairo->height == y1 &&
        cairo->seen_len == len && cairo->seen_first == start &&
        (!len || !memcmp(cairo->seen, commands, len))) {
        cairo_destroy(screen);
        return 0;
    }
    cairo->width = x1;
    cairo->height = y1;
    drawn = ca_draw(cairo, nk, screen);
    cairo_destroy(screen);

    /* remember the frame, or draw the next one in any case */
    cairo->damaged = !drawn;
    if (len > cairo->seen_room) {
        free(cairo->seen);
        cairo->seen_room = 0;
        cairo->seen = (nk_byte*)malloc(len * 2);
        if (cairo->seen) cairo->seen_room = len * 2;
    }
    if (len <= cairo->seen_room) {
        if (len) memcpy(cairo->seen, commands, len);
        cairo->seen_len = len;
        cairo->seen_first = start;
    } else {
        cairo->seen_len = 0;
        cairo->damaged = 1;
    }
    return drawn;
}

NK_API struct nk_cairo_context*
nk_cairo_init(struct nk_color *background, const char *font_file,
    double font_size, void *surface)
{
    struct nk_cairo_context *c;
    cairo_surface_t *target = (cairo_surface_t*)surface;
    cairo_font_face_t *face;
    cairo_font_options_t *options;
    cairo_font_extents_t size;
    cairo_matrix_t scale, identity;

    if (!target || cairo_surface_status(target) != CAIRO_STATUS_SUCCESS)
        return 0;
    if (!(font_size > 0)) font_size = 11;
    if (font_file) face = ca_open_font_file(font_file);
    else face = cairo_toy_font_face_create("", CAIRO_FONT_SLANT_NORMAL,
        CAIRO_FONT_WEIGHT_NORMAL);
    if (!face) return 0;
    c = (struct nk_cairo_context*)calloc(1, sizeof(*c));
    if (!c) {
        cairo_font_face_destroy(face);
        return 0;
    }
    /* One font object measures and draws, so the widths always agree. */
    options = cairo_font_options_create();
    cairo_surface_get_font_options(target, options);
    cairo_matrix_init_scale(&scale, font_size, font_size);
    cairo_matrix_init_identity(&identity);
    c->font = cairo_scaled_font_create(face, &scale, &identity, options);
    cairo_font_options_destroy(options);
    cairo_font_face_destroy(face);
    cairo_scaled_font_extents(c->font, &size);
    if (cairo_scaled_font_status(c->font) != CAIRO_STATUS_SUCCESS ||
        !(size.height > 0)) {
        cairo_scaled_font_destroy(c->font);
        free(c);
        return 0;
    }
    c->ascent = size.ascent;
    c->nk_font.userdata = nk_handle_ptr(c);
    c->nk_font.height = (float)size.height;
    c->nk_font.width = ca_text_width;
    c->background = background;
    c->surface = target;
    c->damaged = 1;
    return c;
}

NK_API void
nk_cairo_free(struct nk_cairo_context *cairo)
{
    if (!cairo) return;
    cairo_scaled_font_destroy(cairo->font);
    cairo_surface_destroy(cairo->surface);
    free(cairo->seen);
    free(cairo);
}

NK_API struct nk_user_font*
nk_cairo_default_font(struct nk_cairo_context *cairo)
{
    return cairo ? &cairo->nk_font : 0;
}

NK_API void*
nk_cairo_surface(struct nk_cairo_context *cairo)
{
    return cairo ? cairo->surface : 0;
}

NK_API void
nk_cairo_damage(struct nk_cairo_context *cairo)
{
    if (cairo) cairo->damaged = 1;
}

#endif /* NK_XCB_CAIRO_IMPLEMENTATION */
