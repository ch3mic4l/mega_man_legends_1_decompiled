/* DATA-OK: synthetic record bytes and return values, no game data.
 * st03 func_8010BA38 (asm), with its same-asm family copy st0a func_80107700
 * (only the data address differs). Halfwords +0x54/+0x58 = 0, +0x64 = 0x40,
 * f00 |= 2, F9C4(r, 0); words +0x158 = 0x02000200, +0x15C = 0x200, halfword
 * +0x15E = 0x4210, word +0x78 = the stage's data address; v = 8E6C(r); then
 * halfword +0x16 = v, word +0x20 = v << 16, +0x360 = 0xA, +0x44 = 0x80,
 * +0x6E/+0xB0/+0xB2 = 0, word +0x10 = 0, +0x362/+0x364 = 0, byte +0x74 = 0,
 * words +0x348/+0x34C = 0, +0x46/+0x48 = 0, word +0x350 = 0, word +0x354 =
 * 0x80, bytes +9/+0xC = 0. Complete images at every call and at the return. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__func_8010BA38(u8 *);
void st0a__func_80107700(u8 *); /* same asm; +0x78 = D_80116138 */
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned phase;
static s32 retval;
static u32 dataaddr;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    static const unsigned later[] = {0x16, 0x22, 0x360, 0x44, 0x6F, 0xB0, 0xB3, 0x12, 0x362, 0x365, 0x74, 0x349, 0x34E, 0x46, 0x49, 0x352, 0x355, 9, 0xC};
    unsigned i;
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0 && (u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    if (kind == FTG_F9C4) {
        FT_CHECK(phase == 0);
        poke(0x158, 0x11); poke(0x15F, 0x22); poke(0x7A, 0x33); poke(0x55, 0x44); poke(0x64, 0x55);
        put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x200);
        put16(expected + 0x15E, 0x4210); put32(expected + 0x78, dataaddr);
        phase = 1;
        return 0;
    }
    FT_CHECK(kind == FTG_8E6C && phase == 1);
    for (i = 0; i < sizeof(later) / sizeof(later[0]); i++) poke(later[i], (u8)(0xA0 + i));
    put16(expected + 0x16, (u16)retval); put32(expected + 0x20, (u32)retval << 16);
    put16(expected + 0x360, 0xA); put16(expected + 0x44, 0x80);
    put16(expected + 0x6E, 0); put16(expected + 0xB0, 0); put16(expected + 0xB2, 0);
    put32(expected + 0x10, 0); put16(expected + 0x362, 0); put16(expected + 0x364, 0); expected[0x74] = 0;
    put32(expected + 0x348, 0); put32(expected + 0x34C, 0); put16(expected + 0x46, 0); put16(expected + 0x48, 0);
    put32(expected + 0x350, 0); put32(expected + 0x354, 0x80); expected[9] = 0; expected[0xC] = 0;
    phase = 2;
    return retval;
}
/* Shared by the family: fn is the copy under test, addr its +0x78 address. */
void functest_st03_func_8010BA38_case(void (*fn)(unsigned char *), unsigned addr) {
    static const s32 rets[] = {0, 1, -1, 0x7FFF, -0x8000, 0x12345678, (s32)(1u << 31 | 0xABCDu)};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned flag, j, i, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call; dataaddr = addr;
    for (flag = 0; flag < 256; flag += 3) for (j = 0; j < 7; j++) {
        unsigned seed = flag + j * 13;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + seed);
        expected[0] = (u8)flag;
        memcpy(ps1ram + REC, expected, WIN);
        put16(expected + 0x54, 0); put16(expected + 0x58, 0); put16(expected + 0x64, 0x40); expected[0] |= 2;
        retval = rets[j]; phase = 0;
        fn(ps1ram + REC);
        FT_CHECK(phase == 2 && memcmp(ps1ram + REC, expected, WIN) == 0);
        cases++;
    }
    FT_CHECK(cases == 86 * 7);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
void functest_st03_func_8010BA38(void) {
    functest_st03_func_8010BA38_case(st03__func_8010BA38, (PS1_KSEG0_BASE | 0x1170D4u));
    functest_st03_func_8010BA38_case(st0a__func_80107700, (PS1_KSEG0_BASE | 0x116138u));
}
