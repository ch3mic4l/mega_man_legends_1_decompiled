/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values read by hand from the asm. */
/* Equivalence test of the effect handler `Stg_step_expanding_effect(a)` of the st07 overlay (src/ovl/st07/attract_demo.c; the C symbol of the PC build is st07__Stg_step_expanding_effect), 292 bytes.
 * The asm, in order:
 *   - byte 0 of the record: |= 2 when the byte D_800C4C50 is 1, else &= 0xFD;
 *   - n = the signed byte +0x0E; if n <= 0: Pool_release_small_effect(rec) (the pool free: the record's pending bit, masked by the in-use word, byte 0 cleared) and return;
 *   - byte +0x22 += 0x20 when n is 5, 10 or 15;
 *   - byte +0x0E = n - 1 (stored before the two halfwords);
 *   - halfword +0x1E = +0x1E - 1 - n / 3, halfword +0x24 = +0x24 + n / 6 + 1 (n / 3 and n / 6 truncated, n in 1..127).
 * Pool_release_small_effect is C in the main binary and runs for real; the model replays its effect (the record sits in the pool at 0x000A3B40 in the callee cases). The expectation is `model()`,
 * the asm in its order, on a copy of the whole of ps1ram; the C's whole image must equal it, and the scratchpad must not change. Independent of the model: `lit_row`, the stores as numbers.
 * Flawed models (the flag test inverted, the mask 0xFC, f22 only at 5 and 10, f22 also at 20, f22 += 0x10, n / 2 for f1E, n / 3 for f24, the +1 of f1E or of f24 missing, f1E raised instead
 * of lowered, f0E not decremented, f0E read as unsigned, the callee skipped) run on the same cases and each must differ from the asm model on at least three cases. */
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
void st07__Stg_step_expanding_effect(StgFx *a);

#define REC 0x001F0000u   /* a record outside the pool */
#define POOL 0x000A3B40u  /* the 0x48-byte record pool of Pool_take_small_effect / Pool_release_small_effect */
#define PEND 0x000988C8u  /* its pending words, one per bank of 32 */
#define USED 0x00098838u  /* its in-use words */
#define FLG 0x000C4C50u   /* D_800C4C50 */
#define NFLAW 14
#define NCASE 4000

static u8 pat_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *ram, u32 off) {
    return ram[off] | (u32)ram[off + 1] << 8 | (u32)ram[off + 2] << 16 | (u32)ram[off + 3] << 24;
}

static void wr32(u8 *ram, u32 off, u32 v) {
    ram[off] = (u8)v;
    ram[off + 1] = (u8)(v >> 8);
    ram[off + 2] = (u8)(v >> 16);
    ram[off + 3] = (u8)(v >> 24);
}

static s32 rd16s(const u8 *ram, u32 off) {
    return (s16)(ram[off] | (u32)ram[off + 1] << 8);
}

static void wr16(u8 *ram, u32 off, s32 v) {
    ram[off] = (u8)v;
    ram[off + 1] = (u8)(v >> 8);
}

/* the asm on a copy of the image; flaw 0 is the asm */
static void model(u8 *ram, u32 rec, unsigned flaw) {
    s32 n = (s8)ram[rec + 0x0E];
    s32 d3, d6;
    int hi = ram[FLG] == 1;

    if (flaw == 1)
        hi = !hi;
    if (hi)
        ram[rec] |= 2;
    else
        ram[rec] &= flaw == 2 ? 0xFC : 0xFD;
    if (flaw == 13)
        n = ram[rec + 0x0E];
    if (n <= 0) {
        if (flaw != 14) {
            u32 k = (rec - POOL) / 0x48, bank = (rec - POOL) / 0x900 * 4;
            u32 pend = rd32(ram, PEND + bank) | ((1u << 31) >> (k & 31));

            wr32(ram, PEND + bank, pend & rd32(ram, USED + bank));
            ram[rec] = 0;
        }
        return;
    }
    if (n == 5 || n == 10 || (n == 15 && flaw != 3) || (n == 20 && flaw == 4))
        ram[rec + 0x22] += flaw == 5 ? 0x10 : 0x20;
    d3 = (flaw == 11 ? n - 1 : n) / (flaw == 6 ? 2 : 3);
    d6 = n / (flaw == 7 ? 3 : 6);
    if (flaw != 12)
        ram[rec + 0x0E] = (u8)(n - 1);
    if (flaw == 10)
        wr16(ram, rec + 0x1E, rd16s(ram, rec + 0x1E) + 1 + d3);
    else
        wr16(ram, rec + 0x1E, rd16s(ram, rec + 0x1E) - (flaw == 8 ? 0 : 1) - d3);
    wr16(ram, rec + 0x24, rd16s(ram, rec + 0x24) + d6 + (flaw == 9 ? 0 : 1));
}

static int sf_run(const char *name, void (*fn)(StgFx *), u32 rec, const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    static u8 alt[PS1_RAM_SIZE];

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    model(exp_ram, rec, 0);
    fn((StgFx *)(ps1ram + rec));
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (exp_ram[k] != ps1ram[k]) {
                fprintf(stderr, "%s(%s): first difference at %X: got %02X, model %02X\n", name, what, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s(%s): the scratchpad changed\n", name, what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, pat_ram, PS1_RAM_SIZE);
            model(alt, rec, f);
            if (memcmp(alt, exp_ram, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

/* one literal row: the record at `rec` with kind 0xFF, f0E = n, f1E = 100, f22 = 0x10, f24 = 50, the flag byte as given; `want` is patched by hand */
static int lit_row(const char *name, void (*fn)(StgFx *), u32 rec, u8 flag, u8 n, const u8 *want_rec, u32 want_pend) {
    static u8 want[PS1_RAM_SIZE];
    int ok = 1;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    ps1ram[FLG] = flag;
    ps1ram[rec] = 0xFF;
    ps1ram[rec + 0x0E] = n;
    wr16(ps1ram, rec + 0x1E, 100);
    ps1ram[rec + 0x22] = 0x10;
    wr16(ps1ram, rec + 0x24, 50);
    wr32(ps1ram, PEND, 0);
    wr32(ps1ram, USED, 0xFFFFFFFFu);
    memcpy(want, ps1ram, PS1_RAM_SIZE);
    if (want_rec) { /* want_rec: the bytes +0, +0x0E, the halfword +0x1E, the byte +0x22 and the halfword +0x24 of the record */
        want[rec] = want_rec[0]; /* PS1-layout */
        want[rec + 0x0E] = want_rec[1]; /* PS1-layout */
        wr16(want, rec + 0x1E, want_rec[2] | (u32)want_rec[3] << 8); /* PS1-layout */
        want[rec + 0x22] = want_rec[4]; /* PS1-layout */
        wr16(want, rec + 0x24, want_rec[5] | (u32)want_rec[6] << 8); /* PS1-layout */
    }
    wr32(want, PEND, want_pend);
    fn((StgFx *)(ps1ram + rec));
    if (memcmp(want, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (want[k] != ps1ram[k]) {
                fprintf(stderr, "%s literal row n %u flag %u: first difference at %X: got %02X, want %02X\n", name, n, flag, k, ps1ram[k], want[k]);
                break;
            }
        ok = 0;
    }
    return ok;
}

static void run(const char *name, void (*fn)(StgFx *)) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x1B873593u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    {
        /* kind 0xFF -> 0xFF (flag 1) or 0xFD; f0E = n -> n - 1; f1E 100 -> 100 - 1 - n / 3; f22 0x10 (+ 0x20); f24 50 -> 50 + n / 6 + 1 */
        static const u8 n7[7] = {0xFF, 6, 97, 0, 0x10, 52, 0};         /* n 7: 7 / 3 = 2, 7 / 6 = 1 */
        static const u8 n5[7] = {0xFD, 4, 98, 0, 0x30, 51, 0};         /* n 5: f22 += 0x20, 5 / 3 = 1, 5 / 6 = 0 */
        static const u8 n15[7] = {0xFF, 14, 94, 0, 0x30, 53, 0};       /* n 15: 15 / 3 = 5, 15 / 6 = 2 */
        static const u8 n127[7] = {0xFD, 126, 57, 0, 0x10, 72, 0};     /* n 127: 127 / 3 = 42, 127 / 6 = 21 */
        static const u8 zero[7] = {0, 0, 100, 0, 0x10, 50, 0};         /* the pool free: byte 0 cleared, the rest as it was */
        static const u8 neg[7] = {0, 0x80, 100, 0, 0x10, 50, 0};       /* the same with f0E = -128 left in place */

        FT_CHECK(lit_row(name, fn, REC, 1, 7, n7, 0));
        FT_CHECK(lit_row(name, fn, REC, 0, 5, n5, 0));
        FT_CHECK(lit_row(name, fn, REC, 1, 15, n15, 0));
        FT_CHECK(lit_row(name, fn, REC, 2, 127, n127, 0));
        /* the pool free: record 3 of bank 0 (pending bit 0x10000000), with f0E 0 and with f0E 0x80 (-128) */
        FT_CHECK(lit_row(name, fn, POOL + 3 * 0x48u, 1, 0, zero, 0x10000000u));
        FT_CHECK(lit_row(name, fn, POOL + 3 * 0x48u, 0, 0x80, neg, 0x10000000u));
    }
    for (i = 0; i < NCASE; i++) {
        char what[32];
        u32 rec = REC;

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        for (k = 0; k < 0x48; k++)
            pat_ram[REC + k] = (u8)NEXT();
        for (k = 0; k < 0x48 * 64; k++)
            pat_ram[POOL + k] = (u8)NEXT();
        for (k = 0; k < 8; k++) {
            pat_ram[PEND + k] = (u8)NEXT();
            pat_ram[USED + k] = (u8)NEXT();
        }
        pat_ram[FLG] = NEXT() % 2u ? 1 : (u8)NEXT();
        if (NEXT() % 2u) /* the record in the pool (banks 0 and 1), where the callee frees it */
            rec = POOL + 0x48u * (NEXT() % 64u);
        {
            u32 sel = NEXT() % 8u;

            if (sel == 0)
                pat_ram[rec + 0x0E] = 0;
            else if (sel == 1)
                pat_ram[rec + 0x0E] = (u8)(0x80 + NEXT() % 0x80u);
            else if (sel == 2)
                pat_ram[rec + 0x0E] = (u8)(5 * (1 + NEXT() % 4u));
            else if (sel < 6)
                pat_ram[rec + 0x0E] = (u8)(1 + NEXT() % 127u);
        }
#undef NEXT
        snprintf(what, sizeof what, "random %u", i);
        FT_CHECK(sf_run(name, fn, rec, what, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "%s: the model-only control %u differs from the asm on %u cases\n", name, f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}

void functest_st07_Stg_step_expanding_effect(void) {
    run("st07 Stg_step_expanding_effect", st07__Stg_step_expanding_effect);
}
