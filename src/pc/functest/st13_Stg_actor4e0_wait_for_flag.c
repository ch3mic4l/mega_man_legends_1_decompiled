/* DATA-OK: synthetic record bytes. PS1-layout +4E0 group.
 * Assembly phase 0 initializes and falls into 1; 1 checks an override flag or
 * Sce_flag_test, damage low 24 bits, signed countdown, unsigned distance and
 * group flag 0x10. All other phases return. Snapshot checks include every
 * written byte and prove that fields after Sce_flag_test are reloaded. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>
void st13__Stg_actor4e0_wait_for_flag(StgRec *);
#define BASE 0x140000u
#define WIN 0x580u
static u8 expected[WIN];
static unsigned calls;
static u32 flag_id;
static s32 answer;
static unsigned mutate;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static u32 get32(unsigned off) { u32 v; memcpy(&v, expected + off, 4); return v; }
static void tail(void) {
    s16 counter = (s16)get16(0x4E4);
    if ((get32(0x4F4) & ((1u << 24) - 1)) != 0 ||
        (counter < 0 && get32(0x80) <= 0x3BD07u)) {
        expected[9] = 0xA; put16(0xA, 0); return;
    }
    if (counter >= 0) put16(0x4E4, (u16)(counter - 1));
    if (get16(0x4E0) & 0x10) put16(0x4E0, (u16)(get16(0x4E0) | 1));
}
static s32 flag(u32 id) {
    FT_CHECK(calls++ == 0 && id == flag_id);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    if (mutate) {
        put16(0x4E4, 0xFFFF); put32(0x4F4, 0); put32(0x80, 0x3BD08);
        put16(0x4E0, 0x10); expected[0xB] = 0xA7;
        memcpy(ps1ram + BASE, expected, WIN);
    }
    if (answer) tail();
    return answer;
}
static void exercise(unsigned phase, unsigned bits, u16 count, u32 damage, u32 distance, u16 group, s32 result, unsigned change) {
    unsigned i, wanted;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 23 + phase * 11 + bits + count);
    expected[0xA] = (u8)phase; expected[3] = (u8)bits;
    put16(0x4E4, count); put32(0x4F4, damage); put32(0x80, distance);
    put16(0x4E0, group); put16(0x51C, (u16)(0x8000u + phase * 257u + bits * 17u + count));
    flag_id = get16(0x51C); answer = result; mutate = change; calls = 0;
    memcpy(ps1ram + BASE, expected, WIN);
    if (phase == 0) { expected[0xA] = 1; expected[0xAC] = 0; put16(0x4E8, 0); put16(0x4E4, 15); }
    wanted = (phase <= 1 && (bits & 0x80) == 0);
    if (phase <= 1 && (bits & 0x80)) tail();
    st13__Stg_actor4e0_wait_for_flag((StgRec *)(ps1ram + BASE));
    FT_CHECK(calls == wanted && memcmp(ps1ram + BASE, expected, WIN) == 0);
}
void functest_st13_Stg_actor4e0_wait_for_flag(void) {
    static const u16 counters[] = {0, 1, 15, 0x7FFF, 0x8000, 0xFFFF};
    static const u32 damages[] = {0, 1, 0x00800000, 0x01000000, (0xFFu << 24), (0xFFu << 24) | 1u};
    static const u32 distances[] = {0, 0x3BD06, 0x3BD07, 0x3BD08, 0x7FFFFFFFu, 0xFFFFFFFFu};
    static const u16 groups[] = {0, 1, 0x10, 0x11, 0x8000, 0xFFFE};
    static const u8 bits[] = {0, 1, 0x7F, 0x80, 0x81, 0xFF};
    static const s32 results[] = {0, 1, -1};
    u8 saved[WIN]; FtFlagQuery *old = ft_hook_Sce_flag_test;
    unsigned p, a, b, c, d, e, m;
    memcpy(saved, ps1ram + BASE, WIN); ft_hook_Sce_flag_test = flag;
    for (p = 0; p < 256; p++) exercise(p, 0, 1, 0, 0x3BD08, 0x10, 1, 0);
    for (p = 0; p < 2; p++) for (a = 0; a < 6; a++) for (b = 0; b < 6; b++)
    for (c = 0; c < 6; c++) for (d = 0; d < 6; d++) for (e = 0; e < 6; e++) for (m = 0; m < 3; m++)
        exercise(p, bits[a], counters[b], damages[c], distances[d], groups[e], results[m], 0);
    for (p = 0; p < 2; p++) for (a = 0; a < 3; a++) exercise(p, 0, 4, 1, 0, 0, results[a], 1);
    ft_hook_Sce_flag_test = old; memcpy(ps1ram + BASE, saved, WIN);
}
