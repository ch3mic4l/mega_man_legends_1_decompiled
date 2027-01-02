#ifndef PC_GPU_VK_BACKEND_H
#define PC_GPU_VK_BACKEND_H

#include "common.h"

#include <stddef.h>

/* The Vulkan GPU as the sink switch sees it (src/pc/gpu/gpu_select.h; docs/design-2.0/renderer-plan.md, V8): gpu_vk.h's calls
 * without a Vulkan type and present in every build. In a build without MML_VK vkback_start answers "not in this build" and the
 * other calls do nothing, so gpu_select.c needs no build switch of its own. Not game-facing. */

/* 1 when this build holds the Vulkan renderer */
int vkback_built(void);
struct VkDev;
/* Zero for a missing kit, otherwise identify the current renderer device. */
int vkback_upscaler(struct VkDev **device, unsigned *generation);
void vkback_between_discard(void);
int vkback_between_seeds(u32 count);
int vkback_between_ready(u32 step);
int vkback_between_room(void);
int vkback_between_begin(void);
void vkback_between_extra(int on);
int vkback_between_end(void);
int vkback_between_pixels(u32 *out);
int vkback_depth_aside(int on);     /* gpu_vk_depth_aside */

/* Starts the renderer at `scale` (gpu_vk_init, the device from MML_VK_DEVICE or the best kind). 0, or -1 with the reason in
 * `err`; after a failure nothing is left open. */
int vkback_start(u32 scale, char *err, size_t err_size);
void vkback_stop(void);

/* the device's name ("" when not started) */
const char *vkback_device(void);

void vkback_reset(void);
u32 vkback_gp0(const u32 *words, u32 count);

/* One corner's exact place (docs/design-2.0/steady-models.md; renderer-plan.md, row P3): x and y in the units and the space of a
 * polygon's position word (screen pixels before the drawing offset), with their fraction; `depth` the view depth, carried for
 * the depth picture (row P4), in SZ units. */
typedef struct {
    float x, y, depth;
    int whole;      /* depth only: retain packet geometry and sprite classification */
} GpuVkCorner;

/* One corner's motion for the velocity picture (vk/velocity.h): its place in the previous game frame minus its place in
 * this one, in PS1 pixels. */
typedef struct {
    float dx, dy;
} GpuVkMotion;

/* What a pixel of the velocity picture says in its fourth channel. PcMotionClass (features/interp/motion.h) has the same
 * numbers and says who gives which. */
enum {
    GPU_VK_MOTION_NONE = 0,     /* nothing drawn here since the last clear (a fill, an upload, a copy, a reset) */
    GPU_VK_MOTION_KNOWN,
    GPU_VK_MOTION_NO_RECORD,
    GPU_VK_MOTION_CUT,
    GPU_VK_MOTION_NEW_OBJECT,
    GPU_VK_MOTION_OBJECT_JUMP,
    GPU_VK_MOTION_UNRESOLVED,
    GPU_VK_MOTION_CLASSES
};

/* gpu_vk_motion: the motion of the polygon the next vkback_gp0 call begins with, after vkback_exact */
void vkback_motion(u32 corners, u32 cls, const GpuVkMotion *by);

/* Transfer the whole drawing attachment, in unconverted RGBA bytes. */
int vkback_picture_pixels(u32 *pixels, int write);

/* gpu_vk_exact: the exact corners of the polygon the next vkback_gp0 call begins with (`corners` 3 or 4, in the polygon's vertex
 * order). They hold for that one command: any other command, and the polygon itself, forget them. */
void vkback_exact(u32 corners, const GpuVkCorner *at);
/* GpuVkStats' three counts since the renderer's start: polygons drawn with exact corners, polygons kept whole-pixel for a wrapped
 * corner, places refused. All 0 while it does not run. */
void vkback_exact_counts(u32 out[3]);
/* Track the two display pages for presentation. The R2 answer applies to one polygon only. */
void vkback_layers(int enabled);
void vkback_projected(int any);
void vkback_gp1(u32 word);

/* Sharp pictures in the place of 4-bit cells of the font page (960, 256), for a picture drawn larger than the game's (scale > 1). A
 * textured rectangle that is one of them, whole (u, v, w x 12), opaque, not flipped and in one of the page's own colour sets, is drawn
 * there from `paint`, dimmed by its colour and blended at its edges; VRAM and the picture at scale 1 get the game's cell as ever. `paint`
 * fills w x 12 cells of scale x scale pixels (bytes R, G, B, A); it is asked once per picture, scale and list, when the cell is first
 * drawn. The list is copied and holds until the next call; count 0: none. v is 48 or one of 84, 96 .. 168; u + w <= 240. */
#define GPU_VK_PICTURES 32u
typedef struct {
    u8 u, v, w;
} GpuVkPicture;
typedef void (*GpuVkPaint)(u32 index, u32 scale, u32 *rgba);
void vkback_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint);

/* gpu_vk_read_vram / gpu_vk_write_vram: no wrap, 1 or 0 */
int vkback_read(u32 x, u32 y, u32 w, u32 h, u16 *out);
int vkback_write(u32 x, u32 y, u32 w, u32 h, const u16 *in);

/* NULL while the renderer works; else its first failure. vkback_inject_failure (tests) makes it answer `why` from then on. */
const char *vkback_error(void);
void vkback_inject_failure(const char *why);

/* gpu_vk_set_picture, gpu_vk_scale (the scale drawn at) and gpu_vk_shrink: another scale while the renderer runs. 0, or -1
 * with the reason (it has then failed). */
int vkback_set_picture(u32 shown, u32 shrink, char *err, size_t err_size);
u32 vkback_scale(void);
u32 vkback_shrink(void);
void vkback_inputs(int on);         /* gpu_vk_inputs */
int vkback_inputs_made(void);
u32 vkback_generation(void);         /* gpu_vk_generation */
u32 vkback_page_clears(int page);    /* gpu_vk_page_clears */
int vkback_page_world(int page);     /* gpu_vk_world_at of display page 0 or 1 */
void vkback_unshifted(void);         /* the picture drawn next is not shifted (gpu_vk_jitter 0, 0) */

#endif /* PC_GPU_VK_BACKEND_H */
