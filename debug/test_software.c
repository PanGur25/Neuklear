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

/* ------------------------------------------------------------- test frame */

#define GUARD 0xA5
#define GUARD_SIZE 4096

struct frame {
    nk_byte *block, *pixels;
    size_t size;
    int w, h, bpp, pitch;
    struct nk_software_pl pl;
};
static const struct nk_color black = {0, 0, 0, 255};
static const struct nk_color white = {255, 255, 255, 255};

static struct nk_software_pl format(int bytes, int r, int g, int b, int a,
    int rl, int gl, int bl, int al)
{
    struct nk_software_pl p;
    p.bytesPerPixel = (unsigned char)bytes;
    p.rshift = (unsigned char)r; p.gshift = (unsigned char)g;
    p.bshift = (unsigned char)b; p.ashift = (unsigned char)a;
    p.rloss = (unsigned char)rl; p.gloss = (unsigned char)gl;
    p.bloss = (unsigned char)bl; p.aloss = (unsigned char)al;
    return p;
}
static struct nk_software_pl argb(void) { return format(4, 16, 8, 0, 24, 0, 0, 0, 0); }
static struct nk_software_pl rgb565(void) { return format(2, 11, 5, 0, 0, 3, 2, 3, 8); }
static struct nk_software_pl rgb332(void) { return format(1, 5, 2, 0, 0, 5, 5, 6, 8); }

static struct frame frame_new(int w, int h, int slack, struct nk_software_pl pl)
{
    struct frame f;
    f.w = w; f.h = h; f.pl = pl; f.bpp = pl.bytesPerPixel;
    f.pitch = w * f.bpp + slack;
    f.size = (size_t)f.pitch * (size_t)h + 2 * GUARD_SIZE;
    f.block = (nk_byte*)malloc(f.size);
    memset(f.block, GUARD, f.size);
    f.pixels = f.block + GUARD_SIZE;
    return f;
}
static int guards_ok(const struct frame *f)
{
    int x, y;
    for (x = 0; x < GUARD_SIZE; ++x)
        if (f->block[x] != GUARD || f->block[f->size - 1 - (size_t)x] != GUARD)
            return 0;
    for (y = 0; y < f->h; ++y)
        for (x = f->w * f->bpp; x < f->pitch; ++x)
            if (f->pixels[y * f->pitch + x] != GUARD) return 0;
    return 1;
}
static nk_uint at(const struct frame *f, int x, int y)
{
    return rfb_load(f->pixels + y * f->pitch + x * f->bpp, f->bpp);
}
static int lit(const struct frame *f, int x, int y)
{
    if (x < 0 || y < 0 || x >= f->w || y >= f->h) return 0;
    return (at(f, x, y) & 0xFFFFFF) != 0;
}
static int count_lit(const struct frame *f)
{
    int x, y, n = 0;
    for (y = 0; y < f->h; ++y)
        for (x = 0; x < f->w; ++x) n += lit(f, x, y);
    return n;
}
/* Area that was drawn in white on black: an edge pixel counts in part. */
static double ink(const struct frame *f)
{
    double sum = 0;
    int x, y;
    for (y = 0; y < f->h; ++y)
        for (x = 0; x < f->w; ++x) sum += (at(f, x, y) & 255) / 255.0;
    return sum;
}
static struct nk_software_context *open_frame(const struct frame *f)
{
    struct nk_software_context *r = nk_software_init(f->pixels, 0,
        (unsigned)f->w, (unsigned)f->h, (unsigned)f->pitch, f->pl);
    CHECK(r != 0);
    if (!r) exit(1);
    nk_style_hide_cursor(&r->ctx);
    r->ctx.style.window.fixed_background = nk_style_item_color(nk_rgba(0,0,0,0));
    r->ctx.style.window.padding = nk_vec2(0, 0);
    r->ctx.style.window.spacing = nk_vec2(0, 0);
    return r;
}
/* A window without decoration over the whole frame; clipping is left to the
 * renderer, Neuklear shall not drop commands on its own. */
static struct nk_command_buffer *paper(struct nk_software_context *r)
{
    struct nk_command_buffer *b;
    nk_begin(&r->ctx, "paper", nk_rect(0, 0, (float)r->target.width,
        (float)r->target.height), NK_WINDOW_NO_SCROLLBAR);
    b = nk_window_get_canvas(&r->ctx);
    b->use_clipping = NK_CLIPPING_OFF;
    return b;
}
static void show(struct nk_software_context *r, struct nk_color back)
{
    nk_end(&r->ctx);
    nk_software_render(r, back, 1);
}
static void close_frame(struct nk_software_context *r, struct frame *f)
{
    CHECK(guards_ok(f));
    nk_software_shutdown(r);
    free(f->block);
}
static int near_to(int a, int b, int d) { return abs(a - b) <= d; }
static int channel(nk_uint p, int shift) { return (int)((p >> shift) & 255); }

/* ----------------------------------------------------------------- checks */

static void test_formats(void)
{
    struct frame f = frame_new(20, 10, 6, rgb565());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b = paper(r);
    int x, y, same = 1;
    nk_fill_rect(b, nk_rect(0, 0, 5, 5), 0, nk_rgb(255, 0, 0));
    nk_fill_rect(b, nk_rect(5, 0, 5, 5), 0, white);
    show(r, black);
    CHECK(at(&f, 2, 2) == 0xF800);
    CHECK(at(&f, 7, 2) == 0xFFFF);
    CHECK(at(&f, 15, 7) == 0);
    /* blending white over white must not darken short channels */
    b = paper(r);
    nk_fill_rect(b, nk_rect(0, 0, 20, 10), 0, nk_rgba(255, 255, 255, 77));
    show(r, white);
    CHECK(at(&f, 3, 3) == 0xFFFF);
    close_frame(r, &f);

    f = frame_new(33, 17, 12, argb());
    r = open_frame(&f);
    paper(r);
    show(r, nk_rgba(30, 30, 30, 255));
    for (y = 0; y < f.h; ++y)
        for (x = 0; x < f.w; ++x) same = same && at(&f, x, y) == 0xFF1E1E1E;
    CHECK(same);
    close_frame(r, &f);

    f = frame_new(33, 17, 3, rgb332());
    r = open_frame(&f);
    b = paper(r);
    nk_fill_rect(b, nk_rect(0, 0, 9, 9), 0, nk_rgb(255, 0, 255));
    show(r, black);
    CHECK(at(&f, 8, 8) == 0xE3 && at(&f, 9, 9) == 0);
    close_frame(r, &f);

    CHECK(rfb_get(0xFFFF0000u, 0, 8) == 255); /* no such channel */
    CHECK(rfb_get(0xFFFFFF00u, 0, 0) == 0);   /* neighbours are masked */
}

/* Draws one half transparent white shape on black: each pixel of it has to
 * be blended exactly once, those at the edge with less than the color. */
static void draw_shape(struct nk_command_buffer *b, int kind, struct nk_color c)
{
    static const float star[] = {10,10, 80,70, 80,10, 10,70, 45,0};
    switch (kind) {
    case 0: nk_fill_rect(b, nk_rect(5, 5, 70, 50), 0, c); break;
    case 1: nk_fill_rect(b, nk_rect(5, 5, 70, 50), 15, c); break;
    case 2: nk_fill_rect(b, nk_rect(5, 5, 71, 51), 500, c); break;
    case 3: nk_stroke_rect(b, nk_rect(5, 5, 70, 50), 12, 1, c); break;
    case 4: nk_stroke_rect(b, nk_rect(5, 5, 70, 50), 12, 5, c); break;
    case 5: nk_stroke_rect(b, nk_rect(5, 5, 70, 50), 12, 20, c); break;
    case 6: nk_fill_circle(b, nk_rect(5, 5, 70, 50), c); break;
    case 7: nk_stroke_circle(b, nk_rect(5, 5, 70, 50), 4, c); break;
    case 8: nk_fill_arc(b, 45, 40, 30, 0.3f, 5.5f, c); break;
    case 9: nk_stroke_arc(b, 45, 40, 30, 0.3f, 5.5f, 1, c); break;
    case 10: nk_stroke_arc(b, 45, 40, 30, 0.3f, 5.5f, 6, c); break;
    case 11: nk_stroke_polygon(b, star, 5, 1, c); break;
    case 12: nk_stroke_polyline(b, star, 5, 7, c); break;
    case 13: nk_fill_polygon(b, star, 5, c); break;
    case 14: nk_stroke_curve(b, 5, 5, 90, 5, 5, 70, 90, 70, 3, c); break;
    case 15: nk_stroke_curve(b, 5, 5, 200, 70, -100, 70, 90, 5, 1, c); break;
    case 16: nk_stroke_line(b, 5, 5, 80, 40, 6, c); break;
    case 17: nk_stroke_triangle(b, 40, 5, 80, 70, 5, 60, 3, c); break;
    case 18: nk_fill_triangle(b, 40, 5, 80, 70, 5, 60, c); break;
    case 19: nk_stroke_line(b, 5, 5, 80, 40, 1, c); break;
    default: break;
    }
}
#define SHAPES 20

static void test_blending(void)
{
    struct frame f = frame_new(100, 80, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    int kind, x, y;
    for (kind = 0; kind < SHAPES; ++kind) {
        int bad = 0, n = 0, full = 0;
        draw_shape(paper(r), kind, nk_rgba(255, 255, 255, 128));
        show(r, black);
        for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x) {
            const nk_uint p = at(&f, x, y);
            if (p == 0xFF000000u) continue;
            ++n;
            full += near_to(channel(p, 0), 128, 1);
            if ((p >> 24) != 255 || channel(p, 0) > 129 ||
                channel(p, 8) != channel(p, 0) ||
                channel(p, 16) != channel(p, 0)) ++bad;
        }
        if (bad || !n) printf("  shape %d: %d pixels, %d wrong\n", kind, n, bad);
        CHECK(!bad && n && full);
    }
    draw_shape(paper(r), 1, nk_rgba(255, 255, 255, 0));
    show(r, black);
    CHECK(count_lit(&f) == 0);
    close_frame(r, &f);
}

/* Number of 8-connected groups of lit pixels. */
static int pieces(const struct frame *f)
{
    static int stack[256 * 256];
    static nk_byte seen[256 * 256];
    int x, y, n = 0;
    memset(seen, 0, sizeof(seen));
    for (y = 0; y < f->h; ++y) for (x = 0; x < f->w; ++x) {
        int top = 0;
        if (!lit(f, x, y) || seen[y * 256 + x]) continue;
        ++n;
        seen[y * 256 + x] = 1;
        stack[top++] = y * 256 + x;
        while (top) {
            const int p = stack[--top];
            int i, j;
            for (j = -1; j <= 1; ++j) for (i = -1; i <= 1; ++i) {
                const int qx = p % 256 + i, qy = p / 256 + j;
                if (!lit(f, qx, qy) || seen[qy * 256 + qx]) continue;
                seen[qy * 256 + qx] = 1;
                stack[top++] = qy * 256 + qx;
            }
        }
    }
    return n;
}

static void test_rects_and_lines(void)
{
    struct frame f = frame_new(80, 80, 8, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b = paper(r);
    int x, y, t, n;

    nk_fill_rect(b, nk_rect(7, 9, 10, 5), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 50);
    CHECK(lit(&f, 7, 9) && lit(&f, 16, 13) && !lit(&f, 17, 13) && !lit(&f, 16, 14));

    for (t = 1; t <= 6; ++t) {
        b = paper(r);
        nk_stroke_rect(b, nk_rect(10, 10, 30, 20), 0, (float)t, white);
        show(r, black);
        CHECK(count_lit(&f) == 30 * 20 - rfb_max(30 - 2*t, 0) * rfb_max(20 - 2*t, 0));
        CHECK(lit(&f, 10, 10) && lit(&f, 39, 29) && !lit(&f, 40, 29));

        /* length zero is a dot, straight lines have the exact width */
        b = paper(r);
        nk_stroke_line(b, 40, 40, 40, 40, (float)t, white);
        show(r, black);
        n = count_lit(&f);
        CHECK(n >= t && n <= t * t && (t > 3 || n == t * t));
        b = paper(r);
        nk_stroke_line(b, 10, 40, 60, 40, (float)t, white);
        show(r, black);
        for (n = 0, y = 0; y < f.h; ++y) n += lit(&f, 35, y);
        CHECK(n == t && lit(&f, 10, 40) && lit(&f, 60, 40 - !(t & 1)));
    }

    /* thin lines in all directions: whole, and as much ink as they are long */
    for (y = 0; y <= 60; y += 3) for (x = 0; x <= 60; x += 3) {
        const double length = sqrt((x - 30.) * (x - 30) + (y - 30.) * (y - 30));
        b = paper(r);
        nk_stroke_line(b, 30, 30, (float)x, (float)y, 1, white);
        show(r, black);
        if (pieces(&f) != 1 || !lit(&f, 30, 30) || !lit(&f, x, y) ||
            fabs(ink(&f) - length - 0.8) > 0.4 + length * 0.14) {
            printf("  line to %d,%d: %g for %g\n", x, y, ink(&f), length);
            CHECK(!"thin line");
        }
    }
    close_frame(r, &f);
}

/* Fractions of a pixel arrive in the picture. */
static void test_fractions(void)
{
    struct frame f = frame_new(40, 40, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    float v[8];
    int i, x, y, grey = 0;
    for (i = 0; i <= 8; ++i) {
        const float part = (float)i / 8;
        v[0] = 10; v[1] = 10; v[2] = 20 + part; v[3] = 10;
        v[4] = 20 + part; v[5] = 20; v[6] = 10; v[7] = 20;
        nk_fill_polygon(paper(r), v, 4, white);
        show(r, black);
        CHECK(fabs(ink(&f) - (100 + 10 * part)) < 0.2);
        CHECK(near_to(channel(at(&f, 20, 15), 0), (int)(part * 255), 1));
        CHECK(at(&f, 10, 10) == 0xFFFFFFFFu && !lit(&f, 9, 10));
    }
    /* upright and level lines stay sharp wherever they are */
    nk_stroke_line(paper(r), 5.6f, 7.7f, 30.2f, 7.7f, 1, white);
    show(r, black);
    CHECK(count_lit(&f) == 26 && ink(&f) == 26 && lit(&f, 5, 7) && lit(&f, 30, 7));
    /* a slanted edge has pixels in between */
    nk_fill_triangle(paper(r), 5, 5, 35, 12, 9, 33, white);
    show(r, black);
    for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x)
        grey += lit(&f, x, y) && channel(at(&f, x, y), 0) != 255;
    CHECK(grey > 40);
    CHECK(fabs(ink(&f) - 406) < 1.5);
    close_frame(r, &f);
}

static void test_ellipses(void)
{
    struct frame f = frame_new(70, 70, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    static nk_byte solid[70 * 70];
    int w, h, x, y, bad = 0;
    for (h = 1; h <= 64; ++h) for (w = 1; w <= 64; ++w) {
        const double area = 3.14159265 * w * h / 4;
        int outline;
        for (outline = 0; outline < 2; ++outline) {
            struct nk_command_buffer *b = paper(r);
            const struct nk_rect where = nk_rect(3, 3, (float)w, (float)h);
            if (outline) nk_stroke_circle(b, where, 1, white);
            else nk_fill_circle(b, where, white);
            show(r, black);
            if (pieces(&f) != 1) ++bad;
            if (!outline && w > 3 && h > 3 &&
                fabs(ink(&f) - area) > 1 + area * 0.04) {
                printf("  %d x %d: %g for %g\n", w, h, ink(&f), area);
                ++bad;
            }
            for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x) {
                const int in = x >= 3 && y >= 3 && x < 3 + w && y < 3 + h;
                const int on = channel(at(&f, x, y), 0);
                if (on && !in) ++bad;
                if (in && on != channel(at(&f, 5 + w - x, y), 0)) ++bad;
                if (in && on != channel(at(&f, x, 5 + h - y), 0)) ++bad;
                if (!outline) solid[y * 70 + x] = (nk_byte)on;
                else if (on > solid[y * 70 + x]) ++bad; /* never outside */
            }
        }
        if (w == 1 && h == 1) CHECK(count_lit(&f) == 1);
    }
    CHECK(bad == 0);
    close_frame(r, &f);
}

static void test_gradient(void)
{
    struct frame f = frame_new(60, 40, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b = paper(r);
    const struct nk_color lt = nk_rgb(255,0,0), rt = nk_rgb(0,255,0);
    const struct nk_color rb = nk_rgb(0,0,255), lb = nk_rgb(255,255,0);
    nk_uint mid;
    nk_fill_rect_multi_color(b, nk_rect(5, 5, 51, 31), lt, rt, rb, lb);
    show(r, black);
    CHECK(at(&f, 5, 5) == 0xFFFF0000u);
    CHECK(at(&f, 55, 5) == 0xFF00FF00u);
    CHECK(at(&f, 55, 35) == 0xFF0000FFu);
    CHECK(at(&f, 5, 35) == 0xFFFFFF00u);
    mid = at(&f, 30, 20);
    CHECK(near_to(channel(mid, 16), 128, 1) && near_to(channel(mid, 8), 128, 1)
        && near_to(channel(mid, 0), 64, 1));
    b = paper(r); /* alpha is interpolated too */
    nk_fill_rect_multi_color(b, nk_rect(0, 0, 51, 10), nk_rgba(255,255,255,0),
        white, white, nk_rgba(255,255,255,0));
    show(r, black);
    CHECK(!lit(&f, 0, 5) && near_to(channel(at(&f, 25, 5), 0), 128, 1));
    CHECK(at(&f, 50, 5) == 0xFFFFFFFFu);
    b = paper(r);
    nk_fill_rect_multi_color(b, nk_rect(0, 0, 1, 1), lt, rt, rb, lb);
    show(r, black);
    CHECK(count_lit(&f) == 1 && at(&f, 0, 0) == 0xFFFF0000u);
    close_frame(r, &f);
}

static void test_sectors(void)
{
    struct frame f = frame_new(100, 100, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    int x, y, bad = 0;
    double error;
    nk_fill_arc(paper(r), 50, 50, 40, 0, NK_PI / 2, white);
    show(r, black);
    for (y = 0; y < 100; ++y) for (x = 0; x < 100; ++x)
        if (lit(&f, x, y) && (x < 50 || y < 50)) ++bad;
    CHECK(bad == 0);
    error = ink(&f) - 3.14159 * 40 * 40 / 4;
    CHECK(fabs(error) < 5);
    CHECK(lit(&f, 50, 50) && lit(&f, 88, 50) && lit(&f, 50, 88));

    nk_fill_arc(paper(r), 50, 50, 40, 0, 2 * NK_PI, white);
    show(r, black);
    error = ink(&f) - 3.14159 * 40 * 40;
    CHECK(fabs(error) < 15);

    nk_stroke_arc(paper(r), 50, 50, 40, 0, NK_PI / 2, 1, white);
    show(r, black);
    CHECK(pieces(&f) == 1);
    CHECK(lit(&f, 70, 50) && lit(&f, 50, 70) && lit(&f, 90, 50));
    CHECK(lit(&f, 78, 78) && !lit(&f, 30, 50) && !lit(&f, 60, 60));
    close_frame(r, &f);
}

static void test_polygons_and_curves(void)
{
    struct frame f = frame_new(200, 200, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    static float big[2 * 20000];
    float v[200];
    int i, x, y, bad = 0;
    double s;

    for (i = 0; i < 100; ++i) {
        v[2*i] = (float)(100 + 90 * cos(i * 6.2831853 / 100));
        v[2*i+1] = (float)(100 + 90 * sin(i * 6.2831853 / 100));
    }
    nk_fill_polygon(paper(r), v, 100, white);
    show(r, black);
    for (y = 0; y < 200; ++y) for (x = 0; x < 200; ++x) {
        const double d = sqrt((x+.5-100)*(x+.5-100) + (y+.5-100)*(y+.5-100));
        if ((d < 88 && !lit(&f, x, y)) || (d > 92 && lit(&f, x, y))) ++bad;
    }
    CHECK(bad == 0);

    for (i = 0; i < 5; ++i) { /* pentagram: its heart is outside */
        v[2*i] = (float)(100 + 90 * sin(i * 2 * 6.2831853 / 5));
        v[2*i+1] = (float)(100 - 90 * cos(i * 2 * 6.2831853 / 5));
    }
    nk_fill_polygon(paper(r), v, 5, white);
    show(r, black);
    CHECK(!lit(&f, 100, 100) && lit(&f, 100, 30) && !lit(&f, 20, 180));

    for (i = 0; i < 20000; ++i) { /* far more points than any fixed table */
        big[2*i] = (float)(i / 100);
        big[2*i+1] = (float)((i & 1) ? 150 : 50);
    }
    big[2*19998] = 199; big[2*19998+1] = 199;
    big[2*19999] = 0; big[2*19999+1] = 199;
    nk_fill_polygon(paper(r), big, 20000, white);
    show(r, black);
    CHECK(lit(&f, 100, 180));

    { /* curve: every exact point is near a pixel and the line is whole */
        nk_stroke_curve(paper(r), 10, 10, 250, 20, -60, 150, 190, 190, 1, white);
        show(r, black);
        CHECK(pieces(&f) == 1);
        for (bad = 0, s = 0; s <= 1; s += 0.001) {
            const double q = 1 - s;
            const double px = q*q*q*10 + 3*q*q*s*250 - 3*q*s*s*60 + s*s*s*190;
            const double py = q*q*q*10 + 3*q*q*s*20 + 3*q*s*s*150 + s*s*s*190;
            double best = 1e9;
            for (y = (int)py - 2; y <= (int)py + 2; ++y)
                for (x = (int)px - 2; x <= (int)px + 2; ++x)
                    if (lit(&f, x, y)) {
                        const double d = sqrt((x-px)*(x-px) + (y-py)*(y-py));
                        if (d < best) best = d;
                    }
            if (best > 1) ++bad;
        }
        CHECK(bad == 0);
    }
    close_frame(r, &f);
}

static void test_fill_matches_outline(void)
{
    struct frame f = frame_new(100, 100, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    static nk_byte solid[100 * 100];
    int i, x, y, dx, dy, bad = 0;
    for (i = 0; i <= 25; ++i) {
        nk_fill_rect(paper(r), nk_rect(10, 10, 60, 45), (float)i, white);
        show(r, black);
        for (y = 0; y < 100; ++y) for (x = 0; x < 100; ++x)
            solid[y * 100 + x] = (nk_byte)channel(at(&f, x, y), 0);
        nk_stroke_rect(paper(r), nk_rect(10, 10, 60, 45), (float)i, 1, white);
        show(r, black);
        CHECK(pieces(&f) == 1);
        for (y = 1; y < 99; ++y) for (x = 1; x < 99; ++x) {
            const int on = channel(at(&f, x, y), 0);
            int edge = 0;
            for (dy = -1; dy <= 1; ++dy) for (dx = -1; dx <= 1; ++dx)
                if (solid[(y + dy) * 100 + x + dx] != 255) edge = 1;
            if (on > solid[y * 100 + x]) ++bad;
            if (on > 60 && !edge) ++bad;
        }
    }
    CHECK(bad == 0);
    close_frame(r, &f);
}

static void test_clipping(void)
{
    struct frame f = frame_new(100, 80, 4, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b;
    int kind, x, y, bad = 0;
    for (kind = 0; kind < SHAPES; ++kind) {
        static nk_uint whole[100 * 80];
        draw_shape(paper(r), kind, white);
        show(r, black);
        for (y = 0; y < 80; ++y) for (x = 0; x < 100; ++x)
            whole[y * 100 + x] = at(&f, x, y);
        b = paper(r);
        nk_push_scissor(b, nk_rect(20, 15, 40, 33));
        draw_shape(b, kind, white);
        show(r, black);
        for (y = 0; y < 80; ++y) for (x = 0; x < 100; ++x) {
            const int in = x >= 20 && x < 60 && y >= 15 && y < 48;
            if (at(&f, x, y) != (in ? whole[y * 100 + x] : 0xFF000000u)) ++bad;
        }
    }
    CHECK(bad == 0);
    b = paper(r); /* scissors that begin left of and above the frame */
    nk_push_scissor(b, nk_rect(-10, -10, 15, 14));
    nk_fill_rect(b, nk_rect(-50, -50, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 5 * 4);
    b = paper(r);
    nk_push_scissor(b, nk_rect(50, 50, 0, 0));
    nk_fill_rect(b, nk_rect(-50, -50, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 0);
    /* that scissor must not survive into the next frame: feed a command
     * buffer without the scissor Neuklear itself puts at the beginning */
    {
        struct rfb_canvas cv;
        memset(&cv, 0, sizeof(cv));
        cv.to = r->target; cv.atlas = r->atlas;
        cv.clip = rfb_box(0, 0, 0, 0);
        nk_software_render(r, white, 1);
        CHECK(count_lit(&f) == 100 * 80);
        nk_software_render(r, black, 0); /* no clearing: the content stays */
        CHECK(count_lit(&f) == 100 * 80);
        NK_UNUSED(cv);
    }
    b = paper(r);
    nk_fill_rect(b, nk_rect(-50, -50, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 100 * 80);
    close_frame(r, &f);
}

static void test_text(void)
{
    struct frame f = frame_new(300, 60, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    const struct nk_user_font *font = r->ctx.style.font;
    const struct nk_font_glyph *g;
    static const char *const tails[] = {
        "abc\xD0", "abc\xE2\x82", "abc\xF0\x9F\x98", "\x80\x80\xFF\xFE",
        "\xC0\x80", "a\xED\xA0\x80z", "\xF8\x88\x80\x80\x80", "\xE2" "abc", ""};
    int i, x, y, bad = 0, sx, sy, one;

    printf("  atlas %d x %d\n", r->atlas.width, r->atlas.height);
    CHECK(r->atlas.width * r->atlas.height <= 512 * 512);
    nk_draw_text(paper(r), nk_rect(10, 10, 200, 20), "A", 1, font, black, white);
    show(r, black);
    one = count_lit(&f);
    g = nk_font_find_glyph((const struct nk_font*)font->userdata.ptr, 'A');
    sx = (int)(g->u0 * r->atlas.width + .5);
    sy = (int)(g->v0 * r->atlas.height + .5);
    for (y = 0; y < (int)(g->y1 - g->y0 + .5); ++y)
        for (x = 0; x < (int)(g->x1 - g->x0 + .5); ++x) {
            const int cover = r->atlas.cover[(sy + y) * r->atlas.width + sx + x];
            const int px = 10 + (int)floor(g->x0 + .5) + x;
            const int py = 10 + (int)floor(g->y0 + .5) + y;
            if (channel(at(&f, px, py), 0) != cover) ++bad;
        }
    CHECK(one > 0 && bad == 0);

    /* half transparent text: coverage times alpha */
    nk_draw_text(paper(r), nk_rect(10, 10, 200, 20), "A", 1, font, black,
        nk_rgba(255, 255, 255, 128));
    show(r, black);
    for (bad = 0, y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x)
        if (channel(at(&f, x, y), 0) > 129) ++bad;
    CHECK(bad == 0 && count_lit(&f) > 0);

    { /* another height scales the glyphs */
        struct nk_user_font twice = *font;
        int bottom = 0;
        twice.height *= 2;
        nk_draw_text(paper(r), nk_rect(10, 10, 200, 40), "AAA", 3, &twice, black, white);
        show(r, black);
        for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x)
            if (lit(&f, x, y)) bottom = y;
        CHECK(count_lit(&f) > 8 * one && bottom > 10 + 13 && bottom < 10 + 26);
    }

    /* Commands in blocks of the exact size: a sanitizer sees any overrun. */
    for (i = 0; i < (int)(sizeof(tails) / sizeof(tails[0])); ++i) {
        const size_t length = strlen(tails[i]);
        const size_t head = (size_t)&((struct nk_command_text*)0)->string;
        struct nk_command_text *t =
            (struct nk_command_text*)malloc(head + length + !length);
        struct rfb_canvas cv;
        memset(&cv, 0, sizeof(cv));
        cv.to = r->target; cv.atlas = r->atlas;
        cv.clip = rfb_box(0, 0, f.w, f.h);
        memset(t, 0, head);
        t->header.type = NK_COMMAND_TEXT;
        t->font = font; t->foreground = white;
        t->height = font->height; t->length = (int)length;
        memcpy(t->string, tails[i], length);
        rfb_execute(&cv, &t->header);
        free(t);
    }
    CHECK(guards_ok(&f));
    close_frame(r, &f);
}

/* Turned text has to be the level text, turned pixel by pixel. */
static void test_turned_text(void)
{
    struct frame level = frame_new(120, 40, 0, argb());
    struct frame up = frame_new(40, 120, 0, argb());
    struct frame down = frame_new(40, 120, 0, argb());
    int x, y, scale;
    for (scale = 1; scale <= 2; ++scale) {
        struct frame *all[3];
        int i, bad = 0;
        all[0] = &level; all[1] = &up; all[2] = &down;
        for (i = 0; i < 3; ++i) {
            struct nk_software_context *r = open_frame(all[i]);
            struct nk_user_font font = *r->ctx.style.font;
            struct nk_rect place = nk_rect(8, 5, 104, 30);
            font.height *= (float)scale;
            CHECK(r->ctx.turns_text);
            if (i) place = nk_rect(5, 8, 30, 104);
            nk_draw_text_turned(paper(r), place, "Agj, Wy", 7, &font, black, white,
                (enum nk_text_turn)i);
            show(r, black);
            CHECK(guards_ok(all[i]));
            nk_software_shutdown(r);
        }
        for (y = 0; y < 40; ++y) for (x = 0; x < 120; ++x) {
            bad += at(&level, x, y) != at(&up, y, 119 - x);
            bad += at(&level, x, y) != at(&down, 39 - y, x);
        }
        CHECK(!bad && count_lit(&level) > 100);
    }
    free(level.block); free(up.block); free(down.block);
}

static void ignored(void *canvas, short x, short y, unsigned short w,
    unsigned short h, nk_handle data)
{
    NK_UNUSED(canvas); NK_UNUSED(x); NK_UNUSED(y); NK_UNUSED(w); NK_UNUSED(h);
    *(int*)data.ptr = 1;
}

/* Pictures of the program: exact, tinted, cut out, scaled, removed. */
static void test_pictures(void)
{
    enum {W = 16, H = 8};
    nk_byte rgba[W * H * 4];
    struct frame f = frame_new(64, 64, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b;
    struct nk_image img, part, wrong, other;
    int x, y, bad = 0;

    /* the left half red, the right half blue; the last column is invisible and
     * green, which must not leak into its neighbours */
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        nk_byte *p = rgba + (y * W + x) * 4;
        p[0] = x < W / 2 ? 255 : 0;
        p[1] = x == W - 1 ? 255 : 0;
        p[2] = x >= W / 2 && x < W - 1 ? 255 : 0;
        p[3] = x == W - 1 ? 0 : 255;
    }
    img = nk_software_add_image(r, rgba, W, H);
    other = nk_software_add_image(r, rgba, W, H);
    CHECK(img.handle.ptr && other.handle.ptr && img.handle.ptr != other.handle.ptr);
    memset(rgba, 0x55, sizeof(rgba)); /* it was copied */

    nk_draw_image(paper(r), nk_rect(5, 5, W, H), &img, white);
    show(r, black);
    for (y = 0; y < 64; ++y) for (x = 0; x < 64; ++x) {
        const int in = x >= 5 && x < 5 + W - 1 && y >= 5 && y < 5 + H;
        const nk_uint want = !in ? 0 : x < 5 + W / 2 ? 0xFF0000u : 0xFFu;
        bad += (at(&f, x, y) & 0xFFFFFFu) != want;
    }
    CHECK(!bad);

    /* twice the size, with half of the red */
    nk_draw_image(paper(r), nk_rect(5, 5, 2 * W, 2 * H), &img, nk_rgb(128, 255, 255));
    show(r, black);
    CHECK((at(&f, 10, 10) & 0xFFFFFFu) == 0x800000u);
    CHECK((at(&f, 28, 10) & 0xFFFFFFu) == 0xFFu);
    for (bad = 0, y = 0; y < 64; ++y) for (x = 0; x < 64; ++x)
        bad += channel(at(&f, x, y), 8) != 0;
    CHECK(!bad);

    /* smaller: all pixels have a share */
    nk_draw_image(paper(r), nk_rect(5, 5, 1, 1), &img, white);
    show(r, black);
    CHECK(count_lit(&f) == 1);
    CHECK(channel(at(&f, 5, 5), 16) > 110 && channel(at(&f, 5, 5), 0) > 95);

    /* a part of it, enlarged: nothing comes in from beside it */
    part = nk_subimage_ptr(img.handle.ptr, W, H, nk_rect(W / 2, 0, 4, 4));
    wrong = nk_subimage_ptr(img.handle.ptr, W, H, nk_rect(W - 2, 0, 4, 4));
    nk_draw_image(paper(r), nk_rect(-3, -3, 40, 40), &part, white);
    show(r, black);
    CHECK(count_lit(&f) == 37 * 37 && (at(&f, 0, 0) & 0xFFFFFFu) == 0xFFu);
    nk_draw_image(paper(r), nk_rect(5, 5, 9, 9), &wrong, white);
    show(r, black);
    CHECK(count_lit(&f) == 0);

    nk_software_remove_image(r, img);
    nk_software_remove_image(r, img); /* unknown by now */
    b = paper(r);
    nk_draw_image(b, nk_rect(5, 5, W, H), &img, white);
    show(r, black);
    CHECK(count_lit(&f) == 0);
    img = nk_software_add_image(r, 0, W, H);
    CHECK(!img.handle.ptr && !img.region[2]);
    img = nk_software_add_image(r, rgba, 0x10000, 1);
    CHECK(!img.handle.ptr);
    CHECK(guards_ok(&f));
    close_frame(r, &f); /* releases "other" */
}

/* New pixels in an old picture, and pictures of another interface. */
static void test_changed_pictures(void)
{
    static const nk_byte red[4 * 4 * 4] = {0}, *none = 0;
    nk_byte rgba[8 * 8 * 4], part[3 * 2 * 4];
    struct frame f = frame_new(64, 64, 0, argb()), g = frame_new(64, 64, 0, argb());
    struct nk_software_context *r = open_frame(&f), *second = open_frame(&g);
    struct nk_image img, foreign;
    struct nk_command_buffer *b;
    const void *pixels;
    int i, x, y, bad = 0;
    memset(rgba, 255, sizeof(rgba));
    for (i = 0; i < 6; ++i) {
        part[i * 4] = (nk_byte)(i * 40); part[i * 4 + 1] = 0;
        part[i * 4 + 2] = 7; part[i * 4 + 3] = 255;
    }
    img = nk_software_add_image(r, rgba, 8, 8);
    foreign = nk_software_add_image(second, rgba, 8, 8);
    pixels = r->pictures->pixels;
    CHECK(nk_software_update_image(r, img, part, 5, 6, 3, 2)); /* up to the corner */
    nk_draw_image(paper(r), nk_rect(0, 0, 8, 8), &img, white);
    show(r, black);
    for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) {
        const nk_uint want = x < 5 || y < 6 ? 0xFFFFFFu :
            (nk_uint)(((y - 6) * 3 + x - 5) * 40) << 16 | 7;
        bad += (at(&f, x, y) & 0xFFFFFFu) != want;
    }
    CHECK(!bad);

    /* refused, and nothing has changed */
    CHECK(!nk_software_update_image(r, img, part, 6, 6, 3, 2));
    CHECK(!nk_software_update_image(r, img, part, 5, 7, 3, 2));
    CHECK(!nk_software_update_image(r, img, part, -1, 0, 3, 2));
    CHECK(!nk_software_update_image(r, img, part, 0, 0, 0, 2));
    CHECK(!nk_software_update_image(r, img, part, 0, 0, 0x7FFFFFFF, 2));
    CHECK(!nk_software_update_image(r, img, none, 0, 0, 3, 2));
    CHECK(!nk_software_update_image(r, foreign, red, 0, 0, 4, 4));
    CHECK(!nk_software_update_image(0, img, red, 0, 0, 4, 4));
    nk_draw_image(paper(r), nk_rect(0, 0, 8, 8), &img, white);
    show(r, black);
    CHECK((at(&f, 0, 0) & 0xFFFFFFu) == 0xFFFFFFu && (at(&f, 7, 7) & 0xFFFFFFu) == 0xC80007u);

    for (i = 0; i < 100; ++i) { /* always the same memory */
        memset(rgba, i, sizeof(rgba));
        CHECK(nk_software_update_image(r, img, rgba, 0, 0, 8, 8));
    }
    CHECK(r->pictures->pixels == pixels && !r->pictures->next);

    /* shown by another interface, as long as that is wanted */
    memset(rgba, 255, sizeof(rgba));
    nk_software_update_image(r, img, rgba, 0, 0, 8, 8);
    nk_draw_image(paper(second), nk_rect(0, 0, 8, 8), &img, white);
    show(second, black);
    CHECK(count_lit(&g) == 0);
    CHECK(nk_software_share_images(second, r) && !nk_software_share_images(r, second));
    CHECK(!nk_software_share_images(r, r));
    b = paper(second);
    nk_draw_image(b, nk_rect(0, 0, 8, 8), &img, white);
    nk_draw_image(b, nk_rect(20, 0, 8, 8), &foreign, white);
    show(second, black);
    CHECK(count_lit(&g) == 128);
    CHECK(nk_software_share_images(second, 0));
    close_frame(r, &f);
    nk_draw_image(paper(second), nk_rect(0, 0, 8, 8), &img, white);
    show(second, black);
    CHECK(count_lit(&g) == 0);
    close_frame(second, &g);
}

static void test_images(void)
{
    struct frame f = frame_new(64, 64, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_image img = r->fonts->made.cursors[NK_CURSOR_ARROW].img;
    struct nk_image none = img, foreign = img;
    struct nk_command_buffer *b;
    int called = 0, n, x, y, bad = 0;

    nk_draw_image(paper(r), nk_rect(5, 5, 12, 19), &img, white);
    show(r, black);
    n = count_lit(&f);
    CHECK(n > 40);
    for (y = 0; y < 19; ++y) for (x = 0; x < 12; ++x)
        if (channel(at(&f, 5 + x, 5 + y), 0) != r->atlas.cover[
            (img.region[1] + y) * r->atlas.width + img.region[0] + x]) ++bad;
    CHECK(bad == 0);
    nk_draw_image(paper(r), nk_rect(5, 5, 24, 38), &img, nk_rgb(255, 0, 0));
    show(r, black);
    CHECK(count_lit(&f) > 3 * n && (at(&f, 7, 12) & 0xFFFF) == 0);

    b = paper(r);
    none.region[2] = 0;
    foreign.handle.ptr = &called;
    nk_draw_image(b, nk_rect(5, 5, 24, 38), &none, white);
    nk_draw_image(b, nk_rect(5, 5, 24, 38), &foreign, white);
    nk_draw_image(b, nk_rect(5, 5, 0, 38), &img, white);
    nk_push_custom(b, nk_rect(0, 0, 9, 9), ignored, nk_handle_ptr(&called));
    show(r, black);
    CHECK(count_lit(&f) == 0 && !called);
    close_frame(r, &f);

    /* the cursor that Neuklear draws itself */
    f = frame_new(64, 64, 0, argb());
    r = open_frame(&f);
    nk_style_show_cursor(&r->ctx);
    nk_input_begin(&r->ctx);
    nk_input_motion(&r->ctx, 20, 20);
    nk_input_end(&r->ctx);
    paper(r);
    show(r, black);
    CHECK(count_lit(&f) == n);
    close_frame(r, &f);
}

static void test_resize(void)
{
    struct frame f = frame_new(64, 64, 0, argb());
    struct frame small = frame_new(10, 7, 6, rgb565());
    struct frame large = frame_new(300, 200, 20, argb());
    struct nk_software_context *r = open_frame(&f);
    nk_software_resize_fb(r, small.pixels, 10, 7, (unsigned)small.pitch, small.pl);
    CHECK(r->ctx.display_bounds.w == 10 && r->ctx.display_bounds.h == 7);
    nk_fill_rect(paper(r), nk_rect(0, 0, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&small) == 70 && guards_ok(&small));
    nk_software_resize_fb(r, large.pixels, 300, 200, (unsigned)large.pitch, large.pl);
    nk_fill_rect(paper(r), nk_rect(0, 0, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&large) == 300 * 200 && guards_ok(&large));
    nk_software_resize_fb(r, 0, 300, 200, 1200, argb()); /* must not crash */
    nk_fill_rect(paper(r), nk_rect(0, 0, 500, 500), 0, white);
    show(r, black);
    nk_software_resize_fb(r, large.pixels, 0, 0, 0, argb());
    show((paper(r), r), black);
    close_frame(r, &f);
    free(small.block);
    CHECK(guards_ok(&large));
    free(large.block);
}

/* The font can be replaced; a failure keeps the one before. */
static void test_set_font(void)
{
    static const char not_a_font[64] = "this is only text";
    struct frame f = frame_new(120, 40, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    const struct nk_user_font *before;
    int i;
    nk_software_set_font(r, 0, 0, 20);
    CHECK(r->ctx.style.font->height == 20);
    nk_draw_text(paper(r), nk_rect(0, 0, 120, 30), "Text", 4,
        r->ctx.style.font, black, white);
    show(r, black);
    CHECK(count_lit(&f) > 50);

    before = r->ctx.style.font;
    CHECK(!nk_software_set_font(r, not_a_font, sizeof(not_a_font), 13));
    CHECK(!nk_software_set_font(r, not_a_font, 3, 13));
    CHECK(!nk_software_set_font(r, 0, 0, 0));
    CHECK(!nk_software_set_font(r, 0, 0, 1000)); /* too large a picture */
    CHECK(!nk_software_set_font(0, 0, 0, 13));
    quiet_asserts = 1;
    for (i = 0; i < 5000; ++i) { /* memory runs out a little later each time */
        int ok;
        fail_after = i;
        ok = nk_software_set_font(r, 0, 0, 13);
        fail_after = -1;
        if (ok) break;
        CHECK(r->ctx.style.font == before);
    }
    quiet_asserts = 0;
    CHECK(i > 0 && i < 5000);
    CHECK(r->ctx.style.font->height == 13);
    close_frame(r, &f);
}

/* Nodes that nobody touches stay where they are and follow a drag exactly. */
static void test_node_editor(void)
{
    struct frame f = frame_new(900, 700, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_context *ctx = &r->ctx;
    struct nk_rect start = {0, 0, 0, 0}, now;
    int i;
    ctx->style.window.group_padding = nk_vec2(4, 4);
    for (i = 0; i < 60; ++i) {
        nk_input_begin(ctx);
        nk_input_motion(ctx, 890, 690);
        nk_input_end(ctx);
        node_editor(ctx);
        nk_software_render(r, black, 1);
        if (i == 0) start = node_demo.editor.nodes[0].bounds;
    }
    now = node_demo.editor.nodes[0].bounds;
    CHECK(now.x == start.x && now.y == start.y);
    CHECK(now.w == start.w && now.h == start.h);
    CHECK(start.x == 40 && start.y == 10 && start.w == 180 && start.h == 220);

    /* take the first node by its title and move it by 30, 20 */
    for (i = 0; i < 6; ++i) {
        const struct nk_rect w = nk_window_find(ctx, "NodeEdit")->bounds;
        const int x = (int)(w.x + start.x) + 60, y = (int)(w.y + start.y) + 45;
        nk_input_begin(ctx);
        nk_input_motion(ctx, i < 3 ? x : x + 30, i < 3 ? y : y + 20);
        if (i == 1) nk_input_button(ctx, NK_BUTTON_LEFT, x, y, 1);
        if (i == 5) nk_input_button(ctx, NK_BUTTON_LEFT, x + 30, y + 20, 0);
        nk_input_end(ctx);
        node_editor(ctx);
        nk_software_render(r, black, 1);
    }
    now = node_demo.editor.nodes[0].bounds;
    CHECK(now.x == start.x + 30 && now.y == start.y + 20);
    CHECK(now.w == start.w && now.h == start.h);
    close_frame(r, &f);
}

static void test_lifetime(void)
{
    struct frame f = frame_new(32, 32, 0, argb());
    struct nk_software_context *r;
    const long before = live_blocks;
    long n;
    int i;
    for (i = 0; i < 1000; ++i) {
        r = nk_software_init(f.pixels, 0, 32, 32, 128, f.pl);
        if (!r) break;
        nk_software_shutdown(r);
    }
    CHECK(i == 1000);
    CHECK(live_blocks == before);
    nk_software_shutdown(0);
    CHECK(!nk_software_init(0, 0, 32, 32, 128, f.pl));
    f.pl.bytesPerPixel = 3;
    CHECK(!nk_software_init(f.pixels, 0, 32, 32, 128, f.pl));
    f.pl.bytesPerPixel = 0;
    CHECK(!nk_software_init(f.pixels, 0, 32, 32, 128, f.pl));
    CHECK(live_blocks == before);

    /* let each allocation of init fail in turn */
    f.pl.bytesPerPixel = 4;
    quiet_asserts = 1;
    for (n = 0; n < 5000; ++n) {
        fail_after = n;
        r = nk_software_init(f.pixels, 0, 32, 32, 128, f.pl);
        fail_after = -1;
        if (r) break;
        if (live_blocks != before) {
            printf("  %ld blocks left when allocation %ld fails\n",
                live_blocks - before, n + 1);
            CHECK(!"leak");
            live_blocks = before;
        }
    }
    quiet_asserts = 0;
    CHECK(r != 0 && n > 3);
    nk_software_shutdown(r);
    CHECK(guards_ok(&f));
    free(f.block);
}

/* ----------------------------------------------------------- random input */

static nk_uint dice_state;
static nk_uint dice(void)
{
    /* xorshift32, G. Marsaglia, "Xorshift RNGs", 2003 */
    dice_state ^= dice_state << 13;
    dice_state ^= dice_state >> 17;
    dice_state ^= dice_state << 5;
    return dice_state;
}
static short wild(void)
{
    static const short special[] =
        {-32768, -32767, -1, 0, 1, 63, 64, 65, 32766, 32767};
    switch (dice() % 4) {
    case 0: return (short)((int)(dice() % 65536) - 32768);
    case 1: return special[dice() % 10];
    default: return (short)((int)(dice() % 120) - 30);
    }
}
static nk_ushort wild_size(void)
{
    static const nk_ushort special[] = {0, 1, 2, 63, 64, 65, 32768, 65535};
    switch (dice() % 4) {
    case 0: return (nk_ushort)(dice() % 65536);
    case 1: return special[dice() % 8];
    default: return (nk_ushort)(dice() % 90);
    }
}
static nk_ushort wild_thickness(void)
{
    return (nk_ushort)(dice() % 8 ? dice() % 12 : wild_size());
}
static struct nk_color wild_color(void)
{
    const nk_uint v = dice();
    return nk_rgba((int)(v & 255), (int)(v >> 8 & 255), (int)(v >> 16 & 255),
        (dice() % 2) ? 255 : (int)(v >> 24));
}

static void random_command(struct nk_command_buffer *b,
    const struct nk_user_font *font, struct nk_image img)
{
    /* the push functions take floats and cannot overflow a short here */
    const float x = wild(), y = wild(), w = wild_size(), h = wild_size();
    const struct nk_color c = wild_color();
    /* thickness 0 is dropped by Neuklear, 0.5 arrives as 0 */
    const float t = (float)wild_thickness() + 0.5f;
    float v[2 * 64];
    int i, n = (int)(dice() % 64) + 1;
    for (i = 0; i < 128; ++i) v[i] = wild();
    switch (dice() % 18) {
    case 0: nk_push_scissor(b, nk_rect(x, y, w, h)); break;
    case 1: nk_stroke_line(b, v[0], v[1], v[2], v[3], t, c); break;
    case 2: nk_stroke_curve(b, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], t, c); break;
    case 3: nk_stroke_rect(b, nk_rect(x, y, w, h), wild_size(), t, c); break;
    case 4: nk_fill_rect(b, nk_rect(x, y, w, h), wild_size(), c); break;
    case 5: nk_fill_rect(b, nk_rect(x, y, w, h), 0, c); break;
    case 6: nk_fill_rect_multi_color(b, nk_rect(x, y, w, h), c, wild_color(),
        wild_color(), wild_color()); break;
    case 7: nk_stroke_circle(b, nk_rect(x, y, w, h), t, c); break;
    case 8: nk_fill_circle(b, nk_rect(x, y, w, h), c); break;
    case 9: nk_stroke_arc(b, x, y, w, v[0] / 7, v[1] / 7, t, c); break;
    case 10: nk_fill_arc(b, x, y, w, v[0] / 7, v[1] / 7, c); break;
    case 11: nk_stroke_triangle(b, v[0], v[1], v[2], v[3], v[4], v[5], t, c); break;
    case 12: nk_fill_triangle(b, v[0], v[1], v[2], v[3], v[4], v[5], c); break;
    case 13: nk_stroke_polygon(b, v, n, t, c); break;
    case 14: nk_fill_polygon(b, v, n, c); break;
    case 15: nk_stroke_polyline(b, v, n, t, c); break;
    case 16: {
        char text[33];
        struct nk_user_font other = *font;
        struct nk_command_text *cmd;
        for (i = 0; i < 32; ++i)
            text[i] = (char)(dice() % 3 ? 32 + dice() % 95 : dice() % 256);
        cmd = (struct nk_command_text*)nk_command_buffer_push(b,
            NK_COMMAND_TEXT, sizeof(*cmd) + 33);
        if (!cmd) break;
        cmd->x = wild(); cmd->y = wild(); cmd->w = cmd->h = 0;
        cmd->font = font;
        cmd->background = c; cmd->foreground = c;
        cmd->height = dice() % 2 ? other.height : (float)wild_size() / 100;
        cmd->length = (int)(dice() % 33);
        memcpy(cmd->string, text, (size_t)cmd->length);
        cmd->string[cmd->length] = 0;
    } break;
    default:
        for (i = 0; i < 4; ++i)
            img.region[i] = (nk_ushort)(dice() % 2 ? wild_size() : dice() % 200);
        nk_draw_image(b, nk_rect(x, y, w, h), &img, c);
        break;
    }
}

static void test_random(unsigned long seed, long count)
{
    long done = 0;
    int round = 0;
    dice_state = (nk_uint)(seed * 2654435761u) | 1u;
    while (done < count) {
        struct nk_software_pl pl = round % 3 == 0 ? argb() :
            round % 3 == 1 ? rgb565() : rgb332();
        struct frame f = frame_new((int)(dice() % 90) + 1,
            (int)(dice() % 90) + 1, (int)(dice() % 9), pl);
        struct nk_software_context *r = open_frame(&f);
        const struct nk_image img = r->fonts->made.cursors[0].img;
        int i, k;
        for (k = 0; k < 10 && done < count; ++k) {
            struct nk_command_buffer *b = paper(r);
            for (i = 0; i < 100; ++i, ++done)
                random_command(b, r->ctx.style.font, img);
            show(r, wild_color());
            if (!guards_ok(&f)) {
                printf("  seed %lu, frame %d.%d\n", seed, round, k);
                CHECK(!"guard bytes");
                break;
            }
        }
        close_frame(r, &f);
        ++round;
    }
    printf("  seed %lu: %ld commands\n", seed, done);
}

/* ------------------------------------------------------------------ demos */

static void save_ppm(const struct frame *f, const char *dir, const char *name)
{
    char path[512];
    FILE *out;
    int x, y;
    sprintf(path, "%.400s/%s.ppm", dir, name);
    out = fopen(path, "wb");
    CHECK(out != 0);
    if (!out) return;
    fprintf(out, "P6\n%d %d\n255\n", f->w, f->h);
    for (y = 0; y < f->h; ++y) for (x = 0; x < f->w; ++x) {
        const nk_uint p = at(f, x, y);
        fputc((int)rfb_get(p, f->pl.rshift, f->pl.rloss), out);
        fputc((int)rfb_get(p, f->pl.gshift, f->pl.gloss), out);
        fputc((int)rfb_get(p, f->pl.bshift, f->pl.bloss), out);
    }
    fclose(out);
}

static void run_demo(struct nk_context *ctx, int which)
{
    if (which == 0) overview(ctx);
    if (which == 1) calculator(ctx);
    if (which == 2) canvas(ctx);
    if (which == 3) style_configurator(ctx);
    if (which == 4) node_editor(ctx);
}

/* Random clicks open trees, menus and popups of all demos. */
static void test_demos(const char *dir)
{
    static const char *const names[] =
        {"overview", "calculator", "canvas", "configurator", "node_editor"};
    int which, format_no, i;
    dice_state = 12345;
    for (which = 0; which < 5; ++which)
    for (format_no = 0; format_no < 2; ++format_no) {
        struct frame f = frame_new(900, 700, 16, format_no ? rgb565() : argb());
        struct nk_software_context *r = nk_software_init(f.pixels, 0,
            (unsigned)f.w, (unsigned)f.h, (unsigned)f.pitch, f.pl);
        int first;
        CHECK(r != 0);
        if (!r) return;
        for (i = 0; i < 400; ++i) {
            run_demo(&r->ctx, which);
            nk_software_render(r, nk_rgb(30, 30, 30), 1);
            if (i == 2) {
                char name[64];
                sprintf(name, "%s%s", names[which], format_no ? "_565" : "");
                first = rfb_get(at(&f, 899, 699), f.pl.rshift, f.pl.rloss) > 20;
                CHECK(first);
                if (dir) save_ppm(&f, dir, name);
            }
            nk_input_begin(&r->ctx);
            if (i > 2) {
                const int x = (int)(dice() % 600), y = 45 + (int)(dice() % 650);
                nk_input_motion(&r->ctx, x, y);
                nk_input_button(&r->ctx, NK_BUTTON_LEFT, x, y, i & 1);
                if (dice() % 4 == 0)
                    nk_input_scroll(&r->ctx, nk_vec2(0, (float)(dice() % 7) - 3));
                if (dice() % 4 == 0) nk_input_char(&r->ctx, 'x');
            }
            nk_input_end(&r->ctx);
        }
        if (dir && !format_no) {
            char name[64];
            sprintf(name, "%s_clicked", names[which]);
            save_ppm(&f, dir, name);
        }
        close_frame(r, &f);
    }
}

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
