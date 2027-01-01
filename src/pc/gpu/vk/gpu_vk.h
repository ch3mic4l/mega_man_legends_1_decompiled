#ifndef PC_GPU_VK_H
#define PC_GPU_VK_H

/* The Vulkan GPU of the 2.0 renderer (docs/design-2.0/renderer-plan.md, R1): a second consumer of the word
 * stream the software GPU takes (gpu_soft.h), drawing into a VRAM image `scale` times larger (1024 N x 512 N). It runs
 * offscreen: nothing presents it and no player option selects it yet; gpu_soft stays the game's renderer and the
 * default. Built only with MML_VK (vk_device.h). Not game-facing.
 *
 * What it draws today: GP0(02h) fills, GP0(A0h) uploads, and polygons (20h..3Fh) and rectangles (60h..7Fh),
 * flat, Gouraud and textured (4-bit, 8-bit and 15-bit, raw or modulated), opaque or in the four semi-transparency modes
 * (a texel's bit 15 choosing per pixel), with the draw area, the drawing offset, the hardware's size limit, the rectangle
 * flips and both mask settings ("set mask while drawing", "check mask before draw"; the upload honours them too). At
 * scale 1 a flat primitive's blend is the software GPU's to the bit. Lines and polylines use integer coverage,
 * polygons and lines honour dithering, and textures honour the window. Copies and port reads use PS1 words.
 * The comparison harness (src/pc/gpuvk/) measures each class
 * against gpu_soft. */
#ifdef MML_VK

#include "common.h"
#include "vk_backend.h"      /* GpuVkCorner */

#include <stddef.h>

/* reactive.h and Vulkan's VkImage, named only: this header needs no Vulkan header (tests/vk_prim.c is built without them). */
struct VkReactiveTable;
struct VkImage_T;

#define GPU_VK_MAX_SCALE 8u

/* Starts the renderer with a VRAM image at `scale` (1..GPU_VK_MAX_SCALE): opens Vulkan, chooses the device (`device`:
 * vk_device.h's `want`; NULL = the environment's MML_VK_DEVICE, else the best kind), makes the images and the pipeline
 * and clears VRAM. 0, or -1 with a message; after a failure nothing is left open. One renderer per program. */
int gpu_vk_init(u32 scale, const char *device, char *err, size_t err_size);

void gpu_vk_shutdown(void);

/* Begin a temporal picture. Requires separate native and scaled passes,
 * depth and velocity. Zero offsets restore ordinary drawing. */
u32 gpu_vk_generation(void);
int gpu_vk_jitter(float x, float y);

/* the chosen device's name ("" before gpu_vk_init), and 1 when it is a CPU (software) driver */
const char *gpu_vk_device_name(void);
int gpu_vk_device_is_cpu(void);

u32 gpu_vk_scale(void);

/* Another scale while it runs (docs/design-2.0/scale-play.md): the images are made again at `scale`, or at the largest
 * scale below it the device has memory for (gpu_vk_scale says which). What the game sees is kept: VRAM word for word
 * (a picture drawn before the change shows as enlarged original pixels until it is drawn again), the drawing
 * environment, a transfer half done. Call it between two frames. 0, or -1 with the reason when not even scale 1 could
 * be made: the renderer has then failed (gpu_vk_error). */
int gpu_vk_set_scale(u32 scale, char *err, size_t err_size);

/* The same for a picture drawn larger than it is shown (docs/design-2.0/smooth-edges.md): drawn at shown x shrink, which is
 * gpu_vk_scale() then and at most GPU_VK_MAX_SCALE, and to be shrunk to `shown` by whoever presents it (gpu_vk_shrink).
 * Without the memory for that the next size tried is `shown` with a shrink of 1, then the scales below. gpu_vk_set_scale(N)
 * is (N, 1). */
int gpu_vk_set_picture(u32 shown, u32 shrink, char *err, size_t err_size);

/* vkback_pictures (vk_backend.h) */
void gpu_vk_pictures(const GpuVkPicture *list, u32 count, GpuVkPaint paint);

/* how many times smaller than drawn the picture is to be shown: 1 as drawn */
u32 gpu_vk_shrink(void);

/* At scale > 1, opt into one 3D dither offset per original pixel (default off).
 * For native VRAM and 2D the command stream always decides. Applies to subsequent draws. */
void gpu_vk_scaled_dither(int enabled);

/* GP1(00h)'s drawing state (the six GP0(E1h..E6h) words zero) and an all-zero VRAM, as gpu_soft_reset. */
void gpu_vk_reset(void);

/* GP0, as gpu_soft_gp0: the commands in words[0..count), a GP0(A0h)'s data possibly continuing in later calls.
 * Returns the number of commands executed. */
u32 gpu_vk_gp0(const u32 *words, u32 count);

/* GP0(C0h): low pixel first, zero high half for odd counts, then the last word latched. */
u32 gpu_vk_gpuread(void);

/* GP1: 00h resets the drawing state, 01h cancels a pending transfer; the display words belong to the presenter (a later
 * task) and are ignored here. */
/* Track the two display pages for presentation. The R2 answer applies to one primitive only (-1 for unknown provenance). */
void gpu_vk_layers(int enabled);
void gpu_vk_projected(int any);
void gpu_vk_gp1(u32 word);

/* A GpuPrimSink (gpu_classic.h): the same sink signature as gpu_soft_sink. */
void gpu_vk_sink(const u32 *words, u32 count, void *user);

/* Seed at the preceding flip. Between begin and end issue only draw,
 * environment, fill and decoded writes. No GPUREAD, copy or masked upload.
 * Only the separate test readback submits and waits. */
void gpu_vk_between_discard(void);
int gpu_vk_between_seed(void);
/* `count` (1 to GPU_VK_BETWEEN_MAX) seeds of one flip, for as many replays of its list; each begin takes the next. A device
 * without the memory answers 0 from then on and draws as ever. */
#define GPU_VK_BETWEEN_MAX 3u
int gpu_vk_between_seeds(u32 count);
/* Whether the replay begun as number `step` (from 1) since the last flip's seeds ended well. gpu_vk_between_picture
 * (gpu_vk_share.h) gives its picture. */
int gpu_vk_between_ready(u32 step);
/* 0 once a set did not fit at this scale */
int gpu_vk_between_room(void);
int gpu_vk_between_begin(void);
void gpu_vk_between_extra(int on);         /* the commands until the next call are not the list's: not counted */
int gpu_vk_between_end(void);
int gpu_vk_between_pixels(u32 *out);
/* The depth that belongs to the private picture, by gpu_vk_read_depth's rules; live depth never sees a private draw. */
int gpu_vk_between_depth(u32 x, u32 y, u32 w, u32 h, float *out);

/* Transfer the whole drawing attachment, in unconverted RGBA bytes. */
int gpu_vk_picture_pixels(u32 *pixels, int write);

/* The exact corners of the next polygon (docs/design-2.0/steady-models.md; renderer-plan.md, row P3): `corners` (3 or 4) places
 * in the polygon's vertex order, in the space of its position words (the drawing offset is added here). They hold for the next
 * command only, and only if it is a polygon (GP0 20h..3Fh) with that many corners; any other command forgets them. Then, at a
 * scale above 1, the pass at scale draws the polygon with these corners in place of the whole-pixel ones: all of them or none,
 * never a mix. The native pass, which textures, palettes, GPUREAD and gpu_vk_read_vram read, draws the whole-pixel corners as
 * ever, so the native picture is the same with and without this call. Whole-pixel all the same (counted in GpuVkStats): at scale
 * 1 (the one pass is the native one); a polygon beyond the size limit; a corner whose sum with the drawing offset wraps (R14); a
 * place that is not a number or lies beyond +-2048. An exact polygon is never drawn by the sprite path (its pixels keep the
 * native grid). A place may lie up to a few pixels from the whole-pixel corner: the box that is brought up to date for blending
 * holds both. */
void gpu_vk_exact(u32 corners, const GpuVkCorner *at);

/* R32_SFLOAT, drawing-scale VRAM coordinates. Returns zero when disabled or unavailable. */
int gpu_vk_read_depth(u32 x, u32 y, u32 w, u32 h, float *out);

/* The velocity picture (velocity.h; docs/design-2.0/motion-vectors.md): four floats per pixel (x, y, 0 or the cover of reactive.h, class), drawing-scale
 * VRAM coordinates as gpu_vk_read_depth. Returns zero when disabled (MML_VK_VELOCITY is not 1) or unavailable. */
int gpu_vk_read_velocity(u32 x, u32 y, u32 w, u32 h, float *out);

/* The motion of the next polygon's corners, as gpu_vk_exact gives their places (call it after gpu_vk_exact, which forgets
 * it): `cls` GPU_VK_MOTION_KNOWN with one vector per corner in PS1 pixels (the corner's previous place minus this one), or
 * the reason there is none (`by` is not read). Without this call a primitive's pixels are GPU_VK_MOTION_NO_RECORD. Nothing
 * happens without the velocity picture. */
void gpu_vk_motion(u32 corners, u32 cls, const GpuVkMotion *by);

/* The mask for what has no motion data (reactive.h; docs/design-2.0/upscalers-plan.md, "The mask"). gpu_vk_reactive: once
 * per drawn picture, after its last command and before the next picture's first: makes both masks of the w x h rectangle
 * at (x, y) in drawing-scale VRAM coordinates with `table`, keeps that rectangle's colour as the last picture, and gives the
 * two images (R8_UNORM, w x h, shader-read layout, gone with the next size, scale or device). `fresh`: there is no last
 * picture (a cut). 1, or 0 when disabled (MML_VK_REACTIVE is not 1), on a bad rectangle or after a Vulkan failure: the caller
 * then has no mask. gpu_vk_read_reactive: mask 0 (reactive) or 1 (transparency) of the last call, w * h bytes. */
int gpu_vk_reactive(u32 x, u32 y, u32 w, u32 h, const struct VkReactiveTable *table, int fresh, struct VkImage_T *out[2]);
int gpu_vk_read_reactive(u32 mask, u8 *out);

/* Depth, velocity and the masks for the player's FSR 2.3 or 3.1, without a developer switch: from the next gpu_vk_set_picture,
 * _move or _init on, which makes the images again when this changed. gpu_vk_inputs_made: 1 while the images in use have them. */
void gpu_vk_inputs(int on);
int gpu_vk_inputs_made(void);

/* How often display page 0 or 1 was cleared whole: the moment its next picture begins. gpu_vk_page_touched: every clear,
 * primitive and write there. Both count while the layers are kept apart (gpu_vk_layers). */
u32 gpu_vk_page_clears(int page);
u32 gpu_vk_page_touched(int page);

/* While on, a kept list drawn again for its check writes its depth to a picture of its own: the check puts the colour back
 * itself, and its whole-VRAM writes would clear the live depth. 1 also without a depth picture, 0 after a Vulkan failure. */
int gpu_vk_depth_aside(int on);

/* Reads the w x h rectangle at (x, y) of VRAM at PS1 resolution into out[w * h] as 16-bit words (bit 15 the mask bit):
 * the native pass at every scale. x + w <= 1024, y + h <= 512 (no wrap). Everything drawn so far is
 * finished first. 1, or 0 on a bad rectangle or a Vulkan failure (gpu_vk_error). */
int gpu_vk_read_vram(u32 x, u32 y, u32 w, u32 h, u16 *out);

/* Physical coordinates and dimensions in the scaled image. */
int gpu_vk_read_display(u32 x, u32 y, u32 w, u32 h, u16 *out);

/* Developer switch, off by default. Only subsequent scaled 3D draws. */
void gpu_vk_filter_3d(int enabled);

/* Writes 16-bit words straight into VRAM (every sample of each pixel's block), ignoring the mask settings: for a
 * caller that puts the two renderers back into the same state. The same bounds as gpu_vk_read_vram. 1 or 0. */
int gpu_vk_write_vram(u32 x, u32 y, u32 w, u32 h, const u16 *in);

/* NULL while every Vulkan call has succeeded; else the first failure (the renderer then ignores what it is given). */
const char *gpu_vk_error(void);

typedef struct {
    size_t allocation_bytes;
    u32 dimension_limit;
    u32 rectangles, lines, sprites, polygons; /* 2D rects, line commands, sprite quads, remaining polygons */
    u32 commands;
    u32 drawn;          /* polygons, rectangles and line pixels sent to the pipeline */
    u32 dropped_size;   /* beyond the hardware's size limit, as gpu_soft counts them */
    u32 skipped;        /* reserved for unsupported drawing commands */
    u32 between_draw_calls; /* vkCmdDraw on private targets only */
    u32 velocity_draws; /* vkCmdDraw into the velocity picture */
    u32 reactive_draws; /* vkCmdDraw for the mask: the cover's and the mask pictures' */
    u32 motion_refused; /* gpu_vk_motion: a vector that was not a number or beyond +-4096, drawn as "unresolved" */
    u32 submits;        /* command buffers sent to the device */
    u32 tex_syncs;      /* copies of drawn pixels into the texture copy of VRAM (for a texture, or for a blend or mask test) */
    u32 exact;          /* of `polygons`: drawn with exact corners in the pass at scale (gpu_vk_exact) */
    u32 exact_wrapped;  /* given exact corners, drawn whole-pixel: a corner's sum with the drawing offset wrapped */
    u32 exact_refused;  /* gpu_vk_exact calls refused: a place that is not a number or beyond +-2048 */
} GpuVkStats;

void gpu_vk_stats(GpuVkStats *out);

#endif /* MML_VK */
#endif /* PC_GPU_VK_H */
