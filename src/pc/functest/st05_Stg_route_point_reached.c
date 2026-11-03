/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_route_point_reached` of the st05 overlay (src/ovl/st05/text_8011A194.c; the C symbol of the PC build is st05__Stg_route_point_reached): the asm (136 bytes), step by step:
 *   - e = lbu(0x801322E4 + state * 4), state the byte at 0xA of the record; x = (s16)(lbu(0x801322CC + e * 2) << 8) and z = (s16)(lbu(0x801322CD + e * 2) << 8), z loaded first.
 *   - dx = x - (lh 0x14), dz = z - (lh 0x18) of the record; the result is 1 when |dx| < 0x200 and |dz| < 0x200 (dx tested first), else 0. Nothing is stored.
 *
 * Expectations. (1) `lits`: rows written by hand (the record's state, the table byte pair, the two position offsets from the table point). (2) `model()`: the asm on ps1ram; the result must equal the model's
 * and ps1ram and the scratchpad must stay as they were. Model-only controls (each must differ from the asm model on at least three cases): the limit 0x1FF / 0x201 / <= 0x200, no abs on dx / on dz, an
 * unsigned x / z, z from the x byte, x from the z byte, the state scaled by 2, the table index not doubled, the z position read from 0x1A, `||` for `&&`, the result inverted. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
s32 st05__Stg_route_point_reached(StgRec *arg0);

#define O_REC 0x001F0000u /* the record passed in */
#define O_TAB 0x001322E4u /* the table of table bytes */
#define O_CC 0x001322CCu
#define O_CD 0x001322CDu

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static void w16(u8 *ram, u32 o, u16 v) {
    ram[o] = (u8)v;
    ram[o + 1] = (u8)(v >> 8);
}

static s16 r16(const u8 *ram, u32 o) {
    return (s16)((u32)ram[o] | (u32)ram[o + 1] << 8);
}

/* the asm on ram; flaw 0 is the asm, 1.. the model-only controls */
static s32 model(const u8 *ram, unsigned flaw) {
    u32 st = ram[O_REC + 0xA];
    u32 e = ram[O_TAB + st * (flaw == 8 ? 2u : 4u)];
    u32 xo = O_CC + e * (flaw == 9 ? 1u : 2u), zo = O_CD + e * (flaw == 9 ? 1u : 2u);
    s32 x, z, dx, dz, lim = 0x200, rx, rz;

    if (flaw == 6)
        zo = xo;
    if (flaw == 7)
        xo = zo;
    x = flaw == 4 ? (s32)((u32)ram[xo] << 8) : (s16)((u32)ram[xo] << 8);
    z = flaw == 5 ? (s32)((u32)ram[zo] << 8) : (s16)((u32)ram[zo] << 8);
    dx = x - r16(ram, O_REC + 0x14);
    dz = z - r16(ram, O_REC + (flaw == 10 ? 0x1Au : 0x18u));
    if (flaw == 1)
        lim = 0x1FF;
    if (flaw == 2)
        lim = 0x201;
    if (flaw != 11 && dx < 0)
        dx = -dx;
    if (flaw != 12 && dz < 0)
        dz = -dz;
    rx = flaw == 3 ? dx <= lim - 1 + 1 : dx < lim;
    rz = flaw == 3 ? dz <= lim - 1 + 1 : dz < lim;
    {
        s32 r = flaw == 13 ? (rx || rz) : (rx && rz);

        return flaw == 14 ? !r : r;
    }
}

#define NFLAW 14

static int sf_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    s32 got, want;

    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    want = model(keep_ram, 0);
    got = st05__Stg_route_point_reached((StgRec *)(ps1ram + O_REC));
    if (got != want) {
        fprintf(stderr, "st05 Stg_route_point_reached(%s): got %d, model %d\n", what, (int)got, (int)want);
        ok = 0;
    }
    if (memcmp(keep_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st05 Stg_route_point_reached(%s): a store\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++)
            if (model(keep_ram, f) != want)
                seen[f]++;
    return ok;
}

/* the record's position set to the table point plus (ddx, ddz) */
static void place(u8 *ram, int ddx, int ddz) {
    u32 st = ram[O_REC + 0xA];
    u32 e = ram[O_TAB + st * 4u];
    s32 x = (s16)((u32)ram[O_CC + e * 2u] << 8), z = (s16)((u32)ram[O_CD + e * 2u] << 8);

    w16(ram, O_REC + 0x14, (u16)(x + ddx));
    w16(ram, O_REC + 0x18, (u16)(z + ddz));
}

/* written by hand: the offsets from the table point */
static const int lits[][2] = {
    {0, 0},       {0x1FF, 0},   {0x200, 0},   {0x201, 0},   {-0x1FF, 0},  {-0x200, 0}, {-0x201, 0}, {0, 0x1FF}, {0, 0x200},
    {0, 0x201},   {0, -0x1FF},  {0, -0x200},  {0, -0x201},  {0x1FF, 0x1FF}, {-0x1FF, -0x1FF}, {0x200, 0x200}, {-0x200, 0x1FF},
};

void functest_st05_Stg_route_point_reached(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x51A3C7E9u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)NEXT();
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];

        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        place(ps1ram, lits[i][0], lits[i][1]);
        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(sf_run(name, NULL));
    }
    for (i = 0; i < 600; i++) {
        char name[32];
        int ddx = (int)(NEXT() % 0x500u) - 0x280;
        int ddz = (int)(NEXT() % 0x500u) - 0x280;

        /* a fresh pattern for the state, the table bytes and the position */
        for (k = 0; k < 0x1000; k++)
            pat_ram[O_TAB - 0x100 + k] = (u8)NEXT();
        for (k = 0; k < 0x20; k++)
            pat_ram[O_REC + k] = (u8)NEXT();
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        /* half of the cases near the table point on one axis, a quarter on both */
        if (NEXT() % 4u != 0)
            ddx = (int)(NEXT() % 0x40u) - 0x20;
        if (NEXT() % 2u != 0)
            ddz = (int)(NEXT() % 0x40u) - 0x20;
        if (NEXT() % 3u == 0) {
            int sign = NEXT() % 2u ? 0x1FF : -0x1FF;
            int jit = (int)(NEXT() % 3u) - 1;

            ddx = sign + jit;
        }
        place(ps1ram, ddx, ddz);
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, seen));
    }
#undef NEXT
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st05 Stg_route_point_reached: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
