/* Several fonts in one window: the interface with symbols in its texts, large
 * symbols, and a font with letters of equal width for code. */
#define NK_INCLUDE_CYRILLIC
#include "setup.h"

enum {FONT_TEXT, FONT_SYMBOLS, FONT_LARGE, FONT_CODE, FONT_COUNT}; /* places in the list */

#define LEFT "\xE2\x86\x90"  /* U+2190 */
#define RIGHT "\xE2\x86\x92" /* U+2192 */

static void
load_fonts(struct nk_system *window)
{
    static const nk_rune arrows[] = {0x2190, 0x2193, 0};
    struct nk_system_font fonts[FONT_COUNT];
    char *text = nk_system_beside("fonts/DzvinSans-Regular.ttf");
    char *path = nk_system_beside("fonts/bedstead.ttf");
    /* A font can be a part of the program too, as an array or a resource. Here it
     * comes from a file, but is given as memory in the same way. */
    nk_size size;
    void *mono = nk_system_read_file(path, &size);
    if (!mono) die("failed to read %s", path);

    memset(fonts, 0, sizeof(fonts));
    fonts[FONT_TEXT].path = text;
    fonts[FONT_TEXT].height = 17;
    fonts[FONT_SYMBOLS].ttf = mono;
    fonts[FONT_SYMBOLS].size = size;
    fonts[FONT_SYMBOLS].height = 17;
    fonts[FONT_SYMBOLS].range = arrows;
    fonts[FONT_SYMBOLS].joins = nk_true; /* into the texts of the interface */
    fonts[FONT_LARGE] = fonts[FONT_SYMBOLS];
    fonts[FONT_LARGE].height = 40;
    fonts[FONT_LARGE].joins = nk_false;
    fonts[FONT_CODE].ttf = mono;
    fonts[FONT_CODE].size = size;
    fonts[FONT_CODE].height = 20;
    if (!nk_system_set_fonts(window, fonts, FONT_COUNT)) die("failed to load the fonts");
    nk_system_free(mono); /* it was copied */
    nk_system_free(path);
    nk_system_free(text);
}

int main(void)
{
    static char code[256] = "for (i = 0; i < 10; ++i)\n    sum += i;";
    struct nk_system *window = window_open("Fonts");
    struct nk_context *ctx = nk_system_context(window);
    int page = 1;
    load_fonts(window);

    while (nk_system_begin_frame(window)) {
        if (nk_begin(ctx, "Fonts", nk_rect(50, 50, 500, 400), NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
            nk_layout_row_dynamic(ctx, 30, 3);
            if (nk_button_label(ctx, LEFT " Back") && page > 1) --page;
            nk_labelf(ctx, NK_TEXT_CENTERED, "Page %d", page);
            if (nk_button_label(ctx, "Next " RIGHT)) ++page;

            nk_layout_row_dynamic(ctx, 50, 2);
            if (nk_style_push_font(ctx, nk_system_get_font(window, FONT_LARGE))) {
                if (nk_button_label(ctx, LEFT) && page > 1) --page;
                if (nk_button_label(ctx, RIGHT)) ++page;
                nk_style_pop_font(ctx);
            }
            nk_layout_row_dynamic(ctx, 200, 1);
            if (nk_style_push_font(ctx, nk_system_get_font(window, FONT_CODE))) {
                nk_edit_string_zero_terminated(ctx, NK_EDIT_BOX, code, sizeof(code), nk_filter_default);
                nk_style_pop_font(ctx);
            }
        }
        nk_end(ctx);
        nk_system_end_frame(window, nk_rgb(48, 48, 48));
    }
    nk_system_close(window);
    return EXIT_SUCCESS;
}
