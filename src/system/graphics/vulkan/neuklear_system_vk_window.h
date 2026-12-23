/*
 * neuklear_system_vk_window.h - the images of a window with Vulkan.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */

/* All but the chain itself, which helps to make the next one. */
static void
nkp_vk_remove_images(struct nkp_vk *v)
{
    uint32_t i;
    for (i = 0; i <= NKP_VK_IMAGES; ++i) {
        v->call.DestroyFramebuffer(v->device, v->targets[i], 0);
        v->targets[i] = VK_NULL_HANDLE;
    }
    for (i = 0; i < NKP_VK_IMAGES; ++i) {
        nkp_vk_remove_image(v, &v->images[i]);
        v->call.DestroySemaphore(v->device, v->is_drawn[i], 0);
        v->is_drawn[i] = VK_NULL_HANDLE;
    }
    nkp_vk_remove_image(v, &v->spare);
    nkp_vk_remove_image(v, &v->depth);
    v->image_count = 0;
}

/* A new chain as large as the window. While it is minimised there is none. */
static int
nkp_vk_add_chain(struct nkp_vk *v)
{
    VkSwapchainKHR old = v->chain;
    VkSurfaceCapabilitiesKHR can;
    VkSwapchainCreateInfoKHR form;
    VkImage images[NKP_VK_IMAGES];
    uint32_t i, count = NKP_VK_IMAGES;
    int ok = v->call.GetPhysicalDeviceSurfaceCapabilitiesKHR(v->device_card,
        v->surface, &can) == VK_SUCCESS;
    if (ok && can.currentExtent.width != 0xFFFFFFFFu) {
        ok = can.currentExtent.width && can.currentExtent.height;
        if (ok) {
            v->width = (int)can.currentExtent.width;
            v->height = (int)can.currentExtent.height;
        }
    }
    v->chain = VK_NULL_HANDLE;
    if (ok) {
        memset(&form, 0, sizeof(form));
        form.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        form.surface = v->surface;
        form.minImageCount = can.minImageCount + 1;
        if (can.maxImageCount && form.minImageCount > can.maxImageCount)
            form.minImageCount = can.maxImageCount;
        form.imageFormat = v->color.format;
        form.imageColorSpace = v->color.colorSpace;
        form.imageExtent.width = (uint32_t)v->width;
        form.imageExtent.height = (uint32_t)v->height;
        form.imageArrayLayers = 1;
        form.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
            (can.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        form.preTransform = can.currentTransform;
        form.compositeAlpha = can.supportedCompositeAlpha &
            VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR ?
            VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR :
            VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
        form.presentMode = v->mode;
        form.clipped = VK_TRUE;
        form.oldSwapchain = old;
        ok = v->call.CreateSwapchainKHR(v->device, &form, 0, &v->chain) ==
            VK_SUCCESS;
        if (!ok) v->chain = VK_NULL_HANDLE;
    }
    v->call.DestroySwapchainKHR(v->device, old, 0);
    if (!ok || v->call.GetSwapchainImagesKHR(v->device, v->chain, &count,
        images) != VK_SUCCESS) return 0;
    for (i = 0; i < count; ++i) v->images[i].image = images[i];
    v->image_count = count;
    return 1;
}

static int
nkp_vk_add_targets(struct nkp_vk *v)
{
    VkSemaphoreCreateInfo semaphore;
    uint32_t i;
    memset(&semaphore, 0, sizeof(semaphore));
    semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    if (!nkp_vk_add_image(v, &v->depth, v->width, v->height, 1, v->depth_format,
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) ||
        !nkp_vk_add_image(v, &v->spare, v->width, v->height, 1,
        v->color.format, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) return 0;
    for (i = 0; i <= v->image_count; ++i) {
        const int is_spare = i == v->image_count;
        if (!is_spare && (!nkp_vk_add_view(v, &v->images[i], v->color.format,
            VK_IMAGE_ASPECT_COLOR_BIT, 1) ||
            v->call.CreateSemaphore(v->device, &semaphore, 0,
                &v->is_drawn[i]) != VK_SUCCESS)) return 0;
        v->targets[i] = nkp_vk_new_target(v, v->window_pass, is_spare ?
            v->spare.view : v->images[i].view, v->depth.view, v->width,
            v->height);
        if (!v->targets[i]) return 0;
    }
    return 1;
}

/* Everything anew for a window of this size. */
static int
nkp_vk_resize(struct nkp_vk *v, int width, int height)
{
    v->call.DeviceWaitIdle(v->device);
    nkp_vk_remove_images(v);
    v->width = v->wanted_width = width;
    v->height = v->wanted_height = height;
    /* without a chain one tries again in the next frame */
    v->is_stale = !nkp_vk_add_chain(v);
    if (nkp_vk_add_targets(v)) return 1;
    nkp_vk_remove_images(v);
    v->is_stale = 1;
    return 0;
}
