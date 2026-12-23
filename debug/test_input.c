/*
 * Tests of neuklear.h: clicks that are over before the frame ends, as a touchpad
 * makes them, which have to do the same as slow ones, and text that an input
 * method is still composing.
 *
 *     cl /Zi /fsanitize=address debug\test_input.c
 *     cc -g -fsanitize=address,undefined debug/test_input.c -lm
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

/* What the interface has done so far. */
struct state {
    int presses, chosen;
    nk_bool checked, combo_open, editing;
    int behind; /* presses of the button in the window behind */
    struct nk_rect button, check, edit, combo, back_button;
};

static void
build_windows(struct nk_context *ctx, struct state *s)
{
    static char text[32] = "text";
    if (nk_begin(ctx, "Back", nk_rect(150, 0, 300, 200), NK_WINDOW_TITLE)) {
        nk_layout_row_static(ctx, 30, 100, 2);
        nk_spacer(ctx);
        s->back_button = nk_widget_bounds(ctx);
        if (nk_button_label(ctx, "Behind")) ++s->behind;
    }
    nk_end(ctx);
    if (nk_begin(ctx, "Front", nk_rect(0, 0, 200, 300), NK_WINDOW_TITLE)) {
        nk_layout_row_dynamic(ctx, 30, 1);
        s->button = nk_widget_bounds(ctx);
        if (nk_button_label(ctx, "Press")) ++s->presses;
        s->check = nk_widget_bounds(ctx);
        nk_checkbox_label(ctx, "Check", &s->checked);
        s->edit = nk_widget_bounds(ctx);
        s->editing = (nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, text,
            sizeof(text), 0) & NK_EDIT_ACTIVE) != 0;
        s->combo = nk_widget_bounds(ctx);
        s->combo_open = nk_false;
        if (nk_combo_begin_label(ctx, "Choose", nk_vec2(150, 100))) {
            s->combo_open = nk_true;
            nk_combo_end(ctx);
        }
    }
    nk_end(ctx);
}

static void
build(struct nk_context *ctx, struct state *s)
{
    build_windows(ctx, s);
    nk_clear(ctx);
}

/* Moves the mouse there and changes the left button "changes" times. */
static void
frame(struct nk_context *ctx, struct state *s, struct nk_rect at, int changes)
{
    const int x = (int)(at.x + at.w - 12), y = (int)(at.y + at.h / 2);
    nk_input_begin(ctx);
    nk_input_motion(ctx, x, y);
    while (changes-- > 0)
        nk_input_button(ctx, NK_BUTTON_LEFT, x, y,
            !ctx->input.mouse.buttons[NK_BUTTON_LEFT].down);
    nk_input_end(ctx);
    build(ctx, s);
}

static void
click(struct nk_context *ctx, struct state *s, struct nk_rect at, nk_bool quick)
{
    frame(ctx, s, at, 0);
    frame(ctx, s, at, quick ? 2 : 1);
    if (!quick) frame(ctx, s, at, 1);
    frame(ctx, s, at, 0);
}

static void
test_click(nk_bool quick)
{
    struct nk_context ctx;
    struct nk_user_font font;
    struct state s;
    memset(&font, 0, sizeof(font));
    memset(&s, 0, sizeof(s));
    font.height = 13;
    font.width = text_width;
    CHECK(nk_init_default(&ctx, &font));
    build(&ctx, &s);

    click(&ctx, &s, s.button, quick);
    CHECK(s.presses == 1);
    click(&ctx, &s, s.check, quick);
    CHECK(s.checked);
    click(&ctx, &s, s.check, quick);
    CHECK(!s.checked);
    click(&ctx, &s, s.edit, quick);
    CHECK(s.editing);
    click(&ctx, &s, s.button, quick);
    CHECK(!s.editing && s.presses == 2);
    click(&ctx, &s, s.combo, quick);
    CHECK(s.combo_open);
    click(&ctx, &s, s.edit, quick); /* beside it: closes it */
    CHECK(!s.combo_open);
    CHECK(nk_window_is_active(&ctx, "Front"));
    click(&ctx, &s, s.back_button, quick); /* raises the window behind */
    CHECK(nk_window_is_active(&ctx, "Back"));
    click(&ctx, &s, s.back_button, quick);
    CHECK(s.behind >= 1);
    CHECK(s.presses == 2);
    nk_free(&ctx);
}

/* Is this text drawn? Builds the interface once more. */
static int
shows(struct nk_context *ctx, struct state *s, const char *wanted)
{
    const struct nk_command *c;
    int found = 0;
    build_windows(ctx, s);
    nk_foreach(c, ctx) {
        const struct nk_command_text *t = (const struct nk_command_text*)c;
        if (c->type == NK_COMMAND_TEXT && t->length == (int)strlen(wanted) &&
            !memcmp(t->string, wanted, strlen(wanted))) found = 1;
    }
    nk_clear(ctx);
    return found;
}

static void
test_compose(void)
{
    struct nk_context ctx;
    struct nk_user_font font;
    struct state s;
    struct nk_rect caret, moved;
    char many[2 * NK_COMPOSE_MAX];
    int i;
    memset(&font, 0, sizeof(font));
    memset(&s, 0, sizeof(s));
    font.height = 13;
    font.width = text_width;
    CHECK(nk_init_default(&ctx, &font));
    build(&ctx, &s);
    CHECK(!nk_input_caret(&ctx, &caret));
    nk_input_compose(&ctx, "ab", 2); /* nowhere to go */
    build(&ctx, &s);
    CHECK(!ctx.composing_len);

    click(&ctx, &s, s.edit, nk_false);
    build(&ctx, &s);
    CHECK(s.editing && nk_input_caret(&ctx, &caret) && nk_input_caret(&ctx, 0));
    CHECK(caret.x >= s.edit.x && caret.x <= s.edit.x + s.edit.w);
    CHECK(caret.y >= s.edit.y && caret.y + caret.h <= s.edit.y + s.edit.h);
    nk_input_compose(&ctx, "\xC2\xB4", 2);
    CHECK(shows(&ctx, &s, "\xC2\xB4"));
    CHECK(shows(&ctx, &s, "\xC2\xB4")); /* until it is taken away */
    CHECK(nk_input_caret(&ctx, &moved) && moved.x == caret.x);
    nk_input_compose(&ctx, 0, 0);
    CHECK(!shows(&ctx, &s, "\xC2\xB4"));

    nk_input_begin(&ctx); /* the finished letter moves the caret */
    nk_input_unicode(&ctx, 0xE9);
    nk_input_end(&ctx);
    build(&ctx, &s);
    CHECK(nk_input_caret(&ctx, &moved) && moved.x > caret.x);

    /* too long, and wider than the field: cut between two letters */
    for (i = 0; i + 2 < (int)sizeof(many); i += 3) memcpy(many + i, "\xE4\xB8\xAD", 3);
    nk_input_compose(&ctx, many, i);
    CHECK(ctx.composing_len == NK_COMPOSE_MAX / 3 * 3);
    build(&ctx, &s);
    CHECK(nk_input_caret(&ctx, &caret) && caret.x == moved.x);

    click(&ctx, &s, s.button, nk_false); /* leaves the field */
    build(&ctx, &s);
    CHECK(!s.editing && !nk_input_caret(&ctx, &caret) && !ctx.composing_len);
    nk_free(&ctx);
}

int main(void)
{
    test_click(nk_false);
    test_click(nk_true);
    test_compose();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
