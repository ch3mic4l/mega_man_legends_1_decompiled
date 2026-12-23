#ifndef PC_GPU_VK_BACKEND_H
#define PC_GPU_VK_BACKEND_H

#include "common.h"

#include <stddef.h>

/* The Vulkan GPU as the sink switch sees it (src/pc/gpu/gpu_select.h; docs/design-2.0/renderer-plan.md, V8): gpu_vk.h's calls
 * without a Vulkan type and present in every build. In a build without MML_VK vkback_start answers "not in this build" and the
 * other calls do nothing, so gpu_select.c needs no build switch of its own. Not game-facing. */

/* 1 when this build holds the Vulkan renderer */
int vkback_built(void);

/* Starts the renderer at `scale` (gpu_vk_init, the device from MML_VK_DEVICE or the best kind). 0, or -1 with the reason in
 * `err`; after a failure nothing is left open. */
int vkback_start(u32 scale, char *err, size_t err_size);
void vkback_stop(void);

/* the device's name ("" when not started) */
const char *vkback_device(void);

void vkback_reset(void);
u32 vkback_gp0(const u32 *words, u32 count);
void vkback_gp1(u32 word);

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

#endif /* PC_GPU_VK_BACKEND_H */
