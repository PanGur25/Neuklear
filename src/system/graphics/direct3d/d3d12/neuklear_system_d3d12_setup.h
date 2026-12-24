/*
 * neuklear_system_d3d12_setup.h - device, lists and shaders of Direct3D 12.
 * neuklear_system_d3d12.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* ----------------------------------------------------------------- device */

static int
nkp_d3d12_add_device(struct nkp_d3d12 *d)
{
    typedef HRESULT (WINAPI *factory_type)(UINT, REFIID, void**);
    factory_type create_factory = (factory_type)nkp_d3d_function("dxgi.dll",
        "CreateDXGIFactory2");
    PFN_D3D12_CREATE_DEVICE create = (PFN_D3D12_CREATE_DEVICE)
        nkp_d3d_function("d3d12.dll", "D3D12CreateDevice");
    D3D12_COMMAND_QUEUE_DESC queue;
    IDXGIAdapter *processor = 0;
#ifdef NK_SYSTEM_D3D_DEBUG
    PFN_D3D12_GET_DEBUG_INTERFACE get_debug = (PFN_D3D12_GET_DEBUG_INTERFACE)
        nkp_d3d_function("d3d12.dll", "D3D12GetDebugInterface");
    ID3D12Debug *debug = 0;
    if (get_debug && SUCCEEDED(get_debug(NKP_ID(nkp_iid_d3d12_debug),
        (void**)&debug))) NKP_COM0(debug, EnableDebugLayer);
    NKP_RELEASE(debug);
#endif
    if (!create || !create_factory || FAILED(create_factory(0,
        NKP_ID(nkp_iid_dxgi_factory4), (void**)&d->factory))) return 0;
    if (FAILED(create(0, D3D_FEATURE_LEVEL_11_0, NKP_ID(nkp_iid_d3d12_device),
        (void**)&d->device))) {
        /* no such card: the processor in its place */
        if (SUCCEEDED(NKP_COM(d->factory, EnumWarpAdapter,
            NKP_ID(nkp_iid_dxgi_adapter), (void**)&processor)))
            create((IUnknown*)processor, D3D_FEATURE_LEVEL_11_0,
                NKP_ID(nkp_iid_d3d12_device), (void**)&d->device);
        NKP_RELEASE(processor);
        if (!d->device) return 0;
    }
    memset(&queue, 0, sizeof(queue));
    queue.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    d->event = CreateEventW(0, FALSE, FALSE, 0);
    return d->event &&
        SUCCEEDED(NKP_COM(d->device, CreateCommandQueue, &queue,
            NKP_ID(nkp_iid_d3d12_queue), (void**)&d->queue)) &&
        SUCCEEDED(NKP_COM(d->device, CreateFence, 0, D3D12_FENCE_FLAG_NONE,
            NKP_ID(nkp_iid_d3d12_fence), (void**)&d->fence));
}

static int
nkp_d3d12_add_chain(struct nkp_d3d12 *d, HWND window)
{
    DXGI_SWAP_CHAIN_DESC1 form;
    IDXGISwapChain1 *chain = 0;
    int ok;
    memset(&form, 0, sizeof(form));
    form.Format = NKP_D3D12_FORMAT;
    form.SampleDesc.Count = 1;
    form.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    form.BufferCount = NKP_D3D12_FRAMES;
    form.Scaling = DXGI_SCALING_NONE; /* no stretching while resizing */
    form.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ok = SUCCEEDED(NKP_COM(d->factory, CreateSwapChainForHwnd,
            (IUnknown*)d->queue, window, &form, 0, 0, &chain)) &&
        SUCCEEDED(NKP_COM(chain, QueryInterface,
            NKP_ID(nkp_iid_dxgi_chain3), (void**)&d->chain));
    NKP_RELEASE(chain);
    /* the window belongs to neuklear_system.h: no full screen by a key */
    if (ok) NKP_COM(d->factory, MakeWindowAssociation, window,
        DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);
    return ok;
}

/* ------------------------------------------------------------------ lists */

static ID3D12CommandAllocator*
nkp_d3d12_new_allocator(struct nkp_d3d12 *d)
{
    ID3D12CommandAllocator *allocator = 0;
    NKP_COM(d->device, CreateCommandAllocator, D3D12_COMMAND_LIST_TYPE_DIRECT,
        NKP_ID(nkp_iid_d3d12_allocator), (void**)&allocator);
    return allocator;
}

/* A new list is open, ours are closed until they are needed. */
static ID3D12GraphicsCommandList*
nkp_d3d12_new_list(struct nkp_d3d12 *d, ID3D12CommandAllocator *allocator)
{
    ID3D12GraphicsCommandList *list = 0;
    if (allocator && SUCCEEDED(NKP_COM(d->device, CreateCommandList, 0,
        D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, 0,
        NKP_ID(nkp_iid_d3d12_list), (void**)&list))) NKP_COM0(list, Close);
    return list;
}

static int
nkp_d3d12_add_lists(struct nkp_d3d12 *d)
{
    int i;
    for (i = 0; i < NKP_D3D12_FRAMES; ++i) {
        d->frames[i].allocator = nkp_d3d12_new_allocator(d);
        if (!d->frames[i].allocator) return 0;
    }
    d->aside.allocator = nkp_d3d12_new_allocator(d);
    d->upload_allocator = nkp_d3d12_new_allocator(d);
    d->list = nkp_d3d12_new_list(d, d->frames[0].allocator);
    d->aside_list = nkp_d3d12_new_list(d, d->aside.allocator);
    d->upload_list = nkp_d3d12_new_list(d, d->upload_allocator);
    return d->list && d->aside_list && d->upload_list;
}

static ID3D12DescriptorHeap*
nkp_d3d12_new_heap(struct nkp_d3d12 *d, D3D12_DESCRIPTOR_HEAP_TYPE kind,
    UINT count, D3D12_DESCRIPTOR_HEAP_FLAGS flags)
{
    D3D12_DESCRIPTOR_HEAP_DESC form;
    ID3D12DescriptorHeap *heap = 0;
    memset(&form, 0, sizeof(form));
    form.Type = kind;
    form.NumDescriptors = count;
    form.Flags = flags;
    NKP_COM(d->device, CreateDescriptorHeap, &form, NKP_ID(nkp_iid_d3d12_heap),
        (void**)&heap);
    return heap;
}

/* The targets are those of the frames and then the picture. The textures of a
 * view have a part of their own for every place. */
static int
nkp_d3d12_add_heaps(struct nkp_d3d12 *d)
{
    d->targets = nkp_d3d12_new_heap(d, D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
        NKP_D3D12_FRAMES + 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE);
    d->depths = nkp_d3d12_new_heap(d, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1,
        D3D12_DESCRIPTOR_HEAP_FLAG_NONE);
    d->views = nkp_d3d12_new_heap(d, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
        (NKP_D3D12_FRAMES + 1) * NKP_D3D12_TEXTURES,
        D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
    d->target_step = NKP_COM(d->device, GetDescriptorHandleIncrementSize,
        D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    d->view_step = NKP_COM(d->device, GetDescriptorHandleIncrementSize,
        D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    return d->targets && d->depths && d->views;
}

static int
nkp_d3d12_add_samplers(struct nkp_d3d12 *d)
{
    D3D12_SAMPLER_DESC sampler;
    d->samplers = nkp_d3d12_new_heap(d, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 2,
        D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
    if (!d->samplers) return 0;
    d->sampler_step = NKP_COM(d->device, GetDescriptorHandleIncrementSize,
        D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    memset(&sampler, 0, sizeof(sampler));
    sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW =
        D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    NKP_COM(d->device, CreateSampler, &sampler,
        nkp_d3d12_slot(d->samplers, d->sampler_step, 0));
    sampler.Filter = D3D12_FILTER_MIN_LINEAR_MAG_POINT_MIP_LINEAR;
    NKP_COM(d->device, CreateSampler, &sampler,
        nkp_d3d12_slot(d->samplers, d->sampler_step, 1));
    return 1;
}

/* ---------------------------------------------------------------- shaders */

/* What the shaders get: four numbers for the place, one texture and how it is
 * read. */
static int
nkp_d3d12_add_root(struct nkp_d3d12 *d)
{
    PFN_D3D12_SERIALIZE_ROOT_SIGNATURE serialize =
        (PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)nkp_d3d_function("d3d12.dll",
        "D3D12SerializeRootSignature");
    D3D12_DESCRIPTOR_RANGE texture, sampler;
    D3D12_ROOT_PARAMETER parts[3];
    D3D12_ROOT_SIGNATURE_DESC form;
    ID3DBlob *data = 0;
    int ok;
    memset(&texture, 0, sizeof(texture));
    texture.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    texture.NumDescriptors = 1;
    sampler = texture;
    sampler.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
    memset(parts, 0, sizeof(parts));
    parts[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    parts[0].Constants.Num32BitValues = 4;
    parts[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    parts[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parts[1].DescriptorTable.NumDescriptorRanges = 1;
    parts[1].DescriptorTable.pDescriptorRanges = &texture;
    parts[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    parts[2] = parts[1];
    parts[2].DescriptorTable.pDescriptorRanges = &sampler;
    memset(&form, 0, sizeof(form));
    form.NumParameters = 3;
    form.pParameters = parts;
    form.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ok = serialize && SUCCEEDED(serialize(&form, D3D_ROOT_SIGNATURE_VERSION_1,
            &data, 0)) &&
        SUCCEEDED(NKP_COM(d->device, CreateRootSignature, 0,
            NKP_COM0(data, GetBufferPointer), NKP_COM0(data, GetBufferSize),
            NKP_ID(nkp_iid_d3d12_root), (void**)&d->root));
    NKP_RELEASE(data);
    return ok;
}

static int
nkp_d3d12_add_pipelines(struct nkp_d3d12 *d)
{
    static const D3D12_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
            NK_OFFSETOF(struct nkp_vertex, at),
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
            NK_OFFSETOF(struct nkp_vertex, uv),
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0,
            NK_OFFSETOF(struct nkp_vertex, color),
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}
    };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC form;
    D3D12_RENDER_TARGET_BLEND_DESC *b = &form.BlendState.RenderTarget[0];
    int i, straight;
    memset(&form, 0, sizeof(form));
    form.pRootSignature = d->root;
    form.VS.pShaderBytecode = nkp_d3d_vertices;
    form.VS.BytecodeLength = sizeof(nkp_d3d_vertices);
    b->BlendEnable = TRUE;
    b->SrcBlend = b->SrcBlendAlpha = D3D12_BLEND_ONE;
    b->DestBlend = b->DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
    b->BlendOp = b->BlendOpAlpha = D3D12_BLEND_OP_ADD;
    b->LogicOp = D3D12_LOGIC_OP_NOOP;
    b->RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    form.SampleMask = 0xFFFFFFFFu;
    form.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    form.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    form.RasterizerState.DepthClipEnable = TRUE;
    form.InputLayout.pInputElementDescs = layout;
    form.InputLayout.NumElements = 3;
    form.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    form.NumRenderTargets = 1;
    form.SampleDesc.Count = 1;
    for (i = 0; i < 2; ++i) for (straight = 0; straight < 2; ++straight) {
        form.RTVFormats[0] = i ? NKP_D3D12_PICTURE_FORMAT : NKP_D3D12_FORMAT;
        if (straight) {
            form.PS.pShaderBytecode = nkp_d3d_straight_pixels;
            form.PS.BytecodeLength = sizeof(nkp_d3d_straight_pixels);
        } else {
            form.PS.pShaderBytecode = nkp_d3d_pixels;
            form.PS.BytecodeLength = sizeof(nkp_d3d_pixels);
        }
        if (FAILED(NKP_COM(d->device, CreateGraphicsPipelineState, &form,
            NKP_ID(nkp_iid_d3d12_pipeline),
            (void**)&d->pipelines[i][straight]))) return 0;
    }
    return 1;
}
