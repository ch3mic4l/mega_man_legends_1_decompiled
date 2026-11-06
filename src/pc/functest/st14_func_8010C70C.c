/* DATA-OK: synthetic records and descriptor tables, no game data.
 * PS1-layout: offsets below follow the asm. F9C4 -> 6478 -> 22A8;
 * verify every record store at each call, descriptor/index rereads after
 * callbacks, descriptor +F and +8 lookups, the size shift, and post-22A8 stores. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st14__func_8010C70C(StgRec *);
extern u32 D_80098844;
extern u8 D_80115C4C[];
#define REC 0x140000u
#define WIN 0x2100u
static u8 expected[WIN];
static unsigned step, seed;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    unsigned i, v;
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0);
    if (step == 0) {
        FT_CHECK(kind == FTG_F9C4 && (u8 *)(intptr_t)a == ps1ram + REC && (u8 *)(intptr_t)b == ps1ram + REC + 3 && c == 0);
        poke(0x54, 0xC7); poke(0, (u8)seed); poke(2, (u8)(seed ^ 0x80));
        put32(0x158, 0x02000200); put32(0x15C, 0x200);
        put16(0x32C, 0x5A); put32(0x330, 0); put32(0x334, 0);
    } else if (step == 1) {
        FT_CHECK(kind == FTG_6478 && (u8 *)(intptr_t)a == ps1ram + REC + 0x350 && b == expected[0x1000 + expected[2] * 16 + 0xF] && (u32)c == 0u - 0x60u);
        poke(2, (u8)(seed + 97)); poke(0x351, 0xC9); poke(0x354, 0xA9);
        put32(0x340, 0); put32(0x344, 0); put32(0x354, 0); put16(0x366, 0);
        /* The asm loads the descriptor root and f02 after this call. */
        D_80098844 = PS1_KSEG0_BASE | (REC + 0xC00);
        v = expected[0x1000 + ((expected[2] ^ 0x5A) * 16) + 8] << 4;
        put32(0x78, PS1_A(D_80115C4C));
        expected[8] = 1; expected[9] = 1; put16(0xA, 0);
        put16(0x6E, v); put16(0xB0, v); put16(0xB2, v);
    } else {
        FT_CHECK(step == 2 && kind == FTG_22A8 && (u8 *)(intptr_t)a == ps1ram + REC && b == 1 && c == 0);
        for (i = 0x158; i < 0x160; i++) poke(i, (u8)(i ^ seed));
        poke(0x44, 0x43); poke(8, 0x8B); poke(0x50, 0xA3);
        put16(0x15E, 0x4210); put16(0x44, 0x180); put16(0x48, 0); put16(0x46, 0);
        put32(0x4C, 0); put32(0x50, 0);
    }
    step++;
    return 0;
}
void functest_st14_func_8010C70C(void) {
    u8 saved[WIN];
    u32 saved_root = D_80098844;
    FtGenHook *oldhook = ft_gen_hook;
    unsigned i, n;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = call;
    for (n = 0; n < 256; n++) {
        seed = n;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + n * 17 + (i >> 3));
        for (i = 0; i < 256; i++) {
            put32(0x800 + i * 4, PS1_KSEG0_BASE | (REC + 0x1000 + i * 16));
            put32(0xC00 + i * 4, PS1_KSEG0_BASE | (REC + 0x1000 + (i ^ 0x5A) * 16));
            expected[0x1000 + i * 16 + 8] = (u8)i;
            expected[0x1000 + i * 16 + 0xF] = (u8)(i ^ 0xE3);
        }
        expected[2] = (u8)n;
        D_80098844 = PS1_KSEG0_BASE | (REC + 0x800);
        memcpy(ps1ram + REC, expected, WIN);
        expected[0xF] = 1; put16(0x54, 0); put16(0x58, 0); put32(0x64, 0); expected[0] |= 2; step = 0;
        st14__func_8010C70C((StgRec *)(ps1ram + REC));
        FT_CHECK(step == 3 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = oldhook; D_80098844 = saved_root;
    memcpy(ps1ram + REC, saved, WIN);
}
