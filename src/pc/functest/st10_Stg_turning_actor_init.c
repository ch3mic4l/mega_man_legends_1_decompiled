/* DATA-OK: synthetic bytes and descriptor table. Assembly model of the
 * stage-select setup, kind gates and post-callee descriptor reload. All
 * record stores and ordered call arguments are checked, with RAM guards. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st10__Stg_turning_actor_init(u8 *);
extern u8 St10_turning_actor_collision_bounds[];
#define BASE 0x140000u
#define SIZE 0x400u
#define PT 0x180000u
#define DB 0x190000u
static u8 expected[SIZE];
static unsigned step, seed, kind, index_after;
static u16 stage;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[BASE + off] = v; }
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    if (step == 0) {
        FT_CHECK(id == (stage == 10 ? FTG_F9EC : FTG_F9C4));
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
        poke(3, (u8)kind); poke(0x15F, 0xCD);
        put32(0x158, 0x03000300); put32(0x15C, 0x300);
        expected[0x332] = 8; put16(0x310, 2); put16(0x312, 9); put16(0x32C, 0);
        put32(0x2F0, 0); put32(0x2F4, 0); put16(0x314, 4);
        expected[0x338] = expected[0x33B] = expected[0x33C] = expected[0x336] = expected[0x330] = expected[0x331] = 0;
        put16(0x328, 0); put16(0x32A, 0);
        if (kind == 1) put16(0x44, 0xA0);
    } else if (step == 1) {
        unsigned hp;
        FT_CHECK(id == FTG_6478 && (u8 *)(intptr_t)a == ps1ram + BASE + 0x300 && b == 11 && (u32)c == (u32)-0x60);
        poke(2, (u8)index_after); poke(0xAC, 0xA9); poke(0x15E, 0xB7);
        hp = ps1ram[DB + index_after * 16 + 8] * 16;
        expected[0xAC] = expected[0xAD] = expected[9] = expected[0x74] = 0; expected[8] = 1;
        put16(0x15E, 0x4210); put32(0x78, PS1_A(St10_turning_actor_collision_bounds));
        put16(0x6E, (u16)hp); put16(0xB0, (u16)hp); put16(0xB2, (u16)hp);
    } else {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
        FT_CHECK(id == (step == 2 ? FTG_2304 : FTG_346C) && step < 4);
        poke(0x03, (u8)(seed + step));
    }
    step++;
    return 0;
}
void functest_st10_Stg_turning_actor_init(void) {
    static const u16 stages[] = {0, 9, 10, 11, 0x100A, 0xFFFF};
    u8 saved[SIZE], tables[0x1400], globals[4], oldstage[2];
    FtGenHook *old = ft_gen_hook, *oldf9ec = ft_hook_st06_Stg_step_actor_motion_snapshot;
    unsigned s, k, i, j;
    memcpy(saved, ps1ram + BASE, SIZE); memcpy(tables, ps1ram + PT, 0x400); memcpy(tables + 0x400, ps1ram + DB, 0x1000);
    memcpy(globals, ps1ram + 0x98844, 4); memcpy(oldstage, ps1ram + 0xC1B60, 2);
    ft_gen_hook = hook; ft_hook_st06_Stg_step_actor_motion_snapshot = hook;
    for (i = 0; i < 256; i++) { u32 addr = PS1_A(ps1ram + DB + i * 16); memcpy(ps1ram + PT + i * 4, &addr, 4);
        for (j = 0; j < 16; j++) ps1ram[DB + i * 16 + j] = (u8)(i * 37 + j * 19); }
    { u32 addr = PS1_A(ps1ram + PT); memcpy(ps1ram + 0x98844, &addr, 4); }
    for (s = 0; s < 6; s++) for (k = 0; k < 256; k++) {
        stage = stages[s]; kind = k; seed = s + k; index_after = (k * 73 + s) & 255;
        memcpy(ps1ram + 0xC1B60, &stage, 2);
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        expected[3] = (u8)~k; expected[2] = (u8)(index_after ^ 0xFF);
        memcpy(ps1ram + BASE, expected, SIZE);
        put16(0x54, 0); put16(0x58, 0); expected[0] |= 2; step = 0;
        st10__Stg_turning_actor_init(ps1ram + BASE);
        FT_CHECK(step == 4 && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; ft_hook_st06_Stg_step_actor_motion_snapshot = oldf9ec;
    memcpy(ps1ram + BASE, saved, SIZE); memcpy(ps1ram + PT, tables, 0x400); memcpy(ps1ram + DB, tables + 0x400, 0x1000);
    memcpy(ps1ram + 0x98844, globals, 4); memcpy(ps1ram + 0xC1B60, oldstage, 2);
}
