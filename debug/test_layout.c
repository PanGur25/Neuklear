/*
 * Test of nk_layout_free_height(): a row of that height ends at the edge of windows,
 * groups, popups and docked panels, and nothing has to be scrolled.
 *
 *     cl /Zi /fsanitize=address debug\test_layout.c
 *     cc -g -fsanitize=address,undefined debug/test_layout.c -lm
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

static struct nk_context context, *const ctx = &context;
static struct nk_user_font font;

static float
text_width(nk_handle handle, float height, const char *text, int length)
{
    (void)handle; (void)height; (void)text;
    return 7.0f * (float)length;
}

/* What the scrollbar compares: how far the content goes and how far one can see. */
static float
get_overflow(void)
{
    const struct nk_panel *p = ctx->current->layout;
    return (float)(int)(p->at_y + p->row.height - p->bounds.y) - p->bounds.h;
}

/* Two rows, one that takes the rest, and "below" more. */
static void
fill(int below, float height)
{
    const float space = ctx->style.window.spacing.y;
    struct nk_rect place;
    float free_height, bottom;
    int i;
    nk_layout_row_dynamic(ctx, 25, 2);
    nk_button_label(ctx, "a"); /* the second place stays empty */
    nk_layout_row_dynamic(ctx, 0, 1);
    nk_button_label(ctx, "b");
    free_height = nk_layout_free_height(ctx, below, height);
    CHECK(free_height > 20);
    nk_layout_row_dynamic(ctx, free_height, 1);
    place = nk_widget_bounds(ctx);
    nk_button_label(ctx, "rest");
    for (i = 0; i < below; ++i) {
        nk_layout_row_dynamic(ctx, height, 1);
        place = nk_widget_bounds(ctx);
        nk_button_label(ctx, "below");
    }
    bottom = ctx->current->layout->bounds.y + ctx->current->layout->bounds.h;
    CHECK(NK_ABS(place.y + place.h + space - bottom) < 0.01f);
    CHECK(get_overflow() <= 0 && get_overflow() > -1.01f);
    CHECK(nk_layout_free_height(ctx, 0, 0) <= 0);
}

static const nk_flags kinds[] = {
    0, NK_WINDOW_BORDER, NK_WINDOW_TITLE, NK_WINDOW_NO_SCROLLBAR,
    NK_WINDOW_BORDER | NK_WINDOW_TITLE | NK_WINDOW_SCALABLE | NK_WINDOW_CLOSABLE,
    NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_SCALABLE | NK_WINDOW_BORDER
};

static void
test_windows(void)
{
    nk_size i;
    int below;
    printf("windows, groups, popups\n");
    for (i = 0; i < NK_LEN(kinds); ++i) for (below = 0; below < 4; ++below) {
        const float height = below == 3 ? 0.0f : 30.5f;
        const struct nk_rect place = nk_rect(10.3f, 20.7f, 400, 333.3f + (float)i);
        /* the window itself */
        if (nk_begin(ctx, "window", place, kinds[i])) {
            if (i == 2) { /* a menu takes room too */
                nk_menubar_begin(ctx);
                nk_layout_row_static(ctx, 22, 40, 1);
                nk_label(ctx, "menu", NK_TEXT_LEFT);
                nk_menubar_end(ctx);
            }
            fill(below, height);
        }
        nk_end(ctx);
        /* a group that takes the rest of a window */
        if (nk_begin(ctx, "outer", nk_rect(420, 0, 400, 400), 0)) {
            nk_layout_row_dynamic(ctx, nk_layout_free_height(ctx, 0, 0), 1);
            if (nk_group_begin(ctx, "group", kinds[i])) {
                fill(below, height);
                nk_group_end(ctx);
            }
            CHECK(get_overflow() <= 0);
        }
        nk_end(ctx);
        if (nk_begin(ctx, "with popup", nk_rect(0, 420, 400, 400), 0)) {
            if (nk_popup_begin(ctx, NK_POPUP_STATIC, "popup", kinds[i],
                nk_rect(5, 5, 300, 299.5f))) {
                fill(below, height);
                nk_popup_end(ctx);
            }
        }
        nk_end(ctx);
        nk_clear(ctx);
    }
}

static void
test_dock(void)
{
    struct nk_dock dock;
    int frame;
    printf("dock\n");
    nk_dock_init_default(&dock);
    nk_dock_place(&dock, "Scene", 0, NK_DOCK_CENTER, 0);
    nk_dock_place(&dock, "List", 0, NK_DOCK_LEFT, 0.3f);
    for (frame = 0; frame < 4; ++frame) {
        nk_dock_begin(ctx, &dock, "Main", nk_rect(0, 0, 800, 611));
        if (nk_dock_panel_begin(ctx, &dock, "Scene", 0)) fill(2, 25);
        nk_dock_panel_end(ctx, &dock);
        if (nk_dock_panel_begin(ctx, &dock, "List", NK_WINDOW_NO_SCROLLBAR)) fill(0, 0);
        nk_dock_panel_end(ctx, &dock);
        nk_dock_end(ctx, &dock);
        nk_clear(ctx);
    }
    nk_dock_free(&dock);
}

/* Without room it is 0, and that row has the standard height. Scrolling does not
 * change the result. */
static void
test_little_room(void)
{
    float before = 0;
    int i;
    printf("little room\n");
    for (i = 0; i < 3; ++i) {
        if (nk_begin(ctx, "small", nk_rect(0, 0, 200, 100), 0)) {
            nk_layout_row_dynamic(ctx, 60, 1);
            nk_button_label(ctx, "a");
            before = nk_layout_free_height(ctx, 0, 0);
            CHECK(before > 0 && before < 40);
            CHECK(nk_layout_free_height(ctx, 2, 30) <= 0);
            CHECK(nk_layout_free_height(ctx, -5, 30) >= before);
            nk_layout_row_dynamic(ctx, nk_layout_free_height(ctx, 2, 30), 1);
            CHECK(nk_widget_height(ctx) > 10);
            nk_button_label(ctx, "list");
            nk_layout_row_dynamic(ctx, 200, 1);
            nk_button_label(ctx, "much");
            CHECK(nk_layout_free_height(ctx, 0, 0) <= 0);
            nk_window_set_scroll(ctx, 0, 50);
        }
        nk_end(ctx);
        nk_clear(ctx);
    }
}

int main(void)
{
    font.height = 13;
    font.width = text_width;
    CHECK(nk_init_default(ctx, &font));
    test_windows();
    ctx->style.window.spacing = nk_vec2(0, 0);
    ctx->style.window.padding = nk_vec2(9, 13);
    test_windows();
    nk_style_default(ctx);
    test_dock();
    test_little_room();
    nk_free(ctx);
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
