/* test_graphics_vk.h - the part of test_graphics.c for Vulkan. */

static struct nkp_vk*
vk_card(void)
{
    return (struct nkp_vk*)window_card();
}

static struct nk_system*
open_vk(void)
{
    return nk_system_open_vulkan("test", WIDTH, HEIGHT);
}

static void
check_vk(void)
{
    struct nkp_vk *v = vk_card();
    CHECK(v->call.DeviceWaitIdle(v->device) == VK_SUCCESS);
}

static nk_handle vk_texture; /* of the program */

static struct nk_image
add_vk_texture(const nk_byte *rgba)
{
    vk_texture = nkp_vk_add_texture(window_card(), rgba, 64, 64, 0);
    CHECK(vk_texture.ptr != 0);
    return nk_image_ptr((void*)(nk_size)
        ((struct nkp_vk_image*)vk_texture.ptr)->view);
}

static void
remove_vk_texture(struct nk_image image)
{
    (void)image;
    nkp_vk_remove_texture(window_card(), vk_texture);
}

static void
fill_vk(void)
{
    struct nk_system_vulkan info;
    struct nkp_vk *v = vk_card();
    VkRenderPassBeginInfo form;
    VkClearValue clear[2];
    CHECK(nk_system_get_vulkan(window, &info));
    CHECK(info.commands && info.target && info.pass);
    memset(clear, 0, sizeof(clear));
    clear[0].color.float32[0] = BACK_R / 255.0f;
    clear[0].color.float32[1] = BACK_G / 255.0f;
    clear[0].color.float32[2] = BACK_B / 255.0f;
    clear[0].color.float32[3] = 1;
    clear[1].depthStencil.depth = 1;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    form.renderPass = info.pass;
    form.framebuffer = info.target;
    form.renderArea.extent.width = (uint32_t)info.width;
    form.renderArea.extent.height = (uint32_t)info.height;
    form.clearValueCount = 2;
    form.pClearValues = clear;
    v->call.CmdBeginRenderPass(info.commands, &form,
        VK_SUBPASS_CONTENTS_INLINE);
    v->call.CmdEndRenderPass(info.commands);
}

/* Ends the frame and begins another one. */
static void
read_vk(nk_uint *pixels)
{
    static const struct nkp_vk_change to_copy = {
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT
    };
    static const struct nkp_vk_change back = {
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };
    struct nkp_vk *v = vk_card();
    VkCommandBuffer commands = v->frames[v->frame].commands;
    VkImage image = v->images[v->image].image;
    VkBufferImageCopy copy;
    int i;
    CHECK(v->image < v->image_count);
    CHECK(v->width == WIDTH && v->height == HEIGHT);
    CHECK(nkp_vk_make_room(v, &v->copy, WIDTH * HEIGHT * 4,
        VK_BUFFER_USAGE_TRANSFER_DST_BIT));
    nkp_vk_change_layout(v, commands, image, 1, &to_copy);
    memset(&copy, 0, sizeof(copy));
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent.width = WIDTH;
    copy.imageExtent.height = HEIGHT;
    copy.imageExtent.depth = 1;
    v->call.CmdCopyImageToBuffer(commands, image,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, v->copy.buffer, 1, &copy);
    nkp_vk_change_layout(v, commands, image, 1, &back);
    nkp_vk_show(window_card());
    nk_system_wait_vulkan(window);
    memcpy(pixels, v->copy.at, WIDTH * HEIGHT * 4);
    if (v->color.format == VK_FORMAT_R8G8B8A8_UNORM)
        for (i = 0; i < WIDTH * HEIGHT; ++i)
            pixels[i] = (pixels[i] & 0xFF00FF00u) | (pixels[i] >> 16 & 255) |
                (pixels[i] & 255) << 16;
    nkp_vk_begin(window_card(), WIDTH, HEIGHT);
}

static const struct way way_vk = {"vulkan", open_vk, add_vk_texture,
    remove_vk_texture, fill_vk, read_vk, check_vk, 0};
