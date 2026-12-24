/*
 * Neuklear - 1.32.0 - public domain
 * no warrenty implied; use at your own risk.
 * authored from 2015-2016 by Micha Mettke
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

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wingdi.h>

typedef struct GdiFont GdiFont;
NK_API struct nk_context* nk_gdi_init(GdiFont *font, HDC window_dc, unsigned int width, unsigned int height);
NK_API int nk_gdi_handle_event(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
NK_API void nk_gdi_render(struct nk_color clear);
NK_API void nk_gdi_shutdown(void);

/* font */
NK_API GdiFont* nk_gdifont_create(const char *name, int size);
NK_API void nk_gdifont_del(GdiFont *font);
NK_API void nk_gdi_set_font(GdiFont *font);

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

static struct _nk_gdi_ctx gdi;

NK_API struct nk_context*
nk_gdi_init(GdiFont *font, HDC window_dc, unsigned int width, unsigned int height)
{
    return nk_gdi_start(&gdi, font, window_dc, width, height);
}

NK_API void
nk_gdi_set_font(GdiFont *font)
{
    nk_gdi_use_font(&gdi, font);
}

NK_API int
nk_gdi_handle_event(HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return nk_gdi_take_message(&gdi, wnd, msg, wparam, lparam);
}

NK_API void
nk_gdi_render(struct nk_color clear)
{
    nk_gdi_draw_frame(&gdi, clear);
}

NK_API void
nk_gdi_shutdown(void)
{
    nk_gdi_stop(&gdi);
}

#endif
