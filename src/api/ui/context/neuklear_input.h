/* =============================================================================
 *
 *                                  INPUT
 *
 * =============================================================================*/
/**
 * \page Input
 *
 * The input API is responsible for holding the current input state composed of
 * mouse, key and text input states.
 * It is worth noting that no direct OS or window handling is done in neuklear.
 * Instead all input state has to be provided by platform specific code. This on one hand
 * expects more work from the user and complicates usage but on the other hand
 * provides simple abstraction over a big number of platforms, libraries and other
 * already provided functionality.
 *
 * ```c
 * nk_input_begin(&ctx);
 * while (GetEvent(&evt)) {
 *     if (evt.type == MOUSE_MOVE)
 *         nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *     else if (evt.type == [...]) {
 *         // [...]
 *     }
 * } nk_input_end(&ctx);
 * ```
 *
 * # Usage
 * Input state needs to be provided to neuklear by first calling `nk_input_begin`
 * which resets internal state like delta mouse position and button transitions.
 * After `nk_input_begin` all current input state needs to be provided. This includes
 * mouse motion, button and key pressed and released, text input and scrolling.
 * Both event- or state-based input handling are supported by this API
 * and should work without problems. Finally after all input state has been
 * mirrored `nk_input_end` needs to be called to finish input process.
 *
 * ```c
 * struct nk_context ctx;
 * nk_init_xxx(&ctx, ...);
 * while (1) {
 *     Event evt;
 *     nk_input_begin(&ctx);
 *     while (GetEvent(&evt)) {
 *         if (evt.type == MOUSE_MOVE)
 *             nk_input_motion(&ctx, evt.motion.x, evt.motion.y);
 *         else if (evt.type == [...]) {
 *             // [...]
 *         }
 *     }
 *     nk_input_end(&ctx);
 *     // [...]
 *     nk_clear(&ctx);
 * } nk_free(&ctx);
 * ```
 *
 * # Reference
 * Function            | Description
 * --------------------|-------------------------------------------------------
 * \ref nk_input_begin  | Begins the input mirroring process. Needs to be called before all other `nk_input_xxx` calls
 * \ref nk_input_motion | Mirrors mouse cursor position
 * \ref nk_input_key    | Mirrors key state with either pressed or released
 * \ref nk_input_scan   | Mirrors a key by its place on the keyboard, for the program itself
 * \ref nk_input_button | Mirrors mouse button state with either pressed or released
 * \ref nk_input_scroll | Mirrors mouse scroll values
 * \ref nk_input_char   | Adds a single ASCII text character into an internal text buffer
 * \ref nk_input_glyph  | Adds a single multi-byte UTF-8 character into an internal text buffer
 * \ref nk_input_unicode| Adds a single unicode rune into an internal text buffer
 * \ref nk_input_caret  | Tells where text is being typed
 * \ref nk_wants_text_input| Tells whether the keyboard belongs to a text field now
 * \ref nk_wants_mouse  | Tells whether the mouse belongs to the interface now
 * \ref nk_hold_mouse   | Hides the mouse and keeps it in its place while a camera turns
 * \ref nk_input_compose| Shows text that an input method is still working on
 * \ref nk_input_end    | Ends the input mirroring process by calculating state changes. Don't call any `nk_input_xxx` function referenced above after this call
 */

enum nk_keys {
    NK_KEY_NONE,
    NK_KEY_SHIFT,
    NK_KEY_CTRL,
    NK_KEY_DEL,
    NK_KEY_ENTER,
    NK_KEY_TAB,
    NK_KEY_BACKSPACE,
    NK_KEY_COPY,
    NK_KEY_CUT,
    NK_KEY_PASTE,
    NK_KEY_UP,
    NK_KEY_DOWN,
    NK_KEY_LEFT,
    NK_KEY_RIGHT,
    /* Shortcuts: text field */
    NK_KEY_TEXT_INSERT_MODE,
    NK_KEY_TEXT_REPLACE_MODE,
    NK_KEY_TEXT_RESET_MODE,
    NK_KEY_TEXT_LINE_START,
    NK_KEY_TEXT_LINE_END,
    NK_KEY_TEXT_START,
    NK_KEY_TEXT_END,
    NK_KEY_TEXT_UNDO,
    NK_KEY_TEXT_REDO,
    NK_KEY_TEXT_SELECT_ALL,
    NK_KEY_TEXT_WORD_LEFT,
    NK_KEY_TEXT_WORD_RIGHT,
    /* Shortcuts: scrollbar */
    NK_KEY_SCROLL_START,
    NK_KEY_SCROLL_END,
    NK_KEY_SCROLL_DOWN,
    NK_KEY_SCROLL_UP,
    NK_KEY_ALT,
    NK_KEY_F1,
    NK_KEY_F2,
    NK_KEY_F3,
    NK_KEY_F4,
    NK_KEY_F5,
    NK_KEY_F6,
    NK_KEY_F7,
    NK_KEY_F8,
    NK_KEY_F9,
    NK_KEY_F10,
    NK_KEY_F11,
    NK_KEY_F12,
    NK_KEY_MAX
};
enum nk_buttons {
    NK_BUTTON_LEFT,
    NK_BUTTON_MIDDLE,
    NK_BUTTON_RIGHT,
    NK_BUTTON_DOUBLE, /* Double click of the Left mouse button. */
    NK_BUTTON_X1, /* Commonly used for "Back" in UI navigation. Mouse Button 4. */
    NK_BUTTON_X2, /* Commonly used for "Forward" in UI navigation. Mouse Button 5. */
    NK_BUTTON_MAX
};

/**
 * \brief Begins the input mirroring process by resetting text, scroll
 * mouse, previous mouse position and movement as well as key state transitions.
 *
 * \details
 * ```c
 * void nk_input_begin(struct nk_context*);
 * ```
 *
 * \param[in] ctx Must point to a previously initialized `nk_context` struct
 */
NK_API void nk_input_begin(struct nk_context*);

/**
 * \brief Mirrors current mouse position to neuklear
 *
 * \details
 * ```c
 * void nk_input_motion(struct nk_context *ctx, int x, int y);
 * ```
 *
 * \param[in] ctx   Must point to a previously initialized `nk_context` struct
 * \param[in] x     Must hold an integer describing the current mouse cursor x-position
 * \param[in] y     Must hold an integer describing the current mouse cursor y-position
 */
NK_API void nk_input_motion(struct nk_context*, int x, int y);

/**
 * \brief Mirrors the state of a specific key to neuklear
 *
 * \details
 * ```c
 * void nk_input_key(struct nk_context*, enum nk_keys key, nk_bool down);
 * ```
 *
 * \param[in] ctx      Must point to a previously initialized `nk_context` struct
 * \param[in] key      Must be any value specified in enum `nk_keys` that needs to be mirrored
 * \param[in] down     Must be 0 for key is up and 1 for key is down
 */
NK_API void nk_input_key(struct nk_context*, enum nk_keys, nk_bool down);

/**
 * \brief Mirrors the state of a specific mouse button to neuklear
 *
 * \details
 * ```c
 * void nk_input_button(struct nk_context *ctx, enum nk_buttons btn, int x, int y, nk_bool down);
 * ```
 *
 * \param[in] ctx     Must point to a previously initialized `nk_context` struct
 * \param[in] btn     Must be any value specified in enum `nk_buttons` that needs to be mirrored
 * \param[in] x       Must contain an integer describing mouse cursor x-position on click up/down
 * \param[in] y       Must contain an integer describing mouse cursor y-position on click up/down
 * \param[in] down    Must be 0 for key is up and 1 for key is down
 */
NK_API void nk_input_button(struct nk_context*, enum nk_buttons, int x, int y, nk_bool down);

/**
 * \brief Copies the last mouse scroll value to neuklear.
 *
 * \details
 * Is generally a scroll value. So does not have to come from mouse and could
 * also originate from balls, tracks, linear guide rails, or other programs.
 *
 * ```c
 * void nk_input_scroll(struct nk_context *ctx, struct nk_vec2 val);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] val     | vector with both X- as well as Y-scroll value
 */
NK_API void nk_input_scroll(struct nk_context*, struct nk_vec2 val);

/**
 * \brief Copies a single ASCII character into an internal text buffer
 *
 * \details
 * This is basically a helper function to quickly push ASCII characters into
 * neuklear.
 *
 * \note Stores up to NK_INPUT_MAX bytes between `nk_input_begin` and `nk_input_end`.
 *
 * ```c
 * void nk_input_char(struct nk_context *ctx, char c);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] c       | Must be a single ASCII character preferable one that can be printed
 */
NK_API void nk_input_char(struct nk_context*, char);

/**
 * \brief Converts an encoded unicode rune into UTF-8 and copies the result into an
 * internal text buffer.
 *
 * \note Stores up to NK_INPUT_MAX bytes between `nk_input_begin` and `nk_input_end`.
 *
 * ```c
 * void nk_input_glyph(struct nk_context *ctx, const nk_glyph g);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] g       | UTF-32 unicode codepoint
 */
NK_API void nk_input_glyph(struct nk_context*, const nk_glyph);

/**
 * \brief Converts a unicode rune into UTF-8 and copies the result
 * into an internal text buffer.
 *
 * \details
 * \note Stores up to NK_INPUT_MAX bytes between `nk_input_begin` and `nk_input_end`.
 *
 * ```c
 * void nk_input_unicode(struct nk_context*, nk_rune rune);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] rune    | UTF-32 unicode codepoint
 */
NK_API void nk_input_unicode(struct nk_context*, nk_rune);

/**
 * \brief Tells whether a text field was being edited in the last frame, and where
 *
 * \details
 * Input methods, for Chinese for example, open a window with suggestions beside
 * the text. May be called at any time after `nk_clear`.
 *
 * ```c
 * nk_bool nk_input_caret(const struct nk_context *ctx, struct nk_rect *caret);
 * ```
 *
 * \param[in]  ctx    | Must point to a previously initialized `nk_context` struct
 * \param[out] caret  | Place of the text cursor in the interface, one line high. May be NULL
 */
NK_API nk_bool nk_input_caret(const struct nk_context*, struct nk_rect *caret);

/**
 * \brief Tells whether a text or number field took the keyboard in the last frame
 *
 * \details
 * Ask it before a key does something of your own, or typing "w" into a field walks
 * forward too. A field that can only be read does not count. May be called at any
 * time after `nk_clear`.
 *
 * ```c
 * if (!nk_wants_text_input(&ctx) && nk_input_is_scan_down(&ctx.input, NK_SCAN_W))
 *     walk_forward();
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 */
NK_API nk_bool nk_wants_text_input(const struct nk_context*);

/**
 * \brief Tells whether the mouse belongs to the interface: a camera must not turn
 *
 * \details
 * True while it is over a window or popup, and, once a button is pressed there, until
 * all buttons are up again, wherever the mouse goes. If the button is pressed beside
 * the windows, it stays false on the way over them. Windows with NK_WINDOW_NO_INPUT
 * do not count. May be called at any time after `nk_input_end`.
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 */
NK_API nk_bool nk_wants_mouse(const struct nk_context*);

/**
 * \brief Hides the mouse and keeps it in its place, to turn a camera without an end
 *
 * \details
 * Call it in every frame as long as it is wanted. In the first frame without the call
 * the mouse is free again, at the place where it was. Meanwhile
 * `ctx->input.mouse.delta` tells how far it was moved. The backend has to support
 * `grab` and `ungrab`, as for dragging the number of `nk_property_int`.
 *
 * ```c
 * nk_image(&ctx, view);
 * if (nk_item_is_pressed(&ctx, NK_BUTTON_RIGHT)) {
 *     nk_hold_mouse(&ctx);
 *     turn_camera(ctx.input.mouse.delta);
 * }
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 */
NK_API void nk_hold_mouse(struct nk_context*);

/**
 * \brief Shows text at the text cursor that is not part of the text yet
 *
 * \details
 * An accent waiting for its letter, or the letters that will become a Chinese
 * word. It stays until the next call; the finished text comes through
 * `nk_input_unicode`. Without a text field in use it is dropped.
 *
 * ```c
 * void nk_input_compose(struct nk_context *ctx, const char *text, int len);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 * \param[in] text    | UTF-8, is copied; up to NK_COMPOSE_MAX bytes are shown
 * \param[in] len     | Its length in bytes, 0 to remove it
 */
NK_API void nk_input_compose(struct nk_context*, const char *text, int len);

/**
 * \brief End the input mirroring process by resetting mouse grabbing
 * state to ensure the mouse cursor is not grabbed indefinitely.
 *
 * \details
 * ```c
 * void nk_input_end(struct nk_context *ctx);
 * ```
 *
 * \param[in] ctx     | Must point to a previously initialized `nk_context` struct
 */
NK_API void nk_input_end(struct nk_context*);
