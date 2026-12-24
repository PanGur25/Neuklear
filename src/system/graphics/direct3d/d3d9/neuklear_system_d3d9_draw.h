/*
 * neuklear_system_d3d9_draw.h - draws the interface with Direct3D 9.
 * neuklear_system_d3d9.h includes this file itself, it is not meant to be
 * included by programs.
 */

static int
nkp_d3d9_send(struct nkp_d3d9 *d, const struct nkp_mesh *mesh)
{
    const DWORD usage = D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY;
    void *to;
    if (!d->corners || d->corners_room < mesh->corners_size) {
        NKP_RELEASE(d->corners);
        d->corners_room = nkp_d3d_room(d->corners_room, mesh->corners_size);
        if (FAILED(NKP_COM(d->device, CreateVertexBuffer, d->corners_room,
            usage, 0, D3DPOOL_DEFAULT, &d->corners, 0))) return 0;
    }
    if (!d->order || d->order_room < mesh->order_size) {
        NKP_RELEASE(d->order);
        d->order_room = nkp_d3d_room(d->order_room, mesh->order_size);
        if (FAILED(NKP_COM(d->device, CreateIndexBuffer, d->order_room, usage,
            sizeof(nk_draw_index) == 2 ? D3DFMT_INDEX16 : D3DFMT_INDEX32,
            D3DPOOL_DEFAULT, &d->order, 0))) return 0;
    }
    if (FAILED(NKP_COM(d->corners, Lock, 0, 0, &to, D3DLOCK_DISCARD)))
        return 0;
    memcpy(to, mesh->corners, mesh->corners_size);
    NKP_COM0(d->corners, Unlock);
    if (FAILED(NKP_COM(d->order, Lock, 0, 0, &to, D3DLOCK_DISCARD))) return 0;
    memcpy(to, mesh->order, mesh->order_size);
    NKP_COM0(d->order, Unlock);
    d->corner_count = (UINT)(mesh->corners_size / sizeof(struct nkp_vertex));
    return 1;
}

/* The picture and its copy, at least as large as wanted. */
static int
nkp_d3d9_add_picture(struct nkp_d3d9 *d, int width, int height)
{
    if (d->picture && d->copy && width <= d->width && height <= d->height)
        return 1;
    NKP_RELEASE(d->picture);
    NKP_RELEASE(d->copy);
    d->width = rfb_max(width, d->width);
    d->height = rfb_max(height, d->height);
    return SUCCEEDED(NKP_COM(d->device, CreateRenderTarget, (UINT)d->width,
            (UINT)d->height, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE,
            &d->picture, 0)) &&
        SUCCEEDED(NKP_COM(d->device, CreateOffscreenPlainSurface,
            (UINT)d->width, (UINT)d->height, D3DFMT_A8R8G8B8,
            D3DPOOL_SYSTEMMEM, &d->copy, 0));
}

static void
nkp_d3d9_set_state(struct nkp_d3d9 *d, int is_in_memory)
{
    static const struct {D3DRENDERSTATETYPE what; DWORD value;} states[] = {
        {D3DRS_ZENABLE, FALSE}, {D3DRS_STENCILENABLE, FALSE},
        {D3DRS_ALPHATESTENABLE, FALSE}, {D3DRS_ALPHABLENDENABLE, TRUE},
        {D3DRS_BLENDOP, D3DBLENDOP_ADD}, {D3DRS_SRCBLEND, D3DBLEND_ONE},
        {D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA},
        {D3DRS_SEPARATEALPHABLENDENABLE, FALSE},
        {D3DRS_CULLMODE, D3DCULL_NONE}, {D3DRS_FILLMODE, D3DFILL_SOLID},
        {D3DRS_SHADEMODE, D3DSHADE_GOURAUD}, {D3DRS_FOGENABLE, FALSE},
        {D3DRS_CLIPPLANEENABLE, 0}, {D3DRS_SCISSORTESTENABLE, TRUE},
        {D3DRS_COLORWRITEENABLE, 15}, {D3DRS_SRGBWRITEENABLE, FALSE},
        {D3DRS_WRAP0, 0}
    };
    static const struct {D3DSAMPLERSTATETYPE what; DWORD value;} samplers[] = {
        {D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP},
        {D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP},
        {D3DSAMP_MINFILTER, D3DTEXF_LINEAR}, {D3DSAMP_MIPFILTER, D3DTEXF_LINEAR}, {D3DSAMP_MIPMAPLODBIAS, 0},
        {D3DSAMP_MAXMIPLEVEL, 0}, {D3DSAMP_SRGBTEXTURE, FALSE}
    };
    D3DVIEWPORT9 all;
    float place[4];
    int i;
    for (i = 0; i < (int)(sizeof(states) / sizeof(states[0])); ++i)
        NKP_COM(d->device, SetRenderState, states[i].what, states[i].value);
    for (i = 0; i < (int)(sizeof(samplers) / sizeof(samplers[0])); ++i)
        NKP_COM(d->device, SetSamplerState, 0, samplers[i].what,
            samplers[i].value);
    if (is_in_memory) NKP_COM(d->device, SetRenderTarget, 0, d->picture);
    NKP_COM(d->device, SetDepthStencilSurface, 0);
    memset(&all, 0, sizeof(all)); /* after the target, which changes it */
    all.Width = (DWORD)d->view.width;
    all.Height = (DWORD)d->view.height;
    all.MaxZ = 1;
    NKP_COM(d->device, SetViewport, &all);

    nkp_get_place(&d->view, 0, place);
    /* here the middle of a pixel is a whole number */
    place[2] -= 1.0f / (float)d->view.width;
    place[3] += 1.0f / (float)d->view.height;
    NKP_COM(d->device, SetVertexShaderConstantF, 0, place, 1);
    NKP_COM(d->device, SetVertexShader, d->vertices);
    NKP_COM(d->device, SetVertexDeclaration, d->layout);
    NKP_COM(d->device, SetStreamSource, 0, d->corners, 0,
        sizeof(struct nkp_vertex));
    NKP_COM(d->device, SetStreamSourceFreq, 0, 1);
    NKP_COM(d->device, SetIndices, d->order);
}

static int
nkp_d3d9_start_view(struct nkp_card *card, const struct nkp_view *view,
    const struct nkp_mesh *mesh, int is_in_memory)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    if (!d->is_drawing || !nkp_d3d9_send(d, mesh)) return 0;
    if (is_in_memory && !nkp_d3d9_add_picture(d, view->width, view->height))
        return 0;
    if (!d->state && FAILED(NKP_COM(d->device, CreateStateBlock, D3DSBT_ALL,
        &d->state))) return 0;
    if (FAILED(NKP_COM0(d->state, Capture))) return 0;
    /* a state block does not keep these two */
    NKP_COM(d->device, GetRenderTarget, 0, &d->old_target);
    NKP_COM(d->device, GetDepthStencilSurface, &d->old_depth);
    d->view = *view;
    if (!is_in_memory) { /* the program may have left another target */
        IDirect3DSurface9 *back = 0;
        NKP_COM(d->device, GetBackBuffer, 0, 0, D3DBACKBUFFER_TYPE_MONO, &back);
        if (back) NKP_COM(d->device, SetRenderTarget, 0, back);
        NKP_RELEASE(back);
    }
    nkp_d3d9_set_state(d, is_in_memory);
    return 1;
}

static void
nkp_d3d9_draw(struct nkp_card *card, const struct nkp_part *part)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    RECT box;
    box.left = part->box.x0;
    box.top = part->box.y0;
    box.right = part->box.x1;
    box.bottom = part->box.y1;
    NKP_COM(d->device, SetScissorRect, &box);
    NKP_COM(d->device, SetPixelShader, d->pixels[part->straight]);
    NKP_COM(d->device, SetTexture, 0,
        (IDirect3DBaseTexture9*)part->texture.ptr);
    NKP_COM(d->device, SetSamplerState, 0, D3DSAMP_MAGFILTER,
        part->sharp ? D3DTEXF_POINT : D3DTEXF_LINEAR);
    NKP_COM(d->device, DrawIndexedPrimitive, D3DPT_TRIANGLELIST, 0, 0,
        d->corner_count, part->first, part->count / 3);
}

static void
nkp_d3d9_end_view(struct nkp_card *card, void *pixels, unsigned pitch,
    int is_bgra)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    D3DLOCKED_RECT from;
    int y;
    (void)is_bgra; /* it always is on Windows */
    if (pixels && SUCCEEDED(NKP_COM(d->device, GetRenderTargetData, d->picture,
        d->copy)) && SUCCEEDED(NKP_COM(d->copy, LockRect, &from, 0,
        D3DLOCK_READONLY))) {
        for (y = 0; y < d->view.height; ++y)
            memcpy((char*)pixels + (nk_size)y * pitch,
                (const char*)from.pBits + (nk_ptr)y * from.Pitch,
                (nk_size)d->view.width * 4);
        NKP_COM0(d->copy, UnlockRect);
    }
    if (d->old_target) NKP_COM(d->device, SetRenderTarget, 0, d->old_target);
    NKP_COM(d->device, SetDepthStencilSurface, d->old_depth);
    NKP_RELEASE(d->old_target);
    NKP_RELEASE(d->old_depth);
    NKP_COM0(d->state, Apply);
}
