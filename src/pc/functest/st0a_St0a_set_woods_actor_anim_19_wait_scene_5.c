/* DATA-OK: synthetic record bytes, no game data.
 * st0a St0a_set_woods_actor_anim_19_wait_scene_5 (asm). f08 0: f00 |= 2; F9C4(r, 0); word +0x158 = 0x02000200, word +0x15C = 0x200, halfword
 * +0x15E = 0x4210, fAC = 0x19, word +0x78 = 0, fAD = 0xFF, f08 = (f08 reread after F9C4) + 1. f08 1: fAD = 0xFF, and
 * f08 + 1 when arg1[9] == 5. Other f08: nothing. Every path ends in C8CC(r, 0x28, 0x200, 0). Complete images at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0a__St0a_set_woods_actor_anim_19_wait_scene_5(StgRec *, u8 *, s16 *);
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
    FT_CHECK(image_ok() && (u8 *)(intptr_t)a == ps1ram + REC);
    if (kind == FTG_F9C4) {
        FT_CHECK(phase == 0 && b == 0 && c == 0);
        /* f08 is reread after this call; every later store lands on a changed byte */
        poke(8, reread);
        poke(0x158, 0x81); poke(0x15B, 0x82); poke(0x15C, 0x83); poke(0x15D, 0x84); poke(0x15F, 0x85);
        poke(0xAC, 0x86); poke(0x79, 0x87); poke(0x7B, 0x88); poke(0xAD, 0x89);
        put32(expected + 0x158, 0x02000200u); put32(expected + 0x15C, 0x200u); put16(expected + 0x15E, 0x4210);
        expected[0xAC] = 0x19; put32(expected + 0x78, 0); expected[0xAD] = 0xFF; expected[8] = (u8)(reread + 1);
        phase = 1;
        return 0;
    }
    FT_CHECK(kind == FTG_C8CC && phase == 1 && b == 0x28 && c == 0x200);
    phase = 2;
    return 0;
}
static void exercise(unsigned f08, unsigned a9, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 11 + (i >> 5));
    expected[8] = (u8)f08; expected[ARG1 + 9] = (u8)a9;
    reread = (u8)(seed * 29 + 3);
    memcpy(ps1ram + REC, expected, WIN);
    if (f08 == 0) {
        expected[0] |= 2;
        phase = 0;
    } else {
        phase = 1;
        if (f08 == 1) {
            expected[0xAD] = 0xFF;
            if (a9 == 5) expected[8] = 2;
        }
    }
    st0a__St0a_set_woods_actor_anim_19_wait_scene_5((StgRec *)(ps1ram + REC), ps1ram + REC + ARG1, (s16 *)(ps1ram + REC + ARG2));
    FT_CHECK(phase == 2 && image_ok());
}
void functest_st0a_St0a_set_woods_actor_anim_19_wait_scene_5(void) {
    static const u8 a9s[] = {0, 4, 5, 6, 0x85, 0xFF};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned f08, j, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (f08 = 0; f08 < 256; f08++) for (j = 0; j < 6; j++) { exercise(f08, a9s[j], f08 * 7 + j); cases++; }
    FT_CHECK(cases == 256 * 6);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
