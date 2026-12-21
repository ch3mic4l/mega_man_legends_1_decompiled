/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, row offsets and kinds derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_lake_trigger_row_reached` of the st0b overlay (src/ovl/st0b/lake_encounter.c; the C symbol of the PC build is st0b__Stg_lake_trigger_row_reached): the
 * trigger-row test. The expectation comes from the original asm (Stg_lake_trigger_row_reached.s of the matching build's split, 316 bytes), read instruction by instruction:
 *   - the row is 6 bytes at base + 6 * (signed byte 0xC of the record); base is St0b_lake_trigger_rows_0 (mode 0), St0b_lake_trigger_rows_1 (mode 1), St0b_lake_trigger_rows_2 (any other mode);
 *   - row byte 0 == 0xFF: result 0. Kind 1: the z test (below). Kind 0: x test (halfword +2 < the player's x, Player_work_pos); any other kind: x test the other way
 *     round (the player's x < halfword +2); a failed x test gives 0, then row byte 1 == 3: z test (halfword +4 < D_800B51C8), == 5: the z test the other way round
 *     (D_800B51C8 < halfword +4), any other byte 1 gives 1 without a z test. Kind 1 with byte 1 == 3 uses the first z test, any other byte 1 the second.
 * Expectations: (1) the result is 0 or 1 and memory is unchanged. (2) `sp_model()`: the asm on a shadow image gives the same result. Model-only controls (each must
 * differ from the asm model on at least three cases): modes 0 and 1 swapped, the record byte read unsigned, the stride 3, the kind-0 x test inverted, the other kinds'
 * x test inverted, the first z test inverted, byte 1 == 5 giving 1, kind 1 with byte 1 == 3 on the second z test, the 0xFF check dropped, mode 2 on St0b_lake_trigger_rows_1, the
 * x test dropped. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s32 st0b__Stg_lake_trigger_row_reached(void *rec, s32 mode);

#define TAB0_OFF 0x0011C190u /* St0b_lake_trigger_rows_0 */
#define TAB1_OFF 0x0011C1E4u /* St0b_lake_trigger_rows_1 */
#define TAB2_OFF 0x0011C1F0u /* St0b_lake_trigger_rows_2 */
#define PX_OFF 0x000B51C4u   /* Player_work_pos (s16) */
#define PZ_OFF 0x000B51C8u   /* D_800B51C8 (s16) */
#define REC_OFF 0x000C0000u  /* a scratch record: byte 0xC is the row index */
#define NFLAW 11

static u8 keep_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static s32 rs16(const u8 *img, u32 off) { s16 v; memcpy(&v, img + off, 2); return v; }

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls */
static s32 sp_model(const u8 *img, s32 mode, unsigned flaw) {
    s32 idx = flaw == 2 ? (s32)img[REC_OFF + 0xC] : (s32)(s8)img[REC_OFF + 0xC];
    u32 base, row;
    s32 kind, b1, x = rs16(img, PX_OFF), z = rs16(img, PZ_OFF), h2, h4, t;

    if (flaw == 1)
        mode = mode == 0 ? 1 : (mode == 1 ? 0 : mode);
    if (mode == 0)
        base = TAB0_OFF;
    else if (mode == 1 || (flaw == 10 && mode >= 2))
        base = TAB1_OFF;
    else
        base = TAB2_OFF;
    row = base + (u32)(idx * (flaw == 3 ? 3 : 6));
    kind = img[row];
    b1 = img[row + 1];
    h2 = rs16(img, row + 2);
    h4 = rs16(img, row + 4);
    if (kind == 0xFF && flaw != 9)
        return 0;
    if (kind != 1) {
        t = kind == 0 ? (h2 < x) : (x < h2);
        if (flaw == 4 && kind == 0)
            t = !t;
        if (flaw == 5 && kind != 0)
            t = !t;
        if (flaw == 11)
            t = 1;
        if (!t)
            return 0;
        if (b1 != 3 && b1 != 5)
            return 1;
        if (flaw == 7 && b1 == 5)
            return 1;
    }
    if (kind == 1 && flaw == 8)
        return z < h4;
    t = b1 == 3 ? (h4 < z) : (z < h4);
    return flaw == 6 && b1 == 3 ? !t : t;
}

static int run_case(const char *what, u32 seed, s32 mode, u8 idx, u8 kind, u8 b1, s32 x, s32 z, s32 h2, s32 h4, unsigned seen[NFLAW + 1]) {
    u32 j, s = seed * 2654435761u + 12345u, row;
    s32 want, got, wf;
    unsigned f;

    for (j = 0; j < PS1_RAM_SIZE; j++)
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    for (j = 0; j < 0x400; j++) { /* the table region: random bytes, so a wrong row reads something else */
        s = s * 1664525u + 1013904223u;
        ps1ram[TAB0_OFF - 0x300 + j] = (u8)(s >> 16);
    }
    ps1ram[REC_OFF + 0xC] = idx;
    {
        u16 v = (u16)x;
        memcpy(ps1ram + PX_OFF, &v, 2);
        v = (u16)z;
        memcpy(ps1ram + PZ_OFF, &v, 2);
    }
    row = (mode == 0 ? TAB0_OFF : (mode == 1 ? TAB1_OFF : TAB2_OFF)) + (u32)((s32)(s8)idx * 6);
    ps1ram[row] = kind;
    ps1ram[row + 1] = b1;
    {
        u16 v = (u16)h2;
        memcpy(ps1ram + row + 2, &v, 2);
        v = (u16)h4;
        memcpy(ps1ram + row + 4, &v, 2);
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    want = sp_model(keep_ram, mode, 0);
    got = st0b__Stg_lake_trigger_row_reached(ps1ram + REC_OFF, mode);

    if (got != want) {
        fprintf(stderr, "st0b Stg_lake_trigger_row_reached (%s, seed %u, mode %d idx %02X kind %02X b1 %02X x %d z %d h2 %d h4 %d): got %d, want %d\n", what, seed, mode, idx, kind, b1, x, z, h2, h4, got, want);
        return 0;
    }
    if (memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0b Stg_lake_trigger_row_reached (%s): a store\n", what);
        return 0;
    }
    if (got != 0 && got != 1) {
        fprintf(stderr, "st0b Stg_lake_trigger_row_reached (%s): result %d\n", what, got);
        return 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            wf = sp_model(keep_ram, mode, f);
            if (wf != want)
                seen[f]++;
        }
    return 1;
}

void functest_st0b_Stg_lake_trigger_row_reached(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x1D872B41u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 3000; i++) {
        u32 seed;
        s32 mode, x, z, h2, h4;
        u8 idx, kind, b1;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        mode = (s32)(NEXT() % 4u);
        mode -= (NEXT() % 8u == 0) ? 1 : 0;
        idx = (NEXT() % 3u == 0) ? (u8)NEXT() : (u8)(NEXT() % 6u);
        switch (NEXT() % 6u) {
        case 0: kind = 0; break;
        case 1: kind = 1; break;
        case 2: kind = 0xFF; break;
        case 3: kind = 2; break;
        default: kind = (u8)NEXT(); break;
        }
        switch (NEXT() % 5u) {
        case 0: case 1: b1 = 3; break;
        case 2: case 3: b1 = 5; break;
        default: b1 = (u8)NEXT(); break;
        }
        x = (s32)(NEXT() % 9u) - 4;
        z = (s32)(NEXT() % 9u) - 4;
        h2 = (s32)(NEXT() % 9u) - 4;
        h4 = (s32)(NEXT() % 9u) - 4;
        if (NEXT() % 9u == 0) { /* extremes: the halfword compare is signed */
            x = (NEXT() & 1u) ? -0x8000 : 0x7FFF;
            h2 = (NEXT() & 1u) ? -0x8000 : 0x7FFF;
        }
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, mode, idx, kind, b1, x, z, h2, h4, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0b Stg_lake_trigger_row_reached: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
