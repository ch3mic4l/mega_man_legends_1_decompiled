/* DATA-OK: synthetic bytes. Original assembly's initializer, with complete
 * record images at every call and return. Hooks change later inputs and stored
 * fields to test call order, overwrite widths, signed byte loads and reloads. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st06__Stg_actor_init_with_anim_f0E(StgRec *);
static u8 *active;
static u8 expected[sizeof(StgRec)];
static struct Event { int kind; s32 b, c; u8 before[sizeof(StgRec)], after[sizeof(StgRec)]; } events[3];
static unsigned count, cursor, mode, seed;
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void plan(int kind, s32 b, s32 c) {
    struct Event *e = &events[count];
    unsigned i;
    e->kind = kind; e->b = b; e->c = c; memcpy(e->before, expected, sizeof expected);
    if (mode) {
        for (i = 0; i < sizeof expected; i++) expected[i] ^= (u8)(i * 17 + count * 37 + mode);
        expected[8] = expected[0xA] = expected[0xD] = mode == 1 ? 255 : (u8)seed;
        expected[0xE] = (u8)seed;
        put16(0x14, (u16)(seed * 259)); put16(0x16, (u16)(0x8000 + seed)); put16(0x18, (u16)(0x7FFF - seed));
        put16(0x56, (u16)(seed * 4097));
    }
    memcpy(e->after, expected, sizeof expected); count++;
}
static long long call(int kind, long long a, long long b, long long c) {
    struct Event *e;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    e = &events[cursor++];
    FT_CHECK(kind == e->kind && (u8 *)(intptr_t)a == active && c == e->c);
    if (kind == FTG_ST06_6A8C) FT_CHECK((u8 *)(intptr_t)b == active + 0x4E0);
    else FT_CHECK(b == e->b);
    FT_CHECK(memcmp(active, e->before, sizeof expected) == 0);
    memcpy(active, e->after, sizeof expected);
    return 0;
}
static void model(void) {
    unsigned axis;
    expected[0] |= 2; plan(FTG_F9C4, 0, 0);
    put32(0x158, 0x02000200); put32(0x15C, 0x200);
    put16(0x54, 0); put16(0x58, 0); put32(0x78, 0); put32(0x10, 0);
    put16(0x44, 0); put16(0x46, 0);
    for (axis = 0; axis < 3; axis++) {
        put32(0x1C + axis * 4, (u32)get16(0x14 + axis * 2) * 65536u);
        put16(0x2C + axis * 2, get16(0x14 + axis * 2));
        put16(0x5C + axis * 2, get16(0x54 + axis * 2));
        put32(0x34 + axis * 4, (u32)get16(0x14 + axis * 2) * 65536u);
    }
    put16(0x15E, 0x4210); put16(0x48, 0); put16(0x4C, 0); put16(0x4E, 0); put16(0x50, 0);
    expected[9] = 0; plan(FTG_22A8, (s8)expected[0xE], 0);
    expected[0xD] = 0; expected[8]++;
}
void functest_st06_Stg_actor_init_with_anim_f0E(void) {
    u8 saved[sizeof expected];
    FtGenHook *old_hook = ft_gen_hook;
    unsigned s, m, i;
    active = ps1ram + 0x140000; memcpy(saved, active, sizeof saved); ft_gen_hook = call;
    for (s = 0; s < 256; s++) for (m = 0; m < 3; m++) {
        for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 37 + s * 11 + m);
        expected[0] = expected[8] = expected[0xA] = expected[0xD] = expected[0xE] = s;
        memcpy(active, expected, sizeof expected); count = cursor = 0; mode = m; seed = s;
        model(); st06__Stg_actor_init_with_anim_f0E((StgRec *)active);
        FT_CHECK(cursor == count && memcmp(active, expected, sizeof expected) == 0);
    }
    ft_gen_hook = old_hook; memcpy(active, saved, sizeof saved);
}
