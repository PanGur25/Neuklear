/*
 * Sequencer: what happens when, on a line of time. Every row has a name and a bar from
 * its first to its last frame; a row can be opened to change its curves.
 *
 * Needs the modules curve_editor and zoom_slider, in folders beside its own. Define the
 * implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #define NK_SEQUENCER_IMPLEMENTATION
 *     #include "nk_sequencer.h"
 *
 *     static struct nk_sequencer sequencer; // it is large
 *     static struct nk_sequence_item kinds[2];
 *     nk_sequence_item_init(&kinds[0], "Camera", 0, 30);
 *     nk_sequence_item_init(&kinds[1], "Music", 0, 30);
 *     nk_sequencer_init(&sequencer, 0, 1000);
 *     sequencer.kinds = kinds; // what the button + offers
 *     sequencer.kind_count = 2;
 *     nk_sequencer_add(&sequencer, &kinds[0]);
 *
 * Then every frame, in a row of your layout that is high enough:
 *
 *     nk_layout_row_dynamic(ctx, 300, 1);
 *     if (nk_sequencer_show(ctx, "scene", &sequencer) & NK_SEQUENCER_FRAME)
 *         show_frame(sequencer.frame);
 *
 * While your program plays, it changes "frame" itself.
 *
 * Mouse: a bar is moved in its middle and changed at its ends. The ruler on top sets
 * the frame. The wheel scrolls the rows, with Ctrl it zooms; the bar below or the
 * middle button chooses the visible part. A click on a name chooses the row for Copy and
 * Paste, the triangle or a double click opens it.
 *
 * Without a mouse: Enter on a bar, then the arrows move it, with Shift only its end.
 * Enter on the ruler, then the arrows change the frame.
 */
#ifndef NK_SEQUENCER_H_
#define NK_SEQUENCER_H_

#ifndef NK_CURVE_EDITOR_H_
#include "../curve_editor/nk_curve_editor.h"
#endif
#ifndef NK_ZOOM_SLIDER_H_
#include "../zoom_slider/nk_zoom_slider.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifndef NK_SEQUENCER_ITEMS
#define NK_SEQUENCER_ITEMS 64
#endif
#ifndef NK_SEQUENCER_CURVES
#define NK_SEQUENCER_CURVES 3 /* of one item */
#endif

/* Can be copied like any value. */
struct nk_sequence_item {
    char name[32];
    int start, end; /* frames, "end" is always larger */
    struct nk_color color;
    nk_bool open; /* the curves are seen */
    int curve_count;
    struct nk_curve curves[NK_SEQUENCER_CURVES]; /* x is the frame */
    struct nk_curve_editor editor; /* how they are seen */
    nk_handle userdata; /* of the program */
};

struct nk_sequencer {
    int frame, frame_min, frame_max;
    struct nk_sequence_item items[NK_SEQUENCER_ITEMS];
    int count;
    int selected; /* -1: none */
    const struct nk_sequence_item *kinds; /* of the program; 0: nothing can be added */
    int kind_count;
    nk_bool closed;     /* only the ruler is seen */
    float names_width;  /* pixels */
    float row_height, curves_height;
    struct nk_zoom_slider view; /* the visible part of all frames */

    /* private */
    int held, held_item; /* see enum nksq_hold */
    float held_at, held_begin;
    int held_start, held_end;
    struct nk_sequence_item copied;
    nk_bool has_copy;
};

/* What nk_sequencer_show() has changed. */
enum nk_sequencer_change {
    NK_SEQUENCER_FRAME  = 1,
    NK_SEQUENCER_ITEMS_CHANGED = 2, /* also one of the curves */
    NK_SEQUENCER_SELECTED = 4
};

NK_API void nk_sequence_item_init(struct nk_sequence_item*, const char *name, int start, int end);
/* Returns the new curve, NULL if there is no room. Its points are added with
 * nk_curve_add(); nk_curve_editor_fit() of "editor" shows all of them. */
NK_API struct nk_curve *nk_sequence_item_curve(struct nk_sequence_item*, const char *name, struct nk_color);

NK_API void nk_sequencer_init(struct nk_sequencer*, int frame_min, int frame_max);
/* All of these return the item, NULL if there is no room. */
NK_API struct nk_sequence_item *nk_sequencer_add(struct nk_sequencer*, const struct nk_sequence_item*);
NK_API struct nk_sequence_item *nk_sequencer_insert(struct nk_sequencer*, int index, const struct nk_sequence_item*);
NK_API void nk_sequencer_remove(struct nk_sequencer*, int index);
/* Which frames are seen. */
NK_API void nk_sequencer_look_at(struct nk_sequencer*, float first, float last);

/* Three numbers in a row of their own: the first frame, the present one, the last. */
NK_API int nk_sequencer_frames(struct nk_context*, struct nk_sequencer*);
/* Returns a sum of enum nk_sequencer_change. "id" is its name in the window. */
NK_API int nk_sequencer_show(struct nk_context*, const char *id, struct nk_sequencer*);

#ifdef __cplusplus
}
#endif

#endif /* NK_SEQUENCER_H_ */

#if defined(NK_SEQUENCER_IMPLEMENTATION) && !defined(NK_SEQUENCER_IMPLEMENTED_)
#define NK_SEQUENCER_IMPLEMENTED_

#ifndef NK_CURVE_EDITOR_IMPLEMENTATION
#define NK_CURVE_EDITOR_IMPLEMENTATION
#endif
#include "../curve_editor/nk_curve_editor.h"
#ifndef NK_ZOOM_SLIDER_IMPLEMENTATION
#define NK_ZOOM_SLIDER_IMPLEMENTATION
#endif
#include "../zoom_slider/nk_zoom_slider.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "items.c"
#include "ruler.c"
#include "rows.c"
#include "view.c"

#endif /* NK_SEQUENCER_IMPLEMENTATION */
