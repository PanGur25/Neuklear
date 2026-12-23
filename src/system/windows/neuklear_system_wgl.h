/*
 * neuklear_system_wgl.h - the OpenGL context of a window on Windows.
 * neuklear_system_win32.h includes this file itself, it is not meant to be
 * included by programs.
 *
 * opengl32.dll is loaded only when a window with OpenGL is opened, so other
 * programs do not depend on it.
 */

struct nkp_wgl {
    HDC dc; /* of the window, kept as long as the context */
    HGLRC context;
};

static struct {
    HMODULE library;
    PROC (WINAPI *GetProcAddress)(LPCSTR name);
    HGLRC (WINAPI *CreateContext)(HDC dc);
    BOOL (WINAPI *DeleteContext)(HGLRC context);
    HGLRC (WINAPI *GetCurrentContext)(void);
    BOOL (WINAPI *MakeCurrent)(HDC dc, HGLRC context);
} nkp_wgl_system;

static int
nkp_wgl_load(void)
{
    HMODULE library = nkp_wgl_system.library;
    if (library) return 1;
    library = LoadLibraryW(L"opengl32.dll");
    if (!library) return 0;
#define NKP_WGL_LOAD(name, type) \
    nkp_wgl_system.name = (type)GetProcAddress(library, "wgl" #name); \
    if (!nkp_wgl_system.name) { FreeLibrary(library); return 0; }
    NKP_WGL_LOAD(GetProcAddress, PROC (WINAPI*)(LPCSTR))
    NKP_WGL_LOAD(CreateContext, HGLRC (WINAPI*)(HDC))
    NKP_WGL_LOAD(DeleteContext, BOOL (WINAPI*)(HGLRC))
    NKP_WGL_LOAD(GetCurrentContext, HGLRC (WINAPI*)(void))
    NKP_WGL_LOAD(MakeCurrent, BOOL (WINAPI*)(HDC, HGLRC))
#undef NKP_WGL_LOAD
    nkp_wgl_system.library = library;
    return 1;
}

NK_API nk_system_gl_proc
nk_system_gl_function(const char *name)
{
    PROC found;
    if (!name || !nkp_wgl_load()) return 0;
    /* some drivers say 1, 2, 3 or -1 in place of "there is none" */
    found = nkp_wgl_system.GetProcAddress(name);
    if ((INT_PTR)found >= -1 && (INT_PTR)found <= 3) found = 0;
    /* the functions of OpenGL 1.1 are only in the library itself */
    if (!found) found = GetProcAddress(nkp_wgl_system.library, name);
    return (nk_system_gl_proc)found;
}

static void
nkp_wgl_use(const struct nkp_wgl *w)
{
    if (nkp_wgl_system.GetCurrentContext() != w->context)
        nkp_wgl_system.MakeCurrent(w->dc, w->context);
}

static void
nkp_wgl_close(struct nkp_wgl *w, HWND window)
{
    if (w->context) {
        if (nkp_wgl_system.GetCurrentContext() == w->context)
            nkp_wgl_system.MakeCurrent(0, 0);
        nkp_wgl_system.DeleteContext(w->context);
    }
    if (w->dc) ReleaseDC(window, w->dc);
    w->context = 0;
    w->dc = 0;
}

/* Gives the window a context of the core profile and makes it the current one.
 * After a failure nkp_wgl_close() has to be called as well. */
static int
nkp_wgl_open(struct nkp_wgl *w, HWND window, int major, int minor)
{
    typedef HGLRC (WINAPI *create_type)(HDC, HGLRC, const int*);
    typedef BOOL (WINAPI *interval_type)(int);
    PIXELFORMATDESCRIPTOR wanted;
    create_type create;
    interval_type set_interval;
    HGLRC simple;
    int format, wish[7];

    if (!nkp_wgl_load()) return 0;
    w->dc = GetDC(window);
    if (!w->dc) return 0;
    memset(&wanted, 0, sizeof(wanted));
    wanted.nSize = sizeof(wanted);
    wanted.nVersion = 1;
    wanted.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    wanted.iPixelType = PFD_TYPE_RGBA;
    wanted.cColorBits = 32;
    wanted.cDepthBits = 24;
    wanted.cStencilBits = 8;
    wanted.iLayerType = PFD_MAIN_PLANE;
    format = ChoosePixelFormat(w->dc, &wanted);
    if (!format || !SetPixelFormat(w->dc, format, &wanted)) return 0;

    /* The function that makes a context of a certain version can be asked for
     * only with the help of another context. */
    simple = nkp_wgl_system.CreateContext(w->dc);
    if (!simple) return 0;
    nkp_wgl_system.MakeCurrent(w->dc, simple);
    create = (create_type)nk_system_gl_function("wglCreateContextAttribsARB");
    wish[0] = 0x2091; /* WGL_CONTEXT_MAJOR_VERSION_ARB */
    wish[1] = major;
    wish[2] = 0x2092; /* WGL_CONTEXT_MINOR_VERSION_ARB */
    wish[3] = minor;
    wish[4] = 0x9126; /* WGL_CONTEXT_PROFILE_MASK_ARB */
    wish[5] = 1;      /* WGL_CONTEXT_CORE_PROFILE_BIT_ARB */
    wish[6] = 0;
    w->context = create ? create(w->dc, 0, wish) : 0;
    nkp_wgl_system.MakeCurrent(0, 0);
    nkp_wgl_system.DeleteContext(simple);
    if (!w->context || !nkp_wgl_system.MakeCurrent(w->dc, w->context)) return 0;

    /* nk_system_end_frame() waits by itself; both together would sometimes
     * leave out a frame */
    set_interval = (interval_type)nk_system_gl_function("wglSwapIntervalEXT");
    if (set_interval) set_interval(0);
    return 1;
}
