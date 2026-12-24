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

/* Whether a picture that is shown larger keeps its pixels as sharp squares, for pixel art
 * and the view of an old game. At first every picture is smooth. Shown smaller it is
 * always smooth, otherwise whole rows would be missing. It stays so for all windows and
 * after nk_software_update_image(). */
NK_API void nk_software_sharpen_image(struct nk_software_context *software,
    struct nk_image image, nk_bool sharp);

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
    int sharp; /* when it is enlarged */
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

#include "software/neuklear_software_pixels.h"
#include "software/neuklear_software_shapes.h"
#include "software/neuklear_software_paths.h"
#include "software/neuklear_software_text.h"
#include "software/neuklear_software_commands.h"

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

#include "software/neuklear_software_fonts.h"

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

#include "software/neuklear_software_pictures.h"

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
