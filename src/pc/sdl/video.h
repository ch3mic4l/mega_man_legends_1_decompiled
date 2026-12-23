#ifndef PC_VIDEO_H
#define PC_VIDEO_H

#include "common.h"
#include "ps1ptr.h"
#include "../features/overlay/overlay.h"
#include "../game/user_config.h"

#include <stddef.h>
#include <stdint.h>

/* The SDL3 window of the native port (docs/pc-port.md, "Video"): a streaming texture showing one RGB picture, and the event pump that
 * feeds the keyboard and gamepad to the pad core (pad_sdl.h) and notices that the window was closed. No SDL type in this header: the
 * program that does not open a window never links SDL's video. Opening it (SDL_Init with video and gamepad) is the only place the
 * port starts SDL's video; a headless run never calls it. */

typedef struct PcVideo PcVideo;

uint64_t pc_video_ticks_ms(void);

/* Opt-in measurements; present_ns is sampled immediately after SDL_RenderPresent; draw_ns excludes the pacing wait. */
typedef struct {
    uint64_t present_ns, draw_ns, wait_ns;
    u32 reanchors;
} PcVideoTiming;
NATIVE_ONLY(PcVideoTiming);
void pc_video_measure(PcVideo *v);
PcVideoTiming pc_video_timing(const PcVideo *v);

/* Opens the window (`scale` times the PS1's 320x240 as its first size, 1..8; resizable, the picture letterboxed with nearest-neighbour
 * scaling) and the pad input. `pace`: pc_video_present uses absolute 60 Hz deadlines (the PS1's frame rate:
 * a real-time window) and a 15 ms estimated completion gap. A present that completes over two fields after its
 * deadline re-anchors the schedule one field from completion (counted); 0 for unpaced tests.
 * The developer switch MML_VK_PRESENT=1 (environment) shows the picture through Vulkan instead of SDL's renderer in a build made with
 * MML_VK=1 (video_vk.h); when Vulkan cannot start or stops later, one line on stderr says why and SDL's renderer goes on
 * (PcVideoTiming's present_ns is then sampled after the Vulkan present).
 * NULL with a message in err (SDL's own) when SDL, the window or the renderer cannot start. */
PcVideo *pc_video_open(int scale, int pace, char *err, size_t err_size);
PcVideo *pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t err_size);
/* Desktop fullscreen; 0, or -1 with SDL's error. F11 toggles this at run time. */
int pc_video_set_fullscreen(PcVideo *v, int fullscreen, char *err, size_t err_size);
int pc_video_fullscreen(const PcVideo *v);
/* How the picture fills the window and how it is enlarged, from the next picture on. */
void pc_video_set_picture(PcVideo *v, PcUserFit fit, PcUserFilter filter);
/* SDL-free binding interface for the game launcher; bit is a PC_PAD_* mask or PC_INPUT_OK_BIT. Before opening the window. */
int pc_video_bind(int gamepad, u32 bit, const char *name);

/* Handles the pending events: keyboard and gamepad to the pad core, a click on the window's close button, SDL_EVENT_QUIT or the Escape
 * key to the quit flag. Returns 1 once a quit was asked for (and from then on), else 0. */
int pc_video_pump(PcVideo *v);

/* Shows the picture rgb[w * h * 3] (R, G, B per pixel, row-major; 1..PC_DISPLAY_MAX of each): uploads it, draws it letterboxed, presents it
 * after, with `pace`, waiting for the later of the absolute deadline and the previous completion plus 15 ms minus
 * the shortest of up to eight recent present times (capped at 15 ms).
 * A size that differs from the last one makes a new texture.
 * 0, or -1 with a message. */
int pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size);

/* The list every later present draws over the picture (overlay.h), read at each present and owned by the caller; NULL (the default) or an
 * empty list draws nothing. pc_video_last stays the game's picture alone. */
void pc_video_set_overlay(PcVideo *v, const PcOverlay *overlay);

/* While on, a present neither waits for its deadline nor counts against the 60 Hz schedule, which starts anew when this goes off, and a
 * present less than a 30th of a second after the last one shows nothing (0 all the same). For Skip cutscene (features/skip/). */
void pc_video_set_unpaced(PcVideo *v, int on);

/* D9 S17's measured-run hook (pc_game --test-late): delays the next present by ns, then re-anchors the 60 Hz schedule
 * after it (counted in reanchors); the delay is not paid back. No effect when the window is not paced. */
void pc_video_set_late(PcVideo *v, uint64_t ns);

/* The last picture handed to pc_video_present (the bytes that were uploaded), for the tests; NULL before the first. */
const u8 *pc_video_last(const PcVideo *v, u32 *w, u32 *h);

/* The frames presented so far */
u32 pc_video_presented(const PcVideo *v);

/* Closes the window and the pad input and stops SDL. NULL is fine. */
void pc_video_close(PcVideo *v);

#endif /* PC_VIDEO_H */
