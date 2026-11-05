/* DATA-OK: synthetic record images and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's func_8010B8B0 (text_8010AECC.c, FUNCTIONAL): a two-step mode handler. Modelled from the asm, in its order:
 * lbu +9; if 0: lbu/ori 2/sb +0; jal func_8002F9C4(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sb 0 at +0xC, sh 0x4210 at
 * +0x15E, sw 0 at +0x78; jal func_80048E6C(rec); lhu +0x16 (read after the call) + v0, sh at +0x16, its low half << 16 at +0x20;
 * 8 bytes +0x14..+0x1B copied to +0x2C, the words +0x1C..+0x28 to +0x34..+0x40 (the new +0x20 included), 8 bytes +0x54..+0x5B to
 * +0x5C; jal func_800322A8(rec, 0xC, 0); lbu +9 (reloaded after the call) + 1, sb at +9. Else: lb +0xA7; if -1: sb 0 at +9, sb
 * (lbu +8) + 1 at +8; then jal func_80032488(rec). The callees are recording doubles (order, arguments, the record at each call):
 * func_8002F9C4 writes junk over the later stores and decoys over the fields read later, func_80048E6C the final values of the
 * fields read after it, func_800322A8 a new +9. Cases: func_80048E6C results with carries out of 16 bits and both signs, +0xA7 at
 * -1 and near it, +8 wrapping at 0xFF, the first branch for f09 in 1..0xFF. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st05__func_8010B8B0(StgRec *);
#define REC 0x1a0000u

typedef struct { u16 off, size; u32 val; } St;
/* the stores between func_8002F9C4 and func_80048E6C, in asm order */
static const St s1[] = {{0x158, 4, 0x02000200u}, {0x15C, 4, 0x200}, {0xC, 1, 0}, {0x15E, 2, 0x4210}, {0x78, 4, 0}};
#define NS(a) (sizeof(a) / sizeof((a)[0]))

static void put(u8 *p, const St *s, unsigned n, int junk) {
    unsigned i;
    for (i = 0; i < n; i++) {
        u32 v = junk ? 0xA5C3E1F7u ^ (s[i].off * 0x9E37u) : s[i].val;
        if (s[i].size == 4) ftc_put32(p, s[i].off, v);
        else if (s[i].size == 2) ftc_put16(p, s[i].off, v);
        else p[s[i].off] = (u8)v;
    }
}

static u8 e14[0x18], e54[8], d14[0x18], d54[8], e09;
static s32 ret8e;

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: junk over the later stores, decoys over the fields read after func_80048E6C */
        put(r, s1, NS(s1), 1);
        memcpy(r + 0x14, d14, sizeof d14);
        memcpy(r + 0x54, d54, sizeof d54);
    } else if (n == 1 && kind == FTG_8E6C) {
        /* PS1-layout: the fields read after the call: +0x14..+0x2B, +0x54..+0x5B */
        memcpy(r + 0x14, e14, sizeof e14);
        memcpy(r + 0x54, e54, sizeof e54);
        return ret8e;
    } else if (n == 2 && kind == FTG_22A8) {
        r[9] = e09; /* PS1-layout: +9, reloaded after the call */
    }
    return 0;
}

static void case_init(u8 f09) {
    static const s32 rets[] = {0, 1, -1, 0x7fff, -0x8000, 0x12345, (s32)0xfffe0003u, 0x4C0};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned i, q, n = f09;
    memcpy(saved, r, sizeof saved);
    for (i = 0; i < NS(rets); i++, n += 7) {
        u16 y;
        ret8e = rets[i];
        for (q = 0; q < sizeof e14; q++) e14[q] = (u8)(0x31 * n + 7 * q + 1 + (i & 1 ? 0x80 : 0));
        for (q = 0; q < sizeof e54; q++) e54[q] = (u8)(0x17 * n + 5 * q + 3);
        for (q = 0; q < sizeof d14; q++) d14[q] = (u8)~e14[q];
        for (q = 0; q < sizeof d54; q++) d54[q] = (u8)~e54[q];
        e09 = (u8)(0x11 * i + f09 + 3);
        ftc_fill(init, sizeof init, n);
        init[9] = 0;
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* func_8002F9C4's effect, then the stores before func_80048E6C */
        put(at2, s1, NS(s1), 1);
        memcpy(at2 + 0x14, d14, sizeof d14);
        memcpy(at2 + 0x54, d54, sizeof d54);
        put(at2, s1, NS(s1), 0);
        memcpy(ex, at2, sizeof ex); /* func_80048E6C's effect, then the stores before func_800322A8 */
        memcpy(ex + 0x14, e14, sizeof e14);
        memcpy(ex + 0x54, e54, sizeof e54);
        y = (u16)(ftc_get16(ex, 0x16) + (u32)ret8e);
        ftc_put16(ex, 0x16, y);
        ftc_put32(ex, 0x20, (u32)y << 16);
        memcpy(ex + 0x2C, ex + 0x14, 8);
        memcpy(ex + 0x34, ex + 0x1C, 16);
        memcpy(ex + 0x5C, ex + 0x54, 8);
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__func_8010B8B0((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 3);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_8E6C, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0xC, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, ex, sizeof ex) == 0);
        ex[9] = (u8)(e09 + 1);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
}

static void case_play(u8 f09, u8 a7, u8 f08) {
    u8 saved[FTC_SNAP], init[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    memcpy(saved, r, sizeof saved);
    ftc_fill(init, sizeof init, f09 * 3u + a7 + f08);
    init[9] = f09;
    init[0xA7] = a7;
    init[8] = f08;
    memcpy(ex, init, sizeof ex);
    if (a7 == 0xff) {
        ex[9] = 0;
        ex[8] = (u8)(f08 + 1);
    }
    memcpy(r, init, sizeof init);
    ftc_begin(REC);
    ftc_effect = effect;
    st05__func_8010B8B0((StgRec *)r);
    ftc_end();
    FT_CHECK(ftc_n == 1);
    FT_CHECK(ftc_is(0, FTG_2488, ftc_p(REC), 0, 0));
    FT_CHECK(memcmp(ftc_log[0].snap, ex, sizeof ex) == 0);
    FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    memcpy(r, saved, sizeof saved);
}

void functest_st05_func_8010B8B0(void) {
    static const u8 f09s[] = {1, 2, 0x7f, 0x80, 0xff};
    static const u8 a7s[] = {0xff, 0, 1, 0x7f, 0x80, 0xfe};
    static const u8 f08s[] = {0, 1, 0x7f, 0xff};
    unsigned i, j, k;
    case_init(0);
    for (i = 0; i < NS(f09s); i++) for (j = 0; j < NS(a7s); j++) for (k = 0; k < NS(f08s); k++) case_play(f09s[i], a7s[j], f08s[k]);
}
