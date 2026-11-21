/* DATA-OK: synthetic byte tables and fixtures, no game data.
 * Assembly model: +440 mask 0x40 alternates tables; signed life selects the
 * second table. Suppressed weights affect the modulus but the search still
 * sums the original weights. +A/+B clear, +9 selects an ID, +4B0 becomes 1
 * only for ID 5, and +4BC/+4BD track the ID and wrapping repeat byte. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

s32 st1a__St1a_choose_next_state(StgRec *);
#define REC 0x1e0000u
#define SIZE 0x600u
#define TAB 0x132ebcu
#define TSIZE 0x28u
static u8 initial[SIZE], expected[SIZE], tables[TSIZE], table_expected[TSIZE];
static u32 seed = 0x1c080u;
static u32 draw(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
/* PS1-layout: little-endian halfword bytes +0/+1 of the synthetic image. */
static u16 half(const u8 *p) { return (u16)(p[0] | (u32)p[1] << 8); }
/* PS1-layout: write both halfword bytes +0/+1 of the synthetic image. */
static void put(u8 *p, u16 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); }

/* Compute intervals from the instruction-selected table. This uses wide
 * integers: the five u8 weights cannot overflow the asm's signed halfwords. */
static unsigned model(void) {
    unsigned bank = 0, j, selected = 5, sum = 0, lower = 0, residue;
    u16 flags = half(initial + 0x440);
    int max_life = (s16)half(initial + 0xb0);
    int threshold = max_life >= 0 ? max_life / 2 : -((-max_life + 1) / 2);
    if (flags & 64) bank = (s16)half(initial + 0x6e) < threshold ? 16 : 8;
    memcpy(expected, initial, SIZE); memcpy(table_expected, tables, TSIZE);
    put(expected + 0x440, flags ^ 64);
    for (j = 0; j != 5; ++j) {
        unsigned w = tables[bank + j];
        if (initial[0x4bc] == tables[32 + j] && initial[0x4bd] >= 2) w = 0;
        table_expected[24 + j] = (u8)w;
        sum += w;
    }
    if (!sum) return 5; /* div-by-zero trap: outside the defined test domain */
    residue = half(initial + 0x442) % sum;
    for (j = 0; j != 5; ++j) {
        unsigned upper = lower + tables[bank + j];
        if (residue >= lower && residue < upper) { selected = j; break; }
        lower = upper;
    }
    FT_CHECK(selected < 5);
    expected[9] = tables[32 + selected]; expected[10] = expected[11] = 0;
    if (expected[9] == 5) put(expected + 0x4b0, 1);
    expected[0x4bd] = expected[9] == initial[0x4bc] ? (u8)(initial[0x4bd] + 1u) : 0;
    expected[0x4bc] = expected[9];
    return selected;
}

void functest_st1a_St1a_choose_next_state(void) {
    static const s16 life[] = {-32768, -1, 0, 1, 2, 32767};
    static const u8 counts[] = {0, 1, 2, 254, 255};
    static const u16 rolls[] = {0, 1, 254, 255, 256, 32767, 65535};
    u8 saved[SIZE], saved_tables[TSIZE];
    unsigned n, i, tested = 0, filtered_search_diff = 0;
    memcpy(saved, ps1ram + REC, SIZE); memcpy(saved_tables, ps1ram + TAB, TSIZE);
    for (n = 0; n < 7000; ++n) {
        unsigned selected, sum = 0, cumulative = 0, alternative = 5;
        u16 flags = (u16)draw(), roll;
        for (i = 0; i < SIZE; ++i) initial[i] = (u8)draw();
        for (i = 0; i < TSIZE; ++i) tables[i] = (u8)draw();
        for (i = 0; i < 5; ++i) {
            tables[32 + i] = (u8)(i == 3 ? 5 : i);
            if (n % 3 == 0) tables[i] = (u8)(i == 4 ? 255 : 0);
        }
        if (n < 5040) {
            unsigned c = n;
            flags = (u16)((flags & ~64u) | ((c % 2) * 64u)); c /= 2;
            put(initial + 0x6e, (u16)life[c % 6]); c /= 6;
            put(initial + 0xb0, (u16)life[c % 6]); c /= 6;
            initial[0x4bd] = counts[c % 5]; c /= 5;
            roll = rolls[c % 7];
        } else roll = (u16)draw();
        put(initial + 0x440, flags); put(initial + 0x442, roll);
        initial[0x4bc] = tables[32 + n % 5];
        selected = model(); if (selected == 5) continue;
        memcpy(ps1ram + REC, initial, SIZE); memcpy(ps1ram + TAB, tables, TSIZE);
        FT_CHECK(st1a__St1a_choose_next_state((StgRec *)(ps1ram + REC)) == 1);
        FT_CHECK(memcmp(expected, ps1ram + REC, SIZE) == 0);
        FT_CHECK(memcmp(table_expected, ps1ram + TAB, TSIZE) == 0);
        ++tested;
        /* Model-only control: searching the filtered scratch weights is a
         * tempting cleanup but differs from the actual unfiltered search. */
        for (i = 0; i < 5; ++i) sum += table_expected[24 + i];
        for (i = 0; i < 5; ++i) {
            cumulative += table_expected[24 + i];
            if (roll % sum < cumulative) { alternative = i; break; }
        }
        if (tables[32 + alternative] != expected[9]) ++filtered_search_diff;
    }
    FT_CHECK(tested > 6000); FT_CHECK(filtered_search_diff > 100);
    memcpy(ps1ram + REC, saved, SIZE); memcpy(ps1ram + TAB, saved_tables, TSIZE);
}
