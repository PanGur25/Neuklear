/* Windows that belong to the main one: settings beside it, and the choice of a file
 * and a question that have to be answered first. */
#define NK_INCLUDE_CYRILLIC /* names of files are often not English */
#include "setup.h"

#define NK_FILE_BROWSER_IMPLEMENTATION
#include "../../modules/file_browser/nk_file_browser.h"

static const struct nk_color background = {48, 48, 48, 255};

/* Begins a frame of a window and one interface window as large as it. Returns 0
 * when the user closes it. End both with end_window(). */
static int
begin_window(struct nk_system *window, const char *name, nk_flags flags)
{
    int width, height;
    const int open = nk_system_begin_frame(window);
    nk_system_get_size(window, &width, &height);
    nk_begin(nk_system_context(window), name, nk_rect(0, 0, (float)width, (float)height),
        NK_WINDOW_BACKGROUND | flags);
    return open;
}

static void
end_window(struct nk_system *window)
{
    nk_end(nk_system_context(window));
    nk_system_end_frame(window, background);
}

static struct nk_system*
open_owned(struct nk_system *owner, const char *title, int width, int height, nk_bool blocks)
{
    struct nk_system *window = nk_system_open_owned(owner, title, width, height, blocks);
    if (!window) die("failed to open a window");
    return window;
}

/* Each of these shows one frame of its window and closes it when it is done. */

static struct nk_system*
show_settings(struct nk_system *window, int *size)
{
    struct nk_context *ctx = nk_system_context(window);
    int open = begin_window(window, "Settings", 0);
    nk_layout_row_dynamic(ctx, 30, 1);
    nk_property_int(ctx, "Size", 10, size, 200, 5, 1);
    nk_label(ctx, "The main window can be used meanwhile.", NK_TEXT_LEFT);
    if (nk_cancel(ctx)) open = 0;
    end_window(window);
    if (open) return window;
    nk_system_close(window);
    return NULL;
}

static struct nk_system*
show_files(struct nk_system *window, struct nk_file_browser *files, char *chosen, size_t size)
{
    enum nk_file_browser_answer answer;
    const int open = begin_window(window, "Files", NK_WINDOW_NO_SCROLLBAR);
    answer = nk_file_browser_show(nk_system_context(window), files);
    end_window(window);
    if (answer == NK_FILE_BROWSER_CHOSEN) snprintf(chosen, size, "%s", nk_file_browser_path(files));
    if (open && answer == NK_FILE_BROWSER_BUSY) return window;
    nk_system_close(window);
    return NULL;
}

static struct nk_system*
show_question(struct nk_system *window, int *quit)
{
    struct nk_context *ctx = nk_system_context(window);
    int open = begin_window(window, "Question", 0);
    nk_layout_row_dynamic(ctx, 30, 1);
    nk_label(ctx, "Leave the program?", NK_TEXT_CENTERED);
    nk_layout_row_dynamic(ctx, 30, 2);
    if (nk_button_label(ctx, "Leave")) *quit = 1;
    if (nk_button_label(ctx, "Stay") || nk_cancel(ctx)) open = 0;
    end_window(window);
    if (open && !*quit) return window;
    nk_system_close(window);
    return NULL;
}

int main(void)
{
    struct nk_system *window = window_open("Several windows");
    struct nk_context *ctx = nk_system_context(window);
    struct nk_system *settings = NULL, *choice = NULL, *question = NULL;
    struct nk_file_browser *files = NULL;
    char *font = nk_system_beside("fonts/DzvinSans-Regular.ttf");
    char chosen[1024] = "no file yet";
    int size = 100, quit = 0;
    if (!nk_system_set_font(window, font, 15))
        fprintf(stderr, "no font at %s, the built-in one is used\n", font);
    nk_system_free(font);

    while (!quit) {
        const int open = begin_window(window, "Main", 0);
        nk_layout_row_dynamic(ctx, 30, 3);
        if (nk_button_label(ctx, "Settings") && !settings)
            settings = open_owned(window, "Settings", 360, 140, nk_false);
        if (nk_button_label(ctx, "Open a file...") && !choice) {
            files = nk_file_browser_create(NK_FILE_BROWSER_OPEN, NULL, NULL);
            if (!files) die("out of memory");
            choice = open_owned(window, "Choose a file", 800, 500, nk_true);
            /* up to the edge; only this window changes */
            nk_system_context(choice)->style.window.padding = nk_vec2(0, 0);
        }
        if ((nk_button_label(ctx, "Quit") || !open) && !question)
            question = open_owned(window, "Question", 300, 110, nk_true);
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_label(ctx, chosen, NK_TEXT_LEFT);
        nk_layout_row_static(ctx, (float)size, size, 1);
        nk_button_color(ctx, nk_rgb(90, 140, 200));
        end_window(window);

        /* all windows go on in the same loop, only the first one waits */
        if (settings) settings = show_settings(settings, &size);
        if (question) question = show_question(question, &quit);
        if (choice && !(choice = show_files(choice, files, chosen, sizeof(chosen))))
            nk_file_browser_free(files);
    }
    /* first those that belong to it */
    if (choice) {
        nk_system_close(choice);
        nk_file_browser_free(files);
    }
    nk_system_close(settings);
    nk_system_close(window);
    return EXIT_SUCCESS;
}
