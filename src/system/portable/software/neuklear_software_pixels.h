/*
 * neuklear_software_pixels.h - boxes of pixels and the colors in the format of
 * the target. neuklear_software.h includes this file itself, it is not meant
 * to be included by programs.
 */

/* ---------------------------------------------------------------- numbers */

static int
rfb_min(int a, int b)
{
    return a < b ? a : b;
}

static int
rfb_max(int a, int b)
{
    return a > b ? a : b;
}

static struct rfb_box
rfb_box(int x0, int y0, int x1, int y1)
{
    struct rfb_box b;
    b.x0 = x0; b.y0 = y0; b.x1 = x1; b.y1 = y1;
    return b;
}

static struct rfb_box
rfb_common(struct rfb_box a, struct rfb_box b)
{
    return rfb_box(rfb_max(a.x0, b.x0), rfb_max(a.y0, b.y0),
        rfb_min(a.x1, b.x1), rfb_min(a.y1, b.y1));
}

static int
rfb_is_empty(struct rfb_box b)
{
    return b.x0 >= b.x1 || b.y0 >= b.y1;
}

/* Double to int with the range limited to what coordinates can need. */
static int
rfb_int(double v)
{
    if (!(v > -1.0e6)) return -1000000;
    if (v > 1.0e6) return 1000000;
    return (int)v;
}

/* First column whose centre is not left of the edge v. */
static int
rfb_first_centre(double v)
{
    return rfb_int(ceil(v - 0.5));
}

/* ----------------------------------------------------------------- pixels */

static nk_uint
rfb_put(unsigned value, int shift, int loss)
{
    if (loss >= 8) return 0;
    return ((nk_uint)value >> loss) << shift;
}

static unsigned
rfb_get(nk_uint pixel, int shift, int loss)
{
    unsigned top, v;
    if (loss >= 8) return 255;
    top = 255u >> loss;
    v = (unsigned)(pixel >> shift) & top;
    /* stretch short channels, so that full intensity stays 255 */
    return loss ? (v * 255u + top / 2u) / top : v;
}

static nk_uint
rfb_pack(const struct nk_software_pl *pl, struct nk_color c)
{
    return rfb_put(c.r, pl->rshift, pl->rloss) |
        rfb_put(c.g, pl->gshift, pl->gloss) |
        rfb_put(c.b, pl->bshift, pl->bloss) |
        rfb_put(c.a, pl->ashift, pl->aloss);
}

static struct rfb_ink
rfb_ink(const struct rfb_canvas *cv, struct nk_color c)
{
    struct rfb_ink ink;
    ink.color = c;
    ink.packed = rfb_pack(&cv->to.pl, c);
    return ink;
}

static unsigned
rfb_mix(unsigned over, unsigned under, unsigned alpha)
{
    return (over * alpha + under * (255u - alpha) + 127u) / 255u;
}

static struct rfb_box
rfb_whole(const struct rfb_canvas *cv)
{
    return rfb_box(cv->x, cv->y, cv->x + cv->to.width, cv->y + cv->to.height);
}

static nk_byte *
rfb_at(const struct rfb_canvas *cv, int x, int y)
{
    return cv->to.pixels + (nk_size)(y - cv->y) * cv->to.pitch +
        (nk_size)(x - cv->x) * cv->to.pl.bytesPerPixel;
}

/* memcpy: the caller's buffer may have any alignment. */
static nk_uint
rfb_load(const nk_byte *at, int size)
{
    if (size == 4) {
        nk_uint v;
        memcpy(&v, at, 4);
        return v;
    } else if (size == 2) {
        nk_ushort v;
        memcpy(&v, at, 2);
        return v;
    }
    return *at;
}

static void
rfb_store(nk_byte *at, int size, nk_uint pixel)
{
    if (size == 4) {
        memcpy(at, &pixel, 4);
    } else if (size == 2) {
        nk_ushort v = (nk_ushort)(pixel & 0xFFFFu);
        memcpy(at, &v, 2);
    } else {
        *at = (nk_byte)(pixel & 0xFFu);
    }
}

/* Puts ink on one pixel that is known to be inside the target. */
static void
rfb_touch(const struct rfb_canvas *cv, nk_byte *at, struct nk_color c,
    unsigned alpha)
{
    const struct nk_software_pl *pl = &cv->to.pl;
    nk_uint old, now;
    if (!alpha) return;
    old = rfb_load(at, pl->bytesPerPixel);
    now = rfb_put(rfb_mix(c.r, rfb_get(old, pl->rshift, pl->rloss), alpha),
        pl->rshift, pl->rloss);
    now |= rfb_put(rfb_mix(c.g, rfb_get(old, pl->gshift, pl->gloss), alpha),
        pl->gshift, pl->gloss);
    now |= rfb_put(rfb_mix(c.b, rfb_get(old, pl->bshift, pl->bloss), alpha),
        pl->bshift, pl->bloss);
    now |= rfb_put(rfb_mix(255, rfb_get(old, pl->ashift, pl->aloss), alpha),
        pl->ashift, pl->aloss);
    rfb_store(at, pl->bytesPerPixel, now);
}
