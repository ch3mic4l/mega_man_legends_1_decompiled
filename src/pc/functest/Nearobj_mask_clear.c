/* Equivalence test of `Nearobj_mask_clear` (FUNCTIONAL until m7-userpath30, MATCHING since the -G0 cut; the test stays) (src/main/game_8003545C.c): takes one object out of the near-object mask, Nearobj_slot_mask &= ~(0x80000000 >> n).
 * From the original asm (Nearobj_mask_clear.s of the matching build's split), read instruction by instruction: v0 = 0x80000000 >> a0 (`srlv`: the shift count is the **low five
 * bits** of the register, so a byte count of 32 shifts by 0 and a negative one by (n & 31)), v1 = the word Nearobj_slot_mask, v1 &= ~v0, the word is stored back. Nothing else is
 * read or written, no register but v0 / v1 / at survives, nothing is called.
 *
 * Expectation: the model `asm_model()` below is that sequence over a copy of the window; the C (the real compiled function) runs on the same input and the whole window (the
 * mask word with 0x20 bytes before and after it) must equal the model's result. Rows: bit 31 (n = 0), bit 0 (n = 31), a middle bit, n = 32 (low five bits 0), a negative n
 * (-1 = 31, -128 = 0), each on the masks 0, 0xFFFFFFFF, 0x00FF00FF; then all 256 byte values on four mask words. Flawed models (each must disagree with the asm model somewhere
 * in the rows): the shift taken from the bottom (1 << n), OR instead of AND, the count taken as a signed value saturating at 31, the unmasked count (n beyond 31 clears nothing),
 * a store of the mask instead of the result. Collateral stores: the 0x20 bytes either side of the word are filled with a pattern and must stay. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "actorhelpers.h"

#include <stdio.h>
#include <string.h>

#define MASK_P 0x00098798u /* Nearobj_slot_mask */
#define WIN_LO (MASK_P - 0x20u)
#define WIN_LEN 0x44u

static u32 asm_model(u32 mask, s32 n, int flaw) {
    u32 v0 = (1u << 31) >> ((u32)n & 31u);
    u32 v1 = mask;

    switch (flaw) {
    case 1: v0 = 1u << ((u32)n & 31u); break;
    case 2: return mask | v0;
    case 3: v0 = (n >= 31 || n < 0) ? 1u : ((1u << 31) >> (u32)n); break;
    case 4: v0 = ((u32)n & 31u) != (u32)n ? 0u : v0; break;
    case 5: return mask;
    default: break;
    }
    return v1 & ~v0;
}

static int run(u32 mask, s32 n) {
    u8 want[WIN_LEN];
    u32 w, k;
    int ok;

    for (k = 0; k < WIN_LEN; k++)
        ps1ram[WIN_LO + k] = (u8)(0xC3u ^ (k * 7u));
    memcpy(ps1ram + MASK_P, &mask, 4);
    memcpy(want, ps1ram + WIN_LO, WIN_LEN);
    w = asm_model(mask, n, 0);
    memcpy(want + 0x20, &w, 4);

    Nearobj_mask_clear((s8)n);

    ok = memcmp(ps1ram + WIN_LO, want, WIN_LEN) == 0;
    if (!ok)
        fprintf(stderr, "Nearobj_mask_clear(%d) on 0x%08X: got 0x%08X want 0x%08X\n", (int)n, (unsigned)mask, (unsigned)*(u32 *)(ps1ram + MASK_P), (unsigned)w);
    FT_CHECK(ok);
    return ok;
}

void functest_Nearobj_mask_clear(void) {
    static const u32 masks[] = {0u, 0xFFFFFFFFu, 0x00FF00FFu, ((1u << 31) | 1u)};
    static const s32 rows[] = {0, 1, 7, 15, 24, 30, 31, 32, 33, 63, 127, -1, -2, -32, -33, -128};
    unsigned seen[6] = {0}, i, j;
    int f, n;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
        for (j = 0; j < sizeof masks / sizeof masks[0]; j++) {
            run(masks[j], rows[i]);
            for (f = 1; f <= 5; f++)
                if (asm_model(masks[j], rows[i], f) != asm_model(masks[j], rows[i], 0))
                    seen[f]++;
        }
    for (n = -128; n <= 127; n++)
        for (j = 0; j < sizeof masks / sizeof masks[0]; j++) {
            run(masks[j], n);
            for (f = 1; f <= 5; f++)
                if (asm_model(masks[j], n, f) != asm_model(masks[j], n, 0))
                    seen[f]++;
        }
    for (f = 1; f <= 5; f++)
        FT_CHECK(seen[f] >= 3); /* every flawed model is rejected at least three times */
    memset(ps1ram + WIN_LO, 0, WIN_LEN);
}
