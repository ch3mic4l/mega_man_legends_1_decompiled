/* A pixel is the last solid write in GP0 order, with no visibility test.
 * Each corner contributes 1/max(SZ,1), interpolated in screen space. Without
 * a complete record (including lines and rectangles) a solid write stores 0.
 * The same shader discards holes and mask refusals. Blended fragments leave
 * the background alone, including the STP case on a textured polygon.
 * Fills and accepted uploads clear their footprint. Copies are native colour
 * transfers with no projection, so they too clear, even over scaled samples.
 * The image spans VRAM at the drawing scale (including Smooth edges). Both
 * display buffers retain exactly the regions whose colour survives. A reset
 * fills both, and a device or scale rebuild uploads all VRAM, clearing both. */
#ifdef MML_VK
#include "depth.h"
void depth_drop(VkDepthPicture *p, VkDevice d) {
    vkDestroyPipeline(d, p->pipeline, NULL);
    vkDestroyShaderModule(d, p->vs, NULL);
    vkDestroyShaderModule(d, p->fs, NULL);
    vkDestroyFramebuffer(d, p->fb, NULL);
    vkDestroyRenderPass(d, p->pass, NULL);
    vkDestroyImageView(d, p->view, NULL);
    vkDestroyImage(d, p->image, NULL);
    vkFreeMemory(d, p->memory, NULL);
    memset(p, 0, sizeof(*p));
}

static void transition_image(VkImage image, VkImageLayout *from, VkCommandBuffer cmd, VkImageLayout layout) {
    VkImageMemoryBarrier barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = *from ? VK_ACCESS_MEMORY_WRITE_BIT : 0;
    barrier.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    barrier.oldLayout = *from;
    barrier.newLayout = *from = layout;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = barrier.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                         0, 0, NULL, 0, NULL, 1, &barrier);
}

static void transition(VkDepthPicture *p, VkCommandBuffer cmd, VkImageLayout layout) {
    transition_image(p->image, &p->layout, cmd, layout);
}

static void begin(VkDepthPicture *p, VkCommandBuffer cmd) {
    VkRenderPassBeginInfo info = {0};
    transition(p, cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    info.renderPass = p->pass;
    info.framebuffer = p->fb;
    info.renderArea.extent = p->size;
    vkCmdBeginRenderPass(cmd, &info, VK_SUBPASS_CONTENTS_INLINE);
}

void depth_clear(VkDepthPicture *p, VkCommandBuffer cmd, unsigned count, const VkClearRect *rects) {
    VkClearAttachment zero = {0};
    zero.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    begin(p, cmd);
    vkCmdClearAttachments(cmd, 1, &zero, count, rects);
    vkCmdEndRenderPass(cmd);
}

/* Keep the viewport, scissor, descriptors, push constants and vertex buffer
 * of the colour draw. This pass must precede the next texture snapshot. */
void depth_draw(VkDepthPicture *p, VkCommandBuffer cmd, unsigned first, unsigned count) {
    depth_draw_with(p, cmd, p->pipeline, first, count);
}

void depth_draw_with(VkDepthPicture *p, VkCommandBuffer cmd, VkPipeline pipeline, unsigned first, unsigned count) {
    begin(p, cmd);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdDraw(cmd, count, 1, first, 0);
    vkCmdEndRenderPass(cmd);
}

void depth_sample(VkDepthPicture *p, VkCommandBuffer cmd) {
    transition(p, cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

/* The whole picture into another image of the same size and format. */
void depth_source(VkDepthPicture *p, VkCommandBuffer cmd) {
    transition(p, cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
}

void depth_copy(VkDepthPicture *p, VkCommandBuffer cmd, VkImage to, VkImageLayout *layout) {
    VkImageCopy copy = {0};
    transition(p, cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    transition_image(to, layout, cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copy.srcSubresource.aspectMask = copy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copy.srcSubresource.layerCount = copy.dstSubresource.layerCount = 1;
    copy.extent.width = p->size.width;
    copy.extent.height = p->size.height;
    copy.extent.depth = 1;
    vkCmdCopyImage(cmd, p->image, p->layout, to, *layout, 1, &copy);
}

void depth_read(VkDepthPicture *p, VkCommandBuffer cmd, VkBuffer buffer, unsigned x, unsigned y, unsigned w, unsigned h) {
    VkBufferImageCopy region = {0};
    transition(p, cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageOffset.x = (int)x;
    region.imageOffset.y = (int)y;
    region.imageExtent.width = w;
    region.imageExtent.height = h;
    region.imageExtent.depth = 1;
    vkCmdCopyImageToBuffer(cmd, p->image, p->layout, buffer, 1, &region);
    /* the fence alone does not make the copy visible to the host's read */
    VkMemoryBarrier host = {0};
    host.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    host.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    host.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &host, 0, NULL, 0, NULL);
}
#else /* !MML_VK */
typedef int depth_not_built;
#endif
