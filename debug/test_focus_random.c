/*
 * Keys, buttons of a gamepad and the mouse at random over everything the overview
 * shows: nothing may crash, and no element may lose what belongs to it.
 *
 *     cl /Zi /fsanitize=address debug\test_focus_random.c
 *     cc -g -fsanitize=address,undefined debug/test_focus_random.c -lm
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <limits.h>
#include <time.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

#include "../example/common/overview.c"

static unsigned int seed = 1;

static int
chance(int n)
{
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) % (unsigned int)n);
}

static float
text_width(nk_handle handle, float height, const char *text, int length)
{
    (void)handle; (void)height; (void)text;
    return 7.0f * (float)length;
}

int main(void)
{
    static const enum nk_keys keys[] = {NK_KEY_TAB, NK_KEY_TAB, NK_KEY_TAB,
        NK_KEY_DOWN, NK_KEY_DOWN, NK_KEY_DOWN, NK_KEY_UP, NK_KEY_LEFT, NK_KEY_RIGHT,
        NK_KEY_ENTER, NK_KEY_ENTER, NK_KEY_TEXT_RESET_MODE, NK_KEY_F10, NK_KEY_DEL,
        NK_KEY_SHIFT, NK_KEY_CTRL, NK_KEY_BACKSPACE, NK_KEY_TEXT_SELECT_ALL};
    struct nk_context ctx;
    struct nk_user_font font;
    int turn, frame, shown = 0, typed = 0, popups = 0;
    memset(&font, 0, sizeof(font));
    font.height = 13;
    font.width = text_width;
    for (turn = 0; turn < 8; ++turn) {
        int x = 0, y = 0;
        if (!nk_init_default(&ctx, &font)) return EXIT_FAILURE;
        for (frame = 0; frame < 2500; ++frame) {
            const struct nk_window *win;
            int i;
            ctx.delta_time_seconds = 0.016f;
            nk_input_begin(&ctx);
            for (i = chance(3); i > 0; --i)
                nk_input_key(&ctx, keys[chance((int)(sizeof(keys) / sizeof(keys[0])))],
                    chance(2));
            if (!chance(3)) nk_input_scan(&ctx, NK_SCAN_SPACE, chance(2));
            if (!chance(3)) nk_input_pad(&ctx, (enum nk_pads)(1 +
                chance(NK_PAD_MAX - 1)), chance(2));
            if (!chance(9)) nk_input_pad_stick(&ctx, chance(2),
                (float)(chance(3) - 1), (float)(chance(3) - 1));
            if (!chance(5)) nk_input_char(&ctx, (char)('0' + chance(60)));
            if (turn % 2 && !chance(6)) {
                x = chance(500);
                y = chance(700);
                nk_input_motion(&ctx, x, y);
                nk_input_button(&ctx, (enum nk_buttons)chance(3), x, y, chance(2));
            }
            nk_input_end(&ctx);
            if (!chance(40)) { /* its own buttons close and minimize it */
                nk_window_show(&ctx, "Overview", NK_SHOWN);
                nk_window_collapse(&ctx, "Overview", NK_MAXIMIZED);
            }
            overview(&ctx);
            shown += nk_focus_is_shown(&ctx);
            typed += nk_wants_text_input(&ctx);
            for (win = ctx.begin; win; win = win->next) popups += win->popup.win != 0;
            nk_clear(&ctx);
        }
        nk_free(&ctx);
    }
    printf("frames with the frame shown: %d, with typing: %d, with a popup: %d\n",
        shown, typed, popups);
    /* it is no test if nothing happened */
    if (shown < 100 || typed < 100 || popups < 100) return EXIT_FAILURE;
    printf("ok\n");
    return EXIT_SUCCESS;
}
