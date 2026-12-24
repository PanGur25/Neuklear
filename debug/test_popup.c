/*
 * Tests of neuklear.h: a list or menu that is open lies above all windows, so
 * a click into it must not reach the window behind it.
 *
 *     cl /Zi /fsanitize=address debug\test_popup.c
 *     cc -g -fsanitize=address,undefined debug/test_popup.c -lm
 */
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

static float
text_width(nk_handle handle, float height, const char *text, int length)
{
    (void)handle; (void)height; (void)text;
    return 7.0f * (float)length;
}

/* "Owner" has the list. "Behind" lies below the owner on the screen, the open list
 * reaches over it. */
struct state {
    struct nk_context ctx;
    struct nk_user_font font;
    nk_flags owner_flags;
    nk_bool behind_first;   /* the program builds this window first */
    nk_bool no_list;        /* the program does not show the list any more */
    nk_bool open;
    int chosen, pressed, owner_pressed;
    float value;
    struct nk_rect list, item, button, slider, owner_button;
};

static void
build_owner(struct state *s)
{
    struct nk_context *ctx = &s->ctx;
    s->open = nk_false;
    if (nk_begin(ctx, "Owner", nk_rect(0, 0, 200, 100), s->owner_flags)) {
        nk_layout_row_dynamic(ctx, 30, 1);
        s->owner_button = nk_widget_bounds(ctx);
        if (nk_button_label(ctx, "Owner")) ++s->owner_pressed;
        s->list = nk_widget_bounds(ctx);
        if (!s->no_list && nk_combo_begin_label(ctx, "Choose", nk_vec2(190, 200))) {
            int i;
            s->open = nk_true;
            nk_layout_row_dynamic(ctx, 30, 1);
            for (i = 0; i < 4; ++i) {
                if (i == 2) s->item = nk_widget_bounds(ctx);
                if (nk_combo_item_label(ctx, "Item", NK_TEXT_LEFT)) ++s->chosen;
            }
            nk_combo_end(ctx);
        }
    }
    nk_end(ctx);
}

static void
build_behind(struct state *s)
{
    struct nk_context *ctx = &s->ctx;
    if (nk_begin(ctx, "Behind", nk_rect(0, 110, 200, 300), 0)) {
        nk_layout_row_dynamic(ctx, 60, 1);
        s->button = nk_widget_bounds(ctx);
        if (nk_button_label(ctx, "Behind")) ++s->pressed;
        s->slider = nk_widget_bounds(ctx);
        nk_slider_float(ctx, 0, &s->value, 100, 1);
    }
    nk_end(ctx);
}

static void
frame(struct state *s, float x, float y, nk_bool down)
{
    struct nk_context *ctx = &s->ctx;
    nk_input_begin(ctx);
    nk_input_motion(ctx, (int)x, (int)y);
    if (ctx->input.mouse.buttons[NK_BUTTON_LEFT].down != down)
        nk_input_button(ctx, NK_BUTTON_LEFT, (int)x, (int)y, down);
    nk_input_end(ctx);
    if (s->behind_first) build_behind(s);
    build_owner(s);
    if (!s->behind_first) build_behind(s);
    nk_clear(ctx);
}

static void
click(struct state *s, float x, float y)
{
    frame(s, x, y, nk_false);
    frame(s, x, y, nk_true);
    frame(s, x, y, nk_false);
    frame(s, x, y, nk_false);
}

#define MIDDLE(r) (r).x + (r).w / 2, (r).y + (r).h / 2

static void
start(struct state *s, nk_flags owner_flags, nk_bool behind_first)
{
    memset(s, 0, sizeof(*s));
    s->owner_flags = owner_flags;
    s->behind_first = behind_first;
    s->font.height = 13;
    s->font.width = text_width;
    CHECK(nk_init_default(&s->ctx, &s->font));
    frame(s, 500, 500, nk_false);
}

static void
open_list(struct state *s)
{
    click(s, MIDDLE(s->list));
    CHECK(s->open);
    frame(s, MIDDLE(s->list), nk_false);
}

static void
test_choose(nk_flags owner_flags, nk_bool behind_first)
{
    struct state s;
    start(&s, owner_flags, behind_first);
    click(&s, MIDDLE(s.button)); /* now this window is the upper one */
    CHECK(s.pressed == 1);

    open_list(&s);
    CHECK(NK_INBOX(s.item.x + s.item.w / 2, s.item.y + s.item.h / 2,
        s.button.x, s.button.y, s.button.w, s.button.h));
    click(&s, MIDDLE(s.item));
    CHECK(s.chosen == 1 && !s.open);
    CHECK(s.pressed == 1); /* the click was for the list only */

    /* afterwards both windows take clicks again */
    click(&s, MIDDLE(s.button));
    CHECK(s.pressed == 2);
    click(&s, MIDDLE(s.owner_button));
    CHECK(s.owner_pressed == 1);
    click(&s, MIDDLE(s.button));
    CHECK(s.pressed == 3);
    nk_free(&s.ctx);
}

/* The button of the mouse stays down after the choice and the mouse moves. */
static void
test_hold(nk_flags owner_flags, nk_bool behind_first)
{
    struct state s;
    start(&s, owner_flags, behind_first);
    s.value = 50;
    open_list(&s);
    frame(&s, MIDDLE(s.item), nk_false);
    frame(&s, MIDDLE(s.item), nk_true);
    frame(&s, MIDDLE(s.slider), nk_true);
    frame(&s, s.slider.x + s.slider.w - 5, s.slider.y + 30, nk_true);
    frame(&s, s.slider.x + s.slider.w - 5, s.slider.y + 30, nk_false);
    if (s.open) click(&s, 500, 500); /* chosen only when released, so not chosen */
    CHECK(!s.open);
    CHECK(s.pressed == 0 && s.value == 50);
    click(&s, MIDDLE(s.button));
    CHECK(s.pressed == 1);
    nk_free(&s.ctx);
}

/* A click beside the list closes it. */
static void
test_beside(nk_flags owner_flags, nk_bool behind_first)
{
    struct state s;
    start(&s, owner_flags, behind_first);
    open_list(&s);
    click(&s, 500, 500);
    CHECK(!s.open && !s.chosen && !s.pressed);
    click(&s, MIDDLE(s.owner_button));
    CHECK(s.owner_pressed == 1);
    click(&s, MIDDLE(s.button));
    CHECK(s.pressed == 1);
    nk_free(&s.ctx);
}

/* The list disappears while it is open: its window has to work again. */
static void
test_gone(nk_flags owner_flags, nk_bool behind_first)
{
    struct state s;
    start(&s, owner_flags, behind_first);
    open_list(&s);
    s.no_list = nk_true;
    frame(&s, 500, 500, nk_false);
    frame(&s, 500, 500, nk_false);
    click(&s, MIDDLE(s.owner_button));
    click(&s, MIDDLE(s.owner_button));
    CHECK(s.owner_pressed == 2);
    click(&s, MIDDLE(s.button));
    CHECK(s.pressed == 1);
    nk_free(&s.ctx);
}

int main(void)
{
    static const nk_flags flags[] = {0, NK_WINDOW_BACKGROUND};
    int i;
    for (i = 0; i < 4; ++i) {
        const nk_flags owner = flags[i / 2];
        const nk_bool behind_first = i % 2;
        printf("%s, %s first\n", owner ? "background" : "ordinary",
            behind_first ? "behind" : "owner");
        test_choose(owner, behind_first);
        test_hold(owner, behind_first);
        test_beside(owner, behind_first);
        test_gone(owner, behind_first);
    }
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
