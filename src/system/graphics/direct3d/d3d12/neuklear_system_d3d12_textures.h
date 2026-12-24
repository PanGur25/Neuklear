/*
 * neuklear_system_d3d12_textures.h - pictures on the card with Direct3D 12.
 * neuklear_system_d3d12.h includes this file itself, it is not meant to be
 * included by programs.
 */

#define NKP_D3D12_LEVELS 16

/* Copies the levels into the buffer and from there into the texture. Returns 0 and
 * changes nothing without memory. */
static int
nkp_d3d12_upload(struct nkp_d3d12 *d, ID3D12Resource *texture, int is_new,
    struct nkp_d3d12_buffer *buffer, const nk_byte *rgba, int width, int height,
    int levels)
{
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT places[NKP_D3D12_LEVELS];
    const D3D12_RESOURCE_DESC form = nkp_d3d12_describe_texture(width, height,
        levels, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_NONE);
    D3D12_TEXTURE_COPY_LOCATION from, to;
    struct nkp_level l;
    UINT64 size = 0;
    int i, y;
    NKP_COM(d->device, GetCopyableFootprints, &form, 0, (UINT)levels, 0, places,
        0, 0, &size);
    if (size > 0x7FFFFFFFu || !nkp_d3d12_make_room(d, buffer, (nk_size)size, 0) ||
        !nkp_first_level(&l, rgba, width, height, levels)) return 0;
    nkp_d3d12_reopen(d->upload_list, d->upload_allocator);
    if (!is_new) nkp_d3d12_change(d->upload_list, texture,
        D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST);
    memset(&from, 0, sizeof(from));
    memset(&to, 0, sizeof(to));
    from.pResource = buffer->resource;
    from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    to.pResource = texture;
    to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    for (i = 0; i < levels; ++i) {
        nk_size row;
        if (i) nkp_next_level(&l);
        row = (nk_size)l.width * 4;
        for (y = 0; y < l.height; ++y)
            memcpy((char*)buffer->at + places[i].Offset +
                (nk_size)y * places[i].Footprint.RowPitch,
                l.pixels + (nk_size)y * row, row);
        from.PlacedFootprint = places[i];
        to.SubresourceIndex = (UINT)i;
        NKP_COM(d->upload_list, CopyTextureRegion, &to, 0, 0, 0, &from, 0);
    }
    free(l.room);
    nkp_d3d12_change(d->upload_list, texture, D3D12_RESOURCE_STATE_COPY_DEST,
        D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    nkp_d3d12_send(d, d->upload_list);
    nkp_d3d12_wait(d, nkp_d3d12_mark(d));
    return 1;
}

static nk_handle
nkp_d3d12_add_texture(struct nkp_card *card, const nk_byte *rgba, int width,
    int height, int has_smaller)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    const int levels = has_smaller ? nkp_count_levels(width, height) : 1;
    D3D12_RESOURCE_DESC form;
    ID3D12Resource *texture;
    struct nkp_d3d12_buffer buffer;
    if (levels > NKP_D3D12_LEVELS ||
        width > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
        height > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION) return nk_handle_ptr(0);
    memset(&buffer, 0, sizeof(buffer));
    form = nkp_d3d12_describe_texture(width, height, levels,
        DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_NONE);
    texture = nkp_d3d12_new_resource(d, &form, D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_STATE_COPY_DEST, 0);
    if (texture && !nkp_d3d12_upload(d, texture, 1, &buffer, rgba, width, height,
        levels)) NKP_RELEASE(texture);
    nkp_d3d12_remove_buffer(&buffer);
    return nk_handle_ptr(texture);
}

/* The queue does one thing after the other, so what is drawn already keeps the old
 * pixels. The buffer stays for the next time. */
static int
nkp_d3d12_update_texture(struct nkp_card *card, nk_handle texture,
    const nk_byte *rgba, int width, int height, int with_smaller)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    return nkp_d3d12_upload(d, (ID3D12Resource*)texture.ptr, 0, &d->upload, rgba,
        width, height, with_smaller ? nkp_count_levels(width, height) : 1);
}

static void
nkp_d3d12_remove_texture(struct nkp_card *card, nk_handle texture)
{
    ID3D12Resource *resource = (ID3D12Resource*)texture.ptr;
    nkp_d3d12_wait_for_all((struct nkp_d3d12*)card);
    NKP_RELEASE(resource);
}

static nk_handle
nkp_d3d12_find_texture(struct nkp_card *card, nk_handle image)
{
    (void)card;
    return image;
}
