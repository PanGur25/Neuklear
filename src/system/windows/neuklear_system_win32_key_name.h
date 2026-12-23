/*
 * neuklear_system_win32_key_name.h - what is written on a key, a part of
 * neuklear_system_win32.h.
 */

/* The character that a key types in a layout, 0 if none. */
static nk_rune
nkp_key_character(enum nk_scans key, HKL layout)
{
    BYTE nothing_held[256];
    WCHAR text[8];
    UINT code, meaning;
    int count;
    for (code = 1; code < 0x60 && nkp_scan_from_code(code) != key; ++code);
    meaning = code < 0x60 ? MapVirtualKeyExW(code, 1 /* MAPVK_VSC_TO_VK */, layout) : 0;
    if (!meaning) return 0;
    memset(nothing_held, 0, sizeof(nothing_held));
    /* 4: leaves alone an accent that is being typed */
    count = ToUnicodeEx(meaning, code, nothing_held, text, 8, 4, layout);
    if (!count || text[0] <= ' ') return 0; /* below 0: the key is an accent */
    CharUpperBuffW(text, 1);
    return text[0];
}

NK_API const char*
nk_system_key_name(struct nk_system *p, enum nk_scans key)
{
    return nkp_key_name(p->key_name, key, nkp_key_types(key) ?
        nkp_key_character(key, GetKeyboardLayout(0)) : 0);
}
