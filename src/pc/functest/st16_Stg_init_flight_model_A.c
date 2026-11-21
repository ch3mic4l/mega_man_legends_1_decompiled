/* DATA-OK: synthetic record bytes, no game data.
 * The st16 116 B pair func_8010163C / func_8010211C (same asm but the callee,
 * Stg_select_flight_model_A_clip / Stg_select_flight_model_B_clip): f08 read first; words 0x02000200 at +0x158 and 0x200 at
 * +0x15C, halfword 0x4210 at +0x15E, f58/f54/f56 = 0, f78 = 0, f00 |= 3 and f08 = old + 1,
 * all before the one call (rec); f58 = 0xB4 after it. Every f08 value and f00 low bits;
 * whole record image at the call and at the return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st16__Stg_init_flight_model_A(u8 *);
void st16__Stg_init_flight_model_B(u8 *);
#define REC 0x140000u
#define WIN 0x200u
static u8 expected[WIN];
static unsigned calls;
static int wantkind;
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static long long call(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    FT_CHECK(kind == wantkind && calls == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC);
    FT_CHECK(memcmp(ps1ram + REC, expected, WIN) == 0);
    /* scribbles f08 and f58: f08 must not be stored again, f58 must be stored after */
    expected[8] = ps1ram[REC + 8] = 0xc3;
    ps1ram[REC + 0x58] = 0x11; ps1ram[REC + 0x59] = 0x22;
    put16(expected + 0x58, 0xB4);
    calls++;
    return 0;
}
static void exercise(void (*fn)(u8 *), int kind, unsigned f08, unsigned seed) {
    for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + seed);
    expected[8] = (u8)f08;
    memcpy(ps1ram + REC, expected, WIN);
    put32(expected + 0x158, 0x02000200);
    put32(expected + 0x15c, 0x200);
    put16(expected + 0x15e, 0x4210);
    put16(expected + 0x58, 0); put16(expected + 0x54, 0); put16(expected + 0x56, 0);
    put32(expected + 0x78, 0);
    expected[0] |= 3;
    expected[8] = (u8)(f08 + 1);
    calls = 0; wantkind = kind;
    fn(ps1ram + REC);
    FT_CHECK(calls == 1 && memcmp(ps1ram + REC, expected, WIN) == 0);
}
void functest_st16_Stg_init_flight_model_A(void) {
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned v, cases = 0;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (v = 0; v < 256; v++) {
        exercise(st16__Stg_init_flight_model_A, FTG_ST16_16B0, v, v * 3); cases++;
        exercise(st16__Stg_init_flight_model_B, FTG_ST16_2190, v, v * 5 + 1); cases++;
    }
    FT_CHECK(cases == 512);
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
