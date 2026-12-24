/*
 * Curve editor: values that change along an axis, for example with the time. Several
 * curves in one field, their points are moved with the mouse.
 *
 * Define the implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #define NK_CURVE_EDITOR_IMPLEMENTATION
 *     #include "nk_curve_editor.h"
 *
 *     static struct nk_curve height;
 *     struct nk_curve_editor editor;
 *     nk_curve_init(&height, "Height", nk_rgb(255, 0, 0), NK_CURVE_SMOOTH);
 *     nk_curve_add(&height, nk_vec2(0, 0.2f));
 *     nk_curve_add(&height, nk_vec2(60, 0.8f));
 *     nk_curve_editor_init(&editor);
 *     nk_curve_editor_fit(&editor, &height, 1);
 *
 * Then every frame, as a widget in a row of your layout:
 *
 *     nk_curve_editor_show(ctx, &editor, &height, 1);
 *
 * and anywhere, also without an interface:
 *
 *     y = nk_curve_value(&height, x);
 *
 * Mouse: drag a point; click it with Shift to take several, or drag a box around
 * them. A double click makes a new point in the nearest curve. The right button opens
 * a menu. The wheel zooms, with Shift only up and down; the middle button moves the view.
 *
 * Keyboard: Delete removes the chosen points. After Enter the arrows move them, with
 * Shift the arrows to the sides choose another point.
 */
#ifndef NK_CURVE_EDITOR_H_
#define NK_CURVE_EDITOR_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifndef NK_CURVE_POINTS
#define NK_CURVE_POINTS 32 /* of one curve */
#endif
#ifndef NK_CURVE_EDITOR_CHOSEN
#define NK_CURVE_EDITOR_CHOSEN 64 /* that are moved together */
#endif

/* The way from one point to the next. */
enum nk_curve_kind {
    NK_CURVE_STEP,   /* the value stays, then it jumps */
    NK_CURVE_LINEAR,
    NK_CURVE_SMOOTH  /* flat at the points */
};

/* Can be copied like any value. */
struct nk_curve {
    char name[24];
    struct nk_color color;
    enum nk_curve_kind kind;
    nk_bool hidden;
    int count;
    struct nk_vec2 points[NK_CURVE_POINTS]; /* sorted by x */
};

struct nkce_choice { /* private: a point that is chosen */
    int curve, point;
    struct nk_vec2 from;
};

struct nk_curve_editor {
    struct nk_vec2 low, high; /* the part that is seen, y goes upwards */
    nk_bool fixed_x;          /* the program alone decides what is seen of x */
    struct nk_vec2 step;      /* points stop at multiples of it, 0: anywhere */
    struct nk_vec2 least, most; /* points stay inside; both the same: no limit */
    float mark_from, mark_to; /* a brighter part; both the same: none */
    int grid;                 /* lines are at least so many pixels apart, 0: no grid */

    /* private */
    struct nkce_choice chosen[NK_CURVE_EDITOR_CHOSEN];
    int chosen_count;
    int held; /* see enum nkce_hold */
    struct nkce_choice grabbed;
    struct nk_vec2 held_at;  /* value under the mouse at first */
    struct nk_vec2 box_from; /* on the screen */
    int menu_curve;
};

NK_API void nk_curve_init(struct nk_curve*, const char *name, struct nk_color, enum nk_curve_kind);
/* Returns the place among the points, -1 if there is no room. */
NK_API int nk_curve_add(struct nk_curve*, struct nk_vec2 point);
NK_API void nk_curve_remove(struct nk_curve*, int point);
/* Outside of the points the first or last value goes on; 0 without points. */
NK_API float nk_curve_value(const struct nk_curve*, float x);

NK_API void nk_curve_editor_init(struct nk_curve_editor*);
/* Shows all points, with a little room around them. */
NK_API void nk_curve_editor_fit(struct nk_curve_editor*, const struct nk_curve*, int count);
/* Returns nk_true when a curve has changed. */
NK_API nk_bool nk_curve_editor_show(struct nk_context*, struct nk_curve_editor*, struct nk_curve*, int count);

#ifdef __cplusplus
}
#endif

#endif /* NK_CURVE_EDITOR_H_ */

#if defined(NK_CURVE_EDITOR_IMPLEMENTATION) && !defined(NK_CURVE_EDITOR_IMPLEMENTED_)
#define NK_CURVE_EDITOR_IMPLEMENTED_

#include <math.h>
#include <string.h>

#include "curve.c"
#include "choice.c"
#include "view.c"

#endif /* NK_CURVE_EDITOR_IMPLEMENTATION */
