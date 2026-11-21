/* DATA-OK: synthetic record only. Assembly-derived init model, including
 * both random masks, full height result narrowing, the eight-byte position
 * copy, scale/colour stores, and snapshots at each of the five calls. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st10__Stg_leash_obj_init(StgRec *);
#define BASE 0x140000u
#define SIZE 0x400u
static u8 expected[SIZE];
static unsigned step, seed;
static s32 randoms[2], height;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[BASE + off] = v; }
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    if (step == 0 || step == 3) {
        FT_CHECK(id == FTG_RAND && a == 0 && b == 0 && c == 0);
        if (step++ == 0) { put16(0x66, (u16)((randoms[0] & 15) - 8)); return randoms[0]; }
        put16(0x34C, (u16)((randoms[1] & 127) | 1)); return randoms[1];
    }
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
    if (step == 1) {
        FT_CHECK(id == FTG_F9C4);
        poke(0x158, 0xD5); poke(0x15F, 0xA3); poke(0x78, 0xE9);
        put32(0x158, 0x01800180); put32(0x15C, 0x42100180); put32(0x78, 0);
    } else if (step == 2) {
        FT_CHECK(id == FTG_8E6C);
        poke(0x14, (u8)(seed + 0xA9)); poke(0x18, (u8)(seed + 0xB1)); poke(0x1B, 0x6D);
        put16(0x16, (u16)((u32)height - 100)); put32(0x20, ((u32)height - 100) << 16);
        memcpy(expected + 0x364, expected + 0x14, 8);
        put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0);
        put16(0x44, 0x10); put16(0x46, 0); put16(0x48, 0);
    } else {
        FT_CHECK(step == 4 && id == FTG_22A8);
        poke(0x08, 0xD7); poke(0x0B, 0xE6);
        expected[0x08] = 1; expected[0x0B] = 0;
    }
    step++;
    return height;
}
void functest_st10_Stg_leash_obj_init(void) {
    static const s32 heights[] = {-65536, -32769, -32768, -1, 0, 99, 100, 101, 32767, 32868, 65535, 65536, 0x12345678};
    u8 saved[SIZE]; FtGenHook *old = ft_gen_hook;
    unsigned r, h, i;
    memcpy(saved, ps1ram + BASE, SIZE); ft_gen_hook = hook;
    for (r = 0; r < 256; r++) for (h = 0; h < sizeof(heights)/sizeof(heights[0]); h++) {
        seed = r + h;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        memcpy(ps1ram + BASE, expected, SIZE);
        put16(0x54, 0); put16(0x56, 0); put16(0x58, 0); put16(0x64, 0x80); expected[0] |= 2;
        randoms[0] = (s32)(0x5A6B0000u | r); randoms[1] = (s32)(0xE4790000u | (255 - r)); height = heights[h]; step = 0;
        st10__Stg_leash_obj_init((StgRec *)(ps1ram + BASE));
        FT_CHECK(step == 5 && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, SIZE);
}
