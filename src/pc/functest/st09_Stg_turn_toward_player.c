/* DATA-OK: synthetic records and return values; offsets follow the 204-byte asm. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st09__Stg_turn_toward_player(StgRec *);

#define REC 0x1a0000u
static u8 at_call[sizeof(StgRec)];
static s32 turn_result;
static int calls, change;

static void put16(u8 *p, unsigned off, u16 value) { memcpy(p + off, &value, 2); }
static u16 get16(const u8 *p, unsigned off) { u16 v; memcpy(&v, p + off, 2); return v; }

static s32 turn(SVECTOR *a, SVECTOR *b, s16 angle, s32 limit) {
    u8 *r = ps1ram + REC;
    FT_CHECK(a == (SVECTOR *)(r + 0x14)); /* PS1-layout */
    FT_CHECK(b == (SVECTOR *)(ps1ram + 0xb51c4));
    FT_CHECK((u16)angle == get16(at_call, 0x56) && limit == 32);
    FT_CHECK(memcmp(r, at_call, sizeof at_call) == 0);
    calls++;
    if (change) {
        put16(r, 0x56, 0xfedc);
        put16(r, 0x348, 0x8200);
        r[0xa] = 233; /* PS1-layout */
        r[0xac] = 239; /* PS1-layout */
    }
    return turn_result;
}

/* The asm enters only for states 0/1, initializes state 0 before the call,
 * reloads the angle and flags afterwards, and uses a signed low-halfword
 * result for the strict distance test. Compare every record byte. */
void functest_st09_Stg_turn_toward_player(void) {
    static const s32 returns[] = {-32768, -33, -32, -31, -1, 0, 1, 31, 32, 33,
                                  32767, 0x1234001f, 0x1234ffe0};
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    unsigned state, ri;
    FtTurn *saved_hook = ft_hook_Bearing_step_yaw;
    u8 *r = ps1ram + REC;
    memcpy(saved, r, sizeof saved);
    ft_hook_Bearing_step_yaw = turn;
    for (state = 0; state < 256; state++) for (ri = 0; ri < sizeof returns / sizeof returns[0]; ri++)
    for (change = 0; change < 2; change++) {
        unsigned low = (u32)returns[ri] & 65535u;
        int delta = low >= 32768 ? (int)low - 65536 : (int)low;
        memset(r, 0xa5, sizeof saved);
        r[0xa] = state; /* PS1-layout */
        put16(r, 0x56, state * 257u);
        memcpy(expected, r, sizeof expected);
        if (state < 2) {
            if (!state) {
                expected[0xa] = expected[0xac] = 1;
                put16(expected, 0x350, 0);
            }
            memcpy(at_call, expected, sizeof at_call);
            if (change) {
                put16(expected, 0x56, 0xfedc);
                put16(expected, 0x348, 0x8200);
                expected[0xa] = 233;
                expected[0xac] = 239;
            }
            put16(expected, 0x56, (get16(expected, 0x56) + low) & 4095u);
            if (delta > -32 && delta < 32)
                put16(expected, 0x348, get16(expected, 0x348) | 1u);
        }
        calls = 0;
        turn_result = returns[ri];
        st09__Stg_turn_toward_player((StgRec *)r);
        FT_CHECK(calls == (state < 2));
        FT_CHECK(memcmp(r, expected, sizeof expected) == 0);
    }
    ft_hook_Bearing_step_yaw = saved_hook;
    memcpy(r, saved, sizeof saved);
}
