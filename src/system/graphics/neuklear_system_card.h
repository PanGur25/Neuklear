/*
 * neuklear_system_card.h - what all renderers with a graphics card have in common.
 * neuklear_system_graphics.h includes this file itself, it is not meant to be
 * included by programs.
 *
 *     neuklear_system_card_vertices.h  turns the interface into triangles
 *     neuklear_system_card_textures.h  letters and pictures on the card
 *     opengl, direct3d, vulkan         what differs from one way to another
 *
 * Without NK_INCLUDE_VERTEX_BUFFER_OUTPUT there is only OpenGL, and the
 * processor draws the interface: see neuklear_system_gl_picture.h.
 */

/* The part of the interface that is drawn. */
struct nkp_view {
    int left, top, width, height;
};

/* One corner of a triangle. */
struct nkp_vertex {
    float at[2];
    float uv[2];
    nk_byte color[4]; /* red, green, blue, opacity; not multiplied */
};

/* Triangles for the card: struct nkp_vertex and nk_draw_index. */
struct nkp_mesh {
    const void *corners, *order;
    nk_size corners_size, order_size; /* in bytes, not 0 */
};

/* One command of the interface. */
struct nkp_part {
    nk_handle texture;
    int straight; /* its colours are not multiplied by their opacity */
    int sharp; /* its pixels are squares when it is enlarged */
    struct rfb_box box; /* nothing is drawn outside, never empty */
    unsigned first, count; /* in the order */
};

/* Every way to the card begins with this. */
struct nkp_card {
    struct nkp_renderer renderer; /* what the window sees */
    const struct nkp_card_calls *call;
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    nk_handle letters;
    unsigned letters_number; /* which font it is, see struct rfb_atlas */
    struct nkp_texture *textures;
    nk_byte *pixels; /* a picture multiplied by its opacity, kept to use it again */
    nk_size pixels_room;
    int has_memory; /* what nk_convert() makes, kept to use it again */
    struct nk_buffer commands, corners, order;
#endif
};

/* What every way has to be able to do. */
struct nkp_card_calls {
    void (*close)(struct nkp_card *card);
    /* Now the program draws, then the interface, then it is shown. */
    void (*begin)(struct nkp_card *card, int width, int height);
    void (*show)(struct nkp_card *card);

#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    /* Red, green, blue multiplied by the opacity, and that. Smaller copies are
     * for pictures that are shown smaller. The pointer is NULL on failure. */
    nk_handle (*add_texture)(struct nkp_card *card, const nk_byte *rgba,
        int width, int height, int has_smaller);
    /* New pixels for a texture with smaller copies, of the same size; without them
     * the copies are out of date. Returns 0 if they are not there. */
    int (*update_texture)(struct nkp_card *card, nk_handle texture,
        const nk_byte *rgba, int width, int height, int with_smaller);
    void (*remove_texture)(struct nkp_card *card, nk_handle texture);
    /* The texture of the program that an image means, NULL if there is none. */
    nk_handle (*find_texture)(struct nkp_card *card, nk_handle image);

    /* Between these two only draw() and the ones above are called. The view
     * goes to the window or, if pixels is not NULL, into memory: 32 bits per
     * pixel, red in the third byte if is_bgra, first row on top. Returns 0 on
     * failure, then the other two are not called. */
    int (*start_view)(struct nkp_card *card, const struct nkp_view *view,
        const struct nkp_mesh *mesh, int is_in_memory);
    void (*draw)(struct nkp_card *card, const struct nkp_part *part);
    void (*end_view)(struct nkp_card *card, void *pixels, unsigned pitch,
        int is_bgra);
#endif
};

/* These three are in neuklear_system_card_vertices.h and _textures.h or, without
 * vertices, in neuklear_system_gl_picture.h. */
static void nkp_card_draw(struct nkp_renderer *r,
    struct nk_software_context *gui, struct nk_color background);
static void nkp_card_draw_surface(struct nkp_renderer *r,
    struct nk_software_context *gui, int surface, void *pixels, int width,
    int height, unsigned pitch, int left, int top, struct nk_color background);
static void nkp_card_remove_image(struct nkp_renderer *r,
    struct nk_software_context *gui, struct nk_image image);

#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#include "neuklear_system_card_textures.h"
#include "neuklear_system_card_vertices.h"
#endif

/* ----------------------------------------------- what the window works with */

static void
nkp_card_close(struct nkp_renderer *r)
{
    struct nkp_card *card = (struct nkp_card*)r;
    card->call->close(card);
}

static void
nkp_card_begin(struct nkp_renderer *r, int width, int height)
{
    struct nkp_card *card = (struct nkp_card*)r;
    card->call->begin(card, width, height);
}

static void
nkp_card_show(struct nkp_renderer *r)
{
    struct nkp_card *card = (struct nkp_card*)r;
    card->call->show(card);
}

static const struct nkp_renderer_calls nkp_card_calls_of_window = {
    0,
    nkp_card_close,
    nkp_card_begin,
    nkp_card_draw,
    nkp_card_show,
    nkp_card_draw_surface,
    nkp_processor_set_fonts,
    nkp_processor_add_image,
    nkp_card_remove_image
};

/* The one of a window, NULL if the processor draws there. */
static struct nkp_card*
nkp_get_card(const struct nk_system *p)
{
    return p && p->renderer->call == &nkp_card_calls_of_window ?
        (struct nkp_card*)p->renderer : 0;
}

/* The card as a renderer for a window; NULL stays NULL. */
static struct nkp_renderer*
nkp_use_card(struct nkp_card *card)
{
    (void)&nkp_get_card; /* a program without a card of its own asks for none */
    if (!card) return 0;
    card->renderer.call = &nkp_card_calls_of_window;
    return &card->renderer;
}
