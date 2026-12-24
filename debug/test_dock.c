/*
 * Tests of docking: a simulated mouse drags, drops, pins and resizes panels.
 *
 *     cl /Zi /fsanitize=address debug\test_dock.c
 *     cc -g -fsanitize=address,undefined debug/test_dock.c -lm
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Counting allocator: finds leaks and can fail on request. */
static long live_blocks;
static long fail_after = -1; /* number of allocations that still succeed */
static void *test_malloc(size_t n)
{
    void *p;
    if (fail_after == 0) return 0;
    if (fail_after > 0) --fail_after;
    p = malloc(n);
    if (p) ++live_blocks;
    return p;
}
static void test_free(void *p)
{
    if (p) --live_blocks;
    free(p);
}
#define malloc test_malloc
#define free test_free

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#include "dock/stage.h"
#include "dock/floating.h"
#include "dock/groups.h"
#include "dock/input.h"
#include "dock/menu.h"
#include "dock/text.h"
#include "dock/random.h"

static void run(const char *name, void (*test)(void))
{
    const int before = failures;
    printf("%s\n", name);
    test();
    if (before == failures) printf("  ok\n");
}
int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
    run("layout", test_layout);
    run("undock", test_undock);
    run("floating", test_floating);
    run("windows", test_windows);
    run("guides", test_guides);
    run("splitter", test_splitter);
    run("tabs", test_tabs);
    run("auto-hide", test_hide);
    run("input", test_input);
    run("menu", test_menu);
    run("keyboard", test_keyboard);
    run("text", test_text);
    run("memory", test_memory);
    run("random", test_random);
    own_windows_wanted = nk_true;
    run("random windows", test_random);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
