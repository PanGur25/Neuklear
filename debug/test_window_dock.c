/*
 * Test of several docks in one window, see nk_system_use_dock(): it can be called in
 * every frame, another dock hides the windows of the one before, and these come back
 * where they were on the screen.
 *
 *     cl /Zi /fsanitize=address debug\test_window_dock.c
 *     cc -g -fsanitize=address,undefined debug/test_window_dock.c \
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

struct place { int x, y, width, height, visible; };

#ifdef _WIN32
static struct place
get_place(struct nk_system *p, const struct nkp_child *child)
{
    struct place at;
    RECT r;
    (void)p;
    GetWindowRect(child->pane.window, &r);
    at.x = r.left; at.y = r.top;
    at.width = r.right - r.left; at.height = r.bottom - r.top;
    at.visible = IsWindowVisible(child->pane.window) != 0;
    return at;
}
static void move_main(struct nk_system *p, int x, int y)
{
    SetWindowPos(p->window, 0, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}
static void minimize(struct nk_system *p) { ShowWindow(p->window, SW_MINIMIZE); }
static void restore(struct nk_system *p) { ShowWindow(p->window, SW_RESTORE); }
#else
static struct place
get_place(struct nk_system *p, const struct nkp_child *child)
{
    struct place at;
    XWindowAttributes look;
    Window other;
    XGetWindowAttributes(p->display, child->pane.window, &look);
    XTranslateCoordinates(p->display, child->pane.window, DefaultRootWindow(p->display),
        0, 0, &at.x, &at.y, &other);
    at.width = look.width; at.height = look.height;
    at.visible = look.map_state == IsViewable;
    return at;
}
static void move_main(struct nk_system *p, int x, int y)
{
    XMoveWindow(p->display, p->window, x, y);
    XFlush(p->display);
}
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
#endif

/* --------------------------------------------------------------------- frames */

/* Both have panels of the same names and the same name themselves. */
static struct nk_dock docks[2];
static struct nk_system *window;
static int built; /* panels that were shown in the last frame */

static void
frame(struct nk_dock *used, struct nk_dock *shown)
{
    static const char *const names[] = {"Scene", "List", "Colors"};
    struct nk_context *ctx = nk_system_context(window);
    int width, height, i;
    nk_system_begin_frame(window);
    CHECK(nk_system_use_dock(window, used));
    nk_system_get_size(window, &width, &height);
    built = 0;
    nk_dock_begin(ctx, shown, "Main", nk_rect(0, 0, (float)width, (float)height));
    for (i = 0; i < 3; ++i) {
        if (nk_dock_panel_begin(ctx, shown, names[i], 0)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_button_label(ctx, "button");
            ++built;
        }
        nk_dock_panel_end(ctx, shown);
    }
    nk_dock_end(ctx, shown);
    nk_system_end_frame(window, nk_rgb(0, 0, 0));
}

static void
frames(int number, int count)
{
    while (count--) frame(&docks[number], &docks[number]);
}

static int
count_windows(void)
{
    const struct nkp_child *child = window->children.first;
    int count = 0;
    for (; child; child = child->next) ++count;
    return count;
}

/* The windows of a dock are told by their width. */
static struct place
find(int width)
{
    const struct nkp_child *child = window->children.first;
    struct place none = {0, 0, 0, 0, 0};
    for (; child; child = child->next) {
        const struct place at = get_place(window, child);
        if (at.width == width) return at;
    }
    return none;
}

static int
is_same(struct place a, struct place b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height &&
        a.visible && b.visible;
}

enum { LIST = 210, COLORS = 230, OTHER = 250 };

static void
test_changing(void)
{
    struct place list, colors, other;
    const struct nkp_child *same;
    int i;
    printf("changing\n");
    frames(0, 10);
    CHECK(built == 3 && count_windows() == 2);
    list = find(LIST); colors = find(COLORS);
    CHECK(list.visible && colors.visible);
    CHECK(list.x >= window->children.x + 400); /* outside of the main window */

    /* the same dock again: the same windows */
    same = window->children.first;
    for (i = 0; i < 20; ++i) {
        frame(&docks[0], &docks[0]);
        CHECK(window->children.first == same && count_windows() == 2);
    }
    CHECK(is_same(list, find(LIST)) && is_same(colors, find(COLORS)));

    frames(1, 1);
    CHECK(count_windows() == 1);
    frames(1, 5);
    other = find(OTHER);
    CHECK(other.visible && !find(LIST).visible && !find(COLORS).visible);

    frames(0, 5);
    CHECK(count_windows() == 2 && !find(OTHER).visible);
    CHECK(is_same(list, find(LIST)) && is_same(colors, find(COLORS)));

    /* in every frame another one */
    for (i = 0; i < 40; ++i) {
        frames(i % 2, 1);
        CHECK(count_windows() == (i % 2 ? 1 : 2));
    }
    frames(1, 5);
    CHECK(is_same(other, find(OTHER)));

    /* the main window is moved meanwhile */
    move_main(window, 260, 190);
    frames(1, 15);
    CHECK(is_same(other, find(OTHER)));
    frames(0, 5);
    CHECK(is_same(list, find(LIST)) && is_same(colors, find(COLORS)));
    move_main(window, 100, 100);
    frames(0, 15);
    CHECK(is_same(list, find(LIST)) && is_same(colors, find(COLORS)));

    /* changed while it is minimised */
    minimize(window);
    frames(0, 15);
    frames(1, 10);
    frames(0, 10);
    restore(window);
    frames(0, 20);
    CHECK(is_same(list, find(LIST)) && is_same(colors, find(COLORS)));
    minimize(window);
    frames(0, 15);
    frames(1, 10);
    restore(window);
    frames(1, 20);
    CHECK(count_windows() == 1 && is_same(other, find(OTHER)));
}

static void
test_turning_off(void)
{
    struct place at;
    int i;
    printf("turning off\n");
    /* first asked for after it was built: no window shows the wrong thing */
    CHECK(nk_system_use_dock(window, 0));
    frame(0, &docks[0]);
    CHECK(count_windows() == 0 && built == 3 && !docks[0].windows);
    frames(0, 5);
    CHECK(count_windows() == 2 && find(LIST).visible);

    /* shown inside of the window it forgets the place on the screen */
    frames(1, 3);
    for (i = 0; i < 3; ++i) frame(0, &docks[0]);
    CHECK(!docks[0].put_aside && count_windows() == 0);

    /* the windows could not be made: that is not tried in every frame */
    frames(0, 3);
    nkp_give_up_dock(window, &window->children);
    CHECK(!nk_system_use_dock(window, &docks[0]) && !docks[0].windows);
    frames(1, 3); /* another one is tried */
    CHECK(count_windows() == 1);
    frames(0, 3);
    CHECK(count_windows() == 2);
    nkp_give_up_dock(window, &window->children);
    CHECK(nk_system_use_dock(window, 0) && nk_system_use_dock(window, &docks[0]));
    frames(0, 3);
    at = find(LIST);
    CHECK(count_windows() == 2 && at.visible);

    /* one that is not in use can be freed at any time */
    nk_dock_free(&docks[1]);
    frames(0, 3);
    CHECK(is_same(at, find(LIST)));
}

int main(void)
{
#ifdef _WIN32
    if (!is_hidden()) return run_hidden();
#endif
    window = nk_system_open("Several docks", 400, 300);
    if (!window) { printf("no window\n"); return EXIT_FAILURE; }
    nk_dock_init_default(&docks[0]);
    nk_dock_place(&docks[0], "Scene", 0, NK_DOCK_CENTER, 0);
    nk_dock_float(&docks[0], "List", nk_rect(450, 20, LIST, 220));
    nk_dock_float(&docks[0], "Colors", nk_rect(480, 260, COLORS, 200));
    nk_dock_init_default(&docks[1]);
    nk_dock_place(&docks[1], "Colors", 0, NK_DOCK_CENTER, 0);
    nk_dock_place(&docks[1], "List", 0, NK_DOCK_LEFT, 0.5f);
    nk_dock_float(&docks[1], "Scene", nk_rect(430, 120, OTHER, 210));
    move_main(window, 100, 100);
    { int i; for (i = 0; i < 15; ++i) frame(0, &docks[1]); }
    /* that put its window inside, so once more */
    nk_dock_float(&docks[1], "Scene", nk_rect(430, 120, OTHER, 210));
    test_changing();
    test_turning_off();
    nk_system_use_dock(window, 0);
    nk_dock_free(&docks[0]);
    nk_system_close(window);
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
