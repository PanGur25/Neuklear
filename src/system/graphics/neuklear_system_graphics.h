/*
 * neuklear_system_graphics.h - all renderers together with their connections to
 * the windows. neuklear_system.h includes this file itself, after the part for the
 * system; it is not meant to be included by programs.
 */

/* Opens a window for a renderer that needs nothing special. */
static struct nk_system*
nkp_open_with(const char *title, int width, int height,
    struct nkp_renderer *(*open)(struct nkp_wish*, const struct nkp_native*))
{
    struct nkp_wish wish;
    memset(&wish, 0, sizeof(wish));
    wish.open = open;
    return nkp_open(title, width, height, &wish);
}

#include "processor/neuklear_system_processor.h"

#include "neuklear_system_card.h"
#include "opengl/neuklear_system_gl.h"

#if defined(NK_SYSTEM_D3D9) || defined(NK_SYSTEM_D3D11) || \
    defined(NK_SYSTEM_D3D12)
#define NKP_HAS_D3D
#endif
#if defined(NKP_HAS_D3D) || defined(NK_SYSTEM_VULKAN)
#ifndef NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#error "Direct3D and Vulkan need NK_INCLUDE_VERTEX_BUFFER_OUTPUT"
#endif
#include "neuklear_system_card_levels.h"
#endif
#ifdef NKP_HAS_D3D
#include "direct3d/neuklear_system_d3d.h"
#endif
#ifdef NK_SYSTEM_VULKAN
#include "vulkan/neuklear_system_vk.h"
#endif
