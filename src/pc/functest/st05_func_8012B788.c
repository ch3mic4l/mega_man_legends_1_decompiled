/* DATA-OK: test fixtures, not game data. The hex literals are record offsets read off the asm and ps1ram offsets of scratch buffers; every value is generated. */
/* Equivalence test of the FUNCTIONAL `func_8012B788` of the st05 overlay (src/ovl/st05/text_8012B314.c; the C symbol of the PC build is st05__func_8012B788). The expectation is a model written
 * from the original asm, instruction by instruction. r = the stage record, p = PL_WORK (D_800B51B0): the list is the word D_801379E4 + 52 * (signed byte r+0xF), six-byte entries {s16 x, s16 z, u8 sub,
 * u8 flat} ended by x == 0. For entry i (counted from 0): n = sub + 1; flat == 0: mid = (p.z + p.z2) >> 1 (halfwords at +0x18 and +0x30), the entry is near when z - 64n <= mid <= z + 64n, then
 * a = (s16)(x - p.x2), b = (s16)(x - r.x) with p.x2 the halfword at +0x2C and r.x the one at r+0x14; flat != 0: mid = (p.x + p.x2) >> 1 (+0x14, +0x2C), near when x - 64n <= mid <= x + 64n, then
 * a = (s16)(z - p.z2), b = (s16)(z - r.z) with r.z the halfword at r+0x18. A near entry is hit when a * b < 0 or a == 0; any other entry goes on. The first hit decides: i == (signed byte r+0xC) -> that byte
 * becomes i's byte + 1 and the result is 2 when the next entry's x is 0, else 3; any other i -> 1. The list's end gives 0. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

u8 st05__func_8012B788(StgRec *r);

#define REC 0x00140000u
#define PLW 0x000B51B0u /* PL_WORK */
#define TAB 0x001379E4u /* D_801379E4 */
#define LST 0x00160000u /* the lists */
#define PLSPAN 0x40u
#define RECSPAN 0x60u
#define TABSPAN (2 * 52 + 4)
#define LSTSPAN 0x100u

static u32 seed;

static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static s16 rd16(u32 off) {
    s16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(ps1ram + off, &h, 2);
}

/* a coordinate: mostly a small signed one (so that sums, differences and the 64n windows meet), sometimes near the s16 ends (the s16 wrap of x - y) */
static s32 coord(void) {
    u32 k = rnd() % 16;

    if (k == 0) {
        return 0x7FF0 + (s32)(rnd() % 16);
    }
    if (k == 1) {
        return -0x7FF0 - (s32)(rnd() % 16);
    }
    return (s32)(rnd() % 513) - 256;
}

/* the model, from the asm */
static u8 model(u32 rec, s8 *f0c_out, int *seen) {
    s8 f0f = (s8)ps1ram[rec + 0xF];
    u32 ent = LST + 0x100u * (u32)f0f;
    s32 i = 0;

    *seen = 0;
    for (;; i++, ent += 6) {
        s32 x = rd16(ent);
        s32 n, mid, a, b;
        s32 lo, hi;

        if (x == 0) {
            return 0;
        }
        n = ps1ram[ent + 4] + 1;
        if (ps1ram[ent + 5] == 0) {
            s32 z = rd16(ent + 2);

            mid = (rd16(PLW + 0x18) + rd16(PLW + 0x30)) >> 1;
            hi = z + (n * 64);
            lo = z - (n * 64);
            if (hi < mid || mid < lo) {
                continue;
            }
            a = (s16)(x - (u16)rd16(PLW + 0x2C));
            b = (s16)(x - (u16)rd16(rec + 0x14));
        } else {
            u16 z = (u16)rd16(ent + 2);

            mid = (rd16(PLW + 0x14) + rd16(PLW + 0x2C)) >> 1;
            hi = x + (n * 64);
            lo = x - (n * 64);
            if (hi < mid || mid < lo) {
                continue;
            }
            a = (s16)(z - (u16)rd16(PLW + 0x30));
            b = (s16)(z - (u16)rd16(rec + 0x18));
        }
        if (a * b < 0 || a == 0) {
            s8 c = (s8)ps1ram[rec + 0xC];

            *seen = 1;
            if (i == c) {
                *f0c_out = (s8)(c + 1);
                return rd16(ent + 6) == 0 ? 2 : 3;
            }
            return 1;
        }
    }
}

void functest_st05_func_8012B788(void) {
    static u8 keep_rec[RECSPAN], keep_pl[PLSPAN], keep_tab[TABSPAN], keep_lst[2 * LSTSPAN];
    u32 c, k;
    u32 hits[4] = {0, 0, 0, 0}; /* results 0..3 seen */

    memcpy(keep_rec, ps1ram + REC, RECSPAN);
    memcpy(keep_pl, ps1ram + PLW + 0x10, PLSPAN);
    memcpy(keep_tab, ps1ram + TAB, TABSPAN);
    memcpy(keep_lst, ps1ram + LST, 2 * LSTSPAN);
    seed = 12345;
    for (k = 0; k < 2; k++) {
        u32 a = PS1_A(ps1ram + LST + 0x100u * k);

        memcpy(ps1ram + TAB + 52 * k, &a, 4);
    }
    for (c = 0; c < 60000; c++) {
        u32 li, len = rnd() % 5;
        s32 base_x = coord(), base_z = coord();
        u8 want_rec[RECSPAN];
        u8 got_rec[RECSPAN];
        u8 want_pl[PLSPAN];
        s8 want_f0c;
        int seen;
        u8 want, got;

        /* the player and record positions */
        memset(ps1ram + REC, 0xA5, RECSPAN);
        ps1ram[REC + 0xF] = (u8)(rnd() & 1);
        ps1ram[REC + 0xC] = (u8)((s32)(rnd() % 6) - 1);
        wr16(REC + 0x14, rnd() % 3 == 0 ? base_x : coord());
        wr16(REC + 0x18, rnd() % 3 == 0 ? base_z : coord());
        wr16(PLW + 0x14, coord());
        wr16(PLW + 0x18, coord());
        wr16(PLW + 0x2C, rnd() % 3 == 0 ? base_x : coord());
        wr16(PLW + 0x30, rnd() % 3 == 0 ? base_z : coord());
        for (li = 0; li < 2; li++) {
            u32 e;

            for (e = 0; e < 6; e++) {
                u32 ent = LST + 0x100u * li + 6 * e;
                s32 x = e < len ? ((rnd() % 4 == 0) ? base_x : coord()) : 0;

                if (e < len && x == 0) {
                    x = 1;
                }
                wr16(ent, x);
                wr16(ent + 2, rnd() % 4 == 0 ? base_z : coord());
                ps1ram[ent + 4] = (u8)(rnd() % 4);
                ps1ram[ent + 5] = (u8)(rnd() % 2 ? (rnd() & 0xFF) : 0);
            }
        }
        memcpy(want_rec, ps1ram + REC, RECSPAN);
        memcpy(want_pl, ps1ram + PLW + 0x10, PLSPAN);
        want_f0c = (s8)ps1ram[REC + 0xC];
        want = model(REC, &want_f0c, &seen);
        want_rec[0xC] = (u8)want_f0c;
        got = st05__func_8012B788((StgRec *)(ps1ram + REC));
        memcpy(got_rec, ps1ram + REC, RECSPAN);
        FT_CHECK(got == want);
        FT_CHECK(memcmp(got_rec, want_rec, RECSPAN) == 0);
        FT_CHECK(memcmp(want_pl, ps1ram + PLW + 0x10, PLSPAN) == 0);
        if (want < 4) {
            hits[want]++;
        }
    }
    /* each result must have come up often, or the test would not tell the variants apart */
    for (k = 0; k < 4; k++) {
        FT_CHECK(hits[k] > 500);
    }
    memcpy(ps1ram + REC, keep_rec, RECSPAN);
    memcpy(ps1ram + PLW + 0x10, keep_pl, PLSPAN);
    memcpy(ps1ram + TAB, keep_tab, TABSPAN);
    memcpy(ps1ram + LST, keep_lst, 2 * LSTSPAN);
}
