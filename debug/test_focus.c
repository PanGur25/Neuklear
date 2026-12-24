/*
 * Tests of the control without a mouse: every element keeps its number, the focus
 * moves with Tab, arrows and a gamepad, and a hotkey acts where the focus is.
 *
 *     cl /Zi /fsanitize=address debug\test_focus.c
 *     cc -g -fsanitize=address,undefined debug/test_focus.c -lm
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

/* Which element has the focus, by the name the test gives it. */
static char focused[32];

static void
note(const char *name)
{
    if (nk_widget_has_focus(ctx)) strcpy(focused, name);
}

typedef void (*interface)(void);
static interface shown;

static void
frame(void)
{
    focused[0] = 0;
    shown();
    nk_clear(ctx);
}

static void
start(interface what)
{
    CHECK(nk_init_default(ctx, &font));
    shown = what;
    frame();
}

/* A key goes down in one frame and up in the next. The focus moves at the end of a
 * frame, so there is one more. */
static void
press(enum nk_keys key, nk_bool shift)
{
    int step;
    for (step = 0; step < 3; ++step) {
        nk_input_begin(ctx);
        if (shift) nk_input_key(ctx, NK_KEY_SHIFT, step == 0);
        if (step < 2) nk_input_key(ctx, key, step == 0);
        nk_input_end(ctx);
        frame();
    }
}

static void
press_pad(enum nk_pads button)
{
    int step;
    for (step = 0; step < 3; ++step) {
        nk_input_begin(ctx);
        nk_input_pad(ctx, button, step == 0);
        nk_input_end(ctx);
        frame();
    }
}

static void
type(const char *text)
{
    nk_input_begin(ctx);
    for (; *text; ++text) nk_input_char(ctx, *text);
    nk_input_end(ctx);
    frame();
}

static void
click(struct nk_rect at)
{
    const int x = (int)(at.x + at.w / 2), y = (int)(at.y + at.h / 2);
    int step;
    for (step = 0; step < 4; ++step) {
        nk_input_begin(ctx);
        nk_input_motion(ctx, x, y);
        if (step == 1 || step == 2)
            nk_input_button(ctx, NK_BUTTON_LEFT, x, y, step == 1);
        nk_input_end(ctx);
        frame();
    }
}

#define EXPECT(name) do { ++checks; if (strcmp(focused, name)) { ++failures; \
    printf("  FAILED %s:%d: focus is on \"%s\", not \"%s\"\n", __FILE__, \
        __LINE__, focused, name); } } while (0)

#include "focus/widgets.h"
#include "focus/numbers.h"
#include "focus/scrolling.h"
#include "focus/windows.h"
#include "focus/color.h"
#include "focus/gamepad.h"
#include "focus/mouse.h"
#include "focus/default.h"
#include "focus/finished.h"
#include "focus/last_item.h"

int main(void)
{
    font.height = 13;
    font.width = text_width;
    test_tab();
    test_elements();
    test_lists();
    test_numbers();
    test_changing_numbers();
    test_scrolling();
    test_list();
    test_hotkeys();
    test_title();
    test_color();
    test_gamepad();
    test_menus();
    test_mouse();
    test_drag_after_tab();
    test_cancel();
    test_default();
    test_hidden_default();
    test_finished_values();
    test_finished_drag();
    test_slow_drag();
    test_last_item();
    test_hold_mouse();
    test_changed();
    test_finished_text();
    test_finished_places();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
