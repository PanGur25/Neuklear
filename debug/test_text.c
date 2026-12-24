/*
 * Tests of neuklear.h: inserting text that is not only Latin (N-44), keys in an
 * empty field, text in several lines.
 *
 *     cl /Zi /fsanitize=address debug\test_text.c
 *     cc -g -fsanitize=address,undefined debug/test_text.c -lm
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

#define YI "\xD0\x87"         /* a Ukrainian letter, 2 bytes */
#define ZHE "\xD0\xB6"        /* another one */
#define EURO "\xE2\x82\xAC"   /* 3 bytes */
#define FACE "\xF0\x9F\x98\x80" /* 4 bytes */

static int
holds(const struct nk_str *s, const char *expected, int runes)
{
    const int len = (int)strlen(expected);
    return nk_str_len_char(s) == len && nk_str_len(s) == runes &&
        !memcmp(nk_str_get_const(s), expected, (size_t)len);
}

/* Pastes from memory that ends right after the text, so that the address
 * sanitizer notices when more is read. */
static nk_bool
paste(struct nk_text_edit *e, const char *text)
{
    const size_t len = strlen(text);
    char *exact = (char*)malloc(len);
    nk_bool done;
    memcpy(exact, text, len);
    done = nk_textedit_paste(e, exact, (int)len);
    free(exact);
    return done;
}

static void test_paste(void)
{
    struct nk_text_edit e;
    nk_textedit_init_default(&e);
    e.mode = NK_TEXT_EDIT_MODE_INSERT;

    CHECK(paste(&e, YI ZHE EURO));
    CHECK(holds(&e.string, YI ZHE EURO, 3) && e.cursor == 3);
    CHECK(paste(&e, "ab"));
    CHECK(holds(&e.string, YI ZHE EURO "ab", 5) && e.cursor == 5);

    e.cursor = e.select_start = e.select_end = 1; /* in the middle */
    CHECK(paste(&e, FACE ZHE));
    CHECK(holds(&e.string, YI FACE ZHE ZHE EURO "ab", 7) && e.cursor == 3);
    nk_textedit_undo(&e);
    CHECK(holds(&e.string, YI ZHE EURO "ab", 5));
    nk_textedit_redo(&e);
    CHECK(holds(&e.string, YI FACE ZHE ZHE EURO "ab", 7));

    e.select_start = 1; /* in place of a selection */
    e.select_end = e.cursor = 4;
    CHECK(paste(&e, YI));
    CHECK(holds(&e.string, YI YI EURO "ab", 5) && e.cursor == 2);
    nk_textedit_free(&e);
}

/* No room: the text and the way back stay as they are. */
static void test_paste_full(void)
{
    char memory[8];
    struct nk_text_edit e;
    nk_textedit_init_fixed(&e, memory, sizeof(memory));
    e.mode = NK_TEXT_EDIT_MODE_INSERT;
    CHECK(paste(&e, YI ZHE));
    CHECK(!paste(&e, YI ZHE));
    CHECK(holds(&e.string, YI ZHE, 2) && e.cursor == 2);
    nk_textedit_undo(&e);
    CHECK(nk_str_len(&e.string) == 0);
}

static void test_insert(void)
{
    struct nk_str s;
    nk_str_init_default(&s);
    CHECK(nk_str_insert_text_char(&s, 0, YI "a", 3) == 3);  /* bytes */
    CHECK(nk_str_insert_str_char(&s, 1, ZHE) == 2);
    CHECK(holds(&s, YI ZHE "a", 3));
    CHECK(nk_str_insert_text_utf8(&s, 3, EURO YI, 2) == 2); /* runes */
    CHECK(holds(&s, YI ZHE "a" EURO YI, 5));
    CHECK(nk_str_insert_text_char(&s, 0, "", 0) == 0);
    nk_str_free(&s);
}

/* The clipboard gets bytes: letters of several bytes must arrive whole. */
static char copied[64];
static int copied_length;
static void copy(nk_handle user, const char *text, int length)
{
    (void)user;
    copied_length = length;
    if (length > 0 && length < (int)sizeof(copied))
        memcpy(copied, text, (size_t)length);
}
static float text_width(nk_handle user, float height, const char *text, int length)
{
    (void)user; (void)text;
    return height * 0.5f * (float)length;
}
static void copy_frame(struct nk_context *ctx, struct nk_text_edit *e, enum nk_keys key)
{
    nk_input_begin(ctx);
    if (key != NK_KEY_NONE) nk_input_key(ctx, key, nk_true);
    nk_input_end(ctx);
    if (nk_begin(ctx, "copy", nk_rect(0, 0, 300, 100), 0)) {
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_edit_focus(ctx, 0);
        nk_edit_buffer(ctx, NK_EDIT_FIELD, e, nk_filter_default);
    }
    nk_end(ctx);
    nk_clear(ctx);
    nk_input_begin(ctx);
    if (key != NK_KEY_NONE) nk_input_key(ctx, key, nk_false);
    nk_input_end(ctx);
}
static void test_copy(void)
{
    static const char text[] = "a" ZHE YI "b" EURO;
    struct nk_user_font font;
    struct nk_context ctx;
    struct nk_text_edit e;
    memset(&font, 0, sizeof(font));
    font.height = 14;
    font.width = text_width;
    CHECK(nk_init_default(&ctx, &font));
    ctx.clip.copy = copy;
    nk_textedit_init_default(&e);
    nk_str_append_str_char(&e.string, text);

    copy_frame(&ctx, &e, NK_KEY_NONE);
    e.select_start = 0; /* all */
    e.select_end = e.cursor = 5;
    copy_frame(&ctx, &e, NK_KEY_COPY);
    CHECK(copied_length == (int)sizeof(text) - 1);
    CHECK(!memcmp(copied, text, sizeof(text) - 1));

    e.select_start = 3; /* in the middle, selected backwards */
    e.select_end = e.cursor = 1;
    copy_frame(&ctx, &e, NK_KEY_COPY);
    CHECK(copied_length == (int)sizeof(ZHE YI) - 1);
    CHECK(!memcmp(copied, ZHE YI, sizeof(ZHE YI) - 1));
    nk_textedit_free(&e);
    nk_free(&ctx);
}

/* An empty text has memory, but no letters: nothing in it may be read. The address is
 * one that nobody owns, and whose lower half is negative as a whole number. */
static void test_empty(void)
{
    static const enum nk_keys keys[] = {NK_KEY_UP, NK_KEY_DOWN, NK_KEY_LEFT,
        NK_KEY_RIGHT, NK_KEY_TEXT_LINE_START, NK_KEY_TEXT_LINE_END, NK_KEY_TEXT_START,
        NK_KEY_TEXT_END, NK_KEY_TEXT_WORD_LEFT, NK_KEY_TEXT_WORD_RIGHT};
    struct nk_user_font font;
    int i, shift;
    memset(&font, 0, sizeof(font));
    font.height = 14;
    font.width = text_width;
    for (i = 0; i < (int)(sizeof(keys)/sizeof(keys[0])); ++i)
    for (shift = 0; shift < 2; ++shift) {
        struct nk_text_edit e;
        nk_textedit_init_fixed(&e, (void*)(size_t)0x90000000u, 16);
        e.single_line = 0;
        nk_textedit_key(&e, keys[i], shift, &font, 16);
        CHECK(e.cursor == 0 && e.select_start == 0 && e.select_end == 0);
    }
}

/* The lines that nk_text_wrap() has drawn, with '|' behind each. */
static char lines[256];
static float widest;
static void wrap(struct nk_context *ctx, const char *text, float width, float height)
{
    const struct nk_command *c;
    size_t used = 0;
    nk_style_push_vec2(ctx, &ctx->style.window.padding, nk_vec2(0, 0));
    nk_style_push_vec2(ctx, &ctx->style.window.spacing, nk_vec2(0, 0));
    if (nk_begin(ctx, "wrap", nk_rect(0, 0, 500, 900), NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_static(ctx, height, (int)width, 1);
        nk_text_wrap(ctx, text, (int)strlen(text));
    }
    nk_end(ctx);
    nk_style_pop_vec2(ctx);
    nk_style_pop_vec2(ctx);
    widest = 0;
    nk_foreach(c, ctx) if (c->type == NK_COMMAND_TEXT) {
        const struct nk_command_text *t = (const struct nk_command_text*)c;
        const float w = text_width(nk_handle_ptr(0), t->height, t->string,
            t->string[t->length-1] == ' ' ? t->length - 1 : t->length);
        widest = NK_MAX(widest, w);
        memcpy(lines + used, t->string, (size_t)t->length);
        used += (size_t)t->length;
        lines[used++] = '|';
    }
    lines[used] = 0;
    nk_clear(ctx);
}
/* A letter is 7 pixels wide. */
static void test_wrap(void)
{
    static const struct {const char *text; float width; const char *lines;} t[] = {
        {"one two three", 60, "one two |three|"},
        {"one two three", 49, "one two|three|"}, /* fits exactly without the space */
        {"one two three", 48, "one |two |three|"},
        /* a word longer than a line is divided, no letter is cut */
        {"C:/games/example/data", 60, "C:/games|/example|/data|"},
        {"abcdefgh", 53, "abcdefg|h|"}, /* only the last one does not fit */
        {"see C:/games/example now", 60, "see |C:/games|/example |now|"},
        {"ab cdefghi", 60, "ab |cdefghi|"},
        {"abc", 3, "a|b|c|"}, /* no room for a single letter */
        {YI ZHE YI ZHE, 16, YI "|" ZHE "|" YI "|" ZHE "|"},
        {"", 60, ""}
    };
    struct nk_user_font font;
    struct nk_context ctx;
    int i, pad;
    memset(&font, 0, sizeof(font));
    font.height = 14;
    font.width = text_width;
    CHECK(nk_init_default(&ctx, &font));
    for (pad = 0; pad < 2; ++pad)
    for (i = 0; i < (int)(sizeof(t)/sizeof(t[0])); ++i) {
        const int len = (int)strlen(t[i].text);
        const float width = t[i].width + (float)(pad * 6);
        float height;
        ctx.style.text.padding = nk_vec2((float)(pad * 3), (float)(pad * 2));
        height = nk_text_wrap_height(&ctx, t[i].text, len, width);
        wrap(&ctx, t[i].text, width, height);
        CHECK(!strcmp(lines, t[i].lines));
        if (strcmp(lines, t[i].lines)) printf("    \"%s\"\n", lines);
        CHECK(widest <= NK_MAX(t[i].width, 7));
        CHECK(len ? height > 0 : height == 0);
        if (!len) continue;
        wrap(&ctx, t[i].text, width, height - 1); /* no higher than needed */
        CHECK(strcmp(lines, t[i].lines));
    }
    CHECK(nk_text_wrap_height(&ctx, "abc", 3, 0) > 0);
    nk_free(&ctx);
}

int main(void)
{
    test_wrap();
    test_empty();
    test_copy();
    test_paste();
    test_paste_full();
    test_insert();
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
