/* Compiled only into the N7 copy of the history probe. */
#include "../features/interp/history.h"
#include <stdio.h>
#include <stdlib.h>

extern unsigned long long n7_events, n7_tracking, n7_tracked;
extern int n7_consumed, n7_direct, n7_was_direct, n7_goal[3], n7_rate[3];
extern int n7_origin[3], n7_velocity[3];
void n7_motion(int x, int y);
extern int n7_turned, n7_path, n7_mode, n7_x, n7_y, n7_z;

static void n7_observe(unsigned frame, const PcHistory *h, int scene) {
    const PcInterpPass *p = &h->pass;
    static int last_origin[3], last_yaw, last_look;
    int look = n7_path == 8 || n7_path == 9;
    for (int i = 0; i < 3; ++i) {
        /* A signed 16.16 origin wrapping across a stationary look-at
         * target reverses the sightline even with a stationary final eye. */
        if (look && last_look && abs(n7_origin[i] - last_origin[i]) > 32768 &&
            ((p->yaw - last_yaw) & 4095) == 2048)
            n7_events |= 1ull << 47;
        last_origin[i] = n7_origin[i];
    }
    last_look = look;
    last_yaw = p->yaw;
    if (n7_turned) puts("N7TURN");
    n7_turned = 0;
    printf("N7 %u %u %u %d %u %d %d %d %d %d %d %d %d %d %d %llu %d\n", frame, p->stage, p->area,
           scene, h->views, p->eye.x, p->eye.y, p->eye.z, p->yaw, p->pitch,
           n7_mode, n7_path, n7_x, n7_y, n7_z, n7_events, n7_consumed);
    if (fflush(stdout)) abort();
    if ((n7_events & (1ull << 47)) ||
        (p->stage == 30 && ((frame >= 91040 && frame <= 91041) ||
         (frame >= 93087 && frame <= 93090) || (frame >= 95136 && frame <= 95137))))
        printf("TARGET %u eye %d %d %d target %d %d %d rate %d %d %d origin %d %d %d velocity %d %d %d yaw %d pitch %d\n",
               frame, p->eye.x, p->eye.y, p->eye.z, n7_goal[0], n7_goal[1], n7_goal[2],
               n7_rate[0], n7_rate[1], n7_rate[2], n7_origin[0], n7_origin[1], n7_origin[2],
               n7_velocity[0], n7_velocity[1], n7_velocity[2], p->yaw, p->pitch);
    n7_was_direct = n7_direct;
    n7_direct = 0;
    n7_events = 0;
    n7_tracked = n7_tracking;
    n7_tracking = 0;
    n7_consumed = 0;
    /* The next frame takes its input inside __real_pc_hook_frame. */
    if (getenv("N7_MOUSE") && frame >= 740 && frame < 1140 && frame % 20 == 0)
        n7_motion(frame % 40 ? 400 : -400, frame % 40 ? 100 : -100);
}
