/*
 * neuklear_system_cocoa_pad.h - the gamepad, a part of neuklear_system_cocoa.h.
 *
 * The framework GameController is loaded only if it is there, so nothing has to be
 * linked.
 */
#include <dlfcn.h>
#include "../../portable/neuklear_system_pad.h"

struct nkp_pad {
    int loaded;
    void *library;
};

static float
nkp_get_float(id object, const char *method)
{
    return object ? NKP_CALL(float, (id, SEL))(object, NKP_SEL(method)) : 0;
}

/* Some buttons are missing on older systems. */
static id
nkp_pad_part(id object, const char *method)
{
    if (!object || !NKP_CALL(BOOL, (id, SEL, SEL))(object,
        NKP_SEL("respondsToSelector:"), NKP_SEL(method))) return 0;
    return nkp_send(object, method);
}

static void
nkp_pad_send_stick(struct nk_context *ctx, int right, id stick)
{
    nkp_pad_stick(ctx, right, nkp_get_float(nkp_pad_part(stick, "xAxis"), "value"),
        -nkp_get_float(nkp_pad_part(stick, "yAxis"), "value"));
}

/* The first gamepad with two sticks. */
static id
nkp_pad_find(void)
{
    id list = nkp_send(NKP_CLASS("GCController"), "controllers");
    const long count = list ? nkp_get_long(list, "count") : 0;
    long i;
    for (i = 0; i < count; ++i) {
        id pad = nkp_pad_part(NKP_CALL(id, (id, SEL, unsigned long))(list,
            NKP_SEL("objectAtIndex:"), (unsigned long)i), "extendedGamepad");
        if (pad) return pad;
    }
    return 0;
}

static void
nkp_pad_read(struct nkp_pad *state, struct nk_context *ctx, int is_active)
{
    static const struct { const char *name; enum nk_pads key; } buttons[] = {
        {"buttonA", NK_PAD_SOUTH}, {"buttonB", NK_PAD_EAST},
        {"buttonX", NK_PAD_WEST}, {"buttonY", NK_PAD_NORTH},
        {"leftShoulder", NK_PAD_LEFT_SHOULDER},
        {"rightShoulder", NK_PAD_RIGHT_SHOULDER},
        {"leftTrigger", NK_PAD_LEFT_TRIGGER},
        {"rightTrigger", NK_PAD_RIGHT_TRIGGER},
        {"leftThumbstickButton", NK_PAD_LEFT_STICK},
        {"rightThumbstickButton", NK_PAD_RIGHT_STICK},
        {"buttonOptions", NK_PAD_BACK}, {"buttonMenu", NK_PAD_START}
    };
    static const struct { const char *name; enum nk_pads key; } cross[] = {
        {"up", NK_PAD_UP}, {"down", NK_PAD_DOWN},
        {"left", NK_PAD_LEFT}, {"right", NK_PAD_RIGHT}
    };
    id pad, part;
    size_t i;
    if (!state->loaded) {
        state->loaded = 1;
        state->library = dlopen("/System/Library/Frameworks/"
            "GameController.framework/GameController", RTLD_LAZY);
    }
    if (!state->library) return;
    pad = is_active ? nkp_pad_find() : 0;
    if (!pad) {
        nkp_pad_release(ctx);
        return;
    }
    for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i) {
        part = nkp_pad_part(pad, buttons[i].name);
        nk_input_pad(ctx, buttons[i].key, part && nkp_get_bool(part, "isPressed"));
    }
    for (i = 0; i < sizeof(cross) / sizeof(cross[0]); ++i) {
        part = nkp_pad_part(nkp_pad_part(pad, "dpad"), cross[i].name);
        nk_input_pad(ctx, cross[i].key, part && nkp_get_bool(part, "isPressed"));
    }
    nkp_pad_send_stick(ctx, 0, nkp_pad_part(pad, "leftThumbstick"));
    nkp_pad_send_stick(ctx, 1, nkp_pad_part(pad, "rightThumbstick"));
}
/* The framework stays loaded: classes cannot be taken away again. */
