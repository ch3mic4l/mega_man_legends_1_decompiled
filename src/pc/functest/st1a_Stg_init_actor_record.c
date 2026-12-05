/* DATA-OK: synthetic RAM and descriptors. Assembly model checks the low
 * nibble saved before registration, reloaded high-nibble mode, both table
 * lookups, four ordered calls, all init stores and the final yaw mask. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st1a__Stg_init_actor_record(u8 *);
extern u8 St1a_actor_record_ground_probe_vector[];
#define BASE 0x140000u
#define SIZE 0x400u
#define PT 0x180000u
#define DB 0x190000u
static u8 expected[SIZE];
static unsigned step, seed, kind, index_after;
static s32 collision;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[BASE + off] = v; }
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    if (step == 0) {
        FT_CHECK(id == FTG_F9C4 && (u8 *)(intptr_t)a == ps1ram + BASE && (u8 *)(intptr_t)b == ps1ram + BASE + 15 && c == 0);
        poke(3, (u8)kind); poke(0x15F, 0xCD);
        put32(0x158, 0x02000200); put32(0x15C, 0x200); put32(0x350, 0); put32(0x354, 0);
        expected[0x3B4] = (kind & 0xF0) == 0 ? 0x28 : 8;
        put16(0x3AE, 0); put16(0x1D8, 0);
        expected[0x73] = ps1ram[DB + expected[2] * 16 + 10];
    } else if (step == 1) {
        unsigned hp;
        FT_CHECK(id == FTG_6478 && (u8 *)(intptr_t)a == ps1ram + BASE + 0x360 && b == 7 && (u32)c == (u32)-0x60);
        poke(2, (u8)index_after); poke(0xAC, 0xA9); poke(0x15E, 0xB7);
        hp = ps1ram[DB + index_after * 16 + 8] * 32;
        expected[0xAC] = expected[0xAD] = expected[9] = expected[0x74] = 0; expected[8] = 1;
        put16(0x15E, 0x4210); put32(0x78, PS1_A(St1a_actor_record_ground_probe_vector)); put16(0x44, 0x140);
        put16(0x6E, (u16)hp); put16(0xB0, (u16)hp); put16(0xB2, (u16)hp);
    } else {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
        FT_CHECK(id == (step == 2 ? FTG_22A8 : FTG_B414) && step < 4);
        if (step == 3) {
            poke(0x56, (u8)(seed * 73)); poke(0x57, (u8)(seed * 59));
            put32(0x3A8, (u32)collision); put16(0x3AC, (u16)((get16(0x56) + 0x800) & 0xFFF));
        }
    }
    step++;
    return collision;
}
void functest_st1a_Stg_init_actor_record(void) {
    static const s32 hits[] = {0, 1, -1, 0x12345678};
    u8 saved[SIZE], tables[0x1400], globals[4]; FtGenHook *old = ft_gen_hook;
    unsigned k, h, i, j;
    memcpy(saved, ps1ram + BASE, SIZE); memcpy(tables, ps1ram + PT, 0x400); memcpy(tables + 0x400, ps1ram + DB, 0x1000);
    memcpy(globals, ps1ram + 0x98844, 4); ft_gen_hook = hook;
    for (i = 0; i < 256; i++) { u32 addr = PS1_A(ps1ram + DB + i * 16); memcpy(ps1ram + PT + i * 4, &addr, 4);
        for (j = 0; j < 16; j++) ps1ram[DB + i * 16 + j] = (u8)(i * 37 + j * 19); }
    { u32 addr = PS1_A(ps1ram + PT); memcpy(ps1ram + 0x98844, &addr, 4); }
    for (k = 0; k < 256; k++) for (h = 0; h < 4; h++) {
        kind = k ^ 0xFF; seed = k + h; index_after = (k * 73 + h) & 255; collision = hits[h];
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        expected[3] = (u8)k; expected[2] = (u8)(index_after ^ 0xFF);
        memcpy(ps1ram + BASE, expected, SIZE);
        put16(0x54, 0); put16(0x58, 0); expected[0] |= 2; expected[0xF] = (u8)(k & 15); step = 0;
        st1a__Stg_init_actor_record(ps1ram + BASE);
        FT_CHECK(step == 4 && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, SIZE); memcpy(ps1ram + PT, tables, 0x400); memcpy(ps1ram + DB, tables + 0x400, 0x1000);
    memcpy(ps1ram + 0x98844, globals, 4);
    FT_CHECK(memcmp(ps1ram + BASE, saved, SIZE) == 0);
    FT_CHECK(memcmp(ps1ram + PT, tables, 0x400) == 0);
    FT_CHECK(memcmp(ps1ram + DB, tables + 0x400, 0x1000) == 0);
    FT_CHECK(memcmp(ps1ram + 0x98844, globals, 4) == 0 && ft_gen_hook == old);
}
