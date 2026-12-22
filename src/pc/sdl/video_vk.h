#ifndef PC_VIDEO_VK_H
#define PC_VIDEO_VK_H

#include "common.h"
#include "../gpu/vk/present.h"

#include <SDL3/SDL.h>

/* The Vulkan presenter on the SDL window (docs/design-2.0/renderer-plan.md, V7), for video.c only. It takes the same picture as
 * the SDL renderer and shows it with the same filters and fit modes. A developer switch turns it on; any failure, at the
 * start or later, hands the window back to video.c, which goes on with the SDL renderer. */
typedef struct PcVideoVk PcVideoVk;

/* the developer switch: the environment's MML_VK_PRESENT, set and not "0" */
int pc_video_vk_wanted(void);

/* On a window made with SDL_WINDOW_VULKAN. NULL with a message. */
PcVideoVk *pc_video_vk_open(SDL_Window *window, SDL_ScaleMode filter, SDL_RendererLogicalPresentation fit, char *err, size_t err_size);

/* Takes the picture, then shows it (video.c waits for its deadline in between). A lost device or surface is opened again once
 * (one line on stderr; the picture then in show is left out). -1 with a message when that fails or it is lost again within
 * PC_VIDEO_VK_STEADY pictures: close it. */
#define PC_VIDEO_VK_STEADY 120u
int pc_video_vk_draw(PcVideoVk *vk, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size);
int pc_video_vk_show(PcVideoVk *vk, char *err, size_t err_size);

const char *pc_video_vk_device(const PcVideoVk *vk);

/* Before the window is destroyed or given to a renderer. NULL is fine. */
void pc_video_vk_close(PcVideoVk *vk);

#endif /* PC_VIDEO_VK_H */
