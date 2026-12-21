/* DATA-OK: synthetic record bytes, no game data.
 * Test of st16 func_80101B88 (FUNCTIONAL, src/ovl/st16/flight_actors_fx.c), modelled on the asm. f08 == 0: word 0x02000200 at +0x158,
 * word 0x200 at +0x15C, halfwords f58/f54/f56 = 0, words f78/f10 = 0, halfword 0x4210 at +0x15E, f00 |= 2; F9C4(r, 0); 22A8(r, 0, 0);
 * f08 reloaded after 22A8, f56 = 0x800, f08 = reloaded + 1. Every call: the handler St16_flight_actor_phases[f09] (f09 read after 22A8) with r,
 * then Actor_anim_tick_b(r). The handler is a native stand-in in a private R4 table (the other table slots hold a decoy); the whole record
 * window is compared at every call and at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include <stdint.h>
#include <string.h>
void st16__Stg_step_reverse_facing_flight_actor(void *);
extern u32 St16_flight_actor_phases[];
#define REC 0x140000u
#define WIN 0x200u
#define NSLOT 16u
#define HA (PS1_KSEG0_BASE + 0x11000u)
#define HB (PS1_KSEG0_BASE + 0x11040u)
#define K_HA 1000
#define K_HB 1001
static u8 expected[WIN];
static unsigned step, init, new08, new09;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static const int order_init[] = {FTG_F9C4, FTG_22A8, K_HA, FTG_2488};
static const int order_run[] = {K_HA, FTG_2488};
static long long ev(int kind, long long a, long long b, long long c) {
    const int *ord = init ? order_init : order_run;
    unsigned n = init ? 4 : 2;
    FT_CHECK(step < n && kind == ord[step]);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    if (kind == FTG_F9C4) {
        /* the callee scribbles over f56 (rewritten later), f08 and f09 (both reloaded after 22A8) */
        expected[0x56] = ps1ram[REC + 0x56] = 0x99;
        expected[8] = ps1ram[REC + 8] = 0x31;
        expected[9] = ps1ram[REC + 9] = (u8)((new09 + 3) % NSLOT);
    } else if (kind == FTG_22A8) {
        expected[8] = ps1ram[REC + 8] = (u8)new08;
        expected[9] = ps1ram[REC + 9] = (u8)new09;
        put16(expected + 0x56, 0x800);
        expected[8] = (u8)(new08 + 1);
    } else if (kind == K_HA) {
        expected[0x40] = ps1ram[REC + 0x40] = 0xA5; /* the handler's own store */
    }
    step++;
    return 0;
}
static void adapter_a(void *h) { ev(K_HA, (long long)(intptr_t)h, 0, 0); }
static void adapter_b(void *h) { ev(K_HB, (long long)(intptr_t)h, 0, 0); }
static const Ps1FnEntry r4_e[] = {{HA, (void (*)(void))adapter_a}, {HB, (void (*)(void))adapter_b}};
static const char *const r4_n[] = {"adapter_a", "adapter_b"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};
static void exercise(unsigned f08, unsigned f09, unsigned seed) {
    unsigned i, slot = init ? new09 : f09;
    for (i = 0; i < NSLOT; i++) St16_flight_actor_phases[i] = i == slot ? HA : HB;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 53 + seed);
    expected[8] = (u8)f08;
    expected[9] = (u8)f09;
    memcpy(ps1ram + REC, expected, WIN);
    if (init) {
        put32(expected + 0x158, 0x02000200);
        put32(expected + 0x15c, 0x200);
        put16(expected + 0x58, 0);
        put16(expected + 0x54, 0);
        put16(expected + 0x56, 0);
        put32(expected + 0x78, 0);
        put32(expected + 0x10, 0);
        put16(expected + 0x15e, 0x4210);
        expected[0] |= 2;
    }
    step = 0;
    st16__Stg_step_reverse_facing_flight_actor(ps1ram + REC);
    FT_CHECK(step == (init ? 4u : 2u) && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st16_Stg_step_reverse_facing_flight_actor(void) {
    u8 saved[WIN], savedt[4 * NSLOT];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    memcpy(savedt, St16_flight_actor_phases, sizeof savedt);
    ft_gen_hook = ev;
    pc_r4_install(&r4_t);
    for (v = 0; v < 256; v++) {
        init = 0; /* f08 1..255 only dispatches; f08 0 runs the set-up first */
        if (v != 0) { exercise(v, v % NSLOT, v); cases++; }
        init = 1; new08 = v; new09 = (v * 7) % NSLOT;
        exercise(0, (new09 + 5) % NSLOT, v * 3 + 1); cases++;
    }
    FT_CHECK(cases == 511);
    pc_r4_install(NULL);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
    memcpy(St16_flight_actor_phases, savedt, sizeof savedt);
}
