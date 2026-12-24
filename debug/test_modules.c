/*
 * Tests of the folder "modules" without a window. The functions for files are
 * written here, on a small tree in memory: a program with a window layer of its own
 * connects the modules in the same way.
 *
 *     cl debug\test_modules.c
 *     cc debug/test_modules.c -lm
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"
#include "../src/system/neuklear_system.h" /* only the declarations */

#define NK_FILE_BROWSER_IMPLEMENTATION
#include "../modules/file_browser/nk_file_browser.h"
#define NK_NODE_EDITOR_IMPLEMENTATION
#include "../modules/node_editor/nk_node_editor.h"
#define NK_TEXT_EDITOR_IMPLEMENTATION
#include "../modules/text_editor/nk_text_editor.h"
#define NK_STYLE_EDITOR_IMPLEMENTATION
#include "../modules/style_editor/nk_style_editor.h"
#define NK_STYLE_FILES_IMPLEMENTATION
#include "../modules/style_editor/nk_style_files.h"
#include "../example/common/style_configurator.c"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#include "modules/stage.h"
#include "modules/files.h"
#include "modules/nodes.h"
#include "modules/text.h"
#include "modules/style.h"

int main(void)
{
    font.height = 13;
    font.width = width;
    nk_init_default(&ctx, &font);
    nk_system_make_folder("/");
    nk_system_make_folder("/app");
    nk_system_make_folder("/work");
    nk_system_make_folder("/work/inner");
    nk_system_write_file("/work/a.txt", "a", 1);
    nk_system_write_file("/work/b.txt", "b", 1);
    test_open();
    test_browser_focus();
    test_save();
    test_kinds();
    test_nodes();
    test_node_menu();
    test_node_view();
    test_text();
    test_styles();
    test_style_sheet();
    test_module_looks();
    test_configurator();
    while (thing_count) free(things[--thing_count].text);
    nk_free(&ctx);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
