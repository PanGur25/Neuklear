/*
 * neuklear_system_x11_dock.h - the floating windows of a dock as windows of
 * their own. neuklear_system_x11.h includes this file itself, it is not meant
 * to be included by programs.
 *
 * Floating windows are known to the window manager: it gives them the
 * keyboard and keeps them above the main window. Popups are not, so they
 * appear at once and never take the keyboard.
 */

static struct nkp_child*
nkp_find_child(const struct nk_system *p, Window window)
{
    struct nkp_child *child = p->children.first;
    while (child && child->pane.window != window) child = child->next;
    return child;
}

/* Tells the window manager what kind of window this is. */
static void
nkp_describe_pane(struct nk_system *p, Window window, const char *title)
{
    static char *const names[] = {
        (char*)"_MOTIF_WM_HINTS", (char*)"_NET_WM_WINDOW_TYPE",
        (char*)"_NET_WM_WINDOW_TYPE_UTILITY", (char*)"_NET_WM_STATE",
        (char*)"_NET_WM_STATE_SKIP_TASKBAR", (char*)"_NET_WM_STATE_SKIP_PAGER",
        (char*)"_NET_WM_USER_TIME"
    };
    /* only the second value counts: no decorations */
    static const long bare[5] = {2, 0, 0, 0, 0};
    const long never = 0;
    Atom atoms[sizeof(names) / sizeof(names[0])];
    XSizeHints place;
    XWMHints input;

    XInternAtoms(p->display, (char**)names,
        (int)(sizeof(names) / sizeof(names[0])), False, atoms);
    XChangeProperty(p->display, window, atoms[0], atoms[0], 32,
        PropModeReplace, (const unsigned char*)bare, 5);
    XChangeProperty(p->display, window, atoms[1], XA_ATOM, 32,
        PropModeReplace, (const unsigned char*)&atoms[2], 1);
    XChangeProperty(p->display, window, atoms[3], XA_ATOM, 32,
        PropModeReplace, (const unsigned char*)&atoms[4], 2);
    /* it appears while the user is busy in the main window: no keyboard for it
     * before it is clicked */
    XChangeProperty(p->display, window, atoms[6], XA_CARDINAL, 32,
        PropModeReplace, (const unsigned char*)&never, 1);

    memset(&place, 0, sizeof(place));
    place.flags = USPosition | USSize | PWinGravity;
    place.win_gravity = StaticGravity; /* our places are those of the inside */
    XSetWMNormalHints(p->display, window, &place);
    memset(&input, 0, sizeof(input));
    input.flags = InputHint;
    input.input = True;
    XSetWMHints(p->display, window, &input);
    XSetWMProtocols(p->display, window, &p->close_request, 1);
    nkp_name_window(p, window, title);
}

static int
nkp_pane_open(struct nk_system *p, struct nkp_child *child, const char *title)
{
    XSetWindowAttributes wanted;
    XWindowAttributes owner;
    if (!XGetWindowAttributes(p->display, p->window, &owner)) return 0;
    memset(&wanted, 0, sizeof(wanted));
    wanted.colormap = p->colormap;
    wanted.event_mask = owner.your_event_mask;
    wanted.bit_gravity = NorthWestGravity;
    wanted.border_pixel = 0;
    wanted.cursor = p->screen->blank;
    wanted.override_redirect = child->popup ? True : False;
    child->pane.window = XCreateWindow(p->display, owner.root, 0, 0, 1, 1, 0,
        owner.depth, InputOutput, owner.visual, CWColormap | CWEventMask |
        CWBitGravity | CWBorderPixel | CWCursor | CWOverrideRedirect, &wanted);
    XSetTransientForHint(p->display, child->pane.window, p->window);
    if (!child->popup) nkp_describe_pane(p, child->pane.window, title);
    return 1;
}

static void
nkp_pane_close(struct nk_system *p, struct nkp_child *child)
{
    if (!child->pane.window) return;
    if (p->screen->focus == child->pane.window) {
        /* the window manager chooses who gets the keyboard now */
        xl_use_focus(p->screen, p->window);
        p->focus_lost = 1;
    }
    xl_destroy_image(p->screen, &child->pane.image);
    XDestroyWindow(p->display, child->pane.window);
}

static int
nkp_pane_resize(struct nk_system *p, struct nkp_child *child, int width,
    int height)
{
    struct xl_image next;
    if (!xl_create_image(p->screen, &next, (unsigned)width, (unsigned)height))
        return 0;
    xl_destroy_image(p->screen, &child->pane.image);
    child->pane.image = next;
    return 1;
}

static void
nkp_pane_draw(struct nk_system *p, struct nkp_child *child, int left, int top,
    struct nk_color background)
{
    const XImage *image = child->pane.image.ximage;
    background.a = 255; /* there is no picture of the program behind it */
    p->renderer->call->draw_surface(p->renderer, p->gui, child->surface,
        image->data, image->width, image->height,
        (unsigned)image->bytes_per_line, left, top, background);
}

static void
nkp_pane_show(struct nk_system *p, struct nkp_child *child, int moved,
    int raise)
{
    const Window window = child->pane.window;
    if (moved)
        XMoveResizeWindow(p->display, window, child->x, child->y,
            (unsigned)child->width, (unsigned)child->height);
    if (raise) XRaiseWindow(p->display, window);
    if (!child->pane.visible) {
        XMapWindow(p->display, window);
        child->pane.visible = 1;
    }
    xl_put_image(p->screen, window, &child->pane.image);
}

/* Turns an event of a child into one of the main window: the interface has one
 * system of coordinates. The place on the screen counts, because the child may
 * have been moved since the event was sent. Returns 0 if it is of no use. */
static int
nkp_from_child(const struct nk_system *p, XEvent *event)
{
    const int left = p->children.x, top = p->children.y;
    switch (event->type) {
    case ButtonPress:
    case ButtonRelease:
        event->xbutton.x = event->xbutton.x_root - left;
        event->xbutton.y = event->xbutton.y_root - top;
        break;
    case MotionNotify:
        event->xmotion.x = event->xmotion.x_root - left;
        event->xmotion.y = event->xmotion.y_root - top;
        break;
    case EnterNotify:
    case LeaveNotify:
        event->xcrossing.x = event->xcrossing.x_root - left;
        event->xcrossing.y = event->xcrossing.y_root - top;
        break;
    case KeyPress:
    case KeyRelease:
    case ClientMessage:
        break;
    default:
        return 0;
    }
    event->xany.window = p->window;
    return 1;
}

/* Where the main window and the screen are. */
static int
nkp_measure_place(struct nk_system *p, int *x, int *y, struct nk_rect *screen)
{
    const Window root = DefaultRootWindow(p->display);
    Window other;
    int unused;
    unsigned int width, height, border, depth;
    if (!XTranslateCoordinates(p->display, p->window, root, 0, 0, x, y,
            &other) ||
        !XGetGeometry(p->display, root, &other, &unused, &unused, &width,
            &height, &border, &depth)) return 0;
    *screen = nk_rect(0, 0, (float)width, (float)height);
    return 1;
}

/* The main window may have been moved, the screen may have another size. */
static void
nkp_follow_main(struct nk_system *p)
{
    struct nk_rect screen;
    int x, y;
    if (p->children.dock && !p->hidden &&
        nkp_measure_place(p, &x, &y, &screen))
        nkp_locate_dock(&p->children, x, y, screen);
}

NK_API int
nk_system_use_dock(struct nk_system *p, struct nk_dock *dock)
{
    struct nk_rect screen = {0, 0, 0, 0};
    int x = 0, y = 0;
    if (!p || (!nkp_measure_place(p, &x, &y, &screen) && dock)) return 0;
    return nkp_use_dock(&p->children, dock, x, y, screen, 1);
}
