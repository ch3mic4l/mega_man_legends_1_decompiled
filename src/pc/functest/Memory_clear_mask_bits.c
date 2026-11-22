/* Equivalence test of the FUNCTIONAL `Memory_clear_mask_bits` (src/main/game_80017618.c): clears in `dst` (64 words) every bit set in `src`.
 * The expectation comes from the original asm, read instruction by instruction (Memory_clear_mask_bits.s of the matching build's split):
 *
 *   - the end is src + 0x100 (a2) and the constant -1 sits in v0; the loop is a do-while over 64 words;
 *   - per word: t0 = *src, t1 = *dst, src advances 4, a3 = t0 & t1, a3 ^= -1, t1 &= a3, *dst = t1, and dst advances 4 in the branch delay slot;
 *     the loop ends when the (already advanced) src pointer equals the end;
 *   - so the result word is dst & ~(src & dst) = dst & ~src, and the words are handled in order, each read and written before the next is read:
 *     with the ranges overlapping, a later source word may be an earlier destination word already changed (src below dst) or one not yet
 *     changed (src above dst); with src == dst every word becomes zero (x & ~x).
 *
 * Two independent expectations per call: (1) by construction: every dst word equals dst_before & ~src_before for ranges that do not overlap
 * (the words just outside the 64 on both sides keep their sentinel); and for src == dst all zero; (2) `asm_model()`, the asm's loop over a
 * shadow copy of the region, for any overlap. Neither calls the C. Synthetic data in `ps1ram` at a fixed offset. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Memory_clear_mask_bits(s32 *src, s32 *dst);

#define REGION 0x00188000u
#define REGION_WORDS 0x300u
#define DST_AT 0x80u /* in words: the destination starts here; the source is placed relative to it */

static u32 shadow[REGION_WORDS];
static u32 before[REGION_WORDS];

static u32 rng_state = 0x1782Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static const u32 EDGE[] = {0x00000000u, 0x00000001u, (1u << 31), 0x7FFFFFFFu, 0xFFFFFFFFu,
                           0xAAAAAAAAu, 0x55555555u, 0xFFFF0000u, 0x0000FFFFu, 0xDEADBEEFu};
#define NEDGE 10u

static u32 *ram(void) {
    return (u32 *)(ps1ram + REGION);
}

/* the asm: word indices into the region */
static void asm_model(u32 *img, u32 a0, u32 a1) {
    u32 a2 = a0 + 0x40; /* addiu a2, a0, 0x100 (bytes) */
    do {
        u32 t0 = img[a0];
        u32 t1 = img[a1];
        u32 a3;
        a0 += 1;
        a3 = t0 & t1;
        a3 ^= 0xFFFFFFFFu;
        t1 &= a3;
        img[a1] = t1;
        a1 += 1; /* the delay slot, after the compare */
    } while (a2 != a0);
}

static void report(const char *what, u32 got_word, u32 want_word, u32 at, u32 src_w, u32 dst_w) {
    fprintf(stderr, "Memory_clear_mask_bits(src word %u, dst word %u): %s: word %u got 0x%08X, want 0x%08X\n", src_w, dst_w, what, at, got_word, want_word);
}

/* One call on a region filled by `init`; `construct`: the ranges do not overlap, so the by-construction image is checked as well */
static void run_case(u32 src_w, u32 dst_w, const u32 *init, int construct) {
    u32 i;
    int ok = 1;

    memcpy(ram(), init, sizeof(before));
    memcpy(before, init, sizeof(before));
    memcpy(shadow, init, sizeof(shadow));
    asm_model(shadow, src_w, dst_w);

    Memory_clear_mask_bits((s32 *)(ram() + src_w), (s32 *)(ram() + dst_w));

    for (i = 0; i < REGION_WORDS; i++)
        if (ram()[i] != shadow[i]) {
            report("the asm's loop", ram()[i], shadow[i], i, src_w, dst_w);
            ok = 0;
            break;
        }
    FT_CHECK(ok);

    if (construct) {
        ok = 1;
        for (i = 0; i < REGION_WORDS; i++) {
            u32 want = before[i];
            if (i >= dst_w && i < dst_w + 0x40)
                want = before[i] & ~before[src_w + (i - dst_w)];
            if (ram()[i] != want) {
                report("by construction", ram()[i], want, i, src_w, dst_w);
                ok = 0;
                break;
            }
        }
        FT_CHECK(ok);
    }
}

static void fill_edges(u32 *img, u32 c) {
    u32 i;
    for (i = 0; i < REGION_WORDS; i++)
        img[i] = EDGE[(i + c) % NEDGE]; /* guard words and both ranges take edge values; the shift moves the pairs around */
}

void functest_Memory_clear_mask_bits(void) {
    static u32 init[REGION_WORDS];
    static const int DELTAS[] = {-0x41, -0x40, -0x3F, -0x20, -2, -1, 0, 1, 2, 0x20, 0x3F, 0x40, 0x41};
    unsigned c, d, k;
    u32 i, a, b;

    /* every (src word, dst word) pair of edge values meets in some word i: src from edge a, dst from edge b, 100 cases, a clear source above */
    for (a = 0; a < NEDGE; a++)
        for (b = 0; b < NEDGE; b++) {
            for (i = 0; i < REGION_WORDS; i++)
                init[i] = 0xC0DE0000u + i; /* sentinels */
            for (i = 0; i < 0x40; i++) {
                init[DST_AT + 0x100 - 0x80 + i] = EDGE[(a + i) % NEDGE];   /* the source, at word 0x100.. (clear of the destination) */
                init[DST_AT + i] = EDGE[(b + 3 * i) % NEDGE];
            }
            run_case(DST_AT + 0x80, DST_AT, init, 1);
        }

    /* the source below the destination too (clear): same arithmetic, another address order */
    for (c = 0; c < NEDGE; c++) {
        fill_edges(init, c);
        run_case(0x00, DST_AT + 0x40, init, 1);    /* source words 0..0x3F, destination 0xC0.. */
        run_case(DST_AT + 0x80, 0x00, init, 1);    /* destination words 0..0x3F, source 0x100.. */
    }

    /* aliasing: src == dst gives zeros by construction (x & ~x); every other delta runs through the asm's in-order model */
    for (c = 0; c < NEDGE; c++) {
        fill_edges(init, c);
        run_case(DST_AT, DST_AT, init, 0);
        for (i = 0; i < 0x40; i++)
            FT_CHECK(ram()[DST_AT + i] == 0);
        FT_CHECK(ram()[DST_AT - 1] == init[DST_AT - 1] && ram()[DST_AT + 0x40] == init[DST_AT + 0x40]);
        for (d = 0; d < sizeof(DELTAS) / sizeof(DELTAS[0]); d++)
            run_case((u32)((int)DST_AT + DELTAS[d]), DST_AT, init, 0);
    }

    /* random words (all bits), random overlap */
    for (k = 0; k < 200; k++) {
        u32 sw, dw;
        for (i = 0; i < REGION_WORDS; i++)
            init[i] = rng();
        dw = DST_AT + (rng() % 0x40);
        sw = (u32)((int)dw + (int)(rng() % 0x101) - 0x80);
        run_case(sw, dw, init, 0);
        if (sw + 0x40 <= dw || sw >= dw + 0x40)
            run_case(sw, dw, init, 1);
    }

    memset(ram(), 0, sizeof(before));
}
