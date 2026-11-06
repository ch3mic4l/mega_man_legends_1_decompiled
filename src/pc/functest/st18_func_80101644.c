/* DATA-OK: synthetic record bytes, no game data.
 * st18 func_80101644 (116 B; same asm as st15 func_80100FF0 and st1e func_8010227C /
 * func_80102A88 but the cursor targets): func_8002F9C4(rec, 0), then words 0x42100200
 * at +0x15C and 0x02000200 at +0x158, the schedule cursors Stg_vertex6_schedule_10
 * (0x801078DC) = 0x80102688 and Stg_vertex6_schedule_12 (0x801078E0) = 0x801026DC, and
 * f08 reloaded after the call and stored + 1 as a byte. Every f08 value; whole record
 * image and both cursors (still junk) at the call, everything at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st18__func_80101644(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
#define CUR0 0x1078DCu
#define CUR1 0x1078E0u
static u8 expected[WIN];
static unsigned calls, after;
static u32 junk0, junk1;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_F9C4 && calls == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(get32(ps1ram + CUR0) == junk0 && get32(ps1ram + CUR1) == junk1);
    /* scribbles every later-stored field: the stores must follow the call */
    ps1ram[REC + 8] = (u8)after;
    ps1ram[REC + 0x15a] = 0x56;
    ps1ram[REC + 0x15d] = 0x78;
    put32(expected + 0x158, 0x02000200);
    put32(expected + 0x15c, 0x42100200);
    expected[8] = (u8)(after + 1);
    calls++;
    return 0;
}
static void exercise(unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 59 + seed);
    expected[8] = (u8)(f08 ^ 0x1e);
    memcpy(ps1ram + REC, expected, WIN);
    junk0 = 0x55660000u + seed; junk1 = 0x77880000u + f08;
    put32(ps1ram + CUR0, junk0); put32(ps1ram + CUR1, junk1);
    calls = 0; after = f08;
    st18__func_80101644((StgRec *)(ps1ram + REC));
    FT_CHECK(calls == 1 && memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(get32(ps1ram + CUR0) == (PS1_KSEG0_BASE | 0x102688u));
    FT_CHECK(get32(ps1ram + CUR1) == (PS1_KSEG0_BASE | 0x1026DCu));
}
void functest_st18_func_80101644(void) {
    u8 saved[WIN];
    u32 c0 = get32(ps1ram + CUR0), c1 = get32(ps1ram + CUR1);
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) { exercise(v, v * 15); cases++; }
    FT_CHECK(cases == 256);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
    put32(ps1ram + CUR0, c0); put32(ps1ram + CUR1, c1);
}
