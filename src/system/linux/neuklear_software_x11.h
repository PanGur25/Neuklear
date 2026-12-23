/*
 * neuklear_software_x11.h - shows a neuklear_software.h frame in an X11 window
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where a public domain dedication is not recognised, the MIT-0 licence
 * (MIT No Attribution) applies instead. No warranty of any kind.
 *
 * Provides the frame memory (shared with the X server where possible), puts
 * the finished frame on the screen and turns X events into Neuklear input.
 *
 * Include "neuklear.h" and "neuklear_software.h" first. In exactly one .c file
 * define NK_SOFTWARE_X11_IMPLEMENTATION before including this header; that file
 * needs NK_SOFTWARE_IMPLEMENTATION as well. Link with -lX11 -lXext.
 *
 * Text input follows the locale: call setlocale(LC_CTYPE, "") at start.
 */
#ifndef NK_SOFTWARE_X11_H_
#define NK_SOFTWARE_X11_H_

#include <X11/Xlib.h>

/* The frame, ready to be passed to nk_software_init(). */
struct nk_software_x11_frame {
    void *pixels;
    unsigned int width, height;
    unsigned int pitch; /* bytes from row to row, as the X image has it */
    struct nk_software_pl format;
};

enum nk_software_x11_result {
    /* the window was resized, but there is no memory for a new frame. The old
     * one stays valid and in use. */
    NK_SOFTWARE_X11_FAILED = -1,
    NK_SOFTWARE_X11_IGNORED = 0,
    NK_SOFTWARE_X11_USED = 1
};

struct nk_software_x11;

/* Prepares an existing window. The visual has to be TrueColor with 16 or 32
 * bits per pixel. Returns NULL on failure. The window needs these events:
 * NK_SOFTWARE_X11_EVENT_MASK. */
NK_API struct nk_software_x11 *nk_software_x11_create(Display *display,
    Window window, unsigned int width, unsigned int height);
#define NK_SOFTWARE_X11_EVENT_MASK (ExposureMask | StructureNotifyMask | \
    FocusChangeMask | KeyPressMask | KeyReleaseMask | ButtonPressMask | \
    ButtonReleaseMask | PointerMotionMask | EnterWindowMask | LeaveWindowMask)

NK_API struct nk_software_x11_frame nk_software_x11_get_frame(
    const struct nk_software_x11 *x);

/* Call it after each nk_input_begin(). Neuklear accepts only NK_INPUT_MAX
 * bytes of text per frame; this passes on what was left over. */
NK_API void nk_software_x11_begin_input(struct nk_software_x11 *x,
    struct nk_software_context *r);

/* Handles one event, between nk_input_begin() and nk_input_end(). Pass every
 * event to XFilterEvent() first. A resize reaches the renderer from here. */
NK_API enum nk_software_x11_result nk_software_x11_handle_event(
    struct nk_software_x11 *x, XEvent *event, struct nk_software_context *r);

/* The Latin letter ('a' to 'z') of a pressed Ctrl+letter in any keyboard
 * layout, otherwise 0. */
NK_API char nk_software_x11_ctrl_letter(struct nk_software_x11 *x,
    const XEvent *event);

/* Puts the whole frame into the window. When this returns, the server does
 * not read the frame any more and the next one may be drawn. */
NK_API void nk_software_x11_present(struct nk_software_x11 *x);

/* Releases everything but the window and the display; accepts NULL. */
NK_API void nk_software_x11_destroy(struct nk_software_x11 *x);

#endif /* NK_SOFTWARE_X11_H_ */

#if defined(NK_SOFTWARE_X11_IMPLEMENTATION) && \
    !defined(NK_SOFTWARE_X11_IMPLEMENTED_)
#define NK_SOFTWARE_X11_IMPLEMENTED_

#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <X11/Xutil.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XShm.h>

struct xl_image {
    XImage *ximage;
    /* NULL for an ordinary image. On the heap, because Xlib remembers the
     * address in the XImage. */
    XShmSegmentInfo *segment;
};

struct nk_software_x11 {
    Display *display;
    Window window;
    Visual *visual;
    int depth;
    GC gc;
    Cursor blank;
    struct xl_image image;
    struct nk_software_pl format;
    int try_shared;

    XIM method;
    XIC context;
    Window focus; /* the window that the text is typed into */
    char *text; /* typed, but not yet accepted by Neuklear */
    size_t text_len, text_room;

    /* What each key code did when it went down. */
    unsigned char held[256][2];
    int replace_mode;

    /* Pointer position from the last event, and the way back while the
     * pointer is grabbed. */
    int last_x, last_y;
    int home_x, home_y;
    int warping;
    unsigned long warp_serial;
};

/* ----------------------------------------------------------------- frame */

/* Xlib has no user data for error handlers, so this has to be static. It is
 * only used within xl_attach(). */
static int xl_attach_failed;
static int xl_attach_opcode;
static int (*xl_previous_handler)(Display*, XErrorEvent*);

static int
xl_catch_attach_error(Display *display, XErrorEvent *error)
{
    if (error->request_code == xl_attach_opcode) {
        xl_attach_failed = 1;
        return 0;
    }
    return xl_previous_handler ? xl_previous_handler(display, error) : 0;
}

static int
xl_attach(Display *display, XShmSegmentInfo *segment)
{
    int event, error, sent;
    if (!XQueryExtension(display, "MIT-SHM", &xl_attach_opcode, &event, &error))
        return 0;
    XSync(display, False); /* older errors belong to the old handler */
    xl_attach_failed = 0;
    xl_previous_handler = XSetErrorHandler(xl_catch_attach_error);
    sent = XShmAttach(display, segment);
    XSync(display, False); /* the answer has arrived after this */
    XSetErrorHandler(xl_previous_handler);
    return sent && !xl_attach_failed;
}

static int
xl_host_byte_order(void)
{
    const int one = 1;
    return *(const char*)&one ? LSBFirst : MSBFirst;
}

static int
xl_usable(const XImage *i)
{
    return i->bits_per_pixel == 16 || i->bits_per_pixel == 32;
}

static int
xl_create_shared(struct nk_software_x11 *x, struct xl_image *i, unsigned int w,
    unsigned int h)
{
    size_t size;
    int attached;
    memset(i, 0, sizeof(*i));
    i->segment = (XShmSegmentInfo*)calloc(1, sizeof(*i->segment));
    if (!i->segment) return 0;
    i->ximage = XShmCreateImage(x->display, x->visual, (unsigned)x->depth,
        ZPixmap, 0, i->segment, w, h);
    if (!i->ximage) goto no_image;
    if (!xl_usable(i->ximage) || i->ximage->byte_order != xl_host_byte_order())
        goto no_segment;
    size = (size_t)i->ximage->bytes_per_line * h;
    i->segment->shmid = shmget(IPC_PRIVATE, size, IPC_CREAT | 0600);
    if (i->segment->shmid < 0) goto no_segment;
    i->segment->shmaddr = (char*)shmat(i->segment->shmid, 0, 0);
    i->segment->readOnly = False;
    attached = i->segment->shmaddr != (char*)-1 &&
        xl_attach(x->display, i->segment);
    /* From now on the segment lives only as long as somebody is attached, so
     * nothing stays behind, not even after a crash. */
    shmctl(i->segment->shmid, IPC_RMID, 0);
    if (!attached) {
        if (i->segment->shmaddr != (char*)-1) shmdt(i->segment->shmaddr);
        goto no_segment;
    }
    i->ximage->data = i->segment->shmaddr;
    return 1;

no_segment:
    i->ximage->data = 0;
    XDestroyImage(i->ximage);
no_image:
    free(i->segment);
    memset(i, 0, sizeof(*i));
    return 0;
}

static int
xl_create_plain(struct nk_software_x11 *x, struct xl_image *i, unsigned int w,
    unsigned int h)
{
    memset(i, 0, sizeof(*i));
    i->ximage = XCreateImage(x->display, x->visual, (unsigned)x->depth,
        ZPixmap, 0, 0, w, h, 32, 0);
    if (!i->ximage) return 0;
    if (xl_usable(i->ximage))
        i->ximage->data = (char*)malloc(
            (size_t)i->ximage->bytes_per_line * h);
    if (!i->ximage->data) {
        XDestroyImage(i->ximage);
        i->ximage = 0;
        return 0;
    }
    /* we write in our own byte order, XPutImage() swaps if need be */
    i->ximage->byte_order = xl_host_byte_order();
    return 1;
}

static int
xl_create_image(struct nk_software_x11 *x, struct xl_image *i, unsigned int w,
    unsigned int h)
{
    if (x->try_shared) {
        if (xl_create_shared(x, i, w, h)) return 1;
        x->try_shared = 0;
    }
    return xl_create_plain(x, i, w, h);
}

static void
xl_destroy_image(struct nk_software_x11 *x, struct xl_image *i)
{
    if (!i->ximage) return;
    if (i->segment) {
        XShmDetach(x->display, i->segment);
        XSync(x->display, False);
        i->ximage->data = 0;
        XDestroyImage(i->ximage);
        shmdt(i->segment->shmaddr);
        free(i->segment);
    } else {
        XDestroyImage(i->ximage); /* frees the pixels as well */
    }
    memset(i, 0, sizeof(*i));
}

/* Position and size of a channel mask, in the terms of nk_software_pl. */
static int
xl_channel(unsigned long mask, unsigned char *shift, unsigned char *loss)
{
    int low = 0, bits = 0;
    if (!mask) return 0;
    while (!(mask & 1)) { mask >>= 1; ++low; }
    while (mask & 1) { mask >>= 1; ++bits; }
    if (mask) return 0; /* not one contiguous group */
    if (bits > 8) { /* deep colour: use the upper 8 bits */
        low += bits - 8;
        bits = 8;
    }
    *shift = (unsigned char)low;
    *loss = (unsigned char)(8 - bits);
    return 1;
}

NK_API struct nk_software_x11_frame
nk_software_x11_get_frame(const struct nk_software_x11 *x)
{
    struct nk_software_x11_frame f;
    const XImage *i = x->image.ximage;
    f.pixels = i->data;
    f.width = (unsigned)i->width;
    f.height = (unsigned)i->height;
    f.pitch = (unsigned)i->bytes_per_line;
    f.format = x->format;
    return f;
}

static enum nk_software_x11_result
xl_resize(struct nk_software_x11 *x, struct nk_software_context *r,
    int w, int h)
{
    struct xl_image next;
    struct nk_software_x11_frame f;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (w == x->image.ximage->width && h == x->image.ximage->height)
        return NK_SOFTWARE_X11_USED;
    /* The renderer always has a valid frame: the old one goes last. */
    if (!xl_create_image(x, &next, (unsigned)w, (unsigned)h))
        return NK_SOFTWARE_X11_FAILED;
    xl_destroy_image(x, &x->image);
    x->image = next;
    f = nk_software_x11_get_frame(x);
    nk_software_resize_fb(r, f.pixels, f.width, f.height, f.pitch, f.format);
    return NK_SOFTWARE_X11_USED;
}

/* The pixels may not be changed before the next XSync(). */
static void
xl_put_image(struct nk_software_x11 *x, Window window,
    const struct xl_image *image)
{
    XImage *i = image->ximage;
    if (image->segment)
        XShmPutImage(x->display, window, x->gc, i, 0, 0, 0, 0,
            (unsigned)i->width, (unsigned)i->height, False);
    else
        XPutImage(x->display, window, x->gc, i, 0, 0, 0, 0,
            (unsigned)i->width, (unsigned)i->height);
}

NK_API void
nk_software_x11_present(struct nk_software_x11 *x)
{
    xl_put_image(x, x->window, &x->image);
    /* requests are carried out in order, hence the server has finished
     * reading the shared memory once it answers this */
    XSync(x->display, False);
}

/* ------------------------------------------------------------------ text */

/* Unicode for the key symbols that matter when there is no input method.
 * Values: keysymdef.h; order of the Cyrillic block: KOI8, RFC 1489. */
static nk_rune
xl_symbol_to_rune(KeySym s)
{
    static const unsigned char koi8[32] = {
        0x4E, 0x30, 0x31, 0x46, 0x34, 0x35, 0x44, 0x33,
        0x45, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E,
        0x3F, 0x4F, 0x40, 0x41, 0x42, 0x43, 0x36, 0x32,
        0x4C, 0x4B, 0x37, 0x48, 0x4D, 0x49, 0x47, 0x4A};
    if ((s >= 0x20 && s <= 0x7E) || (s >= 0xA0 && s <= 0xFF))
        return (nk_rune)s;
    if (s >= 0x01000100 && s <= 0x0110FFFF)
        return (nk_rune)(s - 0x01000000);
    if (s >= 0x06C0 && s <= 0x06DF) return 0x0400u + koi8[s - 0x06C0];
    if (s >= 0x06E0 && s <= 0x06FF) return 0x03E0u + koi8[s - 0x06E0];
    if (s >= XK_KP_0 && s <= XK_KP_9) return (nk_rune)('0' + (s - XK_KP_0));
    switch (s) {
    case XK_Cyrillic_io: return 0x0451;
    case XK_Cyrillic_IO: return 0x0401;
    case XK_Ukrainian_ie: return 0x0454;
    case XK_Ukrainian_IE: return 0x0404;
    case XK_Ukrainian_i: return 0x0456;
    case XK_Ukrainian_I: return 0x0406;
    case XK_Ukrainian_yi: return 0x0457;
    case XK_Ukrainian_YI: return 0x0407;
    case XK_Ukrainian_ghe_with_upturn: return 0x0491;
    case XK_Ukrainian_GHE_WITH_UPTURN: return 0x0490;
    case XK_KP_Decimal: return '.';
    case XK_KP_Separator: return ',';
    case XK_KP_Add: return '+';
    case XK_KP_Subtract: return '-';
    case XK_KP_Multiply: return '*';
    case XK_KP_Divide: return '/';
    default: return 0;
    }
}

static void
xl_queue_text(struct nk_software_x11 *x, const char *text, size_t len)
{
    if (x->text_len + len > x->text_room) {
        const size_t room = (x->text_len + len) * 2;
        char *bigger = (char*)realloc(x->text, room);
        if (!bigger) return;
        x->text = bigger;
        x->text_room = room;
    }
    memcpy(x->text + x->text_len, text, len);
    x->text_len += len;
}

NK_API void
nk_software_x11_begin_input(struct nk_software_x11 *x,
    struct nk_software_context *r)
{
    size_t at = 0;
    while (at < x->text_len) {
        nk_rune rune = 0;
        const size_t left = x->text_len - at;
        const int n = nk_utf_decode(x->text + at, &rune,
            left > 8 ? 8 : (int)left);
        if (n <= 0) { /* cut off in the middle: useless */
            at = x->text_len;
            break;
        }
        /* control characters come as keys, not as text */
        if (rune >= 0x20 && !(rune >= 0x7F && rune < 0xA0) &&
            rune != NK_UTF_INVALID) {
            if (r->ctx.input.keyboard.text_len + n >= NK_INPUT_MAX) break;
            nk_input_unicode(&r->ctx, rune);
        }
        at += (size_t)n;
    }
    x->text_len -= at;
    if (x->text_len) memmove(x->text, x->text + at, x->text_len);
}

static void
xl_type(struct nk_software_x11 *x, XKeyEvent *key,
    struct nk_software_context *r)
{
    char small[64], *text = small;
    KeySym symbol = NoSymbol;
    int len;
    /* key code 0 is text from an input method, not a real key */
    if ((key->state & ControlMask) && key->keycode) return;
    if (x->context) {
        Status status = 0;
        len = Xutf8LookupString(x->context, key, small, sizeof(small),
            &symbol, &status);
        if (status == XBufferOverflow) {
            const int room = len;
            text = (char*)malloc((size_t)room);
            if (!text) return;
            len = Xutf8LookupString(x->context, key, text, room, &symbol,
                &status);
        }
        if (status != XLookupChars && status != XLookupBoth) len = 0;
    } else {
        nk_rune rune;
        XLookupString(key, small, sizeof(small), &symbol, 0);
        rune = xl_symbol_to_rune(symbol);
        len = rune ? nk_utf_encode(rune, small, NK_UTF_SIZE) : 0;
    }
    if (len > 0) {
        xl_queue_text(x, text, (size_t)len);
        nk_software_x11_begin_input(x, r);
    }
    if (text != small) free(text);
}

/* Text is typed into this window from now on. */
static void
xl_use_focus(struct nk_software_x11 *x, Window window)
{
    if (x->context && x->focus != window)
        XSetICValues(x->context, XNFocusWindow, window, (char*)0);
    x->focus = window;
}

/* The input method server went away and took both objects with it. */
static void
xl_method_lost(XIM method, XPointer user, XPointer unused)
{
    struct nk_software_x11 *x = (struct nk_software_x11*)(void*)user;
    NK_UNUSED(method);
    NK_UNUSED(unused);
    x->method = 0;
    x->context = 0;
}

static void
xl_open_method(struct nk_software_x11 *x)
{
    XIMCallback lost;
    XWindowAttributes now;
    long wanted = 0;
    if (!XSupportsLocale()) return;
    XSetLocaleModifiers("");
    x->method = XOpenIM(x->display, 0, 0, 0);
    if (!x->method) { /* the configured one is not running: use the built-in */
        XSetLocaleModifiers("@im=none");
        x->method = XOpenIM(x->display, 0, 0, 0);
    }
    if (!x->method) return;
    x->context = XCreateIC(x->method,
        XNInputStyle, (XIMStyle)(XIMPreeditNothing | XIMStatusNothing),
        XNClientWindow, x->window, XNFocusWindow, x->window, (char*)0);
    if (!x->context) {
        XCloseIM(x->method);
        x->method = 0;
        return;
    }
    lost.client_data = (XPointer)(void*)x;
    lost.callback = xl_method_lost;
    XSetIMValues(x->method, XNDestroyCallback, &lost, (char*)0);
    /* events the input method wants to see on top of ours */
    XGetICValues(x->context, XNFilterEvents, &wanted, (char*)0);
    if (wanted && XGetWindowAttributes(x->display, x->window, &now))
        XSelectInput(x->display, x->window, now.your_event_mask | wanted);
}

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

/* --------------------------------------------------------------- general */

NK_API enum nk_software_x11_result
nk_software_x11_handle_event(struct nk_software_x11 *x, XEvent *event,
    struct nk_software_context *r)
{
    if (event->type == MappingNotify) { /* is sent to all clients */
        XRefreshKeyboardMapping(&event->xmapping);
        return NK_SOFTWARE_X11_USED;
    }
    if (event->xany.window != x->window) return NK_SOFTWARE_X11_IGNORED;
    switch (event->type) {
    case KeyPress:
        xl_key_down(x, &event->xkey, r);
        return NK_SOFTWARE_X11_USED;
    case KeyRelease:
        xl_key_up(x, event->xkey.keycode, r);
        return NK_SOFTWARE_X11_USED;
    case ButtonPress:
    case ButtonRelease:
        return xl_button(&event->xbutton, r) ?
            NK_SOFTWARE_X11_USED : NK_SOFTWARE_X11_IGNORED;
    case MotionNotify:
        xl_motion(x, event->xmotion.serial, event->xmotion.x,
            event->xmotion.y, r);
        return NK_SOFTWARE_X11_USED;
    case EnterNotify:
        xl_motion(x, event->xcrossing.serial, event->xcrossing.x,
            event->xcrossing.y, r);
        return NK_SOFTWARE_X11_USED;
    case FocusIn:
        if (x->context) XSetICFocus(x->context);
        return NK_SOFTWARE_X11_USED;
    case FocusOut: {
        /* somebody else receives the releases from now on */
        unsigned int code;
        for (code = 0; code < 256; ++code) xl_key_up(x, code, r);
        if (x->context) XUnsetICFocus(x->context);
        return NK_SOFTWARE_X11_USED;
    }
    case ConfigureNotify: {
        /* dragging the border sends many sizes; the last one counts */
        XEvent later = *event;
        while (XCheckTypedWindowEvent(x->display, x->window, ConfigureNotify,
            &later)) {}
        return xl_resize(x, r, later.xconfigure.width,
            later.xconfigure.height);
    }
    case Expose: /* each frame is shown completely anyway */
        return NK_SOFTWARE_X11_USED;
    default:
        return NK_SOFTWARE_X11_IGNORED;
    }
}

NK_API struct nk_software_x11*
nk_software_x11_create(Display *display, Window window, unsigned int width,
    unsigned int height)
{
    static const char empty[1] = {0};
    struct nk_software_x11 *x;
    XWindowAttributes info;
    XVisualInfo wanted, *visual;
    Pixmap dot;
    XColor color;
    int found = 0, is_true_color;

    if (!display || !XGetWindowAttributes(display, window, &info)) return 0;
    wanted.visualid = XVisualIDFromVisual(info.visual);
    visual = XGetVisualInfo(display, VisualIDMask, &wanted, &found);
    if (!visual) return 0;
    is_true_color = found > 0 && visual->depth >= 15 &&
#if defined(__cplusplus) || defined(c_plusplus)
        visual->c_class == TrueColor;
#else
        visual->class == TrueColor;
#endif
    if (!is_true_color) {
        XFree(visual);
        return 0;
    }
    x = (struct nk_software_x11*)calloc(1, sizeof(*x));
    if (!x) {
        XFree(visual);
        return 0;
    }
    x->display = display;
    x->window = x->focus = window;
    x->visual = info.visual;
    x->depth = info.depth;
    x->try_shared = XShmQueryExtension(display) != 0;
    x->format.aloss = 8;
    if (!xl_channel(visual->red_mask, &x->format.rshift, &x->format.rloss) ||
        !xl_channel(visual->green_mask, &x->format.gshift, &x->format.gloss) ||
        !xl_channel(visual->blue_mask, &x->format.bshift, &x->format.bloss) ||
        !xl_create_image(x, &x->image, width ? width : 1, height ? height : 1)) {
        XFree(visual);
        free(x);
        return 0;
    }
    XFree(visual);
    x->format.bytesPerPixel =
        (unsigned char)(x->image.ximage->bits_per_pixel / 8);
    x->gc = XCreateGC(display, window, 0, 0);

    /* Neuklear draws its own pointer. The cursor belongs to the window, so
     * outside of it the pointer looks as usual. */
    memset(&color, 0, sizeof(color));
    dot = XCreateBitmapFromData(display, window, empty, 1, 1);
    if (dot) {
        x->blank = XCreatePixmapCursor(display, dot, dot, &color, &color, 0, 0);
        XFreePixmap(display, dot);
        XDefineCursor(display, window, x->blank);
    }
    /* a key that is held down repeats only its press, not the release */
    XkbSetDetectableAutoRepeat(display, True, 0);
    xl_open_method(x);
    return x;
}

NK_API void
nk_software_x11_destroy(struct nk_software_x11 *x)
{
    if (!x) return;
    if (x->context) XDestroyIC(x->context);
    if (x->method) XCloseIM(x->method);
    if (x->blank) {
        XUndefineCursor(x->display, x->window);
        XFreeCursor(x->display, x->blank);
    }
    xl_destroy_image(x, &x->image);
    XFreeGC(x->display, x->gc);
    XSync(x->display, False);
    free(x->text);
    free(x);
}

#endif /* NK_SOFTWARE_X11_IMPLEMENTATION */
