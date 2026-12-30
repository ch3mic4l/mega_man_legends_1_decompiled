#ifndef PC_GPU_VK_SHARE_H
#define PC_GPU_VK_SHARE_H

/* What the Vulkan GPU (gpu_vk.h) and the Vulkan presenter (present.h) share so that the picture goes from one to the
 * other without leaving the graphics device (docs/design-2.0/scale-play.md): the presenter's device, which has the
 * window's surface, and the GPU's scaled VRAM image on it. For src/pc/gpu/vk/ only. */
#ifdef MML_VK

#include "vk_device.h"
#include "reactive.h"        /* VkReactiveTable */

/* 1 while the renderer runs and has not failed */
int gpu_vk_running(void);

/* 1 while it runs on this device */
int gpu_vk_on(const VkDev *dev);

/* 1 while it has objects on this device, which is its owner's: also after the renderer failed there, until gpu_vk_move or
 * gpu_vk_shutdown. The owner asks this before it closes the device, never gpu_vk_on. */
int gpu_vk_borrows(const VkDev *dev);

/* Moves the running renderer onto `onto`, a device its owner keeps open until it has moved it away again, or (NULL) onto
 * a device of its own; scale and everything gpu_vk_set_scale keeps are kept. The queue is used by one thread and every
 * submit of the renderer is waited for, so the owner may submit work of its own between two calls of the renderer.
 * 0, or -1 with the reason: the renderer has then failed and holds nothing on `onto` or on the device it left. */
int gpu_vk_move(const VkDev *onto, char *err, size_t err_size);

/* Finishes what was drawn and gives the scaled VRAM image (1024 `scale` x 512 `scale`, VK_FORMAT_R8G8B8A8_UNORM, a 5-bit
 * channel c stored as c / 31, usable as a sampled image: in the SHADER_READ_ONLY_OPTIMAL layout until the renderer is called
 * again) and a number that changes whenever the image is made again (a view kept from before is then gone). 1, or 0 when
 * the renderer does not run. */
int gpu_vk_picture(VkImageView *view, u32 *scale, u32 *made);

/* The same for the in-between picture of replay `step` (gpu_vk.h, gpu_vk_between_seeds): 0 when there is none. Its number is
 * never one of gpu_vk_picture's. */
int gpu_vk_between_picture(u32 step, VkImageView *view, u32 *scale, u32 *made);

/* Ask immediately after gpu_vk_picture. Views share its lifetime and layout. */
int gpu_vk_layers_at(u32 x, u32 y, u32 w, u32 h, VkImageView *world, VkImageView *ink);

/* What FSR 2.3 and 3.1 read of one picture (gpu_vk_inputs), all at the drawing scale and in shader-read layout until the renderer
 * is called again. `colour` holds c / 31 as the drawing image does; `ink` is the whole VRAM's, NULL without text on the world. */
typedef struct {
    VkImageView colour, ink;
    VkImage depth, motion;
    VkImage mask[2];
} VkWorldInputs;

/* Once per picture, after gpu_vk_picture, for the display area at (x, y). `fresh`: nothing of the picture before counts. 0, with
 * nothing in `out`: this page is no 3D world with at most text over it (a film, a 2D screen, a page written to), or the
 * inputs are not made. */
int gpu_vk_world_at(u32 x, u32 y, u32 w, u32 h);    /* that answer alone */
int gpu_vk_world(u32 x, u32 y, u32 w, u32 h, const VkReactiveTable *table, int fresh, VkWorldInputs *out);

#endif /* MML_VK */
#endif /* PC_GPU_VK_SHARE_H */
