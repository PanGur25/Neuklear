/*
 * Tests of neuklear.h: small functions that only compute a value.
 *
 *     cl debug\test_values.c
 *     cc debug/test_values.c -lm
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_IMPLEMENTATION
#include "../neuklear.h"
#include "../src/system/macos/cocoa/neuklear_system_cocoa_border.h" /* needs no Mac */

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

/* A number in a property: 0.75 was shown, and stored after a click, as 0.74. */
static void test_property_text(void)
{
    static const struct { double value; const char *text; } exact[] = {
        {0, "0"}, {0.001, "0"}, {-0.001, "0"}, {5, "5"}, {-5, "-5"}, {100, "100"},
        {0.5, "0.5"}, {0.75, "0.75"}, {-0.75, "-0.75"}, {1.2, "1.2"}, {0.999, "1"},
        {-9.996, "-10"}, {1000000, "1000000"}
    };
    char text[NK_MAX_NUMBER_BUFFER];
    int i, wrong = 0;
    for (i = 0; i < (int)(sizeof(exact) / sizeof(exact[0])); ++i) {
        CHECK(nk_property_text(text, exact[i].value) == (int)strlen(exact[i].text));
        CHECK(!strcmp(text, exact[i].text));
    }
    for (i = -10000; i <= 10000; ++i) {
        nk_property_text(text, (double)((float)i / 100.0f));
        wrong += fabs(atof(text) - i / 100.0) > 0.0001;
    }
    CHECK(wrong == 0);

    /* more than an int holds: this went on forever */
    for (i = 0; i <= 300; ++i) {
        const double value = 1.5 * pow(10, i);
        nk_property_text(text, value);
        CHECK(fabs(atof(text) / value - 1) < 0.0001);
        nk_property_text(text, -value);
        CHECK(fabs(atof(text) / -value - 1) < 0.0001);
        CHECK(strlen(text) < sizeof(text));
    }
    nk_property_text(text, HUGE_VAL);
    CHECK(!strcmp(text, "inf"));
}

/* The border of a window on macOS, that is moved with the mouse. */
static void test_border(void)
{
    const struct nk_vec2 least = nk_vec2(100, 60);
    struct nkp_border b;
    struct nk_rect r;
    int edges;
    CHECK(nkp_edges_at(nk_vec2(200, 150), 400, 300) == 0);
    CHECK(nkp_edges_at(nk_vec2(3, 150), 400, 300) == 0); /* belongs to the program */
    CHECK(nkp_edges_at(nk_vec2(1, 150), 400, 300) == NKP_EDGE_LEFT);
    CHECK(nkp_edges_at(nk_vec2(399, 150), 400, 300) == NKP_EDGE_RIGHT);
    CHECK(nkp_edges_at(nk_vec2(402, 150), 400, 300) == NKP_EDGE_RIGHT); /* outside */
    CHECK(nkp_edges_at(nk_vec2(200, -2), 400, 300) == NKP_EDGE_BOTTOM);
    CHECK(nkp_edges_at(nk_vec2(200, 299), 400, 300) == NKP_EDGE_TOP);
    CHECK(nkp_edges_at(nk_vec2(392, 1), 400, 300) == (NKP_EDGE_RIGHT | NKP_EDGE_BOTTOM));
    CHECK(nkp_edges_at(nk_vec2(1, 292), 400, 300) == (NKP_EDGE_LEFT | NKP_EDGE_TOP));
    CHECK(nkp_edges_at(nk_vec2(392, 8), 400, 300) == 0); /* only near the corner */

    b.frame = nk_rect(50, 70, 400, 300);
    b.mouse = nk_vec2(10, 10);
    for (edges = 1; edges < 16; ++edges) {
        const nk_bool left = (edges & NKP_EDGE_LEFT) != 0, low = (edges & NKP_EDGE_BOTTOM) != 0;
        if ((edges & 3) == 3 || (edges & 12) == 12) continue;
        b.edges = edges;
        r = nkp_border_frame(&b, nk_vec2(30, 5), least); /* 20 to the right, 5 down */
        CHECK(r.w == 400 + (left ? -20 : edges & NKP_EDGE_RIGHT ? 20 : 0));
        CHECK(r.h == 300 + (low ? 5 : edges & NKP_EDGE_TOP ? -5 : 0));
        CHECK(left ? r.x + r.w == 450 : r.x == 50);
        CHECK(low ? r.y + r.h == 370 : r.y == 70);
        /* far too small: it stops, and the other side stays where it is */
        r = nkp_border_frame(&b, nk_vec2(left ? 9000.0f : -9000.0f, low ? 9000.0f : -9000.0f), least);
        CHECK(r.w == ((edges & 3) ? 100 : 400) && r.h == ((edges & 12) ? 60 : 300));
        CHECK(left ? r.x + r.w == 450 : r.x == 50);
        CHECK(low ? r.y + r.h == 370 : r.y == 70);
    }
}

int main(void)
{
    test_fuzzy_match();
    test_byte_range();
    test_property_text();
    test_border();
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
