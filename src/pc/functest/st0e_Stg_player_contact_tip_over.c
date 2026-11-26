/* DATA-OK: synthetic fixtures. Family 628 Stg_player_contact_tip_over (52 B, MATCHING, three copies: st0e (was
 * func_8010B468), st13 (was func_801070D8), st14 (was func_801035A8); the st14 body changed in m7-stgunblock6 r1's
 * formlint repair: the local angle s16 -> s32, the other copies' form). The model is written from the st14 asm with
 * the record's asm offsets (PS1-layout), never from the C:
 *   v = (lhu +0x34 - 0x50) & 0xFFF; sh v at +0x34; when v < 0xC01 (slti): sh 0xC00 at +0x34, sb 2 at +0x09.
 * No calls. The cases cover +0x34 of 0, 0x50, 0xC4F, 0xC50, 0xC51, 0xFFF, 0xFFFF, 0x1C51 (the bits above 0xFFF
 * are masked off), 0xC00 and 0x8C52, each with +0x09 of 1 and of 0xFF. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0e__Stg_player_contact_tip_over(StgRec *);
void st13__Stg_player_contact_tip_over(StgRec *);
void st14__Stg_player_contact_tip_over(StgRec *);

#define TO_REC 0x150000u
#define TO_LEN 0x40u

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }

static void model(u8 *r) {
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    u32 v = (r16(r + 0x34) - 0x50) & 0xFFF; /* PS1-layout */
    w16(r + 0x34, v); /* PS1-layout */
    if (v < 0xC01) {
        w16(r + 0x34, 0xC00); /* PS1-layout */
        r[0x09] = 2; /* PS1-layout */
    }
}

static void run(void (*fn)(StgRec *)) {
    static const u16 angs[] = {0, 0x50, 0xC4F, 0xC50, 0xC51, 0xFFF, 0xFFFF, 0x1C51, 0xC00, 0x8C52};
    static const u8 f09s[] = {1, 0xFF};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 20; c++) {
        unsigned j;
        u8 *r = ps1ram + TO_REC;
        for (j = 0; j < TO_LEN; j++) r[j] = (u8)(j * 61 + c * 17 + 9);
        /* PS1-layout: the halfword +0x34 and the byte +0x09 */
        w16(r + 0x34, angs[c % 10]);
        r[0x09] = f09s[c / 10];
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want + TO_REC);
        fn((StgRec *)r);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st0e_Stg_player_contact_tip_over(void) {
    run(st0e__Stg_player_contact_tip_over);
    run(st13__Stg_player_contact_tip_over);
    run(st14__Stg_player_contact_tip_over);
}
