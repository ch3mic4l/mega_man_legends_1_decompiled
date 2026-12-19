/* DATA-OK: synthetic fixtures. st0b St0b_step_lake_sway_phase_0 (168 B asm, MATCHING; m7-stgapply65 r1): lbu +0xA; when it is 0,
 * Actor_anim_select_yaw_pose(rec, 0, 0), then lbu D_800C4C50 (after the call): when it is 2, lbu +0xD, +1, sb +0xD, else sb 0 to +0xD;
 * then lbu +0xA (after the call), +1, sb +0xA. Then always: lbu D_800C4C48[8] (the byte D_800C4C50 is) and, when it is 2,
 * lw of the word at D_800C4C48 + 0x10: when that is 0xDE, sb 0 to +0xD.
 * Cases: +0xA is 0 on half the cases; D_800C4C50 is 2 or not, and the callee may change it (so the read after the call
 * shows); the word D_800C4C58 is 0xDE, 0xDE with a high byte set, or other; the callee also writes +0xA and +0xD (0xFF:
 * the wrap). Every call (arguments, record at the call) and every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st0b__St0b_step_lake_sway_phase_0(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static void setup(void) {
    static const unsigned word[] = {0xDE, 0x010000DE, 0xDF, 0xDE};
    ps1ram[FC_REC + 0xA] = fc_case & 1 ? 0 : fc_case;
    ps1ram[0xC4C50] = fc_case & 2 ? 2 : (unsigned char)(fc_case >> 2);
    fc_w32(ps1ram + 0xC4C58, word[(fc_case >> 2) & 3]);
}
static void callee_write(int kind) {
    if (kind == FTG_22A8) {
        if (fc_case & 0x10) fc_ram[0xC4C50] ^= 2;
        fc_ram[FC_REC + 0xA] = (unsigned char)(fc_case * 3 + 0xFF);
        fc_ram[FC_REC + 0xD] = fc_case & 0x20 ? 0xFF : fc_case;
    }
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    if (r[0xa] == 0) {
        fc_event(FTG_22A8, FC_REC, 0, 0, 0);
        if (im[0xC4C50] == 2) r[0xd] = (unsigned char)(r[0xd] + 1);
        else r[0xd] = 0;
        r[0xa] = (unsigned char)(r[0xa] + 1);
    }
    if (im[0xC4C48 + 8] == 2 && fc_r32(im + 0xC4C48 + 0x10) == 0xDE) r[0xd] = 0;
}
static void step(void) { st0b__St0b_step_lake_sway_phase_0((StgRec *)(ps1ram + FC_REC)); }
void functest_st0b_St0b_step_lake_sway_phase_0(void) {
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
