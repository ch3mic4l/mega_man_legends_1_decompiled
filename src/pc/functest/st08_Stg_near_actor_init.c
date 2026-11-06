/* DATA-OK: synthetic bytes. PS1-layout actor and +348 group.
 * ASM: F9C4 gets NULL or +3 by incoming f03; all size classes use the
 * reloaded kind. The group copies eight position bytes and f56, sets its
 * range by f0D bit 0x10, and calls 22A8 then the overlay step. Check whole
 * images at all calls and return, including mutations by both callees. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st08__Stg_near_actor_init(StgRec *);
extern u8 D_80113868[];
#define BASE 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned calls, seed;
static u8 oldkind, selector, range;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void perturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 19 + seed * 7 + calls);
    memcpy(ps1ram + BASE, expected, WIN);
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && c == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (calls == 0) {
        u32 first, last;
        FT_CHECK(kind == FTG_F9C4 && b == (oldkind ? (long long)(intptr_t)(ps1ram + BASE + 3) : 0));
        calls++; perturb();
        expected[2] = ps1ram[BASE + 2] = selector; expected[0xD] = ps1ram[BASE + 0xD] = range;
        if (selector == 0x26) { first = 0x01D701D7; last = 0x1D7; }
        else if (selector == 0x24 || selector == 0x30 || selector == 0x42 || selector == 0x53 || selector == 0x5C || selector == 0x44) {
            first = 0x021A021A; last = 0x21A;
        } else if (selector == 0x5E) { first = 0x020001C0; last = 0x180; }
        else { first = 0x02000200; last = 0x200; }
        put32(0x158, first); put32(0x15C, last); put16(0x15E, 0x4210);
        put16(0x348, 2); put16(0x350, 0); put16(0x368, (range & 0x10) ? 10000 : 5000);
        memcpy(expected + 0x354, expected + 0x14, 8); memcpy(expected + 0x352, expected + 0x56, 2);
        put32(0x10, PS1_A(D_80113868));
        put16(0x54, 0); put16(0x58, 0); put16(0x44, 0); put16(0x48, 0);
        put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0); put32(0x78, 0);
        expected[8] = 1; expected[0xA] = 0; expected[0xB] = 0; expected[9] = range & 7;
        return 0;
    }
    if (calls == 1) { FT_CHECK(kind == FTG_22A8 && b == 0); calls++; perturb(); return 0; }
    FT_CHECK(calls == 2 && kind == FTG_ST08_NEAR_STEP && b == 0);
    calls++; perturb(); return 0;
}
void functest_st08_Stg_near_actor_init(void) {
    u8 saved[WIN]; FtGenHook *old = ft_gen_hook;
    unsigned f, r, k, i;
    memcpy(saved, ps1ram + BASE, WIN); ft_gen_hook = hook;
    for (f = 0; f < 256; f++) for (r = 0; r < 256; r++) for (k = 0; k < 2; k++) {
        seed = f + r + k; selector = (u8)f; range = (u8)r; oldkind = k ? (u8)(r | 1) : 0;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 4));
        expected[0] = (u8)r; expected[3] = oldkind; expected[2] = (u8)(f ^ 0xA5);
        memcpy(ps1ram + BASE, expected, WIN); expected[0] |= 2; calls = 0;
        st08__Stg_near_actor_init((StgRec *)(ps1ram + BASE));
        FT_CHECK(calls == 3 && memcmp(ps1ram + BASE, expected, WIN) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, WIN);
}
