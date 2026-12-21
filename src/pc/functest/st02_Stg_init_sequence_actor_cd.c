/* DATA-OK: synthetic record bytes, no game data.
 * st02 Stg_init_sequence_actor_cd (132 B): Table_lookup_entry_stage(rec, 0) first (the asm's a2 = 0 is ignored by
 * the callee; the PC build calls it through the stage_entry_register hook), then word
 * 0x42100200 at +0x15C, bytes 0xFF at +0x147 and +0x143, word 0x02000200 at +0x158, the
 * trigger cursors St02_sequence_c_trigger_cursor = 0x80107868 and St02_sequence_d_trigger_cursor = 0x801078D0 and f08 reloaded
 * after the call and stored + 1 as a byte. Every f08 value; whole record image and both
 * cursors (still junk) at the call, everything at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st02__Stg_init_sequence_actor_cd(StgRec *);
#define REC 0x140000u
#define WIN 0x200u
#define CUR0 0x10A620u
#define CUR1 0x10A624u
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
    ps1ram[REC + 0x143] = 0x12;
    ps1ram[REC + 0x147] = 0x34;
    ps1ram[REC + 0x15a] = 0x56;
    ps1ram[REC + 0x15d] = 0x78;
    put32(expected + 0x158, 0x02000200);
    put32(expected + 0x15c, 0x42100200);
    expected[0x143] = 0xff;
    expected[0x147] = 0xff;
    expected[8] = (u8)(after + 1);
    calls++;
    return 0;
}
static void exercise(unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 61 + seed);
    expected[8] = (u8)(f08 ^ 0x69);
    memcpy(ps1ram + REC, expected, WIN);
    junk0 = 0x11220000u + seed; junk1 = 0x33440000u + f08;
    put32(ps1ram + CUR0, junk0); put32(ps1ram + CUR1, junk1);
    calls = 0; after = f08;
    st02__Stg_init_sequence_actor_cd((StgRec *)(ps1ram + REC));
    FT_CHECK(calls == 1 && memcmp(ps1ram + REC, expected, WIN) == 0);
    FT_CHECK(get32(ps1ram + CUR0) == (PS1_KSEG0_BASE | 0x107868u));
    FT_CHECK(get32(ps1ram + CUR1) == (PS1_KSEG0_BASE | 0x1078D0u));
}
void functest_st02_Stg_init_sequence_actor_cd(void) {
    u8 saved[WIN];
    u32 c0 = get32(ps1ram + CUR0), c1 = get32(ps1ram + CUR1);
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) { exercise(v, v * 13); cases++; }
    FT_CHECK(cases == 256);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
    put32(ps1ram + CUR0, c0); put32(ps1ram + CUR1, c1);
}
