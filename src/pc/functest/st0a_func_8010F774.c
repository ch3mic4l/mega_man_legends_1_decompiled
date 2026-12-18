/* DATA-OK: synthetic record bytes, no game data.
 * st0a Stg_step_scene_actor_reply(r, arg1 owner, arg2 timer) (asm). Switch on f08 (0..8, else nothing). 0: f00 |= 2;
 * F9C4(r, 0); word +0x158 = 0x02000200, word +0x15C = 0x200, halfword +0x15E = 0x4210, fAC = 0x10, word +0x78 = 0,
 * fAD = 0xFF; FA0C(r, arg2, 1); FBD0(r, arg2); f09 = f0A = f0B = 0, f08 = reread + 1. 1: arg1 f9 == 0: word
 * arg1 f10 0x2D/0x5F -> FA0C(r, arg2, 0), 0x41/0xEB -> FA0C(r, arg2, 1); f9 == 1 and f7 == 1: FA0C(r, arg2, 0),
 * arg2 f0 = 0, f08 = reread + 1. 2: fAC = 0x11, f08++, into 3. 3: arg1 f7 == 2 -> f08 = reread + 1. 4: arg2 f0 = 0,
 * fAC = 0x12, f08++. 5: (s16)arg2 f0 >= 0x1F -> arg1 f7 = 3; arg2 f0++; (s8)fA7 == -1 -> f08++; fA4 >= 0x10 ->
 * FEA4(r, -0x37, 0, 0). 6: fAC = 0x13; FA0C(r, arg2, 2); f08 = reread + 1. 7: 80031824(arg2 f14 as a pointer);
 * f08 = reread + 1. Tail: f08 reread < 6 -> C8CC(r, 0x40, 0x200, 0). Hooks change f08 and the stored fields to
 * prove the rereads and the store order; complete images at every call. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0a__Stg_step_scene_actor_reply(void *, void *, void *);
#define REC 0x140000u
#define WIN 0x2A0u
#define A1 0x200u
#define A2 0x240u
enum { P_F9C4, P_FA0C, P_FBD0, P_FEA4, P_FREE, P_TAIL, P_DONE };
static u8 expected[WIN];
static unsigned pending, row, kase, mode;
static u32 free_addr;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 get16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
/* f08 as a callee leaves it: the stores that follow reread it, and the tail tests the result against 6 */
static void retarget(void) {
    static const u8 v[] = {0x37, 5, 0xFF, 4};
    poke(0x08, mode == 0 ? (u8)(expected[0x08] ^ v[0]) : v[mode]);
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && (u8 *)(intptr_t)a == ps1ram + REC);
    if (kind == FTG_F9C4) {
        unsigned i;
        FT_CHECK(pending == P_F9C4 && b == 0);
        retarget();
        for (i = 0x158; i < 0x160; i++) poke(i, (u8)(0xC0 + i));
        for (i = 0x78; i < 0x7C; i++) poke(i, (u8)(0x50 + i));
        poke(0xAC, 0x85); poke(0xAD, 0x86); poke(0x09, 0x87); poke(0x0A, 0x88); poke(0x0B, 0x89);
        put32(expected + 0x158, 0x02000200u); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
        expected[0xAC] = 0x10; put32(expected + 0x78, 0); expected[0xAD] = 0xFF;
        pending = P_FA0C; row = 1;
        return 0;
    }
    if (kind == FTG_ST0A_FA0C) {
        FT_CHECK(pending == P_FA0C && (u8 *)(intptr_t)b == ps1ram + REC + A2 && c == row);
        retarget(); poke(A2, (u8)(expected[A2] ^ 0x3C)); poke(A2 + 1, (u8)(expected[A2 + 1] ^ 0x5A));
        if (kase == 0) { poke(0x09, 0x91); poke(0x0A, 0x92); poke(0x0B, 0x93); pending = P_FBD0; return 0; }
        if (kase == 1 && expected[A1 + 9] == 1) { put16(expected + A2, 0); expected[0x08]++; }
        if (kase == 6) expected[0x08]++;
        pending = P_TAIL;
        return 0;
    }
    if (kind == FTG_ST0A_FBD0) {
        FT_CHECK(pending == P_FBD0 && (u8 *)(intptr_t)b == ps1ram + REC + A2 && c == 0);
        retarget(); poke(0x09, 0xA1); poke(0x0A, 0xA2); poke(0x0B, 0xA3);
        expected[0x09] = expected[0x0A] = expected[0x0B] = 0; expected[0x08]++;
        pending = P_TAIL;
        return 0;
    }
    FT_CHECK(kind == FTG_C8CC && pending == P_TAIL && expected[0x08] < 6 && b == 0x40 && c == 0x200);
    poke(0x08, (u8)(expected[0x08] ^ 0xFF));
    pending = P_DONE;
    return 0;
}
static void move(u8 *rec, s32 a, s32 b, s32 c) {
    FT_CHECK(pending == P_FEA4 && image_ok() && rec == ps1ram + REC && a == -0x37 && b == 0 && c == 0);
    retarget(); poke(0xA4, (u8)(expected[0xA4] ^ 0x80));
    pending = P_TAIL;
}
static void release(u8 *p) {
    FT_CHECK(pending == P_FREE && image_ok() && p == ps1ram + (free_addr & 0x1FFFFFu));
    retarget(); poke(A2 + 0x14, (u8)(expected[A2 + 0x14] ^ 0x44));
    expected[0x08]++;
    pending = P_TAIL;
}
static void exercise(unsigned f08, u8 f9, u8 f7, s32 f10, u16 f0, u8 fa7, u8 fa4, u32 f14, unsigned m, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + seed * 17 + (i >> 4));
    expected[0x08] = (u8)f08; expected[0xA7] = fa7; expected[0xA4] = fa4;
    expected[A1 + 7] = f7; expected[A1 + 9] = f9; put32(expected + A1 + 0x10, (u32)f10);
    put16(expected + A2, f0); put32(expected + A2 + 0x14, f14);
    memcpy(ps1ram + REC, expected, WIN);
    mode = m; kase = f08; free_addr = f14; pending = P_TAIL;
    switch (f08) {
    case 0: expected[0] |= 2; pending = P_F9C4; break;
    case 1:
        if (f9 == 0) {
            if (f10 == 0x2D || f10 == 0x5F) { pending = P_FA0C; row = 0; }
            if (f10 == 0x41 || f10 == 0xEB) { pending = P_FA0C; row = 1; }
        } else if (f9 == 1 && f7 == 1) { pending = P_FA0C; row = 0; }
        break;
    case 2:
        expected[0xAC] = 0x11; expected[0x08]++;
        if (f7 == 2) expected[0x08]++;
        break;
    case 3: if (f7 == 2) expected[0x08]++; break;
    case 4: put16(expected + A2, 0); expected[0xAC] = 0x12; expected[0x08]++; break;
    case 5:
        if ((s16)f0 >= 0x1F) expected[A1 + 7] = 3;
        put16(expected + A2, (u16)(get16(expected + A2) + 1));
        if ((s8)fa7 == -1) expected[0x08]++;
        if (fa4 >= 0x10) pending = P_FEA4;
        break;
    case 6: expected[0xAC] = 0x13; pending = P_FA0C; row = 2; break;
    case 7: pending = P_FREE; break;
    }
    st0a__Stg_step_scene_actor_reply(ps1ram + REC, ps1ram + REC + A1, ps1ram + REC + A2);
    /* P_DONE only through the C8CC hook, which checked the reread f08 < 6 before changing it */
    FT_CHECK((pending == P_DONE || (pending == P_TAIL && expected[0x08] >= 6)) && image_ok());
}
void functest_st0a_func_8010F774(void) {
    static const u8 f9s[] = {0, 1, 2, 0xFF};
    static const u8 f7s[] = {0, 1, 2, 3, 0xFF};
    static const s32 f10s[] = {0x2C, 0x2D, 0x2E, 0x40, 0x41, 0x42, 0x5E, 0x5F, 0x60, 0xEA, 0xEB, 0xEC, 0x10000041, 0x1002D, -0x2D, 0};
    static const u16 f0s[] = {0, 0x1E, 0x1F, 0x20, 0x7FFF, 0x8000, 0xFFFF};
    static const u8 fa7s[] = {0xFF, 0xFE, 0, 0x7F, 0x80};
    static const u8 fa4s[] = {0, 0xF, 0x10, 0x11, 0x7F, 0x80, 0xFF};
    static const u32 f14s[] = {(PS1_KSEG0_BASE | 0x150000u), (PS1_KSEG0_BASE | 0x150044u), (PS1_KSEG0_BASE | 0x1FFF00u)};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    FtMove *oldmove = ft_hook_Actor_move_by_heading;
    FtFree *oldfree = ft_hook_Pool_defer_class20_free;
    unsigned f08, a, b, c, d, m, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call; ft_hook_Actor_move_by_heading = move; ft_hook_Pool_defer_class20_free = release;
    for (f08 = 0; f08 < 256; f08++) for (m = 0; m < 4; m++) {
        exercise(f08, 1, 1, 0x41, 0x1F, 0xFF, 0x10, (PS1_KSEG0_BASE | 0x150000u) + f08 * 4, m, f08 + m); cases++;
    }
    for (a = 0; a < 4; a++) for (b = 0; b < 5; b++) for (c = 0; c < 16; c++) for (m = 0; m < 4; m++) {
        exercise(1, f9s[a], f7s[b], f10s[c], 0x1234, 0, 0, (PS1_KSEG0_BASE | 0x150000u), m, a * 5 + b + c + m); cases++;
    }
    for (f08 = 2; f08 < 5; f08++) for (b = 0; b < 5; b++) for (m = 0; m < 4; m++) {
        exercise(f08, 0, f7s[b], 0x41, 0x2345, 0, 0, (PS1_KSEG0_BASE | 0x150000u), m, f08 + b + m); cases++;
    }
    for (a = 0; a < 7; a++) for (b = 0; b < 5; b++) for (c = 0; c < 7; c++) for (d = 0; d < 2; d++) for (m = 0; m < 4; m++) {
        exercise(5, 0, d ? 2 : 0, 0x41, f0s[a], fa7s[b], fa4s[c], (PS1_KSEG0_BASE | 0x150000u), m, a * 3 + b + c + d + m); cases++;
    }
    for (a = 0; a < 3; a++) for (m = 0; m < 4; m++) { exercise(7, 0, 0, 0, 0, 0, 0, f14s[a], m, a + m); cases++; }
    FT_CHECK(cases == 256 * 4 + 4 * 5 * 16 * 4 + 3 * 5 * 4 + 7 * 5 * 7 * 2 * 4 + 3 * 4);
    ft_gen_hook = oldhook; ft_hook_Actor_move_by_heading = oldmove; ft_hook_Pool_defer_class20_free = oldfree;
    memcpy(ps1ram + REC, saved, WIN);
}
