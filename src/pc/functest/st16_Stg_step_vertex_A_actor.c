/* DATA-OK: synthetic record bytes, no game data.
 * Tests of the two st16 vertex steppers func_801012A0 and func_80101D24 (FUNCTIONAL, src/ovl/st16/flight_actors_fx.c), one registry entry each, modelled on the asm.
 * Both: copy 8 bytes +0x14 -> +0x2C, 16 bytes +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C, fAD = fAC. f08 == 0: F9C4(h, 0); word
 * 0x02000200 at +0x158, word 0x200 at +0x15C, halfword 0x4210 at +0x15E, word f78 = 0, fAC = 0, fAD = 0xFF, halfwords +0x4E2 and +0x4E0
 * (sub f02, f00) = 0; the two init callees with (h, sub, 0); f08 reloaded and stored + 1. Always the phase dispatcher with h, then
 * D_800C4C50 (read after it); when 1, D_800C4C51 and the signed halfword sub f00 (both read after the dispatcher) pick the step calls:
 * 12A0: 51 == 0 and f00 == 0xA: 14CC(h, sub, 52 == 0 ? 1 : 3), 14A4(h, sub, 1); 51 == 1: 0x32 -> 14CC(h, sub, 0), 0x3C -> 14A4(h, sub, 1).
 * 1D24: 51 == 0: 0x28 -> F5C(1), F34(1); 0x78 -> F5C(0); 51 == 1: 0xAA -> FAC(1), F84(1); 0xDC -> F5C(0).
 * Then the script callee (h, sub) and sub f00 reloaded (after it) and stored + 1. The callees are doubles (configure_pc.py); the whole
 * record window is compared at every call and at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st16__Stg_step_vertex_A_actor(void *);
void st16__Stg_step_vertex_B_actor(void *);
extern u8 D_800C4C50;
extern u8 D_800C4C51;
extern u8 D_800C4C52;
#define REC 0x140000u
#define WIN 0x500u
#define SUB 0x4E0u
#define MAXEV 8
typedef struct {
    int kind;
    unsigned sub; /* 1: b is the sub-record */
    int c;
} Ev;
typedef struct {
    void (*fn)(void *);
    int init1, init2, disp, script;
} Fn;
static const Fn fn12a0 = {st16__Stg_step_vertex_A_actor, FTG_ST16_14A4, FTG_ST16_14CC, FTG_ST16_1264, FTG_ST16_14F4};
static const Fn fn1d24 = {st16__Stg_step_vertex_B_actor, FTG_ST16_1F34, FTG_ST16_1F5C, FTG_ST16_1CE8, FTG_ST16_1FD4};
static u8 expected[WIN];
static Ev evs[MAXEV];
static unsigned nev, step, initcase, new08, g50, g51, g52, f00, newf00;
static const Fn *cur;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void add(int kind, unsigned sub, int c) {
    evs[nev].kind = kind;
    evs[nev].sub = sub;
    evs[nev].c = c;
    nev++;
}
static long long ev(int kind, long long a, long long b, long long c) {
    u8 *h = ps1ram + REC;
    FT_CHECK(step < nev && kind == evs[step].kind);
    if (step >= nev) return 0;
    FT_CHECK((u8 *)(intptr_t)a == h && (u8 *)(intptr_t)b == (evs[step].sub ? h + SUB : NULL) && c == evs[step].c);
    FT_CHECK(memcmp(h, expected, WIN) == 0);
    if (kind == FTG_F9C4) {
        /* the callee scribbles over f08 (reloaded) and the fields stored after it */
        ps1ram[REC + 0x159] = 0x11;
        ps1ram[REC + 0x15F] = 0x22;
        ps1ram[REC + 0x79] = 0x33;
        ps1ram[REC + 0xAC] = 0x44;
        ps1ram[REC + 0xAD] = 0x55;
        ps1ram[REC + SUB + 1] = 0x66;
        ps1ram[REC + SUB + 3] = 0x77;
        expected[8] = ps1ram[REC + 8] = 0x88;
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15C, 0x200);
        put16(expected + 0x15E, 0x4210);
        put32(expected + 0x78, 0);
        expected[0xAC] = 0;
        expected[0xAD] = 0xFF;
        put16(expected + SUB + 2, 0);
        put16(expected + SUB, 0);
    } else if (initcase && kind == cur->init2 && step == 2) {
        /* the last init callee changes f08: the increment reloads it */
        expected[8] = ps1ram[REC + 8] = (u8)new08;
        expected[8] = (u8)(new08 + 1);
    } else if (kind == cur->disp) {
        /* the gates and the step counter are only read after the dispatcher */
        D_800C4C50 = (u8)g50;
        D_800C4C51 = (u8)g51;
        D_800C4C52 = (u8)g52;
        put16(ps1ram + REC + SUB, (u16)f00);
        put16(expected + SUB, (u16)f00);
    } else if (kind == cur->script) {
        /* the increment reloads the counter after the script callee */
        put16(ps1ram + REC + SUB, (u16)newf00);
        put16(expected + SUB, (u16)(newf00 + 1));
    }
    step++;
    return 0;
}
static void steps12a0(void) {
    s16 v = (s16)f00;
    if (g51 == 0) {
        if (v == 0xA) {
            add(FTG_ST16_14CC, 1, g52 == 0 ? 1 : 3);
            add(FTG_ST16_14A4, 1, 1);
        }
    } else if (g51 == 1) {
        if (v == 0x32) add(FTG_ST16_14CC, 1, 0);
        else if (v == 0x3C) add(FTG_ST16_14A4, 1, 1);
    }
}
static void steps1d24(void) {
    s16 v = (s16)f00;
    if (g51 == 0) {
        if (v == 0x28) {
            add(FTG_ST16_1F5C, 1, 1);
            add(FTG_ST16_1F34, 1, 1);
        } else if (v == 0x78) {
            add(FTG_ST16_1F5C, 1, 0);
        }
    } else if (g51 == 1) {
        if (v == 0xAA) {
            add(FTG_ST16_1FAC, 1, 1);
            add(FTG_ST16_1F84, 1, 1);
        } else if (v == 0xDC) {
            add(FTG_ST16_1F5C, 1, 0);
        }
    }
}
static void exercise(const Fn *f, unsigned f08, unsigned seed) {
    unsigned i;
    u8 *h = ps1ram + REC;
    cur = f;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 59 + seed);
    expected[8] = (u8)f08;
    memcpy(h, expected, WIN);
    /* decoy gates: the real values only appear in the dispatcher */
    D_800C4C50 = (u8)(g50 ^ 1);
    D_800C4C51 = (u8)(g51 ^ 1);
    D_800C4C52 = (u8)(g52 ^ 0x5A);
    memmove(expected + 0x2C, expected + 0x14, 8);
    memmove(expected + 0x34, expected + 0x1C, 16);
    memmove(expected + 0x5C, expected + 0x54, 8);
    expected[0xAD] = expected[0xAC];
    nev = 0;
    initcase = f08 == 0;
    if (f08 == 0) {
        add(FTG_F9C4, 0, 0);
        add(f->init1, 1, 0);
        add(f->init2, 1, 0);
    }
    add(f->disp, 0, 0);
    if (g50 == 1) {
        if (f == &fn12a0) {
            steps12a0();
        } else {
            steps1d24();
        }
        add(f->script, 1, 0);
    }
    step = 0;
    f->fn(h);
    FT_CHECK(step == nev && memcmp(h, expected, WIN) == 0);
}
/* One stepper over the whole gate x counter grid; each has its own registry entry. */
static void sweep(const Fn *f) {
    static const unsigned vals[] = {0x0A, 0x32, 0x3C, 0x28, 0x78, 0xAA, 0xDC, 0x00, 0x29, 0x10A, 0x800A, 0xFF32, 0x00DD, 0xFFFF};
    static const unsigned g50s[] = {1, 0, 2, 0x81};
    static const unsigned g51s[] = {0, 1, 2, 0xFF};
    static const unsigned g52s[] = {0, 1, 0x80};
    u8 saved[WIN], s50 = D_800C4C50, s51 = D_800C4C51, s52 = D_800C4C52;
    FtGenHook *oldhook = ft_gen_hook;
    unsigned a, b, c, v, k, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = ev;
    for (a = 0; a < 4; a++)
        for (b = 0; b < 4; b++)
            for (c = 0; c < 3; c++)
                for (v = 0; v < sizeof vals / sizeof vals[0]; v++)
                    for (k = 0; k < 2; k++) {
                        g50 = g50s[a];
                        g51 = g51s[b];
                        g52 = g52s[c];
                        f00 = vals[v];
                        newf00 = (vals[(v + 3) % 14] * 7 + k) & 0xFFFF;
                        new08 = (v * 37 + k * 11 + c) & 0xFF;
                        if (f == &fn12a0)
                            exercise(f, k ? 0 : (v * 9 + b + 1) & 0xFF ? (v * 9 + b + 1) & 0xFF : 1, v + a * 7 + b);
                        else
                            exercise(f, k ? 0 : (v * 5 + c + 3) & 0xFF ? (v * 5 + c + 3) & 0xFF : 1, v * 3 + b + c);
                        cases++;
                    }
    FT_CHECK(cases == 4 * 4 * 3 * 14 * 2);
    ft_gen_hook = oldhook;
    D_800C4C50 = s50;
    D_800C4C51 = s51;
    D_800C4C52 = s52;
    memcpy(ps1ram + REC, saved, WIN);
}
void functest_st16_Stg_step_vertex_A_actor(void) { sweep(&fn12a0); }
void functest_st16_Stg_step_vertex_B_actor(void) { sweep(&fn1d24); }
