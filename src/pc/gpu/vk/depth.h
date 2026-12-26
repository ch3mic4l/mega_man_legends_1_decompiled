#ifndef PC_VK_DEPTH_H
#define PC_VK_DEPTH_H

#include <stdlib.h>
#include <string.h>

/* Developer switch, fixed for the life of the process. */
static inline int vk_depth_requested(void) {
    const char *value = getenv("MML_VK_DEPTH");
    return value && !strcmp(value, "1");
}

#ifdef MML_VK
#include "vk_device.h"

typedef struct {
    VkImage image;
    VkDeviceMemory memory;
    VkImageView view;
    VkRenderPass pass;
    VkFramebuffer fb;
    VkPipeline pipeline;
    VkShaderModule vs, fs;
    VkImageLayout layout;
    VkExtent2D size;
} VkDepthPicture;

void depth_drop(VkDepthPicture *p, VkDevice device);
void depth_clear(VkDepthPicture *p, VkCommandBuffer cmd, unsigned count, const VkClearRect *rects);
void depth_draw(VkDepthPicture *p, VkCommandBuffer cmd, unsigned first, unsigned count);
void depth_copy(VkDepthPicture *p, VkCommandBuffer cmd, VkImage to, VkImageLayout *layout);
void depth_read(VkDepthPicture *p, VkCommandBuffer cmd, VkBuffer buffer, unsigned x, unsigned y, unsigned w, unsigned h);
#endif
#endif
