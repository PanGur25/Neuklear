/*
 * Tests for neuklear_software.h. Draws into memory and looks at the pixels.
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where that is not recognised, the MIT-0 licence applies instead.
 *
 * test_software                      all checks and a short random run
 * test_software fuzz <seed> <count>  only random commands
 * test_software demos <directory>    only the demos; saves snapshots there
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
  #pragma warning(push, 3)
#endif
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Counting allocator: finds leaks and can fail on request. */
static long live_blocks;
static long fail_after = -1; /* number of allocations that still succeed */

static int allowed(void)
{
    if (fail_after < 0) return 1;
    if (fail_after == 0) return 0;
    --fail_after;
    return 1;
}
static void *test_malloc(size_t n)
{
    void *p = allowed() ? malloc(n) : 0;
    if (p) ++live_blocks;
    return p;
}
static void *test_calloc(size_t n, size_t m)
{
    void *p = allowed() ? calloc(n, m) : 0;
    if (p) ++live_blocks;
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

static int quiet_asserts;
#define NK_ASSERT(e) do { if (!quiet_asserts) assert(e); } while (0)

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include "../neuklear.h"
#include "../example/common/calculator.c"
#include "../example/common/canvas.c"
#include "../example/common/overview.c"
#include "../example/common/style_configurator.c"
#include "../example/common/node_editor.c"
#ifdef _MSC_VER
  #pragma warning(pop)
#endif

/* twice on purpose: including it again has to be harmless */
#include "../src/system/portable/neuklear_software.h"
#define NK_SOFTWARE_IMPLEMENTATION
#include "../src/system/portable/neuklear_software.h"
#include "../src/system/portable/neuklear_software.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#include "software/stage.h"
#include "software/pixels.h"
#include "software/shapes.h"
#include "software/text.h"
#include "software/pictures.h"
#include "software/program.h"
#include "software/random.h"
#include "software/demos.h"

static void run(const char *name, void (*test)(void))
{
    const long before = live_blocks;
    const int failed = failures;
    printf("%s\n", name);
    test();
    CHECK(live_blocks == before);
    if (failures == failed) printf("  ok\n");
}

int main(int argc, char **argv)
{
    setvbuf(stdout, 0, _IONBF, 0);
    if (argc == 4 && !strcmp(argv[1], "fuzz")) {
        test_random(strtoul(argv[2], 0, 10), strtol(argv[3], 0, 10));
    } else if (argc == 3 && !strcmp(argv[1], "demos")) {
        test_demos(argv[2]);
    } else {
        run("formats", test_formats);
        run("blending", test_blending);
        run("rectangles and lines", test_rects_and_lines);
        run("fractions", test_fractions);
        run("ellipses", test_ellipses);
        run("gradient", test_gradient);
        run("sectors", test_sectors);
        run("polygons and curves", test_polygons_and_curves);
        run("fill matches outline", test_fill_matches_outline);
        run("clipping", test_clipping);
        run("text", test_text);
        run("turned text", test_turned_text);
        run("images", test_images);
        run("pictures", test_pictures);
        run("changed pictures", test_changed_pictures);
        run("sharp pictures", test_sharp_pictures);
        run("resize", test_resize);
        run("set font", test_set_font);
        run("node editor", test_node_editor);
        run("lifetime", test_lifetime);
        test_random(1, 5000);
    }
    CHECK(live_blocks == 0);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
