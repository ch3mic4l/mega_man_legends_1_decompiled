/* DATA-OK: synthetic bytes. The asm tests byte +0xA, calls the animation
 * starter then the embedded +0x4E0 table with 0, and increments the reread
 * state byte. Whole-record snapshots check all stores at both calls and return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st06__St06_start_anim_10_select_table_0(StgRec *);
static u8 *active;
static u8 expected[sizeof(StgRec)];
static unsigned phase, mode;
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == active && memcmp(active, expected, sizeof expected) == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_22A8 && b == 0x10 && c == 0);
    } else {
        FT_CHECK(phase == 1 && kind == FTG_ST06_6A8C && (u8 *)(intptr_t)b == active + 0x4E0 && c == 0);
    }
    /* State changes expose the post-call lbu, including 255 -> 0. */
    active[0xA] = expected[0xA] = (u8)(mode + phase * 17);
    active[0x4E3] = expected[0x4E3] ^= 0xA5;
    phase++;
    if (phase == 2) expected[0xA]++;
    return 0;
}
void functest_st06_St06_start_anim_10_select_table_0(void) {
    FtGenHook *saved_hook = ft_gen_hook;
    u8 saved[sizeof expected];
    unsigned state, m, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, sizeof saved);
    ft_gen_hook = call;
    for (state = 0; state < 256; state++) for (m = 0; m < 3; m++) {
        for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 37 + state * 11 + m);
        expected[0xA] = state;
        memcpy(active, expected, sizeof expected);
        phase = 0; mode = m == 0 ? 0 : m == 1 ? 238 : 111;
        st06__St06_start_anim_10_select_table_0((StgRec *)active);
        FT_CHECK(phase == (state == 0 ? 2u : 0u));
        FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
    }
    ft_gen_hook = saved_hook;
    memcpy(active, saved, sizeof saved);
}
