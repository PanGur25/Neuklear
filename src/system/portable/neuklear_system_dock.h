/*
 * neuklear_system_dock.h - keeps one window of the system for each floating
 * window of a dock. The parts of neuklear_system.h include this file
 * themselves, it is not meant to be included by programs.
 *
 * Here is what all systems have in common: which windows there are, their
 * places and their order. How a window is made and painted is up to the
 * nkp_pane functions of each system, which defines struct nkp_pane first.
 */
#include <math.h>

struct nkp_child {
    struct nkp_child *next;
    struct nkp_pane pane;
    int surface, popup;
    int wanted; /* the dock has it in this frame */
    int rank;   /* 0 is the lowest one, -1: not shown yet */
    int x, y;   /* on the screen */
    int width, height;
};

struct nkp_children {
    struct nk_dock *dock; /* its floating windows are the children */
    struct nk_dock *failed; /* windows could not be made for it */
    struct nkp_child *first; /* the highest one */
    int x, y; /* corner of the main window on the screen */
};

/* Makes a window that is not visible yet. It has no frame of the system: the
 * dock draws and moves it. It stays above the main one and is minimised and
 * closed together with it. Returns 0 on failure. */
static int nkp_pane_open(struct nk_system *p, struct nkp_child *child,
    const char *title);
/* Also accepts what a failed nkp_pane_open() has left. */
static void nkp_pane_close(struct nk_system *p, struct nkp_child *child);
/* Gives it memory for a frame of another size. Without memory it returns 0. */
static int nkp_pane_resize(struct nk_system *p, struct nkp_child *child,
    int width, int height);
/* Draws its surface; left and top are its corner in the interface. */
static void nkp_pane_draw(struct nk_system *p, struct nkp_child *child,
    int left, int top, struct nk_color background);
/* Shows the frame, after bringing the window to its place if that is "moved"
 * and above all other ones if it is to be raised. */
static void nkp_pane_show(struct nk_system *p, struct nkp_child *child,
    int moved, int raise);

/* Takes a child out of the list and destroys it. */
static void
nkp_close_child(struct nk_system *p, struct nkp_child **link)
{
    struct nkp_child *child = *link;
    *link = child->next;
    nkp_pane_close(p, child);
    free(child);
}

static struct nkp_child*
nkp_open_child(struct nk_system *p, struct nkp_children *all,
    const struct nk_dock_window *look)
{
    struct nkp_child *child = (struct nkp_child*)calloc(1, sizeof(*child));
    if (!child) return 0;
    child->surface = look->surface;
    child->popup = look->popup;
    child->rank = -1;
    if (!nkp_pane_open(p, child, look->title ? look->title : "")) {
        nkp_pane_close(p, child);
        free(child);
        return 0;
    }
    child->next = all->first;
    all->first = child;
    return child;
}

/* Draws a child and brings its window to the wanted place. */
static int
nkp_update_child(struct nk_system *p, const struct nkp_children *all,
    struct nkp_child *child, const struct nk_rect r, int raise,
    struct nk_color background)
{
    const int left = (int)floor(r.x), top = (int)floor(r.y);
    const int width = rfb_max((int)ceil(r.x + r.w) - left, 1);
    const int height = rfb_max((int)ceil(r.y + r.h) - top, 1);
    const int x = all->x + left, y = all->y + top;
    int moved = x != child->x || y != child->y;
    if (width != child->width || height != child->height) {
        if (!nkp_pane_resize(p, child, width, height)) return 0;
        moved = 1;
    }
    child->x = x;
    child->y = y;
    child->width = width;
    child->height = height;
    nkp_pane_draw(p, child, left, top, background);
    nkp_pane_show(p, child, moved, raise);
    return 1;
}

/* Makes the list of children the one of the dock. Afterwards another surface
 * is selected. Returns 0 if a window cannot be made. */
static int
nkp_update_children(struct nk_system *p, struct nkp_children *all,
    const struct nk_context *ctx, struct nk_color background)
{
    struct nkp_child *child, **link;
    struct nk_dock_window look;
    int i, failed = 0, raise = 0;
    for (child = all->first; child; child = child->next) child->wanted = 0;
    for (i = 0; all->dock && !failed &&
        nk_dock_get_window(ctx, all->dock, i, &look); ++i) {
        for (link = &all->first; *link; link = &(*link)->next)
            if (!(*link)->wanted && (*link)->surface == look.surface) break;
        child = *link;
        if (!child) {
            child = nkp_open_child(p, all, &look);
        } else if (link != &all->first) {
            /* they come from the lowest to the highest, so in the end the
             * list is sorted again */
            *link = child->next;
            child->next = all->first;
            all->first = child;
        }
        if (!child) return 0;
        /* one that changes its place in the order is raised, and then all
         * that belong above it */
        if (child->rank != i) raise = 1;
        child->rank = i;
        failed = !nkp_update_child(p, all, child, look.bounds, raise,
            background);
        child->wanted = 1;
    }
    for (link = &all->first; *link;) {
        if ((*link)->wanted) link = &(*link)->next;
        else nkp_close_child(p, link);
    }
    return !failed;
}

/* Tells the dock where the screen is, seen from the main window: x and y are
 * the corner of its inside, "screen" is a place in the same coordinates. If it
 * was moved, the others stay where they are. */
static void
nkp_locate_dock(struct nkp_children *all, int x, int y, struct nk_rect screen)
{
    nk_dock_move_windows(all->dock, nk_vec2((float)(all->x - x),
        (float)(all->y - y)));
    all->x = x;
    all->y = y;
    screen.x -= (float)x;
    screen.y -= (float)y;
    nk_dock_use_windows(all->dock, screen);
}

/* Puts the windows of the dock before back into the main one and shows those of
 * another dock. If "stays", they are where they were on the screen when that dock
 * was last used, even if the main window has been moved since. The place is as in
 * nkp_locate_dock(). */
static int
nkp_use_dock(struct nkp_children *all, struct nk_dock *dock, int x, int y,
    struct nk_rect screen, int stays)
{
    struct nk_dock *before = all->dock;
    struct nkp_child *child;
    if (dock && dock == all->failed) return 0;
    all->failed = 0;
    if (dock == before) return 1;
    if (before) {
        nk_dock_use_windows(before, nk_rect(0, 0, 0, 0));
        before->put_aside = dock != 0;
        before->corner = nk_vec2((float)all->x, (float)all->y);
    }
    /* the numbers of the surfaces are the same in every dock; the old windows
     * are closed once the new ones are there */
    for (child = all->first; child; child = child->next) child->surface = -1;
    all->dock = dock;
    all->x = x;
    all->y = y;
    if (!dock) return 1;
    if (dock->put_aside && stays) {
        all->x = (int)dock->corner.x;
        all->y = (int)dock->corner.y;
    }
    dock->put_aside = nk_false;
    nkp_locate_dock(all, x, y, screen);
    return 1;
}

/* A window could not be made: the panels go back into the main one. The dock is
 * remembered, for the program may ask for it again in every frame. */
static void
nkp_give_up_dock(struct nk_system *p, struct nkp_children *all)
{
    struct nk_dock *dock = all->dock;
    nk_system_use_dock(p, 0);
    all->failed = dock;
}
