/*
 * neuklear_system_d3d11.h - Direct3D 11 behind a window. neuklear_system_d3d.h
 * includes this file itself, it is not meant to be included by programs.
 */

struct nkp_d3d11 {
    struct nkp_card card;
    ID3D11Device *device;
    ID3D11DeviceContext *context;
    ID3D11DeviceContext1 *states; /* the same context, for changing states */
    IDXGISwapChain *chain;
    ID3D11RenderTargetView *target;
    ID3D11Texture2D *depth_texture;
    ID3D11DepthStencilView *depth;
    int width, height; /* of the two */

    ID3DDeviceContextState *own_state;
    ID3D11InputLayout *layout;
    ID3D11VertexShader *vertices;
    ID3D11PixelShader *pixels[2]; /* the second for straight colours */
    ID3D11SamplerState *samplers[2]; /* the second for sharp pictures */
    ID3D11BlendState *blending;
    ID3D11RasterizerState *raster;
    ID3D11DepthStencilState *no_depth;
    ID3D11Buffer *place, *corners, *order;
    UINT corners_room, order_room;

    /* a view that goes into memory: drawn into one, copied into the other */
    ID3D11Texture2D *picture, *copy;
    ID3D11RenderTargetView *picture_target;
    int picture_width, picture_height;

    ID3DDeviceContextState *old_state; /* of the program, during a view */
    struct nkp_view view;
};

/* They are in dxguid.lib too, but nothing has to be linked. */
static const GUID nkp_iid_d3d11_device =
    {0xdb6f6ddb,0xac77,0x4e88,{0x82,0x53,0x81,0x9d,0xf9,0xbb,0xf1,0x40}};
static const GUID nkp_iid_d3d11_device1 =
    {0xa04bfb29,0x08ef,0x43d6,{0xa4,0x9c,0xa9,0xbd,0xbd,0xcb,0xe6,0x86}};
static const GUID nkp_iid_d3d11_context1 =
    {0xbb2c6faa,0xb5fb,0x4082,{0x8e,0x6b,0x38,0x8b,0x8c,0xfa,0x90,0xe1}};
static const GUID nkp_iid_d3d11_texture =
    {0x6f15aaf2,0xd208,0x4e89,{0x9a,0xb4,0x48,0x95,0x35,0xd3,0x4f,0x9c}};
static const GUID nkp_iid_dxgi_device =
    {0x54ec77fa,0x1377,0x44e6,{0x8c,0x32,0x88,0xfd,0x5f,0x44,0xc8,0x4c}};
static const GUID nkp_iid_dxgi_factory =
    {0x7b7166ec,0x21c7,0x44ae,{0xb2,0x1a,0xc9,0xae,0x32,0x1a,0xe3,0x69}};

#include "neuklear_system_d3d11_setup.h"
#include "neuklear_system_d3d11_textures.h"

/* -------------------------------------------------------------------- frame */

static ID3D11Texture2D*
nkp_d3d11_new_texture(struct nkp_d3d11 *d, int width, int height,
    DXGI_FORMAT format, D3D11_USAGE usage, UINT purpose, UINT access)
{
    D3D11_TEXTURE2D_DESC form;
    ID3D11Texture2D *texture = 0;
    memset(&form, 0, sizeof(form));
    form.Width = (UINT)width;
    form.Height = (UINT)height;
    form.MipLevels = form.ArraySize = form.SampleDesc.Count = 1;
    form.Format = format;
    form.Usage = usage;
    form.BindFlags = purpose;
    form.CPUAccessFlags = access;
    NKP_COM(d->device, CreateTexture2D, &form, 0, &texture);
    return texture;
}

static void
nkp_d3d11_resize(struct nkp_d3d11 *d, int width, int height)
{
    ID3D11Texture2D *back = 0;
    if (d->target && d->width == width && d->height == height) return;
    /* nobody may hold the old one, the context included */
    NKP_COM(d->context, OMSetRenderTargets, 0, 0, 0);
    nkp_d3d11_remove_target(d);
    NKP_COM0(d->context, Flush);
    NKP_COM(d->chain, ResizeBuffers, 0, (UINT)width, (UINT)height,
        DXGI_FORMAT_UNKNOWN, 0);
    if (SUCCEEDED(NKP_COM(d->chain, GetBuffer, 0,
        NKP_ID(nkp_iid_d3d11_texture), (void**)&back)))
        NKP_COM(d->device, CreateRenderTargetView, (ID3D11Resource*)back, 0,
            &d->target);
    NKP_RELEASE(back);
    d->depth_texture = nkp_d3d11_new_texture(d, width, height,
        DXGI_FORMAT_D24_UNORM_S8_UINT, D3D11_USAGE_DEFAULT,
        D3D11_BIND_DEPTH_STENCIL, 0);
    if (d->depth_texture) NKP_COM(d->device, CreateDepthStencilView,
        (ID3D11Resource*)d->depth_texture, 0, &d->depth);
    d->width = width;
    d->height = height;
}

/* Draws to all of a target from now on. */
static void
nkp_d3d11_use(struct nkp_d3d11 *d, ID3D11RenderTargetView *target,
    ID3D11DepthStencilView *depth, int width, int height)
{
    D3D11_VIEWPORT all;
    memset(&all, 0, sizeof(all));
    all.Width = (float)width;
    all.Height = (float)height;
    all.MaxDepth = 1;
    NKP_COM(d->context, OMSetRenderTargets, 1, &target, depth);
    NKP_COM(d->context, RSSetViewports, 1, &all);
}

static void
nkp_d3d11_begin(struct nkp_card *card, int width, int height)
{
    struct nkp_d3d11 *d = (struct nkp_d3d11*)card;
    nkp_d3d11_resize(d, width, height);
    nkp_d3d11_use(d, d->target, d->depth, width, height);
}

static void
nkp_d3d11_show(struct nkp_card *card)
{
    /* nk_system_end_frame() waits by itself */
    NKP_COM(((struct nkp_d3d11*)card)->chain, Present, 0, 0);
}

#include "neuklear_system_d3d11_draw.h"

/* --------------------------------------------------------------------- open */
static const struct nkp_card_calls nkp_d3d11_calls = {
    nkp_d3d11_close,
    nkp_d3d11_begin,
    nkp_d3d11_show,
    nkp_d3d11_add_texture,
    nkp_d3d11_update_texture,
    nkp_d3d11_remove_texture,
    nkp_d3d11_find_texture,
    nkp_d3d11_start_view,
    nkp_d3d11_draw,
    nkp_d3d11_end_view
};

static struct nkp_card*
nkp_d3d11_open(HWND window)
{
    struct nkp_d3d11 *d = (struct nkp_d3d11*)calloc(1, sizeof(*d));
    if (!d) return 0;
    d->card.call = &nkp_d3d11_calls;
    nkp_start_card(&d->card);
    if (nkp_d3d11_add_device(d) && nkp_d3d11_add_chain(d, window) &&
        nkp_d3d11_add_shaders(d) && nkp_d3d11_add_states(d)) return &d->card;
    nkp_d3d11_close(&d->card);
    return 0;
}

NK_API int
nk_system_get_d3d11(struct nk_system *p, struct nk_system_d3d11 *info)
{
    struct nkp_d3d11 *d = (struct nkp_d3d11*)nkp_get_card(p);
    memset(info, 0, sizeof(*info));
    if (!d || d->card.call != &nkp_d3d11_calls) return 0;
    info->device = d->device;
    info->context = d->context;
    info->target = d->target;
    info->depth = d->depth;
    info->width = d->width;
    info->height = d->height;
    return 1;
}
