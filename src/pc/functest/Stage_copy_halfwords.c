/* Equivalence test of `Stage_copy_halfwords` (MATCHING since m7-swfix23) (src/main/game_8001F23C.c): copies a stage's list of halfwords from its source to its destination.
 * The expectation comes from the original asm, read instruction by instruction (Stage_copy_halfwords.s of the matching build's split):
 *
 *   - the stage's entry is 12 bytes at Stage_halfword_copies + 12 * stage (the index times 3, times 4): {count (word), source address, destination address};
 *   - the count is read as a signed word and the copy is skipped when it is zero or negative (blez), so 0, -1 and 0x80000000 copy nothing;
 *   - otherwise the loop runs i = 0, 1, ... while i < count (a signed compare, taken at the bottom after one pass): per element it loads the
 *     source word and the destination word from the entry *again*, loads the halfword (lhu) at source + 2 * i, stores it (sh) at destination + 2 * i,
 *     then re-reads the count for the compare. The copy is forward and one halfword at a time, so an overlapping destination above the source
 *     smears (dst = src + 2 gives the first halfword in every place), one below it copies like memmove;
 *   - the addresses are used as they are: KSEG0 or KSEG1 alike, any halfword alignment.
 *
 * Two independent expectations per call: (1) by construction: all 64 stages are wired to data of their own and the stage called must change
 * exactly its destination (count halfwords equal to its source, the rest of the region and the 63 other stages' regions keep their sentinel),
 * its source is intact, and a count of 0 or below changes nothing; for the smear and the three entry words as destination the expectation is spelled out
 * (below); (2) `asm_model()`, the asm's loop over a shadow copy of the whole RAM image, re-reading the entry like the asm does, for any case.
 * Neither calls the C. Synthetic data in `ps1ram` (the table at its data symbol's offset).
 *
 * The asm re-reads the entry's source and destination words on every element (before the halfword is loaded and stored) and the count after the store, so a
 * copy that writes into the stage's own table entry changes where the following elements are read and written: asserted below for the count word, the
 * destination word and the source word as the copy's destination (by construction, and by the model). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Stage_copy_halfwords(s32 stage);

#define TABLE_OFF 0x00089248u /* Stage_halfword_copies: entries of {count, src, dst} */
#define STAGES 64u
#define SRC_BASE 0x00190000u
#define DST_BASE 0x001A0000u
#define REGION 0x400u /* per stage, for its source and for its destination */

static u8 shadow[PS1_RAM_SIZE];

static u32 rng_state = 0x1F798u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}

static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static u16 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}

static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

/* the asm over a RAM image, `a0` the stage; every table word is read from the image at the point the asm reads it; addresses are KSEG0/KSEG1 */
static void asm_model(u8 *img, u32 a0) {
    u32 t0 = a0;
    u32 a3 = t0 << 1;
    u32 v0 = (a3 + t0) << 2;
    s32 count = (s32)rd32(img, TABLE_OFF + v0);
    u32 a2 = 0;
    if (count <= 0)
        return;
    do {
        u32 a1 = (a3 + t0) << 2;
        u32 v1 = a2 << 1;
        u32 src = rd32(img, TABLE_OFF + 4 + a1); /* D_8008924C */
        u32 dst = rd32(img, TABLE_OFF + 8 + a1); /* D_80089250 */
        u16 h = rd16(img, (src + v1) & PS1_RAM_MASK);
        wr16(img, (dst + v1) & PS1_RAM_MASK, h);
        a2 += 1;
        count = (s32)rd32(img, TABLE_OFF + a1);
    } while ((s32)a2 < count);
}

static u16 src_half(u32 stage, u32 i) { /* the source data: a formula */
    return (u16)((stage * 0x0101u) ^ (i * 0x9E37u) ^ 0x1234u);
}

static u16 sentinel(u32 stage, u32 i) {
    return (u16)(0xA5A5u ^ (stage * 0x0707u) ^ (i * 0x0101u));
}

/* wire the table and fill every stage's regions; `count_of`, `src_kseg1`, `src_odd`, `dst_odd` pick each entry's parameters */
static s32 entry_count[STAGES];
static u32 entry_src[STAGES], entry_dst[STAGES];

static void wire(void) {
    u32 k, i;
    for (k = 0; k < STAGES; k++) {
        u8 *t = ps1ram + TABLE_OFF + 12 * k;
        u32 so = SRC_BASE + k * REGION + ((k & 1) ? 2 : 0);              /* halfword aligned, 4-aligned on even stages */
        u32 d_o = DST_BASE + k * REGION + ((k & 2) ? 2 : 0);
        entry_src[k] = ((k % 3 == 2) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + so;   /* every third source is a KSEG1 address */
        entry_dst[k] = ((k % 5 == 4) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + d_o;
        /* PS1-layout: the record's words +4 (source) and +8 (destination), +0 the count */
        memcpy(t + 4, &entry_src[k], 4);
        memcpy(t + 8, &entry_dst[k], 4);
        memcpy(t, &entry_count[k], 4);
        for (i = 0; i < REGION / 2; i++) {
            wr16(ps1ram, SRC_BASE + k * REGION + 2 * i, src_half(k, i));
            wr16(ps1ram, DST_BASE + k * REGION + 2 * i, sentinel(k, i));
        }
    }
}

static void report(const char *what, u32 stage, u32 off, u32 got, u32 want) {
    fprintf(stderr, "Stage_copy_halfwords(%u): %s: RAM offset 0x%X got 0x%X, want 0x%X\n", stage, what, off, got, want);
}

/* One call of `stage` on the wired state (the caller may have changed entries); `construct`: check the by-construction image too */
static void run_case(u32 stage, int construct) {
    u32 k, i, off;
    int ok = 1;
    s32 count = (s32)rd32(ps1ram, TABLE_OFF + 12 * stage);
    u32 src_off = (rd32(ps1ram, TABLE_OFF + 12 * stage + 4)) & PS1_RAM_MASK;
    u32 dst_off = (rd32(ps1ram, TABLE_OFF + 12 * stage + 8)) & PS1_RAM_MASK;
    static u8 before[PS1_RAM_SIZE];

    memcpy(before, ps1ram, PS1_RAM_SIZE);
    memcpy(shadow, ps1ram, PS1_RAM_SIZE);
    asm_model(shadow, stage);

    Stage_copy_halfwords((s32)stage);

    for (off = 0; off < PS1_RAM_SIZE; off += 4)
        if (rd32(ps1ram, off) != rd32(shadow, off)) {
            report("the asm's loop", stage, off, rd32(ps1ram, off), rd32(shadow, off));
            ok = 0;
            break;
        }
    FT_CHECK(ok);

    if (construct) {
        ok = 1;
        /* no overlap of the copied ranges and none with the table: every other stage's regions are untouched, the called one's destination
         * holds the first `count` source halfwords (as they were before the call), then its sentinels */
        for (k = 0; k < STAGES && ok; k++)
            for (i = 0; i < REGION / 2; i++) {
                u32 d_at = DST_BASE + k * REGION + 2 * i;
                u16 want_d = rd16(before, d_at);
                if (k == stage) {
                    if (count > 0 && d_at >= dst_off && (d_at - dst_off) / 2 < (u32)count)
                        want_d = rd16(before, src_off + (d_at - dst_off));
                }
                if (rd16(ps1ram, d_at) != want_d || rd16(ps1ram, SRC_BASE + k * REGION + 2 * i) != rd16(before, SRC_BASE + k * REGION + 2 * i)) {
                    report("by construction", stage, d_at, rd16(ps1ram, d_at), want_d);
                    ok = 0;
                    break;
                }
            }
        FT_CHECK(ok);
    }
}

void functest_Stage_copy_halfwords(void) {
    static const s32 EDGE_COUNT[] = {0, 1, 2, 3, 4, 7, 8, 0x7F, 0x80, 0x81, 0xFF, 0x100, 0x101, 0x17F, 0x180, -1, -2, (s32)(1u << 31), 5};
    u32 k, i;
    u32 stage_a = 5, base;

    /* every stage, parameters of its own: the counts at their edges (first 19 stages), then random counts with a negative one in four */
    for (k = 0; k < STAGES; k++)
        entry_count[k] = k < sizeof(EDGE_COUNT) / sizeof(EDGE_COUNT[0]) ? EDGE_COUNT[k] : ((rng() & 3) == 0 ? -(s32)(rng() % 0x100) : (s32)(rng() % 0x181));
    wire();
    for (k = 0; k < STAGES; k++) { /* each call on freshly wired data: the earlier calls' destinations must not be seen */
        wire();
        run_case(k, 1);
    }

    /* the table's stride: the entry of stage k is the 12 bytes at 12 * k, so a stage's call must not use the neighbours' words: a table of one
     * entry only (stage 9 wired to a count, the others a count of 0 with a distinct source) */
    for (k = 0; k < STAGES; k++)
        entry_count[k] = k == 9 ? 4 : 0;
    wire();
    run_case(9, 1);
    for (k = 0; k < STAGES; k++)
        entry_count[k] = k == 10 ? 3 : 0; /* the neighbour above */
    wire();
    run_case(9, 1); /* stage 9 now has count 0: nothing changes anywhere */
    run_case(10, 1);

    /* overlap: forward copy one halfword at a time; stage 5, count 8, destination = source + 2 * delta (delta halfwords), by the model, and by
     * construction for delta = +1 (every destination halfword is the first source halfword) and delta = -1 (memmove's result) */
    for (k = 0; k < STAGES; k++)
        entry_count[k] = 0;
    entry_count[stage_a] = 8;
    base = SRC_BASE + stage_a * REGION + 0x100;
    for (i = 0; i < 9; i++) {
        static const int DELTAS[] = {-3, -2, -1, 0, 1, 2, 3, 7, 8};
        wire();
        wr32(ps1ram, TABLE_OFF + 12 * stage_a + 4, PS1_KSEG0_BASE + base);
        wr32(ps1ram, TABLE_OFF + 12 * stage_a + 8, PS1_KSEG0_BASE + (u32)((int)base + 2 * DELTAS[i]));
        run_case(stage_a, 0);
        if (DELTAS[i] == 1) {
            u32 j;
            int ok = 1;
            for (j = 0; j < 8; j++)
                if (rd16(ps1ram, base + 2 + 2 * j) != src_half(stage_a, 0x80)) /* the source halfword 0 sat at region offset 0x100 */
                    ok = 0;
            FT_CHECK(ok);
        }
        if (DELTAS[i] == -1) {
            u32 j;
            int ok = 1;
            for (j = 0; j < 8; j++)
                if (rd16(ps1ram, base - 2 + 2 * j) != src_half(stage_a, 0x80 + j))
                    ok = 0;
            FT_CHECK(ok);
        }
    }

    /* the count word is re-read after every element: stage 5 copies 6 halfwords {2, 0, ...} onto its own count word, whose low halfword becomes 2
     * after the first element, so the loop stops after two: the count is 2, the second halfword (0) went to the count's high half, and nothing
     * beyond the count word's 4 bytes changed */
    for (k = 0; k < STAGES; k++)
        entry_count[k] = 0;
    entry_count[stage_a] = 6;
    wire();
    {
        u32 cnt_addr = TABLE_OFF + 12 * stage_a;
        u32 srco = SRC_BASE + stage_a * REGION + 0x40;
        wr16(ps1ram, srco, 2);
        wr16(ps1ram, srco + 2, 0);
        for (i = 2; i < 8; i++)
            wr16(ps1ram, srco + 2 * i, 0x7777);
        wr32(ps1ram, TABLE_OFF + 12 * stage_a + 4, PS1_KSEG0_BASE + srco);
        wr32(ps1ram, TABLE_OFF + 12 * stage_a + 8, PS1_KSEG0_BASE + cnt_addr);
        run_case(stage_a, 0);
        FT_CHECK(rd32(ps1ram, cnt_addr) == 2);
        FT_CHECK(rd32(ps1ram, cnt_addr + 4) == PS1_KSEG0_BASE + srco);     /* the source word was not touched */
        FT_CHECK(rd32(ps1ram, cnt_addr + 8) == PS1_KSEG0_BASE + cnt_addr); /* nor the destination word */
    }

    /* the destination word as its own destination: stage 5, count 3, the source list {0x0100, 0x1111, 0x2222}, destination = the entry's destination
     * word (entry + 8). Element 0 stores 0x0100 into that word's low half, leaving its high half (the KSEG0 bits 0x8008): the destination is now
     * 0x80080100, so element 1 goes to 0x80080102 and element 2 to 0x80080104; the word at 0x80080100 keeps its low halfword (zero here) */
    for (k = 0; k < STAGES; k++)
        entry_count[k] = 0;
    entry_count[stage_a] = 3;
    wire();
    {
        u32 ent = TABLE_OFF + 12 * stage_a;
        u32 srco = SRC_BASE + stage_a * REGION + 0x40;
        wr16(ps1ram, srco, 0x0100);
        wr16(ps1ram, srco + 2, 0x1111);
        wr16(ps1ram, srco + 4, 0x2222);
        memset(ps1ram + 0x80100, 0, 16);
        wr32(ps1ram, ent + 4, PS1_KSEG0_BASE + srco);
        wr32(ps1ram, ent + 8, PS1_KSEG0_BASE + ent + 8);
        run_case(stage_a, 0);
        FT_CHECK(rd32(ps1ram, ent + 8) == ((PS1_KSEG0_BASE + ent + 8) & 0xFFFF0000u) + 0x0100u);
        FT_CHECK(rd16(ps1ram, 0x80100) == 0);
        FT_CHECK(rd16(ps1ram, 0x80102) == 0x1111);
        FT_CHECK(rd16(ps1ram, 0x80104) == 0x2222);
        memset(ps1ram + 0x80100, 0, 16);
    }

    /* the source word as the destination: stage 5, count 2, destination = the entry's source word (entry + 4), source list {0x0200, 0x7777}.
     * Element 0 stores 0x0200 into the source word's low half: the source is now 0x80190200 (the high half of the old one, 0x8019, stays), so element 1
     * reads the halfword at 0x80190202 (stage 0's source region, halfword 0x101), not the old list's second element, and stores it into entry + 6, the
     * source word's high half. The destination and count words are untouched */
    for (k = 0; k < STAGES; k++)
        entry_count[k] = 0;
    entry_count[stage_a] = 2;
    wire();
    {
        u32 ent = TABLE_OFF + 12 * stage_a;
        u32 srco = SRC_BASE + stage_a * REGION + 0x40;
        u16 second = src_half(0, 0x101); /* what the asm's element 1 reads */
        wr16(ps1ram, srco, 0x0200);
        wr16(ps1ram, srco + 2, 0x7777);
        wr32(ps1ram, ent + 4, PS1_KSEG0_BASE + srco);
        wr32(ps1ram, ent + 8, PS1_KSEG0_BASE + ent + 4);
        FT_CHECK(second != 0x7777); /* the case tells a re-read of the source word from a hoisted one */
        run_case(stage_a, 0);
        FT_CHECK(rd32(ps1ram, ent + 4) == (((u32)second << 16) | 0x0200u));
        FT_CHECK(rd32(ps1ram, ent + 8) == PS1_KSEG0_BASE + ent + 4);
        FT_CHECK(rd32(ps1ram, ent) == 2);
    }

    memset(ps1ram + TABLE_OFF, 0, 12 * STAGES);
    memset(ps1ram + SRC_BASE, 0, STAGES * REGION);
    memset(ps1ram + DST_BASE, 0, STAGES * REGION);
}
