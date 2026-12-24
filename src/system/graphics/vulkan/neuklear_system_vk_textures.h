/*
 * neuklear_system_vk_textures.h - pictures on the card with Vulkan.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 *
 * Ours are known by a struct nkp_vk_image, those of the program by a
 * VkImageView; nkp_part.straight tells them apart.
 */

#define NKP_VK_LEVELS 16

/* Puts one level after the other into the buffer. */
static void
nkp_vk_fill_levels(const struct nkp_vk_buffer *buffer, VkBufferImageCopy *copies,
    int levels, struct nkp_level *l)
{
    nk_size offset = 0;
    int i;
    memset(copies, 0, sizeof(*copies) * (size_t)levels);
    for (i = 0; i < levels; ++i) {
        nk_size size;
        if (i) nkp_next_level(l);
        size = (nk_size)l->width * (nk_size)l->height * 4;
        memcpy((char*)buffer->at + offset, l->pixels, size);
        copies[i].bufferOffset = offset;
        copies[i].imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        copies[i].imageSubresource.mipLevel = (uint32_t)i;
        copies[i].imageSubresource.layerCount = 1;
        copies[i].imageExtent.width = (uint32_t)l->width;
        copies[i].imageExtent.height = (uint32_t)l->height;
        copies[i].imageExtent.depth = 1;
        offset += size;
    }
}

/* Copies the levels into the buffer and from there into the image. Returns 0 and
 * changes nothing without memory. */
static int
nkp_vk_upload(const struct nkp_vk *v, VkImage image, int is_new,
    struct nkp_vk_buffer *buffer, const nk_byte *rgba, int width, int height,
    int levels)
{
    static const struct nkp_vk_change to_write[2] = {{
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        0, VK_ACCESS_TRANSFER_WRITE_BIT, /* after the last one that reads it */
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT
    }, {
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        0, VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT
    }};
    static const struct nkp_vk_change to_read = {
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
    };
    const struct nkp_vk_place *place = &v->upload;
    VkBufferImageCopy copies[NKP_VK_LEVELS];
    struct nkp_level l;
    /* all smaller copies together are a third as large as the picture; a long
     * and narrow one needs up to as much again */
    if (!nkp_vk_make_room(v, buffer, (nk_size)width * (nk_size)height *
            (levels > 1 ? 8 : 4), VK_BUFFER_USAGE_TRANSFER_SRC_BIT) ||
        !nkp_first_level(&l, rgba, width, height, levels)) return 0;
    nkp_vk_fill_levels(buffer, copies, levels, &l);
    free(l.room);
    nkp_vk_reopen(v, place);
    nkp_vk_change_layout(v, place->commands, image, levels, &to_write[is_new]);
    v->call.CmdCopyBufferToImage(place->commands, buffer->buffer, image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (uint32_t)levels, copies);
    nkp_vk_change_layout(v, place->commands, image, levels, &to_read);
    nkp_vk_send_and_wait(v, place);
    return 1;
}

static nk_handle
nkp_vk_add_texture(struct nkp_card *card, const nk_byte *rgba, int width,
    int height, int has_smaller)
{
    const struct nkp_vk *v = (struct nkp_vk*)card;
    const int levels = has_smaller ? nkp_count_levels(width, height) : 1;
    VkPhysicalDeviceProperties about;
    struct nkp_vk_buffer buffer;
    struct nkp_vk_image *texture;
    int ok;
    v->call.GetPhysicalDeviceProperties(v->device_card, &about);
    if (levels > NKP_VK_LEVELS ||
        (uint32_t)width > about.limits.maxImageDimension2D ||
        (uint32_t)height > about.limits.maxImageDimension2D)
        return nk_handle_ptr(0);
    memset(&buffer, 0, sizeof(buffer));
    texture = (struct nkp_vk_image*)calloc(1, sizeof(*texture));
    if (!texture) return nk_handle_ptr(0);
    ok = nkp_vk_add_image(v, texture, width, height, levels,
            VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT |
            VK_IMAGE_USAGE_TRANSFER_DST_BIT) &&
        nkp_vk_upload(v, texture->image, 1, &buffer, rgba, width, height, levels);
    nkp_vk_remove_buffer(v, &buffer);
    if (ok) return nk_handle_ptr(texture);
    nkp_vk_remove_image(v, texture);
    free(texture);
    return nk_handle_ptr(0);
}

/* The queue does one thing after the other, so what is drawn already keeps the old
 * pixels. The buffer stays for the next time. */
static int
nkp_vk_update_texture(struct nkp_card *card, nk_handle texture, const nk_byte *rgba,
    int width, int height, int with_smaller)
{
    struct nkp_vk *v = (struct nkp_vk*)card;
    return nkp_vk_upload(v, ((struct nkp_vk_image*)texture.ptr)->image, 0,
        &v->upload_buffer, rgba, width, height,
        with_smaller ? nkp_count_levels(width, height) : 1);
}

static void
nkp_vk_remove_texture(struct nkp_card *card, nk_handle texture)
{
    const struct nkp_vk *v = (struct nkp_vk*)card;
    v->call.DeviceWaitIdle(v->device);
    nkp_vk_remove_image(v, (struct nkp_vk_image*)texture.ptr);
    free(texture.ptr);
}

static nk_handle
nkp_vk_find_texture(struct nkp_card *card, nk_handle image)
{
    (void)card;
    return image;
}
