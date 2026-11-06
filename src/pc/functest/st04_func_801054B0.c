/* DATA-OK: synthetic PS1-layout bytes, no game data.
 * ASM: f03 bank-pointer branch; draw/sub initialization; copy 16 fixed-point
 * bytes to a local and eight position bytes to sub; FFC4(sub pos,fix,s16 f56,
 * 0x100,0,0), actor resets, 22A8(r,0,0), overlay step. Compare full images
 * at every call; dirty the local fix and sub position to test ownership. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st04__func_801054B0(StgRec *);
extern u8 D_8010C9C0[];
#define REC 0x140010u
#define WIN 0x420u
static u8 expected[WIN];
static unsigned phase;
static s16 heading;
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static int image_ok(void) { return memcmp(ps1ram + REC - 16, expected, WIN) == 0; }
static void poke(unsigned off, u8 v) { expected[16 + off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && (void *)(intptr_t)a == ps1ram + REC && c == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == (expected[19] ? (long long)(intptr_t)(ps1ram + REC + 3) : 0));
        for (unsigned i = 0; i < 0x400; i++) poke(i, (u8)(i * 43 + expected[19]));
        memcpy(expected + 16 + 0x56, &heading, 2); memcpy(ps1ram + REC + 0x56, &heading, 2);
        word(0x158, 0x02000200); word(0x15C, 0x42100200);
        half(0x348, 2); word(0x34C, 0); word(0x350, 0);
        memcpy(expected + 16 + 0x354, expected + 16 + 0x14, 8);
        phase = 1;
    } else {
        FT_CHECK((phase == 2 && kind == FTG_22A8) || (phase == 3 && kind == FTG_ST04_55F0));
        FT_CHECK(b == 0);
        phase++;
        poke(8, (u8)(0x90 + phase)); poke(0x158, (u8)(0xA0 + phase)); poke(0x348, (u8)(0xB0 + phase));
    }
    return 0;
}
static void move(s16 *pos, s32 *fix, s32 angle, s32 distance, s32 b, s32 c) {
    FT_CHECK(phase == 1 && image_ok());
    FT_CHECK((void *)pos == ps1ram + REC + 0x354 && angle == heading && distance == 0x100 && b == 0 && c == 0);
    FT_CHECK(memcmp(fix, expected + 16 + 0x1C, 16) == 0);
    fix[0] ^= 0x12345678; fix[3] ^= 0x31415926;
    for (unsigned i = 0; i < 8; i++) poke(0x354 + i, (u8)(0xC0 + i));
    poke(0x6E, 0x31); poke(0xB0, 0x32); poke(0xB2, 0x33); poke(8, 0x34);
    half(0x6E, 0x80); half(0xB0, 0x80); half(0xB2, 0x80);
    word(0x10, PS1_A(D_8010C9C0)); word(0x78, 0);
    half(0x44, 0); half(0x46, 0); half(0x48, 0);
    expected[16 + 8] = 1; expected[16 + 9] = 0; half(0xA, 0); phase = 2;
}
void functest_st04_func_801054B0(void) {
    static const u16 angles[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234};
    ft_gen_hook = call; ft_hook_solsw118 = call; ft_hook_func_8002FFC4 = move;
    for (unsigned bank = 0; bank < 256; bank++) for (unsigned a = 0; a < sizeof(angles)/sizeof(angles[0]); a++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + a * 13 + bank);
        expected[16] = (u8)bank; expected[19] = (u8)bank; heading = (s16)angles[a];
        memcpy(ps1ram + REC - 16, expected, WIN); expected[16] |= 2; phase = 0;
        st04__func_801054B0((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 4 && image_ok());
    }
    ft_hook_func_8002FFC4 = NULL; ft_gen_hook = NULL; ft_hook_solsw118 = NULL;
}
