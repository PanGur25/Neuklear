/*
 * Test of the GDI headers for Windows. It draws into a picture in memory, no window is
 * opened. With NK_TEST_GDI_MULTI it takes neuklear_gdi_multi.h and two interfaces.
 *
 * cl /W4 /fsanitize=address debug\test_gdi.c user32.lib gdi32.lib msimg32.lib
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <windows.h>
#include <stdio.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"
#define NK_GDI_IMPLEMENTATION
#ifdef NK_TEST_GDI_MULTI
#include "../src/system/windows/neuklear_gdi_multi.h"
#else
#include "../src/system/windows/neuklear_gdi.h"
#endif

static int checks, failures;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#include "backends/gradient.h"

enum { SIZE_X = 200, SIZE_Y = 200 };

/* An interface and the picture that stands for its window. */
struct sheet {
    HDC dc;
    HBITMAP bitmap;
    struct nk_context *ctx;
#ifdef NK_TEST_GDI_MULTI
    nk_gdi_ctx gdi;
#endif
};

static void
sheet_open(struct sheet *s, GdiFont *font)
{
    HDC screen = GetDC(0);
    s->dc = CreateCompatibleDC(screen);
    s->bitmap = CreateCompatibleBitmap(screen, SIZE_X, SIZE_Y);
    SelectObject(s->dc, s->bitmap);
    ReleaseDC(0, screen);
#ifdef NK_TEST_GDI_MULTI
    s->ctx = nk_gdi_init(&s->gdi, font, s->dc, SIZE_X, SIZE_Y);
#else
    s->ctx = nk_gdi_init(font, s->dc, SIZE_X, SIZE_Y);
#endif
}

static void
sheet_key(struct sheet *s, UINT message, WPARAM key)
{
    /* the highest bit tells Windows programs that the key was let go */
    const LPARAM more = message == WM_KEYUP ? (LPARAM)0xC0000001u : 1;
#ifdef NK_TEST_GDI_MULTI
    nk_gdi_handle_event(s->gdi, 0, message, key, more);
#else
    nk_gdi_handle_event(0, message, key, more);
#endif
}

static void
sheet_show(struct sheet *s)
{
#ifdef NK_TEST_GDI_MULTI
    nk_gdi_render(s->gdi, nk_rgb(0, 0, 0));
#else
    nk_gdi_render(nk_rgb(0, 0, 0));
#endif
}

static void
sheet_close(struct sheet *s)
{
#ifdef NK_TEST_GDI_MULTI
    nk_gdi_shutdown(s->gdi);
#else
    nk_gdi_shutdown();
#endif
    DeleteDC(s->dc);
    DeleteObject(s->bitmap);
}

static int
lit(struct sheet *s, int x, int y)
{
    return GetPixel(s->dc, x, y) != RGB(0, 0, 0);
}

/* Every key arrives as a press and as a release. */
static void
test_keys(struct sheet *s)
{
    static const struct { WPARAM code; enum nk_keys key; } keys[] = {
        {VK_UP, NK_KEY_UP}, {VK_DOWN, NK_KEY_DOWN}, {VK_LEFT, NK_KEY_LEFT},
        {VK_RIGHT, NK_KEY_RIGHT}, {VK_RETURN, NK_KEY_ENTER}, {VK_DELETE, NK_KEY_DEL},
        {VK_SHIFT, NK_KEY_SHIFT}, {VK_CONTROL, NK_KEY_CTRL}
    };
    int i;
    for (i = 0; i < (int)(sizeof keys / sizeof keys[0]); ++i) {
        nk_input_begin(s->ctx);
        sheet_key(s, WM_KEYDOWN, keys[i].code);
        nk_input_end(s->ctx);
        CHECK(nk_input_is_key_pressed(&s->ctx->input, keys[i].key));
        nk_input_begin(s->ctx);
        sheet_key(s, WM_KEYUP, keys[i].code);
        nk_input_end(s->ctx);
        CHECK(!nk_input_is_key_down(&s->ctx->input, keys[i].key));
    }
}

static void
test_shapes(struct sheet *s)
{
    const struct nk_color white = {255, 255, 255, 255};
    s->ctx->style.window.fixed_background = nk_style_item_color(nk_rgb(0, 0, 0));
    if (nk_begin(s->ctx, "shapes", nk_rect(0, 0, SIZE_X, SIZE_Y), NK_WINDOW_NO_SCROLLBAR)) {
        struct nk_command_buffer *out = nk_window_get_canvas(s->ctx);
        nk_push_scissor(out, nk_rect(0, 0, SIZE_X, SIZE_Y));
        /* something below, a circle must not cover it */
        nk_fill_rect(out, nk_rect(45, 45, 10, 10), 0, white);
        nk_stroke_circle(out, nk_rect(10, 10, 80, 80), 2, white);
        nk_fill_circle(out, nk_rect(110, 10, 80, 80), white);
        nk_fill_arc(out, 50, 150, 40, 0, 3.14159265f / 2, white);
        nk_stroke_arc(out, 150, 150, 40, 0, 3.14159265f / 2, 2, white);
    }
    nk_end(s->ctx);
    sheet_show(s);
    CHECK(lit(s, 50, 50));                      /* seen through the empty circle */
    CHECK(!lit(s, 30, 50) && !lit(s, 70, 50));  /* which is empty */
    CHECK(lit(s, 10, 50) || lit(s, 11, 50));    /* and has an outline */
    CHECK(lit(s, 150, 50) && !lit(s, 112, 12));
    /* the sector is a quarter, not less and not more */
    CHECK(lit(s, 60, 160) || lit(s, 60, 140));
    CHECK(!lit(s, 40, 160) && !lit(s, 40, 140));
    {   int x, y, arc = 0;
        for (y = 105; y < 198; ++y)
            for (x = 105; x < 198; ++x) arc += lit(s, x, y);
        CHECK(arc > 40); }
}

static unsigned long
pixel(void *target, int x, int y)
{
    const COLORREF c = GetPixel(((struct sheet*)target)->dc, x, y);
    return (unsigned long)GetRValue(c) << 16 | (unsigned long)GetGValue(c) << 8 | GetBValue(c);
}

int main(void)
{
    struct sheet one;
    GdiFont *font = nk_gdifont_create("Arial", 14);
    sheet_open(&one, font);
    test_keys(&one);
    test_shapes(&one);
    gradient_draw(one.ctx);
    sheet_show(&one);
    gradient_check(&one);
    picker_draw(one.ctx);
    sheet_show(&one);
    picker_check(&one);
#ifdef NK_TEST_GDI_MULTI
    {   struct sheet two;
        sheet_open(&two, font);
        nk_input_begin(two.ctx);
        sheet_key(&two, WM_KEYDOWN, VK_DOWN);
        nk_input_end(two.ctx);
        CHECK(nk_input_is_key_down(&two.ctx->input, NK_KEY_DOWN));
        CHECK(!nk_input_is_key_down(&one.ctx->input, NK_KEY_DOWN));
        test_shapes(&two);
        sheet_close(&two); }
#endif
    sheet_close(&one);
    nk_gdifont_del(font);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
