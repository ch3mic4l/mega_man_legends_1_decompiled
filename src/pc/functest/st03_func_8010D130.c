/* DATA-OK: synthetic record bytes, no game data.
 * st03 func_8010D130 (asm). f00 |= 2; F9C4(r, 0); words +0x158 = 0x02000200, +0x15C = 0x200,
 * halfword +0x15E = 0x4210; halfword +0x348 = 0, word +0x34C = 0; 16 bytes +0x1C -> D_8011CAC8, 8 bytes
 * +0x14 -> +0x354 (read after F9C4); FFC4(r + 0x354, D_8011CAC8, (s16)f56, 0x100, 0, 0); halfwords
 * +0x6E/+0xB0/+0xB2 = 0x80, word +0x78 = 0x80117128, halfwords +0x54/+0x58 = 0, words +0x44/+0x48 = 0, word +0x10 = 0x80117134,
 * f08 = 1, f09 = f03 ? 5 : 0 (f03 read after FFC4), halfword +0xA = 0; 22A8(r, 0, 0); then func_8010D268(r). Complete images at every call. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__func_8010D130(StgRec *);
#define REC 0x140000u
#define WIN 0x380u
#define CAB8 0x11CAC8u
static u8 expected[WIN];
static u8 exp_cab8[16];
static unsigned phase;
static u8 new_f3;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0 && memcmp(ps1ram + CAB8, exp_cab8, 16) == 0; }
static void after_ffc4(void) {
    put16(expected + 0x6E, 0x80); put16(expected + 0xB0, 0x80); put16(expected + 0xB2, 0x80);
    put32(expected + 0x78, (PS1_KSEG0_BASE | 0x117128u)); put16(expected + 0x54, 0); put16(expected + 0x58, 0);
    put32(expected + 0x44, 0); put32(expected + 0x48, 0); put32(expected + 0x10, (PS1_KSEG0_BASE | 0x117134u));
    expected[8] = 1; expected[9] = expected[3] != 0 ? 5 : 0; put16(expected + 0xA, 0);
}
static void posmove(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    s16 f56;
    FT_CHECK(phase == 1 && image_ok());
    memcpy(&f56, expected + 0x56, 2);
    FT_CHECK((u8 *)pos == ps1ram + REC + 0x354 && (u8 *)fix == ps1ram + CAB8 && ang == f56 && a == 0x100 && b == 0 && c == 0);
    poke(0x6F, 0x13); poke(0x7A, 0x24); poke(0x55, 0x35); poke(0x46, 0x46); poke(0x12, 0x57); poke(8, 0x68); poke(0xB, 0x79); poke(3, new_f3);
    after_ffc4();
    phase = 2;
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && (u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    if (kind == FTG_F9C4) {
        unsigned i;
        FT_CHECK(phase == 0 && (u8 *)(intptr_t)b == NULL);
        /* the copies and f56 are read after this call; every later store lands on a changed byte */
        for (i = 0x14; i < 0x2C; i++) poke(i, (u8)(ps1ram[REC + i] ^ 0x5A));
        poke(0x56, (u8)(ps1ram[REC + 0x56] + 0x31)); poke(0x57, (u8)(ps1ram[REC + 0x57] ^ 0x80));
        poke(0x159, 0x91); poke(0x15D, 0x92); poke(0x15F, 0x93); poke(0x349, 0x94); poke(0x34E, 0x95); poke(0x358, 0x96);
        put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
        put16(expected + 0x348, 0); put32(expected + 0x34C, 0);
        memcpy(exp_cab8, expected + 0x1C, 16);
        memcpy(expected + 0x354, expected + 0x14, 8);
        phase = 1;
        return 0;
    }
    if (kind == FTG_22A8) {
        FT_CHECK(phase == 2 && b == 0);
        poke(8, 0xA1); poke(0x78, 0xA2); poke(0x355, 0xA3); ps1ram[CAB8 + 5] = exp_cab8[5] = 0xA4;
        phase = 3;
        return 0;
    }
    FT_CHECK(kind == FTG_ST03_D268 && phase == 3 && b == 0);
    phase = 4;
    return 0;
}
static void exercise(unsigned f0, unsigned f3, unsigned nf3, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 11 + (i >> 5));
    for (i = 0; i < 16; i++) exp_cab8[i] = (u8)(i * 53 + seed);
    expected[0] = (u8)f0; expected[3] = (u8)f3; new_f3 = (u8)nf3;
    memcpy(ps1ram + REC, expected, WIN);
    memcpy(ps1ram + CAB8, exp_cab8, 16);
    expected[0] |= 2;
    phase = 0;
    st03__func_8010D130((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 4 && image_ok());
}
void functest_st03_func_8010D130(void) {
    static const u8 f3s[] = {0, 1, 0x7F, 0x80, 0xFF};
    u8 saved[WIN], savedc[16];
    FtGenHook *oldhook = ft_gen_hook;
    FtPosMove *oldpm = ft_hook_func_8002FFC4;
    unsigned f0, j, cases = 0;
    memcpy(saved, ps1ram + REC, WIN); memcpy(savedc, ps1ram + CAB8, 16);
    ft_gen_hook = call; ft_hook_func_8002FFC4 = posmove;
    for (f0 = 0; f0 < 256; f0 += 5) for (j = 0; j < 25; j++) { exercise(f0, f3s[j % 5], f3s[j / 5], f0 + j * 7); cases++; }
    FT_CHECK(cases == 52 * 25);
    ft_gen_hook = oldhook; ft_hook_func_8002FFC4 = oldpm;
    memcpy(ps1ram + REC, saved, WIN); memcpy(ps1ram + CAB8, savedc, 16);
}
