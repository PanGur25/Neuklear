/*
 * Tests of the Cairo part of neuklear_xcb.h on a surface in memory.
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where that is not recognised, the MIT-0 licence applies instead.
 *
 * test_cairo [directory] [font file]     saves a snapshot in the directory
 */
#include <assert.h>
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
#define NK_ZERO_COMMAND_MEMORY
#define NK_IMPLEMENTATION
#include "../../../../../neuklear.h"
#include "../../../../../src/system/linux/neuklear_xcb.h"
#define NK_XCB_CAIRO_IMPLEMENTATION
#include "../../../../../src/system/linux/neuklear_xcb.h"
#include "../../../../../src/system/linux/neuklear_xcb.h"
#include "../../../../common/overview.c"
#include "../../../../common/canvas.c"
#include "../../../../common/node_editor.c"
#include <fontconfig/fontconfig.h>

#define W 120
#define H 100
static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED line %d: %s\n", __LINE__, #e); } } while (0)

static struct nk_color back = {0, 0, 0, 255};
static const struct nk_color white = {255, 255, 255, 255};
static struct nk_context nk;
static struct nk_cairo_context *cairo;

static unsigned pixel(int x, int y)
{
    cairo_surface_t *s = (cairo_surface_t*)nk_cairo_surface(cairo);
    unsigned v;
    cairo_surface_flush(s);
    memcpy(&v, cairo_image_surface_get_data(s) +
        y * cairo_image_surface_get_stride(s) + 4 * x, 4);
    return v;
}
static int near_to(unsigned p, int r, int g, int b, int d)
{
    return abs((int)(p >> 16 & 255) - r) <= d &&
        abs((int)(p >> 8 & 255) - g) <= d && abs((int)(p & 255) - b) <= d;
}
static struct nk_command_buffer *paper(void)
{
    struct nk_command_buffer *b;
    nk_begin(&nk, "paper", nk_rect(0, 0, W, H), NK_WINDOW_NO_SCROLLBAR);
    b = nk_window_get_canvas(&nk);
    b->use_clipping = NK_CLIPPING_OFF;
    return b;
}
static int show(void)
{
    int drawn;
    nk_end(&nk);
    drawn = nk_cairo_render(cairo, &nk);
    nk_clear(&nk);
    return drawn;
}
static void start(int w, int h, const char *font)
{
    cairo = nk_cairo_init(&back, font, 0,
        cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h));
    CHECK(cairo != 0);
    if (!cairo) exit(1);
    nk_init_default(&nk, nk_cairo_default_font(cairo));
}
static void plain_window(void)
{
    nk.style.window.fixed_background = nk_style_item_color(nk_rgba(0,0,0,0));
    nk.style.window.padding = nk_vec2(0, 0);
}
static void stop(void)
{
    nk_free(&nk);
    nk_cairo_free(cairo);
}

static void test_shapes(void)
{
    struct nk_command_buffer *b = paper();
    int x, y, bad = 0, n = 0;
    nk_fill_rect(b, nk_rect(10, 10, 60, 40), 10, nk_rgba(255,255,255,128));
    CHECK(show() == 1);
    for (y = 20; y < 40; ++y) for (x = 11; x < 69; ++x)
        if (!near_to(pixel(x, y), 128, 128, 128, 1)) ++bad;
    CHECK(!bad && pixel(80, 20) == 0xFF000000u && pixel(10, 10) == 0xFF000000u);

    b = paper();
    nk_fill_rect_multi_color(b, nk_rect(10, 10, 80, 60), nk_rgb(255,0,0),
        nk_rgb(0,255,0), nk_rgb(0,0,255), nk_rgb(255,255,0));
    show();
    CHECK(near_to(pixel(10, 10), 255, 0, 0, 8));
    CHECK(near_to(pixel(89, 10), 0, 255, 0, 8));
    CHECK(near_to(pixel(89, 69), 0, 0, 255, 8));
    CHECK(near_to(pixel(10, 69), 255, 255, 0, 8));
    CHECK(near_to(pixel(50, 40), 128, 128, 64, 8));
    CHECK(pixel(95, 40) == 0xFF000000u);
    b = paper();
    nk_fill_rect_multi_color(b, nk_rect(10, 10, 80, 60), nk_rgba(255,255,255,0),
        white, white, nk_rgba(255,255,255,0));
    show();
    CHECK(near_to(pixel(50, 40), 128, 128, 128, 8));

    b = paper();
    nk_fill_arc(b, 50, 50, 40, 0, NK_PI / 2, white);
    show();
    for (bad = 0, y = 0; y < H; ++y) for (x = 0; x < W; ++x)
        if ((x < 49 || y < 49) && pixel(x, y) != 0xFF000000u) ++bad;
    CHECK(!bad && pixel(60, 60) == 0xFFFFFFFFu && pixel(52, 80) == 0xFFFFFFFFu);

    /* outlines are sharp, inside the box and as wide as asked */
    b = paper();
    nk_stroke_rect(b, nk_rect(10, 10, 30, 20), 0, 1, white);
    nk_stroke_line(b, 60, 10, 60, 40, 1, white);
    nk_stroke_line(b, 70, 10, 70, 40, 2, white);
    show();
    for (y = 0; y < H; ++y) for (x = 0; x < 50; ++x)
        n += pixel(x, y) == 0xFFFFFFFFu;
    CHECK(n == 2 * 30 + 2 * 18);
    CHECK(pixel(60, 10) == 0xFFFFFFFFu && pixel(60, 40) == 0xFFFFFFFFu);
    CHECK(pixel(59, 20) == 0xFF000000u && pixel(61, 20) == 0xFF000000u);
    CHECK(pixel(69, 20) == 0xFFFFFFFFu && pixel(70, 20) == 0xFFFFFFFFu);

    /* a flat ellipse: 4 pixels wide at the side as well as on top */
    b = paper();
    nk_stroke_circle(b, nk_rect(10, 10, 100, 40), 4, white);
    show();
    for (n = 0, x = 0; x < W / 2; ++x) n += (int)(pixel(x, 30) & 255);
    CHECK(abs(n - 4 * 255) < 90);
    for (n = 0, y = 0; y < 30; ++y) n += (int)(pixel(60, y) & 255);
    CHECK(abs(n - 4 * 255) < 90);

    { /* parity */
        static const float eight[] = {10,10, 90,10, 90,90, 10,90,
            10,10, 30,30, 70,30, 70,70, 30,70, 30,30};
        b = paper();
        nk_fill_polygon(b, eight, 10, white);
        show();
        CHECK(pixel(20, 50) == 0xFFFFFFFFu && pixel(50, 50) == 0xFF000000u);
    }
    b = paper(); /* clip, one pixel wider on each side, and negative */
    nk_push_scissor(b, nk_rect(-5, -5, 25, 25));
    nk_fill_rect(b, nk_rect(-50, -50, 500, 500), 0, white);
    show();
    CHECK(pixel(0, 0) == 0xFFFFFFFFu && pixel(20, 20) == 0xFFFFFFFFu);
    CHECK(pixel(21, 10) == 0xFF000000u && pixel(10, 21) == 0xFF000000u);
}

static void spoil(void *canvas, short x, short y, unsigned short w,
    unsigned short h, nk_handle data)
{
    cairo_t *cr = (cairo_t*)canvas;
    ++*(int*)data.ptr;
    cairo_set_source_rgb(cr, 0, 1, 0);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);
    cairo_rotate(cr, 1);
    cairo_rectangle(cr, 0, 0, 1, 1);
    cairo_clip(cr);
    cairo_line_to(cr, 5, 5);
    cairo_scale(cr, 0, 0); /* puts the cairo_t into the error state */
}

static void test_robustness(void)
{
    static unsigned picture[4 * 4];
    struct nk_command_buffer *b;
    struct nk_image img;
    int i, called = 0;
    static const float nothing[] = {5, 5};

    for (i = 0; i < 16; ++i)
        picture[i] = i % 4 < 2 ? 0xFFFF0000u : 0xFF0000FFu;
    memset(&img, 0, sizeof(img));
    b = paper();
    nk_draw_image(b, nk_rect(0, 0, 20, 20), &img, white); /* NULL */
    img.handle.ptr = picture;
    nk_draw_image(b, nk_rect(0, 0, 20, 20), &img, white); /* 0 x 0 */
    img = nk_subimage_ptr(picture, 4, 4, nk_rect(0, 0, 2, 4));
    nk_draw_image(b, nk_rect(0, 0, 0, 20), &img, white);
    nk_draw_image(b, nk_rect(30, 30, 20, 20), &img, white);
    img = nk_subimage_ptr(picture, 4, 4, nk_rect(0, 0, 4, 4));
    nk_draw_image(b, nk_rect(60, 30, 40, 40), &img, nk_rgba(255,255,255,128));
    show();
    CHECK(pixel(5, 5) == 0xFF000000u);
    CHECK(pixel(30, 30) == 0xFFFF0000u && pixel(49, 49) == 0xFFFF0000u);
    CHECK(pixel(50, 40) == 0xFF000000u);
    CHECK(near_to(pixel(65, 50), 128, 0, 0, 2) && near_to(pixel(95, 50), 0, 0, 128, 2));

    b = paper();
    {
        /* zero sizes, which Neuklear would filter: write them directly */
        struct nk_command_circle_filled *c = (struct nk_command_circle_filled*)
            nk_command_buffer_push(b, NK_COMMAND_CIRCLE_FILLED, sizeof(*c));
        struct nk_command_rect *r;
        struct nk_command_circle *o;
        c->x = c->y = 5; c->w = 0; c->h = 9; c->color = white;
        r = (struct nk_command_rect*)nk_command_buffer_push(b,
            NK_COMMAND_RECT, sizeof(*r));
        r->x = r->y = 5; r->w = 9; r->h = 0; r->color = white;
        r->line_thickness = 1; r->rounding = 4;
        o = (struct nk_command_circle*)nk_command_buffer_push(b,
            NK_COMMAND_CIRCLE, sizeof(*o));
        o->x = o->y = 5; o->w = 0; o->h = 0; o->color = white;
        o->line_thickness = 1;
    }
    nk_stroke_arc(b, 50, 50, 0, 0, 0, 1, white);
    nk_stroke_arc(b, 50, 50, 5, (float)sqrt(-1.0), 0, 1, white);
    nk_stroke_polygon(b, nothing, 0, 1, white);
    nk_push_custom(b, nk_rect(10, 10, 10, 10), spoil, nk_handle_ptr(&called));
    nk_draw_text(b, nk_rect(0, 60, 100, 20), "a\xFF\xE2\x82", 4, nk.style.font,
        back, white);
    nk_fill_rect(b, nk_rect(80, 80, 10, 10), 0, white);
    show();
    CHECK(called == 1);
    CHECK(pixel(15, 15) == 0xFF00FF00u);
    CHECK(pixel(85, 85) == 0xFFFFFFFFu && pixel(79, 79) == 0xFF000000u);
    CHECK(cairo_scaled_font_status(cairo->font) == CAIRO_STATUS_SUCCESS);
}

static int same_frame(void)
{
    nk_fill_rect(paper(), nk_rect(3, 3, 9, 9), 0, white);
    return show();
}
static void test_skipping(void)
{
    CHECK(same_frame() == 1);
    CHECK(same_frame() == 0);
    CHECK(same_frame() == 0);
    nk_cairo_damage(cairo);
    CHECK(same_frame() == 1);
    CHECK(same_frame() == 0);
    back = nk_rgb(0, 0, 255); /* seen with the next drawn frame */
    CHECK(same_frame() == 0);
    nk_cairo_damage(cairo);
    CHECK(same_frame() == 1 && pixel(50, 50) == 0xFF0000FFu);
    back = nk_rgb(0, 0, 0);
    nk_fill_rect(paper(), nk_rect(3, 3, 9, 10), 0, white);
    CHECK(show() == 1);
    CHECK(same_frame() == 1);
}

static void test_font(void)
{
    const struct nk_user_font *f = nk_cairo_default_font(cairo);
    static const char words[] = "\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD1\x96\xD1\x82 AVA";
    const int len = (int)sizeof(words) - 1;
    float w = f->width(f->userdata, f->height, words, len), sum = 0;
    int i, x, y, right = 0;
    for (i = 0; i < len;) {
        nk_rune r;
        const int n = nk_utf_decode(words + i, &r, len - i);
        sum += f->width(f->userdata, f->height, words + i, n);
        i += n;
    }
    CHECK(fabs(w - sum) < 0.01);
    CHECK(f->width(f->userdata, f->height, words, 0) == 0);
    CHECK(f->width(f->userdata, f->height, words, 1) == 0); /* half a letter */
    nk_draw_text(paper(), nk_rect(5, 20, 110, 30), words, len, f, back, white);
    show();
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x)
        if (pixel(x, y) != 0xFF000000u) {
            if (x > right) right = x;
            if (y < 20 || y > 20 + f->height) { CHECK(!"text height"); return; }
        }
    printf("  text: %.2f wide, ink ends at %d\n", w, right - 5);
    CHECK(right - 5 <= w + 1 && right - 5 >= w - 4);
}

static void test_failures(const char *font)
{
    cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 9, 9);
    int w = 7, h = 7;
    CHECK(!nk_cairo_init(&back, "/does/not/exist.ttf", 0, s));
    CHECK(!nk_cairo_init(&back, __FILE__, 0, s));
    CHECK(cairo_surface_get_reference_count(s) == 1); /* still ours */
    cairo_surface_destroy(s);
    CHECK(!nk_cairo_init(&back, font, 0, 0));
    nk_cairo_free(0);
    nk_cairo_damage(0);
    CHECK(!nk_cairo_default_font(0) && !nk_cairo_surface(0));
    CHECK(!nk_cairo_render(0, &nk));
    nk_xcb_free(0);
    nk_xcb_render(0);
    nk_xcb_size(0, &w, &h);
    CHECK(w == 0 && h == 0 && !nk_xcb_create_cairo_surface(0));
    CHECK(nk_xcb_handle_event(0, 0) == NK_XCB_EVENT_STOP);
}

int main(int argc, char **argv)
{
    const char *font = argc > 2 ? argv[2] : 0;
    int i;
    for (i = 0; i < 2; ++i) {
        if (i && !font) break;
        printf("%s\n", i ? font : "default font");
        start(W, H, i ? font : 0);
        plain_window();
        test_skipping();
        test_shapes();
        test_robustness();
        test_font();
        test_failures(font);
        stop();
    }
    if (argc > 1) {
        char path[512];
        back = nk_rgb(30, 30, 30);
        start(1300, 700, font);
        for (i = 0; i < 3; ++i) {
            overview(&nk);
            canvas(&nk);
            if (nk_window_find(&nk, "Canvas"))
                nk_window_set_position(&nk, "Canvas", nk_vec2(430, 10));
            CHECK(nk_cairo_render(cairo, &nk) || i);
            nk_clear(&nk);
        }
        sprintf(path, "%.400s/cairo.png", argv[1]);
        CHECK(!cairo_surface_write_to_png(
            (cairo_surface_t*)nk_cairo_surface(cairo), path));
        stop();
    }
    cairo_debug_reset_static_data();
    FcFini(); /* caches of fontconfig would look like leaks */
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
