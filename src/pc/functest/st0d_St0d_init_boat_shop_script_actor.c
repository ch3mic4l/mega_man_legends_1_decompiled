/* DATA-OK: synthetic bytes, no game data. PS1-layout: byte offsets below model
 * the asm's record and init argument. Calls: F9C4, 3690, 36B8; the first sees
 * only f00 |= 2, the next sees all initialization stores (including the
 * 18 loop entries and the two final entry halfwords). After 36B8, f09 = 0
 * and the reread f08 increments modulo 256. Whole images checked at each call. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>

void st0d__St0d_init_boat_shop_script_actor(StgRec *, s32 *, StgInitA *);
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN];
static unsigned step, init_off, seed;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    if (step == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0);
        /* Callee writes are preserved unless the asm subsequently overwrites them. */
        poke(0, (u8)(seed ^ 0x71)); poke(0x10, 0xD3); poke(init_off, 0xA9);
        put32(0x158, 0x02000200); put32(0x15C, 0x200); put16(0x15E, 0);
        { unsigned i; for (i = 0; i < 19; i++) put16(0x186 + i * 8, 0x4210); }
        put16(0x21E, 0xC210);
        expected[0xAC] = 1; put32(0x78, 0); expected[0xAD] = 0xFF;
        put16(init_off + 2, 0); put16(init_off, 0);
    } else {
        FT_CHECK((u8 *)(intptr_t)b == ps1ram + REC + init_off);
        FT_CHECK(kind == (step == 1 ? FTG_ST0D_3690 : FTG_ST0D_36B8));
        poke(0x08, (u8)(seed + step * 53)); poke(0x09, 0xD7);
        poke(0xAC, (u8)(0x80 + step)); poke(init_off + 2, (u8)(0xE0 + step));
        if (step == 2) { expected[0x09] = 0; expected[0x08]++; }
    }
    step++;
    return 0;
}
void functest_st0d_St0d_init_boat_shop_script_actor(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned i, n, alias;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (alias = 0; alias < 2; alias++) for (n = 0; n < 256; n++) {
        seed = n; init_off = alias ? 0x4E0 : 0x580;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + n * 17 + (i >> 3));
        memcpy(ps1ram + REC, expected, WIN);
        expected[0] |= 2; step = 0;
        st0d__St0d_init_boat_shop_script_actor((StgRec *)(ps1ram + REC), (s32 *)(ps1ram + REC + 0x540), (StgInitA *)(ps1ram + REC + init_off));
        FT_CHECK(step == 3 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
