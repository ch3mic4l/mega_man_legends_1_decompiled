/* DATA-OK: synthetic record images, a synthetic D_8009884C table and entries, scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st06's func_80117160 (text_80116DD4.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * lbu/ori 2/sb +0; jal func_8002F9C4(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0x4210 at +0x15E, sh 0 at +0x54/+0x58,
 * sw 0 at +0x64/+0x44/+0x48, sh 0x26 at +0x440, sw 0 at +0x444/+0x448/+0x458/+0x45C; jal func_80036478(rec + 0x468, 0, -0x60);
 * sw 0 at +0x4A0/+0x4A4/+0x4B0/+0x4B4/+0x4B8, sh 0 at +0x44C/+0x44E/+0x4C0/+0x4C2/+0x4C8; jal Map_cell_tile(&D_801258B8); sw v0 at
 * +0x4CC; lbu +2, the word D_8009884C, the entry word at it + f02 * 4, lb +0xC, lbu entry +8 (all read after Map_cell_tile); sw
 * &D_801258AC at +0x78, sb 1 at +8, sw 0 at +0x10, sb 6 at +9, sh 0 at +0xA, sh (entry +8) << 5 at +0x6E/+0xB0/+0xB2;
 * jal func_800322A8(rec, 0, (s8)+0xC); jal func_80117290(rec). All five callees are recording doubles (order, arguments, the record
 * at each call; the record runs to +0x4D0, so the part above the 0x400-byte snapshot is copied by the effect). Each callee writes
 * junk over every field stored after it, func_8002F9C4 and func_80036478 change +2 and +0xC, and Map_cell_tile sets their final
 * values and switches D_8009884C from a decoy table to the real one, so a store or read moved across a call shows. Cases: both
 * tables in KSEG0 and KSEG1, f02 at both ends and 0x80, entry bytes to 0xFF, a signed +0xC, Map_cell_tile results. */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st06__func_80117160(u8 *);
#define REC 0x1a0000u
#define RLEN 0x4D0u
#define HI (RLEN - FTC_SNAP)
#define DW 0x0009884Cu /* the word D_8009884C (main data, in ps1ram) */
#define TB 0x00181000u /* the real table: 256 words */
#define TB2 0x00181400u /* the decoy table */
#define DB 0x00182000u /* the real entries: 256 of 0x10 bytes */
#define DB2 0x00183000u /* the decoy entries */

enum { K_CELL = FTG_N };
typedef struct { u16 off, size; u32 val; } St;

/* the stores after func_8002F9C4, after func_80036478 and after Map_cell_tile, in asm order (S3's values set per case) */
static const St s1[] = {{0x158, 4, 0x02000200u}, {0x15C, 4, 0x200}, {0x15E, 2, 0x4210}, {0x54, 2, 0}, {0x58, 2, 0}, {0x64, 4, 0},
                        {0x44, 4, 0}, {0x48, 4, 0}, {0x440, 2, 0x26}, {0x444, 4, 0}, {0x448, 4, 0}, {0x458, 4, 0}, {0x45C, 4, 0}};
static const St s2[] = {{0x4A0, 4, 0}, {0x4A4, 4, 0}, {0x4B0, 4, 0}, {0x4B4, 4, 0}, {0x4B8, 4, 0},
                        {0x44C, 2, 0}, {0x44E, 2, 0}, {0x4C0, 2, 0}, {0x4C2, 2, 0}, {0x4C8, 2, 0}};
static St s3[] = {{0x4CC, 4, 0}, {0x78, 4, 0}, {8, 1, 1}, {0x10, 4, 0}, {9, 1, 6}, {0xA, 2, 0}, {0x6E, 2, 0}, {0xB0, 2, 0}, {0xB2, 2, 0}};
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

static u8 hi[FTC_MAX][HI];
static u8 x02[3], x0c[3];
static u32 dwreal, cellret;

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n < FTC_MAX) memcpy(hi[n], r + FTC_SNAP, HI);
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: junk over the later stores; decoys for +2 and +0xC */
        put(r, s1, NS(s1), 1);
        put(r, s2, NS(s2), 1);
        put(r, s3, NS(s3), 1);
        r[2] = x02[0];
        r[0xC] = x0c[0];
    } else if (n == 1 && kind == FTG_6478) {
        /* PS1-layout: junk over the later stores; +2 and +0xC */
        put(r, s2, NS(s2), 1);
        put(r, s3, NS(s3), 1);
        r[2] = x02[1];
        r[0xC] = x0c[1];
    } else if (n == 2 && kind == K_CELL) {
        /* PS1-layout: junk over the later stores; the final +2 and +0xC */
        put(r, s3, NS(s3), 1);
        r[2] = x02[2];
        r[0xC] = x0c[2];
        ftc_put32(ps1ram, DW, dwreal);
        return (s32)cellret;
    }
    return 0;
}

static s32 h_cell(s16 *p) { return (s32)ftc_hook(K_CELL, (long long)(intptr_t)p, 0, 0); }

void functest_st06_func_80117160(void) {
    static const u8 f02s[] = {0, 1, 0x80, 0xff};
    static const u8 e8s[] = {0, 1, 0x7f, 0xff};
    static const u8 f0cs[] = {0, 0x7f, 0x80, 0xff};
    static const u32 rets[] = {0, 1, 0xffffffffu, 0x80000000u};
    static u8 saved[RLEN], init[RLEN], at1[RLEN], at2[RLEN], at3[RLEN], ex[RLEN];
    static u8 tsave[0x800], dsave[0x2000];
    u8 dwsave[4];
    u8 *r = ps1ram + REC;
    unsigned a, b, k, i, j, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(tsave, ps1ram + TB, sizeof tsave);
    memcpy(dsave, ps1ram + DB, sizeof dsave);
    memcpy(dwsave, ps1ram + DW, 4);
    ft_hook_Map_cell_tile = h_cell;
    for (a = 0; a < 4; a++) for (b = 0; b < 4; b++) for (k = 0; k < 2; k++) for (i = 0; i < 2; i++, n++) {
        u32 seg = k ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        u8 f02 = f02s[a], e8 = e8s[(a + b + i) & 3], f0c = f0cs[b];
        ftc_fill(ps1ram + DB, 0x2000, n + 3);
        for (j = 0; j < 256; j++) {
            ftc_put32(ps1ram, TB + 4 * j, seg + DB + 0x10 * j);
            ftc_put32(ps1ram, TB2 + 4 * j, seg + DB2 + 0x10 * j);
            ps1ram[DB + 0x10 * j + 8] = (u8)(e8 ^ 0x5A);
            ps1ram[DB2 + 0x10 * j + 8] = (u8)~e8;
        }
        ps1ram[DB + 0x10 * f02 + 8] = e8;
        ftc_put32(ps1ram, DW, seg + TB2);
        dwreal = seg + TB;
        cellret = rets[(b + i) & 3];
        x02[0] = (u8)(f02 + 1);
        x02[1] = (u8)(f02 ^ 0x80);
        x02[2] = f02;
        x0c[0] = (u8)~f0c;
        x0c[1] = (u8)(f0c + 1);
        x0c[2] = f0c;
        s3[0].val = cellret;
        s3[1].val = PS1_A(ps1ram + 0x1258ACu); /* &D_801258AC */
        s3[6].val = s3[7].val = s3[8].val = (u32)e8 << 5;
        ftc_fill(init, sizeof init, n);
        init[2] = (u8)~f02; /* PS1-layout */
        init[0xC] = (u8)(f0c ^ 0x40);
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* func_8002F9C4's effect, then the stores before func_80036478 */
        put(at2, s1, NS(s1), 1);
        put(at2, s2, NS(s2), 1);
        put(at2, s3, NS(s3), 1);
        at2[2] = x02[0];
        at2[0xC] = x0c[0];
        put(at2, s1, NS(s1), 0);
        memcpy(at3, at2, sizeof at3); /* func_80036478's effect, then the stores before Map_cell_tile */
        put(at3, s2, NS(s2), 1);
        put(at3, s3, NS(s3), 1);
        at3[2] = x02[1];
        at3[0xC] = x0c[1];
        put(at3, s2, NS(s2), 0);
        memcpy(ex, at3, sizeof ex); /* Map_cell_tile's effect, then the stores after it */
        put(ex, s3, NS(s3), 1);
        ex[2] = x02[2];
        ex[0xC] = x0c[2];
        put(ex, s3, NS(s3), 0);
        memcpy(r, init, sizeof init);
        memset(hi, 0, sizeof hi);
        ftc_begin(REC);
        ftc_effect = effect;
        st06__func_80117160(r);
        ftc_end();
        FT_CHECK(ftc_n == 5);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_6478, ftc_p(REC + 0x468), 0, 0xFFFFFFA0u));
        FT_CHECK(ftc_is(2, K_CELL, ftc_p(0x1258B8u), 0, 0)); /* &D_801258B8 */
        FT_CHECK(ftc_is(3, FTG_22A8, ftc_p(REC), 0, (s8)f0c));
        FT_CHECK(ftc_is(4, FTG_ST06_7290, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, FTC_SNAP) == 0 && memcmp(hi[0], at1 + FTC_SNAP, HI) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, FTC_SNAP) == 0 && memcmp(hi[1], at2 + FTC_SNAP, HI) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, at3, FTC_SNAP) == 0 && memcmp(hi[2], at3 + FTC_SNAP, HI) == 0);
        FT_CHECK(memcmp(ftc_log[3].snap, ex, FTC_SNAP) == 0 && memcmp(hi[3], ex + FTC_SNAP, HI) == 0);
        FT_CHECK(memcmp(ftc_log[4].snap, ex, FTC_SNAP) == 0 && memcmp(hi[4], ex + FTC_SNAP, HI) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    ft_hook_Map_cell_tile = NULL;
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + TB, tsave, sizeof tsave);
    memcpy(ps1ram + DB, dsave, sizeof dsave);
    memcpy(ps1ram + DW, dwsave, 4);
}
