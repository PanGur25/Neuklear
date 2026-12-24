/*
 * neuklear_system_x11_owned.h - a window that belongs to another one.
 * neuklear_system_x11.h includes this file itself, it is not meant to be included
 * by programs.
 *
 * The window manager keeps an owned window above its owner and minimises both
 * together. It is also told that the owner waits, but not every one cares, so
 * here the owner leaves out the mouse and the keys too. Each window has a
 * connection of its own to the server.
 */

static struct nkp_family*
nkp_family(struct nk_system *p)
{
    return &p->family;
}

static int
nkp_is_visible(struct nk_system *p)
{
    XWindowAttributes look;
    return XGetWindowAttributes(p->display, p->window, &look) &&
        look.map_state == IsViewable;
}

/* The window of the last question in front of p gets the keyboard. */
static void
nkp_show_question(struct nk_system *p)
{
    struct nk_system *child = p->family.first;
    while (child && !child->family.blocks) child = child->family.next;
    if (!child) return;
    if (child->family.blocked) {
        nkp_show_question(child);
        return;
    }
    if (!nkp_is_visible(child)) return;
    XRaiseWindow(child->display, child->window);
    XSetInputFocus(child->display, child->window, RevertToParent, CurrentTime);
    XFlush(child->display);
}

/* An event that a window with a question in front of it leaves out. */
static int
nkp_keep_from_owner(struct nk_system *p, const XEvent *event)
{
    switch (event->type) {
    case ButtonPress:
        nkp_show_question(p);
        return 1;
    case KeyPress:
    case KeyRelease:
    case ButtonRelease:
    case MotionNotify:
    case EnterNotify:
        return 1;
    case ClientMessage:
        return (Atom)event->xclient.data.l[0] == p->close_request;
    default:
        return 0;
    }
}

static void
nkp_release_everything(struct nk_system *p)
{
    struct nk_context *ctx = &p->gui->ctx;
    const struct nk_vec2 at = ctx->input.mouse.pos;
    unsigned int code;
    int id;
    for (code = 0; code < 256; ++code) xl_key_up(p->screen, code, p->gui);
    for (id = 0; id < NK_BUTTON_MAX; ++id)
        nk_input_button(ctx, (enum nk_buttons)id, (int)at.x, (int)at.y, 0);
}

/* The middle of the owner, but not above or left of the screen. */
static void
nkp_tie(struct nk_system *p, struct nk_system *owner)
{
    const Atom kind = XInternAtom(p->display, "_NET_WM_WINDOW_TYPE", False);
    const Atom dialog = XInternAtom(p->display, "_NET_WM_WINDOW_TYPE_DIALOG",
        False);
    const Atom state = XInternAtom(p->display, "_NET_WM_STATE", False);
    const Atom modal = XInternAtom(p->display, "_NET_WM_STATE_MODAL", False);
    XSizeHints place;
    Window other;
    int x, y, width, height, own_width, own_height;
    XSync(owner->display, False); /* the server has to know the owner */
    XSetTransientForHint(p->display, p->window, owner->window);
    XChangeProperty(p->display, p->window, kind, XA_ATOM, 32, PropModeReplace,
        (const unsigned char*)&dialog, 1);
    if (p->family.blocks)
        XChangeProperty(p->display, p->window, state, XA_ATOM, 32,
            PropModeReplace, (const unsigned char*)&modal, 1);
    if (!XTranslateCoordinates(owner->display, owner->window,
        DefaultRootWindow(owner->display), 0, 0, &x, &y, &other)) return;
    nk_system_get_size(owner, &width, &height);
    nk_system_get_size(p, &own_width, &own_height);
    x = rfb_max(x + (width - own_width) / 2, 0);
    y = rfb_max(y + (height - own_height) / 2, 0);
    memset(&place, 0, sizeof(place));
    place.flags = USPosition;
    XSetWMNormalHints(p->display, p->window, &place);
    XMoveWindow(p->display, p->window, x, y);
}

static void
nkp_untie(struct nk_system *p, struct nk_system *owner)
{
    (void)owner;
    XDeleteProperty(p->display, p->window, XA_WM_TRANSIENT_FOR);
    XFlush(p->display);
}

/* Our own pointer goes away with the input, so the one of the system comes. */
static void
nkp_accept_input(struct nk_system *p, int accept)
{
    const struct nkp_child *child;
    const Cursor cursor = accept ? p->screen->blank : None;
    XDefineCursor(p->display, p->window, cursor);
    for (child = p->children.first; child; child = child->next)
        XDefineCursor(p->display, child->pane.window, cursor);
    if (accept) {
        /* what came in the meantime was not meant for us */
        XEvent event;
        XSync(p->display, False);
        while (XCheckMaskEvent(p->display, KeyPressMask | KeyReleaseMask |
            ButtonPressMask | ButtonReleaseMask | PointerMotionMask, &event)) {}
        p->returned = 1;
    } else {
        nk_style_hide_cursor(&p->gui->ctx);
    }
    XFlush(p->display);
}

/* Before p is closed: its owner gets the keyboard, but only if p has it and not
 * another program. */
static void
nkp_return_focus(struct nk_system *p)
{
    struct nk_system *owner = p->family.owner;
    Window focus = None;
    int unused;
    if (!owner || owner->family.blocked > (p->family.blocks ? 1 : 0)) return;
    XGetInputFocus(p->display, &focus, &unused);
    if (focus != p->window && !nkp_find_child(p, focus)) return;
    if (!nkp_is_visible(owner)) return;
    XSetInputFocus(owner->display, owner->window, RevertToParent, CurrentTime);
    XSync(owner->display, False);
}
