#ifndef PC_SUPPORT_AT_H
#define PC_SUPPORT_AT_H

#include "common.h"
#include "hooks.h"

#include <stddef.h>

/* `pc_game --support-at MOMENT` (docs/pc-card-paths.md, "T9q"): the stage objects' request for the SUPPORT screen. Nine overlay functions store the byte 1
 * in the request byte of the game record `D_800C1B10` (byte PC_SUPPORT_AT_REQUEST, `D_800C1B91`), and the game's own state-3 handler maps it to state 5
 * (T9p). At the moment (hooks.h: `pass:P` or `cd:N+K`) this harness writes that one byte, and only while the state byte is the in-game state
 * (PC_SUPPORT_AT_STATE, 3): in any other state it writes nothing and says so (the program then ends with a setup error, exit 2). The game does the
 * rest, so a later `--press` walks the SUPPORT screen and the card screens it opens. The program passes the game record; this file does the parsing
 * and the write so that a test can run them on a scratch buffer. Unlike `--state-at` it never writes the state byte, so the state-3 handler's own map
 * (and its clearing of the byte) stays under test. */

#define PC_SUPPORT_AT_STATE 3
#define PC_SUPPORT_AT_REQUEST 0x81
#define PC_SUPPORT_AT_VALUE 1

typedef struct {
    PcMoment moment;
} PcSupportAt;

/* Parses the moment as pc_moment_parse reads it. 0 and *out, or -1 and a message in err (*out is not touched then). */
int pc_support_at_parse(const char *moment, PcSupportAt *out, char *err, size_t err_size);

/* In state PC_SUPPORT_AT_STATE: game[PC_SUPPORT_AT_REQUEST] = PC_SUPPORT_AT_VALUE, nothing else written, returns 0. In any other state: nothing is
 * written, returns -1 and a message naming the state in err. */
int pc_support_at_apply(u8 *game, char *err, size_t err_size);

#endif /* PC_SUPPORT_AT_H */
