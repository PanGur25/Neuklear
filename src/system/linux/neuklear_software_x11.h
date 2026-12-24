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

#include "software_x11/neuklear_software_x11_frame.h"
#include "software_x11/neuklear_software_x11_text.h"
#include "software_x11/neuklear_software_x11_input.h"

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
