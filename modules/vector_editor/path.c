/* The path itself, without anything that is seen. */

static struct nk_vec2
nkve_add(struct nk_vec2 a, struct nk_vec2 b)
{
    return nk_vec2(a.x + b.x, a.y + b.y);
}

static struct nk_vec2
nkve_sub(struct nk_vec2 a, struct nk_vec2 b)
{
    return nk_vec2(a.x - b.x, a.y - b.y);
}

static float
nkve_length(struct nk_vec2 v)
{
    return (float)sqrt(v.x * v.x + v.y * v.y);
}

static nk_bool
nkve_is_zero(struct nk_vec2 v)
{
    return v.x == 0 && v.y == 0;
}

NK_API int
nk_vector_path_pieces(const struct nk_vector_path *path)
{
    if (path->count < 2) return 0;
    return path->closed ? path->count : path->count - 1;
}

NK_API struct nk_vec2
nk_vector_path_point(const struct nk_vector_path *path, int piece, float t)
{
    const struct nk_vector_anchor *from = &path->anchors[piece];
    const struct nk_vector_anchor *to = &path->anchors[(piece + 1) % path->count];
    const struct nk_vec2 a = from->at, b = nkve_add(a, from->out);
    const struct nk_vec2 d = to->at, c = nkve_add(d, to->in);
    const float s = 1 - t;
    const float wa = s * s * s, wb = 3 * s * s * t, wc = 3 * s * t * t, wd = t * t * t;
    return nk_vec2(a.x * wa + b.x * wb + c.x * wc + d.x * wd,
        a.y * wa + b.y * wb + c.y * wc + d.y * wd);
}

static nk_bool
nkve_is_straight(const struct nk_vector_path *path, int piece)
{
    return nkve_is_zero(path->anchors[piece].out) &&
        nkve_is_zero(path->anchors[(piece + 1) % path->count].in);
}

NK_API int
nk_vector_path_flatten(const struct nk_vector_path *path, int steps, struct nk_vec2 *points,
    int room)
{
    const int pieces = nk_vector_path_pieces(path);
    int i, k, count = 0;
    if (path->count && room > 0) points[count++] = path->anchors[0].at;
    for (i = 0; i < pieces; ++i) {
        const int n = nkve_is_straight(path, i) ? 1 : NK_MAX(steps, 1);
        for (k = 1; k <= n && count < room; ++k)
            points[count++] = nk_vector_path_point(path, i, (float)k / (float)n);
    }
    return count;
}

/* One handle of an anchor gets a new place, the other one follows. */
static void
nkve_set_handle(struct nk_vector_anchor *anchor, nk_bool out, struct nk_vec2 to)
{
    struct nk_vec2 *moved = out ? &anchor->out : &anchor->in;
    struct nk_vec2 *other = out ? &anchor->in : &anchor->out;
    *moved = to;
    if (anchor->kind == NK_VECTOR_MIRRORED) {
        *other = nk_vec2(-to.x, -to.y);
    } else if (anchor->kind == NK_VECTOR_ALIGNED && nkve_length(to) > 0) {
        const float scale = nkve_length(*other) / nkve_length(to);
        if (scale > 0) *other = nk_vec2(-to.x * scale, -to.y * scale);
    }
}

/* Handles along the line between the neighbours, so that the path is smooth there. */
static void
nkve_make_handles(struct nk_vector_path *path, int index)
{
    struct nk_vector_anchor *anchor = &path->anchors[index];
    const struct nk_vector_anchor *before = 0, *after = 0;
    struct nk_vec2 along;
    if (path->count < 2) {
        anchor->in = nk_vec2(-40, 0);
        anchor->out = nk_vec2(40, 0);
        return;
    }
    if (index > 0 || path->closed)
        before = &path->anchors[(index + path->count - 1) % path->count];
    if (index + 1 < path->count || path->closed)
        after = &path->anchors[(index + 1) % path->count];
    along = nkve_sub(after ? after->at : anchor->at, before ? before->at : anchor->at);
    /* a third of the way between two neighbours */
    along.x /= before && after ? 6.0f : 3.0f;
    along.y /= before && after ? 6.0f : 3.0f;
    anchor->in = nk_vec2(-along.x, -along.y);
    anchor->out = along;
}
