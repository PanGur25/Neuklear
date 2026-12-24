/*
 * Several fonts at once, see nk_software_set_fonts(): sizes, symbols inside of a
 * text, fonts from memory, bad lists and too little memory.
 *
 * Run it in the folder of neuklear.h:
 *     cl debug\test_fonts.c
 *     cc debug/test_fonts.c -lm
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long live_blocks, fail_after = -1;
static void *test_malloc(size_t size)
{
    void *p;
    if (fail_after == 0) return 0; /* and all later ones */
    if (fail_after > 0) --fail_after;
    p = malloc(size ? size : 1);
    if (p) ++live_blocks;
    return p;
}
static void *test_calloc(size_t count, size_t size)
{
    void *p = test_malloc(count * size);
    if (p) memset(p, 0, count * size);
    return p;
}
static void test_free(void *p)
{
    if (p) --live_blocks;
    free(p);
}
#define malloc test_malloc
#define calloc test_calloc
#define free test_free

#define NK_ASSERT(e) ((void)0) /* they would end the test when memory runs out */
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SOFTWARE_IMPLEMENTATION
#include "../neuklear.h"
#include "../src/system/portable/neuklear_software.h"

static int checks, failures;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("%s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#define MONO "resource/CC0_fonts/Found/bedstead.ttf"
enum { WIDTH = 300, HEIGHT = 60 };
static const nk_rune letters[] = {0x20, 0x7E, 0};
static const nk_rune arrows[] = {0x2190, 0x2193, 0};
static const char arrow[] = "\xE2\x86\x90"; /* U+2190 */

static nk_uint pixels[WIDTH * HEIGHT];
static struct nk_software_context *gui;
static char mono[512 * 1024];
static nk_size mono_size;

static struct nk_software_pl format(void)
{
    struct nk_software_pl p = {4, 16, 8, 0, 24, 0, 0, 0, 0};
    return p;
}

/* Draws a text in white on black and tells the rows and the number of pixels it
 * has. */
static int draw(const struct nk_user_font *font, const char *text, int *top, int *bottom)
{
    const struct nk_color black = {0, 0, 0, 255}, white = {255, 255, 255, 255};
    int i, n = 0;
    nk_style_hide_cursor(&gui->ctx);
    if (nk_begin(&gui->ctx, "Text", nk_rect(0, 0, WIDTH, HEIGHT), NK_WINDOW_NO_SCROLLBAR)) {
        struct nk_command_buffer *b = nk_window_get_canvas(&gui->ctx);
        nk_fill_rect(b, nk_rect(0, 0, WIDTH, HEIGHT), 0, black);
        nk_draw_text(b, nk_rect(4, 4, WIDTH - 8, HEIGHT - 8), text, (int)strlen(text), font, black, white);
    }
    nk_end(&gui->ctx);
    nk_software_render(gui, black, 1);
    *top = HEIGHT; *bottom = 0;
    for (i = 0; i < WIDTH * HEIGHT; ++i) {
        if ((pixels[i] & 255) < 100) continue; /* the window is dark */
        ++n;
        if (i / WIDTH < *top) *top = i / WIDTH;
        if (i / WIDTH > *bottom) *bottom = i / WIDTH;
    }
    return n;
}

static float width(const struct nk_user_font *font, const char *text)
{
    return font->width(font->userdata, font->height, text, (int)strlen(text));
}

/* The interface, large symbols, code; symbols both in the text and in the code. */
static void fill_list(struct nk_software_font *list)
{
    memset(list, 0, 5 * sizeof(*list));
    list[0].height = 17;
    list[1].height = 16; list[1].ttf = mono; list[1].size = mono_size;
    list[1].range = arrows; list[1].joins = nk_true;
    list[2].height = 30; list[2].ttf = mono; list[2].size = mono_size;
    list[2].range = arrows;
    list[3].height = 14; list[3].ttf = mono; list[3].size = mono_size;
    list[3].range = letters;
    list[4].height = 14; list[4].range = arrows; list[4].joins = nk_true;
    list[4].ttf = mono; list[4].size = mono_size; list[4].down = 5;
}

static void test_several(void)
{
    struct nk_software_font list[5];
    const struct nk_user_font *text, *large, *code;
    int top, bottom, top_plain, bottom_plain, n;
    fill_list(list);
    CHECK(nk_software_set_fonts(gui, list, 5));
    text = nk_software_get_font(gui, 0);
    large = nk_software_get_font(gui, 2);
    code = nk_software_get_font(gui, 3);
    CHECK(text && large && code && text != large && large != code);
    if (!text || !large || !code) return;
    CHECK(gui->ctx.style.font == text);
    CHECK(nk_software_get_font(gui, 1) == text && nk_software_get_font(gui, 4) == code);
    CHECK(!nk_software_get_font(gui, 5) && !nk_software_get_font(gui, -1));
    CHECK(!nk_software_get_font(0, 0));
    CHECK(text->height == 17 && large->height == 30 && code->height == 14);

    /* the letters of code are equally wide, those of the text are not */
    CHECK(width(code, "iiii") == width(code, "WWWW"));
    CHECK(width(text, "iiii") < width(text, "WWWW"));

    /* the same symbol, in three sizes and inside of a text */
    n = draw(text, arrow, &top, &bottom);
    CHECK(n > 5);
    CHECK(draw(large, arrow, &top, &bottom) > n);
    CHECK(width(text, "a\xE2\x86\x90z") == width(text, "a") + width(text, arrow) + width(text, "z"));

    /* "down" moves the symbols and nothing else */
    CHECK(draw(code, arrow, &top, &bottom) > 5);
    list[4].down = 0;
    CHECK(nk_software_set_fonts(gui, list, 5));
    code = nk_software_get_font(gui, 3);
    CHECK(draw(code, arrow, &top_plain, &bottom_plain) > 5);
    CHECK(top == top_plain + 5 && bottom == bottom_plain + 5);
    CHECK(draw(code, "abc", &top_plain, &bottom_plain) > 20);
    list[4].down = 9;
    CHECK(nk_software_set_fonts(gui, list, 5));
    draw(nk_software_get_font(gui, 3), "abc", &top, &bottom);
    CHECK(top == top_plain && bottom == bottom_plain);

    /* a push in the middle of a window */
    if (nk_begin(&gui->ctx, "Text", nk_rect(0, 0, WIDTH, HEIGHT), 0)) {
        nk_layout_row_dynamic(&gui->ctx, 20, 1);
        CHECK(nk_style_push_font(&gui->ctx, nk_software_get_font(gui, 3)));
        nk_label(&gui->ctx, "code", NK_TEXT_LEFT);
        CHECK(nk_style_pop_font(&gui->ctx));
        CHECK(gui->ctx.style.font == nk_software_get_font(gui, 0));
    }
    nk_end(&gui->ctx);
    nk_clear(&gui->ctx);
}

/* Nothing of the program is needed after the call. */
static void test_copies(void)
{
    struct nk_software_font *list = (struct nk_software_font*)malloc(5 * sizeof(*list));
    nk_rune *range = (nk_rune*)malloc(sizeof(arrows));
    char *ttf = (char*)malloc(mono_size);
    int top, bottom, i;
    memcpy(range, arrows, sizeof(arrows));
    memcpy(ttf, mono, mono_size);
    fill_list(list);
    for (i = 1; i < 5; ++i) list[i].ttf = ttf;
    list[1].range = list[2].range = range;
    CHECK(nk_software_set_fonts(gui, list, 5));
    memset(ttf, 0xCC, mono_size); memset(range, 0xCC, sizeof(arrows));
    free(ttf); free(range); free(list);
    CHECK(draw(nk_software_get_font(gui, 2), arrow, &top, &bottom) > 20);
    CHECK(draw(nk_software_get_font(gui, 0), arrow, &top, &bottom) > 5);
}

/* Much more than fits into 512 x 512. */
static void test_large(void)
{
    struct nk_software_font list[6];
    int i, top, bottom;
    memset(list, 0, sizeof(list));
    for (i = 0; i < 6; ++i) list[i].height = (float)(12 + i * 6);
    CHECK(nk_software_set_fonts(gui, list, 6));
    CHECK((long)gui->atlas.width * gui->atlas.height > 512L * 512L);
    for (i = 0; i < 6; ++i)
        CHECK(draw(nk_software_get_font(gui, i), "Text", &top, &bottom) > 20 && bottom - top > 5 + i * 3);
}

static void test_refused(void)
{
    static const nk_rune odd[] = {0x30, 0x20, 0}, beyond[] = {0x20, 0x110000, 0};
    static const nk_rune open_end[] = {0x20, 0}, empty[] = {0};
    static const char text[64] = "this is only text";
    struct nk_software_font list[5];
    const struct nk_user_font *before = gui->ctx.style.font;
    long n;
    int ok = 0;
#define REFUSED(change) fill_list(list); change; CHECK(!nk_software_set_fonts(gui, list, 5)); \
    CHECK(gui->ctx.style.font == before)
    CHECK(!nk_software_set_fonts(gui, 0, 1));
    CHECK(!nk_software_set_fonts(0, list, 1));
    REFUSED(list[0].joins = nk_true);
    REFUSED(list[2].height = 0);
    REFUSED(list[2].height = -5);
    REFUSED(list[2].height = 5000);
    REFUSED(list[3].ttf = text; list[3].size = sizeof(text));
    REFUSED(list[4].size = 5);
    REFUSED(list[1].range = odd);
    REFUSED(list[1].range = beyond);
    REFUSED(list[1].range = open_end);
    REFUSED(list[1].range = empty);
    fill_list(list);
    CHECK(!nk_software_set_fonts(gui, list, 0));
    CHECK(!nk_software_set_fonts(gui, list, -1));
    for (n = 0; n < 5000 && !ok; ++n) { /* memory runs out a little later each time */
        const long blocks = live_blocks;
        fail_after = n;
        ok = nk_software_set_fonts(gui, list, 5);
        fail_after = -1;
        CHECK(ok || live_blocks == blocks);
        CHECK(ok || gui->ctx.style.font == before);
    }
    CHECK(ok && n > 10);
}

int main(void)
{
    FILE *file = fopen(MONO, "rb");
    if (file) {
        mono_size = fread(mono, 1, sizeof(mono), file);
        fclose(file);
    }
    CHECK(mono_size > 1000 && mono_size < sizeof(mono));
    gui = nk_software_init(pixels, 0, WIDTH, HEIGHT, WIDTH * 4, format());
    CHECK(gui != 0);
    if (gui && !failures) {
        test_several();
        test_copies();
        test_large();
        test_refused();
    }
    nk_software_shutdown(gui);
    CHECK(live_blocks == 0);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
