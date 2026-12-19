/* DATA-OK: synthetic record and scene bytes, no game data.
 * st07 Stg_step_scripted_actor (asm), q = r + 0x4E0: byte f08 == 0: f00 |= 2,
 * F9C4(r, 0); words +0x158 = 0x02000200, +0x15C = 0x200, halfword +0x15E =
 * 0x4210, word +0x78 = 0, v = 8E6C(r); +0x16 (reloaded) += v, word +0x20 =
 * sum << 16; 22A8(r, 0, 0); reset(r, q, 0); f08 = (reloaded f08) + 1.
 * Else copy 8 bytes 0x14->0x2C, 16 bytes 0x1C->0x34, 8 bytes 0x54->0x5C;
 * if byte D_800C4C50 == 4: byte D_800C4C51 == 1: word D_800C4C58 == 10 ->
 * reset(r, q, 2), == 0x5A -> reset(r, q, 0); D_800C4C51 == 2: == 1 ->
 * reset(r, q, 2), == 0x32 -> reset(r, q, 1); then 2488(r). Both paths end
 * with step(r, q). reset/step are Stg_reset_byte_scripts/_step_. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st07__Stg_step_scripted_actor(StgRec *);
#define REC 0x140000u
#define WIN 0x500u
#define SC50 0xC4C50u
#define SC51 0xC4C51u
#define SC58 0xC4C58u
static u8 expected[WIN];
static unsigned phase;
static int init, want_reset; /* want_reset: -1 none, else n */
static u8 f08_set;
static u16 h16;
static s32 ret;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void both(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    u8 *q = ps1ram + REC + 0x4e0;
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    if (init) {
        switch (phase) {
        case 0:
            FT_CHECK(kind == FTG_F9C4 && b == 0 && c == 0);
            both(0x1f0, 0x5a);
            put32(expected + 0x158, 0x02000200);
            put32(expected + 0x15c, 0x200);
            put16(expected + 0x15e, 0x4210);
            put32(expected + 0x78, 0);
            break;
        case 1:
            FT_CHECK(kind == FTG_8E6C && b == 0 && c == 0);
            put16(ps1ram + REC + 0x16, h16); put16(expected + 0x16, (u16)(h16 + ret));
            put32(expected + 0x20, (u32)(h16 + ret) << 16);
            phase++;
            return ret;
        case 2:
            FT_CHECK(kind == FTG_22A8 && b == 0 && c == 0);
            both(0x1f2, 0x3c);
            break;
        case 3:
            FT_CHECK(kind == FTG_ST07_RESETBS && (u8 *)(intptr_t)b == q && c == 0);
            both(8, f08_set);   /* f08 is reloaded after the call */
            expected[8] = (u8)(f08_set + 1);
            both(0x4e8, 0x11);
            break;
        default:
            FT_CHECK(kind == FTG_ST07_STEPBS && (u8 *)(intptr_t)b == q && c == 0 && phase == 4);
            break;
        }
    } else {
        unsigned r = want_reset >= 0;
        if (r && phase == 0) {
            FT_CHECK(kind == FTG_ST07_RESETBS && (u8 *)(intptr_t)b == q && c == want_reset);
            both(0x4e9, 0x22);
        } else if (phase == r) {
            FT_CHECK(kind == FTG_2488 && b == 0 && c == 0);
            both(0x1f1, 0xa5);
        } else {
            FT_CHECK(kind == FTG_ST07_STEPBS && (u8 *)(intptr_t)b == q && c == 0 && phase == r + 1);
        }
    }
    phase++;
    return 0;
}
static void exercise(u8 f08, u8 s50, u8 s51, s32 s58, u16 h, s32 v, u8 set, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed);
    expected[8] = f08;
    memcpy(ps1ram + REC, expected, WIN);
    ps1ram[SC50] = s50; ps1ram[SC51] = s51; memcpy(ps1ram + SC58, &s58, 4);
    init = f08 == 0; phase = 0; h16 = h; ret = v; f08_set = set;
    want_reset = -1;
    if (s50 == 4) {
        if (s51 == 1) want_reset = s58 == 10 ? 2 : s58 == 0x5a ? 0 : -1;
        else if (s51 == 2) want_reset = s58 == 1 ? 2 : s58 == 0x32 ? 1 : -1;
    }
    if (init) expected[0] |= 2;
    else {
        memmove(expected + 0x2c, expected + 0x14, 8);
        memmove(expected + 0x34, expected + 0x1c, 16);
        memmove(expected + 0x5c, expected + 0x54, 8);
    }
    st07__Stg_step_scripted_actor((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == (init ? 5u : want_reset >= 0 ? 3u : 2u) && memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(ps1ram[SC50] == s50 && ps1ram[SC51] == s51 && memcmp(ps1ram + SC58, &s58, 4) == 0);
}
void functest_st07_Stg_step_scripted_actor(void) {
    static const u8 f08s[] = {0, 1, 0x80, 0xff};
    static const u8 s50s[] = {4, 0, 3, 5, 0x84};
    static const u8 s51s[] = {1, 2, 0, 3, 0x81};
    static const s32 s58s[] = {10, 0x5a, 1, 0x32, 0, 11, 0x100000a, -1};
    static const u16 hs[] = {0, 0x7fff, 0x8000, 0xffff};
    static const s32 vs[] = {0, 1, -1, 0x12345};
    u8 saved[WIN], sc[12];
    FtGenHook *oldhook = ft_gen_hook;
    FtProbeRec *oldh = ft_hook_Record_height_probe;
    unsigned i, j, k, m, cases = 0;
    memcpy(saved, ps1ram + REC, WIN); memcpy(sc, ps1ram + SC50, 12);
    ft_gen_hook = call; ft_hook_Record_height_probe = NULL;
    for (i = 0; i < 4; i++) for (j = 0; j < 5; j++) for (k = 0; k < 5; k++) for (m = 0; m < 8; m++) {
        exercise(f08s[i], s50s[j], s51s[k], s58s[m], hs[(j + m) & 3], vs[(k + m) & 3], (u8)(m * 51), cases);
        cases++;
    }
    FT_CHECK(cases == 800);
    ft_gen_hook = oldhook; ft_hook_Record_height_probe = oldh;
    memcpy(ps1ram + REC, saved, WIN); memcpy(ps1ram + SC50, sc, 12);
}
