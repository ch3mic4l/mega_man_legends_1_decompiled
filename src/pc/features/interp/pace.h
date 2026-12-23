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
 * fallback D      DD     DDD    DDDD   DDDDD
 * reset or skip-env   HOLD if available, otherwise D (current display)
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
 * loss and missed walks reset with picture_lost=false. A renderer switch
 * sets picture_lost=true. Only the first present without that target can
 * step back, by at most one pass, to the display area. It becomes the new
 * target immediately. A second reset without loss cannot undo this.
 *
 * Until a walk arrives, and throughout a skip-env walk, HOLD keeps the
 * last shown picture (including a fractional blend). With no target yet,
 * DISPLAY seeds it. HOLD uses 0/1 and the latest walk ID for logging,
 * not a new sample. Before any walk the ID is 0 and the reason FIRST.
 * The display starts at the initial background and advances to N-1 on
 * a flip. For pacing, skip-env means this walk omitted PutDispEnv, even
 * when FIRST or a higher priority flag masks it in pair eligibility.
 * A rejection solely for the previous skip uses FIRST on a current flip.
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
    /* Pass + 1, with zero for the background. A blend touches its newer pass. */
    uint64_t display, shown;
    bool anchored, seen, available;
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
PcPaceStatus pc_pace_walk(PcInterpPace *pace, unsigned pass, unsigned interval, PcInterpReason reason);
PcPaceStatus pc_pace_present(PcInterpPace *pace, PcPaceFrame *frame);
/* snprintf semantics. Pass only a successful present's frame. */
int pc_pace_log(char *out, size_t size, const PcPaceFrame *frame);

#endif
