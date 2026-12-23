/*
 * Tests of the default font: Latin always, Cyrillic when it is asked for.
 * Build it twice, without and with NK_INCLUDE_CYRILLIC.
 *
 *     cl /Zi /fsanitize=address debug\test_font.c
 *     cl /Zi /fsanitize=address /DNK_INCLUDE_CYRILLIC debug\test_font.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

/* Upper case, lower case, signs: all that Ukrainian text needs. */
static const nk_rune ukrainian[] = {
    0x410, 0x411, 0x412, 0x413, 0x490, 0x414, 0x415, 0x404, 0x416, 0x417, 0x418,
    0x406, 0x407, 0x419, 0x41A, 0x41B, 0x41C, 0x41D, 0x41E, 0x41F, 0x420, 0x421,
    0x422, 0x423, 0x424, 0x425, 0x426, 0x427, 0x428, 0x429, 0x42C, 0x42E, 0x42F,
    0x430, 0x431, 0x432, 0x433, 0x491, 0x434, 0x435, 0x454, 0x436, 0x437, 0x438,
    0x456, 0x457, 0x439, 0x43A, 0x43B, 0x43C, 0x43D, 0x43E, 0x43F, 0x440, 0x441,
    0x442, 0x443, 0x444, 0x445, 0x446, 0x447, 0x448, 0x449, 0x44C, 0x44E, 0x44F,
    0x2BC, 0x2014, 0x201C, 0x201E, 0x2019, 0x20B4, 0x2116
};

/* A glyph of its own that covers at least one pixel of the atlas. */
static nk_bool
drawn(const struct nk_font *font, nk_rune c)
{
    const struct nk_font_glyph *g = nk_font_find_glyph(font, c);
    return g != font->fallback && g->codepoint == c && g->w > 0 && g->h > 0;
}

static void
test(const nk_rune *range, nk_bool cyrillic)
{
    struct nk_font_atlas atlas;
    struct nk_font_config config = nk_font_config(13);
    struct nk_font *font;
    int width = 0, height = 0, i;
    nk_rune c;
    if (range) config.range = range;

    nk_font_atlas_init_default(&atlas);
    nk_font_atlas_begin(&atlas);
    font = nk_font_atlas_add_default(&atlas, 13, &config);
    CHECK(font != 0);
    CHECK(nk_font_atlas_bake(&atlas, &width, &height, NK_FONT_ATLAS_ALPHA8) != 0);
    CHECK((long)width * height <= 512L * 512L); /* room in neuklear_software.h */
    nk_font_atlas_end(&atlas, nk_handle_ptr(0), 0);
    printf("  atlas %d x %d\n", width, height);

    for (c = 0x21; c < 0x7F; ++c)
        CHECK(c == '?' || drawn(font, c)); /* '?' is the fallback itself */
    for (i = 0; i < (int)NK_LEN(ukrainian); ++i)
        CHECK(drawn(font, ukrainian[i]) == cyrillic);
    nk_font_atlas_clear(&atlas);
}

int main(void)
{
#ifdef NK_INCLUDE_CYRILLIC
    test(0, nk_true);
#else
    test(0, nk_false);
#endif
    test(nk_font_cyrillic_glyph_ranges(), nk_true);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
