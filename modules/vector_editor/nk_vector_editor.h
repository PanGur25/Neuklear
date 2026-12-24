/*
 * Vector editor: a path of curves (Bezier), drawn with a pen and changed by its
 * anchors and handles.
 *
 * Needs the module color_row in a folder beside its own. Define the implementation in
 * one .c file only:
 *
 *     #include "neuklear.h"
 *     #define NK_VECTOR_EDITOR_IMPLEMENTATION
 *     #include "nk_vector_editor.h"
 *
 *     static struct nk_vector_editor editor; // it is large, the steps to undo are in it
 *     nk_vector_editor_init(&editor);
 *
 * Then every frame, in the window or docked panel that is open:
 *
 *     nk_vector_editor_tools(ctx, &editor);   // buttons and settings
 *     nk_layout_row_dynamic(ctx, 320, 1);
 *     nk_vector_editor_canvas(ctx, &editor);  // the drawing, a widget like others
 *     nk_vector_editor_status(ctx, &editor);  // what is going on, and a short help
 *     if (editor.committed) save(&editor.path);
 *
 * nk_vector_path_flatten() makes a line of points out of the path for your own drawing.
 *
 * Select: drag anchors and handles, Shift+click or a box choose several anchors, Delete
 * removes them. Pen: a click makes an anchor, dragging pulls its handles out, with Shift
 * in steps of 45 degrees; a click on the first anchor closes the path. The wheel zooms,
 * the middle button moves the view. Ctrl+Z and Ctrl+R undo and redo.
 *
 * Without a mouse: Enter on the drawing, then the arrows move the chosen anchors; with
 * Shift the arrows to the sides choose another one.
 */
#ifndef NK_VECTOR_EDITOR_H_
#define NK_VECTOR_EDITOR_H_

#ifndef NK_COLOR_ROW_H_
#include "../color_row/nk_color_row.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef NK_VECTOR_ANCHORS
#define NK_VECTOR_ANCHORS 128
#endif
#ifndef NK_VECTOR_UNDO
#define NK_VECTOR_UNDO 32 /* steps */
#endif

/* What one handle does when the other one is moved. */
enum nk_vector_kind {
    NK_VECTOR_CORNER,  /* nothing */
    NK_VECTOR_ALIGNED, /* it turns, its length stays */
    NK_VECTOR_MIRRORED /* always the opposite */
};

struct nk_vector_anchor {
    struct nk_vec2 at;
    struct nk_vec2 in, out; /* handles, seen from the anchor; 0,0: none */
    enum nk_vector_kind kind;
    nk_bool selected;
};

/* Can be copied like any value. */
struct nk_vector_path {
    struct nk_vector_anchor anchors[NK_VECTOR_ANCHORS];
    int count;
    nk_bool closed;
};

enum nk_vector_tool {NK_VECTOR_SELECT, NK_VECTOR_PEN};

/* What was done, see nk_vector_action_name(). */
enum nk_vector_action {
    NK_VECTOR_NONE, NK_VECTOR_MOVE_ANCHOR, NK_VECTOR_MOVE_HANDLE, NK_VECTOR_ADD_ANCHOR,
    NK_VECTOR_CLOSE, NK_VECTOR_OPEN, NK_VECTOR_DELETE, NK_VECTOR_CHANGE_KIND,
    NK_VECTOR_ADD_HANDLES, NK_VECTOR_DELETE_HANDLES, NK_VECTOR_CLEAR, NK_VECTOR_SEED,
    NK_VECTOR_ACTIONS
};

/* It follows the style of the interface, which changes it in a block
 * "module vector_editor", until the program sets something else here. */
struct nk_vector_style {
    struct nk_color background, grid, border;
    struct nk_color line, anchor, anchor_border, selected, handle;
    float line_thickness, anchor_size, handle_size; /* pixels */
};

struct nk_vector_editor {
    struct nk_vector_path path;
    enum nk_vector_tool tool;
    enum nk_vector_kind kind; /* of new anchors */

    struct nk_vec2 scrolling; /* what lies in the upper left corner */
    float zoom, zoom_min, zoom_max;
    nk_bool show_grid, snap; /* snap: everything stops at the grid */
    float grid_size;
    struct nk_vector_style style;

    /* What happened in the last frame. */
    nk_bool changed;    /* the path is different, maybe the mouse still moves it */
    nk_bool committed;  /* a step is finished, it can be undone */
    nk_bool wants_mouse, wants_keyboard; /* the program should not use them */
    enum nk_vector_action last, active;
    int active_anchor;  /* -1: none */

    /* private */
    struct nk_vector_style last_style;
    struct nk_vector_path history[NK_VECTOR_UNDO + 1]; /* a ring */
    int history_begin, history_count, history_now;
    int held; /* see enum nkve_hold */
    struct nk_vec2 held_at, held_screen, held_from;
    struct nk_vector_path held_path;
    unsigned int frame; /* that the flags belong to */
};

NK_API void nk_vector_editor_init(struct nk_vector_editor*);

/* The same that the buttons do. */
NK_API void nk_vector_editor_clear(struct nk_vector_editor*);
NK_API void nk_vector_editor_seed(struct nk_vector_editor*); /* a path to try things with */
NK_API void nk_vector_editor_set_kind(struct nk_vector_editor*, enum nk_vector_kind); /* of the selected anchors */
NK_API void nk_vector_editor_add_handles(struct nk_vector_editor*); /* selected ones, or all if none is */
NK_API void nk_vector_editor_delete_handles(struct nk_vector_editor*);
NK_API void nk_vector_editor_delete(struct nk_vector_editor*); /* selected anchors */
NK_API void nk_vector_editor_undo(struct nk_vector_editor*);
NK_API void nk_vector_editor_redo(struct nk_vector_editor*);
NK_API int nk_vector_editor_undo_steps(const struct nk_vector_editor*);
/* Call it after your program has changed the path itself: it becomes a step to undo. */
NK_API void nk_vector_editor_commit(struct nk_vector_editor*, enum nk_vector_action);
NK_API const char *nk_vector_action_name(enum nk_vector_action);

/* Any of them can be left out or stand elsewhere. */
NK_API void nk_vector_editor_tools(struct nk_context*, struct nk_vector_editor*);
NK_API nk_bool nk_vector_editor_canvas(struct nk_context*, struct nk_vector_editor*); /* returns "changed" */
NK_API void nk_vector_editor_status(struct nk_context*, const struct nk_vector_editor*);

/* Pieces between two anchors; a closed path has one more. */
NK_API int nk_vector_path_pieces(const struct nk_vector_path*);
/* A place on a piece, t from 0 to 1. */
NK_API struct nk_vec2 nk_vector_path_point(const struct nk_vector_path*, int piece, float t);
/* Fills "points", every curved piece becomes "steps" lines. Returns how many points there
 * are, never more than "room". */
NK_API int nk_vector_path_flatten(const struct nk_vector_path*, int steps, struct nk_vec2 *points, int room);

#ifdef __cplusplus
}
#endif

#endif /* NK_VECTOR_EDITOR_H_ */

#if defined(NK_VECTOR_EDITOR_IMPLEMENTATION) && !defined(NK_VECTOR_EDITOR_IMPLEMENTED_)
#define NK_VECTOR_EDITOR_IMPLEMENTED_

#ifndef NK_COLOR_ROW_IMPLEMENTATION
#define NK_COLOR_ROW_IMPLEMENTATION
#endif
#include "../color_row/nk_color_row.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "path.c"
#include "steps.c"
#include "actions.c"
#include "canvas_draw.c"
#include "canvas.c"
#include "tools.c"

#endif /* NK_VECTOR_EDITOR_IMPLEMENTATION */
