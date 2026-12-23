/* One response per input event. Expose the raw decision separately from
 * its log so the logger cannot hide a bad result. */
#include "pace.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* game.c:168-181,263-266. The buffer index toggles even when the
 * drawing and display environments stay put. Positions in half passes. */
typedef struct {
    PcInterpPace pace;
    int pass, draw, buffers[2], position, interval;
    bool anchored;
} Probe;

static unsigned words(Probe state, int remaining) {
    if (!remaining) return 0;
    unsigned presents = 0;
    for (int action = 0; action < 9; ++action) {
        Probe s = state;
        bool loss = action == 4 || action == 5 || action == 7;
        int count = action < 6 ? 1 + action % 2 : 1;
        if (action < 6) {
            bool flip = action < 4;
            PcInterpReason reason = action < 2 ? PC_INTERP_OK :
                                    flip ? PC_INTERP_FIRST : PC_INTERP_SKIP_ENV;
            PcPaceStatus rc = pc_pace_walk(&s.pace, s.pass, s.interval, reason, flip);
            if (!s.anchored && reason == PC_INTERP_OK) {
                assert(rc == PC_PACE_NO_PAIR);
                rc = pc_pace_walk(&s.pace, s.pass, s.interval, PC_INTERP_FIRST, true);
            }
            assert(rc == PC_PACE_OK);
            s.anchored = flip;
            if (flip) s.draw = s.pass % 2;
            s.buffers[s.draw] = s.pass++;
        } else {
            pc_pace_reset(&s.pace, loss);
            s.anchored = false;
            if (action == 8) { /* unreported flip */
                s.draw = s.pass % 2;
                s.buffers[s.draw] = s.pass++;
            }
        }
        s.interval = count;
        for (int i = 0; i < count; ++i) {
            PcPaceFrame f;
            assert(pc_pace_present(&s.pace, &f) == PC_PACE_OK);
            int pos = s.position;
            if (f.picture == PC_PACE_DISPLAY) pos = 2 * s.buffers[1 - s.draw];
            else if (f.picture != PC_PACE_HOLD)
                pos = 2 * ((int)f.pass - 1) + 2 * f.step / f.count;
            /* The picture never goes back a pass between losses. */
            assert(loss || pos >= s.position);
            s.position = pos;
            loss = false;
            ++presents;
        }
        presents += words(s, remaining - 1);
    }
    return presents;
}

int main(void) {
    PcInterpPace p = {0};
    PcPaceFrame f = {0};
    char op;
    while (scanf(" %c", &op) == 1) {
        unsigned pass, length;
        int reason, flipped;
        if (op == 'W' && scanf("%u%u%d%d", &pass, &length, &reason, &flipped) == 4 &&
            (flipped == 0 || flipped == 1)) {
            printf("%d\n", pc_pace_walk(&p, pass, length, (PcInterpReason)reason, flipped));
        } else if (op == 'X') {
            Probe start = {.buffers = {-1, -1}, .position = -2, .interval = 1};
            unsigned total = 0;
            for (int depth = 1; depth <= 6; ++depth) total += words(start, depth);
            printf("%u\n", total);
        } else if (op == 'R' || op == 'L') {
            pc_pace_reset(&p, op == 'L');
            puts("reset");
        } else if (op == 'V') {
            PcPaceFrame before = f;
            PcPaceStatus rc = pc_pace_present(&p, &f);
            if (rc != PC_PACE_OK) {
                assert(f.pass == before.pass && f.vblank == before.vblank && f.step == before.step &&
                       f.count == before.count && f.picture == before.picture && f.reason == before.reason);
                printf("%d\n", rc);
                continue;
            }
            char buf[160], small[5];
            int n = pc_pace_log(buf, sizeof(buf), &f);
            assert(n > 0 && (size_t)n < sizeof(buf) && (size_t)n == strlen(buf));
            assert(pc_pace_log(small, sizeof(small), &f) == n && !strcmp(small, "vbla"));
            printf("%" PRIu64 " %u %d %u %u %d %s",
                   f.vblank, f.pass, f.picture, f.step, f.count, f.reason, buf);
        } else {
            return 2;
        }
    }
    p = (PcInterpPace){.vblank = UINT64_MAX};
    assert(pc_pace_walk(&p, 0, 1, PC_INTERP_FIRST, true) == PC_PACE_OK);
    assert(pc_pace_present(&p, &f) == PC_PACE_OVERFLOW && p.elapsed == 0);
    return ferror(stdin) || fflush(stdout) || ferror(stdout);
}
