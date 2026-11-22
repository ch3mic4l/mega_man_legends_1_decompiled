/* Equivalence test of the FUNCTIONAL `Memory_range_clear` (src/main/game_80017618.c): fills the words with -1 from `first` up to and including `last`.
 * The expectation comes from the original asm, read instruction by instruction (Memory_range_clear.s of the matching build's split):
 *
 *   - the loop body is: store -1 (a constant kept in a register) to the word at a0; then the branch tests a1 against a0 as it was *before* the increment (the increment sits
 *     in the branch delay slot, which runs after the comparison) and loops while they differ;
 *   - so the word at `last` is stored (inclusive), the loop is a do-while (`first == last` stores exactly one word), and a pointer pair that never
 *     becomes equal would run on; the test only passes `last = first + 4 * k`, as the game does (the game passes the two ends of a RAM block);
 *   - nothing below `first` and nothing above `last` is touched; the stores are whole words.
 *
 * Two independent expectations per call: (1) by construction, the words at index [first, last] are 0xFFFFFFFF and every other word of the region keeps
 * its sentinel (computed index by index, no loop that fills); (2) `asm_model()`, the asm's loop (store, compare the old pointer, advance) on a
 * shadow copy. Neither calls the C. The data is synthetic and lives in `ps1ram` at a fixed offset. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Memory_range_clear(void *first, void *last);

#define REGION 0x00192000u
#define REGION_WORDS 0x600u
#define FIRST_AT 0x80u /* word index of the lowest `first` tried */

static u32 shadow[REGION_WORDS];

static u32 rng_state = 0x177E0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 *ram(void) {
    return (u32 *)(ps1ram + REGION);
}

/* the asm: word indices into the region */
static void asm_model(u32 *img, u32 a0, u32 a1) {
    for (;;) {
        u32 old = a0;
        img[a0] = 0xFFFFFFFFu;
        a0 += 1; /* the delay slot, after the compare below reads the old value */
        if (a1 == old)
            break;
    }
}

/* the sentinel word of an index and case: never 0xFFFFFFFF */
static u32 sentinel(u32 i, u32 tag) {
    return (((i + 1) * 0x9E3779B1u) ^ (tag * 0x85EBCA6Bu) ^ 0xC3000001u) & 0x7FFFFFFFu;
}

static void run_case(u32 first, u32 last, u32 tag) {
    u32 *w = ram();
    u32 i;
    int ok = 1, ok2 = 1;

    for (i = 0; i < REGION_WORDS; i++)
        w[i] = sentinel(i, tag);
    memcpy(shadow, w, sizeof(shadow));
    asm_model(shadow, first, last);

    Memory_range_clear(w + first, w + last);

    ok = memcmp(w, shadow, sizeof(shadow)) == 0;
    if (!ok)
        for (i = 0; i < REGION_WORDS; i++)
            if (w[i] != shadow[i]) {
                fprintf(stderr, "Memory_range_clear(first %u, last %u): the asm's stores: first difference at word %u: got 0x%08X, want 0x%08X\n", first, last, i,
                        w[i], shadow[i]);
                break;
            }
    FT_CHECK(ok);

    /* by construction: 0xFFFFFFFF exactly where first <= i <= last */
    for (i = 0; i < REGION_WORDS; i++) {
        u32 want = (i >= first && i <= last) ? 0xFFFFFFFFu : sentinel(i, tag);
        if (w[i] != want) {
            if (ok2)
                fprintf(stderr, "Memory_range_clear(first %u, last %u): by construction: word %u: got 0x%08X, want 0x%08X\n", first, last, i, w[i], want);
            ok2 = 0;
        }
    }
    FT_CHECK(ok2);
}

void functest_Memory_range_clear(void) {
    static const u32 LENS[] = {1, 2, 3, 4, 5, 15, 16, 17, 63, 64, 65, 255, 256, 257, 0x400};
    unsigned c, k;
    u32 tag = 1;

    memset(ps1ram + REGION, 0, REGION_WORDS * 4u);

    /* last = first + len - 1 words: one word (first == last, the do-while stores it), then lengths up to 0x400 words */
    for (c = 0; c < sizeof(LENS) / sizeof(LENS[0]); c++) {
        run_case(FIRST_AT, FIRST_AT + LENS[c] - 1, tag++);
        run_case(FIRST_AT + 1, FIRST_AT + LENS[c], tag++); /* the neighbours on both sides stay */
    }

    /* the first and the last word of the region, and a one-word call anywhere */
    run_case(0, 0, tag++);
    run_case(REGION_WORDS - 1, REGION_WORDS - 1, tag++);
    run_case(0, REGION_WORDS - 1, tag++);
    run_case(1, REGION_WORDS - 2, tag++);

    /* random ranges */
    for (k = 0; k < 200; k++) {
        u32 a = rng() % REGION_WORDS;
        u32 b = a + rng() % (REGION_WORDS - a);
        run_case(a, b, tag++);
    }
}
