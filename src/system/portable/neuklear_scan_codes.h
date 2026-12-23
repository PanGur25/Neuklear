/*
 * neuklear_scan_codes.h - the numbers a PC keyboard gives to its keys. Windows and
 * Linux share those of the main part, the other keys are different.
 */
#ifndef NK_SCAN_CODES_H_
#define NK_SCAN_CODES_H_

static enum nk_scans
nkp_scan_from_code(unsigned int code)
{
    static const unsigned char keys[] = {
        /* 00 */ NK_SCAN_NONE, NK_SCAN_ESCAPE, NK_SCAN_1, NK_SCAN_2,
        /* 04 */ NK_SCAN_3, NK_SCAN_4, NK_SCAN_5, NK_SCAN_6,
        /* 08 */ NK_SCAN_7, NK_SCAN_8, NK_SCAN_9, NK_SCAN_0,
        /* 0C */ NK_SCAN_MINUS, NK_SCAN_EQUAL, NK_SCAN_BACKSPACE, NK_SCAN_TAB,
        /* 10 */ NK_SCAN_Q, NK_SCAN_W, NK_SCAN_E, NK_SCAN_R,
        /* 14 */ NK_SCAN_T, NK_SCAN_Y, NK_SCAN_U, NK_SCAN_I,
        /* 18 */ NK_SCAN_O, NK_SCAN_P, NK_SCAN_LEFT_BRACKET, NK_SCAN_RIGHT_BRACKET,
        /* 1C */ NK_SCAN_ENTER, NK_SCAN_LEFT_CTRL, NK_SCAN_A, NK_SCAN_S,
        /* 20 */ NK_SCAN_D, NK_SCAN_F, NK_SCAN_G, NK_SCAN_H,
        /* 24 */ NK_SCAN_J, NK_SCAN_K, NK_SCAN_L, NK_SCAN_SEMICOLON,
        /* 28 */ NK_SCAN_APOSTROPHE, NK_SCAN_GRAVE, NK_SCAN_LEFT_SHIFT, NK_SCAN_BACKSLASH,
        /* 2C */ NK_SCAN_Z, NK_SCAN_X, NK_SCAN_C, NK_SCAN_V,
        /* 30 */ NK_SCAN_B, NK_SCAN_N, NK_SCAN_M, NK_SCAN_COMMA,
        /* 34 */ NK_SCAN_PERIOD, NK_SCAN_SLASH, NK_SCAN_RIGHT_SHIFT, NK_SCAN_PAD_MULTIPLY,
        /* 38 */ NK_SCAN_LEFT_ALT, NK_SCAN_SPACE, NK_SCAN_CAPS_LOCK, NK_SCAN_F1,
        /* 3C */ NK_SCAN_F2, NK_SCAN_F3, NK_SCAN_F4, NK_SCAN_F5,
        /* 40 */ NK_SCAN_F6, NK_SCAN_F7, NK_SCAN_F8, NK_SCAN_F9,
        /* 44 */ NK_SCAN_F10, NK_SCAN_NONE, NK_SCAN_NONE, NK_SCAN_PAD_7,
        /* 48 */ NK_SCAN_PAD_8, NK_SCAN_PAD_9, NK_SCAN_PAD_MINUS, NK_SCAN_PAD_4,
        /* 4C */ NK_SCAN_PAD_5, NK_SCAN_PAD_6, NK_SCAN_PAD_PLUS, NK_SCAN_PAD_1,
        /* 50 */ NK_SCAN_PAD_2, NK_SCAN_PAD_3, NK_SCAN_PAD_0, NK_SCAN_PAD_PERIOD,
        /* 54 */ NK_SCAN_NONE, NK_SCAN_NONE, NK_SCAN_EXTRA, NK_SCAN_F11,
        /* 58 */ NK_SCAN_F12
    };
    return code < sizeof(keys) ? (enum nk_scans)keys[code] : NK_SCAN_NONE;
}

#endif /* NK_SCAN_CODES_H_ */
