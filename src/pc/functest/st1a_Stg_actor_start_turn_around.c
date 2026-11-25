/* DATA-OK: synthetic fixtures. st1a Stg_actor_start_turn_around (52 B asm, MATCHING; family 629, three copies; its formlint repair,
 * m7-stgunblock3 r1). From the asm: lbu +0xAC, sb 1 at +0xAC unless it is 1, lhu +0x56, sb 2 at +0x09, sb 0 at +0x0A,
 * then sh (+0x56 + 0x800) & 0xFFF at +0x384. No calls. Cases: +0xAC at 0, 1, 2 and 0xFF; +0x56 across the sign and the
 * 0x800 carry. */
#include "leaper09.h"
void st1a__Stg_actor_start_turn_around(StgRec *);
static void setup(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x09, +0x0A, +0x56, +0xAC, +0x384) */
    static const u16 yaw[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0x1000, 0x8000, 0xF800, 0xFFFF, 0x7800};
    static const u8 mode[] = {0, 1, 2, 0xFF};
    (void)ram;
    r[0xAC] = mode[lp_case & 3];
    lp_w16(r + 0x56, yaw[lp_case % 10] ^ (lp_case & 0x10 ? 0x3000 : 0));
}
static void model(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x09, +0x0A, +0x56, +0xAC, +0x384) */
    u32 yaw = lp_r16(r + 0x56);
    (void)ram;
    if (r[0xAC] != 1) r[0xAC] = 1;
    r[0x09] = 2;
    r[0x0A] = 0;
    lp_w16(r + 0x384, (yaw + 0x800) & 0xFFF);
}
void functest_st1a_Stg_actor_start_turn_around(void) {
    (void)lp_w32; (void)lp_s16; (void)lp_r32;
    lp_run(64, setup, model, st1a__Stg_actor_start_turn_around);
}
