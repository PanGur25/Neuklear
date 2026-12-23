/*
 * neuklear_system_d3d_win32.h - connects Direct3D with a window of Windows.
 * neuklear_system_d3d.h includes this file itself, it is not meant to be included
 * by programs.
 */

#ifdef NK_SYSTEM_D3D9
static struct nkp_renderer*
nkp_d3d9_connect(struct nkp_wish *wish, const struct nkp_native *native)
{
    (void)wish;
    return nkp_use_card(nkp_d3d9_open(native->window));
}

NK_API struct nk_system*
nk_system_open_d3d9(const char *title, int width, int height)
{
    return nkp_open_with(title, width, height, nkp_d3d9_connect);
}
#endif

#ifdef NK_SYSTEM_D3D11
static struct nkp_renderer*
nkp_d3d11_connect(struct nkp_wish *wish, const struct nkp_native *native)
{
    (void)wish;
    return nkp_use_card(nkp_d3d11_open(native->window));
}

NK_API struct nk_system*
nk_system_open_d3d11(const char *title, int width, int height)
{
    return nkp_open_with(title, width, height, nkp_d3d11_connect);
}
#endif

#ifdef NK_SYSTEM_D3D12
static struct nkp_renderer*
nkp_d3d12_connect(struct nkp_wish *wish, const struct nkp_native *native)
{
    (void)wish;
    return nkp_use_card(nkp_d3d12_open(native->window));
}

NK_API struct nk_system*
nk_system_open_d3d12(const char *title, int width, int height)
{
    return nkp_open_with(title, width, height, nkp_d3d12_connect);
}
#endif
