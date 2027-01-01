/* The Vulkan GPU (gpu_vk.h). The command decoder follows gpu_soft.c rule for rule (the lengths, the vertex
 * fields, the size limit, R14's offset wrap, the texture-page attribute); what is drawn is drawn by one pipeline whose
 * fragment shader works in the PS1's integers (shaders/prim.frag). Written from psx-spx, gpu_soft.c and the Vulkan
 * specification.
 *
 * VRAM is three or four images, all RGBA8 (a 5-bit channel c is stored as c / 31, the mask bit as alpha 0 or 1), with layouts chosen at each use:
 *   rt     1024 N x 512 N: what primitives, fills and uploads draw into (the colour attachment);
 *   tex    the same size: destination reads, also texture and CLUT reads at N = 1. A primitive cannot sample the image it draws
 *          into, so the pixels drawn since the last copy (`dirty`, one box per 32 rows) are copied from rt before a textured
 *          primitive whose page or CLUT they touch, and before a primitive that reads the pixels it draws over (a
 *          semi-transparent one, or any one under "check mask before draw") when they touch its own box. The pipeline
 *          has no blending: the shader computes the four modes and the mask test in integers from that copy;
 *   stage  1024 x 512: uploads arrive here and are blitted (nearest) up into rt. At N > 1 this
 *          doubles as the native render target for GPUREAD and copies, with its own texture snapshot.
 *          Both passes share one vertex stream. Texture and palette words always come from the native pass.
 * Commands are recorded into one command buffer in the order the GPU words arrive and submitted when a readback needs
 * the result or a buffer is full. Vertices wait in a host-visible buffer; a run of them is one draw. */
#ifdef MML_VK

#include "gpu_vk.h"
#include "../gpu_soft.h"

#include "../gpu_soft.h"
#include "vk_device.h"
#include "gpu_vk_share.h"
#include "dither.h"
#include "prim.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "prim_frag.spv.h"
#include "prim_vert.spv.h"
#include "depth_prim_vert.spv.h"
#include "depth_prim_frag.spv.h"
#include "depth.h"
#include "velocity_prim_vert.spv.h"
#include "velocity_prim_frag.spv.h"
#include "velocity.h"
#include "reactive_prim_frag.spv.h"
#include "reactive.h"

#define VRAM_W 1024
#define VRAM_H 512
#define VRAM_FORMAT VK_FORMAT_R8G8B8A8_UNORM
#define VELOCITY_FORMAT VK_FORMAT_R16G16B16A16_SFLOAT

#define MAX_VERTICES 49152u                         /* a multiple of 3 */
#define STAGE_BYTES (3u * VRAM_W * VRAM_H * 4u)     /* snapshot, updates and readback */

#define FLAG_TEXTURED 1u
#define FLAG_RAW 2u
#define FLAG_SET_MASK 4u
#define FLAG_SPRITE 8u
#define FLAG_FILTER 64u
#define FLAG_PATTERN 128u
#define FLAG_DEPTH_SHIFT 4u
#define FLAG_PICTURE (3u << FLAG_DEPTH_SHIFT)   /* a sprite with the depth no texture has: a sharp picture at scale, its 4-bit cell in the native pass */

/* the second flag byte (shaders/prim.frag) */
#define MODE_SEMI 1u
#define MODE_ABR_SHIFT 1u
#define MODE_MASK_CHECK 8u
#define MODE_PAIRS 16u
#define MODE_SPAN 32u
#define MODE_OFF_GRID 128u  /* the exact corners are not the whole-pixel ones */
#define MODE_READS (MODE_SEMI | MODE_MASK_CHECK)    /* the shader reads the old pixel */

/* the bits of a polygon's texture-page attribute that act on GP0(E1h) (gpu_soft.c) */
#define TPAGE_ATTR_MASK 0x9FFu

typedef struct {
    s16 x, y;
    s16 u, v;
    u8 r, g, b, flags;
    u16 page_x, page_y, clut_x, clut_y;
    s16 tri[6];         /* the triangle's three positions (x, y each), the same on its three vertices */
    u8 mode, window[3];
    s16 corners[8];  /* a sprite: UVs for integer-grid sampling across its diagonal; else the three corners' u, v and colours (put_vertex) */
    float exact[4];     /* x, y in VRAM pixels with their fraction, the view depth, and 1 when they are to be used (gpu_vk_exact) */
} Vertex;

/* x1 and y1 exclusive; empty when x0 >= x1 or y0 >= y1 */
typedef struct {
    s32 x0, y0, x1, y1;
} Rect;

typedef struct {
    float scale;
    s32 clip_x0, clip_x1;       /* the draw area's first and last column */
    float view_lo, view_size;   /* the viewport's first PS1 coordinate and its length, the same on both axes (objects_make) */
    s32 ink;
    float jitter_x, jitter_y;
} Push;

/* one pixel of the staging buffer (VK_FORMAT_R8G8B8A8_UNORM: four bytes in this order; `a` holds the mask bit) */
typedef struct {
    u8 r, g, b, a;
} Rgba8;

static struct {
    int ready;
    int failed;
    char error[256];
    VkResult fail_code;         /* the call's answer that made `failed` */
    VkDev dev;
    int borrowed;               /* the device is another owner's (gpu_vk_move): never closed here */
    u32 scale;                  /* the size the images have */
    u32 shrink;                 /* ... and the presenter shows the picture this many times smaller (gpu_vk_set_picture); 0 before a start: 1 */
    int scaled_pattern, filter;
    u32 limit;
    s32 view_lo;        /* the viewport in PS1 coordinates, a square [view_lo, view_lo + view_size) on both axes (objects_make) */
    u32 view_size;
    VkDeviceSize allocated;
    float jitter_x, jitter_y;
    VkImage words;
    VkDeviceMemory words_mem;
    VkImageView words_view, stage_view;
    VkFramebuffer native_fb;
    VkImage rt, tex, stage;
    VkDeviceMemory rt_mem, tex_mem, stage_mem;
    VkImageView rt_view, tex_view;
    VkImage art;                /* the sharp pictures (gpu_vk_pictures), at scale > 1 only */
    VkDeviceMemory art_mem;
    VkImageView art_view;
    VkImageLayout art_layout;
    VkBuffer vbuf, sbuf;
    VkDeviceMemory vbuf_mem, sbuf_mem;
    Vertex *vmap;
    u8 *smap;
    VkSampler sampler;
    VkRenderPass pass;
    VkFramebuffer fb;
    VkShaderModule vs, fs;
    VkDescriptorSetLayout dsl;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDepthPicture depth;
    VkDepthPicture velocity;    /* the velocity picture (velocity.h), when asked for */
    VkBuffer mbuf;              /* its vertices, one per vertex of vbuf */
    VkDeviceMemory mbuf_mem;
    VkVelocityVertex *mmap;
    VkReactive reactive;        /* the mask for what has no motion data (reactive.h), when asked for */
    VkWorldPage world[2];       /* what FSR 2.3 and 3.1 read of each display page, while `live` */
    int live;                   /* these objects were made for them (gpu_vk_inputs) */
    int batch_semi;             /* a waiting vertex is a semi-transparent primitive's */
    VkDescriptorPool dpool;
    VkDescriptorSet dset;
    VkCommandPool cpool;
    VkCommandBuffer cmd;
    VkFence fence;
    int recording, in_pass, bound;
    VkImageLayout layouts[4]; /* rt, tex, stage, words */
    u32 vtx_count, batch_start;
    u32 stage_used;
    Rect dirty[VRAM_H / 32];
    int pending;
    /* the drawing environment, as gpu_soft keeps it */
    u32 draw_mode, tex_window;
    s32 area_x1, area_y1, area_x2, area_y2;
    s32 off_x, off_y;
    u32 mask_set, mask_check;
    /* a GP0(A0h) upload waiting for data */
    int wr_active;
    u32 wr_x, wr_y, wr_w, wr_h, wr_idx;
    u16 *wr_buf;
    VkReadPort port;
    /* the exact corners of the next polygon (gpu_vk_exact): for that one command only */
    u32 exact_n;
    GpuVkCorner exact[4];
    /* the same for its corners' motion (gpu_vk_motion) */
    u32 motion_n, motion_class;
    int velocity_aside;         /* gpu_vk_depth_aside is on: the list check's drawing is not the game's */
    GpuVkMotion motion[4];
    GpuVkStats stats;
} g;

/* The alternate colour attachments share the pipeline and command stream.
 * A switch ends the render pass. Sampled mirrors are invalidated on both
 * switches, so the next reader refreshes from the correct attachment. */
typedef struct {
    VkImage image;
    VkImageView view;
    VkDeviceMemory memory;
    VkFramebuffer fb;
    VkImageLayout layout;
    u32 made;           /* its number for the presenter (gpu_vk_between_picture) */
} Alternate;

/* One in-between picture: what a replay draws into. */
typedef struct {
    Alternate colour, native, depth;    /* depth: when there is a depth picture */
    int seeded, valid;
} Set;

/* The selector resolves copies and masked transfers once, on the live
 * image. Keep those writes in draw order, including listener patches.
 * A replay cannot issue a read or reconstruct a transfer from newer VRAM. */
typedef struct {
    u32 draws, x, y, w, h, at;
} SavedWrite;

static struct Between {
    Set set[GPU_VK_BETWEEN_MAX];
    u32 first, taken;                   /* the seeds of the last flip begin at set `first`; replays begun since */
    Set *now, *last;                    /* the replay under way, and the one that ended last */
    int seeded, active, overflow, extra;    /* seeded: sets that still wait for their replay */
    int no_room;                        /* the device had no memory for a set at this scale: none is asked for again */
    Alternate *aside;                   /* a list check draws into it (gpu_vk_depth_aside) */
    u32 env[6];
    int port_valid;
    u32 draws, count, used, next, replayed;
    SavedWrite writes[16384];
    u16 pixels[4 * VRAM_W * VRAM_H];
} between;

/* no replay may begin before the next seeds; a picture that is ready stays */
static void unseed(void) {
    between.seeded = 0;
    for (u32 i = 0; i < GPU_VK_BETWEEN_MAX; i++) between.set[i].seeded = 0;
}

static u32 alternates_made;     /* the same for the in-between pictures, in numbers of their own (the top bit) */
/* Game_display_setup uses two independent pages. A clear starts a new
 * candidate. Only an uninterrupted screen-space suffix can be lifted. */
enum LayerState { UNSAFE, WORLD, INK };
static struct {
    Alternate world, ink;
    enum LayerState page[2];
    int solid[2];       /* the page holds 3D since its clear */
    int behind;         /* the primitive in hand lies behind all 3D of its page: none was drawn since the clear */
    int enabled, drawing, polygon, subtract;
    VkPipeline compose[2];
} layers;

static void exchange(Alternate *, VkImage *, VkFramebuffer *, VkImageLayout *);
static void layer_primitive(Rect box, int screen);
static void layer_write(Rect box, int clear);

/* Not in `g` or `layers`: it outlives the objects, which are made again to follow it. */
static int inputs_wanted;

void gpu_vk_inputs(int on) { inputs_wanted = on != 0; }
/* nor these: a count that started again would name an old picture */
static u32 page_clears[2], page_touched[2];

u32 gpu_vk_page_clears(int page) { return page_clears[page & 1]; }
u32 gpu_vk_page_touched(int page) { return page_touched[page & 1]; }
int gpu_vk_inputs_made(void) { return g.ready && !g.failed && g.live; }

void gpu_vk_layers(int enabled) {
    if (layers.enabled != enabled) {
        layers.page[0] = layers.page[1] = UNSAFE;
        layers.enabled = enabled;
    }
}

void gpu_vk_projected(int any) {
    layers.polygon = any < 0 ? -2 : any ? -1 : 1;
}

static u32 generation;          /* counts the image sets made: a presenter's descriptor of rt is stale when it changed */

/* ---- helpers ------------------------------------------------------------------------------------------------ */

static s32 sext11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

static s32 iabs(s32 v) {
    return v < 0 ? -v : v;
}

static s32 imin(s32 a, s32 b) {
    return a < b ? a : b;
}

static s32 imax(s32 a, s32 b) {
    return a > b ? a : b;
}

static int fail(const char *what, VkResult r) {
    if (!g.failed) {
        g.failed = 1;
        g.fail_code = r;
        snprintf(g.error, sizeof(g.error), "%s failed (%d)", what, (int)r);
    }
    return 0;
}

/* 1 when the call succeeded; the first failure is kept and stops the renderer */
static int ok(VkResult r, const char *what) {
    return r == VK_SUCCESS ? 1 : fail(what, r);
}

static int rect_empty(Rect r) {
    return r.x0 >= r.x1 || r.y0 >= r.y1;
}

static Rect rect_clip_vram(Rect r) {
    r.x0 = imax(r.x0, 0);
    r.y0 = imax(r.y0, 0);
    r.x1 = imin(r.x1, VRAM_W);
    r.y1 = imin(r.y1, VRAM_H);
    return r;
}

static int rects_touch(Rect a, Rect b) {
    return !rect_empty(a) && !rect_empty(b) && a.x0 < b.x1 && b.x0 < a.x1 && a.y0 < b.y1 && b.y0 < a.y1;
}

/* the draw area cut to VRAM, as an exclusive rectangle (gpu_soft: the area's right and bottom are inclusive) */
static Rect draw_area(void) {
    Rect r;

    r.x0 = g.area_x1;
    r.y0 = g.area_y1;
    r.x1 = g.area_x2 + 1;
    r.y1 = g.area_y2 + 1;
    return rect_clip_vram(r);
}

static void dirty_add(Rect r) {
    g.port.valid = 0;
    r = rect_clip_vram(r);
    if (rect_empty(r)) {
        return;
    }
    g.pending = 1;
    for (s32 i = r.y0 / 32; i <= (r.y1 - 1) / 32; ++i) {
        Rect *d = &g.dirty[i];
        Rect part = {r.x0, imax(r.y0, i * 32), r.x1, imin(r.y1, i * 32 + 32)};
        if (rect_empty(*d)) {
            *d = part;
        } else {
            d->x0 = imin(d->x0, part.x0);
            d->y0 = imin(d->y0, part.y0);
            d->x1 = imax(d->x1, part.x1);
            d->y1 = imax(d->y1, part.y1);
        }
    }
}

static int dirty_touch(Rect r) {
    for (s32 i = r.y0 / 32; i <= (r.y1 - 1) / 32; ++i) {
        if (!rect_empty(g.dirty[i]) && rects_touch(r, g.dirty[i])) return 1;
    }
    return 0;
}

/* ---- recording ---------------------------------------------------------------------------------------------- */

static void cmd_begin(void) {
    VkCommandBufferBeginInfo bi;

    if (g.recording || g.failed) {
        return;
    }
    memset(&bi, 0, sizeof(bi));
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (ok(vkBeginCommandBuffer(g.cmd, &bi), "vkBeginCommandBuffer")) {
        g.recording = 1;
        g.bound = 0;
    }
}

#define SOURCE VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
#define DEST VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
#define SAMPLE VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
#define TARGET VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL

/* Order each image against its last use, including consecutive writes in the
 * same layout. Zero leaves that image alone. The two snapshot copies use
 * disjoint images and share one dependency before and one at next use. */
static void prepare_images(VkImageLayout rt, VkImageLayout tex, VkImageLayout stage, VkImageLayout words) {
    VkImage images[] = {g.rt, g.tex, g.stage, g.words};
    VkImageLayout next[] = {rt, tex, stage, words};
    VkImageMemoryBarrier b[4] = {0};
    u32 count = 0;

    for (u32 i = 0; i < 4; ++i) {
        if (!next[i] || !images[i]) continue;
        VkImageMemoryBarrier *p = &b[count++];
        p->sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        p->oldLayout = g.layouts[i];
        p->newLayout = g.layouts[i] = next[i];
        p->srcAccessMask = p->oldLayout ? VK_ACCESS_MEMORY_WRITE_BIT : 0;
        p->dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
        p->srcQueueFamilyIndex = p->dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        p->image = images[i];
        p->subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        p->subresourceRange.levelCount = p->subresourceRange.layerCount = 1;
    }
    vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                         0, 0, NULL, 0, NULL, count, b);
}

static void pass_begin(u32 n) {
    VkRenderPassBeginInfo rb;
    VkViewport vp;
    VkDeviceSize zero = 0;

    cmd_begin();
    if (g.in_pass || !g.recording) {
        return;
    }
    memset(&rb, 0, sizeof(rb));
    rb.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rb.renderPass = g.pass;
    rb.framebuffer = n == g.scale ? g.fb : g.native_fb;
    rb.renderArea.extent.width = VRAM_W * n;
    rb.renderArea.extent.height = VRAM_H * n;
    prepare_images(n == g.scale ? TARGET : 0, SAMPLE, n == g.scale ? 0 : TARGET, SAMPLE);
    vkCmdBeginRenderPass(g.cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
    if (!g.bound) {
        vkCmdBindPipeline(g.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g.pipeline);
        vkCmdBindDescriptorSets(g.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g.layout, 0, 1, &g.dset, 0, NULL);
        vkCmdBindVertexBuffers(g.cmd, 0, 1, &g.vbuf, &zero);
        g.bound = 1;
    }
    memset(&vp, 0, sizeof(vp));
    vp.x = vp.y = (float)(g.view_lo * (s32)n);
    vp.width = vp.height = (float)(g.view_size * n);
    vp.maxDepth = 1.0f;
    vkCmdSetViewport(g.cmd, 0, 1, &vp);
    g.in_pass = 1;
}

static void pass_end(void) {
    if (!g.in_pass) {
        return;
    }
    vkCmdEndRenderPass(g.cmd);
    g.in_pass = 0;
}

/* The velocity picture follows the game's own drawing only: a private picture (between) and a list drawn again for its
 * check (aside) neither draw into it nor clear it. */
static int velocity_live(void) {
    return g.velocity.image != VK_NULL_HANDLE && !between.active && !g.velocity_aside;
}

/* records the waiting vertices as one draw, under the draw area as it stands (every change of the area emits first) */
static void draw_batch(u32 n) {
    Rect a = draw_area();
    VkRect2D sc;
    Push push;

    if (g.vtx_count == g.batch_start || g.failed) {
        g.batch_start = g.vtx_count;
        return;
    }
    pass_begin(n);
    if (g.in_pass && !rect_empty(a)) {
        sc.offset.x = a.x0 * (s32)n;
        sc.offset.y = a.y0 * (s32)n;
        sc.extent.width = (u32)(a.x1 - a.x0) * n;
        sc.extent.height = (u32)(a.y1 - a.y0) * n;
        vkCmdSetScissor(g.cmd, 0, 1, &sc);
        push.ink = 0;
        push.jitter_x = n > 1 && velocity_live() ? g.jitter_x : 0;
        push.jitter_y = n > 1 && velocity_live() ? g.jitter_y : 0;
        push.scale = (float)n;
        push.clip_x0 = a.x0;
        push.clip_x1 = a.x1 - 1;
        push.view_lo = (float)g.view_lo;
        push.view_size = (float)g.view_size;
        vkCmdPushConstants(g.cmd, g.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
        if (between.active) g.stats.between_draw_calls++;
        vkCmdDraw(g.cmd, g.vtx_count - g.batch_start, 1, g.batch_start, 0);
        if (layers.drawing && n == g.scale) {
            /* Same scissor, texels, old destination snapshot and mask tests.
             * Only surviving fragments set coverage, even for equal colours. */
            pass_end();
            exchange(&layers.ink, &g.rt, &g.fb, &g.layouts[0]);
            pass_begin(n);
            /* A subtractive sprite can also have opaque texels. They go
             * through the ordinary over operation, disjoint from the
             * reverse-subtract pass. A destination read ends a batch on
             * overlap, so no two dependent fragments change places. */
            for (int take = 0; take <= layers.subtract; ++take) {
                vkCmdBindPipeline(g.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layers.compose[take]);
                push.ink = 1 + take;
                vkCmdPushConstants(g.cmd, g.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
                vkCmdDraw(g.cmd, g.vtx_count - g.batch_start, 1, g.batch_start, 0);
            }
            g.bound = 0;
            pass_end();
            exchange(&layers.ink, &g.rt, &g.fb, &g.layouts[0]);
            push.ink = 0;
            vkCmdPushConstants(g.cmd, g.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(push), &push);
        }
        if (g.depth.image && n == g.scale) {
            pass_end();
            depth_draw(&g.depth, g.cmd, g.batch_start, g.vtx_count - g.batch_start);
            g.bound = 0;
        }
        if (velocity_live() && n == g.scale) {
            pass_end();
            velocity_draw(&g.velocity, g.cmd, g.mbuf, g.batch_start, g.vtx_count - g.batch_start);
            g.stats.velocity_draws++;
            if (g.reactive.cover && g.batch_semi) {     /* the solid ones again too: the order within the batch counts */
                depth_draw_with(&g.velocity, g.cmd, g.reactive.cover, g.batch_start, g.vtx_count - g.batch_start);
                g.stats.reactive_draws++;
            }
            g.bound = 0;
        }
    }
}

static void batch_emit(void) {
    if (g.scale > 1 && g.vtx_count != g.batch_start) {
        pass_end();
        draw_batch(1);
        pass_end();
    }
    draw_batch(g.scale);
    g.batch_start = g.vtx_count;
    g.batch_semi = 0;
}

u32 gpu_vk_generation(void) { return generation; }

int gpu_vk_jitter(float x, float y) {
    if (!g.ready || g.failed || !velocity_live() || !g.depth.image || g.scale == 1 ||
        !(fabsf(x) <= 0.5f && fabsf(y) <= 0.5f)) return 0;
    batch_emit();
    g.jitter_x = x;
    g.jitter_y = y;
    return !g.failed;
}

/* sends what was recorded and waits for it; the vertex and staging buffers are free again afterwards */
static void submit_wait(void) {
    VkSubmitInfo si;

    batch_emit();
    if (g.failed || !g.recording) {
        return;
    }
    pass_end();
    g.recording = 0;
    g.vtx_count = g.batch_start = 0;
    g.stage_used = 0;
    if (!ok(vkEndCommandBuffer(g.cmd), "vkEndCommandBuffer")) {
        return;
    }
    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &g.cmd;
    if (!ok(vkQueueSubmit(g.dev.queue, 1, &si, g.fence), "vkQueueSubmit")
        || !ok(vkWaitForFences(g.dev.device, 1, &g.fence, VK_TRUE, UINT64_MAX), "vkWaitForFences")
        || !ok(vkResetFences(g.dev.device, 1, &g.fence), "vkResetFences")
        || !ok(vkResetCommandBuffer(g.cmd, 0), "vkResetCommandBuffer")) {
        return;
    }
    g.stats.submits++;
}

/* outside a render pass, recording, with the waiting vertices drawn: where a transfer command may be recorded */
static int transfer_begin(void) {
    batch_emit();
    pass_end();
    cmd_begin();
    return g.recording && !g.failed;
}

static void set_layers(VkImageSubresourceLayers *l) {
    memset(l, 0, sizeof(*l));
    l->aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    l->layerCount = 1;
}

/* Non-overlapping row bands keep gaps between distant writes out of the
 * copy. Join adjacent equal spans (notably full VRAM uploads). */
static u32 copy_regions(VkImageCopy *regions, s32 scale) {
    u32 count = 0;
    for (u32 i = 0; i < VRAM_H / 32; ++i) {
        Rect r = g.dirty[i];
        if (rect_empty(r)) continue;
        s32 x = r.x0 * scale, y = r.y0 * scale;
        u32 width = (r.x1 - r.x0) * scale, height = (r.y1 - r.y0) * scale;
        if (count) {
            VkImageCopy *prev = &regions[count - 1];
            if (prev->srcOffset.x == x && prev->extent.width == width &&
                prev->srcOffset.y + (s32)prev->extent.height == y) {
                prev->extent.height += height;
                continue;
            }
        }
        VkImageCopy *c = &regions[count++];
        memset(c, 0, sizeof(*c));
        set_layers(&c->srcSubresource);
        set_layers(&c->dstSubresource);
        c->srcOffset.x = c->dstOffset.x = x;
        c->srcOffset.y = c->dstOffset.y = y;
        c->extent = (VkExtent3D){width, height, 1};
    }
    return count;
}

static void tex_sync(void) {
    VkImageCopy c[VRAM_H / 32];
    if (!g.pending || !transfer_begin()) return;
    prepare_images(SOURCE, DEST, g.scale > 1 ? SOURCE : 0, DEST);
    u32 count = copy_regions(c, (s32)g.scale);
    vkCmdCopyImage(g.cmd, g.rt, SOURCE, g.tex, DEST, count, c);
    if (g.scale > 1) {
        count = copy_regions(c, 1);
        vkCmdCopyImage(g.cmd, g.stage, SOURCE, g.words, DEST, count, c);
    }
    memset(g.dirty, 0, sizeof(g.dirty));
    g.pending = 0;
    g.stats.tex_syncs++;
}

/* a blit between the PS1-resolution staging image and the same rectangle of rt, scaled */
static void blit_stage(Rect r, int to_rt) {
    VkImageBlit b;
    s32 n = (s32)g.scale;

    memset(&b, 0, sizeof(b));
    set_layers(&b.srcSubresource);
    set_layers(&b.dstSubresource);
    b.srcOffsets[0].x = r.x0 * (to_rt ? 1 : n);
    b.srcOffsets[0].y = r.y0 * (to_rt ? 1 : n);
    b.srcOffsets[1].x = r.x1 * (to_rt ? 1 : n);
    b.srcOffsets[1].y = r.y1 * (to_rt ? 1 : n);
    b.srcOffsets[1].z = 1;
    b.dstOffsets[0].x = r.x0 * (to_rt ? n : 1);
    b.dstOffsets[0].y = r.y0 * (to_rt ? n : 1);
    b.dstOffsets[1].x = r.x1 * (to_rt ? n : 1);
    b.dstOffsets[1].y = r.y1 * (to_rt ? n : 1);
    b.dstOffsets[1].z = 1;
    prepare_images(to_rt ? DEST : SOURCE, 0, to_rt ? SOURCE : DEST, 0);
    vkCmdBlitImage(g.cmd, to_rt ? g.stage : g.rt, SOURCE, to_rt ? g.rt : g.stage, DEST, 1, &b,
                   VK_FILTER_NEAREST);
}

static void stage_region(VkBufferImageCopy *c, Rect r, u32 offset) {
    memset(c, 0, sizeof(*c));
    c->bufferOffset = offset;
    set_layers(&c->imageSubresource);
    c->imageOffset.x = r.x0;
    c->imageOffset.y = r.y0;
    c->imageExtent.width = (u32)(r.x1 - r.x0);
    c->imageExtent.height = (u32)(r.y1 - r.y0);
    c->imageExtent.depth = 1;
}

/* a 5-bit channel as the byte nearest to c / 31, for an upload (never a tie: 31 is odd). A target a shader writes c / 31 to may store
 * either byte beside it: both cards store 164 for 20 / 31, the nearest is 165. */
static u8 c5_to_8(u32 c5) {
    return (u8)((c5 * 510u + 31u) / 62u);
}

static u32 c8_to_5(u32 c8) {
    return (c8 * 62u + 255u) / 510u;
}

/* w x h words at `src` (rows `stride` words apart) into VRAM at (x, y), no wrap: staged at PS1 resolution, blitted up */
static void write_region(u32 x, u32 y, u32 w, u32 h, const u16 *src, u32 stride) {
    VkBufferImageCopy c;
    Rect r;
    u32 bytes = w * h * 4u, xx, yy;
    u8 *dst;

    if (g.failed || w == 0 || h == 0) {
        return;
    }
    if (g.stage_used + bytes > STAGE_BYTES) {
        if (between.active) {
            between.overflow = 1;
            return;
        }
        submit_wait();
    }
    if (!transfer_begin()) {
        return;
    }
    dst = g.smap + g.stage_used;
    for (yy = 0; yy < h; yy++) {
        for (xx = 0; xx < w; xx++) {
            u32 px = src[yy * stride + xx];

            *dst++ = c5_to_8(px & 31u);
            *dst++ = c5_to_8((px >> 5) & 31u);
            *dst++ = c5_to_8((px >> 10) & 31u);
            *dst++ = (px & 0x8000u) != 0 ? 255 : 0;
        }
    }
    r.x0 = (s32)x;
    r.y0 = (s32)y;
    r.x1 = (s32)(x + w);
    r.y1 = (s32)(y + h);
    layer_write(r, 0);
    stage_region(&c, r, g.stage_used);
    prepare_images(0, 0, DEST, 0);
    vkCmdCopyBufferToImage(g.cmd, g.sbuf, g.stage, DEST, 1, &c);
    blit_stage(r, 1);
    if (g.depth.image) {
        VkClearRect clear = {0};
        clear.rect.offset.x = (s32)(x * g.scale);
        clear.rect.offset.y = (s32)(y * g.scale);
        clear.rect.extent.width = w * g.scale;
        clear.rect.extent.height = h * g.scale;
        clear.layerCount = 1;
        depth_clear(&g.depth, g.cmd, 1, &clear);
    }
    if (velocity_live()) {
        VkClearRect clear = {0};
        clear.rect.offset.x = (s32)(x * g.scale);
        clear.rect.offset.y = (s32)(y * g.scale);
        clear.rect.extent.width = w * g.scale;
        clear.rect.extent.height = h * g.scale;
        clear.layerCount = 1;
        depth_clear(&g.velocity, g.cmd, 1, &clear);
    }
    g.stage_used += bytes;
    dirty_add(r);
}

/* ---- primitives --------------------------------------------------------------------------------------------- */

typedef struct {
    u32 flags;
    u32 mode;       /* MODE_* */
    u32 page_x, page_y, clut_x, clut_y;
    const Vtx *sprite;
    const Vtx *first;           /* the polygon's vertex 0, when `exact` is set */
    const GpuVkCorner *depth_only;
    const GpuVkMotion *motion;  /* NULL: no vector (class `motion_class`, or "no record" when that is 0) */
    u32 motion_class;
    const GpuVkCorner *exact;   /* NULL: whole-pixel corners; else one exact place per vertex, the drawing offset added */
} Tex;

/* the mode bits every primitive takes from the command's semi-transparency bit and the environment: the blend mode is
 * GP0(E1h)'s bits 5-6 (for a textured polygon after its own page attribute has been taken), the mask test GP0(E6h)'s */
static u32 mode_bits(int semi) {
    return (semi ? MODE_SEMI | (((g.draw_mode >> 5) & 3u) << MODE_ABR_SHIFT) : 0u) | (g.mask_check ? MODE_MASK_CHECK : 0u);
}

/* the texture state of a textured primitive (gpu_soft.c: tex_setup), and the copy of rt its sources need */
static void tex_setup(Tex *t, u32 clut, int raw) {
    u32 depth = (g.draw_mode >> 7) & 3u;
    u32 page_w, clut_w;
    Rect page, cl;

    if (depth == 3) {
        depth = 2;
    }
    t->flags = FLAG_TEXTURED | (raw ? FLAG_RAW : 0u) | (depth << FLAG_DEPTH_SHIFT);
    t->page_x = (g.draw_mode & 0xFu) * 64u;
    t->page_y = ((g.draw_mode >> 4) & 1u) * 256u;
    t->clut_x = (clut & 0x3Fu) * 16u;
    t->clut_y = (clut >> 6) & 0x1FFu;
    if (!g.pending) {
        return;
    }
    page_w = depth == 0 ? 64u : depth == 1 ? 128u : 256u;
    clut_w = depth == 0 ? 16u : 256u;
    page.x0 = (s32)t->page_x;
    page.y0 = (s32)t->page_y;
    page.x1 = (s32)(t->page_x + page_w);
    page.y1 = (s32)(t->page_y + 256u);
    cl.x0 = (s32)t->clut_x;
    cl.y0 = (s32)t->clut_y;
    cl.x1 = (s32)(t->clut_x + clut_w);
    cl.y1 = (s32)(t->clut_y + 1u);
    if (gpu_soft_unseen_at(g.area_x2)) {
        return; /* put_primitive draws nothing that needs the copy */
    }
    /* a source that wraps past the VRAM edge is rare: copy rather than work the wrapped pieces out */
    if (page.x1 > VRAM_W || page.y1 > VRAM_H || dirty_touch(page)
        || (depth < 2 && (cl.x1 > VRAM_W || dirty_touch(cl)))) {
        tex_sync();
    }
}

static void put_vertex(const Vtx *v, const Vtx *const tri[3], const Tex *t) {
    Vertex *o = &g.vmap[g.vtx_count++];
    u32 i;

    o->x = (s16)v->x;
    o->y = (s16)v->y;
    o->u = (s16)v->u;
    o->v = (s16)v->v;
    o->r = (u8)v->r;
    o->g = (u8)v->g;
    o->b = (u8)v->b;
    o->flags = (u8)(t->flags | (g.scaled_pattern ? FLAG_PATTERN : 0u) | (g.mask_set ? FLAG_SET_MASK : 0u));
    o->page_x = (u16)t->page_x;
    o->page_y = (u16)t->page_y;
    o->clut_x = (u16)t->clut_x;
    o->clut_y = (u16)t->clut_y;
    for (i = 0; i < 3; i++) {
        /* Both halves use the same sprite origin and axes. The fragment
         * shader reflects the first span when the pixel is in the second. */
        const Vtx *corner = t->sprite ? &t->sprite[i] : tri[i];
        o->tri[2 * i] = (s16)corner->x;
        o->tri[2 * i + 1] = (s16)corner->y;
    }
    o->mode = (u8)t->mode;
    if (t->sprite) {
        for (i = 0; i < 4; i++) {
            o->corners[2*i] = (s16)t->sprite[i].u;
            o->corners[2*i+1] = (s16)t->sprite[i].v;
        }
    } else {        /* bytes: u, v of each corner, then r, g of each, then the three b (prim.frag, round_at) */
        for (i = 0; i < 3; i++) {
            o->corners[i] = (s16)((tri[i]->u & 255) | (tri[i]->v & 255) << 8);
            o->corners[3 + i] = (s16)((tri[i]->r & 255) | (tri[i]->g & 255) << 8);
        }
        o->corners[6] = (s16)((tri[0]->b & 255) | (tri[1]->b & 255) << 8);
        o->corners[7] = (s16)(tri[2]->b & 255);
    }
    /* E2 can change between primitives in one batch. Keep it with the vertex. */
    for (i = 0; i < 3; i++) {
        o->window[i] = (u8)(g.tex_window >> (8 * i));
    }
    if (t->exact != NULL) {     /* read by the pass at scale only (prim.vert): the native pass draws o->x, o->y */
        const GpuVkCorner *e = &t->exact[v - t->first];

        o->exact[0] = e->x;
        o->exact[1] = e->y;
        o->exact[2] = e->depth;
        o->exact[3] = 1.0f;
        for (i = 0; i < 3; i++) {
            e = &t->exact[tri[i] - t->first];
            if (e->x != (float)tri[i]->x || e->y != (float)tri[i]->y) {
                o->mode |= MODE_OFF_GRID;
            }
        }
    } else {
        o->exact[0] = o->exact[1] = o->exact[3] = 0.0f;
        o->exact[2] = t->depth_only ? t->depth_only[v - t->first].depth : 0.0f;
    }
    if (g.mmap != NULL) {
        VkVelocityVertex *m = &g.mmap[g.vtx_count - 1];

        m->dx = m->dy = m->spare = 0.0f;
        m->cls = (float)(t->motion_class ? t->motion_class : GPU_VK_MOTION_NO_RECORD);
        if (layers.behind && m->cls == (float)GPU_VK_MOTION_NO_RECORD) m->cls += 0.25f;     /* velocity.h, "a" */
        if (t->motion != NULL && t->motion_class == GPU_VK_MOTION_KNOWN) {
            m->dx = t->motion[v - t->first].dx;
            m->dy = t->motion[v - t->first].dy;
        }
    }
}

static void put_triangle(const Vtx *a, const Vtx *b, const Vtx *c, const Tex *t) {
    const Vtx *tri[3];
    u32 i;

    tri[0] = a;
    tri[1] = b;
    tri[2] = c;
    g.batch_semi |= (t->mode & MODE_SEMI) != 0;
    for (i = 0; i < 3; i++) {
        put_vertex(tri[i], tri, t);
    }
}

/* twice the signed area of the triangle a, b, p: which side of the line a-b the point p lies on */
static int64_t side_of(const Vtx *a, const Vtx *b, const Vtx *p) {
    return (int64_t)(b->x - a->x) * (p->y - a->y) - (int64_t)(b->y - a->y) * (p->x - a->x);
}

/* `n` vertices (3, or 4 as the triangles 0,1,2 and 1,2,3: gpu_soft's order). A primitive that reads the pixels it
 * draws over (MODE_READS) first has the texture copy brought up to date where its box was drawn on; a quad of that
 * kind whose two triangles overlap (vertices 0 and 3 on the same side of the edge 1-2: a folded quad) gets the copy
 * again between the two, so the second triangle blends over the first as gpu_soft's does. */
static void put_primitive(const Vtx *v, u32 n, const Tex *t) {
    Rect box, a = draw_area();
    int reads = (t->mode & MODE_READS) != 0 || (t->flags & FLAG_PICTURE) == FLAG_PICTURE, folded = 0;
    u32 i;

    if (g.failed || rect_empty(a) || gpu_soft_unseen_at(g.area_x2)) {
        return;
    }
    box.x0 = box.x1 = v[0].x;
    box.y0 = box.y1 = v[0].y;
    for (i = 1; i < n; i++) {
        box.x0 = imin(box.x0, v[i].x);
        box.y0 = imin(box.y0, v[i].y);
        box.x1 = imax(box.x1, v[i].x);
        box.y1 = imax(box.y1, v[i].y);
    }
    if (t->exact != NULL) {     /* the pixels the pass at scale may touch: the exact corners' box, a pixel wider, joined */
        for (i = 0; i < n; i++) {
            box.x0 = imin(box.x0, (s32)floorf(t->exact[i].x) - 1);
            box.y0 = imin(box.y0, (s32)floorf(t->exact[i].y) - 1);
            box.x1 = imax(box.x1, (s32)ceilf(t->exact[i].x) + 1);
            box.y1 = imax(box.y1, (s32)ceilf(t->exact[i].y) + 1);
        }
    }
    box.x0 = imax(box.x0, a.x0);
    box.y0 = imax(box.y0, a.y0);
    box.x1 = imin(box.x1, a.x1);
    box.y1 = imin(box.y1, a.y1);
    if (rect_empty(box)) {
        return;     /* outside the draw area, or no pixel between its vertices */
    }
    if (layers.enabled || layers.drawing) {
        int subtract = (t->mode & MODE_SEMI) && ((t->mode >> MODE_ABR_SHIFT) & 3u) == 2;
        if (layers.drawing && layers.subtract != subtract) batch_emit();
        layers.subtract = subtract;
        int feedback = (t->flags & FLAG_TEXTURED) && t->page_x < 320 && ((t->flags >> FLAG_DEPTH_SHIFT) & 3u) == 2;
        layer_primitive(box, feedback || layers.polygon == -2 ? -1 : layers.polygon >= 0 && !t->exact && !t->depth_only);
    }
    layers.behind = layers.enabled && !between.active && box.x0 < 320 && !layers.solid[box.y0 / 256];
    if (reads && n == 4) {
        int64_t s0 = side_of(&v[1], &v[2], &v[0]), s3 = side_of(&v[1], &v[2], &v[3]);

        folded = (s0 > 0 && s3 > 0) || (s0 < 0 && s3 < 0);
    }
    if (reads && dirty_touch(box)) {
        tex_sync();
    }
    if (g.vtx_count + 6u > MAX_VERTICES) {
        if (between.active) {
            between.overflow = 1;
            return;
        }
        submit_wait();
    }
    if (g.failed) {
        return;
    }
    put_triangle(&v[0], &v[1], &v[2], t);
    if (n == 4) {
        if (folded) {
            dirty_add(box);
            tex_sync();
            if (g.failed) {
                return;
            }
        }
        put_triangle(&v[1], &v[2], &v[3], t);
    }
    dirty_add(box);
    g.stats.drawn++;
}

static void parse_xy(u32 w, Vtx *v) {
    v->x = sext11(w);
    v->y = sext11(w >> 16);
}

static void parse_rgb(u32 w, Vtx *v) {
    v->r = w & 0xFFu;
    v->g = (w >> 8) & 0xFFu;
    v->b = (w >> 16) & 0xFFu;
}

static int edge_too_big(const Vtx *a, const Vtx *b) {
    return iabs(a->x - b->x) > 1023 || iabs(a->y - b->y) > 511;
}

static int tri_too_big(const Vtx *a, const Vtx *b, const Vtx *c) {
    return edge_too_big(a, b) || edge_too_big(b, c) || edge_too_big(c, a);
}

/* P2 will supply projected-corner provenance here. Until then a flat
 * face-on world rectangle deliberately keeps the native grid too. */
static int sprite_quad(const Vtx v[4]) {
    int dx = v[3].x - v[0].x, dy = v[3].y - v[0].y;
    u32 i;

    if (!dx || !dy || v[1].x == v[2].x || v[1].y == v[2].y) {
        return 0;
    }
    for (i = 1; i <= 3; i++) {
        int right = v[i].x == v[3].x, bottom = v[i].y == v[3].y;
        if ((i != 3 && right == bottom) || (!right && v[i].x != v[0].x) || (!bottom && v[i].y != v[0].y) ||
            v[i].r != v[0].r || v[i].g != v[0].g || v[i].b != v[0].b) {
            return 0;
        }
    }
    return 1;
}

/* Share R14 with the software GPU, including shadow draws. Only the sum is optional. */
static void add_offset(Vtx *v) {
    v->x += g.off_x;
    v->y += g.off_y;
    if (gpu_soft_offset_wrap()) {
        v->x = sext11((u32)v->x);
        v->y = sext11((u32)v->y);
    }
}

/* 20h..3Fh, as gpu_soft.c's exec_polygon reads it */
static void exec_polygon(const u32 *w) {
    u32 c = w[0] >> 24;
    int gouraud = (int)((c >> 4) & 1u);
    int quad = (int)((c >> 3) & 1u);
    int tex = (int)((c >> 2) & 1u);
    u32 nv = quad ? 4u : 3u;
    u32 idx = 1, i, clut = 0, tpage = 0;
    int big;
    int dither = vk_dither_enabled(g.draw_mode, 1, 0);
    Vtx v[4];
    Tex t;
    GpuVkCorner exact[4];
    int have_exact = g.exact_n == nv && g.scale > 1 && !g.exact[0].whole;    /* at scale 1 the one pass is the native one: nothing to draw exactly */

    memset(v, 0, sizeof(v));
    memset(&t, 0, sizeof(t));
    parse_rgb(w[0], &v[0]);
    for (i = 0; i < nv; i++) {
        if (i > 0) {
            if (gouraud) {
                parse_rgb(w[idx++], &v[i]);
            } else {
                v[i].r = v[0].r;
                v[i].g = v[0].g;
                v[i].b = v[0].b;
            }
        }
        parse_xy(w[idx++], &v[i]);
        if (tex) {
            u32 uv = w[idx++];

            v[i].u = uv & 0xFFu;
            v[i].v = (uv >> 8) & 0xFFu;
            if (i == 0) {
                clut = uv >> 16;
            } else if (i == 1) {
                tpage = uv >> 16;
            }
        }
    }
    big = tri_too_big(&v[0], &v[1], &v[2]) || (quad && tri_too_big(&v[1], &v[2], &v[3]));
    for (i = 0; i < nv; i++) {      /* R14: the sum with the drawing offset wraps to 11 signed bits (add_offset: unless Fix flicker says no) */
        s32 x = v[i].x + g.off_x, y = v[i].y + g.off_y;

        add_offset(&v[i]);
        if (have_exact && (v[i].x != x || v[i].y != y)) {
            have_exact = 0;     /* a corner that wrapped: the whole polygon stays whole-pixel */
            g.stats.exact_wrapped++;
        }
    }
    if (have_exact) {       /* all corners or none: never a mix within a polygon */
        for (i = 0; i < nv; i++) {
            exact[i].x = g.exact[i].x + (float)g.off_x;
            exact[i].y = g.exact[i].y + (float)g.off_y;
            exact[i].depth = g.exact[i].depth;
        }
    }
    if (tex) {
        int plain = (c & 1u) == 0 && !dither;    /* modulated and not dithered (page bits 9-10 stay) */

        g.draw_mode = (g.draw_mode & ~TPAGE_ATTR_MASK) | (tpage & TPAGE_ATTR_MASK);
        tex_setup(&t, clut, (int)(c & 1u));
        /* gpu_soft's R10 (the colour once per two pixels) and R15 (the lone pixel of a blended modulated span) */
        t.mode = (plain && gouraud ? MODE_PAIRS : 0u) | (plain && (c & 2u) != 0 ? MODE_SPAN : 0u);
    }
    t.mode |= mode_bits((int)((c >> 1) & 1u));
    if (dither && (tex ? !(c & 1u) : gouraud)) {
        t.mode |= MODE_DITHER;
    }
    if (big) {
        g.stats.dropped_size++;
        return;
    }
    if (have_exact) {
        /* a projected polygon (the caller has every corner's projection): never the sprite path, whose pixels keep the native
         * grid; its corners at scale are the exact ones */
        t.first = v;
        t.exact = exact;
        g.stats.exact++;
        g.stats.polygons++;
        if (g.filter) t.flags |= FLAG_FILTER;
    } else if (quad && sprite_quad(v)) {
        g.stats.sprites++;
        t.flags |= FLAG_SPRITE;
        if (tex) t.sprite = v;
    } else {
        g.stats.polygons++;
        if (g.filter) t.flags |= FLAG_FILTER;
    }
    if (g.depth.image && !have_exact && g.exact_n == nv) {
        t.first = v;
        t.depth_only = g.exact;
    }
    if (g.motion_n == nv) {
        t.first = v;
        t.motion = g.motion;
        t.motion_class = g.motion_class;
    }
    put_primitive(v, nv, &t);
}

/* 60h..7Fh, as gpu_soft.c's exec_rect reads it: two triangles over the pixel block, the texture coordinates running
 * with the screen position (or against it with the flip bits) */
/* ---- the sharp pictures (gpu_vk_pictures) ---- */

#define ART_W 240u      /* the font page's columns left of the debug letters; its rows 48..59 and 84..179, one below the other */
#define ART_H 108u

static struct {
    GpuVkPicture list[GPU_VK_PICTURES];
    u32 count;
    GpuVkPaint paint;
    u8 painted[GPU_VK_PICTURES];    /* its pixels are in g.art, at g.scale */
} sharp;

void gpu_vk_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint) {
    u32 i;

    memset(&sharp, 0, sizeof(sharp));
    if (count > GPU_VK_PICTURES || paint == NULL) return;
    for (i = 0; i < count; i++) {
        const GpuVkPicture *p = &list[i];

        if (p->w == 0 || p->u + p->w > (int)ART_W || !(p->v == 48 || (p->v >= 84 && p->v <= 168 && p->v % 12 == 0))) return;
        sharp.list[i] = *p;
    }
    sharp.count = count;
    sharp.paint = paint;
}

/* Brings picture `i` into g.art; 0: no room in a replay, or a failure. Its copy stands in the command stream before the sprite that asks. */
static int sharp_paint(u32 i) {
    const GpuVkPicture *p = &sharp.list[i];
    u32 w = p->w * g.scale, h = 12u * g.scale, bytes = w * h * 4u;
    VkImageMemoryBarrier b = {0};
    VkBufferImageCopy c = {0};

    if (g.stage_used + bytes > STAGE_BYTES) {
        if (between.active) {
            between.overflow = 1;
            return 0;
        }
        submit_wait();
    }
    if (!transfer_begin()) return 0;
    sharp.paint(i, g.scale, (u32 *)(void *)(g.smap + g.stage_used));
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b.oldLayout = g.art_layout;
    b.newLayout = DEST;
    b.srcAccessMask = g.art_layout ? VK_ACCESS_SHADER_READ_BIT : 0;
    b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = g.art;
    b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.levelCount = b.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b);
    c.bufferOffset = g.stage_used;
    set_layers(&c.imageSubresource);
    c.imageOffset.x = (s32)(p->u * g.scale);
    c.imageOffset.y = (s32)((p->v < 84 ? p->v - 48u : p->v - 72u) * g.scale);     /* prim.frag has the same rule */
    c.imageExtent = (VkExtent3D){w, h, 1};
    vkCmdCopyBufferToImage(g.cmd, g.sbuf, g.art, DEST, 1, &c);
    b.oldLayout = DEST;
    b.newLayout = g.art_layout = SAMPLE;
    b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0, NULL, 1, &b);
    g.stage_used += bytes;
    sharp.painted[i] = 1;
    return 1;
}

/* 1: the textured rectangle is one of the pictures, whole and as a letter is drawn: unflipped, opaque, 4-bit, in one of the page's own colour sets */
static int sharp_sprite(u32 command, u32 uv, s32 rw, s32 rh) {
    u32 i, u = uv & 255u, v = (uv >> 8) & 255u, clut = uv >> 16;

    if (g.scale == 1 || sharp.count == 0 || rh != 12 || (command & 2u) != 0 || (g.draw_mode & 0x319Fu) != 0x1Fu || g.tex_window != 0
        || (clut & 63u) < 60u || (clut >> 6 & 511u) < 508u) return 0;
    for (i = 0; i < sharp.count; i++) {
        if (sharp.list[i].u == u && sharp.list[i].v == v && sharp.list[i].w == rw) return sharp.painted[i] || sharp_paint(i);
    }
    return 0;
}

static void exec_rect(const u32 *w) {
    u32 c = w[0] >> 24;
    u32 size = (c >> 3) & 3u;
    int tex = (int)((c >> 2) & 1u);
    u32 wh = size == 0 ? w[2 + (u32)tex] : 0;
    u32 uv = tex ? w[2] : 0;
    s32 x = sext11(w[1]) + g.off_x, y = sext11(w[1] >> 16) + g.off_y, rw, rh;
    s32 du, dv;
    Vtx v[4];
    Tex t;
    u32 i;

    switch (size) {
    case 1:
        rw = rh = 1;
        break;
    case 2:
        rw = rh = 8;
        break;
    case 3:
        rw = rh = 16;
        break;
    default:
        rw = (s32)(wh & 0x3FFu);
        rh = (s32)((wh >> 16) & 0x1FFu);
        break;
    }
    if (rw == 0 || rh == 0) {
        return;
    }
    memset(v, 0, sizeof(v));
    memset(&t, 0, sizeof(t));
    if (tex) {
        tex_setup(&t, uv >> 16, (int)(c & 1u));
    }
    t.mode = mode_bits((int)((c >> 1) & 1u));
    t.flags |= FLAG_SPRITE;
    if (tex) t.sprite = v;
    if (tex && sharp_sprite(c, uv, rw, rh)) t.flags |= FLAG_PICTURE;
    g.stats.rectangles++;
    du = tex && ((g.draw_mode >> 12) & 1u) != 0 ? -rw : rw;
    dv = tex && ((g.draw_mode >> 13) & 1u) != 0 ? -rh : rh;
    for (i = 0; i < 4; i++) {
        parse_rgb(w[0], &v[i]);
        v[i].x = x + ((i & 1u) != 0 ? rw : 0);
        v[i].y = y + ((i & 2u) != 0 ? rh : 0);
        /* stored as s16 and read back as an integer: a coordinate below 0 or above 255 wraps per pixel in the shader */
        v[i].u = (u32)((s32)(uv & 0xFFu) + ((i & 1u) != 0 ? du : 0));
        v[i].v = (u32)((s32)((uv >> 8) & 0xFFu) + ((i & 2u) != 0 ? dv : 0));
    }
    put_primitive(v, 4, &t);
}

/* the pieces of [start, start + len) on an axis of `size` that wraps (len <= size): at most two, each as an offset
 * into the run and a position on the axis. Returns the count. */
static u32 wrap_pieces(u32 start, u32 len, u32 size, u32 off[2], u32 pos[2], u32 n[2]) {
    u32 first = len < size - start ? len : size - start;

    off[0] = 0;
    pos[0] = start;
    n[0] = first;
    if (first == len) {
        return 1;
    }
    off[1] = first;
    pos[1] = 0;
    n[1] = len - first;
    return 2;
}

/* GP0(02h), as gpu_soft.c's exec_fill: ignores the draw area, the offset and the mask settings; wraps at the edges */
static void exec_fill(const u32 *w) {
    u32 fx = w[1] & 0x3F0u;
    u32 fy = (w[1] >> 16) & 0x1FFu;
    u32 fw = ((w[2] & 0x3FFu) + 0xFu) & ~0xFu;
    u32 fh = (w[2] >> 16) & 0x1FFu;
    u32 xo[2], xp[2], xn[2], yo[2], yp[2], yn[2], nx, ny, i, j, count = 0;
    VkClearAttachment att;
    VkClearRect rects[4];

    if (g.failed || fw == 0 || fh == 0) {
        return;
    }
    if (fw > VRAM_W) {
        fw = VRAM_W;
    }
    batch_emit();
    pass_begin(g.scale);
    if (!g.in_pass) {
        return;
    }
    memset(&att, 0, sizeof(att));
    att.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    att.clearValue.color.float32[0] = (float)((w[0] & 0xFFu) >> 3) / 31.0f;
    att.clearValue.color.float32[1] = (float)(((w[0] >> 8) & 0xFFu) >> 3) / 31.0f;
    att.clearValue.color.float32[2] = (float)(((w[0] >> 16) & 0xFFu) >> 3) / 31.0f;
    nx = wrap_pieces(fx, fw, VRAM_W, xo, xp, xn);
    ny = wrap_pieces(fy, fh, VRAM_H, yo, yp, yn);
    memset(rects, 0, sizeof(rects));
    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            Rect r;

            r.x0 = (s32)xp[i];
            r.y0 = (s32)yp[j];
            r.x1 = (s32)(xp[i] + xn[i]);
            r.y1 = (s32)(yp[j] + yn[j]);
            rects[count].rect.offset.x = r.x0 * (s32)g.scale;
            rects[count].rect.offset.y = r.y0 * (s32)g.scale;
            rects[count].rect.extent.width = xn[i] * g.scale;
            rects[count].rect.extent.height = yn[j] * g.scale;
            rects[count].layerCount = 1;
            count++;
            layer_write(r, 1);
            dirty_add(r);
        }
    }
    vkCmdClearAttachments(g.cmd, 1, &att, count, rects);
    if (g.depth.image) {
        pass_end();
        depth_clear(&g.depth, g.cmd, count, rects);
    }
    if (velocity_live()) {
        pass_end();
        depth_clear(&g.velocity, g.cmd, count, rects);
    }
    if (g.scale > 1) {
        pass_end();
        pass_begin(1);
        for (i = 0; i < count; i++) {
            rects[i].rect.offset.x /= (s32)g.scale;
            rects[i].rect.offset.y /= (s32)g.scale;
            rects[i].rect.extent.width /= g.scale;
            rects[i].rect.extent.height /= g.scale;
        }
        vkCmdClearAttachments(g.cmd, 1, &att, count, rects);
        pass_end();
    }
}

/* the words at `src` (a w x h block, row-major) into VRAM at (x, y), wrapping at the edges as GP0(A0h) does */
static void write_wrapped(u32 x, u32 y, u32 w, u32 h, const u16 *src) {
    u32 xo[2], xp[2], xn[2], yo[2], yp[2], yn[2], nx, ny, i, j;

    nx = wrap_pieces(x, w, VRAM_W, xo, xp, xn);
    ny = wrap_pieces(y, h, VRAM_H, yo, yp, yn);
    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            const u16 *piece = src + yo[j] * w + xo[i];
            u32 pw = xn[i], ph = yn[j], k, m;
            u16 *old;

            if (!g.mask_check) {
                write_region(xp[i], yp[j], pw, ph, piece, w);
                continue;
            }
            /* Test the native mask. Skip protected runs entirely so that
             * neither the PS1 word nor its finer display samples change. */
            old = malloc((size_t)pw * ph * sizeof(u16));
            if (old == NULL) {
                (void)fail("the upload's mask test (out of memory)", VK_ERROR_OUT_OF_HOST_MEMORY);
                return;
            }
            if (gpu_vk_read_vram(xp[i], yp[j], pw, ph, old)) {
                for (m = 0; m < ph; m++) {
                    for (k = 0; k < pw;) {
                        u32 start;
                        while (k < pw && (old[m * pw + k] & 0x8000u)) k++;
                        start = k;
                        while (k < pw && !(old[m * pw + k] & 0x8000u)) k++;
                        if (k > start) {
                            write_region(xp[i] + start, yp[j] + m, k - start, 1, piece + m * w + start, w);
                        }
                    }
                }
            }
            free(old);
        }
    }
}

/* GP0(A0h) data (gpu_soft.c: wr_feed): two pixels a word; the block is written when its last pixel has arrived.
 * "Set mask" acts on every word, "check mask" when the block is written (write_wrapped). */
static u32 wr_feed(const u32 *w, u32 avail) {
    u32 total = g.wr_w * g.wr_h;
    u32 used = 0;

    while (used < avail && g.wr_idx < total) {
        u32 word = w[used++];
        u32 half;

        for (half = 0; half < 2 && g.wr_idx < total; half++) {
            g.wr_buf[g.wr_idx++] = (u16)((word >> (16 * half)) | (g.mask_set ? 0x8000u : 0u));
        }
    }
    if (g.wr_idx >= total) {
        g.wr_active = 0;
        write_wrapped(g.wr_x, g.wr_y, g.wr_w, g.wr_h, g.wr_buf);
    }
    return used;
}

static u32 copy_w(u32 size_word) {
    return (((size_word & 0xFFFFu) - 1u) & 0x3FFu) + 1u;
}

static u32 copy_h(u32 size_word) {
    return (((size_word >> 16) - 1u) & 0x1FFu) + 1u;
}

/* Reuse the ordinary blend, mask and scissor path for a covered line pixel.
 * Both segment endpoints count, including a polyline joint drawn twice. */
void vk_line_pixel(Vtx p, u32 mode) {
    Vtx v[4] = {p, p, p, p};
    Tex t = {0};

    t.mode = mode;
    t.flags = FLAG_SPRITE;
    v[1].x++;
    v[2].y++;
    v[3].x++;
    v[3].y++;
    put_primitive(v, 4, &t);
}

static void exec_line(const u32 *w, u32 count) {
    u32 cmd = w[0] >> 24, mode = mode_bits(cmd & 2u);
    u32 end = count - ((cmd >> 3) & 1u); /* omit the polyline terminator */
    u32 i = 2;
    Vtx prev = {0};

    if (vk_dither_enabled(g.draw_mode, 1, 0)) {
        mode |= MODE_DITHER;
    }
    parse_rgb(w[0], &prev);
    parse_xy(w[1], &prev);
    while (i < end) {
        Vtx next = prev;

        if (cmd & 16u) {
            parse_rgb(w[i++], &next);
        }
        parse_xy(w[i++], &next);
        if (edge_too_big(&prev, &next)) {
            g.stats.dropped_size++;
        } else {
            Vtx a = prev, b = next;

            add_offset(&a);
            add_offset(&b);
            vk_line_segment(a, b, mode);
        }
        prev = next;
    }
}

static void exec_copy(const u32 *w) {
    u32 width = copy_w(w[3]), height = copy_h(w[3]);

    if (gpu_vk_read_vram(0, 0, VRAM_W, VRAM_H, g.port.pixels)) {
        vk_copy_words(g.port.pixels, g.wr_buf, w[1], w[2], width, height, g.mask_set, g.mask_check);
        write_wrapped(w[2] & 1023u, (w[2] >> 16) & 511u, width, height, g.wr_buf);
    }
}

u32 gpu_vk_gpuread(void) {
    return vk_read_word(&g.port);
}

static u32 polyline_words(const u32 *w, u32 avail) {
    u32 step = ((w[0] >> 28) & 1u) ? 2u : 1u;
    u32 idx = step == 2 ? 4u : 3u;

    for (;;) {
        if (idx >= avail) {
            return 0;
        }
        if ((w[idx] & 0xF000F000u) == 0x50005000u) {
            return idx + 1;
        }
        idx += step;
        if (idx > avail) {
            return 0;
        }
    }
}

static void exec_env(u32 w) {
    switch (w >> 24) {
    case 0xE1:
        g.draw_mode = w & 0x3FFFu;
        break;
    case 0xE2:
        g.tex_window = w & 0xFFFFFu;
        break;
    case 0xE3:
        batch_emit();   /* the waiting vertices belong to the old area */
        g.area_x1 = (s32)(w & 0x3FFu);
        g.area_y1 = (s32)((w >> 10) & 0x3FFu);
        break;
    case 0xE4:
        batch_emit();
        g.area_x2 = (s32)(w & 0x3FFu);
        g.area_y2 = (s32)((w >> 10) & 0x3FFu);
        break;
    case 0xE5:
        g.off_x = sext11(w);
        g.off_y = sext11(w >> 11);
        break;
    default: /* E6 */
        g.mask_set = w & 1u;
        g.mask_check = (w >> 1) & 1u;
        break;
    }
}

static void replay_writes(void) {
    while (between.next < between.count && between.writes[between.next].draws == between.replayed) {
        const SavedWrite *w = &between.writes[between.next++];
        write_region(w->x, w->y, w->w, w->h, between.pixels + w->at, w->w);
    }
}

u32 gpu_vk_gp0(const u32 *words, u32 count) {
    u32 i = 0;
    u32 executed = 0;

    if (!g.ready || g.failed) {
        return 0;
    }
    while (i < count) {
        u32 cmd, avail, need;

        if (g.wr_active) {
            i += wr_feed(words + i, count - i);
            continue;
        }
        cmd = words[i] >> 24;
        avail = count - i;
        if ((cmd >> 5) != 1) {
            g.exact_n = 0;      /* gpu_vk_exact names the next command only if it is a polygon */
            g.motion_n = 0;
        }
        switch (cmd >> 5) {     /* the command lengths: gpu_soft_gp0 */
        case 0:
            need = cmd == 0x02 ? 3u : 1u;
            break;
        case 1: {
            u32 nv = (cmd & 0x08u) ? 4u : 3u;
            u32 tex = (cmd >> 2) & 1u;
            u32 shaded = (cmd >> 4) & 1u;

            need = 1 + nv * (1 + tex) + (nv - 1) * shaded;
            break;
        }
        case 2:
            if (cmd & 0x08u) {
                need = polyline_words(words + i, avail);
                if (need == 0) {
                    need = avail + 1;
                }
            } else {
                need = (cmd & 0x10u) ? 4u : 3u;
            }
            break;
        case 3:
            need = 2 + ((cmd >> 2) & 1u) + (((cmd >> 3) & 3u) == 0 ? 1u : 0u);
            break;
        case 4:
            need = 4;
            break;
        case 5:
        case 6:
            need = 3;
            break;
        default:
            need = 1;
            break;
        }
        if (need > avail) {
            break;      /* an overrun: the rest of the call is skipped, as gpu_soft does */
        }
        if (cmd == 2 || (cmd >= 0x20 && cmd < 0x80)) {
            if (between.seeded && !between.active) between.draws++;
            if (between.active && !between.extra) {
                replay_writes();
                between.replayed++;
            }
        } else if (between.active && cmd >= 0x80 && cmd < 0xe0) {
            between.overflow = 1;
            return executed;
        }
        g.stats.commands++;
        executed++;
        switch (cmd >> 5) {
        case 0:
            if (cmd == 0x02) {
                exec_fill(words + i);
            }
            break;
        case 1:
            if (!layers.polygon) layers.polygon = -2;  /* no watcher or no packet address */
            exec_polygon(words + i);
            g.exact_n = 0;
            g.motion_n = 0;
            layers.polygon = 0;
            break;
        case 3:
            exec_rect(words + i);
            layers.polygon = 0;
            break;
        case 2:
            g.stats.lines++;
            exec_line(words + i, need);
            layers.polygon = 0;
            break;
        case 4:
            exec_copy(words + i);
            break;
        case 5:
            g.wr_x = words[i + 1] & 0x3FFu;
            g.wr_y = (words[i + 1] >> 16) & 0x1FFu;
            g.wr_w = copy_w(words[i + 2]);
            g.wr_h = copy_h(words[i + 2]);
            g.wr_idx = 0;
            g.wr_active = 1;
            break;
        case 6:
            g.port.x = words[i + 1] & 1023u;
            g.port.y = (words[i + 1] >> 16) & 511u;
            g.port.w = copy_w(words[i + 2]);
            g.port.index = 0;
            g.port.remaining = g.port.w * copy_h(words[i + 2]);
            break;
        default:
            if (cmd >= 0xE1 && cmd <= 0xE6) {
                exec_env(words[i]);
            }
            break;
        }
        i += need;
    }
    return executed;
}

static void env_reset(void) {
    batch_emit();
    g.draw_mode = g.tex_window = 0;
    g.area_x1 = g.area_y1 = g.area_x2 = g.area_y2 = 0;
    g.off_x = g.off_y = 0;
    g.mask_set = g.mask_check = 0;
    g.wr_active = 0;
    g.port.remaining = 0;
}

void gpu_vk_gp1(u32 word) {
    if (!g.ready) {
        return;
    }
    switch ((word >> 24) & 63u) {
    case 0x00:
        env_reset();
        break;
    case 0x01:
        g.wr_active = 0;
        g.port.remaining = 0;
        break;
    default:
        break;
    }
}

void gpu_vk_sink(const u32 *words, u32 count, void *user) {
    (void)user;
    (void)gpu_vk_gp0(words, count);
}

void gpu_vk_reset(void) {
    static const u32 clear[3] = {0x02000000u, 0, (((u32)VRAM_H - 1u) << 16) | (VRAM_W - 1u)};
    static const u32 last_row[3] = {0x02000000u, ((u32)VRAM_H - 1u) << 16, (1u << 16) | (VRAM_W - 1u)};

    if (!g.ready) {
        return;
    }
    env_reset();
    g.port.latch = 0;
    exec_fill(clear);       /* a fill's height field holds at most 511 lines: the last row apart */
    exec_fill(last_row);
    tex_sync();
    memset(&g.stats, 0, sizeof(g.stats));
}

static int read_tile(u32 x, u32 y, u32 w, u32 h, u16 *out, int display, u32 *raw) {
    VkBufferImageCopy c;
    Rect r;
    u32 bytes = w * h * 4u, offset, i;
    const Rgba8 *src;

    if (!g.ready || g.failed) {
        return 0;
    }
    if (between.active) {
        between.overflow = 1;
        return 0;
    }
    if (g.stage_used + bytes > STAGE_BYTES) submit_wait();
    if (!transfer_begin()) {
        return 0;
    }
    r.x0 = (s32)x;
    r.y0 = (s32)y;
    r.x1 = (s32)(x + w);
    r.y1 = (s32)(y + h);
    offset = g.stage_used;
    if (!display && g.scale == 1) {
        blit_stage(r, 0);
    }
    stage_region(&c, r, offset);
    prepare_images(display ? SOURCE : 0, 0, display ? 0 : SOURCE, 0);
    vkCmdCopyImageToBuffer(g.cmd, display ? g.rt : g.stage, SOURCE, g.sbuf, 1, &c);
    /* Make the transfer visible to the host through the persistent coherent mapping. */
    VkMemoryBarrier mb = {0};
    mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
    submit_wait();
    if (g.failed) {
        return 0;
    }
    src = (const Rgba8 *)(g.smap + offset);
    if (raw != NULL) {
        memcpy(raw, src, bytes);
        return 1;
    }
    for (i = 0; i < w * h; i++, src++) {
        out[i] = (u16)(c8_to_5(src->r) | (c8_to_5(src->g) << 5) | (c8_to_5(src->b) << 10) | (src->a >= 128 ? 0x8000u : 0u));
    }
    return 1;
}

int gpu_vk_read_vram(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    return out && w && h && x < VRAM_W && y < VRAM_H && w <= VRAM_W - x && h <= VRAM_H - y &&
           read_tile(x, y, w, h, out, 0, NULL);
}

int gpu_vk_read_display(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    if (!out || !w || !h || x >= VRAM_W * g.scale || y >= VRAM_H * g.scale ||
        w > VRAM_W * g.scale - x || h > VRAM_H * g.scale - y) return 0;
    while (h) {
        u32 rows = STAGE_BYTES / (4 * w);
        if (rows > h) rows = h;
        if (!read_tile(x, y, w, rows, out, 1, NULL)) return 0;
        y += rows;
        h -= rows;
        out += rows * w;
    }
    return 1;
}

/* The frame-list check must preserve even the low channel bits. Never blit
 * through the native words here, including for a partially drawn frame. */
int gpu_vk_picture_pixels(u32 *pixels, int write) {
    u32 w = VRAM_W * g.scale, h = VRAM_H * g.scale, y = 0;

    if (!g.ready || g.failed || !pixels) return 0;
    if (write) layers.page[0] = layers.page[1] = UNSAFE;
    while (y < h) {
        u32 rows = STAGE_BYTES / (4u * w);
        if (rows > h - y) rows = h - y;
        if (write) {
            VkBufferImageCopy c;
            Rect r = {0, (s32)y, (s32)w, (s32)(y + rows)};
            u32 bytes = rows * w * 4u;

            if (g.stage_used + bytes > STAGE_BYTES) submit_wait();
            if (!transfer_begin()) return 0;
            memcpy(g.smap + g.stage_used, pixels, bytes);
            stage_region(&c, r, g.stage_used);
            prepare_images(DEST, 0, 0, 0);
            vkCmdCopyBufferToImage(g.cmd, g.sbuf, g.rt, DEST, 1, &c);
            g.stage_used += bytes;
        } else if (!read_tile(0, y, w, rows, NULL, 1, pixels)) {
            return 0;
        }
        y += rows;
        pixels += rows * w;
    }
    if (write) dirty_add((Rect){0, 0, VRAM_W, VRAM_H});
    return !g.failed;
}

int gpu_vk_read_depth(u32 x, u32 y, u32 w, u32 h, float *out) {
    if (!g.ready || g.failed || between.active || !g.depth.image || !out || !w || !h ||
        x >= g.depth.size.width || y >= g.depth.size.height ||
        w > g.depth.size.width - x || h > g.depth.size.height - y) return 0;
    submit_wait();  /* free the entire staging buffer before reusing offset zero */
    while (h) {
        u32 rows = STAGE_BYTES / (4 * w);
        if (rows > h) rows = h;
        if (!transfer_begin()) return 0;
        depth_read(&g.depth, g.cmd, g.sbuf, x, y, w, rows);
        submit_wait();
        if (g.failed) return 0;
        memcpy(out, g.smap, rows * w * sizeof(*out));
        y += rows;
        h -= rows;
        out += rows * w;
    }
    return 1;
}

int gpu_vk_read_velocity(u32 x, u32 y, u32 w, u32 h, float *out) {
    if (!g.ready || g.failed || between.active || !g.velocity.image || !out || !w || !h ||
        x >= g.velocity.size.width || y >= g.velocity.size.height ||
        w > g.velocity.size.width - x || h > g.velocity.size.height - y) return 0;
    submit_wait();  /* free the entire staging buffer before reusing offset zero */
    while (h) {
        u32 rows = STAGE_BYTES / (8 * w);
        if (rows > h) rows = h;
        if (!transfer_begin()) return 0;
        depth_read(&g.velocity, g.cmd, g.sbuf, x, y, w, rows);
        submit_wait();
        if (g.failed) return 0;
        velocity_unpack(g.smap, out, (size_t)rows * w);
        y += rows;
        h -= rows;
        out += (size_t)4 * rows * w;
    }
    return 1;
}

int gpu_vk_reactive(u32 x, u32 y, u32 w, u32 h, const struct VkReactiveTable *table, int fresh, struct VkImage_T *out[2]) {
    VkReactive *r = &g.reactive;

    if (!g.ready || g.failed || between.active || g.velocity_aside || !r->cover || !table || !w || !h ||
        x >= g.velocity.size.width || y >= g.velocity.size.height ||
        w > g.velocity.size.width - x || h > g.velocity.size.height - y) return 0;
    if (r->size.width != w || r->size.height != h) {
        submit_wait();
        if (g.failed) return 0;
        reactive_drop(r, g.dev.device);
        if (!ok(reactive_make(r, &g.dev, (VkExtent2D){w, h}, g.rt_view, g.velocity.view, g.depth.view, &g.allocated), "the mask's pictures")) return 0;
    }
    if (fresh) r->kept = 0;
    if (!transfer_begin()) return 0;
    prepare_images(SAMPLE, 0, 0, 0);
    depth_sample(&g.velocity, g.cmd);
    if (g.depth.image) depth_sample(&g.depth, g.cmd);
    reactive_build(r, g.cmd, x, y, table);
    prepare_images(SOURCE, 0, 0, 0);
    depth_source(&g.velocity, g.cmd);
    if (g.depth.image) depth_source(&g.depth, g.cmd);
    reactive_keep(r, g.cmd, g.rt, g.velocity.image, g.depth.image, x, y);
    g.stats.reactive_draws++;
    g.bound = 0;
    submit_wait();
    if (g.failed) return 0;
    out[0] = r->image[0].image;
    out[1] = r->image[1].image;
    return 1;
}

int gpu_vk_read_reactive(u32 mask, u8 *out) {
    VkReactive *r = &g.reactive;
    size_t bytes = (size_t)r->size.width * r->size.height;

    if (!g.ready || g.failed || mask > 1 || !r->built || !out || bytes > STAGE_BYTES) return 0;
    submit_wait();  /* free the entire staging buffer before reusing offset zero */
    if (!transfer_begin()) return 0;
    reactive_read(r, g.cmd, (int)mask, g.sbuf);
    submit_wait();
    if (g.failed) return 0;
    memcpy(out, g.smap, bytes);
    return 1;
}

void gpu_vk_motion(u32 corners, u32 cls, const GpuVkMotion *by) {
    u32 i;

    g.motion_n = 0;
    if (!g.ready || g.failed || !g.velocity.image || (corners != 3 && corners != 4) || cls == 0 || cls >= GPU_VK_MOTION_CLASSES) {
        return;
    }
    for (i = 0; i < corners; i++) {     /* a vector no two places of the picture can give (or not a number): no vector */
        g.motion[i].dx = g.motion[i].dy = 0.0f;
        if (cls != GPU_VK_MOTION_KNOWN || by == NULL) continue;
        if (!(fabsf(by[i].dx) <= 4096.0f) || !(fabsf(by[i].dy) <= 4096.0f)) {
            cls = GPU_VK_MOTION_UNRESOLVED;
            g.stats.motion_refused++;
            i = (u32)-1;    /* again, all zero */
            continue;
        }
        g.motion[i] = by[i];
    }
    g.motion_class = cls;
    g.motion_n = corners;
}

void gpu_vk_filter_3d(int enabled) {
    g.filter = enabled != 0;
}

int gpu_vk_write_vram(u32 x, u32 y, u32 w, u32 h, const u16 *in) {
    if (!g.ready || g.failed || w == 0 || h == 0 || x + w > VRAM_W || y + h > VRAM_H) {
        return 0;
    }
    if (between.seeded) {
        if (between.count >= sizeof(between.writes) / sizeof(SavedWrite) ||
            w * h > sizeof(between.pixels) / sizeof(u16) - between.used) {
            unseed();
        } else {
            between.writes[between.count++] = (SavedWrite){between.draws, x, y, w, h, between.used};
            memcpy(between.pixels + between.used, in, w * h * sizeof(u16));
            between.used += w * h;
        }
    }
    write_region(x, y, w, h, in, w);
    return !g.failed;
}

const char *gpu_vk_error(void) {
    return g.failed ? g.error : NULL;
}

void gpu_vk_exact(u32 corners, const GpuVkCorner *at) {
    g.exact_n = 0;
    g.motion_n = 0;     /* a vector is given after its polygon's corners */
    u32 i;

    if (!g.ready || g.failed || at == NULL || (corners != 3 && corners != 4)) {
        return;
    }
    for (i = 0; i < corners; i++) {     /* a place no screen coordinate can have (or not a number): refused whole */
        if (!(fabsf(at[i].x) <= 2048.0f) || !(fabsf(at[i].y) <= 2048.0f) || !isfinite(at[i].depth)) {
            g.stats.exact_refused++;
            return;
        }
    }
    memcpy(g.exact, at, corners * sizeof(*at));
    /* Reserve zero for vertices without a record, even at the near limit. */
    if (g.depth.image) {
        for (i = 0; i < corners; ++i) {
            if (g.exact[i].depth < 1.0f) g.exact[i].depth = 1.0f;
        }
    }
    g.exact_n = corners;
}

void gpu_vk_stats(GpuVkStats *out) {
    *out = g.stats;
    out->dimension_limit = g.limit;
    out->allocation_bytes = (size_t)g.allocated;
}

const char *gpu_vk_device_name(void) {
    return g.ready ? g.dev.props.deviceName : "";
}

int gpu_vk_device_is_cpu(void) {
    return g.ready && g.dev.props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
}

void gpu_vk_scaled_dither(int enabled) {
    g.scaled_pattern = enabled != 0;
}

u32 gpu_vk_scale(void) {
    return g.scale;
}

u32 gpu_vk_shrink(void) {
    return g.shrink > 1 ? g.shrink : 1u;
}

/* ---- set-up ------------------------------------------------------------------------------------------------- */

static int holds_depth(const VkImage *place) {
    for (u32 i = 0; i < GPU_VK_BETWEEN_MAX; i++) {
        if (place == &between.set[i].depth.image) return 1;
    }
    return place == &g.depth.image;
}

static int holds_depth_image(VkImage image) {
    for (u32 i = 0; i < GPU_VK_BETWEEN_MAX; i++) {
        if (image == between.set[i].depth.image) return 1;
    }
    return image == g.depth.image;
}

static int make_image(u32 w, u32 h, VkImageUsageFlags usage, VkImage *image, VkDeviceMemory *mem) {
    VkImageCreateInfo ci;
    VkMemoryRequirements req;
    VkMemoryAllocateInfo ai;
    int type;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = holds_depth(image) ? VK_FORMAT_R32_SFLOAT : image == &g.velocity.image ? VELOCITY_FORMAT : VRAM_FORMAT;
    ci.extent.width = w;
    ci.extent.height = h;
    ci.extent.depth = 1;
    ci.mipLevels = 1;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = usage;
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (!ok(vkCreateImage(g.dev.device, &ci, NULL, image), "vkCreateImage")) {
        *image = VK_NULL_HANDLE;
        return 0;
    }
    vkGetImageMemoryRequirements(g.dev.device, *image, &req);
    type = vkdev_memory_type(&g.dev, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type < 0) {
        type = vkdev_memory_type(&g.dev, req.memoryTypeBits, 0);
    }
    if (type < 0) {
        return fail("finding image memory", VK_ERROR_OUT_OF_DEVICE_MEMORY);
    }
    memset(&ai, 0, sizeof(ai));
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req.size;
    g.allocated += req.size;
    ai.memoryTypeIndex = (u32)type;
    if (!ok(vkAllocateMemory(g.dev.device, &ai, NULL, mem), "vkAllocateMemory (image)")) {
        *mem = VK_NULL_HANDLE;
        return 0;
    }
    return ok(vkBindImageMemory(g.dev.device, *image, *mem, 0), "vkBindImageMemory");
}

static int make_view(VkImage image, VkImageView *view) {
    VkImageViewCreateInfo ci;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ci.image = image;
    ci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    ci.format = holds_depth_image(image) ? VK_FORMAT_R32_SFLOAT : image == g.velocity.image ? VELOCITY_FORMAT : VRAM_FORMAT;
    ci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    ci.subresourceRange.levelCount = 1;
    ci.subresourceRange.layerCount = 1;
    if (!ok(vkCreateImageView(g.dev.device, &ci, NULL, view), "vkCreateImageView")) {
        *view = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

/* a host-visible, coherent buffer, mapped for the renderer's life */
static int make_buffer(VkDeviceSize size, VkBufferUsageFlags usage, VkBuffer *buf, VkDeviceMemory *mem, void **map) {
    VkBufferCreateInfo ci;
    VkMemoryRequirements req;
    VkMemoryAllocateInfo ai;
    int type;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    ci.size = size;
    ci.usage = usage;
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (!ok(vkCreateBuffer(g.dev.device, &ci, NULL, buf), "vkCreateBuffer")) {
        *buf = VK_NULL_HANDLE;
        return 0;
    }
    vkGetBufferMemoryRequirements(g.dev.device, *buf, &req);
    type = vkdev_memory_type(&g.dev, req.memoryTypeBits, vkdev_mapped_flags(&g.dev, req.memoryTypeBits, (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0));
    if (type < 0) {
        return fail("finding host-visible memory", VK_ERROR_OUT_OF_HOST_MEMORY);
    }
    memset(&ai, 0, sizeof(ai));
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req.size;
    g.allocated += req.size;
    ai.memoryTypeIndex = (u32)type;
    if (!ok(vkAllocateMemory(g.dev.device, &ai, NULL, mem), "vkAllocateMemory (buffer)")) {
        *mem = VK_NULL_HANDLE;
        return 0;
    }
    return ok(vkBindBufferMemory(g.dev.device, *buf, *mem, 0), "vkBindBufferMemory")
           && ok(vkMapMemory(g.dev.device, *mem, 0, VK_WHOLE_SIZE, 0, map), "vkMapMemory");
}

static int make_shader(const uint32_t *code, size_t bytes, VkShaderModule *out) {
    VkShaderModuleCreateInfo ci;

    memset(&ci, 0, sizeof(ci));
    ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = bytes;
    ci.pCode = code;
    if (!ok(vkCreateShaderModule(g.dev.device, &ci, NULL, out), "vkCreateShaderModule")) {
        *out = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

/* `depth`: 0 the colour pass, 1 the depth picture's, 2 the velocity picture's */
static int make_pass(int depth) {
    VkDepthPicture *picture = depth == 2 ? &g.velocity : &g.depth;
    VkRenderPass *pass = depth ? &picture->pass : &g.pass;
    VkFramebuffer *fb = depth ? &picture->fb : &g.fb;
    VkAttachmentDescription att;
    VkAttachmentReference ref;
    VkSubpassDescription sub;
    VkRenderPassCreateInfo ci;
    VkFramebufferCreateInfo fi;

    memset(&att, 0, sizeof(att));
    att.format = depth == 2 ? VELOCITY_FORMAT : depth ? VK_FORMAT_R32_SFLOAT : VRAM_FORMAT;
    att.samples = VK_SAMPLE_COUNT_1_BIT;
    att.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    att.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    att.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    att.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    att.initialLayout = TARGET;
    att.finalLayout = TARGET;
    ref.attachment = 0;
    ref.layout = TARGET;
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
    if (!ok(vkCreateRenderPass(g.dev.device, &ci, NULL, pass), "vkCreateRenderPass")) {
        *pass = VK_NULL_HANDLE;
        return 0;
    }
    memset(&fi, 0, sizeof(fi));
    fi.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fi.renderPass = *pass;
    fi.attachmentCount = 1;
    fi.pAttachments = depth ? &picture->view : &g.rt_view;
    fi.width = VRAM_W * g.scale;
    fi.height = VRAM_H * g.scale;
    fi.layers = 1;
    if (!ok(vkCreateFramebuffer(g.dev.device, &fi, NULL, fb), "vkCreateFramebuffer")) {
        *fb = VK_NULL_HANDLE;
        return 0;
    }
    if (!depth && g.scale > 1) {
        fi.pAttachments = &g.stage_view;
        fi.width = VRAM_W;
        fi.height = VRAM_H;
        if (!ok(vkCreateFramebuffer(g.dev.device, &fi, NULL, &g.native_fb), "native framebuffer")) {
            g.native_fb = VK_NULL_HANDLE;
            return 0;
        }
    }
    return 1;
}

/* the pipeline: triangle lists of `Vertex`, no culling, no blending, no depth; viewport and scissor set while recording */
static int make_pipeline(void) {
    VkDescriptorSetLayoutBinding bind;
    VkDescriptorSetLayoutCreateInfo dl;
    VkPushConstantRange range;
    VkPipelineLayoutCreateInfo pl;
    VkPipelineShaderStageCreateInfo stages[2];
    VkVertexInputBindingDescription vb[2];
    VkVertexInputAttributeDescription va[11];
    VkPipelineVertexInputStateCreateInfo vi;
    VkPipelineInputAssemblyStateCreateInfo ia;
    VkPipelineViewportStateCreateInfo vp;
    VkPipelineRasterizationStateCreateInfo rs;
    VkPipelineMultisampleStateCreateInfo ms;
    VkPipelineColorBlendAttachmentState ba;
    VkPipelineColorBlendStateCreateInfo cb;
    VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo ds;
    VkGraphicsPipelineCreateInfo ci;
    VkDescriptorPoolSize psize;
    VkDescriptorPoolCreateInfo dp;
    VkDescriptorSetAllocateInfo da;
    VkDescriptorImageInfo ii;
    VkWriteDescriptorSet wr;

    memset(&bind, 0, sizeof(bind));
    bind.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    bind.descriptorCount = 3;
    bind.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    memset(&dl, 0, sizeof(dl));
    dl.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dl.bindingCount = 1;
    dl.pBindings = &bind;
    if (!ok(vkCreateDescriptorSetLayout(g.dev.device, &dl, NULL, &g.dsl), "vkCreateDescriptorSetLayout")) {
        g.dsl = VK_NULL_HANDLE;
        return 0;
    }
    range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    range.offset = 0;
    range.size = sizeof(Push);
    memset(&pl, 0, sizeof(pl));
    pl.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pl.setLayoutCount = 1;
    pl.pSetLayouts = &g.dsl;
    pl.pushConstantRangeCount = 1;
    pl.pPushConstantRanges = &range;
    if (!ok(vkCreatePipelineLayout(g.dev.device, &pl, NULL, &g.layout), "vkCreatePipelineLayout")) {
        g.layout = VK_NULL_HANDLE;
        return 0;
    }
    memset(stages, 0, sizeof(stages));
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = g.vs;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = g.fs;
    stages[1].pName = "main";
    vb[0].binding = 0;
    vb[0].stride = sizeof(Vertex);
    vb[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    memset(va, 0, sizeof(va));
    va[0].location = 0;
    va[0].format = VK_FORMAT_R16G16_SINT;
    va[0].offset = offsetof(Vertex, x);
    va[1].location = 1;
    va[1].format = VK_FORMAT_R16G16_SINT;
    va[1].offset = offsetof(Vertex, u);
    va[2].location = 2;
    va[2].format = VK_FORMAT_R8G8B8A8_UINT;
    va[2].offset = offsetof(Vertex, r);
    va[3].location = 3;
    va[3].format = VK_FORMAT_R16G16B16A16_UINT;
    va[3].offset = offsetof(Vertex, page_x);
    va[4].location = 4;
    va[4].format = VK_FORMAT_R16G16B16A16_SINT;
    va[4].offset = offsetof(Vertex, tri);
    va[5].location = 5;
    va[5].format = VK_FORMAT_R16G16_SINT;
    va[5].offset = offsetof(Vertex, tri) + 4 * sizeof(s16);
    va[6].location = 6;
    va[6].format = VK_FORMAT_R8G8B8A8_UINT;
    va[6].offset = offsetof(Vertex, mode);
    va[7].location = 7;
    va[7].format = VK_FORMAT_R16G16B16A16_SINT;
    va[7].offset = offsetof(Vertex, corners);
    va[8].location = 8;
    va[8].format = VK_FORMAT_R16G16B16A16_SINT;
    va[8].offset = offsetof(Vertex, corners) + 4 * sizeof(s16);
    va[9].location = 9;
    va[9].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    va[9].offset = offsetof(Vertex, exact);
    memset(&vi, 0, sizeof(vi));
    vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = vb;
    vi.vertexAttributeDescriptionCount = 10;
    vi.pVertexAttributeDescriptions = va;
    memset(&ia, 0, sizeof(ia));
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    memset(&vp, 0, sizeof(vp));
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount = 1;
    memset(&rs, 0, sizeof(rs));
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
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
    ci.layout = g.layout;
    ci.renderPass = g.pass;
    if (!ok(vkCreateGraphicsPipelines(g.dev.device, VK_NULL_HANDLE, 1, &ci, NULL, &g.pipeline), "vkCreateGraphicsPipelines")) {
        g.pipeline = VK_NULL_HANDLE;
        return 0;
    }
    if (g.depth.image) {
        stages[0].module = g.depth.vs;
        stages[1].module = g.depth.fs;
        ci.renderPass = g.depth.pass;
        if (!ok(vkCreateGraphicsPipelines(g.dev.device, VK_NULL_HANDLE, 1, &ci, NULL, &g.depth.pipeline), "depth pipeline")) {
            g.depth.pipeline = VK_NULL_HANDLE;
            return 0;
        }
    }
    /* Ink stores 128 + 4*c in RGB and 1-k in alpha. Composing
     * c' + k'*(c + k*B) needs the same destination factor for both. */
    stages[0].module = g.vs;
    stages[1].module = g.fs;
    ci.renderPass = g.pass;
    ba.blendEnable = VK_TRUE;
    ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    ba.alphaBlendOp = VK_BLEND_OP_ADD;
    for (int take = 0; take < 2; ++take) {
        ba.colorBlendOp = take ? VK_BLEND_OP_REVERSE_SUBTRACT : VK_BLEND_OP_ADD;
        if (!ok(vkCreateGraphicsPipelines(g.dev.device, VK_NULL_HANDLE, 1, &ci, NULL, &layers.compose[take]), "ink pipeline")) {
            layers.compose[take] = VK_NULL_HANDLE;
            return 0;
        }
    }
    if (g.velocity.image && (inputs_wanted || vk_reactive_requested())) {      /* adds up in the third channel only, a solid fragment empties it */
        memset(&ba, 0, sizeof(ba));
        ba.colorWriteMask = VK_COLOR_COMPONENT_B_BIT;
        ba.blendEnable = VK_TRUE;
        ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        ba.dstColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        if (!make_shader(reactive_prim_frag_spv, sizeof(reactive_prim_frag_spv), &g.reactive.cover_fs)) return 0;
        stages[1].module = g.reactive.cover_fs;
        ci.renderPass = g.velocity.pass;
        if (!ok(vkCreateGraphicsPipelines(g.dev.device, VK_NULL_HANDLE, 1, &ci, NULL, &g.reactive.cover), "cover pipeline")) {
            g.reactive.cover = VK_NULL_HANDLE;
            return 0;
        }
    }
    if (g.velocity.image) {     /* the same draw with the velocity vertices beside it (binding 1, location 10) */
        memset(&ba, 0, sizeof(ba));     /* written, not blended: the ink pipelines above left their blend in `ba` */
        ba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        vb[1].binding = 1;
        vb[1].stride = sizeof(VkVelocityVertex);
        vb[1].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        va[10].location = 10;
        va[10].binding = 1;
        va[10].format = VK_FORMAT_R32G32B32A32_SFLOAT;
        va[10].offset = 0;
        vi.vertexBindingDescriptionCount = 2;
        vi.vertexAttributeDescriptionCount = 11;
        stages[0].module = g.velocity.vs;
        stages[1].module = g.velocity.fs;
        ci.renderPass = g.velocity.pass;
        if (!ok(vkCreateGraphicsPipelines(g.dev.device, VK_NULL_HANDLE, 1, &ci, NULL, &g.velocity.pipeline), "velocity pipeline")) {
            g.velocity.pipeline = VK_NULL_HANDLE;
            return 0;
        }
    }
    psize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    psize.descriptorCount = 3;
    memset(&dp, 0, sizeof(dp));
    dp.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dp.maxSets = 1;
    dp.poolSizeCount = 1;
    dp.pPoolSizes = &psize;
    if (!ok(vkCreateDescriptorPool(g.dev.device, &dp, NULL, &g.dpool), "vkCreateDescriptorPool")) {
        g.dpool = VK_NULL_HANDLE;
        return 0;
    }
    memset(&da, 0, sizeof(da));
    da.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    da.descriptorPool = g.dpool;
    da.descriptorSetCount = 1;
    da.pSetLayouts = &g.dsl;
    if (!ok(vkAllocateDescriptorSets(g.dev.device, &da, &g.dset), "vkAllocateDescriptorSets")) {
        return 0;
    }
    ii.sampler = g.sampler;
    ii.imageView = g.tex_view;
    ii.imageLayout = SAMPLE;
    memset(&wr, 0, sizeof(wr));
    wr.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    wr.dstSet = g.dset;
    wr.descriptorCount = 1;
    wr.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    wr.pImageInfo = &ii;
    vkUpdateDescriptorSets(g.dev.device, 1, &wr, 0, NULL);
    wr.dstArrayElement = 1;
    ii.imageView = g.scale > 1 ? g.words_view : g.tex_view;
    vkUpdateDescriptorSets(g.dev.device, 1, &wr, 0, NULL);
    wr.dstArrayElement = 2;     /* at scale 1 no sprite is a picture: any image will do */
    ii.imageView = g.scale > 1 ? g.art_view : g.tex_view;
    vkUpdateDescriptorSets(g.dev.device, 1, &wr, 0, NULL);
    return 1;
}

static int make_commands(void) {
    VkCommandPoolCreateInfo pi;
    VkCommandBufferAllocateInfo ai;
    VkFenceCreateInfo fi;

    memset(&pi, 0, sizeof(pi));
    pi.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pi.queueFamilyIndex = g.dev.queue_family;
    if (!ok(vkCreateCommandPool(g.dev.device, &pi, NULL, &g.cpool), "vkCreateCommandPool")) {
        g.cpool = VK_NULL_HANDLE;
        return 0;
    }
    memset(&ai, 0, sizeof(ai));
    ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool = g.cpool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    if (!ok(vkAllocateCommandBuffers(g.dev.device, &ai, &g.cmd), "vkAllocateCommandBuffers")) {
        return 0;
    }
    memset(&fi, 0, sizeof(fi));
    fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (!ok(vkCreateFence(g.dev.device, &fi, NULL, &g.fence), "vkCreateFence")) {
        g.fence = VK_NULL_HANDLE;
        return 0;
    }
    return 1;
}

static void drop_alternate(VkDevice device, Alternate *a) {
    vkDestroyFramebuffer(device, a->fb, NULL);
    vkDestroyImageView(device, a->view, NULL);
    vkDestroyImage(device, a->image, NULL);
    vkFreeMemory(device, a->memory, NULL);
}

static int make_alternate(Alternate *a, u32 scale) {
    VkFramebufferCreateInfo fi = {0};
    VkImageUsageFlags use = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                            VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

    if (a->fb) return 1;
    fi.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fi.renderPass = holds_depth(&a->image) ? g.depth.pass : g.pass;
    fi.attachmentCount = 1;
    fi.pAttachments = &a->view;
    fi.width = VRAM_W * scale;
    fi.height = VRAM_H * scale;
    fi.layers = 1;
    if (!make_image(fi.width, fi.height, use, &a->image, &a->memory) || !make_view(a->image, &a->view)) return 0;
    if (!ok(vkCreateFramebuffer(g.dev.device, &fi, NULL, &a->fb), "between framebuffer")) {
        a->fb = VK_NULL_HANDLE;
        return 0;
    }
    a->made = 1u << 31 | ++alternates_made;
    return 1;
}

static void drop_set(Set *set) {
    drop_alternate(g.dev.device, &set->colour);
    drop_alternate(g.dev.device, &set->native);
    drop_alternate(g.dev.device, &set->depth);
    memset(set, 0, sizeof(*set));
}

/* A device without room for one more set keeps its renderer and goes without in-between pictures; any other failure is the
 * renderer's, as everywhere. */
static int make_set(Set *set) {
    if (make_alternate(&set->colour, g.scale) && make_alternate(&set->native, 1) &&
        (!g.depth.image || make_alternate(&set->depth, g.scale))) return 1;
    if (g.fail_code == VK_ERROR_OUT_OF_DEVICE_MEMORY || g.fail_code == VK_ERROR_OUT_OF_HOST_MEMORY) {
        g.failed = 0;
        g.error[0] = '\0';
        submit_wait();          /* what is recorded may use a set made before */
        if (g.failed) return 0;
        between.no_room = 1;
        between.last = NULL;
        for (u32 i = 0; i < GPU_VK_BETWEEN_MAX; i++) drop_set(&between.set[i]);
    }
    return 0;
}

static void exchange(Alternate *a, VkImage *image, VkFramebuffer *fb, VkImageLayout *layout) {
    VkImage i = *image;
    VkFramebuffer f = *fb;
    VkImageLayout l = *layout;

    *image = a->image;
    *fb = a->fb;
    *layout = a->layout;
    a->image = i;
    a->fb = f;
    a->layout = l;
}

static void layer_write(Rect r, int clear) {
    if (!layers.enabled || between.active) return;
    for (int i = 0; i < 2; ++i) {
        int top = i * 256;
        if (r.x0 >= 320 || r.y1 <= top || r.y0 >= top + 240) continue;
        layers.solid[i] = 0;
        page_touched[i]++;
        layers.page[i] = clear && !r.x0 && r.x1 >= 320 && r.y0 <= top && r.y1 >= top + 240 ? WORLD : UNSAFE;
        page_clears[i] += layers.page[i] == WORLD;
    }
}

/* the page's world as it is drawn now, for the upscaler: colour, depth and motion of the same moment */
static int world_keep(int i) {
    const VkExtent2D size = {320 * g.scale, 240 * g.scale};

    if (!transfer_begin()) return 0;
    prepare_images(SOURCE, 0, 0, 0);
    depth_source(&g.depth, g.cmd);
    depth_source(&g.velocity, g.cmd);
    world_take(&g.world[i], g.cmd, size, g.rt, g.depth.image, g.velocity.image, (u32)i * 256u * g.scale);
    return 1;
}

/* Freeze just this page before its first screen primitive, and start a
 * transparent coverage image. Neither becomes a source for the game. */
static int layer_start(int i) {
    VkImageCopy copy = {0};
    VkClearAttachment clear = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT};
    VkClearRect area = {.layerCount = 1};

    if (g.live && !world_keep(i)) return 0;
    if (!transfer_begin() || !make_alternate(&layers.world, g.scale) || !make_alternate(&layers.ink, g.scale)) return 0;
    set_layers(&copy.srcSubresource);
    set_layers(&copy.dstSubresource);
    area.rect.offset.y = copy.dstOffset.y = copy.srcOffset.y = (s32)(i * 256u * g.scale);
    area.rect.extent.width = copy.extent.width = 320 * g.scale;
    area.rect.extent.height = copy.extent.height = 240 * g.scale;
    copy.extent.depth = 1;
    prepare_images(SOURCE, 0, 0, 0);
    exchange(&layers.world, &g.rt, &g.fb, &g.layouts[0]);
    prepare_images(DEST, 0, 0, 0);
    vkCmdCopyImage(g.cmd, layers.world.image, SOURCE, g.rt, DEST, 1, &copy);
    prepare_images(SAMPLE, 0, 0, 0);
    exchange(&layers.world, &g.rt, &g.fb, &g.layouts[0]);
    exchange(&layers.ink, &g.rt, &g.fb, &g.layouts[0]);
    pass_begin(g.scale);
    for (int c = 0; c < 3; ++c) clear.clearValue.color.float32[c] = 128.0f / 255.0f;
    vkCmdClearAttachments(g.cmd, 1, &clear, 1, &area);
    pass_end();
    exchange(&layers.ink, &g.rt, &g.fb, &g.layouts[0]);
    return 1;
}

static void layer_primitive(Rect box, int screen) {
    int ink = 0;
    if (layers.enabled && !between.active && box.x0 < 320) {
        int i = box.y0 / 256;
        enum LayerState *page = &layers.page[i];

        page_touched[i]++;
        if (box.y1 > i * 256 + 240 || screen < 0) {
            layer_write(box, 0);
        } else if (!screen) {
            layers.solid[i] = 1;
            if (*page == INK) *page = WORLD;
        } else {
            if (*page == WORLD) *page = layer_start(i) ? INK : UNSAFE;
            ink = *page == INK;
        }
    }
    if (ink != layers.drawing) {
        batch_emit();
        layers.drawing = ink;
    }
}

int gpu_vk_layers_at(u32 x, u32 y, u32 w, u32 h, VkImageView *world, VkImageView *ink) {
    if (!layers.enabled || x || (y != 0 && y != 256) || w != 320 || h != 240 ||
        layers.page[y / 256] != INK || between.active || g.wr_active || g.failed) return 0;
    *world = layers.world.view;
    *ink = layers.ink.view;
    return 1;
}

/* The world of the display page at (0, y) and the masks for it (gpu_vk_share.h). */
int gpu_vk_world_at(u32 x, u32 y, u32 w, u32 h) {
    return g.ready && !g.failed && g.live && !x && (y == 0 || y == 256) && w == 320 && h == 240 && layers.enabled &&
           layers.page[y / 256] != UNSAFE && layers.solid[y / 256] && !between.active && !g.velocity_aside && !g.wr_active;
}

int gpu_vk_world(u32 x, u32 y, u32 w, u32 h, const VkReactiveTable *table, int fresh, VkWorldInputs *out) {
    VkReactive *r = &g.reactive;
    const int i = (int)(y / 256 & 1u);
    VkWorldPage *p = &g.world[i];

    memset(out, 0, sizeof(*out));
    if (!gpu_vk_world_at(x, y, w, h)) return 0;
    if (layers.page[i] == WORLD && !world_keep(i)) return 0;    /* no text on it: the page as it stands is the world */
    submit_wait();      /* the set below is free */
    if (g.failed) return 0;
    if (fresh) r->kept = 0;
    reactive_from(r, g.dev.device, p->colour.view, p->velocity.view, p->depth.view);
    if (!transfer_begin()) return 0;
    reactive_build(r, g.cmd, 0, 0, table);
    world_was(p, r, g.cmd);
    g.stats.reactive_draws++;
    g.bound = 0;
    submit_wait();
    if (g.failed) return 0;
    out->colour = p->colour.view;
    out->ink = layers.page[i] == INK ? layers.ink.view : VK_NULL_HANDLE;
    out->depth = p->depth.image;
    out->motion = p->motion.image;
    out->mask[0] = r->image[0].image;
    out->mask[1] = r->image[1].image;
    return 1;
}

static void switch_depth(Alternate *depth) {
    exchange(depth, &g.depth.image, &g.depth.fb, &g.depth.layout);
}

static void switch_target(Set *set) {
    exchange(&set->colour, &g.rt, &g.fb, &g.layouts[0]);
    exchange(&set->native, &g.stage, &g.native_fb, &g.layouts[2]);
    if (g.depth.image) switch_depth(&set->depth);
}

void gpu_vk_between_discard(void) {
    unseed();
    for (u32 i = 0; i < GPU_VK_BETWEEN_MAX; i++) between.set[i].valid = 0;
}

static int seed(Set *set) {
    VkImageCopy copy = {0};

    set->seeded = set->valid = 0;
    if (!make_set(set) || !transfer_begin()) return 0;
    prepare_images(SOURCE, 0, g.scale > 1 ? SOURCE : 0, 0);
    switch_target(set);
    prepare_images(DEST, 0, g.scale > 1 ? DEST : 0, 0);
    set_layers(&copy.srcSubresource);
    set_layers(&copy.dstSubresource);
    copy.extent.width = VRAM_W * g.scale;
    copy.extent.height = VRAM_H * g.scale;
    copy.extent.depth = 1;
    vkCmdCopyImage(g.cmd, set->colour.image, SOURCE, g.rt, DEST, 1, &copy);
    if (g.scale > 1) {
        copy.extent.width = VRAM_W;
        copy.extent.height = VRAM_H;
        vkCmdCopyImage(g.cmd, set->native.image, SOURCE, g.stage, DEST, 1, &copy);
    }
    switch_target(set);
    if (g.depth.image) depth_copy(&g.depth, g.cmd, set->depth.image, &set->depth.layout);
    set->seeded = 1;
    between.seeded++;
    return 1;
}

/* One seed takes the set the picture before did not use, so that picture stays whole until the next seed; two or three take
 * the sets from the first on. */
int gpu_vk_between_seeds(u32 count) {
    unseed();
    between.taken = 0;
    if (!g.ready || g.failed || between.active || between.no_room || count < 1 || count > GPU_VK_BETWEEN_MAX) return 0;
    between.first = count == 1 && between.first == 0;
    between.draws = between.used = between.count = 0;
    for (u32 i = 0; i < count; i++) {
        if (!seed(&between.set[between.first + i])) {
            gpu_vk_between_discard();
            return 0;
        }
    }
    return 1;
}

int gpu_vk_between_seed(void) {
    return gpu_vk_between_seeds(1);
}

int gpu_vk_between_begin(void) {
    u32 at = between.first + between.taken;
    Set *set = at < GPU_VK_BETWEEN_MAX ? &between.set[at] : NULL;

    if (between.active || !set || !set->seeded || g.wr_active || g.exact_n) return 0;
    /* a replay cannot be cut in two: one that may not fit into what is left of the buffers begins in empty ones */
    if (g.vtx_count + between.draws * 6u > MAX_VERTICES || g.stage_used + between.used * 4u > STAGE_BYTES) submit_wait();
    if (!transfer_begin()) return 0;
    between.taken++;
    between.seeded--;
    set->seeded = set->valid = between.overflow = 0;
    between.next = between.replayed = 0;
    between.now = set;
    between.env[0] = 0xe1000000u | g.draw_mode;
    between.env[1] = 0xe2000000u | g.tex_window;
    between.env[2] = 0xe3000000u | (u32)g.area_x1 | ((u32)g.area_y1 << 10);
    between.env[3] = 0xe4000000u | (u32)g.area_x2 | ((u32)g.area_y2 << 10);
    between.env[4] = 0xe5000000u | ((u32)g.off_x & 2047) | (((u32)g.off_y & 2047) << 11);
    between.env[5] = 0xe6000000u | g.mask_set | (g.mask_check << 1);
    between.port_valid = g.port.valid;
    switch_target(set);
    dirty_add((Rect){0, 0, VRAM_W, VRAM_H});
    between.active = 1;
    return 1;
}

void gpu_vk_between_extra(int on) {
    between.extra = on;
}

int gpu_vk_between_end(void) {
    if (!between.active) return 0;
    replay_writes();
    if (between.next != between.count || between.draws != between.replayed) between.overflow = 1;
    batch_emit();
    pass_end();
    switch_target(between.now);
    for (unsigned i = 0; i < 6; i++) exec_env(between.env[i]);
    g.exact_n = 0;
    dirty_add((Rect){0, 0, VRAM_W, VRAM_H});
    g.port.valid = between.port_valid;
    between.active = 0;
    between.last = between.now;
    between.last->valid = !between.overflow && !g.failed;
    return between.last->valid;
}

int gpu_vk_between_pixels(u32 *out) {
    Set *set = between.last;

    if (!set || !set->valid || !transfer_begin()) return 0;
    exchange(&set->colour, &g.rt, &g.fb, &g.layouts[0]);
    int ok_read = gpu_vk_picture_pixels(out, 0);
    exchange(&set->colour, &g.rt, &g.fb, &g.layouts[0]);
    return ok_read;
}

int gpu_vk_between_depth(u32 x, u32 y, u32 w, u32 h, float *out) {
    Set *set = between.last;

    if (!set || !set->valid || !set->depth.image || !transfer_begin()) return 0;
    switch_depth(&set->depth);
    int ok_read = gpu_vk_read_depth(x, y, w, h, out);
    switch_depth(&set->depth);
    return ok_read;
}

static Set *step_set(u32 step) {
    if (!g.ready || g.failed || between.active || step < 1 || step > between.taken) return NULL;
    Set *set = &between.set[between.first + step - 1];
    return set->valid ? set : NULL;
}

int gpu_vk_between_room(void) {
    return !between.no_room;
}

int gpu_vk_between_ready(u32 step) {
    return step_set(step) != NULL;
}

int gpu_vk_between_picture(u32 step, VkImageView *view, u32 *scale, u32 *made) {
    Set *set = step_set(step);

    if (!set || !transfer_begin()) return 0;
    exchange(&set->colour, &g.rt, &g.fb, &g.layouts[0]);
    if (g.layouts[0] != SAMPLE) prepare_images(SAMPLE, 0, 0, 0);
    exchange(&set->colour, &g.rt, &g.fb, &g.layouts[0]);
    submit_wait();
    if (g.failed) return 0;
    *view = set->colour.view;
    *scale = g.scale;
    *made = set->colour.made;
    return 1;
}

int gpu_vk_depth_aside(int on) {
    if (!g.ready || g.failed) return 0;
    if (g.velocity.image && (on != 0) != g.velocity_aside) {
        batch_emit();   /* what waits was drawn under the other answer */
        g.velocity_aside = on != 0;
    }
    if (!g.depth.image || on == (between.aside != NULL)) return 1;
    if (on) {
        Set *set = &between.set[between.last == &between.set[0]];     /* not the picture that is ready */

        unseed();       /* a seed's depth is drawn over */
        if (!make_alternate(&set->depth, g.scale) || !transfer_begin()) return 0;
        between.aside = &set->depth;
        switch_depth(between.aside);
        return 1;
    }
    if (!transfer_begin()) return 0;
    switch_depth(between.aside);
    between.aside = NULL;
    return 1;
}

/* Everything made on the device, not the device: afterwards every handle is null and nothing is recorded. */
static void objects_drop(void) {
    VkDevice d = g.dev.device;

    if (d != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(d);
        for (u32 i = 0; i < GPU_VK_BETWEEN_MAX; i++) drop_set(&between.set[i]);
        for (int i = 0; i < 2; ++i) vkDestroyPipeline(d, layers.compose[i], NULL);
        drop_alternate(d, &layers.world);
        drop_alternate(d, &layers.ink);
        memset(&layers, 0, sizeof(layers));
        memset(&between, 0, offsetof(struct Between, writes));
        vkDestroyFence(d, g.fence, NULL);
        vkDestroyCommandPool(d, g.cpool, NULL);
        vkDestroyDescriptorPool(d, g.dpool, NULL);
        depth_drop(&g.depth, d);
        depth_drop(&g.velocity, d);
        for (int i = 0; i < 2; ++i) world_drop(&g.world[i], d);
        reactive_drop(&g.reactive, d);
        vkDestroyPipeline(d, g.reactive.cover, NULL);
        vkDestroyShaderModule(d, g.reactive.cover_fs, NULL);
        vkDestroyBuffer(d, g.mbuf, NULL);
        vkFreeMemory(d, g.mbuf_mem, NULL);
        vkDestroyPipeline(d, g.pipeline, NULL);
        vkDestroyPipelineLayout(d, g.layout, NULL);
        vkDestroyDescriptorSetLayout(d, g.dsl, NULL);
        vkDestroyShaderModule(d, g.vs, NULL);
        vkDestroyShaderModule(d, g.fs, NULL);
        vkDestroyFramebuffer(d, g.fb, NULL);
        vkDestroyFramebuffer(d, g.native_fb, NULL);
        vkDestroyRenderPass(d, g.pass, NULL);
        vkDestroySampler(d, g.sampler, NULL);
        vkDestroyBuffer(d, g.vbuf, NULL);
        vkDestroyBuffer(d, g.sbuf, NULL);
        vkFreeMemory(d, g.vbuf_mem, NULL);
        vkFreeMemory(d, g.sbuf_mem, NULL);
        vkDestroyImageView(d, g.rt_view, NULL);
        vkDestroyImageView(d, g.tex_view, NULL);
        vkDestroyImageView(d, g.words_view, NULL);
        vkDestroyImageView(d, g.stage_view, NULL);
        vkDestroyImageView(d, g.art_view, NULL);
        vkDestroyImage(d, g.art, NULL);
        vkFreeMemory(d, g.art_mem, NULL);
        vkDestroyImage(d, g.words, NULL);
        vkFreeMemory(d, g.words_mem, NULL);
        vkDestroyImage(d, g.rt, NULL);
        vkDestroyImage(d, g.tex, NULL);
        vkDestroyImage(d, g.stage, NULL);
        vkFreeMemory(d, g.rt_mem, NULL);
        vkFreeMemory(d, g.tex_mem, NULL);
        vkFreeMemory(d, g.stage_mem, NULL);
    }
    g.fence = VK_NULL_HANDLE;
    g.cpool = VK_NULL_HANDLE;
    g.cmd = VK_NULL_HANDLE;
    g.dpool = VK_NULL_HANDLE;
    g.dset = VK_NULL_HANDLE;
    g.pipeline = VK_NULL_HANDLE;
    g.layout = VK_NULL_HANDLE;
    g.dsl = VK_NULL_HANDLE;
    g.vs = g.fs = VK_NULL_HANDLE;
    g.fb = g.native_fb = VK_NULL_HANDLE;
    g.pass = VK_NULL_HANDLE;
    g.sampler = VK_NULL_HANDLE;
    g.vbuf = g.sbuf = VK_NULL_HANDLE;
    g.vbuf_mem = g.sbuf_mem = VK_NULL_HANDLE;
    g.rt_view = g.tex_view = g.words_view = g.stage_view = VK_NULL_HANDLE;
    g.words = g.rt = g.tex = g.stage = VK_NULL_HANDLE;
    g.art = VK_NULL_HANDLE;
    g.art_view = VK_NULL_HANDLE;
    g.art_mem = VK_NULL_HANDLE;
    g.art_layout = VK_IMAGE_LAYOUT_UNDEFINED;
    memset(sharp.painted, 0, sizeof(sharp.painted));
    g.words_mem = g.rt_mem = g.tex_mem = g.stage_mem = VK_NULL_HANDLE;
    g.vmap = NULL;
    g.smap = NULL;
    g.mbuf = VK_NULL_HANDLE;
    g.mbuf_mem = VK_NULL_HANDLE;
    g.mmap = NULL;
    memset(&g.reactive, 0, sizeof(g.reactive));
    g.live = 0;
    g.batch_semi = 0;
    g.motion_n = 0;
    /* what was kept about the objects goes with them: the next images start UNDEFINED, the next command buffer unbound */
    g.recording = g.in_pass = g.bound = g.pending = 0;
    memset(g.layouts, 0, sizeof(g.layouts));
    g.vtx_count = g.batch_start = g.stage_used = 0;
    memset(&g.dirty, 0, sizeof(g.dirty));
    g.port.valid = 0;
    g.allocated = 0;
    g.ready = 0;
}

static void destroy_all(void) {
    objects_drop();
    if (!g.borrowed) {
        vkdev_close(&g.dev);
    }
    free(g.wr_buf);
    memset(&g, 0, sizeof(g));
}

/* The images, the pipeline and the buffers at `scale` on g.dev, VRAM not yet written. 1 and g.ready, or 0 with g.failed and
 * g.error (what was made is still there: objects_drop). */
static int make_depth(u32 scale) {
    VkDepthPicture *p = &g.depth;
    if (!inputs_wanted && !vk_depth_requested()) return 1;
    p->size.width = VRAM_W * scale;
    p->size.height = VRAM_H * scale;
    return make_image(p->size.width, p->size.height, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                      VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &p->image, &p->memory)
        && make_view(p->image, &p->view) && make_pass(1)
        && make_shader(depth_prim_vert_spv, sizeof(depth_prim_vert_spv), &p->vs)
        && make_shader(depth_prim_frag_spv, sizeof(depth_prim_frag_spv), &p->fs);
}

/* Only when asked for (velocity.h): else no image, no buffer, no shader module and no draw. */
static int make_velocity(u32 scale, void **map) {
    VkDepthPicture *p = &g.velocity;
    if (!inputs_wanted && !vk_velocity_requested()) return 1;
    p->size.width = VRAM_W * scale;
    p->size.height = VRAM_H * scale;
    return make_image(p->size.width, p->size.height, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                      VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &p->image, &p->memory)
        && make_view(p->image, &p->view) && make_pass(2)
        && make_buffer((VkDeviceSize)MAX_VERTICES * sizeof(VkVelocityVertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &g.mbuf,
                       &g.mbuf_mem, map)
        && make_shader(velocity_prim_vert_spv, sizeof(velocity_prim_vert_spv), &p->vs)
        && make_shader(velocity_prim_frag_spv, sizeof(velocity_prim_frag_spv), &p->fs);
}

/* Made with the rest, so that a card without the room gets a smaller scale and not a failure in the middle of a picture. */
static int make_world(u32 scale) {
    const VkExtent2D size = {320 * scale, 240 * scale};

    if (!inputs_wanted) return 1;
    for (int i = 0; i < 2; ++i) {
        if (!ok(world_make(&g.world[i], &g.dev, size, &g.allocated), "the upscaler's input pictures")) return 0;
    }
    if (!ok(reactive_make(&g.reactive, &g.dev, size, g.world[0].colour.view, g.world[0].velocity.view, g.world[0].depth.view, &g.allocated), "the mask's pictures")) return 0;
    g.live = 1;
    return 1;
}

static int objects_make(u32 scale) {
    VkSamplerCreateInfo sc;
    void *vmap = NULL, *smap = NULL, *mmap = NULL;
    const VkImageUsageFlags transfer = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    const VkPhysicalDeviceLimits *limits = &g.dev.props.limits;
    u32 width = limits->maxImageDimension2D, height = width;

    g.scale = scale;
    if (width > limits->maxFramebufferWidth) width = limits->maxFramebufferWidth;
    if (height > limits->maxFramebufferHeight) height = limits->maxFramebufferHeight;
    if (width > limits->maxViewportDimensions[0]) width = limits->maxViewportDimensions[0];
    if (height > limits->maxViewportDimensions[1]) height = limits->maxViewportDimensions[1];
    g.limit = width / VRAM_W;
    if (g.limit > height / VRAM_H) g.limit = height / VRAM_H;
    if (scale > g.limit) {
        g.failed = 1;
        snprintf(g.error, sizeof(g.error), "the device allows VRAM scale up to %u", (unsigned)g.limit);
        return 0;
    }
    /* The viewport holds every position a vertex can have, not only VRAM: -1024..1023 with the offset's wrap (gpu_soft.c, R14),
     * -2048..2046 without it ("Fix flicker"). A triangle with a vertex outside the viewport may be clipped by the driver (how far
     * outside is the driver's choice), and a clipped edge no longer runs through the game's integer vertices: the ground polygons of the Cardon scene whose vertex sum wraps
     * to y = -769 lost or gained a pixel along an edge (m7-shadowscope20afix1). Inside the viewport nothing is clipped, and the
     * scissor keeps the pixels to the drawing area as before. The largest square the device takes at this scale: 4096 (every
     * sum), else 2048 (every wrapped sum), else VRAM's width as before. */
    g.view_lo = 0;
    g.view_size = VRAM_W;
    for (width = 4096; width >= 2048; width /= 2) {
        if (width * scale <= limits->maxViewportDimensions[0] && width * scale <= limits->maxViewportDimensions[1]
            && -(float)(width / 2 * scale) >= limits->viewportBoundsRange[0]
            && (float)(width / 2 * scale) <= limits->viewportBoundsRange[1]) {
            g.view_lo = -(s32)(width / 2);
            g.view_size = width;
            break;
        }
    }
    memset(&sc, 0, sizeof(sc));
    sc.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sc.magFilter = sc.minFilter = VK_FILTER_NEAREST;
    sc.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sc.addressModeU = sc.addressModeV = sc.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    /* the sampled bit on rt: a presenter on the same device reads the display area out of it (gpu_vk_share.h) */
    if (!g.failed
        && make_image(VRAM_W * scale, VRAM_H * scale, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | transfer, &g.rt,
                      &g.rt_mem)
        && make_image(VRAM_W * scale, VRAM_H * scale, VK_IMAGE_USAGE_SAMPLED_BIT | transfer, &g.tex, &g.tex_mem)
        && make_image(VRAM_W, VRAM_H, transfer | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, &g.stage, &g.stage_mem)
        && (scale == 1 || (make_image(VRAM_W, VRAM_H, transfer | VK_IMAGE_USAGE_SAMPLED_BIT, &g.words, &g.words_mem)
                          && make_view(g.stage, &g.stage_view) && make_view(g.words, &g.words_view)
                          && make_image(ART_W * scale, ART_H * scale, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, &g.art, &g.art_mem)
                          && make_view(g.art, &g.art_view)))
        && make_view(g.rt, &g.rt_view) && make_view(g.tex, &g.tex_view)
        && make_buffer((VkDeviceSize)MAX_VERTICES * sizeof(Vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &g.vbuf, &g.vbuf_mem, &vmap)
        && make_buffer(STAGE_BYTES, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, &g.sbuf, &g.sbuf_mem, &smap)
        && ok(vkCreateSampler(g.dev.device, &sc, NULL, &g.sampler), "vkCreateSampler") && make_pass(0) && make_depth(scale)
        && make_velocity(scale, &mmap)
        && make_shader(prim_vert_spv, sizeof(prim_vert_spv), &g.vs) && make_shader(prim_frag_spv, sizeof(prim_frag_spv), &g.fs)
        && make_pipeline() && make_world(scale) && make_commands()) {
        g.vmap = vmap;
        g.smap = smap;
        g.mmap = mmap;
        g.ready = 1;
        generation++;
    }
    if (g.failed) {
        g.ready = 0;
    }
    return g.ready;
}

int gpu_vk_init(u32 scale, const char *device, char *err, size_t err_size) {
    if (g.ready || g.dev.device != VK_NULL_HANDLE) {
        snprintf(err, err_size, "the Vulkan renderer is already running");
        return -1;
    }
    if (scale < 1 || scale > GPU_VK_MAX_SCALE) {
        snprintf(err, err_size, "the VRAM scale must be 1..%u, not %u", (unsigned)GPU_VK_MAX_SCALE, (unsigned)scale);
        return -1;
    }
    memset(&g, 0, sizeof(g));
    if (vkdev_open(&g.dev, VRAM_FORMAT, device, err, err_size) != 0) {
        memset(&g, 0, sizeof(g));
        return -1;
    }
    g.wr_buf = malloc((size_t)VRAM_W * VRAM_H * sizeof(u16));
    if (g.wr_buf == NULL) {
        (void)fail("allocating the upload buffer", VK_ERROR_OUT_OF_HOST_MEMORY);
    }
    if (objects_make(scale)) {
        gpu_vk_reset();
        submit_wait();
    }
    if (g.failed || !g.ready) {
        if (scale > g.limit && g.limit != 0) {
            snprintf(err, err_size, "%s allows VRAM scale up to %u", g.dev.props.deviceName, (unsigned)g.limit);
        } else {
            snprintf(err, err_size, "%s on %s", g.failed ? g.error : "set-up failed", g.dev.props.deviceName);
        }
        destroy_all();
        return -1;
    }
    return 0;
}

void gpu_vk_shutdown(void) {
    if (g.ready && !g.failed) {
        submit_wait();
    }
    if (g.ready || g.dev.device != VK_NULL_HANDLE || g.wr_buf != NULL) {
        destroy_all();
    }
}

/* ---- another size, another device (gpu_vk.h, gpu_vk_share.h) -------------------------------------------------- */

/* The renderer made again at `scale`, its picture to be shown `shrink` times smaller (or, where the device has no room for
 * that, at scale / shrink and shown as it is, or the largest scale below that it gives), on the device it has
 * (`move` 0) or on `onto` (borrowed; NULL: a device of its own). What the game sees is carried: VRAM as its 1024 x 512
 * words, read before and written after (each word fills its block of the new image, so a picture drawn before shows
 * as enlarged original pixels until it is drawn again), the drawing environment, an upload or a read half done, the
 * counters. 0, or -1 with the reason: the renderer has then failed (gpu_vk_error) and holds nothing on any device
 * but its own. */
/* a device that is not ours is let go of, with nothing of ours left on it */
static void leave_borrowed(void) {
    if (g.borrowed) {
        objects_drop();
        memset(&g.dev, 0, sizeof(g.dev));
        g.borrowed = 0;
    }
}

static int rebuild(const VkDev *onto, int move, u32 scale, u32 shrink, char *err, size_t err_size) {
    static u16 words[VRAM_W * VRAM_H];
    GpuVkStats stats = g.stats;
    u32 n;

    if (!g.ready || g.failed || !gpu_vk_read_vram(0, 0, VRAM_W, VRAM_H, words)) {
        if (g.ready && !g.failed) {
            g.failed = 1;
            snprintf(g.error, sizeof(g.error), "VRAM could not be read for the change");
        }
        snprintf(err, err_size, "%s", g.failed ? g.error : "the Vulkan renderer is not running");
        if (move) {     /* the owner is about to close its device */
            leave_borrowed();
        }
        return -1;
    }
    objects_drop();
    if (move) {
        if (!g.borrowed) {
            vkdev_close(&g.dev);
        }
        memset(&g.dev, 0, sizeof(g.dev));
        g.borrowed = 0;
        if (onto != NULL) {
            g.dev = *onto;
            g.borrowed = 1;
        } else if (vkdev_open(&g.dev, VRAM_FORMAT, NULL, err, err_size) != 0) {
            memset(&g.dev, 0, sizeof(g.dev));
            g.failed = 1;
            snprintf(g.error, sizeof(g.error), "%.200s", err);
            return -1;
        }
    }
    for (n = scale; n >= 1; n--) {
        g.failed = 0;
        if (objects_make(n)) {
            write_region(0, 0, VRAM_W, VRAM_H, words, VRAM_W);
            tex_sync();
            submit_wait();
            if (!g.failed) {
                break;
            }
        }
        objects_drop();
        if (n == 1 && inputs_wanted) {      /* no room for them at any size: the picture goes on without (the upscaler's side asks) */
            inputs_wanted = 0;
            n = scale + 1;
        }
        if (shrink > 1) {       /* no room for the larger picture: next the size it is shown at, without it */
            n = n / shrink + 1;
            shrink = 1;
        }
    }
    g.stats = stats;
    g.shrink = shrink;
    if (n == 0) {       /* g.error: why the smallest size could not be made */
        g.failed = 1;
        snprintf(err, err_size, "%s", g.error);
        leave_borrowed();
        return -1;
    }
    return 0;
}

int gpu_vk_set_picture(u32 shown, u32 shrink, char *err, size_t err_size) {
    if (shown < 1 || shrink < 1 || shown > GPU_VK_MAX_SCALE || shrink > GPU_VK_MAX_SCALE / shown) {
        snprintf(err, err_size, "the VRAM scale must be 1..%u, not %u x %u", (unsigned)GPU_VK_MAX_SCALE, (unsigned)shown, (unsigned)shrink);
        return -1;
    }
    if (g.ready && !g.failed && shown * shrink == g.scale && g.live == inputs_wanted) {
        g.shrink = shrink;      /* the images have that size: only what the presenter makes of them changes */
        return 0;
    }
    return rebuild(NULL, 0, shown * shrink, shrink, err, err_size);
}

int gpu_vk_set_scale(u32 scale, char *err, size_t err_size) {
    return gpu_vk_set_picture(scale, 1, err, err_size);
}

int gpu_vk_on(const VkDev *dev) {
    return g.ready && !g.failed && g.dev.device == dev->device;
}

int gpu_vk_borrows(const VkDev *dev) {
    return g.borrowed && g.dev.device == dev->device;
}

int gpu_vk_running(void) {
    return g.ready && !g.failed;
}

int gpu_vk_move(const VkDev *onto, char *err, size_t err_size) {
    return rebuild(onto, 1, g.scale, gpu_vk_shrink(), err, err_size);
}

int gpu_vk_picture(VkImageView *view, u32 *scale, u32 *made) {
    if (!g.ready || g.failed) {
        return 0;
    }
    batch_emit();       /* first: what still waits is drawn into the image, which changes its layout */
    if (layers.enabled && layers.ink.image && layers.ink.layout != SAMPLE && transfer_begin()) {
        exchange(&layers.ink, &g.rt, &g.fb, &g.layouts[0]);
        prepare_images(SAMPLE, 0, 0, 0);
        exchange(&layers.ink, &g.rt, &g.fb, &g.layouts[0]);
    }
    if (g.layouts[0] != SAMPLE && transfer_begin()) {   /* the presenter samples it; the next use here takes it back from there */
        prepare_images(SAMPLE, 0, 0, 0);
    }
    submit_wait();
    if (g.failed) {
        return 0;
    }
    *view = g.rt_view;
    *scale = g.scale;
    *made = generation;
    return 1;
}

#else /* !MML_VK */
typedef int gpu_vk_not_built;    /* ISO C wants a declaration in every translation unit */
#endif
