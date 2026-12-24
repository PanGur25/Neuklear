/*
 * Test of a window on Windows whose border is dragged: Windows is in a loop of its
 * own then, and the program has to go on drawing frames of the new size.
 *
 *     cl /Zi /fsanitize=address debug\test_window_size.c
 *
 * The window is on a desktop of its own that is never shown. The loop here is that of
 * the window menu: the one for dragging (SC_SIZE, SC_MOVE) moves the real mouse
 * pointer and locks it in, even from a hidden desktop.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#define NK_SYSTEM_OPENGL
#include "../neuklear.h"
#include "../src/system/neuklear_system.h"
#include "hidden_desktop.h"
#include "backends/opengl_probe.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

static DWORD
state(void)
{
    GUITHREADINFO info;
    memset(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    GetGUIThreadInfo(GetCurrentThreadId(), &info);
    return info.flags;
}

/* A frame is as large as the window was when it began; meanwhile the other thread
 * may have made it larger. */
static void
frame(struct nk_system *p)
{
    struct nk_context *ctx = nk_system_context(p);
    RECT inner;
    int width, height;
    CHECK(nk_system_begin_frame(p));
    nk_system_get_size(p, &width, &height);
    GetClientRect(p->window, &inner);
    CHECK(width <= inner.right && height <= inner.bottom);
    if (nk_begin(ctx, "All", nk_rect(0, 0, (float)width, (float)height), 0)) {
        nk_layout_row_dynamic(ctx, 30, 1);
        nk_button_label(ctx, "button");
    }
    nk_end(ctx);
    nk_system_end_frame(p, nk_rgb(0, 0, 0));
}

/* Until Windows begins or ends its loop. */
static int
wait_for(struct nk_system *p, DWORD flag, int on)
{
    int i;
    for (i = 0; i < 120 && ((state() & flag) != 0) != on; ++i) frame(p);
    return ((state() & flag) != 0) == on;
}

static void
open_menu(struct nk_system *p)
{
    PostMessageW(p->window, WM_SYSCOMMAND, SC_KEYMENU, ' ');
    CHECK(wait_for(p, GUI_INMENUMODE, 1));
}

/* The sizes come from another thread while Windows is in its loop: the window gets
 * them there like those of a drag. */
static DWORD WINAPI
change_sizes(void *window)
{
    RECT outer;
    int i;
    GetWindowRect((HWND)window, &outer);
    for (i = 1; i <= 20; ++i) {
        SetWindowPos((HWND)window, 0, 0, 0, outer.right - outer.left + i * 5,
            outer.bottom - outer.top + i * 3,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        Sleep(10);
    }
    return 0;
}

static void
test_size(struct nk_system *p)
{
    int i, start, width, changes = 0;
    HANDLE thread;
    frame(p);
    nk_system_get_size(p, &start, 0);
    width = start;
    open_menu(p);
    thread = CreateThread(0, 0, change_sizes, p->window, 0, 0);
    CHECK(thread != 0);
    for (i = 0; i < 200 && width < start + 100; ++i) {
        const int before = width;
        frame(p);
        nk_system_get_size(p, &width, 0);
        changes += width != before;
    }
    if (thread) {
        WaitForSingleObject(thread, 1000);
        CloseHandle(thread);
    }
    CHECK(width == start + 100 && changes >= 5);
    CHECK(state() & GUI_INMENUMODE); /* all these frames came meanwhile */

    /* the program itself changes the size meanwhile */
    for (i = 0; i < 5; ++i) {
        SetWindowPos(p->window, 0, 0, 0, 300 + i * 20, 250 + i * 10,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        frame(p);
    }
    CHECK(state() & GUI_INMENUMODE);
    EndMenu();
    CHECK(wait_for(p, GUI_INMENUMODE, 0));
    frame(p); /* the flag goes a little before the loop is left */
    CHECK(!nkp_pump.depth);
}

/* The program closes the window while Windows still is in its loop. */
static void
test_close(struct nk_system *p)
{
    open_menu(p);
    nk_system_close(p);
    CHECK(!(state() & GUI_INMENUMODE) && !nkp_pump.depth);
}

/* What the window of Neuklear really got. */
static void
test_context(void)
{
    typedef void (NKP_GL_CALL *integer_type)(unsigned, int*);
    typedef const unsigned char *(NKP_GL_CALL *string_type)(unsigned);
    const integer_type integer = (integer_type)nk_system_gl_function("glGetIntegerv");
    const string_type string = (string_type)nk_system_gl_function("glGetString");
    int major = 0, minor = 0, profile = 0;
    integer(0x821B, &major);
    integer(0x821C, &minor);
    integer(0x9126, &profile);
    printf("OpenGL of the window: %s, version %d.%d, profile %d\n",
        (const char*)string(0x1F01), major, minor, profile);
    CHECK(major > 3 || (major == 3 && minor >= 3));
    CHECK(profile & GL_CORE);
}

int main(void)
{
    struct nk_system *p, *other;
    int gl;
    setvbuf(stdout, 0, _IONBF, 0);
    if (!is_hidden()) return run_hidden();
    for (gl = 0; gl < 2; ++gl) {
        if (gl) { /* Windows is asked, not Neuklear: its mistakes must stay failures */
            const enum gl_probe answer = gl_probe(3, 3);
            if (answer == GL_PROBE_MISSING) continue;
            CHECK(answer == GL_PROBE_AVAILABLE);
        }
        p = gl ? nk_system_open_gl("size", 300, 200, 3, 3) :
            nk_system_open("size", 300, 200);
        if (!p) {
            printf("no window%s\n", gl ? " with OpenGL" : "");
            ++failures;
            continue;
        }
        printf("%s\n", gl ? "OpenGL" : "software");
        frame(p);
        if (gl) test_context();
        test_size(p);
        test_size(p);

        /* a second window lives on when the first one is closed in its loop */
        other = nk_system_open("other", 200, 100);
        CHECK(other != 0);
        frame(other);
        test_close(p);
        frame(other);
        CHECK(nkp_pump.users == 1);
        test_size(other);
        test_close(other);
        CHECK(!nkp_pump.users && !IsThreadAFiber());
    }
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
