/*
 * neuklear_system_x11_key_name.h - what is written on a key, a part of
 * neuklear_system_x11.h.
 */

/* X has numbers of its own for old alphabets. Of them only the Cyrillic one is
 * known here; new layouts use Unicode. */
static nk_rune
nkp_symbol_character(KeySym s)
{
    static const unsigned short main_part[] = { /* from Cyrillic_YU */
        0x42E, 0x410, 0x411, 0x426, 0x414, 0x415, 0x424, 0x413,
        0x425, 0x418, 0x419, 0x41A, 0x41B, 0x41C, 0x41D, 0x41E,
        0x41F, 0x42F, 0x420, 0x421, 0x422, 0x423, 0x416, 0x412,
        0x42C, 0x42B, 0x417, 0x428, 0x42D, 0x429, 0x427, 0x42A
    };
    if ((s > 0x20 && s < 0x7F) || (s > 0xA0 && s <= 0xFF)) return (nk_rune)s;
    if (s >= 0x01000100 && s <= 0x0110FFFF) return (nk_rune)(s - 0x01000000);
    if (s >= 0x6E0 && s <= 0x6FF) return main_part[s - 0x6E0];
    switch (s) {
    case 0x6B3: return 0x401; /* Yo */
    case 0x6B4: return 0x404; /* Ukrainian Ye */
    case 0x6B6: return 0x406; /* I */
    case 0x6B7: return 0x407; /* Yi */
    case 0x6BD: return 0x490; /* Ghe with upturn */
    case 0x6BE: return 0x40E; /* Belarusian short U */
    default: return 0;
    }
}

NK_API const char*
nk_system_key_name(struct nk_system *p, enum nk_scans key)
{
    nk_rune character = 0;
    unsigned int code;
    if (nkp_key_types(key)) {
        XkbStateRec state;
        KeySym lower, upper;
        for (code = 8; code < 256 && xl_scan(code) != key; ++code);
        memset(&state, 0, sizeof(state));
        XkbGetState(p->display, XkbUseCoreKbd, &state);
        if (code < 256) {
            XConvertCase(XkbKeycodeToKeysym(p->display, (KeyCode)code,
                state.group, 0), &lower, &upper);
            character = nkp_symbol_character(upper);
        }
    }
    return nkp_key_name(p->key_name, key, character);
}
