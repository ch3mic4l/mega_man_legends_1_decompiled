/* DATA-OK: synthetic bytes only. Assembly model: state byte +A gates the
 * flag, F9C4, scale/colour stores, 22A8, then three byte increments.
 * Complete images at call boundaries also check untouched bytes and guards. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st14__func_8010E800(StgRec *);
#define BASE 0x140000u
#define SIZE 0x400u
static u8 expected[SIZE];
static unsigned step, seed;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[BASE + off] = v; }
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && c == 0);
    if (step == 0) {
        FT_CHECK(id == FTG_F9C4 && (u8 *)(intptr_t)b == ps1ram + BASE + 3);
        poke(0xA, (u8)(seed * 85)); poke(0xD, (u8)(seed * 127)); poke(0xE, (u8)(255 - seed));
        poke(0x158, 0x73); poke(0x15F, 0x94); poke(0x56, 0x32);
        put32(0x158, 0x02000200); put32(0x15C, 0x42100200); put16(0x56, 0x800);
    } else {
        FT_CHECK(step == 1 && id == FTG_22A8 && b == 0);
        poke(0xA, (u8)(255 - seed)); poke(0xD, (u8)(254 + seed)); poke(0xE, (u8)(seed * 85));
        expected[0xD]++; expected[0xE]++; expected[0xA]++;
    }
    step++;
    return 0;
}
void functest_st14_func_8010E800(void) {
    u8 saved[SIZE];
    FtGenHook *old = ft_gen_hook;
    unsigned state, i;
    memcpy(saved, ps1ram + BASE, SIZE); ft_gen_hook = hook;
    for (state = 0; state < 256; state++) for (seed = 0; seed < 4; seed++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        expected[0xA] = (u8)state;
        memcpy(ps1ram + BASE, expected, SIZE); step = 0;
        if (state == 0) expected[0] |= 2;
        st14__func_8010E800((StgRec *)(ps1ram + BASE));
        FT_CHECK(step == (state == 0 ? 2u : 0u));
        FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, SIZE);
}
