/*
 * neuklear_system_card_levels.h - the smaller copies of a picture, for cards
 * that do not make them by themselves. neuklear_system_graphics.h includes this file
 * itself, it is not meant to be included by programs.
 */

/* With the picture itself, down to one pixel. */
static int
nkp_count_levels(int width, int height)
{
    int count = 1;
    for (; width > 1 || height > 1; ++count) {
        width /= 2;
        height /= 2;
    }
    return count;
}

/* The picture, then one smaller copy after the other. */
struct nkp_level {
    const nk_byte *pixels;
    int width, height;
    nk_byte *room; /* for the copies; release it with free() */
};

/* Begins with the picture itself. Returns 0 without memory for the copies. */
static int
nkp_first_level(struct nkp_level *l, const nk_byte *rgba, int width, int height,
    int count)
{
    l->pixels = rgba;
    l->width = width;
    l->height = height;
    l->room = count > 1 ? (nk_byte*)malloc((nk_size)rfb_max(width / 2, 1) *
        (nk_size)rfb_max(height / 2, 1) * 4) : 0;
    return count < 2 || l->room;
}

/* Goes on to the next one, half as large. */
static void
nkp_next_level(struct nkp_level *l)
{
    const int w = l->width, h = l->height;
    const int half_w = rfb_max(w / 2, 1), half_h = rfb_max(h / 2, 1);
    const int next = w > 1 ? 4 : 0;
    nk_byte *to = l->room; /* it may lie over the pixels, but never ahead of them */
    int x, y, i;
    for (y = 0; y < half_h; ++y) {
        const nk_byte *upper = l->pixels + (nk_size)(y * 2) * (nk_size)w * 4;
        const nk_byte *lower = upper + (h > 1 ? (nk_size)w * 4 : 0);
        for (x = 0; x < half_w; ++x, upper += 8, lower += 8)
            for (i = 0; i < 4; ++i)
                *to++ = (nk_byte)((upper[i] + upper[i+next] + lower[i] +
                    lower[i+next] + 2) / 4);
    }
    l->pixels = l->room;
    l->width = half_w;
    l->height = half_h;
}
