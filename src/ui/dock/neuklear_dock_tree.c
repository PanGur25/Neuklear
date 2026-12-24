#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                          DOCK TREE
 *
 * The panels, the nodes that hold them and how they divide the space. There is
 * one tree for the area and one for each floating window. Nothing here knows
 * about mouse or drawing. Panels, nodes and floating windows are named by their
 * index, since the arrays move when they grow.
 * ===============================================================*/
NK_INTERN nk_bool
nk_dock_grow(struct nk_dock *dock, void **items, int *capacity, int needed,
    nk_size item_size)
{
    void *bigger;
    int room = *capacity ? *capacity : 8;
    if (needed <= *capacity) return nk_true;
    while (room < needed) room *= 2;
    bigger = dock->pool.alloc(dock->pool.userdata, 0, (nk_size)room * item_size);
    if (!bigger) return nk_false;
    nk_zero(bigger, (nk_size)room * item_size);
    if (*items) {
        NK_MEMCPY(bigger, *items, (nk_size)*capacity * item_size);
        dock->pool.free(dock->pool.userdata, *items);
    }
    *items = bigger;
    *capacity = room;
    return nk_true;
}
/* Makes sure that the next `count` calls of nk_dock_new_node succeed. */
NK_LIB nk_bool
nk_dock_reserve_nodes(struct nk_dock *dock, int count)
{
    void *items = dock->nodes;
    nk_bool ok = nk_dock_grow(dock, &items, &dock->node_capacity,
        dock->node_count + count, sizeof(struct nk_dock_node));
    dock->nodes = (struct nk_dock_node*)items;
    return ok;
}
NK_LIB int
nk_dock_new_node(struct nk_dock *dock)
{
    struct nk_dock_node *node;
    int i;
    for (i = 0; i < dock->node_count; ++i)
        if (!dock->nodes[i].used) break;
    NK_ASSERT(i < dock->node_capacity);
    if (i == dock->node_count) dock->node_count++;
    node = &dock->nodes[i];
    nk_zero(node, sizeof(*node));
    node->used = nk_true;
    node->parent = NK_DOCK_NONE;
    node->child[0] = node->child[1] = NK_DOCK_NONE;
    node->first = node->active = NK_DOCK_NONE;
    node->ratio = 0.5f;
    return i;
}

/* ----------------------------------------------------------------- panels */

/* Panel names are cut like the names of windows. */
NK_LIB int
nk_dock_name_length(const char *name)
{
    int len = nk_strlen(name);
    return NK_MIN(len, NK_WINDOW_MAX_NAME - 1);
}
NK_LIB int
nk_dock_find_panel(const struct nk_dock *dock, const char *name, int len)
{
    int i, k;
    for (i = 0; i < dock->panel_count; ++i) {
        const char *other = dock->panels[i].name;
        for (k = 0; k < len && other[k] == name[k]; ++k);
        if (k == len && !other[k]) return i;
    }
    return NK_DOCK_NONE;
}
NK_LIB int
nk_dock_add_panel(struct nk_dock *dock, const char *name, int len)
{
    struct nk_dock_panel *panel;
    void *items = dock->panels;
    nk_bool ok = nk_dock_grow(dock, &items, &dock->panel_capacity,
        dock->panel_count + 1, sizeof(struct nk_dock_panel));
    dock->panels = (struct nk_dock_panel*)items;
    if (!ok) return NK_DOCK_NONE;

    panel = &dock->panels[dock->panel_count];
    nk_zero(panel, sizeof(*panel));
    NK_MEMCPY(panel->name, name, (nk_size)len);
    panel->node = panel->next = NK_DOCK_NONE;
    /* shown at once; it disappears if the program does not build it */
    panel->called = nk_true;
    return dock->panel_count++;
}
/* The tab on top; a panel that the program does not build cannot be it. */
NK_LIB int
nk_dock_shown_tab(const struct nk_dock *dock, int node)
{
    const struct nk_dock_node *group = &dock->nodes[node];
    int i = group->active;
    if (i != NK_DOCK_NONE && dock->panels[i].present) return i;
    for (i = group->first; i != NK_DOCK_NONE; i = dock->panels[i].next)
        if (dock->panels[i].present) return i;
    return NK_DOCK_NONE;
}

/* ---------------------------------------------------------- changing nodes */

/* The floating window that a node belongs to, NK_DOCK_NONE for the area. */
NK_LIB int
nk_dock_home(const struct nk_dock *dock, int node)
{
    int i;
    while (dock->nodes[node].parent != NK_DOCK_NONE)
        node = dock->nodes[node].parent;
    for (i = 0; i < dock->float_count; ++i)
        if (dock->floats[i].used && dock->floats[i].root == node) return i;
    return NK_DOCK_NONE;
}
/* Puts `node` in the place of `old`. */
NK_INTERN void
nk_dock_replace_node(struct nk_dock *dock, int old, int node)
{
    const int parent = dock->nodes[old].parent;
    const int home = nk_dock_home(dock, old);
    dock->nodes[node].parent = parent;
    if (parent != NK_DOCK_NONE)
        dock->nodes[parent].child[dock->nodes[parent].child[1] == old] = node;
    else if (home != NK_DOCK_NONE) dock->floats[home].root = node;
    else dock->root = node;
}
/* Takes a node with all below it out of its tree. Its parent disappears, the
 * other part takes over the whole space. So does an empty floating window. */
NK_LIB void
nk_dock_unlink_node(struct nk_dock *dock, int node)
{
    const int parent = dock->nodes[node].parent;
    if (parent == NK_DOCK_NONE) {
        const int home = nk_dock_home(dock, node);
        if (home != NK_DOCK_NONE) dock->floats[home].used = nk_false;
        else if (dock->root == node) dock->root = NK_DOCK_NONE;
    } else {
        const struct nk_dock_node *split = &dock->nodes[parent];
        nk_dock_replace_node(dock, parent, split->child[split->child[0] == node]);
        dock->nodes[parent].used = nk_false;
        dock->nodes[node].parent = NK_DOCK_NONE;
    }
}
NK_LIB void
nk_dock_add_tab(struct nk_dock *dock, int node, int panel)
{
    int *link = &dock->nodes[node].first;
    while (*link != NK_DOCK_NONE) link = &dock->panels[*link].next;
    *link = panel;
    dock->panels[panel].next = NK_DOCK_NONE;
    dock->panels[panel].node = node;
    dock->nodes[node].active = panel;
}
/* A new group with one tab. A node has to be reserved. */
NK_LIB int
nk_dock_new_group(struct nk_dock *dock, int panel)
{
    const int group = nk_dock_new_node(dock);
    nk_dock_add_tab(dock, group, panel);
    return group;
}
/* Takes a panel out of its group. An empty group disappears. */
NK_LIB void
nk_dock_detach(struct nk_dock *dock, int panel)
{
    const int node = dock->panels[panel].node;
    struct nk_dock_node *group;
    int *link;
    if (node == NK_DOCK_NONE) return;

    group = &dock->nodes[node];
    link = &group->first;
    while (*link != panel) link = &dock->panels[*link].next;
    *link = dock->panels[panel].next;
    if (group->active == panel)
        group->active = *link != NK_DOCK_NONE ? *link : group->first;
    dock->panels[panel].node = dock->panels[panel].next = NK_DOCK_NONE;
    if (dock->flyout == panel) dock->flyout = NK_DOCK_NONE;
    if (group->first != NK_DOCK_NONE) return;

    nk_dock_unlink_node(dock, node);
    dock->nodes[node].used = nk_false;
}
/* Moves all tabs of a tree into a group; the tree is gone afterwards. */
NK_INTERN void
nk_dock_merge_tabs(struct nk_dock *dock, int group, int tree)
{
    struct nk_dock_node *node = &dock->nodes[tree];
    int active = node->active, i;
    node->used = nk_false;
    if (node->child[0] != NK_DOCK_NONE) {
        nk_dock_merge_tabs(dock, group, node->child[0]);
        active = dock->nodes[group].active;
        nk_dock_merge_tabs(dock, group, node->child[1]);
    }
    while ((i = node->first) != NK_DOCK_NONE) {
        node->first = dock->panels[i].next;
        nk_dock_add_tab(dock, group, i);
    }
    dock->nodes[group].active = active; /* of the first group */
}
/* Docks a tree that belongs nowhere at a node or, without one, at the whole
 * area. A node has to be reserved. */
NK_LIB void
nk_dock_attach(struct nk_dock *dock, int group, int node,
    enum nk_dock_side side, float share)
{
    int split, first;
    if (node == NK_DOCK_NONE) node = dock->root;
    if (node == NK_DOCK_NONE) {
        dock->root = group;
        return;
    }
    if (side == NK_DOCK_CENTER) {
        if (dock->nodes[node].child[0] == NK_DOCK_NONE &&
            !dock->nodes[node].hidden)
        {
            nk_dock_merge_tabs(dock, node, group);
            return;
        }
        side = NK_DOCK_LEFT; /* everything there is hidden */
    }
    split = nk_dock_new_node(dock);
    nk_dock_replace_node(dock, node, split);
    first = side == NK_DOCK_LEFT || side == NK_DOCK_TOP;
    dock->nodes[split].stacked = side == NK_DOCK_TOP || side == NK_DOCK_BOTTOM;
    dock->nodes[split].ratio = first ? share : 1.0f - share;
    dock->nodes[split].child[!first] = group;
    dock->nodes[split].child[first] = node;
    dock->nodes[group].parent = dock->nodes[node].parent = split;
}

/* ------------------------------------------------------- floating windows */

/* Makes sure that the next call of nk_dock_new_float succeeds. */
NK_LIB nk_bool
nk_dock_reserve_float(struct nk_dock *dock)
{
    void *items = dock->floats;
    nk_bool ok = nk_dock_grow(dock, &items, &dock->float_capacity,
        dock->float_count + 1, sizeof(struct nk_dock_float));
    dock->floats = (struct nk_dock_float*)items;
    return ok;
}
/* Puts a tree that belongs nowhere into a window of its own, on top. */
NK_LIB int
nk_dock_new_float(struct nk_dock *dock, int root, struct nk_rect bounds)
{
    struct nk_dock_float *window;
    int i;
    for (i = 0; i < dock->float_count; ++i)
        if (!dock->floats[i].used) break;
    NK_ASSERT(i < dock->float_capacity);
    if (i == dock->float_count) dock->float_count++;
    window = &dock->floats[i];
    nk_zero(window, sizeof(*window));
    window->used = nk_true;
    window->root = root;
    window->bounds = bounds;
    nk_dock_raise_float(dock, i);
    return i;
}
NK_LIB void
nk_dock_raise_float(struct nk_dock *dock, int index)
{
    dock->floats[index].stack = ++dock->stack;
    dock->floats[index].raised = nk_true;
}
/* The window that lies directly above the one with the number `stack`; 0 for
 * the lowest one. */
NK_LIB int
nk_dock_next_float(const struct nk_dock *dock, nk_uint stack)
{
    int i, next = NK_DOCK_NONE;
    for (i = 0; i < dock->float_count; ++i) {
        const struct nk_dock_float *window = &dock->floats[i];
        if (!window->used || window->stack <= stack) continue;
        if (next == NK_DOCK_NONE || window->stack < dock->floats[next].stack)
            next = i;
    }
    return next;
}
/* Lets a panel float that has no place yet. */
NK_LIB nk_bool
nk_dock_float_panel(struct nk_dock *dock, int panel)
{
    if (!nk_dock_reserve_nodes(dock, 1) || !nk_dock_reserve_float(dock))
        return nk_false;
    nk_dock_new_float(dock, nk_dock_new_group(dock, panel),
        dock->panels[panel].bounds);
    return nk_true;
}

/* --------------------------------------------------------- dividing space */

NK_LIB float
nk_dock_tab_height(const struct nk_style *style)
{
    return style->font->height + 2 * style->dock.tab_padding.y;
}
/* Size of the first of two parts. Neither gets less than its minimum, unless
 * there is not enough for both. */
NK_LIB float
nk_dock_divide(float space, float ratio, float min_first, float min_second)
{
    float first;
    if (space <= 0) return 0;
    if (space < min_first + min_second)
        return (float)(int)(space * min_first / (min_first + min_second));
    first = (float)(int)(space * ratio + 0.5f);
    return NK_CLAMP(min_first, first, space - min_second);
}
/* The place that a new panel gets at a side of `whole`. */
NK_LIB struct nk_rect
nk_dock_cut(const struct nk_style *style, struct nk_rect whole,
    struct nk_vec2 min_rest, enum nk_dock_side side, float share)
{
    const struct nk_style_dock *look = &style->dock;
    const nk_bool stacked = side == NK_DOCK_TOP || side == NK_DOCK_BOTTOM;
    const nk_bool first = side == NK_DOCK_LEFT || side == NK_DOCK_TOP;
    const float space = (stacked ? whole.h : whole.w) - look->splitter_size;
    const float min_new = stacked ?
        look->min_size.y + nk_dock_tab_height(style) : look->min_size.x;
    const float rest = stacked ? min_rest.y : min_rest.x;
    float size;
    if (side == NK_DOCK_CENTER) return whole;
    size = first ? nk_dock_divide(space, share, min_new, rest) :
        space - nk_dock_divide(space, 1.0f - share, rest, min_new);
    size = NK_MAX(size, 0);
    if (stacked) {
        if (!first) whole.y += whole.h - size;
        whole.h = size;
    } else {
        if (!first) whole.x += whole.w - size;
        whole.w = size;
    }
    return whole;
}
/* Finds out which nodes are visible and how small they may become. */
NK_LIB void
nk_dock_measure(struct nk_dock *dock, const struct nk_style *style, int index)
{
    struct nk_dock_node *node = &dock->nodes[index];
    node->splitter = nk_rect(0,0,0,0);
    if (node->child[0] == NK_DOCK_NONE) {
        node->visible = !node->hidden &&
            nk_dock_shown_tab(dock, index) != NK_DOCK_NONE;
        node->min = style->dock.min_size;
        node->min.y += nk_dock_tab_height(style);
    } else {
        const struct nk_dock_node *a = &dock->nodes[node->child[0]];
        const struct nk_dock_node *b = &dock->nodes[node->child[1]];
        nk_dock_measure(dock, style, node->child[0]);
        nk_dock_measure(dock, style, node->child[1]);
        node->visible = a->visible || b->visible;
        if (!a->visible) node->min = b->min;
        else if (!b->visible) node->min = a->min;
        else if (node->stacked) {
            node->min.x = NK_MAX(a->min.x, b->min.x);
            node->min.y = a->min.y + b->min.y + style->dock.splitter_size;
        } else {
            node->min.x = a->min.x + b->min.x + style->dock.splitter_size;
            node->min.y = NK_MAX(a->min.y, b->min.y);
        }
    }
}
NK_LIB void
nk_dock_arrange(struct nk_dock *dock, const struct nk_style *style, int index,
    struct nk_rect bounds)
{
    struct nk_dock_node *node = &dock->nodes[index];
    const struct nk_dock_node *a, *b;
    struct nk_rect first = bounds, second = bounds;
    node->bounds = bounds;
    if (node->child[0] == NK_DOCK_NONE) return;

    a = &dock->nodes[node->child[0]];
    b = &dock->nodes[node->child[1]];
    dock->nodes[node->child[0]].home = node->home;
    dock->nodes[node->child[1]].home = node->home;
    if (a->visible && b->visible) {
        const float gap = style->dock.splitter_size;
        node->splitter = bounds;
        if (node->stacked) {
            first.h = nk_dock_divide(bounds.h - gap, node->ratio, a->min.y, b->min.y);
            node->splitter.y += first.h;
            node->splitter.h = gap;
            second.y += first.h + gap;
            second.h = NK_MAX(bounds.h - first.h - gap, 0);
        } else {
            first.w = nk_dock_divide(bounds.w - gap, node->ratio, a->min.x, b->min.x);
            node->splitter.x += first.w;
            node->splitter.w = gap;
            second.x += first.w + gap;
            second.w = NK_MAX(bounds.w - first.w - gap, 0);
        }
    }
    nk_dock_arrange(dock, style, node->child[0], first);
    nk_dock_arrange(dock, style, node->child[1], second);
}

/* --------------------------------------------------------------- interface */

NK_API void
nk_dock_init(struct nk_dock *dock, const struct nk_allocator *alloc)
{
    NK_ASSERT(dock);
    NK_ASSERT(alloc);
    if (!dock || !alloc) return;
    nk_zero(dock, sizeof(*dock));
    dock->pool = *alloc;
    dock->root = dock->current = dock->flyout = NK_DOCK_NONE;
    dock->held = dock->target = dock->enter = NK_DOCK_NONE;
}
#ifdef NK_INCLUDE_DEFAULT_ALLOCATOR
NK_API void
nk_dock_init_default(struct nk_dock *dock)
{
    struct nk_allocator alloc;
    alloc.userdata.ptr = 0;
    alloc.alloc = nk_malloc;
    alloc.free = nk_mfree;
    nk_dock_init(dock, &alloc);
}
#endif
NK_API void
nk_dock_free(struct nk_dock *dock)
{
    NK_ASSERT(dock);
    if (!dock || !dock->pool.free) return;
    if (dock->panels) dock->pool.free(dock->pool.userdata, dock->panels);
    if (dock->nodes) dock->pool.free(dock->pool.userdata, dock->nodes);
    if (dock->floats) dock->pool.free(dock->pool.userdata, dock->floats);
    if (dock->standard) dock->pool.free(dock->pool.userdata, dock->standard);
    nk_zero(dock, sizeof(*dock));
}
/* The index of a panel by its name, which may be a new one. */
NK_LIB int
nk_dock_get_panel(struct nk_dock *dock, const char *name)
{
    const int len = nk_dock_name_length(name);
    const int panel = nk_dock_find_panel(dock, name, len);
    NK_ASSERT(len && "a panel needs a name");
    if (!len) return NK_DOCK_NONE;
    return panel != NK_DOCK_NONE ? panel : nk_dock_add_panel(dock, name, len);
}
NK_API nk_bool
nk_dock_place(struct nk_dock *dock, const char *name, const char *other,
    enum nk_dock_side side, float share)
{
    int panel, at = NK_DOCK_NONE, node = NK_DOCK_NONE;
    NK_ASSERT(dock);
    NK_ASSERT(name);
    if (!dock || !name) return nk_false;
    if (other) {
        at = nk_dock_find_panel(dock, other, nk_dock_name_length(other));
        if (at == NK_DOCK_NONE || dock->panels[at].node == NK_DOCK_NONE)
            return nk_false;
    }
    panel = nk_dock_get_panel(dock, name);
    if (panel == NK_DOCK_NONE || panel == at || !nk_dock_reserve_nodes(dock, 2))
        return nk_false;
    if (!(share > 0)) share = 0.5f;
    share = NK_CLAMP(0.01f, share, 0.99f);

    dock->action = NK_DOCK_IDLE; /* what is held may cease to exist */
    nk_dock_detach(dock, panel);
    panel = nk_dock_new_group(dock, panel);
    if (other) node = dock->panels[at].node;
    else if (side == NK_DOCK_CENTER && dock->root != NK_DOCK_NONE) {
        /* a tab needs a group: take the first one */
        node = dock->root;
        while (dock->nodes[node].child[0] != NK_DOCK_NONE)
            node = dock->nodes[node].child[0];
    }
    if (side == NK_DOCK_CENTER && node != NK_DOCK_NONE)
        nk_dock_merge_tabs(dock, node, panel); /* also into a hidden group */
    else nk_dock_attach(dock, panel, node, side, share);
    dock->changed = nk_true;
    return nk_true;
}
NK_API nk_bool
nk_dock_float(struct nk_dock *dock, const char *name, struct nk_rect bounds)
{
    int panel;
    NK_ASSERT(dock);
    NK_ASSERT(name);
    if (!dock || !name) return nk_false;
    panel = nk_dock_get_panel(dock, name);
    if (panel == NK_DOCK_NONE || !nk_dock_reserve_nodes(dock, 1) ||
        !nk_dock_reserve_float(dock)) return nk_false;
    dock->action = NK_DOCK_IDLE;
    nk_dock_detach(dock, panel);
    dock->panels[panel].bounds = bounds;
    dock->changed = nk_true;
    return nk_dock_float_panel(dock, panel);
}
