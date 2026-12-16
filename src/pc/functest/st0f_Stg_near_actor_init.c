/* DATA-OK: synthetic bytes, no game data. PS1-layout: asm record offsets.
 * Every kind and flag byte, both f03 branches. F9C4 receives &f03 only for nonzero f03; then all initialization stores
 * precede 22A8(rec, 0, 0), followed by near_actor_step(rec). Compare full images
 * at each boundary, including preservation of callback writes. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st0f__Stg_near_actor_init(StgRec *);
extern u8 St0f_near_actor_reach_box[];
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned step, seed, flags_byte;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    u32 pair, size;
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0 && (u8 *)(intptr_t)a == ps1ram + REC);
    if (step == 0) {
        FT_CHECK(kind == FTG_F9C4 && c == 0);
        FT_CHECK(expected[3] ? (u8 *)(intptr_t)b == ps1ram + REC + 3 : b == 0);
        poke(3, (u8)(seed ^ 0xA7)); poke(0, (u8)(seed ^ 0xC3));
        poke(2, (u8)seed); poke(0xD, (u8)flags_byte);
        poke(0x14, (u8)(seed ^ 0x83)); poke(0x56, (u8)(seed ^ 0x91));
        if (seed == 0x26) { pair = 0x01D701D7; size = 0x1D7; }
        else if (seed == 0x24 || seed == 0x30 || seed == 0x42 || seed == 0x53 || seed == 0x5C || seed == 0x44) {
            pair = 0x021A021A; size = 0x21A;
        } else if (seed == 0x5E) { pair = 0x020001C0; size = 0x180; }
        else { pair = 0x02000200; size = 0x200; }
        put32(0x158, pair); put32(0x15C, size); put16(0x15E, 0x4210);
        put16(0x348, 2); put16(0x350, 0);
        put16(0x368, (flags_byte & 0x10) ? 0x2710 : 0x1388);
        memcpy(expected + 0x354, expected + 0x14, 8);
        memcpy(expected + 0x352, expected + 0x56, 2);
        put32(0x10, PS1_A(St0f_near_actor_reach_box));
        put16(0x54, 0); put16(0x58, 0); put16(0x44, 0); put16(0x48, 0);
        put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0); put32(0x78, 0);
        expected[8] = 1; expected[0xA] = 0; expected[0xB] = 0; expected[9] = flags_byte & 7;
    } else if (step == 1) {
        FT_CHECK(kind == FTG_22A8 && b == 0 && c == 0);
        poke(8, 0xD4); poke(0xAC, 0xD5); poke(0x15E, 0xD6); poke(0x349, 0xD7);
    } else {
        FT_CHECK(step == 2 && kind == FTG_ST0F_NEARSTEP && b == 0 && c == 0);
        poke(9, 0xE8); poke(0x10, 0xE9);
    }
    step++;
    return 0;
}
void functest_st0f_Stg_near_actor_init(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned i, n, f, nonzero;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = call;
    for (n = 0; n < 256; n++) for (f = 0; f < 256; f++) for (nonzero = 0; nonzero < 2; nonzero++) {
        seed = n; flags_byte = f;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + n * 17 + (i >> 3));
        expected[3] = nonzero ? (u8)(n | 1) : 0; expected[2] = (u8)(n ^ 0x80); expected[0xD] = (u8)(f ^ 0x17);
        memcpy(ps1ram + REC, expected, WIN); expected[0] |= 2; step = 0;
        st0f__Stg_near_actor_init((StgRec *)(ps1ram + REC));
        FT_CHECK(step == 3 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = oldhook; memcpy(ps1ram + REC, saved, WIN);
}
