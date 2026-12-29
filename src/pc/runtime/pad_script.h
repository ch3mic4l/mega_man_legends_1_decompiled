#ifndef PC_PAD_SCRIPT_H
#define PC_PAD_SCRIPT_H

#include "common.h"
#include "hooks.h"
#include "pad.h"

#include <stddef.h>

/* Scripted pad input at game events (docs/pc-port/clock-and-pad.md, "Clock and pad", "Scripted input"):
 * `pc_game --press MOMENT BUTTON[+BUTTON...][,HOLD]`. A press is named by the game's own moment (hooks.h: `pass:P` or `cd:N+K`), never by
 * a vblank number, so the PS1 side (redux/frame_probe.lua, `MML_FRAME_PRESS`) can press at the same event. The button is down from the
 * top of the frame loop that is the moment and up again at the top HOLD passes later (the mask is set at the top, the pad core hands it
 * to the game at the next vertical blank, as the SDL input does). HOLD defaults to PC_PAD_SCRIPT_HOLD passes. Presses may overlap (the
 * masks are ORed) and each fires once. The button reaches the game only through the pad core: the caller applies the mask with
 * pc_pad_set_mask. The presses of `--press` and of a `--press-file` are numbered in the order they were added (the order of the arguments). */

/* The most presses one run takes (the heap grows as they are added): the bound of tools/pc/pressscript.py's MAX_PRESSES. A long human route is a
 * few hundred, a Jev run one per query. */
#define PC_PAD_SCRIPT_MAX 200000
#define PC_PAD_SCRIPT_HOLD 6u
#define PC_PAD_SCRIPT_HOLD_MAX 1000000u

/* Adds one press: `moment` as pc_moment_parse reads it, `what` as `BUTTON[+BUTTON...][,HOLD]` (SELECT START UP RIGHT DOWN LEFT L1 L2 R1 R2
 * TRIANGLE CIRCLE CROSS SQUARE, upper case; HOLD digits, 1..PC_PAD_SCRIPT_HOLD_MAX). 0, or -1 with a message (also at the 33rd press). */
int pc_pad_script_add(const char *moment, const char *what, char *err, size_t err_size);
/* Adds every press of a press script file (`--press-file FILE`, the text of tools/pc/pressscript.py): one `MOMENT BUTTON[+BUTTON...][,HOLD]` per line
 * (two words, a space or tab between them), `#` starts a comment, blank lines are skipped; each line goes through pc_pad_script_add, so the grammar
 * and the rendering are those of `--press`. A line may be at most 1,022 characters. Returns how many presses were added, or -1 with a message that
 * names the file and the line, and then none of this file's presses is kept. */
int pc_pad_script_add_file(const char *path, char *err, size_t err_size);
/* Adds a press at `pass:PASS` from a mask (the live player of tools/pc/jev_play.py: an action received at the top of pass PASS is a press of that
 * pass, which the same top's pc_pad_script_step fires); `hold` as in pc_pad_script_add. 0, or -1 with a message (the bound, a zero mask or hold). */
int pc_pad_script_add_pass(u32 pass, u16 mask, u32 hold, char *err, size_t err_size);
/* The presses added so far */
int pc_pad_script_count(void);
/* One press that fired or was released at the last step, for the program's per-event lines (the observations the Redux comparison checks):
 * `index` is the press's 1-based number in the order of --press, `mask` its buttons, `hold` its hold in passes. `moment` (`pass:P` or
 * `cd:N+K`) and `buttons` (`BUTTON[+BUTTON...]` in the order of the list above, each once, no hold) are rendered from the parsed press, not
 * kept from the text given, so no length of a chord is refused: all 14 buttons are 72 characters, PC_PAD_SCRIPT_BUTTONS_TEXT holds them. */
#define PC_PAD_SCRIPT_BUTTONS_TEXT 80
#define PC_PAD_SCRIPT_MOMENT_TEXT 32
typedef struct {
    int index;
    int released;           /* 0 = went down at this top, 1 = came up at this top */
    u16 mask;
    u32 hold;
    char moment[PC_PAD_SCRIPT_MOMENT_TEXT];
    char buttons[PC_PAD_SCRIPT_BUTTONS_TEXT];
} PcPadScriptEvent;

/* The mask of one name ("CROSS" -> PC_PAD_CROSS), 0 for an unknown one */
u16 pc_pad_button_from_name(const char *name, size_t len);

/* One top of the frame loop: fires the presses whose moment this is, releases those whose hold is over, and returns the mask now wanted.
 * *changed is 1 when it differs from the mask the previous call returned (0 before the first). A press whose moment was passed over is
 * never fired. */
u16 pc_pad_script_step(const PcPassEvent *ev, int *changed);
/* The events of the last pc_pad_script_step call, in press order (at most one per press, as a hold is at least 1 pass). Returns how many
 * were copied to `out` (room for `cap`). */
int pc_pad_script_events(PcPadScriptEvent *out, int cap);
/* The same events one at a time (no bound on how many presses a top fires): the count of the last step, and event `i` (0-based) of it. */
int pc_pad_script_event_count(void);
const PcPadScriptEvent *pc_pad_script_event(int i);
/* How many presses have fired / been released so far */
int pc_pad_script_fired(void);
int pc_pad_script_released(void);
/* Forgets every press */
void pc_pad_script_reset(void);

#endif /* PC_PAD_SCRIPT_H */
