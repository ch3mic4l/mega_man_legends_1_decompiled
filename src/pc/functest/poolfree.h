/* The shared body of the tests of the two pool-free functions Pool_defer_class60_free (the 32-slot pool at Pool_class60_records) and Pool_defer_child_effect_free (the 16-slot pool at
 * Pool_child_effect_records): both are the same asm with other constants (slots of 0x10C bytes, the index the high word of (arg - base) * 0x07A44C6B shifted right
 * by 3, i.e. (arg - base) / 0x10C for every 32-bit difference; bit = 0x80000000 >> (index & 31) (srlv); pending = (pending | bit) & in_use, each
 * of the two stores a whole word, the in-use word loaded before the first store; then the byte at arg is zero). Three readings of every row:
 * the literal row (slot, byte offset into the slot, pending, in-use, expected pending, written by hand from the formula, the slot named by
 * its address), the asm model `pf_model` (the multiply, shift and masks on the complete image), and the C. The expected image of a row is the initial
 * snapshot of both windows (the two words' page and the pool with its 32 slots plus margin, every byte nonzero) with the pending word replaced by the
 * row's literal and the one byte zero: the unchanged bytes are compared too. Controls: a stray store applied to both results must be rejected by the
 * literal image (collateral); the fixture runner with a flawed model (the index shifted one more) must fail. */
#ifndef POOLFREE_H
#define POOLFREE_H

#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    void (*fn)(u8 *);
    u32 pool;    /* RAM offset of the pool's slot 0 */
    u32 pending; /* RAM offset of the pending word */
    u32 inuse;   /* RAM offset of the in-use word */
    u32 lo;      /* window around the two words */
    u32 slots;   /* slots of the pool (the test also uses the indices up to 31) */
} PfCfg;

#define PF_STRIDE 0x10Cu
#define PF_MAGIC 0x07A44C6Bu
#define PF_LO_LEN 0x400u
#define PF_HI_LEN 0x2400u /* 32 slots of 0x10C = 0x2180, and a margin */
#define PF_HI_MARGIN 0x100u

typedef struct {
    u32 slot, off, pending, inuse, want;
} PfRow;

/* by hand: bit 31 - slot of the pending word set, then and'ed with the in-use word */
static const PfRow pf_rows[] = {
    {0, 0x000, 0x00000000u, 0xFFFFFFFFu, 0x80000000u},
    {0, 0x10B, 0x00000001u, 0xFFFFFFFFu, 0x80000001u},
    {1, 0x001, 0x00000000u, 0xFFFFFFFFu, 0x40000000u},
    {5, 0x080, 0x0000FF00u, 0x0F00F000u, 0x0400F000u},
    {15, 0x10B, 0x12345678u, 0xFFFFFFFFu, 0x12355678u},
    {16, 0x000, 0xFFFF0000u, 0x0000FFFFu, 0x00008000u},
    {31, 0x000, 0x00000000u, 0xFFFFFFFFu, 0x00000001u},
    {31, 0x10B, 0xFFFFFFFEu, 0x00000001u, 0x00000001u},
    {7, 0x000, 0xFFFFFFFFu, 0x00000000u, 0x00000000u},
    {8, 0x100, 0x00000000u, 0x00800000u, 0x00800000u},
    {8, 0x100, 0x00000000u, 0xFF7FFFFFu, 0x00000000u},
    {20, 0x001, 0xA5A5A5A5u, 0xFFFFFFFFu, 0xA5A5ADA5u},
};

static u32 pf_rng_state;
static u32 pf_rng(void) {
    pf_rng_state ^= pf_rng_state << 13;
    pf_rng_state ^= pf_rng_state >> 17;
    pf_rng_state ^= pf_rng_state << 5;
    return pf_rng_state;
}

static u32 pf_get(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}

static void pf_put(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

/* the asm on the two windows (lo window at RAM offset c->lo, hi window at c->pool - PF_HI_MARGIN): `flaw` 1 shifts the index one more (the control) */
static void pf_model(const PfCfg *c, u8 *lo, u8 *hi, u32 arg_off, int flaw) {
    u32 x = arg_off - c->pool;                                  /* subu v0, a0, v0 */
    u32 hw = (u32)(((uint64_t)x * PF_MAGIC) >> 32);             /* multu; mfhi a2 */
    u32 idx = (hw >> 3) + (u32)flaw;                            /* srl v0, a2, 3 */
    u32 bit = 0x80000000u >> (idx & 31);                        /* lui v1, 0x8000; srlv v1, v1, v0 */
    u32 v = pf_get(lo, c->pending - c->lo);                     /* lw v0, pending */
    u32 a1 = pf_get(lo, c->inuse - c->lo);                      /* lw a1, in use */

    v |= bit;
    pf_put(lo, c->pending - c->lo, v);                          /* sw v0, pending */
    v &= a1;
    pf_put(lo, c->pending - c->lo, v);                          /* sw v0, pending */
    hi[arg_off - (c->pool - PF_HI_MARGIN)] = 0;                 /* sb zero, 0(a0) in the return's delay slot */
}

static void pf_fill(const PfCfg *c, u32 tag) {
    u32 i;

    for (i = 0; i < PF_LO_LEN; i++)
        ps1ram[c->lo + i] = (u8)(((i * 0x2F + tag * 0x51) & 0x7F) | 0x80);
    for (i = 0; i < PF_HI_LEN; i++)
        ps1ram[c->pool - PF_HI_MARGIN + i] = (u8)(((i * 0x2B + tag * 0x35) & 0x7F) | 0x80);
}

/* one case: returns the number of disagreements (the C, the model and the literal row against each other); `row_want` is the literal expected pending
 * word (by construction from the slot, pending and in-use word), checked by the caller's rows */
static int pf_case(const PfCfg *c, u32 slot, u32 off, u32 pending, u32 inuse, u32 want, u32 tag, int flaw, int quiet) {
    static u8 snap_lo[PF_LO_LEN], snap_hi[PF_HI_LEN];
    static u8 lit_lo[PF_LO_LEN], lit_hi[PF_HI_LEN];
    static u8 mod_lo[PF_LO_LEN], mod_hi[PF_HI_LEN];
    u32 arg_off = c->pool + PF_STRIDE * slot + off;
    int bad = 0;

    pf_fill(c, tag);
    pf_put(ps1ram, c->pending, pending);
    pf_put(ps1ram, c->inuse, inuse);
    memcpy(snap_lo, ps1ram + c->lo, PF_LO_LEN);
    memcpy(snap_hi, ps1ram + c->pool - PF_HI_MARGIN, PF_HI_LEN);

    /* the literal image: the snapshot, the pending word as the row says, the one byte zero */
    memcpy(lit_lo, snap_lo, PF_LO_LEN);
    memcpy(lit_hi, snap_hi, PF_HI_LEN);
    pf_put(lit_lo, c->pending - c->lo, want);
    lit_hi[arg_off - (c->pool - PF_HI_MARGIN)] = 0;

    /* the model on a copy */
    memcpy(mod_lo, snap_lo, PF_LO_LEN);
    memcpy(mod_hi, snap_hi, PF_HI_LEN);
    pf_model(c, mod_lo, mod_hi, arg_off, flaw);

    c->fn(ps1ram + arg_off);

    if (memcmp(lit_lo, mod_lo, PF_LO_LEN) || memcmp(lit_hi, mod_hi, PF_HI_LEN)) {
        bad++;
        if (!quiet)
            fprintf(stderr, "%s(slot %u +0x%X, pending 0x%08X, in use 0x%08X): the model differs from the literal row 0x%08X\n", c->name, slot, off,
                    pending, inuse, want);
    }
    if (memcmp(lit_lo, ps1ram + c->lo, PF_LO_LEN) || memcmp(lit_hi, ps1ram + c->pool - PF_HI_MARGIN, PF_HI_LEN)) {
        bad++;
        if (!quiet)
            fprintf(stderr, "%s(slot %u +0x%X, pending 0x%08X, in use 0x%08X): the C differs from the literal image\n", c->name, slot, off, pending,
                    inuse);
    }
    /* the collateral-store control: the same stray byte applied to the C's image and the model's, which still equal each other, must differ from the literal */
    if (!bad && !flaw) {
        u8 cl[PF_LO_LEN], ml[PF_LO_LEN];

        memcpy(cl, ps1ram + c->lo, PF_LO_LEN);
        memcpy(ml, mod_lo, PF_LO_LEN);
        cl[0x100] ^= 0x5A;
        ml[0x100] ^= 0x5A;
        if (memcmp(cl, ml, PF_LO_LEN) != 0 || memcmp(cl, lit_lo, PF_LO_LEN) == 0 || memcmp(ml, lit_lo, PF_LO_LEN) == 0)
            bad++;
    }
    return bad;
}

static void pf_run(const PfCfg *c) {
    static const u32 OFFS[] = {0, 1, 0x80, 0x10B};
    static const u32 WORDS[] = {0u, 0xFFFFFFFFu, 0x80000000u, 1u, 0xAAAAAAAAu, 0x55555555u, 0xFFFF0000u, 0x0000FFFFu};
    unsigned s, o, p, i, n = sizeof(pf_rows) / sizeof(pf_rows[0]);
    u32 tag = 1;
    int flawed_fail = 0;
    u32 seen = 0;

    pf_rng_state = c->pool | 1;
    memset(ps1ram + c->lo, 0, PF_LO_LEN);
    memset(ps1ram + c->pool - PF_HI_MARGIN, 0, PF_HI_LEN);

    /* the literal rows: model == literal == C */
    for (i = 0; i < n; i++)
        FT_CHECK(pf_case(c, pf_rows[i].slot, pf_rows[i].off, pf_rows[i].pending, pf_rows[i].inuse, pf_rows[i].want, tag++, 0, 0) == 0);

    /* the model-only control: the same rows with a flawed model must fail (the fixture runner sees it) */
    for (i = 0; i < n; i++)
        flawed_fail += pf_case(c, pf_rows[i].slot, pf_rows[i].off, pf_rows[i].pending, pf_rows[i].inuse, pf_rows[i].want, tag++, 1, 1) != 0;
    FT_CHECK(flawed_fail == (int)n - 1); /* all but row 8 (in use 0 hides the bit), where index + 1 gives the same word */

    /* every slot 0..31 at four byte offsets against the edge words; the expected pending word is the formula (bit 31 - slot) */
    for (s = 0; s < 32; s++)
        for (o = 0; o < 4; o++)
            for (p = 0; p < 8; p++) {
                u32 in0 = WORDS[(p + 3) % 8];
                u32 pend = WORDS[p];
                u32 bit = (1u << 31) >> s;

                FT_CHECK(pf_case(c, s, OFFS[o], pend, 0xFFFFFFFFu, pend | bit, tag++, 0, 0) == 0);
                FT_CHECK(pf_case(c, s, OFFS[o], pend, 0u, 0u, tag++, 0, 0) == 0);
                FT_CHECK(pf_case(c, s, OFFS[o], pend, in0, (pend | bit) & in0, tag++, 0, 0) == 0);
                seen |= 1u << s;
            }
    /* the slot's own bit in the in-use word: only it / all but it */
    for (s = 0; s < 32; s++) {
        u32 own = (1u << 31) >> s;

        FT_CHECK(pf_case(c, s, 0, 0u, own, own, tag++, 0, 0) == 0);
        FT_CHECK(pf_case(c, s, 0, 0u, ~own, 0u, tag++, 0, 0) == 0);
        FT_CHECK(pf_case(c, s, 0, 0xFFFFFFFFu, own, own, tag++, 0, 0) == 0);
        FT_CHECK(pf_case(c, s, 0, 0xFFFFFFFFu, ~own, ~own, tag++, 0, 0) == 0);
    }
    /* random words and offsets */
    for (i = 0; i < 600; i++) {
        u32 sl = pf_rng() % 32, of = pf_rng() % PF_STRIDE, pe = pf_rng(), iu = pf_rng();

        FT_CHECK(pf_case(c, sl, of, pe, iu, (pe | ((1u << 31) >> sl)) & iu, tag++, 0, 0) == 0);
    }
    FT_CHECK(seen == 0xFFFFFFFFu);
}

#endif
