/* The curves themselves, without anything that is seen. */

NK_API void
nk_curve_init(struct nk_curve *curve, const char *name, struct nk_color color,
    enum nk_curve_kind kind)
{
    memset(curve, 0, sizeof(*curve));
    strncpy(curve->name, name, sizeof(curve->name) - 1);
    curve->color = color;
    curve->kind = kind;
}

NK_API int
nk_curve_add(struct nk_curve *curve, struct nk_vec2 point)
{
    int i, at = 0;
    if (curve->count >= NK_CURVE_POINTS) return -1;
    while (at < curve->count && curve->points[at].x <= point.x) ++at;
    for (i = curve->count; i > at; --i) curve->points[i] = curve->points[i - 1];
    curve->points[at] = point;
    curve->count++;
    return at;
}

NK_API void
nk_curve_remove(struct nk_curve *curve, int point)
{
    if (point < 0 || point >= curve->count) return;
    curve->count--;
    for (; point < curve->count; ++point) curve->points[point] = curve->points[point + 1];
}

/* Between two points. */
static float
nkce_between(enum nk_curve_kind kind, struct nk_vec2 a, struct nk_vec2 b, float x)
{
    float t;
    if (kind == NK_CURVE_STEP || b.x <= a.x) return x >= b.x ? b.y : a.y;
    t = (x - a.x) / (b.x - a.x);
    if (kind == NK_CURVE_SMOOTH) t = t * t * (3 - 2 * t);
    return a.y + (b.y - a.y) * t;
}

NK_API float
nk_curve_value(const struct nk_curve *curve, float x)
{
    int i;
    if (!curve->count) return 0;
    if (x < curve->points[0].x) return curve->points[0].y;
    for (i = 1; i < curve->count; ++i)
        if (x < curve->points[i].x)
            return nkce_between(curve->kind, curve->points[i - 1], curve->points[i], x);
    return curve->points[curve->count - 1].y;
}

NK_API void
nk_curve_editor_init(struct nk_curve_editor *e)
{
    memset(e, 0, sizeof(*e));
    e->high = nk_vec2(1, 1);
    e->grid = 40;
}

NK_API void
nk_curve_editor_fit(struct nk_curve_editor *e, const struct nk_curve *curves, int count)
{
    struct nk_vec2 low = nk_vec2(0, 0), high = nk_vec2(0, 0), room;
    nk_bool any = nk_false;
    int i, k;
    for (i = 0; i < count; ++i) for (k = 0; k < curves[i].count; ++k) {
        const struct nk_vec2 at = curves[i].points[k];
        if (curves[i].hidden) continue;
        low = any ? nk_vec2(NK_MIN(low.x, at.x), NK_MIN(low.y, at.y)) : at;
        high = any ? nk_vec2(NK_MAX(high.x, at.x), NK_MAX(high.y, at.y)) : at;
        any = nk_true;
    }
    if (!any) return;
    room.x = high.x > low.x ? (high.x - low.x) * 0.05f : 0.5f;
    room.y = high.y > low.y ? (high.y - low.y) * 0.1f : 0.5f;
    if (!e->fixed_x) {
        e->low.x = low.x - room.x;
        e->high.x = high.x + room.x;
    }
    e->low.y = low.y - room.y;
    e->high.y = high.y + room.y;
}
