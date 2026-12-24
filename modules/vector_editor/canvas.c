/* What mouse and keyboard do in the drawing. */

enum nkve_hold {
    NKVE_NOTHING, NKVE_ANCHORS, NKVE_HANDLE_IN, NKVE_HANDLE_OUT, NKVE_BOX, NKVE_VIEW
};

/* What lies under the mouse. */
struct nkve_target {
    int hold;   /* NKVE_NOTHING, NKVE_ANCHORS or one of the handles */
    int anchor;
};

static struct nkve_target
nkve_find(const struct nk_vector_editor *e, const struct nkve_view *v, struct nk_vec2 mouse)
{
    const float anchor = NK_MAX(e->style.anchor_size, 8) / 2 + 2;
    const float handle = NK_MAX(e->style.handle_size, 8) / 2 + 2;
    struct nkve_target found;
    int i, k;
    found.hold = NKVE_NOTHING;
    found.anchor = -1;
    for (i = e->path.count - 1; i >= 0; --i) {
        const struct nk_vector_anchor *a = &e->path.anchors[i];
        const struct nk_vec2 at = nkve_to_screen(v, a->at);
        if (NK_ABS(at.x - mouse.x) > anchor || NK_ABS(at.y - mouse.y) > anchor) continue;
        found.hold = NKVE_ANCHORS;
        found.anchor = i;
        return found;
    }
    for (i = e->path.count - 1; i >= 0; --i) for (k = 0; k < 2; ++k) {
        const struct nk_vector_anchor *a = &e->path.anchors[i];
        const struct nk_vec2 offset = k ? a->out : a->in;
        const struct nk_vec2 at = nkve_to_screen(v, nkve_add(a->at, offset));
        if (nkve_is_zero(offset) || nkve_length(nkve_sub(at, mouse)) > handle) continue;
        found.hold = k ? NKVE_HANDLE_OUT : NKVE_HANDLE_IN;
        found.anchor = i;
        return found;
    }
    return found;
}

static struct nk_vec2
nkve_snap(const struct nk_vector_editor *e, struct nk_vec2 at)
{
    if (!e->snap || e->grid_size <= 0) return at;
    return nk_vec2((float)floor(at.x / e->grid_size + 0.5f) * e->grid_size,
        (float)floor(at.y / e->grid_size + 0.5f) * e->grid_size);
}

/* The same length in the nearest of eight directions. */
static struct nk_vec2
nkve_snap_angle(struct nk_vec2 v)
{
    const double step = 3.14159265358979 / 4;
    const double angle = floor(atan2(v.y, v.x) / step + 0.5) * step;
    const double length = nkve_length(v);
    return nk_vec2((float)(cos(angle) * length), (float)(sin(angle) * length));
}

static void
nkve_select_only(struct nk_vector_editor *e, int anchor)
{
    int i;
    for (i = 0; i < e->path.count; ++i) e->path.anchors[i].selected = i == anchor;
}

static void
nkve_begin(struct nk_vector_editor *e, int hold, int anchor, enum nk_vector_action action)
{
    e->held = hold;
    e->active = action;
    e->active_anchor = anchor;
    e->held_from = anchor >= 0 ? e->path.anchors[anchor].at : nk_vec2(0, 0);
    e->held_path = e->path;
}

/* ------------------------------------------------------------- the two tools */

static void
nkve_press_select(struct nk_vector_editor *e, struct nkve_target target, nk_bool shift)
{
    if (target.hold == NKVE_NOTHING) {
        if (!shift) nkve_select_only(e, -1);
        nkve_begin(e, NKVE_BOX, -1, NK_VECTOR_NONE);
    } else if (target.hold == NKVE_ANCHORS) {
        struct nk_vector_anchor *a = &e->path.anchors[target.anchor];
        if (shift) a->selected = !a->selected;
        else if (!a->selected) nkve_select_only(e, target.anchor);
        if (a->selected) e->kind = a->kind;
        if (a->selected) nkve_begin(e, NKVE_ANCHORS, target.anchor, NK_VECTOR_MOVE_ANCHOR);
    } else {
        nkve_begin(e, target.hold, target.anchor, NK_VECTOR_MOVE_HANDLE);
    }
}

static void
nkve_press_pen(struct nk_vector_editor *e, struct nkve_target target, struct nk_vec2 at)
{
    struct nk_vector_path *path = &e->path;
    struct nk_vector_anchor *a;
    if (target.hold == NKVE_ANCHORS && target.anchor == 0 && path->count > 1 && !path->closed) {
        path->closed = nk_true;
        nkve_select_only(e, 0);
        nkve_begin(e, NKVE_NOTHING, 0, NK_VECTOR_NONE);
        nk_vector_editor_commit(e, NK_VECTOR_CLOSE);
        return;
    }
    if (path->closed || target.hold != NKVE_NOTHING) { /* nothing to add here */
        nkve_press_select(e, target, nk_false);
        if (e->held == NKVE_BOX) e->held = NKVE_NOTHING;
        return;
    }
    if (path->count >= NK_VECTOR_ANCHORS) return;
    a = &path->anchors[path->count++];
    memset(a, 0, sizeof(*a));
    a->at = nkve_snap(e, at);
    a->kind = e->kind;
    nkve_select_only(e, path->count - 1);
    e->changed = nk_true;
    nkve_begin(e, NKVE_HANDLE_OUT, path->count - 1, NK_VECTOR_ADD_ANCHOR);
}

/* ------------------------------------------------------------------ dragging */

static void
nkve_drag(struct nk_vector_editor *e, struct nk_vec2 at, nk_bool shift)
{
    struct nk_vector_anchor *a;
    int i;
    if (e->active_anchor < 0 || e->active_anchor >= e->path.count) return;
    a = &e->path.anchors[e->active_anchor];
    if (e->held == NKVE_ANCHORS) {
        const struct nk_vec2 to = nkve_snap(e, nkve_add(e->held_from, nkve_sub(at, e->held_at)));
        const struct nk_vec2 by = nkve_sub(to, e->held_from);
        for (i = 0; i < e->path.count; ++i)
            if (e->path.anchors[i].selected)
                e->path.anchors[i].at = nkve_add(e->held_path.anchors[i].at, by);
    } else {
        const nk_bool out = e->held == NKVE_HANDLE_OUT;
        struct nk_vec2 to = nkve_sub(nkve_snap(e, at), a->at);
        if (shift) to = nkve_snap_angle(to);
        if (e->active == NK_VECTOR_ADD_ANCHOR) { /* the pen pulls both out */
            a->out = to;
            a->in = nk_vec2(-to.x, -to.y);
        } else nkve_set_handle(a, out, to);
    }
    e->changed = nk_true;
}

static void
nkve_select_box(struct nk_vector_editor *e, const struct nkve_view *v, struct nk_vec2 a,
    struct nk_vec2 b)
{
    int i;
    for (i = 0; i < e->path.count; ++i) {
        const struct nk_vec2 at = nkve_to_screen(v, e->path.anchors[i].at);
        if (at.x >= NK_MIN(a.x, b.x) && at.x <= NK_MAX(a.x, b.x) &&
            at.y >= NK_MIN(a.y, b.y) && at.y <= NK_MAX(a.y, b.y))
            e->path.anchors[i].selected = nk_true;
    }
}

/* The button is up: what was dragged becomes one step. */
static void
nkve_release(struct nk_vector_editor *e, const struct nkve_view *v, struct nk_vec2 mouse)
{
    const int held = e->held;
    const enum nk_vector_action action = e->active;
    nk_bool moved = action == NK_VECTOR_ADD_ANCHOR;
    int i;
    e->held = NKVE_NOTHING;
    e->active = NK_VECTOR_NONE;
    e->active_anchor = -1;
    if (held == NKVE_BOX) nkve_select_box(e, v, e->held_screen, mouse);
    if (held == NKVE_BOX || held == NKVE_VIEW) return;
    for (i = 0; i < e->path.count && !moved; ++i) {
        const struct nk_vector_anchor *a = &e->path.anchors[i], *b = &e->held_path.anchors[i];
        moved = a->at.x != b->at.x || a->at.y != b->at.y || a->in.x != b->in.x ||
            a->in.y != b->in.y || a->out.x != b->out.x || a->out.y != b->out.y;
    }
    if (moved) nk_vector_editor_commit(e, action);
}

static void
nkve_mouse(struct nk_context *ctx, struct nk_vector_editor *e, const struct nkve_view *v,
    nk_bool usable)
{
    struct nk_input *in = &ctx->input;
    const struct nk_vec2 mouse = in->mouse.pos, at = nkve_from_screen(v, mouse);
    const nk_bool shift = nk_input_is_key_down(in, NK_KEY_SHIFT);
    if (e->held == NKVE_VIEW) {
        e->scrolling = nkve_add(e->scrolling, nkve_sub(e->held_at, at));
        if (!nk_input_is_mouse_down(in, NK_BUTTON_MIDDLE)) nkve_release(e, v, mouse);
    } else if (e->held) {
        /* a hand that trembles does not move anything */
        const nk_bool far_enough = nkve_length(nkve_sub(mouse, e->held_screen)) > 3 ||
            e->active == NK_VECTOR_NONE;
        if (far_enough) e->held_screen = e->held == NKVE_BOX ? e->held_screen :
            nk_vec2(-1e5f, 0); /* from now on every step counts */
        if (e->held != NKVE_BOX && far_enough) nkve_drag(e, at, shift);
        if (!nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) nkve_release(e, v, mouse);
    }
    if (!usable || e->held) return;
    if (in->mouse.scroll_delta.y != 0) {
        const float zoom = NK_CLAMP(e->zoom_min,
            e->zoom * (float)pow(1.1, in->mouse.scroll_delta.y), e->zoom_max);
        e->scrolling.x = at.x - (mouse.x - v->r.x) / zoom;
        e->scrolling.y = at.y - (mouse.y - v->r.y) / zoom;
        e->zoom = zoom;
        in->mouse.scroll_delta.y = 0; /* used up */
    }
    e->held_at = at;
    e->held_screen = mouse;
    if (nk_input_is_mouse_pressed(in, NK_BUTTON_MIDDLE)) {
        nkve_begin(e, NKVE_VIEW, -1, NK_VECTOR_NONE);
    } else if (nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
        const struct nkve_target target = nkve_find(e, v, mouse);
        if (e->tool == NK_VECTOR_PEN) nkve_press_pen(e, target, at);
        else nkve_press_select(e, target, shift);
    }
}

/* ------------------------------------------------------------------ keyboard */

static void
nkve_select_next(struct nk_vector_editor *e, int step)
{
    int i = 0;
    if (!e->path.count) return;
    while (i < e->path.count && !e->path.anchors[i].selected) ++i;
    if (i == e->path.count) i = 0;
    else i = (i + step + e->path.count) % e->path.count;
    nkve_select_only(e, i);
}

static void
nkve_keys(struct nk_context *ctx, struct nk_vector_editor *e, nk_bool pressed)
{
    const struct nk_input *in = &ctx->input;
    int x, y, i;
    const nk_bool on = nk_focus_adjust(ctx, pressed, &x, &y);
    e->wants_keyboard = on;
    if (!nk_widget_has_focus(ctx) || e->held) return;
    if (nk_input_is_key_pressed(in, NK_KEY_DEL)) nk_vector_editor_delete(e);
    if (nk_input_is_key_pressed(in, NK_KEY_TEXT_UNDO)) nk_vector_editor_undo(e);
    if (nk_input_is_key_pressed(in, NK_KEY_TEXT_REDO)) nk_vector_editor_redo(e);
    if (!on || (!x && !y)) return;
    if (!nkve_any_selected(&e->path) || (x && nk_input_is_key_down(in, NK_KEY_SHIFT))) {
        nkve_select_next(e, x ? x : 1);
        return;
    }
    for (i = 0; i < e->path.count; ++i) if (e->path.anchors[i].selected) {
        const float step = e->snap && e->grid_size > 0 ? e->grid_size : 1;
        e->path.anchors[i].at.x += (float)x * step;
        e->path.anchors[i].at.y += (float)y * step;
    }
    nk_vector_editor_commit(e, NK_VECTOR_MOVE_ANCHOR);
}

NK_API nk_bool
nk_vector_editor_canvas(struct nk_context *ctx, struct nk_vector_editor *e)
{
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    struct nk_rect r;
    const enum nk_widget_layout_states state = nk_widget(&r, ctx);
    const nk_bool pressed = nk_focus_widget(ctx, "drawing", r, state);
    const nk_bool usable = state == NK_WIDGET_VALID &&
        !(nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM);
    struct nkve_view view = nkve_view(e, r);
    struct nk_rect clip;

    nkve_new_frame(ctx, e);
    nkve_keys(ctx, e, pressed);
    nkve_mouse(ctx, e, &view, usable);
    e->wants_mouse = usable || e->held;
    if (state == NK_WIDGET_INVALID) return e->changed;

    view = nkve_view(e, r);
    clip = canvas->clip;
    {
        const float x = NK_MAX(clip.x, r.x), y = NK_MAX(clip.y, r.y);
        nk_push_scissor(canvas, nk_rect(x, y,
            NK_MAX(NK_MIN(clip.x + clip.w, r.x + r.w) - x, 0),
            NK_MAX(NK_MIN(clip.y + clip.h, r.y + r.h) - y, 0)));
    }
    nkve_draw(canvas, e, &view);
    if (e->held == NKVE_BOX) {
        const struct nk_vec2 a = e->held_screen, b = ctx->input.mouse.pos;
        const struct nk_rect box = nk_rect(NK_MIN(a.x, b.x), NK_MIN(a.y, b.y),
            NK_ABS(a.x - b.x), NK_ABS(a.y - b.y));
        struct nk_color inside = e->style.handle;
        inside.a = 50;
        nk_fill_rect(canvas, box, 0, inside);
        nk_stroke_rect(canvas, box, 0, 1, e->style.handle);
    }
    nk_stroke_rect(canvas, r, 4, 1, e->style.border);
    nk_push_scissor(canvas, clip);
    return e->changed;
}
