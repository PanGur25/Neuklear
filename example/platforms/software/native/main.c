/* All windows of example/common and three of the modules, the first ones as docked
 * panels, in one program that needs no additional library: the window comes from
 * src/system/neuklear_system.h, the same code runs on Windows, Linux and macOS. */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_CYRILLIC /* Ukrainian and other Cyrillic letters */
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#include "../../../../neuklear.h"
#include "../../../../src/system/neuklear_system.h"

#include "../../../common/overview.c"
#include "../../../common/calculator.c"
#include "../../../common/canvas.c"
#include "../../../common/node_editor.c"
#include "../../../common/text_editor.c"
#include "../../../common/docking.c"

#define NK_STYLE_EDITOR_IMPLEMENTATION
#include "../../../../modules/style_editor/nk_style_editor.h"
#define NK_STYLE_FILES_IMPLEMENTATION
#include "../../../../modules/style_editor/nk_style_files.h"

/* These lie beside the program; the build puts the resources there. */
#define FONT_FOLDER "fonts/"
#define LAYOUT_FILE "dock_layout.txt"
static const struct nk_style_files style_files = {"styles", "style.txt", "renaissance"};

enum { OVERVIEW, CALCULATOR, CANVAS, NODE_EDITOR, WINDOW_COUNT };

/* Turns the ordinary windows on and off and brings back the default layout. */
static void
window_list(struct nk_context *ctx, struct nk_dock *dock, nk_bool *shown)
{
    static const char *names[WINDOW_COUNT] = {"Overview", "Calculator",
        "Canvas", "Node editor"};
    int i;
    nk_layout_row_dynamic(ctx, ctx->style.font->height + 11, 1);
    for (i = 0; i < WINDOW_COUNT; ++i)
        nk_checkbox_label(ctx, names[i], &shown[i]);
    if (nk_button_label(ctx, "Reset layout")) nk_dock_reset(dock);
}

/* ------------------------------------------------- files beside the program */

static char*
read_text(const char *name, nk_size *size)
{
    char *path = nk_system_beside(name);
    char *text = (char*)nk_system_read_file(path, size);
    nk_system_free(path);
    return text;
}

static int
write_text(const char *name, const char *text, nk_size size)
{
    char *path = nk_system_beside(name);
    const int ok = nk_system_write_file(path, text, size);
    nk_system_free(path);
    return ok;
}

/* ------------------------------------------------------------------ layout */

/* Without the file, or if it is damaged, the default layout is used. */
static void
load_layout(struct nk_dock *dock)
{
    nk_size size = 0;
    char *text = read_text(LAYOUT_FILE, &size);
    nk_dock_load(dock, text, size);
    nk_system_free(text);
}

static void
save_layout(const struct nk_dock *dock)
{
    const nk_size size = nk_dock_save(dock, 0, 0);
    char *text = (char*)malloc(size + 1);
    if (!text) return;
    nk_dock_save(dock, text, size + 1);
    write_text(LAYOUT_FILE, text, size);
    free(text);
}

/* -------------------------------------------------------------------- main */

static nk_bool
load_font(struct nk_system *p, const struct nk_text_editor *editor)
{
    char name[256];
    char *path;
    int ok;
    sprintf(name, "%s%s", FONT_FOLDER, text_editor_fonts[editor->wanted_font].file);
    path = nk_system_beside(name);
    ok = path && nk_system_set_font(p, path, (float)editor->wanted_height);
    nk_system_free(path);
    return ok != 0;
}

int main(void)
{
    static nk_bool shown[WINDOW_COUNT];
    static struct nk_style_editor styles; /* too large for the stack */
    struct nk_system *p = nk_system_open("Neuklear", 1200, 800);
    struct nk_context *ctx;
    struct nk_dock dock;
    struct nk_text_editor editor;
    if (!p) return EXIT_FAILURE;
    ctx = nk_system_context(p);
    nk_dock_init_default(&dock);
    docking_setup(&dock);
    load_layout(&dock);
    nk_system_use_dock(p, &dock); /* floating panels get windows of their own */
    nk_style_files_start(ctx, &styles, &style_files);
    text_demo_init(&editor);

    while (nk_system_begin_frame(p)) {
        int width, height;
        nk_bool font_changed = nk_false;
        enum nk_style_editor_request request = NK_STYLE_EDITOR_NOTHING;
        nk_system_get_size(p, &width, &height);

        nk_dock_begin(ctx, &dock, "Main", nk_rect(0, 0, (float)width, (float)height));
        docking_panels(ctx, &dock);
        if (nk_dock_panel_begin(ctx, &dock, "Text editor", NK_WINDOW_NO_SCROLLBAR))
            font_changed = nk_text_editor_show(ctx, &editor);
        nk_dock_panel_end(ctx, &dock);
        if (nk_dock_panel_begin(ctx, &dock, "Windows", 0))
            window_list(ctx, &dock, shown);
        nk_dock_panel_end(ctx, &dock);
        if (nk_dock_panel_begin(ctx, &dock, "Style", 0))
            request = nk_style_editor_show(ctx, &styles);
        nk_dock_panel_end(ctx, &dock);
        nk_dock_end(ctx, &dock);
        if (nk_dock_has_changed(&dock)) save_layout(&dock);

        if (shown[OVERVIEW]) overview(ctx);
        if (shown[CALCULATOR]) calculator(ctx);
        if (shown[CANVAS]) canvas(ctx);
        if (shown[NODE_EDITOR]) node_editor(ctx);
        nk_system_end_frame(p, nk_rgb(30, 30, 30));
        nk_style_files_update(ctx, &styles, &style_files, request);
        if (font_changed)
            nk_text_editor_font_done(&editor, load_font(p, &editor));
    }
    save_layout(&dock);
    nk_system_use_dock(p, 0);
    nk_dock_free(&dock);
    nk_style_files_end(&styles);
    nk_system_close(p);
    return EXIT_SUCCESS;
}
