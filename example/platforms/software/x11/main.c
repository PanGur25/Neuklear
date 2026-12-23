/*
 * Neuklear in an X11 window, drawn by the software renderer.
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where a public domain dedication is not recognised, the MIT-0 licence
 * (MIT No Attribution) applies instead. No warranty of any kind.
 */
#include <assert.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include "../../../../neuklear.h"
#define NK_SOFTWARE_IMPLEMENTATION
#include "../../../../src/system/portable/neuklear_software.h"
#define NK_SOFTWARE_X11_IMPLEMENTATION
#include "../../../../src/system/linux/neuklear_software_x11.h"

/* The demos to build in: remove the comment signs, or use -D. */
/*#define INCLUDE_ALL */
/*#define INCLUDE_CALCULATOR */
/*#define INCLUDE_CANVAS */
#ifndef INCLUDE_OVERVIEW
  #define INCLUDE_OVERVIEW
#endif
/*#define INCLUDE_CONFIGURATOR */
/*#define INCLUDE_NODE_EDITOR */

#ifdef INCLUDE_ALL
  #undef INCLUDE_CALCULATOR
  #define INCLUDE_CALCULATOR
  #undef INCLUDE_CANVAS
  #define INCLUDE_CANVAS
  #undef INCLUDE_OVERVIEW
  #define INCLUDE_OVERVIEW
  #undef INCLUDE_CONFIGURATOR
  #define INCLUDE_CONFIGURATOR
  #undef INCLUDE_NODE_EDITOR
  #define INCLUDE_NODE_EDITOR
#endif

#ifdef INCLUDE_CALCULATOR
  #include "../../../common/calculator.c"
#endif
#ifdef INCLUDE_CANVAS
  #include "../../../common/canvas.c"
#endif
#ifdef INCLUDE_OVERVIEW
  #include "../../../common/overview.c"
#endif
#ifdef INCLUDE_CONFIGURATOR
  #include "../../../common/style_configurator.c"
#endif
#ifdef INCLUDE_NODE_EDITOR
  #include "../../../common/node_editor.c"
#endif

#define START_WIDTH 800
#define START_HEIGHT 600
#define FRAME_NANOSECONDS 20000000L /* 50 frames per second */

struct app {
    Display *display;
    Window window;
    Colormap colormap;
    Atom close_request;
    struct nk_software_x11 *screen;
    struct nk_software_context *gui;
    unsigned char atlas[512 * 512];
};

static int
open_app(struct app *a)
{
    XSetWindowAttributes wanted;
    struct nk_software_x11_frame frame;
    int screen;

    a->display = XOpenDisplay(0);
    if (!a->display) {
        fprintf(stderr, "Cannot open the X display \"%s\". "
            "Is DISPLAY set and an X server running?\n", XDisplayName(0));
        return 0;
    }
    screen = DefaultScreen(a->display);
    a->colormap = XCreateColormap(a->display, RootWindow(a->display, screen),
        DefaultVisual(a->display, screen), AllocNone);
    memset(&wanted, 0, sizeof(wanted));
    wanted.colormap = a->colormap;
    wanted.event_mask = NK_SOFTWARE_X11_EVENT_MASK;
    wanted.bit_gravity = NorthWestGravity; /* no flash while resizing */
    a->window = XCreateWindow(a->display, RootWindow(a->display, screen),
        0, 0, START_WIDTH, START_HEIGHT, 0, DefaultDepth(a->display, screen),
        InputOutput, DefaultVisual(a->display, screen),
        CWColormap | CWEventMask | CWBitGravity, &wanted);
    XStoreName(a->display, a->window, "Neuklear X11 (software renderer)");
    a->close_request = XInternAtom(a->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(a->display, a->window, &a->close_request, 1);

    a->screen = nk_software_x11_create(a->display, a->window, START_WIDTH,
        START_HEIGHT);
    if (!a->screen) {
        fprintf(stderr, "Cannot create the frame: a TrueColor display with "
            "16 or 32 bits per pixel is needed.\n");
        return 0;
    }
    frame = nk_software_x11_get_frame(a->screen);
    a->gui = nk_software_init(frame.pixels, a->atlas, frame.width, frame.height,
        frame.pitch, frame.format);
    if (!a->gui) {
        fprintf(stderr, "Cannot start the renderer.\n");
        return 0;
    }
    XMapWindow(a->display, a->window);
    return 1;
}

static void
close_app(struct app *a)
{
    nk_software_shutdown(a->gui);
    nk_software_x11_destroy(a->screen);
    if (!a->display) return;
    if (a->window) XDestroyWindow(a->display, a->window);
    if (a->colormap) XFreeColormap(a->display, a->colormap);
    XCloseDisplay(a->display);
}

/* Returns 0 when the program shall end. */
static int
read_events(struct app *a)
{
    int go_on = 1;
    nk_input_begin(&a->gui->ctx);
    nk_software_x11_begin_input(a->screen, a->gui);
    while (XPending(a->display)) {
        XEvent event;
        XNextEvent(a->display, &event);
        if (XFilterEvent(&event, None)) continue;
        if (event.type == ClientMessage &&
            (Atom)event.xclient.data.l[0] == a->close_request)
            go_on = 0;
        if (nk_software_x11_ctrl_letter(a->screen, &event) == 'q')
            go_on = 0;
        if (nk_software_x11_handle_event(a->screen, &event, a->gui) == NK_SOFTWARE_X11_FAILED)
            fprintf(stderr, "No memory for the new window size, "
                "the old frame stays.\n");
    }
    nk_input_end(&a->gui->ctx);
    return go_on;
}

/* Returns 0 when the user has closed the window. */
static int
demo_window(struct nk_context *ctx)
{
    static const char title[] = "Demo";
    static int level = 0;
    static int amount = 20;
    if (nk_begin(ctx, title, nk_rect(450, 50, 220, 200), NK_WINDOW_BORDER |
        NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_CLOSABLE |
        NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE)) {
        nk_layout_row_static(ctx, 30, 100, 1);
        if (nk_button_label(ctx, "Press me")) {
            puts("button pressed");
            fflush(stdout);
        }
        nk_layout_row_dynamic(ctx, 30, 2);
        if (nk_option_label(ctx, "easy", level == 0)) level = 0;
        if (nk_option_label(ctx, "hard", level == 1)) level = 1;
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_property_int(ctx, "Amount:", 0, &amount, 100, 10, 1);
    }
    nk_end(ctx);
    return !nk_window_is_hidden(ctx, title) && !nk_window_is_closed(ctx, title);
}

/* Sleeps until one frame time has passed since *start. */
static void
wait_for_next_frame(struct timespec *start)
{
    struct timespec now, pause;
    long used;
    if (clock_gettime(CLOCK_MONOTONIC, &now) == 0 &&
        now.tv_sec - start->tv_sec <= 1) {
        used = (long)(now.tv_sec - start->tv_sec) * 1000000000L +
            (now.tv_nsec - start->tv_nsec);
        if (used >= 0 && used < FRAME_NANOSECONDS) {
            pause.tv_sec = 0;
            pause.tv_nsec = FRAME_NANOSECONDS - used;
            nanosleep(&pause, 0);
        }
    }
    clock_gettime(CLOCK_MONOTONIC, start);
}

int
main(void)
{
    static struct app app;
    struct timespec frame_start;
    #ifdef INCLUDE_CONFIGURATOR
    static struct nk_color colors[NK_COLOR_COUNT];
    memcpy(colors, nk_default_color_style, sizeof(colors));
    #endif

    /* Only the character type: number formats stay as C expects them. The
     * locale "C" itself knows no letters beyond ASCII. */
    if (!setlocale(LC_CTYPE, "") || !XSupportsLocale() ||
        !strcmp(setlocale(LC_CTYPE, 0), "C"))
        setlocale(LC_CTYPE, "C.UTF-8");
    if (!open_app(&app)) {
        close_app(&app);
        return EXIT_FAILURE;
    }
    nk_style_set_theme(&app.gui->ctx, NK_THEME_DEFAULT);

    clock_gettime(CLOCK_MONOTONIC, &frame_start);
    while (read_events(&app)) {
        struct nk_context *ctx = &app.gui->ctx;
        if (!demo_window(ctx)) break;
        #ifdef INCLUDE_CALCULATOR
        calculator(ctx);
        #endif
        #ifdef INCLUDE_CANVAS
        canvas(ctx);
        #endif
        #ifdef INCLUDE_OVERVIEW
        overview(ctx);
        #endif
        #ifdef INCLUDE_CONFIGURATOR
        style_configurator(ctx, colors);
        #endif
        #ifdef INCLUDE_NODE_EDITOR
        node_editor(ctx);
        #endif
        nk_software_render(app.gui, nk_rgb(30, 30, 30), 1);
        nk_software_x11_present(app.screen);
        wait_for_next_frame(&frame_start);
    }
    close_app(&app);
    return EXIT_SUCCESS;
}
