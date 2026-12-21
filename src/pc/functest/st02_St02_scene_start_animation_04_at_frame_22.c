/* DATA-OK: synthetic fixtures. st02 St02_scene_start_animation_04_at_frame_22 (84 B asm, MATCHING; m7-stgapply65 r1): lw +0x98, lbu of the byte at that address: when it is 0x22, Actor_anim_select_yaw_pose(rec, 4, 0), then lbu +0xA (after the call), +1, sb +0xA.
 * Cases: the frame pointer aims at a table byte or at the record's own bytes, equal to 0x22 on part of the cases; the callee writes +0xA, so the reload after the call shows.
 * Every RAM and scratch byte compared, and the call (arguments, record at the call). */
#include "ftcov1d_fixture.h"
#include "memmap.h"
void st02__St02_scene_start_animation_04_at_frame_22(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static unsigned char frame_byte(unsigned char *im) {
    return im[(fc_r32(im + FC_REC + 0x98) & 0x1FFFFFu)];
}
static void setup(void) {
    static const unsigned tgt[] = {FC_TABLE + 5, FC_REC + 0xC, FC_REC + 0xA, FC_TABLE + 9, FC_REC + 0x20, FC_TABLE + 0x21};
    unsigned t = tgt[fc_case % 6];
    fc_w32(ps1ram + FC_REC + 0x98, PS1_KSEG0_BASE | t);
    if (fc_case & 0x10) ps1ram[t] = 0x22;
    else if (fc_case & 0x20) ps1ram[t] = (unsigned char)(0x22 - 1); /* equal only after the store */
}
static void callee_write(int kind) {
    if (kind == FTG_22A8) fc_ram[FC_REC + 0xA] = (unsigned char)(fc_case * 7 + 0xFF);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    if (frame_byte(im) == 0x22) {
        fc_event(FTG_22A8, FC_REC, 4, 0, 0);
        r[0xa] = (unsigned char)(r[0xa] + 1);
    }
}
static void step(void) { st02__St02_scene_start_animation_04_at_frame_22((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_start_animation_04_at_frame_22(void) {
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
