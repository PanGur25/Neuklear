/*
 * neuklear_system_d3d9_textures.h - pictures on the card with Direct3D 9.
 * neuklear_system_d3d9.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* The memory that a texture is filled from. It is kept: the next picture often has
 * the same size, above all one that changes in every frame. */
static IDirect3DTexture9*
nkp_d3d9_get_source(struct nkp_d3d9 *d, int width, int height)
{
    if (d->source && d->source_width == width && d->source_height == height)
        return d->source;
    NKP_RELEASE(d->source);
    if (FAILED(NKP_COM(d->device, CreateTexture, (UINT)width, (UINT)height,
        0 /* with all smaller copies */, 0, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM,
        &d->source, 0))) d->source = 0;
    d->source_width = width;
    d->source_height = height;
    return d->source;
}

static int
nkp_d3d9_copy_level(struct nkp_d3d9 *d, IDirect3DTexture9 *source,
    IDirect3DTexture9 *texture, const struct nkp_level *l, UINT number)
{
    IDirect3DSurface9 *from = 0, *to = 0;
    D3DLOCKED_RECT memory;
    int x, y, ok;
    if (FAILED(NKP_COM(source, LockRect, number, &memory, 0, 0))) return 0;
    for (y = 0; y < l->height; ++y) {
        const nk_byte *pixel = l->pixels + (nk_size)y * (nk_size)l->width * 4;
        nk_byte *row = (nk_byte*)memory.pBits + (nk_ptr)y * memory.Pitch;
        for (x = 0; x < l->width; ++x, row += 4, pixel += 4) {
            row[0] = pixel[2];
            row[1] = pixel[1];
            row[2] = pixel[0];
            row[3] = pixel[3];
        }
    }
    NKP_COM(source, UnlockRect, number);
    ok = SUCCEEDED(NKP_COM(source, GetSurfaceLevel, number, &from)) &&
        SUCCEEDED(NKP_COM(texture, GetSurfaceLevel, number, &to)) &&
        SUCCEEDED(NKP_COM(d->device, UpdateSurface, from, 0, to, 0));
    NKP_RELEASE(from);
    NKP_RELEASE(to);
    return ok;
}

static int
nkp_d3d9_fill(struct nkp_d3d9 *d, IDirect3DTexture9 *texture, const nk_byte *rgba,
    int width, int height, int levels)
{
    IDirect3DTexture9 *source = nkp_d3d9_get_source(d, width, height);
    struct nkp_level l;
    int i, ok = 1;
    if (!source || !nkp_first_level(&l, rgba, width, height, levels)) return 0;
    for (i = 0; i < levels && ok; ++i) {
        if (i) nkp_next_level(&l);
        ok = nkp_d3d9_copy_level(d, source, texture, &l, (UINT)i);
    }
    free(l.room);
    return ok;
}

static nk_handle
nkp_d3d9_add_texture(struct nkp_card *card, const nk_byte *rgba, int width,
    int height, int has_smaller)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    const int levels = has_smaller ? nkp_count_levels(width, height) : 1;
    IDirect3DTexture9 *texture = 0;
    if (FAILED(NKP_COM(d->device, CreateTexture, (UINT)width, (UINT)height,
        (UINT)levels, 0, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, 0)))
        return nk_handle_ptr(0);
    if (!nkp_d3d9_fill(d, texture, rgba, width, height, levels))
        NKP_RELEASE(texture);
    return nk_handle_ptr(texture);
}

static int
nkp_d3d9_update_texture(struct nkp_card *card, nk_handle texture,
    const nk_byte *rgba, int width, int height, int with_smaller)
{
    return nkp_d3d9_fill((struct nkp_d3d9*)card, (IDirect3DTexture9*)texture.ptr,
        rgba, width, height, with_smaller ? nkp_count_levels(width, height) : 1);
}

static void
nkp_d3d9_remove_texture(struct nkp_card *card, nk_handle texture)
{
    IDirect3DTexture9 *t = (IDirect3DTexture9*)texture.ptr;
    (void)card;
    NKP_RELEASE(t);
}

static nk_handle
nkp_d3d9_find_texture(struct nkp_card *card, nk_handle image)
{
    (void)card;
    return image;
}
