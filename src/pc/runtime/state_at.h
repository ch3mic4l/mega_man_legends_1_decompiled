#ifndef PC_STATE_AT_H
#define PC_STATE_AT_H

#include "common.h"
#include "hooks.h"

#include <stddef.h>

/* `pc_game --state-at MOMENT STATE SUB` (docs/pc-card-t9.md, "T9k" design note and "T9l"): at a game moment (hooks.h: `pass:P` or `cd:N+K`) the
 * program writes the state byte and the sub byte of the game record `D_800C1B10` (byte 0 and byte 1: the index of the main loop's handler
 * table and its sub-state) and, for the card screens' state only (PC_STATE_AT_SCREEN_STATE, 6), zeroes the screen record `Card_screen_work`
 * (PC_STATE_AT_SCREEN_BYTES). Nothing else is touched. It is a harness like `--save-at` (which sets `Game_stage`): the game's own code does the
 * rest, so a later `--press` walks the screen. The program passes the two records; this file does the parsing and the writes so that a test can
 * run them on scratch buffers. */

#define PC_STATE_AT_SCREEN_STATE 6
#define PC_STATE_AT_SCREEN_BYTES 0x14

typedef struct {
    PcMoment moment;
    u8 state;
    u8 sub;
} PcStateAt;

/* Parses the three words: MOMENT as pc_moment_parse reads it; STATE and SUB are digits only (no sign, no blank, no suffix), 0..255. 0 and *out,
 * or -1 and a message in err (*out is not touched then). */
int pc_state_at_parse(const char *moment, const char *state, const char *sub, PcStateAt *out, char *err, size_t err_size);

/* Writes game[0] = state and game[1] = sub, and zeroes screen[0 .. PC_STATE_AT_SCREEN_BYTES) when the state is PC_STATE_AT_SCREEN_STATE.
 * Returns 1 when the screen record was zeroed, else 0. Every other byte of both records is left as it is. */
int pc_state_at_apply(const PcStateAt *at, u8 *game, u8 *screen);

#endif /* PC_STATE_AT_H */
