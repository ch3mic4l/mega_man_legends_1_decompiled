#ifndef PC_UPSCALE_LIVE_H
#define PC_UPSCALE_LIVE_H

/* FSR 2.3 and 3.1 in play (docs/design-2.0/upscalers-plan.md, "Live"): what the player chose becomes the renderer's depth, motion
 * and shift, and one picture record per pass for the window (picture.h). Reads the game's state, never writes it. */

/* At the frame edge, before the scale is applied: tells the renderer whether it has to make the inputs. 1 when that changed. */
int pc_upscale_edge(void);

/* The scale to draw at for the Resolution row's `scale`: the row is the picture's quality to reach, "Upscaler quality" how much of
 * it is drawn. The scale itself without FSR 2.3 or 3.1. Never 1: the shift needs samples between the PS1's pixels. */
int pc_upscale_scale(int scale);

/* Top of every pass, after the options are in force and before "Frame rate" (which needs the lists this gives back). */
void pc_upscale_pass(unsigned vblanks);

#endif
