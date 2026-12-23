/* ===============================================================
 *
 *                              FOCUS
 *
 * ===============================================================*/
/**
 * \page Focus
 * One element of the active window has the focus: the keyboard and the gamepad work
 * with it. A frame shows which one, but only after they were used: a click with the
 * mouse hides it. While it is hidden only Tab and the gamepad do something, so arrows,
 * Enter and Space are free for the program.
 *
 * Keyboard             | Gamepad           | Meaning
 * ---------------------|-------------------|------------------------------------------
 * Tab, Shift+Tab       |                   | the next element, the one before
 * arrows               | cross, left stick | the nearest neighbour on that side
 * left, right          | the same          | change a slider, knob, number; open a tree
 * Enter, Space         | lower button      | press, open, start typing
 * Escape               | right button      | close a list or menu, stop typing
 * Shift+F10            | left button       | the menu of the right mouse button
 * Ctrl+Tab             | shoulders         | another window
 *
 * Space needs \ref nk_input_scan. The menu opens at the element if its area includes
 * the element.
 */
/** \brief Turns the control without a mouse off or on again, it is on at first */
NK_API void nk_focus_enable(struct nk_context*, nk_bool);

/** \brief Whether the frame is visible: then arrows, Enter and Space are taken */
NK_API nk_bool nk_focus_is_shown(const struct nk_context*);

/** \brief Whether the element that was built last has the focus */
NK_API nk_bool nk_widget_has_focus(const struct nk_context*);

/**
 * \brief Gives the focus to an element of the current window
 *
 * \details
 * ```c
 * nk_focus_set(ctx, nk_id(ctx, "Save"));
 * ```
 *
 * \param[in] id  The number of the element, see \ref nk_id. From the next frame on it
 *                has the focus; if there is no such element, nothing has.
 */
NK_API void nk_focus_set(struct nk_context*, nk_hash id);

/* ===============================================================
 *
 *                             HOTKEYS
 *
 * ===============================================================*/
enum nk_mods {
    NK_MOD_NONE  = 0,
    NK_MOD_CTRL  = NK_FLAG(0), /**< on macOS also Command */
    NK_MOD_SHIFT = NK_FLAG(1),
    NK_MOD_ALT   = NK_FLAG(2)
};

/**
 * \brief Whether a combination of keys was pressed that is meant for this place
 *
 * \details
 * ```c
 * if (nk_begin(ctx, "Editor", ...)) {
 *     if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) save_text();
 * }
 * nk_end(ctx);
 * if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) save_project();
 * ```
 *
 * Between `nk_begin` and `nk_end` it works only while that window is the active one.
 * Outside it works always, except when the active window has the same combination.
 * While somebody is typing, only combinations with Ctrl or Alt and the F keys work.
 * The letters are those of the layout, if it has Latin ones.
 *
 * Needs \ref nk_input_scan. Holding the keys down counts only once.
 */
NK_API nk_bool nk_hotkey(struct nk_context*, nk_flags mods, enum nk_scans key);
