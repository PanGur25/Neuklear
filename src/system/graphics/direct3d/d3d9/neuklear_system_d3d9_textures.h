/*
 * neuklear_system_d3d9_textures.h - pictures on the card with Direct3D 9.
 * neuklear_system_d3d9.h includes this file itself, it is not meant to be
 * included by programs.
 */

static nk_handle
nkp_d3d9_add_texture(struct nkp_card *card, const nk_byte *rgba, int width,
    int height, int has_smaller)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    const int levels = has_smaller ? nkp_count_levels(width, height) : 1;
    IDirect3DTexture9 *texture = 0, *source = 0;
    nk_byte *level = nkp_copy_level(rgba, width, height);
    int i, x, y, ok = level &&
        SUCCEEDED(NKP_COM(d->device, CreateTexture, (UINT)width, (UINT)height,
            (UINT)levels, 0, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &source, 0)) &&
        SUCCEEDED(NKP_COM(d->device, CreateTexture, (UINT)width, (UINT)height,
            (UINT)levels, 0, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, 0));
    for (i = 0; i < levels && ok; ++i) {
        D3DLOCKED_RECT to;
        ok = SUCCEEDED(NKP_COM(source, LockRect, (UINT)i, &to, 0, 0));
        if (!ok) break;
        for (y = 0; y < height; ++y) {
            const nk_byte *from = level + (nk_size)y * (nk_size)width * 4;
            nk_byte *row = (nk_byte*)to.pBits + (nk_ptr)y * to.Pitch;
            for (x = 0; x < width; ++x, row += 4, from += 4) {
                row[0] = from[2];
                row[1] = from[1];
                row[2] = from[0];
                row[3] = from[3];
            }
        }
        NKP_COM(source, UnlockRect, (UINT)i);
        nkp_halve_level(level, &width, &height);
    }
    ok = ok && SUCCEEDED(NKP_COM(d->device, UpdateTexture,
        (IDirect3DBaseTexture9*)source, (IDirect3DBaseTexture9*)texture));
    NKP_RELEASE(source);
    if (!ok) NKP_RELEASE(texture);
    free(level);
    return nk_handle_ptr(texture);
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
