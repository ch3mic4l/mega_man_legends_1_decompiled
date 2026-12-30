/* The Vulkan presenter (present.h). One frame at a time: the picture goes into an image, from a host buffer (vkpresent_draw) or
 * straight from the Vulkan GPU's VRAM image on the same device (vkpresent_draw_vram; docs/design-2.0/scale-play.md); then one
 * command buffer draws it as a quad on the swapchain's image and the overlay's items over it (vkpresent_show). Between the two
 * lies the one place for filters of the whole picture (picture_filters). Written from the Vulkan specification (Khronos,
 * public). */
#include "present.h"

#include <math.h>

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

#ifdef MML_VK

#include "vk_device.h"
#include "gpu_vk.h"
#include "gpu_vk_share.h"
#include "vk_clock.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../features/fsr1/fsr1.h"
#include "../../features/upscale/picture.h"
#include "reactive.h"
#include "compose_frag.spv.h"
#include "easu_frag.spv.h"
#include "rcas_frag.spv.h"
#define EASU_FORMAT VK_FORMAT_R32G32B32A32_SFLOAT
#include "overlay_frag.spv.h"
#include "present_frag.spv.h"
#include "present_vert.spv.h"
#include "present_vram_frag.spv.h"
#include "shrink_frag.spv.h"

#define PICTURE_FORMAT VK_FORMAT_R8G8B8A8_UNORM
#define MAX_IMAGES 16u
#define GPU_TIMEOUT_NS 2000000000ull    /* a frame of one quad that takes longer: the device hangs */
#define IMAGE_TIMEOUT_NS 20000000ull    /* a little over one 60 Hz field: the wait for a free image of a visible window */
/* While the pictures are captured (--dump-shown), each one asked for must be there: a loaded machine is waited for, and only a
 * window or a device that really does not answer ends the wait. */
#define CAPTURE_IMAGE_TIMEOUT_NS 10000000000ull
#define CAPTURE_GPU_TIMEOUT_NS 30000000000ull
#define SUBOPTIMAL_FRAMES 30u           /* a window system that calls every swapchain suboptimal gets no new one each frame */

/* the push constants of every shader here (std430: the vec4 starts at a multiple of 16) */
typedef struct {
    s32 place[4];
    s32 window[2];
    s32 picture[2];
    s32 smooth;
    s32 unused[3];
    float color[4];
} Push;

typedef enum { BLEND_NONE, BLEND_OVER, BLEND_TAKE, BLEND_MIX } Blend;

/* an overlay item's pixels on the device, kept while its look and size stay */
typedef struct {
    VkImage image;
    VkImageView view;
    VkDeviceMemory mem, buf_mem;
    VkBuffer buf;
    u8 *map;
    VkDescriptorSet set;    /* made once, for the slot's life */
    PcOverlayLook look;
    int shown_h, w, h;
    int ready;              /* the image holds the look's pixels, or will after this frame's upload */
    int fresh;              /* the buffer holds pixels this frame must upload */
} Slot;

/* what the window's quad shows: the output of picture_filters */
typedef struct {
    VkDescriptorSet set;
    u32 w, h;
} Shown;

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

typedef struct {
    VkRenderPass pass;
    VkShaderModule easu, rcas;
    VkPipeline enlarge, sharpen;
    VkDescriptorPool pool;
    VkDescriptorSet set;
    VkSampler sampler;
    VkImage image;
    VkDeviceMemory mem;
    VkImageView view;
    VkFramebuffer fb;
    u32 w, h;
} Fsr;

typedef struct {
    VkDescriptorSet source, set;
    VkImage image;
    VkImageView view;
    VkFramebuffer fb;
    VkDeviceMemory mem;
} Layer;

/* FSR 2.3 or 3.1 on the 3D part of the game's picture; its context is the library wrapper's (features/upscale/upscale.h) */
typedef struct {
    int open;               /* the context, of `version` and `size` */
    int version;
    UpscaleSize size;
    VkShaderModule fs;
    VkPipeline compose;
    VkDescriptorSet set;    /* made once, for the presenter's life */
    VkImage image;
    VkDeviceMemory mem;
    VkImageView view;
    u32 serial;             /* the picture in `image`; 0: none, and no history */
    u32 touched;            /* ... gpu_vk_page_touched of its page then */
    int text;               /* ... which has text over it, in `ink` */
    int shown;              /* the window shows `image` */
} Live;

struct VkPresent {
    Layer world, ink;
    Live live;
    int split;
    VkDev dev;
    Fsr fsr;
    int fsr_warned;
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
    /* the game's picture from the Vulkan GPU's image */
    VkRenderPass pic_pass;
    VkShaderModule vram_fs;
    VkPipeline vram_pipeline;
    VkDescriptorSet vram_set;
    u32 vram_made;          /* gpu_vk_picture's number for the view vram_set holds; 0: none */
    u32 between;            /* ... and it is the in-between picture of this step; 0: the game's own */
    u32 direct;             /* the picture in `pic` came from there, to be shown at this scale; 0: from the host buffer */
    /* "Smooth edges" (docs/design-2.0/smooth-edges.md) */
    VkShaderModule shrink_fs;
    VkPipeline shrink_pipeline;
    VkDescriptorSet small_set;
    u32 shrink;             /* `pic` is this many times larger than it is to be shown; 1: as it is */
    u32 small_w, small_h;   /* the shrunk picture */
    VkImage small;
    VkImageView small_view;
    VkFramebuffer small_fb;
    VkDeviceMemory small_mem;
    /* the overlay */
    VkShaderModule over_fs;
    VkPipeline over_pipeline, take_pipeline, mix_pipeline;
    const PcOverlay *overlay;
    Slot slot[PC_OVERLAY_MAX_ITEMS];
    int overlay_warned;
    VkCommandPool cpool;
    VkCommandBuffer cmd;
    VkFence fence;
    VkSemaphore acquired;
    int pending;            /* the fence belongs to a submitted frame */
    /* the picture */
    u32 pic_w, pic_h;       /* the image's size */
    u32 log_w, log_h;       /* the size the window modes place it by: the game's own, whatever the scale */
    VkImage pic;
    VkImageView pic_view;
    VkFramebuffer pic_fb;
    VkDeviceMemory pic_mem, buf_mem;
    u32 buf_w, buf_h;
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
static uint64_t test_image_ns, test_gpu_ns;
static VkPresent *test_current;

void vkpresent_test_faults(u32 faults) {
    test_faults = faults;
}

void vkpresent_test_capture(int on) {
    test_capture = on;
}

/* a developer's trace of the swapchain on stderr (MML_WINDOW_TRACE, src/pc/sdl/video.c): off for players */
static int trace_on;
static VkResult trace_acquire = VK_SUCCESS, trace_present = VK_SUCCESS;

void vkpresent_trace(int on) {
    trace_on = on;
}

/* one line when a call's result is not the one before: a window that stays covered must not fill the log */
static void trace_result(const char *what, VkResult *last, VkResult r) {
    if (trace_on && *last != r) {
        fprintf(stderr, "pc_game: window trace: %s gives %d\n", what, (int)r);
        *last = r;
    }
}

void vkpresent_test_slow(uint64_t image_ns, uint64_t gpu_ns) {
    test_image_ns = image_ns;
    test_gpu_ns = gpu_ns;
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
    return allocate(p, &req, vkdev_mapped_flags(&p->dev, req.memoryTypeBits, (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0), mem)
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

static void drop_staging(VkPresent *p) {
    vkDestroyBuffer(p->dev.device, p->buf, NULL);
    vkFreeMemory(p->dev.device, p->buf_mem, NULL);
    p->buf = VK_NULL_HANDLE;
    p->buf_mem = VK_NULL_HANDLE;
    p->map = NULL;
    p->buf_w = p->buf_h = 0;
}

static void drop_layer(VkPresent *p, Layer *layer) {
    VkDevice d = p->dev.device;
    vkDestroyFramebuffer(d, layer->fb, NULL);
    vkDestroyImageView(d, layer->view, NULL);
    vkDestroyImage(d, layer->image, NULL);
    vkFreeMemory(d, layer->mem, NULL);
    *layer = (Layer){.source = layer->source, .set = layer->set};
}

static void drop_picture(VkPresent *p) {
    drop_layer(p, &p->world);
    drop_layer(p, &p->ink);
    p->split = 0;
    VkDevice d = p->dev.device;

    vkDestroyFramebuffer(d, p->pic_fb, NULL);
    vkDestroyImageView(d, p->pic_view, NULL);
    vkDestroyImage(d, p->pic, NULL);
    vkFreeMemory(d, p->pic_mem, NULL);
    p->pic_fb = VK_NULL_HANDLE;
    p->pic_view = VK_NULL_HANDLE;
    p->pic = VK_NULL_HANDLE;
    p->pic_mem = VK_NULL_HANDLE;
    p->pic_w = p->pic_h = 0;
}

static void bind_picture(VkPresent *p, VkDescriptorSet set, VkImageView view, VkImageLayout layout) {
    VkDescriptorImageInfo ii;
    VkWriteDescriptorSet wr;

    ii.sampler = set == p->fsr.set ? p->fsr.sampler : p->sampler;
    ii.imageView = view;
    ii.imageLayout = layout;
    memset(&wr, 0, sizeof(wr));
    wr.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    wr.dstSet = set;
    wr.descriptorCount = 1;
    wr.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wr.pImageInfo = &ii;
    vkUpdateDescriptorSets(p->dev.device, 1, &wr, 0, NULL);
}

static int make_image(VkPresent *p, VkFormat format, u32 w, u32 h, VkImageUsageFlags usage, VkImage *image, VkDeviceMemory *mem, VkImageView *view) {
    VkImageCreateInfo ci;
    VkMemoryRequirements req;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = format;
    ci.extent.width = w;
    ci.extent.height = h;
    ci.extent.depth = 1;
    ci.mipLevels = 1;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = usage;
    if ((format == EASU_FORMAT && fault(VKPRESENT_FAULT_FSR(8))) || !ok(p, vkCreateImage(p->dev.device, &ci, NULL, image), "vkCreateImage")) {
        *image = VK_NULL_HANDLE;
        return 0;
    }
    vkGetImageMemoryRequirements(p->dev.device, *image, &req);
    return !(format == EASU_FORMAT && fault(VKPRESENT_FAULT_FSR(9))) && allocate(p, &req, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, mem)
           && !(format == EASU_FORMAT && fault(VKPRESENT_FAULT_FSR(10))) && ok(p, vkBindImageMemory(p->dev.device, *image, *mem, 0), "vkBindImageMemory")
           && !(format == EASU_FORMAT && fault(VKPRESENT_FAULT_FSR(11))) && make_view(p, *image, format, view);
}

/* a target of the picture's pass */
static int make_frame(VkPresent *p, u32 w, u32 h, VkImageView view, VkFramebuffer *fb) {
    VkFramebufferCreateInfo ci;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    ci.renderPass = p->pic_pass;
    ci.attachmentCount = 1;
    ci.pAttachments = &view;
    ci.width = w;
    ci.height = h;
    ci.layers = 1;
    if (!ok(p, vkCreateFramebuffer(p->dev.device, &ci, NULL, fb), "vkCreateFramebuffer")) {
        *fb = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

static void drop_small(VkPresent *p) {
    VkDevice d = p->dev.device;

    vkDestroyFramebuffer(d, p->small_fb, NULL);
    vkDestroyImageView(d, p->small_view, NULL);
    vkDestroyImage(d, p->small, NULL);
    vkFreeMemory(d, p->small_mem, NULL);
    p->small_fb = VK_NULL_HANDLE;
    p->small_view = VK_NULL_HANDLE;
    p->small = VK_NULL_HANDLE;
    p->small_mem = VK_NULL_HANDLE;
    p->small_w = p->small_h = 0;
}

/* the shrunk picture's image at w x h; called with no frame in flight */
static int make_small(VkPresent *p, u32 w, u32 h) {
    if (p->small_w == w && p->small_h == h) {
        return 1;
    }
    drop_small(p);
    if (!make_image(p, PICTURE_FORMAT, w, h, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &p->small, &p->small_mem,
                    &p->small_view)
        || !make_frame(p, w, h, p->small_view, &p->small_fb)) {
        drop_small(p);
        return 0;
    }
    bind_picture(p, p->small_set, p->small_view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    p->small_w = w;
    p->small_h = h;
    return 1;
}

/* the image at w x h, as a texture of the window's quad and as the target of the game's picture; called with no frame in flight */
static int make_picture(VkPresent *p, u32 w, u32 h) {
    if (p->pic_w == w && p->pic_h == h) {
        return 1;
    }
    drop_picture(p);
    if (!make_image(p, PICTURE_FORMAT, w, h, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &p->pic,
                    &p->pic_mem, &p->pic_view)) {
        return 0;
    }
    if (!make_frame(p, w, h, p->pic_view, &p->pic_fb)) {
        return 0;
    }
    bind_picture(p, p->dset, p->pic_view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    p->pic_w = w;
    p->pic_h = h;
    return 1;
}

/* the host buffer a picture from memory goes through; the game's own picture needs none */
static int make_staging(VkPresent *p, u32 w, u32 h) {
    void *map = NULL;

    if (p->buf_w == w && p->buf_h == h) {
        return 1;
    }
    drop_staging(p);
    if (!make_buffer(p, (VkDeviceSize)w * h * sizeof(Rgba8), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &p->buf, &p->buf_mem, &map)) {
        return 0;
    }
    p->map = map;
    p->buf_w = w;
    p->buf_h = h;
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
    const uint64_t wait = p->capture ? CAPTURE_GPU_TIMEOUT_NS : GPU_TIMEOUT_NS;

    if (!p->pending) {
        return 1;
    }
    if (!ok(p, test_gpu_ns > wait ? VK_TIMEOUT : vkWaitForFences(p->dev.device, 1, &p->fence, VK_TRUE, wait), "waiting for the last picture")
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
    if (trace_on) {
        fprintf(stderr, "pc_game: window trace: swapchain %u asked %ux%u surface %ux%u made %ux%u result %d\n", p->chains + 1u, w, h,
                caps.currentExtent.width, caps.currentExtent.height, p->extent.width, p->extent.height, (int)r);
    }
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

/* the swapchain for the window as it is now */
static void live_none(VkPresent *p);

static int fit_window(VkPresent *p, u32 window_w, u32 window_h) {
    if (p->stale || p->chain == VK_NULL_HANDLE || p->asked_w != window_w || p->asked_h != window_h) {
        return make_chain(p, window_w, window_h) ? 0 : -1;
    }
    return 0;
}

/* The renderer comes to the window's device with the first picture shown, whatever it is: the move makes all its objects again
 * (60 to 110 ms), which nobody sees before the window has a picture. Left to the game's first own picture it fell into the end of
 * the opening film. If it cannot come, it has failed and its caller falls back by its own rule. */
static void bring_renderer(VkPresent *p) {
    char why[256];

    if (gpu_vk_running() && !gpu_vk_on(&p->dev)) {
        (void)gpu_vk_move(&p->dev, why, sizeof(why));
    }
}

int vkpresent_draw(VkPresent *p, const u8 *rgb, u32 w, u32 h, u32 window_w, u32 window_h) {
    const Rgb8 *in = (const Rgb8 *)rgb;
    u32 i;

    if (!wait_frame(p)) {
        return -1;
    }
    bring_renderer(p);
    if (!make_picture(p, w, h) || !make_staging(p, w, h)) {
        return -1;
    }
    for (i = 0; i < w * h; i++) {
        p->map[i].r = in[i].r;
        p->map[i].g = in[i].g;
        p->map[i].b = in[i].b;
        p->map[i].a = 255;
    }
    if (!gpu_vk_running() || gpu_vk_shrink() == 1) {    /* the option went: its picture's memory too */
        drop_small(p);
    }
    p->split = 0;
    live_none(p);           /* a film, or a picture the Vulkan GPU does not hold */
    p->direct = 0;
    p->log_w = w;
    p->log_h = h;
    return fit_window(p, window_w, window_h);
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

/* ---- the game's picture, from the Vulkan GPU's image ------------------------------------------------------------ */

static void whole_target(VkPresent *p, u32 w, u32 h) {
    VkViewport vp;
    VkRect2D sc;

    memset(&vp, 0, sizeof(vp));
    vp.width = (float)w;
    vp.height = (float)h;
    vp.maxDepth = 1.0f;
    memset(&sc, 0, sizeof(sc));
    sc.extent.width = w;
    sc.extent.height = h;
    vkCmdSetViewport(p->cmd, 0, 1, &vp);
    vkCmdSetScissor(p->cmd, 0, 1, &sc);
}

/* one quad over the whole of a target of the picture's pass; a shader may read the target after it */
static void draw_into(VkPresent *p, VkFramebuffer fb, u32 w, u32 h, VkPipeline pipeline, VkDescriptorSet set, const Push *push) {
    VkRenderPassBeginInfo rb;

    memset(&rb, 0, sizeof(rb));
    rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rb.renderPass = p->pic_pass;
    rb.framebuffer = fb;
    rb.renderArea.extent.width = w;
    rb.renderArea.extent.height = h;
    vkCmdBeginRenderPass(p->cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
    whole_target(p, w, h);
    vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->layout, 0, 1, &set, 0, NULL);
    vkCmdPushConstants(p->cmd, p->layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(*push), push);
    vkCmdDraw(p->cmd, 4, 1, 0, 0);
    vkCmdEndRenderPass(p->cmd);
}

/* Preserve both inputs until show(), even if the game starts the next
 * frame in the meantime. Keep the original picture too for filter fallback. */
static int layer_ready(VkPresent *p, Layer *layer, VkImageView source) {
    if (!layer->fb) {
        if (!make_image(p, PICTURE_FORMAT, p->pic_w, p->pic_h, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                        &layer->image, &layer->mem, &layer->view)
            || !make_frame(p, p->pic_w, p->pic_h, layer->view, &layer->fb)) {
            drop_layer(p, layer);
            return 0;
        }
        bind_picture(p, layer->set, layer->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    bind_picture(p, layer->source, source, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    return 1;
}

/* The display area (x, y: its first word in VRAM) drawn into `pic`, which has its size in samples, and finished: the Vulkan
 * GPU may draw on as soon as this returns. */
static int from_vram(VkPresent *p, u32 x, u32 y, u32 scale) {
    VkCommandBufferBeginInfo bi;
    VkSubmitInfo si;
    Push push;

    memset(&bi, 0, sizeof(bi));
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!ok(p, vkResetCommandBuffer(p->cmd, 0), "vkResetCommandBuffer") || !ok(p, vkBeginCommandBuffer(p->cmd, &bi), "vkBeginCommandBuffer")) {
        return 0;
    }
    memset(&push, 0, sizeof(push));
    push.place[2] = push.window[0] = (s32)p->pic_w;
    push.place[3] = push.window[1] = (s32)p->pic_h;
    push.picture[0] = (s32)(x * scale);
    push.picture[1] = (s32)(y * scale);
    push.smooth = (s32)scale;
    draw_into(p, p->pic_fb, p->pic_w, p->pic_h, p->vram_pipeline, p->vram_set, &push);
    if (p->split) {
        draw_into(p, p->world.fb, p->pic_w, p->pic_h, p->vram_pipeline, p->world.source, &push);
        push.smooth = -(s32)scale;  /* carry coverage instead of forcing opaque alpha */
        draw_into(p, p->ink.fb, p->pic_w, p->pic_h, p->vram_pipeline, p->ink.source, &push);
    }
    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &p->cmd;
    if (!ok(p, vkEndCommandBuffer(p->cmd), "vkEndCommandBuffer") || !ok(p, vkQueueSubmit(p->dev.queue, 1, &si, p->fence), "reading the game's picture")) {
        return 0;
    }
    p->pending = 1;
    return wait_frame(p);
}

/* ---- FSR 2.3 and 3.1 (docs/design-2.0/upscalers-plan.md, "Live") ------------------------------------------------- */

/* The picture is shown as drawn. What comes after it has no history. */
static void live_none(VkPresent *p) {
    p->live.shown = 0;
    p->live.serial = 0;
    pc_upscale_went(0);
}

static void drop_live_image(VkPresent *p) {
    VkDevice d = p->dev.device;
    Live *l = &p->live;

    vkDestroyImageView(d, l->view, NULL);
    vkDestroyImage(d, l->image, NULL);
    vkFreeMemory(d, l->mem, NULL);
    l->view = VK_NULL_HANDLE;
    l->image = VK_NULL_HANDLE;
    l->mem = VK_NULL_HANDLE;
}

/* Everything goes, with no frame in flight: Off leaves nothing behind. */
static void drop_live(VkPresent *p) {
    VkDevice d = p->dev.device;
    Live *l = &p->live;
    const VkDescriptorSet set = l->set;

    if (l->open) {
        (void)upscale_close();
    }
    drop_live_image(p);
    vkDestroyPipeline(d, l->compose, NULL);
    vkDestroyShaderModule(d, l->fs, NULL);
    memset(l, 0, sizeof(*l));
    l->set = set;
}

static void live_failed(VkPresent *p, const char *why) {
    drop_live(p);
    live_none(p);
    pc_upscale_fail(why);
}

static int make_shader(VkPresent *p, const uint32_t *code, size_t bytes, VkShaderModule *out);
static int make_pipeline(VkPresent *p, VkShaderModule fs, VkRenderPass pass, Blend blend, VkPipeline *out);

/* The context and the output for this version and size; NULL when they stand. */
static const char *live_ready(VkPresent *p, const PcUpscalePicture *picture) {
    Live *l = &p->live;
    const UpscaleSize *a = &picture->size, *b = &l->size;
    const char *why;

    if (!l->compose && (!make_shader(p, compose_frag_spv, sizeof(compose_frag_spv), &l->fs)
                        || !make_pipeline(p, l->fs, p->pass, BLEND_NONE, &l->compose))) {
        return "no pipeline for its picture";
    }
    if (l->open && l->version == picture->version && a->width == b->width && a->height == b->height
        && a->output_width == b->output_width && a->output_height == b->output_height) {
        return NULL;
    }
    if (l->open) {
        (void)upscale_close();
    }
    l->open = 0;
    l->serial = 0;
    drop_live_image(p);
    if (!make_image(p, PICTURE_FORMAT, a->output_width, a->output_height, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &l->image,
                    &l->mem, &l->view)) {
        return "no graphics memory for its picture";
    }
    bind_picture(p, l->set, l->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    why = fault(VKPRESENT_FAULT_LIVE_OPEN) ? "a test asked for this failure" : upscale_open(&p->dev, (UpscaleVersion)picture->version, *a);
    if (why != NULL) {
        return why;
    }
    l->open = 1;
    l->version = picture->version;
    l->size = *a;
    return NULL;
}

static void all_done(VkPresent *p) {    /* what was written before is there for every shader after */
    VkMemoryBarrier mb;

    memset(&mb, 0, sizeof(mb));
    mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    mb.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
    mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         0, 1, &mb, 0, NULL, 0, NULL);
}

/* One command buffer of its own, finished on return. `run`: the world through the library; without it only the text is taken
 * again. 0: the device is lost (p->error). *why: the library or the card refused, nothing of it is to be shown. */
static int live_draw(VkPresent *p, u32 y, u32 scale, UpscaleFrame *run, const char **why) {
    VkCommandBufferBeginInfo bi;
    VkSubmitInfo si;
    VkResult r;
    Push push;

    *why = NULL;
    memset(&bi, 0, sizeof(bi));
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!ok(p, vkResetCommandBuffer(p->cmd, 0), "vkResetCommandBuffer") || !ok(p, vkBeginCommandBuffer(p->cmd, &bi), "vkBeginCommandBuffer")) {
        return 0;
    }
    all_done(p);
    memset(&push, 0, sizeof(push));
    push.place[2] = push.window[0] = (s32)p->pic_w;
    push.place[3] = push.window[1] = (s32)p->pic_h;
    if (p->live.text) {
        push.picture[1] = (s32)y * (s32)scale;
        push.smooth = -(s32)scale;      /* the coverage too (present_vram.frag) */
        draw_into(p, p->ink.fb, p->pic_w, p->pic_h, p->vram_pipeline, p->ink.source, &push);
    }
    if (run != NULL) {
        push.picture[1] = 0;            /* the page's own image */
        push.smooth = (s32)scale;
        draw_into(p, p->world.fb, p->pic_w, p->pic_h, p->vram_pipeline, p->world.source, &push);
        all_done(p);
        image_barrier(p, p->live.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0, VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
        run->commands = p->cmd;
        run->colour = p->world.image;
        run->output = p->live.image;
        *why = fault(VKPRESENT_FAULT_LIVE_RUN) ? "a test asked for this failure" : upscale_run(run);
        if (*why != NULL) {
            (void)vkResetCommandBuffer(p->cmd, 0);
            return 1;
        }
        image_barrier(p, p->live.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_SHADER_WRITE_BIT,
                      VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    }
    if (!ok(p, vkEndCommandBuffer(p->cmd), "vkEndCommandBuffer")) {
        return 0;
    }
    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &p->cmd;
    r = fault(VKPRESENT_FAULT_LIVE_SUBMIT) ? VK_ERROR_OUT_OF_DEVICE_MEMORY : vkQueueSubmit(p->dev.queue, 1, &si, p->fence);
    if (r == VK_ERROR_OUT_OF_HOST_MEMORY || r == VK_ERROR_OUT_OF_DEVICE_MEMORY) {   /* nothing was submitted */
        *why = "no graphics memory to draw it";
        return 1;
    }
    if (!ok(p, r, "upscaling the game's picture")) {
        return 0;
    }
    p->pending = 1;
    return wait_frame(p);
}

/* After from_vram: `pic` holds the whole picture as drawn, to be shown if this one does not go through FSR. 0: the device is lost. */
static int live_picture(VkPresent *p, u32 x, u32 y, u32 w, u32 h, u32 window_w, u32 window_h) {
    Live *l = &p->live;
    const int version = pc_upscale_wanted();
    const PcUpscalePicture *picture = NULL;
    const u32 scale = p->direct;
    VkWorldInputs in;
    VkPresentRect at;
    VkImageView world, ink;
    UpscaleFrame frame;
    const char *why;

    if (version < 0) {
        if (l->compose || l->fs || l->open || l->image) {
            drop_live(p);
        }
        l->shown = 0;
        return 1;
    }
    vkpresent_fit_rect(p->config.fit, w, h, window_w, window_h, &at);
    pc_upscale_window(window_w && window_h && at.w > 0 ? (u32)at.w : 0, window_w && window_h && at.h > 0 ? (u32)at.h : 0,
                      p->dev.props.limits.maxImageDimension2D);
    if (pc_upscale_failure() == NULL && p->between == 0 && p->shrink == 1 && gpu_vk_world_at(x, y, w, h)) {
        picture = pc_upscale_shown(y != 0, gpu_vk_page_clears(y != 0));
    }
    if (picture == NULL || picture->version != version || picture->generation != gpu_vk_generation()
        || picture->size.width != w * scale || picture->size.height != h * scale) {
        live_none(p);
        return 1;
    }
    if (l->serial == picture->serial) {     /* shown again: once through the library, or it would be its own past */
        const int text = gpu_vk_layers_at(x, y, w, h, &world, &ink);

        if (!text) {
            if (l->text || l->touched != gpu_vk_page_touched(y != 0)) {     /* drawn on since: the output is no longer this picture */
                live_none(p);
            }
            return 1;
        }
        l->text = 1;
        if (!layer_ready(p, &p->ink, ink)) {
            live_failed(p, "no graphics memory for the text");
            return 1;
        }
        if (!live_draw(p, y, scale, NULL, &why)) {
            return 0;
        }
        if (why != NULL) {
            live_failed(p, why);
        }
        return 1;
    }
    why = live_ready(p, picture);
    if (why != NULL) {
        live_failed(p, why);
        return 1;
    }
    frame = picture->frame;
    frame.reset = frame.reset || l->serial == 0 || picture->serial != l->serial + 1;
    if (!gpu_vk_world(x, y, w, h, &vk_reactive_tables[version], frame.reset, &in)) {
        live_none(p);
        return 1;
    }
    l->text = in.ink != VK_NULL_HANDLE;
    if (!layer_ready(p, &p->world, in.colour) || (l->text && !layer_ready(p, &p->ink, in.ink))) {
        live_failed(p, "no graphics memory for its inputs");
        return 1;
    }
    frame.depth = in.depth;
    frame.motion = in.motion;
    frame.reactive = in.mask[0];
    frame.transparency = in.mask[1];
    if (!live_draw(p, y, scale, &frame, &why)) {
        return 0;
    }
    if (why != NULL) {
        live_failed(p, why);
        return 1;
    }
    l->serial = picture->serial;
    l->touched = gpu_vk_page_touched(y != 0);
    l->shown = 1;
    pc_upscale_went(1);
    return 1;
}

int vkpresent_draw_vram(VkPresent *p, const u8 *rgb, u32 step, u32 x, u32 y, u32 w, u32 h, u32 window_w, u32 window_h) {
    const u32 limit = p->dev.props.limits.maxImageDimension2D < p->dev.props.limits.maxFramebufferWidth
                          ? p->dev.props.limits.maxImageDimension2D : p->dev.props.limits.maxFramebufferWidth;
    VkImageView view = VK_NULL_HANDLE;
    u32 scale = 0, made = 0, shrink;
    char why[256];

    if (!wait_frame(p)) {
        return -1;
    }
    bring_renderer(p);
    for (;;) {
        int fits;

        /* the in-between picture asked for, or the game's own when it is gone (another scale, another device) */
        p->between = step != 0 && gpu_vk_on(&p->dev) && gpu_vk_between_picture(step, &view, &scale, &made) ? step : 0;
        if (p->between == 0 && (!gpu_vk_on(&p->dev) || !gpu_vk_picture(&view, &scale, &made))) {
            return vkpresent_draw(p, rgb, w, h, window_w, window_h);
        }
        shrink = gpu_vk_shrink();
        fits = w * scale <= limit && h * scale <= limit && h * scale <= p->dev.props.limits.maxFramebufferHeight;
        if (!fits && shrink == 1) {
            return vkpresent_draw(p, rgb, w, h, window_w, window_h);
        }
        if (fits && make_picture(p, w * scale, h * scale) && (shrink == 1 || make_small(p, w * scale / shrink, h * scale / shrink))) {
            break;
        }
        /* No room for a picture that large: "Smooth edges" goes first (the size it is shown at stays), then the renderer goes a
         * scale down (gpu_vk_shrink and gpu_vk_scale say so to whoever asks), and at the original size the presenter is lost
         * as it is for any other picture it cannot hold. */
        if (scale == 1) {
            return -1;
        }
        if (gpu_vk_set_scale(shrink > 1 ? scale / shrink : scale - 1, why, sizeof(why)) != 0) {
            return vkpresent_draw(p, rgb, w, h, window_w, window_h);
        }
    }
    if (shrink == 1) {
        drop_small(p);
    }
    if (p->vram_made != made) {
        bind_picture(p, p->vram_set, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        p->vram_made = made;
    }
    VkImageView world, ink;
    /* the layers are the game's own picture's: composed over an in-between one they would show that instead */
    p->split = p->between == 0 && pc_fsr1_on() && gpu_vk_layers_at(x, y, w, h, &world, &ink)
               && layer_ready(p, &p->world, world) && layer_ready(p, &p->ink, ink);
    if (!from_vram(p, x, y, scale)) {
        return -1;
    }
    p->shrink = shrink;
    scale /= shrink;            /* the scale it is shown at */
    p->direct = scale;
    p->log_w = w;
    p->log_h = h;
    if (!live_picture(p, x, y, w, h, window_w, window_h)) {
        return -1;
    }
    return fit_window(p, window_w, window_h);
}

u32 vkpresent_test_live(const VkPresent *p) {
    return p->live.shown ? p->live.serial : 0;
}

u32 vkpresent_between(const VkPresent *p) {
    return p->direct != 0 ? p->between : 0;
}

int vkpresent_redraw(VkPresent *p, u32 window_w, u32 window_h) {
    /* Only the swapchain follows the window. from_vram finished pic, world
     * and ink before giving the game its VRAM back. */
    if (!p->direct || !wait_frame(p)) return -1;
    return fit_window(p, window_w, window_h);
}

u32 vkpresent_direct(const VkPresent *p) {
    return p->direct;
}

/* ---- the overlay ---------------------------------------------------------------------------------------------- */

void vkpresent_overlay(VkPresent *p, const PcOverlay *overlay) {
    p->overlay = overlay;
}

static void slot_drop(VkPresent *p, Slot *s) {
    VkDevice d = p->dev.device;

    vkDestroyImageView(d, s->view, NULL);
    vkDestroyImage(d, s->image, NULL);
    vkFreeMemory(d, s->mem, NULL);
    vkDestroyBuffer(d, s->buf, NULL);
    vkFreeMemory(d, s->buf_mem, NULL);
    s->view = VK_NULL_HANDLE;
    s->image = VK_NULL_HANDLE;
    s->buf = VK_NULL_HANDLE;
    s->mem = s->buf_mem = VK_NULL_HANDLE;
    s->map = NULL;
    s->w = s->h = 0;
    s->ready = s->fresh = 0;
}

/* the item's pixels at w x h, drawn into the slot's buffer for this frame's upload */
static int slot_redraw(VkPresent *p, Slot *s, const PcOverlayLook *look, int shown_h, int w, int h) {
    void *map = NULL;

    s->ready = 0;
    if (s->image == VK_NULL_HANDLE || s->w != w || s->h != h) {
        slot_drop(p, s);
        if (s->set == VK_NULL_HANDLE) {
            VkDescriptorSetAllocateInfo da;

            memset(&da, 0, sizeof(da));
            da.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
            da.descriptorPool = p->dpool;
            da.descriptorSetCount = 1;
            da.pSetLayouts = &p->dsl;
            if (!ok(p, vkAllocateDescriptorSets(p->dev.device, &da, &s->set), "vkAllocateDescriptorSets")) {
                s->set = VK_NULL_HANDLE;
                return 0;
            }
        }
        if (!make_image(p, PICTURE_FORMAT, (u32)w, (u32)h, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, &s->image, &s->mem, &s->view)
            || !make_buffer(p, (VkDeviceSize)w * (VkDeviceSize)h * 4u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &s->buf, &s->buf_mem, &map)) {
            slot_drop(p, s);
            return 0;
        }
        s->map = map;
        s->w = w;
        s->h = h;
        bind_picture(p, s->set, s->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    pc_overlay_item_draw(look, shown_h, w, h, s->map);
    s->look = *look;
    s->shown_h = shown_h;
    s->ready = s->fresh = 1;
    return 1;
}

/* Before a frame is recorded, with none in flight: every listed item has its pixels, or is left out (the layer never stops the
 * game; one line says so once). `at` is the game's picture in the window. */
static void overlay_prepare(VkPresent *p, const VkPresentRect *at) {
    const PcOverlay *o = p->overlay;
    const PcOverlayRect shown = {at->x, at->y, at->w, at->h};
    int count = o != NULL && at->w > 0 && at->h > 0 ? o->count : 0, i, all = 1;

    for (i = count; i < PC_OVERLAY_MAX_ITEMS; i++) {
        if (p->slot[i].image != VK_NULL_HANDLE) {
            slot_drop(p, &p->slot[i]);
        }
    }
    for (i = 0; i < count; i++) {
        Slot *s = &p->slot[i];
        const PcOverlayItem *item = &o->item[i];
        PcOverlayRect r;

        pc_overlay_item_rect(item, &shown, &r);
        if (r.w < 1 || r.h < 1) {
            s->ready = 0;
            continue;
        }
        if ((!s->ready || s->shown_h != shown.h || s->w != r.w || s->h != r.h || memcmp(&s->look, &item->look, sizeof(s->look)) != 0)
            && !slot_redraw(p, s, &item->look, shown.h, r.w, r.h)) {
            all = 0;
        }
    }
    if (!all && !p->overlay_warned) {
        p->overlay_warned = 1;
        fprintf(stderr, "pc_game: the overlay is incomplete: %s\n", p->error);
    }
}

static void overlay_upload(VkPresent *p) {
    int i;

    for (i = 0; i < PC_OVERLAY_MAX_ITEMS; i++) {
        Slot *s = &p->slot[i];
        VkBufferImageCopy c;

        if (!s->fresh) {
            continue;
        }
        s->fresh = 0;
        image_barrier(p, s->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        memset(&c, 0, sizeof(c));
        c.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        c.imageSubresource.layerCount = 1;
        c.imageExtent.width = (u32)s->w;
        c.imageExtent.height = (u32)s->h;
        c.imageExtent.depth = 1;
        vkCmdCopyBufferToImage(p->cmd, s->buf, s->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        image_barrier(p, s->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                      VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    }
}

static void overlay_quad(VkPresent *p, VkPipeline pipeline, VkDescriptorSet set, const PcOverlayRect *r, const PcOverlayColor *flat, u8 alpha) {
    Push push;

    memset(&push, 0, sizeof(push));
    push.place[0] = r->x;
    push.place[1] = r->y;
    push.place[2] = r->w;
    push.place[3] = r->h;
    push.window[0] = (s32)p->extent.width;
    push.window[1] = (s32)p->extent.height;
    if (flat != NULL) {
        push.smooth = 1;
        push.color[0] = (float)flat->r / 255.0f;
        push.color[1] = (float)flat->g / 255.0f;
        push.color[2] = (float)flat->b / 255.0f;
        push.color[3] = (float)alpha / 255.0f;
    }
    vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->layout, 0, 1, &set, 0, NULL);
    vkCmdPushConstants(p->cmd, p->layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
    vkCmdDraw(p->cmd, 4, 1, 0, 0);
}

/* Inside the window's render pass, after the picture: the items in order, each in the window's own pixels. A message window's
 * inside is the game's two steps on what lies behind it, as two blended fills: minus one colour (not below 0), then half and
 * half with the other. */
static void overlay_draw(VkPresent *p, const VkPresentRect *at) {
    const PcOverlay *o = p->overlay;
    const PcOverlayRect shown = {at->x, at->y, at->w, at->h};
    int count = o != NULL && at->w > 0 && at->h > 0 ? o->count : 0, i;

    for (i = 0; i < count; i++) {
        const Slot *s = &p->slot[i];
        PcOverlayInside in;
        PcOverlayRect r;

        if (!s->ready) {
            continue;
        }
        pc_overlay_item_rect(&o->item[i], &shown, &r);
        if (pc_overlay_item_inside(&o->item[i].look, shown.h, r.w, r.h, &in) && in.area.w > 0 && in.area.h > 0) {
            const PcOverlayRect to = {r.x + in.area.x, r.y + in.area.y, in.area.w, in.area.h};

            overlay_quad(p, p->take_pipeline, s->set, &to, &in.taken, 255);
            overlay_quad(p, p->mix_pipeline, s->set, &to, &in.added, 128);
        }
        overlay_quad(p, p->over_pipeline, s->set, &r, NULL, 0);
    }
}

/* ---- the window's frame --------------------------------------------------------------------------------------- */

/* "Smooth edges" (docs/design-2.0/smooth-edges.md): the picture `in`, p->shrink times too large in each direction, shrunk into
 * `small`: each pixel the mean of its block of samples, in linear light (shrink.frag). */
static Shown shrink_picture(VkPresent *p, const Shown *in) {
    const Shown out = {p->small_set, p->small_w, p->small_h};
    Push push;

    memset(&push, 0, sizeof(push));
    push.place[2] = push.window[0] = (s32)out.w;
    push.place[3] = push.window[1] = (s32)out.h;
    push.picture[0] = (s32)p->shrink;
    draw_into(p, p->small_fb, out.w, out.h, p->shrink_pipeline, in->set, &push);
    return out;
}

/* THE ONE PLACE FOR FILTERS OF THE WHOLE PICTURE (docs/design-2.0/scale-play.md, "The place for picture filters"). In: `pic`,
 * the game's picture as drawn, pic_w x pic_h samples (the game's size times the scale), in the layout a shader reads, in the
 * frame's command buffer before the window's render pass begins. Out: the picture the window's quad places and filters, as a
 * descriptor set and its size. A filter ("Smooth edges", FSR 1) records its passes into p->cmd here, into images of its own,
 * and returns its last one; the fit modes, the sharp and smooth filters and the overlay then work on it unchanged. A filter
 * takes the picture from `out` (its set and size, in the layout a shader reads) and puts its own there. "Smooth edges" is
 * the first: what follows it gets the picture at the scale the player chose, whether the option is on or off. FSR 1 is the
 * last (enlarge): EASU enlarges that picture to the size of `at`, its place in the window, and RCAS then draws it there
 * instead of the sharp and smooth filters. */
static Shown enlarge(VkPresent *p, Shown in, const VkPresentRect *at);

static Shown picture_filters(VkPresent *p, const VkPresentRect *at) {
    Shown out = {p->dset, p->pic_w, p->pic_h};

    if (p->direct && p->live.shown) {       /* FSR 2.3 or 3.1 has run already (live_picture) */
        return (Shown){p->live.set, p->live.size.output_width, p->live.size.output_height};
    }
    if (p->split && pc_fsr1_on() && at->w > (s32)(out.w / p->shrink) && at->h > (s32)(out.h / p->shrink)) {
        Shown world = {p->world.set, out.w, out.h};
        if (p->shrink > 1) world = shrink_picture(p, &world);
        Shown filtered = enlarge(p, world, at);
        if (filtered.set == p->fsr.set) return filtered;
        /* Allocation failed. Use the unsplit picture and ordinary filter. */
    }
    if (p->direct && p->shrink > 1) {
        out = shrink_picture(p, &out);
    }
    if (p->split && pc_fsr1_on()) return out;
    return enlarge(p, out, at);
}

static int record(VkPresent *p, const Target *t) {
    VkCommandBufferBeginInfo bi;
    VkBufferImageCopy c;
    VkRenderPassBeginInfo rb;
    VkClearValue black;
    VkViewport vp;
    VkRect2D sc;
    VkPresentRect at;
    Shown shown;
    Push push;
    int live;

    if (!ok(p, vkResetCommandBuffer(p->cmd, 0), "vkResetCommandBuffer")) {
        return 0;
    }
    memset(&bi, 0, sizeof(bi));
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!ok(p, vkBeginCommandBuffer(p->cmd, &bi), "vkBeginCommandBuffer")) {
        return 0;
    }
    memset(&c, 0, sizeof(c));
    c.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    c.imageSubresource.layerCount = 1;
    c.imageExtent.depth = 1;
    if (!p->direct) {       /* the game's own picture is in the image already (from_vram) */
        /* after the drawing that read the picture before, for the reason the capture's copy gives below */
        image_barrier(p, p->pic, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        c.imageExtent.width = p->pic_w;
        c.imageExtent.height = p->pic_h;
        vkCmdCopyBufferToImage(p->cmd, p->buf, p->pic, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        image_barrier(p, p->pic, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                      VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    }
    vkpresent_fit_rect(p->config.fit, p->log_w, p->log_h, p->extent.width, p->extent.height, &at);
    shown = picture_filters(p, &at);
    live = shown.set == p->live.set;
    overlay_upload(p);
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
    if (at.w > 0 && at.h > 0) {     /* a window a pixel wide can leave the picture no line; the overlay then has no item */
        memset(&vp, 0, sizeof(vp));
        vp.width = (float)p->extent.width;
        vp.height = (float)p->extent.height;
        vp.maxDepth = 1.0f;
        memset(&sc, 0, sizeof(sc));
        sc.extent = p->extent;
        memset(&push, 0, sizeof(push));
        push.place[0] = at.x;
        push.place[1] = at.y;
        push.place[2] = at.w;
        push.place[3] = at.h;
        push.window[0] = (s32)p->extent.width;
        push.window[1] = (s32)p->extent.height;
        push.picture[0] = (s32)shown.w;
        push.picture[1] = (s32)shown.h;
        push.smooth = live ? p->live.text : shown.set == p->fsr.set ? p->split : p->config.smooth;
        vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                          live ? p->live.compose : shown.set == p->fsr.set ? p->fsr.sharpen : p->pipeline);
        VkDescriptorSet inputs[] = {shown.set, shown.set, shown.set, shown.set};
        if (live ? p->live.text : p->split && shown.set == p->fsr.set) {
            inputs[1] = p->ink.set;
            inputs[2] = p->world.set;
            inputs[3] = p->dset;
        }
        vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->layout, 0, 4, inputs, 0, NULL);
        vkCmdSetViewport(p->cmd, 0, 1, &vp);
        vkCmdSetScissor(p->cmd, 0, 1, &sc);
        vkCmdPushConstants(p->cmd, p->layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
        vkCmdDraw(p->cmd, 4, 1, 0, 0);
    }
    overlay_draw(p, &at);
    vkCmdEndRenderPass(p->cmd);
    if (p->capture) {       /* the pass left the image in TRANSFER_SRC */
        VkMemoryBarrier mb;

        c.imageExtent.width = p->extent.width;
        c.imageExtent.height = p->extent.height;
        /* after the copy of the picture before, in the queue's own order too: the fence between them is not enough for the
         * validation layer, which takes that copy up again with the semaphore of the acquired image */
        memset(&mb, 0, sizeof(mb));
        mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        mb.srcAccessMask = mb.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(p->cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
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
    const uint64_t wait = p->capture ? CAPTURE_IMAGE_TIMEOUT_NS : p->starved ? 0 : IMAGE_TIMEOUT_NS;

    if (fault(VKPRESENT_FAULT_ACQUIRE_OLD)) {
        return VK_ERROR_OUT_OF_DATE_KHR;
    }
    if (fault(VKPRESENT_FAULT_NO_IMAGE)) {
        return VK_TIMEOUT;
    }
    if (fault(VKPRESENT_FAULT_SURFACE_LOST)) {
        return VK_ERROR_SURFACE_LOST_KHR;
    }
    if (test_image_ns > wait) {
        return VK_TIMEOUT;
    }
    return vkAcquireNextImageKHR(p->dev.device, p->chain, wait, p->acquired, VK_NULL_HANDLE, image);
}

int vkpresent_show(VkPresent *p) {
    const VkPipelineStageFlags at_output = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si;
    VkPresentInfoKHR pi;
    VkResult r;
    Target *t;
    u32 image = 0;

    p->captured = 0;    /* a picture that is left out is no capture: the one before must not pass for it */
    if (p->chain == VK_NULL_HANDLE) {
        return 0;
    }
    r = acquire(p, &image);
    trace_result("asking for a picture of the window", &trace_acquire, r);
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
    {
        VkPresentRect at;

        vkpresent_fit_rect(p->config.fit, p->log_w, p->log_h, p->extent.width, p->extent.height, &at);
        overlay_prepare(p, &at);
    }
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
    trace_result("showing the picture", &trace_present, r);
    if (trace_on && p->frames % 60u == 1u) {
        fprintf(stderr, "pc_game: window trace: picture %u of swapchain %u shown at %ux%u\n", p->frames, p->chains, p->extent.width, p->extent.height);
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
    if (p->capture) {
        dep[0].srcStageMask |= VK_PIPELINE_STAGE_TRANSFER_BIT;      /* ... and for the copy that read it last */
    }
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
    VkDescriptorSetLayout inputs[] = {p->dsl, p->dsl, p->dsl, p->dsl};
    pl.setLayoutCount = 4;
    pl.pSetLayouts = inputs;
    pl.pushConstantRangeCount = 1;
    pl.pPushConstantRanges = &range;
    if (!ok(p, vkCreatePipelineLayout(d, &pl, NULL, &p->layout), "vkCreatePipelineLayout")) {
        p->layout = VK_NULL_HANDLE;
        return 0;
    }
    psize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    psize.descriptorCount = 8u + PC_OVERLAY_MAX_ITEMS; /* four pictures, two pairs for layers, overlay slots */
    memset(&dp, 0, sizeof(dp));
    dp.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dp.maxSets = psize.descriptorCount;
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
    return ok(p, vkAllocateDescriptorSets(d, &da, &p->dset), "vkAllocateDescriptorSets")
           && ok(p, vkAllocateDescriptorSets(d, &da, &p->vram_set), "vkAllocateDescriptorSets")
           && ok(p, vkAllocateDescriptorSets(d, &da, &p->world.source), "world source")
           && ok(p, vkAllocateDescriptorSets(d, &da, &p->ink.source), "ink source")
           && ok(p, vkAllocateDescriptorSets(d, &da, &p->world.set), "world picture")
           && ok(p, vkAllocateDescriptorSets(d, &da, &p->ink.set), "ink picture")
           && ok(p, vkAllocateDescriptorSets(d, &da, &p->live.set), "upscaled picture")
           && ok(p, vkAllocateDescriptorSets(d, &da, &p->small_set), "vkAllocateDescriptorSets");
}

/* The pass that draws the game's picture into `pic` (from_vram), the shrunk one into `small` and the one EASU enlarges:
 * nothing is kept of what was there, a shader reads it after. */
static int make_picture_pass(VkPresent *p, VkFormat format, VkRenderPass *pass) {
    /* Order both layout transitions with the fragment shaders that sample this
     * target. In particular RCAS reads EASU in this same command buffer. */
    const VkSubpassDependency deps[] = {
        {VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
         VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0},
        {0, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
         VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, 0},
    };
    VkAttachmentDescription att;
    VkAttachmentReference ref;
    VkSubpassDescription sub;
    VkRenderPassCreateInfo ci;

    memset(&att, 0, sizeof(att));
    att.format = format;
    att.samples = VK_SAMPLE_COUNT_1_BIT;
    att.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    att.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    att.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    att.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    att.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    att.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    ref.attachment = 0;
    ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    memset(&sub, 0, sizeof(sub));
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &ref;
    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    ci.attachmentCount = 1;
    ci.pAttachments = &att;
    ci.subpassCount = 1;
    ci.pSubpasses = &sub;
    ci.dependencyCount = 2;
    ci.pDependencies = deps;
    if (!ok(p, vkCreateRenderPass(p->dev.device, &ci, NULL, pass), "vkCreateRenderPass")) {
        *pass = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

/* a strip of four corners made in the vertex shader, no depth; the overlay's three ways to blend are named at overlay_draw */
static int make_pipeline(VkPresent *p, VkShaderModule fs, VkRenderPass pass, Blend blend, VkPipeline *out) {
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
    stages[1].module = fs;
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
    if (blend != BLEND_NONE) {
        ba.blendEnable = VK_TRUE;
        ba.colorBlendOp = blend == BLEND_TAKE ? VK_BLEND_OP_REVERSE_SUBTRACT : VK_BLEND_OP_ADD;
        ba.srcColorBlendFactor = blend == BLEND_MIX ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE;
        ba.dstColorBlendFactor = blend == BLEND_TAKE ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        ba.alphaBlendOp = VK_BLEND_OP_ADD;      /* the window's alpha stays 1 */
        ba.srcAlphaBlendFactor = blend == BLEND_OVER ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ZERO;
        ba.dstAlphaBlendFactor = blend == BLEND_OVER ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : VK_BLEND_FACTOR_ONE;
    }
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
    ci.renderPass = pass;
    if (!ok(p, vkCreateGraphicsPipelines(p->dev.device, VK_NULL_HANDLE, 1, &ci, NULL, out), "vkCreateGraphicsPipelines")) {
        *out = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

/* Optional resources are independent of the ordinary presenter. We arrive here with the
 * previous fence signalled. Never leave a partially built target for the next frame. */
static void drop_enlarged(VkPresent *p) {
    VkDevice d = p->dev.device;
    Fsr *f = &p->fsr;

    vkDestroyFramebuffer(d, f->fb, NULL);
    vkDestroyImageView(d, f->view, NULL);
    vkDestroyImage(d, f->image, NULL);
    vkFreeMemory(d, f->mem, NULL);
    f->fb = VK_NULL_HANDLE;
    f->view = VK_NULL_HANDLE;
    f->image = VK_NULL_HANDLE;
    f->mem = VK_NULL_HANDLE;
}

static void drop_fsr(VkPresent *p) {
    VkDevice d = p->dev.device;
    Fsr *f = &p->fsr;

    drop_enlarged(p);
    vkDestroyDescriptorPool(d, f->pool, NULL);
    vkDestroySampler(d, f->sampler, NULL);
    vkDestroyPipeline(d, f->enlarge, NULL);
    vkDestroyPipeline(d, f->sharpen, NULL);
    vkDestroyShaderModule(d, f->easu, NULL);
    vkDestroyShaderModule(d, f->rcas, NULL);
    vkDestroyRenderPass(d, f->pass, NULL);
    memset(f, 0, sizeof(*f));
}

static int make_fsr(VkPresent *p) {
    VkDevice d = p->dev.device;
    Fsr *f = &p->fsr;
    VkFormatProperties props;
    VkFormatFeatureFlags need = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
    VkSamplerCreateInfo sc = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    VkDescriptorPoolSize size = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
    VkDescriptorPoolCreateInfo pool = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = 1,
                                       .poolSizeCount = 1, .pPoolSizes = &size};
    VkDescriptorSetAllocateInfo da = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                                      .descriptorSetCount = 1, .pSetLayouts = &p->dsl};

    vkGetPhysicalDeviceFormatProperties(p->dev.physical, EASU_FORMAT, &props);
    if ((props.optimalTilingFeatures & need) != need
        || fault(VKPRESENT_FAULT_FSR(0)) || !make_picture_pass(p, EASU_FORMAT, &f->pass)
        || fault(VKPRESENT_FAULT_FSR(1)) || !make_shader(p, easu_frag_spv, sizeof(easu_frag_spv), &f->easu)
        || fault(VKPRESENT_FAULT_FSR(2)) || !make_shader(p, rcas_frag_spv, sizeof(rcas_frag_spv), &f->rcas)
        || fault(VKPRESENT_FAULT_FSR(3)) || !make_pipeline(p, f->easu, f->pass, BLEND_NONE, &f->enlarge)
        || fault(VKPRESENT_FAULT_FSR(4)) || !make_pipeline(p, f->rcas, p->pass, BLEND_NONE, &f->sharpen)) {
        return 0;
    }
    /* Nearest only: float32 linear filtering is optional. */
    if (fault(VKPRESENT_FAULT_FSR(5)) || !ok(p, vkCreateSampler(d, &sc, NULL, &f->sampler), "FSR sampler")) {
        f->sampler = VK_NULL_HANDLE;
        return 0;
    }
    if (fault(VKPRESENT_FAULT_FSR(6)) || !ok(p, vkCreateDescriptorPool(d, &pool, NULL, &f->pool), "FSR pool")) {
        f->pool = VK_NULL_HANDLE;
        return 0;
    }
    da.descriptorPool = f->pool;
    return !fault(VKPRESENT_FAULT_FSR(7)) && ok(p, vkAllocateDescriptorSets(d, &da, &f->set), "FSR descriptor");
}

static int make_enlarged(VkPresent *p, u32 w, u32 h) {
    Fsr *f = &p->fsr;
    VkFramebufferCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, .attachmentCount = 1,
                                  .pAttachments = &f->view, .width = w, .height = h, .layers = 1};

    if (!f->pass && !make_fsr(p)) return 0;
    ci.renderPass = f->pass;
    if (!make_image(p, EASU_FORMAT, w, h, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                    &f->image, &f->mem, &f->view)) return 0;
    if (fault(VKPRESENT_FAULT_FSR(12)) || !ok(p, vkCreateFramebuffer(p->dev.device, &ci, NULL, &f->fb), "FSR framebuffer")) {
        f->fb = VK_NULL_HANDLE;
        return 0;
    }
    bind_picture(p, f->set, f->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    return 1;
}

static Shown enlarge(VkPresent *p, Shown in, const VkPresentRect *at) {
    Fsr *f = &p->fsr;
    VkRenderPassBeginInfo rb = {.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    Push push = {0};
    u32 w, h;

    if (!pc_fsr1_on() || at->w <= (s32)in.w || at->h <= (s32)in.h) {
        if (f->w) drop_fsr(p);
        return in;
    }
    w = (u32)at->w;
    h = (u32)at->h;
    if (w != f->w || h != f->h) {
        if (f->fb) drop_enlarged(p);
        if (!make_enlarged(p, w, h)) {
            drop_fsr(p);
            if (!p->fsr_warned) fprintf(stderr, "pc_game: FSR 1 unavailable at %ux%u, using Filter\n", w, h);
            p->fsr_warned = 1;
        }
        f->w = w;
        f->h = h;
    }
    if (!f->fb) return in;
    rb.renderPass = f->pass;
    rb.framebuffer = f->fb;
    rb.renderArea.extent.width = w;
    rb.renderArea.extent.height = h;
    vkCmdBeginRenderPass(p->cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
    whole_target(p, w, h);
    push.place[2] = push.window[0] = at->w;
    push.place[3] = push.window[1] = at->h;
    push.picture[0] = (s32)in.w;
    push.picture[1] = (s32)in.h;
    vkCmdBindPipeline(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, f->enlarge);
    vkCmdBindDescriptorSets(p->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, p->layout, 0, 1, &in.set, 0, NULL);
    vkCmdPushConstants(p->cmd, p->layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
    vkCmdDraw(p->cmd, 4, 1, 0, 0);
    vkCmdEndRenderPass(p->cmd);
    return (Shown){f->set, w, h};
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
    vkclock_presenter(p->cmd);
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
    if (!choose_format(p) || !make_pass(p) || !make_picture_pass(p, PICTURE_FORMAT, &p->pic_pass) || !make_shader(p, present_vert_spv, sizeof(present_vert_spv), &p->vs)
        || !make_shader(p, present_frag_spv, sizeof(present_frag_spv), &p->fs)
        || !make_shader(p, present_vram_frag_spv, sizeof(present_vram_frag_spv), &p->vram_fs)
        || !make_shader(p, shrink_frag_spv, sizeof(shrink_frag_spv), &p->shrink_fs)
        || !make_shader(p, overlay_frag_spv, sizeof(overlay_frag_spv), &p->over_fs) || !make_layout(p)
        || !make_pipeline(p, p->fs, p->pass, BLEND_NONE, &p->pipeline)
        || !make_pipeline(p, p->vram_fs, p->pic_pass, BLEND_NONE, &p->vram_pipeline)
        || !make_pipeline(p, p->shrink_fs, p->pic_pass, BLEND_NONE, &p->shrink_pipeline)
        || !make_pipeline(p, p->over_fs, p->pass, BLEND_OVER, &p->over_pipeline)
        || !make_pipeline(p, p->over_fs, p->pass, BLEND_TAKE, &p->take_pipeline)
        || !make_pipeline(p, p->over_fs, p->pass, BLEND_MIX, &p->mix_pipeline) || !make_commands(p)) {
        snprintf(err, err_size, "%s on %s", p->error, p->dev.props.deviceName);
        vkpresent_close(p);
        return NULL;
    }
    test_current = p;
    return p;
}

void vkpresent_close(VkPresent *p) {
    VkDevice d;
    char why[256];
    int i;

    if (p == NULL) {
        return;
    }
    if (gpu_vk_borrows(&p->dev)) {      /* the renderer, failed or not, leaves the device before it closes (gpu_vk_share.h) */
        (void)gpu_vk_move(NULL, why, sizeof(why));
    }
    d = p->dev.device;
    vkDeviceWaitIdle(d);        /* a lost device answers at once */
    drop_fsr(p);
    drop_live(p);
    drop_targets(p);
    vkDestroySwapchainKHR(d, p->chain, NULL);
    drop_picture(p);
    drop_small(p);
    drop_staging(p);
    for (i = 0; i < PC_OVERLAY_MAX_ITEMS; i++) {
        slot_drop(p, &p->slot[i]);
    }
    vkDestroyPipeline(d, p->vram_pipeline, NULL);
    vkDestroyPipeline(d, p->shrink_pipeline, NULL);
    vkDestroyPipeline(d, p->over_pipeline, NULL);
    vkDestroyPipeline(d, p->take_pipeline, NULL);
    vkDestroyPipeline(d, p->mix_pipeline, NULL);
    vkDestroyShaderModule(d, p->vram_fs, NULL);
    vkDestroyShaderModule(d, p->shrink_fs, NULL);
    vkDestroyShaderModule(d, p->over_fs, NULL);
    vkDestroyRenderPass(d, p->pic_pass, NULL);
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

int vkpresent_draw_vram(VkPresent *p, const u8 *rgb, u32 step, u32 x, u32 y, u32 w, u32 h, u32 window_w, u32 window_h) {
    (void)p, (void)rgb, (void)step, (void)x, (void)y, (void)w, (void)h, (void)window_w, (void)window_h;
    return -1;
}

u32 vkpresent_between(const VkPresent *p) {
    (void)p;
    return 0;
}

int vkpresent_redraw(VkPresent *p, u32 window_w, u32 window_h) {
    (void)p, (void)window_w, (void)window_h;
    return -1;
}

u32 vkpresent_direct(const VkPresent *p) {
    (void)p;
    return 0;
}

void vkpresent_test_faults(u32 faults) {      /* no presenter in this build: nothing to break (the test players of both builds link it) */
    (void)faults;
}

void vkpresent_test_capture(int on) {
    (void)on;
}

void vkpresent_trace(int on) {
    (void)on;
}

const u8 *vkpresent_test_shown(VkPresent *p, u32 *w, u32 *h) {
    (void)p, (void)w, (void)h;
    return NULL;
}

void vkpresent_overlay(VkPresent *p, const PcOverlay *overlay) {
    (void)p, (void)overlay;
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
