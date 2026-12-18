/* DATA-OK: test fixtures, not game data. The hex literals are pool placements, in-use words and expected values derived by hand from the asm. */
/* Equivalence test of `Pool_take_child_effect_slot` (src/main/pool_alloc.c, MATCHING since m7-userpath24 r3, the test stays; 128 bytes, the play path's stop after Player_start_hit_effect, m7-userpath23): takes the first free slot of the
 * 16-slot pool Pool_child_effect_records (slots of 0x10C bytes), in-use word Pool_child_effect_in_use (bit 31 - n: slot n): the first slot whose bit is clear is marked in use and its header fields are cleared,
 * its address is returned; 0 when all 16 are in use. A sibling of Pool_take_class60_actor (32 slots, Pool_class60_records, Pool_class60_in_use), whose test it follows.
 * The expectation comes from the original asm, read instruction by instruction (Pool_take_child_effect_slot.s of the matching build's split):
 *
 *   - the in-use word is loaded once before the loop; the index i runs 0..15, the slot cursor starts at Pool_child_effect_records and advances 0x10C per index (in the delay slot of the loop branch);
 *   - slot i is free when the loaded word shifted left by i (variable shift) is not negative (signed branch on the sign): bit 31 - i clear; the low 16 bits of the word are never looked at;
 *   - on a free slot: the in-use word is loaded again, 0x80000000 >> i is shifted out, the words at +0x10 and +0x78 are zeroed, the in-use word or'ed with the bit is stored, then the
 *     halfword at +2, the words at +4, +0xC and +8 are zeroed, the byte at +6 gets 3 and the word at +0x74 is zeroed (in the delay slot of the jump to the return); the slot's address is
 *     returned;
 *   - after 16 used slots the return value is zero and nothing has been written. It is a leaf: no `jal`, no helper call to observe; its only inputs are the word and the pool.
 *
 * Expectations: (1) the literal rows `rows` (a hand-derived table: the in-use word, the slot taken or -1, the word after): the complete image (the whole RAM and scratchpad) = the entry
 * image plus exactly the stores of the row, compared byte for byte with the C's result and with the model's; `fi_control` on the pool window and the far-store controls (RAM +0x1F0010,
 * scratchpad +0x1F00, applied to both results) must be rejected; (2) `model()`, the asm instruction by instruction on the same bytes, equal to the C on the whole image and on the return
 * value; (3) the flawed models F_* (each reads or stores the way a careless reading of the asm would) must each differ from the C on at least three runs; (4) seeded random words (all
 * densities) with the first free slot counted per slot. Every byte of the pool and of the words around the in-use word is a sentinel that is neither 0 nor 3, so a stray, missing or
 * misplaced store shows in the full-image compare. */
#include "chain.h"
#include "fullmem.h"

#include "actorhelpers.h"

#define NSLOT 16
#define STRIDE 0x10Cu
#define POOL_OFF 0x000BFB20u  /* Pool_child_effect_records: 16 slots of 0x10C bytes */
#define POOL_LEN (NSLOT * STRIDE)
#define INUSE_OFF 0x000989F0u /* Pool_child_effect_in_use */
#define AREA_LO (INUSE_OFF & ~0xFFu) /* the words around the in-use word */
#define AREA_LO_LEN 0x200u
#define AREA_HI (POOL_OFF - 0x100u) /* the pool with margins on both sides */
#define AREA_HI_LEN (POOL_LEN + 0x200u)

enum {
    F_NONE,
    F_STRIDE,      /* slot stride 0x100 */
    F_BIT_END,     /* the bit tested from the wrong end (bit i) */
    F_BIT_OFF1,    /* the bit tested one place off (30 - i) */
    F_B6,          /* the byte +6 gets 2 */
    F_NO_74,       /* the word +0x74 left out */
    F_NO_78,       /* the word +0x78 left out */
    F_NO_10,       /* the word +0x10 left out */
    F_LAST_SLOT,   /* slot 15 never offered */
    F_STALE,       /* the stale bits dropped (the word is only the new bit) */
    F_RET_NEXT,    /* the next slot returned */
    F_NO_HALF2,    /* the halfword +2 left out */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the asm; returns the slot's RAM offset or 0 */
static u32 model(void) {
    u32 a2 = rd32(ps1ram + INUSE_OFF); /* loaded once before the loop */
    u32 a1, slot = POOL_OFF, stride = FL(F_STRIDE) ? 0x100u : STRIDE, nslot = FL(F_LAST_SLOT) ? NSLOT - 1 : NSLOT;

    for (a1 = 0; a1 < nslot; a1++, slot += stride) {
        s32 t = (s32)(a2 << (FL(F_BIT_OFF1) ? a1 + 1 : a1));

        if (FL(F_BIT_END))
            t = (s32)(a2 >> a1) & 1 ? -1 : 0;
        if (t >= 0) { /* the slot is free */
            u8 *s = ps1ram + slot;
            u32 v = rd32(ps1ram + INUSE_OFF); /* loaded again */

            v = (FL(F_STALE) ? 0u : v) | ((1u << 31) >> a1);
            /* PS1-layout: header fields at +0x10, +0x78, +2, +4, +0xC, +8, +6 and +0x74. */
            if (!FL(F_NO_10))
                wr32(s + 0x10, 0);
            if (!FL(F_NO_78))
                wr32(s + 0x78, 0);
            wr32(ps1ram + INUSE_OFF, v);
            if (!FL(F_NO_HALF2))
                memset(s + 2, 0, 2);
            wr32(s + 4, 0);
            wr32(s + 0xC, 0);
            wr32(s + 8, 0);
            s[6] = FL(F_B6) ? 2 : 3;
            if (!FL(F_NO_74))
                wr32(s + 0x74, 0);
            return FL(F_RET_NEXT) ? slot + STRIDE : slot;
        }
    }
    return 0;
}

#define TOPBIT (0x40000000u * 2u) /* bit 31: slot 0 */

typedef struct {
    u32 in_use;
    int slot; /* the slot taken, -1: none */
    u32 after;
} Row;

static const Row rows[] = {
    {0x00000000u, 0, TOPBIT},
    {TOPBIT, 1, 0xC0000000u},
    {0xC0000000u, 2, 0xE0000000u},
    {0xE0000000u, 3, 0xF0000000u},
    {0xF0000000u, 4, 0xF8000000u},
    {0xFFF00000u, 12, 0xFFF80000u},
    {0xFFFE0000u, 15, 0xFFFF0000u},
    {0xFFFF0000u, -1, 0xFFFF0000u},
    {0xFFFFFFFFu, -1, 0xFFFFFFFFu},
    {0xFFFF0001u, -1, 0xFFFF0001u},
    {0x7FFFFFFFu, 0, 0xFFFFFFFFu},
    {0x0000FFFFu, 0, TOPBIT | 0xFFFFu},
    {0xAAAA0000u, 1, 0xEAAA0000u},
    {0x55555555u, 0, 0xD5555555u},
    {0xBFFF0000u, 1, 0xFFFF0000u},
    {0xFFFF8000u, -1, 0xFFFF8000u},
    {0xFFFEFFFFu, 15, 0xFFFFFFFFu},
};

typedef struct {
    unsigned n_cases, n_none, n_far, n_far_ok;
    unsigned slot[NSLOT];
} Counts;
static Counts ct;
static unsigned row_fail;

static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;

/* the pool window and the words around the in-use word: sentinels that are neither 0 nor 3, distinct per case */
static void fill(u32 tag) {
    u32 i;

    for (i = 0; i < AREA_LO_LEN; i++)
        ps1ram[AREA_LO + i] = (u8)(((i * 0x2F + tag * 0x51) & 0x3F) | 0x40);
    for (i = 0; i < AREA_HI_LEN; i++)
        ps1ram[AREA_HI + i] = (u8)(((i * 0x2B + tag * 0x35) & 0x3F) | 0x40);
}

/* the model, then the C, from the entry image (taken now): fills im_m, im_c and the two results */
static void run_both(u32 in_use, u32 tag, u32 *rm, u8 **rc) {
    fm_load(&im_base);
    fill(tag);
    wr32(ps1ram + INUSE_OFF, in_use);
    fm_save(&im_entry);
    flaw = F_NONE;
    *rm = model();
    fm_save(&im_m);
    fm_load(&im_entry);
    *rc = Pool_take_child_effect_slot();
    fm_save(&im_c);
    fm_load(&im_entry);
}

static unsigned rej[F_NFLAW], flawruns[F_NFLAW];

/* a flawed model on the entry image: rejected when its image or its result differs from the C's */
static void run_flawed(int f, u8 *rc) {
    u32 r;
    int differs;

    flaw = f;
    r = model();
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    differs = !fm_equal(&im_f, &im_c) || (r == 0 ? rc != NULL : rc != ps1ram + r);
    if (differs)
        rej[f]++;
}

static void count_far(void) {
    ct.n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &ct.n_far);
}

static void row_run(const Row *x, u32 tag) {
    u32 rm;
    u8 *rc;
    int ok, f;
    u8 *s;

    run_both(x->in_use, tag, &rm, &rc);
    fm_copy(&im_want, &im_entry);
    wr32(im_want.ram + INUSE_OFF, x->after);
    if (x->slot >= 0) {
        s = im_want.ram + POOL_OFF + STRIDE * (u32)x->slot;
        /* PS1-layout: header fields at +0x10, +0x78, +0x74, +2, +4, +0xC, +8 and +6. */
        memset(s + 0x10, 0, 4);
        memset(s + 0x78, 0, 4);
        memset(s + 0x74, 0, 4);
        memset(s + 2, 0, 2);
        memset(s + 4, 0, 4);
        memset(s + 0xC, 0, 4);
        memset(s + 8, 0, 4);
        s[6] = 3;
    }
    ok = !fm_cmp("row", "the C", &im_want, &im_c) && !fm_cmp("row", "the model", &im_want, &im_m) &&
         (x->slot < 0 ? rm == 0 && rc == NULL : rm == POOL_OFF + STRIDE * (u32)x->slot && rc == ps1ram + rm);
    if (!ok)
        row_fail++;
    FT_CHECK(ok);
    FT_CHECK(fi_control(im_want.ram + AREA_HI, im_c.ram + AREA_HI, im_m.ram + AREA_HI, AREA_HI_LEN));
    FT_CHECK(fi_control(im_want.ram + AREA_LO, im_c.ram + AREA_LO, im_m.ram + AREA_LO, AREA_LO_LEN));
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, rc);
}

static u32 pick_word(void) {
    u32 t = rng() % 6;

    switch (t) {
    case 0:
        return (rng());
    case 1:
        return rng() | rng();
    case 2:
        return rng() | rng() | rng() | rng();
    case 3: {
        u32 top = rng() % 17; /* the top `top` slots used, the rest random */
        u32 mask = top == 0 ? 0u : ~(0xFFFFFFFFu >> top);

        return mask | (rng() & ~mask);
    }
    case 4:
        return rng() & rng();
    default:
        return 0xFFFF0000u | (rng() & 0xFFFFu);
    }
}

static void run_case(void) {
    u32 w = pick_word(), rm;
    u8 *rc;
    int ok, f;

    run_both(w, ct.n_cases + 100u, &rm, &rc);
    ok = fm_equal(&im_c, &im_m) && (rm == 0 ? rc == NULL : rc == ps1ram + rm);
    if (!ok) {
        fprintf(stderr, "random word 0x%08X: the C and the model differ\n", w);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
    }
    FT_CHECK(ok);
    if (rm == 0)
        ct.n_none++;
    else
        ct.slot[(rm - POOL_OFF) / STRIDE]++;
    if (ct.n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    if (ct.n_cases < 3000)
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(f, rc);
    ct.n_cases++;
}

void functest_Pool_take_child_effect_slot(void) {
    int i, f;
    static FmImg saved;
    unsigned nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < (int)nrows; i++)
        row_run(&rows[i], (u32)i + 1u);
    FT_CHECK(row_fail == 0);
    FT_CHECK(ct.n_far == 2 * nrows && ct.n_far_ok == ct.n_far);
    ch_seed(0x31598u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "80031598 counts: cases %u none %u slots", ct.n_cases, ct.n_none);
        for (i = 0; i < NSLOT; i++)
            fprintf(stderr, " %u", ct.slot[i]);
        fprintf(stderr, "\n");
    }
    FT_CHECK(ct.n_none > 300);
    for (i = 0; i < NSLOT; i++)
        FT_CHECK(ct.slot[i] > 50);
    FT_CHECK(ct.n_far > 700 && ct.n_far_ok == ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Pool_take_child_effect_slot: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Pool_take_child_effect_slot: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, ct.n_cases, ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
