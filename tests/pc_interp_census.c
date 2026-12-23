/* Compiled only into the N7 copy of the history probe. */
#include "../features/interp/history.h"
#include <stdio.h>
#include <stdlib.h>

extern unsigned long long n7_events, n7_tracking, n7_tracked;
extern int n7_consumed;
void n7_motion(int x, int y);
extern int n7_turned, n7_path, n7_mode, n7_x, n7_y, n7_z;

static void n7_observe(unsigned frame, const PcHistory *h, int scene) {
    const PcInterpPass *p = &h->pass;
    if (n7_turned) puts("N7TURN");
    n7_turned = 0;
    printf("N7 %u %u %u %d %u %d %d %d %d %d %d %d %d %d %d %llu %d\n", frame, p->stage, p->area,
           scene, h->views, p->eye.x, p->eye.y, p->eye.z, p->yaw, p->pitch,
           n7_mode, n7_path, n7_x, n7_y, n7_z, n7_events, n7_consumed);
    if (fflush(stdout)) abort();
    n7_events = 0;
    n7_tracked = n7_tracking;
    n7_tracking = 0;
    n7_consumed = 0;
    /* The next frame takes its input inside __real_pc_hook_frame. */
    if (getenv("N7_MOUSE") && frame >= 740 && frame < 1140 && frame % 20 == 0)
        n7_motion(frame % 40 ? 400 : -400, frame % 40 ? 100 : -100);
}
