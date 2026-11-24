/* DATA-OK: synthetic PS1 records only. Asm clears 4F4 before B414, tests
 * the 0xF00 mask and byte 74, compares the full height with a signed halfword,
 * then selects equal-height storage, restore (byte75=0), or no restore.
 * Hooks alter branch operands and source blocks to prove the post-call reloads. */
#include "ftcov.h"
#include "ovl/stgrec.h"
void __real_st13__Stg_actor_chaser_check_wall_and_ground(StgRec *);
void __real_st1a__Stg_actor_chaser_check_wall_and_ground(StgRec *);
#define REC 0x140010u
#define START (REC - 16u)
#define WIN 0x600u
static u8 expected[WIN];
static unsigned step, case_id;
static u32 probe;
static u8 flag74, flag75;
static s32 height;
static u16 stored_height;
static void put32(unsigned o, u32 v) { ftc_put32(expected, 16 + o, v); }
static void effect32(unsigned o, u32 v) {
    put32(o, v); ftc_put32(ps1ram + REC, o, v);
}
static void effect8(unsigned o, u8 v) { expected[16 + o] = ps1ram[REC + o] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(expected, ps1ram + START, WIN) == 0);
    FT_CHECK(a == ftc_p(REC) && b == 0 && c == 0);
    if (step == 0) {
        FT_CHECK(kind == FTG_B414);
        effect32(0x4F4, ((1u << 31) | 0xA0u) | (case_id << 8));
        effect8(0x74, flag74);
        if (probe & 0xF00) put32(0x4F4, ftc_get32(expected, 16 + 0x4F4) | 1);
    } else {
        unsigned i;
        FT_CHECK(step == 1 && kind == FTG_8E6C && flag74 == 0);
        for (i = 0x2C; i < 0x44; i++) effect8(i, (u8)(case_id * 3 + i));
        ftc_put16(expected, 16 + 0x2E, stored_height);
        ftc_put16(ps1ram + REC, 0x2E, stored_height);
        effect8(0x75, flag75); effect32(0x4F4, 0xA5000000u | (case_id << 8));
        if (height == ftc_s16(stored_height)) {
            ftc_put16(expected, 16 + 0x16, (u32)height);
            put32(0x38, (u32)height << 16);
        } else if (flag75 == 0) {
            memcpy(expected + 16 + 0x14, expected + 16 + 0x2C, 8);
            memcpy(expected + 16 + 0x1C, expected + 16 + 0x34, 16);
            put32(0x4F4, ftc_get32(expected, 16 + 0x4F4) | 4);
        }
        put32(0x4F4, ftc_get32(expected, 16 + 0x4F4) | 2);
    }
    step++;
    return kind == FTG_B414 ? probe : (u32)height;
}
static void run_case(void (*run)(StgRec *)) {
    static const u32 masks[] = {0, 0xF0, 0x100, 0x200, 0x400, 0x800, 0xF00, 0xFFFFF0FF};
    static const u8 flags[] = {0, 1, 0x80, 0xFF};
    static const u32 heights[] = {0, 0x7FFF, 0x8000, 0xFFFF, 0xFFFF8000, 0xFFFFFFFF, 0x10000};
    static const u16 stored[] = {0, 0x7FFF, 0x8000, 0xFFFF};
    unsigned p, a, b, h, s;
    for (p = 0; p < 8; p++) for (a = 0; a < 4; a++) for (b = 0; b < 4; b++)
    for (h = 0; h < 7; h++) for (s = 0; s < 4; s++) {
        probe = masks[p]; flag74 = flags[a]; flag75 = flags[b];
        height = (s32)heights[h]; stored_height = stored[s];
        ftc_fill(expected, WIN, case_id++); memcpy(ps1ram + START, expected, WIN);
        put32(0x4F4, 0); step = 0; run((StgRec *)(ps1ram + REC));
        FT_CHECK(step == (flag74 == 0 ? 2u : 1u));
        FT_CHECK(memcmp(expected, ps1ram + START, WIN) == 0);
    }
}
static void run_fixture(void (*run)(StgRec *)) {
    u8 saved[WIN]; FtGenHook *saved_hook = ft_gen_hook;
    memcpy(saved, ps1ram + START, WIN); ft_gen_hook = call; case_id = 0;
    run_case(run);
    ft_gen_hook = saved_hook; memcpy(ps1ram + START, saved, WIN);
}

void functest_st13_Stg_actor_chaser_check_wall_and_ground(void) {
    run_fixture(__real_st13__Stg_actor_chaser_check_wall_and_ground);
}

void functest_st1a_Stg_actor_chaser_check_wall_and_ground(void) {
    run_fixture(__real_st1a__Stg_actor_chaser_check_wall_and_ground);
}
