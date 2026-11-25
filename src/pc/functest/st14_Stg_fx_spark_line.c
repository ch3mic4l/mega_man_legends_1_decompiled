/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `Stg_fx_spark_line` of the st14 overlay (FAKEMATCH(ps1-split) since m7-ovlpromo2; kept) (src/ovl/st14/text_801011D4.c; the C symbol of the PC build is st14__Stg_fx_spark_line): queues one shaded 3D line (code 0x52).
 * The st14 C takes two SVECTOR by value: end = {arg0 low, arg0 high, arg1} in a0/a1, start = {arg2 low, arg2 high, arg3} in a2/a3; the st1a copy two StgSparkPt
 * (the upper halves of a1/a3 are the pads, never read). The asm (Stg_fx_spark_line.s of the matching build's split, 248 bytes), in order; a0 = arg0, a1 = arg1 (a halfword, lhu), a2 = arg2, a3 = arg3 (a halfword, lh), arg4 = the byte at 0x30(sp) (lbu):
 *   - three calls of rand(), the k-th giving m_k = ((rand() & 7) + 6) * arg4 (arg4 masked to a byte once, before the first multiply); m_1 is kept first, m_2, m_3 follow;
 *   - slot = Effect_take_line_primitive() (no NULL check: the real function runs here, it queues the slot at D_800BE6D8[D_800988FC], counts it and moves the scratchpad cursor at 0x70 on by 0x20);
 *   - stores in the slot: +0x00 = arg2; +0x0C = 0x10101; +0x08 = arg0; +0x04 = ((m_1 & 0xFF) << 16) | ((m_2 & 0xFF) << 8) | 0x52000000 | (m_3 & 0xFF); +0x18 = 0xE1000020;
 *     +0x10 = ((s16)arg3 << 16) + (u16)arg1.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram and the scratchpad (rand is a scripted queue, the generic hook ft_gen_hook / FTG_RAND: the C must call it exactly
 * three times; Effect_take_line_primitive's effect is modelled from its description). The whole of ps1ram and of the scratchpad after the C must equal the model's. (2) By construction (independent of the
 * model): literal rows of the colour word and the z word, read straight from the slot. Model-only controls (each must differ from the asm model on at least three cases): the rand mask 0xF, the
 * bias 5, green and blue swapped, arg1 left out of the z word, arg1 sign-extended, red and blue swapped, the colour bytes unmasked, no tpage word, the white word 0x10100, arg0 and arg2 swapped, the code 0x50,
 * the rand results used in another order, no multiplication by arg4. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "ovl/stgsparkline.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st14__Stg_fx_spark_line(SVECTOR end, SVECTOR start, u8 bright);
void st1a__Stg_fx_spark_line(StgSparkPt, StgSparkPt, u8);

/* The argument registers of the asm as the C's two SVECTOR: a0/a1 the end point, a2/a3 the start point. */
static void call_line(void (*fn)(SVECTOR, SVECTOR, u8), u32 a0, u16 a1, u32 a2, s16 a3, u8 a4) {
    SVECTOR end = {(s16)(a0 & 0xFFFF), (s16)(a0 >> 16), (s16)a1, 0}, start = {(s16)(a2 & 0xFFFF), (s16)(a2 >> 16), a3, 0};
    fn(end, start, a4);
}

/* The st1a copy (still MATCHING) takes two StgSparkPt (include/ovl/stgsparkline.h): {arg0, arg1} and {arg2, arg3}. */
static void call_line_pt(void (*fn)(StgSparkPt, StgSparkPt, u8), u32 a0, u16 a1, u32 a2, s16 a3, u8 a4) {
    StgSparkPt end = {a0, (s16)a1, 0}, start = {a2, a3, 0};
    fn(end, start, a4);
}

#define COUNT 0x000988FCu /* D_800988FC */
#define LIST 0x000BE6D8u  /* D_800BE6D8 */
#define SLOT0 0x001F1000u /* the first slot: a synthetic offset in ps1ram */
#define NFLAW 13

static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], img_scr[PS1_SCRATCH_SIZE], alt_scr[PS1_SCRATCH_SIZE];
static u32 rq[3];
static int qi, extra;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static long long gen(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (kind == FTG_RAND) {
        if (qi < 3)
            return (long long)(s32)rq[qi++];
        extra++;
        return 0;
    }
    extra += 1000;
    return 0;
}

typedef struct {
    u32 r[3];
    u32 a0, a2;
    u16 a1;
    s16 a3;
    u32 a4w; /* the stack word: the byte in the low bits, garbage above */
    u32 slot; /* the slot's index */
    u32 count;
} In;

/* the asm on the image `im` and the scratchpad `sc`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, u8 *sc, const In *in, unsigned flaw) {
    u32 m[3], k, slot_off, cnt, cursor, rgb0, z;
    u32 a4 = in->a4w & 0xFF;
    u32 a0 = flaw == 10 ? in->a2 : in->a0, a2 = flaw == 10 ? in->a0 : in->a2;
    u8 *s;

    for (k = 0; k < 3; k++) {
        u32 rv = in->r[flaw == 12 ? 2 - k : k];

        m[k] = (rv & (flaw == 1 ? 0xFu : 7u)) + (flaw == 2 ? 5u : 6u);
        if (flaw != 13)
            m[k] *= a4;
    }
    cnt = rd32(im + COUNT);
    cursor = rd32(sc + 0x70); /* PS1-layout */
    slot_off = cursor & 0x1FFFFFu;
    wr32(im + LIST + 4 * cnt, cursor); /* Effect_take_line_primitive */
    wr32(im + COUNT, cnt + 1);
    wr32(sc + 0x70, cursor + 0x20); /* PS1-layout */
    s = im + slot_off;
    wr32(s + 0x00, a2);
    wr32(s + 0x0C, flaw == 9 ? 0x10100u : 0x10101u); /* PS1-layout */
    wr32(s + 0x08, a0); /* PS1-layout */
    if (flaw == 3)
        rgb0 = ((m[0] & 0xFF) << 16) | ((m[2] & 0xFF) << 8) | 0x52000000u | (m[1] & 0xFF);
    else if (flaw == 6)
        rgb0 = ((m[2] & 0xFF) << 16) | ((m[1] & 0xFF) << 8) | 0x52000000u | (m[0] & 0xFF);
    else if (flaw == 7)
        rgb0 = (m[0] << 16) | ((m[1] << 8) | 0x52000000u) | m[2];
    else
        rgb0 = ((m[0] & 0xFF) << 16) | (((m[1] & 0xFF) << 8) | (flaw == 11 ? 0x50000000u : 0x52000000u)) | (m[2] & 0xFF);
    wr32(s + 0x04, rgb0); /* PS1-layout */
    if (flaw != 8)
        wr32(s + 0x18, 0xE1000020u); /* PS1-layout */
    z = ((u32)(s32)in->a3 << 16) + (flaw == 5 ? (u32)(s32)(s16)in->a1 : flaw == 4 ? 0u : (u32)in->a1);
    wr32(s + 0x10, z); /* PS1-layout */
}

static int run_case(const char *what, const In *in, unsigned seen[NFLAW + 2], int member) {
    int ok = 1;
    unsigned f;
    u32 k, cursor = PS1_A(ps1ram + SLOT0) + 0x20 * in->slot;
    u8 *cur_word = g_scratch + 0x70;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    wr32(ps1ram + COUNT, in->count);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr32(cur_word, cursor);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    memcpy(img_scr, keep_scr, PS1_SCRATCH_SIZE);
    model(img, img_scr, in, 0);

    for (k = 0; k < 3; k++)
        rq[k] = in->r[k];
    qi = 0;
    extra = 0;
    ft_gen_hook = gen;
    if (member) call_line_pt(st1a__Stg_fx_spark_line, in->a0, in->a1, in->a2, in->a3, (u8)in->a4w);
    else call_line(st14__Stg_fx_spark_line, in->a0, in->a1, in->a2, in->a3, (u8)in->a4w);
    ft_gen_hook = NULL;

    if (qi != 3 || extra != 0) {
        fprintf(stderr, "st14 Stg_fx_spark_line (%s): rand called %d times (want 3), %d unexpected hook calls\n", what, qi + extra % 1000, extra / 1000);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st14 Stg_fx_spark_line (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(img_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st14 Stg_fx_spark_line (%s): the scratchpad differs\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            memcpy(alt_scr, keep_scr, PS1_SCRATCH_SIZE);
            model(alt, alt_scr, in, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || memcmp(alt_scr, img_scr, PS1_SCRATCH_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above */
typedef struct {
    In in;
    u32 rgb0, z;
} Lit;

static const Lit lits[] = {
    /* r0 r1 r2, a0, a2, a1, a3, a4w, slot, count */
    {{{0, 0, 0}, 0x11111111u, 0x22222222u, 0x0001, 0x0001, 1, 0, 0}, 0x52060606u, 0x00010001u},         /* 6 * 1 each */
    {{{7, 7, 7}, 0x11111111u, 0x22222222u, 0x0000, 0x0000, 2, 1, 5}, 0x521A1A1Au, 0x00000000u},         /* 13 * 2 = 0x1A */
    {{{1, 2, 3}, 0x00000000u, 0x00000000u, 0x5678, 0x1234, 0x10, 2, 9}, 0x52708090u, 0x12345678u},      /* 7, 8, 9 times 16 */
    {{{7, 6, 5}, 0xAAAAAAAAu, 0xBBBBBBBBu, 0xFFFF, -1, 0xFF, 0, 0xFF}, 0x52F3F4F5u, 0xFFFFFFFFu},        /* 13, 12, 11 times 255, masked; z all ones; the last queue entry */
    {{{0x12345678u, 0x1234567Fu, 0xFFFFFFF8u}, 0x01020304u, 0x05060708u, 0x0010, -2, 0x03, 3, 0x80}, 0x52122712u, 0xFFFE0010u}, /* rand & 7: 0, 7, 0 -> 6, 13, 6; times 3 */
    {{{3, 3, 3}, 0x01020304u, 0x05060708u, 0x0010, -2, 0xABCD0004u, 1, 0}, 0x52242424u, 0xFFFE0010u},     /* arg4 masked: 4 */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st14_Stg_fx_spark_line(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x2F6E1B35u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *sl = ps1ram + SLOT0 + 0x20 * lits[i].in.slot;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, &lits[i].in, NULL, 0));
        FT_CHECK(run_case(name, &lits[i].in, NULL, 1));
        if (rd32(sl + 4) != lits[i].rgb0 || rd32(sl + 0x10) != lits[i].z || rd32(sl) != lits[i].in.a2 || rd32(sl + 8) != lits[i].in.a0 || rd32(sl + 0xC) != 0x10101u || rd32(sl + 0x18) != 0xE1000020u) { /* PS1-layout */
            /* PS1-layout: sl +4, +0x10, +0, +8, +0xC, +0x18 */
            fprintf(stderr, "st14 Stg_fx_spark_line (%s): by construction: rgb0 %08X want %08X, z %08X want %08X\n", name, rd32(sl + 4), lits[i].rgb0, rd32(sl + 0x10), lits[i].z); /* PS1-layout */
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 3000; i++) {
        char name[32];
        In in;
        u32 lo, hi;

#define NEXT() rnd_next(&s)
        for (k = 0; k < 3; k++) {
            lo = NEXT(); hi = NEXT(); in.r[k] = lo ^ (hi << 12);
        }
        lo = NEXT(); hi = NEXT(); in.a0 = lo ^ (hi << 12);
        lo = NEXT(); hi = NEXT(); in.a2 = lo ^ (hi << 12);
        in.a1 = NEXT() % 4u == 0 ? (u16)(0xFFF0u + NEXT() % 16u) : (u16)NEXT();
        in.a3 = NEXT() % 4u == 0 ? (s16)(0x7FF0 + NEXT() % 32u) : (s16)NEXT();
        if (NEXT() % 3u == 0) in.a4w = NEXT() % 256u;
        else { hi = NEXT(); lo = NEXT(); in.a4w = (hi << 8) | (lo % 256u); }
        in.slot = NEXT() % 4u;
        in.count = NEXT() % 0x100u;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, &in, seen, 0));
        FT_CHECK(run_case(name, &in, NULL, 1));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st14 Stg_fx_spark_line: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
