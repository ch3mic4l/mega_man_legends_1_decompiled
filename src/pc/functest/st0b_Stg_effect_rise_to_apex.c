/* DATA-OK: synthetic fixtures. Family 1062 Stg_effect_rise_to_apex (96 B, MATCHING, two copies: st0b (was
 * func_80114F54), st0e (was func_8010D8E4); both bodies changed in m7-stgunblock6 r1's formlint repair: the
 * (u16)/(u8) casts on the four halfword adds and the f08 increment dropped, the u16 local -> u32). The model is
 * written from the st0b asm with the record's asm offsets (PS1-layout), never from the C:
 *   sh lhu +0x1C + lhu +0x28 at +0x1C; v = lhu +0x2A + lhu +0x2E; sh v at +0x2A; sh lhu +0x1E + v at +0x1E;
 *   sh lhu +0x20 + lhu +0x2C at +0x20; then, when lh +0x2A >= 0 (bltz skips it), sb lbu +0x08 + 1 at +0x08.
 * No calls. The cases cover a new +0x2A of -1, 0, 1, 0x7FFF, -0x8000 (a wrap from 0x7FFF + 1) and others, with
 * +0x08 values 0, 0xFF (wraps) and others. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0b__Stg_effect_rise_to_apex(u8 *);
void st0e__Stg_effect_rise_to_apex(StgRec *);

#define RA_REC 0x150000u
#define RA_LEN 0x40u

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }

static void model(u8 *r) {
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    u32 v;
    w16(r + 0x1C, r16(r + 0x1C) + r16(r + 0x28)); /* PS1-layout */
    v = r16(r + 0x2A) + r16(r + 0x2E); /* PS1-layout */
    w16(r + 0x2A, v); /* PS1-layout */
    w16(r + 0x1E, r16(r + 0x1E) + v); /* PS1-layout */
    w16(r + 0x20, r16(r + 0x20) + r16(r + 0x2C)); /* PS1-layout */
    if ((s16)r16(r + 0x2A) >= 0) /* PS1-layout */
        r[0x08] = (u8)(r[0x08] + 1); /* PS1-layout */
}

static void run(void (*fn)(u8 *)) {
    /* pairs (+0x2A, +0x2E): the new +0x2A is their 16-bit sum */
    static const u16 vy[] = {0xFFF0, 0xFFF0, 0xFFF0, 0x7FFF, 0x7FFF, 0x0000, 0x8000, 0x1234};
    static const u16 ac[] = {0x000F, 0x0010, 0x0011, 0x0000, 0x0001, 0x0000, 0xFFFF, 0xF000};
    static const u8 f08s[] = {0, 1, 0xFF, 0x7F, 0x80, 3, 0x10, 0xFE};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 64; c++) {
        unsigned j;
        u8 *r = ps1ram + RA_REC;
        for (j = 0; j < RA_LEN; j++) r[j] = (u8)(j * 59 + c * 29 + 7);
        /* PS1-layout: the halfwords +0x2A and +0x2E and the byte +0x08 */
        w16(r + 0x2A, vy[c % 8]);
        w16(r + 0x2E, ac[c % 8]);
        r[0x08] = f08s[(c / 8) % 8];
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want + RA_REC);
        fn(ps1ram + RA_REC);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

static void st0e_fn(u8 *r) { st0e__Stg_effect_rise_to_apex((StgRec *)r); }

void functest_st0b_Stg_effect_rise_to_apex(void) {
    run(st0b__Stg_effect_rise_to_apex);
    run(st0e_fn);
}
