/*
 * neuklear_system_vk_draw.h - draws the interface with Vulkan.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */

/* The picture and the buffer that it is copied into, at least as large as
 * wanted. */
static int
nkp_vk_add_picture(struct nkp_vk *v, int width, int height)
{
    if (v->picture_target && v->copy.at && width <= v->picture_width &&
        height <= v->picture_height) return 1;
    /* the card has finished with them long ago */
    v->call.DestroyFramebuffer(v->device, v->picture_target, 0);
    v->picture_target = VK_NULL_HANDLE;
    nkp_vk_remove_image(v, &v->picture);
    v->picture_width = rfb_max(width, v->picture_width);
    v->picture_height = rfb_max(height, v->picture_height);
    if (!nkp_vk_make_room(v, &v->copy, (nk_size)v->picture_width *
        (nk_size)v->picture_height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT) ||
        !nkp_vk_add_image(v, &v->picture, v->picture_width, v->picture_height,
        1, NKP_VK_PICTURE_FORMAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) return 0;
    v->picture_target = nkp_vk_new_target(v, v->picture_pass, v->picture.view,
        VK_NULL_HANDLE, v->picture_width, v->picture_height);
    return v->picture_target != VK_NULL_HANDLE;
}

static void
nkp_vk_begin_pass(const struct nkp_vk *v)
{
    VkCommandBuffer commands = v->place->commands;
    VkRenderPassBeginInfo form;
    VkViewport all;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    form.renderPass = v->is_in_memory ? v->picture_pass : v->window_pass;
    form.framebuffer = v->is_in_memory ? v->picture_target :
        v->targets[v->image];
    form.renderArea.extent.width = (uint32_t)v->area.x1;
    form.renderArea.extent.height = (uint32_t)v->area.y1;
    v->call.CmdBeginRenderPass(commands, &form, VK_SUBPASS_CONTENTS_INLINE);
    memset(&all, 0, sizeof(all));
    all.width = (float)v->view.width;
    all.height = (float)v->view.height;
    all.maxDepth = 1;
    v->call.CmdSetViewport(commands, 0, 1, &all);
}

static int
nkp_vk_start_view(struct nkp_card *card, const struct nkp_view *view,
    const struct nkp_mesh *mesh, int is_in_memory)
{
    const VkDeviceSize offset = 0;
    struct nkp_vk *v = (struct nkp_vk*)card;
    struct nkp_vk_place *to = is_in_memory ? &v->aside : &v->frames[v->frame];
    float place[4];
    if (!is_in_memory && !v->is_open) return 0;
    if (!nkp_vk_make_room(v, &to->corners, mesh->corners_size,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) ||
        !nkp_vk_make_room(v, &to->order, mesh->order_size,
            VK_BUFFER_USAGE_INDEX_BUFFER_BIT)) return 0;
    if (is_in_memory && !nkp_vk_add_picture(v, view->width, view->height))
        return 0;
    memcpy(to->corners.at, mesh->corners, mesh->corners_size);
    memcpy(to->order.at, mesh->order, mesh->order_size);
    v->call.ResetDescriptorPool(v->device, to->pool, 0);
    to->texture_count = 0;
    v->place = to;
    v->view = *view;
    v->is_in_memory = is_in_memory;
    /* for a moment the window may be smaller than the interface */
    v->area = rfb_box(0, 0, view->width, view->height);
    if (!is_in_memory)
        v->area = rfb_common(v->area, rfb_box(0, 0, v->width, v->height));

    if (is_in_memory) nkp_vk_reopen(v, to);
    nkp_vk_begin_pass(v);
    nkp_get_place(view, 1, place);
    v->call.CmdPushConstants(to->commands, v->layout,
        VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(place), place);
    v->call.CmdBindVertexBuffers(to->commands, 0, 1, &to->corners.buffer,
        &offset);
    v->call.CmdBindIndexBuffer(to->commands, to->order.buffer, 0,
        sizeof(nk_draw_index) == 2 ? VK_INDEX_TYPE_UINT16 :
        VK_INDEX_TYPE_UINT32);
    return 1;
}

/* What tells the shader about the texture; it is made if it is new in this
 * view. */
static VkDescriptorSet
nkp_vk_find_set(const struct nkp_vk *v, VkImageView texture, int sharp)
{
    struct nkp_vk_place *place = v->place;
    VkDescriptorSetAllocateInfo form;
    VkDescriptorImageInfo image;
    VkWriteDescriptorSet write;
    int i = place->texture_count;
    while (i > 0 && (place->textures[i-1] != texture ||
        place->sharp[i-1] != sharp)) --i;
    if (i > 0) return place->sets[i-1];
    i = place->texture_count;
    if (i == NKP_VK_TEXTURES) return VK_NULL_HANDLE;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    form.descriptorPool = place->pool;
    form.descriptorSetCount = 1;
    form.pSetLayouts = &v->set_layout;
    if (v->call.AllocateDescriptorSets(v->device, &form, &place->sets[i]) !=
        VK_SUCCESS) return VK_NULL_HANDLE;
    memset(&image, 0, sizeof(image));
    image.sampler = v->samplers[sharp];
    image.imageView = texture;
    image.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    memset(&write, 0, sizeof(write));
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = place->sets[i];
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image;
    v->call.UpdateDescriptorSets(v->device, 1, &write, 0, 0);
    place->textures[i] = texture;
    place->sharp[i] = sharp;
    place->texture_count = i + 1;
    return place->sets[i];
}

static void
nkp_vk_draw(struct nkp_card *card, const struct nkp_part *part)
{
    const struct nkp_vk *v = (struct nkp_vk*)card;
    const struct rfb_box b = rfb_common(part->box, v->area);
    VkCommandBuffer commands = v->place->commands;
    VkDescriptorSet set;
    VkRect2D box;
    if (rfb_is_empty(b)) return;
    set = nkp_vk_find_set(v, part->straight ?
        (VkImageView)(nk_size)part->texture.ptr :
        ((const struct nkp_vk_image*)part->texture.ptr)->view, part->sharp);
    if (!set) return;
    box.offset.x = b.x0;
    box.offset.y = b.y0;
    box.extent.width = (uint32_t)(b.x1 - b.x0);
    box.extent.height = (uint32_t)(b.y1 - b.y0);
    v->call.CmdSetScissor(commands, 0, 1, &box);
    v->call.CmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS,
        v->pipelines[v->is_in_memory][part->straight]);
    v->call.CmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS,
        v->layout, 0, 1, &set, 0, 0);
    v->call.CmdDrawIndexed(commands, part->count, 1, part->first, 0, 0);
}

static void
nkp_vk_end_view(struct nkp_card *card, void *pixels, unsigned pitch,
    int is_bgra)
{
    const struct nkp_vk *v = (struct nkp_vk*)card;
    const int width = v->view.width, height = v->view.height;
    VkBufferImageCopy copy;
    VkMemoryBarrier to_read;
    int x, y;
    v->call.CmdEndRenderPass(v->place->commands);
    if (!pixels) return; /* goes to the card together with the frame */
    memset(&copy, 0, sizeof(copy));
    copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent.width = (uint32_t)width;
    copy.imageExtent.height = (uint32_t)height;
    copy.imageExtent.depth = 1;
    v->call.CmdCopyImageToBuffer(v->place->commands, v->picture.image,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, v->copy.buffer, 1, &copy);
    memset(&to_read, 0, sizeof(to_read)); /* by the processor */
    to_read.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    to_read.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_read.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    v->call.CmdPipelineBarrier(v->place->commands,
        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1,
        &to_read, 0, 0, 0, 0);
    nkp_vk_send_and_wait(v, v->place);
    for (y = 0; y < height; ++y) {
        const nk_uint *from = (const nk_uint*)v->copy.at +
            (nk_size)y * (nk_size)width;
        nk_uint *to = (nk_uint*)((char*)pixels + (nk_size)y * pitch);
        if (is_bgra) {
            memcpy(to, from, (nk_size)width * 4);
            continue;
        }
        for (x = 0; x < width; ++x) /* red and blue change their places */
            to[x] = (from[x] & 0xFF00FF00u) | (from[x] >> 16 & 0xFFu) |
                (from[x] & 0xFFu) << 16;
    }
}
