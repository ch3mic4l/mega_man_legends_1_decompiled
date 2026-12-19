/* DATA-OK: synthetic fixtures. st02 St02_scene_start_animation_07_set_timer_5A (68 B asm, MATCHING; m7-stgapply65 r1): Actor_anim_select_yaw_pose(rec, 7, 0); then lbu +0xA (after the call), sb 0x5A to +0xC, +1, sb +0xA.
 * Cases: fc_run's 256 records; the callee writes +0xA and +0xC, so the state reload after the call and the +0xC store after it show.
 * Every RAM and scratch byte compared, and the call (arguments, record at the call). */
#include "ftcov1d_fixture.h"
void st02__St02_scene_start_animation_07_set_timer_5A(StgRec *);
static void setup(void) {
    ps1ram[FC_REC + 0xA] = fc_case & 8 ? 0xFF : fc_case;
}
static void callee_write(int kind) {
    if (kind == FTG_22A8) { fc_ram[FC_REC + 0xA] = (unsigned char)(fc_case * 7 + 0xFF); fc_ram[FC_REC + 0xC] = 0x11; }
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    fc_event(FTG_22A8, FC_REC, 7, 0, 0);
    r[0xc] = 0x5A;
    r[0xa] = (unsigned char)(r[0xa] + 1);
}
static void step(void) { st02__St02_scene_start_animation_07_set_timer_5A((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_start_animation_07_set_timer_5A(void) {
    (void)fc_w32; /* the fixture's word writer, unused here */
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
