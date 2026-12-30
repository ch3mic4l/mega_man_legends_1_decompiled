/* The mask for what has no motion data: what it means is in reactive.h, how it is worked out in shaders/reactive.frag. */
#ifdef MML_VK
#include "reactive.h"

/* none, known, no record, lost (cut, new object, object jump, unresolved), semi-transparent */
const VkReactiveTable vk_reactive_tables[2] = {
    {{{0, 1, 0.1f, 1}, {0, 1, 0, 1}, {0, 1, 0.1f, 1}, {0, 1, 0.1f, 1}, {0, 1, 0.1f, 1}}, 0.1f, 0.2f, 8, 0},
    {{{0.05f, 1, 0, 1}, {0, 1, 0, 1}, {0.05f, 1, 0, 1}, {0.05f, 1, 0, 1}, {0.05f, 1, 0, 1}}, 0.1f, 0.2f, 8, 2},
};

#include "reactive_vert.spv.h"
#include "reactive_frag.spv.h"

enum { COLOUR = 2, VEIL, DEEP, IMAGES };    /* image[]: the last picture's colour, velocity picture and depth */
enum { FROM = 6 };                          /* what the shader reads */

typedef struct {
    VkReactiveTable table;
    s32 x, y, w, h, kept, deep;    /* as reactive.frag lays them out */
} Push;

void reactive_drop(VkReactive *r, VkDevice d) {
    VkPipeline cover = r->cover;
    VkShaderModule cover_fs = r->cover_fs;

    vkDestroyPipeline(d, r->pipeline, NULL);
    vkDestroyPipelineLayout(d, r->layout, NULL);
    vkDestroyShaderModule(d, r->vs, NULL);
    vkDestroyShaderModule(d, r->fs, NULL);
    vkDestroyDescriptorPool(d, r->pool, NULL);
    vkDestroyDescriptorSetLayout(d, r->set_layout, NULL);
    vkDestroySampler(d, r->sampler, NULL);
    vkDestroyFramebuffer(d, r->fb, NULL);
    vkDestroyRenderPass(d, r->pass, NULL);
    for (int i = 0; i < IMAGES; ++i) {
        vkDestroyImageView(d, r->image[i].view, NULL);
        vkDestroyImage(d, r->image[i].image, NULL);
        vkFreeMemory(d, r->image[i].memory, NULL);
    }
    memset(r, 0, sizeof(*r));
    r->cover = cover;
    r->cover_fs = cover_fs;
}

#define TRY(call) do { VkResult result = (call); if (result != VK_SUCCESS) return result; } while (0)

static VkResult make_picture(VkReactiveImage *p, const VkDev *dev, VkExtent2D size, VkFormat format, VkImageUsageFlags use,
                             VkDeviceSize *allocated) {
    VkImageCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = format,
                            .extent = {size.width, size.height, 1}, .mipLevels = 1, .arrayLayers = 1,
                            .samples = VK_SAMPLE_COUNT_1_BIT, .usage = use | VK_IMAGE_USAGE_SAMPLED_BIT};
    VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = format, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkMemoryAllocateInfo ai = {.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    VkMemoryRequirements need;
    int type;

    TRY(vkCreateImage(dev->device, &ci, NULL, &p->image));
    vkGetImageMemoryRequirements(dev->device, p->image, &need);
    type = vkdev_memory_type(dev, need.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type < 0) type = vkdev_memory_type(dev, need.memoryTypeBits, 0);
    if (type < 0) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    ai.allocationSize = need.size;
    ai.memoryTypeIndex = (u32)type;
    TRY(vkAllocateMemory(dev->device, &ai, NULL, &p->memory));
    *allocated += need.size;
    TRY(vkBindImageMemory(dev->device, p->image, p->memory, 0));
    vi.image = p->image;
    return vkCreateImageView(dev->device, &vi, NULL, &p->view);
}

static VkResult make_target(VkReactive *r, VkDevice d) {
    VkAttachmentDescription at[2];
    VkAttachmentReference to[2];
    VkImageView views[2] = {r->image[0].view, r->image[1].view};
    VkSubpassDescription sub = {.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS, .colorAttachmentCount = 2, .pColorAttachments = to};
    VkRenderPassCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, .attachmentCount = 2, .pAttachments = at,
                                 .subpassCount = 1, .pSubpasses = &sub};
    VkFramebufferCreateInfo fi = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .attachmentCount = 2, .pAttachments = views,
                                  .width = r->size.width, .height = r->size.height, .layers = 1};

    for (u32 i = 0; i < 2; ++i) {
        at[i] = (VkAttachmentDescription){.format = VK_FORMAT_R8_UNORM, .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE, .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, .finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        to[i] = (VkAttachmentReference){i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    }
    TRY(vkCreateRenderPass(d, &pi, NULL, &r->pass));
    fi.renderPass = r->pass;
    return vkCreateFramebuffer(d, &fi, NULL, &r->fb);
}

void reactive_from(VkReactive *r, VkDevice d, VkImageView colour, VkImageView velocity, VkImageView depth) {
    /* without depth the last two are never read (Push.deep), but the set holds something */
    const VkImageView views[FROM] = {colour, velocity, r->image[COLOUR].view, r->image[VEIL].view, r->deep ? depth : velocity,
                                     r->image[r->deep ? DEEP : VEIL].view};
    VkDescriptorImageInfo from[FROM];
    VkWriteDescriptorSet w = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = r->set, .descriptorCount = FROM,
                              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = from};

    for (int i = 0; i < FROM; ++i) from[i] = (VkDescriptorImageInfo){r->sampler, views[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    vkUpdateDescriptorSets(d, 1, &w, 0, NULL);
}

static VkResult make_inputs(VkReactive *r, VkDevice d, VkImageView colour, VkImageView velocity, VkImageView depth) {
    VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                              .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE};
    VkDescriptorSetLayoutBinding bind = {.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = FROM,
                                         .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT};
    VkDescriptorSetLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &bind};
    VkDescriptorPoolSize room = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FROM};
    VkDescriptorPoolCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1, .poolSizeCount = 1, .pPoolSizes = &room};
    VkDescriptorSetAllocateInfo ai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorSetCount = 1};

    TRY(vkCreateSampler(d, &si, NULL, &r->sampler));
    TRY(vkCreateDescriptorSetLayout(d, &li, NULL, &r->set_layout));
    TRY(vkCreateDescriptorPool(d, &pi, NULL, &r->pool));
    ai.descriptorPool = r->pool;
    ai.pSetLayouts = &r->set_layout;
    TRY(vkAllocateDescriptorSets(d, &ai, &r->set));
    reactive_from(r, d, colour, velocity, depth);
    return VK_SUCCESS;
}

static VkResult make_shader(VkDevice d, const uint32_t *code, size_t bytes, VkShaderModule *out) {
    VkShaderModuleCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = bytes, .pCode = code};
    return vkCreateShaderModule(d, &ci, NULL, out);
}

static VkResult make_pipeline(VkReactive *r, VkDevice d) {
    VkPushConstantRange range = {VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push)};
    VkPipelineLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1,
                                     .pSetLayouts = &r->set_layout, .pushConstantRangeCount = 1, .pPushConstantRanges = &range};
    VkPipelineShaderStageCreateInfo stages[2] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .pName = "main"}};
    VkPipelineVertexInputStateCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                                                 .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkViewport view = {0, 0, (float)r->size.width, (float)r->size.height, 0, 1};
    VkRect2D all = {.extent = r->size};
    VkPipelineViewportStateCreateInfo vp = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1,
                                            .pViewports = &view, .scissorCount = 1, .pScissors = &all};
    VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1};
    VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                                               .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
    VkPipelineColorBlendAttachmentState ba[2] = {{.colorWriteMask = VK_COLOR_COMPONENT_R_BIT}, {.colorWriteMask = VK_COLOR_COMPONENT_R_BIT}};
    VkPipelineColorBlendStateCreateInfo cb = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 2,
                                              .pAttachments = ba};
    VkGraphicsPipelineCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .stageCount = 2, .pStages = stages,
                                       .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vp,
                                       .pRasterizationState = &rs, .pMultisampleState = &ms, .pColorBlendState = &cb, .renderPass = r->pass};

    TRY(vkCreatePipelineLayout(d, &li, NULL, &r->layout));
    TRY(make_shader(d, reactive_vert_spv, sizeof(reactive_vert_spv), &r->vs));
    TRY(make_shader(d, reactive_frag_spv, sizeof(reactive_frag_spv), &r->fs));
    stages[0].module = r->vs;
    stages[1].module = r->fs;
    ci.layout = r->layout;
    return vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1, &ci, NULL, &r->pipeline);
}

VkResult reactive_make(VkReactive *r, const VkDev *dev, VkExtent2D size, VkImageView colour, VkImageView velocity, VkImageView depth,
                       VkDeviceSize *allocated) {
    const VkImageUsageFlags mask = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

    r->size = size;
    r->deep = depth != VK_NULL_HANDLE;
    TRY(make_picture(&r->image[0], dev, size, VK_FORMAT_R8_UNORM, mask, allocated));
    TRY(make_picture(&r->image[1], dev, size, VK_FORMAT_R8_UNORM, mask, allocated));
    TRY(make_picture(&r->image[COLOUR], dev, size, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT, allocated));
    TRY(make_picture(&r->image[VEIL], dev, size, VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_USAGE_TRANSFER_DST_BIT, allocated));
    if (r->deep) TRY(make_picture(&r->image[DEEP], dev, size, VK_FORMAT_R32_SFLOAT, VK_IMAGE_USAGE_TRANSFER_DST_BIT, allocated));
    TRY(make_target(r, dev->device));
    TRY(make_inputs(r, dev->device, colour, velocity, depth));
    return make_pipeline(r, dev->device);
}

static void to_layout(VkReactiveImage *p, VkCommandBuffer cmd, VkImageLayout layout) {
    VkImageMemoryBarrier b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = p->layout ? VK_ACCESS_MEMORY_WRITE_BIT : 0,
                              .dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT, .oldLayout = p->layout,
                              .newLayout = layout, .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                              .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .image = p->image,
                              .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 0, NULL, 1, &b);
    p->layout = layout;
}

void reactive_build(VkReactive *r, VkCommandBuffer cmd, unsigned x, unsigned y, const VkReactiveTable *table) {
    Push push = {*table, (s32)x, (s32)y, (s32)r->size.width, (s32)r->size.height, r->kept, r->deep};
    VkRenderPassBeginInfo bi = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, .renderPass = r->pass, .framebuffer = r->fb,
                                .renderArea = {.extent = r->size}};

    to_layout(&r->image[0], cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    to_layout(&r->image[1], cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    to_layout(&r->image[COLOUR], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    to_layout(&r->image[VEIL], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (r->deep) to_layout(&r->image[DEEP], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    vkCmdBeginRenderPass(cmd, &bi, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r->pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, r->layout, 0, 1, &r->set, 0, NULL);
    vkCmdPushConstants(cmd, r->layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    vkCmdEndRenderPass(cmd);
    to_layout(&r->image[0], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    to_layout(&r->image[1], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    r->built = 1;
}

void reactive_keep(VkReactive *r, VkCommandBuffer cmd, VkImage colour, VkImage velocity, VkImage depth, unsigned x, unsigned y) {
    VkImageCopy c = {.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .srcOffset = {(s32)x, (s32)y, 0},
                     .dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .extent = {r->size.width, r->size.height, 1}};

    to_layout(&r->image[COLOUR], cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyImage(cmd, colour, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r->image[COLOUR].image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    to_layout(&r->image[VEIL], cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyImage(cmd, velocity, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r->image[VEIL].image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    if (r->deep) {
        to_layout(&r->image[DEEP], cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyImage(cmd, depth, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, r->image[DEEP].image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    }
    r->kept = 1;
}

void reactive_read(VkReactive *r, VkCommandBuffer cmd, int mask, VkBuffer buffer) {
    VkBufferImageCopy c = {.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {r->size.width, r->size.height, 1}};
    VkMemoryBarrier host = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
                            .dstAccessMask = VK_ACCESS_HOST_READ_BIT};

    to_layout(&r->image[mask], cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    vkCmdCopyImageToBuffer(cmd, r->image[mask].image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer, 1, &c);
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &host, 0, NULL, 0, NULL);
    to_layout(&r->image[mask], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

/* ---- a display page's world ----------------------------------------------------------------------------------- */

VkResult world_make(VkWorldPage *p, const VkDev *dev, VkExtent2D size, VkDeviceSize *allocated) {
    const VkImageUsageFlags to = VK_IMAGE_USAGE_TRANSFER_DST_BIT;

    TRY(make_picture(&p->colour, dev, size, VK_FORMAT_R8G8B8A8_UNORM, to | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, allocated));
    TRY(make_picture(&p->depth, dev, size, VK_FORMAT_R32_SFLOAT, to | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, allocated));
    TRY(make_picture(&p->motion, dev, size, VK_FORMAT_R32G32_SFLOAT, to, allocated));
    return make_picture(&p->velocity, dev, size, VK_FORMAT_R16G16B16A16_SFLOAT, to | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, allocated);
}

void world_drop(VkWorldPage *p, VkDevice d) {
    VkReactiveImage *all[4] = {&p->colour, &p->depth, &p->motion, &p->velocity};

    for (int i = 0; i < 4; ++i) {
        vkDestroyImageView(d, all[i]->view, NULL);
        vkDestroyImage(d, all[i]->image, NULL);
        vkFreeMemory(d, all[i]->memory, NULL);
    }
    memset(p, 0, sizeof(*p));
}

void world_take(VkWorldPage *p, VkCommandBuffer cmd, VkExtent2D size, VkImage colour, VkImage depth, VkImage velocity, unsigned y) {
    const VkImageLayout from = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, to = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    const VkImageSubresourceLayers one = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    const VkImageCopy c = {one, {0, (s32)y, 0}, one, {0, 0, 0}, {size.width, size.height, 1}};
    /* the first two channels in the format the upscalers take: every device can blit both formats (the specification's table) */
    const VkImageBlit b = {one, {{0, (s32)y, 0}, {(s32)size.width, (s32)(y + size.height), 1}}, one,
                           {{0, 0, 0}, {(s32)size.width, (s32)size.height, 1}}};
    VkReactiveImage *all[4] = {&p->colour, &p->depth, &p->motion, &p->velocity};

    for (int i = 0; i < 4; ++i) to_layout(all[i], cmd, to);
    vkCmdCopyImage(cmd, colour, from, p->colour.image, to, 1, &c);
    vkCmdCopyImage(cmd, depth, from, p->depth.image, to, 1, &c);
    vkCmdCopyImage(cmd, velocity, from, p->velocity.image, to, 1, &c);
    vkCmdBlitImage(cmd, velocity, from, p->motion.image, to, 1, &b, VK_FILTER_NEAREST);
    for (int i = 0; i < 4; ++i) to_layout(all[i], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

void world_was(VkWorldPage *p, VkReactive *r, VkCommandBuffer cmd) {
    VkReactiveImage *read[3] = {&p->colour, &p->velocity, &p->depth};

    for (int i = 0; i < 3; ++i) to_layout(read[i], cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    reactive_keep(r, cmd, p->colour.image, p->velocity.image, p->depth.image, 0, 0);
    for (int i = 0; i < 3; ++i) to_layout(read[i], cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
#else /* !MML_VK */
typedef int reactive_not_built;
#endif
