/*
 * neuklear_system_nsgl.h - the OpenGL context of a window on macOS.
 * neuklear_system_gl.h includes this file itself, it is not meant to be
 * included by programs.
 *
 * macOS has OpenGL up to version 4.1. Apple calls it deprecated, but keeps it.
 */
#include <dlfcn.h>

struct nkp_gl_context {
    id context;
    int width, height;
};

NK_API nk_system_gl_proc
nk_system_gl_function(const char *name)
{
    static void *library;
    nk_system_gl_proc found = 0;
    if (!library) library = dlopen(
        "/System/Library/Frameworks/OpenGL.framework/OpenGL", RTLD_LAZY);
    /* C has no conversion from void* to a function, but POSIX promises that
     * both look the same */
    if (library && name) *(void**)&found = dlsym(library, name);
    return found;
}

static void
nkp_gl_use_context(const struct nkp_gl_context *g)
{
    id context = g->context;
    if (nkp_send(NKP_CLASS("NSOpenGLContext"), "currentContext") != context)
        nkp_send(context, "makeCurrentContext");
}

/* It does not notice by itself that the window has another size. */
static void
nkp_gl_resize_context(struct nkp_gl_context *g, int width, int height)
{
    if (width == g->width && height == g->height) return;
    g->width = width;
    g->height = height;
    nkp_send(g->context, "update");
}

static void
nkp_gl_swap(const struct nkp_gl_context *g)
{
    nkp_send(g->context, "flushBuffer");
}

static void
nkp_gl_close_context(struct nkp_gl_context *g)
{
    id context = g->context;
    g->context = 0;
    if (!context) return;
    if (nkp_send(NKP_CLASS("NSOpenGLContext"), "currentContext") == context)
        nkp_send(NKP_CLASS("NSOpenGLContext"), "clearCurrentContext");
    nkp_send(context, "clearDrawable");
    nkp_send(context, "release");
}

static int
nkp_gl_prepare(struct nkp_wish *wish, struct nkp_native *native)
{
    (void)wish; (void)native; /* any window is good */
    return 1;
}

/* A context of the core profile for a view that is already on the screen, made
 * the current one. Returns 0 on failure. */
static int
nkp_gl_connect(struct nkp_gl_context *g, const struct nkp_wish *wanted,
    const struct nkp_native *native)
{
    const int major = wanted->major, minor = wanted->minor;
    id view = native->view;
    unsigned int wish[12];
    id format, context;
    int no_waiting = 0, n = 0;
    if (major > 4 || (major == 4 && minor > 1)) return 0;
    wish[n++] = 99; /* NSOpenGLPFAOpenGLProfile: 3.2 or 4.1 */
    wish[n++] = major > 3 || minor > 2 ? 0x4100 : 0x3200;
    wish[n++] = 5;  /* NSOpenGLPFADoubleBuffer */
    wish[n++] = 8;  /* NSOpenGLPFAColorSize */
    wish[n++] = 24;
    wish[n++] = 12; /* NSOpenGLPFADepthSize */
    wish[n++] = 24;
    wish[n++] = 13; /* NSOpenGLPFAStencilSize */
    wish[n++] = 8;
    wish[n] = 0;
    format = NKP_CALL(id, (id, SEL, const unsigned int*))(
        nkp_send(NKP_CLASS("NSOpenGLPixelFormat"), "alloc"),
        NKP_SEL("initWithAttributes:"), wish);
    if (!format) return 0;
    context = NKP_CALL(id, (id, SEL, id, id))(
        nkp_send(NKP_CLASS("NSOpenGLContext"), "alloc"),
        NKP_SEL("initWithFormat:shareContext:"), format, (id)0);
    nkp_send(format, "release");
    if (!context) return 0;
    /* one pixel per unit of the window, as everywhere in this layer */
    nkp_send_bool(view, "setWantsBestResolutionOpenGLSurface:", NO);
    nkp_send_id(context, "setView:", view);
    nkp_send(context, "makeCurrentContext");
    /* nk_system_end_frame() waits by itself; both together would sometimes
     * leave out a frame */
    NKP_CALL(void, (id, SEL, const int*, long))(context,
        NKP_SEL("setValues:forParameter:"), &no_waiting,
        222l /* NSOpenGLContextParameterSwapInterval */);
    g->context = context;
    return 1;
}
