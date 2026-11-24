/* DATA-OK: synthetic record bytes and return values, no game data.
 * st03 St03_init_forest_dialog_partner (asm). +0x64 = 0x80, f00 |= 2, F9C4(r, r + 3); words
 * +0x158 = 0x02000200, +0x15C = 0x200, halfword +0x15E = 0x4210, word +0x78 = 0;
 * v = 8E6C(r); halfword +0x16 = v, word +0x20 = v << 16, +0x6E/+0xB0/+0xB2 = 0;
 * 22A8(r, 0, 0); f09 = 0 after it. Complete images at every call. */
#include "functest.h"
#include "memmap.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__St03_init_forest_dialog_partner(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned phase;
static s32 retval;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0 && (u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    if (kind == FTG_F9C4) {
        FT_CHECK(phase == 0 && (u8 *)(intptr_t)b == ps1ram + REC + 3);
        poke(0x158, 0x11); poke(0x15F, 0x22); poke(0x7A, 0x33); poke(0x16, 0x44); poke(0x6F, 0x55); poke(0x21, 0x66);
        put32(expected + 0x158, 0x02000200); put32(expected + 0x15C, 0x200);
        put16(expected + 0x15E, 0x4210); put32(expected + 0x78, 0);
        phase = 1;
        return 0;
    }
    if (kind == FTG_8E6C) {
        FT_CHECK(phase == 1 && b == 0);
        poke(0x17, 0x77); poke(0x23, 0x88); poke(0xB1, 0x99); poke(9, 0xAA);
        put16(expected + 0x16, (u16)retval); put32(expected + 0x20, (u32)retval << 16);
        put16(expected + 0x6E, 0); put16(expected + 0xB0, 0); put16(expected + 0xB2, 0);
        phase = 2;
        return retval;
    }
    FT_CHECK(kind == FTG_22A8 && phase == 2 && b == 0);
    poke(9, 0xBB); poke(0x16, 0xCC); poke(0x6E, 0xDD); poke(0x78, 0xEE);
    expected[9] = 0;
    phase = 3;
    return 0;
}
static void exercise(unsigned flag, s32 ret, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 41 + seed);
    expected[0] = (u8)flag;
    memcpy(ps1ram + REC, expected, WIN);
    put16(expected + 0x64, 0x80); expected[0] |= 2;
    retval = ret; phase = 0;
    st03__St03_init_forest_dialog_partner((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 3 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st03_St03_init_forest_dialog_partner(void) {
    static const s32 rets[] = {0, 1, -1, 0x7FFF, -0x8000, 0x12345678, (s32)(1u << 31 | 0xABCDu)};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned flag, j, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (flag = 0; flag < 256; flag += 3) for (j = 0; j < 7; j++) { exercise(flag, rets[j], flag + j * 13); cases++; }
    FT_CHECK(cases == 86 * 7);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
