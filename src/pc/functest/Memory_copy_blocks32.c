/* Equivalence test of the FUNCTIONAL `Memory_copy_blocks32` (src/main/game_80017618.c): copies `blocks` blocks of 32 bytes from `src` to `dst`.
 * The expectation comes from the original asm, read instruction by instruction (Memory_copy_blocks32.s of the matching build's split):
 *
 *   - a block is eight word loads from a0 + 0x00..0x1C into eight registers, then eight word stores to a1 + 0x00..0x1C: the whole block
 *     is read before any of it is stored, so a destination that overlaps the source block gets the old words (memmove semantics inside
 *     one block), while a later block reads what an earlier block's stores left behind;
 *   - then the count is decremented, both pointers advance by 0x20 and the loop repeats while the count is not zero: the test is at the
 *     bottom, so at least one block is copied (a count of 0 would run 2^32 times; it is not called);
 *   - the pointers are not touched otherwise: nothing before `src` and nothing at or after `dst + 32 * blocks` changes.
 *
 * Two independent expectations per call: (1) by construction, for a destination clear of the source the copied range equals the source's
 * words (a formula), the rest of the region keeps its sentinel pattern, and for one overlapping block the result is memmove's (done on a
 * snapshot, no loop of ours); (2) `asm_model()`, the asm's loads and stores on a shadow copy of the region, any overlap and block count.
 * Neither calls the C. The data is synthetic and lives in `ps1ram` at a fixed offset. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Memory_copy_blocks32(void *src, void *dst, s32 blocks);

#define REGION 0x00180000u /* RAM offset of the test region */
#define REGION_LEN 0x2000u
#define SRC_AT 0x400u      /* the source starts this far into the region; deltas of -0x100..+0x100 and 64 blocks (0x800) fit */

static u8 shadow[REGION_LEN];
static u8 snapshot[REGION_LEN];

static u32 rng_state = 0x176DC01u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void wr(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the asm on a byte image: a0 and a1 are offsets into it */
static void asm_model(u8 *img, u32 a0, u32 a1, u32 a2) {
    do {
        u32 r[8];
        unsigned k;
        for (k = 0; k < 8; k++)
            r[k] = rd(img + a0 + 4 * k);
        for (k = 0; k < 8; k++)
            wr(img + a1 + 4 * k, r[k]);
        a2 -= 1;
        a0 += 0x20;
        a1 += 0x20;
    } while (a2 != 0);
}

/* fill the region with a pattern that differs per word and per case (so that a copy of anything else is seen) */
static void fill(u32 tag) {
    u32 i;
    for (i = 0; i < REGION_LEN; i += 4)
        wr(ps1ram + REGION + i, (i * 0x9E3779B1u) ^ (tag * 0x85EBCA6Bu) ^ 0x5A5A0000u);
}

static void report_diff(const char *what, const u8 *got, const u8 *want, u32 src_off, u32 dst_off, u32 blocks) {
    u32 i;
    for (i = 0; i < REGION_LEN; i++)
        if (got[i] != want[i]) {
            fprintf(stderr, "Memory_copy_blocks32(src +0x%X, dst +0x%X, %u): %s: first difference at region offset 0x%X: got 0x%02X, want 0x%02X\n", src_off,
                    dst_off, blocks, what, i, got[i], want[i]);
            return;
        }
}

/* one call on a freshly filled region; `construct` selects the by-construction expectation (a destination clear of the source, or one block) */
static void run_case(u32 src_off, u32 dst_off, u32 blocks, u32 tag, int construct) {
    u8 *got = ps1ram + REGION;
    u32 bytes = 32 * blocks;
    int ok;

    fill(tag);
    memcpy(snapshot, got, REGION_LEN);
    memcpy(shadow, got, REGION_LEN);
    asm_model(shadow, src_off, dst_off, blocks);

    Memory_copy_blocks32(got + src_off, got + dst_off, (s32)blocks);

    ok = memcmp(got, shadow, REGION_LEN) == 0;
    if (!ok)
        report_diff("the asm's loads and stores", got, shadow, src_off, dst_off, blocks);
    FT_CHECK(ok);

    if (construct) {
        /* the expected image: the snapshot with the destination range replaced by the source's old bytes (what memmove does on the
         * snapshot: right for a clear destination for any count, and for one overlapping block) */
        memcpy(shadow, snapshot, REGION_LEN);
        memmove(shadow + dst_off, snapshot + src_off, bytes);
        ok = memcmp(got, shadow, REGION_LEN) == 0;
        if (!ok)
            report_diff("the by-construction image", got, shadow, src_off, dst_off, blocks);
        FT_CHECK(ok);
    }
}

void functest_Memory_copy_blocks32(void) {
    static const u32 COUNTS[] = {1, 2, 3, 4, 15, 16, 17, 64};
    static const int DELTAS[] = {-0x100, -0x24, -0x20, -0x1C, -0x10, -0x4, 0, 4, 0x10, 0x1C, 0x20, 0x24, 0x40, 0x100};
    unsigned c, d, k;
    u32 tag = 1;
    u32 bytes;

    memset(ps1ram + REGION, 0, REGION_LEN);

    /* a destination clear of the source (the ranges do not touch): the copy is exact, for every count; the destination before and after is intact */
    for (c = 0; c < sizeof(COUNTS) / sizeof(COUNTS[0]); c++) {
        bytes = 32 * COUNTS[c];
        run_case(SRC_AT, SRC_AT + bytes, COUNTS[c], tag++, 1);                                    /* just after (adjacent) */
        run_case(SRC_AT, SRC_AT + bytes + 0x20, COUNTS[c], tag++, 1);                             /* a gap after */
        run_case(SRC_AT + bytes, SRC_AT, COUNTS[c], tag++, 1);                                    /* just before */
    }

    /* every delta between source and destination, 1..4 blocks: the overlapping ones are where the block's read-before-store matters (delta
     * +4 smears a word by word copy; -4 does not); one block is also checked against memmove */
    for (d = 0; d < sizeof(DELTAS) / sizeof(DELTAS[0]); d++)
        for (c = 1; c <= 4; c++)
            run_case(SRC_AT, (u32)((int)SRC_AT + DELTAS[d]), c, tag++, c == 1);

    /* delta 0: the source over itself, nothing changes */
    run_case(SRC_AT, SRC_AT, 5, tag++, 1);

    /* random word offsets and counts, overlap or not */
    for (k = 0; k < 300; k++) {
        u32 s = SRC_AT + 4 * (rng() % 0x40);                        /* SRC_AT .. +0xFC */
        int delta = 4 * ((int)(rng() % 0x41) - 0x20);               /* -0x80 .. +0x80 */
        u32 n = 1 + rng() % 6;
        run_case(s, (u32)((int)s + delta), n, tag++, 0);
    }
}
