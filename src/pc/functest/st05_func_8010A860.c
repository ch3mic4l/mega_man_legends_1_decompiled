/* DATA-OK: synthetic record images, a synthetic D_80098844 table and entries, scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's func_8010A860 (text_801060D4.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * lbu/ori 2/sb +0; jal func_8002F9C4(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0x4210 at +0x15E, sh 0 at +0x54/+0x58,
 * sw 0 at +0x64/+0x44/+0x48, sh 0x10E at +0x348, sw 0 at +0x34C/+0x350/+0x35C/+0x360, sh 0 at +0x37C; jal func_80036478(rec + 0x36C,
 * 0, -0x60); sh 0x12C at +0x37E; then (all read after the call) byte 0x18 of the entry (word D_80098844)[lbu +2]; sw &D_80130ACC at
 * +0x78, sh that byte at +0x6E/+0xB0/+0xB2, lbu +3, sw 0 at +0x10; switch on +3: 0/1/2 -> sb 1 at +8, sb 0/2/3 at +9, sh 0 at +0xA,
 * jal func_800322A8(rec, 0, 0), and for 1 only lhu +0x348 (reloaded after the call) & 0xFEFF stored back; any other value skips all
 * of that; jal func_8010A9EC(rec). The four callees are recording doubles (order, arguments, the record at each call).
 * func_8002F9C4 writes junk over every later store, decoys at +2/+3 and points D_80098844 at a decoy table; func_80036478 writes junk
 * over the later stores, sets the final +2/+3 and the real table; func_800322A8 writes junk over +8..+0xB and a new +0x348, so a
 * store or read moved across a call shows. Cases: +3 in 0..3, 0x42 (the throw's value), 0xFF; f02 at both ends; tables in KSEG0
 * and KSEG1; +0x348 with and without bit 8 after func_800322A8. */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st05__func_8010A860(StgRec *);
#define REC 0x1a0000u
#define DW 0x00098844u  /* the word D_80098844 (main data, in ps1ram) */
#define TB 0x00181000u  /* the real table: 256 words */
#define TB2 0x00181400u /* the decoy table */
#define DB 0x00182000u  /* the real entries: 256 of 0x20 bytes */
#define DB2 0x00184000u /* the decoy entries */

typedef struct { u16 off, size; u32 val; } St;

/* the stores after func_8002F9C4, then after func_80036478 (values of s2 set per case) */
static const St s1[] = {{0x158, 4, 0x02000200u}, {0x15C, 4, 0x200}, {0x15E, 2, 0x4210}, {0x54, 2, 0}, {0x58, 2, 0}, {0x64, 4, 0},
                        {0x44, 4, 0}, {0x48, 4, 0}, {0x348, 2, 0x10E}, {0x34C, 4, 0}, {0x350, 4, 0}, {0x35C, 4, 0}, {0x360, 4, 0},
                        {0x37C, 2, 0}};
static St s2[] = {{0x37E, 2, 0x12C}, {0x78, 4, 0}, {0x6E, 2, 0}, {0xB0, 2, 0}, {0xB2, 2, 0}, {0x10, 4, 0},
                  {8, 1, 1}, {9, 1, 0}, {0xA, 2, 0}};
static const St s3[] = {{8, 1, 0}, {9, 1, 0}, {0xA, 1, 0}, {0xB, 1, 0}};
#define NS(a) (sizeof(a) / sizeof((a)[0]))

static void put(u8 *p, const St *s, unsigned n, int junk) {
    unsigned i;
    for (i = 0; i < n; i++) {
        u32 v = junk ? 0x5AC3E1F7u ^ (s[i].off * 0x9E37u) ^ (junk * 0x1111u) : s[i].val;
        if (s[i].size == 4) ftc_put32(p, s[i].off, v);
        else if (s[i].size == 2) ftc_put16(p, s[i].off, v);
        else p[s[i].off] = (u8)v;
    }
}

static u8 x02[2], x03[2];
static u16 e348;
static u32 dwreal;

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: junk over the later stores; decoys for +2, +3 and D_80098844 */
        put(r, s1, NS(s1), 1);
        put(r, s2, NS(s2), 1);
        r[2] = x02[0];
        r[3] = x03[0];
    } else if (n == 1 && kind == FTG_6478) {
        /* PS1-layout: junk over the later stores; the final +2, +3 and D_80098844 */
        put(r, s2, NS(s2), 2);
        r[2] = x02[1];
        r[3] = x03[1];
        ftc_put32(ps1ram, DW, dwreal);
    } else if (n == 2 && kind == FTG_22A8) {
        put(r, s3, NS(s3), 3); /* PS1-layout: junk over +8..+0xB, a new +0x348 */
        ftc_put16(r, 0x348, e348);
    }
    return 0;
}

void functest_st05_func_8010A860(void) {
    static const u8 f03s[] = {0, 1, 2, 3, 0x42, 0xff};
    static const u8 f02s[] = {0, 1, 0x80, 0xff};
    static const u8 e18s[] = {0, 1, 0x7f, 0xff};
    static const u16 h348s[] = {0x10E, 0xFFFF, 0x0100, 0xFEFF};
    static const u8 f09s[] = {0, 2, 3};
    static u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], at3[FTC_SNAP], ex[FTC_SNAP];
    static u8 tsave[0x800], dsave[0x4000];
    u8 dwsave[4];
    u8 *r = ps1ram + REC;
    unsigned a, b, k, j, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(tsave, ps1ram + TB, sizeof tsave);
    memcpy(dsave, ps1ram + DB, sizeof dsave);
    memcpy(dwsave, ps1ram + DW, 4);
    for (a = 0; a < NS(f03s); a++) for (b = 0; b < 4; b++) for (k = 0; k < 2; k++, n++) {
        u32 seg = k ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        u8 f03 = f03s[a], f02 = f02s[b], e18 = e18s[(a + b + k) & 3];
        int sw = f03 <= 2;
        e348 = h348s[(b + k) & 3];
        ftc_fill(ps1ram + DB, 0x4000, n + 5);
        for (j = 0; j < 256; j++) {
            ftc_put32(ps1ram, TB + 4 * j, seg + DB + 0x20 * j);
            ftc_put32(ps1ram, TB2 + 4 * j, seg + DB2 + 0x20 * j);
            ps1ram[DB + 0x20 * j + 0x18] = (u8)(e18 ^ 0x5A);
            ps1ram[DB2 + 0x20 * j + 0x18] = (u8)~e18;
        }
        ps1ram[DB + 0x20 * f02 + 0x18] = e18;
        ftc_put32(ps1ram, DW, seg + TB2);
        dwreal = seg + TB;
        x02[0] = (u8)(f02 + 1);
        x02[1] = f02;
        x03[0] = (u8)(f03 ^ 1);
        x03[1] = f03;
        s2[1].val = PS1_A(ps1ram + 0x130ACCu); /* &D_80130ACC */
        s2[2].val = s2[3].val = s2[4].val = e18;
        s2[7].val = sw ? f09s[f03] : 0;
        ftc_fill(init, sizeof init, n);
        init[2] = (u8)~f02; /* PS1-layout */
        init[3] = (u8)(f03 + 2);
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* func_8002F9C4's effect, then the stores before func_80036478 */
        put(at2, s1, NS(s1), 1);
        put(at2, s2, NS(s2), 1);
        at2[2] = x02[0];
        at2[3] = x03[0];
        put(at2, s1, NS(s1), 0);
        memcpy(at3, at2, sizeof at3); /* func_80036478's effect, then the stores before func_800322A8 */
        put(at3, s2, NS(s2), 2);
        at3[2] = x02[1];
        at3[3] = x03[1];
        put(at3, s2, sw ? NS(s2) : 6, 0);
        memcpy(ex, at3, sizeof ex);
        if (sw) { /* func_800322A8's effect, then case 1's flag clear */
            put(ex, s3, NS(s3), 3);
            ftc_put16(ex, 0x348, f03 == 1 ? (u16)(e348 & 0xFEFF) : e348);
        }
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        ft_st05_callee_dbl = 1;
        st05__func_8010A860((StgRec *)r);
        ft_st05_callee_dbl = 0;
        ftc_end();
        FT_CHECK(ftc_n == (sw ? 4u : 3u));
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_6478, ftc_p(REC + 0x36C), 0, 0xFFFFFFA0u));
        if (sw) FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(sw ? 3 : 2, FTG_ST05_A9EC, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        if (sw) FT_CHECK(memcmp(ftc_log[2].snap, at3, sizeof at3) == 0);
        FT_CHECK(memcmp(ftc_log[sw ? 3 : 2].snap, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + TB, tsave, sizeof tsave);
    memcpy(ps1ram + DB, dsave, sizeof dsave);
    memcpy(ps1ram + DW, dwsave, 4);
}
