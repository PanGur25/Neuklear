/*
 * neuklear_system_vk_win32.h - connects Vulkan with a window of Windows.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */
#include <vulkan/vulkan_win32.h>

#define NKP_VK_SURFACE_EXTENSION VK_KHR_WIN32_SURFACE_EXTENSION_NAME

/* The library stays loaded as long as the program runs. */
static PFN_vkGetInstanceProcAddr
nkp_vk_load(void)
{
    HMODULE library = LoadLibraryA("vulkan-1.dll");
    if (!library) return 0;
    return (PFN_vkGetInstanceProcAddr)(void (*)(void))
        GetProcAddress(library, "vkGetInstanceProcAddr");
}

static int
nkp_vk_add_surface(PFN_vkGetInstanceProcAddr get_function, VkInstance instance,
    const struct nkp_native *native, VkSurfaceKHR *surface)
{
    VkWin32SurfaceCreateInfoKHR form;
    PFN_vkCreateWin32SurfaceKHR create = (PFN_vkCreateWin32SurfaceKHR)
        get_function(instance, "vkCreateWin32SurfaceKHR");
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    form.hinstance = GetModuleHandleW(0);
    form.hwnd = native->window;
    return create && create(instance, &form, 0, surface) == VK_SUCCESS;
}
