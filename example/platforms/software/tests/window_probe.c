/*
 * A small window that reports what arrives at Neuklear, one fact per line.
 * window_check.sh operates it with real X events and reads the report.
 * Built twice: for neuklear_xlib.h, and with -DPROBE_XCB for neuklear_xcb.h.
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where that is not recognised, the MIT-0 licence applies instead.
 */
#include <assert.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_ZERO_COMMAND_MEMORY
#define NK_IMPLEMENTATION
#include "../../../../neuklear.h"
#ifdef PROBE_XCB
  #define NK_XCB_FPS 200
  #define NK_XCB_CAIRO_IMPLEMENTATION
  #include "../../../../src/system/linux/neuklear_xcb.h"
  #include <fontconfig/fontconfig.h>
#else
  #define NK_SOFTWARE_IMPLEMENTATION
  #include "../../../../src/system/portable/neuklear_software.h"
  #define NK_SOFTWARE_X11_IMPLEMENTATION
  #include "../../../../src/system/linux/neuklear_software_x11.h"
#endif

static const char *const key_names[NK_KEY_MAX] = {"none", "shift", "ctrl",
    "del", "enter", "tab", "backspace", "copy", "cut", "paste", "up", "down",
    "left", "right", "insert_mode", "replace_mode", "reset_mode", "line_start",
    "line_end", "text_start", "text_end", "undo", "redo", "select_all",
    "word_left", "word_right", "scroll_start", "scroll_end", "scroll_down",
    "scroll_up", "alt", "f1", "f2", "f3", "f4", "f5", "f6", "f7", "f8", "f9",
    "f10", "f11", "f12"};

static void report_input(const struct nk_input *in)
{
    static int grabbed;
    int i;
    for (i = 0; i < NK_KEY_MAX; ++i)
        if (in->keyboard.keys[i].clicked)
            printf("key %s %s%s\n", key_names[i],
                in->keyboard.keys[i].clicked > 1 ? "tap " : "",
                in->keyboard.keys[i].down ? "down" : "up");
    /* letters and numbers by their place, with PROBE_SCANS only */
    for (i = NK_SCAN_A; i < NK_SCAN_SPACE && getenv("PROBE_SCANS"); ++i)
        if (in->keyboard.scans[i].clicked)
            printf("scan %c %s\n",
                "?abcdefghijklmnopqrstuvwxyz0123456789"[i],
                in->keyboard.scans[i].down ? "down" : "up");
    for (i = 0; i < NK_BUTTON_MAX; ++i)
        if (in->mouse.buttons[i].clicked)
            printf("button %d %s %d %d\n", i,
                in->mouse.buttons[i].down ? "down" : "up",
                (int)in->mouse.buttons[i].clicked_pos.x,
                (int)in->mouse.buttons[i].clicked_pos.y);
    if (in->mouse.scroll_delta.x != 0 || in->mouse.scroll_delta.y != 0)
        printf("scroll %d %d\n", (int)in->mouse.scroll_delta.x,
            (int)in->mouse.scroll_delta.y);
    if (in->mouse.grabbed != grabbed)
        printf("grab %d\n", grabbed = in->mouse.grabbed);
}

static void build(struct nk_context *ctx, int w, int h)
{
    static char text[512], shown[512];
    static int length, value, old_value;
    if (nk_begin(ctx, "probe", nk_rect(0, 0, (float)w, (float)h),
        NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_static(ctx, 30, 300, 1);
        nk_edit_focus(ctx, NK_EDIT_ALWAYS_INSERT_MODE);
        nk_edit_string(ctx, NK_EDIT_FIELD, text, &length, 511,
            nk_filter_default);
        nk_property_int(ctx, "#value", -100000, &value, 100000, 1, 1);
    }
    nk_end(ctx);
    text[length] = 0;
    if (strcmp(text, shown)) printf("text [%s]\n", strcpy(shown, text));
    if (value != old_value) printf("value %d\n", old_value = value);
}

#ifdef PROBE_XCB
int main(void)
{
    struct nk_color back = {30, 30, 30, 255};
    struct nk_xcb_context *x = nk_xcb_init(
        "Probe \xD0\x87\xD0\xB6\xD0\xB0\xD0\xBA", 0, 0, 400, 300);
    struct nk_cairo_context *c = nk_cairo_init(&back, 0, 0,
        nk_xcb_create_cairo_surface(x));
    struct nk_context ctx;
    int w, h, events;
    setvbuf(stdout, 0, _IOLBF, 0);
    if (!x || !c) return 1;
    if (getenv("PROBE_NO_XKB")) { /* as if the server had none */
        xc_unload_keymap(x);
        x->xkb_event = 0;
    }
    nk_init_default(&ctx, nk_cairo_default_font(c));
    for (;;) {
        events = nk_xcb_handle_event(x, &ctx);
        report_input(&ctx.input);
        nk_xcb_size(x, &w, &h);
        if (events & NK_XCB_EVENT_STOP) break;
        if (events & NK_XCB_EVENT_PAINT) nk_cairo_damage(c);
        if (events & NK_XCB_EVENT_RESIZED) {
            printf("size %d %d\n", w, h);
            nk_xcb_resize_cairo_surface(x, nk_cairo_surface(c));
        }
        if (events & NK_XCB_CLIENT_MESSAGE) puts("message");
        build(&ctx, w, h);
        nk_cairo_render(c, &ctx);
        nk_xcb_render(x);
        nk_clear(&ctx);
    }
    puts("stop");
    nk_free(&ctx);
    nk_cairo_free(c);
    nk_xcb_free(x);
    cairo_debug_reset_static_data();
    FcFini(); /* caches of fontconfig would look like leaks */
    return 0;
}
#else
int main(void)
{
    static unsigned char atlas[512 * 512];
    Display *display = XOpenDisplay(0);
    Window window;
    Atom close_request;
    struct nk_software_x11 *x;
    struct nk_software_x11_frame f;
    struct nk_software_context *r;
    struct timespec pause = {0, 5000000};
    int go_on = 1;
    setvbuf(stdout, 0, _IOLBF, 0);
    if (!setlocale(LC_CTYPE, "") || !XSupportsLocale() ||
        !strcmp(setlocale(LC_CTYPE, 0), "C"))
        setlocale(LC_CTYPE, "C.UTF-8");
    if (!display) return 1;
    window = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0,
        400, 300, 0, 0, 0);
    XSelectInput(display, window, NK_SOFTWARE_X11_EVENT_MASK);
    XStoreName(display, window, "Probe");
    close_request = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &close_request, 1);
    x = nk_software_x11_create(display, window, 400, 300);
    if (!x) return 1;
    if (getenv("PROBE_NO_INPUT_METHOD") && x->method) {
        XDestroyIC(x->context);
        XCloseIM(x->method);
        x->context = 0;
        x->method = 0;
    }
    f = nk_software_x11_get_frame(x);
    printf("frame %s, input method %s, %d bits, losses %d %d %d %d\n",
        x->image.segment ? "shared" : "plain", x->context ? "yes" : "no",
        f.format.bytesPerPixel * 8, f.format.rloss, f.format.gloss,
        f.format.bloss, f.format.aloss);
    r = nk_software_init(f.pixels, atlas, f.width, f.height, f.pitch, f.format);
    if (!r) return 1;
    XMapWindow(display, window);
    while (go_on) {
        nk_input_begin(&r->ctx);
        nk_software_x11_begin_input(x, r);
        while (XPending(display)) {
            const struct nk_software_x11_frame old = nk_software_x11_get_frame(x);
            XEvent e;
            XNextEvent(display, &e);
            if (XFilterEvent(&e, None)) continue;
            if (e.type == ClientMessage &&
                (Atom)e.xclient.data.l[0] == close_request) go_on = 0;
            if (nk_software_x11_ctrl_letter(x, &e) == 'q') go_on = 0;
            if (nk_software_x11_handle_event(x, &e, r) == NK_SOFTWARE_X11_FAILED)
                puts("resize failed");
            f = nk_software_x11_get_frame(x);
            if (old.width != f.width || old.height != f.height)
                printf("size %d %d\n", (int)f.width, (int)f.height);
        }
        nk_input_end(&r->ctx);
        report_input(&r->ctx.input);
        build(&r->ctx, (int)f.width, (int)f.height);
        nk_software_render(r, nk_rgb(30, 30, 30), 1);
        nk_software_x11_present(x);
        nanosleep(&pause, 0);
    }
    puts("stop");
    nk_software_shutdown(r);
    nk_software_x11_destroy(x);
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    return 0;
}
#endif
