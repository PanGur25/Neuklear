/*
 * neuklear_software_pictures.h - keeps the pictures of the program.
 * neuklear_software.h includes this file itself, it is not meant to be
 * included by programs.
 */

NK_API struct nk_image
nk_software_add_image(struct nk_software_context *software, const void *rgba,
    int width, int height)
{
    struct rfb_picture *p;
    struct nk_image image;
    nk_size size;
    memset(&image, 0, sizeof(image));
    if (!software || !rgba || width < 1 || height < 1 || width > 0xFFFF ||
        height > 0xFFFF) return image;
    size = (nk_size)width * (nk_size)height;
    if (size > (nk_size)-1 / 4) return image;
    p = (struct rfb_picture*)calloc(1, sizeof(*p));
    if (!p) return image;
    p->pixels = (nk_byte*)malloc(size * 4);
    if (!p->pixels) {
        free(p);
        return image;
    }
    memcpy(p->pixels, rgba, size * 4);
    p->width = width;
    p->height = height;
    p->next = software->pictures;
    software->pictures = p;
    return nk_subimage_ptr(p, (nk_ushort)width, (nk_ushort)height,
        nk_rect(0, 0, (float)width, (float)height));
}

NK_API int
nk_software_update_image(struct nk_software_context *software, struct nk_image image,
    const void *rgba, int x, int y, int width, int height)
{
    struct rfb_picture *p = software ? software->pictures : 0;
    int row;
    while (p && p != image.handle.ptr) p = p->next;
    if (!p || !rgba || x < 0 || y < 0 || width < 1 || height < 1 ||
        width > p->width - x || height > p->height - y) return 0;
    for (row = 0; row < height; ++row)
        memcpy(p->pixels + ((nk_size)(y + row) * (nk_size)p->width + (nk_size)x) * 4,
            (const nk_byte*)rgba + (nk_size)row * (nk_size)width * 4, (nk_size)width * 4);
    ++p->number;
    return 1;
}

NK_API void
nk_software_sharpen_image(struct nk_software_context *software, struct nk_image image,
    nk_bool sharp)
{
    struct rfb_picture *p = software ? software->pictures : 0;
    while (p && p != image.handle.ptr) p = p->next;
    if (p) p->sharp = sharp != 0;
}

NK_API int
nk_software_share_images(struct nk_software_context *to,
    const struct nk_software_context *from)
{
    const struct nk_software_context *at;
    if (!to) return 0;
    for (at = from; at; at = at->lender) if (at == to) return 0;
    to->lender = from;
    return 1;
}

NK_API void
nk_software_remove_image(struct nk_software_context *software,
    struct nk_image image)
{
    struct rfb_picture **link, *p;
    if (!software) return;
    link = &software->pictures;
    while (*link && *link != image.handle.ptr) link = &(*link)->next;
    p = *link;
    if (!p) return;
    *link = p->next;
    free(p->pixels);
    free(p);
}
