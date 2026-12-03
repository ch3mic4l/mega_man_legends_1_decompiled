/* DATA-OK: synthetic fixtures. st05 St05_turn_tilt_or_sway (336 B asm, MATCHING; m7-stgapply65 r1): f = lhu sub +0.
 * f & 0x40: lhu +0x56, + 0x20, & 0xFFF, sh; lh +0x58: when it is -0x7F or more, sh it - 8; sh -1 to sub +0xC.
 * Else f & 0x20: the same with - 0x20 and, when +0x58 is below 0x80, + 8.
 * Else c = lh sub +0xC. c == -1: lh +0x58; when nonzero, sh it - 8 (above 0) or + 8 (below), then lh +0x58 again: when still nonzero, return;
 * then sh (lhu sub +2 >> 4) & 3 to sub +0xC. Otherwise: the halfword St05_sway_lean_angles[c % 36] to +0x58, then lhu sub +0xC, + 1, & 0x7FFF, sh.
 * Cases: f with 0x40, 0x20, both or neither; +0x58 at -0x80, -0x7F, 0x7F, 0x80, 0, 8, -8, 5, -3 and others; c = -1, 0..35, 36 and more,
 * 0x7FFF; the table pattern-filled per case. Only the counters the game can hold (-1, or 0..0x7FFF: it stores -1, the rest frame 0..3
 * or a value masked by 0x7FFF): another negative c makes the C remainder negative and the index reach before the table (UBSan's
 * out-of-bounds finding in pc-san-test). Every RAM and scratch byte compared. */
#include "ftcov1d_fixture.h"
void st05__St05_turn_tilt_or_sway(u8 *, u16 *);
static void setup(void) {
    static const unsigned flag[] = {0x40, 0x20, 0x60, 0, 0xFF9F, 0x8000};
    static const unsigned lean[] = {0xFF80, 0xFF81, 0x7F, 0x80, 0, 8, 0xFFF8, 5, 0xFFFD, 0x1234, 0x8000, 0xFF79};
    static const unsigned ctr[] = {0xFFFF, 0, 1, 35, 36, 71, 72, 1000, 0x7FFF, 0x7FFE, 17, 0xFFFF};
    unsigned i;
    fc_w16(ps1ram + FC_SUB, flag[fc_case % 6] ^ (fc_case & 0x10));
    fc_w16(ps1ram + FC_REC + 0x58, lean[(fc_case / 6) % 12]);
    fc_w16(ps1ram + FC_SUB + 0xC, ctr[(fc_case / 3) % 12]);
    fc_w16(ps1ram + FC_SUB + 2, fc_case * 0x0B5Du);
    for (i = 0; i < 0x100; i += 2) fc_w16(ps1ram + 0x1318E0 + i, 0x9000u + i * 0x31 + fc_case);
}
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC, *s = im + FC_SUB;
    unsigned f = fc_r16(s);
    short lean = (short)fc_r16(r + 0x58), c;
    if (f & 0x40) {
        fc_w16(r + 0x56, (fc_r16(r + 0x56) + 0x20) & 0xFFF);
        if (lean >= -0x7F) fc_w16(r + 0x58, lean - 8);
        fc_w16(s + 0xC, 0xFFFF);
    } else if (f & 0x20) {
        fc_w16(r + 0x56, (fc_r16(r + 0x56) - 0x20) & 0xFFF);
        if (lean < 0x80) fc_w16(r + 0x58, lean + 8);
        fc_w16(s + 0xC, 0xFFFF);
    } else if ((c = (short)fc_r16(s + 0xC)) == -1) {
        if (lean != 0) {
            fc_w16(r + 0x58, lean > 0 ? lean - 8 : lean + 8);
            if ((short)fc_r16(r + 0x58) != 0) return;
        }
        fc_w16(s + 0xC, (fc_r16(s + 2) >> 4) & 3);
    } else {
        fc_w16(r + 0x58, fc_r16(im + 0x13192C + (c % 36) * 2));
        fc_w16(s + 0xC, (fc_r16(s + 0xC) + 1) & 0x7FFF);
    }
}
static void step(void) { st05__St05_turn_tilt_or_sway(ps1ram + FC_REC, (u16 *)(ps1ram + FC_SUB)); }
void functest_st05_St05_turn_tilt_or_sway(void) {
    (void)fc_w32; /* the fixture's word writer: this function stores halfwords only */
    fc_setup = setup;
    fc_run(model, step);
    fc_setup = NULL;
}
