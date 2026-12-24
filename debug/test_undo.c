/*
 * Tests of neuklear.h: undo and redo in a text field.
 *
 *     cl /Zi /fsanitize=address debug\test_undo.c
 *     cc -g -fsanitize=address,undefined debug/test_undo.c -lm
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

static int
holds(const struct nk_str *s, const char *expected, int runes)
{
    const int len = (int)strlen(expected);
    return nk_str_len_char(s) == len && nk_str_len(s) == runes &&
        !memcmp(nk_str_get_const(s), expected, (size_t)len);
}

static void start(struct nk_text_edit *e)
{
    nk_textedit_init_default(e);
    e->mode = NK_TEXT_EDIT_MODE_INSERT;
}

static void type(struct nk_text_edit *e, const char *text)
{
    nk_textedit_text(e, text, (int)strlen(text));
}

/* Every typed letter is a step to undo, wherever the cursor is. */
static void test_typing(void)
{
    struct nk_text_edit e;
    start(&e);

    type(&e, "first"); /* at the end */
    nk_textedit_undo(&e);
    CHECK(holds(&e.string, "firs", 4) && e.cursor == 4);
    nk_textedit_redo(&e);
    CHECK(holds(&e.string, "first", 5) && e.cursor == 5);

    e.cursor = 1; /* in the middle */
    type(&e, ZHE "x");
    CHECK(holds(&e.string, "f" ZHE "xirst", 7) && e.cursor == 3);
    nk_textedit_undo(&e);
    CHECK(holds(&e.string, "f" ZHE "irst", 6) && e.cursor == 2);
    nk_textedit_undo(&e);
    CHECK(holds(&e.string, "first", 5) && e.cursor == 1);
    nk_textedit_redo(&e);
    nk_textedit_redo(&e);
    CHECK(holds(&e.string, "f" ZHE "xirst", 7) && e.cursor == 3);

    e.cursor = 0; /* at the start, then back through all steps */
    type(&e, YI);
    CHECK(holds(&e.string, YI "f" ZHE "xirst", 8) && e.cursor == 1);
    nk_textedit_undo(&e);
    CHECK(holds(&e.string, "f" ZHE "xirst", 7) && e.cursor == 0);
    while (e.undo.undo_point) nk_textedit_undo(&e);
    CHECK(nk_str_len(&e.string) == 0);
    nk_textedit_free(&e);
}

/* Replacing a letter is one step, not two. */
static void test_replacing(void)
{
    struct nk_text_edit e;
    start(&e);
    type(&e, "one");
    e.mode = NK_TEXT_EDIT_MODE_REPLACE;
    e.cursor = 1;
    type(&e, ZHE);
    CHECK(holds(&e.string, "o" ZHE "e", 3) && e.cursor == 2);
    CHECK(e.undo.undo_point == 4);
    nk_textedit_undo(&e);
    CHECK(holds(&e.string, "one", 3));
    nk_textedit_redo(&e);
    CHECK(holds(&e.string, "o" ZHE "e", 3));
    nk_textedit_free(&e);
}

/* No room for the letter: no step to undo either. */
static void test_typing_full(void)
{
    char memory[4]; /* room for three letters */
    struct nk_text_edit e;
    nk_textedit_init_fixed(&e, memory, sizeof(memory));
    e.mode = NK_TEXT_EDIT_MODE_INSERT;
    type(&e, "abcd");
    CHECK(holds(&e.string, "abc", 3) && e.cursor == 3 && e.undo.undo_point == 3);
    e.cursor = 1;
    type(&e, "x");
    CHECK(holds(&e.string, "abc", 3) && e.cursor == 1 && e.undo.undo_point == 3);

    e.mode = NK_TEXT_EDIT_MODE_REPLACE; /* a longer letter does not fit */
    type(&e, ZHE);
    CHECK(holds(&e.string, "ac", 2) && e.cursor == 1);
    nk_textedit_undo(&e);
    CHECK(holds(&e.string, "abc", 3));
    while (e.undo.undo_point) nk_textedit_undo(&e);
    CHECK(nk_str_len(&e.string) == 0);
}

/* The same through a field in a window: letters and Ctrl+Z come from the keyboard. */
static float text_width(nk_handle user, float height, const char *text, int length)
{
    (void)user; (void)text;
    return height * 0.5f * (float)length;
}
static void field_frame(struct nk_context *ctx, struct nk_text_edit *e, char letter,
    enum nk_keys key)
{
    nk_input_begin(ctx);
    if (letter) nk_input_char(ctx, letter);
    if (key != NK_KEY_NONE) nk_input_key(ctx, key, nk_true);
    nk_input_end(ctx);
    if (nk_begin(ctx, "field", nk_rect(0, 0, 300, 200), 0)) {
        nk_layout_row_dynamic(ctx, 150, 1);
        nk_edit_focus(ctx, NK_EDIT_ALWAYS_INSERT_MODE);
        nk_edit_buffer(ctx, NK_EDIT_BOX, e, nk_filter_default);
    }
    nk_end(ctx);
    nk_clear(ctx);
    nk_input_begin(ctx);
    if (key != NK_KEY_NONE) nk_input_key(ctx, key, nk_false);
    nk_input_end(ctx);
}
static void test_field(void)
{
    struct nk_user_font font;
    struct nk_context ctx;
    struct nk_text_edit e;
    int i;
    memset(&font, 0, sizeof(font));
    font.height = 14;
    font.width = text_width;
    CHECK(nk_init_default(&ctx, &font));
    nk_textedit_init_default(&e);
    nk_str_append_str_char(&e.string, "one\ntwo\nthree");

    field_frame(&ctx, &e, 0, NK_KEY_NONE);
    e.cursor = e.select_start = e.select_end = 7; /* the end of the second line */
    for (i = 0; i < 4; ++i) field_frame(&ctx, &e, "#abc"[i], NK_KEY_NONE);
    CHECK(holds(&e.string, "one\ntwo#abc\nthree", 17));
    field_frame(&ctx, &e, 0, NK_KEY_TEXT_UNDO);
    field_frame(&ctx, &e, 0, NK_KEY_TEXT_UNDO);
    CHECK(holds(&e.string, "one\ntwo#a\nthree", 15) && e.cursor == 9);
    field_frame(&ctx, &e, 0, NK_KEY_TEXT_REDO);
    CHECK(holds(&e.string, "one\ntwo#ab\nthree", 16) && e.cursor == 10);
    for (i = 0; i < 4; ++i) field_frame(&ctx, &e, 0, NK_KEY_TEXT_UNDO);
    CHECK(holds(&e.string, "one\ntwo\nthree", 13));
    nk_textedit_free(&e);
    nk_free(&ctx);
}

/* Pastes the same letter many times. */
static void paste_many(struct nk_text_edit *e, char letter, int count)
{
    char *text = (char*)malloc((size_t)count);
    memset(text, letter, (size_t)count);
    CHECK(nk_textedit_paste(e, text, count));
    free(text);
}

/* The text is made of these runs of letters, for example "A300 B400". */
static int
consists_of(const struct nk_text_edit *e, const char *runs)
{
    const char *text = nk_str_get_const(&e->string);
    const int len = nk_str_len_char(&e->string);
    int at = 0;
    while (*runs) {
        char *next;
        const char letter = *runs;
        long count = strtol(runs + 1, &next, 10);
        for (; count > 0; --count, ++at)
            if (at >= len || text[at] != letter) return 0;
        for (runs = next; *runs == ' '; ++runs);
    }
    return at == len;
}

/* Places and lengths above 32767. */
static void test_long_text(void)
{
    struct nk_text_edit e;
    start(&e);
    paste_many(&e, 'A', 40000);
    nk_textedit_undo(&e); /* too long to be kept, there is no way forward */
    CHECK(nk_str_len(&e.string) == 0 && e.cursor == 0);
    nk_textedit_redo(&e);
    CHECK(nk_str_len(&e.string) == 0 && e.cursor == 0);

    paste_many(&e, 'A', 40000);
    e.cursor = 39000;
    type(&e, "x");
    nk_textedit_undo(&e);
    CHECK(consists_of(&e, "A40000") && e.cursor == 39000);
    nk_textedit_redo(&e);
    CHECK(consists_of(&e, "A39000 x1 A1000") && e.cursor == 39001);
    nk_textedit_free(&e);
}

/* The history keeps NK_TEXTEDIT_UNDOCHARCOUNT letters. When they do not suffice, the
 * steps that would be repeated last are given up, the others stay right. */
static void test_large_pastes(void)
{
    struct nk_text_edit e;
    start(&e);
    paste_many(&e, 'A', 300);
    paste_many(&e, 'B', 400);
    paste_many(&e, 'C', 500);
    nk_textedit_undo(&e);
    CHECK(consists_of(&e, "A300 B400"));
    nk_textedit_undo(&e);
    CHECK(consists_of(&e, "A300"));
    nk_textedit_undo(&e);
    CHECK(consists_of(&e, ""));
    nk_textedit_redo(&e);
    CHECK(consists_of(&e, "A300"));
    nk_textedit_redo(&e);
    CHECK(consists_of(&e, "A300 B400"));
    nk_textedit_redo(&e); /* the third one is given up */
    CHECK(consists_of(&e, "A300 B400") && e.cursor == 700);
    nk_textedit_undo(&e);
    CHECK(consists_of(&e, "A300"));
    nk_textedit_free(&e);

    start(&e); /* the only step forward is given up, undoing goes on */
    paste_many(&e, 'A', 600);
    paste_many(&e, 'B', 500);
    nk_textedit_undo(&e);
    nk_textedit_undo(&e);
    CHECK(consists_of(&e, ""));
    nk_textedit_redo(&e);
    CHECK(consists_of(&e, "A600"));
    nk_textedit_free(&e);
}

/* Many random changes, compared with copies of the text. texts[now] is the text of the
 * editor, before it are the texts to go back to, after it those to go forward to. */
#define TEXTS 4096
static char *texts[TEXTS];
static int now, last;

static char *copy_text(const struct nk_text_edit *e)
{
    const int len = nk_str_len_char(&e->string);
    char *text = (char*)malloc((size_t)len + 1);
    if (len) memcpy(text, nk_str_get_const(&e->string), (size_t)len);
    text[len] = 0;
    return text;
}
static int same_text(const struct nk_text_edit *e)
{
    const size_t len = strlen(texts[now]);
    return (size_t)nk_str_len_char(&e->string) == len &&
        (!len || !memcmp(nk_str_get_const(&e->string), texts[now], len));
}
static void remember(const struct nk_text_edit *e)
{
    while (last > now) free(texts[last--]);
    texts[++now] = copy_text(e);
    last = now;
}
static int sound(const struct nk_text_edit *e)
{
    const struct nk_text_undo_state *s = &e->undo;
    return s->undo_point >= 0 && s->undo_point <= s->redo_point &&
        s->redo_point <= NK_TEXTEDIT_UNDOSTATECOUNT &&
        s->undo_char_point >= 0 && s->undo_char_point <= s->redo_char_point &&
        s->redo_char_point <= NK_TEXTEDIT_UNDOCHARCOUNT &&
        (s->redo_point < NK_TEXTEDIT_UNDOSTATECOUNT ||
         s->redo_char_point == NK_TEXTEDIT_UNDOCHARCOUNT);
}
static void random_change(struct nk_text_edit *e)
{
    static const char *const letters[] = {"a", "b", YI, ZHE};
    const int len = nk_str_len(&e->string);
    e->cursor = e->select_start = e->select_end = rand() % (len + 1);
    switch (rand() % 8) {
    case 0: { /* paste, sometimes more than the history can keep */
        char text[1200];
        const int count = 1 + rand() % (rand() % 6 ? 300 : 1200);
        memset(text, 'A' + rand() % 26, sizeof(text));
        nk_textedit_paste(e, text, count);
    } break;
    case 1: case 2: /* delete a part */
        if (e->cursor < len) {
            const int most = rand() % 6 ? 300 : 1200, rest = len - e->cursor;
            nk_textedit_delete(e, e->cursor, 1 + rand() % (most < rest ? most : rest));
            break;
        } /* fallthrough */
    default:
        e->mode = (unsigned char)(rand() % 4 ?
            NK_TEXT_EDIT_MODE_INSERT : NK_TEXT_EDIT_MODE_REPLACE);
        type(e, letters[rand() % 4]);
        e->mode = NK_TEXT_EDIT_MODE_INSERT;
    }
}
static void test_random(void)
{
    int seed, i, wrong = 0;
    for (seed = 1; seed <= 40 && !wrong; ++seed) {
        struct nk_text_edit e;
        srand((unsigned)seed);
        start(&e);
        now = last = 0;
        texts[0] = copy_text(&e);
        for (i = 0; i < 400 && !wrong; ++i) {
            const int action = rand() % 10, times = 1 + rand() % 12;
            int k;
            if (action < 6) {
                random_change(&e);
                remember(&e);
            } else for (k = 0; k < times && !wrong; ++k) {
                if (action < 8 && e.undo.undo_point) {
                    nk_textedit_undo(&e);
                    --now;
                } else if (action >= 8 && e.undo.redo_point < NK_TEXTEDIT_UNDOSTATECOUNT) {
                    nk_textedit_redo(&e);
                    ++now;
                } else break;
                wrong = now < 0 || now > last || !same_text(&e) || !sound(&e);
            }
            wrong = wrong || !sound(&e);
        }
        if (wrong) printf("  seed %d, change %d\n", seed, i);
        while (last >= 0) free(texts[last--]);
        nk_textedit_free(&e);
    }
    CHECK(!wrong);
}

int main(void)
{
    test_typing();
    test_replacing();
    test_typing_full();
    test_field();
    test_long_text();
    test_large_pastes();
    test_random();
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
