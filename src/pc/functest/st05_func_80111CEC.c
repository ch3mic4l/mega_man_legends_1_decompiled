/* DATA-OK: synthetic record images, synthetic near-object entries, type tables and globals, scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's func_80111CEC (text_80110D38.c, FUNCTIONAL): the set-up of a stage object with the sub-record at +0x328.
 * Modelled from the asm, in its order: lbu +3 & 0x40 picks 0x200 or 0 for sub+0 (sh); sh 0 at +0x54, +0x58, sw 0 at +0x64, +0x44,
 * +0x48; +0 |= 2; +3 &= 0x1F; sh +0x56 = (+0xC << 9) & 0xE00; +0xC &= 0xF0; jal func_8002F9C4(obj, obj + 3). Then sw 0x02000200 at
 * +0x158, 0x200 at +0x15C, sw 0 at sub+4, +8, +0x14, +0x18, sub+0 |= 0xB2 (read after the call), lb +0xD, jal func_80036294(id); sw
 * v0 at sub+0x34, lbu v0[2], lw D_80098844, the table word, its byte +0xF (all after the call), jal func_80036478(sub + 0x24, byte,
 * -0x60). Then sub+0x3C = &sub+0x40, sh 0 at sub+0x40, +0x42, sw 0 at sub+0x48..0x5C, sh 0 at sub+0x38, +0x6E, +0xB0, +0xB2, sw
 * &D_801313BC at +0x78, sw 0 at +0x10, jal func_80048E6C(obj); sh v0 at +0x16, sw v0 << 16 at +0x20; lw sub+0x34 again, its byte +0xF
 * bit 2: set: +8 = 5, +9 = 4; else +8 = 1 and lbu +3 == 2: +9 = 3, D_80138024 = 2; else +9 = 1; sh 0 at +0xA in each arm. jal
 * func_800322A8(obj, 0, 0); sh 0x4210 at +0x15E; jal func_80031418(); sw v0 at sub+0x44; when non-null: +0 = 1, then through sub+0x44
 * (reloaded) +2 = 0, +3 = 0x40, sw 0 at +8, +0xC, +0x1C/+0x20/+0x24 = vx, vy - 0x180, vz (lh +0x180..) << 16, jal func_80030150(
 * comp + 0x1C, comp + 0x14), then the 8 bytes +0x54..0x5B to sub+0x44's object +0x54 (both read after the call). All callees are
 * recording doubles (order, arguments, the record, the entries and tables, D_80138024 and D_80098844 at each call); each rewrites the
 * whole record and the bytes the code reads after it, and the starting table pointer, entry type and +0xF bytes are decoys, so a read
 * hoisted above a call or a store sunk below one shows. Cases: bit 2 set and clear, kinds 2, 1, 0x1F, 0x42, a companion or none, bit
 * 6 of +3 set and clear, KSEG0 and KSEG1 addresses, signed ids and grounds, types at both ends, extreme vectors; branch coverage is
 * checked. */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st05__func_80111CEC(StgRec *);
#define REC 0x1a0000u
#define G24 0x138024u   /* D_80138024 (overlay bss, in ps1ram) */
#define G44 0x098844u   /* D_80098844: the address of the type table (main data, in ps1ram) */
#define D3BC 0x1313BCu  /* D_801313BC (overlay data, in ps1ram): only its address is used */
#define W 0x181000u     /* the world the callees hand back: */
#define WLEN 0x2000u
#define ENT 0x181000u   /*   the entry func_80036294 returns */
#define ENT2 0x181010u  /*   the entry func_80048E6C links at sub+0x34 instead */
#define DEC 0x181020u   /*   the type entry of the decoy table */
#define COMP 0x181100u  /*   the companion func_80031418 returns */
#define COMP2 0x181180u /*   the companion func_80030150 links at sub+0x44 instead */
#define TB 0x181400u    /*   the type table D_80098844 points to after func_80036294: 256 words */
#define TB2 0x181800u   /*   the decoy table it points to before: 256 words, all DEC */
#define TE 0x182000u    /*   256 type entries of 0x10 bytes */

enum { K_LOOK = FTG_N };

static const u8 ids[] = {0, 1, 0x7F, 0x80, 0xFF, 0x13, 0x40, 0xC1};
static const u8 types[] = {0, 1, 0xFF, 0x80, 0x7F, 0x22, 0x10, 0xFE};
static const s32 grounds[] = {0, -5, 0x8000, 0x12345, -0x8000, 1, 0x7FFF, -0xFFFF};
static const s16 vecs[8][3] = {{0, 0, 0}, {-1, -0x8000, 1}, {0x7FFF, 0x180, -0x7FFF}, {0x1234, 0x17F, -0x1234},
                               {-0x8000, 0x7FFF, 0x7FFF}, {5, -0x7E80, -5}, {0x100, 0x181, 0x200}, {-0x200, -1, 0x4321}};
static unsigned cn, sd;  /* the case number, its seed (0..7) */
static u32 seg;          /* KSEG0 or KSEG1 base of the addresses the callees hand over */
static u8 kind_c, comp_c;

static u32 phys(u32 a) { return a & 0x1FFFFFu; }

/* the effect of call n on the record, the world, D_80138024 and D_80098844 (used live and to build the expectation) */
static void apply(unsigned n, int kind, u8 *r, u8 *w, u8 *g44) {
    ftc_fill(r, FTC_SNAP, cn * 16 + n + 1);
    switch (kind) {
    case FTG_F9C4:
        r[0x328] &= 0xFE; /* PS1-layout: flags bit 0 clear, so an or of 0xB3 shows */
        r[0xD] = ids[sd]; /* PS1-layout */
        r[3] = kind_c == 2 ? 1 : 2; /* PS1-layout: a decoy kind */
        break;
    case K_LOOK:
        ftc_put32(g44, 0, seg + TB);
        w[ENT - W + 2] = types[sd]; /* PS1-layout */
        break;
    case FTG_8E6C:
        ftc_put32(r, 0x35C, seg + ENT2);
        r[3] = kind_c; /* PS1-layout */
        break;
    case FTG_ST08_31418:
        ftc_put16(r, 0x180, (u16)vecs[sd][0]);
        ftc_put16(r, 0x182, (u16)vecs[sd][1]);
        ftc_put16(r, 0x184, (u16)vecs[sd][2]);
        break;
    case FTG_30150:
        ftc_put32(r, 0x36C, seg + COMP2);
        break;
    default:
        break;
    }
}

static long long result(int kind) {
    return kind == K_LOOK ? ftc_p(ENT) : kind == FTG_8E6C ? (long long)grounds[sd]
         : kind == FTG_ST08_31418 ? (comp_c ? ftc_p(COMP) : 0) : 0;
}

/* the world, D_80138024 and D_80098844 at each call (live) */
static u8 ws[FTC_MAX][WLEN], g24s[FTC_MAX][4], g44s[FTC_MAX][4];

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (n < FTC_MAX) {
        memcpy(ws[n], ps1ram + W, WLEN);
        memcpy(g24s[n], ps1ram + G24, 4);
        memcpy(g44s[n], ps1ram + G44, 4);
    }
    apply(n, kind, ps1ram + REC, ps1ram + W, ps1ram + G44);
    return result(kind);
}

static u8 *h_look(s32 id) { return (u8 *)(intptr_t)ftc_hook(K_LOOK, id, 0, 0); }

/* the expectation: the calls and the images at each, built by running the asm's steps on the images */
typedef struct { int kind; long long a, b, c; } Call;
static Call xc[FTC_MAX];
static u8 xr[FTC_MAX][FTC_SNAP], xw[FTC_MAX][WLEN], x24[FTC_MAX][4], x44[FTC_MAX][4];
static unsigned xn;
static u8 er[FTC_SNAP], ew[WLEN], e24[4], e44[4];
static unsigned cov[8];

static long long xcall(int kind, long long a, long long b, long long c) {
    if (xn < FTC_MAX) {
        xc[xn] = (Call){kind, a, b, c};
        memcpy(xr[xn], er, FTC_SNAP);
        memcpy(xw[xn], ew, WLEN);
        memcpy(x24[xn], e24, 4);
        memcpy(x44[xn], e44, 4);
    }
    apply(xn, kind, er, ew, e44);
    xn++;
    return result(kind);
}

/* the world image at a PS1 address (KSEG0 or KSEG1) inside it */
static u8 *wat(u32 a) {
    u32 p = phys(a);
    FT_CHECK(p >= W && p < W + WLEN);
    return ew + (p - W);
}

static void model(void) {
    u32 v, tab, word;
    u8 *ent, *q;
    s32 g;
    ftc_put16(er, 0x328, er[3] & 0x40 ? 0x200 : 0);
    cov[er[3] & 0x40 ? 5 : 6]++;
    ftc_put16(er, 0x54, 0);
    ftc_put16(er, 0x58, 0);
    ftc_put32(er, 0x64, 0);
    ftc_put32(er, 0x44, 0);
    ftc_put32(er, 0x48, 0);
    er[0] |= 2;
    er[3] &= 0x1F; /* PS1-layout */
    ftc_put16(er, 0x56, ((u32)er[0xC] << 9) & 0xE00);
    er[0xC] &= 0xF0; /* PS1-layout */
    xcall(FTG_F9C4, ftc_p(REC), ftc_p(REC + 3), 0);
    ftc_put32(er, 0x158, 0x02000200);
    ftc_put32(er, 0x15C, 0x200);
    ftc_put32(er, 0x32C, 0);
    ftc_put32(er, 0x330, 0);
    ftc_put32(er, 0x33C, 0);
    ftc_put32(er, 0x340, 0);
    ftc_put16(er, 0x328, ftc_get16(er, 0x328) | 0xB2);
    ent = (u8 *)(intptr_t)xcall(K_LOOK, (s8)er[0xD], 0, 0);
    FT_CHECK(ent == ps1ram + ENT);
    ftc_put32(er, 0x35C, PS1_A(ent));
    tab = ftc_get32(e44, 0);
    word = ftc_get32(wat(tab), ew[ENT - W + 2] * 4);
    xcall(FTG_6478, ftc_p(REC + 0x34C), wat(word)[0xF], 0xFFFFFFA0u);
    ftc_put32(er, 0x364, PS1_A(ps1ram + REC + 0x368));
    ftc_put16(er, 0x368, 0);
    ftc_put16(er, 0x36A, 0);
    for (v = 0x370; v <= 0x384; v += 4) ftc_put32(er, v, 0);
    ftc_put16(er, 0x360, 0);
    ftc_put16(er, 0x6E, 0);
    ftc_put16(er, 0xB0, 0);
    ftc_put16(er, 0xB2, 0);
    ftc_put32(er, 0x78, PS1_A(ps1ram + D3BC));
    ftc_put32(er, 0x10, 0);
    g = (s32)xcall(FTG_8E6C, ftc_p(REC), 0, 0);
    ftc_put16(er, 0x16, (u32)g);
    ftc_put32(er, 0x20, (u32)g << 16);
    if (wat(ftc_get32(er, 0x35C))[0xF] & 4) {
        er[8] = 5;
        er[9] = 4;
        cov[0]++;
    } else {
        er[8] = 1;
        if (er[3] == 2) {
            er[9] = 3;
            ftc_put32(e24, 0, 2);
            cov[1]++;
        } else {
            er[9] = 1;
            cov[2]++;
        }
    }
    ftc_put16(er, 0xA, 0);
    xcall(FTG_22A8, ftc_p(REC), 0, 0);
    ftc_put16(er, 0x15E, 0x4210);
    q = (u8 *)(intptr_t)xcall(FTG_ST08_31418, 0, 0, 0);
    ftc_put32(er, 0x36C, PS1_A(q));
    if (q == NULL) {
        cov[3]++;
        return;
    }
    cov[4]++;
    FT_CHECK(q == ps1ram + COMP);
    wat(PS1_A(q))[0] = 1;
    q = wat(ftc_get32(er, 0x36C));
    q[2] = 0; /* PS1-layout */
    q[3] = 0x40; /* PS1-layout */
    ftc_put32(q, 8, 0);
    ftc_put32(q, 0xC, 0);
    ftc_put32(q, 0x1C, (u32)ftc_s16(ftc_get16(er, 0x180)) << 16);
    ftc_put32(q, 0x20, ((u32)ftc_s16(ftc_get16(er, 0x182)) - 0x180u) << 16);
    ftc_put32(q, 0x24, (u32)ftc_s16(ftc_get16(er, 0x184)) << 16);
    v = phys(ftc_get32(er, 0x36C));
    xcall(FTG_30150, ftc_p(v + 0x1C), ftc_p(v + 0x14), 0);
    memcpy(wat(ftc_get32(er, 0x36C)) + 0x54, er + 0x54, 8); /* PS1-layout */
}

static u8 saved[FTC_SNAP], wsave[WLEN], s24[4], s44[4];

void functest_st05_func_80111CEC(void) {
    static const u8 kinds[] = {2, 1, 0x1F, 0x42};
    static u8 init[FTC_SNAP], winit[WLEN], i24[4], i44[4];
    u8 *r = ps1ram + REC;
    unsigned b, k, c, f, s, i, j;
    memcpy(saved, r, sizeof saved);
    memcpy(wsave, ps1ram + W, WLEN);
    memcpy(s24, ps1ram + G24, 4);
    memcpy(s44, ps1ram + G44, 4);
    ft_st05_collision_wrap = 1;
    ft_hook_func_80048E6C = NULL;
    ft_hook_func_80036294 = h_look;
    ft_hook_st08_hit = ftc_hook;
    memset(cov, 0, sizeof cov);
    cn = 0;
    for (b = 0; b < 2; b++) for (k = 0; k < 4; k++) for (c = 0; c < 2; c++) for (f = 0; f < 2; f++) for (s = 0; s < 2; s++)
    for (sd = 0; sd < 8; sd++, cn++) {
        u8 type = types[sd];
        kind_c = kinds[k];
        comp_c = (u8)c;
        seg = s ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        ftc_fill(init, sizeof init, cn + 7);
        init[3] = (u8)(((sd * 0x25u + 2) & 0xBF) | (f ? 0x40 : 0)); /* PS1-layout */
        init[0xC] = (u8)(sd * 0x3B + 7 + cn); /* PS1-layout */
        init[0xD] = (u8)(ids[sd] ^ 0x33); /* PS1-layout */
        /* the world: the tables, the type entries' +0xF bytes, the decoys */
        ftc_fill(winit, WLEN, cn + 3);
        for (i = 0; i < 256; i++) {
            ftc_put32(winit, TB - W + i * 4, seg + TE + i * 0x10);
            ftc_put32(winit, TB2 - W + i * 4, seg + DEC);
            winit[TE - W + i * 0x10 + 0xF] = (u8)(i * 7 + 0x13);
        }
        winit[DEC - W + 0xF] = (u8)~(type * 7 + 0x13);
        winit[ENT - W + 2] = (u8)(type ^ 0x5A);
        winit[ENT2 - W + 0xF] = (u8)((winit[ENT2 - W + 0xF] & ~4) | (b ? 4 : 0));
        winit[ENT - W + 0xF] = (u8)((winit[ENT - W + 0xF] & ~4) | (b ? 0 : 4));
        ftc_put32(i24, 0, 0x5A5A0000u ^ cn);
        ftc_put32(i44, 0, seg + TB2);
        /* the expectation */
        memcpy(er, init, sizeof er);
        memcpy(ew, winit, WLEN);
        memcpy(e24, i24, 4);
        memcpy(e44, i44, 4);
        xn = 0;
        model();
        /* the run */
        memcpy(r, init, sizeof init);
        memcpy(ps1ram + W, winit, WLEN);
        memcpy(ps1ram + G24, i24, 4);
        memcpy(ps1ram + G44, i44, 4);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__func_80111CEC((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == xn);
        for (j = 0; j < xn && j < ftc_n; j++) {
            FT_CHECK(ftc_is(j, xc[j].kind, xc[j].a, xc[j].b, xc[j].c));
            FT_CHECK(memcmp(ftc_log[j].snap, xr[j], FTC_SNAP) == 0);
            FT_CHECK(memcmp(ws[j], xw[j], WLEN) == 0);
            FT_CHECK(memcmp(g24s[j], x24[j], 4) == 0 && memcmp(g44s[j], x44[j], 4) == 0);
        }
        FT_CHECK(memcmp(r, er, sizeof er) == 0);
        FT_CHECK(memcmp(ps1ram + W, ew, WLEN) == 0);
        FT_CHECK(memcmp(ps1ram + G24, e24, 4) == 0 && memcmp(ps1ram + G44, e44, 4) == 0);
    }
    for (i = 0; i < 7; i++) FT_CHECK(cov[i] != 0);
    ft_hook_st08_hit = NULL;
    ft_hook_func_80036294 = NULL;
    ft_st05_collision_wrap = 0;
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + W, wsave, WLEN);
    memcpy(ps1ram + G24, s24, 4);
    memcpy(ps1ram + G44, s44, 4);
}
