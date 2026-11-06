/* DATA-OK: synthetic record only. Assembly model of the setup's ordered
 * calls, random masks, signed-height clamp and byte increment. The full
 * record, including sub-record stores, is checked at each call and exit. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st14__func_80111330(StgRec *);
extern u8 D_80115E90[];
#define BASE 0x140000u
#define SIZE 0x400u
static u8 expected[SIZE];
static unsigned step, seed;
static s32 randoms[2], height;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static s16 get16(unsigned off) { s16 v; memcpy(&v, expected + off, 2); return v; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[BASE + off] = v; }
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    if (step == 1 || step == 3) {
        FT_CHECK(id == FTG_RAND && a == 0 && b == 0 && c == 0);
        if (step++ == 1) {
            put16(0x56, (u16)(randoms[0] & 0xFFF)); put32(0xB4, 0x808080); put32(0xE4, 0x02000000);
            return randoms[0];
        }
        put16(0xDC, (u16)(randoms[1] & 0xFFF)); return randoms[1];
    }
    if (step == 2) {
        FT_CHECK(id == FTG_6478 && (u8 *)(intptr_t)a == ps1ram + BASE + 0xCC && b == 1 && (u32)c == (u32)-0x60);
        poke(0xE8, 0x65); poke(0xEC, 0x39); poke(0xE2, 0x58);
        put32(0xEC, 0); put32(0xE8, 0);
    } else {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
        if (step == 0) {
            FT_CHECK(id == FTG_F9C4);
            poke(0x08, (u8)(seed * 85)); poke(0x78, 0x57); poke(0x74, 0xA3); poke(0xC, 0xB4); poke(0x44, 0xC5);
            put32(0x78, PS1_A(D_80115E90)); expected[0x74] = 1; expected[0xC] = 0; put16(0x44, 0);
        } else {
            s32 y = get16(0x16);
            FT_CHECK(step == 4 && id == FTG_8E6C);
            put16(0xDE, (u16)height);
            if ((s32)(s16)height - 0x82 < y) {
                put16(0x16, (u16)((u32)height - 0x82)); put16(0xE0, 0x82);
            } else put16(0xE0, (u16)((u32)y - (u32)height));
            put16(0xE2, (u16)-0x82); expected[0x08]++;
        }
    }
    step++;
    return height;
}
void functest_st14_func_80111330(void) {
    static const s32 heights[] = {-65536, -32768, -1, 0, 130, 131, 32767, 65535, 65536, 0x12345678};
    static const s16 ys[] = {-32768, -32767, -131, -130, -129, -1, 0, 1, 32766, 32767};
    u8 saved[SIZE]; FtGenHook *old = ft_gen_hook;
    unsigned r, h, y, i;
    memcpy(saved, ps1ram + BASE, SIZE); ft_gen_hook = hook;
    for (r = 0; r < 16; r++) for (h = 0; h < 10; h++) for (y = 0; y < 10; y++) {
        seed = r + h + y;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        put16(0x16, (u16)ys[y]);
        memcpy(ps1ram + BASE, expected, SIZE); expected[0] |= 6;
        randoms[0] = (s32)(0x5A6BF000u | (r * 0x111)); randoms[1] = (s32)(0xE479F000u | ((15 - r) * 0x111)); height = heights[h]; step = 0;
        st14__func_80111330((StgRec *)(ps1ram + BASE));
        FT_CHECK(step == 5 && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, SIZE);
}
