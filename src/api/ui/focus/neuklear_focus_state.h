/*==============================================================
 *                          FOCUS
 * =============================================================*/
/** An element that has to be found again in the next frame. */
struct nk_item {
    nk_hash id;       /**< 0: none */
    unsigned int nth; /**< which one of those with this number */
    unsigned int order, old_count; /**< its place and their count in the last frame */
    nk_bool named;    /**< with nk_id_next, never confused with another one */
    nk_bool fresh;    /**< `nth` is not known yet */
    nk_bool by_order; /**< its number changes, only the place counts */
    /* the frame being built */
    unsigned int count, same, now;
    nk_hash instead;  /**< what is in its place */
    nk_bool found;
};

/** A place the focus could move to. */
struct nk_focus_target {
    nk_hash id;
    unsigned int order;
    nk_bool named;
    struct nk_rect bounds;
    nk_hash panel;
};

enum nk_focus_move {
    NK_FOCUS_STAY,
    NK_FOCUS_NEXT, NK_FOCUS_PREVIOUS,
    NK_FOCUS_UP, NK_FOCUS_DOWN, NK_FOCUS_LEFT, NK_FOCUS_RIGHT
};

/** The focus of one window or popup. */
struct nk_window_focus {
    struct nk_item item;
    struct nk_rect bounds; /**< stays when the element is gone */
    nk_hash panel;         /**< the window or group it is in */
    nk_hash enter;         /**< Enter presses it without a frame, 0: none */
    nk_bool reveal;        /**< has to be scrolled into view */
    nk_bool begin;         /**< came with Tab: a field starts typing */
    nk_bool adjust;        /**< arrows change its value until Enter or Escape */
    nk_bool host;          /**< takes no mouse, but has something for the keyboard */
    nk_bool close, minimize; /**< buttons in the header that were pressed */
    int scroll;            /**< nothing more on that side: -1 up, 1 down */
    enum nk_focus_move again; /**< a list has to build more rows before it can move */
    nk_bool draw;
    nk_bool inside;        /**< no room around it for the frame */
    struct nk_rect clip;
};

#define NK_HOTKEYS_MAX 32

/** What the keyboard and the gamepad want from the interface. */
struct nk_focus {
    nk_bool off, shown;
    nk_bool here;      /**< the element that was built last has it */
    nk_bool fixed;     /**< the element does not scroll with the others */
    nk_bool anyway;    /**< the window is closed only to the mouse */
    nk_bool entered;   /**< the keyboard has chosen another window */
    /* wishes, valid until somebody fulfils them or the frame ends */
    enum nk_focus_move move;
    nk_bool press, cancel, menu;
    nk_bool confirm;   /**< Enter that no element with the frame gets */
    /* keys that are held */
    nk_bool enter_held, escape_held, menu_held;
    enum nk_focus_move held;
    float held_time;
    /* the search for the place to move to */
    struct nk_window *searching;
    struct nk_focus_target first, last, before, after, best;
    float best_score;
    nk_bool best_fixed;
    nk_bool passed;
    /* the list the focus is in */
    nk_uint *list_offset;
    int list_row, list_end;
    /* combinations of the active window, in this frame and the last one */
    unsigned short hotkeys[NK_HOTKEYS_MAX], old_hotkeys[NK_HOTKEYS_MAX];
    int hotkey_count, old_hotkey_count;
};
