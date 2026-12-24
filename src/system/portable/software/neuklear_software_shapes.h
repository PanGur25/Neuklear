/*
 * neuklear_software_shapes.h - rectangles, rounded boxes and ellipses.
 * neuklear_software.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* ------------------------------------------------------------- rectangles */

/* Overwrites a box that is already inside the target. The first row grows
 * out of a single pixel by doubling, the others are copies of it. */
static void
rfb_flood(const struct rfb_canvas *cv, struct rfb_box b, nk_uint packed)
{
    nk_byte *first;
    nk_size done, total;
    int y;
    if (rfb_is_empty(b)) return;
    first = rfb_at(cv, b.x0, b.y0);
    done = cv->to.pl.bytesPerPixel;
    total = (nk_size)(b.x1 - b.x0) * done;
    rfb_store(first, cv->to.pl.bytesPerPixel, packed);
    while (done < total) {
        nk_size step = total - done < done ? total - done : done;
        memcpy(first + done, first, step);
        done += step;
    }
    for (y = b.y0 + 1; y < b.y1; ++y)
        memcpy(rfb_at(cv, b.x0, y), first, total);
}

/* Every solid area of every shape ends up here. */
static void
rfb_fill(const struct rfb_canvas *cv, struct rfb_box b,
    const struct rfb_ink *ink)
{
    int x, y;
    b = rfb_common(b, cv->clip);
    if (rfb_is_empty(b)) return;
    if (ink->color.a == 255) {
        rfb_flood(cv, b, ink->packed);
        return;
    }
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at = rfb_at(cv, b.x0, y);
        for (x = b.x0; x < b.x1; ++x) {
            rfb_touch(cv, at, ink->color, ink->color.a);
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

static void
rfb_gradient(const struct rfb_canvas *cv,
    const struct nk_command_rect_multi_color *q)
{
    /* corners in the order left top, right top, left bottom, right bottom */
    struct nk_color corner[4];
    double side[2][4];
    struct rfb_box b;
    int x, y, i;
    const int across = rfb_max(q->w - 1, 1);
    const int down = rfb_max(q->h - 1, 1);

    corner[0] = q->left;
    corner[1] = q->top;
    corner[2] = q->bottom;
    corner[3] = q->right;
    b = rfb_common(rfb_box(q->x, q->y, q->x + q->w, q->y + q->h), cv->clip);
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at;
        const double v = (double)(y - q->y) / down;
        if (b.x0 >= b.x1) return;
        for (i = 0; i < 2; ++i) {
            const struct nk_color hi = corner[i], lo = corner[i + 2];
            side[i][0] = hi.r + (lo.r - hi.r) * v;
            side[i][1] = hi.g + (lo.g - hi.g) * v;
            side[i][2] = hi.b + (lo.b - hi.b) * v;
            side[i][3] = hi.a + (lo.a - hi.a) * v;
        }
        at = rfb_at(cv, b.x0, y);
        for (x = b.x0; x < b.x1; ++x) {
            const double u = (double)(x - q->x) / across;
            nk_byte mixed[4];
            struct nk_color c;
            for (i = 0; i < 4; ++i)
                mixed[i] = (nk_byte)(side[0][i] +
                    (side[1][i] - side[0][i]) * u + 0.5);
            c.r = mixed[0]; c.g = mixed[1]; c.b = mixed[2]; c.a = mixed[3];
            rfb_touch(cv, at, c, c.a);
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

/* --------------------------------------------------------------- coverage */

/* How much of a pixel a shape covers, from the distance between its centre
 * and the edge of the shape (negative inside). 255 is all of it. */
static nk_byte
rfb_cover(double distance)
{
    const double part = 0.5 - distance;
    if (part <= 0) return 0;
    if (part >= 1) return 255;
    return (nk_byte)(part * 255 + 0.5);
}

/* Paints a row of coverage; cover[0] belongs to column x. Whole pixels in a
 * row go through rfb_fill, only the edges are blended one by one. */
static void
rfb_paint_cover(const struct rfb_canvas *cv, const nk_byte *cover, int count,
    int x, int y, const struct rfb_ink *ink)
{
    int i;
    if (y < cv->clip.y0 || y >= cv->clip.y1) return;
    i = rfb_max(cv->clip.x0 - x, 0);
    count = rfb_min(count, cv->clip.x1 - x);
    while (i < count) {
        const int start = i;
        if (cover[i] == 255) {
            while (i < count && cover[i] == 255) ++i;
            rfb_fill(cv, rfb_box(x + start, y, x + i, y + 1), ink);
        } else {
            if (cover[i])
                rfb_touch(cv, rfb_at(cv, x + i, y), ink->color,
                    rfb_mix(cover[i], 0, ink->color.a));
            ++i;
        }
    }
}

/* --------------------------------------------- rounded boxes and ellipses */

/* A box whose corners are quarters of an ellipse. Corner radii of half the
 * size make it a full ellipse, equal radii a rounded rectangle. */
struct rfb_shape {
    int x, y, w, h;
    double rx, ry;
};

static struct rfb_shape
rfb_rounded(int x, int y, int w, int h, int rounding)
{
    struct rfb_shape s;
    s.x = x; s.y = y; s.w = w; s.h = h;
    s.rx = rounding;
    if (s.rx > rfb_min(w, h) * 0.5)
        s.rx = rfb_min(w, h) * 0.5;
    s.ry = s.rx;
    return s;
}

static struct rfb_shape
rfb_ellipse(int x, int y, int w, int h)
{
    struct rfb_shape s;
    s.x = x; s.y = y; s.w = w; s.h = h;
    s.rx = w * 0.5;
    s.ry = h * 0.5;
    return s;
}

/* Coverage of one pixel of the shape; "cut" makes the shape smaller by that
 * much on every side. All four corners are folded onto the upper left one. */
static nk_byte
rfb_shape_cover(const struct rfb_shape *s, int column, int row, int cut)
{
    const double px = rfb_min(column, s->w - 1 - column) + 0.5 - cut;
    const double py = rfb_min(row, s->h - 1 - row) + 0.5 - cut;
    const double rx = s->rx - cut, ry = s->ry - cut;
    double dx, dy, across, along;
    if (px < 0 || py < 0) return 0;
    if (rx <= 0 || ry <= 0) return 255;
    dx = rx - px;
    dy = ry - py;
    if (dx <= 0 || dy <= 0) return 255;
    if (rx == ry) return rfb_cover(sqrt(dx * dx + dy * dy) - rx);
    /* an ellipse: the distance follows from the value and the slope of
     * its equation, exact enough close to the edge */
    dx /= rx;
    dy /= ry;
    across = sqrt(dx * dx + dy * dy);
    dx /= rx;
    dy /= ry;
    along = sqrt(dx * dx + dy * dy);
    return rfb_cover(across * (across - 1) / along);
}

/* Rows [from, to) of the shape without its core. The core lies "thick"
 * inside of the edge; 0 means that there is none. */
static void
rfb_shape_rows(const struct rfb_canvas *cv, const struct rfb_shape *s,
    const struct rfb_ink *ink, int thick, int from, int to)
{
    nk_byte cover[RFB_STRIP];
    /* columns of the left end; the right end is its mirror image */
    const int end = rfb_min(rfb_max(rfb_int(ceil(s->rx)), thick),
        (s->w + 1) / 2);
    int row, side, left, i;
    from = rfb_max(from, cv->clip.y0 - s->y);
    to = rfb_min(to, cv->clip.y1 - s->y);
    for (row = from; row < to; ++row) {
        const int y = s->y + row;
        for (side = 0; side < 2; ++side) {
            int first = side ? rfb_max(s->w - end, end) : 0;
            int last = side ? s->w : end;
            first = rfb_max(first, cv->clip.x0 - s->x);
            last = rfb_min(last, cv->clip.x1 - s->x);
            for (left = first; left < last; left += RFB_STRIP) {
                const int count = rfb_min(RFB_STRIP, last - left);
                for (i = 0; i < count; ++i) {
                    cover[i] = rfb_shape_cover(s, left + i, row, 0);
                    if (thick)
                        cover[i] = (nk_byte)(cover[i] - rfb_min(cover[i],
                            rfb_shape_cover(s, left + i, row, thick)));
                }
                rfb_paint_cover(cv, cover, count, s->x + left, y, ink);
            }
        }
        if (!thick || row < thick || row >= s->h - thick)
            rfb_fill(cv, rfb_box(s->x + end, y, s->x + s->w - end, y + 1),
                ink);
    }
}

static void
rfb_shape_fill(const struct rfb_canvas *cv, const struct rfb_shape *s,
    const struct rfb_ink *ink)
{
    const int corner = rfb_min(rfb_int(ceil(s->ry)), (s->h + 1) / 2);
    const int rest = rfb_max(s->h - corner, corner);
    if (s->w <= 0 || s->h <= 0) return;
    rfb_shape_rows(cv, s, ink, 0, 0, corner);
    rfb_fill(cv, rfb_box(s->x, s->y + corner, s->x + s->w, s->y + rest), ink);
    rfb_shape_rows(cv, s, ink, 0, rest, s->h);
}

/* The outline is the shape without its core. */
static void
rfb_shape_ring(const struct rfb_canvas *cv, const struct rfb_shape *s,
    const struct rfb_ink *ink, int thick)
{
    int band;
    if (s->w <= 0 || s->h <= 0) return;
    if (thick >= s->w - thick || thick >= s->h - thick) {
        rfb_shape_fill(cv, s, ink);
        return;
    }
    band = rfb_max(rfb_int(ceil(s->ry)), thick);
    if (band >= s->h - band) {
        rfb_shape_rows(cv, s, ink, thick, 0, s->h);
        return;
    }
    /* between the corners there are just two upright bars */
    rfb_shape_rows(cv, s, ink, thick, 0, band);
    rfb_fill(cv, rfb_box(s->x, s->y + band, s->x + thick,
        s->y + s->h - band), ink);
    rfb_fill(cv, rfb_box(s->x + s->w - thick, s->y + band, s->x + s->w,
        s->y + s->h - band), ink);
    rfb_shape_rows(cv, s, ink, thick, s->h - band, s->h);
}
