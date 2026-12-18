/* DATA-OK: synthetic fixtures. st09 Stg_leaper_leap_start (was func_8011656C; 176 B asm, MATCHING; family 532 with the st0e
 * and st13 copies of the same name; its formlint repair, m7-stgunblock2 r1). From the asm: sh 0x180 +0x44, -0x200 +0x46, 0x50 +0x4E,
 * 0xE80 +0x54 (delay slot), Sound_queue_command_at(0x15C, rec + 0x14); lh +0x44/+0x46/+0x48 after it, sb 1 +0x74 (delay slot),
 * Actor_move_by_heading(rec, those); lhu +0x46 + lhu +0x4E after it, sh +0x46; lbu +0x02 indexes the word table that
 * Stage_class_60_kind_table holds, lbu +0x0A of that record; sb 5 +0x09, sb 0 +0x0A, sh that byte (zero-extended) at +0x108.
 * Cases: every +0x02 index reaches a different record; the doubles rewrite f44..f4E so each reload shows. */
#include "leaper09.h"
void st09__Stg_leaper_leap_start(StgRec *);
#define TBL 0x151000u   /* the 256 record words Stage_class_60_kind_table points to */
#define RECS 0x152000u  /* 256 records of 0x20 bytes, state byte +0x0A */
static void setup(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x02, +0x09, +0x0A, +0x44..+0x54, +0x74, +0x108 and the state byte +0x0A of each table record) */
    unsigned i;
    lp_w32(ram + 0x98928, PS1_KSEG0_BASE | TBL);
    for (i = 0; i < 256; i++) {
        lp_w32(ram + TBL + i * 4, PS1_KSEG0_BASE | (RECS + i * 0x20));
        ram[RECS + i * 0x20 + 0x0A] = (u8)(i * 13 + lp_case * 7 + 0x81);
    }
    /* PS1-layout: asm record offsets, as above */
    r[0x02] = (u8)(lp_case * 37 + 5);
}
static void model(u8 *ram, u8 *r) {
    /* PS1-layout: the asm offsets of the record (+0x02, +0x09, +0x0A, +0x44..+0x54, +0x74, +0x108 and the state byte +0x0A of each table record) */
    u32 table, entry;
    lp_w16(r + 0x44, 0x180);
    lp_w16(r + 0x46, 0xFE00);
    lp_w16(r + 0x4E, 0x50);
    lp_w16(r + 0x54, 0xE80);
    lp_call(LP_SOUND, 0x15C, LP_REC + 0x14, 0, 0);
    r[0x74] = 1;
    lp_call(LP_MOVE, LP_REC, lp_s16(r + 0x44), lp_s16(r + 0x46), lp_s16(r + 0x48));
    lp_w16(r + 0x46, lp_r16(r + 0x46) + lp_r16(r + 0x4E));
    table = lp_r32(ram + 0x98928) & 0x1FFFFF;
    entry = lp_r32(ram + table + r[0x02] * 4) & 0x1FFFFF;
    r[0x09] = 5;
    r[0x0A] = 0;
    lp_w16(r + 0x108, ram[entry + 0x0A]);
}
void functest_st09_Stg_leaper_leap_start(void) {
    lp_run(64, setup, model, st09__Stg_leaper_leap_start);
}
