/* DATA-OK: synthetic initializer, allocator and animation records. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st08__Stg_init_inward_slide(StgRec *);
#define REC 0x1a0000u
#define POOL 0xbf118u
#define USED 0x989ccu
#define POOL_SIZE (32 * 0x50)
static u8 first[sizeof(StgRec)], prepared[sizeof(StgRec)], initialized[sizeof(StgRec)], animation[sizeof(StgRec)];
static unsigned calls, random_value, changed_state;
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static long long hook(int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    FT_CHECK(calls < 3);
    if (!calls) {
        FT_CHECK(kind == FTG_F9C4 && (uintptr_t)a == (uintptr_t)r);
        FT_CHECK((uintptr_t)b == (uintptr_t)(r + 3) && c == 0); /* PS1-layout */
        FT_CHECK(memcmp(r, first, sizeof first) == 0);
        memcpy(r, initialized, sizeof initialized);
    } else if (calls == 1) {
        FT_CHECK(kind == FTG_RAND && a == 0 && b == 0 && c == 0);
        FT_CHECK(memcmp(r, prepared, sizeof prepared) == 0);
    } else {
        FT_CHECK(kind == FTG_22A8 && (uintptr_t)a == (uintptr_t)r && b == 0 && c == 0);
        FT_CHECK(memcmp(r, animation, sizeof animation) == 0);
        r[9] = changed_state; /* PS1-layout */
        put32(r, 0x350, 0x12345678);
    }
    calls++;
    return random_value;
}
/* Raw-offset model from the asm's call boundaries, both random branches,
 * signed fixed-point coordinates and optional 0x50-byte child allocation. */
void functest_st08_Stg_init_inward_slide(void) {
    static const unsigned zero_words[] = {0x64, 0x54, 0x58, 0x44, 0x48, 0x64, 0x70, 0x74};
    static const unsigned states[] = {0, 254, 255};
    static const unsigned flags[] = {0, 1, 128, 255};
    u8 saved[sizeof(StgRec)], pool_saved[POOL_SIZE], pool_want[POOL_SIZE], used_saved[4];
    u8 expected[sizeof(StgRec)], *r = ps1ram + REC;
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned slot, odd, si, fi, mutation, i;
    memcpy(saved, r, sizeof saved); memcpy(pool_saved, ps1ram + POOL, POOL_SIZE);
    memcpy(used_saved, ps1ram + USED, 4); ft_gen_hook = hook;
    for (slot = 0; slot <= 32; slot++) for (odd = 0; odd < 2; odd++)
    for (si = 0; si < 3; si++) for (fi = 0; fi < 4; fi++) for (mutation = 0; mutation < 2; mutation++) {
        u32 inuse = slot == 32 ? 0xffffffffu : ~((PS1_KSEG0_BASE + 0x000000u) >> slot);
        memset(r, 0xa5, sizeof saved); r[0] = flags[fi]; /* PS1-layout */
        r[9] = states[si]; /* PS1-layout */
        memcpy(first, r, sizeof first); first[0] |= 2; first[3] = 0;
        memset(initialized, 0x3c, sizeof initialized); initialized[9] = states[si];
        memcpy(expected, initialized, sizeof expected);
        for (i = 0; i < sizeof zero_words / sizeof zero_words[0]; i++) put32(expected, zero_words[i], 0);
        memcpy(prepared, expected, sizeof prepared);
        random_value = odd ? 0x7fffffff : 0x7ffffffe;
        put16(expected, 0x14, odd ? 700 : (u16)-700);
        put16(expected, 0x44, odd ? (u16)-30 : 30);
        put16(expected, 0x56, odd ? 1024 : 3072);
        put16(expected, 0x16, (u16)-100); put16(expected, 0x18, 600);
        put16(expected, 0x348, 0); put16(expected, 0x34a, odd ? 1024 : 3072);
        put16(expected, 0x34c, 0); put32(expected, 0x15c, 0x500); put32(expected, 0x158, 0x05000500);
        for (i = 0; i < 3; i++) {
            int coord = i == 0 ? (odd ? 700 : -700) : i == 1 ? -100 : 600;
            u32 fixed = (u32)(coord * 65536);
            put32(expected, 0x1c + 4 * i, fixed); put32(expected, 0x34 + 4 * i, fixed);
        }
        memcpy(expected + 0x2c, expected + 0x14, 8); memcpy(expected + 0x5c, expected + 0x54, 8);
        put16(expected, 0x15e, 0x4210);
        /* prepared changes after the rand callback, without deriving it from C. */
        changed_state = mutation ? 255 : states[si];
        memset(ps1ram + POOL, 0x69, POOL_SIZE); memcpy(pool_want, ps1ram + POOL, POOL_SIZE);
        put32(ps1ram, USED, inuse);
        if (slot < 32) {
            u8 *child = pool_want + slot * 0x50;
            put32(child, 0x10, 0); put16(child, 2, 0); put32(child, 4, 0);
            put32(child, 0xc, 0); put32(child, 8, 0); child[6] = 3;
            child[0] = 1; child[2] = 31; child[3] = 0; put32(child, 0x44, (PS1_KSEG0_BASE + 0x1a0000u));
        }
        calls = 0;
        /* Separate rand and animation snapshots. */
        memcpy(animation, expected, sizeof animation);
        st08__Stg_init_inward_slide((StgRec *)r);
        expected[9] = (changed_state + 1u) & 255u; put32(expected, 0x350, 0);
        FT_CHECK(calls == 3); FT_CHECK(memcmp(r, expected, sizeof expected) == 0);
        FT_CHECK(memcmp(ps1ram + POOL, pool_want, POOL_SIZE) == 0);
        FT_CHECK(get32(ps1ram + USED) == 0xffffffffu);
    }
    ft_gen_hook = saved_hook; memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + POOL, pool_saved, POOL_SIZE); memcpy(ps1ram + USED, used_saved, 4);
}
