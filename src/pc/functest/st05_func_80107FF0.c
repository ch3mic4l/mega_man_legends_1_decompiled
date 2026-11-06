/* DATA-OK: synthetic record images, a synthetic D_80098844 table and entries, scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's func_80107FF0 (text_801060D4.c, FUNCTIONAL): the set-up of an object with a child. Modelled from the asm,
 * in its order: lbu/ori 2/sb +0; lbu +3: unless its high nibble is 0x50, sh 0 at +0x54/+0x58, sh (lbu +0xC << 9) & 0xE00 at +0x56;
 * sw 0 at +0x64, sb lbu +0xC & 0xF0 at +0xC; jal func_8002F9C4(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0xE at +0x348,
 * sw 0 at +0x34C/+0x350/+0x35C/+0x360; jal func_80036478(rec + 0x36C, 0, -0x60); sw 0x7FFFFFFF at +0x37C; lbu +2, the word D_80098844,
 * the entry word, lbu +3, lbu entry +8; sw 0 at +0x78, sh the byte at +0x6E/+0xB0/+0xB2; unless that +3's high nibble is 0x50:
 * jal func_80048E6C(rec), sh v0 at +0x16, sw v0 << 16 at +0x20; lbu +3 (reloaded), sb 1 at +8; the switch on its high nibble (0: +9 = 0,
 * 22A8 arg 0; 0x10: 0xE, 1; 0x20: 0xD, 0xC; 0x30: 0x10, 0xA with +0 &= 0xFD and +0x348 = (lhu +0x348 & 0xFFF9) | 0x20; 0x40: 0xF, 0
 * with +0xD = 0 and the same two; 0x50: 0xB, 0x25; others: no store, no call) and jal func_800322A8(rec, arg, 0); lbu +3, lb +0xC,
 * sh 0 at +0xA, sb +3 & 0xF at +3; if +0xC != 0: jal func_80031518(), sw v0 at +0x380, and if non-null, through the link reloaded
 * from +0x380 at each store: child +0 = 1, +2 = 6, +3 = 0x80, +0x14/+0x16/+0x18 = rec lhu +0x14, +0x16 - 0x64, +0x18 (read after the
 * call), +0x1C/+0x20/+0x24 = child lh +0x14/+0x16/+0x18 << 16, +8 = 4, sw 0x20 at +0x9C, sw 0x10 at +0xA0; sh 0x4210 at +0x15E.
 * All five callees are recording doubles (order, arguments, the record at each call; func_80031518 through its hook). Each writes
 * junk over every field stored after it and changes +3 and +0xC (and the allocation the parent's position), func_80036478 sets the
 * final +2 and switches D_80098844 from a decoy table to the real one, so a store or read moved across a call shows. Cases: every
 * kind nibble (two defaults), the 0x50 tests on each read of +3, +0xC zero / non-zero (signed), allocation null / non-null, the
 * table in KSEG0 and KSEG1, position halfwords at the 16-bit edges. */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st05__func_80107FF0(StgRec *);
#define REC 0x1a0000u
#define CHILD 0x1a1000u
#define CLEN 0x100u
#define DW 0x00098844u /* the word D_80098844 (main data, in ps1ram) */
#define TB 0x00181000u /* the real table: 256 words */
#define TB2 0x00181400u /* the decoy table */
#define DB 0x00182000u /* the real entries: 256 of 0x10 bytes */
#define DB2 0x00183000u /* the decoy entries */

enum { K_ALLOC = FTG_N };
enum { C_F9C4, C_6478, C_8E6C, C_22A8, C_ALLOC, C_N };
typedef struct { u16 off, size; } Fl;

/* every field the function stores after its first call */
static const Fl later[] = {{0x158, 4}, {0x15C, 4}, {0x348, 2}, {0x34C, 4}, {0x350, 4}, {0x35C, 4}, {0x360, 4}, {0x37C, 4},
                           {0x78, 4},  {0x6E, 2},  {0xB0, 2},  {0xB2, 2},  {0x16, 2},  {0x20, 4},  {8, 1},     {9, 1},
                           {0xA, 2},   {0xD, 1},   {0, 1},     {0x380, 4}, {0x15E, 2}, {0x54, 2},  {0x56, 2},  {0x58, 2},
                           {0x64, 4}};
#define NL (sizeof(later) / sizeof(later[0]))

static u8 x02, x03[C_N], x0c[C_N];
static u16 pos[3];
static s32 ground;
static int give;
static u32 seg;

/* a callee's effect on the record (the same function for the run and for the model) */
static long long fx(int c, u8 *r) {
    unsigned i;
    for (i = 0; i < NL; i++) {
        u32 v = 0xA5C3E1F7u ^ (later[i].off * 0x9E37u) ^ (u32)(c * 0x01010101u);
        if (later[i].size == 4) ftc_put32(r, later[i].off, v);
        else if (later[i].size == 2) ftc_put16(r, later[i].off, v);
        else r[later[i].off] = (u8)v; /* PS1-layout */
    }
    r[3] = x03[c]; /* PS1-layout */
    r[0xC] = x0c[c]; /* PS1-layout */
    r[2] = c == C_F9C4 ? (u8)(x02 + 1) : x02; /* PS1-layout */
    if (c == C_8E6C) return ground;
    if (c == C_ALLOC) {
        ftc_put16(r, 0x14, pos[0]);
        ftc_put16(r, 0x16, pos[1]);
        ftc_put16(r, 0x18, pos[2]);
        return give;
    }
    return 0;
}

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)n; (void)a; (void)b; (void)c;
    switch (kind) {
    case FTG_F9C4: return fx(C_F9C4, r);
    case FTG_6478: ftc_put32(ps1ram, DW, seg + TB); return fx(C_6478, r);
    case FTG_8E6C: return fx(C_8E6C, r);
    case FTG_22A8: return fx(C_22A8, r);
    case K_ALLOC: return fx(C_ALLOC, r) ? (long long)(intptr_t)(ps1ram + CHILD) : 0;
    }
    return 0;
}

static u8 *h_alloc(void) { return (u8 *)(intptr_t)ftc_hook(K_ALLOC, 0, 0, 0); }

/* the model: the expected calls, the record at each, the final record and child */
static u8 snaps[C_N][FTC_SNAP];
static int ekind[C_N];
static long long ea1[C_N];
static unsigned ncalls;

static void call(u8 *m, int kind, long long a1) {
    memcpy(snaps[ncalls], m, FTC_SNAP);
    ekind[ncalls] = kind;
    ea1[ncalls] = a1;
    ncalls++;
}

static void model(u8 *m, u8 *ch) {
    u8 v3;
    int a1 = -1;
    ncalls = 0;
    m[0] |= 2; /* PS1-layout */
    if ((m[3] & 0xF0) != 0x50) { /* PS1-layout */
        ftc_put16(m, 0x54, 0);
        ftc_put16(m, 0x58, 0);
        ftc_put16(m, 0x56, ((u32)m[0xC] << 9) & 0xE00); /* PS1-layout */
    }
    ftc_put32(m, 0x64, 0);
    m[0xC] &= 0xF0; /* PS1-layout */
    call(m, FTG_F9C4, 0);
    fx(C_F9C4, m);
    ftc_put32(m, 0x158, 0x02000200u);
    ftc_put32(m, 0x15C, 0x200);
    ftc_put16(m, 0x348, 0xE);
    ftc_put32(m, 0x34C, 0);
    ftc_put32(m, 0x350, 0);
    ftc_put32(m, 0x35C, 0);
    ftc_put32(m, 0x360, 0);
    call(m, FTG_6478, 0);
    fx(C_6478, m);
    ftc_put32(m, 0x37C, 0x7FFFFFFFu);
    {
        u8 e8 = ps1ram[DB + 0x10 * m[2] + 8]; /* PS1-layout */
        v3 = m[3]; /* PS1-layout */
        ftc_put32(m, 0x78, 0);
        ftc_put16(m, 0x6E, e8);
        ftc_put16(m, 0xB0, e8);
        ftc_put16(m, 0xB2, e8);
    }
    if ((v3 & 0xF0) != 0x50) {
        s32 g;
        call(m, FTG_8E6C, 0);
        g = (s32)fx(C_8E6C, m);
        ftc_put16(m, 0x16, (u32)g);
        ftc_put32(m, 0x20, (u32)g << 16);
    }
    m[8] = 1; /* PS1-layout */
    switch (m[3] & 0xF0) { /* PS1-layout */
    case 0x00: m[9] = 0; a1 = 0; break; /* PS1-layout */
    case 0x10: m[9] = 0xE; a1 = 1; break; /* PS1-layout */
    case 0x20: m[9] = 0xD; a1 = 0xC; break; /* PS1-layout */
    case 0x30:
        m[9] = 0x10; /* PS1-layout */
        m[0] &= 0xFD; /* PS1-layout */
        ftc_put16(m, 0x348, (ftc_get16(m, 0x348) & 0xFFF9) | 0x20);
        a1 = 0xA;
        break;
    case 0x40:
        m[9] = 0xF; /* PS1-layout */
        m[0xD] = 0; /* PS1-layout */
        m[0] &= 0xFD; /* PS1-layout */
        ftc_put16(m, 0x348, (ftc_get16(m, 0x348) & 0xFFF9) | 0x20);
        a1 = 0;
        break;
    case 0x50: m[9] = 0xB; a1 = 0x25; break; /* PS1-layout */
    }
    if (a1 >= 0) {
        call(m, FTG_22A8, a1);
        fx(C_22A8, m);
    }
    ftc_put16(m, 0xA, 0);
    m[3] &= 0xF; /* PS1-layout */
    if ((s8)m[0xC] != 0) { /* PS1-layout */
        call(m, K_ALLOC, 0);
        if (fx(C_ALLOC, m)) {
            ftc_put32(m, 0x380, PS1_A(ps1ram + CHILD));
            ch[0] = 1; /* PS1-layout */
            ch[2] = 6; /* PS1-layout */
            ch[3] = 0x80; /* PS1-layout */
            ftc_put16(ch, 0x14, ftc_get16(m, 0x14));
            ftc_put16(ch, 0x16, (u16)(ftc_get16(m, 0x16) - 0x64));
            ftc_put16(ch, 0x18, ftc_get16(m, 0x18));
            ftc_put32(ch, 0x1C, (u32)(s16)ftc_get16(ch, 0x14) << 16);
            ftc_put32(ch, 0x20, (u32)(s16)ftc_get16(ch, 0x16) << 16);
            ftc_put32(ch, 0x24, (u32)(s16)ftc_get16(ch, 0x18) << 16);
            ch[8] = 4; /* PS1-layout */
            ftc_put32(ch, 0x9C, 0x20);
            ftc_put32(ch, 0xA0, 0x10);
        } else {
            ftc_put32(m, 0x380, 0);
        }
    }
    ftc_put16(m, 0x15E, 0x4210);
}

void functest_st05_func_80107FF0(void) {
    static const u8 kinds[] = {0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0xF0};
    static const u8 f02s[] = {0, 1, 0x80, 0xff};
    static const u8 e8s[] = {0, 1, 0x7f, 0xff};
    static const u8 c0s[] = {0x00, 0x87, 0x7F, 0xF5, 0x13, 0xFF};
    static const u8 cfs[] = {0x80, 0x01, 0xF0, 0x7F};
    static const u16 pv[] = {0, 0x63, 0x64, 0x8000, 0xFFFF, 0x7FFF, 0x1234};
    static const s32 gs[] = {0, 1, -1, 0x12345, 0x7FFF8000, -0x64};
    static u8 saved[FTC_SNAP], init[FTC_SNAP], ex[FTC_SNAP], csave[CLEN], cinit[CLEN], cex[CLEN];
    static u8 tsave[0x800], dsave[0x2000];
    u8 dwsave[4];
    u8 *r = ps1ram + REC;
    unsigned s, p, q, k, i, j, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(csave, ps1ram + CHILD, sizeof csave);
    memcpy(tsave, ps1ram + TB, sizeof tsave);
    memcpy(dsave, ps1ram + DB, sizeof dsave);
    memcpy(dwsave, ps1ram + DW, 4);
    ft_hook_func_80031518 = h_alloc;
    for (s = 0; s < 8; s++) for (p = 0; p < 4; p++) for (q = 0; q < 3; q++) for (k = 0; k < 2; k++, n++) {
        u8 hi = kinds[s], e8 = e8s[(s + p) & 3], v2, cf;
        int c8e6c, c22a8, last;
        seg = k ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        x02 = f02s[(p + q) & 3];
        ftc_fill(ps1ram + DB, 0x2000, n + 3);
        for (j = 0; j < 256; j++) {
            ftc_put32(ps1ram, TB + 4 * j, seg + DB + 0x10 * j);
            ftc_put32(ps1ram, TB2 + 4 * j, seg + DB2 + 0x10 * j);
            ps1ram[DB + 0x10 * j + 8] = (u8)(e8 ^ 0x5A);
            ps1ram[DB2 + 0x10 * j + 8] = (u8)~e8;
        }
        ps1ram[DB + 0x10 * x02 + 8] = e8;
        ftc_put32(ps1ram, DW, seg + TB2);
        /* +3 at each read: the start, after func_80036478 (the 0x50 test), after func_80048E6C (the switch), the last after all */
        if (hi == 0x50 && (p & 1)) v2 = 0x53; /* no func_80048E6C: the switch reads this value */
        else v2 = (u8)((hi == 0x10 ? 0x20 : 0x10) | 3);
        x03[C_F9C4] = (v2 & 0xF0) == 0x50 ? 0x32 : 0x52;
        x03[C_6478] = v2;
        x03[C_8E6C] = (u8)(hi | 4);
        x03[C_22A8] = (u8)(0x90 | (n & 0xF));
        x03[C_ALLOC] = 0xEE;
        c8e6c = (v2 & 0xF0) != 0x50;
        c22a8 = ((c8e6c ? x03[C_8E6C] : v2) & 0xF0) <= 0x50;
        last = c22a8 ? C_22A8 : c8e6c ? C_8E6C : C_6478;
        /* +0xC: the value read after the last call is cf; every earlier call leaves the other zero-ness */
        cf = q == 0 ? 0 : cfs[(n >> 1) & 3];
        for (i = 0; i < C_N; i++) x0c[i] = cf ? (u8)(0x40 * (i & 1)) : (u8)(0x5A + i);
        x0c[last] = cf;
        x0c[C_ALLOC] = (u8)~cf;
        give = q == 2;
        ground = gs[n % 6];
        pos[0] = pv[n % 7];
        pos[1] = pv[(n + 2) % 7];
        pos[2] = pv[(n + 5) % 7];
        ftc_fill(init, sizeof init, n);
        init[3] = (u8)(((p & 2) ? 0x50 : 0xA0) | 1); /* PS1-layout */
        init[0xC] = c0s[n % 6];
        init[2] = (u8)~x02;
        ftc_fill(cinit, sizeof cinit, n + 101);
        memcpy(ex, init, sizeof ex);
        memcpy(cex, cinit, sizeof cex);
        model(ex, cex);
        memcpy(r, init, sizeof init);
        memcpy(ps1ram + CHILD, cinit, sizeof cinit);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__func_80107FF0((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == ncalls);
        for (i = 0; i < ncalls && i < ftc_n; i++) {
            long long a = ekind[i] == K_ALLOC ? 0 : ftc_p(ekind[i] == FTG_6478 ? REC + 0x36C : REC);
            long long c = ekind[i] == FTG_6478 ? 0xFFFFFFA0u : 0;
            FT_CHECK(ftc_is(i, ekind[i], a, ea1[i], c));
            FT_CHECK(memcmp(ftc_log[i].snap, snaps[i], FTC_SNAP) == 0);
        }
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(ps1ram + CHILD, cex, sizeof cex) == 0);
    }
    ft_hook_func_80031518 = NULL;
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + CHILD, csave, sizeof csave);
    memcpy(ps1ram + TB, tsave, sizeof tsave);
    memcpy(ps1ram + DB, dsave, sizeof dsave);
    memcpy(ps1ram + DW, dwsave, 4);
}
