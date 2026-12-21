/* DATA-OK: synthetic record bytes, no game data.
 * st0a Stg_step_timed_scene_actor(r, arg1 owner, arg2 timer) (asm, jtbl_8010024C). Switch on f08 (0..16, else nothing); arg1 f9
 * is a byte, arg1 f10 a signed word, fA7 signed, fA4 unsigned. Each FA0C call is (r, arg2, row). The asm is modelled
 * as resumable steps on expected[]. Every hook checks the whole image, then changes f08, the stored fields and (by mode)
 * fA7 and arg1 f9/f10. That proves which reads follow a call, which stores come before it, and that f08 advances
 * as reread + 1. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/st0a_decls.h"
#include <stdint.h>
#include <string.h>
void st0a__Stg_step_timed_scene_actor(StgRec *, StgOwnerRec *, StgTimerRec *);
#define REC 0x140000u
#define WIN 0x2A0u
#define A1 0x200u
#define A2 0x240u
enum { P_F9C4, P_FA0C, P_FEA4, P_END };
static u8 expected[WIN];
static unsigned pending, row, kase, step, mode;
static s32 fea4_a;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static s32 f10(void) { s32 v; memcpy(&v, expected + A1 + 0x10, 4); return v; }
static u8 f9(void) { return expected[A1 + 9]; }
static int fa7_neg1(void) { return (s8)expected[0xA7] == -1; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
static void inc08(void) { expected[0x08]++; }
static void want_fa0c(unsigned r, unsigned next) { pending = P_FA0C; row = r; step = next; }
static void want_fea4(s32 a, unsigned next) { pending = P_FEA4; fea4_a = a; step = next; }
#define DONE 99u
/* the asm from (kase, step) up to its next call (pending set) or its return (pending == P_END) */
static void model(void) {
    s32 v;
    pending = P_END;
    if (step == DONE) return;
    switch (kase) {
    case 0:
        if (step == 0) { expected[0] |= 2; pending = P_F9C4; step = 1; return; }
        if (step == 1) {
            put32(0x158, 0x01400140u); put32(0x15C, 0x140); put16(0x15E, 0x4210);
            expected[0xAC] = 1; put32(0x78, 0); expected[0xAD] = 0xFF;
            want_fa0c(0, 2);
            return;
        }
        expected[0x09] = expected[0x0A] = expected[0x0B] = 0; inc08();
        break;
    case 1:
        expected[0xAD] = 0xFF;
        if (f9() == 2) {
            v = f10();
            if (v == 10) { want_fa0c(1, DONE); return; }
            if (v == 0x28) { want_fa0c(2, DONE); return; }
            if (v == 0x2D) inc08();
        }
        break;
    case 2:
        if (step == 0 && !fa7_neg1() && expected[0xA4] >= 0x25) { want_fea4(0x48, 1); return; }
        if (step <= 1) {
            if (f9() == 3 && f10() == 1) want_fa0c(4, 2);
            return;
        }
        inc08();
        break;
    case 3: expected[0xAC] = 2; inc08(); break;
    case 4:
        if (step == 0) { want_fea4(0x40, 1); return; }
        if (fa7_neg1()) inc08();
        break;
    case 5: expected[0xAC] = 7; inc08(); break;
    case 6:
        if (f9() == 4) {
            v = f10();
            if (v == 0x82) { want_fa0c(4, DONE); return; }
            if (v == 0x3C) { want_fa0c(3, DONE); return; }
            if (v == 0x8C) inc08();
        }
        break;
    case 7:
        if (step == 0) { expected[0xAC] = 3; want_fa0c(5, 1); return; }
        inc08();
        break;
    case 8:
        if (step == 0) {
            if (f9() == 4 && f10() == 0x96) { want_fa0c(6, DONE); return; }
            if (f9() == 5 && f10() == 1) want_fa0c(8, 1);
            return;
        }
        inc08();
        break;
    case 9:
        expected[0xAC] = 4; expected[0xAD] = 0xFF;
        if (f9() == 5 && f10() == 0x6E) inc08();
        break;
    case 10:
        if (step == 0 && f10() == 0x78) { want_fa0c(7, 1); return; }
        if (step <= 1) { want_fea4(0xA0, 2); return; }
        if (step == 2) {
            if (fa7_neg1()) want_fa0c(8, 3);
            return;
        }
        inc08();
        break;
    case 11: expected[0xAC] = 8; inc08(); break;
    case 12:
        if (step == 0) {
            if (f9() == 6 && f10() == 1) { expected[0xAC] = 5; want_fa0c(0xA, 1); }
            return;
        }
        inc08();
        break;
    case 13:
        if (step == 0) {
            expected[0xAD] = 0xFF;
            switch (f10()) {
            case 0xC8: case 0x6E: case 0xA: case 0x104: want_fa0c(9, DONE); return;
            case 0x15E: want_fa0c(9, 1); return;
            case 0x64: case 0xAA: case 0xF0: case 0x136: want_fa0c(0xA, DONE); return;
            }
            return;
        }
        inc08();
        break;
    case 14:
        if (f9() == 6 && f10() == 0x168) { want_fa0c(0xA, DONE); return; }
        if (f9() == 7 && f10() == 0xA) inc08();
        break;
    case 15: expected[0xAC] = 6; inc08(); break;
    case 16:
        if (expected[0xA4] >= 0x12) { put16(0x56, (u16)(get16(0x56) + 0x14)); want_fea4(-0xA0, DONE); return; }
        break;
    }
}
/* what a callee may do: f08 and every field the function stores change; by mode, fA7 and arg1 f9/f10 too */
static void mutate(void) {
    static const u8 v08[] = {0, 5, 0xFF, 0x10};
    static const unsigned flip[] = {0x00, 0x09, 0x0A, 0x0B, 0x56, 0x57, 0x78, 0x79, 0x7A, 0x7B, 0xA4, 0xAC, 0xAD,
                                    0x158, 0x159, 0x15A, 0x15B, 0x15C, 0x15D, 0x15E, 0x15F, A2, A2 + 1};
    unsigned i;
    poke(0x08, mode == 0 ? (u8)(expected[0x08] ^ 0x37) : v08[mode]);
    for (i = 0; i < sizeof flip / sizeof flip[0]; i++) poke(flip[i], (u8)(expected[flip[i]] ^ (0x11 + i * 7)));
    switch (mode) {
    case 1: poke(0xA7, 0xFF); poke(A1 + 9, 3); poke(A1 + 0x10, 1); poke(A1 + 0x11, 0); poke(A1 + 0x12, 0); poke(A1 + 0x13, 0); break;
    case 2: poke(0xA7, 0x80); poke(A1 + 9, 2); break;
    case 3: poke(0xA7, 0xFE); poke(A1 + 0x12, (u8)(expected[A1 + 0x12] ^ 1)); break;
    }
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && (u8 *)(intptr_t)a == ps1ram + REC);
    if (kind == FTG_F9C4) FT_CHECK(pending == P_F9C4 && b == 0);
    else FT_CHECK(kind == FTG_ST0A_FA0C && pending == P_FA0C && (u8 *)(intptr_t)b == ps1ram + REC + A2 && c == row);
    mutate();
    model();
    return 0;
}
static void move(u8 *rec, s32 a, s32 b, s32 c) {
    FT_CHECK(pending == P_FEA4 && image_ok() && rec == ps1ram + REC && a == fea4_a && b == 0 && c == 0);
    mutate();
    model();
}
static void exercise(unsigned f08, u8 a1f9, s32 a1f10, u8 fa7, u8 fa4, unsigned m, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 29 + seed * 13 + (i >> 3));
    expected[0x08] = (u8)f08; expected[0xA7] = fa7; expected[0xA4] = fa4;
    expected[A1 + 9] = a1f9; put32(A1 + 0x10, (u32)a1f10);
    memcpy(ps1ram + REC, expected, WIN);
    mode = m; kase = f08; step = 0;
    if (f08 < 17) model(); else pending = P_END;
    st0a__Stg_step_timed_scene_actor((StgRec *)(ps1ram + REC), (StgOwnerRec *)(ps1ram + REC + A1),
                        (StgTimerRec *)(ps1ram + REC + A2));
    FT_CHECK(pending == P_END && image_ok());
}
void functest_st0a_func_8010F1F0(void) {
    static const u8 f9s[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0xFF};
    static const s32 f10s[] = {0, 1, 2, 9, 10, 11, 0x27, 0x28, 0x29, 0x2C, 0x2D, 0x2E, 0x3B, 0x3C, 0x3D, 0x63, 0x64,
                               0x65, 0x6D, 0x6E, 0x6F, 0x77, 0x78, 0x79, 0x81, 0x82, 0x83, 0x8B, 0x8C, 0x8D, 0x95, 0x96,
                               0x97, 0xA9, 0xAA, 0xAB, 0xC7, 0xC8, 0xC9, 0xEF, 0xF0, 0xF1, 0x103, 0x104, 0x105, 0x135,
                               0x136, 0x137, 0x15D, 0x15E, 0x15F, 0x167, 0x168, 0x169, 0x1000000A, 0x10001, 0x10168,
                               -0xA, -1, INT32_MIN};
    static const unsigned f9cases[] = {1, 2, 6, 8, 9, 10, 12, 13, 14};
    static const unsigned acases[] = {2, 4, 10, 16};
    static const u8 fa7s[] = {0xFF, 0xFE, 0, 0x7F, 0x80};
    static const u8 fa4s[] = {0, 0x11, 0x12, 0x13, 0x24, 0x25, 0x26, 0x7F, 0x80, 0xFF};
    static const s32 af10s[] = {1, 0x78};
    static const u8 af9s[] = {2, 3};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    FtMove *oldmove = ft_hook_Actor_move_by_heading;
    unsigned f08, a, b, c, d, e, m, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call; ft_hook_Actor_move_by_heading = move;
    for (f08 = 0; f08 < 256; f08++) for (a = 0; a < 2; a++) for (m = 0; m < 4; m++) {
        exercise(f08, a ? 3 : 0, a ? 1 : 0x15E, a ? 0 : 0xFF, a ? 0x30 : 0, m, f08 + a + m); cases++;
    }
    for (a = 0; a < 9; a++) for (b = 0; b < 10; b++) for (c = 0; c < 60; c++) for (m = 0; m < 4; m++) {
        exercise(f9cases[a], f9s[b], f10s[c], 0, 0x30, m, a * 3 + b + c + m); cases++;
    }
    for (a = 0; a < 4; a++) for (b = 0; b < 5; b++) for (c = 0; c < 10; c++) for (d = 0; d < 2; d++)
        for (e = 0; e < 2; e++) for (m = 0; m < 4; m++) {
            exercise(acases[a], af9s[d], af10s[e], fa7s[b], fa4s[c], m, a + b * 5 + c + d + e + m); cases++;
        }
    FT_CHECK(cases == 256 * 2 * 4 + 9 * 10 * 60 * 4 + 4 * 5 * 10 * 2 * 2 * 4);
    ft_gen_hook = oldhook; ft_hook_Actor_move_by_heading = oldmove;
    memcpy(ps1ram + REC, saved, WIN);
}
