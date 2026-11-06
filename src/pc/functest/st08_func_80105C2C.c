/* DATA-OK: synthetic record. PS1-layout. ASM has no conditional branches.
 * Check every byte after the position/fixed-point/rotation copies at F9C4,
 * then at 22A8 and return. Both callees alter state and store destinations
 * to expose early stores, missing stores, wrong widths and a stale f09. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st08__func_80105C2C(StgRec *);
#define BASE 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned calls, seed;
static u8 next_state;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void perturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 19 + seed * 7 + calls);
    expected[9] = next_state; memcpy(ps1ram + BASE, expected, WIN);
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && c == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && (u8 *)(intptr_t)b == ps1ram + BASE + 3);
        calls++; perturb(); return 0;
    }
    FT_CHECK(calls == 1 && kind == FTG_22A8 && b == 0);
    calls++; perturb(); put32(0x350, 0); expected[9]++;
    return 0;
}
void functest_st08_func_80105C2C(void) {
    u8 saved[WIN]; FtGenHook *old = ft_gen_hook;
    unsigned flags, state, i;
    memcpy(saved, ps1ram + BASE, WIN); ft_gen_hook = hook;
    for (flags = 0; flags < 256; flags++) for (state = 0; state < 256; state++) {
        seed = flags + state; next_state = (u8)state;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 4));
        expected[0] = (u8)flags;
        memcpy(ps1ram + BASE, expected, WIN);
        put16(0x14, 500); put16(0x16, 0xFFFF); put16(0x18, (u16)-160);
        put32(0x54, 0); put16(0x56, 0x400); expected[3] = 0;
        put32(0x64, 0); put32(0x58, 0); put32(0x44, 0); put32(0x48, 0);
        put32(0x70, 0); put32(0x74, 0); expected[0] |= 2;
        put32(0x34, 500u << 16); put32(0x1C, 500u << 16);
        put32(0x3C, (u32)-160 << 16); put32(0x24, (u32)-160 << 16);
        put32(0x38, (u32)-1 << 16); put32(0x20, (u32)-1 << 16);
        memcpy(expected + 0x2C, expected + 0x14, 8); memcpy(expected + 0x5C, expected + 0x54, 8);
        put32(0x158, 0x02000200u); put32(0x15C, 0x42100200u);
        calls = 0; st08__func_80105C2C((StgRec *)(ps1ram + BASE));
        FT_CHECK(calls == 2 && memcmp(ps1ram + BASE, expected, WIN) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, WIN);
}
