/*
 * Tests of the keyboard in a window of neuklear_system.h on Windows: the messages
 * that Windows sends have to arrive as the right keys. On Linux
 * example/platforms/software/tests/window_check.sh does the same.
 *
 *     cl /Zi /fsanitize=address debug\test_window_keys.c
 *
 * The window is on a desktop of its own that is never shown.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#include "../neuklear.h"
#include "../src/system/neuklear_system.h"
#include "hidden_desktop.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

static struct nk_system *p;
static const struct nk_input *in;

static void
frame(void)
{
    CHECK(nk_system_begin_frame(p));
    nk_system_end_frame(p, nk_rgb(0, 0, 0));
}

static void
send(UINT message, WPARAM key, unsigned int code, int second)
{
    const int up = message == WM_KEYUP || message == WM_SYSKEYUP;
    PostMessageW(p->window, message, key, (LPARAM)(1u | code << 16 |
        (second ? 1u << 24 : 0u) | (up ? 3u << 30 : 0u)));
}

/* Down and up again, nothing else may be touched. */
static void
check_key(WPARAM key, unsigned int code, int second, enum nk_scans wanted)
{
    int i;
    send(WM_KEYDOWN, key, code, second);
    nk_system_begin_frame(p);
    for (i = 1; i < NK_SCAN_MAX; ++i)
        CHECK(nk_input_is_scan_down(in, (enum nk_scans)i) == (i == (int)wanted));
    CHECK(nk_input_is_scan_pressed(in, wanted));
    nk_system_end_frame(p, nk_rgb(0, 0, 0));
    send(WM_KEYUP, key, code, second);
    nk_system_begin_frame(p);
    CHECK(!nk_input_is_scan_down(in, wanted));
    CHECK(nk_input_is_scan_released(in, wanted));
    nk_system_end_frame(p, nk_rgb(0, 0, 0));
}

static void
test_places(void)
{
    check_key('W', 0x11, 0, NK_SCAN_W);
    check_key('Z', 0x11, 0, NK_SCAN_W); /* the French layout */
    check_key('A', 0x1E, 0, NK_SCAN_A);
    check_key('S', 0x1F, 0, NK_SCAN_S);
    check_key('D', 0x20, 0, NK_SCAN_D);
    check_key('1', 0x02, 0, NK_SCAN_1);
    check_key('0', 0x0B, 0, NK_SCAN_0);
    check_key(VK_SPACE, 0x39, 0, NK_SCAN_SPACE);
    check_key(VK_F12, 0x58, 0, NK_SCAN_F12);
    check_key(VK_UP, 0x48, 1, NK_SCAN_UP);
    check_key(VK_NUMPAD8, 0x48, 0, NK_SCAN_PAD_8);
    check_key(VK_RETURN, 0x1C, 0, NK_SCAN_ENTER);
    check_key(VK_RETURN, 0x1C, 1, NK_SCAN_PAD_ENTER);
    check_key(VK_CONTROL, 0x1D, 0, NK_SCAN_LEFT_CTRL);
    check_key(VK_CONTROL, 0x1D, 1, NK_SCAN_RIGHT_CTRL);
    check_key(VK_SHIFT, 0x36, 0, NK_SCAN_RIGHT_SHIFT);
    check_key(VK_UP, 0, 0, NK_SCAN_UP); /* a program that gives no code */
}

static void
test_holding(void)
{
    /* repeats while it is held */
    send(WM_KEYDOWN, 'W', 0x11, 0);
    frame();
    send(WM_KEYDOWN, 'W', 0x11, 0);
    nk_system_begin_frame(p);
    CHECK(nk_input_is_scan_down(in, NK_SCAN_W));
    CHECK(!nk_input_is_scan_pressed(in, NK_SCAN_W));
    nk_system_end_frame(p, nk_rgb(0, 0, 0));

    /* walking slantwise, then somebody else gets the keyboard */
    send(WM_KEYDOWN, 'D', 0x20, 0);
    frame();
    CHECK(nk_input_is_scan_down(in, NK_SCAN_W) &&
        nk_input_is_scan_down(in, NK_SCAN_D));
    SendMessageW(p->window, WM_KILLFOCUS, 0, 0);
    CHECK(!nk_input_is_scan_down(in, NK_SCAN_W) &&
        !nk_input_is_scan_down(in, NK_SCAN_D));
    frame();

    /* two Shift keys, one report */
    send(WM_KEYDOWN, VK_SHIFT, 0x2A, 0);
    send(WM_KEYDOWN, VK_SHIFT, 0x36, 0);
    frame();
    CHECK(nk_input_is_scan_down(in, NK_SCAN_LEFT_SHIFT) &&
        nk_input_is_scan_down(in, NK_SCAN_RIGHT_SHIFT));
    send(WM_KEYUP, VK_SHIFT, 0x36, 0);
    frame();
    CHECK(!nk_input_is_scan_down(in, NK_SCAN_LEFT_SHIFT) &&
        !nk_input_is_scan_down(in, NK_SCAN_RIGHT_SHIFT));
}

/* What is written on the keys, in every layout this computer has. */
static void
test_names(void)
{
    HKL layouts[32];
    const int count = GetKeyboardLayoutList(32, layouts);
    int i;
    for (i = 0; i < count; ++i) {
        const nk_rune w = nkp_key_character(NK_SCAN_W, layouts[i]);
        switch ((UINT_PTR)layouts[i] & 0xFFFF) {
        case 0x0409: CHECK(w == 'W'); break; /* US */
        case 0x0422: CHECK(w == 0x426); break; /* Ukrainian */
        case 0x040C: CHECK(w == 'Z'); break; /* French */
        default: CHECK(w != 0); break;
        }
        printf("  layout %04X: U+%04X\n",
            (unsigned int)((UINT_PTR)layouts[i] & 0xFFFF), (unsigned int)w);
    }
    CHECK(nk_system_key_name(p, NK_SCAN_W)[0] != 0);
    CHECK(!strcmp(nk_system_key_name(p, NK_SCAN_SPACE), "Space"));
    CHECK(!strcmp(nk_system_key_name(p, NK_SCAN_PAD_8), "Num 8"));
    CHECK(!nk_system_key_name(p, NK_SCAN_NONE)[0]);

    /* a hotkey goes by the letter, not by the place */
    send(WM_KEYDOWN, 'Z', 0x11, 0);
    frame();
    CHECK(in->keyboard.letters[NK_SCAN_W] == NK_SCAN_Z);
    send(WM_KEYUP, 'Z', 0x11, 0);
    frame();
}

int main(void)
{
    if (!is_hidden()) return run_hidden();
    p = nk_system_open("keys", 200, 100);
    if (!p) {
        printf("no window\n");
        return EXIT_FAILURE;
    }
    in = &nk_system_context(p)->input;
    frame();
    test_places();
    test_holding();
    test_names();
    nk_system_close(p);
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
