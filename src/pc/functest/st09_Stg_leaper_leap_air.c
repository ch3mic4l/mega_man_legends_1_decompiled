/* DATA-OK: synthetic fixtures. st09 Stg_leaper_leap_air (was func_80116968; 200 B asm, MATCHING; family 524 with the st0e
 * and st13 copies of the same name; its formlint repair, m7-stgunblock2 r1). From the asm: lw +0xEC mask 1 -> sh 0 +0x44; lb +0x74 == 0:
 * sh 0x1E +0xD0, sh 0 +0x108, sb 3 +0x09, sb 0 +0x0A, return; lw +0xF8 mask 0x02000000: lbu +0x0A and lhu +0x56 first,
 * sh 0 +0x108, sh (+0x56 + 0x800) & 0xFFF, sb +0x0A + 1, return; else Actor_move_by_heading(rec, lh +0x44, lh +0x46, lh +0x48)
 * and, reloaded after it, sh lhu +0x46 + lhu +0x4E. Cases: every combination of the three tests, with +0x74 at
 * 0, 1, 0x80, 0xFF and the state byte up to 0xFF (the u8 wrap). */
#include "leaper09.h"
void st09__Stg_leaper_leap_air(StgRec *);
static void setup(u8 *ram, u8 *r) {
    static const u8 f74[] = {0, 1, 0x80, 0xFF};
    /* PS1-layout: the asm offsets of the record (+0x09, +0x0A, +0x44..+0x56, +0x74, +0xD0, +0xEC, +0xF8, +0x108) */
    (void)ram;
    lp_w32(r + 0xEC, (lp_r32(r + 0xEC) & ~1u) | (lp_case & 1));
    r[0x74] = f74[(lp_case >> 1) & 3];
    lp_w32(r + 0xF8, (lp_r32(r + 0xF8) & ~0x02000000u) | (lp_case & 8 ? 0x02000000u : 0));
    if (lp_case & 0x10) r[0x0A] = 0xFF;
}
static void model(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x09, +0x0A, +0x44..+0x56, +0x74, +0xD0, +0xEC, +0xF8, +0x108) */
    (void)ram;
    if (lp_r32(r + 0xEC) & 1) lp_w16(r + 0x44, 0);
    if (r[0x74] == 0) {
        /* PS1-layout: asm record offsets, as above */
        lp_w16(r + 0xD0, 0x1E);
        lp_w16(r + 0x108, 0);
        r[0x09] = 3;
        r[0x0A] = 0;
        return;
    }
    /* PS1-layout: asm record offsets, as above */
    if (lp_r32(r + 0xF8) & 0x02000000u) {
        /* PS1-layout: asm record offsets, as above */
        u8 st = r[0x0A];
        u32 yaw = lp_r16(r + 0x56);
        lp_w16(r + 0x108, 0);
        lp_w16(r + 0x56, (yaw + 0x800) & 0xFFF);
        r[0x0A] = (u8)(st + 1);
        return;
    }
    /* PS1-layout: asm record offsets, as above */
    lp_call(LP_MOVE, LP_REC, lp_s16(r + 0x44), lp_s16(r + 0x46), lp_s16(r + 0x48));
    lp_w16(r + 0x46, lp_r16(r + 0x46) + lp_r16(r + 0x4E));
}
void functest_st09_Stg_leaper_leap_air(void) {
    lp_run(64, setup, model, st09__Stg_leaper_leap_air);
}
