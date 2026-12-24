/*
 * neuklear_system_cocoa_dock.h - the floating windows of a dock as windows of
 * their own. neuklear_system_cocoa.h includes this file itself, it is not
 * meant to be included by programs.
 *
 * They are panels that never take the keyboard: it stays with the main window,
 * and so does the input method. As children of the main window they follow it
 * when it is moved, as is usual on macOS.
 *
 * On the screen y goes up here and starts at the bottom of the first monitor.
 * The places in struct nkp_child count from its top instead.
 */

static struct nkp_child*
nkp_find_child(const struct nk_system *p, id view)
{
    struct nkp_child *child = p->children.first;
    while (child && child->pane.view != view) child = child->next;
    return child;
}

/* A rectangle of the screen with y going down, and the other way round. */
static CGRect
nkp_flip(CGRect r)
{
    id screens = nkp_send(NKP_CLASS("NSScreen"), "screens");
    id first = nkp_get_long(screens, "count") > 0 ?
        nkp_at_index(screens, 0) : 0;
    const double height = first ? nkp_get_rect(first, "frame").size.height : 0;
    r.origin.y = height - (r.origin.y + r.size.height);
    return r;
}

/* The inside of the main window on the screen. */
static CGRect
nkp_main_place(const struct nk_system *p)
{
    /* the view fills the window, so its frame is in window coordinates */
    return nkp_flip(nkp_move_rect(p->window, "convertRectToScreen:",
        nkp_get_rect(p->view, "frame")));
}

/* All monitors together. */
static struct nk_rect
nkp_whole_screen(void)
{
    id screens = nkp_send(NKP_CLASS("NSScreen"), "screens");
    const long count = nkp_get_long(screens, "count");
    double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    long i;
    for (i = 0; i < count; ++i) {
        const CGRect r = nkp_flip(nkp_get_rect(nkp_at_index(screens, i),
            "frame"));
        if (!i || r.origin.x < x0) x0 = r.origin.x;
        if (!i || r.origin.y < y0) y0 = r.origin.y;
        if (!i || r.origin.x + r.size.width > x1)
            x1 = r.origin.x + r.size.width;
        if (!i || r.origin.y + r.size.height > y1)
            y1 = r.origin.y + r.size.height;
    }
    return nk_rect((float)x0, (float)y0, (float)(x1 - x0), (float)(y1 - y0));
}

static int
nkp_pane_open(struct nk_system *p, struct nkp_child *child, const char *title)
{
    const CGRect inside = CGRectMake(0, 0, 1, 1);
    id window = NKP_CALL(id, (id, SEL, CGRect, unsigned long, unsigned long,
        BOOL))(nkp_send(NKP_CLASS("NSPanel"), "alloc"),
        NKP_SEL("initWithContentRect:styleMask:backing:defer:"), inside,
        128ul /* no frame, does not activate */, 2ul /* buffered */, NO);
    (void)title; /* panels are not in any list */
    if (!window) return 0;
    child->pane.window = window;
    nkp_send_bool(window, "setReleasedWhenClosed:", NO);
    nkp_send_bool(window, "setHidesOnDeactivate:", NO);
    nkp_send_bool(window, "setHasShadow:", YES);
    child->pane.view = nkp_new_view(p, inside);
    if (!child->pane.view) return 0;
    nkp_send_id(window, "setContentView:", child->pane.view);
    return 1;
}

static void
nkp_pane_close(struct nk_system *p, struct nkp_child *child)
{
    if (child->pane.view) {
        object_setInstanceVariable(child->pane.view, "system", 0);
        nkp_send(child->pane.view, "release");
    }
    if (child->pane.window) {
        nkp_send_id(p->window, "removeChildWindow:", child->pane.window);
        nkp_send(child->pane.window, "close");
        nkp_send(child->pane.window, "release");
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
    id window = child->pane.window;
    if (moved)
        NKP_CALL(void, (id, SEL, CGRect, BOOL))(window,
            NKP_SEL("setFrame:display:"), nkp_flip(CGRectMake(child->x,
            child->y, child->width, child->height)), NO);
    if (raise) { /* the last child that is added is the highest one */
        nkp_send_id(p->window, "removeChildWindow:", window);
        NKP_CALL(void, (id, SEL, id, long))(p->window,
            NKP_SEL("addChildWindow:ordered:"), window, 1l /* above */);
    }
    nkp_send_bool(child->pane.view, "setNeedsDisplay:", YES);
    nkp_send(child->pane.view, "displayIfNeeded");
}

/* The place of the pointer in the interface, whichever window it is over. The
 * place in the event counts from a window that may have been moved since. */
static CGPoint
nkp_pointer_place(const struct nk_system *p)
{
    CGRect at;
    at.origin = NKP_CALL(CGPoint, (id, SEL))(NKP_CLASS("NSEvent"),
        NKP_SEL("mouseLocation"));
    at.size.width = at.size.height = 0;
    at = nkp_flip(at);
    at.origin.x -= p->children.x;
    at.origin.y -= p->children.y;
    return at.origin;
}

static void
nkp_follow_main(struct nk_system *p)
{
    CGRect place;
    if (!p->children.dock || nkp_get_bool(p->window, "isMiniaturized")) return;
    place = nkp_main_place(p);
    /* the children have moved along already */
    p->children.x = (int)place.origin.x;
    p->children.y = (int)place.origin.y;
    nkp_locate_dock(&p->children, p->children.x, p->children.y,
        nkp_whole_screen());
}

NK_API int
nk_system_use_dock(struct nk_system *p, struct nk_dock *dock)
{
    void *pool;
    CGRect place;
    int done;
    if (!p) return 0;
    pool = objc_autoreleasePoolPush();
    place = nkp_main_place(p);
    done = nkp_use_dock(&p->children, dock, (int)place.origin.x,
        (int)place.origin.y, nkp_whole_screen(), 0 /* they move along */);
    objc_autoreleasePoolPop(pool);
    return done;
}
