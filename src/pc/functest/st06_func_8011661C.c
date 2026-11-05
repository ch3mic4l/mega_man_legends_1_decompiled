/* DATA-OK: synthetic records and globals. The original asm initializes only
 * at state zero, selects two scene events, wraps each angle independently,
 * then calls cosine before sine. Whole images check stores at each boundary;
 * the cosine stub changes the global angle to prove sine's reload. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st06__func_8011661C(StgRec *);
#define SCENE 0xC4C54u
#define ANGLE 0x12BA94u
static u8 *active, expected[sizeof(StgRec)], globals[2][12];
static struct Event { int kind; s32 b, c, ret; u8 before[sizeof(StgRec)], after[sizeof(StgRec)], gb[2][12], ga[2][12]; } events[5];
static unsigned count, cursor, mode;
static s32 next_tick, cos_result, sin_result;
static u16 get16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static s32 get32(const u8 *p) { s32 v; memcpy(&v, p, 4); return v; }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, s32 v) { memcpy(p, &v, 4); }
static int globals_ok(const u8 g[2][12]) {
    return memcmp(ps1ram + SCENE, g[0], 12) == 0 && memcmp(ps1ram + ANGLE, g[1], 12) == 0;
}
static void plan(int kind, s32 b, s32 c, s32 ret) {
    struct Event *e = &events[count];
    e->kind = kind; e->b = b; e->c = c; e->ret = ret;
    memcpy(e->before, expected, sizeof expected); memcpy(e->gb, globals, sizeof globals);
    if (mode) {
        expected[0xA] = mode == 1 ? 255 : 97;
        expected[0x4E3] ^= 0xA5;
        put16(expected + 0x56, mode == 1 ? 0 : 0x8000);
        put16(expected + 0x14, 0x8193); put16(expected + 0x18, 0x7FFE);
        put32(globals[0] + 4, next_tick);
        put16(globals[1] + 4, mode == 1 ? 0x1000 : 0x7FFF);
    }
    memcpy(e->after, expected, sizeof expected); memcpy(e->ga, globals, sizeof globals); count++;
}
static long long call(int kind, long long a, long long b, long long c) {
    struct Event *e;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    e = &events[cursor++];
    FT_CHECK(kind == e->kind && memcmp(active, e->before, sizeof expected) == 0 && globals_ok(e->gb));
    if (kind == FTG_RCOS || kind == FTG_RSIN) FT_CHECK(a == e->b && b == 0 && c == 0);
    else {
        FT_CHECK((u8 *)(intptr_t)a == active && c == e->c);
        if (kind == FTG_ST06_6A8C) FT_CHECK((u8 *)(intptr_t)b == active + 0x4E0);
        else FT_CHECK(b == e->b);
    }
    memcpy(active, e->after, sizeof expected);
    memcpy(ps1ram + SCENE, e->ga[0], 12); memcpy(ps1ram + ANGLE, e->ga[1], 12);
    return e->ret;
}
/* sll 7 followed by sra 12, with explicit 32-bit wrapping and floor. */
static s32 displacement(s32 v) {
    u32 bits = (u32)v * 128u;
    int64_t n = bits < (1u << 31) ? (int64_t)bits : (int64_t)bits - 4294967296LL;
    return n >= 0 ? n / 4096 : -((-n + 4095) / 4096);
}
static void model(void) {
    s32 tick;
    u16 angle;
    if (expected[0xA] == 0) {
        plan(FTG_22A8, 10, 0, 0); plan(FTG_ST06_6A8C, 0, 6, 0);
        put16(globals[1] + 4, 0x400); put16(expected + 0x56, 0x400); expected[0xA]++;
    }
    tick = get32(globals[0] + 4);
    if (tick == 0x10E) plan(FTG_ST06_6A8C, 0, 0x13, 0);
    else if (tick == 0x15E) plan(FTG_ST06_6A8C, 0, 7, 0);
    angle = get16(expected + 0x56); put16(expected + 0x56, angle == 0 ? 0xFF0 : angle - 16);
    angle = get16(globals[1] + 4); put16(globals[1] + 4, angle == 0x1000 ? 0 : angle + 16);
    plan(FTG_RCOS, (s16)get16(globals[1] + 4), 0, cos_result);
    put16(expected + 0x14, displacement(cos_result) + 50);
    plan(FTG_RSIN, (s16)get16(globals[1] + 4), 0, sin_result);
    put16(expected + 0x18, displacement(sin_result) - 250);
}
void functest_st06_func_8011661C(void) {
    static const u8 states[] = {0, 1, 127, 128, 255};
    static const s32 ticks[] = {-1, 0, 0x10D, 0x10E, 0x10F, 0x15D, 0x15E, 0x15F, 0x1010E};
    static const u16 angles[] = {0, 1, 15, 16, 0xFF0, 0x1000, 0x7FFF, 0x8000, 0xFFFF};
    static const s32 results[] = {0, 1, -1, 4096, -4096, 0x01000001, 2147483647, -2147483647 - 1};
    u8 saved[sizeof expected], saved_globals[2][12];
    FtGenHook *old_hook = ft_gen_hook, *old_trig = ft_hook_debris;
    unsigned s, t, a, b, r, m, i;
    active = ps1ram + 0x140000; memcpy(saved, active, sizeof saved);
    memcpy(saved_globals[0], ps1ram + SCENE, 12); memcpy(saved_globals[1], ps1ram + ANGLE, 12);
    ft_gen_hook = ft_hook_debris = call;
    for (s = 0; s < sizeof states; s++) for (t = 0; t < sizeof ticks / sizeof ticks[0]; t++)
        for (a = 0; a < sizeof angles / sizeof angles[0]; a++) for (b = 0; b < sizeof angles / sizeof angles[0]; b++)
            for (r = 0; r < sizeof results / sizeof results[0]; r++) for (m = 0; m < 3; m++) {
                for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 37 + a * 11 + b + m);
                memset(globals, 0xA5, sizeof globals); put32(globals[0] + 4, ticks[t]); put16(globals[1] + 4, angles[b]);
                expected[0xA] = states[s]; put16(expected + 0x56, angles[a]);
                memcpy(active, expected, sizeof expected); memcpy(ps1ram + SCENE, globals[0], 12); memcpy(ps1ram + ANGLE, globals[1], 12);
                mode = m; next_tick = ticks[(t + 1) % (sizeof ticks / sizeof ticks[0])];
                cos_result = results[r]; sin_result = results[(r + 3) % (sizeof results / sizeof results[0])]; count = cursor = 0;
                model(); st06__func_8011661C((StgRec *)active);
                FT_CHECK(cursor == count && memcmp(active, expected, sizeof expected) == 0 && globals_ok(globals));
            }
    ft_gen_hook = old_hook; ft_hook_debris = old_trig; memcpy(active, saved, sizeof saved);
    memcpy(ps1ram + SCENE, saved_globals[0], 12); memcpy(ps1ram + ANGLE, saved_globals[1], 12);
}
