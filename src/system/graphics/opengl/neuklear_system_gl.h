/*
 * neuklear_system_gl.h - OpenGL behind a window. neuklear_system_graphics.h
 * includes this file itself, it is not meant to be included by programs.
 *
 * The interface is laid over what the program has drawn. There are two ways to
 * do it, each in a file of its own:
 *     neuklear_system_gl_vertices.h  the graphics card draws the interface;
 *         taken if the program has NK_INCLUDE_VERTEX_BUFFER_OUTPUT
 *     neuklear_system_gl_picture.h   neuklear_software.h draws it into a
 *         transparent picture, which goes to the graphics card as a whole
 * The state of OpenGL is afterwards the one that the program has left.
 *
 * The context itself is different on each system: neuklear_system_wgl.h, _glx.h and
 * _nsgl.h define struct nkp_gl_context, what can be done with it, and
 *     nkp_gl_prepare()  before there is a window, see struct nkp_wish
 *     nkp_gl_connect()  gives the window a context
 */
#if defined(_WIN32)
#include "neuklear_system_wgl.h"
#elif defined(__APPLE__)
#include "neuklear_system_nsgl.h"
#else
#include "neuklear_system_glx.h"
#endif

#include "neuklear_system_gl_functions.h"
#include "neuklear_system_gl_state.h"

#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#include "neuklear_system_gl_vertices.h"
#else
#include "neuklear_system_gl_picture.h"
#endif

static void
nkp_gl_close(struct nkp_card *card)
{
    struct nkp_gl *gl = (struct nkp_gl*)card;
    nkp_gl_use_context(&gl->context);
    nkp_gl_stop(gl);
    nkp_gl_close_context(&gl->context);
    free(gl);
}

static void
nkp_gl_begin(struct nkp_card *card, int width, int height)
{
    struct nkp_gl_context *context = &((struct nkp_gl*)card)->context;
    nkp_gl_use_context(context);
    nkp_gl_resize_context(context, width, height);
}

static void
nkp_gl_show(struct nkp_card *card)
{
    nkp_gl_swap(&((struct nkp_gl*)card)->context);
}

static const struct nkp_card_calls nkp_gl_calls = {
    nkp_gl_close,
    nkp_gl_begin,
    nkp_gl_show
#ifdef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
    ,
    nkp_gl_add_texture,
    nkp_gl_update_texture,
    nkp_gl_remove_texture,
    nkp_gl_find_texture,
    nkp_gl_start_view,
    nkp_gl_draw,
    nkp_gl_end_view
#endif
};

/* Takes over the context, which is the current one, also on failure. Returns
 * NULL if OpenGL is older than wanted or does not work. */
static struct nkp_card*
nkp_gl_open(const struct nkp_gl_context *context, int major, int minor)
{
    struct nkp_gl *gl = (struct nkp_gl*)calloc(1, sizeof(*gl));
    struct nkp_gl_context own = *context;
    if (gl) {
        gl->card.call = &nkp_gl_calls;
        gl->context = own;
        if (nkp_gl_ask(&gl->call, major, minor)) {
            if (nkp_gl_start(gl)) return &gl->card;
            nkp_gl_stop(gl);
        }
        free(gl);
    }
    nkp_gl_close_context(&own);
    return 0;
}

static struct nkp_renderer*
nkp_gl_open_renderer(struct nkp_wish *wish, const struct nkp_native *native)
{
    struct nkp_gl_context context;
    memset(&context, 0, sizeof(context));
    if (nkp_gl_connect(&context, wish, native))
        return nkp_use_card(nkp_gl_open(&context, wish->major, wish->minor));
    nkp_gl_close_context(&context);
    return 0;
}

NK_API struct nk_system*
nk_system_open_gl(const char *title, int width, int height, int major,
    int minor)
{
    struct nkp_wish wish;
    memset(&wish, 0, sizeof(wish));
    wish.prepare = nkp_gl_prepare;
    wish.open = nkp_gl_open_renderer;
    wish.major = major;
    wish.minor = minor;
    nkp_gl_raise_version(&wish.major, &wish.minor);
    return nkp_open(title, width, height, &wish);
}
