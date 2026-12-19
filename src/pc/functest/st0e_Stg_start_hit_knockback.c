/* DATA-OK: synthetic bearing returns and patterned actor guards. Asm 6380:
 * state/mask gates, high-half heading adjustment, movement call, final acceleration.
 * Snapshots compare all stores at both calls, including the cleared +108 halfword. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>
void st0e__Stg_start_hit_knockback(StgRec *);
#define REC 0x140000u
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static s32 facing;
static u16 post_velocity,post_acceleration;
static void half(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static s32 bearing(void *p, u8 *sub, s16 angle, s32 flag) {
    s16 old; memcpy(&old, expected + 0x56, 2);
    FT_CHECK(p == ps1ram + REC + 0x14 && sub == ps1ram + REC + 0x100);
    FT_CHECK(angle == old && flag == 0 && calls++ == 0);
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    return facing;
}
static void move(u8 *p, s32 a, s32 b, s32 c) {
    s16 z; memcpy(&z, expected + 0x48, 2);
    half(0x56, (facing & 0xFFFF0000u) ? ((u32)facing + 0x800) & 0xFFF : (u16)facing);
    half(0x44, 0x80); half(0x46, (u16)-0x300); half(0x4E, 0x80);
    half(0xD4, 8); expected[0x74] = 1;
    FT_CHECK(p == ps1ram + REC && a == 0x80 && b == -0x300 && c == z && calls++ == 1);
    FT_CHECK(memcmp(p, expected, sizeof(expected)) == 0);
    /* The final halfword addition must read values after the movement call. */
    half(0x46, post_velocity); half(0x4E, post_acceleration);
    memcpy(p, expected, sizeof(expected));
}
void functest_st0e_Stg_start_hit_knockback(void) {
    static const u16 updates[][2]={{0xFD00,0x80},{0xFFF0,0x30},{0x7FFF,1},{0x8000,0x8000},{0xFFFF,1},{0x8000,0xFFFF},{0x1234,0x4321},{0xFFFF,0xFFFF}};
    static const u8 states[] = {0, 5, 6, 7, 255};
    static const u32 masks[] = {0, 0x07FFFFFF, 0x08000000, 0x10000000, 0x20000000, (1u << 31), 0xFFFFFFFF};
    static const s32 returns[] = {0, 0xFFF, 0x8000, 0xFFFF, 0x10000, 0x10800, -1, -32768};
    u8 saved[sizeof(expected)]; unsigned s, m, r, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_hook_Bearing_turn_quadrant = bearing; ft_hook_Actor_move_by_heading = move;
    for (s = 0; s < 5; s++) for (m = 0; m < 7; m++) for (r = 0; r < 8; r++) {
        int active = states[s] != 6 && (masks[m] & 0x38000000);
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + s + m + r);
        expected[9] = states[s]; memcpy(expected + 0xF8, &masks[m], 4);
        memcpy(ps1ram + REC, expected, sizeof(expected));
        if (active) half(0x108, 0);
        calls = 0; facing = returns[r];
        post_velocity=updates[(s+m+r)%8][0];post_acceleration=updates[(s+m+r)%8][1];
        st0e__Stg_start_hit_knockback((StgRec *)(ps1ram + REC));
        if (active) { expected[9] = 6; expected[0xA] = 0; half(0x46, (u16)(post_velocity+post_acceleration)); }
        FT_CHECK(calls == (active ? 2u : 0u));
        FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    }
    ft_hook_Bearing_turn_quadrant = NULL; ft_hook_Actor_move_by_heading = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
