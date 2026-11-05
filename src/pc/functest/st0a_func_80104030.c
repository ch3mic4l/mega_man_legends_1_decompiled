/* DATA-OK: synthetic record bytes and a synthetic descriptor table, no game data.
 * st0a func_80104030 (asm). f00 |= 2; F9C4(r, NULL); word +0x158 = 0x02000200, word +0x15C = 0x200, halfword +0x15E = 0x4210,
 * halfwords +0x54/+0x58 = 0, words +0x64/+0x44/+0x48 = 0, halfword +0x328 = 0xE, words +0x32C/+0x330/+0x33C/+0x340 = 0;
 * func_80036478(r + 0x34C, 0, -0x60); 8 bytes +0x14 -> +0x35C, word +0x364 = 0; word +0x368 = func_80036294((s8)f0C);
 * then (f02 read after that call) byte 0x28 of the descriptor at (word D_80098844)[f02] goes to halfwords +0x6E/+0xB0/+0xB2;
 * word +0x78 = 0x80115988 (D_80115988), f08 = 1, word +0x10 = 0, f09 = 2, halfword +0xA = 0; 22A8(r, 0, 0); func_80104154(r).
 * Complete images at every call. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st0a__func_80104030(u8 *);
#define REC 0x140000u
#define WIN 0x380u
#define TW 0x98844u   /* the word D_80098844 */
#define TAB 0x150000u /* its table of descriptor addresses (256 words) */
#define DESC 0x150400u /* 256 descriptors of 0x40 bytes */
#define OBJ 0x158000u /* the lookup's answers */
static u8 expected[WIN];
static unsigned phase;
static u8 new_f02, new_f0c;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
static u8 *lookup(s32 id) {
    u8 *obj = ps1ram + OBJ + (u8)id * 0x10;
    u8 tabval;
    unsigned i;
    FT_CHECK(phase == 2 && image_ok() && id == (s8)expected[0xC]);
    /* f02 and the descriptor byte are read after this call; every later store lands on a changed byte */
    poke(2, new_f02);
    ps1ram[DESC + new_f02 * 0x40 + 0x28] = (u8)(new_f02 * 13 + 0x55);
    for (i = 0x78; i < 0x7C; i++) poke(i, (u8)(i ^ 0xE1));
    poke(8, 0x31); poke(9, 0x32); poke(0x10, 0x33); poke(0x13, 0x34); poke(0xA, 0x35); poke(0xB, 0x36);
    poke(0x6E, 0x37); poke(0x6F, 0x38); poke(0xB0, 0x39); poke(0xB3, 0x3A); poke(0x368, 0x3B); poke(0x36B, 0x3C);
    tabval = ps1ram[DESC + new_f02 * 0x40 + 0x28];
    put32(expected + 0x368, PS1_KSEG0_BASE | (OBJ + (u8)id * 0x10));
    put32(expected + 0x78, (PS1_KSEG0_BASE | 0x115988u));
    expected[8] = 1; put32(expected + 0x10, 0); expected[9] = 2; put16(expected + 0xA, 0);
    put16(expected + 0x6E, tabval); put16(expected + 0xB0, tabval); put16(expected + 0xB2, tabval);
    phase = 3;
    return obj;
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok());
    if (kind == FTG_6478) {
        unsigned i;
        FT_CHECK(phase == 1 && (u8 *)(intptr_t)a == ps1ram + REC + 0x34C && b == 0 && (u32)c == 0xFFFFFFA0u);
        /* pos and f0C are read after this call */
        for (i = 0x14; i < 0x1C; i++) poke(i, (u8)(ps1ram[REC + i] ^ 0x3C));
        poke(0xC, new_f0c);
        for (i = 0x35C; i < 0x368; i++) poke(i, (u8)(i * 5 + 1));
        memcpy(expected + 0x35C, expected + 0x14, 8);
        put32(expected + 0x364, 0);
        phase = 2;
        return 0;
    }
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    if (kind == FTG_F9C4) {
        static const unsigned offs[] = {0x158, 0x15C, 0x54, 0x58, 0x64, 0x44, 0x48, 0x328, 0x32C, 0x330, 0x33C, 0x340};
        unsigned i;
        FT_CHECK(phase == 0);
        for (i = 0; i < sizeof offs / sizeof offs[0]; i++) { poke(offs[i], (u8)(i + 0xC1)); poke(offs[i] + 1, (u8)(i + 0xD1)); poke(offs[i] + 3, (u8)(i + 0xE1)); }
        put32(expected + 0x158, 0x02000200u); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
        put16(expected + 0x54, 0); put16(expected + 0x58, 0);
        put32(expected + 0x64, 0); put32(expected + 0x44, 0); put32(expected + 0x48, 0);
        put16(expected + 0x328, 0xE);
        put32(expected + 0x32C, 0); put32(expected + 0x330, 0); put32(expected + 0x33C, 0); put32(expected + 0x340, 0);
        phase = 1;
        return 0;
    }
    if (kind == FTG_22A8) {
        FT_CHECK(phase == 3);
        poke(8, 0x91); poke(0x6E, 0x92); poke(0x368, 0x93);
        phase = 4;
        return 0;
    }
    FT_CHECK(kind == FTG_ST0A_4154 && phase == 4);
    phase = 5;
    return 0;
}
static void exercise(unsigned f0, unsigned f2, unsigned fc, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + seed * 13 + (i >> 5));
    expected[0] = (u8)f0; expected[2] = (u8)f2; expected[0xC] = (u8)(fc ^ 0x5A);
    memcpy(ps1ram + REC, expected, WIN);
    new_f02 = (u8)(f2 * 7 + 3); new_f0c = (u8)fc;
    expected[0] |= 2;
    phase = 0;
    st0a__func_80104030(ps1ram + REC);
    FT_CHECK(phase == 5 && image_ok());
}
void functest_st0a_func_80104030(void) {
    static const u8 fcs[] = {0, 1, 0x7F, 0x80, 0xFF};
    static const u8 f2s[] = {0, 1, 0x80, 0xFF};
    static u8 saved[WIN], savedt[0x400], savedd[0x4000], savedw[4];
    FtGenHook *oldhook = ft_gen_hook;
    FtObjectLookup *oldlk = ft_hook_func_80036294;
    unsigned f0, j, k, i, cases = 0;
    memcpy(saved, ps1ram + REC, WIN); memcpy(savedt, ps1ram + TAB, 0x400); memcpy(savedd, ps1ram + DESC, 0x4000); memcpy(savedw, ps1ram + TW, 4);
    put32(ps1ram + TW, PS1_KSEG0_BASE | TAB);
    for (i = 0; i < 256; i++) put32(ps1ram + TAB + i * 4, PS1_KSEG0_BASE | (DESC + i * 0x40));
    for (i = 0; i < 0x4000; i++) ps1ram[DESC + i] = (u8)(i * 3 + 7);
    ft_gen_hook = call; ft_hook_func_80036294 = lookup;
    for (f0 = 0; f0 < 256; f0 += 3) for (j = 0; j < 4; j++) for (k = 0; k < 5; k++) {
        exercise(f0, f2s[j], fcs[k], f0 + j * 5 + k * 11);
        cases++;
    }
    FT_CHECK(cases == 86 * 4 * 5);
    ft_gen_hook = oldhook; ft_hook_func_80036294 = oldlk;
    memcpy(ps1ram + REC, saved, WIN); memcpy(ps1ram + TAB, savedt, 0x400); memcpy(ps1ram + DESC, savedd, 0x4000); memcpy(ps1ram + TW, savedw, 4);
}
