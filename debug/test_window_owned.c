/*
 * Test of windows that belong to another one, see nk_system_open_owned(): they stay
 * above it and are minimised together with it, a question keeps the input from its
 * owner, the keyboard comes back, nk_system_ask() gets its answer, and several windows are as fast as one.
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
post_key(struct nk_system *p, int key, int down)
{
    const LPARAM scan = (LPARAM)MapVirtualKeyW((UINT)key, MAPVK_VK_TO_VSC) << 16 | 1;
    PostMessageW(p->window, down ? WM_KEYDOWN : WM_KEYUP, (WPARAM)key,
        down ? scan : scan | (LPARAM)0xC0000000);
}
static void post_letter(struct nk_system *p) { post_key(p, 'A', 1); post_key(p, 'A', 0); }
enum { ENTER = VK_RETURN, ESCAPE = VK_ESCAPE, TAB = VK_TAB };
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
post_key(struct nk_system *p, int key, int down)
{
    post(p, down ? KeyPress : KeyRelease, down ? KeyPressMask : KeyReleaseMask, 0, 0,
        (unsigned)key);
}
static void post_letter(struct nk_system *p) { post_key(p, 38, 1); post_key(p, 38, 0); }
enum { ENTER = 36, ESCAPE = 9, TAB = 23 }; /* as on every PC */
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

/* ------------------------------------------------------------- nk_system_ask() */

static const char *const answers[] = {"Save", "Don't save", "Cancel"};
static struct nkp_question asked;

/* What nk_system_ask() does, but step by step. */
static struct nk_system*
ask(const char *text, int count)
{
    memset(&asked, 0, sizeof(asked));
    asked.text = text;
    asked.buttons = answers;
    asked.count = count;
    return nkp_ask_open(windows[0], "question", &asked);
}

/* Some frames; the first answer, -1 without one. */
static int
answer(struct nk_system *p, int count)
{
    int first = -1;
    for (; count > 0; --count) {
        const int now = nkp_ask_show(p, &asked);
        if (first < 0) first = now;
    }
    return first;
}

static int
answer_key(struct nk_system *p, int key)
{
    int first;
    post_key(p, key, 1);
    first = answer(p, 3);
    post_key(p, key, 0);
    answer(p, 3);
    return first;
}

/* Everything of the interface has to be inside of the window. */
static void
check_inside(struct nk_system *p)
{
    const struct nk_window *w = nk_window_find(nk_system_context(p), "Question");
    int width, height;
    nk_system_get_size(p, &width, &height);
    CHECK(w && w->focus.bounds.x >= 0 && w->focus.bounds.y >= 0 &&
        w->focus.bounds.x + w->focus.bounds.w <= (float)width &&
        w->focus.bounds.y + w->focus.bounds.h <= (float)height);
}

static void
test_ask(void)
{
    static char large[4000];
    struct nk_context *ctx = nk_system_context(windows[0]);
    const struct nk_color text = ctx->style.text.color;
    struct nk_system *p;
    int i, width, height, wide, high;

    CHECK(nk_system_ask(0, "a", "b", answers, 0) == -1);
    CHECK(nk_system_ask(windows[0], "a", "b", answers, 0) == -1);

    /* the colours of a moment stay with the owner */
    nk_style_push_color(ctx, &ctx->style.text.color, nk_rgb(1, 2, 3));
    nk_style_push_color(ctx, &ctx->style.text.color, nk_rgb(4, 5, 6));
    p = ask("Save the changes?", 3);
    nk_style_pop_color(ctx);
    nk_style_pop_color(ctx);
    CHECK(p != 0);
    if (!p) return;
    CHECK(!memcmp(&p->gui->ctx.style.text.color, &text, sizeof(text)));
    CHECK(answer(p, 10) == -1);
    CHECK(answer_key(p, ENTER) == 0);
    CHECK(answer_key(p, ESCAPE) == 2);
    CHECK(answer_key(p, TAB) == -1); /* on the first button */
    CHECK(answer_key(p, TAB) == -1);
    check_inside(p);
    CHECK(answer_key(p, ENTER) == 1);
    CHECK(answer_key(p, TAB) == -1);
    check_inside(p);
    post_close(p);
    CHECK(answer(p, 3) == 2);
    nk_system_get_size(p, &width, &height);
    /* the last button, seen from the corner */
    post_click(p, width - (int)asked.button_width, height - (int)asked.button_height, 1);
    CHECK(answer(p, 3) == 2);
    post_click(p, width - (int)asked.button_width, height - (int)asked.button_height, 0);
    answer(p, 3);
    nk_system_close(p);

    /* a longer text is higher, but no window is higher than the screen */
    p = ask("Not found:\nC:/a/very/long/path/that/does/not/fit/into/a/single/line/of/this/"
        "window/because/nobody/thought/of/spaces/when/they/gave/it/a/name.txt\n\nGo on?", 1);
    CHECK(p != 0);
    if (!p) return;
    answer(p, 5);
    nk_system_get_size(p, &wide, &high);
    CHECK(wide > width && high > height && wide < 600);
    CHECK(!p->gui->ctx.begin->scrollbar.y);
    CHECK(answer_key(p, ESCAPE) == 0); /* the only button */
    nk_system_close(p);
    for (i = 0; i < (int)sizeof(large) - 1; ++i) large[i] = i % 8 == 7 ? '\n' : 'x';
    p = ask(large, 2);
    CHECK(p != 0);
    if (!p) return;
    answer(p, 5);
    nk_system_get_size(p, &wide, &high);
    CHECK(high < 500);
    answer_key(p, TAB);
    check_inside(p);
    nk_system_close(p);

    /* the key that has asked is still down and repeats: no answer */
    frames(3);
    CHECK(until(has_keyboard, windows[0], 1));
    post_key(windows[0], ENTER, 1);
    frames(2);
    p = ask("Delete?", 2);
    CHECK(p != 0);
    if (!p) return;
    for (i = 0; i < 20; ++i) {
        post_key(p, ENTER, 1);
        CHECK(answer(p, 2) == -1);
    }
    post_key(p, ENTER, 0);
    CHECK(answer(p, 2) == -1);
    CHECK(answer_key(p, ENTER) == 0); /* a new press is one */
    nk_system_close(p);
    frames(3);
}

/* The same without an owner. */
static void
test_ask_without_owner(void)
{
    struct nk_system *p;
    const struct nk_user_font *f;
    int width, height;
    memset(&asked, 0, sizeof(asked));
    asked.text = "\xD0\x9F\xD0\xBE\xD0\xBC\xD0\xB8\xD0\xBB\xD0\xBA\xD0\xB0";
    asked.buttons = answers;
    asked.count = 3;
    p = nkp_ask_open_alone("alone", &asked);
    CHECK(p != 0);
    if (!p) return;
    nkp_ask_set_look(&p->gui->ctx);
    f = nk_system_get_font(p, 0);
    /* a font of the system: its letters are not all as wide as "?" */
    CHECK(f->width(f->userdata, f->height, asked.text, 4) !=
        f->width(f->userdata, f->height, "??", 2));
    CHECK(answer(p, 5) == -1);
    check_inside(p);
    nk_system_get_size(p, &width, &height);
    CHECK(width >= 3 * (int)asked.button_width && height > (int)asked.button_height);
    CHECK(answer_key(p, ESCAPE) == 2);
    CHECK(answer_key(p, ENTER) == 0);
    nk_system_close(p);
}

#ifdef _WIN32
static DWORD WINAPI
answer_later(LPVOID unused)
{
    int i;
    (void)unused;
    for (i = 0; i < 300; ++i) {
        const HWND w = FindWindowW(0, L"whole question");
        if (w && IsWindowVisible(w)) {
            Sleep(200);
            PostMessageW(w, WM_KEYDOWN, VK_RETURN, 0x1C0001);
            PostMessageW(w, WM_KEYUP, VK_RETURN, (LPARAM)0xC01C0001);
            return 1;
        }
        Sleep(20);
    }
    return 0;
}

/* An error before there is a window, with letters that the built-in font has not. */
static void
test_ask_alone(void)
{
    HANDLE thread = CreateThread(0, 0, answer_later, 0, 0, 0);
    CHECK(nk_system_ask(0, "whole question",
        "\xD0\x9F\xD0\xBE\xD0\xBC\xD0\xB8\xD0\xBB\xD0\xBA\xD0\xB0", answers, 3) == 0);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
}

/* The function itself, in the middle of a frame of the owner. */
static void
test_whole_ask(void)
{
    struct nk_context *ctx = nk_system_context(windows[0]);
    HANDLE thread = CreateThread(0, 0, answer_later, 0, 0, 0);
    nk_system_begin_frame(windows[0]);
    if (nk_begin(ctx, "All", nk_rect(0, 0, 400, 300), 0)) {
        nk_layout_row_dynamic(ctx, 60, 2);
        nk_button_label(ctx, "before");
        CHECK(nk_system_ask(windows[0], "whole question", "Really?", answers, 3) == 0);
        nk_button_label(ctx, "after");
    }
    nk_end(ctx);
    nk_system_end_frame(windows[0], nk_rgb(0, 0, 0));
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    CHECK(until(has_keyboard, windows[0], 1));
    forget();
    click(0);
    CHECK(clicks[0] == 1);
}
#endif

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
    printf("ask\n"); test_ask();
    printf("ask without an owner\n"); test_ask_without_owner();
#ifdef _WIN32
    printf("the whole question\n"); test_whole_ask(); test_ask_alone();
#endif
    printf("look\n"); test_look();
    printf("speed\n"); test_speed();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
