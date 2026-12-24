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
 * Enter and Space are free for the program; \ref nk_focus_default takes Enter for a button.
 *
 * Keyboard             | Gamepad           | Meaning
 * ---------------------|-------------------|------------------------------------------
 * Tab, Shift+Tab       |                   | the next element, the one before
 * arrows               | cross, left stick | the nearest neighbour on that side
 * left, right          | the same          | change a slider, knob, number; open a tree
 * Enter, Space         | lower button      | press, open, start typing
 * Escape               | right button      | one step back, see \ref nk_cancel
 * Shift+F10            | left button       | the menu of the right mouse button
 * Ctrl+Tab             | shoulders         | another window
 *
 * The buttons in the title of a window come after everything else in it. A color picker
 * has three parts: Enter on one of them lets the arrows change it, Enter or Escape ends
 * that. The tabs, pins and borders of a dock are a window of their own for Ctrl+Tab;
 * Enter shows a tab, once more goes into the panel.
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
 * \brief Makes a widget of your own usable without a mouse
 *
 * \details
 * Call it in every frame, also if the widget is scrolled away.
 *
 * ```c
 * struct nk_rect bounds;
 * const enum nk_widget_layout_states state = nk_widget(&bounds, ctx);
 * nk_bool pressed = nk_focus_widget(ctx, "Tile", bounds, state);
 * if (!state) return;
 * ```
 *
 * \param[in] name    Makes its number, see \ref nk_id
 * \param[in] bounds  Where the frame is drawn
 * \param[in] state   What `nk_widget` has returned
 *
 * \returns whether it was pressed with Enter, Space or the gamepad
 */
NK_API nk_bool nk_focus_widget(struct nk_context*, const char *name, struct nk_rect bounds, enum nk_widget_layout_states state);

/**
 * \brief Lets the arrows change a widget of your own instead of leaving it
 *
 * \details
 * Enter turns it on; Enter, Escape or Tab turn it off again. Call it right after
 * \ref nk_focus_widget.
 *
 * ```c
 * int x, y;
 * nk_focus_adjust(ctx, nk_focus_widget(ctx, "Map", bounds, state), &x, &y);
 * map_x += x; map_y += y;
 * ```
 *
 * \param[in]  pressed  What `nk_focus_widget` has returned
 * \param[out] x, y     One step to the right and down, -1, 0 or 1
 *
 * \returns whether it is on
 */
NK_API nk_bool nk_focus_adjust(struct nk_context*, nk_bool pressed, int *x, int *y);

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

/**
 * \brief Makes Enter press a button of the current window without a frame around it
 *
 * \details
 * The main answer of a question or a form. Call it in every frame before the button:
 *
 * ```c
 * nk_focus_default(ctx, nk_id(ctx, "Save"));
 * // [...]
 * if (nk_button_label(ctx, "Save")) save();
 * ```
 *
 * It works while the window is the active one, also when the mouse has chosen something
 * else in it and while somebody types into a field with one line. Whoever has a use for
 * Enter comes first: the element with the frame, an open list, menu or popup, a number, a
 * field with several lines or with `NK_EDIT_SIG_ENTER`. If the button is scrolled away,
 * Enter shows it first. A popup can have a button of its own.
 *
 * \param[in] id  The number of the button, see \ref nk_id
 */
NK_API void nk_focus_default(struct nk_context*, nk_hash id);

/* ===============================================================
 *
 *                             CANCEL
 *
 * ===============================================================*/
/**
 * \brief Whether Escape or the right button of the gamepad is meant for this place
 *
 * \details
 * One press does one thing and ends only what is on top: first typing or changing a value,
 * then a list, a menu or a popup, then the window. The first ones do it by themselves, and
 * a popup with `NK_WINDOW_CLOSABLE` closes as with the button in its title. Ask here for
 * your own answers "Cancel" and "Close":
 *
 * ```c
 * if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Delete?", 0, bounds)) {
 *     if (nk_button_label(ctx, "Cancel") || nk_cancel(ctx)) nk_popup_close(ctx);
 *     nk_popup_end(ctx);
 * }
 * ```
 *
 * Between `nk_begin` and `nk_end` it works only while that window is the active one,
 * and not while a popup of it is open. After all windows it tells whether nobody else
 * has wanted the key. Whoever gets `nk_true` has used up the press, all others get
 * `nk_false`. Windows are never closed without being asked.
 *
 * A window with the flag `NK_WINDOW_NO_CANCEL` never gets it, also not the module inside
 * of it; fields and lists still do. After `nk_focus_enable(ctx, nk_false)` nobody does.
 */
NK_API nk_bool nk_cancel(struct nk_context*);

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
