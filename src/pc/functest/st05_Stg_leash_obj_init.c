/* DATA-OK: synthetic record. Assembly model: random turn, bank setup, ground
 * probe, position copy, random odd timer, animation, then byte resets. Every
 * call observes the full record; callee canaries check later store widths. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st05__Stg_leash_obj_init(StgRec *);
#define REC 0x140000u
#define SIZE 0x580u
static u8 expected[SIZE];
static unsigned calls;
static s32 height, draw0, draw1;
static void p16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void p32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static long long hook(int kind, long long a, long long b, long long c) {
    static const int order[] = {FTG_RAND, FTG_F9C4, FTG_8E6C, FTG_RAND, FTG_22A8};
    unsigned i, n = calls++;
    FT_CHECK(n < 5 && kind == order[n < 5 ? n : 0]);
    if (kind != FTG_RAND) FT_CHECK((void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    for (i = 0; i < SIZE; i += 11) expected[i] = ps1ram[REC + i] = (u8)(i * 13 + n * 43);
    if (n == 0) { p16(0x66, (u16)((draw0 & 15) - 8)); return draw0; }
    if (n == 1) {
        p32(0x158, 0x01800180); p32(0x15C, 0x180); p16(0x15E, 0x4210); p32(0x78, 0);
    } else if (n == 2) {
        u32 y = (u32)height - 100;
        p16(0x16, (u16)y); p32(0x20, y << 16);
        memcpy(expected + 0x364, expected + 0x14, 8); /* PS1-layout */
        p16(0x6E, 0); p16(0xB0, 0); p16(0xB2, 0);
        p16(0x44, 0x10); p16(0x46, 0); p16(0x48, 0);
        return height;
    } else if (n == 3) { p16(0x34C, (draw1 & 127) | 1); return draw1; }
    else { expected[8] = 1; expected[0xB] = 0; }
    return 0;
}
void functest_st05_Stg_leash_obj_init(void) {
    static const s32 heights[] = {0, 99, 100, 101, -32768, 0x7FFF, 0x10001, -65537, 0x12345678};
    static const s32 draws[] = {0, 1, 7, 8, 15, 16, 0x7E, 0x7F, 0x80, 0x12345678, -1};
    u8 saved[SIZE]; unsigned h, d, e, i;
    memcpy(saved, ps1ram + REC, SIZE); ft_gen_hook = hook;
    for (h = 0; h < sizeof(heights)/sizeof(*heights); h++)
        for (d = 0; d < sizeof(draws)/sizeof(*draws); d++)
            for (e = 0; e < sizeof(draws)/sizeof(*draws); e++) {
                for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 31 + h * 71 + d * 17 + e);
                memcpy(ps1ram + REC, expected, SIZE);
                p16(0x54, 0); p16(0x56, 0); p16(0x58, 0); p16(0x64, 0x80); expected[0] |= 2;
                height = heights[h]; draw0 = draws[d]; draw1 = draws[e]; calls = 0;
                st05__Stg_leash_obj_init((StgRec *)(ps1ram + REC));
                FT_CHECK(calls == 5 && memcmp(ps1ram + REC, expected, SIZE) == 0);
            }
    ft_gen_hook = NULL; memcpy(ps1ram + REC, saved, SIZE);
}
