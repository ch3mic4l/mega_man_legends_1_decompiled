/* DATA-OK: synthetic record bytes, no game data.
 * st0a Stg_step_woods_turning_actor (asm). 8 bytes +0x14 -> +0x2C, 16 bytes +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C, fAD = fAC; by f08:
 * 0: f00 |= 0x42, F9C4(r, NULL), then (f08 reread) word +0x158 = 0x02800280, word +0x15C = 0x280, halfword +0x15E = 0x4210,
 * word +0x78 = 0, fAC = 0, fAD = 0xFF, halfword +0x500 = 0, f08 + 1; 1: fAD = 0xFF; 3: if (s16)+0x500 < 0x40, pos.x -= 4,
 * word +0x1C = pos.x << 16, f56 += 0x20, then +0x500 += 1 (every pass); others nothing. Last (fAC/fAD reread):
 * fAC != fAD -> 22A8(r, fAC, 0), else 2488(r). Complete images at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st0a__Stg_step_woods_turning_actor(ObjHdr *);
#define REC 0x140000u
#define WIN 0x510u
static u8 expected[WIN];
static unsigned phase;
static u8 reread;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 get16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
static void tail(void) {
    phase = expected[0xAC] != expected[0xAD] ? 2 : 3;
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && (u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    if (kind == FTG_F9C4) {
        unsigned i;
        FT_CHECK(phase == 1 && b == 0);
        poke(8, reread);
        for (i = 0x158; i < 0x160; i++) poke(i, (u8)(ps1ram[REC + i] ^ 0xC3));
        for (i = 0x78; i < 0x7C; i++) poke(i, (u8)(i + 0x21));
        poke(0xAC, 0x9A); poke(0xAD, 0x11); poke(0x500, 0x37); poke(0x501, 0x48);
        put32(expected + 0x158, 0x02800280u); put32(expected + 0x15C, 0x280); put16(expected + 0x15E, 0x4210);
        put32(expected + 0x78, 0); expected[0xAC] = 0; expected[0xAD] = 0xFF; put16(expected + 0x500, 0);
        expected[8] = (u8)(reread + 1);
        tail();
        return 0;
    }
    if (kind == FTG_22A8) {
        FT_CHECK(phase == 2 && b == expected[0xAC]);
        phase = 4;
        return 0;
    }
    FT_CHECK(kind == FTG_2488 && phase == 3 && b == 0);
    phase = 4;
    return 0;
}
static void exercise(unsigned s, unsigned ac, s16 h500, u16 x, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 41 + seed * 7 + (i >> 6));
    expected[8] = (u8)s; expected[0xAC] = (u8)ac;
    put16(expected + 0x500, (u16)h500); put16(expected + 0x14, x);
    memcpy(ps1ram + REC, expected, WIN);
    reread = (u8)(seed * 3 + 0x80);
    memcpy(expected + 0x2C, expected + 0x14, 8);
    memcpy(expected + 0x34, expected + 0x1C, 16);
    memcpy(expected + 0x5C, expected + 0x54, 8);
    expected[0xAD] = expected[0xAC];
    phase = 0;
    switch (s) {
    case 0:
        expected[0] |= 0x42;
        phase = 1;
        break;
    case 1:
        expected[0xAD] = 0xFF;
        break;
    case 3:
        if ((s16)get16(expected + 0x500) < 0x40) {
            u16 nx = (u16)(get16(expected + 0x14) - 4);
            put16(expected + 0x14, nx);
            put32(expected + 0x1C, (u32)nx << 16);
            put16(expected + 0x56, (u16)(get16(expected + 0x56) + 0x20));
        }
        put16(expected + 0x500, (u16)(get16(expected + 0x500) + 1));
        break;
    }
    if (phase == 0) tail();
    st0a__Stg_step_woods_turning_actor((ObjHdr *)(ps1ram + REC));
    FT_CHECK(phase == 4 && image_ok());
}
void functest_st0a_Stg_step_woods_turning_actor(void) {
    static const u8 acs[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};
    static const s16 hs[] = {0, 0x3F, 0x40, 0x41, -1, -0x8000, 0x7FFF};
    static const u16 xs[] = {0, 3, 4, 0x8003, 0xFFFF};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned s, j, k, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (s = 0; s < 256; s++) for (j = 0; j < 6; j++) for (k = 0; k < 7; k++) {
        exercise(s, acs[j], hs[k], xs[(s + j + k) % 5], s * 42 + j * 7 + k);
        cases++;
    }
    FT_CHECK(cases == 256 * 6 * 7);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
