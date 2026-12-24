/*
 * neuklear_system_d3d11_draw.h - draws the interface with Direct3D 11.
 * neuklear_system_d3d11.h includes this file itself, it is not meant to be
 * included by programs.
 */

static int
nkp_d3d11_fill(struct nkp_d3d11 *d, ID3D11Buffer *buffer, const void *data,
    nk_size size)
{
    D3D11_MAPPED_SUBRESOURCE to;
    if (!buffer || FAILED(NKP_COM(d->context, Map, (ID3D11Resource*)buffer, 0,
        D3D11_MAP_WRITE_DISCARD, 0, &to))) return 0;
    memcpy(to.pData, data, size);
    NKP_COM(d->context, Unmap, (ID3D11Resource*)buffer, 0);
    return 1;
}

static int
nkp_d3d11_send(struct nkp_d3d11 *d, const struct nkp_mesh *mesh,
    const float *place)
{
    if (!d->corners || d->corners_room < mesh->corners_size) {
        NKP_RELEASE(d->corners);
        d->corners_room = nkp_d3d_room(d->corners_room, mesh->corners_size);
        d->corners = nkp_d3d11_add_buffer(d, d->corners_room,
            D3D11_BIND_VERTEX_BUFFER);
    }
    if (!d->order || d->order_room < mesh->order_size) {
        NKP_RELEASE(d->order);
        d->order_room = nkp_d3d_room(d->order_room, mesh->order_size);
        d->order = nkp_d3d11_add_buffer(d, d->order_room,
            D3D11_BIND_INDEX_BUFFER);
    }
    return nkp_d3d11_fill(d, d->corners, mesh->corners, mesh->corners_size) &&
        nkp_d3d11_fill(d, d->order, mesh->order, mesh->order_size) &&
        nkp_d3d11_fill(d, d->place, place, 16);
}

/* The picture and its copy, at least as large as wanted. */
static int
nkp_d3d11_add_picture(struct nkp_d3d11 *d, int width, int height)
{
    const DXGI_FORMAT format = DXGI_FORMAT_B8G8R8A8_UNORM;
    if (d->picture_target && d->copy && width <= d->picture_width &&
        height <= d->picture_height) return 1;
    nkp_d3d11_remove_picture(d);
    d->picture_width = rfb_max(width, d->picture_width);
    d->picture_height = rfb_max(height, d->picture_height);
    d->picture = nkp_d3d11_new_texture(d, d->picture_width, d->picture_height,
        format, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0);
    d->copy = nkp_d3d11_new_texture(d, d->picture_width, d->picture_height,
        format, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ);
    if (d->picture) NKP_COM(d->device, CreateRenderTargetView,
        (ID3D11Resource*)d->picture, 0, &d->picture_target);
    return d->picture_target && d->copy;
}

static int
nkp_d3d11_start_view(struct nkp_card *card, const struct nkp_view *view,
    const struct nkp_mesh *mesh, int is_in_memory)
{
    const UINT stride = sizeof(struct nkp_vertex), offset = 0;
    struct nkp_d3d11 *d = (struct nkp_d3d11*)card;
    float place[4];
    nkp_get_place(view, 0, place);
    if (!nkp_d3d11_send(d, mesh, place)) return 0;
    if (is_in_memory ? !nkp_d3d11_add_picture(d, view->width, view->height) :
        !d->target) return 0;
    d->view = *view;
    NKP_COM(d->states, SwapDeviceContextState, d->own_state, &d->old_state);

    nkp_d3d11_use(d, is_in_memory ? d->picture_target : d->target, 0,
        view->width, view->height);
    NKP_COM(d->context, IASetInputLayout, d->layout);
    NKP_COM(d->context, IASetPrimitiveTopology,
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    NKP_COM(d->context, IASetVertexBuffers, 0, 1, &d->corners, &stride,
        &offset);
    NKP_COM(d->context, IASetIndexBuffer, d->order, sizeof(nk_draw_index) == 2 ?
        DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT, 0);
    NKP_COM(d->context, VSSetShader, d->vertices, 0, 0);
    NKP_COM(d->context, VSSetConstantBuffers, 0, 1, &d->place);
    NKP_COM(d->context, RSSetState, d->raster);
    NKP_COM(d->context, OMSetBlendState, d->blending, 0, 0xFFFFFFFFu);
    NKP_COM(d->context, OMSetDepthStencilState, d->no_depth, 0);
    return 1;
}

static void
nkp_d3d11_draw(struct nkp_card *card, const struct nkp_part *part)
{
    struct nkp_d3d11 *d = (struct nkp_d3d11*)card;
    ID3D11ShaderResourceView *texture =
        (ID3D11ShaderResourceView*)part->texture.ptr;
    D3D11_RECT box;
    box.left = part->box.x0;
    box.top = part->box.y0;
    box.right = part->box.x1;
    box.bottom = part->box.y1;
    NKP_COM(d->context, RSSetScissorRects, 1, &box);
    NKP_COM(d->context, PSSetShader, d->pixels[part->straight], 0, 0);
    NKP_COM(d->context, PSSetShaderResources, 0, 1, &texture);
    NKP_COM(d->context, PSSetSamplers, 0, 1, &d->samplers[part->sharp]);
    NKP_COM(d->context, DrawIndexed, part->count, part->first, 0);
}

static void
nkp_d3d11_end_view(struct nkp_card *card, void *pixels, unsigned pitch,
    int is_bgra)
{
    struct nkp_d3d11 *d = (struct nkp_d3d11*)card;
    ID3D11ShaderResourceView *none = 0;
    D3D11_MAPPED_SUBRESOURCE from;
    D3D11_BOX box;
    int y;
    (void)is_bgra; /* it always is on Windows */
    /* keep nothing that the program may want to release or draw to */
    NKP_COM(d->context, PSSetShaderResources, 0, 1, &none);
    NKP_COM(d->context, OMSetRenderTargets, 0, 0, 0);
    if (pixels) {
        box.left = box.top = box.front = 0;
        box.right = (UINT)d->view.width;
        box.bottom = (UINT)d->view.height;
        box.back = 1;
        NKP_COM(d->context, CopySubresourceRegion, (ID3D11Resource*)d->copy, 0,
            0, 0, 0, (ID3D11Resource*)d->picture, 0, &box);
        if (SUCCEEDED(NKP_COM(d->context, Map, (ID3D11Resource*)d->copy, 0,
            D3D11_MAP_READ, 0, &from))) {
            for (y = 0; y < d->view.height; ++y)
                memcpy((char*)pixels + (nk_size)y * pitch,
                    (const char*)from.pData + (nk_size)y * from.RowPitch,
                    (nk_size)d->view.width * 4);
            NKP_COM(d->context, Unmap, (ID3D11Resource*)d->copy, 0);
        }
    }
    NKP_COM(d->states, SwapDeviceContextState, d->old_state, 0);
    NKP_RELEASE(d->old_state);
}
