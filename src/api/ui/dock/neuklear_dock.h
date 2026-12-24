/* ============================================================================
 *
 *                                  DOCK
 *
 * =========================================================================== */
/**
 * \page Docking
 * Panels that share an area without overlapping, as in a level editor. The
 * user can pull a panel out by its tab, or a whole group of tabs by the free
 * part of its bar, and let it float. A floating window can hold as many panels
 * as the area itself: others are docked into it, and it is docked as a whole,
 * with the help of guides. The borders between panels can be moved, panels be
 * stacked as tabs and hidden at the edge of the area with the pin.
 *
 * All state is kept in `struct nk_dock`, which belongs to the program. Each
 * frame the panels are built between `nk_dock_begin` and `nk_dock_end`:
 *
 * ```c
 * struct nk_dock dock;
 * nk_dock_init_default(&dock);
 * nk_dock_place(&dock, "Scene", 0, NK_DOCK_CENTER, 0);
 * nk_dock_place(&dock, "Objects", 0, NK_DOCK_LEFT, 0.2f);
 * nk_dock_place(&dock, "Files", "Objects", NK_DOCK_CENTER, 0);
 * nk_dock_set_default(&dock);
 *
 * while (running) {
 *     nk_dock_begin(ctx, &dock, "Main", nk_rect(0, 0, width, height));
 *     if (nk_dock_panel_begin(ctx, &dock, "Scene", 0)) {
 *         ... widgets as in any window ...
 *     }
 *     nk_dock_panel_end(ctx, &dock);
 *     ... the other panels ...
 *     nk_dock_end(ctx, &dock);
 * }
 * nk_dock_free(&dock);
 * ```
 *
 * A panel is an ordinary window whose place is chosen by the dock. Its name is
 * the title and has to be unique among all windows. A panel that the program
 * does not build is not shown but keeps its place. A panel that was never
 * placed starts floating, one frame after it is built for the first time.
 *
 * ### Windows of the operating system
 * Floating windows usually lie inside of the area. A program that can open
 * more than one window lets them leave it: nk_dock_use_windows(). The platform
 * layer does all of it with nk_system_use_dock().
 *
 * ### Keeping the layout
 * The library only converts between layout and text; where the text is stored
 * is up to the program:
 *
 * Function               | Description
 * -----------------------|----------------------------------------------------
 * nk_dock_save           | Writes the layout into a buffer as text
 * nk_dock_load           | Reads such a text; takes the default layout if it is damaged
 * nk_dock_has_changed    | Tells when it is time to save
 * nk_dock_set_default    | Remembers the current layout as the default one
 * nk_dock_reset          | Goes back to the default layout
 */
enum nk_dock_side {
    NK_DOCK_LEFT,
    NK_DOCK_RIGHT,
    NK_DOCK_TOP,
    NK_DOCK_BOTTOM,
    NK_DOCK_CENTER  /**< as a tab */
};

enum nk_dock_action {
    NK_DOCK_IDLE,
    NK_DOCK_PRESSED,    /**< something is held, but not moved far enough yet */
    NK_DOCK_MOVING,     /**< a floating window follows the mouse */
    NK_DOCK_SPLITTING,  /**< a border between panels follows the mouse */
    NK_DOCK_RESIZING    /**< the frame of a floating window follows the mouse */
};

/** What is held while NK_DOCK_PRESSED. */
enum nk_dock_grab {
    NK_DOCK_GRAB_TAB,       /**< one panel */
    NK_DOCK_GRAB_GROUP,     /**< a panel with all tabs of its group */
    NK_DOCK_GRAB_FLOAT,     /**< a floating window */
    NK_DOCK_GRAB_FLYOUT     /**< the title of a panel that has slid out */
};

#define NK_DOCK_NONE (-1) /**< no panel or no node */

struct nk_dock_panel {
    char name[NK_WINDOW_MAX_NAME];
    int node;               /**< tab group of the panel, NK_DOCK_NONE: not placed yet */
    int next;               /**< the tab behind this one */
    struct nk_rect bounds;  /**< of its last floating window, relative to the area */
    struct nk_rect tab;     /**< where the tab was drawn */
    nk_bool called;         /**< built by the program in this frame */
    nk_bool present;        /**< built by the program in the last frame */
};

/** Either divides its area in two parts or holds a group of tabs. */
struct nk_dock_node {
    nk_bool used;
    int parent;
    int child[2];           /**< NK_DOCK_NONE in a tab group */
    nk_bool stacked;        /**< the parts lie one above the other */
    float ratio;            /**< share of the first part */
    struct nk_rect splitter;

    int first;              /**< first tab */
    int active;             /**< tab on top */
    nk_bool hidden;         /**< only its tabs at the edge are visible */
    enum nk_dock_side edge; /**< where it is hidden */
    float size;             /**< width or height when it slides out */

    nk_bool visible;
    int home;               /**< floating window it belongs to, NK_DOCK_NONE: the area */
    struct nk_vec2 min;
    struct nk_rect bounds;
};

/** A floating window with a tree of nodes of its own. */
struct nk_dock_float {
    nk_bool used;
    int root;
    struct nk_rect bounds;  /**< relative to the area */
    struct nk_rect shown;   /**< where it is shown, within reach of the mouse */
    nk_uint stack;          /**< the greatest number lies on top */
    nk_bool raised;         /**< to be brought to the top in this frame */
};

enum nk_dock_wish {
    NK_DOCK_WISH_NONE,
    NK_DOCK_WISH_TAB,
    NK_DOCK_WISH_PIN,
    NK_DOCK_WISH_FLYOUT,
    NK_DOCK_WISH_SPLIT
};
struct nk_dock {
/* private: use the functions below */
    struct nk_allocator pool;
    struct nk_dock_panel *panels;
    int panel_count, panel_capacity;
    struct nk_dock_node *nodes;
    int node_count, node_capacity;
    int root;
    struct nk_dock_float *floats;
    int float_count, float_capacity;
    nk_uint stack;          /**< the number given to the last raised window */
    char *standard;         /**< text of the default layout */
    nk_size standard_size;

    char name[NK_WINDOW_MAX_NAME];
    struct nk_rect area;
    struct nk_rect inner;   /**< area without the strips of hidden panels */
    int current;            /**< panel between begin and end */
    struct nk_window *over; /**< window under the mouse, only during a frame */
    int over_home;          /**< the floating window it belongs to */
    nk_bool changed;
    nk_bool mouse_down;

    enum nk_dock_action action;
    enum nk_dock_grab grab;
    int held;               /**< panel, node while splitting, otherwise floating window */
    nk_flags edges;         /**< the edges that are moved while resizing */
    struct nk_rect before;  /**< bounds before resizing */
    struct nk_vec2 pressed; /**< where the mouse went down */
    struct nk_vec2 grip;    /**< mouse position inside of the held thing */
    nk_bool has_target;
    int target;             /**< tab group, NK_DOCK_NONE: the whole area */
    enum nk_dock_side target_side;

    int flyout;             /**< hidden panel that has slid out */
    float slide;            /**< 0: closed, 1: fully open */
    float away;             /**< seconds since the mouse left it */
    enum nk_dock_wish wish; /**< of the keyboard, fulfilled after the bars are drawn */
    int wished;             /**< panel or node it is about */
    float wished_step;      /**< for a border */
    int enter;              /**< panel that the keyboard goes to */
    nk_bool raise;          /**< bring the flyout to the top */
    nk_bool turns_text;     /**< the renderer can draw upright names */

    nk_bool windows;        /**< floating windows are windows of the system */
    struct nk_rect screen;  /**< where these may be */
    struct nk_rect display; /**< display bounds of the context, during a panel */
    nk_bool in_window;      /**< the current panel has changed them */
    nk_bool put_aside;      /**< the platform layer shows another dock meanwhile */
    struct nk_vec2 corner;  /**< where the main window was on the screen at that time */
    int mouse_surface;      /**< surface under the mouse, it stays while a button is held */
};

/** What a program has to show in a window of the system, see
 * nk_dock_use_windows. */
struct nk_dock_window {
    int surface;            /**< to be drawn there, see nk_select_surface */
    nk_bool popup;          /**< a menu, a tooltip and the like: takes no focus */
    struct nk_rect bounds;  /**< in the coordinates of the interface */
    const char *title;
};

#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_API void nk_dock_init_default(struct nk_dock*);
#endif
NK_API void nk_dock_init(struct nk_dock*, const struct nk_allocator*);
NK_API void nk_dock_free(struct nk_dock*);

/** Docks a panel at a side of the panel `other`, or of the whole area if
 * `other` is NULL. `share` (0..1) is its part of the space there, 0 stands for
 * one half. With NK_DOCK_CENTER it becomes a tab and `share` is ignored.
 * Returns nk_false if `other` is not docked or memory runs out. */
NK_API nk_bool nk_dock_place(struct nk_dock*, const char *name, const char *other, enum nk_dock_side, float share);
/** Makes a panel float in a window of its own; `bounds` are relative to the
 * area. With nk_dock_place others can be docked to it. */
NK_API nk_bool nk_dock_float(struct nk_dock*, const char *name, struct nk_rect bounds);

/** Between begin and end there may be only panels of this dock and ordinary
 * windows. The area may change at any time, the proportions stay. */
NK_API void nk_dock_begin(struct nk_context*, struct nk_dock*, const char *name, struct nk_rect area);
NK_API void nk_dock_end(struct nk_context*, struct nk_dock*);
/** Returns nk_true if the panel is visible and needs its widgets. Unlike with
 * a popup nk_dock_panel_end has to be called in any case. Of the window flags
 * NK_WINDOW_NO_SCROLLBAR, NK_WINDOW_SCROLL_AUTO_HIDE and NK_WINDOW_NO_INPUT
 * are used. */
NK_API nk_bool nk_dock_panel_begin(struct nk_context*, struct nk_dock*, const char *name, nk_flags);
NK_API void nk_dock_panel_end(struct nk_context*, struct nk_dock*);

/** Lets floating windows leave the area. To be called before nk_dock_begin of
 * every frame; `screen` is the place where they may be, in the coordinates of
 * the interface, so it changes when the main window is moved. An empty
 * rectangle puts them back into the area. The program reports the mouse in the
 * same coordinates, whichever window it is in, and shows the windows from
 * nk_dock_get_window after nk_dock_end. */
NK_API void nk_dock_use_windows(struct nk_dock*, struct nk_rect screen);
/** The windows from the lowest to the highest, popups last, all of them above
 * the main window. Returns nk_false if there are not that many. */
NK_API nk_bool nk_dock_get_window(const struct nk_context*, const struct nk_dock*, int index, struct nk_dock_window*);
/** Moves all floating windows, so that they stay in place on the screen when
 * the main window is moved. */
NK_API void nk_dock_move_windows(struct nk_dock*, struct nk_vec2 by);

/** Writes the layout as text with a zero at the end and returns its length
 * without the zero. If that is not less than `size`, the buffer was too small
 * and holds an empty string. `text` may be NULL to ask for the length. */
NK_API nk_size nk_dock_save(const struct nk_dock*, char *text, nk_size size);
/** Replaces the layout. Returns nk_false and takes the default layout if the
 * text is empty or damaged. */
NK_API nk_bool nk_dock_load(struct nk_dock*, const char *text, nk_size len);
/** Returns nk_true once after the user has changed the layout, but not before
 * the mouse button is released. */
NK_API nk_bool nk_dock_has_changed(struct nk_dock*);
NK_API nk_bool nk_dock_set_default(struct nk_dock*);
/** Without a default layout all panels float afterwards. */
NK_API nk_bool nk_dock_reset(struct nk_dock*);
