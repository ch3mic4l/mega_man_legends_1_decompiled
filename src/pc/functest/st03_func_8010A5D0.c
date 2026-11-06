/* DATA-OK: synthetic record bytes and kind values, no game data.
 * st03 func_8010A5D0 (asm). f00 |= 2, F9C4(r, 0); words +0x158 = 0x01D701D7,
 * +0x15C = 0x1D7, halfword +0x15E = 0x4210, halfword +0x348 = 0, word +0x34C = 0;
 * 16 bytes +0x1C -> D_8011CA98, 8 bytes +0x14 -> +0x354; FFC4(r + 0x354,
 * D_8011CA98, (s16)f56, 0x100, 0, 0). Then +0x6E/+0xB0/+0xB2 = 0x80, f78 =
 * D_80117084, +0x54/+0x58 = 0, words +0x44/+0x48 = 0, f10 = D_80117090; kind
 * f03 (read after FFC4) 0..4: f08 = 1, f09 = {0,2,3,4,5}, +0xA = 0, 22A8(r,
 * 0x10/0, 0x1D/0 for kind 2); always func_8010A788(r) last. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__func_8010A5D0(StgRec *);
#define REC 0x140000u
#define WIN 0x400u
#define SAVEPOS 0x11CA98u /* D_8011CA98 */
static u8 expected[WIN], fixw[16];
static unsigned phase, newkind;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void image(void) {
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0 && memcmp(ps1ram + SAVEPOS, fixw, 16) == 0);
}
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    image();
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0 && c == 0);
        /* later copies must see these bytes, later stores must cover these */
        poke(0x15, 0x5A); poke(0x1F, 0xC3); poke(0x158, 0x11); poke(0x15F, 0x22);
        poke(0x6E, 0x33); poke(0x349, 0x44); poke(0x34F, 0x55); poke(0x57, 0x88);
        put32(expected + 0x158, 0x01D701D7); put32(expected + 0x15C, 0x1D7);
        put16(expected + 0x15E, 0x4210); put16(expected + 0x348, 0); put32(expected + 0x34C, 0);
        memcpy(fixw, expected + 0x1C, 16);
        memcpy(expected + 0x354, expected + 0x14, 8);
        phase = 1;
    } else if (kind == FTG_22A8) {
        unsigned k = expected[3];
        FT_CHECK(phase == 2 && k < 5 && b == (k == 2 ? 0x10 : 0) && c == (k == 2 ? 0x1D : 0));
        poke(8, 0x77); poke(9, 0x66); poke(0xA, 0x99); poke(0x6F, 0x12);
        phase = 3;
    } else {
        FT_CHECK(kind == FTG_ST03_A788 && b == 0 && c == 0 && (phase == 2 || phase == 3));
        phase = 4;
    }
    return 0;
}
static void after_ffc4(void) {
    static const u8 sub[] = {0, 2, 3, 4, 5};
    unsigned k = expected[3];
    put16(expected + 0x6E, 0x80); put16(expected + 0xB0, 0x80); put16(expected + 0xB2, 0x80);
    put32(expected + 0x78, (PS1_KSEG0_BASE | 0x117084u)); put16(expected + 0x54, 0); put16(expected + 0x58, 0);
    put32(expected + 0x44, 0); put32(expected + 0x48, 0); put32(expected + 0x10, (PS1_KSEG0_BASE | 0x117090u));
    if (k < 5) { expected[8] = 1; expected[9] = sub[k]; put16(expected + 0xA, 0); }
}
static void ffc4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    s16 want;
    image();
    memcpy(&want, expected + 0x56, 2);
    FT_CHECK(phase == 1 && (u8 *)pos == ps1ram + REC + 0x354 && (u8 *)fix == ps1ram + SAVEPOS);
    FT_CHECK(ang == want && a == 0x100 && b == 0 && c == 0);
    /* moved position, a new kind (the switch reads f03 after this call) and
     * junk in fields stored after it */
    poke(0x354, 0xAB); poke(0x358, 0xCD); poke(3, (u8)newkind);
    poke(0x6E, 0xEE); poke(0x10, 0xEF); poke(0x45, 0xF0); poke(0x8, 0xF1); poke(0xB, 0xF2);
    fixw[3] = ps1ram[SAVEPOS + 3] = 0x31;
    after_ffc4();
    phase = 2;
}
static void exercise(unsigned kind0, unsigned kind1, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 29 + seed);
    for (i = 0; i < 16; i++) fixw[i] = (u8)(i * 7 + seed);
    expected[3] = (u8)kind0;
    memcpy(ps1ram + REC, expected, WIN); memcpy(ps1ram + SAVEPOS, fixw, 16);
    newkind = kind1; phase = 0;
    expected[0] |= 2;
    st03__func_8010A5D0((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 4);
    image();
}
void functest_st03_func_8010A5D0(void) {
    static const u8 kinds[] = {0, 1, 2, 3, 4, 5, 6, 0x7F, 0x80, 0xFF};
    u8 saved[WIN], savedfix[16];
    FtGenHook *oldhook = ft_gen_hook;
    FtPosMove *oldmove = ft_hook_func_8002FFC4;
    unsigned i, j, s, cases = 0;
    memcpy(saved, ps1ram + REC, WIN); memcpy(savedfix, ps1ram + SAVEPOS, 16);
    ft_gen_hook = call; ft_hook_func_8002FFC4 = ffc4;
    for (i = 0; i < 10; i++) for (j = 0; j < 10; j++) for (s = 0; s < 8; s++) {
        exercise(kinds[i], kinds[j], i * 80 + j * 8 + s * 31); cases++;
    }
    FT_CHECK(cases == 800);
    ft_gen_hook = oldhook; ft_hook_func_8002FFC4 = oldmove;
    memcpy(ps1ram + REC, saved, WIN); memcpy(ps1ram + SAVEPOS, savedfix, 16);
}
