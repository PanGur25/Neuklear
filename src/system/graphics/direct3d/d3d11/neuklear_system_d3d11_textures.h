/*
 * neuklear_system_d3d11_textures.h - pictures on the card with Direct3D 11.
 * neuklear_system_d3d11.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* Without memory for the smaller copies it returns 0 and changes nothing. */
static int
nkp_d3d11_fill_texture(struct nkp_d3d11 *d, ID3D11Resource *texture, const nk_byte *rgba,
    int width, int height, int levels)
{
    struct nkp_level l;
    int i;
    if (!nkp_first_level(&l, rgba, width, height, levels)) return 0;
    for (i = 0; i < levels; ++i) {
        if (i) nkp_next_level(&l);
        NKP_COM(d->context, UpdateSubresource, texture, (UINT)i, 0, l.pixels,
            (UINT)l.width * 4u, 0);
    }
    free(l.room);
    return 1;
}

/* A texture is known by its view, as for the program. */
static nk_handle
nkp_d3d11_add_texture(struct nkp_card *card, const nk_byte *rgba, int width,
    int height, int has_smaller)
{
    struct nkp_d3d11 *d = (struct nkp_d3d11*)card;
    const int levels = has_smaller ? nkp_count_levels(width, height) : 1;
    ID3D11ShaderResourceView *view = 0;
    ID3D11Texture2D *texture = 0;
    D3D11_TEXTURE2D_DESC form;
    memset(&form, 0, sizeof(form));
    form.Width = (UINT)width;
    form.Height = (UINT)height;
    form.MipLevels = (UINT)levels;
    form.ArraySize = form.SampleDesc.Count = 1;
    form.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    form.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (SUCCEEDED(NKP_COM(d->device, CreateTexture2D, &form, 0, &texture)) &&
        nkp_d3d11_fill_texture(d, (ID3D11Resource*)texture, rgba, width, height, levels))
        NKP_COM(d->device, CreateShaderResourceView, (ID3D11Resource*)texture,
            0, &view);
    NKP_RELEASE(texture); /* the view keeps it */
    return nk_handle_ptr(view);
}

static int
nkp_d3d11_update_texture(struct nkp_card *card, nk_handle texture,
    const nk_byte *rgba, int width, int height, int with_smaller)
{
    ID3D11ShaderResourceView *view = (ID3D11ShaderResourceView*)texture.ptr;
    ID3D11Resource *resource = 0;
    int ok;
    NKP_COM(view, GetResource, &resource);
    ok = nkp_d3d11_fill_texture((struct nkp_d3d11*)card, resource, rgba, width, height,
        with_smaller ? nkp_count_levels(width, height) : 1);
    NKP_RELEASE(resource);
    return ok;
}

static void
nkp_d3d11_remove_texture(struct nkp_card *card, nk_handle texture)
{
    ID3D11ShaderResourceView *view = (ID3D11ShaderResourceView*)texture.ptr;
    (void)card;
    NKP_RELEASE(view);
}

static nk_handle
nkp_d3d11_find_texture(struct nkp_card *card, nk_handle image)
{
    (void)card;
    return image;
}
