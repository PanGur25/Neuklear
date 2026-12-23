/* ===============================================================
 *
 *                              GAMEPAD
 *
 * ===============================================================*/
/** Buttons by their place, since every maker has other names for them. */
enum nk_pads {
    NK_PAD_NONE,
    NK_PAD_UP, NK_PAD_DOWN, NK_PAD_LEFT, NK_PAD_RIGHT, /**< the cross */
    NK_PAD_SOUTH, /**< A on Xbox, cross on PlayStation */
    NK_PAD_EAST,  /**< B, circle */
    NK_PAD_WEST,  /**< X, square */
    NK_PAD_NORTH, /**< Y, triangle */
    NK_PAD_LEFT_SHOULDER, NK_PAD_RIGHT_SHOULDER,
    NK_PAD_LEFT_TRIGGER, NK_PAD_RIGHT_TRIGGER,
    NK_PAD_LEFT_STICK, NK_PAD_RIGHT_STICK, /**< pressed down */
    NK_PAD_BACK, NK_PAD_START,
    NK_PAD_MAX
};

/**
 * \brief Mirrors the state of a button of the gamepad
 *
 * \details
 * The windows of `src/system/neuklear_system.h` call it by themselves. It may be
 * called in every frame, only changes count.
 */
NK_API void nk_input_pad(struct nk_context*, enum nk_pads, nk_bool down);

/**
 * \brief Mirrors a stick of the gamepad
 *
 * \param[in] right  0 for the left stick, 1 for the right one
 * \param[in] x, y   From -1 to 1, to the right and down
 */
NK_API void nk_input_pad_stick(struct nk_context*, int right, float x, float y);
