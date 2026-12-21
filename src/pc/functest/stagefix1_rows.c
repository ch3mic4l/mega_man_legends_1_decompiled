/* DATA-OK: synthetic records; byte-offset oracle derived from the two 388 B
 * assembly bodies. Calls are observed in order. These routines step a moving
 * row; they do not allocate memory. The steering double returns a signed delta. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "runtime.h"
#include <string.h>

void st11__Stg_hopper_chase_player(StgRec *);
void st0a__Stg_hopper_chase_player(StgRec *); /* the same asm as st11 Stg_hopper_chase_player (m7-retry34a) */
#define REC 0x140000u
#define SIZE 0x400u
static unsigned calls;
static s32 hit;
static s16 ground, speed;
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static s32 turn(SVECTOR *a, SVECTOR *b, s16 heading, s32 limit) {
    StgRec *r = (StgRec *)(ps1ram + REC);
    FT_CHECK(calls++ == 0);
    FT_CHECK(a == (SVECTOR *)&((PL_WORK *)Player_work)->pos);
    FT_CHECK(b == (SVECTOR *)&r->pos && heading == (s16)0x8091 && limit == 24);
    return -0x123;
}
static void move(u8 *p, s32 a, s32 b, s32 c) {
    FT_CHECK(calls++ == 1);
    FT_CHECK(p == ps1ram + REC && a == speed && b == 0 && c == 0);
    FT_CHECK(((StgRec *)p)->f56 == ((0x8091u - 0x123u) & 4095));
}
static s32 probe(u8 *p) {
    FT_CHECK(calls++ == 2 && p == ps1ram + REC);
    return hit;
}
static s32 height(u8 *p) {
    FT_CHECK(calls++ == 3 && p == ps1ram + REC);
    return ground;
}
static void run(void (*step)(StgRec *)) {
    static const u8 states[] = {0, 1, 2, 255};
    static const s16 deltas[] = {-18, -17, -16, 0, 16, 17, 18};
    static const u16 masks[] = {0, 0x100, 0x800, 0x80ff};
    static const u16 tails[] = {0, 0xfe00, 1, 0x100};
    u8 saved[SIZE], expected[SIZE];
    StgRec *r = (StgRec *)(ps1ram + REC);
    unsigned s, d, h, t, sign, i;
    memcpy(saved, r, SIZE);
    ft_hook_Bearing_step_yaw = turn;
    ft_hook_Actor_move_by_heading = move;
    ft_hook_Contact_move_actor = probe;
    ft_hook_Record_height_probe = height;
    for (s = 0; s < 4; s++) for (d = 0; d < 7; d++)
    for (h = 0; h < 4; h++) for (t = 0; t < 4; t++) for (sign = 0; sign < 2; sign++) {
        s16 saved_y = sign ? -100 : 100;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 29u + s);
        expected[10] = states[s];
        w16(expected + 0x56, 0x8091);
        w16(expected + 0x2e, saved_y);
        w16(expected + 0x34a, tails[t]);
        w16(expected + 0x44, -321);
        memcpy(r, expected, SIZE);
        hit = masks[h]; ground = saved_y + deltas[d]; calls = 0;
        speed = states[s] == 0 ? 192 : -321;
        if (s < 2) {
            unsigned heading = (0x8091u - 0x123u) % 4096;
            if (s == 0) {
                expected[10] = 1; w16(expected + 0x44, 192);
                w16(expected + 0x66, 24); expected[0xac] = 9;
            }
            w16(expected + 0x56, heading);
            w16(expected + 0x16, ground);
            w32(expected + 0x20, (u32)(s32)ground * 65536u);
            if ((masks[h] & 0xf00) || deltas[d] < -16 || deltas[d] > 16) {
                memcpy(expected + 0x14, expected + 0x2c, 24);
                w16(expected + 0x56, (heading + 2048) % 4096);
            }
            if (t < 2) { expected[9] = 1; expected[10] = expected[11] = 0; }
        }
        step(r);
        FT_CHECK(calls == (s < 2 ? 4u : 0u));
        FT_CHECK(memcmp(r, expected, SIZE) == 0);
    }
    ft_hook_Bearing_step_yaw = NULL; ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Contact_move_actor = NULL; ft_hook_Record_height_probe = NULL;
    memcpy(r, saved, SIZE);
}
void functest_st11_Stg_hopper_chase_player(void) { run(st11__Stg_hopper_chase_player); }
void functest_st0a_Stg_hopper_chase_player(void) { run(st0a__Stg_hopper_chase_player); }
