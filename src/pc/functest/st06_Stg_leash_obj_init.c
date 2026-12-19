/* DATA-OK: synthetic bytes. The asm performs two random calls around reset
 * and height calls, masks the results, narrows height to a halfword, copies
 * all eight position bytes, then starts animation. Snapshots include each
 * call's stores; mutable stubs test the source reads and final overwrites. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st06__Stg_leash_obj_init(StgRec *, s32);
static u8 *active, expected[sizeof(StgRec)];
static struct Event { int kind; s32 ret; u8 before[sizeof(StgRec)], after[sizeof(StgRec)]; } events[5];
static unsigned count, cursor, mode, seed;
static s32 random_a, random_b, height;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void plan(int kind, s32 ret) {
    struct Event *e = &events[count];
    unsigned i;
    e->kind = kind; e->ret = ret; memcpy(e->before, expected, sizeof expected);
    if (mode) {
        for (i = 0; i < sizeof expected; i++) expected[i] ^= (u8)(i * 17 + count * 37 + mode);
        expected[8] = expected[0xB] = mode == 1 ? 255 : (u8)seed;
        put16(0x14, (u16)(seed * 259)); put16(0x18, (u16)(0x7FFF - seed));
        expected[0x1A] = (u8)(seed ^ 0xC3); expected[0x1B] = (u8)(seed ^ 0x5A);
    }
    memcpy(e->after, expected, sizeof expected); count++;
}
static long long call(int kind, long long a, long long b, long long c) {
    struct Event *e;
    FT_CHECK(cursor < count);
    if (cursor >= count) return 0;
    e = &events[cursor++];
    FT_CHECK(kind == e->kind && b == 0 && c == 0);
    if (kind == FTG_RAND) FT_CHECK(a == 0);
    else FT_CHECK((u8 *)(intptr_t)a == active);
    FT_CHECK(memcmp(active, e->before, sizeof expected) == 0);
    memcpy(active, e->after, sizeof expected);
    return e->ret;
}
static void model(void) {
    u16 y;
    put16(0x54, 0); put16(0x56, 0); put16(0x58, 0); put16(0x64, 0x80); expected[0] |= 2;
    plan(FTG_RAND, random_a); put16(0x66, (random_a & 15) - 8);
    plan(FTG_F9C4, 0); put32(0x158, 0x01800180); put32(0x15C, 0x180); put16(0x15E, 0x4210); put32(0x78, 0);
    plan(FTG_8E6C, height); y = (u16)((int64_t)height - 100);
    put16(0x16, y); put32(0x20, (u32)y * 65536u); memcpy(expected + 0x364, expected + 0x14, 8);
    put16(0x6E, 0); put16(0xB0, 0); put16(0xB2, 0); put16(0x44, 0x10); put16(0x46, 0); put16(0x48, 0);
    plan(FTG_RAND, random_b); put16(0x34C, (random_b & 127) | 1);
    plan(FTG_22A8, 0); expected[8] = 1; expected[0xB] = 0;
}
void functest_st06_Stg_leash_obj_init(void) {
    static const s32 heights[] = {-32768, -32669, -1, 0, 99, 100, 101, 32767, 32867, 65535, 65536};
    u8 saved[sizeof expected];
    FtGenHook *old_hook = ft_gen_hook;
    FtProbeRec *old_height = ft_hook_Record_height_probe;
    unsigned a, b, h, m, i;
    active = ps1ram + 0x140000; memcpy(saved, active, sizeof saved); ft_gen_hook = call; ft_hook_Record_height_probe = NULL;
    for (a = 0; a < 16; a++) for (b = 0; b < 128; b++) for (h = 0; h < sizeof heights / sizeof heights[0]; h++) for (m = 0; m < 3; m++) {
        for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 37 + a * 11 + b + m);
        expected[0] = (u8)(a * 16 + b % 16); memcpy(active, expected, sizeof expected);
        mode = m; seed = b; count = cursor = 0;
        random_a = a | (m ? 0x7FF0 : 0); random_b = b | (m ? 0x7F80 : 0); height = heights[h];
        model(); st06__Stg_leash_obj_init((StgRec *)active, m ? -1 : 0x12345678);
        FT_CHECK(cursor == count && memcmp(active, expected, sizeof expected) == 0);
    }
    ft_gen_hook = old_hook; ft_hook_Record_height_probe = old_height; memcpy(active, saved, sizeof saved);
}
