/* DATA-OK: test fixtures, not game data. The hex literals are record offsets read off the asm and ps1ram offsets of scratch buffers; every value is generated. */
/* Equivalence test of the FUNCTIONAL `Stg_route_check_separation` of the st05 overlay (src/ovl/st05/stage_objects.c; the C symbol of the PC build is st05__Stg_route_check_separation), and of its copies st06 Stg_route_check_separation (flyers_and_routes.c) and st08 Stg_route_check_separation (awards_and_trials.c), the same asm: functest_st06_Stg_route_check_separation / functest_st08_Stg_route_check_separation run the same cases. The expectation is a model written
 * from the original asm, instruction by instruction. a and b are two stage records (a at REC, b at REC + 0x200), sub = record + 0xCC:
 *
 *   - m = a[0xD9] | a[0xD8] << 2 | b[0xD9] << 4 | b[0xD8] << 6 (whole bytes, no masking);
 *   - m odd: ca = (s16 a+0x18 >> 9) + 0x40, cb the same on b, else the same with +0x14; ca gets +1 when a[9] == 2 and (m & 0xC) == 8 (odd) or 0xC (even);
 *     cb gets +1 when b[9] == 2 and (m & 0x30) == 0, (m & 0xF3) == 0xB3 or 0x91 (odd) / (m & 0x30) == 0x10, (m & 0xF3) == 0xE2 or 0xC0 (even);
 *   - (s16)ca != (s16)cb: return;
 *   - d = s16 a+0x44 - s16 b+0x44, lim = (d * ((d >> 4) + 6)) >> 4, plus 0x400 when 0 < a44 < 0x101, else 0x600;
 *   - t = ((m & 3) - 2) * (b.x - a.x) (m odd) or ((m & 3) - 1) * (b.z - a.z); e = (s16)t; return when e < 0, e >= lim or e >= (s16 a+0xE0);
 *   - when (s16 b+0xDC) < a44 the halfword a+0xDC takes it; byte a+0xDB |= 2; when e < 0x3C0 also |= 4 and a+0xDC = 0; a+0xE0 = t.
 *
 * Paths counted: each early return, the f10 copy and not, e below / above 0x3C0, both parities of m, both +1 adjustments, both lim branches. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <string.h>

void st05__Stg_route_check_separation(StgRec *, StgRec *);
void st06__Stg_route_check_separation(StgRec *, StgRec *);
void st08__Stg_route_check_separation(StgRec *, StgRec *);

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define BOFF 0x200u /* record b is at REC + BOFF */
#define GUARD 0x100u /* bytes around the two records, checked unchanged */

static u32 seed;

static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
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

/* hits[] indices */
enum {
    H_MISMATCH, H_NEG, H_LIM, H_F14, H_FULL, H_COPY, H_NOCOPY, H_LOW, H_HIGH, H_ODD, H_EVEN, H_ADJA, H_ADJB, H_L400, H_L600, H_COUNT
};

/* the asm over an image m of the two records; returns 0 on an early return, else 1; hits get the paths */
static void model(u8 *m, u32 *hits) {
    u8 *a = m;
    u8 *b = m + BOFF;
    u32 mm = (u32)a[0xD9] | ((u32)a[0xD8] << 2) | ((u32)b[0xD9] << 4) | ((u32)b[0xD8] << 6); /* PS1-layout: byte image of the records */
    s32 ca, cb, a44, b44, d, lim, t, e;
    u32 off = (mm & 1) ? 0x18 : 0x14;

    ca = (rd16(a, off) >> 9) + 0x40;
    cb = (rd16(b, off) >> 9) + 0x40;
    if (mm & 1) {
        hits[H_ODD]++;
        if (a[9] == 2 && (mm & 0xC) == 8) { /* PS1-layout */
            ca += 1;
            hits[H_ADJA]++;
        }
        if (b[9] == 2 && ((mm & 0x30) == 0 || (mm & 0xF3) == 0xB3 || (mm & 0xF3) == 0x91)) { /* PS1-layout */
            cb += 1;
            hits[H_ADJB]++;
        }
    } else {
        hits[H_EVEN]++;
        if (a[9] == 2 && (mm & 0xC) == 0xC) { /* PS1-layout */
            ca += 1;
            hits[H_ADJA]++;
        }
        if (b[9] == 2 && ((mm & 0x30) == 0x10 || (mm & 0xF3) == 0xE2 || (mm & 0xF3) == 0xC0)) { /* PS1-layout */
            cb += 1;
            hits[H_ADJB]++;
        }
    }
    if ((s16)ca != (s16)cb) {
        hits[H_MISMATCH]++;
        return;
    }
    a44 = rd16(a, 0x44);
    b44 = rd16(b, 0x44);
    d = a44 - b44;
    lim = (s32)((u32)d * (u32)((d >> 4) + 6)) >> 4;
    if (a44 < 0x101 && a44 != 0) {
        lim += 0x400;
        hits[H_L400]++;
    } else {
        lim += 0x600;
        hits[H_L600]++;
    }
    if (mm & 1) {
        t = (s32)(mm & 3) - 2;
        t *= (s32)rd16(b, 0x14) - (s32)rd16(a, 0x14);
    } else {
        t = (s32)(mm & 3) - 1;
        t *= (s32)rd16(b, 0x18) - (s32)rd16(a, 0x18);
    }
    e = (s16)t;
    if (e < 0) {
        hits[H_NEG]++;
        return;
    }
    if (!(e < lim)) {
        hits[H_LIM]++;
        return;
    }
    if (!(e < rd16(a, 0xCC + 0x14))) {
        hits[H_F14]++;
        return;
    }
    hits[H_FULL]++;
    if (rd16(b, 0xCC + 0x10) < a44) {
        wr16(a, 0xCC + 0x10, rd16(b, 0xCC + 0x10));
        hits[H_COPY]++;
    } else {
        hits[H_NOCOPY]++;
    }
    {
        u8 f = a[0xCC + 0xF]; /* PS1-layout */

        a[0xCC + 0xF] = f | 2; /* PS1-layout */
        if (e < 0x3C0) {
            a[0xCC + 0xF] = f | 6; /* PS1-layout */
            wr16(a, 0xCC + 0x10, 0);
            hits[H_LOW]++;
        } else {
            hits[H_HIGH]++;
        }
    }
    wr16(a, 0xCC + 0x14, t);
}

/* a small delta, mostly, else any halfword */
static s32 near_to(s32 base) {
    u32 r = rnd();

    if (r % 8 == 0) {
        return (s16)rnd();
    }
    return (s16)(base + (s32)(rnd() % 0xA00) - 0x500);
}

static void run(void (*fn)(StgRec *, StgRec *)) {
    static u8 ram_save[PS1_RAM_SIZE];
    static u8 guard_save[REC_LEN + 2 * GUARD];
    u32 hits[H_COUNT];
    u32 c, i;

    for (i = 0; i < H_COUNT; i++) {
        hits[i] = 0;
    }
    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    seed = 8128;
    for (c = 0; c < 60000; c++) {
        u8 want[REC_LEN], got[REC_LEN];
        u8 *a = ps1ram + REC;
        u8 *b = ps1ram + REC + BOFF;
        u32 hs[H_COUNT];
        u32 j;

        for (i = 0; i < REC_LEN + 2 * GUARD; i++) {
            ps1ram[REC - GUARD + i] = (u8)rnd();
        }
        /* the direction bytes: 0..3 mostly, sometimes any byte */
        for (j = 0; j < 4; j++) {
            u8 *p = (j < 2 ? a : b) + 0xD8 + (j & 1);

            if (rnd() % 8 != 0) {
                *p = (u8)(rnd() & 3);
            }
        }
        a[9] = (rnd() % 4 == 0) ? (u8)rnd() : 2; /* PS1-layout */
        b[9] = (rnd() % 4 == 0) ? (u8)rnd() : 2; /* PS1-layout */
        /* the positions: b near a on each axis */
        wr16(a, 0x14, (s16)rnd());
        wr16(a, 0x18, (s16)rnd());
        wr16(b, 0x14, near_to(rd16(a, 0x14)));
        wr16(b, 0x18, near_to(rd16(a, 0x18)));
        /* f44 of a: zero, around 0x100, small or any; of b: small or any */
        switch (rnd() % 5) {
        case 0: wr16(a, 0x44, 0); break;
        case 1: wr16(a, 0x44, 0x100 + (s32)(rnd() % 3) - 1); break;
        case 2: wr16(a, 0x44, (s32)(rnd() % 0x200)); break;
        default: wr16(a, 0x44, (s16)rnd()); break;
        }
        wr16(b, 0x44, (rnd() % 4 == 0) ? 0 : (rnd() % 3 == 0) ? (s32)(s16)rnd() : (s32)(rnd() % 0x200));
        /* the limit a+0xE0 and the two f10 halfwords: values around the cases */
        wr16(a, 0xCC + 0x14, (rnd() % 4 == 0) ? (s32)(s16)rnd() : (s32)(rnd() % 0x2000));
        wr16(a, 0xCC + 0x10, (s32)(rnd() % 0x400) - 0x100);
        wr16(b, 0xCC + 0x10, (s32)(rnd() % 0x400) - 0x100);
        memcpy(guard_save, ps1ram + REC - GUARD, sizeof(guard_save));
        memcpy(want, ps1ram + REC, REC_LEN);
        for (j = 0; j < H_COUNT; j++) {
            hs[j] = 0;
        }
        model(want, hs);
        fn((StgRec *)a, (StgRec *)b);
        memcpy(got, ps1ram + REC, REC_LEN);
        FT_CHECK(memcmp(got, want, REC_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + REC - GUARD, guard_save, GUARD) == 0);
        FT_CHECK(memcmp(ps1ram + REC + REC_LEN, guard_save + GUARD + REC_LEN, GUARD) == 0);
        for (j = 0; j < H_COUNT; j++) {
            hits[j] += hs[j];
        }
    }
    for (i = 0; i < H_COUNT; i++) {
        FT_CHECK(hits[i] > 200);
    }
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
}

void functest_st05_Stg_route_check_separation(void) { run(st05__Stg_route_check_separation); }
void functest_st06_Stg_route_check_separation(void) { run(st06__Stg_route_check_separation); }
void functest_st08_Stg_route_check_separation(void) { run(st08__Stg_route_check_separation); }
