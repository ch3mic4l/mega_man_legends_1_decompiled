#ifndef PC_FEATURES_SMOOTH_EDGES_H
#define PC_FEATURES_SMOOTH_EDGES_H

#include "common.h"

/* "Smooth edges" (docs/design-2.0/smooth-edges.md; the row `graphics.smooth_edges` of the option table): with the Vulkan
 * renderer the scene is drawn PC_SMOOTH_EDGES_K times larger than the chosen scale and the window's presenter shrinks it to
 * that scale (src/pc/gpu/vk/present.c, picture_filters). Off, the default, is the picture without it.
 *
 * The row is live whenever the Renderer row reads High resolution, and greyed with the reason otherwise; two developer switches
 * make the choice without it:
 *     --smooth-edges                on from the start
 *     --smooth-edges-at VBLANK:0|1  off or on from that vblank on, up to 32 times: what the row's change handler does */

#define PC_SMOOTH_EDGES_K 2

/* The option's state, 1 on: the one place it is read. */
int pc_smooth_edges_option(void);

/* How many times larger than `scale` the scene is to be drawn: PC_SMOOTH_EDGES_K, or 1 with the option off or where the
 * renderer's largest scale leaves no room (pc_smooth_edges_reason). */
u32 pc_smooth_edges_factor(int scale);

/* Why the option cannot work at `scale`, as shown to the player; NULL when it can. */
const char *pc_smooth_edges_reason(int scale);

/* Takes the switches above out of the argument list. A bad value: one line and exit status 2. */
void pc_smooth_edges_args(int *argc, char **argv);

/* The frame edge: 1 when the option changed since the last call. */
int pc_smooth_edges_frame(u32 vblank);

/* What came of it, one line on stderr when that is another answer than the last one: `factor` is the renderer's own
 * (gpu_select_shrink), `when` a text to end the line with. */
void pc_smooth_edges_tell(int scale, u32 factor, const char *when);

/* The game starts on the original renderer: one line if the option was switched on. */
void pc_smooth_edges_unused(void);

#endif /* PC_FEATURES_SMOOTH_EDGES_H */
