/*
 * neuklear_system_cocoa_owned.h - a window that belongs to another one.
 * neuklear_system_cocoa.h includes this file itself, it is not meant to be included
 * by programs.
 *
 * It is a child of the other window. Cocoa keeps it above, minimises both together
 * and also moves it along, as is usual there.
 */

static struct nkp_family*
nkp_family(struct nk_system *p)
{
    return &p->family;
}

/* The middle of the owner. */
static void
nkp_tie(struct nk_system *p, struct nk_system *owner)
{
    const CGRect outer = nkp_get_rect(owner->window, "frame");
    CGRect own = nkp_get_rect(p->window, "frame");
    own.origin.x = outer.origin.x + (outer.size.width - own.size.width) / 2;
    own.origin.y = outer.origin.y + (outer.size.height - own.size.height) / 2;
    NKP_CALL(void, (id, SEL, CGRect, BOOL))(p->window,
        NKP_SEL("setFrame:display:"), own, NO);
    NKP_CALL(void, (id, SEL, id, long))(owner->window,
        NKP_SEL("addChildWindow:ordered:"), p->window, 1l /* above */);
}

static void
nkp_untie(struct nk_system *p, struct nk_system *owner)
{
    nkp_send_id(owner->window, "removeChildWindow:", p->window);
}

/* Cocoa has nothing for it: nkp_keep_from_owner() asks for the number. */
static void
nkp_accept_input(struct nk_system *p, int accept)
{
    (void)p; (void)accept;
}

/* The window of the last question in front of p gets the keyboard. */
static void
nkp_show_question(struct nk_system *p)
{
    struct nk_system *child = p->family.first;
    while (child && !child->family.blocks) child = child->family.next;
    if (!child) return;
    if (child->family.blocked) nkp_show_question(child);
    else nkp_send_id(child->window, "makeKeyAndOrderFront:", 0);
}

/* A key or a button that a window with a question in front of it leaves out. */
static int
nkp_keep_from_owner(id event, long type)
{
    const int press = type == 1 || type == 3 || type == 25;
    struct nk_system *p;
    if (!press && type != 2 && type != 4 && type != 26 && type != 22 &&
        !(type >= 10 && type <= 12)) return 0;
    p = nkp_receiver(event);
    if (!p || !p->family.blocked) return 0;
    if (press) nkp_show_question(p);
    return 1;
}
