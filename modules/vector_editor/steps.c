/* Undo and redo: a ring of paths, the one that is seen is always among them. */

static struct nk_vector_path*
nkve_step(struct nk_vector_editor *e, int index)
{
    return &e->history[(e->history_begin + index) % (NK_VECTOR_UNDO + 1)];
}

static void
nkve_forget_steps(struct nk_vector_editor *e)
{
    e->history_begin = 0;
    e->history_count = 1;
    e->history_now = 0;
    e->history[0] = e->path;
}

NK_API void
nk_vector_editor_commit(struct nk_vector_editor *e, enum nk_vector_action action)
{
    if (e->history_now == NK_VECTOR_UNDO) /* the oldest one makes room */
        e->history_begin = (e->history_begin + 1) % (NK_VECTOR_UNDO + 1);
    else e->history_now++;
    e->history_count = e->history_now + 1;
    *nkve_step(e, e->history_now) = e->path;
    e->last = action;
    e->changed = e->committed = nk_true;
}

static void
nkve_go_to_step(struct nk_vector_editor *e, int index)
{
    if (index < 0 || index >= e->history_count) return;
    e->history_now = index;
    e->path = *nkve_step(e, index);
    e->held = 0;
    e->active = NK_VECTOR_NONE;
    e->active_anchor = -1;
    e->changed = nk_true;
}

NK_API void
nk_vector_editor_undo(struct nk_vector_editor *e)
{
    nkve_go_to_step(e, e->history_now - 1);
}

NK_API void
nk_vector_editor_redo(struct nk_vector_editor *e)
{
    nkve_go_to_step(e, e->history_now + 1);
}

NK_API int
nk_vector_editor_undo_steps(const struct nk_vector_editor *e)
{
    return e->history_now;
}
