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

#include "xcb/neuklear_xcb_keyboard.h"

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

#include "xcb/neuklear_cairo.h"

#endif /* NK_XCB_CAIRO_IMPLEMENTATION */
