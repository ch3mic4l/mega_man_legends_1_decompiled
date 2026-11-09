/* DATA-OK: synthetic object initialization records and lookup bytes. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st08__Stg_init_animated_object(StgRec *);
#define REC 0x1a0000u
#define LOOKUP 0x113b1cu
static u8 first[sizeof(StgRec)], initialized[sizeof(StgRec)], second[sizeof(StgRec)];
static unsigned calls, after_call, marker;
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static u16 get16(const u8 *p, unsigned off) { u16 v; memcpy(&v, p + off, 2); return v; }
static int signed16(unsigned v) { return v >= 32768 ? (int)v - 65536 : (int)v; }
static long long initialize(int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    FT_CHECK((uintptr_t)a == (uintptr_t)r);
    FT_CHECK(calls < 2);
    if (!calls) {
        FT_CHECK(kind == FTG_F9C4 && b == 0 && c == 0);
        FT_CHECK(memcmp(r, first, sizeof first) == 0);
        memcpy(r, initialized, sizeof initialized);
    } else {
        FT_CHECK(kind == FTG_22A8 && b == marker && c == 0);
        FT_CHECK(memcmp(r, second, sizeof second) == 0);
        r[8] = after_call; /* PS1-layout */
        put32(r, 0x78, 0x12345678);
        put32(r, 0x10, 0x98765432);
        put32(r, 0x348, 0x76543210);
    }
    calls++;
    return 0;
}

/* The model follows the assembly's writes, two complete vector copies and
 * signed-position scaling. Compare each call boundary and the entire object;
 * the second call changes the state byte to expose the final reload. */
void functest_st08_Stg_init_animated_object(void) {
    static const s16 coordinates[] = {-32768, -1, 0, 1, 32767};
    static const unsigned states[] = {0, 254, 255};
    static const unsigned words[] = {0x64, 0x58, 0x60, 0x44, 0x48, 0x64, 0x70, 0x74};
    u8 saved[sizeof(StgRec)], lookup[9], expected[sizeof(StgRec)];
    u8 *r = ps1ram + REC;
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned flags, si, pi, change, i;
    memcpy(saved, r, sizeof saved);
    memcpy(lookup, ps1ram + LOOKUP, sizeof lookup);
    ft_gen_hook = initialize;
    for (flags = 0; flags < 256; flags++) for (si = 0; si < 3; si++)
    for (pi = 0; pi < 5; pi++) for (change = 0; change < 2; change++) {
        memset(r, 0xa5, sizeof saved);
        r[0] = flags; /* PS1-layout */
        r[8] = states[si]; /* PS1-layout */
        memcpy(first, r, sizeof first);
        first[0] |= 2;
        memset(initialized, 0x3c, sizeof initialized);
        initialized[8] = states[si];
        for (i = 0; i < 4; i++) {
            put16(initialized, 0x14 + i * 2, coordinates[(pi + i) % 5]);
            put16(initialized, 0x54 + i * 2, 0x8011u + i * 0x123u);
        }
        memcpy(expected, initialized, sizeof expected);
        for (i = 0; i < sizeof words / sizeof words[0]; i++) put32(expected, words[i], 0);
        put16(expected, 0x5c, 0);
        put16(expected, 0x54, 0);
        put32(expected, 0x158, 0x02000200);
        put32(expected, 0x15c, 0x42100200);
        memcpy(expected + 0x5c, expected + 0x54, 8);
        memcpy(expected + 0x2c, expected + 0x14, 8);
        expected[0x35a] = 0;
        for (i = 0; i < 3; i++) {
            u32 fixed = (u32)(signed16(get16(expected, 0x14 + 2 * i)) * 65536);
            put32(expected, 0x34 + 4 * i, fixed);
            put32(expected, 0x1c + 4 * i, fixed);
        }
        marker = (flags * 13u + pi) & 255u;
        ps1ram[LOOKUP] = marker;
        ps1ram[LOOKUP + 1] = marker ^ 0x5a;
        expected[0x358] = marker;
        expected[0x359] = marker ^ 0x5a;
        memcpy(second, expected, sizeof second);
        after_call = change ? 255 : states[si];
        expected[8] = (after_call + 1u) & 255u;
        put32(expected, 0x78, 0);
        put32(expected, 0x10, (PS1_KSEG0_BASE + 0x113b24u));
        put32(expected, 0x348, 0);
        calls = 0;
        st08__Stg_init_animated_object((StgRec *)r);
        FT_CHECK(calls == 2);
        FT_CHECK(memcmp(r, expected, sizeof expected) == 0);
    }
    ft_gen_hook = saved_hook;
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + LOOKUP, lookup, sizeof lookup);
}
