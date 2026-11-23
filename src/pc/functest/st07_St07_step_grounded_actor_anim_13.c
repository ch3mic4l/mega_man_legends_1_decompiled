/* DATA-OK: synthetic record bytes, no game data.
 * st07 St07_step_grounded_actor_anim_13 / St07_step_grounded_actor_anim_0 (asm, the same but for the animation of
 * 22A8: 0x13 / 0): byte f08 == 0: f00 |= 2, F9C4(r, 0); words +0x158 =
 * 0x02000200, +0x15C = 0x200, halfword +0x15E = 0x4210, word +0x78 = 0,
 * v = 8E6C(r); +0x16 (reloaded) += v as a halfword, word +0x20 = sum << 16;
 * 22A8(r, anim, 0); f08 = (reloaded f08) + 1. Else copy 8 bytes 0x14->0x2C,
 * 16 bytes 0x1C->0x34, 8 bytes 0x54->0x5C, then 2488(r). Both paths end
 * with C8CC(r, 0x30, 0x200, 0). */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st07__St07_step_grounded_actor_anim_13(StgRec *);
void st07__St07_step_grounded_actor_anim_0(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned phase, anim;
static int init;
static u8 f08_set;
static u16 h16;
static s32 ret;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void both(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    if (init && phase == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0 && c == 0);
        both(0x1f0, 0x5a);
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15c, 0x200);
        put16(expected + 0x15e, 0x4210);
        put32(expected + 0x78, 0);
    } else if (init && phase == 1) {
        FT_CHECK(kind == FTG_8E6C && b == 0 && c == 0);
        put16(ps1ram + REC + 0x16, h16); put16(expected + 0x16, (u16)(h16 + ret));
        put32(expected + 0x20, (u32)(h16 + ret) << 16);
        phase++;
        return ret;
    } else if (init && phase == 2) {
        FT_CHECK(kind == FTG_22A8 && b == anim && c == 0);
        both(8, f08_set);   /* f08 is reloaded after the call */
        expected[8] = (u8)(f08_set + 1);
    } else if (!init && phase == 0) {
        FT_CHECK(kind == FTG_2488 && b == 0 && c == 0);
        both(0x1f1, 0xa5);
    } else {
        FT_CHECK(kind == FTG_C8CC && b == 0x30 && c == 0x200 && phase == (init ? 3u : 1u));
    }
    phase++;
    return 0;
}
static void exercise(void (*fn)(StgRec *), unsigned an, u8 f08, u16 h, s32 v, u8 set, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed);
    expected[8] = f08;
    memcpy(ps1ram + REC, expected, WIN);
    init = f08 == 0; anim = an; phase = 0; h16 = h; ret = v; f08_set = set;
    if (init) expected[0] |= 2;
    else {
        memmove(expected + 0x2c, expected + 0x14, 8);
        memmove(expected + 0x34, expected + 0x1c, 16);
        memmove(expected + 0x5c, expected + 0x54, 8);
    }
    fn((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == (init ? 4u : 2u) && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st07_St07_step_grounded_actor_anim_13(void) {
    static const u8 f08s[] = {0, 1, 2, 0x7f, 0x80, 0xff};
    static const u16 hs[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    static const s32 vs[] = {0, 1, -1, 0x10000, -0x12345, 0x7fffffff};
    static const u8 sets[] = {0, 1, 0x7f, 0xff};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    FtProbeRec *oldh = ft_hook_func_80048E6C;
    unsigned f, i, j, k, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call; ft_hook_func_80048E6C = NULL;
    for (f = 0; f < 2; f++) for (i = 0; i < 6; i++) for (j = 0; j < 6; j++) for (k = 0; k < 4; k++) {
        exercise(f ? st07__St07_step_grounded_actor_anim_0 : st07__St07_step_grounded_actor_anim_13, f ? 0 : 0x13, f08s[i], hs[j], vs[(i + j + k) % 6], sets[k],
                 f * 144 + i * 24 + j * 4 + k);
        cases++;
    }
    FT_CHECK(cases == 288);
    ft_gen_hook = oldhook; ft_hook_func_80048E6C = oldh;
    memcpy(ps1ram + REC, saved, WIN);
}
