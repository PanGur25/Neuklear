/*
 * neuklear_system_d3d12_draw.h - draws the interface with Direct3D 12.
 * neuklear_system_d3d12.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* The picture and the buffer that it is copied into, at least as large as
 * wanted. */
static int
nkp_d3d12_add_picture(struct nkp_d3d12 *d, int width, int height)
{
    D3D12_RESOURCE_DESC form;
    if (d->picture && d->copy.at && width <= d->picture_width &&
        height <= d->picture_height) return 1;
    NKP_RELEASE(d->picture); /* the card has finished it long ago */
    d->picture_width = rfb_max(width, d->picture_width);
    d->picture_height = rfb_max(height, d->picture_height);
    form = nkp_d3d12_describe_texture(d->picture_width, d->picture_height, 1,
        NKP_D3D12_PICTURE_FORMAT, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    d->picture = nkp_d3d12_new_resource(d, &form, D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_STATE_RENDER_TARGET, 0);
    if (!d->picture) return 0;
    NKP_COM(d->device, CreateRenderTargetView, d->picture, 0,
        nkp_d3d12_slot(d->targets, d->target_step, NKP_D3D12_FRAMES));
    /* rows are a multiple of 256 bytes long */
    return nkp_d3d12_make_room(d, &d->copy, ((nk_size)d->picture_width * 4 +
        255) * (nk_size)d->picture_height, 1);
}

static int
nkp_d3d12_start_view(struct nkp_card *card, const struct nkp_view *view,
    const struct nkp_mesh *mesh, int is_in_memory)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    struct nkp_d3d12_place *to = is_in_memory ? &d->aside :
        &d->frames[d->frame];
    ID3D12GraphicsCommandList *list = is_in_memory ? d->aside_list : d->list;
    D3D12_VERTEX_BUFFER_VIEW corners;
    D3D12_INDEX_BUFFER_VIEW order;
    ID3D12DescriptorHeap *heaps[2];
    float place[4];
    if (!is_in_memory && !d->is_open) return 0;
    if (!nkp_d3d12_make_room(d, &to->corners, mesh->corners_size, 0) ||
        !nkp_d3d12_make_room(d, &to->order, mesh->order_size, 0)) return 0;
    if (is_in_memory && !nkp_d3d12_add_picture(d, view->width, view->height))
        return 0;
    memcpy(to->corners.at, mesh->corners, mesh->corners_size);
    memcpy(to->order.at, mesh->order, mesh->order_size);
    to->texture_count = 0;
    d->place = to;
    d->current = list;
    d->view = *view;
    d->is_in_memory = is_in_memory;

    if (is_in_memory) nkp_d3d12_reopen(list, to->allocator);
    nkp_d3d12_use(list, nkp_d3d12_slot(d->targets, d->target_step,
        is_in_memory ? NKP_D3D12_FRAMES : (UINT)d->frame), 0, view->width,
        view->height);
    corners.BufferLocation = NKP_COM0(to->corners.resource,
        GetGPUVirtualAddress);
    corners.SizeInBytes = (UINT)mesh->corners_size;
    corners.StrideInBytes = sizeof(struct nkp_vertex);
    order.BufferLocation = NKP_COM0(to->order.resource, GetGPUVirtualAddress);
    order.SizeInBytes = (UINT)mesh->order_size;
    order.Format = sizeof(nk_draw_index) == 2 ? DXGI_FORMAT_R16_UINT :
        DXGI_FORMAT_R32_UINT;
    nkp_get_place(view, 0, place);
    heaps[0] = d->views;
    heaps[1] = d->samplers;
    NKP_COM(list, SetDescriptorHeaps, 2, heaps);
    NKP_COM(list, SetGraphicsRootSignature, d->root);
    NKP_COM(list, SetGraphicsRoot32BitConstants, 0, 4, place, 0);
    NKP_COM(list, IASetPrimitiveTopology,
        D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    NKP_COM(list, IASetVertexBuffers, 0, 1, &corners);
    NKP_COM(list, IASetIndexBuffer, &order);
    return 1;
}

/* Where the texture is among those of the view; it is added if it is new. */
static int
nkp_d3d12_find_view(struct nkp_d3d12 *d, ID3D12Resource *texture, UINT *index)
{
    const UINT first = (UINT)(d->is_in_memory ? NKP_D3D12_FRAMES : d->frame) *
        NKP_D3D12_TEXTURES;
    struct nkp_d3d12_place *place = d->place;
    UINT i = place->texture_count;
    while (i > 0 && place->textures[i-1] != texture) --i;
    if (i == 0) {
        if (place->texture_count == NKP_D3D12_TEXTURES) return 0;
        i = ++place->texture_count;
        place->textures[i-1] = texture;
        NKP_COM(d->device, CreateShaderResourceView, texture, 0,
            nkp_d3d12_slot(d->views, d->view_step, first + i - 1));
    }
    *index = first + i - 1;
    return 1;
}

static void
nkp_d3d12_draw(struct nkp_card *card, const struct nkp_part *part)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    D3D12_RECT box;
    UINT index;
    if (!nkp_d3d12_find_view(d, (ID3D12Resource*)part->texture.ptr, &index))
        return;
    box.left = part->box.x0;
    box.top = part->box.y0;
    box.right = part->box.x1;
    box.bottom = part->box.y1;
    NKP_COM(d->current, RSSetScissorRects, 1, &box);
    NKP_COM(d->current, SetPipelineState,
        d->pipelines[d->is_in_memory][part->straight]);
    NKP_COM(d->current, SetGraphicsRootDescriptorTable, 1,
        nkp_d3d12_card_slot(d->views, d->view_step, index));
    NKP_COM(d->current, SetGraphicsRootDescriptorTable, 2,
        nkp_d3d12_card_slot(d->samplers, d->sampler_step, (UINT)part->sharp));
    NKP_COM(d->current, DrawIndexedInstanced, part->count, 1, part->first, 0,
        0);
}

static void
nkp_d3d12_end_view(struct nkp_card *card, void *pixels, unsigned pitch,
    int is_bgra)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    const UINT row = ((UINT)d->view.width * 4u + 255u) & ~255u;
    D3D12_TEXTURE_COPY_LOCATION from, to;
    D3D12_BOX box;
    int y;
    (void)is_bgra; /* it always is on Windows */
    if (!pixels) return; /* goes to the card together with the frame */
    memset(&from, 0, sizeof(from));
    from.pResource = d->picture;
    from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    memset(&to, 0, sizeof(to));
    to.pResource = d->copy.resource;
    to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    to.PlacedFootprint.Footprint.Format = NKP_D3D12_PICTURE_FORMAT;
    to.PlacedFootprint.Footprint.Width = (UINT)d->view.width;
    to.PlacedFootprint.Footprint.Height = (UINT)d->view.height;
    to.PlacedFootprint.Footprint.Depth = 1;
    to.PlacedFootprint.Footprint.RowPitch = row;
    box.left = box.top = box.front = 0;
    box.right = (UINT)d->view.width;
    box.bottom = (UINT)d->view.height;
    box.back = 1;
    nkp_d3d12_change(d->current, d->picture, D3D12_RESOURCE_STATE_RENDER_TARGET,
        D3D12_RESOURCE_STATE_COPY_SOURCE);
    NKP_COM(d->current, CopyTextureRegion, &to, 0, 0, 0, &from, &box);
    nkp_d3d12_change(d->current, d->picture, D3D12_RESOURCE_STATE_COPY_SOURCE,
        D3D12_RESOURCE_STATE_RENDER_TARGET);
    nkp_d3d12_send(d, d->current);
    nkp_d3d12_wait(d, nkp_d3d12_mark(d));
    for (y = 0; y < d->view.height; ++y)
        memcpy((char*)pixels + (nk_size)y * pitch,
            (const char*)d->copy.at + (nk_size)y * row,
            (nk_size)d->view.width * 4);
}
