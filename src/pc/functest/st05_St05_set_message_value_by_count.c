/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of the MATCHING `St05_set_message_value_by_count` of the st05 overlay (src/ovl/st05/text_8012B314.c; the C symbol of the PC build is st05__St05_set_message_value_by_count): the asm (204 bytes), step by step:
 *   - i = (s8)the byte at 0xF of the record; n = the word at 0x800C1BA0 + i * 0x30; row = 0x801379F8 + i * 0x34.
 *   - n == 3: q = (row.w0 - (the record's word at 0x48 & ~3)) / 15, unsigned (multu 0x88888889, srl 3); Moji_set_price(row.w10 + q * q).
 *   - otherwise: Moji_set_price(the word at row + 4 + n * 4). Nothing is stored; n is 0..3 (the game's count stops at 3).
 *
 * Expectations. (1) `lits`: rows written by hand (n, row words, the record's word, the entry index). (2) `model()`: the asm on ps1ram; Moji_set_price (a recording double, FTG_5C224) must be called once
 * with the model's value, and ps1ram and the scratchpad must stay as they were. Model-only controls (each must differ from the asm model on at least three cases): the index unsigned, q not squared,
 * the word not masked with ~3, the divisor 16, a signed division, w10 left out, the word at row + 8 + n * 4, the count table stride 0x34, the word read from 0x44, n == 2 for n == 3, w0 and w10 swapped. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st05__St05_set_message_value_by_count(StgRec *obj);

#define O_REC 0x001F0000u /* the record passed in */
#define O_CNT 0x000C1BA0u /* the count table, 0x30-byte records */
#define O_ROW 0x001379F8u /* limit[3] of row 0 of St05_timed_trial_courses (rows of 0x34 bytes) */

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static int n_calls;
static s32 got_value;

static u32 r32(const u8 *ram, u32 o) {
    return (u32)ram[o] | (u32)ram[o + 1] << 8 | (u32)ram[o + 2] << 16 | (u32)ram[o + 3] << 24;
}

static void w32(u8 *ram, u32 o, u32 v) {
    ram[o] = (u8)v;
    ram[o + 1] = (u8)(v >> 8);
    ram[o + 2] = (u8)(v >> 16);
    ram[o + 3] = (u8)(v >> 24);
}

static long long hook(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_5C224) {
        n_calls++;
        got_value = (s32)a;
    }
    return 0;
}

/* the asm on ram; flaw 0 is the asm, 1.. the model-only controls */
static u32 model(const u8 *ram, unsigned flaw) {
    s32 i = flaw == 1 ? (s32)ram[O_REC + 0xF] : (s32)(s8)ram[O_REC + 0xF];
    u32 n = r32(ram, O_CNT + (u32)i * (flaw == 8 ? 0x34u : 0x30u));
    u32 row = O_ROW + (u32)i * 0x34u;
    u32 w = r32(ram, O_REC + (flaw == 9 ? 0x44u : 0x48u));
    u32 w0 = r32(ram, row), w10 = r32(ram, row + 0x10), q, d;

    if (flaw == 11) {
        u32 t = w0;

        w0 = w10;
        w10 = t;
    }
    if (n == (flaw == 10 ? 2u : 3u)) {
        d = w0 - (flaw == 3 ? w : (w & ~3u));
        if (flaw == 5)
            q = (u32)((s32)d / 15);
        else
            q = d / (flaw == 4 ? 16u : 15u);
        if (flaw == 2)
            return w10 + q;
        if (flaw == 6)
            return q * q;
        return w10 + q * q;
    }
    return r32(ram, row + (flaw == 7 ? 8u : 4u) + (n & 3u) * 4); /* the mask only keeps a wrong-stride control in range */
}

#define NFLAW 11

static int sf_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    u32 want;

    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    want = model(keep_ram, 0);
    n_calls = 0;
    got_value = 0;
    ft_gen_hook = hook;
    st05__St05_set_message_value_by_count((StgRec *)(ps1ram + O_REC));
    ft_gen_hook = NULL;
    if (n_calls != 1 || (u32)got_value != want) {
        fprintf(stderr, "st05 St05_set_message_value_by_count(%s): %d calls, value 0x%X, model 0x%X\n", what, n_calls, (unsigned)got_value, (unsigned)want);
        ok = 0;
    }
    if (memcmp(keep_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st05 St05_set_message_value_by_count(%s): a store\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++)
            if (model(keep_ram, f) != want)
                seen[f]++;
    return ok;
}

/* one case: the entry index, its count and the row words, the record's word at 0x48 */
static void set_case(u8 *ram, int idx, u32 n, u32 w0, u32 w10, u32 w) {
    u32 row;

    ram[O_REC + 0xF] = (u8)idx;
    idx = (s8)idx; /* the asm sign-extends the byte */
    row = O_ROW + (u32)idx * 0x34u;
    w32(ram, O_CNT + (u32)idx * 0x30u, n);
    w32(ram, row, w0);
    w32(ram, row + 0x10, w10);
    w32(ram, O_REC + 0x48, w);
}

/* written by hand: idx, n, w0, w10, w */
static const u32 lits[][5] = {
    {0, 3, 150, 7, 0},          /* q = 10, 7 + 100 */
    {0, 3, 150, 7, 3},          /* the low bits masked off */
    {0, 3, 152, 7, 4},          /* 148 / 15 = 9 */
    {1, 3, 0x1000, 0x20, 0x10}, /* (0x1000 - 0x10) / 15 */
    {2, 3, 5, 1, 100},          /* w0 < w: the unsigned quotient is huge */
    {3, 0, 0, 0, 0},            /* n == 0: the word at row + 4 */
    {3, 1, 0, 0, 0},            /* n == 1: the word at row + 8 */
    {4, 2, 0, 0, 0},            /* n == 2: the word at row + 0xC */
    {0xFF, 3, 0x2000, 3, 0x40}, /* index -1 */
    {0x80, 3, 0x2000, 3, 0x40}, /* index -128 */
    {0x7F, 3, 0x2000, 3, 0x40}, /* index 127 */
    {0x81, 1, 0, 0, 0},         /* index -127, n == 1 */
};

void functest_st05_St05_set_message_value_by_count(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x2F6B91C5u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
#define NEXT() (s ^= s << 13, s ^= s >> 17, s ^= s << 5, s)
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)NEXT();
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];

        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, (int)lits[i][0], lits[i][1], lits[i][2], lits[i][3], lits[i][4]);
        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(sf_run(name, NULL));
    }
    for (i = 0; i < 600; i++) {
        char name[32];
        int idx;
        u32 n, w0, w10, w, r0, r1, r2;

        /* a fresh pattern for the tables and the record */
        for (k = 0; k < 0x2000; k++)
            pat_ram[O_ROW - 0x1000 + k] = (u8)NEXT();
        for (k = 0; k < 0x1000; k++)
            pat_ram[O_CNT - 0x800 + k] = (u8)NEXT();
        for (k = 0; k < 0x60; k++)
            pat_ram[O_REC + k] = (u8)NEXT();
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        idx = (int)(NEXT() % 256u);
        n = NEXT() % 4u;
        w10 = NEXT();
        w = NEXT();
        /* about half of the n == 3 cases with w0 above w (no wrap), the rest random */
        r0 = NEXT();
        r1 = NEXT();
        r2 = NEXT();
        w0 = r0 % 2u ? (w & ~3u) + (r1 % 0x10000u) : (r1 << 4 ^ r2);
        set_case(ps1ram, idx, n, w0, w10, w);
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, seen));
    }
#undef NEXT
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st05 St05_set_message_value_by_count: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
