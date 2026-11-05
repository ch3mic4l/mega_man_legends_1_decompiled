/* DATA-OK: synthetic record bytes only. PS1-layout image.
 * ASM straight-line initializer: verify every record byte at each call and
 * return, including low-halfword probe truncation and callee-written bytes.
 * Calls and store groups are independently enumerated from the assembly. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st05__func_80110C64(StgRec *);
extern u8 D_80131374[];
#define BASE 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned calls, seed;
static s32 height;
static void put16(unsigned off, u16 value) { memcpy(expected + off, &value, 2); }
static void put32(unsigned off, u32 value) { memcpy(expected + off, &value, 4); }
static void perturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 19 + seed * 7 + calls);
    memcpy(ps1ram + BASE, expected, WIN);
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0 && c == 0);
        calls++; perturb();
        put32(0x158, 0x02000200u); put32(0x15C, 0x42100200u);
        put32(0x78, PS1_A(D_80131374));
        return 0;
    }
    if (calls == 1) {
        FT_CHECK(kind == FTG_8E6C && b == 0 && c == 0);
        calls++; perturb();
        put16(0x16, (u16)height); put32(0x20, (u32)height << 16);
        put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0);
        put16(0x360, 0xA); put16(0x44, 0x80); put32(0x10, 0);
        put16(0x362, 0); put16(0x364, 0); expected[0x74] = 0;
        put32(0x348, 0); put32(0x34C, 0); put16(0x46, 0); put16(0x48, 0);
        put32(0x350, 0); put32(0x354, 0x80); expected[9] = 0; expected[0xC] = 0;
        return height;
    }

    FT_CHECK(0); return 0;
}
void functest_st05_func_80110C64(void) {
    static const u32 heights[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345678, 0xFFFF8001u, 0xFFFF0000u};
    u8 saved[WIN];
    FtGenHook *old = ft_gen_hook;
    FtProbeRec *oldprobe = ft_hook_func_80048E6C;
    unsigned flags, h, i;
    memcpy(saved, ps1ram + BASE, WIN); ft_gen_hook = hook; ft_hook_func_80048E6C = NULL;
    for (flags = 0; flags < 256; flags++) for (h = 0; h < sizeof heights / sizeof heights[0]; h++) {
        seed = flags + h; height = (s32)heights[h];
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 4));
        expected[0] = (u8)flags;
        memcpy(ps1ram + BASE, expected, WIN);
        put16(0x54, 0); put16(0x58, 0); put16(0x64, 0x40); expected[0] |= 2;
        calls = 0; st05__func_80110C64((StgRec *)(ps1ram + BASE));
        FT_CHECK(calls == 2 && memcmp(ps1ram + BASE, expected, WIN) == 0);
    }
    ft_gen_hook = old; ft_hook_func_80048E6C = oldprobe; memcpy(ps1ram + BASE, saved, WIN);
}
