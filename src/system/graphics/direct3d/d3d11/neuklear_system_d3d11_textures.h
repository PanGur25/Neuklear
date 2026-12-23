/*
 * neuklear_system_d3d11_textures.h - pictures on the card with Direct3D 11.
 * neuklear_system_d3d11.h includes this file itself, it is not meant to be
 * included by programs.
 */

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
    nk_byte *level;
    int i;
    memset(&form, 0, sizeof(form));
    form.Width = (UINT)width;
    form.Height = (UINT)height;
    form.MipLevels = (UINT)levels;
    form.ArraySize = form.SampleDesc.Count = 1;
    form.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    form.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    level = nkp_copy_level(rgba, width, height);
    if (level && SUCCEEDED(NKP_COM(d->device, CreateTexture2D, &form, 0,
        &texture))) {
        for (i = 0; i < levels; ++i) {
            NKP_COM(d->context, UpdateSubresource, (ID3D11Resource*)texture,
                (UINT)i, 0, level, (UINT)width * 4u, 0);
            nkp_halve_level(level, &width, &height);
        }
        NKP_COM(d->device, CreateShaderResourceView, (ID3D11Resource*)texture,
            0, &view);
    }
    NKP_RELEASE(texture); /* the view keeps it */
    free(level);
    return nk_handle_ptr(view);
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
