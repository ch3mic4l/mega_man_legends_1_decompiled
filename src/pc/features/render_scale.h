#ifndef PC_FEATURES_RENDER_SCALE_H
#define PC_FEATURES_RENDER_SCALE_H

#include "common.h"

/* The Vulkan renderer's scale in play (docs/design-2.0/scale-play.md; docs/design-2.0/options-menu.md, the row
 * `graphics.resolution`): the 3D scene drawn 1 to 8 times as large in each direction and shown at that size. Scale 1, and
 * any scale with the original renderer, is the game exactly as it was.
 *
 * The player chooses it in the row "Resolution"; a change shows at the next frame. `display` is the smallest whole scale at least as large as
 * the picture in the window, at most 8, and follows the window. Command-line switches:
 *     --scale N             with the Vulkan renderer: the scale of this run, whatever the row says (and, as ever, the window's first size)
 *     --scale-at VBLANK:N   another scale from that vblank on (up to 32 of them; what the option's apply function does)
 *     --dump-shown          with --window: each `--dump-frame V FILE` writes the window as shown at vblank V (the picture
 *                           the player sees, overlay included, at the window's size) as a binary PPM instead of the PNG
 *                           and the pad is the press script's (--press, --press-file), not the window's keys
 *     --unpaced             with --window --dump-shown (refused without them): the window does not wait for the next 1/60 s, so
 *                           a test run takes as long as its drawing; the game's memory and sound follow virtual time
 *                           and stay the same on every pass
 *     --trace-passes        one line on stdout at the top of every pass of the frame loop, `pc_game: pass P ram=HASH scale=N`:
 *                           a hash of the whole of the game's RAM, for runs that must not differ in what the game computes
 *                           (tools/pc/scale_play.py; any renderer)
 * Everything else reads the choice through pc_render_scale_option(). */

#define PC_RENDER_SCALE_MAX 8

/* The scale asked for, 1..8: the command line's, else the option's. The one place the option state is read. */
int pc_render_scale_option(void);

/* Before the options come into force: joins the row to the scale and to its line of help. */
void pc_render_scale_install(void);

/* Before pc_render_scale_frame: the size the picture has in the window now (pc_video_picture_size), for `display`. 0 x 0 (minimised)
 * changes nothing. */
void pc_render_scale_window(u32 w, u32 h);

/* The option's apply function: the scale to use from the next frame edge on (pc_render_scale_frame). Out of range: ignored. */
void pc_render_scale_set(int scale);
/* The same, one step up (+1) or down (-1) from the scale in force: the developer keys. */
void pc_render_scale_step(int delta);

/* The scale the picture is drawn at now: 1 unless the Vulkan renderer draws. */
int pc_render_scale_now(void);

/* Reads the switches above: `--scale-at` and `--dump-shown` are taken out of the argument list, `--scale N` is read and left
 * for the window. A bad value: one line and exit status 2. Called by pc_renderer_opt_args before it starts the renderer. */
void pc_render_scale_args(int *argc, char **argv);

/* After the renderer's start: gives it the chosen scale. One line on stderr when the scale is above 1,
 *     pc_game: scale N
 * and, when the graphics device has no room for it, instead
 *     pc_game: scale N does not fit this graphics device; using scale M
 * With `--renderer shadow` the scale stays 1 and one line says that `--scale` then sets the window's size only. */
void pc_render_scale_start(void);

/* 1 when `--scale` means something without a window: the Vulkan renderer was chosen. */
int pc_render_scale_headless(void);

/* The frame edge, once per counted vblank before anything reads the picture: a change asked for (pc_render_scale_set, or a
 * `--scale-at` whose vblank has come) is made here, with the lines of pc_render_scale_start. */
void pc_render_scale_frame(u32 vblank);

/* 1 while the Vulkan renderer draws: the window then takes the game's picture from the graphics device (video.h). */
int pc_render_scale_direct(void);

/* After a picture of the game went to the window: `direct` is pc_video_direct's answer. While the scale is above 1 and the
 * window could not take the picture from the graphics device, it shows the original size; one line says so, once. */
void pc_render_scale_shown(u32 direct);
/* The first game picture settles which device the window uses, even on SDL fallback. */
int pc_render_scale_has_picture(void);

/* The top of a pass of the frame loop: the `--trace-passes` line. */
void pc_render_scale_pass(u32 pass);

/* 1 with --dump-shown */
int pc_render_scale_dump_shown(void);

/* 1 with --unpaced: the test window presents without waiting (video.h, `pace`). */
int pc_render_scale_unpaced(void);

#endif /* PC_FEATURES_RENDER_SCALE_H */
