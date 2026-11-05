/* DATA-OK: synthetic record bytes. Asm: bit 0 at +1DA chooses D/E;
 * +AC is stored before the animation call; heading is read after it.
 * Full record and guards cover every sb/sh, including tint and reaction state. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1d__Stg_actor_reaction_begin_alt(StgRec *);
#define BASE 0x140000u
#define SIZE (sizeof(StgRec) + 32)
static u8 expected[SIZE];
static unsigned calls;
static u16 callback_heading;
static long long record_call(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_22A8);
    FT_CHECK((void *)(uintptr_t)a == ps1ram + BASE + 16);
    FT_CHECK(b == expected[16 + 0xAC] && c == 0);
    FT_CHECK(calls++ == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    memcpy(ps1ram + BASE + 16 + 0x56, &callback_heading, 2);
    memcpy(expected + 16 + 0x56, &callback_heading, 2);
    return 0;
}
void functest_st1d_Stg_actor_reaction_begin_alt(void) {
    static const u16 flags[] = {0, 1, 2, 3, 0x8000, 0x8001, 0xFFFE, 0xFFFF};
    static const u16 headings[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    u8 saved[SIZE];
    unsigned f, h, i, change;
    memcpy(saved, ps1ram + BASE, SIZE);
    ft_gen_hook = record_call;
    for (f = 0; f < sizeof(flags)/sizeof(flags[0]); f++)
    for (h = 0; h < sizeof(headings)/sizeof(headings[0]); h++)
    for (change = 0; change < 2; change++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 37 + f + h + change);
        memcpy(expected + 16 + 0x1DA, &flags[f], 2);
        memcpy(expected + 16 + 0x56, &headings[h], 2);
        memcpy(ps1ram + BASE, expected, SIZE);
        expected[16 + 0xAC] = (flags[f] & 1) ? 0xD : 0xE;
        callback_heading = change ? (u16)(headings[h] ^ 0xA55A) : headings[h];
        calls = 0;
        st1d__Stg_actor_reaction_begin_alt((StgRec *)(ps1ram + BASE + 16));
        expected[16 + 0xE] = (flags[f] & 1) ? 0 : 1;
        memcpy(expected + 16 + 0x380, &callback_heading, 2);
        expected[16 + 0xA] = expected[16 + 0x387] = 1;
        memset(expected + 16 + 0x64, 0x10, 3);
        FT_CHECK(calls == 1);
        FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + BASE, saved, SIZE);
}
