/*
 * neuklear_system_d3d9.h - Direct3D 9 behind a window. neuklear_system_d3d.h
 * includes this file itself, it is not meant to be included by programs.
 */

struct nkp_d3d9 {
    struct nkp_card card;
    IDirect3D9Ex *system;
    IDirect3DDevice9Ex *device;
    D3DPRESENT_PARAMETERS form;
    int is_drawing; /* between BeginScene() and EndScene() */

    IDirect3DVertexDeclaration9 *layout;
    IDirect3DVertexShader9 *vertices;
    IDirect3DPixelShader9 *pixels[2]; /* the second for straight colours */
    IDirect3DVertexBuffer9 *corners;
    IDirect3DIndexBuffer9 *order;
    UINT corners_room, order_room;
    UINT corner_count;

    IDirect3DTexture9 *source; /* the pixels of a texture on their way to the card */
    int source_width, source_height;

    /* a view that goes into memory: drawn into one, copied into the other */
    IDirect3DSurface9 *picture, *copy;
    int width, height;

    /* of the program, while a view is drawn */
    IDirect3DStateBlock9 *state;
    IDirect3DSurface9 *old_target, *old_depth;
    struct nkp_view view;
};

#include "neuklear_system_d3d9_setup.h"
#include "neuklear_system_d3d9_textures.h"

/* -------------------------------------------------------------------- frame */

static void
nkp_d3d9_begin(struct nkp_card *card, int width, int height)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    if (d->is_drawing) NKP_COM0(d->device, EndScene);
    if (d->form.BackBufferWidth != (UINT)width ||
        d->form.BackBufferHeight != (UINT)height) {
        d->form.BackBufferWidth = (UINT)width;
        d->form.BackBufferHeight = (UINT)height;
        /* with Direct3D 9Ex everything else stays alive */
        NKP_COM(d->device, ResetEx, &d->form, 0);
    }
    d->is_drawing = SUCCEEDED(NKP_COM0(d->device, BeginScene));
}

static void
nkp_d3d9_show(struct nkp_card *card)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)card;
    if (d->is_drawing) NKP_COM0(d->device, EndScene);
    d->is_drawing = 0;
    NKP_COM(d->device, PresentEx, 0, 0, 0, 0, 0);
}

#include "neuklear_system_d3d9_draw.h"

/* --------------------------------------------------------------------- open */
static const struct nkp_card_calls nkp_d3d9_calls = {
    nkp_d3d9_close,
    nkp_d3d9_begin,
    nkp_d3d9_show,
    nkp_d3d9_add_texture,
    nkp_d3d9_update_texture,
    nkp_d3d9_remove_texture,
    nkp_d3d9_find_texture,
    nkp_d3d9_start_view,
    nkp_d3d9_draw,
    nkp_d3d9_end_view
};

static struct nkp_card*
nkp_d3d9_open(HWND window)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)calloc(1, sizeof(*d));
    if (!d) return 0;
    d->card.call = &nkp_d3d9_calls;
    nkp_start_card(&d->card);
    if (nkp_d3d9_add_device(d, window) && nkp_d3d9_add_shaders(d))
        return &d->card;
    nkp_d3d9_close(&d->card);
    return 0;
}

NK_API int
nk_system_get_d3d9(struct nk_system *p, struct nk_system_d3d9 *info)
{
    struct nkp_d3d9 *d = (struct nkp_d3d9*)nkp_get_card(p);
    memset(info, 0, sizeof(*info));
    if (!d || d->card.call != &nkp_d3d9_calls) return 0;
    info->device = d->device;
    info->width = (int)d->form.BackBufferWidth;
    info->height = (int)d->form.BackBufferHeight;
    return 1;
}
