/* test_graphics_d3d.h - the part of test_graphics.c for Direct3D 9, 11, 12. */

static void
swap_red_and_blue(nk_uint *pixels)
{
    int i;
    for (i = 0; i < WIDTH * HEIGHT; ++i)
        pixels[i] = (pixels[i] & 0xFF00FF00u) | (pixels[i] >> 16 & 255) |
            (pixels[i] & 255) << 16;
}

/* ------------------------------------------------------------ Direct3D 9 */

static struct nk_system*
open_d3d9(void)
{
    return nk_system_open_d3d9("test", WIDTH, HEIGHT);
}

static struct nk_system_d3d9
get_d3d9(void)
{
    struct nk_system_d3d9 d;
    CHECK(nk_system_get_d3d9(window, &d));
    return d;
}

static void
check_d3d9(void)
{
    struct nk_system_d3d9 d = get_d3d9();
    struct nk_system_d3d11 other;
    CHECK(!nk_system_get_d3d11(window, &other));
    /* also good: "nobody sees the window" */
    CHECK(SUCCEEDED(NKP_COM(d.device, CheckDeviceState, 0)));
}

static struct nk_image
add_d3d9_texture(const nk_byte *rgba)
{
    struct nk_system_d3d9 d = get_d3d9();
    IDirect3DTexture9 *texture = 0;
    D3DLOCKED_RECT to;
    int i;
    CHECK(SUCCEEDED(NKP_COM(d.device, CreateTexture, 64, 64, 1,
        D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, 0)));
    CHECK(SUCCEEDED(NKP_COM(texture, LockRect, 0, &to, 0, D3DLOCK_DISCARD)));
    for (i = 0; i < 64 * 64; ++i) {
        nk_byte *p = (nk_byte*)to.pBits + i / 64 * to.Pitch + i % 64 * 4;
        p[0] = rgba[i*4+2];
        p[1] = rgba[i*4+1];
        p[2] = rgba[i*4];
        p[3] = rgba[i*4+3];
    }
    NKP_COM(texture, UnlockRect, 0);
    return nk_image_ptr(texture);
}

static void
remove_d3d9_texture(struct nk_image image)
{
    CHECK(NKP_COM0((IDirect3DTexture9*)image.handle.ptr, Release) == 0);
}

static void
fill_d3d9(void)
{
    struct nk_system_d3d9 d = get_d3d9();
    CHECK(SUCCEEDED(NKP_COM(d.device, Clear, 0, 0, D3DCLEAR_TARGET |
        D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(BACK_R, BACK_G, BACK_B), 1, 0)));
}

static void
read_d3d9(nk_uint *pixels)
{
    struct nk_system_d3d9 d = get_d3d9();
    IDirect3DSurface9 *back = 0, *copy = 0;
    D3DLOCKED_RECT from;
    int y;
    NKP_COM(d.device, GetRenderTarget, 0, &back);
    NKP_COM(d.device, CreateOffscreenPlainSurface, WIDTH, HEIGHT,
        D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &copy, 0);
    CHECK(SUCCEEDED(NKP_COM(d.device, GetRenderTargetData, back, copy)));
    CHECK(SUCCEEDED(NKP_COM(copy, LockRect, &from, 0, D3DLOCK_READONLY)));
    for (y = 0; y < HEIGHT; ++y) memcpy(pixels + y * WIDTH,
        (char*)from.pBits + y * from.Pitch, WIDTH * 4);
    NKP_COM0(copy, UnlockRect);
    NKP_RELEASE(copy);
    NKP_RELEASE(back);
}

/* The state that the program has set is there again after the interface. */
static void
test_d3d9_state(void)
{
    struct nk_system_d3d9 d;
    D3DVIEWPORT9 port = {1, 2, 30, 40, 0, 1}, after;
    DWORD value = 0;
    CHECK(nk_system_begin_frame(window));
    d = get_d3d9();
    NKP_COM(d.device, SetViewport, &port);
    NKP_COM(d.device, SetRenderState, D3DRS_CULLMODE, D3DCULL_CW);
    build_widgets();
    draw_both(0, 0);
    compare("state");
    NKP_COM(d.device, GetViewport, &after);
    NKP_COM(d.device, GetRenderState, D3DRS_CULLMODE, &value);
    CHECK(value == D3DCULL_CW && !memcmp(&port, &after, sizeof(port)));
    end_frame();
}

static const struct way way_d3d9 = {"direct3d9", open_d3d9, add_d3d9_texture,
    remove_d3d9_texture, fill_d3d9, read_d3d9, check_d3d9, test_d3d9_state};

/* ----------------------------------------------------------- Direct3D 11 */

static struct nk_system*
open_d3d11(void)
{
    return nk_system_open_d3d11("test", WIDTH, HEIGHT);
}

static struct nk_system_d3d11
get_d3d11(void)
{
    struct nk_system_d3d11 d;
    CHECK(nk_system_get_d3d11(window, &d));
    return d;
}

static void
check_d3d11(void)
{
    struct nk_system_d3d11 d = get_d3d11();
    CHECK(NKP_COM0(d.device, GetDeviceRemovedReason) == S_OK);
}

static struct nk_image
add_d3d11_texture(const nk_byte *rgba)
{
    struct nk_system_d3d11 d = get_d3d11();
    D3D11_TEXTURE2D_DESC form;
    D3D11_SUBRESOURCE_DATA data;
    ID3D11Texture2D *texture = 0;
    ID3D11ShaderResourceView *view = 0;
    memset(&form, 0, sizeof(form));
    memset(&data, 0, sizeof(data));
    form.Width = form.Height = 64;
    form.MipLevels = form.ArraySize = form.SampleDesc.Count = 1;
    form.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    form.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    data.pSysMem = rgba;
    data.SysMemPitch = 64 * 4;
    CHECK(SUCCEEDED(NKP_COM(d.device, CreateTexture2D, &form, &data,
        &texture)));
    CHECK(SUCCEEDED(NKP_COM(d.device, CreateShaderResourceView,
        (ID3D11Resource*)texture, 0, &view)));
    NKP_RELEASE(texture);
    return nk_image_ptr(view);
}

static void
remove_d3d11_texture(struct nk_image image)
{
    CHECK(NKP_COM0((ID3D11ShaderResourceView*)image.handle.ptr, Release) == 0);
}

static void
fill_d3d11(void)
{
    const float color[] = {BACK_R / 255.0f, BACK_G / 255.0f, BACK_B / 255.0f, 1};
    struct nk_system_d3d11 d = get_d3d11();
    CHECK(d.target && d.depth);
    NKP_COM(d.context, ClearRenderTargetView, d.target, color);
    NKP_COM(d.context, ClearDepthStencilView, d.depth, D3D11_CLEAR_DEPTH, 1, 0);
}

static void
read_d3d11(nk_uint *pixels)
{
    struct nk_system_d3d11 d = get_d3d11();
    ID3D11Texture2D *copy = nkp_d3d11_new_texture(
        (struct nkp_d3d11*)window_card(), WIDTH, HEIGHT,
        DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_USAGE_STAGING, 0,
        D3D11_CPU_ACCESS_READ);
    ID3D11Resource *back = 0;
    D3D11_MAPPED_SUBRESOURCE from;
    int y;
    NKP_COM(d.target, GetResource, &back);
    NKP_COM(d.context, CopyResource, (ID3D11Resource*)copy, back);
    CHECK(SUCCEEDED(NKP_COM(d.context, Map, (ID3D11Resource*)copy, 0,
        D3D11_MAP_READ, 0, &from)));
    for (y = 0; y < HEIGHT; ++y) memcpy(pixels + y * WIDTH,
        (char*)from.pData + y * from.RowPitch, WIDTH * 4);
    NKP_COM(d.context, Unmap, (ID3D11Resource*)copy, 0);
    NKP_RELEASE(copy);
    NKP_RELEASE(back);
    swap_red_and_blue(pixels);
}

static void
test_d3d11_state(void)
{
    struct nk_system_d3d11 d;
    D3D11_VIEWPORT port = {1, 2, 30, 40, 0, 1}, after;
    ID3D11RenderTargetView *target = 0;
    UINT one = 1;
    CHECK(nk_system_begin_frame(window));
    d = get_d3d11();
    NKP_COM(d.context, RSSetViewports, 1, &port);
    build_widgets();
    draw_both(0, 0);
    compare("state");
    NKP_COM(d.context, RSGetViewports, &one, &after);
    CHECK(!memcmp(&port, &after, sizeof(port)));
    NKP_COM(d.context, OMGetRenderTargets, 1, &target, 0);
    CHECK(target == d.target);
    NKP_RELEASE(target);
    end_frame();
}

static const struct way way_d3d11 = {"direct3d11", open_d3d11,
    add_d3d11_texture, remove_d3d11_texture, fill_d3d11, read_d3d11,
    check_d3d11, test_d3d11_state};

/* ----------------------------------------------------------- Direct3D 12 */

static struct nk_system*
open_d3d12(void)
{
    return nk_system_open_d3d12("test", WIDTH, HEIGHT);
}

static struct nk_system_d3d12
get_d3d12(void)
{
    struct nk_system_d3d12 d;
    CHECK(nk_system_get_d3d12(window, &d));
    return d;
}

static void
check_d3d12(void)
{
    struct nk_system_d3d12 d = get_d3d12();
    CHECK(NKP_COM0(d.device, GetDeviceRemovedReason) == S_OK);
}

/* The way of our own pictures, with colours that are not multiplied. */
static struct nk_image
add_d3d12_texture(const nk_byte *rgba)
{
    const nk_handle texture = nkp_d3d12_add_texture(window_card(), rgba, 64, 64,
        0);
    CHECK(texture.ptr != 0);
    return nk_image_handle(texture);
}

static void
remove_d3d12_texture(struct nk_image image)
{
    nk_system_wait_d3d12(window);
    CHECK(NKP_COM0((ID3D12Resource*)image.handle.ptr, Release) == 0);
}

static void
fill_d3d12(void)
{
    const float color[] = {BACK_R / 255.0f, BACK_G / 255.0f, BACK_B / 255.0f, 1};
    struct nk_system_d3d12 d = get_d3d12();
    NKP_COM(d.list, ClearRenderTargetView, d.target, color, 0, 0);
    NKP_COM(d.list, ClearDepthStencilView, d.depth, D3D12_CLEAR_FLAG_DEPTH, 1,
        0, 0, 0);
}

/* Ends the frame and begins another one. */
static void
read_d3d12(nk_uint *pixels)
{
    struct nkp_d3d12 *d = (struct nkp_d3d12*)window_card();
    struct nk_system_d3d12 info = get_d3d12();
    const UINT row = (WIDTH * 4 + 255) & ~255u;
    D3D12_TEXTURE_COPY_LOCATION from, to;
    int y;
    CHECK(nkp_d3d12_make_room(d, &d->copy, row * HEIGHT, 1));
    memset(&from, 0, sizeof(from));
    memset(&to, 0, sizeof(to));
    from.pResource = info.target_resource;
    from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    to.pResource = d->copy.resource;
    to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    to.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    to.PlacedFootprint.Footprint.Width = WIDTH;
    to.PlacedFootprint.Footprint.Height = HEIGHT;
    to.PlacedFootprint.Footprint.Depth = 1;
    to.PlacedFootprint.Footprint.RowPitch = row;
    nkp_d3d12_change(info.list, info.target_resource,
        D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    NKP_COM(info.list, CopyTextureRegion, &to, 0, 0, 0, &from, 0);
    nkp_d3d12_change(info.list, info.target_resource,
        D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    nkp_d3d12_show(window_card());
    nk_system_wait_d3d12(window);
    for (y = 0; y < HEIGHT; ++y) memcpy(pixels + y * WIDTH,
        (char*)d->copy.at + y * row, WIDTH * 4);
    swap_red_and_blue(pixels);
    nkp_d3d12_begin(window_card(), WIDTH, HEIGHT);
}

static const struct way way_d3d12 = {"direct3d12", open_d3d12,
    add_d3d12_texture, remove_d3d12_texture, fill_d3d12, read_d3d12,
    check_d3d12, 0};
