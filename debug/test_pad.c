/*
 * Tests of the gamepad on Windows and Linux, with a pretended one instead of a real
 * one: what the system tells has to arrive as the right buttons.
 *
 *     cl /Zi /fsanitize=address debug\test_pad.c
 *     cc -g -fsanitize=address,undefined debug/test_pad.c -lm -lX11 -lXext
 */
#define _CRT_SECURE_NO_WARNINGS
#ifndef _WIN32
#define _GNU_SOURCE
#endif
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

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

static struct nk_context context;
static struct nkp_pad pad;

/* Only this button is down, or none. */
static void
expect(enum nk_pads wanted, int line)
{
    int i;
    for (i = 1; i < NK_PAD_MAX; ++i) {
        ++checks;
        if (nk_input_is_pad_down(&context.input, (enum nk_pads)i) == (i == (int)wanted))
            continue;
        ++failures;
        printf("  FAILED line %d: button %d\n", line, i);
    }
}
#define EXPECT(button) expect(button, __LINE__)

static void
read_pad(int is_active)
{
    nk_input_begin(&context);
    nkp_pad_read(&pad, &context, is_active);
    nk_input_end(&context);
}

static float
stick(int right, int axis)
{
    const struct nk_vec2 v = context.input.pad.sticks[right];
    return axis ? v.y : v.x;
}
#define CLOSE(a, b) ((a) > (b) - 0.01f && (a) < (b) + 0.01f)

#if defined(_WIN32)
static struct nkp_xinput_state now;
static int is_plugged, questions;

static DWORD WINAPI
pretended(DWORD number, struct nkp_xinput_state *state)
{
    ++questions;
    if (number != 1 || !is_plugged) return ERROR_DEVICE_NOT_CONNECTED;
    *state = now;
    return ERROR_SUCCESS;
}

static void
test_pad(void)
{
    static const struct { WORD bit; enum nk_pads key; } buttons[] = {
        {0x1000, NK_PAD_SOUTH}, {0x2000, NK_PAD_EAST}, {0x4000, NK_PAD_WEST},
        {0x8000, NK_PAD_NORTH}, {0x0001, NK_PAD_UP}, {0x0008, NK_PAD_RIGHT},
        {0x0100, NK_PAD_LEFT_SHOULDER}, {0x0010, NK_PAD_START}
    };
    size_t i;
    nkp_pad_load(&pad); /* the real library, whether there is a gamepad or not */
    CHECK(pad.loaded && pad.get);
    pad.get = pretended;
    read_pad(1);
    CHECK(questions == 4 && !pad.connected);
    read_pad(1); /* does not ask again so soon */
    CHECK(questions == 4);
    is_plugged = 1;
    pad.next_search = 0;
    for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i) {
        now.buttons = buttons[i].bit;
        read_pad(1);
        EXPECT(buttons[i].key);
        CHECK(nk_input_is_pad_pressed(&context.input, buttons[i].key));
    }
    read_pad(0); /* another program has the keyboard */
    EXPECT(NK_PAD_NONE);
    now.buttons = 0;
    now.right_trigger = 200;
    now.left_y = 32767;  /* up */
    now.right_x = 3000;  /* at rest */
    read_pad(1);
    EXPECT(NK_PAD_RIGHT_TRIGGER);
    CHECK(CLOSE(stick(0, 1), -1) && CLOSE(stick(0, 0), 0) && stick(1, 0) == 0);
    is_plugged = 0;
    read_pad(1);
    EXPECT(NK_PAD_NONE);
    CHECK(stick(0, 1) == 0);
}
#else
static int feed;

static void
send(unsigned int type, unsigned int code, int value)
{
    struct input_event e;
    memset(&e, 0, sizeof(e));
    e.type = (unsigned short)type;
    e.code = (unsigned short)code;
    e.value = value;
    CHECK(write(feed, &e, sizeof(e)) == (ssize_t)sizeof(e));
}

static void
test_pad(void)
{
    static const struct { unsigned int code; enum nk_pads key; } buttons[] = {
        {BTN_SOUTH, NK_PAD_SOUTH}, {BTN_EAST, NK_PAD_EAST},
        {BTN_WEST, NK_PAD_WEST}, {BTN_NORTH, NK_PAD_NORTH},
        {BTN_DPAD_LEFT, NK_PAD_LEFT}, {BTN_TR, NK_PAD_RIGHT_SHOULDER},
        {BTN_START, NK_PAD_START}
    };
    size_t i;
    int ends[2], axis;
    read_pad(1); /* looks for a real one */
    nkp_pad_close(&pad);
    CHECK(!pipe2(ends, O_NONBLOCK));
    feed = ends[1];
    pad.is_open = 1;
    pad.file = ends[0];
    for (axis = ABS_X; axis <= ABS_RZ; ++axis) {
        pad.axes[axis].min = (axis == ABS_Z || axis == ABS_RZ) ? 0 : -32768;
        pad.axes[axis].max = (axis == ABS_Z || axis == ABS_RZ) ? 255 : 32767;
    }
    pad.axes[ABS_HAT0X].min = pad.axes[ABS_HAT0Y].min = -1;
    pad.axes[ABS_HAT0X].max = pad.axes[ABS_HAT0Y].max = 1;
    for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i) {
        send(EV_KEY, buttons[i].code, 1);
        read_pad(1);
        EXPECT(buttons[i].key);
        CHECK(nk_input_is_pad_pressed(&context.input, buttons[i].key));
        send(EV_KEY, buttons[i].code, 0);
        read_pad(1);
        EXPECT(NK_PAD_NONE);
    }
    pad.swapped = 1; /* an Xbox gamepad */
    send(EV_KEY, BTN_NORTH, 1);
    read_pad(1);
    EXPECT(NK_PAD_WEST);
    read_pad(0); /* another program has the keyboard */
    EXPECT(NK_PAD_NONE);
    send(EV_KEY, BTN_NORTH, 0);
    send(EV_ABS, ABS_HAT0Y, -1);
    read_pad(1);
    EXPECT(NK_PAD_UP);
    send(EV_ABS, ABS_HAT0Y, 0);
    send(EV_ABS, ABS_RZ, 200);
    send(EV_ABS, ABS_Y, -32768);
    send(EV_ABS, ABS_RX, 3000);
    read_pad(1);
    EXPECT(NK_PAD_RIGHT_TRIGGER);
    CHECK(CLOSE(stick(0, 1), -1) && CLOSE(stick(0, 0), 0) && stick(1, 0) == 0);
    /* pressed and released between two frames */
    send(EV_KEY, BTN_SOUTH, 1);
    send(EV_KEY, BTN_SOUTH, 0);
    read_pad(1);
    CHECK(nk_input_is_pad_pressed(&context.input, NK_PAD_SOUTH));
    /* pulled out */
    dup2(open("/", O_RDONLY), pad.file);
    read_pad(1);
    EXPECT(NK_PAD_NONE);
    CHECK(!pad.is_open);
}
#endif

int main(void)
{
    struct nk_user_font font;
    memset(&font, 0, sizeof(font));
    CHECK(nk_init_default(&context, &font));
    test_pad();
    nkp_pad_close(&pad);
    nk_free(&context);
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
