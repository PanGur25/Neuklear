/* What the buttons do. */

#define NKVE_VALUE(type, name, standard) \
    {#name, type, NK_OFFSETOF(struct nk_vector_style, name), standard}
static const struct nk_style_own_value nkve_style_values[] = {
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, background, "darker(window.background, 25%)"),
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, grid, "alpha(text.color, 12%)"),
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, border, "alpha(text.color, 50%)"),
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, line, "text.color"),
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, anchor, "#ffffff"),
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, anchor_border, "#141414"),
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, selected, "#ffa528"),
    NKVE_VALUE(NK_STYLE_VALUE_COLOR, handle, "#64a0ff"),
    NKVE_VALUE(NK_STYLE_VALUE_NUMBER, line_thickness, "2"),
    NKVE_VALUE(NK_STYLE_VALUE_NUMBER, anchor_size, "11"),
    NKVE_VALUE(NK_STYLE_VALUE_NUMBER, handle_size, "8"),
    {0, NK_STYLE_VALUE_NONE, 0, 0}
};
static const struct nk_style_own nkve_style_own = {"vector_editor", nk_true, nkve_style_values};

NK_API void
nk_vector_editor_init(struct nk_vector_editor *e)
{
    struct nk_vector_style *style = &e->style;
    memset(e, 0, sizeof(*e));
    e->zoom = 1;
    e->zoom_min = 0.1f;
    e->zoom_max = 10;
    e->show_grid = nk_true;
    e->grid_size = 20;
    e->active_anchor = -1;
    style->background = nk_rgb(30, 32, 40);
    style->grid = nk_rgba(200, 200, 210, 30);
    style->border = nk_rgb(110, 110, 120);
    style->line = nk_rgb(240, 240, 240);
    style->anchor = nk_rgb(255, 255, 255);
    style->anchor_border = nk_rgb(20, 20, 20);
    style->selected = nk_rgb(255, 165, 40);
    style->handle = nk_rgb(100, 160, 255);
    style->line_thickness = 2;
    style->anchor_size = 11;
    style->handle_size = 8;
    e->last_style = *style;
    nkve_forget_steps(e);
}

/* The first part that is shown in a frame forgets what happened in the last one. */
static void
nkve_new_frame(struct nk_context *ctx, struct nk_vector_editor *e)
{
    nk_style_own_follow(ctx, &nkve_style_own, &e->style, &e->last_style);
    if (e->frame == ctx->seq) return;
    e->frame = ctx->seq;
    e->changed = e->committed = nk_false;
}

NK_API const char*
nk_vector_action_name(enum nk_vector_action action)
{
    static const char *const names[NK_VECTOR_ACTIONS] = {"None", "Move anchor",
        "Move handle", "Add anchor", "Close", "Open", "Delete", "Change kind",
        "Add handles", "Delete handles", "Clear", "Seed"};
    return (int)action >= 0 && action < NK_VECTOR_ACTIONS ? names[action] : "";
}

NK_API void
nk_vector_editor_clear(struct nk_vector_editor *e)
{
    if (!e->path.count) return;
    memset(&e->path, 0, sizeof(e->path));
    nk_vector_editor_commit(e, NK_VECTOR_CLEAR);
}

NK_API void
nk_vector_editor_seed(struct nk_vector_editor *e)
{
    struct nk_vector_anchor *a = e->path.anchors;
    memset(&e->path, 0, sizeof(e->path));
    e->path.count = 3;
    a[0].at = nk_vec2(230, 170);
    a[0].out = nk_vec2(35, -46);
    a[1].at = nk_vec2(322, 170);
    a[1].in = nk_vec2(-35, -46);
    a[1].out = nk_vec2(31, 46);
    a[2].at = nk_vec2(394, 232);
    a[2].in = nk_vec2(-31, 46);
    nk_vector_editor_commit(e, NK_VECTOR_SEED);
}

static nk_bool
nkve_any_selected(const struct nk_vector_path *path)
{
    int i;
    for (i = 0; i < path->count; ++i)
        if (path->anchors[i].selected) return nk_true;
    return nk_false;
}

NK_API void
nk_vector_editor_set_kind(struct nk_vector_editor *e, enum nk_vector_kind kind)
{
    nk_bool changed = nk_false;
    int i;
    e->kind = kind;
    for (i = 0; i < e->path.count; ++i) {
        struct nk_vector_anchor *a = &e->path.anchors[i];
        if (!a->selected || a->kind == kind) continue;
        a->kind = kind;
        /* the longer handle keeps its place */
        if (!nkve_is_zero(a->in) || !nkve_is_zero(a->out)) {
            const nk_bool out = nkve_length(a->out) >= nkve_length(a->in);
            nkve_set_handle(a, out, out ? a->out : a->in);
        }
        changed = nk_true;
    }
    if (changed) nk_vector_editor_commit(e, NK_VECTOR_CHANGE_KIND);
}

NK_API void
nk_vector_editor_add_handles(struct nk_vector_editor *e)
{
    const nk_bool all = !nkve_any_selected(&e->path);
    nk_bool changed = nk_false;
    int i;
    for (i = 0; i < e->path.count; ++i) {
        struct nk_vector_anchor *a = &e->path.anchors[i];
        if ((!all && !a->selected) || !nkve_is_zero(a->in) || !nkve_is_zero(a->out)) continue;
        nkve_make_handles(&e->path, i);
        changed = nk_true;
    }
    if (changed) nk_vector_editor_commit(e, NK_VECTOR_ADD_HANDLES);
}

NK_API void
nk_vector_editor_delete_handles(struct nk_vector_editor *e)
{
    const nk_bool all = !nkve_any_selected(&e->path);
    nk_bool changed = nk_false;
    int i;
    for (i = 0; i < e->path.count; ++i) {
        struct nk_vector_anchor *a = &e->path.anchors[i];
        if ((!all && !a->selected) || (nkve_is_zero(a->in) && nkve_is_zero(a->out))) continue;
        a->in = a->out = nk_vec2(0, 0);
        changed = nk_true;
    }
    if (changed) nk_vector_editor_commit(e, NK_VECTOR_DELETE_HANDLES);
}

NK_API void
nk_vector_editor_delete(struct nk_vector_editor *e)
{
    struct nk_vector_path *path = &e->path;
    int i, count = 0;
    for (i = 0; i < path->count; ++i)
        if (!path->anchors[i].selected) path->anchors[count++] = path->anchors[i];
    if (count == path->count) return;
    path->count = count;
    if (count < 2) path->closed = nk_false;
    e->active_anchor = -1;
    nk_vector_editor_commit(e, NK_VECTOR_DELETE);
}
