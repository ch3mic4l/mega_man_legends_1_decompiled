/* DATA-OK: synthetic fixtures. st05 St05_play_paprika_animation_11 (88 B asm, MATCHING; m7-stgapply65 r1): lbu +9; when it is 0,
 * Actor_anim_select_yaw_pose(rec, 0x11, 0), then lbu +9 again (after the call), +1, sb +9; otherwise Actor_anim_tick_b(rec) only.
 * Cases: +9 is 0 on half the cases (else 1..0xFF); the callee writes +9 (up to 0xFF, the u8 wrap), so the reload after
 * the call shows; every call (order, arguments, record at the call) and every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st05__St05_play_paprika_animation_11(StgRec *);
static void setup(void) { ps1ram[FC_REC + 9] = fc_case & 1 ? 0 : fc_case; }
static void callee_write(int kind) {
    if (kind == FTG_22A8) fc_ram[FC_REC + 9] = (unsigned char)(fc_case * 3 + 0xFF);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    if (r[9] == 0) {
        fc_event(FTG_22A8, FC_REC, 0x11, 0, 0);
        r[9] = (unsigned char)(r[9] + 1);
        return;
    }
    fc_event(FTG_2488, FC_REC, 0, 0, 0);
}
static void step(void) { st05__St05_play_paprika_animation_11((StgRec *)(ps1ram + FC_REC)); }
void functest_st05_St05_play_paprika_animation_11(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores one byte */
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
