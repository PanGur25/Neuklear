/*
 * neuklear_system_d3d12_basics.h - waiting, buffers and descriptors with Direct3D
 * 12. neuklear_system_d3d12.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* ---------------------------------------------------------------- waiting */

static void
nkp_d3d12_wait(struct nkp_d3d12 *d, UINT64 number)
{
    if (NKP_COM0(d->fence, GetCompletedValue) >= number) return;
    if (SUCCEEDED(NKP_COM(d->fence, SetEventOnCompletion, number, d->event)))
        WaitForSingleObject(d->event, INFINITE);
}

/* The number that the fence shows after everything sent until now. */
static UINT64
nkp_d3d12_mark(struct nkp_d3d12 *d)
{
    NKP_COM(d->queue, Signal, d->fence, ++d->last);
    return d->last;
}

static void
nkp_d3d12_wait_for_all(struct nkp_d3d12 *d)
{
    if (d->queue && d->fence) nkp_d3d12_wait(d, nkp_d3d12_mark(d));
}

/* Closes a list and gives it to the card. */
static void
nkp_d3d12_send(struct nkp_d3d12 *d, ID3D12GraphicsCommandList *list)
{
    ID3D12CommandList *one = (ID3D12CommandList*)list;
    if (SUCCEEDED(NKP_COM0(list, Close)))
        NKP_COM(d->queue, ExecuteCommandLists, 1, &one);
}

/* The commands in the allocator have to be done. */
static void
nkp_d3d12_reopen(ID3D12GraphicsCommandList *list,
    ID3D12CommandAllocator *allocator)
{
    NKP_COM0(allocator, Reset);
    NKP_COM(list, Reset, allocator, 0);
}

static void
nkp_d3d12_change(ID3D12GraphicsCommandList *list, ID3D12Resource *resource,
    D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to)
{
    D3D12_RESOURCE_BARRIER change;
    memset(&change, 0, sizeof(change));
    change.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    change.Transition.pResource = resource;
    change.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    change.Transition.StateBefore = from;
    change.Transition.StateAfter = to;
    NKP_COM(list, ResourceBarrier, 1, &change);
}

/* -------------------------------------------------------------- resources */

static ID3D12Resource*
nkp_d3d12_new_resource(struct nkp_d3d12 *d, const D3D12_RESOURCE_DESC *form,
    D3D12_HEAP_TYPE kind, D3D12_RESOURCE_STATES state,
    const D3D12_CLEAR_VALUE *clear)
{
    D3D12_HEAP_PROPERTIES heap;
    ID3D12Resource *resource = 0;
    memset(&heap, 0, sizeof(heap));
    heap.Type = kind;
    heap.CreationNodeMask = heap.VisibleNodeMask = 1;
    NKP_COM(d->device, CreateCommittedResource, &heap, D3D12_HEAP_FLAG_NONE,
        form, state, clear, NKP_ID(nkp_iid_d3d12_resource), (void**)&resource);
    return resource;
}

static D3D12_RESOURCE_DESC
nkp_d3d12_describe_texture(int width, int height, int levels,
    DXGI_FORMAT format, D3D12_RESOURCE_FLAGS flags)
{
    D3D12_RESOURCE_DESC form;
    memset(&form, 0, sizeof(form));
    form.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    form.Width = (UINT64)width;
    form.Height = (UINT)height;
    form.DepthOrArraySize = 1;
    form.MipLevels = (UINT16)levels;
    form.Format = format;
    form.SampleDesc.Count = 1;
    form.Flags = flags;
    return form;
}

static void
nkp_d3d12_remove_buffer(struct nkp_d3d12_buffer *b)
{
    NKP_RELEASE(b->resource); /* this unmaps it too */
    b->at = 0;
}

/* Makes sure that there is room. What was in the buffer is lost, and the card
 * must not use it any more. */
static int
nkp_d3d12_make_room(struct nkp_d3d12 *d, struct nkp_d3d12_buffer *b,
    nk_size needed, int is_to_read)
{
    D3D12_RESOURCE_DESC form;
    if (b->at && b->room >= needed) return 1;
    nkp_d3d12_remove_buffer(b);
    b->room = nkp_d3d_room(b->room, needed);
    memset(&form, 0, sizeof(form));
    form.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    form.Width = b->room;
    form.Height = 1;
    form.DepthOrArraySize = form.MipLevels = 1;
    form.SampleDesc.Count = 1;
    form.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    b->resource = nkp_d3d12_new_resource(d, &form, is_to_read ?
        D3D12_HEAP_TYPE_READBACK : D3D12_HEAP_TYPE_UPLOAD, is_to_read ?
        D3D12_RESOURCE_STATE_COPY_DEST : D3D12_RESOURCE_STATE_GENERIC_READ, 0);
    return b->resource &&
        SUCCEEDED(NKP_COM(b->resource, Map, 0, 0, &b->at)) && b->at;
}

/* ------------------------------------------------------------ descriptors */

/* In C++ Visual C++ returns the start of a heap, otherwise it is written to an
 * address. C needs a Windows SDK of 2021 or newer, older ones have it wrong. */
#if defined(__cplusplus) && defined(_MSC_VER)
#define NKP_HEAP_START(heap, method, result) (*(result) = (heap)->method())
#elif defined(__cplusplus)
#define NKP_HEAP_START(heap, method, result) (heap)->method(result)
#else
#define NKP_HEAP_START(heap, method, result) \
    (heap)->lpVtbl->method(heap, result)
#endif

static D3D12_CPU_DESCRIPTOR_HANDLE
nkp_d3d12_slot(ID3D12DescriptorHeap *heap, UINT step, UINT index)
{
    D3D12_CPU_DESCRIPTOR_HANDLE place;
    NKP_HEAP_START(heap, GetCPUDescriptorHandleForHeapStart, &place);
    place.ptr += (SIZE_T)step * index;
    return place;
}

/* The same place as the card sees it. */
static D3D12_GPU_DESCRIPTOR_HANDLE
nkp_d3d12_card_slot(ID3D12DescriptorHeap *heap, UINT step, UINT index)
{
    D3D12_GPU_DESCRIPTOR_HANDLE place;
    NKP_HEAP_START(heap, GetGPUDescriptorHandleForHeapStart, &place);
    place.ptr += (UINT64)step * index;
    return place;
}
