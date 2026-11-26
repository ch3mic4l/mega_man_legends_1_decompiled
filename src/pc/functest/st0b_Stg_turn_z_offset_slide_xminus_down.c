/* DATA-OK: synthetic fixtures. Family 1121 Stg_turn_z_offset_slide_xminus_down (68 B, MATCHING, two copies: st0b
 * (was func_801184C0), st0c (was func_8010B5C4); both bodies changed in m7-stgunblock6 r1's formlint repair: the
 * (u16)/(s16)/(u8) casts dropped, the locals initialised at their declarations, the f09 increment written f09++).
 * The model is written from the st0b asm with the record's asm offsets (PS1-layout), never from the C:
 *   sh lhu +0x3A + 1 at +0x3A; sh lhu +0x38 - 2 at +0x38; when the new +0x3A as s16 is 100, sb lbu +0x09 + 1 at +0x09.
 * No calls. The cases cover +0x3A of 0x63 (reaches 100), 0x64, 0x62, 0xFFFF, 0x7FFF and 0xFF63 (its low byte
 * alone would be 0x64 after the add, a 16-bit compare tells them apart), +0x38 of 0, 1, 0x8001 and 0xFFFF, and
 * +0x09 of 0, 0xFF (wraps) and others. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0b__Stg_turn_z_offset_slide_xminus_down(StgRec *);
void st0c__Stg_turn_z_offset_slide_xminus_down(StgRec *);

#define TZ_REC 0x150000u
#define TZ_LEN 0x60u

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }

static void model(u8 *r) {
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    w16(r + 0x3A, r16(r + 0x3A) + 1); /* PS1-layout */
    w16(r + 0x38, r16(r + 0x38) - 2); /* PS1-layout */
    if ((s16)r16(r + 0x3A) == 100) /* PS1-layout */
        r[0x09] = (u8)(r[0x09] + 1); /* PS1-layout */
}

static void run(void (*fn)(StgRec *)) {
    static const u16 ys[] = {0x63, 0x64, 0x62, 0xFFFF, 0x7FFF, 0xFF63, 0x63, 0x163};
    static const u16 xs[] = {0, 1, 0x8001, 0xFFFF};
    static const u8 f09s[] = {0, 0xFF, 1, 0x7F};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 64; c++) {
        unsigned j;
        u8 *r = ps1ram + TZ_REC;
        for (j = 0; j < TZ_LEN; j++) r[j] = (u8)(j * 53 + c * 19 + 3);
        /* PS1-layout: the halfwords +0x38, +0x3A and the byte +0x09 */
        w16(r + 0x3A, ys[c % 8]);
        w16(r + 0x38, xs[(c / 8) % 4]);
        r[0x09] = f09s[(c / 32) * 2 + (c % 2)];
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want + TZ_REC);
        fn((StgRec *)r);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st0b_Stg_turn_z_offset_slide_xminus_down(void) {
    run(st0b__Stg_turn_z_offset_slide_xminus_down);
    run(st0c__Stg_turn_z_offset_slide_xminus_down);
}
