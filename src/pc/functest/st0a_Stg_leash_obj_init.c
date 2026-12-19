/* DATA-OK: synthetic record bytes, no game data.
 * st0a func_8010B938 (asm). Halfwords +0x54/+0x56/+0x58 = 0, +0x64 = 0x80, f00 |= 2; rand(); +0x66 = (rand & 0xF) - 8;
 * F9C4(r, NULL); word +0x158 = 0x01800180, word +0x15C = 0x180, halfword +0x15E = 0x4210, word +0x78 = 0; y = 8E6C(r) - 0x64:
 * halfword +0x16 = y, word +0x20 = y << 16; 8 bytes +0x14 -> +0x364 (read after 8E6C); +0x6E/+0xB0/+0xB2 = 0, +0x44 = 0x10,
 * +0x46 = 0, +0x48 = 0; rand(); halfword +0x34C = (rand & 0x7F) | 1; 22A8(r, 0, 0); f08 = 1, f0B = 0.
 * Complete images at every call (the delay-slot stores included). */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0a__Stg_leash_obj_init(StgRec *);
#define REC 0x140000u
#define WIN 0x380u
static u8 expected[WIN];
static unsigned phase;
static s32 r1, y8e, r2;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && b == 0 && c == 0);
    if (kind == FTG_RAND) {
        FT_CHECK(a == 0 && (phase == 0 || phase == 3));
        if (phase == 0) {
            put16(expected + 0x66, (u16)((r1 & 0xF) - 8));
            phase = 1;
            return r1;
        }
        put16(expected + 0x34C, (u16)((r2 & 0x7F) | 1));
        phase = 4;
        return r2;
    }
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC);
    if (kind == FTG_F9C4) {
        unsigned i;
        FT_CHECK(phase == 1);
        for (i = 0x158; i < 0x160; i++) poke(i, (u8)(ps1ram[REC + i] ^ 0xA5));
        for (i = 0x78; i < 0x7C; i++) poke(i, (u8)(i | 0x40));
        put32(expected + 0x158, 0x01800180u); put32(expected + 0x15C, 0x180); put16(expected + 0x15E, 0x4210);
        put32(expected + 0x78, 0);
        phase = 2;
        return 0;
    }
    if (kind == FTG_8E6C) {
        unsigned i;
        s16 y = (s16)(y8e - 0x64);
        FT_CHECK(phase == 2);
        /* the copy is read after this call, and every later store lands on a changed byte */
        for (i = 0x14; i < 0x1C; i++) poke(i, (u8)(ps1ram[REC + i] + 0x3B));
        for (i = 0x20; i < 0x24; i++) poke(i, (u8)(ps1ram[REC + i] ^ 0x77));
        poke(0x6E, 0x11); poke(0xB1, 0x12); poke(0xB2, 0x13); poke(0x44, 0x14); poke(0x47, 0x15); poke(0x48, 0x16);
        put16(expected + 0x16, (u16)y); put32(expected + 0x20, (u32)(s32)y << 16);
        memcpy(expected + 0x364, expected + 0x14, 8);
        put16(expected + 0x6E, 0); put16(expected + 0xB0, 0); put16(expected + 0xB2, 0);
        put16(expected + 0x44, 0x10); put16(expected + 0x46, 0); put16(expected + 0x48, 0);
        phase = 3;
        return y8e;
    }
    FT_CHECK(kind == FTG_22A8 && phase == 4);
    poke(8, 0x5C); poke(0xB, 0x6D); poke(0x34D, 0x7E);
    expected[8] = 1; expected[0xB] = 0;
    phase = 5;
    return 0;
}
static void exercise(unsigned f0, s32 ra, s32 y, s32 rb, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 29 + seed * 13 + (i >> 4));
    expected[0] = (u8)f0;
    memcpy(ps1ram + REC, expected, WIN);
    r1 = ra; y8e = y; r2 = rb;
    put16(expected + 0x54, 0); put16(expected + 0x56, 0); put16(expected + 0x58, 0); put16(expected + 0x64, 0x80);
    expected[0] |= 2;
    phase = 0;
    st0a__Stg_leash_obj_init((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 5 && image_ok());
}
void functest_st0a_Stg_leash_obj_init(void) {
    static const s32 rs[] = {0, 1, 7, 8, 0xF, 0x10, 0x7F, 0x80, 0x1234, 0x7FFF};
    static const s32 ys[] = {0, 0x63, 0x64, 0x65, -1, -0x8000, 0x7FFF, 0x80E3, 0x12345, -0x10000};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    FtProbeRec *old8e = ft_hook_Record_height_probe;
    unsigned i, j, k, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call; ft_hook_Record_height_probe = NULL;
    for (i = 0; i < 10; i++) for (j = 0; j < 10; j++) for (k = 0; k < 10; k += 3) {
        exercise((i * 37 + j * 5 + k) & 0xFF, rs[i], ys[j], rs[(k + i) % 10] ^ (s32)(j << 8), i * 100 + j * 10 + k);
        cases++;
    }
    FT_CHECK(cases == 10 * 10 * 4);
    ft_gen_hook = oldhook; ft_hook_Record_height_probe = old8e;
    memcpy(ps1ram + REC, saved, WIN);
}
