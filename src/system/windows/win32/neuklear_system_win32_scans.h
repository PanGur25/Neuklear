/*
 * neuklear_system_win32_scans.h - keys by their place on the keyboard, a part of
 * neuklear_system_win32.h.
 */

static enum nk_scans
nkp_scan_from_message(WPARAM key, LPARAM l)
{
    static const struct { unsigned char code, key; } second[] = {
        {0x1C, NK_SCAN_PAD_ENTER}, {0x1D, NK_SCAN_RIGHT_CTRL},
        {0x35, NK_SCAN_PAD_DIVIDE}, {0x36, NK_SCAN_RIGHT_SHIFT},
        {0x38, NK_SCAN_RIGHT_ALT}, {0x47, NK_SCAN_HOME}, {0x48, NK_SCAN_UP},
        {0x49, NK_SCAN_PAGE_UP}, {0x4B, NK_SCAN_LEFT}, {0x4D, NK_SCAN_RIGHT},
        {0x4F, NK_SCAN_END}, {0x50, NK_SCAN_DOWN}, {0x51, NK_SCAN_PAGE_DOWN},
        {0x52, NK_SCAN_INSERT}, {0x53, NK_SCAN_DELETE},
        {0x5B, NK_SCAN_LEFT_SUPER}, {0x5C, NK_SCAN_RIGHT_SUPER}
    };
    unsigned int code = (unsigned int)(l >> 16) & 0xFF;
    int is_second = (l & (1L << 24)) != 0;
    size_t i;
    if (!code) { /* made by a program that gives only the meaning */
        code = MapVirtualKeyW((UINT)key, 4 /* MAPVK_VK_TO_VSC_EX */);
        /* it does not tell the arrows from the numbers, which share their code */
        is_second = (code & 0xFF00) == 0xE000 || key == VK_INSERT ||
            key == VK_DELETE || (key >= VK_PRIOR && key <= VK_DOWN);
        code &= 0xFF;
    }
    if (!is_second) return nkp_scan_from_code(code);
    for (i = 0; i < sizeof(second) / sizeof(second[0]); ++i)
        if (second[i].code == code) return (enum nk_scans)second[i].key;
    return NK_SCAN_NONE;
}

static void
nkp_scan(struct nk_system *p, WPARAM key, LPARAM l, int down)
{
    struct nk_context *ctx = &p->gui->ctx;
    if (key == VK_SHIFT && !down) {
        /* with both of them held Windows reports only the last release */
        nk_input_scan(ctx, NK_SCAN_LEFT_SHIFT, 0);
        nk_input_scan(ctx, NK_SCAN_RIGHT_SHIFT, 0);
        return;
    }
    { /* the letter first: a hotkey asks for it when the key goes down */
    const enum nk_scans place = nkp_scan_from_message(key, l);
    nk_input_scan_letter(ctx, place, key >= 'A' && key <= 'Z' ?
        (enum nk_scans)(NK_SCAN_A + (key - 'A')) : NK_SCAN_NONE);
    nk_input_scan(ctx, place, down); }
}
