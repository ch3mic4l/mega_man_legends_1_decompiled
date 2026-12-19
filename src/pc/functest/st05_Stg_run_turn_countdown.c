/* DATA-OK: synthetic turn/countdown records and callees, not game data. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st05__Stg_run_turn_countdown(StgRec *);
#define REC 0x1a0000u
static u8 at_call[sizeof(StgRec)];
static s32 result;
static s16 argument_angle, argument_limit;
static unsigned calls;
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static u16 get16(const u8 *p, unsigned off) { u16 v; memcpy(&v, p + off, 2); return v; }
static int signed16(unsigned v) { return v >= 32768 ? (int)v - 65536 : (int)v; }
static s32 turn(SVECTOR *a, SVECTOR *b, s16 angle, s32 limit) {
    u8 *r = ps1ram + REC;
    FT_CHECK(a == (SVECTOR *)(r + 0x14)); /* PS1-layout */
    FT_CHECK(b == (SVECTOR *)(ps1ram + 0xb51c4));
    FT_CHECK(angle == argument_angle && limit == argument_limit);
    FT_CHECK(memcmp(r, at_call, sizeof at_call) == 0);
    calls++;
    return result;
}

/* The real turn helper reads its vectors and returns a delta; it does not
 * mutate the actor. Model the asm stores with unsigned arithmetic and compare
 * the whole record, including countdown wrap and state increments. */
void functest_st05_Stg_run_turn_countdown(void) {
    static const u16 timers[] = {0, 1, 2, 32767, 32768, 65535};
    static const s32 returns[] = {-33, -1, 0, 1, 33, 0x1234001f};
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    u8 *r = ps1ram + REC;
    FtTurn *saved_hook = ft_hook_Bearing_step_yaw;
    unsigned state, ti, ri;
    memcpy(saved, r, sizeof saved);
    ft_hook_Bearing_step_yaw = turn;
    for (state = 0; state < 256; state++) for (ti = 0; ti < 6; ti++)
    for (ri = 0; ri < 6; ri++) {
        unsigned active = state == 0 || state == 1 || state == 3;
        memset(r, 0xa5, sizeof saved);
        r[0xa] = state; /* PS1-layout */
        put16(r, 0x56, 0x8000u + ri * 1023u);
        put16(r, 0x64, (u16)-17);
        put16(r, 0x36c, timers[ti]);
        put16(r, 0x372, 0xffe1u + ri);
        memcpy(expected, r, sizeof expected);
        result = returns[ri];
        if (state == 0) {
            expected[0xac] = expected[0xa] = 1;
            put16(expected, 0x64, 32);
            put16(expected, 0x36c, 40);
        }
        if (active) {
            unsigned angle = get16(expected, 0x56);
            argument_angle = state == 3 ? (int)((angle + get16(expected, 0x372)) & 4095u) : signed16(angle);
            argument_limit = signed16(get16(expected, 0x64));
            memcpy(at_call, expected, sizeof at_call);
            {
                unsigned off = state == 3 ? 0x372 : 0x56;
                unsigned remaining = (get16(expected, 0x36c) + 65535u) & 65535u;
                put16(expected, off, (get16(expected, off) + (u32)result) & 4095u);
                put16(expected, 0x36c, remaining);
                if (!remaining) expected[0xa] = (expected[0xa] + 1u) & 255u;
            }
        } else if (state == 2) {
            expected[0xac] = 0;
            expected[0xa] = 3;
            put16(expected, 0x36c, 20);
        }
        calls = 0;
        st05__Stg_run_turn_countdown((StgRec *)r);
        FT_CHECK(calls == active);
        FT_CHECK(memcmp(r, expected, sizeof expected) == 0);
    }
    ft_hook_Bearing_step_yaw = saved_hook;
    memcpy(r, saved, sizeof saved);
}
