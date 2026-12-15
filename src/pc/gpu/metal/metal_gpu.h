#ifndef PC_GPU_METAL_GPU_H
#define PC_GPU_METAL_GPU_H

#include "../gpu_front.h"
#include "../display.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Provisional macOS Metal R1 GPU renderer (docs/design-2.0/renderer-macos.md, P3/R1). C-only interface: the
 * Objective-C++/Metal implementation is metal_gpu.mm. It keeps a 1 MiB 1x CPU VRAM shadow (uploads/fills/copies)
 * and N x N scaled VRAM textures (raw halfwords + rendered colour/mask); primitives render into the scaled colour
 * target from the GP0 stream. Compiled on macOS only. */

typedef struct PcMetalGpu PcMetalGpu;

typedef struct {
    int requested_scale;
    int scale;                  /* effective N after clamping */
    char device_name[128];
    char clamp_reason[64];      /* why scale < requested, or empty */
} PcMetalGpuInfo;

/* Creates the backend. mtl_device/mtl_queue are void* id<MTLDevice>/id<MTLCommandQueue> to share the presenter's
 * Metal device and queue (so display and drawing are ordered); both NULL creates its own. `requested_scale` is
 * clamped to 1..8, maxTextureDimension2D and a device working-set fraction. NULL with a message on failure. */
PcMetalGpu *pc_metal_gpu_create(int requested_scale, void *mtl_device, void *mtl_queue, char *err, size_t err_size);
void pc_metal_gpu_info(const PcMetalGpu *g, PcMetalGpuInfo *out);
void pc_metal_gpu_close(PcMetalGpu *g);

/* Mirrors gpu_soft_reset: clears VRAM (scaled textures and 1x shadow), state and pending commands. */
void pc_metal_gpu_reset(PcMetalGpu *g);
/* GP0/GP1 words (the same stream the software GPU shadow receives); commands are queued until flush/present. */
void pc_metal_gpu_gp0(PcMetalGpu *g, const u32 *words, u32 count);
void pc_metal_gpu_gp1(PcMetalGpu *g, u32 word);
/* Encodes and commits the queued commands. wait_completed waits for the GPU (tests/capture); otherwise only until
 * scheduled so the shared presenter queue orders the display pass after the drawing. 0, or -1 with a message. */
int pc_metal_gpu_flush(PcMetalGpu *g, int wait_completed, char *err, size_t err_size);

/* For the presenter's GPU display pass: the scaled colour (RGBA8) and raw (RGBA8 halfword encoding) MTLTextures. */
void *pc_metal_gpu_color_texture(PcMetalGpu *g);
void *pc_metal_gpu_raw_texture(PcMetalGpu *g);
/* The current GP1 display area in 1x VRAM coordinates (same rules as pc_display_area). */
void pc_metal_gpu_display_area(const PcMetalGpu *g, PcDisplayArea *out);

/* The 1x CPU shadow (1 MiB halfwords) and its FNV-1a hash (same as gpu_soft_vram_hash). Updates cover resets,
 * fills, uploads and copies (primitive draws live only in the GPU colour target). */
const u16 *pc_metal_gpu_shadow(const PcMetalGpu *g);
u32 pc_metal_gpu_shadow_hash(const PcMetalGpu *g);

/* Offscreen display capture (tests): flush/wait, render the current display area stretched into out_w x out_h,
 * read it back and convert to RGB24. `rgb` holds out_w*out_h*3 bytes. 0, or -1 with a message. */
int pc_metal_gpu_capture_display(PcMetalGpu *g, u32 out_w, u32 out_h, int filter_linear, u8 *rgb, size_t rgb_size,
                                 char *err, size_t err_size);

#ifdef __cplusplus
}
#endif

#endif /* PC_GPU_METAL_GPU_H */
