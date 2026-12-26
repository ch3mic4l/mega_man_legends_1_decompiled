/* The step clock (vk_clock.h) and two switches for measuring: MML_VK_HANDOVER=0 and MML_VK_SLOW. Written from the Vulkan specification. */
#include "vk_clock.h"

#include <string.h>

#ifdef MML_VK

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define STEPS 1024u     /* timed steps of one command buffer: the whole of it and its copies */
#define BUFFERS 8u

typedef enum { STEP_ALL, STEP_COPY, STEP_READ, STEP_BLIT } Step;

/* one command buffer and the card's times of what it holds */
typedef struct {
    VkCommandBuffer cmd;
    VkCommandPool from;
    VkDevice device;
    VkQueryPool queries;    /* null: the card has no clock */
    VkFence fence;          /* of its last submit, until that was waited for */
    double tick_ns;
    uint64_t mask;
    u32 steps, over;
    int presenter;
    u8 kind[STEPS];
} Buffer;

static int on;
static VkClock sum;
static Buffer buffers[BUFFERS];
static VkPhysicalDevice physical;   /* of the device made last */
static u32 family;

static PFN_vkCreateQueryPool create_queries;
static PFN_vkDestroyQueryPool destroy_queries;
static PFN_vkGetQueryPoolResults query_results;
static PFN_vkCmdResetQueryPool reset_queries;
static PFN_vkCmdWriteTimestamp write_stamp;

/* the driver's functions, whose places are taken */
#define TAKEN(X) X(vkCreateDevice) X(vkAllocateCommandBuffers) X(vkDestroyCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) \
    X(vkQueueSubmit) X(vkWaitForFences) X(vkCmdCopyImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage)
#define TAKEN_SURFACE(X) X(vkCreateSwapchainKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR)
#define REAL(name) static PFN_##name real_##name;
TAKEN(REAL)
TAKEN_SURFACE(REAL)

static uint64_t now(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

static Buffer *buffer_of(VkCommandBuffer cmd) {
    u32 i;

    for (i = 0; i < BUFFERS; i++) {
        if (cmd != VK_NULL_HANDLE && buffers[i].cmd == cmd) {
            return &buffers[i];
        }
    }
    return NULL;
}

/* ---- the card's clock --------------------------------------------------------------------------------------- */

static void stamp(Buffer *b, u32 at) {
    if (b->queries != VK_NULL_HANDLE) {
        write_stamp(b->cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, b->queries, at);
    }
}

/* the number of a new step, its start stamped; STEPS when there is no room */
static u32 step_begin(Buffer *b, Step kind) {
    if (b == NULL) {
        return STEPS;
    }
    if (b->steps == STEPS) {
        b->over++;
        return STEPS;
    }
    b->kind[b->steps] = (u8)kind;
    stamp(b, 2u * b->steps);
    return b->steps++;
}

static void step_end(Buffer *b, u32 step) {
    if (step < STEPS) {
        stamp(b, 2u * step + 1u);
    }
}

static void collect(Buffer *b) {
    static uint64_t t[2u * STEPS];
    u32 i;

    b->fence = VK_NULL_HANDLE;
    sum.lost += b->over;
    if (b->steps == 0) {
        return;
    }
    if (b->queries == VK_NULL_HANDLE
        || query_results(b->device, b->queries, 0, 2u * b->steps, sizeof(t), t, sizeof(t[0]), VK_QUERY_RESULT_64_BIT) != VK_SUCCESS) {
        sum.lost += b->steps;
        return;
    }
    for (i = 0; i < b->steps; i++) {
        uint64_t ns = (uint64_t)((double)((t[2u * i + 1u] - t[2u * i]) & b->mask) * b->tick_ns);

        switch (b->kind[i]) {
        case STEP_COPY: sum.copy_card_ns += ns; break;
        case STEP_READ: sum.read_card_ns += ns; break;
        case STEP_BLIT: sum.blit_card_ns += ns; break;
        default: *(b->presenter ? &sum.show_card_ns : &sum.draw_card_ns) += ns; break;
        }
    }
}

static void add_queries(Buffer *b) {
    VkPhysicalDeviceProperties props;
    VkQueueFamilyProperties fam[32];
    VkQueryPoolCreateInfo ci;
    u32 n = 32;

    vkGetPhysicalDeviceProperties(physical, &props);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &n, fam);
    if (create_queries == NULL || destroy_queries == NULL || query_results == NULL || reset_queries == NULL || write_stamp == NULL
        || family >= n || fam[family].timestampValidBits == 0) {
        return;
    }
    b->mask = UINT64_MAX >> (64u - fam[family].timestampValidBits);
    b->tick_ns = (double)props.limits.timestampPeriod;
    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    ci.queryType = VK_QUERY_TYPE_TIMESTAMP;
    ci.queryCount = 2u * STEPS;
    if (create_queries(b->device, &ci, NULL, &b->queries) != VK_SUCCESS) {
        b->queries = VK_NULL_HANDLE;
    }
}

/* ---- MML_VK_SLOW=cpu:MS | wait:MS | card:N: a planted slowdown ------------------------------------------------ */

/* For tools/pc/pass_time.py, which must find each: MS more milliseconds of processor time or of sleep a picture, or every copy
 * of drawn pixels made N times over (the same pixels to the same place: the picture stays). */
static u32 slow_cpu, slow_wait, slow_card;

static void slow_read(void) {
    const char *v = getenv("MML_VK_SLOW");
    char rest;

    if (v == NULL || *v == '\0') {
        return;
    }
    if (!(sscanf(v, "cpu:%u%c", &slow_cpu, &rest) == 1 || sscanf(v, "wait:%u%c", &slow_wait, &rest) == 1
          || sscanf(v, "card:%u%c", &slow_card, &rest) == 1) || slow_cpu > 1000 || slow_wait > 1000 || slow_card > 10000) {
        fprintf(stderr, "pc_game: MML_VK_SLOW=%s: not cpu:MS, wait:MS or card:N\n", v);
        exit(2);
    }
    fprintf(stderr, "pc_game: MML_VK_SLOW=%s: slowed down on purpose (for testing)\n", v);
}

static void slow_picture(void) {
    struct timespec t = {slow_wait / 1000u, (long)(slow_wait % 1000u) * 1000000};
    uint64_t end = now() + (uint64_t)slow_cpu * 1000000u;

    if (slow_wait != 0) {
        nanosleep(&t, NULL);
    }
    while (slow_cpu != 0 && now() < end) {
    }
}

/* ---- in the driver's place ---------------------------------------------------------------------------------- */

static VKAPI_ATTR VkResult VKAPI_CALL clock_CreateDevice(VkPhysicalDevice pd, const VkDeviceCreateInfo *ci, const VkAllocationCallbacks *a, VkDevice *out) {
    physical = pd;
    family = ci->pQueueCreateInfos[0].queueFamilyIndex;
    return real_vkCreateDevice(pd, ci, a, out);
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_AllocateCommandBuffers(VkDevice d, const VkCommandBufferAllocateInfo *ai, VkCommandBuffer *out) {
    VkResult r = real_vkAllocateCommandBuffers(d, ai, out);
    u32 i;

    if (r == VK_SUCCESS && ai->commandBufferCount == 1) {
        for (i = 0; i < BUFFERS; i++) {
            Buffer *b = &buffers[i];

            if (b->cmd == VK_NULL_HANDLE) {
                memset(b, 0, sizeof(*b));
                b->cmd = *out;
                b->from = ai->commandPool;
                b->device = d;
                add_queries(b);
                break;
            }
        }
    }
    return r;
}

/* its command buffers go with it; their owner has waited for the card */
static VKAPI_ATTR void VKAPI_CALL clock_DestroyCommandPool(VkDevice d, VkCommandPool pool, const VkAllocationCallbacks *a) {
    u32 i;

    for (i = 0; i < BUFFERS; i++) {
        if (buffers[i].cmd != VK_NULL_HANDLE && buffers[i].device == d && buffers[i].from == pool) {
            if (buffers[i].queries != VK_NULL_HANDLE) {
                destroy_queries(d, buffers[i].queries, NULL);
            }
            memset(&buffers[i], 0, sizeof(buffers[i]));
        }
    }
    real_vkDestroyCommandPool(d, pool, a);
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_BeginCommandBuffer(VkCommandBuffer cmd, const VkCommandBufferBeginInfo *bi) {
    VkResult r = real_vkBeginCommandBuffer(cmd, bi);
    Buffer *b = buffer_of(cmd);

    if (r == VK_SUCCESS && b != NULL) {
        b->steps = b->over = 0;
        if (b->queries != VK_NULL_HANDLE) {
            reset_queries(cmd, b->queries, 0, 2u * STEPS);
        }
        (void)step_begin(b, STEP_ALL);
    }
    return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_EndCommandBuffer(VkCommandBuffer cmd) {
    Buffer *b = buffer_of(cmd);

    if (b != NULL && b->steps != 0) {
        step_end(b, 0);
    }
    return real_vkEndCommandBuffer(cmd);
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_QueueSubmit(VkQueue q, u32 n, const VkSubmitInfo *si, VkFence fence) {
    uint64_t begin = now();
    VkResult r = real_vkQueueSubmit(q, n, si, fence);
    Buffer *b = n == 1 && si->commandBufferCount == 1 ? buffer_of(si->pCommandBuffers[0]) : NULL;

    sum.submit_ns += now() - begin;
    sum.submits++;
    if (r == VK_SUCCESS && b != NULL) {
        b->fence = fence;
    }
    return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_WaitForFences(VkDevice d, u32 n, const VkFence *fences, VkBool32 all, uint64_t timeout) {
    uint64_t begin = now(), waited;
    VkResult r = real_vkWaitForFences(d, n, fences, all, timeout);
    u32 i;

    waited = now() - begin;
    for (i = 0; i < BUFFERS; i++) {
        Buffer *b = &buffers[i];

        if (n == 1 && b->cmd != VK_NULL_HANDLE && b->device == d && b->fence == fences[0]) {
            *(b->presenter ? &sum.show_wait_ns : &sum.draw_wait_ns) += waited;
            if (r == VK_SUCCESS) {
                collect(b);
            }
            break;
        }
    }
    return r;
}

static VKAPI_ATTR void VKAPI_CALL clock_CmdCopyImage(VkCommandBuffer cmd, VkImage s, VkImageLayout sl, VkImage t, VkImageLayout tl, u32 n, const VkImageCopy *c) {
    Buffer *b = buffer_of(cmd);
    u32 step = step_begin(b, STEP_COPY), i;

    real_vkCmdCopyImage(cmd, s, sl, t, tl, n, c);
    for (i = 1; i < slow_card; i++) {
        real_vkCmdCopyImage(cmd, s, sl, t, tl, n, c);
    }
    step_end(b, step);
    sum.copies++;
}

static VKAPI_ATTR void VKAPI_CALL clock_CmdCopyImageToBuffer(VkCommandBuffer cmd, VkImage s, VkImageLayout sl, VkBuffer t, u32 n, const VkBufferImageCopy *c) {
    Buffer *b = buffer_of(cmd);
    u32 step = step_begin(b, STEP_READ);

    real_vkCmdCopyImageToBuffer(cmd, s, sl, t, n, c);
    step_end(b, step);
    sum.reads++;
}

static VKAPI_ATTR void VKAPI_CALL clock_CmdBlitImage(VkCommandBuffer cmd, VkImage s, VkImageLayout sl, VkImage t, VkImageLayout tl, u32 n, const VkImageBlit *c, VkFilter f) {
    Buffer *b = buffer_of(cmd);
    u32 step = step_begin(b, STEP_BLIT);

    real_vkCmdBlitImage(cmd, s, sl, t, tl, n, c, f);
    step_end(b, step);
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_CreateSwapchainKHR(VkDevice d, const VkSwapchainCreateInfoKHR *ci, const VkAllocationCallbacks *a, VkSwapchainKHR *out) {
    sum.window_w = ci->imageExtent.width;
    sum.window_h = ci->imageExtent.height;
    return real_vkCreateSwapchainKHR(d, ci, a, out);
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_AcquireNextImageKHR(VkDevice d, VkSwapchainKHR chain, uint64_t timeout, VkSemaphore s, VkFence f, u32 *image) {
    uint64_t begin = now();
    VkResult r = real_vkAcquireNextImageKHR(d, chain, timeout, s, f, image);

    sum.acquire_ns += now() - begin;
    return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL clock_QueuePresentKHR(VkQueue q, const VkPresentInfoKHR *pi) {
    uint64_t begin;
    VkResult r;

    slow_picture();
    begin = now();
    r = real_vkQueuePresentKHR(q, pi);
    sum.handover_ns += now() - begin;
    return r;
}

/* ---- MML_VK_HANDOVER=0: everything but the hand-over -------------------------------------------------------- */

/* The window keeps its size and its picture is drawn whole, but into images of our own that no window system ever gets: what is
 * then missing from a run's time is the window system's share. For measuring only; the window stays empty. */
#define OWN_IMAGES 3u

typedef struct {
    VkImage image[OWN_IMAGES];
    VkDeviceMemory memory[OWN_IMAGES];
    u32 next;
} OwnChain;

static struct {
    VkDevice device;
    VkQueue queue;
} own_queue[BUFFERS];           /* each device's one queue; the newest first */
static PFN_vkQueueSubmit own_submit;

static VKAPI_ATTR void VKAPI_CALL own_DestroySwapchainKHR(VkDevice d, VkSwapchainKHR chain, const VkAllocationCallbacks *a) {
    OwnChain *c = (OwnChain *)(uintptr_t)chain;
    u32 i;

    (void)a;
    if (c == NULL) {
        return;
    }
    vkDeviceWaitIdle(d);
    for (i = 0; i < OWN_IMAGES; i++) {
        vkDestroyImage(d, c->image[i], NULL);
        vkFreeMemory(d, c->memory[i], NULL);
    }
    free(c);
}

static VKAPI_ATTR VkResult VKAPI_CALL own_CreateSwapchainKHR(VkDevice d, const VkSwapchainCreateInfoKHR *ci, const VkAllocationCallbacks *a, VkSwapchainKHR *out) {
    OwnChain *c = calloc(1, sizeof(*c));
    VkPhysicalDeviceMemoryProperties mp;
    VkResult r = c != NULL ? VK_SUCCESS : VK_ERROR_OUT_OF_HOST_MEMORY;
    u32 i, k;

    vkGetPhysicalDeviceMemoryProperties(physical, &mp);
    for (i = 0; i < OWN_IMAGES && r == VK_SUCCESS; i++) {
        VkImageCreateInfo ii;
        VkMemoryRequirements req;
        VkMemoryAllocateInfo ai;

        memset(&ii, 0, sizeof(ii));
        ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = ci->imageFormat;
        ii.extent.width = ci->imageExtent.width;
        ii.extent.height = ci->imageExtent.height;
        ii.extent.depth = ii.mipLevels = ii.arrayLayers = 1;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.tiling = VK_IMAGE_TILING_OPTIMAL;
        ii.usage = ci->imageUsage;
        r = vkCreateImage(d, &ii, NULL, &c->image[i]);
        if (r != VK_SUCCESS) {
            c->image[i] = VK_NULL_HANDLE;
            break;
        }
        vkGetImageMemoryRequirements(d, c->image[i], &req);
        memset(&ai, 0, sizeof(ai));
        ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        ai.allocationSize = req.size;
        for (k = 0; k < mp.memoryTypeCount; k++) {
            if ((req.memoryTypeBits >> k & 1u) != 0 && (mp.memoryTypes[k].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0) {
                break;
            }
        }
        ai.memoryTypeIndex = k;
        r = k < mp.memoryTypeCount ? vkAllocateMemory(d, &ai, NULL, &c->memory[i]) : VK_ERROR_OUT_OF_DEVICE_MEMORY;
        if (r != VK_SUCCESS) {
            c->memory[i] = VK_NULL_HANDLE;
            break;
        }
        r = vkBindImageMemory(d, c->image[i], c->memory[i], 0);
    }
    sum.window_w = ci->imageExtent.width;
    sum.window_h = ci->imageExtent.height;
    if (r != VK_SUCCESS) {
        own_DestroySwapchainKHR(d, (VkSwapchainKHR)(uintptr_t)c, a);
        return r;
    }
    *out = (VkSwapchainKHR)(uintptr_t)c;
    return VK_SUCCESS;
}

static VKAPI_ATTR VkResult VKAPI_CALL own_GetSwapchainImagesKHR(VkDevice d, VkSwapchainKHR chain, u32 *n, VkImage *out) {
    (void)d;
    if (*n < OWN_IMAGES) {
        return VK_INCOMPLETE;
    }
    *n = OWN_IMAGES;
    memcpy(out, ((OwnChain *)(uintptr_t)chain)->image, sizeof(VkImage) * OWN_IMAGES);
    return VK_SUCCESS;
}

/* the semaphores do what they do with a window: one is signalled here, the other waited for in own_QueuePresentKHR */
static VKAPI_ATTR VkResult VKAPI_CALL own_AcquireNextImageKHR(VkDevice d, VkSwapchainKHR chain, uint64_t timeout, VkSemaphore s, VkFence f, u32 *image) {
    OwnChain *c = (OwnChain *)(uintptr_t)chain;
    VkSubmitInfo si;
    u32 i;

    (void)timeout;
    for (i = 0; i < BUFFERS && own_queue[i].device != d; i++) {
    }
    if (i == BUFFERS) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &s;
    *image = c->next;
    c->next = (c->next + 1u) % OWN_IMAGES;
    return own_submit(own_queue[i].queue, 1, &si, f);
}

static VKAPI_ATTR VkResult VKAPI_CALL own_QueuePresentKHR(VkQueue q, const VkPresentInfoKHR *pi) {
    static const VkPipelineStageFlags at = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    VkSubmitInfo si;

    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = pi->pWaitSemaphores;
    si.pWaitDstStageMask = &at;
    return own_submit(q, 1, &si, VK_NULL_HANDLE);
}

static PFN_vkGetDeviceQueue real_vkGetDeviceQueue;

static VKAPI_ATTR void VKAPI_CALL own_GetDeviceQueue(VkDevice d, u32 fam, u32 index, VkQueue *q) {
    real_vkGetDeviceQueue(d, fam, index, q);
    memmove(own_queue + 1, own_queue, sizeof(own_queue) - sizeof(own_queue[0]));
    own_queue[0].device = d;
    own_queue[0].queue = *q;
}

/* ---- on and off --------------------------------------------------------------------------------------------- */

void vkclock_on(void) {
    on = 1;
}

void vkclock_take(VkClock *out) {
    u32 w = sum.window_w, h = sum.window_h;

    *out = sum;
    memset(&sum, 0, sizeof(sum));
    sum.window_w = w;       /* the window stays until the next swapchain */
    sum.window_h = h;
}

void vkclock_presenter(VkCommandBuffer cmd) {
    Buffer *b = buffer_of(cmd);

    if (b != NULL) {
        b->presenter = 1;
    }
}

void vkclock_install(VkInstance instance, PFN_vkGetInstanceProcAddr get) {
    const char *v;

    if (!on) {
        return;
    }
#define FIND(to, name) to = (PFN_##name)get(instance, #name)
    FIND(create_queries, vkCreateQueryPool);
    FIND(destroy_queries, vkDestroyQueryPool);
    FIND(query_results, vkGetQueryPoolResults);
    FIND(reset_queries, vkCmdResetQueryPool);
    FIND(write_stamp, vkCmdWriteTimestamp);
    slow_read();
    v = getenv("MML_VK_HANDOVER");
    if (v != NULL && strcmp(v, "0") == 0 && vkCreateSwapchainKHR != NULL) {
        own_submit = vkQueueSubmit;
        real_vkGetDeviceQueue = vkGetDeviceQueue;
        vkGetDeviceQueue = own_GetDeviceQueue;
        vkCreateSwapchainKHR = own_CreateSwapchainKHR;
        vkDestroySwapchainKHR = own_DestroySwapchainKHR;
        vkGetSwapchainImagesKHR = own_GetSwapchainImagesKHR;
        vkAcquireNextImageKHR = own_AcquireNextImageKHR;
        vkQueuePresentKHR = own_QueuePresentKHR;
        fprintf(stderr, "pc_game: MML_VK_HANDOVER=0: no picture reaches the window (for measuring)\n");
    }
#define KEEP(name) real_##name = name;
    TAKEN(KEEP)
    vkCreateDevice = clock_CreateDevice;
    vkAllocateCommandBuffers = clock_AllocateCommandBuffers;
    vkDestroyCommandPool = clock_DestroyCommandPool;
    vkBeginCommandBuffer = clock_BeginCommandBuffer;
    vkEndCommandBuffer = clock_EndCommandBuffer;
    vkQueueSubmit = clock_QueueSubmit;
    vkWaitForFences = clock_WaitForFences;
    vkCmdCopyImage = clock_CmdCopyImage;
    vkCmdCopyImageToBuffer = clock_CmdCopyImageToBuffer;
    vkCmdBlitImage = clock_CmdBlitImage;
    if (vkCreateSwapchainKHR != NULL && vkCreateSwapchainKHR != clock_CreateSwapchainKHR) {
        TAKEN_SURFACE(KEEP)
        vkCreateSwapchainKHR = clock_CreateSwapchainKHR;
        vkAcquireNextImageKHR = clock_AcquireNextImageKHR;
        vkQueuePresentKHR = clock_QueuePresentKHR;
    }
}

#else /* !MML_VK */

void vkclock_on(void) {
}

void vkclock_take(VkClock *out) {
    memset(out, 0, sizeof(*out));
}

#endif
