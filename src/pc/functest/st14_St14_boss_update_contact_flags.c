/* DATA-OK: synthetic bytes only. Assembly model of the collision/height
 * flags: clear +4E0, probe mask, gate on +74, compare full probe result to
 * signed +2E, restore 8+16 bytes or update Y, then OR the flags. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void __real_st14__St14_boss_update_contact_flags(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE];
static unsigned step, seed;
static s32 mask_result, height;
static u8 f74, f75;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u32 get32(unsigned off) { u32 v; memcpy(&v, expected + off, 4); return v; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[BASE + off] = v; }
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
    if (step++ == 0) {
        FT_CHECK(id == FTG_B414);
        poke(0x74, f74); poke(0x75, f75); poke(0x4E1, (u8)(seed * 19));
        if (mask_result & 0xF00) put32(0x4E0, get32(0x4E0) | 1);
        return mask_result;
    }
    FT_CHECK(step == 2 && id == FTG_8E6C && f74 == 0);
    /* Reload +2E and +75 after the height call; use a distinctive old Y. */
    poke(0x2C, (u8)(0x57 + seed)); poke(0x30, (u8)(0x69 + seed));
    poke(0x34, (u8)(0xA1 + seed)); poke(0x3F, (u8)(0xB3 + seed));
    poke(0x75, f75); poke(0x4E2, (u8)(0xD7 + seed));
    if (height == (s16)(u16)(expected[0x2E] | expected[0x2F] << 8)) {
        put16(0x16, (u16)height); put32(0x38, (u32)height << 16);
    } else if (f75 == 0) {
        memcpy(expected + 0x14, expected + 0x2C, 8);
        memcpy(expected + 0x1C, expected + 0x34, 16);
        put32(0x4E0, get32(0x4E0) | 4);
    }
    put32(0x4E0, get32(0x4E0) | 2);
    return height;
}
void functest_st14_St14_boss_update_contact_flags(void) {
    static const s32 masks[] = {0, 0xFF, 0x100, 0x200, 0x400, 0x800, 0xF00, 0x1000, -1};
    static const s32 heights[] = {-32768, -1, 0, 1, 32767, 65535, 65536, -65536};
    static const s16 oldys[] = {-32768, -1, 0, 1, 32767};
    static const u8 bytes[] = {0, 1, 0x7F, 0x80, 0xFF};
    u8 saved[SIZE]; FtGenHook *old = ft_gen_hook;
    unsigned a, b, c, d, e, i;
    memcpy(saved, ps1ram + BASE, SIZE); ft_gen_hook = hook;
    for (a = 0; a < 9; a++) for (b = 0; b < 8; b++) for (c = 0; c < 5; c++)
    for (d = 0; d < 5; d++) for (e = 0; e < 5; e++) {
        seed = a + b + c + d + e;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        put16(0x2E, (u16)oldys[c]);
        /* Initial gates differ from the values left by the first probe. */
        expected[0x74] = (u8)~bytes[d]; expected[0x75] = (u8)~bytes[e];
        memcpy(ps1ram + BASE, expected, SIZE); put32(0x4E0, 0);
        step = 0; mask_result = masks[a]; height = heights[b]; f74 = bytes[d]; f75 = bytes[e];
        __real_st14__St14_boss_update_contact_flags((StgRec *)(ps1ram + BASE));
        FT_CHECK(step == (f74 == 0 ? 2u : 1u));
        FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, SIZE);
}
