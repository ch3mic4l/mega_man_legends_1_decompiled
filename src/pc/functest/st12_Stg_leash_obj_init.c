/* DATA-OK: synthetic PS1-layout record. Model from assembly: ordered
 * rand/F9C4/height/rand/22A8 calls, masks 0xF and 0x7F, narrowed height,
 * fixed-point conversion, 8-byte position copy, and every initialization store. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st12__Stg_leash_obj_init(StgRec *);
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE];
static unsigned calls;
static u32 random_a, random_b;
static s32 height;
static u8 *rec(void) { return ps1ram + BASE + 16; }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void poke(unsigned off, u8 v) { expected[16 + off] = rec()[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0); }
static long long hook(int k, long long a, long long b, long long c) {
    unsigned n = calls++;
    image();
    if (n == 0 || n == 3) {
        FT_CHECK(k == FTG_RAND && a == 0 && b == 0 && c == 0);
        if (n == 0) { poke(0x66, 0xAB); half(0x66, (u16)((random_a & 15) - 8)); return (s32)random_a; }
        poke(0x34D, 0x67); half(0x34C, (u16)((random_b & 127) | 1)); return (s32)random_b;
    }
    FT_CHECK((void *)(intptr_t)a == rec() && b == 0 && c == 0);
    if (n == 1) {
        FT_CHECK(k == FTG_F9C4);
        poke(0x15F, 0xAC); poke(0x78, 0xBD);
        word(0x158, 0x01800180); word(0x15C, 0x180); half(0x15E, 0x4210); word(0x78, 0);
    } else if (n == 2) {
        FT_CHECK(k == FTG_8E6C);
        poke(0x14, 0x92); poke(0x18, 0xC3); poke(0x1A, 0xF4);
        half(0x16, (u16)((u32)height - 100)); word(0x20, ((u32)height - 100) << 16);
        memcpy(expected + 16 + 0x364, expected + 16 + 0x14, 8);
        half(0x6E, 0); half(0xB0, 0); half(0xB2, 0);
        half(0x44, 0x10); half(0x46, 0); half(0x48, 0);
        return height;
    } else {
        FT_CHECK(n == 4 && k == FTG_22A8);
        poke(8, 0xEF); poke(0xB, 0xAB); poke(0x54, 0xCD);
        expected[16 + 8] = 1; expected[16 + 0xB] = 0;
    }
    return 0;
}
void functest_st12_Stg_leash_obj_init(void) {
    static const s32 heights[] = {-65536, -32769, -32669, -32668, -1, 0, 99, 100, 101, 32866, 32867, 32868, 65535, 65536, 100000};
    unsigned h, r, i;
    ft_gen_hook = hook;
    for (h = 0; h < sizeof(heights) / sizeof(heights[0]); h++) for (r = 0; r < 256; r++) {
        random_a = 0x76543200u | r; random_b = (1u << 31) | (255 - r); height = heights[h];
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 17 + h + r);
        memcpy(ps1ram + BASE, expected, SIZE);
        half(0x54, 0); half(0x56, 0); half(0x58, 0); half(0x64, 0x80); expected[16] |= 2;
        calls = 0; st12__Stg_leash_obj_init((StgRec *)rec()); image(); FT_CHECK(calls == 5);
    }
    ft_gen_hook = NULL;
}
