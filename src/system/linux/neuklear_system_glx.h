/*
 * neuklear_system_glx.h - the OpenGL context of a window on Linux.
 * neuklear_system_x11.h includes this file itself, it is not meant to be
 * included by programs.
 *
 * libGL is loaded only when a window with OpenGL is opened, so other programs
 * do not depend on it, and its headers are not needed. The types of GLX are
 * plain pointers and numbers: a frame buffer configuration and a context are
 * void*, a drawable is a Window.
 */
#include <dlfcn.h>

struct nkp_glx {
    void *config, *context;
};

static struct {
    void *library;
    void (*(*GetProcAddressARB)(const unsigned char *name))(void);
    void **(*ChooseFBConfig)(Display*, int screen, const int *wish, int *count);
    XVisualInfo *(*GetVisualFromFBConfig)(Display*, void *config);
    void *(*GetCurrentContext)(void);
    int (*MakeCurrent)(Display*, Window, void *context);
    void (*SwapBuffers)(Display*, Window);
    void (*DestroyContext)(Display*, void *context);
} nkp_glx_system;

static int
nkp_glx_load(void)
{
    void *library = nkp_glx_system.library;
    if (library) return 1;
    library = dlopen("libGL.so.1", RTLD_LAZY | RTLD_GLOBAL);
    if (!library) return 0;
    /* C has no conversion from void* to a function, but POSIX promises that
     * both look the same */
#define NKP_GLX_LOAD(name) \
    *(void**)&nkp_glx_system.name = dlsym(library, "glX" #name); \
    if (!nkp_glx_system.name) { dlclose(library); return 0; }
    NKP_GLX_LOAD(GetProcAddressARB)
    NKP_GLX_LOAD(ChooseFBConfig)
    NKP_GLX_LOAD(GetVisualFromFBConfig)
    NKP_GLX_LOAD(GetCurrentContext)
    NKP_GLX_LOAD(MakeCurrent)
    NKP_GLX_LOAD(SwapBuffers)
    NKP_GLX_LOAD(DestroyContext)
#undef NKP_GLX_LOAD
    nkp_glx_system.library = library;
    return 1;
}

NK_API nk_system_gl_proc
nk_system_gl_function(const char *name)
{
    if (!name || !nkp_glx_load()) return 0;
    return nkp_glx_system.GetProcAddressARB((const unsigned char*)name);
}

static void
nkp_glx_use(const struct nkp_glx *g, Display *display, Window window)
{
    if (nkp_glx_system.GetCurrentContext() != g->context)
        nkp_glx_system.MakeCurrent(display, window, g->context);
}

static void
nkp_glx_close(struct nkp_glx *g, Display *display)
{
    if (!g->context) return;
    if (nkp_glx_system.GetCurrentContext() == g->context)
        nkp_glx_system.MakeCurrent(display, None, 0);
    nkp_glx_system.DestroyContext(display, g->context);
    g->context = 0;
}

/* The window has to be created with the visual of the configuration that its
 * context will have. Returns NULL if there is none; release it with XFree(). */
static XVisualInfo*
nkp_glx_choose(struct nkp_glx *g, Display *display, int screen)
{
    static const int wish[] = {
        0x8010, 1,      /* GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT */
        0x8011, 1,      /* GLX_RENDER_TYPE, GLX_RGBA_BIT */
        0x22, 0x8002,   /* GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR */
        5, True,        /* GLX_DOUBLEBUFFER */
        8, 8, 9, 8, 10, 8, /* bits of red, green, blue */
        12, 24, 13, 8,  /* bits of depth and stencil */
        None
    };
    XVisualInfo *visual = 0;
    int i, count = 0;
    void **configs;
    if (!nkp_glx_load()) return 0;
    configs = nkp_glx_system.ChooseFBConfig(display, screen, wish, &count);
    for (i = 0; i < count && !visual; ++i) {
        visual = nkp_glx_system.GetVisualFromFBConfig(display, configs[i]);
        /* with 32 bits the desktop would shine through the window */
        if (visual && visual->depth != 24) {
            XFree(visual);
            visual = 0;
        }
        if (visual) g->config = configs[i];
    }
    if (configs) XFree(configs);
    return visual;
}

/* An unknown version is an error of X, which would end the program. */
static int
nkp_glx_ignore_error(Display *display, XErrorEvent *error)
{
    (void)display; (void)error;
    return 0;
}

/* Makes a context of the core profile and makes it the current one. */
static int
nkp_glx_open(struct nkp_glx *g, Display *display, Window window, int major,
    int minor)
{
    typedef void *(*create_type)(Display*, void*, void*, int, const int*);
    typedef void (*interval_type)(Display*, Window, int);
    int (*old_handler)(Display*, XErrorEvent*);
    create_type create;
    interval_type set_interval;
    const char *extensions;
    const char *(*get_extensions)(Display*, int) = 0;
    int wish[7];

    create = (create_type)nk_system_gl_function("glXCreateContextAttribsARB");
    if (!create) return 0;
    wish[0] = 0x2091; /* GLX_CONTEXT_MAJOR_VERSION_ARB */
    wish[1] = major;
    wish[2] = 0x2092; /* GLX_CONTEXT_MINOR_VERSION_ARB */
    wish[3] = minor;
    wish[4] = 0x9126; /* GLX_CONTEXT_PROFILE_MASK_ARB */
    wish[5] = 1;      /* GLX_CONTEXT_CORE_PROFILE_BIT_ARB */
    wish[6] = None;
    XSync(display, False); /* older errors belong to the old handler */
    old_handler = XSetErrorHandler(nkp_glx_ignore_error);
    g->context = create(display, g->config, 0, True, wish);
    XSync(display, False);
    XSetErrorHandler(old_handler);
    if (!g->context ||
        !nkp_glx_system.MakeCurrent(display, window, g->context)) return 0;

    /* nk_system_end_frame() waits by itself; both together would sometimes
     * leave out a frame. GLX has an address even for functions that it does not
     * support, so the list has to be asked. */
    *(void**)&get_extensions = dlsym(nkp_glx_system.library,
        "glXQueryExtensionsString");
    extensions = get_extensions ?
        get_extensions(display, DefaultScreen(display)) : 0;
    if (extensions && strstr(extensions, "GLX_EXT_swap_control")) {
        set_interval = (interval_type)
            nk_system_gl_function("glXSwapIntervalEXT");
        if (set_interval) set_interval(display, window, 0);
    }
    return 1;
}
