/* DATA-OK: test fixtures, not game data. The hex literals are record offsets read off the asm and ps1ram offsets of scratch buffers; every value is generated. */
/* Equivalence test of the FUNCTIONAL `Stg_route_update_speed` of the st05 overlay (src/ovl/st05/text_8011A194.c; the C symbol of the PC build is st05__Stg_route_update_speed) and of its same-asm copies st06 Stg_route_update_speed and st08 Stg_route_update_speed (each run on the same cases). The expectation is a model written
 * from the original asm. r = the stage record (a byte image), the word at r+0xCC is the address of a table of 8-byte rows, row = table + (byte r+0xDA) * 8:
 *
 *   - dx = ((row[0] - 0x40) * 512) - (s16 r+0x14), dz = ((row[1] - 0x40) * 512) - (s16 r+0x18), sum = |dx| + |dz|; r+0xE0 = sum + 0x1FF (low half);
 *   - lim = 8, or 0x20 when bit 4 of the flags (byte r+0xDB) is set;
 *   - when (flags & 0x11) == 0: sel = row[2] & 0xE0; sel != 0: base = (f44 * ((f44 >> 4) + 6)) >> 4 (f44 = s16 r+0x44), thr = base + 0x180, + 0x380 for sel 0x40, + 0x580 for 0x60;
 *     when thr >= (s16)sum bit 4 of r+0xDB is set and r+0x4C = 0; sel == 0: v = f44 - 0x140, thr = ((v * v) >> 7) - v + 0x400; when thr >= (s16)sum r+0xDB = flags | 1 and a positive r+0x4C is cleared;
 *   - tgt = s16 r+0xDC; f44 < tgt: a negative f4C (s16 r+0x4C) is cleared, f44 < tgt - 13: f4C < lim counts up, else f4C >= 3 loses 2, else f44 = tgt and f4C = 0; then f44 += f4C and
 *     f44 > tgt snaps (f44 = tgt, f4C = 0); tgt < f44 is the mirror image (positive f4C cleared, tgt + 13 < f44: -lim < f4C counts down, else f4C < -2 gains 2, else snap; f44 < tgt snaps).
 *
 * Paths counted: see hits[]. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <string.h>

void st05__Stg_route_update_speed(u8 *);
void st06__Stg_route_update_speed(u8 *);
void st08__Stg_route_update_speed(u8 *);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define GUARD 0x100u /* bytes around the record, checked unchanged */
#define DB 0x00181000u /* the row table: 8 bytes a row, 256 rows */
#define DB_LEN 0x810u

enum {
    A_SKIP, /* (flags & 0x11) != 0 */
    A_S0_HIT, A_S0_MISS, A_S0_F4C, /* sel == 0: thr >= sum, miss, hit with f4C > 0 */
    A_S40_HIT, A_S60_HIT, A_SO_HIT, A_SN_MISS, /* sel 0x40, 0x60, other nonzero, nonzero miss */
    A_UP_FAR, A_UP_FARFULL, A_UP_NEAR, A_UP_SNAP, A_UP_OVER, /* f44 < tgt: far count up, far at lim, near minus 2, near snap, overshoot */
    A_DN_FAR, A_DN_FARFULL, A_DN_NEAR, A_DN_SNAP, A_DN_OVER,
    A_EQ, A_LIM20, A_NEG_CLR, A_POS_CLR,
    A_COUNT
};

static u32 seed;

static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static u32 rd32(const u8 *m, u32 off) {
    u32 v;

    memcpy(&v, m + off, 4);
    return v;
}
static s16 rd16(const u8 *m, u32 off) {
    s16 v;

    memcpy(&v, m + off, 2);
    return v;
}
static void wr16(u8 *m, u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(m + off, &h, 2);
}
static void wr32(u8 *m, u32 off, u32 v) { memcpy(m + off, &v, 4); }

/* the asm over an image m of the record (the row bytes come from ps1ram); arms gets one bit per path taken */
static void model(u8 *m, u32 *arms) {
    u32 tbl = rd32(m, 0xCC);
    const u8 *row = ps1ram + (tbl & 0x1FFFFFu) + (u32)m[0xDA] * 8u; /* PS1-layout */
    u8 fl = m[0xDB]; /* PS1-layout */
    s16 tgt = rd16(m, 0xDC);
    s32 dx = (((s32)row[0] - 0x40) * 512) - rd16(m, 0x14); /* PS1-layout */
    s32 dz = (((s32)row[1] - 0x40) * 512) - rd16(m, 0x18); /* PS1-layout */
    u32 sel = row[2] & 0xE0u; /* PS1-layout */
    s32 lim = 8, sum, thr, f44, f4C;

    *arms = 0;
    if (dx < 0) {
        dx = -dx;
    }
    if (dz < 0) {
        dz = -dz;
    }
    sum = dx + dz;
    wr16(m, 0xE0, sum + 0x1FF);
    if (fl & 4) {
        lim = 0x20;
        *arms |= 1u << A_LIM20;
    }
    if (fl & 0x11) {
        *arms |= 1u << A_SKIP;
    } else if (sel != 0) {
        s32 v = rd16(m, 0x44);
        s32 base = (v * ((v >> 4) + 6)) >> 4;

        thr = base + 0x180;
        if (sel == 0x40) {
            thr = base + 0x380;
        } else if (sel == 0x60) {
            thr = base + 0x580;
        }
        if (thr >= (s16)sum) {
            m[0xDB] |= 0x10; /* PS1-layout */
            wr16(m, 0x4C, 0);
            *arms |= 1u << (sel == 0x40 ? A_S40_HIT : sel == 0x60 ? A_S60_HIT : A_SO_HIT);
        } else {
            *arms |= 1u << A_SN_MISS;
        }
    } else {
        s32 v = rd16(m, 0x44) - 0x140;

        thr = ((v * v) >> 7) - v + 0x400;
        if (thr >= (s16)sum) {
            m[0xDB] = fl | 1; /* PS1-layout */
            *arms |= 1u << A_S0_HIT;
            if (rd16(m, 0x4C) > 0) {
                wr16(m, 0x4C, 0);
                *arms |= 1u << A_S0_F4C;
            }
        } else {
            *arms |= 1u << A_S0_MISS;
        }
    }
    f44 = rd16(m, 0x44);
    if (f44 < tgt) {
        if (rd16(m, 0x4C) < 0) {
            wr16(m, 0x4C, 0);
            *arms |= 1u << A_NEG_CLR;
        }
        if (rd16(m, 0x44) < tgt - 0xD) {
            f4C = rd16(m, 0x4C);
            if (f4C < lim) {
                wr16(m, 0x4C, f4C + 1);
                *arms |= 1u << A_UP_FAR;
            } else {
                *arms |= 1u << A_UP_FARFULL;
            }
        } else {
            f4C = rd16(m, 0x4C);
            if (f4C >= 3) {
                wr16(m, 0x4C, f4C - 2);
                *arms |= 1u << A_UP_NEAR;
            } else {
                wr16(m, 0x44, tgt);
                wr16(m, 0x4C, 0);
                *arms |= 1u << A_UP_SNAP;
            }
        }
        wr16(m, 0x44, (u16)rd16(m, 0x44) + (u16)rd16(m, 0x4C));
        if (tgt < rd16(m, 0x44)) {
            wr16(m, 0x44, tgt);
            wr16(m, 0x4C, 0);
            *arms |= 1u << A_UP_OVER;
        }
    } else if (tgt < f44) {
        if (rd16(m, 0x4C) > 0) {
            wr16(m, 0x4C, 0);
            *arms |= 1u << A_POS_CLR;
        }
        if (tgt + 0xD < rd16(m, 0x44)) {
            f4C = rd16(m, 0x4C);
            if (-lim < f4C) {
                wr16(m, 0x4C, f4C - 1);
                *arms |= 1u << A_DN_FAR;
            } else {
                *arms |= 1u << A_DN_FARFULL;
            }
        } else {
            f4C = rd16(m, 0x4C);
            if (f4C < -2) {
                wr16(m, 0x4C, f4C + 2);
                *arms |= 1u << A_DN_NEAR;
            } else {
                wr16(m, 0x44, tgt);
                wr16(m, 0x4C, 0);
                *arms |= 1u << A_DN_SNAP;
            }
        }
        wr16(m, 0x44, (u16)rd16(m, 0x44) + (u16)rd16(m, 0x4C));
        if (rd16(m, 0x44) < tgt) {
            wr16(m, 0x44, tgt);
            wr16(m, 0x4C, 0);
            *arms |= 1u << A_DN_OVER;
        }
    } else {
        *arms |= 1u << A_EQ;
    }
}

static void run(void (*fn)(u8 *)) {
    static u8 ram_save[PS1_RAM_SIZE];
    static u8 guard_save[REC_LEN + 2 * GUARD];
    static u8 db_save[DB_LEN];
    u32 hits[A_COUNT];
    u32 c, i;

    for (i = 0; i < A_COUNT; i++) {
        hits[i] = 0;
    }
    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    seed = 9090;
    for (c = 0; c < 60000; c++) {
        u8 want[REC_LEN], got[REC_LEN];
        u32 kseg = (c & 1) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        u32 arms, near = rnd() % 3;
        s32 f44, tgt, d;
        u8 idx;

        for (i = 0; i < DB_LEN; i++) {
            ps1ram[DB + i] = (u8)rnd();
        }
        for (i = 0; i < REC_LEN + 2 * GUARD; i++) {
            ps1ram[REC - GUARD + i] = (u8)rnd();
        }
        wr32(ps1ram + REC, 0xCC, kseg + DB);
        idx = ps1ram[REC + 0xDA];
        /* the position: near the row's cell most of the time (the compare against thr), else anywhere */
        if (rnd() % 8 != 0) {
            u32 k = rnd() % 4;

            wr16(ps1ram + REC, 0x14, (((s32)ps1ram[DB + idx * 8u] - 0x40) * 512) + (s32)(rnd() % 0x1400) - 0xA00);
            wr16(ps1ram + REC, 0x18, (((s32)ps1ram[DB + idx * 8u + 1] - 0x40) * 512) + (s32)(rnd() % 0x1400 >> k) - (0xA00 >> k));
        }
        /* the flags: bits 0x11 clear half of the time, bit 4 a quarter */
        if (rnd() % 2) {
            ps1ram[REC + 0xDB] &= (u8)~0x11;
        }
        /* the row's selector byte: 0 a third of the time, 0x40 and 0x60 often */
        switch (rnd() % 6) {
        case 0:
        case 1:
            ps1ram[DB + idx * 8u + 2] &= 0x1F;
            break;
        case 2:
            ps1ram[DB + idx * 8u + 2] = (u8)((ps1ram[DB + idx * 8u + 2] & 0x1F) | 0x40);
            break;
        case 3:
            ps1ram[DB + idx * 8u + 2] = (u8)((ps1ram[DB + idx * 8u + 2] & 0x1F) | 0x60);
            break;
        default:
            break;
        }
        /* f44, f4C and the target */
        f44 = rnd() % 4 ? (s32)(rnd() % 0x800) - 0x400 : (s32)(s16)rnd();
        wr16(ps1ram + REC, 0x44, f44);
        wr16(ps1ram + REC, 0x4C, rnd() % 8 ? (s32)(rnd() % 60) - 14 : (s32)(s16)rnd());
        d = near == 0 ? (s32)(rnd() % 27) - 13 : near == 1 ? (s32)(rnd() % 80) - 40 : (s32)(s16)rnd() % 0x400;
        tgt = f44 + d;
        wr16(ps1ram + REC, 0xDC, rnd() % 16 ? tgt : (s32)(s16)rnd());
        memcpy(guard_save, ps1ram + REC - GUARD, sizeof(guard_save));
        memcpy(db_save, ps1ram + DB, DB_LEN);
        memcpy(want, ps1ram + REC, REC_LEN);
        model(want, &arms);
        fn(ps1ram + REC);
        memcpy(got, ps1ram + REC, REC_LEN);
        FT_CHECK(memcmp(got, want, REC_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + REC - GUARD, guard_save, GUARD) == 0);
        FT_CHECK(memcmp(ps1ram + REC + REC_LEN, guard_save + GUARD + REC_LEN, GUARD) == 0);
        FT_CHECK(memcmp(ps1ram + DB, db_save, DB_LEN) == 0);
        for (i = 0; i < A_COUNT; i++) {
            hits[i] += (arms >> i) & 1u;
        }
    }
    for (i = 0; i < A_COUNT; i++) {
        FT_CHECK(hits[i] > 200);
    }
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
}

void functest_st05_Stg_route_update_speed(void) { run(st05__Stg_route_update_speed); }
void functest_st06_Stg_route_update_speed(void) { run(st06__Stg_route_update_speed); }
void functest_st08_Stg_route_update_speed(void) { run(st08__Stg_route_update_speed); }
