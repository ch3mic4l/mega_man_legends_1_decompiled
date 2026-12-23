#ifndef PC_INTERP_PACE_H
#define PC_INTERP_PACE_H

#include "eligible.h"

/*
 * After walk N at V, read each cell left to right from V+1 through
 * the present immediately BEFORE the next walk. Row p is the previous
 * interval, column q the actual next interval. Digit d means d/p of
 * N-1 to N, N means N itself (p/p), D means display (N-1, 0/1).
 *
 * p / q    1      2      3      4      5
 * 1        N      NN     NNN    NNNN   NNNNN
 * 2        1      1N     1NN    1NNN   1NNNN
 * 3        1      12     12N    12NN   12NNN
 * 4        1      12     123    123N   123NN
 * 5        1      12     123    1234   1234N
 * non-OK   D      DD     DDD    DDDD   DDDDD
 * reset    no walk until reanchored (present refused)
 *
 * Chosen here
 * Trust the supplied pair verdict. Rows 1 and 5 exercise OK timing
 * in isolation. Today's evaluator rejects those intervals (D row).
 * Drop the unshown suffix on early replacement. Hold N on a late
 * walk. No spare refresh can fit the suffix and no future endpoint
 * is available to replace a hold. On OK to display, N is repeated
 * if reached, otherwise the flip completes N after skipping any
 * remaining interior steps. Display to OK drops the previous full
 * endpoint and begins motion from it immediately, avoiding a stall.
 * In either mode the last position is at most N and the next is
 * at least N. Reset discards pending steps but keeps the pass floor.
 * Pause, focus loss, skipped walks and renderer changes all reset.
 * Resume with the next increasing walk and a positive anchor interval.
 * The caller supplies FIRST if it lacks a valid pair.
 */

typedef enum {
    PC_PACE_OK, PC_PACE_NO_WALK, PC_PACE_PASS_ORDER, PC_PACE_ZERO,
    PC_PACE_INTERVAL, PC_PACE_REASON, PC_PACE_OVERFLOW
} PcPaceStatus;

typedef enum { PC_PACE_DISPLAY, PC_PACE_BLEND, PC_PACE_FULL } PcPacePicture;

/* Zero initialize once per timeline. Only the functions below mutate it. */
typedef struct {
    uint64_t vblank, elapsed;
    unsigned pass, interval;
    PcInterpReason reason;
    bool anchored, seen;
} PcInterpPace;

typedef struct {
    uint64_t vblank;
    unsigned pass, step, count;
    PcInterpReason reason;
    PcPacePicture picture;
} PcPaceFrame;

/* Pass IDs increase across resets too. First walk after reset establishes
 * the interval baseline. Refused events leave state and output unchanged.
 * Vblank IDs count successful presents from 1, including across resets. */
void pc_pace_reset(PcInterpPace *pace);
PcPaceStatus pc_pace_walk(PcInterpPace *pace, unsigned pass, unsigned interval, PcInterpReason reason);
PcPaceStatus pc_pace_present(PcInterpPace *pace, PcPaceFrame *frame);
/* snprintf semantics. Pass only a successful present's frame. */
int pc_pace_log(char *out, size_t size, const PcPaceFrame *frame);

#endif
