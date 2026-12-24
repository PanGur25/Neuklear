/*
 * Tests of the modules zoom_slider, color_row, curve_editor, sequencer, vector_editor
 * and node_editor without a window: a mouse and a keyboard that are only numbers.
 *
 *     cl debug\test_editors.c
 *     cc debug/test_editors.c -lm
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

#define NK_SEQUENCER_IMPLEMENTATION
#include "../modules/sequencer/nk_sequencer.h"
#define NK_VECTOR_EDITOR_IMPLEMENTATION
#include "../modules/vector_editor/nk_vector_editor.h"
#define NK_NODE_EDITOR_IMPLEMENTATION
#include "../modules/node_editor/nk_node_editor.h"
#define NK_NODE_EDITOR_SETTINGS_IMPLEMENTATION
#include "../modules/node_editor/nk_node_editor_settings.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)
#define NEAR(a, b) (fabs((double)(a) - (double)(b)) < 0.01)

#include "editors/stage.h"
#include "editors/parts.h"
#include "editors/sequencer.h"
#include "editors/vector.h"
#include "editors/nodes.h"

int main(void)
{
    font.height = 13;
    font.width = width;
    nk_init_default(&ctx, &font);
    test_slider();
    test_color();
    test_curve_values();
    test_curves();
    test_items();
    test_sequencer();
    test_path();
    test_vector();
    test_vector_tools();
    test_node_editor();
    test_space();
    test_narrow();
    nk_free(&ctx);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
