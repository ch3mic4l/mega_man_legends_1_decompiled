/* DATA-OK: patterned synthetic records. Asm clears +35C before B414,
 * masks 0xF00, tests signed bytes +74/+75, and compares E6C with lh +2E.
 * A full-word reply can share the ground halfword without being equal.
 * Calls and complete memory images are checked at each boundary and return. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st14__Stg_ground_check_flags(StgRec *);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned calls;
static s32 collision, ground;
static u32 injected;
static void put16(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static long long record_call(int kind, long long a, long long b, long long c) {
    FT_CHECK((void *)(uintptr_t)a == ps1ram + BASE + 16 && b == 0 && c == 0);
    FT_CHECK(kind == (calls ? FTG_8E6C : FTG_B414));
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    if (calls++ == 0) {
        put32(0x35C, injected);
        memcpy(ps1ram + BASE, expected, SIZE);
        put32(0x35C, injected | ((collision & 0xF00) ? 1u : 0u));
        return collision;
    }
    return ground;
}
void functest_st14_Stg_ground_check_flags(void) {
    static const s32 heights[] = {-32768, -1, 0, 32767, 65535};
    static const u16 halves[]={0,0x7FFF,0x8000,0xFFFF};
    static const u32 words[]={0,0x7FFFFFFF,(1u<<31),0xFFFFFFFF};
    static const s32 hits[] = {0, 0xFF, 0x100, 0x800, 0x1000, -1};
    static const u8 flags[] = {0, 1, 0x80, 0xFF};
    static const u32 injections[] = {0, 0xFFFFFFFFu, (1u<<31), 0x55555555u, 0xAAAAAAAAu};
    u8 saved[SIZE];
    unsigned h, hit, f, g, eq, change, i, axis;
    memcpy(saved, ps1ram + BASE, SIZE); ft_gen_hook = record_call;
    for (h = 0; h < 5; h++) for (hit = 0; hit < 6; hit++)
    for (f = 0; f < 4; f++) for (g = 0; g < 4; g++)
    for (eq = 0; eq < 3; eq++) for (change = 0; change < 5; change++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(37*i + h + hit + f + g);
        expected[16+0x74] = flags[f]; expected[16+0x75] = flags[g];
        for(axis=0;axis<4;axis++) {
            put16(0x2C+axis*2,halves[(h+axis)%4]);
            put32(0x34+axis*4,words[(h+axis)%4]);
        }
        put16(0x2E, (u16)heights[h]);
        collision = hits[hit];
        ground = eq==1 ? (s16)(u16)heights[h] : eq==2 ? (s16)(u16)heights[h]+0x10000 : heights[h]+1;
        memcpy(ps1ram + BASE, expected, SIZE); put32(0x35C, 0);
        injected = injections[change]; calls = 0;
        st14__Stg_ground_check_flags((StgRec *)(ps1ram + BASE + 16));
        if (collision & 0xF00) injected |= 1;
        if (!flags[f]) {
            if (ground == (s16)(u16)heights[h]) {
                put16(0x16, (u16)ground); put32(0x20, (u32)ground << 16);
            } else if (!flags[g]) {
                memcpy(expected+16+0x14, expected+16+0x2C, 24); injected |= 4;
            }
            injected |= 2;
        }
        put32(0x35C, injected);
        FT_CHECK(calls == (flags[f] ? 1u : 2u));
        FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL; memcpy(ps1ram + BASE, saved, SIZE);
}
