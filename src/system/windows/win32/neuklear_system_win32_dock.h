/*
 * neuklear_system_win32_dock.h - the floating windows of a dock as windows of
 * their own. neuklear_system_win32.h includes this file itself, it is not
 * meant to be included by programs.
 */

static int
nkp_pane_open(struct nk_system *p, struct nkp_child *child, const char *title)
{
    (void)title; /* tool windows are not in any list */
    /* the owner is the main window: this one stays above it */
    child->pane.window = CreateWindowExW(WS_EX_TOOLWINDOW |
        (child->popup ? WS_EX_NOACTIVATE : 0), nkp_class_name, L"", WS_POPUP,
        0, 0, 1, 1, p->window, 0, GetModuleHandleW(0), 0);
    if (!child->pane.window) return 0;
    SetWindowLongPtrW(child->pane.window, GWLP_USERDATA, (LONG_PTR)p);
    return 1;
}

static void
nkp_pane_close(struct nk_system *p, struct nkp_child *child)
{
    HWND window = child->pane.window;
    if (window) {
        const int focused = GetFocus() == window;
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        DestroyWindow(window);
        if (focused) SetFocus(p->window);
        if (p->mouse_window == window) p->mouse_window = 0;
    }
    free(child->pane.pixels);
}

static int
nkp_pane_resize(struct nk_system *p, struct nkp_child *child, int width,
    int height)
{
    void *pixels = calloc((size_t)width * (size_t)height, 4);
    (void)p;
    if (!pixels) return 0;
    free(child->pane.pixels);
    child->pane.pixels = pixels;
    return 1;
}

static void
nkp_pane_draw(struct nk_system *p, struct nkp_child *child, int left, int top,
    struct nk_color background)
{
    p->renderer->call->draw_surface(p->renderer, p->gui, child->surface,
        child->pane.pixels, child->width, child->height,
        (unsigned)child->width * 4u, left, top, background);
}

static void
nkp_pane_show(struct nk_system *p, struct nkp_child *child, int moved,
    int raise)
{
    HDC dc;
    (void)p; (void)raise; /* see nkp_sort_children() */
    if (moved || !IsWindowVisible(child->pane.window))
        SetWindowPos(child->pane.window, 0, child->x, child->y, child->width,
            child->height, SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOCOPYBITS |
            SWP_SHOWWINDOW);
    dc = GetDC(child->pane.window);
    if (!dc) return;
    nkp_show_pixels(dc, child->pane.pixels, child->width, child->height);
    ReleaseDC(child->pane.window, dc);
}

/* The system raises a window that is clicked, but the dock knows better. */
static void
nkp_sort_children(const struct nk_system *p)
{
    const struct nkp_child *child = p->children.first;
    for (; child && child->next; child = child->next) {
        HWND above = child->pane.window, window = child->next->pane.window;
        if (GetWindow(window, GW_HWNDPREV) != above)
            SetWindowPos(window, above, 0, 0, 0, 0,
                SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
    }
}

static struct nk_rect
nkp_whole_screen(void)
{
    return nk_rect((float)GetSystemMetrics(SM_XVIRTUALSCREEN),
        (float)GetSystemMetrics(SM_YVIRTUALSCREEN),
        (float)GetSystemMetrics(SM_CXVIRTUALSCREEN),
        (float)GetSystemMetrics(SM_CYVIRTUALSCREEN));
}

NK_API int
nk_system_use_dock(struct nk_system *p, struct nk_dock *dock)
{
    POINT corner = {0, 0};
    if (!p) return 0;
    /* a minimised window is nowhere: the place before is taken */
    if (IsIconic(p->window) || !ClientToScreen(p->window, &corner)) {
        corner.x = p->children.x;
        corner.y = p->children.y;
    }
    return nkp_use_dock(&p->children, dock, corner.x, corner.y,
        nkp_whole_screen(), 1);
}
