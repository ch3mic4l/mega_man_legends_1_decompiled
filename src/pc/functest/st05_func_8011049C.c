/* DATA-OK: synthetic record and counter images and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's func_8011049C (text_80110214.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * lbu/ori 2/sb +0; jal func_8002F9C4(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0x4210 at +0x15E, sw 0 at +0x78;
 * jal func_80048E6C(rec); lhu +0x16 (read after the call) + v0 - 0x4C0, sh at +0x16, its low half << 16 at +0x20; the counter (a2):
 * sw 0x88000 at +4, sh 0 at +0; jal func_800322A8(rec, 0, 0); lbu +8 (reloaded after the call) + 1, sb. The second argument is
 * unused. The three callees are recording doubles (order, arguments, the record at each call, the counter at func_800322A8);
 * func_8002F9C4 writes junk over every later store and a decoy at +0x16, func_80048E6C the final +0x16 and junk over the later
 * stores and the counter, func_800322A8 rewrites +8, so a read or store moved across a call shows. Cases: +0x16 and the result at
 * the 16-bit ends and signs, +8 wrapping at 0xFF. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st05__func_8011049C(StgRec *, StgRec *, void *); /* the counter type StgCnt is local to its unit */
#define REC 0x1a0000u
#define MOT 0x1a0800u /* the counter, above the record's snapshot */

typedef struct { u16 off, size; u32 val; } St;
static const St s1[] = {{0x158, 4, 0x02000200u}, {0x15C, 4, 0x200}, {0x15E, 2, 0x4210}, {0x78, 4, 0}};
static St s2[] = {{0x16, 2, 0}, {0x20, 4, 0}};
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

static u16 e16;
static u32 ret;
static u8 e08, mot22[8];

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: junk over the later stores, a decoy at +0x16 */
        put(r, s1, NS(s1), 1);
        put(r, s2, NS(s2), 1);
        ftc_put16(r, 0x16, (u16)~e16);
    } else if (n == 1 && kind == FTG_8E6C) {
        /* PS1-layout: the final +0x16, junk over +0x20 and the counter */
        ftc_put16(r, 0x16, e16);
        ftc_put32(r, 0x20, 0x5A5A5A5Au);
        ftc_fill(ps1ram + MOT, 8, e16 + 77);
        return (s32)ret;
    } else if (n == 2 && kind == FTG_22A8) {
        memcpy(mot22, ps1ram + MOT, sizeof mot22);
        r[8] = e08; /* PS1-layout: +8, read after the call */
    }
    return 0;
}

void functest_st05_func_8011049C(void) {
    static const u16 hv[] = {0, 1, 0x4C0, 0x7fff, 0x8000, 0xffff, 0x1234};
    static const u32 rets[] = {0, 1, 0x4BF, 0xffffffffu, 1u << 31, 0x0001F000u};
    static const u8 bv[] = {0, 0x7f, 0x80, 0xff, 0x05};
    u8 saved[FTC_SNAP], msave[8], init[FTC_SNAP], minit[8], at1[FTC_SNAP], at2[FTC_SNAP], at3[FTC_SNAP], ex[FTC_SNAP], mex[8];
    u8 *r = ps1ram + REC;
    unsigned i, j, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(msave, ps1ram + MOT, sizeof msave);
    for (i = 0; i < 7; i++) for (j = 0; j < 6; j++, n++) {
        u16 y;
        e16 = hv[i];
        ret = rets[j];
        e08 = bv[(i + j) % 5];
        y = (u16)(e16 + ret - 0x4C0);
        s2[0].val = y;
        s2[1].val = (u32)y << 16;
        ftc_fill(init, sizeof init, n);
        ftc_fill(minit, sizeof minit, n + 5);
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* func_8002F9C4's effect, then the stores before func_80048E6C */
        put(at2, s1, NS(s1), 1);
        put(at2, s2, NS(s2), 1);
        ftc_put16(at2, 0x16, (u16)~e16);
        put(at2, s1, NS(s1), 0);
        memcpy(at3, at2, sizeof at3); /* func_80048E6C's effect, then the stores before func_800322A8 */
        put(at3, s2, NS(s2), 0);
        memcpy(ex, at3, sizeof ex);
        ex[8] = (u8)(e08 + 1);
        ftc_fill(mex, sizeof mex, e16 + 77);
        ftc_put32(mex, 4, 0x88000u);
        ftc_put16(mex, 0, 0);
        memcpy(r, init, sizeof init);
        memcpy(ps1ram + MOT, minit, sizeof minit);
        memset(mot22, 0, sizeof mot22);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__func_8011049C((StgRec *)r, (StgRec *)(ps1ram + REC + 0x200), ps1ram + MOT);
        ftc_end();
        FT_CHECK(ftc_n == 3);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_8E6C, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, at3, sizeof at3) == 0);
        FT_CHECK(memcmp(mot22, mex, sizeof mex) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(ps1ram + MOT, mex, sizeof mex) == 0);
    }
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + MOT, msave, sizeof msave);
}
