/* The nodes and their links, without anything that is seen. */

static void
nkne_push(struct nk_node_editor *editor, struct nk_node *node)
{
    node->next = 0;
    node->prev = editor->end;
    if (editor->end) editor->end->next = node;
    else editor->begin = node;
    editor->end = node;
}

static void
nkne_pop(struct nk_node_editor *editor, struct nk_node *node)
{
    if (node->next) node->next->prev = node->prev;
    if (node->prev) node->prev->next = node->next;
    if (editor->end == node) editor->end = node->prev;
    if (editor->begin == node) editor->begin = node->next;
    node->next = node->prev = 0;
}

/* The link that ends at an input; there is at most one. */
static struct nk_node_link*
nkne_find_link(struct nk_node_editor *editor, int to_id, int to_slot)
{
    int i;
    for (i = 0; i < editor->link_count; ++i)
        if (editor->links[i].to_id == to_id && editor->links[i].to_slot == to_slot)
            return &editor->links[i];
    return 0;
}

#define NKNE_VALUE(type, name, standard) \
    {#name, type, NK_OFFSETOF(struct nk_node_editor_style, name), standard}
static const struct nk_style_own_value nkne_style_values[] = {
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, background, "darker(window.background, 11%)"),
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, grid, "#0000003c"),
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, selected_node_border, "#ff821e"),
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, node_border, "#64646400"),
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, selection, "#ff202040"),
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, selection_border, "#ff2020"),
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, slot, "#808080"),
    NKNE_VALUE(NK_STYLE_VALUE_COLOR, focus_border, "#4080ff"),
    NKNE_VALUE(NK_STYLE_VALUE_NUMBER, line_thickness, "5"),
    NKNE_VALUE(NK_STYLE_VALUE_NUMBER, rounding, "3"),
    NKNE_VALUE(NK_STYLE_VALUE_NUMBER, selected_border_thickness, "6"),
    NKNE_VALUE(NK_STYLE_VALUE_NUMBER, border_thickness, "6"),
    NKNE_VALUE(NK_STYLE_VALUE_NUMBER, slot_radius, "8"),
    {0, NK_STYLE_VALUE_NONE, 0, 0}
};
static const struct nk_style_own nkne_style_own = {"node_editor", nk_true, nkne_style_values};

NK_API void
nk_node_editor_init(struct nk_node_editor *editor)
{
    struct nk_node_editor_style *style = &editor->style;
    memset(editor, 0, sizeof(*editor));
    editor->show_grid = nk_true;
    editor->zoom = editor->shown_zoom = editor->wanted_zoom = 1;

    style->background = nk_rgb(40, 40, 40);
    style->grid = nk_rgba(0, 0, 0, 60);
    style->selected_node_border = nk_rgb(255, 130, 30);
    style->node_border = nk_rgba(100, 100, 100, 0);
    style->selection = nk_rgba(255, 32, 32, 64);
    style->selection_border = nk_rgb(255, 32, 32);
    style->slot = nk_rgb(128, 128, 128);
    style->focus_border = nk_rgb(64, 128, 255);
    style->minimap = nk_rect(0.75f, 0.8f, 0.99f, 0.99f);
    style->line_thickness = 5;
    style->grid_size = 64;
    style->rounding = 3;
    style->zoom_ratio = 0.1f;
    style->zoom_lerp_factor = 0.25f;
    style->selected_border_thickness = 6;
    style->border_thickness = 6;
    style->slot_radius = 8;
    style->slot_hover_factor = 1.2f;
    style->zoom_min = 0.2f;
    style->zoom_max = 3;
    style->snap = 5;
    style->allow_box = nk_true;
    style->show_minimap = nk_true;
    style->names_on_hover = nk_true;
    editor->last_style = *style;
}

NK_API void
nk_node_editor_fit(struct nk_node_editor *editor)
{
    editor->fit = nk_true; /* the space is known only while it is shown */
}

NK_API struct nk_node*
nk_node_editor_find(struct nk_node_editor *editor, int id)
{
    struct nk_node *node;
    for (node = editor->begin; node; node = node->next)
        if (node->id == id) return node;
    return 0;
}

NK_API struct nk_node*
nk_node_editor_add(struct nk_node_editor *editor, const char *title,
    struct nk_rect bounds, int input_count, int output_count)
{
    struct nk_node *node = 0;
    int i;
    for (i = 0; i < NK_NODE_EDITOR_NODES && !node; ++i)
        if (!editor->nodes[i].id) node = &editor->nodes[i];
    if (!node) return 0;
    memset(node, 0, sizeof(*node));
    node->id = ++editor->last_id;
    node->input_count = input_count;
    node->output_count = output_count;
    node->bounds = bounds;
    strncpy(node->title, title, sizeof(node->title) - 1);
    sprintf(node->name, "node %d", node->id);
    nkne_push(editor, node);
    editor->node_count++;
    return node;
}

NK_API void
nk_node_editor_remove(struct nk_node_editor *editor, int id)
{
    struct nk_node *node = nk_node_editor_find(editor, id);
    int i;
    if (!node) return;
    for (i = editor->link_count - 1; i >= 0; --i)
        if (editor->links[i].from_id == id || editor->links[i].to_id == id)
            editor->links[i] = editor->links[--editor->link_count];
    if (editor->linking_id == id) editor->linking = nk_false;
    if (editor->held_id == id) editor->held = 0;
    if (editor->selected == node) editor->selected = 0;
    nkne_pop(editor, node);
    node->id = 0;
    editor->node_count--;
}

NK_API nk_bool
nk_node_editor_link(struct nk_node_editor *editor, int from_id, int from_slot,
    int to_id, int to_slot)
{
    const struct nk_node *from = nk_node_editor_find(editor, from_id);
    const struct nk_node *to = nk_node_editor_find(editor, to_id);
    struct nk_node_link *link = nkne_find_link(editor, to_id, to_slot);
    if (!from || from_slot < 0 || from_slot >= from->output_count) return nk_false;
    if (!to || to_slot < 0 || to_slot >= to->input_count) return nk_false;
    if (!link) {
        if (editor->link_count >= NK_NODE_EDITOR_LINKS) return nk_false;
        link = &editor->links[editor->link_count++];
    }
    link->from_id = from_id;
    link->from_slot = from_slot;
    link->to_id = to_id;
    link->to_slot = to_slot;
    return nk_true;
}

NK_API void
nk_node_editor_unlink(struct nk_node_editor *editor, int to_id, int to_slot)
{
    struct nk_node_link *link = nkne_find_link(editor, to_id, to_slot);
    if (link) *link = editor->links[--editor->link_count];
}
