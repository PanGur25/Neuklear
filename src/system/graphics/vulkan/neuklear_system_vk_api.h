/*
 * neuklear_system_vk_api.h - Vulkan for programs that use neuklear_system.h,
 * which includes this file itself if NK_SYSTEM_VULKAN is defined, everywhere the
 * same. For Windows and Linux. The headers of Vulkan are needed, nothing has to
 * be linked: the library is loaded while the program runs.
 *
 * As with OpenGL: draw between nk_system_begin_frame() and
 * nk_system_end_frame(), the interface is laid over it. Here the graphics card
 * always draws the interface, so NK_INCLUDE_VERTEX_BUFFER_OUTPUT is needed.
 */

/* At the beginning of a frame the commands are open. Put yours in, with "pass"
 * and "target" what is to be seen: that pass clears colour and depth, so it
 * needs two clear values. End it before nk_system_end_frame(). Without any
 * drawing of yours give the interface a background that is not transparent.
 *
 * Ask in every frame: the target is always another one, and after the window has
 * changed its size width and height are too. Pipelines made for the pass stay
 * valid. All features that the card has are on, but robustBufferAccess.
 *
 * nk_image_ptr() with a VkImageView of your own shows it in the interface, a
 * view of a scene for example; in programs with 64 bits only. Its layout has to
 * be VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL. Before you destroy something that
 * was drawn, call nk_system_wait_vulkan(): the card works on up to two frames at
 * once. */
struct nk_system_vulkan {
    PFN_vkGetInstanceProcAddr get_function; /* for all other functions */
    VkInstance instance; /* of version 1.0 */
    VkPhysicalDevice card;
    VkDevice device;
    VkQueue queue;
    uint32_t family; /* of the queue */

    VkCommandBuffer commands;
    VkRenderPass pass;
    VkFramebuffer target;
    VkFormat color_format, depth_format; /* with 8 bits of stencil */
    int width, height; /* of the target */
    int frame; /* 0 or 1: for what the card may still read from last time */
};

NK_API struct nk_system *nk_system_open_vulkan(const char *title, int width,
    int height);
/* Returns 0 if the window is not one with Vulkan. */
NK_API int nk_system_get_vulkan(struct nk_system *p,
    struct nk_system_vulkan *v);
NK_API void nk_system_wait_vulkan(struct nk_system *p);
