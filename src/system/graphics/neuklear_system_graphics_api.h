/*
 * neuklear_system_graphics_api.h - windows with a graphics card for programs that
 * use neuklear_system.h, which includes this file itself.
 *
 * All of them work like a window of nk_system_open(). Draw a picture of your own
 * between nk_system_begin_frame() and nk_system_end_frame(), the interface is laid
 * over it. OpenGL is always there, the others have a switch each.
 */

/* Outside of extern "C": some of these have operators for C++. The headers of
 * Direct3D use structures without a name, C4201 is about them only. */
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4201)
#endif
#ifdef NK_SYSTEM_D3D9
#include <d3d9.h>
#endif
#ifdef NK_SYSTEM_D3D11
#include <d3d11_1.h>
#endif
#ifdef NK_SYSTEM_D3D12
#include <d3d12.h>
#include <dxgi1_4.h>
#endif
#ifdef NK_SYSTEM_VULKAN
#include <vulkan/vulkan.h>
#endif
#ifdef _MSC_VER
#pragma warning(pop)
#endif

#ifdef __cplusplus
extern "C" {
#endif

#include "opengl/neuklear_system_gl_api.h"
#if defined(NK_SYSTEM_D3D9) || defined(NK_SYSTEM_D3D11) || \
    defined(NK_SYSTEM_D3D12)
#include "direct3d/neuklear_system_d3d_api.h"
#endif
#ifdef NK_SYSTEM_VULKAN
#include "vulkan/neuklear_system_vk_api.h"
#endif

#ifdef __cplusplus
}
#endif
