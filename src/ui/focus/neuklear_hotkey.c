#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                             HOTKEYS
 *
 * ===============================================================*/
NK_INTERN nk_bool
nk_hotkey_pressed(const struct nk_input *in, enum nk_scans key)
{
    int i;
    if (key < NK_SCAN_A || key > NK_SCAN_Z)
        return nk_input_is_scan_pressed(in, key);
    /* a letter is where the layout has it */
    for (i = NK_SCAN_A; i < NK_SCAN_MAX; ++i) {
        const int letter = in->keyboard.letters[i];
        if ((letter ? letter : i) == (int)key &&
            nk_input_is_scan_pressed(in, (enum nk_scans)i)) return nk_true;
    }
    return nk_false;
}
/* A combination can be over before the frame is built. */
NK_INTERN nk_bool
nk_hotkey_mod(const struct nk_input *in, enum nk_keys key, nk_bool wanted)
{
    const struct nk_key *k = &in->keyboard.keys[key];
    return wanted ? (k->down || k->clicked) : !k->down;
}
NK_INTERN nk_bool
nk_hotkey_is_listed(const unsigned short *list, int count, unsigned short name)
{
    int i;
    for (i = 0; i < count; ++i) if (list[i] == name) return nk_true;
    return nk_false;
}
NK_API nk_bool
nk_hotkey(struct nk_context *ctx, nk_flags mods, enum nk_scans key)
{
    const struct nk_input *in;
    struct nk_focus *f;
    unsigned short name;

    NK_ASSERT(ctx);
    if (!ctx || key <= NK_SCAN_NONE || key >= NK_SCAN_MAX) return nk_false;
    in = &ctx->input;
    f = &ctx->focus;
    name = (unsigned short)((unsigned int)mods << 8 | (unsigned int)key);
    if (ctx->current) {
        const struct nk_window *win = ctx->current;
        while (win->parent) win = win->parent;
        if (win != ctx->active || (win->flags & NK_WINDOW_HIDDEN)) return nk_false;
        if (f->hotkey_count < NK_HOTKEYS_MAX &&
            !nk_hotkey_is_listed(f->hotkeys, f->hotkey_count, name))
            f->hotkeys[f->hotkey_count++] = name;
    } else if (nk_hotkey_is_listed(f->hotkeys, f->hotkey_count, name) ||
        nk_hotkey_is_listed(f->old_hotkeys, f->old_hotkey_count, name))
        return nk_false; /* the active window has it */

    if (ctx->is_typing && !(mods & (NK_MOD_CTRL|NK_MOD_ALT)) &&
        (key < NK_SCAN_F1 || key > NK_SCAN_F12)) return nk_false;
    return nk_hotkey_mod(in, NK_KEY_CTRL, (mods & NK_MOD_CTRL) != 0) &&
        nk_hotkey_mod(in, NK_KEY_SHIFT, (mods & NK_MOD_SHIFT) != 0) &&
        nk_hotkey_mod(in, NK_KEY_ALT, (mods & NK_MOD_ALT) != 0) &&
        nk_hotkey_pressed(in, key);
}
/* The frame is over. */
NK_LIB void
nk_hotkey_end(struct nk_context *ctx)
{
    struct nk_focus *f = &ctx->focus;
    NK_MEMCPY(f->old_hotkeys, f->hotkeys, sizeof(f->hotkeys));
    f->old_hotkey_count = f->hotkey_count;
    f->hotkey_count = 0;
}
