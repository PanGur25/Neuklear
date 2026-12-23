#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                              GAMEPAD
 *
 * ===============================================================*/
NK_INTERN nk_bool
nk_pad_is_valid(enum nk_pads key)
{
    return key > NK_PAD_NONE && key < NK_PAD_MAX;
}
NK_API void
nk_input_pad(struct nk_context *ctx, enum nk_pads key, nk_bool down)
{
    struct nk_key *k;
    NK_ASSERT(ctx);
    if (!ctx || !nk_pad_is_valid(key)) return;
    k = &ctx->input.pad.keys[key];
    down = down ? nk_true : nk_false;
    if (k->down == down) return;
    k->down = down;
    k->clicked++;
}
NK_API void
nk_input_pad_stick(struct nk_context *ctx, int right, float x, float y)
{
    NK_ASSERT(ctx);
    if (!ctx) return;
    ctx->input.pad.sticks[right ? 1 : 0] =
        nk_vec2(NK_CLAMP(-1.0f, x, 1.0f), NK_CLAMP(-1.0f, y, 1.0f));
}
NK_API nk_bool
nk_input_is_pad_down(const struct nk_input *i, enum nk_pads key)
{
    if (!i || !nk_pad_is_valid(key)) return nk_false;
    return i->pad.keys[key].down;
}
NK_API nk_bool
nk_input_is_pad_pressed(const struct nk_input *i, enum nk_pads key)
{
    const struct nk_key *k;
    if (!i || !nk_pad_is_valid(key)) return nk_false;
    k = &i->pad.keys[key];
    return ((k->down && k->clicked) || k->clicked >= 2) ? nk_true : nk_false;
}
NK_API nk_bool
nk_input_is_pad_released(const struct nk_input *i, enum nk_pads key)
{
    const struct nk_key *k;
    if (!i || !nk_pad_is_valid(key)) return nk_false;
    k = &i->pad.keys[key];
    return ((!k->down && k->clicked) || k->clicked >= 2) ? nk_true : nk_false;
}
