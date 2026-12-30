#ifndef PC_GPU_VK_PRESENT_H
#define PC_GPU_VK_PRESENT_H

/* The Vulkan presenter (docs/design-2.0/renderer-plan.md, V7): shows one RGB picture on a window through a swapchain. It
 * knows no window system and this header names no Vulkan type, so its caller (src/pc/sdl/video_vk.c) compiles the same in
 * every build; without MML_VK vkpresent_open always fails with a message and the other calls do nothing. Not game-facing. */
#include "common.h"
#include "../../features/overlay/overlay.h"

#include <stddef.h>
#include <stdint.h>

typedef struct VkPresent VkPresent;

/* Where the picture goes in the window: the same rules, to the pixel, as SDL's logical presentation (LETTERBOX,
 * INTEGER_SCALE, STRETCH), which today's presenter uses. */
typedef enum { VKPRESENT_FIT_ASPECT, VKPRESENT_FIT_INTEGER, VKPRESENT_FIT_STRETCH } VkPresentFit;

typedef struct {
    s32 x, y, w, h;
} VkPresentRect;

typedef struct {
    const char *const *extensions;      /* the instance extensions the window system needs */
    u32 extension_count;
    /* makes the window's surface for `instance` (a VkInstance) and stores the VkSurfaceKHR; 1, or 0 on failure */
    int (*make_surface)(void *user, void *instance, uint64_t *surface);
    void *user;
    VkPresentFit fit;
    int smooth;                         /* 1: linear filter; 0: nearest */
} VkPresentConfig;

/* Starts Vulkan on the window (the device choice of vk_device.h, MML_VK_DEVICE included). NULL with a message; nothing is
 * left open then. The swapchain is made by the first vkpresent_draw. */
VkPresent *vkpresent_open(const VkPresentConfig *config, char *err, size_t err_size);

/* Takes the picture rgb[w * h * 3] for the next vkpresent_show, for a window of window_w x window_h pixels: a changed window
 * size (or a swapchain the window system called out of date) makes a new swapchain here. A window without area
 * (minimised) is no error: nothing is shown. 0, or -1 when the presenter is lost (vkpresent_error): close it. */
int vkpresent_draw(VkPresent *p, const u8 *rgb, u32 w, u32 h, u32 window_w, u32 window_h);

/* The same for the game's own picture while the Vulkan GPU draws it (docs/design-2.0/scale-play.md): the display area of w x h
 * words at x, y of VRAM is taken from the Vulkan GPU's image on the graphics device, at the scale it is drawn at (w and h
 * times the scale in samples), without a trip through memory; the window modes place it as a picture of w x h, so at scale 1
 * the window shows what vkpresent_draw shows for the same picture. The first call brings the Vulkan GPU onto the window's
 * device. When the Vulkan GPU does not run, or the device cannot hold a picture that large, `rgb` (the same area at the
 * original size) is shown as by vkpresent_draw. A picture drawn larger than it is to be shown (gpu_vk_set_picture) is shrunk
 * here; without the memory for that the renderer goes on at the size shown, with a shrink of 1.
 * `step`: not 0, the same area of the in-between picture of that number (gpu_vk_between_picture); when it is gone, the game's
 * own picture there. */
int vkpresent_draw_vram(VkPresent *p, const u8 *rgb, u32 step, u32 x, u32 y, u32 w, u32 h, u32 window_w, u32 window_h);

/* Prepare another show of the last direct picture, including its layers. */
int vkpresent_redraw(VkPresent *p, u32 window_w, u32 window_h);

/* The scale the last picture taken is shown at if it came straight from the Vulkan GPU, else 0. With "Smooth edges" it is drawn
 * larger (gpu_vk_shrink) and shrunk to that before the window's filter. */
u32 vkpresent_direct(const VkPresent *p);

/* The step of the in-between picture taken last, 0 for any other picture. */
u32 vkpresent_between(const VkPresent *p);

/* The overlay's items (overlay.h), drawn over every picture from now on, in the window's own pixels after the picture's filter:
 * as sharp at any scale as they are drawn. The list must stay valid until it is replaced; NULL or empty: nothing. An item that
 * cannot be drawn is left out with one line on stderr. */
void vkpresent_overlay(VkPresent *p, const PcOverlay *overlay);

/* Shows it. 1 shown, 0 left out (no area, or the window system has no free image: a covered window), -1 lost. */
int vkpresent_show(VkPresent *p);

void vkpresent_close(VkPresent *p);

/* why draw or show returned -1 */
const char *vkpresent_error(const VkPresent *p);
const char *vkpresent_device_name(const VkPresent *p);

void vkpresent_fit_rect(VkPresentFit fit, u32 w, u32 h, u32 window_w, u32 window_h, VkPresentRect *out);

/* --- for tests (tests/pc_vkpresent.c) --- */

/* Faults the next matching call meets, each once: the results a driver gives, without a driver that gives them. */
#define VKPRESENT_FAULT_ACQUIRE_OLD 1u      /* the swapchain is out of date when an image is asked for */
#define VKPRESENT_FAULT_PRESENT_OLD 2u      /* ... when the picture is handed over */
#define VKPRESENT_FAULT_NO_IMAGE 4u         /* no image is free */
#define VKPRESENT_FAULT_SURFACE_LOST 8u
#define VKPRESENT_FAULT_DEVICE_LOST 16u
#define VKPRESENT_FAULT_OPEN 32u            /* vkpresent_open fails */
/* Bits 6 through 18 fail the optional filter objects in creation order (pass through framebuffer). */
#define VKPRESENT_FAULT_FSR(index) (1u << (6 + (index)))
/* FSR 2.3 and 3.1: the context, the call for one picture, and handing its commands to the card */
#define VKPRESENT_FAULT_LIVE_OPEN (1u << 19)
#define VKPRESENT_FAULT_LIVE_RUN (1u << 20)
#define VKPRESENT_FAULT_LIVE_SUBMIT (1u << 21)
void vkpresent_test_faults(u32 faults);

/* 1: presenters opened from now on also copy what they show back to memory. They wait long for the window system and the device
 * (10 and 30 s, not 20 ms and 2 s, and no less after a picture left out), so that a loaded machine loses no picture. */
void vkpresent_test_capture(int on);
/* 1: from now on the presenter says on stderr each swapchain it makes (the size asked for, the surface's, the one made), each change
 * in what asking for a picture and showing one give, and every sixtieth picture shown ("pc_game: window trace: ..."). For developers. */
void vkpresent_trace(int on);
/* From now on an image of the window is free, and a picture drawn, only after so many ns: a wait that is shorter ends as timed
 * out, at once, and a longer one goes on as always. 0, 0: no delay. */
void vkpresent_test_slow(uint64_t image_ns, uint64_t gpu_ns);
/* The window's pixels of the last vkpresent_show, RGBA; NULL when it left the picture out, before the first and without capture.
 * Waits for the GPU. */
const u8 *vkpresent_test_shown(VkPresent *p, u32 *w, u32 *h);
/* The serial (features/upscale/picture.h) of the picture shown through FSR 2.3 or 3.1, 0 when the last one was not. */
u32 vkpresent_test_live(const VkPresent *p);
/* the presenter opened last and not closed yet, and the swapchains it has made */
VkPresent *vkpresent_test_current(void);
u32 vkpresent_test_swapchains(const VkPresent *p);

#endif /* PC_GPU_VK_PRESENT_H */
