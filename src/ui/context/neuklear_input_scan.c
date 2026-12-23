#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                      PLACES ON THE KEYBOARD
 *
 * ===============================================================*/
NK_API void
nk_input_scan(struct nk_context *ctx, enum nk_scans key, nk_bool down)
{
    struct nk_key *k;
    NK_ASSERT(ctx);
    if (!ctx || key <= NK_SCAN_NONE || key >= NK_SCAN_MAX) return;
    k = &ctx->input.keyboard.scans[key];
    down = down ? nk_true : nk_false;
    if (k->down == down) return; /* repeats while it is held */
    k->down = down;
    k->clicked++;
}
NK_API const char*
nk_scan_name(enum nk_scans key)
{
    NK_STORAGE const char *const names[NK_SCAN_MAX] = {
        "", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
        "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "0",
        "1", "2", "3", "4", "5", "6", "7", "8", "9", "Space", "Enter", "Tab",
        "Backspace", "Escape", "Caps Lock", "-", "=", "[", "]", "\\", ";",
        "'", "`", ",", ".", "/", "Extra", "Up", "Down", "Left", "Right",
        "Insert", "Delete", "Home", "End", "Page Up", "Page Down",
        "Left Shift", "Right Shift", "Left Ctrl", "Right Ctrl", "Left Alt",
        "Right Alt", "Left Super", "Right Super", "F1", "F2", "F3", "F4",
        "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "Num 0", "Num 1",
        "Num 2", "Num 3", "Num 4", "Num 5", "Num 6", "Num 7", "Num 8",
        "Num 9", "Num .", "Num /", "Num *", "Num -", "Num +", "Num Enter"
    };
    return (key > NK_SCAN_NONE && key < NK_SCAN_MAX) ? names[key] : "";
}
NK_API void
nk_input_scan_letter(struct nk_context *ctx, enum nk_scans place, enum nk_scans letter)
{
    NK_ASSERT(ctx);
    if (!ctx || place <= NK_SCAN_NONE || place >= NK_SCAN_MAX) return;
    if (letter < NK_SCAN_A || letter > NK_SCAN_Z) letter = NK_SCAN_NONE;
    ctx->input.keyboard.letters[place] = (unsigned char)letter;
}
NK_API nk_bool
nk_input_is_scan_down(const struct nk_input *i, enum nk_scans key)
{
    if (!i || key <= NK_SCAN_NONE || key >= NK_SCAN_MAX) return nk_false;
    return i->keyboard.scans[key].down;
}
NK_API nk_bool
nk_input_is_scan_pressed(const struct nk_input *i, enum nk_scans key)
{
    const struct nk_key *k;
    if (!i || key <= NK_SCAN_NONE || key >= NK_SCAN_MAX) return nk_false;
    k = &i->keyboard.scans[key];
    return ((k->down && k->clicked) || k->clicked >= 2) ? nk_true : nk_false;
}
NK_API nk_bool
nk_input_is_scan_released(const struct nk_input *i, enum nk_scans key)
{
    const struct nk_key *k;
    if (!i || key <= NK_SCAN_NONE || key >= NK_SCAN_MAX) return nk_false;
    k = &i->keyboard.scans[key];
    return ((!k->down && k->clicked) || k->clicked >= 2) ? nk_true : nk_false;
}
