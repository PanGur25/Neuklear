/*
 * Test of windows that belong to another one, see nk_system_open_owned(): they stay
 * above it and are minimised together with it, a question keeps the input from its
 * owner, the keyboard comes back, and several windows are as fast as one.
 *
 *     cl /Zi /fsanitize=address debug\test_window_owned.c
 *     cc -g -fsanitize=address,undefined debug/test_window_owned.c \
 *         -lX11 -lXext -lm -ldl
 *
 * On Windows it is on a desktop of its own that is never shown. On Linux run it in an
 * X server of its own with a window manager, such as Xvfb and openbox.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#include "../neuklear.h"
#include "../src/system/neuklear_system.h"
#ifdef _WIN32
#include "hidden_desktop.h"
#endif

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

/* --------------------------------------------------- what the systems differ in */

#ifdef _WIN32
static void
post_click(struct nk_system *p, int x, int y, int down)
{
    PostMessageW(p->window, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    PostMessageW(p->window, down ? WM_LBUTTONDOWN : WM_LBUTTONUP, 0, MAKELPARAM(x, y));
}
static void
post_letter(struct nk_system *p)
{
    PostMessageW(p->window, WM_KEYDOWN, 'A', 0x1E0001);
    PostMessageW(p->window, WM_KEYUP, 'A', (LPARAM)0xC01E0001);
}
static void post_close(struct nk_system *p) { PostMessageW(p->window, WM_CLOSE, 0, 0); }
static int has_keyboard(struct nk_system *p) { return GetFocus() == p->window; }
static int is_shown(struct nk_system *p)
{
    HWND w = p->window;
    for (; w; w = GetWindow(w, GW_OWNER))
        if (!IsWindowVisible(w) || IsIconic(w)) return 0;
    return 1;
}
static void minimize(struct nk_system *p) { ShowWindow(p->window, SW_MINIMIZE); }
static void restore(struct nk_system *p) { ShowWindow(p->window, SW_RESTORE); }
static void raise_window(struct nk_system *p)
{
    SetWindowPos(p->window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
static int is_above(struct nk_system *high, struct nk_system *low)
{
    HWND w = high->window;
    while (w && w != low->window) w = GetWindow(w, GW_HWNDNEXT);
    return w != 0;
}
static void get_middle(struct nk_system *p, int *x, int *y)
{
    RECT r;
    GetWindowRect(p->window, &r);
    *x = (r.left + r.right) / 2;
    *y = (r.top + r.bottom) / 2;
}
#else
static void
post(struct nk_system *p, int type, long mask, int x, int y, unsigned detail)
{
    XEvent e;
    memset(&e, 0, sizeof(e));
    e.type = type;
    e.xany.window = p->window;
    e.xany.display = p->display;
    if (type == KeyPress || type == KeyRelease) {
        e.xkey.keycode = detail;
        e.xkey.root = DefaultRootWindow(p->display);
        e.xkey.same_screen = True;
    } else if (type == MotionNotify) {
        e.xmotion.x = x; e.xmotion.y = y;
        e.xmotion.same_screen = True;
    } else {
        e.xbutton.x = x; e.xbutton.y = y;
        e.xbutton.button = detail;
        e.xbutton.same_screen = True;
    }
    XSendEvent(p->display, p->window, False, mask, &e);
    XSync(p->display, False);
}
static void
post_click(struct nk_system *p, int x, int y, int down)
{
    post(p, MotionNotify, PointerMotionMask, x, y, 0);
    post(p, down ? ButtonPress : ButtonRelease, down ? ButtonPressMask : ButtonReleaseMask,
        x, y, Button1);
}
static void
post_letter(struct nk_system *p)
{
    post(p, KeyPress, KeyPressMask, 0, 0, 38);
    post(p, KeyRelease, KeyReleaseMask, 0, 0, 38);
}
static void
post_close(struct nk_system *p)
{
    XEvent e;
    memset(&e, 0, sizeof(e));
    e.type = ClientMessage;
    e.xclient.window = p->window;
    e.xclient.format = 32;
    e.xclient.message_type = XInternAtom(p->display, "WM_PROTOCOLS", False);
    e.xclient.data.l[0] = (long)p->close_request;
    XSendEvent(p->display, p->window, False, 0, &e);
    XSync(p->display, False);
}
static int
has_keyboard(struct nk_system *p)
{
    Window focus;
    int unused;
    XGetInputFocus(p->display, &focus, &unused);
    return focus == p->window;
}
static int is_shown(struct nk_system *p) { return nkp_is_visible(p); }
static void minimize(struct nk_system *p)
{
    XIconifyWindow(p->display, p->window, DefaultScreen(p->display));
    XFlush(p->display);
}
static void restore(struct nk_system *p)
{
    XMapWindow(p->display, p->window);
    XFlush(p->display);
}
static void raise_window(struct nk_system *p)
{
    XRaiseWindow(p->display, p->window);
    XFlush(p->display);
}
/* The frame of the window manager around it. */
static Window
outer_window(struct nk_system *p)
{
    Window at = p->window, root, parent, *list = 0;
    unsigned count;
    while (XQueryTree(p->display, at, &root, &parent, &list, &count)) {
        if (list) XFree(list);
        if (parent == root || !parent) break;
        at = parent;
    }
    return at;
}
static int
is_above(struct nk_system *high, struct nk_system *low)
{
    const Window a = outer_window(high), b = outer_window(low);
    Window root, parent, *list = 0;
    unsigned count = 0, i, place_a = 0, place_b = 0;
    XQueryTree(high->display, DefaultRootWindow(high->display), &root, &parent, &list, &count);
    for (i = 0; i < count; ++i) {
        if (list[i] == a) place_a = i + 1;
        if (list[i] == b) place_b = i + 1;
    }
    if (list) XFree(list);
    return place_a > place_b && place_b;
}
static void
get_middle(struct nk_system *p, int *x, int *y)
{
    Window other;
    int w, h;
    nk_system_get_size(p, &w, &h);
    XTranslateCoordinates(p->display, p->window, DefaultRootWindow(p->display), 0, 0, x, y, &other);
    *x += w / 2;
    *y += h / 2;
}
#endif

/* --------------------------------------------------------------------- frames */

enum { MOST = 5 };
static struct nk_system *windows[MOST];
static int clicks[MOST], letters[MOST], closed[MOST];

static void
show(int number)
{
    struct nk_system *p = windows[number];
    struct nk_context *ctx = nk_system_context(p);
    int width, height;
    if (!nk_system_begin_frame(p)) ++closed[number];
    nk_system_get_size(p, &width, &height);
    if (nk_input_is_scan_pressed(&ctx->input, NK_SCAN_A)) ++letters[number];
    if (nk_begin(ctx, "All", nk_rect(0, 0, (float)width, (float)height), 0)) {
        nk_layout_row_dynamic(ctx, 60, 1);
        if (nk_button_label(ctx, "button")) ++clicks[number];
    }
    nk_end(ctx);
    nk_system_end_frame(p, nk_rgb(0, 0, 0));
}

/* All windows, for as long as a slow window manager may need. */
static void
frames(int count)
{
    int i;
    for (; count > 0; --count)
        for (i = 0; i < MOST; ++i) if (windows[i]) show(i);
}

static void
forget(void)
{
    memset(clicks, 0, sizeof(clicks));
    memset(letters, 0, sizeof(letters));
    memset(closed, 0, sizeof(closed));
}

static int
until(int (*what)(struct nk_system*), struct nk_system *p, int wanted)
{
    int i;
    for (i = 0; i < 90 && (what(p) != 0) != wanted; ++i) frames(1);
    return (what(p) != 0) == wanted;
}

static void
click(int number)
{
    post_click(windows[number], 40, 30, 1);
    frames(2);
    post_click(windows[number], 40, 30, 0);
    frames(2);
}

/* ---------------------------------------------------------------------- tests */

static void
test_place(void)
{
    int x, y, own_x, own_y;
    windows[1] = nk_system_open_owned(windows[0], "tool", 200, 100, nk_false);
    CHECK(windows[1] != 0);
    if (!windows[1]) return;
    CHECK(until(is_shown, windows[1], 1));
    frames(5);
    get_middle(windows[0], &x, &y);
    get_middle(windows[1], &own_x, &own_y);
    CHECK(abs(x - own_x) < 30 && abs(y - own_y) < 30);
    CHECK(is_above(windows[1], windows[0]));
    raise_window(windows[0]);
    frames(10);
    CHECK(is_above(windows[1], windows[0]));

    /* both take the input */
    forget();
    click(0); click(1);
    CHECK(clicks[0] == 1 && clicks[1] == 1);

    minimize(windows[0]);
    CHECK(until(is_shown, windows[0], 0));
    CHECK(until(is_shown, windows[1], 0));
    restore(windows[0]);
    CHECK(until(is_shown, windows[0], 1));
    CHECK(until(is_shown, windows[1], 1));
    frames(5);
    CHECK(is_above(windows[1], windows[0]));

    forget();
    post_close(windows[1]);
    frames(2);
    CHECK(closed[1] == 1 && !closed[0]);
    nk_system_close(windows[1]);
    windows[1] = 0;
    CHECK(until(has_keyboard, windows[0], 1));
}

static void
test_question(void)
{
    struct nk_context *ctx = nk_system_context(windows[0]);
    int i;
    /* the button is still down when the question comes */
    post_click(windows[0], 40, 30, 1);
    frames(2);
    CHECK(ctx->input.mouse.buttons[NK_BUTTON_LEFT].down);
    windows[1] = nk_system_open_owned(windows[0], "question", 200, 100, nk_true);
    CHECK(windows[1] != 0);
    if (!windows[1]) return;
    CHECK(until(has_keyboard, windows[1], 1));
    frames(2);
    CHECK(!ctx->input.mouse.buttons[NK_BUTTON_LEFT].down);
    CHECK(!nk_input_is_mouse_hovering_rect(&ctx->input, nk_rect(0, 0, 400, 300)));
    forget();
    click(0); post_letter(windows[0]); post_close(windows[0]);
    frames(3);
    CHECK(!clicks[0] && !letters[0] && !closed[0]);
    click(1); post_letter(windows[1]);
    frames(3);
    CHECK(clicks[1] == 1 && letters[1] == 1);

    /* a question about the question; the first window still waits after it */
    windows[2] = nk_system_open_owned(windows[1], "sure?", 150, 80, nk_true);
    CHECK(windows[2] != 0);
    CHECK(until(has_keyboard, windows[2], 1));
    CHECK(is_above(windows[2], windows[1]) && is_above(windows[1], windows[0]));
    forget();
    click(1); click(0); click(2);
    CHECK(!clicks[1] && !clicks[0] && clicks[2] == 1);
    nk_system_close(windows[2]);
    windows[2] = 0;
    CHECK(until(has_keyboard, windows[1], 1));
    forget();
    click(1); click(0);
    CHECK(clicks[1] == 1 && !clicks[0]);

    /* nothing that came meanwhile is left */
    post_click(windows[0], 40, 30, 1);
    post_click(windows[0], 40, 30, 0);
    post_letter(windows[0]);
    show(1);
    nk_system_close(windows[1]);
    windows[1] = 0;
    CHECK(until(has_keyboard, windows[0], 1));
    CHECK(!clicks[0] && !letters[0]);
    click(0); post_letter(windows[0]);
    frames(3);
    CHECK(clicks[0] == 1 && letters[0] == 1);

    /* two at once: both have to go */
    windows[1] = nk_system_open_owned(windows[0], "one", 200, 100, nk_true);
    windows[2] = nk_system_open_owned(windows[0], "two", 200, 100, nk_true);
    for (i = 1; i < 3; ++i) {
        forget();
        frames(3);
        click(0);
        CHECK(!clicks[0]);
        nk_system_close(windows[i]);
        windows[i] = 0;
    }
    CHECK(until(has_keyboard, windows[0], 1));
    click(0);
    CHECK(clicks[0] == 1);
}

static void
test_look(void)
{
    static const nk_rune digits[] = {'0', '9', 0};
    static const nk_byte white[16] = {255, 255, 255, 255};
    struct nk_image image;
    struct nk_context *ctx = nk_system_context(windows[0]), *other;
    struct nk_system_font fonts[2];
    memset(fonts, 0, sizeof(fonts));
    fonts[0].height = 19;
    fonts[1].height = 40; fonts[1].range = digits;
    CHECK(nk_system_set_fonts(windows[0], fonts, 2));
    ctx->style.button.rounding = 11;
    windows[1] = nk_system_open_owned(windows[0], "look", 200, 100, nk_false);
    CHECK(windows[1] != 0);
    if (!windows[1]) return;
    other = nk_system_context(windows[1]);
    CHECK(other->style.button.rounding == 11 && other->style.font->height == 19);
    CHECK(nk_system_get_font(windows[1], 1) == nk_system_get_font(windows[0], 1));
    frames(3);

    /* and so are its pictures, until it is closed */
    image = nk_system_add_image(windows[0], white, 2, 2);
    CHECK(rfb_find_picture(windows[1]->gui, image.handle.ptr) != 0);

    /* the old font lives as long as somebody has it */
    ctx->style.button.rounding = 3;
    CHECK(nk_system_set_font(windows[0], 0, 15));
    frames(3);
    CHECK(other->style.font->height == 19 && other->style.button.rounding == 11);
    CHECK(nk_system_copy_look(windows[1], windows[0]));
    CHECK(other->style.font->height == 15 && other->style.button.rounding == 3);
    CHECK(!nk_system_copy_look(windows[1], 0) && !nk_system_copy_look(0, windows[0]));
    CHECK(!nk_system_open_owned(0, "", 10, 10, nk_true));
    frames(3);
    /* the other way round: the owner may go first */
    nk_system_close(windows[0]);
    windows[0] = 0;
    CHECK(!rfb_find_picture(windows[1]->gui, image.handle.ptr));
    frames(5);
    forget();
    click(1);
    CHECK(clicks[1] == 1 && is_shown(windows[1]));
    nk_system_close(windows[1]);
    windows[1] = 0;
}

/* The same number of frames in the same time, however many windows there are. */
static void
test_speed(void)
{
    double start, one, all;
    int i;
    windows[0] = nk_system_open("main", 400, 300);
    CHECK(windows[0] != 0);
    if (!windows[0]) return;
    frames(10);
    start = nk_system_time();
    frames(60);
    one = nk_system_time() - start;
    for (i = 1; i < MOST; ++i) {
        windows[i] = nk_system_open_owned(windows[0], "tool", 200, 100, nk_false);
        CHECK(windows[i] != 0);
    }
    frames(10);
    start = nk_system_time();
    frames(60);
    all = nk_system_time() - start;
    printf("  60 frames: %.2f s with one window, %.2f s with %d\n", one, all, MOST);
    CHECK(one > 0.9 && one < 1.3 && all > 0.9 && all < one * 1.3);
    /* only one of them goes on: it is not faster than usual */
    start = nk_system_time();
    for (i = 0; i < 30; ++i) show(2);
    CHECK(nk_system_time() - start > 0.42);
    for (i = MOST - 1; i >= 0; --i) {
        nk_system_close(windows[i]);
        windows[i] = 0;
    }
}

int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
#ifdef _WIN32
    if (!is_hidden()) return run_hidden();
#endif
    windows[0] = nk_system_open("main", 400, 300);
    if (!windows[0]) {
        printf("no window\n");
        return EXIT_FAILURE;
    }
    frames(10);
    printf("place\n"); test_place();
    printf("question\n"); test_question();
    printf("look\n"); test_look();
    printf("speed\n"); test_speed();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
