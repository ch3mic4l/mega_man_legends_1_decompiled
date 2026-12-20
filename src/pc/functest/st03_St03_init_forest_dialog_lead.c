/* DATA-OK: synthetic record bytes, no game data.
 * st03 St03_init_forest_dialog_lead (asm). halfword +0x64 = 0x40, f00 |= 2; F9C4(r, r + 3); words +0x158 = 0x021A021A,
 * +0x15C = 0x21A, halfword +0x15E = 0x4210, word +0x78 = 0; v = 8E6C(r); halfword +0x16 = v, word +0x20 = v << 16;
 * halfwords +0x6E/+0xB0/+0xB2 = 0; 22A8(r, 0, 0); then f09 = 0. Complete images at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st03__St03_init_forest_dialog_lead(StgRec *);
#define REC 0x140000u
#define WIN 0x180u
static u8 expected[WIN];
static unsigned phase;
static s32 probe;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0 && (u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    if (kind == FTG_F9C4) {
        FT_CHECK(phase == 0 && (u8 *)(intptr_t)b == ps1ram + REC + 3);
        poke(0x159, 0x91); poke(0x15D, 0x92); poke(0x15F, 0x93); poke(0x79, 0x94); poke(0x64, 0x95); poke(3, 0x96);
        put32(expected + 0x158, 0x021A021A); put32(expected + 0x15C, 0x21A); put16(expected + 0x15E, 0x4210);
        put32(expected + 0x78, 0);
        phase = 1;
        return 0;
    }
    if (kind == FTG_8E6C) {
        FT_CHECK(phase == 1 && b == 0);
        poke(0x17, 0xA1); poke(0x22, 0xA2); poke(0x6F, 0xA3); poke(0xB1, 0xA4); poke(0xB3, 0xA5); poke(9, 0xA6);
        put16(expected + 0x16, (u16)probe); put32(expected + 0x20, (u32)probe << 16);
        put16(expected + 0x6E, 0); put16(expected + 0xB0, 0); put16(expected + 0xB2, 0);
        phase = 2;
        return probe;
    }
    FT_CHECK(kind == FTG_22A8 && phase == 2 && b == 0);
    poke(9, 0xB1); poke(0x16, 0xB2); poke(0x6E, 0xB3);
    expected[9] = 0;
    phase = 3;
    return 0;
}
static void exercise(unsigned f0, s32 v, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 41 + seed * 13 + (i >> 4));
    expected[0] = (u8)f0;
    memcpy(ps1ram + REC, expected, WIN);
    put16(expected + 0x64, 0x40); expected[0] |= 2;
    probe = v; phase = 0;
    st03__St03_init_forest_dialog_lead((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 3 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st03_St03_init_forest_dialog_lead(void) {
    static const s32 vs[] = {0, 1, -1, 0x7FFF, 0x8000, 0x12345678, -0xFFFB, 0x7FFFFFFF};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    FtProbeRec *oldprobe = ft_hook_Record_height_probe;
    unsigned f0, j, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call; ft_hook_Record_height_probe = NULL;
    for (f0 = 0; f0 < 256; f0 += 3) for (j = 0; j < 8; j++) { exercise(f0, vs[j], f0 + j * 5); cases++; }
    FT_CHECK(cases == 86 * 8);
    ft_gen_hook = oldhook; ft_hook_Record_height_probe = oldprobe;
    memcpy(ps1ram + REC, saved, WIN);
}
