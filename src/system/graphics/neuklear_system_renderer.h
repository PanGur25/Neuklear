/*
 * neuklear_system_renderer.h - the border between a window and what draws into
 * it. neuklear_system.h includes this file itself, it is not meant to be included
 * by programs.
 *
 *     window     (folders windows, linux, macos) opens windows, reads input and
 *                shows a frame that lies in memory. It knows only this file.
 *     renderer   (folders processor, opengl, direct3d, vulkan) draws the
 *                interface and shows it. It knows nothing about input.
 *     connection (files like neuklear_system_wgl.h, one for a system and a way to
 *                draw) opens the renderer for the window of that system.
 *
 * A new way to draw needs a folder here and its lines in neuklear_system_graphics.h
 * and, for its public functions, neuklear_system_graphics_api.h. The windows stay
 * as they are.
 */

/* Every renderer begins with this. */
struct nkp_renderer {
    const struct nkp_renderer_calls *call;
};

struct nkp_renderer_calls {
    /* The window shows the frame of gui, also whenever the system asks for it.
     * Otherwise the renderer shows its picture by itself, and the frame says how
     * opaque each pixel is. */
    int uses_frame;

    void (*close)(struct nkp_renderer *r);
    /* Now the program may draw. */
    void (*begin)(struct nkp_renderer *r, int width, int height);
    /* Draws the interface into the window and calls nk_clear(). */
    void (*draw)(struct nkp_renderer *r, struct nk_software_context *gui,
        struct nk_color background);
    void (*show)(struct nkp_renderer *r);

    /* Draws one surface of the interface, a floating window of a dock, into
     * memory with the same format as the frame of gui. The window shows it. See
     * nk_software_draw_surface(). */
    void (*draw_surface)(struct nkp_renderer *r,
        struct nk_software_context *gui, int surface, void *pixels, int width,
        int height, unsigned pitch, int left, int top,
        struct nk_color background);

    /* Letters and pictures, see nk_software_set_fonts() and its relatives. */
    int (*set_fonts)(struct nkp_renderer *r, struct nk_software_context *gui,
        const struct nk_software_font *fonts, int count);
    struct nk_image (*add_image)(struct nkp_renderer *r,
        struct nk_software_context *gui, const void *rgba, int width,
        int height);
    void (*remove_image)(struct nkp_renderer *r,
        struct nk_software_context *gui, struct nk_image image);
};

/* What the system knows a window by. Each of them defines its own. */
struct nkp_native;

/* What nk_system_open() and its relatives ask for. */
struct nkp_wish {
    /* Called before there is a window, may change how it will look. NULL if any
     * window is good. Returns 0 on failure. */
    int (*prepare)(struct nkp_wish *wish, struct nkp_native *native);
    /* Returns NULL on failure. */
    struct nkp_renderer *(*open)(struct nkp_wish *wish,
        const struct nkp_native *native);
    int major, minor; /* the version, if the renderer has several */
    void *prepared; /* what prepare() keeps for open() */
    struct nk_system *owner; /* the new window belongs to it, or NULL */
    int blocks; /* and the owner takes no input meanwhile */
};

/* Each system has these two. */
static struct nk_system *nkp_open(const char *title, int width, int height,
    struct nkp_wish *wish);
/* Puts the frame of gui on the screen. */
static void nkp_show_frame(struct nk_system *p);
