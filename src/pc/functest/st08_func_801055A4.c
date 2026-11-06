/* DATA-OK: synthetic bytes only. PS1-layout parent and allocated helper.
 * ASM branches on the F9C4-updated byte +3 and allocation success; verifies
 * the full image at F9C4, 22A8, allocation, and return. f09 is reloaded after
 * allocation; helper writes are checked including an alias with the parent. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st08__func_801055A4(StgRec *);
#define BASE 0x140000u
#define WIN 0x800u
static u8 expected[WIN];
static unsigned calls, seed, allocation;
static u8 selector, next_state;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void perturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 19 + seed * 7 + calls);
    expected[9] = next_state;
    memcpy(ps1ram + BASE, expected, WIN);
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && c == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && (u8 *)(intptr_t)b == ps1ram + BASE + 3);
        calls++; perturb(); expected[3] = ps1ram[BASE + 3] = selector;
        put16(0x18, 0x328); put16(0x14, (u16)((selector ^ 1u) << 8));
        put32(0x64, 0); put32(0x54, 0); put32(0x58, 0); put32(0x44, 0);
        put32(0x48, 0); put32(0x70, 0); put32(0x74, 0); expected[0xF] = 0;
        put16(0x348, 0); put16(0x56, 0x400); put16(0x34A, 0x400); put16(0x34C, 0);
        put32(0x158, selector == 0 ? 0x05000500u : 0x03000300u);
        put32(0x15C, selector == 0 ? 0x500 : 0x300);
        put16(0x16, (u16)(selector == 0 ? -100 : -150));
        memcpy(expected + 0x2C, expected + 0x14, 8); put16(0x15E, 0x4210);
        put32(0x34, (u32)get16(0x14) << 16); put32(0x1C, (u32)get16(0x14) << 16);
        put32(0x38, (u32)get16(0x16) << 16); put32(0x20, (u32)get16(0x16) << 16);
        put32(0x3C, 0x328u << 16); put32(0x24, 0x328u << 16);
        return 0;
    }
    FT_CHECK(calls == 1 && kind == FTG_22A8 && b == 0);
    calls++; perturb(); return 0;
}
static u8 *allocate(void) {
    unsigned off = allocation == 1 ? 0x400 : 0;
    FT_CHECK(calls == 2 && memcmp(ps1ram + BASE, expected, WIN) == 0);
    calls++; perturb();
    if (allocation) { expected[off] = 1; expected[off + 2] = 0x1F; put32(off + 0x44, PS1_A(ps1ram + BASE)); }
    put32(0x350, 0); expected[9]++;
    return allocation ? ps1ram + BASE + off : NULL;
}
void functest_st08_func_801055A4(void) {
    u8 saved[WIN]; FtGenHook *old = ft_gen_hook; FtAlloc *oldalloc = ft_hook_func_80031734;
    unsigned f, state, a, i;
    memcpy(saved, ps1ram + BASE, WIN); ft_gen_hook = hook; ft_hook_func_80031734 = allocate;
    for (f = 0; f < 256; f++) for (state = 0; state < 256; state += 17) for (a = 0; a < 3; a++) {
        seed = f + state + a; selector = (u8)f; next_state = (u8)state; allocation = a;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 4));
        expected[0] = (u8)f; expected[3] = (u8)(f ^ 0xA5);
        memcpy(ps1ram + BASE, expected, WIN); expected[0] |= 2; calls = 0;
        st08__func_801055A4((StgRec *)(ps1ram + BASE));
        FT_CHECK(calls == 3 && memcmp(ps1ram + BASE, expected, WIN) == 0);
    }
    ft_gen_hook = old; ft_hook_func_80031734 = oldalloc; memcpy(ps1ram + BASE, saved, WIN);
}
