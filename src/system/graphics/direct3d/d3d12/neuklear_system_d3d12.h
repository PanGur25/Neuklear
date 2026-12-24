/*
 * neuklear_system_d3d12.h - Direct3D 12 behind a window. neuklear_system_d3d.h
 * includes this file itself, it is not meant to be included by programs.
 */

#define NKP_D3D12_FRAMES 2 /* the card may still work on the last one */
#define NKP_D3D12_TEXTURES 2048 /* different ones in one view */
#define NKP_D3D12_FORMAT DXGI_FORMAT_R8G8B8A8_UNORM
#define NKP_D3D12_PICTURE_FORMAT DXGI_FORMAT_B8G8R8A8_UNORM

/* A buffer that the processor fills or reads. */
struct nkp_d3d12_buffer {
    ID3D12Resource *resource;
    void *at;
    UINT room;
};

/* Commands that are written by the processor while the card still executes the
 * ones of another place. */
struct nkp_d3d12_place {
    ID3D12CommandAllocator *allocator;
    UINT64 done; /* what the fence shows when the card has finished */
    struct nkp_d3d12_buffer corners, order;
    ID3D12Resource *textures[NKP_D3D12_TEXTURES]; /* of this view */
    UINT texture_count;
};

struct nkp_d3d12 {
    struct nkp_card card;
    ID3D12Device *device;
    ID3D12CommandQueue *queue;
    IDXGIFactory4 *factory;
    IDXGISwapChain3 *chain;
    ID3D12Fence *fence;
    UINT64 last; /* the highest number given to the fence */
    HANDLE event;

    struct nkp_d3d12_place frames[NKP_D3D12_FRAMES];
    struct nkp_d3d12_place aside; /* for views that go into memory */
    ID3D12GraphicsCommandList *list, *aside_list;
    ID3D12CommandAllocator *upload_allocator;
    ID3D12GraphicsCommandList *upload_list;
    struct nkp_d3d12_buffer upload; /* for pictures that change */
    int frame;
    int is_open; /* between nkp_d3d12_begin() and nkp_d3d12_show() */

    ID3D12DescriptorHeap *targets, *depths, *views;
    ID3D12DescriptorHeap *samplers; /* the second for sharp pictures */
    UINT target_step, view_step, sampler_step; /* from one descriptor to the next */
    ID3D12Resource *back[NKP_D3D12_FRAMES], *depth;
    int width, height;

    ID3D12RootSignature *root;
    /* first for the window, then for memory; the second of each for straight
     * colours */
    ID3D12PipelineState *pipelines[2][2];

    ID3D12Resource *picture; /* a view that goes into memory */
    int picture_width, picture_height;
    struct nkp_d3d12_buffer copy; /* and is copied from here */

    struct nkp_view view; /* the one that is drawn now */
    struct nkp_d3d12_place *place;
    ID3D12GraphicsCommandList *current;
    int is_in_memory;
};

/* They are in dxguid.lib too, but nothing has to be linked. */
static const GUID nkp_iid_d3d12_device =
    {0x189819f1,0x1db6,0x4b57,{0xbe,0x54,0x18,0x21,0x33,0x9b,0x85,0xf7}};
static const GUID nkp_iid_d3d12_queue =
    {0x0ec870a6,0x5d7e,0x4c22,{0x8c,0xfc,0x5b,0xaa,0xe0,0x76,0x16,0xed}};
static const GUID nkp_iid_d3d12_allocator =
    {0x6102dee4,0xaf59,0x4b09,{0xb9,0x99,0xb4,0x4d,0x73,0xf0,0x9b,0x24}};
static const GUID nkp_iid_d3d12_list =
    {0x5b160d0f,0xac1b,0x4185,{0x8b,0xa8,0xb3,0xae,0x42,0xa5,0xa4,0x55}};
static const GUID nkp_iid_d3d12_fence =
    {0x0a753dcf,0xc4d8,0x4b91,{0xad,0xf6,0xbe,0x5a,0x60,0xd9,0x5a,0x76}};
static const GUID nkp_iid_d3d12_heap =
    {0x8efb471d,0x616c,0x4f49,{0x90,0xf7,0x12,0x7b,0xb7,0x63,0xfa,0x51}};
static const GUID nkp_iid_d3d12_resource =
    {0x696442be,0xa72e,0x4059,{0xbc,0x79,0x5b,0x5c,0x98,0x04,0x0f,0xad}};
static const GUID nkp_iid_d3d12_root =
    {0xc54a6b66,0x72df,0x4ee8,{0x8b,0xe5,0xa9,0x46,0xa1,0x42,0x92,0x14}};
static const GUID nkp_iid_d3d12_pipeline =
    {0x765a30f3,0xf624,0x4c6f,{0xa8,0x28,0xac,0xe9,0x48,0x62,0x24,0x45}};
#ifdef NK_SYSTEM_D3D_DEBUG
static const GUID nkp_iid_d3d12_debug =
    {0x344488b7,0x6846,0x474b,{0xb9,0x89,0xf0,0x27,0x44,0x82,0x45,0xe0}};
#endif
static const GUID nkp_iid_dxgi_factory4 =
    {0x1bc6ea02,0xef36,0x464f,{0xbf,0x0c,0x21,0xca,0x39,0xe5,0x16,0x8a}};
static const GUID nkp_iid_dxgi_chain3 =
    {0x94d99bdb,0xf1f8,0x4ab0,{0xb2,0x36,0x7d,0xa0,0x17,0x0e,0xda,0xb1}};
static const GUID nkp_iid_dxgi_adapter =
    {0x2411e7e1,0x12ac,0x4ccf,{0xbd,0x14,0x97,0x98,0xe8,0x53,0x4d,0xc0}};

#include "neuklear_system_d3d12_basics.h"
#include "neuklear_system_d3d12_setup.h"
#include "neuklear_system_d3d12_frame.h"
#include "neuklear_system_d3d12_textures.h"
#include "neuklear_system_d3d12_draw.h"

/* ------------------------------------------------------------------- open */

static const struct nkp_card_calls nkp_d3d12_calls = {
    nkp_d3d12_close,
    nkp_d3d12_begin,
    nkp_d3d12_show,
    nkp_d3d12_add_texture,
    nkp_d3d12_update_texture,
    nkp_d3d12_remove_texture,
    nkp_d3d12_find_texture,
    nkp_d3d12_start_view,
    nkp_d3d12_draw,
    nkp_d3d12_end_view
};

static struct nkp_card*
nkp_d3d12_open(HWND window)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)calloc(1, sizeof(*d));
    if (!d) return 0;
    d->card.call = &nkp_d3d12_calls;
    nkp_start_card(&d->card);
    if (nkp_d3d12_add_device(d) && nkp_d3d12_add_chain(d, window) &&
        nkp_d3d12_add_lists(d) && nkp_d3d12_add_heaps(d) &&
        nkp_d3d12_add_samplers(d) && nkp_d3d12_add_root(d) && nkp_d3d12_add_pipelines(d)) return &d->card;
    nkp_d3d12_close(&d->card);
    return 0;
}

NK_API int
nk_system_get_d3d12(struct nk_system *p, struct nk_system_d3d12 *info)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)nkp_get_card(p);
    memset(info, 0, sizeof(*info));
    if (!d || d->card.call != &nkp_d3d12_calls) return 0;
    info->device = d->device;
    info->queue = d->queue;
    info->list = d->list;
    info->target_resource = d->back[d->frame];
    info->target = nkp_d3d12_slot(d->targets, d->target_step, (UINT)d->frame);
    info->depth = nkp_d3d12_slot(d->depths, 0, 0);
    info->width = d->width;
    info->height = d->height;
    info->frame = d->frame;
    return 1;
}

NK_API void
nk_system_wait_d3d12(struct nk_system *p)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)nkp_get_card(p);
    if (d && d->card.call == &nkp_d3d12_calls) nkp_d3d12_wait_for_all(d);
}
