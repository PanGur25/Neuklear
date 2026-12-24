/*
 * neuklear_software.h - software renderer for Neuklear
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where a public domain dedication is not recognised, the MIT-0 licence
 * (MIT No Attribution) applies instead. No warranty of any kind.
 *
 * Draws a Neuklear frame with the CPU into memory supplied by the caller.
 * It knows nothing about windows, input or the operating system.
 *
 * Usage: include "neuklear.h" first, with these switches on:
 *     NK_INCLUDE_FIXED_TYPES, NK_INCLUDE_DEFAULT_ALLOCATOR,
 *     NK_INCLUDE_FONT_BAKING, NK_INCLUDE_DEFAULT_FONT
 * In exactly one .c file define NK_SOFTWARE_IMPLEMENTATION before including
 * this header. Link with the math library where that is a separate one.
 */
#ifndef NK_SOFTWARE_H_
#define NK_SOFTWARE_H_

/* Layout of one pixel. A pixel is an integer of bytesPerPixel bytes in the
 * byte order of the machine. "shift" is the lowest bit of a channel, "loss"
 * is how many low bits of the 8 bit value are dropped; 8 means that the
 * format does not have the channel. */
struct nk_software_pl {
    unsigned char bytesPerPixel; /* 1, 2 or 4 */
    unsigned char rshift, gshift, bshift, ashift;
    unsigned char rloss, gloss, bloss, aloss;
};

/* The member "ctx" is the Neuklear context to build the interface with; all
 * other members are private. */
struct nk_software_context;

/* fb:       frame memory, at least h * pitch bytes. Stays yours.
 * tex_mem:  not used any more, may be NULL. The letters have memory of their
 *           own, as much as they need.
 * pitch:    distance between two rows in bytes.
 * Returns NULL on bad arguments or when memory runs out. */
NK_API struct nk_software_context *nk_software_init(void *fb, void *tex_mem,
    unsigned int w, unsigned int h, unsigned int pitch,
    struct nk_software_pl pl);

/* Draws everything queued in ctx and then calls nk_clear() on it. With
 * enable_clear set the whole frame is filled with the colour first. */
NK_API void nk_software_render(const struct nk_software_context *software,
    struct nk_color clear, unsigned char enable_clear);

/* Draws one surface of the interface, see nk_select_surface(), into any other
 * frame of the same format: x and y are the place of its corner in the
 * interface. Unlike nk_software_render() it does not call nk_clear(), so that
 * several surfaces can be drawn; do this after the last one. */
NK_API void nk_software_draw_surface(const struct nk_software_context *software,
    int surface, void *fb, unsigned int w, unsigned int h,
    unsigned int pitch, int x, int y, struct nk_color clear);

/* Switches to another frame. With unusable arguments (a NULL buffer, say)
 * nothing is drawn until the next successful call. */
NK_API void nk_software_resize_fb(struct nk_software_context *software, void *fb,
    unsigned int w, unsigned int h, unsigned int pitch,
    struct nk_software_pl pl);

/* One font, or a part that belongs to the one before it. Fill it with zeros
 * first, only the height is always needed. */
struct nk_software_font {
    const void *ttf;      /* content of a TTF or OTF file, which may lie inside of
                           * the program; NULL stands for the built-in font */
    nk_size size;         /* of ttf in bytes */
    float height;         /* in pixels */
    const nk_rune *range; /* the letters: first and last of each group, 0 at the
                           * end. NULL: nk_font_default_glyph_ranges() */
    nk_bool joins;        /* the letters are added to the font before, so that
                           * both can stand in one text: symbols, for example */
    float down;           /* moves the letters down, up if it is less than 0 */
};

/* Changes the fonts of the interface. The first one is for everything, the
 * others are for nk_style_push_font(), nk_draw_text() and the like. Nothing of
 * the list has to live longer than the call. A letter that several joined
 * parts have is taken from the first of them.
 * Call it between two frames, after nk_software_render() and before the first
 * window. Pointers to the fonts before become invalid. Returns 0 and keeps the
 * old fonts when some data is not a font, memory runs out, or the letters need
 * more than a picture of 1024 * 4096 pixels. */
NK_API int nk_software_set_fonts(struct nk_software_context *software,
    const struct nk_software_font *fonts, int count);

/* A font by its place in that list. A joined part gives the font it belongs to.
 * NULL if there is none. */
NK_API const struct nk_user_font *nk_software_get_font(
    const struct nk_software_context *software, int place);

/* Gives the fonts of one interface to another one, for a second window. They are
 * not made again: both use the same memory until the last of them is closed or
 * gets other fonts. Between two frames of "to". Returns 0 on failure. */
NK_API int nk_software_share_fonts(struct nk_software_context *to,
    const struct nk_software_context *from);

/* The same with one font only. */
NK_API int nk_software_set_font(struct nk_software_context *software,
    const void *ttf, nk_size size, float height);

/* Makes a picture that the interface can show, with nk_image() or in a style.
 * Each pixel is four bytes: red, green, blue, opacity. They are copied. For a
 * part of the picture call nk_subimage_ptr() with its handle.ptr, w and h.
 * Without memory, or if a side is not 1 to 65535, the result shows nothing.
 * Pictures of other origin are not drawn. */
NK_API struct nk_image nk_software_add_image(
    struct nk_software_context *software, const void *rgba, int width, int height);

/* Puts other pixels into a part of a picture, or into all of it: "rgba" holds "width" x
 * "height" of them in the order of nk_software_add_image(), "x" and "y" are where they
 * go. They are copied, and every struct nk_image of the picture stays valid, so this is
 * good for a map or a game that changes in every frame. The size of a picture never
 * changes: for another one add a new picture and remove this one. Returns 0 and leaves
 * everything as it was if the part does not lie inside of the picture. */
NK_API int nk_software_update_image(struct nk_software_context *software,
    struct nk_image image, const void *rgba, int x, int y, int width, int height);

/* "to" can show the pictures of "from" too, for a second window. They still belong to
 * "from" alone. Call it with NULL before "from" is closed. Returns 0 if "from" itself
 * shows those of "to". */
NK_API int nk_software_share_images(struct nk_software_context *to,
    const struct nk_software_context *from);

/* Releases a picture earlier than nk_software_shutdown() does. */
NK_API void nk_software_remove_image(struct nk_software_context *software,
    struct nk_image image);

/* Releases the context; accepts NULL. */
NK_API void nk_software_shutdown(struct nk_software_context *software);

#endif /* NK_SOFTWARE_H_ */

#if defined(NK_SOFTWARE_IMPLEMENTATION) && !defined(NK_SOFTWARE_IMPLEMENTED_)
#define NK_SOFTWARE_IMPLEMENTED_

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Limits for the letters: every graphics card holds a picture of this height,
 * and a single letter has to fit into its width, which is 512 or 1024. */
#define RFB_ATLAS_HEIGHT 4096
#define RFB_LARGEST_FONT 256
/* Shapes that may overlap themselves are collected in a row of flags. The
 * row lives on the stack, so wider shapes are drawn in vertical strips. */
#define RFB_STRIP 1024
/* Curves and arcs become polylines. The point limit is derived from the
 * largest shapes that 16 bit coordinates allow and this deviation. */
#define RFB_FLATNESS 0.03
#define RFB_MAX_POINTS 2048
/* A filled path looks at this many points of a pixel in each direction. */
#define RFB_FINE 16

/* Half-open rectangle: x1 and y1 are the first column and row outside. */
struct rfb_box { int x0, y0, x1, y1; };

struct rfb_target {
    nk_byte *pixels;
    nk_size pitch;
    int width, height;
    struct nk_software_pl pl;
};

struct rfb_atlas {
    const nk_byte *cover;
    int width, height;
    struct nk_vec2 white; /* where a pixel is fully covered, 0 to 1 */
    unsigned number; /* another one after each change of the font */
};

/* The fonts of an interface with everything they need. */
struct rfb_fonts {
    int users; /* interfaces that have them */
    struct nk_font_atlas made;
    struct rfb_atlas atlas;
    int count; /* as many as there were in the list */
    const struct nk_user_font **list;
    nk_rune *ranges;
    nk_byte *cover;
};

/* Its address is the handle of the image. */
struct rfb_picture {
    struct rfb_picture *next;
    int width, height;
    unsigned number; /* another one after each change */
    nk_byte *pixels; /* red, green, blue, opacity */
};

struct nk_software_context {
    struct nk_context ctx;
    struct rfb_fonts *fonts;
    struct rfb_target target;
    struct rfb_atlas atlas; /* that of the fonts, with a number of its own */
    struct rfb_picture *pictures;
    const struct nk_software_context *lender; /* its pictures are shown too, or NULL */
};

/* State of one frame. */
struct rfb_canvas {
    struct rfb_target to;
    int x, y; /* place of the first pixel in the interface */
    struct rfb_atlas atlas;
    const struct nk_software_context *software; /* has the pictures */
    struct rfb_box clip;
};

/* A colour together with its value in the format of the target. */
struct rfb_ink {
    struct nk_color color;
    nk_uint packed;
};

/* ---------------------------------------------------------------- numbers */

static int
rfb_min(int a, int b)
{
    return a < b ? a : b;
}

static int
rfb_max(int a, int b)
{
    return a > b ? a : b;
}

static struct rfb_box
rfb_box(int x0, int y0, int x1, int y1)
{
    struct rfb_box b;
    b.x0 = x0; b.y0 = y0; b.x1 = x1; b.y1 = y1;
    return b;
}

static struct rfb_box
rfb_common(struct rfb_box a, struct rfb_box b)
{
    return rfb_box(rfb_max(a.x0, b.x0), rfb_max(a.y0, b.y0),
        rfb_min(a.x1, b.x1), rfb_min(a.y1, b.y1));
}

static int
rfb_is_empty(struct rfb_box b)
{
    return b.x0 >= b.x1 || b.y0 >= b.y1;
}

/* Double to int with the range limited to what coordinates can need. */
static int
rfb_int(double v)
{
    if (!(v > -1.0e6)) return -1000000;
    if (v > 1.0e6) return 1000000;
    return (int)v;
}

/* First column whose centre is not left of the edge v. */
static int
rfb_first_centre(double v)
{
    return rfb_int(ceil(v - 0.5));
}

/* ----------------------------------------------------------------- pixels */

static nk_uint
rfb_put(unsigned value, int shift, int loss)
{
    if (loss >= 8) return 0;
    return ((nk_uint)value >> loss) << shift;
}

static unsigned
rfb_get(nk_uint pixel, int shift, int loss)
{
    unsigned top, v;
    if (loss >= 8) return 255;
    top = 255u >> loss;
    v = (unsigned)(pixel >> shift) & top;
    /* stretch short channels, so that full intensity stays 255 */
    return loss ? (v * 255u + top / 2u) / top : v;
}

static nk_uint
rfb_pack(const struct nk_software_pl *pl, struct nk_color c)
{
    return rfb_put(c.r, pl->rshift, pl->rloss) |
        rfb_put(c.g, pl->gshift, pl->gloss) |
        rfb_put(c.b, pl->bshift, pl->bloss) |
        rfb_put(c.a, pl->ashift, pl->aloss);
}

static struct rfb_ink
rfb_ink(const struct rfb_canvas *cv, struct nk_color c)
{
    struct rfb_ink ink;
    ink.color = c;
    ink.packed = rfb_pack(&cv->to.pl, c);
    return ink;
}

static unsigned
rfb_mix(unsigned over, unsigned under, unsigned alpha)
{
    return (over * alpha + under * (255u - alpha) + 127u) / 255u;
}

static struct rfb_box
rfb_whole(const struct rfb_canvas *cv)
{
    return rfb_box(cv->x, cv->y, cv->x + cv->to.width, cv->y + cv->to.height);
}

static nk_byte *
rfb_at(const struct rfb_canvas *cv, int x, int y)
{
    return cv->to.pixels + (nk_size)(y - cv->y) * cv->to.pitch +
        (nk_size)(x - cv->x) * cv->to.pl.bytesPerPixel;
}

/* memcpy: the caller's buffer may have any alignment. */
static nk_uint
rfb_load(const nk_byte *at, int size)
{
    if (size == 4) {
        nk_uint v;
        memcpy(&v, at, 4);
        return v;
    } else if (size == 2) {
        nk_ushort v;
        memcpy(&v, at, 2);
        return v;
    }
    return *at;
}

static void
rfb_store(nk_byte *at, int size, nk_uint pixel)
{
    if (size == 4) {
        memcpy(at, &pixel, 4);
    } else if (size == 2) {
        nk_ushort v = (nk_ushort)(pixel & 0xFFFFu);
        memcpy(at, &v, 2);
    } else {
        *at = (nk_byte)(pixel & 0xFFu);
    }
}

/* Puts ink on one pixel that is known to be inside the target. */
static void
rfb_touch(const struct rfb_canvas *cv, nk_byte *at, struct nk_color c,
    unsigned alpha)
{
    const struct nk_software_pl *pl = &cv->to.pl;
    nk_uint old, now;
    if (!alpha) return;
    old = rfb_load(at, pl->bytesPerPixel);
    now = rfb_put(rfb_mix(c.r, rfb_get(old, pl->rshift, pl->rloss), alpha),
        pl->rshift, pl->rloss);
    now |= rfb_put(rfb_mix(c.g, rfb_get(old, pl->gshift, pl->gloss), alpha),
        pl->gshift, pl->gloss);
    now |= rfb_put(rfb_mix(c.b, rfb_get(old, pl->bshift, pl->bloss), alpha),
        pl->bshift, pl->bloss);
    now |= rfb_put(rfb_mix(255, rfb_get(old, pl->ashift, pl->aloss), alpha),
        pl->ashift, pl->aloss);
    rfb_store(at, pl->bytesPerPixel, now);
}

/* ------------------------------------------------------------- rectangles */

/* Overwrites a box that is already inside the target. The first row grows
 * out of a single pixel by doubling, the others are copies of it. */
static void
rfb_flood(const struct rfb_canvas *cv, struct rfb_box b, nk_uint packed)
{
    nk_byte *first;
    nk_size done, total;
    int y;
    if (rfb_is_empty(b)) return;
    first = rfb_at(cv, b.x0, b.y0);
    done = cv->to.pl.bytesPerPixel;
    total = (nk_size)(b.x1 - b.x0) * done;
    rfb_store(first, cv->to.pl.bytesPerPixel, packed);
    while (done < total) {
        nk_size step = total - done < done ? total - done : done;
        memcpy(first + done, first, step);
        done += step;
    }
    for (y = b.y0 + 1; y < b.y1; ++y)
        memcpy(rfb_at(cv, b.x0, y), first, total);
}

/* Every solid area of every shape ends up here. */
static void
rfb_fill(const struct rfb_canvas *cv, struct rfb_box b,
    const struct rfb_ink *ink)
{
    int x, y;
    b = rfb_common(b, cv->clip);
    if (rfb_is_empty(b)) return;
    if (ink->color.a == 255) {
        rfb_flood(cv, b, ink->packed);
        return;
    }
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at = rfb_at(cv, b.x0, y);
        for (x = b.x0; x < b.x1; ++x) {
            rfb_touch(cv, at, ink->color, ink->color.a);
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

static void
rfb_gradient(const struct rfb_canvas *cv,
    const struct nk_command_rect_multi_color *q)
{
    /* corners in the order left top, right top, left bottom, right bottom */
    struct nk_color corner[4];
    double side[2][4];
    struct rfb_box b;
    int x, y, i;
    const int across = rfb_max(q->w - 1, 1);
    const int down = rfb_max(q->h - 1, 1);

    corner[0] = q->left;
    corner[1] = q->top;
    corner[2] = q->bottom;
    corner[3] = q->right;
    b = rfb_common(rfb_box(q->x, q->y, q->x + q->w, q->y + q->h), cv->clip);
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at;
        const double v = (double)(y - q->y) / down;
        if (b.x0 >= b.x1) return;
        for (i = 0; i < 2; ++i) {
            const struct nk_color hi = corner[i], lo = corner[i + 2];
            side[i][0] = hi.r + (lo.r - hi.r) * v;
            side[i][1] = hi.g + (lo.g - hi.g) * v;
            side[i][2] = hi.b + (lo.b - hi.b) * v;
            side[i][3] = hi.a + (lo.a - hi.a) * v;
        }
        at = rfb_at(cv, b.x0, y);
        for (x = b.x0; x < b.x1; ++x) {
            const double u = (double)(x - q->x) / across;
            nk_byte mixed[4];
            struct nk_color c;
            for (i = 0; i < 4; ++i)
                mixed[i] = (nk_byte)(side[0][i] +
                    (side[1][i] - side[0][i]) * u + 0.5);
            c.r = mixed[0]; c.g = mixed[1]; c.b = mixed[2]; c.a = mixed[3];
            rfb_touch(cv, at, c, c.a);
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

/* --------------------------------------------------------------- coverage */

/* How much of a pixel a shape covers, from the distance between its centre
 * and the edge of the shape (negative inside). 255 is all of it. */
static nk_byte
rfb_cover(double distance)
{
    const double part = 0.5 - distance;
    if (part <= 0) return 0;
    if (part >= 1) return 255;
    return (nk_byte)(part * 255 + 0.5);
}

/* Paints a row of coverage; cover[0] belongs to column x. Whole pixels in a
 * row go through rfb_fill, only the edges are blended one by one. */
static void
rfb_paint_cover(const struct rfb_canvas *cv, const nk_byte *cover, int count,
    int x, int y, const struct rfb_ink *ink)
{
    int i;
    if (y < cv->clip.y0 || y >= cv->clip.y1) return;
    i = rfb_max(cv->clip.x0 - x, 0);
    count = rfb_min(count, cv->clip.x1 - x);
    while (i < count) {
        const int start = i;
        if (cover[i] == 255) {
            while (i < count && cover[i] == 255) ++i;
            rfb_fill(cv, rfb_box(x + start, y, x + i, y + 1), ink);
        } else {
            if (cover[i])
                rfb_touch(cv, rfb_at(cv, x + i, y), ink->color,
                    rfb_mix(cover[i], 0, ink->color.a));
            ++i;
        }
    }
}

/* --------------------------------------------- rounded boxes and ellipses */

/* A box whose corners are quarters of an ellipse. Corner radii of half the
 * size make it a full ellipse, equal radii a rounded rectangle. */
struct rfb_shape {
    int x, y, w, h;
    double rx, ry;
};

static struct rfb_shape
rfb_rounded(int x, int y, int w, int h, int rounding)
{
    struct rfb_shape s;
    s.x = x; s.y = y; s.w = w; s.h = h;
    s.rx = rounding;
    if (s.rx > rfb_min(w, h) * 0.5)
        s.rx = rfb_min(w, h) * 0.5;
    s.ry = s.rx;
    return s;
}

static struct rfb_shape
rfb_ellipse(int x, int y, int w, int h)
{
    struct rfb_shape s;
    s.x = x; s.y = y; s.w = w; s.h = h;
    s.rx = w * 0.5;
    s.ry = h * 0.5;
    return s;
}

/* Coverage of one pixel of the shape; "cut" makes the shape smaller by that
 * much on every side. All four corners are folded onto the upper left one. */
static nk_byte
rfb_shape_cover(const struct rfb_shape *s, int column, int row, int cut)
{
    const double px = rfb_min(column, s->w - 1 - column) + 0.5 - cut;
    const double py = rfb_min(row, s->h - 1 - row) + 0.5 - cut;
    const double rx = s->rx - cut, ry = s->ry - cut;
    double dx, dy, across, along;
    if (px < 0 || py < 0) return 0;
    if (rx <= 0 || ry <= 0) return 255;
    dx = rx - px;
    dy = ry - py;
    if (dx <= 0 || dy <= 0) return 255;
    if (rx == ry) return rfb_cover(sqrt(dx * dx + dy * dy) - rx);
    /* an ellipse: the distance follows from the value and the slope of
     * its equation, exact enough close to the edge */
    dx /= rx;
    dy /= ry;
    across = sqrt(dx * dx + dy * dy);
    dx /= rx;
    dy /= ry;
    along = sqrt(dx * dx + dy * dy);
    return rfb_cover(across * (across - 1) / along);
}

/* Rows [from, to) of the shape without its core. The core lies "thick"
 * inside of the edge; 0 means that there is none. */
static void
rfb_shape_rows(const struct rfb_canvas *cv, const struct rfb_shape *s,
    const struct rfb_ink *ink, int thick, int from, int to)
{
    nk_byte cover[RFB_STRIP];
    /* columns of the left end; the right end is its mirror image */
    const int end = rfb_min(rfb_max(rfb_int(ceil(s->rx)), thick),
        (s->w + 1) / 2);
    int row, side, left, i;
    from = rfb_max(from, cv->clip.y0 - s->y);
    to = rfb_min(to, cv->clip.y1 - s->y);
    for (row = from; row < to; ++row) {
        const int y = s->y + row;
        for (side = 0; side < 2; ++side) {
            int first = side ? rfb_max(s->w - end, end) : 0;
            int last = side ? s->w : end;
            first = rfb_max(first, cv->clip.x0 - s->x);
            last = rfb_min(last, cv->clip.x1 - s->x);
            for (left = first; left < last; left += RFB_STRIP) {
                const int count = rfb_min(RFB_STRIP, last - left);
                for (i = 0; i < count; ++i) {
                    cover[i] = rfb_shape_cover(s, left + i, row, 0);
                    if (thick)
                        cover[i] = (nk_byte)(cover[i] - rfb_min(cover[i],
                            rfb_shape_cover(s, left + i, row, thick)));
                }
                rfb_paint_cover(cv, cover, count, s->x + left, y, ink);
            }
        }
        if (!thick || row < thick || row >= s->h - thick)
            rfb_fill(cv, rfb_box(s->x + end, y, s->x + s->w - end, y + 1),
                ink);
    }
}

static void
rfb_shape_fill(const struct rfb_canvas *cv, const struct rfb_shape *s,
    const struct rfb_ink *ink)
{
    const int corner = rfb_min(rfb_int(ceil(s->ry)), (s->h + 1) / 2);
    const int rest = rfb_max(s->h - corner, corner);
    if (s->w <= 0 || s->h <= 0) return;
    rfb_shape_rows(cv, s, ink, 0, 0, corner);
    rfb_fill(cv, rfb_box(s->x, s->y + corner, s->x + s->w, s->y + rest), ink);
    rfb_shape_rows(cv, s, ink, 0, rest, s->h);
}

/* The outline is the shape without its core. */
static void
rfb_shape_ring(const struct rfb_canvas *cv, const struct rfb_shape *s,
    const struct rfb_ink *ink, int thick)
{
    int band;
    if (s->w <= 0 || s->h <= 0) return;
    if (thick >= s->w - thick || thick >= s->h - thick) {
        rfb_shape_fill(cv, s, ink);
        return;
    }
    band = rfb_max(rfb_int(ceil(s->ry)), thick);
    if (band >= s->h - band) {
        rfb_shape_rows(cv, s, ink, thick, 0, s->h);
        return;
    }
    /* between the corners there are just two upright bars */
    rfb_shape_rows(cv, s, ink, thick, 0, band);
    rfb_fill(cv, rfb_box(s->x, s->y + band, s->x + thick,
        s->y + s->h - band), ink);
    rfb_fill(cv, rfb_box(s->x + s->w - thick, s->y + band, s->x + s->w,
        s->y + s->h - band), ink);
    rfb_shape_rows(cv, s, ink, thick, s->h - band, s->h);
}

/* ------------------------------------------------------------------ paths */

/* Points come either straight from a command or from flattening. */
struct rfb_path {
    const struct nk_vec2 *whole;
    const double *fine; /* x, y pairs; used when "whole" is NULL */
    int count;
};

static void
rfb_point(const struct rfb_path *p, int i, double *x, double *y)
{
    if (p->whole) {
        *x = p->whole[i].x;
        *y = p->whole[i].y;
    } else {
        *x = p->fine[2 * i];
        *y = p->fine[2 * i + 1];
    }
}

/* Visible area of a path widened by "margin" pixels. */
static struct rfb_box
rfb_path_area(const struct rfb_canvas *cv, const struct rfb_path *p,
    int margin)
{
    double x, y, x0, y0, x1, y1;
    int i;
    rfb_point(p, 0, &x0, &y0);
    x1 = x0; y1 = y0;
    for (i = 1; i < p->count; ++i) {
        rfb_point(p, i, &x, &y);
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
    }
    return rfb_common(cv->clip, rfb_box(
        rfb_int(floor(x0)) - margin, rfb_int(floor(y0)) - margin,
        rfb_int(ceil(x1)) + margin + 1, rfb_int(ceil(y1)) + margin + 1));
}

static int
rfb_count_bits(unsigned v)
{
    int n = 0;
    for (; v; v &= v - 1) ++n;
    return n;
}

/* Even-odd fill. Vertices are pixel corners. Every pixel is looked at in
 * RFB_FINE x RFB_FINE points, the share of points inside is its coverage.
 *
 * An edge that crosses a line of points flips all points to the right of
 * it. Within its own pixel that is a mask; the lowest bit is the last point
 * of the pixel and tells whether the pixels after it are flipped as well.
 * No sorting, no limit on edges. */
static void
rfb_path_fill(const struct rfb_canvas *cv, const struct rfb_path *p,
    const struct rfb_ink *ink)
{
    const unsigned all = (1ul << RFB_FINE) - 1;
    const int points = RFB_FINE * RFB_FINE;
    nk_ushort flips[RFB_STRIP], sum[RFB_STRIP];
    nk_byte cover[RFB_STRIP];
    struct rfb_box area;
    int left, y, i, line;
    if (p->count < 3) return;
    area = rfb_path_area(cv, p, 0);
    if (rfb_is_empty(area)) return;
    for (left = area.x0; left < area.x1; left += RFB_STRIP) {
        const int count = rfb_min(RFB_STRIP, area.x1 - left);
        for (y = area.y0; y < area.y1; ++y) {
            memset(sum, 0, (size_t)count * sizeof(sum[0]));
            for (line = 0; line < RFB_FINE; ++line) {
                const double height = y + (line + 0.5) / RFB_FINE;
                double ax, ay, bx, by;
                unsigned inside = 0;
                memset(flips, 0, (size_t)count * sizeof(flips[0]));
                rfb_point(p, p->count - 1, &ax, &ay);
                for (i = 0; i < p->count; ++i) {
                    rfb_point(p, i, &bx, &by);
                    if ((ay <= height) != (by <= height)) {
                        double x;
                        int at;
                        /* always from the upper end: neighbours that share
                         * an edge must round it the same way */
                        if (ay < by)
                            x = ax + (height - ay) * (bx - ax) / (by - ay);
                        else
                            x = bx + (height - by) * (ax - bx) / (ay - by);
                        x -= left;
                        if (x < 0) x = 0;
                        if (x < count) {
                            at = rfb_first_centre(x * RFB_FINE);
                            if (at < count * RFB_FINE)
                                flips[at / RFB_FINE] ^=
                                    (nk_ushort)(all >> (at % RFB_FINE));
                        }
                    }
                    ax = bx;
                    ay = by;
                }
                for (i = 0; i < count; ++i) {
                    inside = flips[i] ^ ((inside & 1) ? all : 0);
                    if (inside == all)
                        sum[i] = (nk_ushort)(sum[i] + RFB_FINE);
                    else if (inside)
                        sum[i] = (nk_ushort)(sum[i] + rfb_count_bits(inside));
                }
            }
            for (i = 0; i < count; ++i)
                cover[i] = (nk_byte)((sum[i] * 255 + points / 2) / points);
            rfb_paint_cover(cv, cover, count, left, y, ink);
        }
    }
}

/* Narrows [*lo, *hi] to the x that satisfy low <= slope * x + base <= high. */
static void
rfb_narrow(double slope, double base, double low, double high,
    double *lo, double *hi)
{
    double a, b;
    if (slope == 0) {
        if (base < low || base > high) *hi = *lo - 1;
        return;
    }
    a = (low - base) / slope;
    b = (high - base) / slope;
    if (a > b) { const double t = a; a = b; b = t; }
    if (a > *lo) *lo = a;
    if (b < *hi) *hi = b;
}

/* Columns [*from, *to) whose centres in row y are within "radius" of the
 * segment, which gives round ends and joins. */
static void
rfb_wide_row(double ax, double ay, double bx, double by, double radius,
    int y, int *from, int *to)
{
    const double row = y + 0.5;
    const double dx = bx - ax, dy = by - ay;
    const double squared = dx * dx + dy * dy;
    double lo = 1.0e9, hi = -1.0e9, drop, half;

    *from = *to = 0;
    drop = row - ay;
    if (drop >= -radius && drop <= radius) {
        half = sqrt(radius * radius - drop * drop);
        lo = ax - half;
        hi = ax + half;
    }
    drop = row - by;
    if (drop >= -radius && drop <= radius) {
        half = sqrt(radius * radius - drop * drop);
        if (bx - half < lo) lo = bx - half;
        if (bx + half > hi) hi = bx + half;
    }
    if (squared > 0) {
        /* the straight part: distance to the line and position along it */
        const double side = radius * sqrt(squared);
        double l = -1.0e9, h = 1.0e9;
        rfb_narrow(-dy, dx * (row - ay) + dy * ax, -side, side, &l, &h);
        rfb_narrow(dx, dy * (row - ay) - dx * ax, 0, squared, &l, &h);
        if (l <= h) {
            if (l < lo) lo = l;
            if (h > hi) hi = h;
        }
    }
    if (lo > hi) return;
    *from = rfb_first_centre(lo);
    *to = rfb_int(floor(hi - 0.5)) + 1;
}

/* Distance from a point to a segment. */
static double
rfb_distance(double x, double y, double ax, double ay, double bx, double by)
{
    const double dx = bx - ax, dy = by - ay;
    const double squared = dx * dx + dy * dy;
    double along = 0;
    if (squared > 0) {
        along = ((x - ax) * dx + (y - ay) * dy) / squared;
        if (along < 0) along = 0;
        if (along > 1) along = 1;
    }
    x -= ax + along * dx;
    y -= ay + along * dy;
    return sqrt(x * x + y * y);
}

/* All segments of a row are merged in the coverage before anything is
 * painted, so that joins and crossings are blended only once. */
static void
rfb_path_stroke(const struct rfb_canvas *cv, const struct rfb_path *p,
    const struct rfb_ink *ink, int thick, int closed)
{
    nk_byte cover[RFB_STRIP];
    const double radius = rfb_max(thick, 1) * 0.5;
    /* Odd widths are centred on pixels, even widths between them. */
    const double nudge = (rfb_max(thick, 1) & 1) ? 0.5 : 0.0;
    struct rfb_box area;
    int left, y, i, x;
    if (p->count < 1) return;
    area = rfb_path_area(cv, p, rfb_int(radius) + 2);
    if (rfb_is_empty(area)) return;
    for (left = area.x0; left < area.x1; left += RFB_STRIP) {
        const int count = rfb_min(RFB_STRIP, area.x1 - left);
        for (y = area.y0; y < area.y1; ++y) {
            double ax, ay, bx, by;
            memset(cover, 0, (size_t)count);
            rfb_point(p, closed ? p->count - 1 : 0, &ax, &ay);
            ax += nudge;
            ay += nudge;
            for (i = (closed || p->count == 1) ? 0 : 1; i < p->count; ++i) {
                int from, to;
                rfb_point(p, i, &bx, &by);
                bx += nudge;
                by += nudge;
                rfb_wide_row(ax, ay, bx, by, radius + 0.5, y, &from, &to);
                from = rfb_max(from - left, 0);
                to = rfb_min(to - left, count);
                for (x = from; x < to; ++x) {
                    nk_byte now;
                    if (cover[x] == 255) continue;
                    now = rfb_cover(rfb_distance(left + x + 0.5, y + 0.5,
                        ax, ay, bx, by) - radius);
                    if (now > cover[x]) cover[x] = now;
                }
                ax = bx;
                ay = by;
            }
            rfb_paint_cover(cv, cover, count, left, y, ink);
        }
    }
}

static void
rfb_line(const struct rfb_canvas *cv, const struct nk_command_line *l)
{
    const struct rfb_ink ink = rfb_ink(cv, l->color);
    struct nk_vec2 ends[2];
    struct rfb_path p;
    ends[0] = l->begin;
    ends[1] = l->end;
    p.whole = ends; p.fine = 0; p.count = 2;
    rfb_path_stroke(cv, &p, &ink, l->line_thickness, 0);
}

/* ------------------------------------------------------- curves and arcs */

static void
rfb_curve(const struct rfb_canvas *cv, const struct nk_command_curve *q)
{
    double fine[2 * RFB_MAX_POINTS];
    const struct rfb_ink ink = rfb_ink(cv, q->color);
    struct rfb_path p;
    double x[4], y[4], bend = 0;
    int i, steps;

    x[0] = q->begin.x;   y[0] = q->begin.y;
    x[1] = q->ctrl[0].x; y[1] = q->ctrl[0].y;
    x[2] = q->ctrl[1].x; y[2] = q->ctrl[1].y;
    x[3] = q->end.x;     y[3] = q->end.y;
    /* A chord over the parameter step h is off by at most h * h / 8 times
     * the largest second derivative, which for a cubic is 6 times the
     * largest second difference of its control points. */
    for (i = 0; i < 2; ++i) {
        const double ddx = x[i] - 2 * x[i + 1] + x[i + 2];
        const double ddy = y[i] - 2 * y[i + 1] + y[i + 2];
        const double size = sqrt(ddx * ddx + ddy * ddy);
        if (size > bend) bend = size;
    }
    steps = rfb_int(ceil(sqrt(bend * 6 / (8 * RFB_FLATNESS))));
    steps = rfb_max(1, rfb_min(steps, RFB_MAX_POINTS - 1));
    for (i = 0; i <= steps; ++i) {
        const double t = (double)i / steps, s = 1 - t;
        const double b0 = s * s * s, b1 = 3 * s * s * t;
        const double b2 = 3 * s * t * t, b3 = t * t * t;
        fine[2 * i] = b0 * x[0] + b1 * x[1] + b2 * x[2] + b3 * x[3];
        fine[2 * i + 1] = b0 * y[0] + b1 * y[1] + b2 * y[2] + b3 * y[3];
    }
    p.whole = 0; p.fine = fine; p.count = steps + 1;
    rfb_path_stroke(cv, &p, &ink, q->line_thickness, 0);
}

/* A sector. thick < 0 fills it. */
static void
rfb_sector(const struct rfb_canvas *cv, int cx, int cy, int r,
    const float *angle, struct nk_color color, int thick)
{
    const double turn = 6.28318530717958647692;
    double fine[2 * RFB_MAX_POINTS];
    const struct rfb_ink ink = rfb_ink(cv, color);
    struct rfb_path p;
    double first = angle[0], sweep = (double)angle[1] - angle[0], step;
    int i, steps;

    /* also false for NaN; angles beyond this have no precision left */
    if (!(fabs(first) < 1.0e6 && fabs(sweep) < 2.0e6)) return;
    if (sweep > turn) sweep = turn;
    if (sweep < -turn) sweep = -turn;
    /* a chord over the angle s is off by r * (1 - cos(s / 2)) */
    step = r > 1 ? 2 * acos(1 - RFB_FLATNESS / r) : turn / 8;
    steps = rfb_int(ceil(fabs(sweep) / step));
    steps = rfb_max(1, rfb_min(steps, RFB_MAX_POINTS - 2));
    fine[0] = cx;
    fine[1] = cy;
    for (i = 0; i <= steps; ++i) {
        const double a = first + sweep * i / steps;
        fine[2 * i + 2] = cx + r * cos(a);
        fine[2 * i + 3] = cy + r * sin(a);
    }
    p.whole = 0; p.fine = fine; p.count = steps + 2;
    if (thick < 0) rfb_path_fill(cv, &p, &ink);
    else rfb_path_stroke(cv, &p, &ink, thick, 1);
}

/* -------------------------------------------------------- text and images */

/* Mean coverage of the atlas area [u0, u1) x [v0, v1); what lies outside of
 * the atlas counts as empty. */
static double
rfb_mean_cover(const struct rfb_atlas *a, double u0, double v0, double u1,
    double v1)
{
    const int x1 = rfb_min(rfb_int(ceil(u1)), a->width);
    const int y1 = rfb_min(rfb_int(ceil(v1)), a->height);
    const int x0 = rfb_max(rfb_int(floor(u0)), 0);
    double sum = 0;
    int x, y;
    for (y = rfb_max(rfb_int(floor(v0)), 0); y < y1; ++y) {
        const nk_byte *row = a->cover + (nk_size)y * (nk_size)a->width;
        const double tall = (v1 < y + 1 ? v1 : y + 1) - (v0 > y ? v0 : y);
        double line = 0;
        for (x = x0; x < x1; ++x)
            line += row[x] *
                ((u1 < x + 1 ? u1 : x + 1) - (u0 > x ? u0 : x));
        sum += line * tall;
    }
    return sum / ((u1 - u0) * (v1 - v0));
}

/* Colours an area through a piece of the atlas. Its size dw x dh is that before
 * it is turned. */
static void
rfb_stamp(const struct rfb_canvas *cv, int dx, int dy, int dw, int dh,
    int sx, int sy, int sw, int sh, struct nk_color color, enum nk_text_turn turn)
{
    const struct rfb_atlas *a = &cv->atlas;
    const int same = dw == sw && dh == sh, level = turn == NK_TEXT_LEVEL;
    const double fx = (double)sw / dw, fy = (double)sh / dh;
    struct rfb_box b;
    int x, y;
    b = rfb_common(rfb_box(dx, dy, dx + (level ? dw : dh), dy + (level ? dh : dw)),
        cv->clip);
    if (same && level) /* nothing to see beyond the edge of the atlas */
        b = rfb_common(b, rfb_box(dx - sx, dy - sy,
            dx - sx + a->width, dy - sy + a->height));
    if (rfb_is_empty(b)) return;
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at = rfb_at(cv, b.x0, y);
        for (x = b.x0; x < b.x1; ++x) {
            unsigned cover;
            int u = x - dx, v = y - dy; /* inside of the piece */
            if (turn == NK_TEXT_UPWARD) {u = dy + dw - 1 - y; v = x - dx;}
            if (turn == NK_TEXT_DOWNWARD) {u = y - dy; v = dx + dh - 1 - x;}
            if (same)
                cover = a->cover[(nk_size)(sy + v) *
                    (nk_size)a->width + (nk_size)(sx + u)];
            else
                cover = (unsigned)(rfb_mean_cover(a, sx + u * fx,
                    sy + v * fy, sx + (u + 1) * fx,
                    sy + (v + 1) * fy) + 0.5);
            rfb_touch(cv, at, color, rfb_mix(cover, 0, color.a));
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

static void
rfb_text(const struct rfb_canvas *cv, const struct nk_command_text *t)
{
    const struct nk_font *font;
    const struct rfb_atlas *a = &cv->atlas;
    const double end = (t->turn == NK_TEXT_LEVEL ? cv->clip.x1 - t->x : t->h) + 4096.0;
    double pen = 0, scale;
    int at = 0;

    if (!t->font || !t->font->userdata.ptr || !t->foreground.a) return;
    font = (const struct nk_font*)t->font->userdata.ptr;
    /* glyphs of a foreign atlas are not in our memory */
    if (font->texture.ptr) return;
    if (!(font->info.height > 0) || !(t->height > 0)) return;
    scale = (double)t->height / font->info.height;
    while (at < t->length && pen < end) {
        const struct nk_font_glyph *g;
        nk_rune rune = 0;
        int x, y, w, h, sx, sy, sw, sh, along, across;
        const int used = nk_utf_decode(t->string + at, &rune, t->length - at);
        if (used <= 0) break; /* the last sequence is cut off */
        at += used;
        g = nk_font_find_glyph(font, rune);
        if (!g) continue;
        sx = rfb_int(floor(g->u0 * (double)a->width + 0.5));
        sy = rfb_int(floor(g->v0 * (double)a->height + 0.5));
        sw = rfb_int(floor(g->u1 * (double)a->width + 0.5)) - sx;
        sh = rfb_int(floor(g->v1 * (double)a->height + 0.5)) - sy;
        along = rfb_int(floor(pen + g->x0 * scale + 0.5));
        across = rfb_int(floor(g->y0 * scale + 0.5));
        w = rfb_max(rfb_int(floor((g->x1 - g->x0) * scale + 0.5)), 1);
        h = rfb_max(rfb_int(floor((g->y1 - g->y0) * scale + 0.5)), 1);
        pen += g->xadvance * scale;
        if (sw <= 0 || sh <= 0) continue;
        x = t->x + along;
        y = t->y + across;
        if (t->turn == NK_TEXT_UPWARD) {
            x = t->x + across;
            y = t->y + t->h - along - w;
        } else if (t->turn == NK_TEXT_DOWNWARD) {
            x = t->x + t->w - across - h;
            y = t->y + along;
        }
        rfb_stamp(cv, x, y, w, h, sx, sy, sw, sh, t->foreground, t->turn);
    }
}

/* The mean colour of a rectangle of a picture that lies inside of it. */
static struct nk_color
rfb_mean_color(const struct rfb_picture *p, double u0, double v0, double u1,
    double v1)
{
    const int x1 = rfb_min(rfb_int(ceil(u1)), p->width);
    const int y1 = rfb_min(rfb_int(ceil(v1)), p->height);
    const int x0 = rfb_int(floor(u0));
    double sum[4] = {0, 0, 0, 0};
    struct nk_color c = {0, 0, 0, 0};
    int x, y;
    for (y = rfb_int(floor(v0)); y < y1; ++y) {
        const nk_byte *at = p->pixels +
            ((nk_size)y * (nk_size)p->width + (nk_size)x0) * 4;
        const double tall = (v1 < y + 1 ? v1 : y + 1) - (v0 > y ? v0 : y);
        for (x = x0; x < x1; ++x, at += 4) {
            /* what cannot be seen has no say in the colour */
            const double part = at[3] * tall *
                ((u1 < x + 1 ? u1 : x + 1) - (u0 > x ? u0 : x));
            sum[0] += at[0] * part;
            sum[1] += at[1] * part;
            sum[2] += at[2] * part;
            sum[3] += part;
        }
    }
    if (sum[3] > 0) {
        c.r = (nk_byte)(sum[0] / sum[3] + 0.5);
        c.g = (nk_byte)(sum[1] / sum[3] + 0.5);
        c.b = (nk_byte)(sum[2] / sum[3] + 0.5);
        c.a = (nk_byte)(sum[3] / ((u1 - u0) * (v1 - v0)) + 0.5);
    }
    return c;
}

/* Which part of a row or column of "size" pixels shows up in pixel "at" of
 * "count". It is at least one pixel wide, so enlarged pictures are smooth. */
static void
rfb_footprint(int at, int count, int size, double *from, double *to)
{
    const double step = (double)size / count;
    const double middle = (at + 0.5) * step, half = (step > 1 ? step : 1) / 2;
    *from = middle - half > 0 ? middle - half : 0;
    *to = middle + half < size ? middle + half : size;
}

static void
rfb_draw_picture(const struct rfb_canvas *cv, const struct rfb_picture *p,
    const struct nk_command_image *i)
{
    const int sx = i->img.region[0], sy = i->img.region[1];
    const int sw = i->img.region[2], sh = i->img.region[3];
    const int same = i->w == sw && i->h == sh;
    const struct rfb_box b = rfb_common(rfb_box(i->x, i->y, i->x + i->w,
        i->y + i->h), cv->clip);
    int x, y;
    if (rfb_is_empty(b) || sx + sw > p->width || sy + sh > p->height) return;
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at = rfb_at(cv, b.x0, y);
        double v0 = 0, v1 = 0, u0, u1;
        rfb_footprint(y - i->y, i->h, sh, &v0, &v1);
        for (x = b.x0; x < b.x1; ++x) {
            struct nk_color c;
            if (same) {
                memcpy(&c, p->pixels + ((nk_size)(sy + y - i->y) *
                    (nk_size)p->width + (nk_size)(sx + x - i->x)) * 4, 4);
            } else {
                rfb_footprint(x - i->x, i->w, sw, &u0, &u1);
                c = rfb_mean_color(p, sx + u0, sy + v0, sx + u1, sy + v1);
            }
            c.r = (nk_byte)rfb_mix(c.r, 0, i->col.r);
            c.g = (nk_byte)rfb_mix(c.g, 0, i->col.g);
            c.b = (nk_byte)rfb_mix(c.b, 0, i->col.b);
            rfb_touch(cv, at, c, rfb_mix(c.a, 0, i->col.a));
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

static struct rfb_picture*
rfb_find_picture(const struct nk_software_context *software, const void *handle)
{
    for (; software; software = software->lender) {
        struct rfb_picture *p = software->pictures;
        while (p && p != handle) p = p->next;
        if (p) return p;
    }
    return 0;
}

static void
rfb_image(const struct rfb_canvas *cv, const struct nk_command_image *i)
{
    const nk_ushort *region = i->img.region;
    const struct rfb_picture *p;
    if (!i->w || !i->h || !region[2] || !region[3] || !i->col.a) return;
    if (!i->img.handle.ptr) { /* from our own atlas, such as the mouse cursors */
        rfb_stamp(cv, i->x, i->y, i->w, i->h,
            region[0], region[1], region[2], region[3], i->col,
            NK_TEXT_LEVEL);
        return;
    }
    p = rfb_find_picture(cv->software, i->img.handle.ptr);
    if (p) rfb_draw_picture(cv, p, i);
}

/* --------------------------------------------------------------- commands */

static void
rfb_path_command(const struct rfb_canvas *cv, const struct nk_vec2 *points,
    int count, struct nk_color color, int thick, int closed)
{
    const struct rfb_ink ink = rfb_ink(cv, color);
    struct rfb_path p;
    p.whole = points; p.fine = 0; p.count = count;
    if (thick < 0) rfb_path_fill(cv, &p, &ink);
    else rfb_path_stroke(cv, &p, &ink, thick, closed);
}

static void
rfb_execute(struct rfb_canvas *cv, const struct nk_command *cmd)
{
    switch (cmd->type) {
    case NK_COMMAND_SCISSOR: {
        const struct nk_command_scissor *s =
            (const struct nk_command_scissor*)cmd;
        cv->clip = rfb_common(rfb_whole(cv),
            rfb_box(s->x, s->y, s->x + s->w, s->y + s->h));
    } break;
    case NK_COMMAND_LINE:
        rfb_line(cv, (const struct nk_command_line*)cmd);
        break;
    case NK_COMMAND_CURVE:
        rfb_curve(cv, (const struct nk_command_curve*)cmd);
        break;
    case NK_COMMAND_RECT: {
        const struct nk_command_rect *r = (const struct nk_command_rect*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, r->color);
        const struct rfb_shape s =
            rfb_rounded(r->x, r->y, r->w, r->h, r->rounding);
        rfb_shape_ring(cv, &s, &ink, rfb_max(r->line_thickness, 1));
    } break;
    case NK_COMMAND_RECT_FILLED: {
        const struct nk_command_rect_filled *r =
            (const struct nk_command_rect_filled*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, r->color);
        const struct rfb_shape s =
            rfb_rounded(r->x, r->y, r->w, r->h, r->rounding);
        rfb_shape_fill(cv, &s, &ink);
    } break;
    case NK_COMMAND_RECT_MULTI_COLOR:
        rfb_gradient(cv, (const struct nk_command_rect_multi_color*)cmd);
        break;
    case NK_COMMAND_CIRCLE: {
        const struct nk_command_circle *c =
            (const struct nk_command_circle*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, c->color);
        const struct rfb_shape s = rfb_ellipse(c->x, c->y, c->w, c->h);
        rfb_shape_ring(cv, &s, &ink, rfb_max(c->line_thickness, 1));
    } break;
    case NK_COMMAND_CIRCLE_FILLED: {
        const struct nk_command_circle_filled *c =
            (const struct nk_command_circle_filled*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, c->color);
        const struct rfb_shape s = rfb_ellipse(c->x, c->y, c->w, c->h);
        rfb_shape_fill(cv, &s, &ink);
    } break;
    case NK_COMMAND_ARC: {
        const struct nk_command_arc *a = (const struct nk_command_arc*)cmd;
        rfb_sector(cv, a->cx, a->cy, a->r, a->a, a->color,
            a->line_thickness);
    } break;
    case NK_COMMAND_ARC_FILLED: {
        const struct nk_command_arc_filled *a =
            (const struct nk_command_arc_filled*)cmd;
        rfb_sector(cv, a->cx, a->cy, a->r, a->a, a->color, -1);
    } break;
    case NK_COMMAND_TRIANGLE: {
        const struct nk_command_triangle *t =
            (const struct nk_command_triangle*)cmd;
        struct nk_vec2 v[3];
        v[0] = t->a; v[1] = t->b; v[2] = t->c;
        rfb_path_command(cv, v, 3, t->color, t->line_thickness, 1);
    } break;
    case NK_COMMAND_TRIANGLE_FILLED: {
        const struct nk_command_triangle_filled *t =
            (const struct nk_command_triangle_filled*)cmd;
        struct nk_vec2 v[3];
        v[0] = t->a; v[1] = t->b; v[2] = t->c;
        rfb_path_command(cv, v, 3, t->color, -1, 1);
    } break;
    case NK_COMMAND_POLYGON: {
        const struct nk_command_polygon *p =
            (const struct nk_command_polygon*)cmd;
        rfb_path_command(cv, p->points, p->point_count, p->color,
            p->line_thickness, 1);
    } break;
    case NK_COMMAND_POLYGON_FILLED: {
        const struct nk_command_polygon_filled *p =
            (const struct nk_command_polygon_filled*)cmd;
        rfb_path_command(cv, p->points, p->point_count, p->color, -1, 1);
    } break;
    case NK_COMMAND_POLYLINE: {
        const struct nk_command_polyline *p =
            (const struct nk_command_polyline*)cmd;
        rfb_path_command(cv, p->points, p->point_count, p->color,
            p->line_thickness, 0);
    } break;
    case NK_COMMAND_TEXT:
        rfb_text(cv, (const struct nk_command_text*)cmd);
        break;
    case NK_COMMAND_IMAGE:
        rfb_image(cv, (const struct nk_command_image*)cmd);
        break;
    case NK_COMMAND_NOP:
    case NK_COMMAND_CUSTOM: /* there is no canvas to hand to the callback */
    default:
        break;
    }
}

/* ------------------------------------------------------------- public part */

/* Fails, and leaves a target that swallows everything, on bad arguments. */
static int
rfb_set_target(struct rfb_target *to, void *fb, unsigned int w,
    unsigned int h, unsigned int pitch, struct nk_software_pl pl)
{
    const unsigned int limit = 0x7FFFFFFFu;
    memset(to, 0, sizeof(*to));
    to->pl.bytesPerPixel = 4;
    if (!fb || w > limit || h > limit) return 0;
    if (pl.bytesPerPixel != 1 && pl.bytesPerPixel != 2 &&
        pl.bytesPerPixel != 4) return 0;
    if (w > pitch / pl.bytesPerPixel) return 0;
    /* a channel outside of 32 bits does not exist */
    if (pl.rshift > 31) pl.rloss = 8;
    if (pl.gshift > 31) pl.gloss = 8;
    if (pl.bshift > 31) pl.bloss = 8;
    if (pl.ashift > 31) pl.aloss = 8;
    to->pixels = (nk_byte*)fb;
    to->pitch = pitch;
    to->width = (int)w;
    to->height = (int)h;
    to->pl = pl;
    return 1;
}

/* ------------------------------------------------------------------ fonts */

/* How many numbers a range has, the 0 at the end included. Returns 0 if they
 * are no pairs, stand in a wrong order or are no letters. */
static int
rfb_range_length(const nk_rune *range)
{
    int n = 0;
    for (; range[n]; n += 2)
        if (range[n+1] < range[n] || range[n+1] > 0x10FFFF) return 0;
    return n ? n + 1 : 0;
}

/* Returns how many numbers all ranges have, -1 if the list is unusable. */
static int
rfb_check_fonts(const struct nk_software_font *fonts, int count)
{
    int total = 0, i;
    if (!fonts || count < 1 || fonts[0].joins) return -1;
    for (i = 0; i < count; ++i) {
        const struct nk_software_font *f = &fonts[i];
        if (!(f->height >= 1.0f && f->height <= RFB_LARGEST_FONT)) return -1;
        if (f->ttf && f->size < 12) return -1;
        if (f->range) {
            const int length = rfb_range_length(f->range);
            if (!length || length > 0x10000 || total > 0x100000) return -1;
            total += length;
        }
    }
    return total;
}

/* Gives them back; the last user releases them. */
static void
rfb_free_fonts(struct rfb_fonts *f)
{
    if (--f->users > 0) return;
    if (f->made.permanent.free) nk_font_atlas_clear(&f->made);
    free((void*)f->list);
    free(f->ranges);
    free(f->cover);
    free(f);
}

/* Adds one entry of the list; range is a copy that stays. */
static int
rfb_add_font(struct rfb_fonts *f, const struct nk_software_font *from,
    const nk_rune *range)
{
    struct nk_font_config config = nk_font_config(from->height);
    const int before = f->made.font_num;
    struct nk_font *font;
    /* One atlas pixel per screen pixel: glyphs can be copied unfiltered. */
    config.oversample_h = 1;
    config.oversample_v = 1;
    config.pixel_snap = 1;
    config.merge_mode = from->joins ? 1 : 0;
    if (range) config.range = range;
    /* the data is only copied, the function just does not say so */
    font = from->ttf ?
        nk_font_atlas_add_from_memory(&f->made, (void*)from->ttf, from->size,
            from->height, &config) :
        nk_font_atlas_add_default(&f->made, from->height, &config);
    if (f->made.font_num == before) return 0;
    /* a joined part has no font of its own */
    f->list[f->count] = font ? &font->handle : f->list[f->count-1];
    f->count++;
    return 1;
}

/* Moves the letters of each part as its entry says. */
static void
rfb_move_letters(struct rfb_fonts *f, const struct nk_software_font *fonts)
{
    struct nk_font *font = 0;
    nk_rune at = 0;
    int i;
    for (i = 0; i < f->count; ++i) {
        const nk_rune *range = fonts[i].range ? fonts[i].range :
            nk_font_default_glyph_ranges();
        nk_rune end;
        if (!fonts[i].joins) {
            font = (struct nk_font*)f->list[i]->userdata.ptr;
            at = 0;
        }
        for (end = at; range[0]; range += 2) end += range[1] - range[0] + 1;
        for (; at < end; ++at) {
            font->glyphs[at].y0 += fonts[i].down;
            font->glyphs[at].y1 += fonts[i].down;
        }
    }
}

/* Bakes all fonts of the list into one atlas. Returns NULL on failure. */
static struct rfb_fonts*
rfb_bake(const struct nk_software_font *fonts, int count)
{
    const int numbers = rfb_check_fonts(fonts, count);
    struct rfb_fonts *f;
    struct rfb_atlas *atlas;
    const void *image;
    nk_rune *range;
    nk_size size;
    int i;

    if (numbers < 0) return 0;
    f = (struct rfb_fonts*)calloc(1, sizeof(*f));
    if (!f) return 0;
    f->users = 1;
    atlas = &f->atlas;
    f->list = (const struct nk_user_font**)calloc((size_t)count,
        sizeof(*f->list));
    f->ranges = (nk_rune*)malloc(((size_t)numbers + 1) * sizeof(nk_rune));
    if (!f->list || !f->ranges) goto failed;

    nk_font_atlas_init_default(&f->made);
    nk_font_atlas_begin(&f->made);
    range = f->ranges;
    for (i = 0; i < count; ++i) {
        const int length = fonts[i].range ? rfb_range_length(fonts[i].range) : 0;
        if (length)
            memcpy(range, fonts[i].range, (size_t)length * sizeof(nk_rune));
        if (!rfb_add_font(f, &fonts[i], length ? range : 0)) goto failed;
        range += length;
    }
    image = nk_font_atlas_bake(&f->made, &atlas->width, &atlas->height,
        NK_FONT_ATLAS_ALPHA8);
    if (!image || atlas->width <= 0 || atlas->height <= 0 ||
        atlas->height > RFB_ATLAS_HEIGHT) goto failed;
    size = (nk_size)atlas->width * (nk_size)atlas->height;
    f->cover = (nk_byte*)malloc(size);
    if (!f->cover) goto failed;
    memcpy(f->cover, image, size);
    atlas->cover = f->cover;
    atlas->white.x = ((float)f->made.custom.x + 0.5f) / (float)atlas->width;
    atlas->white.y = ((float)f->made.custom.y + 0.5f) / (float)atlas->height;
    /* a zero handle marks our own atlas in image commands */
    nk_font_atlas_end(&f->made, nk_handle_ptr(0), 0);
    nk_font_atlas_cleanup(&f->made); /* the files are not needed any more */
    rfb_move_letters(f, fonts);
    return f;

failed:
    rfb_free_fonts(f);
    return 0;
}

NK_API struct nk_software_context*
nk_software_init(void *fb, void *tex_mem, unsigned int w, unsigned int h,
    unsigned int pitch, struct nk_software_pl pl)
{
    struct nk_software_context *r;
    struct nk_software_font font;

    (void)tex_mem;
    if (!fb) return 0;
    r = (struct nk_software_context*)calloc(1, sizeof(*r));
    if (!r) return 0;
    if (!rfb_set_target(&r->target, fb, w, h, pitch, pl)) {
        free(r);
        return 0;
    }

    memset(&font, 0, sizeof(font));
    font.height = 13;
    r->fonts = rfb_bake(&font, 1);
    if (!r->fonts) {
        free(r);
        return 0;
    }
    r->atlas = r->fonts->atlas;
    if (!nk_init_default(&r->ctx, r->fonts->list[0])) {
        rfb_free_fonts(r->fonts);
        free(r);
        return 0;
    }
    r->atlas.number = 1;
    r->ctx.turns_text = nk_true;
    nk_style_load_all_cursors(&r->ctx, r->fonts->made.cursors);
    nk_set_display_size(&r->ctx, (float)w, (float)h);
    return r;
}

static void
rfb_use_fonts(struct nk_software_context *software, struct rfb_fonts *fonts)
{
    const unsigned number = software->atlas.number + 1;
    /* the new pointers must not show one that is hidden now */
    const nk_bool is_visible = software->ctx.style.cursor_visible;
    rfb_free_fonts(software->fonts);
    software->fonts = fonts;
    software->atlas = fonts->atlas;
    software->atlas.number = number;
    nk_style_load_all_cursors(&software->ctx, fonts->made.cursors);
    software->ctx.style.cursor_visible = is_visible;
    nk_style_set_font(&software->ctx, fonts->list[0]);
}

NK_API int
nk_software_set_fonts(struct nk_software_context *software,
    const struct nk_software_font *list, int count)
{
    struct rfb_fonts *fonts = software ? rfb_bake(list, count) : 0;
    if (!fonts) return 0;
    rfb_use_fonts(software, fonts);
    return 1;
}

NK_API int
nk_software_share_fonts(struct nk_software_context *to,
    const struct nk_software_context *from)
{
    if (!to || !from) return 0;
    if (to->fonts == from->fonts) return 1;
    ++from->fonts->users;
    rfb_use_fonts(to, from->fonts);
    return 1;
}

NK_API int
nk_software_set_font(struct nk_software_context *software, const void *ttf,
    nk_size size, float height)
{
    struct nk_software_font font;
    memset(&font, 0, sizeof(font));
    font.ttf = ttf;
    font.size = size;
    font.height = height;
    return nk_software_set_fonts(software, &font, 1);
}

NK_API const struct nk_user_font*
nk_software_get_font(const struct nk_software_context *software, int place)
{
    if (!software || place < 0 || place >= software->fonts->count) return 0;
    return software->fonts->list[place];
}

NK_API void
nk_software_resize_fb(struct nk_software_context *software, void *fb,
    unsigned int w, unsigned int h, unsigned int pitch,
    struct nk_software_pl pl)
{
    if (!software) return;
    rfb_set_target(&software->target, fb, w, h, pitch, pl);
    nk_set_display_size(&software->ctx, (float)software->target.width,
        (float)software->target.height);
}

static void
rfb_draw_commands(const struct nk_software_context *software,
    struct rfb_canvas *cv, struct nk_color clear, int enable_clear)
{
    /* the interface promises not to change the renderer, but walking the
     * command list needs a modifiable Neuklear context */
    struct nk_context *ctx = (struct nk_context*)&software->ctx;
    const struct nk_command *cmd;
    cv->atlas = software->atlas;
    cv->software = software;
    cv->clip = rfb_whole(cv);
    if (enable_clear)
        rfb_flood(cv, cv->clip, rfb_pack(&cv->to.pl, clear));
    nk_foreach(cmd, ctx)
        rfb_execute(cv, cmd);
}

NK_API void
nk_software_render(const struct nk_software_context *software,
    struct nk_color clear, unsigned char enable_clear)
{
    struct rfb_canvas cv;
    if (!software) return;
    memset(&cv, 0, sizeof(cv));
    cv.to = software->target;
    rfb_draw_commands(software, &cv, clear, enable_clear);
    nk_clear((struct nk_context*)&software->ctx);
}

NK_API void
nk_software_draw_surface(const struct nk_software_context *software,
    int surface, void *fb, unsigned int w, unsigned int h,
    unsigned int pitch, int x, int y, struct nk_color clear)
{
    struct rfb_canvas cv;
    if (!software) return;
    memset(&cv, 0, sizeof(cv));
    cv.x = x;
    cv.y = y;
    if (!rfb_set_target(&cv.to, fb, w, h, pitch, software->target.pl)) return;
    nk_select_surface((struct nk_context*)&software->ctx, surface);
    rfb_draw_commands(software, &cv, clear, 1);
}

NK_API struct nk_image
nk_software_add_image(struct nk_software_context *software, const void *rgba,
    int width, int height)
{
    struct rfb_picture *p;
    struct nk_image image;
    nk_size size;
    memset(&image, 0, sizeof(image));
    if (!software || !rgba || width < 1 || height < 1 || width > 0xFFFF ||
        height > 0xFFFF) return image;
    size = (nk_size)width * (nk_size)height;
    if (size > (nk_size)-1 / 4) return image;
    p = (struct rfb_picture*)calloc(1, sizeof(*p));
    if (!p) return image;
    p->pixels = (nk_byte*)malloc(size * 4);
    if (!p->pixels) {
        free(p);
        return image;
    }
    memcpy(p->pixels, rgba, size * 4);
    p->width = width;
    p->height = height;
    p->next = software->pictures;
    software->pictures = p;
    return nk_subimage_ptr(p, (nk_ushort)width, (nk_ushort)height,
        nk_rect(0, 0, (float)width, (float)height));
}

NK_API int
nk_software_update_image(struct nk_software_context *software, struct nk_image image,
    const void *rgba, int x, int y, int width, int height)
{
    struct rfb_picture *p = software ? software->pictures : 0;
    int row;
    while (p && p != image.handle.ptr) p = p->next;
    if (!p || !rgba || x < 0 || y < 0 || width < 1 || height < 1 ||
        width > p->width - x || height > p->height - y) return 0;
    for (row = 0; row < height; ++row)
        memcpy(p->pixels + ((nk_size)(y + row) * (nk_size)p->width + (nk_size)x) * 4,
            (const nk_byte*)rgba + (nk_size)row * (nk_size)width * 4, (nk_size)width * 4);
    ++p->number;
    return 1;
}

NK_API int
nk_software_share_images(struct nk_software_context *to,
    const struct nk_software_context *from)
{
    const struct nk_software_context *at;
    if (!to) return 0;
    for (at = from; at; at = at->lender) if (at == to) return 0;
    to->lender = from;
    return 1;
}

NK_API void
nk_software_remove_image(struct nk_software_context *software,
    struct nk_image image)
{
    struct rfb_picture **link, *p;
    if (!software) return;
    link = &software->pictures;
    while (*link && *link != image.handle.ptr) link = &(*link)->next;
    p = *link;
    if (!p) return;
    *link = p->next;
    free(p->pixels);
    free(p);
}

NK_API void
nk_software_shutdown(struct nk_software_context *software)
{
    if (!software) return;
    while (software->pictures)
        nk_software_remove_image(software, nk_image_ptr(software->pictures));
    nk_free(&software->ctx);
    rfb_free_fonts(software->fonts);
    free(software);
}

#endif /* NK_SOFTWARE_IMPLEMENTATION */
