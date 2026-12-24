/*
 * Test of the GDI+ header for Windows. Its window is never shown, what it draws is read
 * from the picture in memory.
 *
 * cl /W4 /fsanitize=address debug\test_gdip.c user32.lib gdiplus.lib shlwapi.lib
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#define COBJMACROS
#include <windows.h>
#include <stdio.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"
#define NK_GDIP_IMPLEMENTATION
#include "../src/system/windows/neuklear_gdip.h"

GpStatus WINGDIPAPI GdipBitmapGetPixel(GpBitmap *bitmap, INT x, INT y, ARGB *color);

static int checks, failures;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#include "backends/gradient.h"

static unsigned long
pixel(void *target, int x, int y)
{
    ARGB c = 0;
    GdipBitmapGetPixel((GpBitmap*)target, x, y, &c);
    return c & 0xffffff;
}

int main(void)
{
    HWND window = CreateWindowW(L"STATIC", L"", WS_POPUP, 0, 0, 200, 200, 0, 0, 0, 0);
    struct nk_context *ctx = nk_gdip_init(window, 200, 200);
    GdipFont *font = nk_gdipfont_create("Arial", 12);
    int smooth;
    nk_gdip_set_font(font);
    for (smooth = 0; smooth < 2; ++smooth) {
        gradient_draw(ctx);
        nk_gdip_render(smooth ? NK_ANTI_ALIASING_ON : NK_ANTI_ALIASING_OFF, nk_rgb(0, 0, 0));
        gradient_check(gdip.bitmap);
        picker_draw(ctx);
        nk_gdip_render(NK_ANTI_ALIASING_ON, nk_rgb(0, 0, 0));
        picker_check(gdip.bitmap);
    }
    nk_gdipfont_del(font);
    nk_gdip_shutdown();
    DestroyWindow(window);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
