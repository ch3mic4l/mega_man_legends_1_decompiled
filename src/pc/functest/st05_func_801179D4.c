/* DATA-OK: synthetic record images, synthetic D_80131890/D_80131894 words and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's func_801179D4 (text_80116F7C.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * lbu/ori 2/sb +0; jal func_8002F9C4(rec, 0); sw &D_801318CC at +0x78, sw &D_801318C0 at +0x10; jal func_80048E6C(rec); sw 0x02000200
 * at +0x158, lh +0x14, sh v0 at +0x16, sh 0x400 at +0x56, sw 0x200 at +0x15C, lh +0x16, sh 0 at +0x44/+0x46/+0x48/+0x4C/+0x4E/+0x50/
 * +0x54/+0x58, sb 0 at +0xD, sw (+0x14) << 16 at +0x1C, lh +0x18, sw (+0x16) << 16 at +0x20, lb +0xD, sw (+0x18) << 16 at +0x24,
 * sb (word D_80131894) at +0xE; jal func_800322A8(rec, word at D_80131894 + f0D * 8 - 4, 0); sw rec at D_8013808C; lbu +8, +1, sb
 * +8. The three callees are recording doubles (order, arguments, the record at each call). func_8002F9C4 writes junk over every
 * later store and decoys at +0x14/+0x18/+8; func_80048E6C writes the final +0x14/+0x18, switches D_80131890/D_80131894 from decoys
 * to their final words and returns the result; func_800322A8 rewrites +8 and D_8013808C, so a read or store moved across a call
 * shows. Cases: halfword signs, results at the 16-bit edges, +8 wrapping at 0xFF, table words at both ends. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st05__func_801179D4(StgRec *);
#define REC 0x1a0000u
#define T90 0x131890u /* D_80131890 (the word before D_80131894), then D_80131894[0]: overlay data lives in ps1ram */
#define G8C 0x13808Cu /* D_8013808C */

typedef struct { u16 off, size; u32 val; } St;
/* the stores after func_80048E6C, in asm order (values set per case) */
static St s2[] = {{0x158, 4, 0x02000200u}, {0x16, 2, 0}, {0x56, 2, 0x400}, {0x15C, 4, 0x200}, {0x44, 2, 0}, {0x46, 2, 0},
                  {0x48, 2, 0}, {0x4C, 2, 0}, {0x4E, 2, 0}, {0x50, 2, 0}, {0x54, 2, 0}, {0x58, 2, 0}, {0xD, 1, 0},
                  {0x1C, 4, 0}, {0x20, 4, 0}, {0x24, 4, 0}, {0xE, 1, 0}};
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

static u16 e14, e18;
static u8 e08;
static u32 ret, w90, w94;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: junk over the later stores and at +0x10/+0x78; decoys at +0x14/+0x18/+8 */
        put(r, s2, NS(s2), 1);
        ftc_put32(r, 0x10, 0x5A5A5A5Au);
        ftc_put32(r, 0x78, 0x3C3C3C3Cu);
        ftc_put16(r, 0x14, (u16)~e14);
        ftc_put16(r, 0x18, (u16)(e18 ^ 0x8001));
        r[8] = (u8)~e08;
    } else if (n == 1 && kind == FTG_8E6C) {
        /* PS1-layout: junk over the later stores; the final +0x14/+0x18 and table words */
        put(r, s2, NS(s2), 1);
        ftc_put16(r, 0x14, e14);
        ftc_put16(r, 0x18, e18);
        ftc_put32(ps1ram, T90, w90);
        ftc_put32(ps1ram, T90 + 4, w94);
        return (s32)ret;
    } else if (n == 2 && kind == FTG_22A8) {
        r[8] = e08; /* PS1-layout: +8, read after the call */
        ftc_put32(ps1ram, G8C, 0xDEADBEEFu);
    }
    return 0;
}

void functest_st05_func_801179D4(void) {
    static const u16 hv[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    static const u32 rets[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x12345678u, 0xffffffffu};
    static const u32 wv[] = {0, 1, 0x7f, 0x80, 0xff, 0x80000000u, 0xffffffffu, 0x12345678u};
    static const u8 bv[] = {0, 1, 0x7f, 0xff};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], at3[FTC_SNAP], ex[FTC_SNAP], tsave[8], gsave[4];
    u8 *r = ps1ram + REC;
    unsigned i, j, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(tsave, ps1ram + T90, sizeof tsave);
    memcpy(gsave, ps1ram + G8C, sizeof gsave);
    for (i = 0; i < 6; i++) for (j = 0; j < 7; j++, n++) {
        u16 y;
        e14 = hv[i];
        e18 = hv[(i + j + 1) % 6];
        e08 = bv[(i + j) & 3];
        ret = rets[j];
        w90 = wv[n & 7];
        w94 = wv[(n + 3) & 7];
        y = (u16)ret;
        s2[1].val = y;
        s2[13].val = (u32)e14 << 16;
        s2[14].val = (u32)y << 16;
        s2[15].val = (u32)e18 << 16;
        s2[16].val = w94 & 0xff;
        ftc_put32(ps1ram, T90, ~w90); /* decoys, replaced by func_80048E6C's effect */
        ftc_put32(ps1ram, T90 + 4, w94 ^ 0x01010101u);
        ftc_put32(ps1ram, G8C, 0x13579BDFu);
        ftc_fill(init, sizeof init, n);
        init[0] = (u8)(n * 0x55); /* PS1-layout: bit 1 set and clear */
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* func_8002F9C4's effect, then the two stores before func_80048E6C */
        put(at2, s2, NS(s2), 1);
        ftc_put16(at2, 0x14, (u16)~e14);
        ftc_put16(at2, 0x18, (u16)(e18 ^ 0x8001));
        at2[8] = (u8)~e08;
        ftc_put32(at2, 0x78, PS1_A(ps1ram + 0x1318CCu)); /* &D_801318CC */
        ftc_put32(at2, 0x10, PS1_A(ps1ram + 0x1318C0u)); /* &D_801318C0 */
        memcpy(at3, at2, sizeof at3); /* func_80048E6C's effect, then the stores before func_800322A8 */
        put(at3, s2, NS(s2), 1);
        ftc_put16(at3, 0x14, e14);
        ftc_put16(at3, 0x18, e18);
        put(at3, s2, NS(s2), 0);
        memcpy(ex, at3, sizeof ex);
        ex[8] = (u8)(e08 + 1);
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__func_801179D4((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 3);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_8E6C, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), (s32)w90, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, at3, sizeof at3) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
        FT_CHECK(ftc_get32(ps1ram, G8C) == PS1_A(r));
    }
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + T90, tsave, sizeof tsave);
    memcpy(ps1ram + G8C, gsave, sizeof gsave);
}
