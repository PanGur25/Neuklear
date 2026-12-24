/*
 * Test of backends/opengl_probe.h, which decides whether a test with OpenGL may be left
 * out: only when it is certain that there is no OpenGL 3.3 Core.
 *
 *     cl /Zi /fsanitize=address debug\test_opengl_probe.c user32.lib gdi32.lib
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdlib.h>
#include "backends/opengl_probe.h"
#include "hidden_desktop.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

static char reason[256];
static enum gl_probe
judge(const struct gl_facts *f)
{
    memset(reason, 0, sizeof(reason));
    return gl_judge(f, reason, sizeof(reason) - 1);
}

/* Made up answers, for what no computer at hand gives. */
static struct gl_facts
good(void)
{
    struct gl_facts f;
    memset(&f, 0, sizeof(f));
    strcpy(f.version, "4.6.0");
    strcpy(f.renderer, "A card");
    f.want_major = f.want_minor = 3;
    f.want_profile = GL_CORE;
    f.driver = f.can_ask = f.made = f.core_profile = 1;
    f.major = f.core_major = 4;
    f.minor = f.core_minor = 6;
    return f;
}

static void
test_available(void)
{
    struct gl_facts f = good();
    CHECK(judge(&f) == GL_PROBE_AVAILABLE);
    f.core_major = f.core_minor = 3;
    CHECK(judge(&f) == GL_PROBE_AVAILABLE);
    f.major = 3;
    f.minor = 1; /* the plain context may be older than what the driver can do */
    CHECK(judge(&f) == GL_PROBE_AVAILABLE);
}

static void
test_missing(void)
{
    struct gl_facts f = good();
    f.made = 0;
    f.error = 0x2095;
    CHECK(judge(&f) == GL_PROBE_MISSING && strstr(reason, "refuses version 3.3"));
    f.error = 0xC0072096;
    CHECK(judge(&f) == GL_PROBE_MISSING && strstr(reason, "refuses the Core Profile"));
    f.error = 0;
    f.major = 3;
    f.minor = 2;
    CHECK(judge(&f) == GL_PROBE_MISSING && strstr(reason, "only version"));
    f.can_ask = 0;
    CHECK(judge(&f) == GL_PROBE_MISSING);
}

/* Nothing of this proves that there is no OpenGL. */
static void
test_unclear(void)
{
    struct gl_facts f = good();
    f.made = 0;
    CHECK(judge(&f) == GL_PROBE_UNCLEAR && reason[0]); /* no error is told */
    f.error = ERROR_NOT_ENOUGH_MEMORY;
    CHECK(judge(&f) == GL_PROBE_UNCLEAR);
    f.error = 0x2095;
    f.can_ask = 0; /* new enough, but cannot be asked */
    CHECK(judge(&f) == GL_PROBE_UNCLEAR);
    f = good();
    f.broken = "SetPixelFormat";
    f.major = 1; /* a broken step counts more than the version */
    CHECK(judge(&f) == GL_PROBE_UNCLEAR && strstr(reason, "SetPixelFormat"));
    f = good();
    f.generic = 1; /* a driver is there, but was not used */
    f.major = 1;
    f.made = 0;
    CHECK(judge(&f) == GL_PROBE_UNCLEAR);
    f = good();
    f.core_major = 3;
    f.core_minor = 2;
    CHECK(judge(&f) == GL_PROBE_UNCLEAR && strstr(reason, "gave 3.2"));
    f = good();
    f.core_profile = 0;
    CHECK(judge(&f) == GL_PROBE_UNCLEAR && strstr(reason, "without the Core Profile"));
}

/* From here on the real OpenGL of this computer answers. */
static void
test_real(const char *what, int major, int minor, int profile)
{
    struct gl_facts f;
    enum gl_probe answer;
    gl_probe_facts(&f, major, minor, profile, 0);
    answer = judge(&f);
    printf("real, %s: %s\n", what, reason);
    CHECK(answer == GL_PROBE_MISSING);
    /* without a driver the version alone decides, a driver has to refuse by name */
    if (f.can_ask && f.major >= major)
        CHECK((f.error & 0xffff) == (DWORD)(profile == GL_CORE ? 0x2095 : 0x2096));
}

/* The OpenGL that every Windows has beside that of the driver: version 1.1. Only that
 * there is no driver is made up here; the run on GitHub without Mesa has really none. */
static void
test_without_driver(void)
{
    struct gl_facts f;
    gl_probe_facts(&f, 3, 3, GL_CORE, 1);
    if (!f.is_of_windows) {
        printf("made up, no driver: left out, this opengl32.dll is not that of Windows\n");
        return;
    }
    CHECK(!f.broken && f.generic);
    f.driver = 0;
    CHECK(judge(&f) == GL_PROBE_MISSING);
    printf("made up, no driver: %s\n", reason);
}

/* A run that is meant for a certain OpenGL must not quietly get another one:
 * NEUKLEAR_TEST_OPENGL is a part of its name, "GDI Generic" is that without a driver. */
static void
test_expected(void)
{
    const char *const name = getenv("NEUKLEAR_TEST_OPENGL");
    struct gl_facts f;
    const enum gl_probe here = gl_probe(3, 3);
    CHECK(here != GL_PROBE_UNCLEAR);
    if (!name) return;
    gl_probe_facts(&f, 3, 3, GL_CORE, 0);
    printf("expected: %s\n", name);
    CHECK(strstr(f.renderer, name) != 0);
    if (!strcmp(name, "GDI Generic")) {
        CHECK(here == GL_PROBE_MISSING && f.is_of_windows && !f.driver);
        CHECK(f.major == 1 && f.minor == 1);
    } else {
        CHECK(here == GL_PROBE_AVAILABLE);
    }
}

int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
    if (!is_hidden()) return run_hidden();
    test_available();
    test_missing();
    test_unclear();
    test_without_driver();
    test_real("a version that nobody has, 9.9", 9, 9, GL_CORE);
    test_real("a profile that nobody has", 3, 3, 0x10);
    test_expected();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
