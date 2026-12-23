/*
 * neuklear_system_x11.h - the Linux part of neuklear_system.h, which
 * includes this file itself. Not meant to be included by programs.
 *
 * Frame, mouse and keyboard come from neuklear_software_x11.h. Here are the
 * window itself, the clipboard and the way to OpenGL; the windows of a dock are
 * in neuklear_system_x11_dock.h.
 */
#ifndef NK_SOFTWARE_X11_IMPLEMENTATION
#define NK_SOFTWARE_X11_IMPLEMENTATION
#endif
#include "neuklear_software_x11.h"

#include "neuklear_system_glx.h"
#include "../portable/neuklear_system_posix.h"

#include <locale.h>
#include <unistd.h>
#include <X11/Xatom.h>

#define NKP_DOUBLE_CLICK 400 /* milliseconds */
#define NKP_PASTE_TIMEOUT 0.5 /* seconds */

/* A window of its own for a floating window of the dock. */
struct nkp_pane {
    Window window;
    struct xl_image image;
    int visible;
};
#include "../portable/neuklear_system_dock.h"

struct nk_system {
    Display *display;
    Window window;
    Colormap colormap;
    Atom close_request, title, clipboard, targets, utf8, transfer;
    struct nk_software_x11 *screen;
    struct nk_software_context *gui;
    int has_gl; /* opened by nk_system_open_gl() */
    struct nkp_glx glx;
    struct nkp_gl gl;
    int closing;
    double frame_start;
    Time last_press;

    struct nkp_children children;
    int hidden;     /* minimised */
    int focus_lost; /* none of our windows has the keyboard */

    char *copied; /* what other programs get from us */
    int copied_len;

    unsigned char atlas[512 * 512];
};

/* ----------------------------------------------------------------- files */

static char*
nkp_program_path(void)
{
    size_t room = 256;
    char *path = 0;
    for (;;) {
        char *longer = (char*)realloc(path, room);
        ssize_t length;
        if (!longer) break;
        path = longer;
        length = readlink("/proc/self/exe", path, room);
        if (length < 0) break;
        if ((size_t)length < room) {
            path[length] = 0;
            return path;
        }
        room *= 2;
    }
    free(path);
    return 0;
}

/* -------------------------------------------------------------- clipboard */

/* X keeps no copy of the text: the program that owns the clipboard hands it
 * over whenever somebody asks. */
static void
nkp_copy(nk_handle user, const char *text, int len)
{
    struct nk_system *p = (struct nk_system*)user.ptr;
    char *copy = (char*)malloc((size_t)len + 1);
    if (!copy) return;
    memcpy(copy, text, (size_t)len);
    copy[len] = 0;
    free(p->copied);
    p->copied = copy;
    p->copied_len = len;
    XSetSelectionOwner(p->display, p->clipboard, p->window, CurrentTime);
}

static void
nkp_paste(nk_handle user, struct nk_text_edit *edit)
{
    struct nk_system *p = (struct nk_system*)user.ptr;
    const double start = nk_system_time();
    XEvent event;
    Atom type = None;
    int format = 0;
    unsigned long count = 0, rest = 0;
    unsigned char *text = 0;

    if (XGetSelectionOwner(p->display, p->clipboard) == p->window) {
        if (p->copied) nk_textedit_paste(edit, p->copied, p->copied_len);
        return;
    }
    XConvertSelection(p->display, p->clipboard, p->utf8, p->transfer,
        p->window, CurrentTime);
    XFlush(p->display);
    while (!XCheckTypedWindowEvent(p->display, p->window, SelectionNotify,
        &event)) {
        if (nk_system_time() - start > NKP_PASTE_TIMEOUT) return;
        nk_system_sleep(0.002);
    }
    if (event.xselection.property == None) return; /* there is no text */
    /* Very large texts come in pieces, with another type. They are ignored. */
    if (XGetWindowProperty(p->display, p->window, p->transfer, 0, 0x1000000L,
        True, AnyPropertyType, &type, &format, &count, &rest, &text) == Success
        && text) {
        if (type == p->utf8 && format == 8 && count)
            nk_textedit_paste(edit, (const char*)text, (int)count);
        XFree(text);
    }
}

/* Another program wants to paste what was copied here. */
static void
nkp_hand_over(struct nk_system *p, const XSelectionRequestEvent *request)
{
    XEvent answer;
    /* old programs leave the property out */
    const Atom property = request->property != None ? request->property :
        request->target;
    memset(&answer, 0, sizeof(answer));
    answer.xselection.type = SelectionNotify;
    answer.xselection.requestor = request->requestor;
    answer.xselection.selection = request->selection;
    answer.xselection.target = request->target;
    answer.xselection.time = request->time;
    answer.xselection.property = None; /* means: not possible */
    if (request->selection == p->clipboard && p->copied) {
        if (request->target == p->targets) {
            Atom known[2];
            known[0] = p->targets;
            known[1] = p->utf8;
            XChangeProperty(p->display, request->requestor, property, XA_ATOM,
                32, PropModeReplace, (const unsigned char*)known, 2);
            answer.xselection.property = property;
        } else if (request->target == p->utf8) {
            XChangeProperty(p->display, request->requestor, property, p->utf8,
                8, PropModeReplace, (const unsigned char*)p->copied,
                p->copied_len);
            answer.xselection.property = property;
        }
    }
    XSendEvent(p->display, request->requestor, False, NoEventMask, &answer);
}

/* ---------------------------------------------------------------- window */

static void
nkp_name_window(struct nk_system *p, Window window, const char *title)
{
    XStoreName(p->display, window, title); /* for old window managers */
    XChangeProperty(p->display, window, p->title, p->utf8, 8, PropModeReplace,
        (const unsigned char*)title, (int)strlen(title));
}

#include "neuklear_system_x11_dock.h"

/* OpenGL lays the frame over the program's own picture. For that it needs to
 * know how opaque each pixel is: the highest byte is free. */
static int
nkp_use_opacity(struct nk_software_x11 *screen)
{
    struct nk_software_pl *f = &screen->format;
    if (f->bytesPerPixel != 4 || f->rloss || f->gloss || f->bloss ||
        f->gshift != 8 || f->rshift + f->bshift != 16) return 0;
    f->ashift = 24;
    f->aloss = 0;
    return 1;
}

/* Without OpenGL if major is 0. */
static struct nk_system*
nkp_open(const char *title, int width, int height, int major, int minor)
{
    XSetWindowAttributes wanted;
    struct nk_software_x11_frame frame;
    struct nk_system *p;
    const char *locale;
    Window root;
    Visual *visual;
    int screen, depth;

    if (width < 1 || height < 1) return 0;
    /* Only the character type: number formats stay as C expects them. The
     * locale "C" itself knows no letters beyond ASCII. */
    locale = setlocale(LC_CTYPE, "");
    if (!locale || !XSupportsLocale() || !strcmp(locale, "C"))
        setlocale(LC_CTYPE, "C.UTF-8");

    p = (struct nk_system*)calloc(1, sizeof(*p));
    if (!p) return 0;
    p->has_gl = major != 0;
    p->display = XOpenDisplay(0);
    if (!p->display) goto failed;
    screen = DefaultScreen(p->display);
    root = RootWindow(p->display, screen);
    p->close_request = XInternAtom(p->display, "WM_DELETE_WINDOW", False);
    p->title = XInternAtom(p->display, "_NET_WM_NAME", False);
    p->clipboard = XInternAtom(p->display, "CLIPBOARD", False);
    p->targets = XInternAtom(p->display, "TARGETS", False);
    p->utf8 = XInternAtom(p->display, "UTF8_STRING", False);
    p->transfer = XInternAtom(p->display, "NEUKLEAR_PASTE", False);

    visual = DefaultVisual(p->display, screen);
    depth = DefaultDepth(p->display, screen);
    if (p->has_gl) {
        XVisualInfo *chosen = nkp_glx_choose(&p->glx, p->display, screen);
        if (!chosen) goto failed;
        visual = chosen->visual;
        depth = chosen->depth;
        XFree(chosen);
    }
    p->colormap = XCreateColormap(p->display, root, visual, AllocNone);
    memset(&wanted, 0, sizeof(wanted));
    wanted.colormap = p->colormap;
    wanted.event_mask = NK_SOFTWARE_X11_EVENT_MASK;
    wanted.bit_gravity = NorthWestGravity; /* no flash while resizing */
    wanted.border_pixel = 0; /* needed if the visual is not the usual one */
    p->window = XCreateWindow(p->display, root, 0, 0, (unsigned)width,
        (unsigned)height, 0, depth, InputOutput, visual,
        CWColormap | CWEventMask | CWBitGravity | CWBorderPixel, &wanted);
    nk_system_set_title(p, title ? title : "");
    XSetWMProtocols(p->display, p->window, &p->close_request, 1);

    p->screen = nk_software_x11_create(p->display, p->window, (unsigned)width,
        (unsigned)height);
    if (!p->screen) goto failed;
    if (p->has_gl && (!nkp_use_opacity(p->screen) ||
        !nkp_glx_open(&p->glx, p->display, p->window, major, minor) ||
        !nkp_gl_start(&p->gl, major, minor))) goto failed;
    frame = nk_software_x11_get_frame(p->screen);
    p->gui = nk_software_init(frame.pixels, p->atlas, frame.width, frame.height,
        frame.pitch, frame.format);
    if (!p->gui) goto failed;
    p->gui->ctx.clip.copy = nkp_copy;
    p->gui->ctx.clip.paste = nkp_paste;
    p->gui->ctx.clip.userdata = nk_handle_ptr(p);
    nk_style_hide_cursor(&p->gui->ctx);
    p->frame_start = nk_system_time();
    XMapWindow(p->display, p->window);
    return p;

failed:
    nk_system_close(p);
    return 0;
}

NK_API struct nk_system*
nk_system_open(const char *title, int width, int height)
{
    return nkp_open(title, width, height, 0, 0);
}

NK_API struct nk_system*
nk_system_open_gl(const char *title, int width, int height, int major,
    int minor)
{
    nkp_gl_raise_version(&major, &minor);
    return nkp_open(title, width, height, major, minor);
}

NK_API void
nk_system_close(struct nk_system *p)
{
    if (!p) return;
    while (p->children.first) nkp_close_child(p, &p->children.first);
    if (p->glx.context) {
        nkp_glx_use(&p->glx, p->display, p->window);
        nkp_gl_stop(&p->gl);
        nkp_glx_close(&p->glx, p->display);
    }
    nk_software_shutdown(p->gui);
    nk_software_x11_destroy(p->screen);
    if (p->display) {
        if (p->window) XDestroyWindow(p->display, p->window);
        if (p->colormap) XFreeColormap(p->display, p->colormap);
        XCloseDisplay(p->display);
    }
    free(p->copied);
    free(p);
}

NK_API struct nk_context*
nk_system_context(struct nk_system *p)
{
    return p ? &p->gui->ctx : 0;
}

NK_API void
nk_system_set_title(struct nk_system *p, const char *title)
{
    nkp_name_window(p, p->window, title);
}

NK_API void
nk_system_get_size(const struct nk_system *p, int *width, int *height)
{
    const struct nk_software_x11_frame frame =
        nk_software_x11_get_frame(p->screen);
    if (width) *width = (int)frame.width;
    if (height) *height = (int)frame.height;
}

/* ----------------------------------------------------------------- frame */

static void
nkp_double_click(struct nk_system *p, const XButtonEvent *b)
{
    if (b->button != Button1) return;
    if (b->type == ButtonRelease) {
        nk_input_button(&p->gui->ctx, NK_BUTTON_DOUBLE, b->x, b->y, 0);
    } else if (p->last_press && b->time - p->last_press < NKP_DOUBLE_CLICK) {
        nk_input_button(&p->gui->ctx, NK_BUTTON_DOUBLE, b->x, b->y, 1);
        p->last_press = 0; /* a third press starts anew */
    } else {
        p->last_press = b->time;
    }
}

/* Between our own windows nothing gets lost: which one has the keyboard is known
 * only after all events. */
static void
nkp_check_focus(struct nk_system *p)
{
    XEvent event;
    if (!p->focus_lost) return;
    p->focus_lost = 0;
    memset(&event, 0, sizeof(event));
    event.type = FocusOut;
    event.xany.window = p->window;
    (void)nk_software_x11_handle_event(p->screen, &event, p->gui);
}

static void
nkp_handle_event(struct nk_system *p, XEvent *event)
{
    const Window window = event->xany.window;
    const int is_child = nkp_find_child(p, window) != 0;
    /* late news of a child that is closed already; the change of the keyboard
     * layout belongs to no window */
    if (!is_child && window != p->window && event->type != MappingNotify)
        return;
    if (event->type == FocusIn) {
        p->focus_lost = 0;
        xl_use_focus(p->screen, window);
        event->xany.window = p->window;
    } else if (event->type == FocusOut && p->children.first) {
        p->focus_lost = 1;
        return;
    } else if (is_child && !nkp_from_child(p, event)) {
        return;
    }
    switch (event->type) {
    case ClientMessage:
        if ((Atom)event->xclient.data.l[0] == p->close_request)
            p->closing = 1;
        return;
    case SelectionRequest:
        nkp_hand_over(p, &event->xselectionrequest);
        return;
    case SelectionClear: /* another program has copied something */
        free(p->copied);
        p->copied = 0;
        p->copied_len = 0;
        return;
    /* Neuklear draws its own pointer, but only while the mouse is over us. */
    case EnterNotify:
        nk_style_show_cursor(&p->gui->ctx);
        break;
    case LeaveNotify:
        /* a floating window that is dragged brings its pointer along */
        if (p->children.dock && event->xcrossing.mode == NotifyNormal &&
            (event->xcrossing.state & (Button1Mask | Button2Mask |
            Button3Mask))) break;
        nk_style_hide_cursor(&p->gui->ctx);
        break;
    case UnmapNotify:
        p->hidden = 1;
        break;
    case MapNotify:
        p->hidden = 0;
        break;
    case ButtonPress:
    case ButtonRelease:
        nkp_double_click(p, &event->xbutton);
        break;
    default:
        break;
    }
    /* without memory for a new size the old frame stays in use */
    (void)nk_software_x11_handle_event(p->screen, event, p->gui);
}

NK_API int
nk_system_begin_frame(struct nk_system *p)
{
    int go_on;
    nkp_start_frame(&p->gui->ctx, &p->frame_start);
    nk_input_begin(&p->gui->ctx);
    nk_software_x11_begin_input(p->screen, p->gui);
    while (XPending(p->display)) {
        XEvent event;
        XNextEvent(p->display, &event);
        if (XFilterEvent(&event, None)) continue;
        nkp_handle_event(p, &event);
    }
    nkp_check_focus(p);
    nk_input_end(&p->gui->ctx);
    nkp_follow_main(p);
    if (p->has_gl) nkp_glx_use(&p->glx, p->display, p->window);
    go_on = !p->closing;
    p->closing = 0;
    return go_on;
}

NK_API void
nk_system_end_frame(struct nk_system *p, struct nk_color background)
{
    /* the children first, for the main window ends the frame */
    if ((p->children.dock || p->children.first) && !p->hidden) {
        /* without windows of their own the panels go back into the main one */
        if (!nkp_update_children(p, &p->children, &p->gui->ctx, background))
            nk_system_use_dock(p, 0);
        nk_select_surface(&p->gui->ctx, 0);
        if (p->has_gl) XSync(p->display, False); /* see xl_put_image() */
    }
    if (p->has_gl) {
        const struct nk_software_x11_frame frame =
            nk_software_x11_get_frame(p->screen);
        nk_software_render(p->gui, nkp_gl_background(background), 1);
        nkp_glx_use(&p->glx, p->display, p->window);
        nkp_gl_draw(&p->gl, frame.pixels, (int)frame.width, (int)frame.height,
            frame.pitch, frame.format.rshift == 16);
        nkp_glx_system.SwapBuffers(p->display, p->window);
    } else {
        nk_software_render(p->gui, background, 1);
        nk_software_x11_present(p->screen);
    }
    nkp_wait_for_next_frame(p->frame_start);
}
