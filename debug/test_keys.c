/*
 * Tests of the keys a program uses for itself: by their place on the keyboard, and
 * not while somebody is typing into a field.
 *
 *     cl /Zi /fsanitize=address debug\test_keys.c
 *     cc -g -fsanitize=address,undefined debug/test_keys.c -lm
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

static struct nk_context ctx;

static float
text_width(nk_handle handle, float height, const char *text, int length)
{
    (void)handle; (void)height; (void)text;
    return 7.0f * (float)length;
}

/* What is in the window of the test and where. */
static struct nk_rect text_place, number_place, button_place, locked_place;
static char text[32] = "text";
static int number = 5;
static nk_flags window_flags;

static void
build(void)
{
    static char locked[8] = "locked";
    if (nk_begin(&ctx, "Window", nk_rect(0, 0, 200, 200), window_flags)) {
        nk_layout_row_dynamic(&ctx, 30, 1);
        text_place = nk_widget_bounds(&ctx);
        nk_edit_string_zero_terminated(&ctx, NK_EDIT_FIELD, text, sizeof(text), 0);
        number_place = nk_widget_bounds(&ctx);
        nk_property_int(&ctx, "Number", 0, &number, 100, 1, 1);
        button_place = nk_widget_bounds(&ctx);
        nk_button_label(&ctx, "Button");
        locked_place = nk_widget_bounds(&ctx);
        nk_edit_string_zero_terminated(&ctx,
            (nk_flags)NK_EDIT_FIELD | NK_EDIT_READ_ONLY, locked,
            sizeof(locked), 0);
    }
    nk_end(&ctx);
    nk_clear(&ctx);
}

static void
click(struct nk_rect at)
{
    const int x = (int)(at.x + at.w / 2), y = (int)(at.y + at.h / 2);
    int step;
    for (step = 0; step < 4; ++step) {
        nk_input_begin(&ctx);
        nk_input_motion(&ctx, x, y);
        if (step == 1 || step == 2)
            nk_input_button(&ctx, NK_BUTTON_LEFT, x, y, step == 1);
        nk_input_end(&ctx);
        build();
    }
}

static void
tap(enum nk_keys key)
{
    nk_input_begin(&ctx);
    nk_input_key(&ctx, key, nk_true);
    nk_input_key(&ctx, key, nk_false);
    nk_input_end(&ctx);
    CHECK(nk_wants_text_input(&ctx)); /* this key still belongs to the field */
    build();
}

static void
test_places(void)
{
    const struct nk_input *in = &ctx.input;
    nk_input_begin(&ctx);
    nk_input_scan(&ctx, NK_SCAN_W, nk_true);
    nk_input_end(&ctx);
    CHECK(nk_input_is_scan_down(in, NK_SCAN_W));
    CHECK(nk_input_is_scan_pressed(in, NK_SCAN_W));
    CHECK(!nk_input_is_scan_released(in, NK_SCAN_W));
    CHECK(!nk_input_is_scan_down(in, NK_SCAN_S));

    nk_input_begin(&ctx);
    nk_input_scan(&ctx, NK_SCAN_W, nk_true); /* repeats */
    nk_input_end(&ctx);
    CHECK(nk_input_is_scan_down(in, NK_SCAN_W));
    CHECK(!nk_input_is_scan_pressed(in, NK_SCAN_W));

    nk_input_begin(&ctx);
    nk_input_scan(&ctx, NK_SCAN_W, nk_false);
    nk_input_end(&ctx);
    CHECK(!nk_input_is_scan_down(in, NK_SCAN_W));
    CHECK(nk_input_is_scan_released(in, NK_SCAN_W));

    nk_input_begin(&ctx); /* faster than a frame */
    nk_input_scan(&ctx, NK_SCAN_SPACE, nk_true);
    nk_input_scan(&ctx, NK_SCAN_SPACE, nk_false);
    nk_input_end(&ctx);
    CHECK(!nk_input_is_scan_down(in, NK_SCAN_SPACE));
    CHECK(nk_input_is_scan_pressed(in, NK_SCAN_SPACE));
    CHECK(nk_input_is_scan_released(in, NK_SCAN_SPACE));

    nk_input_begin(&ctx);
    nk_input_scan(&ctx, NK_SCAN_NONE, nk_true); /* a key without a name */
    nk_input_scan(&ctx, NK_SCAN_MAX, nk_true);
    nk_input_end(&ctx);
    CHECK(!nk_input_is_scan_down(in, NK_SCAN_NONE));
    CHECK(!nk_input_is_scan_down(in, NK_SCAN_MAX));
    CHECK(!nk_input_is_scan_pressed(0, NK_SCAN_W));
}

static void
test_typing(void)
{
    build();
    CHECK(!nk_wants_text_input(&ctx));
    click(text_place);
    CHECK(nk_wants_text_input(&ctx));
    click(button_place);
    CHECK(!nk_wants_text_input(&ctx));
    number_place.x += number_place.w * 0.7f; /* on the number itself, */
    number_place.w *= 0.3f; /* the name beside it only drags */
    click(number_place);
    CHECK(nk_wants_text_input(&ctx));
    tap(NK_KEY_ENTER);
    build();
    CHECK(!nk_wants_text_input(&ctx));
    click(locked_place); /* can only be read */
    CHECK(!nk_wants_text_input(&ctx));

    click(text_place); /* the window disappears together with the field */
    CHECK(nk_wants_text_input(&ctx));
    window_flags = NK_WINDOW_HIDDEN;
    nk_window_show(&ctx, "Window", NK_HIDDEN);
    build();
    build();
    CHECK(!nk_wants_text_input(&ctx));
}

int main(void)
{
    struct nk_user_font font;
    memset(&font, 0, sizeof(font));
    font.height = 13;
    font.width = text_width;
    CHECK(nk_init_default(&ctx, &font));
    test_places();
    test_typing();
    nk_free(&ctx);
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
