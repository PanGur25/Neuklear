/*
 * neuklear_system_d3d_api.h - Direct3D for programs that use neuklear_system.h,
 * which includes this file itself. Each part has a switch of its own; define it
 * before neuklear_system.h is included, everywhere the same:
 *     NK_SYSTEM_D3D9, NK_SYSTEM_D3D11, NK_SYSTEM_D3D12
 * Only the headers of the Windows SDK are needed, nothing has to be linked.
 *
 * As with OpenGL: draw between nk_system_begin_frame() and
 * nk_system_end_frame(), the interface is laid over it. Here the graphics card
 * always draws the interface, so NK_INCLUDE_VERTEX_BUFFER_OUTPUT is needed.
 * There is a depth buffer with 24 bits and 8 more of stencil. The target and
 * the depth buffer are other ones after the window has changed its size, so ask
 * for them in every frame. Nothing is cleared for you.
 *
 * nk_image_ptr() with a texture of your own shows it in the interface, a view
 * of a scene for example. The texture has to live until the end of the frame.
 */

#ifdef NK_SYSTEM_D3D9
/* The device belongs to Direct3D 9Ex: it does not get lost with the window,
 * your textures stay, but D3DPOOL_MANAGED does not exist, use
 * D3DPOOL_DEFAULT. nk_system_begin_frame() has called BeginScene().
 * An image is a IDirect3DTexture9*. */
struct nk_system_d3d9 {
    IDirect3DDevice9Ex *device;
    int width, height;
};
NK_API struct nk_system *nk_system_open_d3d9(const char *title, int width,
    int height);
/* Returns 0 if the window is not one with Direct3D 9; so do the others. */
NK_API int nk_system_get_d3d9(struct nk_system *p, struct nk_system_d3d9 *d);
#endif

#ifdef NK_SYSTEM_D3D11
/* Needs Windows 8 or a Windows 7 with its platform update. At the beginning of
 * a frame target, depth and a viewport of the whole window are set, all other
 * state stays as you have left it. An image is a ID3D11ShaderResourceView*. */
struct nk_system_d3d11 {
    ID3D11Device *device;
    ID3D11DeviceContext *context;
    ID3D11RenderTargetView *target; /* DXGI_FORMAT_R8G8B8A8_UNORM */
    ID3D11DepthStencilView *depth;  /* DXGI_FORMAT_D24_UNORM_S8_UINT */
    int width, height;
};
NK_API struct nk_system *nk_system_open_d3d11(const char *title, int width,
    int height);
NK_API int nk_system_get_d3d11(struct nk_system *p, struct nk_system_d3d11 *d);
#endif

#ifdef NK_SYSTEM_D3D12
/* At the beginning of a frame the list is open and the target is ready to be
 * drawn to; target, depth, a viewport and a scissor rectangle of the whole
 * window are set. Leave the target in that state. After your last command the
 * list belongs to the interface: set what you need anew in the next frame.
 *
 * An image is a ID3D12Resource* with one sample, whose state is
 * D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE at the end of the frame. Before
 * you release something that was drawn, call nk_system_wait_d3d12(): the card
 * works on up to two frames at once. */
struct nk_system_d3d12 {
    ID3D12Device *device;
    ID3D12CommandQueue *queue;
    ID3D12GraphicsCommandList *list;
    ID3D12Resource *target_resource;
    D3D12_CPU_DESCRIPTOR_HANDLE target; /* DXGI_FORMAT_R8G8B8A8_UNORM */
    D3D12_CPU_DESCRIPTOR_HANDLE depth;  /* DXGI_FORMAT_D24_UNORM_S8_UINT */
    int width, height;
    int frame; /* 0 or 1: for what the card may still read from last time */
};
NK_API struct nk_system *nk_system_open_d3d12(const char *title, int width,
    int height);
NK_API int nk_system_get_d3d12(struct nk_system *p, struct nk_system_d3d12 *d);
NK_API void nk_system_wait_d3d12(struct nk_system *p);
#endif
