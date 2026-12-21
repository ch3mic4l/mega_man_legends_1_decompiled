/* Equivalence test of `Pool_take_class60_actor` (src/main/pool_alloc.c, MATCHING since m7-userpath24 r3, the test stays): takes the first free slot of the 32-slot pool Pool_class60_records (slots of
 * 0x10C bytes), in-use word Pool_class60_in_use: the first slot whose bit is clear is marked in use and its header fields are cleared, its address is
 * returned; 0 when all 32 are in use.
 * The expectation comes from the original asm, read instruction by instruction (Pool_take_class60_actor.s of the matching build's split):
 *
 *   - the in-use word is loaded once before the loop; the index i runs 0..31, the slot cursor starts at Pool_class60_records and advances 0x10C per index
 *     (in the delay slot of the loop branch, so after the compare);
 *   - slot i is free when the loaded word shifted left by i (variable shift) is not negative (signed branch on the sign): bit 31 - i clear;
 *   - on a free slot: the in-use word is loaded again, 0x80000000 >> i is shifted out, the words at +0x10 and +0x78 are zeroed, the in-use word
 *     or'ed with the bit is stored, then the halfword at +2, the words at +4, +0xC and +8 are zeroed, the byte at +6 gets 3 and the word at +0x74
 *     is zeroed (in the delay slot of the jump to the return); the slot's address is returned;
 *   - after 32 used slots the return value is zero and nothing has been written.
 *
 * Two independent expectations per call: (1) by construction: the expected slot is found by testing bit 31 - i of the word with a mask (no
 * shifted-sign trick), the expected image is the snapshot with the fields of that slot written and the in-use word with its bit set (for a full
 * word, nothing at all); (2) `asm_model()` runs the asm's loop on shadow copies. Neither calls the C. The return is a native pointer into
 * `ps1ram`. Synthetic data at the symbols' offsets; every byte of the two areas (the words around the in-use word and the pool with a margin on
 * both sides) is a sentinel that is neither 0 nor 3, so a stray, missing or misplaced store shows in the full-image compare.
 * Controls: a stray store (one byte of each window changed in copies of the expected image and of the C's result) is rejected by the
 * comparison; flawed models (slot stride 0x100, the bit taken from the wrong end, the low half of the word ignored, the byte +6 value 2, the
 * word +0x74 left out, slot 31 never offered, the stale bit not kept) are each rejected by the cases. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

u8 *Pool_take_class60_actor(void);

#define NSLOT 32
#define STRIDE 0x10Cu
#define POOL_OFF 0x0009CF88u       /* Pool_class60_records: 32 slots of 0x10C bytes */
#define POOL_LEN (NSLOT * STRIDE)
#define INUSE_OFF 0x000987CCu      /* Pool_class60_in_use */
#define AREA_LO (INUSE_OFF & ~0xFFu) /* the words around the in-use word */
#define AREA_LO_LEN 0x200u
#define AREA_HI ((POOL_OFF - 0x100u) & ~0xFu) /* the pool with margins on both sides */
#define AREA_HI_LEN (POOL_LEN + 0x220u)

static u8 shadow_lo[AREA_LO_LEN];
static u8 shadow_hi[AREA_HI_LEN];
static u8 want_lo[AREA_LO_LEN];
static u8 want_hi[AREA_HI_LEN];

static u32 rng_state = 0x31518u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static u32 get32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}

/* flawed models: 0 = the asm */
#define NWRONG 7
static int g_wrong;
static unsigned n_wrong_seen[NWRONG + 1];

/* the asm on shadow images; returns the slot's RAM offset or 0 */
static u32 asm_model(u8 *lo, u8 *hi) {
    u32 a2 = get32(lo, INUSE_OFF - AREA_LO); /* loaded once before the loop */
    u32 a1, slot = POOL_OFF;
    u32 stride = g_wrong == 1 ? 0x100u : STRIDE;
    u32 nslot = g_wrong == 6 ? NSLOT - 1 : NSLOT;

    for (a1 = 0; a1 < nslot; a1++, slot += stride) {
        s32 t = (s32)(a2 << a1);

        if (g_wrong == 2)
            t = (s32)(a2 >> a1) & 1 ? -1 : 0; /* the bit taken from the wrong end (bit i) */
        if (g_wrong == 3)
            t = (s32)((a2 & 0xFFFF0000u) << a1); /* the low half ignored */
        if (t >= 0) { /* the slot is free */
            u8 *s = hi + (slot - AREA_HI);
            u32 v = get32(lo, INUSE_OFF - AREA_LO); /* loaded again */

            v |= (1u << 31) >> a1;
            if (g_wrong == 7)
                v = (1u << 31) >> a1; /* the stale bits dropped */
            put32(s, 0x10, 0);
            put32(s, 0x78, 0);
            put32(lo, INUSE_OFF - AREA_LO, v);
            /* PS1-layout: slot header at +2, +4, +6, +8 and +0xC */
            memset(s + 2, 0, 2);
            put32(s, 4, 0);
            put32(s, 0xC, 0);
            put32(s, 8, 0);
            s[6] = g_wrong == 4 ? 2 : 3;
            if (g_wrong != 5)
                put32(s, 0x74, 0);
            return slot;
        }
    }
    return 0;
}

/* every byte of the area nonzero and not 3, distinct per case */
static void fill(u32 tag) {
    u32 i;
    for (i = 0; i < AREA_LO_LEN; i++)
        ps1ram[AREA_LO + i] = (u8)(((i * 0x2F + tag * 0x51) & 0x3F) | 0x40);
    for (i = 0; i < AREA_HI_LEN; i++)
        ps1ram[AREA_HI + i] = (u8)(((i * 0x2B + tag * 0x35) & 0x3F) | 0x40);
}

static int differs(const u8 *a_lo, const u8 *a_hi, const u8 *b_lo, const u8 *b_hi) {
    return memcmp(a_lo, b_lo, AREA_LO_LEN) != 0 || memcmp(a_hi, b_hi, AREA_HI_LEN) != 0;
}

/* returns 1 when the case passes (model == construction, C == construction) */
static int run_case(u32 in_use, u32 tag, int check_c) {
    int ok = 1;
    int want_slot = -1;
    unsigned i;
    u8 *ret = NULL;
    u32 slot;

    fill(tag);
    put32(ps1ram, INUSE_OFF, in_use);
    memcpy(shadow_lo, ps1ram + AREA_LO, sizeof(shadow_lo));
    memcpy(shadow_hi, ps1ram + AREA_HI, sizeof(shadow_hi));
    memcpy(want_lo, shadow_lo, sizeof(want_lo));
    memcpy(want_hi, shadow_hi, sizeof(want_hi));

    /* by construction: the first clear bit among bits 31 .. 32 - NSLOT */
    for (i = 0; i < NSLOT; i++)
        if (!(in_use & ((1u << 31) >> i))) {
            want_slot = (int)i;
            break;
        }
    if (want_slot >= 0) {
        u8 *s = want_hi + (POOL_OFF + STRIDE * (u32)want_slot - AREA_HI);

        put32(want_lo, INUSE_OFF - AREA_LO, in_use | ((1u << 31) >> want_slot));
        /* PS1-layout: slot fields at +2, +4, +6, +8, +0xC, +0x10, +0x74 and +0x78 */
        memset(s + 0x10, 0, 4);
        memset(s + 0x78, 0, 4);
        memset(s + 0x74, 0, 4);
        memset(s + 2, 0, 2);
        memset(s + 4, 0, 4);
        memset(s + 0xC, 0, 4);
        memset(s + 8, 0, 4);
        s[6] = 3;
    }

    /* the asm model on its own copy gives the same image and slot */
    slot = asm_model(shadow_lo, shadow_hi);
    ok &= (want_slot < 0 && slot == 0) || (want_slot >= 0 && slot == POOL_OFF + STRIDE * (u32)want_slot);
    ok &= !differs(shadow_lo, shadow_hi, want_lo, want_hi);
    if (!check_c)
        return ok;
    FT_CHECK(ok);

    ret = Pool_take_class60_actor();

    if (want_slot < 0)
        FT_CHECK(ret == NULL);
    else
        FT_CHECK(ret == ps1ram + POOL_OFF + STRIDE * (u32)want_slot);

    ok = !differs(ps1ram + AREA_LO, ps1ram + AREA_HI, want_lo, want_hi);
    if (!ok) {
        u32 j;
        fprintf(stderr, "Pool_take_class60_actor(in use 0x%08X): memory differs from the expected image (slot %d)\n", in_use, want_slot);
        for (j = 0; j < AREA_LO_LEN; j++)
            if (ps1ram[AREA_LO + j] != want_lo[j]) {
                fprintf(stderr, "  in-use area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_LO + j], want_lo[j]);
                break;
            }
        for (j = 0; j < AREA_HI_LEN; j++)
            if (ps1ram[AREA_HI + j] != want_hi[j]) {
                fprintf(stderr, "  pool area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_HI + j], want_hi[j]);
                break;
            }
    }
    FT_CHECK(ok);

    /* the collateral-store control: one byte of each window changed in copies of the asm model's result and of the C's result (the same byte): the
     * two copies still agree with each other and each differs from the independent expectation, so the comparison sees a stray store */
    {
        static u8 got_lo[AREA_LO_LEN], got_hi[AREA_HI_LEN], mod_lo[AREA_LO_LEN], mod_hi[AREA_HI_LEN];
        u32 q_lo = (tag * 7) % AREA_LO_LEN;
        u32 q_hi = (tag * 13) % AREA_HI_LEN;

        memcpy(got_lo, ps1ram + AREA_LO, sizeof(got_lo));
        memcpy(got_hi, ps1ram + AREA_HI, sizeof(got_hi));
        memcpy(mod_lo, shadow_lo, sizeof(mod_lo));
        memcpy(mod_hi, shadow_hi, sizeof(mod_hi));
        got_lo[q_lo] ^= 0x80;
        mod_lo[q_lo] ^= 0x80;
        FT_CHECK(!differs(got_lo, got_hi, mod_lo, mod_hi));
        FT_CHECK(differs(got_lo, got_hi, want_lo, want_hi));
        FT_CHECK(differs(mod_lo, mod_hi, want_lo, want_hi));
        got_lo[q_lo] ^= 0x80;
        mod_lo[q_lo] ^= 0x80;
        got_hi[q_hi] ^= 0x80;
        mod_hi[q_hi] ^= 0x80;
        FT_CHECK(!differs(got_lo, got_hi, mod_lo, mod_hi));
        FT_CHECK(differs(got_lo, got_hi, want_lo, want_hi));
        FT_CHECK(differs(mod_lo, mod_hi, want_lo, want_hi));
    }
    return 1;
}

/* the cases: every one the test runs, in a fixed order, through a callback so the flawed models are judged on the same list */
static unsigned run_all(int check_c, unsigned *failed) {
    static const u32 EDGE[] = {0u, (1u << 31), 0xC0000000u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x00000001u, 0x0000FFFFu, 0xFFFF0000u, 0xFFFFFFFEu,
                               0xAAAAAAAAu, 0x55555555u, 0xFFFE0000u, ((1u << 31) | 1u), 0xF0000000u, 0xFFFFFFF0u};
    unsigned i, k, n = 0;
    u32 tag = 1;

    rng_state = 0x31518u;
    for (i = 0; i < sizeof(EDGE) / sizeof(EDGE[0]); i++, n++)
        if (!run_case(EDGE[i], tag++, check_c))
            (*failed)++;

    /* the first i slots used (the top i bits set), then free: slot i (nothing for i == NSLOT); the low bits clear, set, and a pattern */
    for (i = 0; i <= NSLOT; i++) {
        u32 top = i == 0 ? 0u : (i >= 32 ? 0xFFFFFFFFu : ~(0xFFFFFFFFu >> i));

        n += 3;
        if (!run_case(top, tag++, check_c))
            (*failed)++;
        if (!run_case(top | (i < 32 ? 0x0000FFFFu >> (i < 16 ? i : 15) : 0u), tag++, check_c))
            (*failed)++;
        if (!run_case(top | (i < 32 ? 0x12345678u >> i : 0u), tag++, check_c))
            (*failed)++;
    }
    /* only slot i free among the 32, and only slot i used */
    for (i = 0; i < NSLOT; i++) {
        u32 own = (1u << 31) >> i;

        n += 2;
        if (!run_case(0xFFFFFFFFu & ~own, tag++, check_c))
            (*failed)++;
        if (!run_case(own, tag++, check_c))
            (*failed)++;
    }

    /* random words, and mostly full ones */
    for (k = 0; k < 400; k++, n++)
        if (!run_case(rng(), tag++, check_c))
            (*failed)++;
    for (k = 0; k < 200; k++, n++)
        if (!run_case(rng() | rng() | rng() | rng(), tag++, check_c))
            (*failed)++;
    return n;
}

void functest_Pool_take_class60_actor(void) {
    unsigned failed = 0, n, w;

    memset(ps1ram + AREA_LO, 0, AREA_LO_LEN);
    memset(ps1ram + AREA_HI, 0, AREA_HI_LEN);

    /* the flawed models, judged on the same cases (model against construction only): each must fail at least one */
    for (w = 1; w <= NWRONG; w++) {
        unsigned f = 0;

        g_wrong = (int)w;
        run_all(0, &f);
        n_wrong_seen[w] = f;
        FT_CHECK(f > 0);
    }
    g_wrong = 0;

    /* the asm model and the C on every case */
    n = run_all(1, &failed);
    FT_CHECK(failed == 0);
    FT_CHECK(n > 600);
}
