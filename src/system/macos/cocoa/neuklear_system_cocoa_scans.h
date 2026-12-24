/*
 * neuklear_system_cocoa_scans.h - keys by their place on the keyboard, a part of
 * neuklear_system_cocoa.h.
 */

static enum nk_scans
nkp_scan_from_code(unsigned int code)
{
    static const struct { unsigned char code, key; } keys[] = {
        {0, NK_SCAN_A}, {1, NK_SCAN_S}, {2, NK_SCAN_D}, {3, NK_SCAN_F},
        {4, NK_SCAN_H}, {5, NK_SCAN_G}, {6, NK_SCAN_Z}, {7, NK_SCAN_X},
        {8, NK_SCAN_C}, {9, NK_SCAN_V}, {10, NK_SCAN_EXTRA}, {11, NK_SCAN_B},
        {12, NK_SCAN_Q}, {13, NK_SCAN_W}, {14, NK_SCAN_E}, {15, NK_SCAN_R},
        {16, NK_SCAN_Y}, {17, NK_SCAN_T}, {18, NK_SCAN_1}, {19, NK_SCAN_2},
        {20, NK_SCAN_3}, {21, NK_SCAN_4}, {22, NK_SCAN_6}, {23, NK_SCAN_5},
        {24, NK_SCAN_EQUAL}, {25, NK_SCAN_9}, {26, NK_SCAN_7},
        {27, NK_SCAN_MINUS}, {28, NK_SCAN_8}, {29, NK_SCAN_0},
        {30, NK_SCAN_RIGHT_BRACKET}, {31, NK_SCAN_O}, {32, NK_SCAN_U},
        {33, NK_SCAN_LEFT_BRACKET}, {34, NK_SCAN_I}, {35, NK_SCAN_P},
        {36, NK_SCAN_ENTER}, {37, NK_SCAN_L}, {38, NK_SCAN_J},
        {39, NK_SCAN_APOSTROPHE}, {40, NK_SCAN_K}, {41, NK_SCAN_SEMICOLON},
        {42, NK_SCAN_BACKSLASH}, {43, NK_SCAN_COMMA}, {44, NK_SCAN_SLASH},
        {45, NK_SCAN_N}, {46, NK_SCAN_M}, {47, NK_SCAN_PERIOD},
        {48, NK_SCAN_TAB}, {49, NK_SCAN_SPACE}, {50, NK_SCAN_GRAVE},
        {51, NK_SCAN_BACKSPACE}, {53, NK_SCAN_ESCAPE},
        {65, NK_SCAN_PAD_PERIOD}, {67, NK_SCAN_PAD_MULTIPLY},
        {69, NK_SCAN_PAD_PLUS}, {75, NK_SCAN_PAD_DIVIDE},
        {76, NK_SCAN_PAD_ENTER}, {78, NK_SCAN_PAD_MINUS},
        {82, NK_SCAN_PAD_0}, {83, NK_SCAN_PAD_1}, {84, NK_SCAN_PAD_2},
        {85, NK_SCAN_PAD_3}, {86, NK_SCAN_PAD_4}, {87, NK_SCAN_PAD_5},
        {88, NK_SCAN_PAD_6}, {89, NK_SCAN_PAD_7}, {91, NK_SCAN_PAD_8},
        {92, NK_SCAN_PAD_9}, {96, NK_SCAN_F5}, {97, NK_SCAN_F6},
        {98, NK_SCAN_F7}, {99, NK_SCAN_F3}, {100, NK_SCAN_F8},
        {101, NK_SCAN_F9}, {103, NK_SCAN_F11}, {109, NK_SCAN_F10},
        {111, NK_SCAN_F12}, {114, NK_SCAN_INSERT}, {115, NK_SCAN_HOME},
        {116, NK_SCAN_PAGE_UP}, {117, NK_SCAN_DELETE}, {118, NK_SCAN_F4},
        {119, NK_SCAN_END}, {120, NK_SCAN_F2}, {121, NK_SCAN_PAGE_DOWN},
        {122, NK_SCAN_F1}, {123, NK_SCAN_LEFT}, {124, NK_SCAN_RIGHT},
        {125, NK_SCAN_DOWN}, {126, NK_SCAN_UP}
    };
    size_t i;
    for (i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
        if (keys[i].code == code) return (enum nk_scans)keys[i].key;
    return NK_SCAN_NONE;
}

/* Shift and its like send no events of their own, only their common state. Its
 * lowest bits tell left from right (NX_DEVICE...KEYMASK). */
static void
nkp_scan_modifiers(struct nk_context *ctx, unsigned long modifiers)
{
    static const struct { unsigned int bit; enum nk_scans key; } keys[] = {
        {0x0001, NK_SCAN_LEFT_CTRL}, {0x2000, NK_SCAN_RIGHT_CTRL},
        {0x0002, NK_SCAN_LEFT_SHIFT}, {0x0004, NK_SCAN_RIGHT_SHIFT},
        {0x0020, NK_SCAN_LEFT_ALT}, {0x0040, NK_SCAN_RIGHT_ALT},
        {0x0008, NK_SCAN_LEFT_SUPER}, {0x0010, NK_SCAN_RIGHT_SUPER}
    };
    size_t i;
    for (i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
        nk_input_scan(ctx, keys[i].key, (modifiers & keys[i].bit) != 0);
}
