/*
 * neuklear_system_vk_device.h - chooses the graphics card and opens it with
 * Vulkan. neuklear_system_vk.h includes this file itself, it is not meant to be
 * included by programs.
 */

static int
nkp_vk_add_instance(struct nkp_vk *v)
{
    static const char *const extensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        NKP_VK_SURFACE_EXTENSION
    };
    VkApplicationInfo program;
    VkInstanceCreateInfo form;
    PFN_vkCreateInstance create;
    v->call.GetInstanceProcAddr = nkp_vk_load();
    if (!v->call.GetInstanceProcAddr) return 0;
    create = (PFN_vkCreateInstance)v->call.GetInstanceProcAddr(0,
        "vkCreateInstance");
    memset(&program, 0, sizeof(program));
    program.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    program.pEngineName = "Neuklear";
    program.apiVersion = VK_API_VERSION_1_0;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    form.pApplicationInfo = &program;
    form.enabledExtensionCount = 2;
    form.ppEnabledExtensionNames = extensions;
    return create && create(&form, 0, &v->instance) == VK_SUCCESS &&
        nkp_vk_load_instance(&v->call, v->instance);
}

/* A queue that can both draw and show. Returns 0 if the card has none. */
static int
nkp_vk_find_family(const struct nkp_vk *v, VkPhysicalDevice card,
    uint32_t *family)
{
    VkQueueFamilyProperties families[16];
    uint32_t i, count = 16;
    v->call.GetPhysicalDeviceQueueFamilyProperties(card, &count, families);
    for (i = 0; i < count; ++i) {
        VkBool32 can_show = VK_FALSE;
        if (!(families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
        v->call.GetPhysicalDeviceSurfaceSupportKHR(card, i, v->surface,
            &can_show);
        if (!can_show) continue;
        *family = i;
        return 1;
    }
    return 0;
}

static int
nkp_vk_has_chain(const struct nkp_vk *v, VkPhysicalDevice card)
{
    VkExtensionProperties *all;
    uint32_t i, count = 0;
    int found = 0;
    v->call.EnumerateDeviceExtensionProperties(card, 0, &count, 0);
    all = (VkExtensionProperties*)calloc(count ? count : 1, sizeof(*all));
    if (!all) return 0;
    v->call.EnumerateDeviceExtensionProperties(card, 0, &count, all);
    for (i = 0; i < count && !found; ++i)
        found = !strcmp(all[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    free(all);
    return found;
}

/* The strongest one: a card of its own, then one inside of the processor. */
static int
nkp_vk_choose_card(struct nkp_vk *v)
{
    VkPhysicalDevice cards[16];
    uint32_t i, family, count = 16;
    int best = -1;
    v->call.EnumeratePhysicalDevices(v->instance, &count, cards);
    for (i = 0; i < count; ++i) {
        VkPhysicalDeviceProperties about;
        int rank = 0;
        v->call.GetPhysicalDeviceProperties(cards[i], &about);
        switch (about.deviceType) {
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: rank = 3; break;
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: rank = 2; break;
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: rank = 1; break;
        default: break;
        }
        if (rank <= best || !nkp_vk_has_chain(v, cards[i]) ||
            !nkp_vk_find_family(v, cards[i], &family)) continue;
        best = rank;
        v->device_card = cards[i];
        v->family = family;
    }
    if (best < 0) return 0;
    v->call.GetPhysicalDeviceMemoryProperties(v->device_card, &v->memory);
    return 1;
}

static int
nkp_vk_choose_formats(struct nkp_vk *v)
{
    static const VkFormat depths[] = {VK_FORMAT_D24_UNORM_S8_UINT,
        VK_FORMAT_D32_SFLOAT_S8_UINT};
    VkSurfaceFormatKHR colors[64];
    VkPresentModeKHR modes[16];
    VkFormatProperties can;
    uint32_t i, count = 64;
    v->call.GetPhysicalDeviceSurfaceFormatsKHR(v->device_card, v->surface,
        &count, colors);
    if (!count) return 0;
    v->color = colors[0];
    for (i = 0; i < count; ++i) { /* colours as they are, like elsewhere */
        const VkFormat f = colors[i].format;
        if (f != VK_FORMAT_B8G8R8A8_UNORM && f != VK_FORMAT_R8G8B8A8_UNORM)
            continue;
        v->color = colors[i];
        break;
    }
    if (v->color.format == VK_FORMAT_UNDEFINED) /* any is good */
        v->color.format = VK_FORMAT_B8G8R8A8_UNORM;
    for (i = 0; i < 2 && !v->depth_format; ++i) {
        v->call.GetPhysicalDeviceFormatProperties(v->device_card, depths[i],
            &can);
        if (can.optimalTilingFeatures &
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
            v->depth_format = depths[i];
    }
    /* nk_system_end_frame() waits by itself; if the card insists on waiting
     * too, that is the only one that every card has */
    v->mode = VK_PRESENT_MODE_FIFO_KHR;
    count = 16;
    v->call.GetPhysicalDeviceSurfacePresentModesKHR(v->device_card, v->surface,
        &count, modes);
    for (i = 0; i < count; ++i) {
        if (modes[i] == VK_PRESENT_MODE_MAILBOX_KHR) v->mode = modes[i];
        if (modes[i] != VK_PRESENT_MODE_IMMEDIATE_KHR) continue;
        v->mode = modes[i];
        break;
    }
    return v->depth_format != VK_FORMAT_UNDEFINED;
}

static int
nkp_vk_add_device(struct nkp_vk *v)
{
    static const char *const extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    const float priority = 1;
    VkDeviceQueueCreateInfo queue;
    VkPhysicalDeviceFeatures features;
    VkDeviceCreateInfo form;
    v->call.GetPhysicalDeviceFeatures(v->device_card, &features);
    features.robustBufferAccess = VK_FALSE; /* it costs speed */
    memset(&queue, 0, sizeof(queue));
    queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue.queueFamilyIndex = v->family;
    queue.queueCount = 1;
    queue.pQueuePriorities = &priority;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    form.queueCreateInfoCount = 1;
    form.pQueueCreateInfos = &queue;
    form.enabledExtensionCount = 1;
    form.ppEnabledExtensionNames = &extension;
    form.pEnabledFeatures = &features;
    if (v->call.CreateDevice(v->device_card, &form, 0, &v->device) !=
        VK_SUCCESS) return 0;
    if (!nkp_vk_load_device(&v->call, v->device)) return 0;
    v->call.GetDeviceQueue(v->device, v->family, 0, &v->queue);
    return 1;
}

/* ----------------------------------------------------------------- places */

static int
nkp_vk_add_place(struct nkp_vk *v, struct nkp_vk_place *place)
{
    VkCommandBufferAllocateInfo commands;
    VkFenceCreateInfo fence;
    VkSemaphoreCreateInfo semaphore;
    VkDescriptorPoolSize size;
    VkDescriptorPoolCreateInfo pool;
    memset(&commands, 0, sizeof(commands));
    commands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    commands.commandPool = v->pool;
    commands.commandBufferCount = 1;
    memset(&fence, 0, sizeof(fence));
    fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT; /* there is nothing to wait for */
    memset(&semaphore, 0, sizeof(semaphore));
    semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    size.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    size.descriptorCount = NKP_VK_TEXTURES;
    memset(&pool, 0, sizeof(pool));
    pool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool.maxSets = NKP_VK_TEXTURES;
    pool.poolSizeCount = 1;
    pool.pPoolSizes = &size;
    return v->call.AllocateCommandBuffers(v->device, &commands,
            &place->commands) == VK_SUCCESS &&
        v->call.CreateFence(v->device, &fence, 0, &place->fence) ==
            VK_SUCCESS &&
        v->call.CreateSemaphore(v->device, &semaphore, 0, &place->has_image) ==
            VK_SUCCESS &&
        v->call.CreateDescriptorPool(v->device, &pool, 0, &place->pool) ==
            VK_SUCCESS;
}

static void
nkp_vk_remove_place(const struct nkp_vk *v, struct nkp_vk_place *place)
{
    nkp_vk_remove_buffer(v, &place->corners);
    nkp_vk_remove_buffer(v, &place->order);
    v->call.DestroyDescriptorPool(v->device, place->pool, 0);
    v->call.DestroySemaphore(v->device, place->has_image, 0);
    v->call.DestroyFence(v->device, place->fence, 0);
}

static int
nkp_vk_add_places(struct nkp_vk *v)
{
    VkCommandPoolCreateInfo form;
    int i;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    form.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    form.queueFamilyIndex = v->family;
    if (v->call.CreateCommandPool(v->device, &form, 0, &v->pool) != VK_SUCCESS)
        return 0;
    for (i = 0; i < NKP_VK_FRAMES; ++i)
        if (!nkp_vk_add_place(v, &v->frames[i])) return 0;
    return nkp_vk_add_place(v, &v->aside) && nkp_vk_add_place(v, &v->upload);
}
