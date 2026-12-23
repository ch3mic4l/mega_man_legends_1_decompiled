/* One response per input event. Expose the raw decision separately from
 * its log so the logger cannot hide a bad result. */
#include "pace.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    PcInterpPace p = {0};
    PcPaceFrame f = {0};
    char op;
    while (scanf(" %c", &op) == 1) {
        unsigned pass, length;
        int reason;
        if (op == 'W' && scanf("%u%u%d", &pass, &length, &reason) == 3) {
            printf("%d\n", pc_pace_walk(&p, pass, length, (PcInterpReason)reason));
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
            printf("%" PRIu64 " %u %d %u %u %d %" PRIu64 " %" PRIu64 " %s",
                   f.vblank, f.pass, f.picture, f.step, f.count, f.reason, p.display, p.shown, buf);
        } else {
            return 2;
        }
    }
    p = (PcInterpPace){.vblank = UINT64_MAX};
    assert(pc_pace_walk(&p, 0, 1, PC_INTERP_FIRST) == PC_PACE_OK);
    assert(pc_pace_present(&p, &f) == PC_PACE_OVERFLOW && p.elapsed == 0);
    return ferror(stdin) || fflush(stdout) || ferror(stdout);
}
