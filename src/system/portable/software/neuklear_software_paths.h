/*
 * neuklear_software_paths.h - polygons and lines of any width; curves and arcs
 * become such lines. neuklear_software.h includes this file itself, it is not
 * meant to be included by programs.
 */

/* ------------------------------------------------------------------ paths */

/* Points come either straight from a command or from flattening. */
struct rfb_path {
    const struct nk_vec2 *whole;
    const double *fine; /* x, y pairs; used when "whole" is NULL */
    int count;
};

static void
rfb_point(const struct rfb_path *p, int i, double *x, double *y)
{
    if (p->whole) {
        *x = p->whole[i].x;
        *y = p->whole[i].y;
    } else {
        *x = p->fine[2 * i];
        *y = p->fine[2 * i + 1];
    }
}

/* Visible area of a path widened by "margin" pixels. */
static struct rfb_box
rfb_path_area(const struct rfb_canvas *cv, const struct rfb_path *p,
    int margin)
{
    double x, y, x0, y0, x1, y1;
    int i;
    rfb_point(p, 0, &x0, &y0);
    x1 = x0; y1 = y0;
    for (i = 1; i < p->count; ++i) {
        rfb_point(p, i, &x, &y);
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
    }
    return rfb_common(cv->clip, rfb_box(
        rfb_int(floor(x0)) - margin, rfb_int(floor(y0)) - margin,
        rfb_int(ceil(x1)) + margin + 1, rfb_int(ceil(y1)) + margin + 1));
}

static int
rfb_count_bits(unsigned v)
{
    int n = 0;
    for (; v; v &= v - 1) ++n;
    return n;
}

/* Even-odd fill. Vertices are pixel corners. Every pixel is looked at in
 * RFB_FINE x RFB_FINE points, the share of points inside is its coverage.
 *
 * An edge that crosses a line of points flips all points to the right of
 * it. Within its own pixel that is a mask; the lowest bit is the last point
 * of the pixel and tells whether the pixels after it are flipped as well.
 * No sorting, no limit on edges. */
static void
rfb_path_fill(const struct rfb_canvas *cv, const struct rfb_path *p,
    const struct rfb_ink *ink)
{
    const unsigned all = (1ul << RFB_FINE) - 1;
    const int points = RFB_FINE * RFB_FINE;
    nk_ushort flips[RFB_STRIP], sum[RFB_STRIP];
    nk_byte cover[RFB_STRIP];
    struct rfb_box area;
    int left, y, i, line;
    if (p->count < 3) return;
    area = rfb_path_area(cv, p, 0);
    if (rfb_is_empty(area)) return;
    for (left = area.x0; left < area.x1; left += RFB_STRIP) {
        const int count = rfb_min(RFB_STRIP, area.x1 - left);
        for (y = area.y0; y < area.y1; ++y) {
            memset(sum, 0, (size_t)count * sizeof(sum[0]));
            for (line = 0; line < RFB_FINE; ++line) {
                const double height = y + (line + 0.5) / RFB_FINE;
                double ax, ay, bx, by;
                unsigned inside = 0;
                memset(flips, 0, (size_t)count * sizeof(flips[0]));
                rfb_point(p, p->count - 1, &ax, &ay);
                for (i = 0; i < p->count; ++i) {
                    rfb_point(p, i, &bx, &by);
                    if ((ay <= height) != (by <= height)) {
                        double x;
                        int at;
                        /* always from the upper end: neighbours that share
                         * an edge must round it the same way */
                        if (ay < by)
                            x = ax + (height - ay) * (bx - ax) / (by - ay);
                        else
                            x = bx + (height - by) * (ax - bx) / (ay - by);
                        x -= left;
                        if (x < 0) x = 0;
                        if (x < count) {
                            at = rfb_first_centre(x * RFB_FINE);
                            if (at < count * RFB_FINE)
                                flips[at / RFB_FINE] ^=
                                    (nk_ushort)(all >> (at % RFB_FINE));
                        }
                    }
                    ax = bx;
                    ay = by;
                }
                for (i = 0; i < count; ++i) {
                    inside = flips[i] ^ ((inside & 1) ? all : 0);
                    if (inside == all)
                        sum[i] = (nk_ushort)(sum[i] + RFB_FINE);
                    else if (inside)
                        sum[i] = (nk_ushort)(sum[i] + rfb_count_bits(inside));
                }
            }
            for (i = 0; i < count; ++i)
                cover[i] = (nk_byte)((sum[i] * 255 + points / 2) / points);
            rfb_paint_cover(cv, cover, count, left, y, ink);
        }
    }
}

/* Narrows [*lo, *hi] to the x that satisfy low <= slope * x + base <= high. */
static void
rfb_narrow(double slope, double base, double low, double high,
    double *lo, double *hi)
{
    double a, b;
    if (slope == 0) {
        if (base < low || base > high) *hi = *lo - 1;
        return;
    }
    a = (low - base) / slope;
    b = (high - base) / slope;
    if (a > b) { const double t = a; a = b; b = t; }
    if (a > *lo) *lo = a;
    if (b < *hi) *hi = b;
}

/* Columns [*from, *to) whose centres in row y are within "radius" of the
 * segment, which gives round ends and joins. */
static void
rfb_wide_row(double ax, double ay, double bx, double by, double radius,
    int y, int *from, int *to)
{
    const double row = y + 0.5;
    const double dx = bx - ax, dy = by - ay;
    const double squared = dx * dx + dy * dy;
    double lo = 1.0e9, hi = -1.0e9, drop, half;

    *from = *to = 0;
    drop = row - ay;
    if (drop >= -radius && drop <= radius) {
        half = sqrt(radius * radius - drop * drop);
        lo = ax - half;
        hi = ax + half;
    }
    drop = row - by;
    if (drop >= -radius && drop <= radius) {
        half = sqrt(radius * radius - drop * drop);
        if (bx - half < lo) lo = bx - half;
        if (bx + half > hi) hi = bx + half;
    }
    if (squared > 0) {
        /* the straight part: distance to the line and position along it */
        const double side = radius * sqrt(squared);
        double l = -1.0e9, h = 1.0e9;
        rfb_narrow(-dy, dx * (row - ay) + dy * ax, -side, side, &l, &h);
        rfb_narrow(dx, dy * (row - ay) - dx * ax, 0, squared, &l, &h);
        if (l <= h) {
            if (l < lo) lo = l;
            if (h > hi) hi = h;
        }
    }
    if (lo > hi) return;
    *from = rfb_first_centre(lo);
    *to = rfb_int(floor(hi - 0.5)) + 1;
}

/* Distance from a point to a segment. */
static double
rfb_distance(double x, double y, double ax, double ay, double bx, double by)
{
    const double dx = bx - ax, dy = by - ay;
    const double squared = dx * dx + dy * dy;
    double along = 0;
    if (squared > 0) {
        along = ((x - ax) * dx + (y - ay) * dy) / squared;
        if (along < 0) along = 0;
        if (along > 1) along = 1;
    }
    x -= ax + along * dx;
    y -= ay + along * dy;
    return sqrt(x * x + y * y);
}

/* All segments of a row are merged in the coverage before anything is
 * painted, so that joins and crossings are blended only once. */
static void
rfb_path_stroke(const struct rfb_canvas *cv, const struct rfb_path *p,
    const struct rfb_ink *ink, int thick, int closed)
{
    nk_byte cover[RFB_STRIP];
    const double radius = rfb_max(thick, 1) * 0.5;
    /* Odd widths are centred on pixels, even widths between them. */
    const double nudge = (rfb_max(thick, 1) & 1) ? 0.5 : 0.0;
    struct rfb_box area;
    int left, y, i, x;
    if (p->count < 1) return;
    area = rfb_path_area(cv, p, rfb_int(radius) + 2);
    if (rfb_is_empty(area)) return;
    for (left = area.x0; left < area.x1; left += RFB_STRIP) {
        const int count = rfb_min(RFB_STRIP, area.x1 - left);
        for (y = area.y0; y < area.y1; ++y) {
            double ax, ay, bx, by;
            memset(cover, 0, (size_t)count);
            rfb_point(p, closed ? p->count - 1 : 0, &ax, &ay);
            ax += nudge;
            ay += nudge;
            for (i = (closed || p->count == 1) ? 0 : 1; i < p->count; ++i) {
                int from, to;
                rfb_point(p, i, &bx, &by);
                bx += nudge;
                by += nudge;
                rfb_wide_row(ax, ay, bx, by, radius + 0.5, y, &from, &to);
                from = rfb_max(from - left, 0);
                to = rfb_min(to - left, count);
                for (x = from; x < to; ++x) {
                    nk_byte now;
                    if (cover[x] == 255) continue;
                    now = rfb_cover(rfb_distance(left + x + 0.5, y + 0.5,
                        ax, ay, bx, by) - radius);
                    if (now > cover[x]) cover[x] = now;
                }
                ax = bx;
                ay = by;
            }
            rfb_paint_cover(cv, cover, count, left, y, ink);
        }
    }
}

static void
rfb_line(const struct rfb_canvas *cv, const struct nk_command_line *l)
{
    const struct rfb_ink ink = rfb_ink(cv, l->color);
    struct nk_vec2 ends[2];
    struct rfb_path p;
    ends[0] = l->begin;
    ends[1] = l->end;
    p.whole = ends; p.fine = 0; p.count = 2;
    rfb_path_stroke(cv, &p, &ink, l->line_thickness, 0);
}

/* ------------------------------------------------------- curves and arcs */

static void
rfb_curve(const struct rfb_canvas *cv, const struct nk_command_curve *q)
{
    double fine[2 * RFB_MAX_POINTS];
    const struct rfb_ink ink = rfb_ink(cv, q->color);
    struct rfb_path p;
    double x[4], y[4], bend = 0;
    int i, steps;

    x[0] = q->begin.x;   y[0] = q->begin.y;
    x[1] = q->ctrl[0].x; y[1] = q->ctrl[0].y;
    x[2] = q->ctrl[1].x; y[2] = q->ctrl[1].y;
    x[3] = q->end.x;     y[3] = q->end.y;
    /* A chord over the parameter step h is off by at most h * h / 8 times
     * the largest second derivative, which for a cubic is 6 times the
     * largest second difference of its control points. */
    for (i = 0; i < 2; ++i) {
        const double ddx = x[i] - 2 * x[i + 1] + x[i + 2];
        const double ddy = y[i] - 2 * y[i + 1] + y[i + 2];
        const double size = sqrt(ddx * ddx + ddy * ddy);
        if (size > bend) bend = size;
    }
    steps = rfb_int(ceil(sqrt(bend * 6 / (8 * RFB_FLATNESS))));
    steps = rfb_max(1, rfb_min(steps, RFB_MAX_POINTS - 1));
    for (i = 0; i <= steps; ++i) {
        const double t = (double)i / steps, s = 1 - t;
        const double b0 = s * s * s, b1 = 3 * s * s * t;
        const double b2 = 3 * s * t * t, b3 = t * t * t;
        fine[2 * i] = b0 * x[0] + b1 * x[1] + b2 * x[2] + b3 * x[3];
        fine[2 * i + 1] = b0 * y[0] + b1 * y[1] + b2 * y[2] + b3 * y[3];
    }
    p.whole = 0; p.fine = fine; p.count = steps + 1;
    rfb_path_stroke(cv, &p, &ink, q->line_thickness, 0);
}

/* A sector. thick < 0 fills it. */
static void
rfb_sector(const struct rfb_canvas *cv, int cx, int cy, int r,
    const float *angle, struct nk_color color, int thick)
{
    const double turn = 6.28318530717958647692;
    double fine[2 * RFB_MAX_POINTS];
    const struct rfb_ink ink = rfb_ink(cv, color);
    struct rfb_path p;
    double first = angle[0], sweep = (double)angle[1] - angle[0], step;
    int i, steps;

    /* also false for NaN; angles beyond this have no precision left */
    if (!(fabs(first) < 1.0e6 && fabs(sweep) < 2.0e6)) return;
    if (sweep > turn) sweep = turn;
    if (sweep < -turn) sweep = -turn;
    /* a chord over the angle s is off by r * (1 - cos(s / 2)) */
    step = r > 1 ? 2 * acos(1 - RFB_FLATNESS / r) : turn / 8;
    steps = rfb_int(ceil(fabs(sweep) / step));
    steps = rfb_max(1, rfb_min(steps, RFB_MAX_POINTS - 2));
    fine[0] = cx;
    fine[1] = cy;
    for (i = 0; i <= steps; ++i) {
        const double a = first + sweep * i / steps;
        fine[2 * i + 2] = cx + r * cos(a);
        fine[2 * i + 3] = cy + r * sin(a);
    }
    p.whole = 0; p.fine = fine; p.count = steps + 2;
    if (thick < 0) rfb_path_fill(cv, &p, &ink);
    else rfb_path_stroke(cv, &p, &ink, thick, 1);
}
