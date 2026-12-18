/* DATA-OK: synthetic record bytes, no game data.
 * st02 St02_init_flight_motion_object (84 B): Table_lookup_entry_stage(rec, 0) first (the asm's third argument
 * a2 = 0 is ignored by the callee; the PC build calls it through the stage_entry_register
 * hook), then words 0x02000200 at +0x158 and 0x42100200 at +0x15C and f08 reloaded after
 * the call and stored + 1 as a byte. Every f08 value; whole record image at the call
 * and at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st02__St02_init_flight_motion_object(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned calls, after;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_F9C4 && calls == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    /* the callee changes f08 (must be reloaded) and the two words (must be stored after it) */
    ps1ram[REC + 8] = (u8)after;
    ps1ram[REC + 0x158] = 0x13;
    ps1ram[REC + 0x15f] = 0x77;
    put32(expected + 0x158, 0x02000200);
    put32(expected + 0x15c, 0x42100200);
    expected[8] = (u8)(after + 1);
    calls++;
    return 0;
}
static void exercise(unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 41 + seed);
    expected[8] = (u8)(f08 ^ 0x5a);
    memcpy(ps1ram + REC, expected, WIN);
    calls = 0; after = f08;
    st02__St02_init_flight_motion_object((StgRec *)(ps1ram + REC));
    FT_CHECK(calls == 1 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st02_St02_init_flight_motion_object(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) { exercise(v, v * 7); cases++; }
    FT_CHECK(cases == 256);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
