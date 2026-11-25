/* DATA-OK: synthetic fixtures. st09 Stg_leaper_wait_step (was func_801166C4; 136 B asm, MATCHING; family 555 with the st0e
 * and st13 copies of the same name; its formlint repair, the f54 reread cached in a local, m7-stgunblock2 r1). From the asm: lh +0x54; when
 * non-zero, slti 0x800 (signed) picks -0x20 or +0x20, sh, then lhu +0x54 & 0xFFF, sh. lhu +0xD0: zero -> jal
 * Stg_leaper_pick_action and return; else sh +0xD0 - 1 and, when lbu +0x09 == 2, jal Stg_leaper_start_approach (asm: when lw +0xE8 != 0,
 * sh 0x40 +0x54, 0xC8 +0x44, 0x20 +0x10A, 0x5A +0xD2, 0 +0x46 and +0x4E, sb 4 +0x09, 0 +0x0A). Both callees are in
 * the same file (no hook): Stg_leaper_start_approach runs for real and is modelled from its asm above; the zero-counter branch is
 * not driven, because Stg_leaper_pick_action runs Stg_leaper_frame_update (the state table, collision, main calls) on the
 * record. The repaired lines (the f54 levelling) run first on every case. Cases: f54 across 0, the 0x800 split and the
 * sign, the counter 1, 2 and 0xFFFF, f09 2 or not, fE8 zero or not. */
#include "leaper09.h"
void st09__Stg_leaper_wait_step(StgRec *);
static void setup(u8 *ram, u8 *r) {
    static const u16 tilt[] = {0, 1, 0x20, 0x7FF, 0x800, 0x801, 0xFFF, 0x7FFF, 0x8000, 0xFFE0, 0xFFFF, 0x1234, 0xF7FF};
    static const u16 cnt[] = {1, 2, 0xFFFF, 0x1E};
    /* PS1-layout: the asm offsets of the record (+0x09, +0x54, +0xD0, +0xE8) */
    (void)ram;
    lp_w16(r + 0x54, tilt[lp_case % 13]);
    lp_w16(r + 0xD0, cnt[(lp_case / 13) & 3]);
    r[0x09] = (lp_case & 1) ? 2 : (u8)(lp_case % 5 == 2 ? 3 : lp_case % 5);
    lp_w32(r + 0xE8, (lp_case & 2) ? 0 : 0x12345 + lp_case);
}
static void model(u8 *ram, u8 *r) {
    s32 tilt;
    u32 n;
    /* PS1-layout: the asm offsets of the record (+0x09, +0x0A, +0x44, +0x46, +0x4E, +0x54, +0xD0, +0xD2, +0xE8, +0x10A) */
    (void)ram;
    tilt = lp_s16(r + 0x54);
    if (tilt != 0) {
        /* PS1-layout: asm record offsets, as above */
        lp_w16(r + 0x54, tilt < 0x800 ? tilt - 0x20 : tilt + 0x20);
        lp_w16(r + 0x54, lp_r16(r + 0x54) & 0xFFF);
    }
    /* PS1-layout: asm record offsets, as above */
    n = lp_r16(r + 0xD0);
    FT_CHECK(n != 0); /* the zero-counter branch is not driven (see above) */
    lp_w16(r + 0xD0, n - 1);
    if (r[0x09] == 2 && lp_r32(r + 0xE8) != 0) {
        /* PS1-layout: Stg_leaper_start_approach's stores */
        lp_w16(r + 0x54, 0x40);
        lp_w16(r + 0x44, 0xC8);
        lp_w16(r + 0x10A, 0x20);
        lp_w16(r + 0xD2, 0x5A);
        lp_w16(r + 0x46, 0);
        lp_w16(r + 0x4E, 0);
        r[0x09] = 4;
        r[0x0A] = 0;
    }
}
void functest_st09_Stg_leaper_wait_step(void) {
    lp_run(208, setup, model, st09__Stg_leaper_wait_step);
}
