/*
 * neuklear_system_vk_pipeline.h - how the card has to draw with Vulkan.
 * neuklear_system_vk.h includes this file itself, it is not meant to be included
 * by programs.
 */
#define NKP_VK_PICTURE_FORMAT VK_FORMAT_B8G8R8A8_UNORM

/* ----------------------------------------------------------------- passes */

/* A pass that draws into colour and, if it has a format, depth. */
static VkRenderPass
nkp_vk_new_pass(const struct nkp_vk *v, VkFormat color, VkFormat depth,
    VkAttachmentLoadOp load, VkImageLayout from, VkImageLayout to)
{
    const VkPipelineStageFlags drawing =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
        VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    VkAttachmentDescription parts[2];
    VkAttachmentReference color_place, depth_place;
    VkSubpassDescription only;
    VkSubpassDependency order[2];
    VkRenderPassCreateInfo form;
    VkRenderPass pass = VK_NULL_HANDLE;
    memset(parts, 0, sizeof(parts));
    parts[0].format = color;
    parts[0].samples = VK_SAMPLE_COUNT_1_BIT;
    parts[0].loadOp = load;
    parts[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    parts[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    parts[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    parts[0].initialLayout = from;
    parts[0].finalLayout = to;
    parts[1] = parts[0];
    parts[1].format = depth;
    parts[1].loadOp = parts[1].stencilLoadOp =
        load == VK_ATTACHMENT_LOAD_OP_CLEAR ? load :
        VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    parts[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    parts[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    parts[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    color_place.attachment = 0;
    color_place.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    depth_place.attachment = 1;
    depth_place.layout = parts[1].finalLayout;
    memset(&only, 0, sizeof(only));
    only.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    only.colorAttachmentCount = 1;
    only.pColorAttachments = &color_place;
    if (depth) only.pDepthStencilAttachment = &depth_place;
    /* after what was drawn before, and before what comes next */
    memset(order, 0, sizeof(order));
    order[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    order[0].srcStageMask = order[0].dstStageMask = drawing;
    order[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    order[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    order[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    order[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    order[1].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
        VK_PIPELINE_STAGE_TRANSFER_BIT;
    order[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    order[1].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    form.attachmentCount = depth ? 2 : 1;
    form.pAttachments = parts;
    form.subpassCount = 1;
    form.pSubpasses = &only;
    form.dependencyCount = 2;
    form.pDependencies = order;
    if (v->call.CreateRenderPass(v->device, &form, 0, &pass) != VK_SUCCESS)
        return VK_NULL_HANDLE;
    return pass;
}

static int
nkp_vk_add_passes(struct nkp_vk *v)
{
    const VkImageLayout drawing = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    v->program_pass = nkp_vk_new_pass(v, v->color.format, v->depth_format,
        VK_ATTACHMENT_LOAD_OP_CLEAR, VK_IMAGE_LAYOUT_UNDEFINED, drawing);
    v->window_pass = nkp_vk_new_pass(v, v->color.format, v->depth_format,
        VK_ATTACHMENT_LOAD_OP_LOAD, drawing, drawing);
    v->picture_pass = nkp_vk_new_pass(v, NKP_VK_PICTURE_FORMAT,
        VK_FORMAT_UNDEFINED, VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    return v->program_pass && v->window_pass && v->picture_pass;
}

/* ---------------------------------------------------------------- shaders */

/* What the shaders get: four numbers for the place, one texture. */
static int
nkp_vk_add_layout(struct nkp_vk *v)
{
    VkSamplerCreateInfo sampler;
    VkDescriptorSetLayoutBinding texture;
    VkDescriptorSetLayoutCreateInfo set;
    VkPushConstantRange place;
    VkPipelineLayoutCreateInfo form;
    memset(&sampler, 0, sizeof(sampler));
    sampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler.magFilter = sampler.minFilter = VK_FILTER_LINEAR;
    sampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler.addressModeU = sampler.addressModeV = sampler.addressModeW =
        VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.maxLod = 1000;
    if (v->call.CreateSampler(v->device, &sampler, 0, &v->samplers[0]) !=
        VK_SUCCESS) return 0;
    sampler.magFilter = VK_FILTER_NEAREST;
    if (v->call.CreateSampler(v->device, &sampler, 0, &v->samplers[1]) !=
        VK_SUCCESS) return 0;
    memset(&texture, 0, sizeof(texture));
    texture.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    texture.descriptorCount = 1;
    texture.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    memset(&set, 0, sizeof(set));
    set.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    set.bindingCount = 1;
    set.pBindings = &texture;
    if (v->call.CreateDescriptorSetLayout(v->device, &set, 0, &v->set_layout) !=
        VK_SUCCESS) return 0;
    place.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    place.offset = 0;
    place.size = 4 * sizeof(float);
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    form.setLayoutCount = 1;
    form.pSetLayouts = &v->set_layout;
    form.pushConstantRangeCount = 1;
    form.pPushConstantRanges = &place;
    return v->call.CreatePipelineLayout(v->device, &form, 0, &v->layout) ==
        VK_SUCCESS;
}

static VkShaderModule
nkp_vk_new_shader(const struct nkp_vk *v, const uint32_t *code, size_t size)
{
    VkShaderModuleCreateInfo form;
    VkShaderModule shader = VK_NULL_HANDLE;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    form.codeSize = size;
    form.pCode = code;
    if (v->call.CreateShaderModule(v->device, &form, 0, &shader) != VK_SUCCESS)
        return VK_NULL_HANDLE;
    return shader;
}

static VkPipeline
nkp_vk_new_pipeline(const struct nkp_vk *v, VkRenderPass pass,
    VkShaderModule vertices, VkShaderModule pixels)
{
    static const VkVertexInputBindingDescription corner =
        {0, sizeof(struct nkp_vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    static const VkVertexInputAttributeDescription parts[] = {
        {0, 0, VK_FORMAT_R32G32_SFLOAT, NK_OFFSETOF(struct nkp_vertex, at)},
        {1, 0, VK_FORMAT_R32G32_SFLOAT, NK_OFFSETOF(struct nkp_vertex, uv)},
        {2, 0, VK_FORMAT_R8G8B8A8_UNORM, NK_OFFSETOF(struct nkp_vertex, color)}
    };
    static const VkDynamicState changing[] = {VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineShaderStageCreateInfo stages[2];
    VkPipelineVertexInputStateCreateInfo input;
    VkPipelineInputAssemblyStateCreateInfo triangles;
    VkPipelineViewportStateCreateInfo viewport;
    VkPipelineRasterizationStateCreateInfo raster;
    VkPipelineMultisampleStateCreateInfo samples;
    VkPipelineDepthStencilStateCreateInfo depth;
    VkPipelineColorBlendAttachmentState blending;
    VkPipelineColorBlendStateCreateInfo blend;
    VkPipelineDynamicStateCreateInfo dynamic;
    VkGraphicsPipelineCreateInfo form;
    VkPipeline pipeline = VK_NULL_HANDLE;

    memset(stages, 0, sizeof(stages));
    stages[0].sType = stages[1].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertices;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = pixels;
    stages[0].pName = stages[1].pName = "main";
    memset(&input, 0, sizeof(input));
    input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    input.vertexBindingDescriptionCount = 1;
    input.pVertexBindingDescriptions = &corner;
    input.vertexAttributeDescriptionCount = 3;
    input.pVertexAttributeDescriptions = parts;
    memset(&triangles, 0, sizeof(triangles));
    triangles.sType =
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    triangles.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    memset(&viewport, 0, sizeof(viewport));
    viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport.viewportCount = viewport.scissorCount = 1;
    memset(&raster, 0, sizeof(raster));
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.lineWidth = 1;
    memset(&samples, 0, sizeof(samples));
    samples.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    samples.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    memset(&depth, 0, sizeof(depth)); /* all tests are off */
    depth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    memset(&blending, 0, sizeof(blending));
    blending.blendEnable = VK_TRUE;
    blending.srcColorBlendFactor = blending.srcAlphaBlendFactor =
        VK_BLEND_FACTOR_ONE;
    blending.dstColorBlendFactor = blending.dstAlphaBlendFactor =
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blending.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
        VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
        VK_COLOR_COMPONENT_A_BIT;
    memset(&blend, 0, sizeof(blend));
    blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments = &blending;
    memset(&dynamic, 0, sizeof(dynamic));
    dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = changing;
    memset(&form, 0, sizeof(form));
    form.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    form.stageCount = 2;
    form.pStages = stages;
    form.pVertexInputState = &input;
    form.pInputAssemblyState = &triangles;
    form.pViewportState = &viewport;
    form.pRasterizationState = &raster;
    form.pMultisampleState = &samples;
    form.pDepthStencilState = &depth;
    form.pColorBlendState = &blend;
    form.pDynamicState = &dynamic;
    form.layout = v->layout;
    form.renderPass = pass;
    if (v->call.CreateGraphicsPipelines(v->device, VK_NULL_HANDLE, 1, &form, 0,
        &pipeline) != VK_SUCCESS) return VK_NULL_HANDLE;
    return pipeline;
}

static int
nkp_vk_add_pipelines(struct nkp_vk *v)
{
    VkShaderModule vertices = nkp_vk_new_shader(v, nkp_vk_vertices,
        sizeof(nkp_vk_vertices));
    VkShaderModule pixels[2];
    int i, straight, ok;
    pixels[0] = nkp_vk_new_shader(v, nkp_vk_pixels, sizeof(nkp_vk_pixels));
    pixels[1] = nkp_vk_new_shader(v, nkp_vk_straight_pixels,
        sizeof(nkp_vk_straight_pixels));
    ok = vertices && pixels[0] && pixels[1];
    for (i = 0; i < 2 && ok; ++i) {
        for (straight = 0; straight < 2 && ok; ++straight) {
            v->pipelines[i][straight] = nkp_vk_new_pipeline(v, i ?
                v->picture_pass : v->window_pass, vertices, pixels[straight]);
            ok = v->pipelines[i][straight] != VK_NULL_HANDLE;
        }
    }
    v->call.DestroyShaderModule(v->device, vertices, 0);
    v->call.DestroyShaderModule(v->device, pixels[0], 0);
    v->call.DestroyShaderModule(v->device, pixels[1], 0);
    return ok;
}
