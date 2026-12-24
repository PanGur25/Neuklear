/* How the drawing looks. */

/* The place of the drawing on the screen. */
struct nkve_view {
    struct nk_rect r;
    struct nk_vec2 scrolling;
    float zoom;
};

static struct nkve_view
nkve_view(const struct nk_vector_editor *e, struct nk_rect r)
{
    struct nkve_view v;
    v.r = r;
    v.scrolling = e->scrolling;
    v.zoom = e->zoom;
    return v;
}

static struct nk_vec2
nkve_to_screen(const struct nkve_view *v, struct nk_vec2 at)
{
    /* far outside it makes no difference, but the drawing has only short numbers */
    const float x = (at.x - v->scrolling.x) * v->zoom, y = (at.y - v->scrolling.y) * v->zoom;
    return nk_vec2(v->r.x + NK_CLAMP(-8000.0f, x, 16000.0f),
        v->r.y + NK_CLAMP(-8000.0f, y, 16000.0f));
}

static struct nk_vec2
nkve_from_screen(const struct nkve_view *v, struct nk_vec2 at)
{
    return nk_vec2((at.x - v->r.x) / v->zoom + v->scrolling.x,
        (at.y - v->r.y) / v->zoom + v->scrolling.y);
}

static void
nkve_draw_grid(struct nk_command_buffer *canvas, const struct nk_vector_editor *e,
    const struct nkve_view *v)
{
    float size = NK_MAX(e->grid_size, 0.01f) * v->zoom;
    float x, y;
    while (size < 8) size *= 4; /* not a grey area */
    x = (float)fmod(-v->scrolling.x * v->zoom, size);
    y = (float)fmod(-v->scrolling.y * v->zoom, size);
    for (x = x < 0 ? x + size : x; x < v->r.w; x += size)
        nk_stroke_line(canvas, v->r.x + x, v->r.y, v->r.x + x, v->r.y + v->r.h, 1, e->style.grid);
    for (y = y < 0 ? y + size : y; y < v->r.h; y += size)
        nk_stroke_line(canvas, v->r.x, v->r.y + y, v->r.x + v->r.w, v->r.y + y, 1, e->style.grid);
}

static void
nkve_draw_path(struct nk_command_buffer *canvas, const struct nk_vector_editor *e,
    const struct nkve_view *v)
{
    enum {STEPS = 32};
    const int pieces = nk_vector_path_pieces(&e->path);
    float points[(STEPS + 1) * 2];
    int i, k;
    for (i = 0; i < pieces; ++i) {
        const int n = nkve_is_straight(&e->path, i) ? 1 : STEPS;
        for (k = 0; k <= n; ++k) {
            const struct nk_vec2 at = nkve_to_screen(v,
                nk_vector_path_point(&e->path, i, (float)k / (float)n));
            points[k * 2] = at.x;
            points[k * 2 + 1] = at.y;
        }
        nk_stroke_polyline(canvas, points, n + 1, e->style.line_thickness, e->style.line);
    }
}

static struct nk_rect
nkve_around(struct nk_vec2 at, float size)
{
    return nk_rect(at.x - size / 2, at.y - size / 2, size, size);
}

static void
nkve_draw_handle(struct nk_command_buffer *canvas, const struct nk_vector_editor *e,
    const struct nkve_view *v, const struct nk_vector_anchor *anchor, struct nk_vec2 handle)
{
    const struct nk_vec2 from = nkve_to_screen(v, anchor->at);
    const struct nk_vec2 to = nkve_to_screen(v, nkve_add(anchor->at, handle));
    struct nk_color line = e->style.handle;
    if (nkve_is_zero(handle)) return;
    line.a = (nk_byte)(line.a * 2 / 3);
    nk_stroke_line(canvas, from.x, from.y, to.x, to.y, 1, line);
    nk_fill_circle(canvas, nkve_around(to, e->style.handle_size), e->style.handle);
}

static void
nkve_draw(struct nk_command_buffer *canvas, const struct nk_vector_editor *e,
    const struct nkve_view *v)
{
    int i;
    nk_fill_rect(canvas, v->r, 4, e->style.background);
    if (e->show_grid) nkve_draw_grid(canvas, e, v);
    for (i = 0; i < e->path.count; ++i) {
        const struct nk_vector_anchor *a = &e->path.anchors[i];
        nkve_draw_handle(canvas, e, v, a, a->in);
        nkve_draw_handle(canvas, e, v, a, a->out);
    }
    nkve_draw_path(canvas, e, v);
    for (i = 0; i < e->path.count; ++i) {
        const struct nk_vector_anchor *a = &e->path.anchors[i];
        const struct nk_rect r = nkve_around(nkve_to_screen(v, a->at), e->style.anchor_size);
        nk_fill_rect(canvas, r, 0, a->selected ? e->style.selected : e->style.anchor);
        nk_stroke_rect(canvas, r, 0, 1, e->style.anchor_border);
    }
}
