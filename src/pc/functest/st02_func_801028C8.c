/* DATA-OK: synthetic record bytes, no game data.
 * st02 func_801028C8 (76 B init step, no call before its tail): f08 read first, halfwords
 * +0x58, +0x54, +0x56 cleared, words 0x02000200 at +0x158 and 0x42100200 at +0x15C,
 * f08 + 1 stored as a byte, then the tail call func_80102914(rec) last with the record
 * complete. Every f08 value (wrap at 0xFF); the whole record image is compared at the
 * call and at the return (the callee's scribbles must survive: no store after it). */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st02__func_801028C8(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned calls;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_ST02_2914 && calls == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    /* the tail handler rewrites the fields: nothing may be stored after it */
    expected[8] = ps1ram[REC + 8] = 0xa5;
    expected[0x54] = ps1ram[REC + 0x54] = 0x11;
    expected[0x15c] = ps1ram[REC + 0x15c] = 0x22;
    calls++;
    return 0;
}
static void exercise(unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 29 + seed);
    memcpy(ps1ram + REC, expected, WIN);
    /* f08 goes straight into the record: gcc 13.4 -O2 drops a store to expected[8]
     * made before the inlined memcpy (the farm's 24.04 compiler failed this test) */
    ps1ram[REC + 8] = (u8)f08;
    memset(expected + 0x54, 0, 6);
    put32(expected + 0x158, 0x02000200);
    put32(expected + 0x15c, 0x42100200);
    expected[8] = (u8)(f08 + 1);
    calls = 0;
    st02__func_801028C8((StgRec *)(ps1ram + REC));
    FT_CHECK(calls == 1 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st02_func_801028C8(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) { exercise(v, v * 3); cases++; }
    FT_CHECK(cases == 256);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
