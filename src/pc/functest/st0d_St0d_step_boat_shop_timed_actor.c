/* DATA-OK: synthetic bytes only. PS1-layout offsets follow the asm.
 * Model both switches: f08 init/wait/advance/default, then signed scene +10
 * comparisons for 14,23,32,4B,4D,78,82. Log complete images before each
 * call and compare final bytes; callbacks alter state and scene before reloads. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st0d__St0d_step_boat_shop_timed_actor(StgRec *, s32 *, StgInitA *);
#define REC 0x140000u
#define WIN 0x600u
#define SC 0x540u
#define INIT 0x4E0u
static u8 initial[WIN], expected[WIN];
static struct { int kind, arg; u8 image[WIN]; } log_calls[5];
static unsigned count, cursor, seed, mode;
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static s32 get32(u8 *p, unsigned off) { s32 v; memcpy(&v, p + off, 4); return v; }
static void effect(u8 *p, unsigned n) {
    static const u32 sels[] = {0x78, 0x82, 0x4D};
    /* PS1-layout: record bytes +8, +9, +0xAC and init halfword +2. */
    p[8] = (u8)(seed + n * 53); p[9] = (u8)(0x90 + n); p[0xAC] = (u8)(0xB0 + n);
    p[INIT + 2] = (u8)(0xD0 + n); p[INIT + 3] = 0xE7;
    if (mode) put32(p, SC + 0x10, sels[(mode - 1) % 3]);
}
static void model_call(int kind, int arg) {
    FT_CHECK(count < 5);
    log_calls[count].kind = kind; log_calls[count].arg = arg;
    memcpy(log_calls[count].image, expected, WIN); effect(expected, count); count++;
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    FT_CHECK(kind == log_calls[cursor].kind && c == log_calls[cursor].arg);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC);
    FT_CHECK(kind == FTG_F9C4 ? b == 0 : (u8 *)(intptr_t)b == ps1ram + REC + INIT);
    FT_CHECK(memcmp(ps1ram + REC, log_calls[cursor].image, WIN) == 0);
    effect(ps1ram + REC, cursor); cursor++;
    return 0;
}
static void model(void) {
    s32 sel;
    switch (expected[8]) {
    case 0:
        expected[0] |= 2; model_call(FTG_F9C4, 0);
        put32(expected, 0x158, 0x02000200); put32(expected, 0x15C, 0x200); put16(expected, 0x15E, 0x4210);
        expected[0xAC] = 1; put32(expected, 0x78, 0); put16(expected, INIT + 2, 0); expected[0xAD] = 0xFF;
        model_call(FTG_ST0D_3690, 9); model_call(FTG_ST0D_36B8, 11); expected[8]++;
        break;
    case 1: if (expected[0xA7] == 0xFF) expected[8]++; break;
    case 2: expected[0xAC] = 2; put16(expected, INIT + 2, 0); expected[8]++; break;
    }
    sel = get32(expected, SC + 0x10);
    if (sel == 0x14 || sel == 0x32) model_call(FTG_ST0D_36B8, 14);
    else if (sel == 0x23 || sel == 0x4B) model_call(FTG_ST0D_36B8, 11);
    else if (sel == 0x4D) model_call(FTG_ST0D_3690, 11);
    else if (sel == 0x78) { model_call(FTG_ST0D_3690, 12); model_call(FTG_ST0D_36B8, 15); }
    else if (sel == 0x82) model_call(FTG_ST0D_36B8, 13);
}
static void exercise(u8 state, u8 fa7, s32 sel, unsigned n, unsigned m) {
    unsigned i;
    seed = n; mode = m;
    for (i = 0; i < WIN; i++) initial[i] = (u8)(i * 43 + n * 17 + (i >> 3));
    initial[8] = state; initial[0xA7] = fa7; put32(initial, SC + 0x10, (u32)sel);
    memcpy(expected, initial, WIN); count = cursor = 0; model();
    memcpy(ps1ram + REC, initial, WIN);
    st0d__St0d_step_boat_shop_timed_actor((StgRec *)(ps1ram + REC), (s32 *)(ps1ram + REC + SC), (StgInitA *)(ps1ram + REC + INIT));
    FT_CHECK(cursor == count && memcmp(expected, ps1ram + REC, WIN) == 0);
}
void functest_st0d_St0d_step_boat_shop_timed_actor(void) {
    static const s32 sels[] = {-1, 0, 0x13, 0x14, 0x15, 0x22, 0x23, 0x24, 0x31, 0x32, 0x33,
        0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x77, 0x78, 0x79, 0x81, 0x82, 0x83, 0x10014, 0x10082, 0x7FFFFFFF, (-2147483647 - 1)};
    static const u8 fa7s[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    u8 saved[WIN]; FtGenHook *oldhook = ft_gen_hook;
    unsigned state, s, f, m;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = call;
    for (state = 0; state < 256; state++) exercise((u8)state, 0xFF, 0x78, state, state % 4);
    for (state = 0; state < 4; state++) for (s = 0; s < sizeof sels / sizeof sels[0]; s++)
        for (f = 0; f < sizeof fa7s; f++) for (m = 0; m < 4; m++)
            exercise((u8)state, fa7s[f], sels[s], s * 13 + f, m);
    exercise(0, 0xFF, 0x78, 149, 0); /* final callback leaves f08 = 255 */
    ft_gen_hook = oldhook; memcpy(ps1ram + REC, saved, WIN);
}
