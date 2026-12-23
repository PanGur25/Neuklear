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

/* To be halved again and again; release it with free(). */
static nk_byte*
nkp_copy_level(const nk_byte *rgba, int width, int height)
{
    const nk_size size = (nk_size)width * (nk_size)height * 4;
    nk_byte *copy = (nk_byte*)malloc(size);
    if (copy) memcpy(copy, rgba, size);
    return copy;
}

/* Turns a level into the next one, at the same place in memory. */
static void
nkp_halve_level(nk_byte *rgba, int *width, int *height)
{
    const int w = *width, h = *height;
    const int half_w = rfb_max(w / 2, 1), half_h = rfb_max(h / 2, 1);
    nk_byte *to = rgba;
    int x, y, i;
    for (y = 0; y < half_h; ++y) {
        const nk_byte *upper = rgba + (nk_size)(y * 2) * (nk_size)w * 4;
        const nk_byte *lower = upper + (h > 1 ? (nk_size)w * 4 : 0);
        const int next = w > 1 ? 4 : 0;
        for (x = 0; x < half_w; ++x, upper += 8, lower += 8)
            for (i = 0; i < 4; ++i)
                *to++ = (nk_byte)((upper[i] + upper[i+next] + lower[i] +
                    lower[i+next] + 2) / 4);
    }
    *width = half_w;
    *height = half_h;
}
