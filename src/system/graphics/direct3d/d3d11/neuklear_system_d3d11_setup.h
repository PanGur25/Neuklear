/*
 * neuklear_system_d3d11_setup.h - device, shaders and states of Direct3D 11.
 * neuklear_system_d3d11.h includes this file itself, it is not meant to be
 * included by programs.
 */

static void
nkp_d3d11_remove_target(struct nkp_d3d11 *d)
{
    NKP_RELEASE(d->target);
    NKP_RELEASE(d->depth);
    NKP_RELEASE(d->depth_texture);
}

static void
nkp_d3d11_remove_picture(struct nkp_d3d11 *d)
{
    NKP_RELEASE(d->picture_target);
    NKP_RELEASE(d->picture);
    NKP_RELEASE(d->copy);
}

static void
nkp_d3d11_close(struct nkp_card *card)
{
    struct nkp_d3d11 *d = (struct nkp_d3d11*)card;
    nkp_stop_card(card);
    if (d->context) NKP_COM0(d->context, ClearState);
    nkp_d3d11_remove_target(d);
    nkp_d3d11_remove_picture(d);
    NKP_RELEASE(d->place);
    NKP_RELEASE(d->corners);
    NKP_RELEASE(d->order);
    NKP_RELEASE(d->no_depth);
    NKP_RELEASE(d->raster);
    NKP_RELEASE(d->blending);
    NKP_RELEASE(d->samplers[0]);
    NKP_RELEASE(d->samplers[1]);
    NKP_RELEASE(d->pixels[0]);
    NKP_RELEASE(d->pixels[1]);
    NKP_RELEASE(d->vertices);
    NKP_RELEASE(d->layout);
    NKP_RELEASE(d->own_state);
    NKP_RELEASE(d->chain);
    NKP_RELEASE(d->states);
    NKP_RELEASE(d->context);
    NKP_RELEASE(d->device);
    free(d);
}

static int
nkp_d3d11_add_device(struct nkp_d3d11 *d)
{
    static const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    /* a card, or if there is none the processor in its place */
    static const D3D_DRIVER_TYPE kinds[] = {D3D_DRIVER_TYPE_HARDWARE,
        D3D_DRIVER_TYPE_WARP};
    PFN_D3D11_CREATE_DEVICE create = (PFN_D3D11_CREATE_DEVICE)
        nkp_d3d_function("d3d11.dll", "D3D11CreateDevice");
    ID3D11Device1 *newer = 0;
    D3D_FEATURE_LEVEL level, got;
    int i, ok;
    UINT flags = 0;
#ifdef NK_SYSTEM_D3D_DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    for (i = 0; create && i < 2 && !d->device; ++i)
        create(0, kinds[i], 0, flags, levels, 3, D3D11_SDK_VERSION, &d->device,
            &level, &d->context);
    if (!d->device) return 0;
    if (FAILED(NKP_COM(d->device, QueryInterface,
        NKP_ID(nkp_iid_d3d11_device1), (void**)&newer))) return 0;
    ok = SUCCEEDED(NKP_COM(d->context, QueryInterface,
            NKP_ID(nkp_iid_d3d11_context1), (void**)&d->states)) &&
        SUCCEEDED(NKP_COM(newer, CreateDeviceContextState, 0, &level, 1,
            D3D11_SDK_VERSION, NKP_ID(nkp_iid_d3d11_device), &got,
            &d->own_state));
    NKP_RELEASE(newer);
    return ok;
}

static int
nkp_d3d11_add_chain(struct nkp_d3d11 *d, HWND window)
{
    DXGI_SWAP_CHAIN_DESC form;
    IDXGIDevice *device = 0;
    IDXGIAdapter *adapter = 0;
    IDXGIFactory *factory = 0;
    int ok;
    memset(&form, 0, sizeof(form));
    form.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    form.SampleDesc.Count = 1;
    form.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    form.BufferCount = 1;
    form.OutputWindow = window;
    form.Windowed = TRUE;
    form.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    ok = SUCCEEDED(NKP_COM(d->device, QueryInterface,
            NKP_ID(nkp_iid_dxgi_device), (void**)&device)) &&
        SUCCEEDED(NKP_COM(device, GetAdapter, &adapter)) &&
        SUCCEEDED(NKP_COM(adapter, GetParent, NKP_ID(nkp_iid_dxgi_factory),
            (void**)&factory)) &&
        SUCCEEDED(NKP_COM(factory, CreateSwapChain, (IUnknown*)d->device,
            &form, &d->chain));
    /* the window belongs to neuklear_system.h: no full screen by a key */
    if (ok) NKP_COM(factory, MakeWindowAssociation, window,
        DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);
    NKP_RELEASE(factory);
    NKP_RELEASE(adapter);
    NKP_RELEASE(device);
    return ok;
}

static int
nkp_d3d11_add_shaders(struct nkp_d3d11 *d)
{
    static const D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
            NK_OFFSETOF(struct nkp_vertex, at),
            D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
            NK_OFFSETOF(struct nkp_vertex, uv),
            D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0,
            NK_OFFSETOF(struct nkp_vertex, color),
            D3D11_INPUT_PER_VERTEX_DATA, 0}
    };
    return SUCCEEDED(NKP_COM(d->device, CreateVertexShader, nkp_d3d_vertices,
            sizeof(nkp_d3d_vertices), 0, &d->vertices)) &&
        SUCCEEDED(NKP_COM(d->device, CreateInputLayout, layout, 3,
            nkp_d3d_vertices, sizeof(nkp_d3d_vertices), &d->layout)) &&
        SUCCEEDED(NKP_COM(d->device, CreatePixelShader, nkp_d3d_pixels,
            sizeof(nkp_d3d_pixels), 0, &d->pixels[0])) &&
        SUCCEEDED(NKP_COM(d->device, CreatePixelShader,
            nkp_d3d_straight_pixels, sizeof(nkp_d3d_straight_pixels), 0,
            &d->pixels[1]));
}

/* A buffer that is filled anew for every view. */
static ID3D11Buffer*
nkp_d3d11_add_buffer(struct nkp_d3d11 *d, UINT size, UINT purpose)
{
    D3D11_BUFFER_DESC form;
    ID3D11Buffer *buffer = 0;
    memset(&form, 0, sizeof(form));
    form.ByteWidth = size;
    form.Usage = D3D11_USAGE_DYNAMIC;
    form.BindFlags = purpose;
    form.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    NKP_COM(d->device, CreateBuffer, &form, 0, &buffer);
    return buffer;
}

static int
nkp_d3d11_add_states(struct nkp_d3d11 *d)
{
    D3D11_SAMPLER_DESC sampler;
    D3D11_BLEND_DESC blending;
    D3D11_RASTERIZER_DESC raster;
    D3D11_DEPTH_STENCIL_DESC depth;
    D3D11_RENDER_TARGET_BLEND_DESC *b = &blending.RenderTarget[0];

    memset(&sampler, 0, sizeof(sampler));
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW =
        D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    memset(&blending, 0, sizeof(blending));
    b->BlendEnable = TRUE;
    b->SrcBlend = b->SrcBlendAlpha = D3D11_BLEND_ONE;
    b->DestBlend = b->DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    b->BlendOp = b->BlendOpAlpha = D3D11_BLEND_OP_ADD;
    b->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    memset(&raster, 0, sizeof(raster));
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_NONE;
    raster.ScissorEnable = TRUE;
    raster.DepthClipEnable = TRUE;
    memset(&depth, 0, sizeof(depth));
    depth.DepthFunc = D3D11_COMPARISON_ALWAYS;
    depth.FrontFace.StencilFailOp = depth.FrontFace.StencilDepthFailOp =
        depth.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    depth.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
    depth.BackFace = depth.FrontFace;

    d->place = nkp_d3d11_add_buffer(d, 16, D3D11_BIND_CONSTANT_BUFFER);
    if (FAILED(NKP_COM(d->device, CreateSamplerState, &sampler,
        &d->samplers[0]))) return 0;
    sampler.Filter = D3D11_FILTER_MIN_LINEAR_MAG_POINT_MIP_LINEAR;
    return d->place &&
        SUCCEEDED(NKP_COM(d->device, CreateSamplerState, &sampler,
            &d->samplers[1])) &&
        SUCCEEDED(NKP_COM(d->device, CreateBlendState, &blending,
            &d->blending)) &&
        SUCCEEDED(NKP_COM(d->device, CreateRasterizerState, &raster,
            &d->raster)) &&
        SUCCEEDED(NKP_COM(d->device, CreateDepthStencilState, &depth,
            &d->no_depth));
}
