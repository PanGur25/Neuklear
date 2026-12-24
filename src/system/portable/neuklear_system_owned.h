/*
 * neuklear_system_owned.h - which window belongs to which. The parts of
 * neuklear_system.h include this file themselves, it is not meant to be included
 * by programs.
 *
 * Here is what all systems have in common. How a window is tied to another one is
 * up to the functions declared here, which each system defines.
 */
struct nkp_family {
    struct nk_system *owner;
    struct nk_system *first, *next; /* the windows it owns; the owner's next one */
    struct nk_software_context *gui; /* shows the pictures of the owner, or NULL */
    int blocks;      /* the owner takes no input as long as this one is open */
    int blocked;     /* by so many windows of its own */
    int interrupted; /* keys and buttons that are down now go up elsewhere */
};

static struct nkp_family *nkp_family(struct nk_system *p);
/* Keeps p above its owner, in the middle of it, and minimises it together with
 * it. Called before p is visible. */
static void nkp_tie(struct nk_system *p, struct nk_system *owner);
/* Makes it a window that belongs to nobody. */
static void nkp_untie(struct nk_system *p, struct nk_system *owner);
/* The window takes the mouse and the keys, or it does not. */
static void nkp_accept_input(struct nk_system *p, int accept);
/* Everything that is down goes up. */
static void nkp_release_everything(struct nk_system *p);

static void
nkp_join_family(struct nk_system *p, struct nk_system *owner, int blocks)
{
    struct nkp_family *own = nkp_family(p), *above = nkp_family(owner);
    own->owner = owner;
    own->blocks = blocks;
    own->next = above->first;
    above->first = p;
    if (!blocks) return;
    above->interrupted = 1;
    if (!above->blocked++) nkp_accept_input(owner, 0);
}

static void
nkp_leave_owner(struct nk_system *p)
{
    struct nkp_family *own = nkp_family(p), *above;
    struct nk_system *owner = own->owner, **link;
    if (!owner) return;
    above = nkp_family(owner);
    for (link = &above->first; *link != p;) link = &nkp_family(*link)->next;
    *link = own->next;
    own->owner = own->next = 0;
    if (own->gui) nk_software_share_images(own->gui, 0);
    own->gui = 0;
    if (own->blocks && !--above->blocked) nkp_accept_input(owner, 1);
    own->blocks = 0;
}

/* Before p is closed: what belongs to it stays open and belongs to nobody. */
static void
nkp_leave_family(struct nk_system *p)
{
    struct nkp_family *own = nkp_family(p);
    while (own->first) {
        struct nk_system *child = own->first;
        nkp_leave_owner(child);
        nkp_untie(child, p);
    }
    nkp_leave_owner(p);
}

/* Between nk_input_begin() and nk_input_end(). */
static void
nkp_check_interruption(struct nk_system *p, struct nk_context *ctx)
{
    struct nkp_family *own = nkp_family(p);
    if (!own->interrupted) return;
    own->interrupted = 0;
    nkp_release_everything(p);
    nk_input_motion(ctx, -10000, -10000); /* over nothing */
}
