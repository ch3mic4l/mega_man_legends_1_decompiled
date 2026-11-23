/* DATA-OK: synthetic record bytes, no game data.
 * st0a St0a_set_woods_actor_anim_10_wait_scene_4 (asm). f09 0: f00 |= 2; F9C4(r, 0); word +0x158 = 0x02000200, word +0x15C = 0x200, halfword
 * +0x15E = 0x4210, fAC = 0x10, word +0x78 = 0, fAD = 0xFF, arg2[1] = 0, f09 = (f09 reread after F9C4) + 1.
 * f09 1: when arg1[6] == 4, f09 = 0 and f08 + 1. Other f09: nothing. No other call. Complete images at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0a__St0a_set_woods_actor_anim_10_wait_scene_4(StgRec *, u8 *, s16 *);
#define REC 0x140000u
#define WIN 0x600u
#define ARG1 0x400u
#define ARG2 0x500u
static u8 expected[WIN];
static unsigned phase;
static u8 reread;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_F9C4 && phase == 0 && image_ok() && (u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    /* f09 is reread after this call; every later store lands on a changed byte */
    poke(9, reread);
    poke(0x158, 0x81); poke(0x15B, 0x82); poke(0x15C, 0x83); poke(0x15D, 0x84); poke(0x15F, 0x85);
    poke(0xAC, 0x86); poke(0x79, 0x87); poke(0x7B, 0x88); poke(0xAD, 0x89); poke(ARG2 + 2, 0x8A); poke(ARG2 + 3, 0x8B);
    put32(expected + 0x158, 0x02000200u); put32(expected + 0x15C, 0x200u); put16(expected + 0x15E, 0x4210);
    expected[0xAC] = 0x10; put32(expected + 0x78, 0); expected[0xAD] = 0xFF; put16(expected + ARG2 + 2, 0);
    expected[9] = (u8)(reread + 1);
    phase = 1;
    return 0;
}
static void exercise(unsigned f09, unsigned a6, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 41 + seed * 13 + (i >> 4));
    expected[9] = (u8)f09; expected[ARG1 + 6] = (u8)a6;
    reread = (u8)(seed * 31 + 5);
    memcpy(ps1ram + REC, expected, WIN);
    phase = 1;
    if (f09 == 0) {
        expected[0] |= 2;
        phase = 0;
    } else if (f09 == 1 && a6 == 4) {
        expected[9] = 0;
        expected[8]++;
    }
    st0a__St0a_set_woods_actor_anim_10_wait_scene_4((StgRec *)(ps1ram + REC), ps1ram + REC + ARG1, (s16 *)(ps1ram + REC + ARG2));
    FT_CHECK(phase == 1 && image_ok());
}
void functest_st0a_St0a_set_woods_actor_anim_10_wait_scene_4(void) {
    static const u8 a6s[] = {0, 3, 4, 5, 0x84, 0xFF};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned f09, j, k, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (f09 = 0; f09 < 256; f09++) for (j = 0; j < 6; j++) for (k = 0; k < 2; k++) {
        exercise(f09, a6s[j], f09 * 7 + j + k * 101); cases++;
    }
    FT_CHECK(cases == 256 * 6 * 2);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
