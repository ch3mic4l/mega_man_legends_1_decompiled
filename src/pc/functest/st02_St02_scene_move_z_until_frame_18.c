/* DATA-OK: synthetic fixtures. st02 St02_scene_move_z_until_frame_18 (68 B asm, MATCHING; m7-stgapply65 r1): lw +0x24 and lw +0x98 first, sw +0x24 += 0x268000; then lbu of the byte at +0x98's address (after the store): when it is 0x18, lbu +0xA, +1, sb +0xA. No call.
 * Cases: the frame pointer aims at a table byte or at the record's own bytes (+0xA, +0xC, the third byte of +0x24, which the add changes), equal to 0x18 before or only after the add.
 * Every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
#include "memmap.h"
void st02__St02_scene_move_z_until_frame_18(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static unsigned char frame_byte(unsigned char *im) {
    return im[(fc_r32(im + FC_REC + 0x98) & 0x1FFFFFu)];
}
static void setup(void) {
    static const unsigned tgt[] = {FC_TABLE + 5, FC_REC + 0xC, FC_REC + 0xA, FC_TABLE + 9, FC_REC + 0x26, FC_TABLE + 0x21};
    unsigned t = tgt[fc_case % 6];
    fc_w32(ps1ram + FC_REC + 0x98, PS1_KSEG0_BASE | t);
    if (fc_case & 0x10) ps1ram[t] = 0x18;
    else if (fc_case & 0x20) ps1ram[t] = (unsigned char)(0x18 - 0x26); /* equal only after the store */
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    fc_w32(r + 0x24, fc_r32(r + 0x24) + 0x268000u);
    if (frame_byte(im) == 0x18) r[0xa] = (unsigned char)(r[0xa] + 1);
}
static void step(void) { st02__St02_scene_move_z_until_frame_18((StgRec *)(ps1ram + FC_REC)); }
void functest_st02_St02_scene_move_z_until_frame_18(void) {
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
