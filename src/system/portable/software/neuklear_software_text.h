/*
 * neuklear_software_text.h - draws text and pictures. neuklear_software.h
 * includes this file itself, it is not meant to be included by programs.
 */

/* Mean coverage of the atlas area [u0, u1) x [v0, v1); what lies outside of
 * the atlas counts as empty. */
static double
rfb_mean_cover(const struct rfb_atlas *a, double u0, double v0, double u1,
    double v1)
{
    const int x1 = rfb_min(rfb_int(ceil(u1)), a->width);
    const int y1 = rfb_min(rfb_int(ceil(v1)), a->height);
    const int x0 = rfb_max(rfb_int(floor(u0)), 0);
    double sum = 0;
    int x, y;
    for (y = rfb_max(rfb_int(floor(v0)), 0); y < y1; ++y) {
        const nk_byte *row = a->cover + (nk_size)y * (nk_size)a->width;
        const double tall = (v1 < y + 1 ? v1 : y + 1) - (v0 > y ? v0 : y);
        double line = 0;
        for (x = x0; x < x1; ++x)
            line += row[x] *
                ((u1 < x + 1 ? u1 : x + 1) - (u0 > x ? u0 : x));
        sum += line * tall;
    }
    return sum / ((u1 - u0) * (v1 - v0));
}

/* Colours an area through a piece of the atlas. Its size dw x dh is that before
 * it is turned. */
static void
rfb_stamp(const struct rfb_canvas *cv, int dx, int dy, int dw, int dh,
    int sx, int sy, int sw, int sh, struct nk_color color, enum nk_text_turn turn)
{
    const struct rfb_atlas *a = &cv->atlas;
    const int same = dw == sw && dh == sh, level = turn == NK_TEXT_LEVEL;
    const double fx = (double)sw / dw, fy = (double)sh / dh;
    struct rfb_box b;
    int x, y;
    b = rfb_common(rfb_box(dx, dy, dx + (level ? dw : dh), dy + (level ? dh : dw)),
        cv->clip);
    if (same && level) /* nothing to see beyond the edge of the atlas */
        b = rfb_common(b, rfb_box(dx - sx, dy - sy,
            dx - sx + a->width, dy - sy + a->height));
    if (rfb_is_empty(b)) return;
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at = rfb_at(cv, b.x0, y);
        for (x = b.x0; x < b.x1; ++x) {
            unsigned cover;
            int u = x - dx, v = y - dy; /* inside of the piece */
            if (turn == NK_TEXT_UPWARD) {u = dy + dw - 1 - y; v = x - dx;}
            if (turn == NK_TEXT_DOWNWARD) {u = y - dy; v = dx + dh - 1 - x;}
            if (same)
                cover = a->cover[(nk_size)(sy + v) *
                    (nk_size)a->width + (nk_size)(sx + u)];
            else
                cover = (unsigned)(rfb_mean_cover(a, sx + u * fx,
                    sy + v * fy, sx + (u + 1) * fx,
                    sy + (v + 1) * fy) + 0.5);
            rfb_touch(cv, at, color, rfb_mix(cover, 0, color.a));
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

static void
rfb_text(const struct rfb_canvas *cv, const struct nk_command_text *t)
{
    const struct nk_font *font;
    const struct rfb_atlas *a = &cv->atlas;
    const double end = (t->turn == NK_TEXT_LEVEL ? cv->clip.x1 - t->x : t->h) + 4096.0;
    double pen = 0, scale;
    int at = 0;

    if (!t->font || !t->font->userdata.ptr || !t->foreground.a) return;
    font = (const struct nk_font*)t->font->userdata.ptr;
    /* glyphs of a foreign atlas are not in our memory */
    if (font->texture.ptr) return;
    if (!(font->info.height > 0) || !(t->height > 0)) return;
    scale = (double)t->height / font->info.height;
    while (at < t->length && pen < end) {
        const struct nk_font_glyph *g;
        nk_rune rune = 0;
        int x, y, w, h, sx, sy, sw, sh, along, across;
        const int used = nk_utf_decode(t->string + at, &rune, t->length - at);
        if (used <= 0) break; /* the last sequence is cut off */
        at += used;
        g = nk_font_find_glyph(font, rune);
        if (!g) continue;
        sx = rfb_int(floor(g->u0 * (double)a->width + 0.5));
        sy = rfb_int(floor(g->v0 * (double)a->height + 0.5));
        sw = rfb_int(floor(g->u1 * (double)a->width + 0.5)) - sx;
        sh = rfb_int(floor(g->v1 * (double)a->height + 0.5)) - sy;
        along = rfb_int(floor(pen + g->x0 * scale + 0.5));
        across = rfb_int(floor(g->y0 * scale + 0.5));
        w = rfb_max(rfb_int(floor((g->x1 - g->x0) * scale + 0.5)), 1);
        h = rfb_max(rfb_int(floor((g->y1 - g->y0) * scale + 0.5)), 1);
        pen += g->xadvance * scale;
        if (sw <= 0 || sh <= 0) continue;
        x = t->x + along;
        y = t->y + across;
        if (t->turn == NK_TEXT_UPWARD) {
            x = t->x + across;
            y = t->y + t->h - along - w;
        } else if (t->turn == NK_TEXT_DOWNWARD) {
            x = t->x + t->w - across - h;
            y = t->y + along;
        }
        rfb_stamp(cv, x, y, w, h, sx, sy, sw, sh, t->foreground, t->turn);
    }
}

/* The mean colour of a rectangle of a picture that lies inside of it. */
static struct nk_color
rfb_mean_color(const struct rfb_picture *p, double u0, double v0, double u1,
    double v1)
{
    const int x1 = rfb_min(rfb_int(ceil(u1)), p->width);
    const int y1 = rfb_min(rfb_int(ceil(v1)), p->height);
    const int x0 = rfb_int(floor(u0));
    double sum[4] = {0, 0, 0, 0};
    struct nk_color c = {0, 0, 0, 0};
    int x, y;
    for (y = rfb_int(floor(v0)); y < y1; ++y) {
        const nk_byte *at = p->pixels +
            ((nk_size)y * (nk_size)p->width + (nk_size)x0) * 4;
        const double tall = (v1 < y + 1 ? v1 : y + 1) - (v0 > y ? v0 : y);
        for (x = x0; x < x1; ++x, at += 4) {
            /* what cannot be seen has no say in the colour */
            const double part = at[3] * tall *
                ((u1 < x + 1 ? u1 : x + 1) - (u0 > x ? u0 : x));
            sum[0] += at[0] * part;
            sum[1] += at[1] * part;
            sum[2] += at[2] * part;
            sum[3] += part;
        }
    }
    if (sum[3] > 0) {
        c.r = (nk_byte)(sum[0] / sum[3] + 0.5);
        c.g = (nk_byte)(sum[1] / sum[3] + 0.5);
        c.b = (nk_byte)(sum[2] / sum[3] + 0.5);
        c.a = (nk_byte)(sum[3] / ((u1 - u0) * (v1 - v0)) + 0.5);
    }
    return c;
}

/* Which part of a row or column of "size" pixels shows up in pixel "at" of
 * "count". It is at least one pixel wide, so enlarged pictures are smooth; a sharp one
 * gets exactly the pixel in the middle. */
static void
rfb_footprint(int at, int count, int size, int sharp, double *from, double *to)
{
    const double step = (double)size / count;
    const double middle = (at + 0.5) * step, half = (step > 1 ? step : 1) / 2;
    if (sharp && step < 1) {
        *from = floor(middle);
        *to = *from + 1;
        return;
    }
    *from = middle - half > 0 ? middle - half : 0;
    *to = middle + half < size ? middle + half : size;
}

static void
rfb_draw_picture(const struct rfb_canvas *cv, const struct rfb_picture *p,
    const struct nk_command_image *i)
{
    const int sx = i->img.region[0], sy = i->img.region[1];
    const int sw = i->img.region[2], sh = i->img.region[3];
    const int same = i->w == sw && i->h == sh;
    const struct rfb_box b = rfb_common(rfb_box(i->x, i->y, i->x + i->w,
        i->y + i->h), cv->clip);
    int x, y;
    if (rfb_is_empty(b) || sx + sw > p->width || sy + sh > p->height) return;
    for (y = b.y0; y < b.y1; ++y) {
        nk_byte *at = rfb_at(cv, b.x0, y);
        double v0 = 0, v1 = 0, u0, u1;
        rfb_footprint(y - i->y, i->h, sh, p->sharp, &v0, &v1);
        for (x = b.x0; x < b.x1; ++x) {
            struct nk_color c;
            if (same) {
                memcpy(&c, p->pixels + ((nk_size)(sy + y - i->y) *
                    (nk_size)p->width + (nk_size)(sx + x - i->x)) * 4, 4);
            } else {
                rfb_footprint(x - i->x, i->w, sw, p->sharp, &u0, &u1);
                c = rfb_mean_color(p, sx + u0, sy + v0, sx + u1, sy + v1);
            }
            c.r = (nk_byte)rfb_mix(c.r, 0, i->col.r);
            c.g = (nk_byte)rfb_mix(c.g, 0, i->col.g);
            c.b = (nk_byte)rfb_mix(c.b, 0, i->col.b);
            rfb_touch(cv, at, c, rfb_mix(c.a, 0, i->col.a));
            at += cv->to.pl.bytesPerPixel;
        }
    }
}

static struct rfb_picture*
rfb_find_picture(const struct nk_software_context *software, const void *handle)
{
    for (; software; software = software->lender) {
        struct rfb_picture *p = software->pictures;
        while (p && p != handle) p = p->next;
        if (p) return p;
    }
    return 0;
}

static void
rfb_image(const struct rfb_canvas *cv, const struct nk_command_image *i)
{
    const nk_ushort *region = i->img.region;
    const struct rfb_picture *p;
    if (!i->w || !i->h || !region[2] || !region[3] || !i->col.a) return;
    if (!i->img.handle.ptr) { /* from our own atlas, such as the mouse cursors */
        rfb_stamp(cv, i->x, i->y, i->w, i->h,
            region[0], region[1], region[2], region[3], i->col,
            NK_TEXT_LEVEL);
        return;
    }
    p = rfb_find_picture(cv->software, i->img.handle.ptr);
    if (p) rfb_draw_picture(cv, p, i);
}
