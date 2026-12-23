/*
 * neuklear_system_vk_basics.h - memory, buffers, images and commands with Vulkan.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */

/* ----------------------------------------------------------------- memory */

/* Memory of one of the allowed types that can do what is wished. */
static VkDeviceMemory
nkp_vk_allocate(const struct nkp_vk *v, const VkMemoryRequirements *needed,
    VkMemoryPropertyFlags wish)
{
    VkMemoryAllocateInfo form;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    uint32_t i;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    form.allocationSize = needed->size;
    for (i = 0; i < v->memory.memoryTypeCount; ++i) {
        if (!(needed->memoryTypeBits & 1u << i) ||
            (v->memory.memoryTypes[i].propertyFlags & wish) != wish) continue;
        form.memoryTypeIndex = i;
        if (v->call.AllocateMemory(v->device, &form, 0, &memory) == VK_SUCCESS)
            return memory;
    }
    return VK_NULL_HANDLE;
}

static void
nkp_vk_remove_buffer(const struct nkp_vk *v, struct nkp_vk_buffer *b)
{
    v->call.DestroyBuffer(v->device, b->buffer, 0);
    v->call.FreeMemory(v->device, b->memory, 0); /* this unmaps it too */
    memset(b, 0, sizeof(*b));
}

/* Makes sure that there is room. What was in the buffer is lost, and the card
 * must not use it any more. */
static int
nkp_vk_make_room(const struct nkp_vk *v, struct nkp_vk_buffer *b,
    nk_size needed, VkBufferUsageFlags usage)
{
    const VkMemoryPropertyFlags plain = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkDeviceSize room = b->room ? b->room : 65536;
    VkMemoryRequirements memory;
    VkBufferCreateInfo form;
    if (b->at && b->room >= needed) return 1;
    nkp_vk_remove_buffer(v, b);
    while (room < needed) room *= 2;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    form.size = room;
    form.usage = usage;
    if (v->call.CreateBuffer(v->device, &form, 0, &b->buffer) != VK_SUCCESS)
        return 0;
    v->call.GetBufferMemoryRequirements(v->device, b->buffer, &memory);
    /* reading is slow without a cache */
    if (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) b->memory =
        nkp_vk_allocate(v, &memory, plain | VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
    if (!b->memory) b->memory = nkp_vk_allocate(v, &memory, plain);
    if (!b->memory ||
        v->call.BindBufferMemory(v->device, b->buffer, b->memory, 0) !=
            VK_SUCCESS ||
        v->call.MapMemory(v->device, b->memory, 0, VK_WHOLE_SIZE, 0, &b->at) !=
            VK_SUCCESS) {
        nkp_vk_remove_buffer(v, b);
        return 0;
    }
    b->room = room;
    return 1;
}

/* ----------------------------------------------------------------- images */

static void
nkp_vk_remove_image(const struct nkp_vk *v, struct nkp_vk_image *i)
{
    v->call.DestroyImageView(v->device, i->view, 0);
    if (i->memory) { /* otherwise it belongs to the window */
        v->call.DestroyImage(v->device, i->image, 0);
        v->call.FreeMemory(v->device, i->memory, 0);
    }
    memset(i, 0, sizeof(*i));
}

static int
nkp_vk_add_view(const struct nkp_vk *v, struct nkp_vk_image *i, VkFormat format,
    VkImageAspectFlags aspect, int levels)
{
    VkImageViewCreateInfo form;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    form.image = i->image;
    form.viewType = VK_IMAGE_VIEW_TYPE_2D;
    form.format = format;
    form.subresourceRange.aspectMask = aspect;
    form.subresourceRange.levelCount = (uint32_t)levels;
    form.subresourceRange.layerCount = 1;
    return v->call.CreateImageView(v->device, &form, 0, &i->view) == VK_SUCCESS;
}

static int
nkp_vk_add_image(const struct nkp_vk *v, struct nkp_vk_image *i, int width,
    int height, int levels, VkFormat format, VkImageUsageFlags usage)
{
    VkMemoryRequirements memory;
    VkImageCreateInfo form;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    form.imageType = VK_IMAGE_TYPE_2D;
    form.format = format;
    form.extent.width = (uint32_t)width;
    form.extent.height = (uint32_t)height;
    form.extent.depth = form.arrayLayers = 1;
    form.mipLevels = (uint32_t)levels;
    form.samples = VK_SAMPLE_COUNT_1_BIT;
    form.usage = usage;
    if (v->call.CreateImage(v->device, &form, 0, &i->image) != VK_SUCCESS)
        return 0;
    v->call.GetImageMemoryRequirements(v->device, i->image, &memory);
    i->memory = nkp_vk_allocate(v, &memory,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (!i->memory) { /* nkp_vk_remove_image() would take it for the window's */
        v->call.DestroyImage(v->device, i->image, 0);
        i->image = VK_NULL_HANDLE;
        return 0;
    }
    if (v->call.BindImageMemory(v->device, i->image, i->memory, 0) ==
        VK_SUCCESS && nkp_vk_add_view(v, i, format,
        usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT ?
        VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT :
        VK_IMAGE_ASPECT_COLOR_BIT, levels)) return 1;
    nkp_vk_remove_image(v, i);
    return 0;
}

static VkFramebuffer
nkp_vk_new_target(const struct nkp_vk *v, VkRenderPass pass, VkImageView color,
    VkImageView depth, int width, int height)
{
    VkFramebuffer target = VK_NULL_HANDLE;
    VkFramebufferCreateInfo form;
    VkImageView views[2];
    views[0] = color;
    views[1] = depth;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    form.renderPass = pass;
    form.attachmentCount = depth ? 2 : 1;
    form.pAttachments = views;
    form.width = (uint32_t)width;
    form.height = (uint32_t)height;
    form.layers = 1;
    if (v->call.CreateFramebuffer(v->device, &form, 0, &target) != VK_SUCCESS)
        return VK_NULL_HANDLE;
    return target;
}

/* --------------------------------------------------------------- commands */

/* What the card has to finish before, and what has to wait for it. */
struct nkp_vk_change {
    VkImageLayout from, to;
    VkAccessFlags written, needed;
    VkPipelineStageFlags after, before;
};

static void
nkp_vk_change_layout(const struct nkp_vk *v, VkCommandBuffer commands,
    VkImage image, int levels, const struct nkp_vk_change *c)
{
    VkImageMemoryBarrier form;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    form.srcAccessMask = c->written;
    form.dstAccessMask = c->needed;
    form.oldLayout = c->from;
    form.newLayout = c->to;
    form.srcQueueFamilyIndex = form.dstQueueFamilyIndex =
        VK_QUEUE_FAMILY_IGNORED;
    form.image = image;
    form.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    form.subresourceRange.levelCount = (uint32_t)levels;
    form.subresourceRange.layerCount = 1;
    v->call.CmdPipelineBarrier(commands, c->after, c->before, 0, 0, 0, 0, 0, 1,
        &form);
}

/* Waits until the card is done with the place, then opens it. */
static void
nkp_vk_reopen(const struct nkp_vk *v, const struct nkp_vk_place *place)
{
    VkCommandBufferBeginInfo form;
    v->call.WaitForFences(v->device, 1, &place->fence, VK_TRUE, UINT64_MAX);
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    form.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    v->call.BeginCommandBuffer(place->commands, &form);
}

/* Closes the place and gives it to the card. The semaphores may be missing. */
static int
nkp_vk_send(const struct nkp_vk *v, const struct nkp_vk_place *place,
    const VkSemaphore *wait_for, const VkSemaphore *signal)
{
    const VkPipelineStageFlags stage =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo form;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    form.waitSemaphoreCount = wait_for != 0;
    form.pWaitSemaphores = wait_for;
    form.pWaitDstStageMask = &stage;
    form.commandBufferCount = 1;
    form.pCommandBuffers = &place->commands;
    form.signalSemaphoreCount = signal != 0;
    form.pSignalSemaphores = signal;
    if (v->call.EndCommandBuffer(place->commands) != VK_SUCCESS) return 0;
    v->call.ResetFences(v->device, 1, &place->fence);
    return v->call.QueueSubmit(v->queue, 1, &form, place->fence) == VK_SUCCESS;
}

/* The same, and waits for the end. */
static void
nkp_vk_send_and_wait(const struct nkp_vk *v, const struct nkp_vk_place *place)
{
    if (nkp_vk_send(v, place, 0, 0))
        v->call.WaitForFences(v->device, 1, &place->fence, VK_TRUE, UINT64_MAX);
}
