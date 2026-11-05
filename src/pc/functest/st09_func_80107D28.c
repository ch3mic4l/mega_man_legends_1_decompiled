/* DATA-OK: synthetic bytes, no game data. PS1-layout: asm record offsets.
 * F9C4 receives &f03 only for nonzero f03; then all initialization stores
 * precede 22A8(rec, 0x14, 0), followed by 7E54(rec). Compare full images
 * at each boundary, including preservation of callback writes. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st09__func_80107D28(StgRec *);
extern u8 D_8011DF4C[], D_8011DF58[];
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned step, seed;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    u16 flags;
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0 && (u8 *)(intptr_t)a == ps1ram + REC);
    if (step == 0) {
        FT_CHECK(kind == FTG_F9C4 && c == 0);
        FT_CHECK(expected[3] ? (u8 *)(intptr_t)b == ps1ram + REC + 3 : b == 0);
        poke(3, (u8)(seed ^ 0xA7)); poke(0, (u8)(seed ^ 0xC3));
        poke(0x348, (u8)seed); poke(0x349, (u8)(seed ^ 0x92));
        put32(0x158, 0x02000200); put32(0x15C, 0x200); put16(0x15E, 0x4210);
        put32(0x34C, 0); put32(0x350, 0); put32(0x35C, 0); put32(0x360, 0);
        memcpy(&flags, expected + 0x348, 2); put16(0x348, flags | 2);
        put16(0x37C, 0x5905); put16(0x380, 0x26A2); put16(0x37E, 0);
        put16(0x6E, 0x80); put16(0xB0, 0x80); put16(0xB2, 0x80);
        put32(0x78, PS1_A(D_8011DF4C)); put32(0x10, PS1_A(D_8011DF58));
        put16(0x44, 0); put16(0x46, 0); put16(0x48, 0);
        expected[8] = 1; expected[9] = 0; put16(0xA, 0);
    } else if (step == 1) {
        FT_CHECK(kind == FTG_22A8 && b == 0x14 && c == 0);
        poke(8, 0xD4); poke(0xAC, 0xD5); poke(0x15E, 0xD6); poke(0x349, 0xD7);
    } else {
        FT_CHECK(step == 2 && kind == FTG_ST09_7E54 && b == 0 && c == 0);
        poke(9, 0xE8); poke(0x10, 0xE9);
    }
    step++;
    return 0;
}
void functest_st09_func_80107D28(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned i, n;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = call;
    for (n = 0; n < 256; n++) {
        seed = n;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + n * 17 + (i >> 3));
        expected[3] = (u8)n;
        memcpy(ps1ram + REC, expected, WIN); expected[0] |= 2; step = 0;
        st09__func_80107D28((StgRec *)(ps1ram + REC));
        FT_CHECK(step == 3 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = oldhook; memcpy(ps1ram + REC, saved, WIN);
}
