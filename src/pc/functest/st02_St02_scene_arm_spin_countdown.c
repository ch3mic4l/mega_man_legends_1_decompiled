/* DATA-OK: synthetic fixtures. st02 St02_scene_arm_spin_countdown (52 B asm, MATCHING; m7-stgapply65 r1): lbu +0xC, -1, sb +0xC; when the stored byte is 0 (sll 24, bnez): sb 0x2D to +0xC, then lbu +0xA, +1, sb +0xA. No call.
 * Cases: the byte +0xC takes every value, so 1 -> 0 (re-armed to 0x2D, state++) and 0 -> 0xFF are both hit; state 0xFF wraps.
 * Every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st02__St02_scene_arm_spin_countdown(StgRec *);
static void setup(void) {
    ps1ram[FC_REC + 0xC] = fc_case;
    ps1ram[FC_REC + 0xA] = fc_case & 8 ? 0xFF : fc_case * 3;
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    r[0xc] = (unsigned char)(r[0xc] - 1);
    if (r[0xc] == 0) {
        r[0xc] = 0x2D;
        r[0xa] = (unsigned char)(r[0xa] + 1);
    }
}
static void step(void) { st02__St02_scene_arm_spin_countdown((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_arm_spin_countdown(void) {
    (void)fc_w32; /* the fixture's word writer, unused here */
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
