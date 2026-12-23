/*
 * Checks the frame rate limit of neuklear_xcb.h. Needs an X server.
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where that is not recognised, the MIT-0 licence applies instead.
 */
#include <assert.h>
#include <stdio.h>
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../../../../neuklear.h"
#define NK_XCB_CAIRO_IMPLEMENTATION
#include "../../../../src/system/linux/neuklear_xcb.h"
static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}
int main(void)
{
    struct nk_xcb_context *x = nk_xcb_init("rate", 0, 0, 100, 100);
    struct timespec rest = {0, 500000000};
    double start, first, many, after, shortest = 1, last;
    int i;
    if (!x) return 1;
    start = now(); nk_xcb_render(x); first = now() - start;
    start = last = now();
    for (i = 0; i < 30; ++i) {
        double t;
        nk_xcb_render(x);
        t = now();
        if (i && t - last < shortest) shortest = t - last;
        last = t;
    }
    many = now() - start;
    nanosleep(&rest, 0);
    start = now(); nk_xcb_render(x); after = now() - start;
    nk_xcb_free(x);
    printf("first %.4f s, 30 frames %.3f s, shortest %.4f s, after a rest %.4f s\n",
        first, many, shortest, after);
    return !(first < 0.01 && many > 0.96 && many < 1.3 && shortest > 0.03 &&
        after < 0.01);
}
