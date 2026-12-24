/*
 * Test of the Xlib header: gradients, and the keys that Xlib and Xlib with OpenGL share.
 * It needs an X server, but no window manager: nothing is shown, the events are made
 * here.
 *
 * cc -g -fsanitize=address,undefined debug/test_xlib.c -lX11 -lm
 * xvfb-run -s "-screen 0 640x480x24" ./a.out
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"
#define NK_XLIB_IMPLEMENTATION
#include "../src/system/linux/neuklear_xlib.h"

static int checks, failures;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#include "backends/gradient.h"

static unsigned long
pixel(void *target, int x, int y)
{
    XImage *image = XGetImage(xlib.dpy, *(Pixmap*)target, x, y, 1, 1, AllPlanes, ZPixmap);
    const unsigned long c = image ? XGetPixel(image, 0, 0) & 0xffffff : 0;
    if (image) XDestroyImage(image);
    return c;
}

static void
key(Window window, int type, KeySym symbol, unsigned int state)
{
    XEvent e;
    memset(&e, 0, sizeof(e));
    e.xkey.type = type;
    e.xkey.display = xlib.dpy;
    e.xkey.window = window;
    e.xkey.state = state;
    e.xkey.keycode = XKeysymToKeycode(xlib.dpy, symbol);
    CHECK(nk_xlib_handle_event(xlib.dpy, DefaultScreen(xlib.dpy), window, &e));
}

/* Every key arrives as a press and as a release. */
static void
test_keys(struct nk_context *ctx, Window window)
{
    static const struct { KeySym symbol; unsigned int state; enum nk_keys key; } keys[] = {
        {XK_Shift_L, 0, NK_KEY_SHIFT}, {XK_Control_L, 0, NK_KEY_CTRL},
        {XK_Return, 0, NK_KEY_ENTER}, {XK_Up, 0, NK_KEY_UP}, {XK_Down, 0, NK_KEY_DOWN},
        {XK_Left, 0, NK_KEY_LEFT}, {XK_Right, 0, NK_KEY_RIGHT},
        {XK_Left, ControlMask, NK_KEY_TEXT_WORD_LEFT},
        {XK_Right, ControlMask, NK_KEY_TEXT_WORD_RIGHT},
        {XK_Home, 0, NK_KEY_TEXT_START}, {XK_Home, 0, NK_KEY_SCROLL_START},
        {XK_End, 0, NK_KEY_TEXT_END}, {XK_End, 0, NK_KEY_SCROLL_END},
        {XK_F1, 0, NK_KEY_F1}, {XK_F12, 0, NK_KEY_F12},
        {XK_a, ControlMask, NK_KEY_TEXT_SELECT_ALL}, {XK_c, ControlMask, NK_KEY_COPY},
        {XK_v, ControlMask, NK_KEY_PASTE}, {XK_x, ControlMask, NK_KEY_CUT},
        {XK_z, ControlMask, NK_KEY_TEXT_UNDO}, {XK_r, ControlMask, NK_KEY_TEXT_REDO},
        {XK_b, ControlMask, NK_KEY_TEXT_LINE_START}, {XK_e, ControlMask, NK_KEY_TEXT_LINE_END}
    };
    int i, k, down;
    for (i = 0; i < (int)(sizeof(keys)/sizeof(keys[0])); ++i) {
        nk_input_begin(ctx);
        key(window, KeyPress, keys[i].symbol, keys[i].state);
        nk_input_end(ctx);
        CHECK(nk_input_is_key_pressed(&ctx->input, keys[i].key));
        CHECK(ctx->input.keyboard.text_len == 0);
        nk_input_begin(ctx);
        key(window, KeyRelease, keys[i].symbol, keys[i].state);
        nk_input_end(ctx);
        for (k = down = 0; k < NK_KEY_MAX; ++k) down += ctx->input.keyboard.keys[k].down;
        CHECK(!down);
    }
    /* Ctrl is let go before the arrow */
    nk_input_begin(ctx);
    key(window, KeyPress, XK_Left, ControlMask);
    key(window, KeyRelease, XK_Left, 0);
    nk_input_end(ctx);
    CHECK(!ctx->input.keyboard.keys[NK_KEY_TEXT_WORD_LEFT].down);
    CHECK(!nk_input_is_key_pressed(&ctx->input, NK_KEY_LEFT));

    nk_input_begin(ctx);
    key(window, KeyPress, XK_a, 0);
    key(window, KeyPress, XK_a, ShiftMask);
    nk_input_end(ctx);
    CHECK(ctx->input.keyboard.text_len == 2 && !memcmp(ctx->input.keyboard.text, "aA", 2));
}

int main(void)
{
    Display *dpy = XOpenDisplay(0);
    struct nk_context *ctx;
    Window window;
    Pixmap shown;
    XFont *font;
    if (!dpy) {
        puts("no X server");
        return 1;
    }
    window = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), 0, 0, 200, 200, 0, 0, 0);
    shown = XCreatePixmap(dpy, window, 200, 200, (unsigned int)DefaultDepth(dpy, DefaultScreen(dpy)));
    font = nk_xfont_create(dpy, "fixed");
    ctx = font ? nk_xlib_init(font, dpy, DefaultScreen(dpy), window, 200, 200) : 0;
    CHECK(ctx != 0);
    if (ctx) {
        test_keys(ctx, window);
        gradient_draw(ctx);
        nk_xlib_render(shown, nk_rgb(0, 0, 0));
        gradient_check(&shown);
        picker_draw(ctx);
        nk_xlib_render(shown, nk_rgb(0, 0, 0));
        picker_check(&shown);
        nk_xlib_shutdown();
    }
    if (font) nk_xfont_del(dpy, font);
    XFreePixmap(dpy, shown);
    XDestroyWindow(dpy, window);
    XCloseDisplay(dpy);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
