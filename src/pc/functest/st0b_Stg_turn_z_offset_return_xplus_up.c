/* DATA-OK: synthetic fixtures. st0b Stg_turn_z_offset_return_xplus_up (48 B, MATCHING; family 1176 with st0c Stg_turn_z_offset_return_xplus_up; its formlint
 * repair, m7-stgunblock3 r1). From the asm: sh lhu +0x38 + 2 at +0x38, sh lhu +0x3A - 1 at +0x3A, then lh +0x38 (the
 * stored value) and, when it is 0, sb 0 at +0x09. No calls. Cases: +0x38 at -2 (reaches 0), -1, 0, 0x7FFE, 0x7FFF and
 * 0xFFFF wrapping; +0x3A at 0 and 0x8000 (the borrow and the sign). */
#include "leaper09.h"
void st0b__Stg_turn_z_offset_return_xplus_up(StgRec *);
static void setup(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x09, +0x38, +0x3A) */
    static const u16 x[] = {0xFFFE, 0xFFFF, 0, 0x7FFE, 0x7FFF, 0x8000, 0x1234};
    static const u16 y[] = {0, 0x8000, 1, 0xFFFF, 0x7FFF};
    (void)ram;
    lp_w16(r + 0x38, x[lp_case % 7]);
    lp_w16(r + 0x3A, y[lp_case % 5]);
}
static void model(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x09, +0x38, +0x3A) */
    u32 nx = (lp_r16(r + 0x38) + 2) & 0xFFFF;
    (void)ram;
    lp_w16(r + 0x38, nx);
    lp_w16(r + 0x3A, lp_r16(r + 0x3A) - 1);
    if (lp_s16(r + 0x38) == 0) r[0x09] = 0;
}
void functest_st0b_Stg_turn_z_offset_return_xplus_up(void) {
    (void)lp_w32; (void)lp_r32;
    lp_run(70, setup, model, st0b__Stg_turn_z_offset_return_xplus_up);
}
