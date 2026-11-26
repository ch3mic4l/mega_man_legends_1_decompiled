/* DATA-OK: synthetic fixtures. Family 562 (116 B, MATCHING, three copies: st03 Stg_route_phase_pause, st04 Stg_route_phase_pause, st06
 * Stg_route_phase_pause; the st04 and st06 bodies changed in m7-stgunblock5 r1's formlint repair: the local n u16 -> u32). The
 * model is written from the st04 asm with the record's asm offsets (PS1-layout), never from the C:
 *   switch lbu +0x0A: 0: sb 1 at +0x0A, sh 0x1E at +0xC0, sh 0 at +0x44, +0x46, +0x48, then as 1. 1: sh lhu +0xC0 - 1
 *   at +0xC0; when (that value << 16) is negative: sh lhu +0xBC | 1 at +0xBC. Any other state: nothing.
 * No calls. The cases cover states 0, 1, 2, 0xFF and counters 0, 1, 0x8000, 0x8001, 0xFFFF, 0x7FFF. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st03__Stg_route_phase_pause(StgRec *);
void st04__Stg_route_phase_pause(StgRec *);
void st06__Stg_route_phase_pause(StgRec *);

#define RP_REC 0x150000u
#define RP_LEN 0xD0u

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }

static void model(u8 *r) {
    u32 n;
    /* PS1-layout: the record's asm offsets (the header comment lists them) */
    switch (r[0x0A]) { /* PS1-layout */
    case 0:
        r[0x0A] = 1; /* PS1-layout */
        w16(r + 0xC0, 0x1E); /* PS1-layout */
        w16(r + 0x44, 0); /* PS1-layout */
        w16(r + 0x46, 0); /* PS1-layout */
        w16(r + 0x48, 0); /* PS1-layout */
        /* fallthrough */
    case 1:
        n = r16(r + 0xC0) - 1; /* PS1-layout */
        w16(r + 0xC0, n); /* PS1-layout */
        if ((s32)(n << 16) < 0) w16(r + 0xBC, r16(r + 0xBC) | 1); /* PS1-layout */
        break;
    }
}

static void run(void (*fn)(StgRec *)) {
    static const u8 states[] = {0, 1, 2, 0xFF, 1, 1};
    static const u16 counts[] = {0, 1, 0x8000, 0x8001, 0xFFFF, 0x7FFF, 0x1F, 2};
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    unsigned c;
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 48; c++) {
        unsigned j;
        u8 *r = ps1ram + RP_REC;
        for (j = 0; j < RP_LEN; j++) r[j] = (u8)(j * 67 + c * 23 + 11);
        r[0x0A] /* PS1-layout */ = states[c % 6];
        w16(r + 0xC0 /* PS1-layout */, counts[(c / 6) % 8]);
        if (c & 1) w16(r + 0xBC /* PS1-layout */, r16(r + 0xBC /* PS1-layout */) & ~1u);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        model(want + RP_REC);
        fn((StgRec *)(ps1ram + RP_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st04_Stg_route_phase_pause(void) {
    run(st03__Stg_route_phase_pause);
    run(st04__Stg_route_phase_pause);
    run(st06__Stg_route_phase_pause);
}
