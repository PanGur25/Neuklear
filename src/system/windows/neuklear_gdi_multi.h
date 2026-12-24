/*
 * Neuklear - 1.32.0 - public domain
 * no warrenty implied; use at your own risk.
 * authored from 2015-2016 by Micha Mettke
 *
 * Modified GDI backend 2022
 * Now based on a context that is required for each API function call.
 * Removes the global state --> you can have multiple windows :-)
 *
 */
 /*
  * ==============================================================
  *
  *                              API
  *
  * ===============================================================
  */
#ifndef NK_GDI_H_
#define NK_GDI_H_

#ifdef __cplusplus
extern "C"{
#endif

typedef struct GdiFont GdiFont;
struct _nk_gdi_ctx;
typedef struct _nk_gdi_ctx* nk_gdi_ctx;

NK_API struct nk_context* nk_gdi_init(nk_gdi_ctx* gdi, GdiFont* font, HDC window_dc, unsigned int width, unsigned int height);
NK_API int nk_gdi_handle_event(nk_gdi_ctx gdi, HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
NK_API void nk_gdi_render(nk_gdi_ctx gdi, struct nk_color clear);
NK_API void nk_gdi_shutdown(nk_gdi_ctx gdi);

/* font */
NK_API GdiFont* nk_gdifont_create(const char* name, int size);
NK_API void nk_gdifont_del(GdiFont* font);
NK_API void nk_gdi_set_font(nk_gdi_ctx gdi, GdiFont* font);

#ifdef __cplusplus
}
#endif

#endif

/*
 * ==============================================================
 *
 *                          IMPLEMENTATION
 *
 * ===============================================================
 */
#ifdef NK_GDI_IMPLEMENTATION
#include "gdi/neuklear_gdi_window.h"

NK_API struct nk_context*
nk_gdi_init(nk_gdi_ctx* gdi, GdiFont* font, HDC window_dc, unsigned int width, unsigned int height)
{
    *gdi = (nk_gdi_ctx)malloc(sizeof(struct _nk_gdi_ctx));
    return nk_gdi_start(*gdi, font, window_dc, width, height);
}

NK_API void
nk_gdi_set_font(nk_gdi_ctx gdi, GdiFont* font)
{
    nk_gdi_use_font(gdi, font);
}

NK_API int
nk_gdi_handle_event(nk_gdi_ctx gdi, HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return nk_gdi_take_message(gdi, wnd, msg, wparam, lparam);
}

NK_API void
nk_gdi_render(nk_gdi_ctx gdi, struct nk_color clear)
{
    nk_gdi_draw_frame(gdi, clear);
}

NK_API void
nk_gdi_shutdown(nk_gdi_ctx gdi)
{
    nk_gdi_stop(gdi);
}

#endif
