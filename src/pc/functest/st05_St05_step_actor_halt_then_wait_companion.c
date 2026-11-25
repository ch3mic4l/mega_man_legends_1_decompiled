/* DATA-OK: synthetic fixtures. st05 St05_step_actor_halt_then_wait_companion (188 B asm, MATCHING; m7-stgapply65 r1): switch on lbu +0xA.
 * 0: sb 1 to +0xA, sb 6 to +0xAC, sh 0 to +0x44, sh 0xA to +0x30C, sh 0 to +0x310, lhu +0x308 & 0xFEFF, sh; then on
 * into 1. 1: lhu +0x30C, -1, sh; when its low half is negative as s16, sb 2 to +0xA and on into 2. 2: the word at +0xC
 * of the record that the word +0x33C points at, & 0x420000; when that is not 0x20000, lhu +0x308 | 1, sh. Other: nothing.
 * Cases: +0xA runs 0..3 and 0xFF; +0x30C is 0, 1, 0x8000, 0x8001 or other (the s16 sign of the decremented value);
 * the pointed word is 0x20000, 0x420000, 0x400000, 0 or 0x20000 with other bits; every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
#include "memmap.h"
void st05__St05_step_actor_halt_then_wait_companion(StgRec *);
static unsigned fc_r32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static void setup(void) {
    static const unsigned char state[] = {0, 1, 2, 3, 0xFF};
    static const unsigned cnt[] = {0, 1, 0x8000, 0x8001, 0x1234, 0xFFFF};
    static const unsigned word[] = {0x20000, 0x420000, 0x400000, 0, 0x8102FFFF & ~0x400000u};
    ps1ram[FC_REC + 0xA] = state[fc_case % 5];
    fc_w16(ps1ram + FC_REC + 0x30C, cnt[(fc_case / 5) % 6]);
    fc_w16(ps1ram + FC_REC + 0x308, 0xFFFF ^ (fc_case * 0x0101u));
    fc_w32(ps1ram + FC_REC + 0x33C, PS1_KSEG0_BASE | FC_SUB);
    fc_w32(ps1ram + FC_SUB + 0xC, word[(fc_case / 30) % 5]);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    unsigned c;
    switch (r[0xa]) {
    case 0:
        r[0xa] = 1;
        r[0xac] = 6;
        fc_w16(r + 0x44, 0);
        fc_w16(r + 0x30c, 0xA);
        fc_w16(r + 0x310, 0);
        fc_w16(r + 0x308, fc_r16(r + 0x308) & 0xFEFF);
        /* fallthrough */
    case 1:
        c = (fc_r16(r + 0x30c) - 1) & 0xFFFF;
        fc_w16(r + 0x30c, c);
        if (!(c & 0x8000)) break;
        r[0xa] = 2;
        /* fallthrough */
    case 2:
        if ((fc_r32(im + (fc_r32(r + 0x33c) & 0x1FFFFF) + 0xC) & 0x420000) != 0x20000)
            fc_w16(r + 0x308, fc_r16(r + 0x308) | 1);
        break;
    }
}
static void step(void) { st05__St05_step_actor_halt_then_wait_companion((StgRec *)(ps1ram + FC_REC)); }
void functest_st05_St05_step_actor_halt_then_wait_companion(void) {
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
