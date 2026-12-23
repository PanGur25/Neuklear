/*
 * neuklear_system_pad.h - what the gamepads of all systems have in common, a part
 * of the files for each system.
 */

/* How often a gamepad that was plugged in later is looked for, in seconds. */
#define NKP_PAD_SEARCH 2.0

static void
nkp_pad_release(struct nk_context *ctx)
{
    int i;
    for (i = 1; i < NK_PAD_MAX; ++i) nk_input_pad(ctx, (enum nk_pads)i, 0);
    nk_input_pad_stick(ctx, 0, 0, 0);
    nk_input_pad_stick(ctx, 1, 0, 0);
}

/* A stick at rest is never quite in the middle. x and y go from -1 to 1. */
static void
nkp_pad_stick(struct nk_context *ctx, int right, float x, float y)
{
    const float rest = 0.2f;
    const float length = (float)sqrt((double)(x * x + y * y));
    const float part = length > rest ? (length - rest) / (1 - rest) / length : 0;
    nk_input_pad_stick(ctx, right, x * part, y * part);
}
