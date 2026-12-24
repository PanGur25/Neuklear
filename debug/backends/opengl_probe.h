/*
 * opengl_probe.h - can this computer make an OpenGL Core context? Asked of Windows
 * alone, with nothing of Neuklear: a window that Neuklear cannot open proves nothing, the
 * mistake may be in Neuklear.
 *
 * There are three answers. Only GL_PROBE_MISSING allows a test to be left out. When the
 * reason is not certain the answer is GL_PROBE_UNCLEAR, and that is a failure.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

enum { GL_CORE = 1 }; /* WGL_CONTEXT_CORE_PROFILE_BIT_ARB */
enum gl_probe { GL_PROBE_AVAILABLE, GL_PROBE_MISSING, GL_PROBE_UNCLEAR };

/* What was seen. The judgement is made apart, so that it can be tested alone. */
struct gl_facts {
    int want_major, want_minor, want_profile;
    char library[MAX_PATH]; /* the opengl32.dll that was asked */
    int is_of_windows;      /* it is the one of Windows, not one beside the program */
    const char *broken;     /* the step that failed although every OpenGL can do it */
    DWORD error;            /* GetLastError() of the step that failed */
    int generic;            /* the plain context is that of Windows itself, without a driver */
    int driver;             /* some pixel format belongs to a driver */
    char version[64], renderer[96];
    int major, minor;       /* of the plain context */
    int can_ask;            /* wglCreateContextAttribsARB exists */
    int made;               /* the wanted Core context was made */
    int core_major, core_minor, core_profile; /* what it really is */
};

/* Three things prove that the version is missing: the plain context is older, or the
 * driver refuses the version or the profile by name. Anything else is unclear. */
static enum gl_probe
gl_judge(const struct gl_facts *f, char *reason, size_t size)
{
    const DWORD error = f->error & 0xffff; /* some drivers put a facility above it */
    const int old = f->major < f->want_major ||
        (f->major == f->want_major && f->minor < f->want_minor);
    reason[0] = 0;
    if (f->broken) {
        _snprintf(reason, size, "%s failed, error %lu", f->broken, f->error);
        return GL_PROBE_UNCLEAR;
    }
    if (f->generic && f->driver) {
        _snprintf(reason, size, "Windows gave its own OpenGL %s although a driver is there",
            f->version);
        return GL_PROBE_UNCLEAR;
    }
    if (f->made) { /* also a driver whose plain context is older can make it */
        if (f->core_profile && (f->core_major > f->want_major ||
            (f->core_major == f->want_major && f->core_minor >= f->want_minor)))
            return GL_PROBE_AVAILABLE;
        _snprintf(reason, size, "%s promised %d.%d Core and gave %d.%d%s", f->renderer,
            f->want_major, f->want_minor, f->core_major, f->core_minor,
            f->core_profile ? "" : " without the Core Profile");
        return GL_PROBE_UNCLEAR;
    }
    if (f->can_ask && error == 0x2095) { /* ERROR_INVALID_VERSION_ARB */
        _snprintf(reason, size, "%s, version %s, refuses version %d.%d, error 0x%lx",
            f->renderer, f->version, f->want_major, f->want_minor, f->error);
        return GL_PROBE_MISSING;
    }
    if (f->can_ask && error == 0x2096) { /* ERROR_INVALID_PROFILE_ARB */
        _snprintf(reason, size, "%s, version %s, refuses the %s, error 0x%lx", f->renderer,
            f->version, f->want_profile == GL_CORE ? "Core Profile" : "profile", f->error);
        return GL_PROBE_MISSING;
    }
    if (old) {
        _snprintf(reason, size, "%s has only version %s", f->renderer, f->version);
        return GL_PROBE_MISSING;
    }
    _snprintf(reason, size, "%s, version %s, made no %d.%d Core context, error 0x%lx%s",
        f->renderer, f->version, f->want_major, f->want_minor, f->error,
        f->can_ask ? "" : ", no wglCreateContextAttribsARB");
    return GL_PROBE_UNCLEAR;
}

/* Any pixel format for OpenGL in a window; "generic" asks for one of Windows itself. */
static int
gl_probe_format(HDC dc, int generic, PIXELFORMATDESCRIPTOR *found, int *driver)
{
    const DWORD needed = PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW | PFD_DOUBLEBUFFER;
    PIXELFORMATDESCRIPTOR wanted, d;
    int i, count, format = 0;
    memset(&wanted, 0, sizeof(wanted));
    wanted.nSize = sizeof(wanted);
    wanted.nVersion = 1;
    wanted.dwFlags = needed;
    wanted.iPixelType = PFD_TYPE_RGBA;
    wanted.cColorBits = 32;
    count = DescribePixelFormat(dc, 1, sizeof(d), &d);
    for (i = 1; i <= count; ++i) {
        if (!DescribePixelFormat(dc, i, sizeof(d), &d)) continue;
        if (!(d.dwFlags & PFD_SUPPORT_OPENGL)) continue;
        if (!(d.dwFlags & PFD_GENERIC_FORMAT)) *driver = 1;
        else if (generic && !format && (d.dwFlags & needed) == needed &&
            d.iPixelType == PFD_TYPE_RGBA) format = i;
    }
    if (!generic) format = ChoosePixelFormat(dc, &wanted);
    if (format && !DescribePixelFormat(dc, format, sizeof(*found), found)) format = 0;
    return format;
}

static void
gl_probe_look(HDC dc, HMODULE library, int generic, struct gl_facts *f)
{
    typedef HGLRC (WINAPI *create_type)(HDC);
    typedef BOOL (WINAPI *delete_type)(HGLRC);
    typedef BOOL (WINAPI *current_type)(HDC, HGLRC);
    typedef PROC (WINAPI *address_type)(LPCSTR);
    typedef const unsigned char *(WINAPI *string_type)(unsigned int);
    typedef void (WINAPI *integer_type)(unsigned int, int*);
    typedef HGLRC (WINAPI *attribs_type)(HDC, HGLRC, const int*);
    /* major, minor, profile mask: core */
    int wish[] = {0x2091, 0, 0x2092, 0, 0x9126, 0, 0};

    const create_type create = (create_type)GetProcAddress(library, "wglCreateContext");
    const delete_type remove = (delete_type)GetProcAddress(library, "wglDeleteContext");
    const current_type current = (current_type)GetProcAddress(library, "wglMakeCurrent");
    const address_type address = (address_type)GetProcAddress(library, "wglGetProcAddress");
    const string_type string = (string_type)GetProcAddress(library, "glGetString");
    const integer_type integer = (integer_type)GetProcAddress(library, "glGetIntegerv");
    PIXELFORMATDESCRIPTOR format;
    attribs_type attribs;
    HGLRC plain, core;
    int number;

    #define GL_PROBE_STEP(e, name) \
        if (!(e)) { f->error = GetLastError(); f->broken = name; return; }
    GL_PROBE_STEP(create && remove && current && address && string && integer,
        "opengl32.dll")
    SetLastError(0);
    number = gl_probe_format(dc, generic, &format, &f->driver);
    GL_PROBE_STEP(number, "ChoosePixelFormat")
    GL_PROBE_STEP(SetPixelFormat(dc, number, &format), "SetPixelFormat")
    f->generic = (format.dwFlags & PFD_GENERIC_FORMAT) != 0;
    plain = create(dc);
    GL_PROBE_STEP(plain, "wglCreateContext")
    if (!current(dc, plain)) {
        f->error = GetLastError();
        f->broken = "wglMakeCurrent";
        remove(plain);
        return;
    }
    {   const char *version = (const char*)string(0x1F02);
        const char *renderer = (const char*)string(0x1F01);
        if (version) _snprintf(f->version, sizeof(f->version) - 1, "%s", version);
        if (renderer) _snprintf(f->renderer, sizeof(f->renderer) - 1, "%s", renderer);
        if (!version || sscanf(version, "%d.%d", &f->major, &f->minor) != 2)
            f->broken = "glGetString"; }
    attribs = (attribs_type)address("wglCreateContextAttribsARB");
    f->can_ask = attribs != 0;
    if (!f->broken && attribs) {
        wish[1] = f->want_major;
        wish[3] = f->want_minor;
        wish[5] = f->want_profile;
        SetLastError(0);
        core = attribs(dc, 0, wish);
        f->error = core ? 0 : GetLastError();
        if (core) {
            f->made = 1;
            if (current(dc, core)) {
                int profile = 0;
                integer(0x821B, &f->core_major);
                integer(0x821C, &f->core_minor);
                integer(0x9126, &profile);
                f->core_profile = profile & GL_CORE;
            } else {
                f->error = GetLastError();
                f->broken = "wglMakeCurrent with the Core context";
            }
            current(dc, 0);
            remove(core);
        }
    }
    current(dc, 0);
    remove(plain);
    #undef GL_PROBE_STEP
}

/* "generic" looks at the OpenGL of Windows itself, as if there were no driver. */
static void
gl_probe_facts(struct gl_facts *f, int major, int minor, int profile, int generic)
{
    HMODULE library = LoadLibraryA("opengl32.dll");
    HWND window;
    HDC dc;
    memset(f, 0, sizeof(*f));
    f->want_major = major;
    f->want_minor = minor;
    f->want_profile = profile;
    if (!library) {
        f->error = GetLastError();
        f->broken = "LoadLibrary of opengl32.dll";
        return;
    }
    {   char system[MAX_PATH] = "";
        const UINT length = GetSystemDirectoryA(system, sizeof(system));
        GetModuleFileNameA(library, f->library, sizeof(f->library) - 1);
        f->is_of_windows = length && !_strnicmp(f->library, system, length); }
    window = CreateWindowExA(0, "STATIC", "", WS_POPUP, 0, 0, 16, 16, 0, 0,
        GetModuleHandleA(0), 0);
    dc = window ? GetDC(window) : 0;
    if (dc) {
        gl_probe_look(dc, library, generic, f);
        ReleaseDC(window, dc);
    } else {
        f->error = GetLastError();
        f->broken = "a window for the question";
    }
    if (window) DestroyWindow(window);
    FreeLibrary(library);
}

/* Asks for a Core context and says what was found. A test may be left out only after
 * GL_PROBE_MISSING, after GL_PROBE_UNCLEAR it has to fail. */
static enum gl_probe
gl_probe(int major, int minor)
{
    char reason[256];
    struct gl_facts facts;
    enum gl_probe answer;
    gl_probe_facts(&facts, major, minor, GL_CORE, 0);
    memset(reason, 0, sizeof(reason));
    answer = gl_judge(&facts, reason, sizeof(reason) - 1);
    printf("OpenGL of this computer: %s, version %s, from %s\n", facts.renderer,
        facts.version, facts.library);
    if (answer == GL_PROBE_MISSING)
        printf("SKIPPED: OpenGL %d.%d Core unavailable \xE2\x80\x94 %s\n", major, minor, reason);
    if (answer == GL_PROBE_UNCLEAR)
        printf("it is not clear whether there is OpenGL %d.%d Core: %s\n", major, minor, reason);
    return answer;
}
