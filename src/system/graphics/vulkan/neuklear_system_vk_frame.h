/*
 * neuklear_system_vk_frame.h - begins and shows a frame with Vulkan.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */

static void
nkp_vk_close(struct nkp_card *card)
{
    struct nkp_vk *v = (struct nkp_vk*)card;
    const struct nkp_vk_functions *f = &v->call;
    int i;
    if (v->queue) { /* then all functions are loaded */
        f->DeviceWaitIdle(v->device);
        nkp_stop_card(card);
        nkp_vk_remove_images(v);
        f->DestroySwapchainKHR(v->device, v->chain, 0);
        f->DestroyFramebuffer(v->device, v->picture_target, 0);
        nkp_vk_remove_image(v, &v->picture);
        nkp_vk_remove_buffer(v, &v->copy);
        nkp_vk_remove_buffer(v, &v->upload_buffer);
        for (i = 0; i < 4; ++i)
            f->DestroyPipeline(v->device, v->pipelines[i / 2][i % 2], 0);
        f->DestroyPipelineLayout(v->device, v->layout, 0);
        f->DestroyDescriptorSetLayout(v->device, v->set_layout, 0);
        f->DestroySampler(v->device, v->samplers[0], 0);
        f->DestroySampler(v->device, v->samplers[1], 0);
        f->DestroyRenderPass(v->device, v->program_pass, 0);
        f->DestroyRenderPass(v->device, v->window_pass, 0);
        f->DestroyRenderPass(v->device, v->picture_pass, 0);
        for (i = 0; i < NKP_VK_FRAMES; ++i)
            nkp_vk_remove_place(v, &v->frames[i]);
        nkp_vk_remove_place(v, &v->aside);
        nkp_vk_remove_place(v, &v->upload);
        f->DestroyCommandPool(v->device, v->pool, 0);
    } else {
        nkp_stop_card(card);
    }
    if (v->device && f->DestroyDevice) f->DestroyDevice(v->device, 0);
    if (v->surface) f->DestroySurfaceKHR(v->instance, v->surface, 0);
    if (v->instance && f->DestroyInstance) f->DestroyInstance(v->instance, 0);
    free(v);
}

/* The next image of the window, or the spare one. Returns 0 without any. */
static int
nkp_vk_get_image(struct nkp_vk *v, int width, int height)
{
    int tries;
    for (tries = 0; tries < 2; ++tries) {
        VkResult result;
        if ((v->is_stale || v->wanted_width != width ||
            v->wanted_height != height) && !nkp_vk_resize(v, width, height))
            return 0;
        if (!v->chain) break;
        result = v->call.AcquireNextImageKHR(v->device, v->chain, UINT64_MAX,
            v->frames[v->frame].has_image, VK_NULL_HANDLE, &v->image);
        if (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR) {
            v->is_stale = result != VK_SUCCESS; /* good enough for now */
            return 1;
        }
        v->is_stale = 1;
    }
    v->image = v->image_count;
    return 1;
}

static void
nkp_vk_show(struct nkp_card *card)
{
    static const struct nkp_vk_change to_show = {
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT
    };
    struct nkp_vk *v = (struct nkp_vk*)card;
    const struct nkp_vk_place *place = &v->frames[v->frame];
    VkPresentInfoKHR form;
    if (!v->is_open) return;
    v->is_open = 0;
    if (v->image == v->image_count) { /* nobody sees it */
        nkp_vk_send(v, place, 0, 0);
        return;
    }
    nkp_vk_change_layout(v, place->commands, v->images[v->image].image, 1,
        &to_show);
    nkp_vk_send(v, place, &place->has_image, &v->is_drawn[v->image]);
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    form.waitSemaphoreCount = 1;
    form.pWaitSemaphores = &v->is_drawn[v->image];
    form.swapchainCount = 1;
    form.pSwapchains = &v->chain;
    form.pImageIndices = &v->image;
    if (v->call.QueuePresentKHR(v->queue, &form) != VK_SUCCESS)
        v->is_stale = 1;
}

static void
nkp_vk_begin(struct nkp_card *card, int width, int height)
{
    static const struct nkp_vk_change to_draw = {
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        0, VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
            VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };
    struct nkp_vk *v = (struct nkp_vk*)card;
    const struct nkp_vk_place *place;
    if (v->is_open) nkp_vk_show(card); /* the last one was not ended */
    v->frame = (v->frame + 1) % NKP_VK_FRAMES;
    place = &v->frames[v->frame];
    v->call.WaitForFences(v->device, 1, &place->fence, VK_TRUE, UINT64_MAX);
    if (!nkp_vk_get_image(v, width, height)) return;
    nkp_vk_reopen(v, place);
    nkp_vk_change_layout(v, place->commands, v->image == v->image_count ?
        v->spare.image : v->images[v->image].image, 1, &to_draw);
    v->is_open = 1;
}
