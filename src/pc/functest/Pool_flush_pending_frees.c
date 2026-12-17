/* Equivalence test of the FUNCTIONAL `Pool_flush_pending_frees` (src/main/game_80031618.c): the pool frame's release step. It takes the eight "pending free" words
 * (clearing them) and clears those bits in the eight in-use words they belong to. Boot rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Pool_flush_pending_frees.s of the matching build's split):
 *
 *   - the eight pending words are loaded first, all of them, into eight registers (Pool_child_effect_pending, Pool_class20_pending, Pool_class40_pending, Pool_class60_pending, Pool_class80_pending,
 *     Pool_class80_pending_high, Pool_classC0_pending, Pool_classE0_pending), then the in-use word of the first pair is loaded, then all eight pending words are stored as zero;
 *     only after that the in-use words are read, one pair at a time, and written back as (in use) AND NOT (pending): a NOR with zero, then an AND;
 *   - the pairs, in order: pending Pool_child_effect_pending -> in use Pool_child_effect_in_use, Pool_class20_pending -> Pool_class20_in_use, Pool_class40_pending -> Pool_class40_in_use, Pool_class60_pending -> Pool_class60_in_use,
 *     Pool_class80_pending -> Pool_class80_in_use (bank 0 of the 64-record pool), Pool_class80_pending_high -> Pool_class80_in_use_high (bank 1), Pool_classC0_pending -> Pool_classC0_in_use, Pool_classE0_pending -> Pool_classE0_in_use;
 *   - the sixteen words are sixteen distinct addresses, so the order of the zeroing against the reads cannot matter, and no other byte is touched.
 *
 * Two independent expectations per call: (1) by construction, bit by bit: result bit b of in-use word k is 1 only when it was 1 and bit b of pending
 * word k was 0, written as a loop over the bits (no `~`/`&` on whole words); pending words end as 0; every other byte of the area keeps its sentinel;
 * (2) `asm_model()`, the asm's load/zero/nor/and sequence on a shadow image. Neither calls the C. Synthetic data at the symbols' offsets; every byte
 * of the area is a sentinel before the call, so a stray, missing or misplaced store (a pair swapped, a word not cleared, a neighbour touched) shows
 * in the full-image compare. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */

void Pool_flush_pending_frees(void);

#define AREA_LO 0x00097F00u /* the sixteen words lie in 0x987CC..0x98B64; margins on both sides */
#define AREA_LEN 0xD00u

static const u32 PENDING_OFF[8] = {0x98A60u, 0x9880Cu, 0x98B64u, 0x98808u, 0x988C8u, 0x988CCu, 0x98818u, 0x98A4Cu};
static const u32 INUSE_OFF[8] = {0x989F0u, 0x987E8u, 0x98B20u, 0x987CCu, 0x98838u, 0x9883Cu, 0x987ECu, 0x989CCu};

static u8 shadow[AREA_LEN];
static u8 want[AREA_LEN];

static u32 rng_state = 0x31AA4u;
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

/* the asm on a shadow image: all pending words are read, they are zeroed, then each pair is read, NOR/AND'ed and written */
static void asm_model(u8 *img) {
    u32 p[8], k;

    for (k = 0; k < 8; k++)
        p[k] = get32(img, PENDING_OFF[k] - AREA_LO);
    for (k = 0; k < 8; k++)
        put32(img, PENDING_OFF[k] - AREA_LO, 0);
    for (k = 0; k < 8; k++) {
        u32 notp = ~(0u | p[k]); /* NOR of zero and the pending word: its bits complemented */
        put32(img, INUSE_OFF[k] - AREA_LO, get32(img, INUSE_OFF[k] - AREA_LO) & notp);
    }
}

/* by construction: bit b stays set only if it was set and the pending bit was clear */
static u32 survive(u32 inuse, u32 pending) {
    u32 r = 0, b;

    for (b = 0; b < 32; b++)
        if (((inuse >> b) & 1u) && !((pending >> b) & 1u))
            r |= 1u << b;
    return r;
}

/* every byte of the area a sentinel, distinct per case, none of them 0 */
static void fill(u32 tag) {
    u32 i;
    for (i = 0; i < AREA_LEN; i++)
        ps1ram[AREA_LO + i] = (u8)(((i * 0x2F + tag * 0x51) & 0x7F) | 0x80);
}

static void run_case(const u32 pending[8], const u32 inuse[8], u32 tag) {
    u32 k;
    int ok;

    fill(tag);
    for (k = 0; k < 8; k++) {
        put32(ps1ram, PENDING_OFF[k], pending[k]);
        put32(ps1ram, INUSE_OFF[k], inuse[k]);
    }
    memcpy(shadow, ps1ram + AREA_LO, AREA_LEN);
    memcpy(want, ps1ram + AREA_LO, AREA_LEN);
    for (k = 0; k < 8; k++) {
        put32(want, PENDING_OFF[k] - AREA_LO, 0);
        put32(want, INUSE_OFF[k] - AREA_LO, survive(inuse[k], pending[k]));
    }

    asm_model(shadow);
    FT_CHECK(memcmp(shadow, want, AREA_LEN) == 0);

    Pool_flush_pending_frees();

    ok = memcmp(ps1ram + AREA_LO, want, AREA_LEN) == 0;
    if (!ok) {
        u32 j;
        fprintf(stderr, "Pool_flush_pending_frees: memory differs from the expected image (case %u)\n", tag);
        for (j = 0; j < AREA_LEN; j++)
            if (ps1ram[AREA_LO + j] != want[j]) {
                fprintf(stderr, "  +0x%X (0x%X): got 0x%02X want 0x%02X\n", j, AREA_LO + j, ps1ram[AREA_LO + j], want[j]);
                break;
            }
    }
    FT_CHECK(ok);
}

void functest_Pool_flush_pending_frees(void) {
    static const u32 EDGE[] = {0u, 1u, SIGN_BIT, 0xFFFFFFFFu, 0x7FFFFFFFu, 0xFFFFFFFEu, 0x55555555u, 0xAAAAAAAAu, 0x0000FFFFu, 0xFFFF0000u};
    enum { NEDGE = sizeof(EDGE) / sizeof(EDGE[0]) };
    u32 pending[8], inuse[8], tag = 1, i, j, k;

    memset(ps1ram + AREA_LO, 0, AREA_LEN);

    /* every pair of edge words in every pair of the eight, the other seven pairs random: the pair's own words and nothing else decide it */
    for (k = 0; k < 8; k++)
        for (i = 0; i < NEDGE; i++)
            for (j = 0; j < NEDGE; j++) {
                u32 q;
                for (q = 0; q < 8; q++) {
                    pending[q] = rng();
                    inuse[q] = rng();
                }
                pending[k] = EDGE[i];
                inuse[k] = EDGE[j];
                run_case(pending, inuse, tag++);
            }

    /* only pair k has anything pending (every in-use word all ones): exactly in-use word k loses those bits, the other seven are untouched, and
     * the pending words are zero afterwards */
    for (k = 0; k < 8; k++) {
        u32 q;
        for (q = 0; q < 8; q++) {
            pending[q] = 0;
            inuse[q] = 0xFFFFFFFFu;
        }
        pending[k] = (0x01234567u << k) | (1u << (4 * k));
        run_case(pending, inuse, tag++);
    }

    /* the pairs told apart: pending word k has the single bit k*4 set, every in-use word all ones, so in-use word m ends with exactly bit 4m clear */
    for (k = 0; k < 8; k++) {
        pending[k] = 1u << (4 * k);
        inuse[k] = 0xFFFFFFFFu;
    }
    run_case(pending, inuse, tag++);
    /* the same with the pending words reversed in order: a swap of two pairs in the C would not survive both */
    for (k = 0; k < 8; k++)
        pending[k] = 1u << (4 * (7 - k));
    run_case(pending, inuse, tag++);

    /* nothing pending: no in-use word changes; everything pending: every in-use word becomes 0 */
    for (k = 0; k < 8; k++) {
        pending[k] = 0;
        inuse[k] = rng();
    }
    run_case(pending, inuse, tag++);
    for (k = 0; k < 8; k++)
        pending[k] = 0xFFFFFFFFu;
    run_case(pending, inuse, tag++);

    /* random: a quarter of the words sparse, a quarter dense */
    for (i = 0; i < 400; i++) {
        for (k = 0; k < 8; k++) {
            pending[k] = rng();
            inuse[k] = rng();
            if (i % 4 == 1)
                pending[k] &= rng() & rng();
            if (i % 4 == 2)
                inuse[k] |= rng();
            if (i % 4 == 3)
                pending[k] |= rng();
        }
        run_case(pending, inuse, tag++);
    }
}
