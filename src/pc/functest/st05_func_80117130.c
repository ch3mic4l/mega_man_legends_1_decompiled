/* DATA-OK: synthetic record images and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's func_80117130 (text_80116F7C.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * lbu +0, sh 0x80 at +0x64, ori 2, sb +0; jal func_8002F9C4(rec, 0); sw 0x01D701D7 at +0x158, sw 0x1D7 at +0x15C, sh 0x4210 at
 * +0x15E; jal func_80048E6C(rec) with sw 0 at +0x78 in its delay slot; sh v0 at +0x16, sw v0 << 16 at +0x20, sh 0 at +0x6E/+0xB0/
 * +0xB2, sw &D_80131824 at +0x10; jal func_800322A8(rec, 0, 0); sb 0 at +9. All three callees are recording doubles (order,
 * arguments, the record at each call); each writes junk over every field stored after it, so a store moved across a call shows,
 * and func_80048E6C's result runs through the 16-bit and the shifted store. Cases: results at the 16-bit and 32-bit edges. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st05__func_80117130(StgRec *);
#define REC 0x1a0000u

typedef struct { u16 off, size; u32 val; } St;
/* the stores after func_8002F9C4, after func_80048E6C and after func_800322A8, in asm order (s2's result values set per case) */
static const St s1[] = {{0x158, 4, 0x01D701D7u}, {0x15C, 4, 0x1D7}, {0x15E, 2, 0x4210}, {0x78, 4, 0}};
static St s2[] = {{0x16, 2, 0}, {0x20, 4, 0}, {0x6E, 2, 0}, {0xB0, 2, 0}, {0xB2, 2, 0}, {0x10, 4, 0}};
static const St s3[] = {{9, 1, 0}};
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

static u32 ret;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: junk over the later stores */
        put(r, s1, NS(s1), 1);
        put(r, s2, NS(s2), 1);
        put(r, s3, NS(s3), 1);
    } else if (n == 1 && kind == FTG_8E6C) {
        /* PS1-layout: junk over the later stores */
        put(r, s2, NS(s2), 1);
        put(r, s3, NS(s3), 1);
        return (s32)ret;
    } else if (n == 2 && kind == FTG_22A8) {
        put(r, s3, NS(s3), 1); /* PS1-layout: junk over +9 */
    }
    return 0;
}

void functest_st05_func_80117130(void) {
    static const u32 rets[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x10000, 0x12345678u, 0xffffffffu, 0x80000000u, 0x7fffffffu};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], at3[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned i, j, n = 0;
    memcpy(saved, r, sizeof saved);
    for (i = 0; i < NS(rets); i++) for (j = 0; j < 4; j++, n++) {
        ret = rets[i];
        s2[0].val = ret & 0xffff;
        s2[1].val = ret << 16;
        s2[5].val = PS1_A(ps1ram + 0x131824u); /* &D_80131824 (overlay data lives in ps1ram) */
        ftc_fill(init, sizeof init, n);
        init[0] = (u8)(j * 0x55); /* PS1-layout: bit 1 set and clear */
        memcpy(at1, init, sizeof at1);
        ftc_put16(at1, 0x64, 0x80);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* func_8002F9C4's effect, then the stores before func_80048E6C */
        put(at2, s1, NS(s1), 1);
        put(at2, s2, NS(s2), 1);
        put(at2, s3, NS(s3), 1);
        put(at2, s1, NS(s1), 0);
        memcpy(at3, at2, sizeof at3); /* func_80048E6C's effect, then the stores before func_800322A8 */
        put(at3, s2, NS(s2), 1);
        put(at3, s3, NS(s3), 1);
        put(at3, s2, NS(s2), 0);
        memcpy(ex, at3, sizeof ex); /* func_800322A8's effect, then the last store */
        put(ex, s3, NS(s3), 1);
        put(ex, s3, NS(s3), 0);
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__func_80117130((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 3);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_8E6C, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, at3, sizeof at3) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
}
