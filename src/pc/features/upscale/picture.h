#ifndef PC_UPSCALE_PICTURE_H
#define PC_UPSCALE_PICTURE_H

/* What the game's side of FSR 2.3 and 3.1 (live.h) and the window's (src/pc/gpu/vk/present.c) tell each other. No game data
 * and no Vulkan here. One thread. */
#include "common.h"
#include "upscale.h"

/* One picture of the game. It is begun at the top of a pass and shown a pass later, while the next one is being drawn. */
typedef struct {
    int version;            /* UpscaleVersion, or -1: draw nothing of it through FSR */
    u32 serial;             /* one more for every picture begun, never 0 */
    u32 generation;         /* gpu_vk_generation it is drawn on */
    UpscaleSize size;
    UpscaleFrame frame;     /* shift, reset, time and lens; the images are the window's to fill in */
} PcUpscalePicture;

/* The version the player has in force, or -1. The window's side lets go of everything at -1. */
void pc_upscale_want(int version);
int pc_upscale_wanted(void);

/* The picture drawn next goes to display page 0 or 1. `clears` is gpu_vk_page_clears of that page now: until the game clears the
 * page it still holds the picture before, and that is what pc_upscale_shown answers for it. NULL when there is none. */
void pc_upscale_begun(int page, const PcUpscalePicture *picture, u32 clears);
const PcUpscalePicture *pc_upscale_shown(int page, u32 clears);
void pc_upscale_forget(void);

/* Every picture shown: the size of the 3D picture in the window and the largest image the card makes. pc_upscale_output gives
 * the size to upscale to: a window that is being resized keeps the size it had until it has stood still. 0 before the first. */
#define PC_UPSCALE_STEADY 10
void pc_upscale_window(u32 w, u32 h, u32 limit);
int pc_upscale_output(u32 drawn_w, u32 drawn_h, UpscaleSize *out);

/* 1 when the picture shown last went through FSR. While it does not, the next ones are drawn without a shift. */
void pc_upscale_went(int through);
int pc_upscale_through(void);

/* The card or the library failed: one line in the log. The reason stays until pc_upscale_retry. */
void pc_upscale_fail(const char *why);
const char *pc_upscale_failure(void);
void pc_upscale_retry(void);

#endif
