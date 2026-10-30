/* DATA-OK: test fixtures, not game data. The hex literals are table addresses and record offsets read off the asm; the table words are formula values. */
/* Equivalence test of the FUNCTIONAL `func_8012B948` of the st05 overlay (src/ovl/st05/text_8012B314.c; the C symbol of the PC build is st05__func_8012B948). The expectation comes from the original
 * asm, read instruction by instruction: i = signed byte +0xF of the record; c = the word D_800C1BA0 + 48 * i (the fourth word of the sixteen-byte record 3 * i of D_800C1B94). With c = 3:
 * x = the word D_801379F8 + 52 * i minus (the record's word +0x48 & 0xFFFFFFFC); q = x / 15 as an unsigned division (the multiply by 0x88888889, high word, >> 3); the call is func_8005C224(word
 * D_80137A08 + 52 * i, plus q * q, signed 32-bit). Otherwise the call is func_8005C224(the word at D_801379FC + 52 * i + 4 * c). Exactly one call either way. The recording double is the generic hook
 * (wraps.h FTG_5C224); the tables are formula words, the record is a scratch one. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

void st05__func_8012B948(StgRec *r);

#define REC 0x00140000u
#define CNT 0x000C1BA0u /* D_800C1BA0 */
#define TAB 0x001379F8u /* D_801379F8 */
#define ROW 0x34u
#define CNT_SPAN 0xD0u

static u32 got[4];
static u32 ngot;

static long long gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_5C224) {
        if (ngot < 4) {
            got[ngot] = (u32)a;
        }
        ngot++;
    }
    return 0;
}

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

/* the asm's /15: multu by 0x88888889, high word, >> 3 */
static u32 div15(u32 x) {
    return (u32)(((unsigned long long)x * 0x88888889ull) >> 32) >> 3;
}

void functest_st05_func_8012B948(void) {
    /* the records are the 15 of D_800C1B94 (Rec16[15]), three per row: the row index is 0 to 4; a row past 4 (or -1) indexes it out of bounds (UB) */
    static const s8 I[] = {0, 1, 2, 3, 4};
    /* the count is a slot count, 0 to 3; a count past 3 would index f04[3] out of bounds (UB), so it is outside the tested domain */
    static const u32 C[] = {3, 0, 1, 2};
    static const u32 F48[] = {0, 1, 2, 3, 4, 0x1237, 1u << 31, 0xFFFFFFFFu};
    /* x = row word - (+0x48 & ~3), set so that x / 15 sits on and next to a multiple of 15 (a +0x48 not masked would move it) */
    static const u32 X[] = {0, 1, 14, 15, 105, 119, 15000, 15001};
    static u8 keep_rec[0x60], keep_cnt[CNT_SPAN + 0x40], keep_tab[15 * ROW + 2 * ROW];
    u32 ii, ci, fi, xi, k;
    const u32 tab0 = TAB - ROW;     /* room below the first row */
    const u32 cnt0 = CNT - 0x40;    /* margin below D_800C1BA0 */

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_cnt, ps1ram + cnt0, sizeof(keep_cnt));
    memcpy(keep_tab, ps1ram + tab0, sizeof(keep_tab));
    ft_gen_hook = gen;
    for (k = 0; k < sizeof(keep_tab) / 4; k++) {
        wr32(tab0 + 4 * k, 0x01010101u * (k + 1) ^ 0x5A5A1234u);
    }
    for (ii = 0; ii < sizeof(I); ii++) {
        for (ci = 0; ci < sizeof(C) / sizeof(C[0]); ci++) {
            for (fi = 0; fi < sizeof(F48) / sizeof(F48[0]); fi++) {
                for (xi = 0; xi < sizeof(X) / sizeof(X[0]); xi++) {
                    s32 i = I[ii];
                    u32 row = TAB + (u32)(i * (s32)ROW);
                    u32 want;

                    memset(ps1ram + REC, 0xA5, 0x60);
                    ps1ram[REC + 0xF] = (u8)i;
                    wr32(REC + 0x48, F48[fi]);
                    wr32(CNT + (u32)(i * 48), C[ci]);
                    wr32(row, (F48[fi] & ~3u) + X[xi]);
                    if (C[ci] == 3) {
                        u32 q = div15(rd32(row) - (F48[fi] & ~3u));

                        want = rd32(row + 0x10) + q * q;
                    } else {
                        want = rd32(row + 4 + 4 * C[ci]);
                    }
                    ngot = 0;
                    st05__func_8012B948((StgRec *)(ps1ram + REC));
                    FT_CHECK(ngot == 1);
                    FT_CHECK(got[0] == want);
                    FT_CHECK(rd32(REC + 0x48) == F48[fi]); /* the record is only read */
                }
            }
        }
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + cnt0, keep_cnt, sizeof(keep_cnt));
    memcpy(ps1ram + tab0, keep_tab, sizeof(keep_tab));
}
