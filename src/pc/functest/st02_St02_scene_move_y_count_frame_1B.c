/* DATA-OK: synthetic fixtures. st02 St02_scene_move_y_count_frame_1B (136 B asm, MATCHING; m7-stgapply65 r1): lw +0x20 and lw +0x98 first, sw +0x20 += 0x23333; then lbu of the byte at +0x98's address (after the store); when it is 0x1B: lbu +0xB, +1, sb +0xB; then lbu +0xB again: when it is 4, Actor_anim_select_yaw_pose(rec, 0x11, 0), then lbu +0xA (after the call), +1, sb +0xA.
 * Cases: the frame pointer +0x98 aims at a table byte or at the record's own bytes (+0xA, +0xC, the low byte of +0x20), equal to 0x1B before or only after the add; +0xB is 3 on half the cases (so the increment reaches 4, and a reload is needed), 4 on others; the callee writes +0xA and +0xB, so the state reload after the call shows.
 * Every RAM and scratch byte compared, and the call (arguments, record at the call). */
#include "ftcov1d_fixture.h"
#include "memmap.h"
void st02__St02_scene_move_y_count_frame_1B(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static unsigned char frame_byte(unsigned char *im) {
    return im[(fc_r32(im + FC_REC + 0x98) & 0x1FFFFFu)];
}
static void setup(void) {
    static const unsigned tgt[] = {FC_TABLE + 5, FC_REC + 0xC, FC_REC + 0xA, FC_TABLE + 9, FC_REC + 0x20, FC_TABLE + 0x21};
    unsigned t = tgt[fc_case % 6];
    fc_w32(ps1ram + FC_REC + 0x98, PS1_KSEG0_BASE | t);
    if (fc_case & 0x10) ps1ram[t] = 0x1B;
    else if (fc_case & 0x20) ps1ram[t] = (unsigned char)(0x1B - 0x33); /* equal only after the store */
    ps1ram[FC_REC + 0xB] = fc_case & 0x40 ? 3 : fc_case & 0x80 ? 4 : fc_case;
}
static void callee_write(int kind) {
    if (kind == FTG_22A8) { fc_ram[FC_REC + 0xA] = (unsigned char)(fc_case * 5 + 0xFE); fc_ram[FC_REC + 0xB] = 0x77; }
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    fc_w32(r + 0x20, fc_r32(r + 0x20) + 0x23333u);
    if (frame_byte(im) == 0x1B) r[0xb] = (unsigned char)(r[0xb] + 1);
    if (r[0xb] == 4) {
        fc_event(FTG_22A8, FC_REC, 0x11, 0, 0);
        r[0xa] = (unsigned char)(r[0xa] + 1);
    }
}
static void step(void) { st02__St02_scene_move_y_count_frame_1B((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_move_y_count_frame_1B(void) {
    fc_setup = setup;
    fc_callee_write = callee_write;
    fc_run(model, step);
    fc_setup = NULL;
    fc_callee_write = NULL;
}
