#ifndef PC_GPU_VK_CLOCK_H
#define PC_GPU_VK_CLOCK_H

/* Where the time of a picture goes in the Vulkan renderer and presenter (docs/design-2.0/renderer-plan.md, "Where the time
 * goes"): the further columns of `pc_game --perf-log`. The clock takes the place of a few of vk_device.h's entry points, so the
 * renderer and the presenter hold none of it, and a run without it makes the calls it always made. In every build; without
 * MML_VK all answers are 0. Not game-facing. */
#include "common.h"

#include <stdint.h>

/* Sums since the last vkclock_take. "Wall" is this thread's waiting and working time, "card" the graphics card's own. */
typedef struct {
    uint64_t draw_wait_ns;      /* wall: the renderer waits for its commands (a copy back, a picture for the window, a full buffer) */
    uint64_t draw_card_ns;      /* card: the renderer's commands, the three below included */
    uint64_t copy_card_ns;      /* card: copies of the pixels drawn, so that drawing can read them (tex_sync) */
    uint64_t read_card_ns;      /* card: copies back to memory */
    uint64_t blit_card_ns;      /* card: uploads enlarged to the drawing's size */
    uint64_t show_wait_ns;      /* wall: the presenter waits for its commands */
    uint64_t show_card_ns;      /* card: the presenter's commands (the picture taken, enlarged, the overlay) */
    uint64_t submit_ns;         /* wall: handing commands to the driver, all of them */
    uint64_t acquire_ns;        /* wall: asking the window system for an image */
    uint64_t handover_ns;       /* wall: giving the finished picture to the window system */
    u32 submits, copies, reads;
    u32 lost;                   /* card times that are missing from the sums: no clock on the card, or more steps than it holds */
    u32 window_w, window_h;     /* the window's pixels */
} VkClock;

/* On for the rest of the program; before Vulkan starts. */
void vkclock_on(void);
/* The sums since the last call. */
void vkclock_take(VkClock *out);

#ifdef MML_VK
#include "vk_device.h"
/* vk_device.c, each time the entry points were loaded */
void vkclock_install(VkInstance instance, PFN_vkGetInstanceProcAddr get);
/* present.c: this command buffer is the presenter's (all others are the renderer's) */
void vkclock_presenter(VkCommandBuffer cmd);
#endif

#endif /* PC_GPU_VK_CLOCK_H */
