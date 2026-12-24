/*
 * neuklear_gradient.h - the pixels of a rectangle with a colour in each corner, for
 * drawing methods that have no such shape: GDI, GDI+ and Xlib. Their headers include
 * this file themselves, it is not meant to be included by programs.
 */
#ifndef NK_GRADIENT_H_
#define NK_GRADIENT_H_

static struct nk_color
nk_gradient_mix(struct nk_color a, struct nk_color b, float part)
{
    a.r = (nk_byte)((float)a.r + ((float)b.r - (float)a.r) * part + 0.5f);
    a.g = (nk_byte)((float)a.g + ((float)b.g - (float)a.g) * part + 0.5f);
    a.b = (nk_byte)((float)a.b + ((float)b.b - (float)a.b) * part + 0.5f);
    a.a = (nk_byte)((float)a.a + ((float)b.a - (float)a.a) * part + 0.5f);
    return a;
}
/* The part of the rectangle that begins at x, y of the picture and is w to h pixels
 * large. A pixel is 0xAARRGGBB, its colour already multiplied by its opacity. The
 * corners go round: left is the left top one, top the right top one, right the right
 * bottom one and bottom the left bottom one. */
static void
nk_gradient_fill(const struct nk_command_rect_multi_color *q, int x, int y,
    int w, int h, nk_uint *pixels)
{
    const float across = (float)(q->w > 1 ? q->w - 1 : 1);
    const float down = (float)(q->h > 1 ? q->h - 1 : 1);
    int col, row;
    for (row = y - q->y; row < y - q->y + h; ++row) {
        const struct nk_color l = nk_gradient_mix(q->left, q->bottom, (float)row / down);
        const struct nk_color r = nk_gradient_mix(q->top, q->right, (float)row / down);
        for (col = x - q->x; col < x - q->x + w; ++col) {
            const struct nk_color c = nk_gradient_mix(l, r, (float)col / across);
            const nk_uint a = c.a;
            *pixels++ = a << 24 | (c.r * a + 127) / 255 << 16 |
                (c.g * a + 127) / 255 << 8 | (c.b * a + 127) / 255;
        }
    }
}

#endif
