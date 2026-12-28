#ifndef PC_INTERP_PACE_H
#define PC_INTERP_PACE_H

#include "eligible.h"

/*
 * After walk N at V, read each cell left to right from V+1 through
 * the present immediately BEFORE the next walk. Row p is the previous
 * interval, column q the actual next interval. Digit d means d/p of
 * N-1 to N, N means N itself (p/p), D means the current display (0/1).
 *
 * p / q    1      2      3      4      5
 * 1        N      NN     NNN    NNNN   NNNNN
 * 2        1      1N     1NN    1NNN   1NNNN
 * 3        1      12     12N    12NN   12NNN
 * 4        1      12     123    123N   123NN
 * 5        1      12     123    1234   1234N
 * fallback D      DD     DDD    DDDD   DDDDD
 * reset    HOLD if available, otherwise D
 * no flip  D until a flipped display walk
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
 * Reset cancels pending steps and preserves the pass floor. Pause, focus
 * loss and missed walks with a confirmed flip preserve the picture. A missed
 * walk that did not flip, or may not have, resets with picture_lost=true. HOLD preserves the
 * last available picture, including a blend, with 0/1 and the latest ID.
 * A renderer switch loses the target. DISPLAY seeds a new one.
 *
 * The picture never goes back a pass between losses. A renderer switch or
 * a pass without a flip starts the order again. Supply flipped from the
 * actual PutDispEnv call, independently of the pair reason. A walk without
 * a flip loses the picture even if another reason masks skip-env. Present
 * the current display with FIRST until a flipped display walk anchors
 * timing again. A flipped skip-env can itself be that walk. Before any
 * walk the ID is 0 and the reason FIRST.
 *
 * Start or resume with FIRST or another display reason and a positive
 * interval. OK without a measured predecessor gives PC_PACE_NO_PAIR.
 * The anchor interval never drives t. Count presents to the next walk.
 * While anchored an increasing jump gives PC_PACE_PASS_GAP, so reset
 * before reporting a gap. Repeated and decreasing IDs remain invalid.
 */

typedef enum {
    PC_PACE_OK, PC_PACE_NO_PAIR, PC_PACE_PASS_ORDER, PC_PACE_ZERO,
    PC_PACE_INTERVAL, PC_PACE_REASON, PC_PACE_OVERFLOW, PC_PACE_PASS_GAP
} PcPaceStatus;

typedef enum { PC_PACE_DISPLAY, PC_PACE_BLEND, PC_PACE_FULL, PC_PACE_HOLD } PcPacePicture;

/* Zero initialize once per timeline. Only the functions below mutate it. */
typedef struct {
    uint64_t vblank, elapsed;
    unsigned pass, interval;
    PcInterpReason reason;
    bool anchored, seen, available, unflipped;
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
void pc_pace_reset(PcInterpPace *pace, bool picture_lost);
PcPaceStatus pc_pace_walk(PcInterpPace *pace, unsigned pass, unsigned interval, PcInterpReason reason, bool flipped);
PcPaceStatus pc_pace_present(PcInterpPace *pace, PcPaceFrame *frame);
/* snprintf semantics. Pass only a successful present's frame. */
int pc_pace_log(char *out, size_t size, const PcPaceFrame *frame);

#endif
