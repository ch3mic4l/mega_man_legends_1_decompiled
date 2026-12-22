/* The Vulkan presenter (present.h). One frame at a time: the picture goes into a host buffer (vkpresent_draw), then one command
 * buffer copies it into an image and draws it as a quad on the swapchain's image (vkpresent_show). The quad is a render pass on
 * the window's image, so later layers (an upscaler's passes before it, the overlay's items after it) are more draws, not
 * another path. Written from the Vulkan specification (Khronos, public). */
#ifdef MML_VK

#include "present.h"

#include "vk_device.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "present_frag.spv.h"
#include "present_vert.spv.h"

#define PICTURE_FORMAT VK_FORMAT_R8G8B8A8_UNORM
#define MAX_IMAGES 16u
#define GPU_TIMEOUT_NS 2000000000ull    /* a frame of one quad that takes longer: the device hangs */
#define IMAGE_TIMEOUT_NS 20000000ull    /* a little over one 60 Hz field: the wait for a free image of a visible window */
#define SUBOPTIMAL_FRAMES 30u           /* a window system that calls every swapchain suboptimal gets no new one each frame */

typedef struct {
    s32 place[4];
    s32 window[2];
    s32 picture[2];
    s32 smooth;
} Push;

typedef struct {
    u8 r, g, b, a;
} Rgba8;

/* the picture as it comes in */
typedef struct {
    u8 r, g, b;
} Rgb8;

typedef struct {
    VkImage image;
    VkImageView view;
    VkFramebuffer fb;
    VkSemaphore drawn;      /* one per image: it is free again when the same image is acquired again */
} Target;

struct VkPresent {
    VkDev dev;
    VkPresentConfig config;
    char error[256];
    VkSurfaceFormatKHR format;
    VkRenderPass pass;
    VkShaderModule vs, fs;
    VkSampler sampler;
    VkDescriptorSetLayout dsl;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDescriptorPool dpool;
    VkDescriptorSet dset;
    VkCommandPool cpool;
    VkCommandBuffer cmd;
    VkFence fence;
    VkSemaphore acquired;
    int pending;            /* the fence belongs to a submitted frame */
    /* the picture */
    u32 pic_w, pic_h;
    VkImage pic;
    VkImageView pic_view;
    VkDeviceMemory pic_mem, buf_mem;
    VkBuffer buf;
    Rgba8 *map;
    /* the swapchain */
    VkSwapchainKHR chain;
    VkExtent2D extent;
    u32 count, asked_w, asked_h, frames, chains;
    int stale, starved;
    Target target[MAX_IMAGES];
    /* tests */
    int capture, captured;
    VkBuffer shot;
    VkDeviceMemory shot_mem;
    u8 *shot_map;
    u8 *shot_rgba;
};

static u32 test_faults;
static int test_capture;
static VkPresent *test_current;

void vkpresent_test_faults(u32 faults) {
    test_faults = faults;
}

void vkpresent_test_capture(int on) {
    test_capture = on;
}

VkPresent *vkpresent_test_current(void) {
    return test_current;
}

u32 vkpresent_test_swapchains(const VkPresent *p) {
    return p->chains;
}

static int fault(u32 which) {
    int hit = (test_faults & which) != 0;

    test_faults &= ~which;
    return hit;
}

static int fail(VkPresent *p, const char *what, VkResult r) {
    const char *name = r == VK_ERROR_DEVICE_LOST ? "the device was lost" : r == VK_ERROR_SURFACE_LOST_KHR ? "the window's surface was lost"
                       : r == VK_TIMEOUT ? "the device does not answer" : "failed";

    snprintf(p->error, sizeof(p->error), "%s: %s (%d)", what, name, (int)r);
    return 0;
}

static int ok(VkPresent *p, VkResult r, const char *what) {
    return r == VK_SUCCESS ? 1 : fail(p, what, r);
}

/* SDL_render.c's UpdateLogicalPresentation as a rule: the same float operations, then the whole pixels its half-pixel
 * offsets come out as when drawn (floor). */
void vkpresent_fit_rect(VkPresentFit fit, u32 w, u32 h, u32 window_w, u32 window_h, VkPresentRect *out) {
    const float lw = (float)w, lh = (float)h, ow = (float)window_w, oh = (float)window_h;
    const float want = lw / lh, real = ow / oh;
    float rw = ow, rh = oh;

    if (fit == VKPRESENT_FIT_INTEGER) {
        u32 scale = want > real ? window_w / w : window_h / h;

        if (scale < 1) {
            scale = 1;
        }
        rw = lw * (float)scale;
        rh = lh * (float)scale;
    } else if (fit == VKPRESENT_FIT_ASPECT && fabsf(want - real) >= 0.0001f) {
        if (want > real) {
            rh = floorf(lh * (ow / lw));
        } else {
            rw = floorf(lw * (oh / lh));
        }
    }
    out->w = (s32)rw;
    out->h = (s32)rh;
    out->x = (s32)floorf((ow - rw) / 2.0f);
    out->y = (s32)floorf((oh - rh) / 2.0f);
}

/* ---- memory --------------------------------------------------------------------------------------------------- */

static int allocate(VkPresent *p, const VkMemoryRequirements *req, VkMemoryPropertyFlags flags, VkDeviceMemory *mem) {
    VkMemoryAllocateInfo ai;
    int type = vkdev_memory_type(&p->dev, req->memoryTypeBits, flags);

    if (type < 0 && flags == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
        type = vkdev_memory_type(&p->dev, req->memoryTypeBits, 0);
    }
    if (type < 0) {
        return fail(p, "finding memory", VK_ERROR_OUT_OF_DEVICE_MEMORY);
    }
    memset(&ai, 0, sizeof(ai));
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req->size;
    ai.memoryTypeIndex = (u32)type;
    if (!ok(p, vkAllocateMemory(p->dev.device, &ai, NULL, mem), "vkAllocateMemory")) {
        *mem = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

/* a mapped, coherent buffer */
static int make_buffer(VkPresent *p, VkDeviceSize size, VkBufferUsageFlags usage, VkBuffer *buf, VkDeviceMemory *mem, void **map) {
    VkBufferCreateInfo ci;
    VkMemoryRequirements req;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    ci.size = size;
    ci.usage = usage;
    if (!ok(p, vkCreateBuffer(p->dev.device, &ci, NULL, buf), "vkCreateBuffer")) {
        *buf = VK_NULL_HANDLE;
        return 0;
    }
    vkGetBufferMemoryRequirements(p->dev.device, *buf, &req);
    return allocate(p, &req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, mem)
           && ok(p, vkBindBufferMemory(p->dev.device, *buf, *mem, 0), "vkBindBufferMemory")
           && ok(p, vkMapMemory(p->dev.device, *mem, 0, VK_WHOLE_SIZE, 0, map), "vkMapMemory");
}

static int make_view(VkPresent *p, VkImage image, VkFormat format, VkImageView *view) {
    VkImageViewCreateInfo ci;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ci.image = image;
    ci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    ci.format = format;
    ci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    ci.subresourceRange.levelCount = 1;
    ci.subresourceRange.layerCount = 1;
    if (!ok(p, vkCreateImageView(p->dev.device, &ci, NULL, view), "vkCreateImageView")) {
        *view = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

/* ---- the picture ---------------------------------------------------------------------------------------------- */

static void drop_picture(VkPresent *p) {
    VkDevice d = p->dev.device;

    vkDestroyImageView(d, p->pic_view, NULL);
    vkDestroyImage(d, p->pic, NULL);
    vkFreeMemory(d, p->pic_mem, NULL);
    vkDestroyBuffer(d, p->buf, NULL);
    vkFreeMemory(d, p->buf_mem, NULL);
    p->pic_view = VK_NULL_HANDLE;
    p->pic = VK_NULL_HANDLE;
    p->buf = VK_NULL_HANDLE;
    p->pic_mem = p->buf_mem = VK_NULL_HANDLE;
    p->map = NULL;
    p->pic_w = p->pic_h = 0;
}

/* the image and its host buffer at w x h; called with no frame in flight */
static int make_picture(VkPresent *p, u32 w, u32 h) {
    VkImageCreateInfo ci;
    VkMemoryRequirements req;
    VkDescriptorImageInfo ii;
    VkWriteDescriptorSet wr;
    void *map = NULL;

    if (p->pic_w == w && p->pic_h == h) {
        return 1;
    }
    drop_picture(p);
    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = PICTURE_FORMAT;
    ci.extent.width = w;
    ci.extent.height = h;
    ci.extent.depth = 1;
    ci.mipLevels = 1;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (!ok(p, vkCreateImage(p->dev.device, &ci, NULL, &p->pic), "vkCreateImage")) {
        p->pic = VK_NULL_HANDLE;
        return 0;
    }
    vkGetImageMemoryRequirements(p->dev.device, p->pic, &req);
    if (!allocate(p, &req, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &p->pic_mem)
        || !ok(p, vkBindImageMemory(p->dev.device, p->pic, p->pic_mem, 0), "vkBindImageMemory")
        || !make_view(p, p->pic, PICTURE_FORMAT, &p->pic_view)
        || !make_buffer(p, (VkDeviceSize)w * h * sizeof(Rgba8), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &p->buf, &p->buf_mem, &map)) {
        return 0;
    }
    p->map = map;
    ii.sampler = p->sampler;
    ii.imageView = p->pic_view;
    ii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    memset(&wr, 0, sizeof(wr));
    wr.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    wr.dstSet = p->dset;
    wr.descriptorCount = 1;
    wr.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wr.pImageInfo = &ii;
    vkUpdateDescriptorSets(p->dev.device, 1, &wr, 0, NULL);
    p->pic_w = w;
    p->pic_h = h;
    return 1;
}

/* ---- the swapchain -------------------------------------------------------------------------------------------- */

static void drop_targets(VkPresent *p) {
    VkDevice d = p->dev.device;
    u32 i;

    for (i = 0; i < p->count; i++) {
        vkDestroyFramebuffer(d, p->target[i].fb, NULL);
        vkDestroyImageView(d, p->target[i].view, NULL);
        vkDestroySemaphore(d, p->target[i].drawn, NULL);
    }
    memset(p->target, 0, sizeof(p->target));
    p->count = 0;
    vkDestroyBuffer(d, p->shot, NULL);
    vkFreeMemory(d, p->shot_mem, NULL);
    p->shot = VK_NULL_HANDLE;
    p->shot_mem = VK_NULL_HANDLE;
    p->shot_map = NULL;
    p->captured = 0;
}

/* the frame before is finished */
static int wait_frame(VkPresent *p) {
    if (!p->pending) {
        return 1;
    }
    if (!ok(p, vkWaitForFences(p->dev.device, 1, &p->fence, VK_TRUE, GPU_TIMEOUT_NS), "waiting for the last picture")
        || !ok(p, vkResetFences(p->dev.device, 1, &p->fence), "vkResetFences")) {
        return 0;
    }
    p->pending = 0;
    return 1;
}

/* The pictures are paced by the caller (60 a second), not by the display: MAILBOX never waits and never tears, IMMEDIATE never
 * waits; FIFO, the one every driver has, waits for the display. */
static VkPresentModeKHR present_mode(VkPresent *p) {
    static const VkPresentModeKHR order[2] = {VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR};
    VkPresentModeKHR modes[16];
    u32 n = 16, i, k;

    if (vkGetPhysicalDeviceSurfacePresentModesKHR(p->dev.physical, p->dev.surface, &n, modes) >= 0) {
        for (k = 0; k < 2; k++) {
            for (i = 0; i < n; i++) {
                if (modes[i] == order[k]) {
                    return modes[i];
                }
            }
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

static u32 clamp_u32(u32 v, u32 lo, u32 hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

/* a swapchain for a window of w x h pixels in place of the present one. 1 also when the window has no area: then there is
 * none (p->chain is null). 0: lost. */
static int make_chain(VkPresent *p, u32 w, u32 h) {
    VkDevice d = p->dev.device;
    VkSurfaceCapabilitiesKHR caps;
    VkSwapchainCreateInfoKHR ci;
    VkSwapchainKHR old = p->chain, chain = VK_NULL_HANDLE;
    VkImage images[MAX_IMAGES];
    VkResult r;
    void *map = NULL;
    u32 i, n = MAX_IMAGES;

    if (!wait_frame(p) || !ok(p, vkDeviceWaitIdle(d), "vkDeviceWaitIdle")) {
        return 0;
    }
    drop_targets(p);
    r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(p->dev.physical, p->dev.surface, &caps);
    if (!ok(p, r, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR")) {
        return 0;
    }
    if (w == 0 || h == 0) {     /* minimised, whatever the surface says */
        p->extent.width = p->extent.height = 0;
    } else if (caps.currentExtent.width != 0xFFFFFFFFu) {
        p->extent = caps.currentExtent;
    } else {
        p->extent.width = clamp_u32(w, caps.minImageExtent.width, caps.maxImageExtent.width);
        p->extent.height = clamp_u32(h, caps.minImageExtent.height, caps.maxImageExtent.height);
    }
    p->asked_w = w;
    p->asked_h = h;
    p->stale = p->starved = 0;
    p->frames = 0;
    if (p->extent.width != 0 && p->extent.height != 0) {
        memset(&ci, 0, sizeof(ci));
        ci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        ci.surface = p->dev.surface;
        ci.minImageCount = caps.minImageCount + 1;
        if (caps.maxImageCount != 0 && ci.minImageCount > caps.maxImageCount) {
            ci.minImageCount = caps.maxImageCount;
        }
        ci.imageFormat = p->format.format;
        ci.imageColorSpace = p->format.colorSpace;
        ci.imageExtent = p->extent;
        ci.imageArrayLayers = 1;
        ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (p->capture ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0u);
        ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        ci.preTransform = caps.currentTransform;
        /* opaque where the window system has it, else the first way it offers (the picture's alpha is 1 all over) */
        ci.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) != 0
                                ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
                                : (VkCompositeAlphaFlagBitsKHR)(caps.supportedCompositeAlpha & (~caps.supportedCompositeAlpha + 1u));
        ci.presentMode = present_mode(p);
        ci.clipped = VK_TRUE;
        ci.oldSwapchain = old;
        r = vkCreateSwapchainKHR(d, &ci, NULL, &chain);
        if (r != VK_SUCCESS) {
            chain = VK_NULL_HANDLE;
        }
    } else {
        r = VK_SUCCESS;
    }
    vkDestroySwapchainKHR(d, old, NULL);
    p->chain = chain;
    if (!ok(p, r, "vkCreateSwapchainKHR")) {
        return 0;
    }
    if (chain == VK_NULL_HANDLE) {
        return 1;
    }
    p->chains++;
    r = vkGetSwapchainImagesKHR(d, chain, &n, images);
    if (!ok(p, r, "vkGetSwapchainImagesKHR")) {     /* VK_INCOMPLETE too: more than MAX_IMAGES */
        return 0;
    }
    for (i = 0; i < n; i++) {
        Target *t = &p->target[i];
        VkFramebufferCreateInfo fi;
        VkSemaphoreCreateInfo si;

        p->count = i + 1;       /* what drop_targets must look at */
        t->image = images[i];
        if (!make_view(p, images[i], p->format.format, &t->view)) {
            return 0;
        }
        memset(&fi, 0, sizeof(fi));
        fi.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fi.renderPass = p->pass;
        fi.attachmentCount = 1;
        fi.pAttachments = &t->view;
        fi.width = p->extent.width;
        fi.height = p->extent.height;
        fi.layers = 1;
        memset(&si, 0, sizeof(si));
        si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        if (!ok(p, vkCreateFramebuffer(d, &fi, NULL, &t->fb), "vkCreateFramebuffer")) {
            t->fb = VK_NULL_HANDLE;
            return 0;
        }
        if (!ok(p, vkCreateSemaphore(d, &si, NULL, &t->drawn), "vkCreateSemaphore")) {
            t->drawn = VK_NULL_HANDLE;
            return 0;
        }
    }
    if (p->capture) {
        if (!make_buffer(p, (VkDeviceSize)p->extent.width * p->extent.height * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &p->shot,
                         &p->shot_mem, &map)) {
            return 0;
        }
        p->shot_map = map;
    }
    return 1;
}

/* ---- a frame -------------------------------------------------------------------------------------------------- */

int vkpresent_draw(VkPresent *p, const u8 *rgb, u32 w, u32 h, u32 window_w, u32 window_h) {
    const Rgb8 *in = (const Rgb8 *)rgb;
    u32 i;

    if (!wait_frame(p) || !make_picture(p, w, h)) {
        return -1;
    }
    for (i = 0; i < w * h; i++) {
        p->map[i].r = in[i].r;
        p->map[i].g = in[i].g;
        p->map[i].b = in[i].b;
        p->map[i].a = 255;
    }
    if (p->stale || p->chain == VK_NULL_HANDLE || p->asked_w != window_w || p->asked_h != window_h) {
        return make_chain(p, window_w, window_h) ? 0 : -1;
    }
    return 0;
}

static void image_barrier(VkPresent *p, VkImage image, VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dst,
                          VkPipelineStageFlags before, VkPipelineStageFlags after) {
    VkImageMemoryBarrier b;

    memset(&b, 0, sizeof(b));
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b.srcAccessMask = src;
    b.dstAccessMask = dst;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.levelCount = 1;
    b.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(p->cmd, before, after, 0, 0, NULL, 0, NULL, 1, &b);
}

static int record(VkPresent *p, const Target *t) {
    VkCommandBufferBeginInfo bi;
    VkBufferImageCopy c;
    VkRenderPassBeginInfo rb;
    VkClearValue black;
    VkViewport vp;
    VkRect2D sc;
    VkPresentRect at;
    Push push;

    if (!ok(p, vkResetCommandBuffer(p->cmd, 0), "vkResetCommandBuffer")) {
        return 0;
    }
    memset(&bi, 0, sizeof(bi));
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!ok(p, vkBeginCommandBuffer(p->cmd, &bi), "vkBeginCommandBuffer")) {
        return 0;
    }
    image_barrier(p, p->pic, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
                  VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    memset(&c, 0, sizeof(c));
    c.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    c.imageSubresource.layerCount = 1;
    c.imageExtent.width = p->pic_w;
    c.imageExtent.height = p->pic_h;
    c.imageExtent.depth = 1;
    vkCmdCopyBufferToImage(p->cmd, p->buf, p->pic, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    image_barrier(p, p->pic, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                  VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    memset(&black, 0, sizeof(black));
    black.color.float32[3] = 1.0f;
    memset(&rb, 0, sizeof(rb));
    rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rb.renderPass = p->pass;
    rb.framebuffer = t->fb;
    rb.renderArea.extent = p->extent;
    rb.clearValueCount = 1;
    rb.pClearValues = &black;
    vkCmdBeginRenderPass(p->cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
    vkpresent_fit_rect(p->config.fit, p->pic_w, p->pic_h, p->extent.width, p->extent.height, &at);
    if (at.w > 0 && at.h > 0) {     /* a window a pixel wide can leave the picture no line */
        memset(&vp, 0, sizeof(vp));
        vp.width = (float)p->extent.width;
        vp.height = (float)p->extent.height;
        vp.maxDepth = 1.0f;
        memset(&sc, 0, sizeof(sc));
        sc.extent = p->extent;
        push.place[0] = at.x;
        push.place[1] = at.y;
        push.place[2] = at.w;
        push.place[3] = at.h;
        push.window[0] = (s32)p->extent.width;
        push.window[1] = (s32)p->extent.height;
        push.picture[0] = (s32)p->pic_w;
        push.picture[1] = (s32)p->pic_h;
        push.smooth = p->config.smooth;
        vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->pipeline);
        vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->layout, 0, 1, &p->dset, 0, NULL);
        vkCmdSetViewport(p->cmd, 0, 1, &vp);
        vkCmdSetScissor(p->cmd, 0, 1, &sc);
        vkCmdPushConstants(p->cmd, p->layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
        vkCmdDraw(p->cmd, 4, 1, 0, 0);
    }
    vkCmdEndRenderPass(p->cmd);
    if (p->capture) {       /* the pass left the image in TRANSFER_SRC */
        VkMemoryBarrier mb;

        c.imageExtent.width = p->extent.width;
        c.imageExtent.height = p->extent.height;
        vkCmdCopyImageToBuffer(p->cmd, t->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, p->shot, 1, &c);
        image_barrier(p, t->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, 0, 0,
                      VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
        memset(&mb, 0, sizeof(mb));
        mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    }
    return ok(p, vkEndCommandBuffer(p->cmd), "vkEndCommandBuffer");
}

static VkResult acquire(VkPresent *p, u32 *image) {
    if (fault(VKPRESENT_FAULT_ACQUIRE_OLD)) {
        return VK_ERROR_OUT_OF_DATE_KHR;
    }
    if (fault(VKPRESENT_FAULT_NO_IMAGE)) {
        return VK_TIMEOUT;
    }
    if (fault(VKPRESENT_FAULT_SURFACE_LOST)) {
        return VK_ERROR_SURFACE_LOST_KHR;
    }
    return vkAcquireNextImageKHR(p->dev.device, p->chain, p->starved ? 0 : IMAGE_TIMEOUT_NS, p->acquired, VK_NULL_HANDLE, image);
}

int vkpresent_show(VkPresent *p) {
    const VkPipelineStageFlags at_output = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si;
    VkPresentInfoKHR pi;
    VkResult r;
    Target *t;
    u32 image = 0;

    if (p->chain == VK_NULL_HANDLE) {
        return 0;
    }
    r = acquire(p, &image);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) {    /* the window changed since vkpresent_draw */
        if (!make_chain(p, p->asked_w, p->asked_h)) {
            return -1;
        }
        if (p->chain == VK_NULL_HANDLE) {
            return 0;
        }
        r = acquire(p, &image);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) {    /* still changing: the next picture asks again */
            p->stale = 1;
            return 0;
        }
    }
    if (r == VK_TIMEOUT || r == VK_NOT_READY) {
        /* A covered window may never get an image back. The game must keep its speed: do not wait again until one is free. */
        p->starved = 1;
        return 0;
    }
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
        fail(p, "asking for a picture of the window", r);
        return -1;
    }
    p->starved = 0;
    p->frames++;
    if (r == VK_SUBOPTIMAL_KHR && p->frames > SUBOPTIMAL_FRAMES) {
        p->stale = 1;
    }
    t = &p->target[image];
    if (!record(p, t)) {
        return -1;
    }
    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = &p->acquired;
    si.pWaitDstStageMask = &at_output;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &p->cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &t->drawn;
    r = fault(VKPRESENT_FAULT_DEVICE_LOST) ? VK_ERROR_DEVICE_LOST : vkQueueSubmit(p->dev.queue, 1, &si, p->fence);
    if (!ok(p, r, "drawing the picture")) {
        return -1;
    }
    p->pending = 1;
    p->captured = p->capture;
    memset(&pi, 0, sizeof(pi));
    pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores = &t->drawn;
    pi.swapchainCount = 1;
    pi.pSwapchains = &p->chain;
    pi.pImageIndices = &image;
    r = vkQueuePresentKHR(p->dev.queue, &pi);
    if (fault(VKPRESENT_FAULT_PRESENT_OLD)) {
        r = VK_ERROR_OUT_OF_DATE_KHR;
    }
    if (r == VK_ERROR_OUT_OF_DATE_KHR) {
        p->stale = 1;       /* this picture may not have reached the window; the next one is 1/60 s away */
        return 0;
    }
    if (r == VK_SUBOPTIMAL_KHR) {
        p->stale = p->stale || p->frames > SUBOPTIMAL_FRAMES;
        return 1;
    }
    if (r != VK_SUCCESS) {
        fail(p, "showing the picture", r);
        return -1;
    }
    return 1;
}

const u8 *vkpresent_test_shown(VkPresent *p, u32 *w, u32 *h) {
    u32 n = p->extent.width * p->extent.height, i;
    int bgr = p->format.format == VK_FORMAT_B8G8R8A8_UNORM;
    u8 *out;

    if (!p->captured || !wait_frame(p)) {
        return NULL;
    }
    out = realloc(p->shot_rgba, (size_t)n * 4u);
    if (out == NULL) {
        return NULL;
    }
    p->shot_rgba = out;
    memcpy(out, p->shot_map, (size_t)n * 4u);
    for (i = 0; bgr && i < n; i++) {
        u8 b = out[i * 4u];

        out[i * 4u] = out[i * 4u + 2u];
        out[i * 4u + 2u] = b;
    }
    *w = p->extent.width;
    *h = p->extent.height;
    return out;
}

/* ---- set-up --------------------------------------------------------------------------------------------------- */

/* A plain 8-bit format: the picture's bytes are display values already, so an sRGB format would brighten them. */
static int choose_format(VkPresent *p) {
    VkSurfaceFormatKHR *list;
    u32 n = 0, i;
    int found = 0;

    if (vkGetPhysicalDeviceSurfaceFormatsKHR(p->dev.physical, p->dev.surface, &n, NULL) != VK_SUCCESS || n == 0) {
        return fail(p, "vkGetPhysicalDeviceSurfaceFormatsKHR", VK_ERROR_FORMAT_NOT_SUPPORTED);
    }
    list = malloc(n * sizeof(*list));
    if (list == NULL) {
        return fail(p, "listing the window's formats", VK_ERROR_OUT_OF_HOST_MEMORY);
    }
    if (vkGetPhysicalDeviceSurfaceFormatsKHR(p->dev.physical, p->dev.surface, &n, list) >= 0) {
        for (i = 0; i < n && !found; i++) {
            if ((list[i].format == VK_FORMAT_B8G8R8A8_UNORM || list[i].format == VK_FORMAT_R8G8B8A8_UNORM)
                && list[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                p->format = list[i];
                found = 1;
            }
        }
    }
    free(list);
    return found ? 1 : fail(p, "finding a plain 8-bit format for the window", VK_ERROR_FORMAT_NOT_SUPPORTED);
}

static int make_pass(VkPresent *p) {
    VkAttachmentDescription att;
    VkAttachmentReference ref;
    VkSubpassDescription sub;
    VkSubpassDependency dep[2];
    VkRenderPassCreateInfo ci;

    memset(&att, 0, sizeof(att));
    att.format = p->format.format;
    att.samples = VK_SAMPLE_COUNT_1_BIT;
    att.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    att.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    att.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    att.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    att.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    att.finalLayout = p->capture ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    ref.attachment = 0;
    ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    memset(&sub, 0, sizeof(sub));
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &ref;
    memset(dep, 0, sizeof(dep));
    dep[0].srcSubpass = VK_SUBPASS_EXTERNAL;    /* the layout change waits for the acquired image */
    dep[0].srcStageMask = dep[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dep[1].dstSubpass = VK_SUBPASS_EXTERNAL;    /* the capture's copy */
    dep[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep[1].dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
    dep[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dep[1].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    ci.attachmentCount = 1;
    ci.pAttachments = &att;
    ci.subpassCount = 1;
    ci.pSubpasses = &sub;
    ci.dependencyCount = p->capture ? 2 : 1;
    ci.pDependencies = dep;
    if (!ok(p, vkCreateRenderPass(p->dev.device, &ci, NULL, &p->pass), "vkCreateRenderPass")) {
        p->pass = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

static int make_shader(VkPresent *p, const uint32_t *code, size_t bytes, VkShaderModule *out) {
    VkShaderModuleCreateInfo ci;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = bytes;
    ci.pCode = code;
    if (!ok(p, vkCreateShaderModule(p->dev.device, &ci, NULL, out), "vkCreateShaderModule")) {
        *out = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

/* the sampler, the descriptor set (written by make_picture) and the pipeline layout */
static int make_layout(VkPresent *p) {
    VkDevice d = p->dev.device;
    VkSamplerCreateInfo sc;
    VkDescriptorSetLayoutBinding bind;
    VkDescriptorSetLayoutCreateInfo dl;
    VkPushConstantRange range;
    VkPipelineLayoutCreateInfo pl;
    VkDescriptorPoolSize psize;
    VkDescriptorPoolCreateInfo dp;
    VkDescriptorSetAllocateInfo da;

    memset(&sc, 0, sizeof(sc));
    sc.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sc.magFilter = sc.minFilter = VK_FILTER_LINEAR;     /* the sharp filter reads texels without it (present.frag) */
    sc.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sc.addressModeU = sc.addressModeV = sc.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    memset(&bind, 0, sizeof(bind));
    bind.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bind.descriptorCount = 1;
    bind.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    memset(&dl, 0, sizeof(dl));
    dl.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dl.bindingCount = 1;
    dl.pBindings = &bind;
    if (!ok(p, vkCreateSampler(d, &sc, NULL, &p->sampler), "vkCreateSampler")) {
        p->sampler = VK_NULL_HANDLE;
        return 0;
    }
    if (!ok(p, vkCreateDescriptorSetLayout(d, &dl, NULL, &p->dsl), "vkCreateDescriptorSetLayout")) {
        p->dsl = VK_NULL_HANDLE;
        return 0;
    }
    range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    range.offset = 0;
    range.size = sizeof(Push);
    memset(&pl, 0, sizeof(pl));
    pl.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pl.setLayoutCount = 1;
    pl.pSetLayouts = &p->dsl;
    pl.pushConstantRangeCount = 1;
    pl.pPushConstantRanges = &range;
    if (!ok(p, vkCreatePipelineLayout(d, &pl, NULL, &p->layout), "vkCreatePipelineLayout")) {
        p->layout = VK_NULL_HANDLE;
        return 0;
    }
    psize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    psize.descriptorCount = 1;
    memset(&dp, 0, sizeof(dp));
    dp.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dp.maxSets = 1;
    dp.poolSizeCount = 1;
    dp.pPoolSizes = &psize;
    if (!ok(p, vkCreateDescriptorPool(d, &dp, NULL, &p->dpool), "vkCreateDescriptorPool")) {
        p->dpool = VK_NULL_HANDLE;
        return 0;
    }
    memset(&da, 0, sizeof(da));
    da.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    da.descriptorPool = p->dpool;
    da.descriptorSetCount = 1;
    da.pSetLayouts = &p->dsl;
    return ok(p, vkAllocateDescriptorSets(d, &da, &p->dset), "vkAllocateDescriptorSets");
}

/* a strip of four corners made in the vertex shader; no blending, no depth */
static int make_pipeline(VkPresent *p) {
    VkPipelineShaderStageCreateInfo stages[2];
    VkPipelineVertexInputStateCreateInfo vi;
    VkPipelineInputAssemblyStateCreateInfo ia;
    VkPipelineViewportStateCreateInfo vp;
    VkPipelineRasterizationStateCreateInfo rs;
    VkPipelineMultisampleStateCreateInfo ms;
    VkPipelineColorBlendAttachmentState ba;
    VkPipelineColorBlendStateCreateInfo cb;
    const VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo ds;
    VkGraphicsPipelineCreateInfo ci;

    memset(stages, 0, sizeof(stages));
    stages[0].sType = stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = p->vs;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = p->fs;
    stages[0].pName = stages[1].pName = "main";
    memset(&vi, 0, sizeof(vi));
    vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    memset(&ia, 0, sizeof(ia));
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    memset(&vp, 0, sizeof(vp));
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = vp.scissorCount = 1;
    memset(&rs, 0, sizeof(rs));
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    memset(&ms, 0, sizeof(ms));
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    memset(&ba, 0, sizeof(ba));
    ba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    memset(&cb, 0, sizeof(cb));
    cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments = &ba;
    memset(&ds, 0, sizeof(ds));
    ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    ds.dynamicStateCount = 2;
    ds.pDynamicStates = dyn;
    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    ci.stageCount = 2;
    ci.pStages = stages;
    ci.pVertexInputState = &vi;
    ci.pInputAssemblyState = &ia;
    ci.pViewportState = &vp;
    ci.pRasterizationState = &rs;
    ci.pMultisampleState = &ms;
    ci.pColorBlendState = &cb;
    ci.pDynamicState = &ds;
    ci.layout = p->layout;
    ci.renderPass = p->pass;
    if (!ok(p, vkCreateGraphicsPipelines(p->dev.device, VK_NULL_HANDLE, 1, &ci, NULL, &p->pipeline), "vkCreateGraphicsPipelines")) {
        p->pipeline = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

static int make_commands(VkPresent *p) {
    VkDevice d = p->dev.device;
    VkCommandPoolCreateInfo pi;
    VkCommandBufferAllocateInfo ai;
    VkFenceCreateInfo fi;
    VkSemaphoreCreateInfo si;

    memset(&pi, 0, sizeof(pi));
    pi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pi.queueFamilyIndex = p->dev.queue_family;
    if (!ok(p, vkCreateCommandPool(d, &pi, NULL, &p->cpool), "vkCreateCommandPool")) {
        p->cpool = VK_NULL_HANDLE;
        return 0;
    }
    memset(&ai, 0, sizeof(ai));
    ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool = p->cpool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    if (!ok(p, vkAllocateCommandBuffers(d, &ai, &p->cmd), "vkAllocateCommandBuffers")) {
        return 0;
    }
    memset(&fi, 0, sizeof(fi));
    fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (!ok(p, vkCreateFence(d, &fi, NULL, &p->fence), "vkCreateFence")) {
        p->fence = VK_NULL_HANDLE;
        return 0;
    }
    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    if (!ok(p, vkCreateSemaphore(d, &si, NULL, &p->acquired), "vkCreateSemaphore")) {
        p->acquired = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

static int make_surface(void *user, VkInstance instance, VkSurfaceKHR *surface) {
    const VkPresentConfig *c = user;
    uint64_t made = 0;

    if (!c->make_surface(c->user, instance, &made)) {
        return 0;
    }
    *surface = (VkSurfaceKHR)made;
    return 1;
}

VkPresent *vkpresent_open(const VkPresentConfig *config, char *err, size_t err_size) {
    VkPresent *p;
    VkDevWindow window;

    if (fault(VKPRESENT_FAULT_OPEN)) {
        snprintf(err, err_size, "a test asked for this failure");
        return NULL;
    }
    p = calloc(1, sizeof(*p));
    if (p == NULL) {
        snprintf(err, err_size, "out of memory");
        return NULL;
    }
    p->config = *config;
    p->capture = test_capture;
    window.extensions = config->extensions;
    window.extension_count = config->extension_count;
    window.make_surface = make_surface;
    window.user = &p->config;
    if (vkdev_open_surface(&p->dev, PICTURE_FORMAT, NULL, &window, err, err_size) != 0) {
        free(p);
        return NULL;
    }
    if (!choose_format(p) || !make_pass(p) || !make_shader(p, present_vert_spv, sizeof(present_vert_spv), &p->vs)
        || !make_shader(p, present_frag_spv, sizeof(present_frag_spv), &p->fs) || !make_layout(p) || !make_pipeline(p)
        || !make_commands(p)) {
        snprintf(err, err_size, "%s on %s", p->error, p->dev.props.deviceName);
        vkpresent_close(p);
        return NULL;
    }
    test_current = p;
    return p;
}

void vkpresent_close(VkPresent *p) {
    VkDevice d;

    if (p == NULL) {
        return;
    }
    d = p->dev.device;
    vkDeviceWaitIdle(d);        /* a lost device answers at once */
    drop_targets(p);
    vkDestroySwapchainKHR(d, p->chain, NULL);
    drop_picture(p);
    vkDestroySemaphore(d, p->acquired, NULL);
    vkDestroyFence(d, p->fence, NULL);
    vkDestroyCommandPool(d, p->cpool, NULL);
    vkDestroyPipeline(d, p->pipeline, NULL);
    vkDestroyDescriptorPool(d, p->dpool, NULL);
    vkDestroyPipelineLayout(d, p->layout, NULL);
    vkDestroyDescriptorSetLayout(d, p->dsl, NULL);
    vkDestroySampler(d, p->sampler, NULL);
    vkDestroyShaderModule(d, p->vs, NULL);
    vkDestroyShaderModule(d, p->fs, NULL);
    vkDestroyRenderPass(d, p->pass, NULL);
    vkdev_close(&p->dev);
    if (test_current == p) {
        test_current = NULL;
    }
    free(p->shot_rgba);
    free(p);
}

const char *vkpresent_error(const VkPresent *p) {
    return p->error;
}

const char *vkpresent_device_name(const VkPresent *p) {
    return p->dev.props.deviceName;
}

#else /* !MML_VK */
#include "present.h"

#include <stdio.h>

VkPresent *vkpresent_open(const VkPresentConfig *config, char *err, size_t err_size) {
    (void)config;
    snprintf(err, err_size, "this build has no Vulkan (make pc-vk-game)");
    return NULL;
}

int vkpresent_draw(VkPresent *p, const u8 *rgb, u32 w, u32 h, u32 window_w, u32 window_h) {
    (void)p, (void)rgb, (void)w, (void)h, (void)window_w, (void)window_h;
    return -1;
}

int vkpresent_show(VkPresent *p) {
    (void)p;
    return -1;
}

void vkpresent_close(VkPresent *p) {
    (void)p;
}

const char *vkpresent_error(const VkPresent *p) {
    (void)p;
    return "";
}

const char *vkpresent_device_name(const VkPresent *p) {
    (void)p;
    return "";
}
#endif
