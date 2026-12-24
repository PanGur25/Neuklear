/*
 * neuklear_system_d3d12_frame.h - begins and shows a frame with Direct3D 12.
 * neuklear_system_d3d12.h includes this file itself, it is not meant to be
 * included by programs.
 */

static void
nkp_d3d12_remove_place(struct nkp_d3d12_place *place)
{
    nkp_d3d12_remove_buffer(&place->corners);
    nkp_d3d12_remove_buffer(&place->order);
    NKP_RELEASE(place->allocator);
}

static void
nkp_d3d12_remove_targets(struct nkp_d3d12 *d)
{
    int i;
    for (i = 0; i < NKP_D3D12_FRAMES; ++i) NKP_RELEASE(d->back[i]);
    NKP_RELEASE(d->depth);
}

static void
nkp_d3d12_close(struct nkp_card *card)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    int i;
    nkp_d3d12_wait_for_all(d);
    nkp_stop_card(card);
    NKP_RELEASE(d->list);
    NKP_RELEASE(d->aside_list);
    NKP_RELEASE(d->upload_list);
    NKP_RELEASE(d->upload_allocator);
    for (i = 0; i < NKP_D3D12_FRAMES; ++i) nkp_d3d12_remove_place(&d->frames[i]);
    nkp_d3d12_remove_place(&d->aside);
    nkp_d3d12_remove_buffer(&d->copy);
    nkp_d3d12_remove_buffer(&d->upload);
    NKP_RELEASE(d->picture);
    nkp_d3d12_remove_targets(d);
    for (i = 0; i < 4; ++i) NKP_RELEASE(d->pipelines[i / 2][i % 2]);
    NKP_RELEASE(d->root);
    NKP_RELEASE(d->targets);
    NKP_RELEASE(d->depths);
    NKP_RELEASE(d->views);
    NKP_RELEASE(d->samplers);
    NKP_RELEASE(d->chain);
    NKP_RELEASE(d->fence);
    NKP_RELEASE(d->queue);
    NKP_RELEASE(d->device);
    NKP_RELEASE(d->factory);
    if (d->event) CloseHandle(d->event);
    free(d);
}

static void
nkp_d3d12_resize(struct nkp_d3d12 *d, int width, int height)
{
    D3D12_RESOURCE_DESC form;
    D3D12_CLEAR_VALUE clear;
    UINT i;
    if (d->back[0] && d->width == width && d->height == height) return;
    nkp_d3d12_wait_for_all(d);
    nkp_d3d12_remove_targets(d);
    d->width = width;
    d->height = height;
    NKP_COM(d->chain, ResizeBuffers, 0, (UINT)width, (UINT)height,
        DXGI_FORMAT_UNKNOWN, 0);
    for (i = 0; i < NKP_D3D12_FRAMES; ++i) {
        if (SUCCEEDED(NKP_COM(d->chain, GetBuffer, i,
            NKP_ID(nkp_iid_d3d12_resource), (void**)&d->back[i])))
            NKP_COM(d->device, CreateRenderTargetView, d->back[i], 0,
                nkp_d3d12_slot(d->targets, d->target_step, i));
    }
    form = nkp_d3d12_describe_texture(width, height, 1,
        DXGI_FORMAT_D24_UNORM_S8_UINT,
        D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
    memset(&clear, 0, sizeof(clear)); /* the usual one, it is the fastest */
    clear.Format = form.Format;
    clear.DepthStencil.Depth = 1;
    d->depth = nkp_d3d12_new_resource(d, &form, D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_STATE_DEPTH_WRITE, &clear);
    if (d->depth) NKP_COM(d->device, CreateDepthStencilView, d->depth, 0,
        nkp_d3d12_slot(d->depths, 0, 0));
}

/* Draws to all of a target from now on. */
static void
nkp_d3d12_use(ID3D12GraphicsCommandList *list,
    D3D12_CPU_DESCRIPTOR_HANDLE target, const D3D12_CPU_DESCRIPTOR_HANDLE *depth,
    int width, int height)
{
    D3D12_VIEWPORT all;
    D3D12_RECT box;
    memset(&all, 0, sizeof(all));
    all.Width = (float)width;
    all.Height = (float)height;
    all.MaxDepth = 1;
    box.left = box.top = 0;
    box.right = width;
    box.bottom = height;
    NKP_COM(list, OMSetRenderTargets, 1, &target, FALSE, depth);
    NKP_COM(list, RSSetViewports, 1, &all);
    NKP_COM(list, RSSetScissorRects, 1, &box);
}

static void
nkp_d3d12_begin(struct nkp_card *card, int width, int height)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    D3D12_CPU_DESCRIPTOR_HANDLE depth;
    if (d->is_open) NKP_COM0(d->list, Close); /* the last one was not ended */
    d->is_open = 0;
    nkp_d3d12_resize(d, width, height);
    d->frame = (int)NKP_COM0(d->chain, GetCurrentBackBufferIndex);
    if (!d->back[d->frame]) return;
    nkp_d3d12_wait(d, d->frames[d->frame].done);
    nkp_d3d12_reopen(d->list, d->frames[d->frame].allocator);
    nkp_d3d12_change(d->list, d->back[d->frame], D3D12_RESOURCE_STATE_PRESENT,
        D3D12_RESOURCE_STATE_RENDER_TARGET);
    depth = nkp_d3d12_slot(d->depths, 0, 0);
    nkp_d3d12_use(d->list, nkp_d3d12_slot(d->targets, d->target_step,
        (UINT)d->frame), d->depth ? &depth : 0, width, height);
    d->is_open = 1;
}

static void
nkp_d3d12_show(struct nkp_card *card)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)card;
    if (!d->is_open) return;
    d->is_open = 0;
    nkp_d3d12_change(d->list, d->back[d->frame],
        D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    nkp_d3d12_send(d, d->list);
    /* nk_system_end_frame() waits by itself */
    NKP_COM(d->chain, Present, 0, 0);
    d->frames[d->frame].done = nkp_d3d12_mark(d);
}
