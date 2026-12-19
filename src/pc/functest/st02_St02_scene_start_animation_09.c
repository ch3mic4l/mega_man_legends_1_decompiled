/* DATA-OK: synthetic fixtures. st02 St02_scene_start_animation_09 (64 B asm, MATCHING; m7-stgapply71 r1): Actor_anim_select_yaw_pose(rec, 9, 0), then lbu +0xA
 * (after the call), +1, sb +0xA; no test before the call.
 * Cases: the callee writes +0xA (0xFF on some cases, so the byte wraps), so the reload after the call shows.
 * Every RAM and scratch byte compared, and the call (arguments, record at the call). */
#include "ftcov1d_fixture.h"
void st02__St02_scene_start_animation_09(StgRec *);
static void callee_write(int kind) {
    if (kind == FTG_22A8) fc_ram[FC_REC + 0xA] = (unsigned char)(fc_case * 7 + 0xFF);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    fc_event(FTG_22A8, FC_REC, 9, 0, 0);
    r[0xA] = (unsigned char)(r[0xA] + 1);
}
static void step(void) { st02__St02_scene_start_animation_09((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_start_animation_09(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores bytes only */
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_callee_write = NULL;
}
