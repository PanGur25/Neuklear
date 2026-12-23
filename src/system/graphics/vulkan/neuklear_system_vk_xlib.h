/*
 * neuklear_system_vk_xlib.h - connects Vulkan with a window of X11.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */
#include <dlfcn.h>
#include <vulkan/vulkan_xlib.h>

#define NKP_VK_SURFACE_EXTENSION VK_KHR_XLIB_SURFACE_EXTENSION_NAME

/* The library stays loaded as long as the program runs. */
static PFN_vkGetInstanceProcAddr
nkp_vk_load(void)
{
    PFN_vkGetInstanceProcAddr found = 0;
    void *library = dlopen("libvulkan.so.1", RTLD_NOW);
    /* POSIX promises that both kinds of pointer look the same */
    if (library) *(void**)&found = dlsym(library, "vkGetInstanceProcAddr");
    return found;
}

static int
nkp_vk_add_surface(PFN_vkGetInstanceProcAddr get_function, VkInstance instance,
    const struct nkp_native *native, VkSurfaceKHR *surface)
{
    VkXlibSurfaceCreateInfoKHR form;
    PFN_vkCreateXlibSurfaceKHR create = (PFN_vkCreateXlibSurfaceKHR)
        get_function(instance, "vkCreateXlibSurfaceKHR");
    XSync(native->display, False); /* the driver has a connection of its own */
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
    form.dpy = native->display;
    form.window = native->window;
    return create && create(instance, &form, 0, surface) == VK_SUCCESS;
}
