#ifndef PC_INTERP_FRAME_RATE_H
#define PC_INTERP_FRAME_RATE_H

#include "../../gpu/display.h"
#include "../overlay/overlay.h"

#include <stdbool.h>
#include <stdio.h>

/* The row `graphics.frame_rate`: 30 FPS (original) or 60 FPS (docs/design-2.0/interpolation.md, N5 and N6). The game's logic
 * runs 30 times a second at either; at 60 the window also shows pictures in between, drawn from the same ordering tables with
 * moved corners. Off: nothing is recorded, drawn or chosen here. show.h decides, between.h draws, this file joins them to the
 * game's frame loop, the renderer and the window.
 *
 *     --pace-log FILE          one line for every vblank the window showed and one for every pass drawn (docs/commands/pc.md)
 *     --frame-rate-at PASS:N   the row set to N (30 or 60) at the top of that pass, as the player's choice on the page does */

/* The option state, read here; steady_models.c asks the option itself, to leave the text layers out at 60. */
bool pc_frame_rate_60(void);

/* Before boot: follow the owners of the game's records, hook the walk, say why the row is greyed. */
void pc_frame_rate_install(void);
void pc_frame_rate_log(FILE *log);
/* Ends the log. One that could not be written whole says so and ends the program with status 1. */
void pc_frame_rate_close(void);
/* "PASS:30" or "PASS:60"; false when it is neither, not after the one before, or the 65th */
bool pc_frame_rate_add_change(const char *text);
bool pc_frame_rate_changes(void);

/* --frame-rate-at's changes that are due; pc_frame_rate_pass does it too. Earlier for who must hear of them first (FSR 2.3 and 3.1). */
void pc_frame_rate_plan(unsigned pass);
/* The top of a pass of the frame loop. The option is applied here. */
void pc_frame_rate_pass(unsigned pass, unsigned vblanks);

/* The window's side, once per vblank, in this order: what kind of window it is (on_vulkan; a run without one says true),
 * then either missed (nothing shown) or present and, when it is on the screen, shown. `present` turns `area` to where the
 * picture lies and answers the step of an in-between picture, or 0; `covered`: the window shows a text of ours in place of the
 * display (the start-up's "Loading..."), so nothing is chosen. `rgba` (with --dump-shown): the window's pixels. */
void pc_frame_rate_window(bool on_vulkan);
void pc_frame_rate_missed(unsigned vblank);
unsigned pc_frame_rate_present(unsigned vblank, PcDisplayArea *area, int covered);
void pc_frame_rate_shown(unsigned step, const unsigned char *rgba, unsigned w, unsigned h);

/* The crosshair of the picture chosen last, when that is not the game's own display: 1 with `out` made (empty: no mark). */
int pc_frame_rate_sight(PcOverlay *out);

#endif
