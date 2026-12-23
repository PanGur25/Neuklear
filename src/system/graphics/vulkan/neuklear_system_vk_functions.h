/*
 * neuklear_system_vk_functions.h - the functions of Vulkan.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */
/* Asked from the instance. */
#define NKP_VK_INSTANCE_FUNCTIONS(F) \
    F(DestroyInstance) F(EnumeratePhysicalDevices) \
    F(GetPhysicalDeviceProperties) F(GetPhysicalDeviceFeatures) \
    F(GetPhysicalDeviceMemoryProperties) F(GetPhysicalDeviceFormatProperties) \
    F(GetPhysicalDeviceQueueFamilyProperties) \
    F(EnumerateDeviceExtensionProperties) F(CreateDevice) \
    F(GetDeviceProcAddr) F(DestroySurfaceKHR) \
    F(GetPhysicalDeviceSurfaceSupportKHR) \
    F(GetPhysicalDeviceSurfaceCapabilitiesKHR) \
    F(GetPhysicalDeviceSurfaceFormatsKHR) \
    F(GetPhysicalDeviceSurfacePresentModesKHR)

/* Asked from the device. */
#define NKP_VK_DEVICE_FUNCTIONS(F) \
    F(DestroyDevice) F(DeviceWaitIdle) F(GetDeviceQueue) F(QueueSubmit) \
    F(CreateFence) F(DestroyFence) F(WaitForFences) F(ResetFences) \
    F(CreateSemaphore) F(DestroySemaphore) \
    F(AllocateMemory) F(FreeMemory) F(MapMemory) \
    F(CreateBuffer) F(DestroyBuffer) F(GetBufferMemoryRequirements) \
    F(BindBufferMemory) F(CreateImage) F(DestroyImage) \
    F(GetImageMemoryRequirements) F(BindImageMemory) \
    F(CreateImageView) F(DestroyImageView) F(CreateSampler) F(DestroySampler) \
    F(CreateCommandPool) F(DestroyCommandPool) F(AllocateCommandBuffers) \
    F(BeginCommandBuffer) F(EndCommandBuffer) F(CmdPipelineBarrier) \
    F(CmdCopyBufferToImage) F(CmdCopyImageToBuffer) \
    F(CreateDescriptorSetLayout) F(DestroyDescriptorSetLayout) \
    F(CreateDescriptorPool) F(DestroyDescriptorPool) F(ResetDescriptorPool) \
    F(AllocateDescriptorSets) F(UpdateDescriptorSets) \
    F(CreatePipelineLayout) F(DestroyPipelineLayout) F(CreateShaderModule) \
    F(DestroyShaderModule) F(CreateGraphicsPipelines) F(DestroyPipeline) \
    F(CreateRenderPass) F(DestroyRenderPass) F(CreateFramebuffer) \
    F(DestroyFramebuffer) F(CmdBeginRenderPass) F(CmdEndRenderPass) \
    F(CmdBindPipeline) F(CmdBindDescriptorSets) F(CmdPushConstants) \
    F(CmdBindVertexBuffers) F(CmdBindIndexBuffer) F(CmdSetViewport) \
    F(CmdSetScissor) F(CmdDrawIndexed) \
    F(CreateSwapchainKHR) F(DestroySwapchainKHR) F(GetSwapchainImagesKHR) \
    F(AcquireNextImageKHR) F(QueuePresentKHR)

struct nkp_vk_functions {
    PFN_vkGetInstanceProcAddr GetInstanceProcAddr;
#define NKP_VK_MEMBER(name) PFN_vk##name name;
    NKP_VK_INSTANCE_FUNCTIONS(NKP_VK_MEMBER)
    NKP_VK_DEVICE_FUNCTIONS(NKP_VK_MEMBER)
#undef NKP_VK_MEMBER
};

static int
nkp_vk_load_instance(struct nkp_vk_functions *f, VkInstance instance)
{
#define NKP_VK_LOAD(name) \
    f->name = (PFN_vk##name)f->GetInstanceProcAddr(instance, "vk" #name); \
    if (!f->name) return 0;
    NKP_VK_INSTANCE_FUNCTIONS(NKP_VK_LOAD)
#undef NKP_VK_LOAD
    return 1;
}

static int
nkp_vk_load_device(struct nkp_vk_functions *f, VkDevice device)
{
#define NKP_VK_LOAD(name) \
    f->name = (PFN_vk##name)f->GetDeviceProcAddr(device, "vk" #name); \
    if (!f->name) return 0;
    NKP_VK_DEVICE_FUNCTIONS(NKP_VK_LOAD)
#undef NKP_VK_LOAD
    return 1;
}
