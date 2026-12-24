/*
 * Test of nk_system_open_gl() on Linux with drivers that refuse the wanted OpenGL: it has
 * to return NULL, the program goes on, and a window drawn by the processor still opens.
 *
 *     cc -g -fsanitize=address,undefined debug/test_opengl_refused.c -lX11 -lXext -lm -ldl
 *
 * The refusals are real ones of Mesa, which is told by the environment to have less. First
 * GLX is asked without Neuklear, so that it is known what the driver really answers. Run
 * it in an X server of its own, such as Xvfb. For another driver than Mesa set
 * NEUKLEAR_TEST_OPENGL to "not Mesa": then only what every driver refuses is checked.
 *
 * No case is known where a driver has 3.3 but refuses the Core Profile: Mesa without Core
 * tells that it does not have the version. GLXBadProfileARB comes only for a wrong mask.
 */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#include "../neuklear.h"
#include "../src/system/neuklear_system.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

enum { CORE = 1, WRONG_PROFILE = 0x10 };
enum { MADE = 0, BAD_VERSION = 9 /* GLXBadFBConfig */, BAD_PROFILE = 13 /* GLXBadProfileARB */,
    REFUSED = -1 /* by an error of X itself */ };

/* --------------------------------------------------------- GLX without Neuklear */

static int x_error;
static int
remember_error(Display *display, XErrorEvent *error)
{
    (void)display;
    x_error = error->error_code;
    return 0;
}

struct glx {
    Display *display;
    void *library, *config;
    int first_error;
};

static int
open_glx(struct glx *g)
{
    typedef Bool (*query_type)(Display*, int*, int*);
    typedef void **(*choose_type)(Display*, int, const int*, int*);
    static const int wish[] = {0x8010, 1, 5, True, None}; /* a window, two buffers */
    query_type query;
    choose_type choose;
    void **configs;
    int event, count = 0;
    memset(g, 0, sizeof(*g));
    g->library = dlopen("libGL.so.1", RTLD_LAZY);
    g->display = XOpenDisplay(0);
    if (!g->library || !g->display) return 0;
    *(void**)&query = dlsym(g->library, "glXQueryExtension");
    *(void**)&choose = dlsym(g->library, "glXChooseFBConfig");
    if (!query || !choose || !query(g->display, &g->first_error, &event)) return 0;
    configs = choose(g->display, DefaultScreen(g->display), wish, &count);
    if (configs && count) g->config = configs[0];
    if (configs) XFree(configs);
    return g->config != 0;
}

/* What the driver answers: MADE or the number of the error of GLX. */
static int
ask_glx(const struct glx *g, int major, int minor, int profile)
{
    typedef void *(*address_type)(const char*);
    typedef void *(*create_type)(Display*, void*, void*, int, const int*);
    typedef void (*destroy_type)(Display*, void*);
    int wish[] = {0x2091, 0, 0x2092, 0, 0x9126, 0, None};
    address_type address;
    create_type create;
    destroy_type destroy;
    void *context;
    *(void**)&address = dlsym(g->library, "glXGetProcAddressARB");
    *(void**)&destroy = dlsym(g->library, "glXDestroyContext");
    *(void**)&create = address("glXCreateContextAttribsARB");
    wish[1] = major;
    wish[3] = minor;
    wish[5] = profile;
    x_error = 0;
    context = create(g->display, g->config, 0, True, wish);
    XSync(g->display, False);
    if (context) destroy(g->display, context);
    if (context && !x_error) return MADE;
    return x_error >= g->first_error ? x_error - g->first_error : REFUSED;
}

/* ------------------------------------------------------------------ the windows */

static void
draw_frame(struct nk_system *p)
{
    struct nk_context *ctx = nk_system_context(p);
    nk_system_begin_frame(p);
    if (nk_begin(ctx, "Window", nk_rect(0, 0, 200, 100), 0)) {
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_button_label(ctx, "Button");
    }
    nk_end(ctx);
    nk_system_end_frame(p, nk_rgb(0, 0, 0));
}

/* Neuklear itself, after a refusal also the way that is left to the program. */
static void
check_window(int major, int minor, int opens)
{
    struct nk_system *p = nk_system_open_gl("refused", 200, 100, major, minor);
    CHECK((p != 0) == opens);
    if (!p) p = nk_system_open("the processor", 200, 100);
    CHECK(p != 0);
    if (!p) return;
    draw_frame(p);
    draw_frame(p);
    nk_system_close(p);
}

struct driver {
    const char *what, *variable, *value;
    int answer; /* to 3.3 Core */
};

static void
check_driver(const struct driver *d)
{
    struct glx g;
    int answer;
    if (d->variable) setenv(d->variable, d->value, 1);
    XSetErrorHandler(remember_error);
    CHECK(open_glx(&g));
    if (!g.config) return;
    answer = ask_glx(&g, 3, 3, CORE);
    printf("%s: 3.3 Core %s %d\n", d->what, answer ? "refused, error" : "made,", answer);
    CHECK(answer == d->answer);
    CHECK(ask_glx(&g, 9, 9, CORE) != MADE);
    CHECK(ask_glx(&g, 3, 3, WRONG_PROFILE) == BAD_PROFILE);
    XCloseDisplay(g.display);
    XSetErrorHandler(0); /* from here on an error of X ends the program */
    check_window(3, 3, d->answer == MADE);
    check_window(9, 9, 0);
}

int
main(void)
{
    static const struct driver drivers[] = {
        {"everything", 0, 0, MADE},
        {"only version 2.1", "MESA_GL_VERSION_OVERRIDE", "2.1", BAD_VERSION},
        {"only version 3.1", "MESA_GL_VERSION_OVERRIDE", "3.1", BAD_VERSION},
        {"only version 3.2", "MESA_GL_VERSION_OVERRIDE", "3.2", BAD_VERSION},
        {"no Core, a part of 3.2 is missing", "MESA_EXTENSION_OVERRIDE",
            "-GL_ARB_texture_multisample", BAD_VERSION},
        /* it promises Core and gives another profile, which can draw as well */
        {"never Core", "MESA_GL_VERSION_OVERRIDE", "3.3COMPAT", MADE}
    };
    const char *const only = getenv("NEUKLEAR_TEST_OPENGL");
    const int count = only && !strcmp(only, "not Mesa") ? 1 : (int)NK_LEN(drivers);
    int i, bad = 0;
    setvbuf(stdout, 0, _IONBF, 0);
    for (i = 0; i < count; ++i) { /* the driver reads its environment only once */
        const pid_t child = fork();
        int status = 0;
        if (!child) {
            check_driver(&drivers[i]);
            printf("  %d checks, %d failed\n", checks, failures);
            exit(failures ? EXIT_FAILURE : EXIT_SUCCESS);
        }
        if (child < 0 || waitpid(child, &status, 0) != child || status) {
            printf("  FAILED %s: status 0x%x\n", drivers[i].what, (unsigned)status);
            ++bad;
        }
    }
    printf("%d drivers, %d failed\n", count, bad);
    return bad ? EXIT_FAILURE : EXIT_SUCCESS;
}
