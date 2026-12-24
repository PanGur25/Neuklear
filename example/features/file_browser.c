/* A window with modules/file_browser. Prints the chosen file.
 *
 *     file_browser [--save] [folder] */
#define NK_INCLUDE_CYRILLIC /* names of files are often not English */
#include "setup.h"

#define NK_FILE_BROWSER_IMPLEMENTATION
#include "../../modules/file_browser/nk_file_browser.h"

/* Beside sounds, pictures and the others that the browser knows. */
static const struct nk_file_kind kinds[] = {
    {"style", "Styles", "nks", NK_FILE_SYMBOL_TEXT, {120, 200, 190, 255}, NULL}
};

int main(int argc, char *argv[])
{
    const int save = argc > 1 && !strcmp(argv[1], "--save");
    const char *folder = argc > 1 + save ? argv[1 + save] : NULL;
    struct nk_system *window = window_open(save ? "Save a file" : "Choose a file");
    struct nk_context *ctx = nk_system_context(window);
    char *font = nk_system_beside("fonts/DzvinSans-Regular.ttf");
    char *places = nk_system_beside("file_browser.txt");
    enum nk_file_browser_answer answer = NK_FILE_BROWSER_BUSY;
    struct nk_file_browser *files = nk_file_browser_create(
        save ? NK_FILE_BROWSER_SAVE : NK_FILE_BROWSER_OPEN, folder, places);
    if (!files) die("out of memory");
    nk_file_browser_set_kinds(files, kinds, (int)LEN(kinds));
    if (save) nk_file_browser_set_name(files, "untitled.txt");
    if (!nk_system_set_font(window, font, 15))
        fprintf(stderr, "no font at %s, the built-in one is used\n", font);
    nk_system_free(font);
    nk_system_free(places);
    ctx->style.window.padding = nk_vec2(0, 0); /* up to the edge of the window */

    while (answer == NK_FILE_BROWSER_BUSY && nk_system_begin_frame(window)) {
        int width, height;
        nk_system_get_size(window, &width, &height);
        if (nk_begin(ctx, "Files", nk_rect(0, 0, (float)width, (float)height),
            NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND))
            answer = nk_file_browser_show(ctx, files);
        nk_end(ctx);
        nk_system_end_frame(window, nk_rgb(48, 48, 48));
    }
    if (answer == NK_FILE_BROWSER_CHOSEN) printf("%s\n", nk_file_browser_path(files));
    nk_file_browser_free(files);
    nk_system_close(window);
    return EXIT_SUCCESS;
}
