/*
 * neuklear_system_vk.h - Vulkan behind a window. neuklear_system_graphics.h
 * includes this file itself, it is not meant to be included by programs.
 */
#include "neuklear_system_vk_shaders.h"
#include "neuklear_system_vk_functions.h"
#if defined(_WIN32)
#include "neuklear_system_vk_win32.h"
#else
#include "neuklear_system_vk_xlib.h"
#endif

#define NKP_VK_FRAMES 2 /* the card may still work on the last one */
#define NKP_VK_IMAGES 8 /* the most that a window may have */
#define NKP_VK_TEXTURES 2048 /* different ones in one view */

/* A buffer that the processor fills or reads. */
struct nkp_vk_buffer {
    VkBuffer buffer;
    VkDeviceMemory memory;
    void *at;
    VkDeviceSize room;
};

struct nkp_vk_image {
    VkImage image;
    VkDeviceMemory memory; /* 0 for the images of the window */
    VkImageView view;
};

/* Commands that are written by the processor while the card still executes the
 * ones of another place. */
struct nkp_vk_place {
    VkCommandBuffer commands;
    VkFence fence; /* signalled when the card has finished */
    VkSemaphore has_image;
    struct nkp_vk_buffer corners, order;
    VkDescriptorPool pool;
    VkImageView textures[NKP_VK_TEXTURES]; /* of this view */
    int sharp[NKP_VK_TEXTURES]; /* and how each is read */
    VkDescriptorSet sets[NKP_VK_TEXTURES];
    int texture_count;
};

struct nkp_vk {
    struct nkp_card card;
    struct nkp_vk_functions call;
    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice device_card;
    VkPhysicalDeviceMemoryProperties memory;
    VkDevice device;
    VkQueue queue;
    uint32_t family;
    VkSurfaceFormatKHR color;
    VkFormat depth_format;
    VkPresentModeKHR mode;

    VkCommandPool pool;
    struct nkp_vk_place frames[NKP_VK_FRAMES];
    struct nkp_vk_place aside; /* for views that go into memory */
    struct nkp_vk_place upload; /* for textures */
    struct nkp_vk_buffer upload_buffer; /* for pictures that change */

    VkSampler samplers[2]; /* the second for sharp pictures */
    VkDescriptorSetLayout set_layout;
    VkPipelineLayout layout;
    /* of the program, of the interface over it, of a view for memory */
    VkRenderPass program_pass, window_pass, picture_pass;
    /* first for the window, then for memory; the second of each for straight
     * colours */
    VkPipeline pipelines[2][2];

    VkSwapchainKHR chain;
    struct nkp_vk_image images[NKP_VK_IMAGES], depth;
    /* one more to draw to while the window has none, when it is minimised */
    struct nkp_vk_image spare;
    VkFramebuffer targets[NKP_VK_IMAGES+1];
    VkSemaphore is_drawn[NKP_VK_IMAGES];
    uint32_t image_count;
    uint32_t image; /* of this frame; image_count stands for the spare one */
    int width, height; /* of all of them */
    int wanted_width, wanted_height; /* what they were made for */
    int is_stale; /* the window does not fit any more */
    int frame;
    int is_open; /* between nkp_vk_begin() and nkp_vk_show() */

    struct nkp_vk_image picture; /* a view that goes into memory */
    VkFramebuffer picture_target;
    int picture_width, picture_height;
    struct nkp_vk_buffer copy; /* and is copied from here */

    struct nkp_view view; /* the one that is drawn now */
    struct rfb_box area; /* the part of it that is in the target */
    struct nkp_vk_place *place;
    int is_in_memory;
};

#include "neuklear_system_vk_basics.h"
#include "neuklear_system_vk_device.h"
#include "neuklear_system_vk_pipeline.h"
#include "neuklear_system_vk_window.h"
#include "neuklear_system_vk_frame.h"
#include "neuklear_system_vk_textures.h"
#include "neuklear_system_vk_draw.h"

/* ------------------------------------------------------------------- open */

static const struct nkp_card_calls nkp_vk_calls = {
    nkp_vk_close,
    nkp_vk_begin,
    nkp_vk_show,
    nkp_vk_add_texture,
    nkp_vk_update_texture,
    nkp_vk_remove_texture,
    nkp_vk_find_texture,
    nkp_vk_start_view,
    nkp_vk_draw,
    nkp_vk_end_view
};

static struct nkp_renderer*
nkp_vk_open(struct nkp_wish *wish, const struct nkp_native *native)
{
    struct nkp_vk *v = (struct nkp_vk*)calloc(1, sizeof(*v));
    (void)wish;
    if (!v) return 0;
    v->card.call = &nkp_vk_calls;
    nkp_start_card(&v->card);
    if (nkp_vk_add_instance(v) && nkp_vk_add_surface(
            v->call.GetInstanceProcAddr, v->instance, native, &v->surface) &&
        nkp_vk_choose_card(v) && nkp_vk_choose_formats(v) &&
        nkp_vk_add_device(v) && nkp_vk_add_places(v) &&
        nkp_vk_add_passes(v) && nkp_vk_add_layout(v) &&
        nkp_vk_add_pipelines(v)) return nkp_use_card(&v->card);
    nkp_vk_close(&v->card);
    return 0;
}

NK_API struct nk_system*
nk_system_open_vulkan(const char *title, int width, int height)
{
    return nkp_open_with(title, width, height, nkp_vk_open);
}

static struct nkp_vk*
nkp_vk_of(const struct nk_system *p)
{
    struct nkp_card *card = nkp_get_card(p);
    return card && card->call == &nkp_vk_calls ? (struct nkp_vk*)card : 0;
}

NK_API int
nk_system_get_vulkan(struct nk_system *p, struct nk_system_vulkan *info)
{
    const struct nkp_vk *v = nkp_vk_of(p);
    memset(info, 0, sizeof(*info));
    if (!v) return 0;
    info->get_function = v->call.GetInstanceProcAddr;
    info->instance = v->instance;
    info->card = v->device_card;
    info->device = v->device;
    info->queue = v->queue;
    info->family = v->family;
    info->commands = v->frames[v->frame].commands;
    info->pass = v->program_pass;
    info->target = v->targets[v->image];
    info->color_format = v->color.format;
    info->depth_format = v->depth_format;
    info->width = v->width;
    info->height = v->height;
    info->frame = v->frame;
    return 1;
}

NK_API void
nk_system_wait_vulkan(struct nk_system *p)
{
    const struct nkp_vk *v = nkp_vk_of(p);
    if (v) v->call.DeviceWaitIdle(v->device);
}
