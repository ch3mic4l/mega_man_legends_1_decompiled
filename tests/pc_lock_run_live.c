/* Appended to tests/pc_lock_live.c and tests/pc_hits_live.c by tools/pc/lock_run.py: what moves him and where the view is. Two more rows of a pass, before its P row:
 *     L n yaw       his step begins: the pass, and the heading his movement handlers are about to read, as it stands in the record: the game's steps round
 *                   -0x80 and 0xF80 differently
 *     C ...         the camera's step is over (CAMERA in lock_run.py), with the parts of his record the other rows do not have
 * LIVE_TURN names a file with the L rows of another run ("n yaw" a line): in each of those passes his step begins with that heading in this run too. */
#include "camerawork.h"

void __real_pc_hook_lock_run_begin(u8 *rec);
void __wrap_pc_hook_lock_run_begin(u8 *rec) {
    static FILE *turns;
    static unsigned at;
    static int yaw, left = 1;
    unsigned n = pc_hooks_frames_completed();

    __real_pc_hook_lock_run_begin(rec);
    if (rec != Player_work) return;
    if (getenv("LIVE_TURN") != NULL) {
        if (turns == NULL && (turns = fopen(getenv("LIVE_TURN"), "r")) == NULL) exit(9);
        while (left && at < n) left = fscanf(turns, "%u %d", &at, &yaw) == 2;
        if (left && at == n) ((PL_WORK *)rec)->rot.y = (s16)yaw;
    }
    fprintf(log_file(), "L %u %d\n", n, ((PL_WORK *)rec)->rot.y);
}

void __real_Camera_scene_step(void);
void __wrap_Camera_scene_step(void) {
    const PL_WORK *pl = (const PL_WORK *)Player_work;
    const CameraWork *c = &Camera_work;

    __real_Camera_scene_step();
    fprintf(log_file(), "C %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", c->f04, c->follow_state, c->lock, c->mode, c->state, c->ticks, c->heading & 0xFFF, c->pitch,
            c->followDistance, c->home.w[0], c->home.w[1], c->home.w[2], pl->pos.x, pl->pos.y, pl->pos.z, pl->fix.x, pl->fix.z, PLW_U8(0xAC), PLW_U8(0xA4), pl->rot.y & 0xFFF);
}
