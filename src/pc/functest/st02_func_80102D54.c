/* DATA-OK: synthetic record bytes, no game data.
 * st02 func_80102D54 (136 B): func_8002F9C4(rec, 0), func_800322A8(rec, 0x10, 0), then
 * words 0x42100200 at +0x15C and 0x02000200 at +0x158, the two trigger cursors
 * D_8010A608 = 0x80107644 and D_8010A60C = 0x80107688, halfword 0x800 at +0x56 and f08
 * reloaded after the calls and stored + 1 as a byte. Every f08 value; whole record image
 * and both cursors (still junk) at each call, everything at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st02__func_80102D54(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
#define CUR0 0x10A608u
#define CUR1 0x10A60Cu
static u8 expected[WIN];
static unsigned phase, after;
static u32 junk0, junk1;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(get32(ps1ram + CUR0) == junk0 && get32(ps1ram + CUR1) == junk1);
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0);
        /* scribbles every later-stored field: the stores must follow both calls */
        expected[8] = ps1ram[REC + 8] = 0x3c;
        expected[0x56] = ps1ram[REC + 0x56] = 0x01;
        expected[0x159] = ps1ram[REC + 0x159] = 0x02;
        expected[0x15e] = ps1ram[REC + 0x15e] = 0x03;
    } else {
        FT_CHECK(kind == FTG_22A8 && b == 0x10 && phase == 1);
        ps1ram[REC + 8] = (u8)after;
        ps1ram[REC + 0x57] = 0x7e;
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15c, 0x42100200);
        expected[0x56] = 0x00; expected[0x57] = 0x08;
        expected[8] = (u8)(after + 1);
    }
    phase++;
    return 0;
}
static void exercise(unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 23 + seed);
    expected[8] = (u8)(f08 ^ 0x96);
    memcpy(ps1ram + REC, expected, WIN);
    junk0 = 0x13570000u + f08; junk1 = 0x24680000u + seed;
    put32(ps1ram + CUR0, junk0); put32(ps1ram + CUR1, junk1);
    phase = 0; after = f08;
    st02__func_80102D54((StgRec *)(ps1ram + REC));
    FT_CHECK(phase == 2 && memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(get32(ps1ram + CUR0) == (PS1_KSEG0_BASE | 0x107644u));
    FT_CHECK(get32(ps1ram + CUR1) == (PS1_KSEG0_BASE | 0x107688u));
}
void functest_st02_func_80102D54(void) {
    u8 saved[WIN];
    u32 c0 = get32(ps1ram + CUR0), c1 = get32(ps1ram + CUR1);
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) { exercise(v, v * 11); cases++; }
    FT_CHECK(cases == 256);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
    put32(ps1ram + CUR0, c0); put32(ps1ram + CUR1, c1);
}
