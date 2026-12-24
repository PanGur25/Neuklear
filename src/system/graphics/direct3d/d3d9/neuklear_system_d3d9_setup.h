/*
 * neuklear_system_d3d9_setup.h - device, shaders and states of Direct3D 9.
 * neuklear_system_d3d9.h includes this file itself, it is not meant to be
 * included by programs.
 */

static void
nkp_d3d9_close(struct nkp_card *card)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    nkp_stop_card(card);
    NKP_RELEASE(d->state);
    NKP_RELEASE(d->picture);
    NKP_RELEASE(d->copy);
    NKP_RELEASE(d->corners);
    NKP_RELEASE(d->source);
    NKP_RELEASE(d->order);
    NKP_RELEASE(d->pixels[0]);
    NKP_RELEASE(d->pixels[1]);
    NKP_RELEASE(d->vertices);
    NKP_RELEASE(d->layout);
    NKP_RELEASE(d->device);
    NKP_RELEASE(d->system);
    free(d);
}

static int
nkp_d3d9_add_shaders(struct nkp_d3d9 *d)
{
    static const D3DVERTEXELEMENT9 layout[] = {
        {0, NK_OFFSETOF(struct nkp_vertex, at), D3DDECLTYPE_FLOAT2,
            D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
        {0, NK_OFFSETOF(struct nkp_vertex, uv), D3DDECLTYPE_FLOAT2,
            D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
        {0, NK_OFFSETOF(struct nkp_vertex, color), D3DDECLTYPE_UBYTE4N,
            D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
        D3DDECL_END()
    };
    return SUCCEEDED(NKP_COM(d->device, CreateVertexDeclaration, layout,
            &d->layout)) &&
        SUCCEEDED(NKP_COM(d->device, CreateVertexShader, nkp_d3d9_vertices,
            &d->vertices)) &&
        SUCCEEDED(NKP_COM(d->device, CreatePixelShader, nkp_d3d9_pixels,
            &d->pixels[0])) &&
        SUCCEEDED(NKP_COM(d->device, CreatePixelShader,
            nkp_d3d9_straight_pixels, &d->pixels[1]));
}

static int
nkp_d3d9_add_device(struct nkp_d3d9 *d, HWND window)
{
    typedef HRESULT (WINAPI *create_type)(UINT, IDirect3D9Ex**);
    const DWORD common = D3DCREATE_FPU_PRESERVE | D3DCREATE_NOWINDOWCHANGES;
    create_type create = (create_type)nkp_d3d_function("d3d9.dll",
        "Direct3DCreate9Ex");
    if (!create || FAILED(create(D3D_SDK_VERSION, &d->system))) return 0;
    d->form.BackBufferFormat = D3DFMT_X8R8G8B8;
    d->form.BackBufferCount = 1;
    d->form.SwapEffect = D3DSWAPEFFECT_DISCARD;
    d->form.hDeviceWindow = window;
    d->form.Windowed = TRUE;
    d->form.EnableAutoDepthStencil = TRUE;
    d->form.AutoDepthStencilFormat = D3DFMT_D24S8;
    /* nk_system_end_frame() waits by itself */
    d->form.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    return SUCCEEDED(NKP_COM(d->system, CreateDeviceEx, D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL, window, common | D3DCREATE_HARDWARE_VERTEXPROCESSING,
            &d->form, 0, &d->device)) ||
        SUCCEEDED(NKP_COM(d->system, CreateDeviceEx, D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL, window, common | D3DCREATE_SOFTWARE_VERTEXPROCESSING,
            &d->form, 0, &d->device));
}
