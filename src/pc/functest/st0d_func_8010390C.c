/* DATA-OK: synthetic bytes, no game data. PS1-layout offsets follow the asm.
 * Model states 0..10/default, scene byte/halfword/word gates, signed timer
 * comparison, angle/position/fixed-point stores and ordered calls. Recording
 * doubles also change state and scene, proving loads after the calls. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
/* 3828's fixture doubles this function, so exercise its retained real body. */
void __real_st0d__func_8010390C(StgRec *, s32, StgInitA *);
#define REC 0x140000u
#define WIN 0x600u
#define SC 0x540u
#define INIT 0x4E0u
#define TURN 10001
#define MOVE 10002
static u8 initial[WIN], expected[WIN];
static struct { int kind, arg; u8 image[WIN]; } calls[3];
static unsigned count, cursor, seed, mode, state;
static s32 *turned;
static const u32 v_before[4] = {0x12345678, 0x24681357, 0xFEDCBA98, 0xA1B2C3D4};
static const u32 v_after[4] = {0x7FFFFFFF, 0x89ABCDEF, 0x92345678, 0x13579BDF};
static const u16 p_after[4] = {0x7FFF, 0xA315, 0x8001, 0xD9E2};
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static u16 get16(const u8 *p, unsigned off) { u16 v; memcpy(&v, p + off, 2); return v; }
static u32 get32(const u8 *p, unsigned off) { u32 v; memcpy(&v, p + off, 4); return v; }
static void effect(u8 *p, int kind) {
    /* PS1-layout: callback writes to the record, init +7 and scene +8/+0x10. */
    p[INIT + 7] ^= 0x53;
    if (mode) {
        /* PS1-layout: record state +8 and animation +0xAC. */
        p[8] = mode == 1 ? 0xFF : 0x37; p[0xAC] = (u8)(seed ^ 0x83);
        if (kind == MOVE) { put32(p, SC + 0x10, mode == 1 ? 0x20 : 12); put16(p, 0x56, 0x8001); }
        if (kind == TURN || kind == FTG_30150) {
            put16(p, SC + 8, 0x400); put32(p, SC + 0x10, mode == 1 ? 0x69 : 0xB4);
            put16(p, 0x14, 0x7FFF); put16(p, 0x18, 0x8000);
            put32(p, 0x1C, 0x7FFFFFFF); put32(p, 0x24, 0xF7654321);
        }
        if (kind == FTG_ST0D_3C90 && state == 3) put16(p, SC + 8, mode == 1 ? 1 : 0x101);
    }
}
static void model_call(int kind, int arg) {
    FT_CHECK(count < 3); calls[count].kind = kind; calls[count].arg = arg;
    memcpy(calls[count].image, expected, WIN); count++; effect(expected, kind);
}
static void observe(int kind, int arg) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return;
    FT_CHECK(kind == calls[cursor].kind && arg == calls[cursor].arg);
    FT_CHECK(memcmp(ps1ram + REC, calls[cursor].image, WIN) == 0);
    effect(ps1ram + REC, kind); cursor++;
}
static long long call(int kind, long long a, long long b, long long c) {
    if (kind == FTG_30150) {
        FT_CHECK((s32 *)(intptr_t)a == turned && b != 0 && c == 0);
        FT_CHECK(memcmp(turned, v_before, sizeof v_before) == 0);
        observe(kind, 0);
        memcpy(turned, v_after, sizeof v_after); memcpy((void *)(intptr_t)b, p_after, sizeof p_after);
    } else {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC);
        FT_CHECK(kind == FTG_F9C4 ? b == 0 && c == 0 : (u8 *)(intptr_t)b == ps1ram + REC + INIT);
        observe(kind, (int)c);
    }
    return 0;
}
static void move(u8 *p, s32 a, s32 b, s32 c) {
    FT_CHECK(p == ps1ram + REC && a == 0x2E && b == 0 && c == 0); observe(MOVE, 0);
}
static s32 *turn(s32 *out, s32 angle, s32 a, s32 b, s32 c) {
    FT_CHECK(out != NULL && a == 0x2E && b == 0 && c == 0);
    observe(TURN, angle); turned = out; memcpy(out, v_before, sizeof v_before); return out;
}
static void model(void) {
    s32 sel;
    switch (state) {
    case 0:
        expected[0] |= 2; model_call(FTG_F9C4, 0);
        put32(expected, 0x158, 0x02000200); put32(expected, 0x15C, 0x200); put16(expected, 0x15E, 0x4210);
        expected[0xAC] = 1; put32(expected, 0x78, 0); expected[0xAD] = 0xFF;
        model_call(FTG_ST0D_3C90, 0); expected[8]++; break;
    case 1:
        model_call(MOVE, 0); sel = (s32)get32(expected, SC + 0x10);
        if (sel >= 13) put16(expected, 0x56, (u16)(get16(expected, 0x56) - 22));
        if (sel == 32) { expected[0xAC] = 2; expected[8]++; } break;
    case 2:
        if (expected[0xA4] <= 16) {
            model_call(TURN, (s16)get16(expected, 0x56) - 440); model_call(FTG_30150, 0);
            put16(expected, 0x14, (u16)(get16(expected, 0x14) + p_after[0]));
            put16(expected, 0x18, (u16)(get16(expected, 0x18) + p_after[2]));
            put32(expected, 0x1C, get32(expected, 0x1C) + v_after[0]);
            put32(expected, 0x24, get32(expected, 0x24) + v_after[2]);
        }
        if (expected[SC + 9] == 4) {
            sel = (s32)get32(expected, SC + 0x10);
            if (sel == 105) model_call(FTG_ST0D_3C90, 1);
            else if (sel == 180) { expected[0xAC] = 3; expected[8]++; }
        } break;
    case 3:
        if (expected[0xA4] == 25) model_call(FTG_ST0D_3C90, 2);
        else if (expected[0xA4] == 26) model_call(FTG_ST0D_3C90, 3);
        if (get16(expected, SC + 8) == 1) expected[8]++;
        break;
    case 4:
        if (expected[SC + 9] == 1) {
            sel = (s32)get32(expected, SC + 0x10);
            if (sel == 120 || sel == 180 || sel == 270) model_call(FTG_ST0D_3C90, 4);
            else if (sel == 280) expected[8]++;
        } break;
    case 5:
        if (expected[SC + 9] == 2 && get32(expected, SC + 0x10) == 1) {
            expected[0xAC] = 6; put16(expected, INIT + 2, 0); expected[8]++;
        } break;
    case 6:
        expected[0xAD] = 0xFF;
        if (expected[SC + 9] == 2) {
            sel = (s32)get32(expected, SC + 0x10);
            if (sel == 35 || sel == 70) model_call(FTG_ST0D_3C90, 4);
            else if (sel == 150) expected[8]++;
        } break;
    case 7:
        if (expected[SC + 9] == 2 && get32(expected, SC + 0x10) == 230) {
            expected[0xAC] = 4; put16(expected, INIT + 2, 0); model_call(FTG_ST0D_3C90, 5); expected[8]++;
        } break;
    case 8: if (expected[0xA7] == 0xFF) expected[8]++; break;
    case 9: model_call(FTG_ST0D_3C90, 5); expected[8]++; break;
    }
}
static void exercise(unsigned st, u8 fa4, u8 fa7, u16 sh8, s32 sel, u16 yaw, unsigned m) {
    unsigned i;
    state = st; mode = m; seed = st + fa4 + fa7 + sh8 + (u32)sel + yaw;
    for (i = 0; i < WIN; i++) initial[i] = (u8)(i * 43 + seed * 17 + (i >> 3));
    initial[8] = (u8)st; initial[0xA4] = fa4; initial[0xA7] = fa7;
    put16(initial, SC + 8, sh8); put32(initial, SC + 0x10, (u32)sel); put16(initial, 0x56, yaw);
    memcpy(expected, initial, WIN); count = cursor = 0; model();
    memcpy(ps1ram + REC, initial, WIN); turned = NULL;
    __real_st0d__func_8010390C((StgRec *)(ps1ram + REC), (s32)(PS1_KSEG0_BASE | (REC + SC)), (StgInitA *)(ps1ram + REC + INIT));
    FT_CHECK(cursor == count && memcmp(expected, ps1ram + REC, WIN) == 0);
}
void functest_st0d_func_8010390C(void) {
    static const s32 sels[] = {-1, 0, 1, 2, 12, 13, 14, 31, 32, 33, 34, 35, 36, 69, 70, 71, 104, 105, 106,
        119, 120, 121, 149, 150, 151, 179, 180, 181, 229, 230, 231, 269, 270, 271, 279, 280, 281, 0x10020, 0x10069, 0x7FFFFFFF, (-2147483647 - 1)};
    static const u16 shs[] = {0, 1, 2, 0x100, 0x101, 0x1FF, 0x200, 0x201, 0x2FF, 0x300, 0x400, 0x401, 0x4FF, 0xFFFF};
    static const u8 fa4s[] = {0, 15, 16, 17, 24, 25, 26, 27, 0x7F, 0x80, 0xFF};
    static const u16 yaws[] = {0, 1, 21, 22, 23, 0x7FFF, 0x8000, 0xFFFF};
    static const u8 fa7s[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 saved[WIN]; FtGenHook *oldhook = ft_gen_hook; FtMove *oldmove = ft_hook_func_8002FEA4;
    FtTurnVec *oldturn = ft_hook_Offset_rotate_y;
    FtTurnObsPre *oldpre = ft_obs_pre_Offset_rotate_y;
    FtTurnObsPost *oldpost = ft_obs_post_Offset_rotate_y;
    unsigned st, a, s, h, m, y;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = call; ft_hook_func_8002FEA4 = move; ft_hook_Offset_rotate_y = turn;
    ft_obs_pre_Offset_rotate_y = NULL; ft_obs_post_Offset_rotate_y = NULL;
    for (st = 0; st < 256; st++) exercise(st, 16, 0xFF, 0x200, 230, 0x8000, st % 3);
    for (st = 0; st <= 10; st++) for (s = 0; s < sizeof sels / sizeof sels[0]; s++)
        for (h = 0; h < sizeof shs / sizeof shs[0]; h++) for (a = 0; a < sizeof fa4s; a++) for (m = 0; m < 3; m++)
            exercise(st, fa4s[a], 0xFF, shs[h], sels[s], yaws[(s + h + a) % 8], m);
    for (a = 0; a < sizeof fa7s; a++) exercise(8, 0, fa7s[a], 0, 0, 0, 0);
    for (y = 0; y < sizeof yaws / sizeof yaws[0]; y++) {
        exercise(1, 0, 0, 0, 13, yaws[y], 0); exercise(2, 16, 0, 0, 0, yaws[y], 0);
    }
    ft_gen_hook = oldhook; ft_hook_func_8002FEA4 = oldmove; ft_hook_Offset_rotate_y = oldturn;
    ft_obs_pre_Offset_rotate_y = oldpre; ft_obs_post_Offset_rotate_y = oldpost;
    memcpy(ps1ram + REC, saved, WIN);
}
