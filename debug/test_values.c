/*
 * Tests of neuklear.h: small functions that only compute a value.
 *
 *     cl debug\test_values.c
 *     cc debug/test_values.c -lm
 */
#include <stdio.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

/* N-37: fuzzy matching ignores the case. */
static void test_fuzzy_match(void)
{
    int c, lower = 0, upper = 0;
    for (c = 'A'; c <= 'Z'; ++c) {
        CHECK(nk_to_lower(c) == c + 32);
        CHECK(nk_to_upper(nk_to_lower(c)) == c);
    }
    CHECK(nk_to_lower('a') == 'a' && nk_to_lower('[') == '[' && nk_to_lower('@') == '@');
    CHECK(nk_strmatch_fuzzy_string("OpenFile", "openfile", &lower));
    CHECK(nk_strmatch_fuzzy_string("OpenFile", "OPENFILE", &upper));
    CHECK(lower == upper);
    CHECK(nk_strmatch_fuzzy_string("open_file", "OF", 0));
    CHECK(!nk_strmatch_fuzzy_string("OpenFile", "openfiles", 0));
}

/* N-40: values above the range stay at the largest one. */
static void test_byte_range(void)
{
    const float in[] = {-5.0f, 0.0f, 128.0f, 255.0f, 256.0f, 1000.0f};
    const nk_byte expected[] = {0, 0, 128, 255, 255, 255};
    nk_byte out[6];
    int i;
    nk_draw_vertex_element(out, in, 6, NK_FORMAT_UCHAR);
    for (i = 0; i < 6; ++i) CHECK(out[i] == expected[i]);
}

int main(void)
{
    test_fuzzy_match();
    test_byte_range();
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
