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

static struct gl_facts
good(void)
{
    struct gl_facts f;
    memset(&f, 0, sizeof(f));
    strcpy(f.version, "4.6.0");
    strcpy(f.renderer, "A card");
    f.want_major = f.want_minor = 3;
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

/* The OpenGL that every Windows has without a driver: version 1.1. */
static void
test_without_driver(void)
{
    struct gl_facts f;
    gl_probe_facts(&f, 3, 3, 1);
    CHECK(!f.broken && f.generic);
    f.driver = 0; /* as on a computer that has none */
    CHECK(judge(&f) == GL_PROBE_MISSING);
    printf("without a driver: %s\n", reason);
}

/* No computer has this version: the real question must find it missing. */
static void
test_no_such_version(void)
{
    memset(reason, 0, sizeof(reason));
    CHECK(gl_probe(9, 9, reason, sizeof(reason)) == GL_PROBE_MISSING);
    printf("OpenGL 9.9: %s\n", reason);
}

int main(void)
{
    static const char *const answer[] = {"available", "missing", "UNCLEAR"};
    enum gl_probe here;
    setvbuf(stdout, 0, _IONBF, 0);
    if (!is_hidden()) return run_hidden();
    test_available();
    test_missing();
    test_unclear();
    test_without_driver();
    test_no_such_version();
    here = gl_probe(3, 3, reason, sizeof(reason));
    printf("OpenGL 3.3 Core here: %s %s\n", answer[here], reason);
    CHECK(here != GL_PROBE_UNCLEAR);
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
