/* ===============================================================
 *
 *                      PLACES ON THE KEYBOARD
 *
 * ===============================================================*/
/**
 * Keys by their place, whatever the layout types there: NK_SCAN_W is the key above
 * S in the Ukrainian and the French layout too. The names are those of a US
 * keyboard. `nk_keys` are something else: what the interface has to do, "copy" for
 * example. The interface itself does not use these keys, they are for the program:
 * walking with W, A, S and D, or a tool for each number.
 */
enum nk_scans {
    NK_SCAN_NONE,
    NK_SCAN_A, NK_SCAN_B, NK_SCAN_C, NK_SCAN_D, NK_SCAN_E, NK_SCAN_F,
    NK_SCAN_G, NK_SCAN_H, NK_SCAN_I, NK_SCAN_J, NK_SCAN_K, NK_SCAN_L,
    NK_SCAN_M, NK_SCAN_N, NK_SCAN_O, NK_SCAN_P, NK_SCAN_Q, NK_SCAN_R,
    NK_SCAN_S, NK_SCAN_T, NK_SCAN_U, NK_SCAN_V, NK_SCAN_W, NK_SCAN_X,
    NK_SCAN_Y, NK_SCAN_Z,
    NK_SCAN_0, NK_SCAN_1, NK_SCAN_2, NK_SCAN_3, NK_SCAN_4, NK_SCAN_5,
    NK_SCAN_6, NK_SCAN_7, NK_SCAN_8, NK_SCAN_9,
    NK_SCAN_SPACE, NK_SCAN_ENTER, NK_SCAN_TAB, NK_SCAN_BACKSPACE,
    NK_SCAN_ESCAPE, NK_SCAN_CAPS_LOCK, /**< Caps Lock is not reported on macOS */
    NK_SCAN_MINUS, NK_SCAN_EQUAL, NK_SCAN_LEFT_BRACKET, NK_SCAN_RIGHT_BRACKET,
    NK_SCAN_BACKSLASH, NK_SCAN_SEMICOLON, NK_SCAN_APOSTROPHE, NK_SCAN_GRAVE,
    NK_SCAN_COMMA, NK_SCAN_PERIOD, NK_SCAN_SLASH,
    NK_SCAN_EXTRA, /**< beside the left Shift, only on European keyboards */
    NK_SCAN_UP, NK_SCAN_DOWN, NK_SCAN_LEFT, NK_SCAN_RIGHT,
    NK_SCAN_INSERT, NK_SCAN_DELETE, NK_SCAN_HOME, NK_SCAN_END,
    NK_SCAN_PAGE_UP, NK_SCAN_PAGE_DOWN,
    NK_SCAN_LEFT_SHIFT, NK_SCAN_RIGHT_SHIFT, NK_SCAN_LEFT_CTRL,
    NK_SCAN_RIGHT_CTRL, NK_SCAN_LEFT_ALT, NK_SCAN_RIGHT_ALT,
    NK_SCAN_LEFT_SUPER, NK_SCAN_RIGHT_SUPER, /**< Windows key, Command */
    NK_SCAN_F1, NK_SCAN_F2, NK_SCAN_F3, NK_SCAN_F4, NK_SCAN_F5, NK_SCAN_F6,
    NK_SCAN_F7, NK_SCAN_F8, NK_SCAN_F9, NK_SCAN_F10, NK_SCAN_F11, NK_SCAN_F12,
    NK_SCAN_PAD_0, NK_SCAN_PAD_1, NK_SCAN_PAD_2, NK_SCAN_PAD_3, NK_SCAN_PAD_4,
    NK_SCAN_PAD_5, NK_SCAN_PAD_6, NK_SCAN_PAD_7, NK_SCAN_PAD_8, NK_SCAN_PAD_9,
    NK_SCAN_PAD_PERIOD, NK_SCAN_PAD_DIVIDE, NK_SCAN_PAD_MULTIPLY,
    NK_SCAN_PAD_MINUS, NK_SCAN_PAD_PLUS, NK_SCAN_PAD_ENTER,
    NK_SCAN_MAX
};

/**
 * \brief Mirrors the state of a key by its place on the keyboard
 *
 * \details
 * The windows of `src/system/neuklear_system.h` call it by themselves. A key that
 * repeats while it is held counts as pressed only once.
 *
 * ```c
 * void nk_input_scan(struct nk_context*, enum nk_scans key, nk_bool down);
 * ```
 *
 * \param[in] ctx      Must point to a previously initialized `nk_context` struct
 * \param[in] key      The place of the key; NK_SCAN_NONE is ignored
 * \param[in] down     Must be 0 for key is up and 1 for key is down
 */
NK_API void nk_input_scan(struct nk_context*, enum nk_scans, nk_bool down);

/**
 * \brief The name of a place on a US keyboard: "W", "Left Shift", "Page Up"
 *
 * \details
 * What the key says in the layout of the user, for a menu with the controls, is told
 * by `nk_system_key_name` of `src/system/neuklear_system.h`.
 */
NK_API const char *nk_scan_name(enum nk_scans);

/**
 * \brief Tells which Latin letter a place types in the current layout
 *
 * \details
 * Only \ref nk_hotkey needs it: Ctrl+Z is another place on a German keyboard. Without
 * it, or with NK_SCAN_NONE for a layout without Latin letters, the place itself counts.
 *
 * \param[in] place   Where the key is
 * \param[in] letter  From NK_SCAN_A to NK_SCAN_Z, or NK_SCAN_NONE
 */
NK_API void nk_input_scan_letter(struct nk_context*, enum nk_scans place, enum nk_scans letter);
