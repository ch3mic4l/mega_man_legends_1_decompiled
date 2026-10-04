#ifndef PC_PAD_SCRIPT_H
#define PC_PAD_SCRIPT_H

#include "common.h"
#include "hooks.h"
#include "pad.h"

#include <stddef.h>

/* Scripted pad input at game events (docs/pc-port.md, "Clock and pad", "Scripted input"): `pc_game --press MOMENT BUTTON[+BUTTON...][,HOLD]`.
 * A press is named by the game's own moment (hooks.h: `pass:P` or `cd:N+K`), never by a vblank number, so the PS1 side (redux/frame_probe.lua,
 * `MML_FRAME_PRESS`) can press at the same event. The button is down from the top of the frame loop that is the moment and up again at the top
 * HOLD passes later (the mask is set at the top, the pad core hands it to the game at the next vertical blank, as the SDL input does). HOLD
 * defaults to PC_PAD_SCRIPT_HOLD passes. Presses may overlap (the masks are ORed) and each fires once. The button reaches the game only through
 * the pad core: the caller applies the mask with pc_pad_set_mask. */

#define PC_PAD_SCRIPT_MAX 32
#define PC_PAD_SCRIPT_HOLD 6u
#define PC_PAD_SCRIPT_HOLD_MAX 1000000u

/* Adds one press: `moment` as pc_moment_parse reads it, `what` as `BUTTON[+BUTTON...][,HOLD]` (SELECT START UP RIGHT DOWN LEFT L1 L2 R1 R2
 * TRIANGLE CIRCLE CROSS SQUARE, upper case; HOLD digits, 1..PC_PAD_SCRIPT_HOLD_MAX). 0, or -1 with a message (also at the 33rd press). */
int pc_pad_script_add(const char *moment, const char *what, char *err, size_t err_size);
/* The presses added so far */
int pc_pad_script_count(void);
/* The mask of one name ("CROSS" -> PC_PAD_CROSS), 0 for an unknown one */
u16 pc_pad_button_from_name(const char *name, size_t len);

/* One top of the frame loop: fires the presses whose moment this is, releases those whose hold is over, and returns the mask now wanted.
 * *changed is 1 when it differs from the mask the previous call returned (0 before the first). A press whose moment was passed over is
 * never fired. */
u16 pc_pad_script_step(const PcPassEvent *ev, int *changed);
/* How many presses have fired / been released so far */
int pc_pad_script_fired(void);
int pc_pad_script_released(void);
/* Forgets every press */
void pc_pad_script_reset(void);

#endif /* PC_PAD_SCRIPT_H */
