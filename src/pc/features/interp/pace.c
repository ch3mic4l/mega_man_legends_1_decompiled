#include "pace.h"

#include <inttypes.h>
#include <stdio.h>

void pc_pace_reset(PcInterpPace *pace, bool picture_lost) {
    if (picture_lost) pace->available = false;
    pace->anchored = false;
}

PcPaceStatus pc_pace_walk(PcInterpPace *pace, unsigned pass, unsigned interval, PcInterpReason reason) {
    if (pace->seen && pass <= pace->pass) return PC_PACE_PASS_ORDER;
    if (pace->anchored && pass - pace->pass != 1) return PC_PACE_PASS_GAP;
    if (!interval) return PC_PACE_ZERO;
    if (pace->anchored && interval != pace->elapsed) return PC_PACE_INTERVAL;
    if ((unsigned)reason > PC_INTERP_TELEPORT) return PC_PACE_REASON;

    if (!pace->anchored && reason == PC_INTERP_OK) return PC_PACE_NO_PAIR;
    if (reason != PC_INTERP_SKIP_ENV) pace->display = pass;
    pace->pass = pass;
    pace->reason = reason;
    pace->interval = pace->anchored ? interval : 0;
    pace->seen = pace->anchored = true;
    pace->elapsed = 0;
    return PC_PACE_OK;
}

PcPaceStatus pc_pace_present(PcInterpPace *pace, PcPaceFrame *frame) {
    if (pace->vblank == UINT64_MAX) return PC_PACE_OVERFLOW;
    if (pace->anchored) pace->elapsed++;
    PcInterpReason reason = pace->anchored ? pace->reason : PC_INTERP_FIRST;
    *frame = (PcPaceFrame){++pace->vblank, pace->pass, 0, 1, reason, PC_PACE_DISPLAY};
    if (reason == PC_INTERP_OK) {
        pace->shown = (uint64_t)pace->pass + 1;
        frame->count = pace->interval;
        if (pace->elapsed < pace->interval) {
            frame->step = (unsigned)pace->elapsed;
            frame->picture = PC_PACE_BLEND;
        } else {
            frame->step = frame->count;
            frame->picture = PC_PACE_FULL;
        }
    } else if (pace->available && (!pace->anchored || reason == PC_INTERP_SKIP_ENV ||
                                   pace->display < pace->shown)) {
        frame->picture = PC_PACE_HOLD;
    } else {
        pace->shown = pace->display;
    }
    pace->available = true;
    return PC_PACE_OK;
}

int pc_pace_log(char *out, size_t size, const PcPaceFrame *frame) {
    const char *shown = frame->picture == PC_PACE_DISPLAY ? "display" :
                        frame->picture == PC_PACE_HOLD ? "hold" :
                        frame->picture == PC_PACE_BLEND ? "blend" : "full";
    return snprintf(out, size, "vblank=%" PRIu64 " pass=%u shown=%s t=%u/%u reason=%s\n",
                    frame->vblank, frame->pass, shown, frame->step, frame->count,
                    pc_interp_reason(frame->reason));
}
