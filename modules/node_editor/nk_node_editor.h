/*
 * Node editor: boxes with your widgets inside, connected by links.
 *
 * Define the implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #define NK_NODE_EDITOR_IMPLEMENTATION
 *     #include "nk_node_editor.h"
 *
 *     static struct nk_node_editor editor;
 *     struct nk_node *a, *b;
 *     nk_node_editor_init(&editor);
 *     a = nk_node_editor_add(&editor, "Source", nk_rect(40, 10, 180, 220), 0, 1);
 *     b = nk_node_editor_add(&editor, "Result", nk_rect(400, 90, 180, 220), 2, 0);
 *     nk_node_editor_link(&editor, a->id, 0, b->id, 0);
 *
 * Then every frame:
 *
 *     if (nk_begin(ctx, "Nodes", bounds, NK_WINDOW_NO_SCROLLBAR))
 *         nk_node_editor_show(ctx, &editor, &program);
 *     nk_end(ctx);
 *
 * The editor is too large for the stack.
 * "program" has your functions that fill a node and the menu. It fills the window
 * or docked panel that is open.
 *
 * Drag from a connector on the right to one on the left to link two nodes. An
 * input holds one link: drag it away to take it off or to put it on another
 * input. The wheel zooms, the middle button moves the view, the right one opens
 * the menu. A node is moved by its title. Shift+click or a box choose several nodes,
 * they are moved together. A click on the small map brings that place into the middle.
 *
 * Colors and measures are in "style"; nk_node_editor_settings.h shows them all in a
 * window.
 */
#ifndef NK_NODE_EDITOR_H_
#define NK_NODE_EDITOR_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Define other numbers before every #include of this file if these are too small. */
#ifndef NK_NODE_EDITOR_NODES
#define NK_NODE_EDITOR_NODES 256
#endif
#ifndef NK_NODE_EDITOR_LINKS
#define NK_NODE_EDITOR_LINKS 512
#endif

struct nk_node {
    int id; /* of its own in this editor, never 0 */
    char title[32];
    struct nk_rect bounds; /* before zoom and scrolling */
    int input_count, output_count;
    nk_handle userdata; /* for the program */

    /* Arrays of the program with one element for each slot, or 0. */
    const char *const *input_names, *const *output_names;
    const struct nk_color *input_colors, *output_colors; /* a link has that of its output */
    nk_bool chosen; /* one of several that are moved together */

    /* set by the editor */
    char name[32]; /* of the panel */
    struct nk_node *next, *prev;
    struct nk_vec2 dragged_from;
};

/* From an output to an input; the slots are counted from 0, from the top. */
struct nk_node_link {
    int from_id, from_slot;
    int to_id, to_slot;
};

/* How it looks and feels. Lengths are pixels at a zoom of 1. The colors, thicknesses
 * and radii follow the style of the interface, which changes them in a block
 * "module node_editor", until the program sets others here. */
struct nk_node_editor_style {
    struct nk_color background, grid;
    struct nk_color selected_node_border, node_border;
    struct nk_color selection, selection_border; /* the box that chooses nodes */
    struct nk_color slot;          /* for nodes without colors of their own */
    struct nk_color focus_border;  /* around everything while the window is active */

    struct nk_rect minimap; /* left, top, right, bottom as parts of the space, 0 to 1 */
    float line_thickness, grid_size, rounding;
    float zoom_ratio;       /* how much one step of the wheel changes */
    float zoom_lerp_factor; /* the part of the way in each frame, 1: at once */
    float selected_border_thickness, border_thickness;
    float slot_radius, slot_hover_factor;
    float zoom_min, zoom_max;
    float snap;             /* nodes stop at multiples of it, 0: anywhere */
    nk_bool straight_links;
    nk_bool allow_box;      /* several nodes can be chosen with a box */
    nk_bool show_minimap;
    nk_bool names_on_hover; /* names of slots only under the mouse */
};

struct nk_node_editor {
    /* From the lowest to the one on top: for (n = editor.begin; n; n = n->next) */
    struct nk_node *begin, *end;
    int node_count;
    struct nk_node_link links[NK_NODE_EDITOR_LINKS];
    int link_count;
    struct nk_node *selected; /* or 0 */
    nk_bool show_grid;
    struct nk_vec2 scrolling; /* what lies in the upper left corner */
    float zoom;
    struct nk_node_editor_style style;

    /* only for the editor */
    struct nk_node_editor_style last_style;
    struct nk_node nodes[NK_NODE_EDITOR_NODES]; /* id 0: a free place */
    int last_id;
    nk_bool linking; /* a link hangs on the mouse, it starts here: */
    int linking_id, linking_slot;
    struct nk_user_font font; /* the one of the program, zoomed */
    int held; /* what the mouse does, see enum nkne_hold */
    struct nk_vec2 held_at;
    int held_id;
    float shown_zoom, wanted_zoom;
    struct nk_vec2 zoom_at;
    nk_bool fit;
};

/* What the program does; each function may be 0. */
struct nk_node_program {
    /* The widgets inside of a node. Style and font are zoomed already, multiply
     * the heights of rows by "zoom". */
    void (*content)(struct nk_context*, struct nk_node*, float zoom, void *userdata);
    /* The first lines of the menu, such as "New" and "Remove". "at" is where the
     * menu was opened, for the bounds of a new node. */
    void (*menu)(struct nk_context*, struct nk_node_editor*, struct nk_vec2 at,
        void *userdata);
    void *userdata;
};

NK_API void nk_node_editor_init(struct nk_node_editor*);

/* Returns 0 if there is no room. A longer title is cut. */
NK_API struct nk_node *nk_node_editor_add(struct nk_node_editor*, const char *title,
    struct nk_rect bounds, int input_count, int output_count);

/* Removes a node and its links. Not from inside of nk_node_program::content. */
NK_API void nk_node_editor_remove(struct nk_node_editor*, int id);

NK_API struct nk_node *nk_node_editor_find(struct nk_node_editor*, int id);

/* Takes the place of the link that ended at this input before. Returns nk_false
 * if there is no such node or slot, or no room. */
NK_API nk_bool nk_node_editor_link(struct nk_node_editor*, int from_id, int from_slot,
    int to_id, int to_slot);

/* Removes the link that ends at an input, if there is one. */
NK_API void nk_node_editor_unlink(struct nk_node_editor*, int to_id, int to_slot);

/* Moves and zooms the view so that all nodes are seen. */
NK_API void nk_node_editor_fit(struct nk_node_editor*);

/* Call it between nk_begin() and nk_end(). "program" may be 0. */
NK_API void nk_node_editor_show(struct nk_context*, struct nk_node_editor*,
    const struct nk_node_program *program);

#ifdef __cplusplus
}
#endif

#endif /* NK_NODE_EDITOR_H_ */

#if defined(NK_NODE_EDITOR_IMPLEMENTATION) && !defined(NK_NODE_EDITOR_IMPLEMENTED_)
#define NK_NODE_EDITOR_IMPLEMENTED_
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "nodes.c"
#include "draw.c"
#include "node.c"
#include "minimap.c"
#include "view.c"
#endif
