/* DATA-OK: synthetic bytes. Assembly-derived state-zero initialization and
 * signed scene-word dispatch; full record/global snapshots at every call and
 * return. Callee writes exercise state reloads, byte wrap and scene rereads. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st06__func_8011611C(StgRec *);
extern s32 D_800C4C58;
static u8 *active;
static u8 expected[sizeof(StgRec)];
static struct Event { int kind; s32 b, c, before_tick, after_tick; u8 before[sizeof(StgRec)], after[sizeof(StgRec)]; } events[3];
static unsigned count, cursor, mode;
static s32 tick, next_tick;
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void plan(int kind, s32 b, s32 c) {
    struct Event *e = &events[count];
    e->kind = kind; e->b = b; e->c = c; e->before_tick = tick;
    memcpy(e->before, expected, sizeof expected);
    if (mode) {
        expected[0xA] = mode == 1 ? 255 : (u8)(37 + count * 19);
        expected[0xD] = mode == 1 ? 255 : 93;
        expected[0x10C] ^= 0xA5; expected[0x118] ^= 0x5A;
        expected[0x4E3] ^= 0xC3;
        put16(0x14, get16(0x14) ^ 0x8003u);
        put16(0x16, 0x8001); put16(0x18, 0x7FFE); put16(0x56, 0x9876);
        tick = next_tick;
    }
    memcpy(e->after, expected, sizeof expected); e->after_tick = tick;
    count++;
}
static long long call(int kind, long long a, long long b, long long c) {
    struct Event *e;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    e = &events[cursor++];
    FT_CHECK(kind == e->kind && (u8 *)(intptr_t)a == active && c == e->c);
    if (kind == FTG_ST06_6A8C) FT_CHECK((u8 *)(intptr_t)b == active + 0x4E0);
    else FT_CHECK(b == e->b);
    FT_CHECK(memcmp(active, e->before, sizeof expected) == 0 && D_800C4C58 == e->before_tick);
    memcpy(active, e->after, sizeof expected); D_800C4C58 = e->after_tick;
    return 0;
}
static void model(void) {
    if (expected[0xA] == 0) {

        plan(FTG_22A8, 2, 0);
        expected[0x10C] = 5;
        plan(FTG_ST06_6A8C, 0, 2);

        expected[0xA]++;
    }
    switch(tick) {
    case 0x78: plan(FTG_ST06_6A8C, 0, 4); break;
    case 0xF0: plan(FTG_ST06_6A8C, 0, 5); break;
    case 0x91: case 0x73: case 0x172: plan(FTG_ST06_6A8C, 0, 3); break;
    }
}
void functest_st06_func_8011611C(void) {
    static const s32 ticks[] = {-2147483648, -1, 0, 114, 115, 116, 119, 120, 121, 144, 145, 146, 239, 240, 241, 369, 370, 371, 65656, 2147483647};
    u8 saved[sizeof expected];
    FtGenHook *old_hook = ft_gen_hook;
    s32 old_tick = D_800C4C58;
    unsigned state, t, m, n, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, sizeof saved); ft_gen_hook = call;
    for (state = 0; state < 256; state++) for (t = 0; t < sizeof ticks / sizeof ticks[0]; t++)
        for (m = 0; m < 3; m++) for (n = 0; n < (state == 0 && m ? sizeof ticks / sizeof ticks[0] : 1); n++) {
            for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 37 + state * 11 + t * 13 + m);
            expected[0xA] = state; expected[0xD] = (u8)(t & 1 ? 255 : 0);
            memcpy(active, expected, sizeof expected);
            D_800C4C58 = tick = ticks[t]; next_tick = ticks[n]; mode = m; count = cursor = 0;
            model();
            st06__func_8011611C((StgRec *)active);
            FT_CHECK(cursor == count && memcmp(active, expected, sizeof expected) == 0 && D_800C4C58 == tick);
        }
    ft_gen_hook = old_hook; D_800C4C58 = old_tick; memcpy(active, saved, sizeof saved);
}
