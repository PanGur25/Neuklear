/*
 * A border of the window is dragged, a part of test_graphics.c. The program has to
 * go on drawing meanwhile, and each frame has the size that the window has then.
 *
 * Windows is in a loop of its own as long as it lasts. Here it is the one of the
 * window menu, for that of a drag would move the real mouse of the user. On Linux a window manager
 * and xdotool are needed, there the picture on the screen is looked at too.
 */
enum { DRAG_STEPS = 20 };

static int drag_width, drag_height; /* of the last frame */

/* The whole window in one color, so that nothing new may stay black. */
static void
drag_frame(void)
{
    CHECK(nk_system_begin_frame(window));
    nk_system_get_size(window, &drag_width, &drag_height);
    nk_style_push_style_item(ctx, &ctx->style.window.fixed_background,
        nk_style_item_color(nk_rgb(BACK_R, BACK_G, BACK_B)));
    if (nk_begin(ctx, "drag", nk_rect(0, 0, (float)drag_width,
        (float)drag_height), 0)) {}
    nk_end(ctx);
    nk_style_pop_style_item(ctx);
    end_frame();
    way->check();
}

#ifdef _WIN32
static int
drag_is_on(void)
{
    GUITHREADINFO info;
    memset(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    GetGUIThreadInfo(GetCurrentThreadId(), &info);
    return (info.flags & GUI_INMENUMODE) != 0;
}

static void
drag_wait_for(int on)
{
    int i;
    for (i = 0; i < 120 && drag_is_on() != on; ++i) drag_frame();
    CHECK(drag_is_on() == on);
}

/* The sizes come from here while Windows is in its loop, and the window gets them
 * there like those of a drag. */
static DWORD WINAPI
drag_sizes(void *data)
{
    const HWND border = window->window;
    RECT outer;
    int i;
    (void)data;
    GetWindowRect(border, &outer);
    for (i = 1; i <= DRAG_STEPS; ++i) {
        SetWindowPos(border, 0, 0, 0, outer.right - outer.left + i * 5,
            outer.bottom - outer.top + i * 3,
            SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        Sleep(20);
    }
    return 0;
}

static void
test_drag(void)
{
    int i, start, changes = 0;
    HANDLE thread;
    drag_frame();
    start = drag_width;
    PostMessageW(window->window, WM_SYSCOMMAND, SC_KEYMENU, ' ');
    drag_wait_for(1);
    thread = CreateThread(0, 0, drag_sizes, 0, 0, 0);
    CHECK(thread != 0);
    for (i = 0; i < 300 && drag_width < start + DRAG_STEPS * 5; ++i) {
        const int before = drag_width;
        RECT inner;
        drag_frame();
        GetClientRect(window->window, &inner);
        CHECK(drag_is_on());
        CHECK(drag_width <= inner.right);
        changes += drag_width != before;
    }
    if (thread) {
        WaitForSingleObject(thread, 1000);
        CloseHandle(thread);
    }
    printf("  dragged    %d -> %d, %d new sizes in %d frames\n", start,
        drag_width, changes, i);
    CHECK(changes >= DRAG_STEPS / 4);
    CHECK(drag_width == start + DRAG_STEPS * 5);
    EndMenu();
    drag_wait_for(0);
    for (i = 0; i < 3; ++i) drag_frame();
}
#elif defined(__APPLE__)
static void test_drag(void) {} /* nobody can drag it here */
#else
/* Color of the corner as it is on the screen. */
static nk_uint
drag_corner(void)
{
    nk_uint color = 0;
    XImage *image;
    XSync(window->display, False);
    image = XGetImage(window->display, window->window, drag_width - 2,
        drag_height - 2, 1, 1, AllPlanes, ZPixmap);
    if (image) {
        color = (nk_uint)XGetPixel(image, 0, 0) & 0xFFFFFFu;
        XDestroyImage(image);
    }
    return color;
}

static int
drag_is_on(void)
{
    Window root, child;
    int x, y, inner_x, inner_y;
    unsigned int buttons = 0;
    XQueryPointer(window->display, window->window, &root, &child, &x, &y,
        &inner_x, &inner_y, &buttons);
    return (buttons & Button1Mask) != 0;
}

static void
drag_command(const char *format, int x, int y)
{
    char command[128];
    sprintf(command, format, x, y);
    if (system(command) != 0) CHECK(!"xdotool");
}

static void
test_drag(void)
{
    int i, start, x, y, changes = 0, filled = 0;
    Window child;
    if (system("xdotool getmouselocation >/dev/null 2>&1") != 0) {
        printf("  dragged    not tested, no xdotool\n");
        return;
    }
    for (i = 0; i < 30; ++i) drag_frame(); /* the window has its place now */
    start = drag_width;
    XTranslateCoordinates(window->display, window->window,
        DefaultRootWindow(window->display), drag_width, drag_height, &x, &y,
        &child);
    drag_command("xdotool mousemove %d %d mousedown 1", x, y);
    for (i = 0; i < DRAG_STEPS; ++i) {
        const int before = drag_width;
        drag_command("xdotool mousemove %d %d", x + 5 * i + 5, y + 3 * i + 3);
        drag_frame();
        drag_frame();
        CHECK(drag_is_on());
        changes += drag_width != before;
        filled += is_near(drag_corner(), (nk_uint)BACK_R << 16 |
            (nk_uint)BACK_G << 8 | BACK_B, 3);
    }
    drag_command("xdotool mouseup 1 mousemove %d %d", 5, 5);
    for (i = 0; i < 30; ++i) drag_frame();
    printf("  dragged    %d -> %d, %d new sizes, corner filled %d of %d\n",
        start, drag_width, changes, filled, DRAG_STEPS);
    CHECK(changes >= DRAG_STEPS / 4);
    CHECK(drag_width > start);
    CHECK(filled >= DRAG_STEPS * 3 / 4); /* the window can be ahead of it */
}
#endif
