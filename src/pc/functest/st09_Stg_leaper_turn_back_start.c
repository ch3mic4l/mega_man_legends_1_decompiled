/* DATA-OK: synthetic fixtures. st09 Stg_leaper_turn_back_start (was func_8011650C; 96 B asm, MATCHING; family 575 with the
 * st0e and st13 copies of the same name; its formlint repair, m7-stgunblock2 r1). From the asm: two lwl/lwr words +0x2C..+0x33 to +0x14..+0x1B,
 * four words +0x34..+0x43 to +0x1C..+0x2B, lhu +0x56 (before the stores), sb 1 at +0x09, sb 0 at +0x0A, then the
 * halfword +0xD6 = (+0x56 + 0x800) & 0xFFF. No calls. Cases: +0x56 across the sign and the 0x800 carry. */
#include "leaper09.h"
void st09__Stg_leaper_turn_back_start(StgRec *);
static void setup(u8 *ram, u8 *r) {
    static const u16 yaw[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0x1000, 0x8000, 0xF800, 0xFFFF, 0x7800};
    /* PS1-layout: the asm offsets of the record (+0x09, +0x0A, +0x14..+0x43, +0x56, +0xD6) */
    (void)ram;
    lp_w16(r + 0x56, yaw[lp_case % 10] ^ (lp_case & 0x10 ? 0x3000 : 0));
}
static void model(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x09, +0x0A, +0x14..+0x43, +0x56, +0xD6) */
    u32 yaw = lp_r16(r + 0x56);
    (void)ram;
    memmove(r + 0x14, r + 0x2C, 8);
    memmove(r + 0x1C, r + 0x34, 16);
    r[0x09] = 1;
    r[0x0A] = 0;
    lp_w16(r + 0xD6, (yaw + 0x800) & 0xFFF);
}
void functest_st09_Stg_leaper_turn_back_start(void) {
    (void)lp_w32; (void)lp_s16; (void)lp_r32;
    lp_run(64, setup, model, st09__Stg_leaper_turn_back_start);
}
