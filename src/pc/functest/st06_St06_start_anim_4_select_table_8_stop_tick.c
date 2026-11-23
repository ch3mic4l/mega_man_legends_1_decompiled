/* DATA-OK: synthetic PS1-layout record, expectations from the 112-byte asm.
 * State +0x0A == 0 calls 322A8(r,4,0), then 16A8C(r,r+0x4E0,8),
 * then increments the reloaded +0x0D and state bytes. Other states leave memory alone.
 * Full images at both calls and return include the subrecord and guards. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__St06_start_anim_4_select_table_8_stop_tick(StgRec *);
static u8 *active;
static u8 expected[0x600];
static unsigned phase, mode;
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK((u8 *)(intptr_t)a == active && memcmp(active, expected, sizeof expected) == 0);
    if (phase == 0) {
        FT_CHECK(kind == FTG_22A8 && b == 4 && c == 0);
    } else {
        FT_CHECK(phase == 1 && kind == FTG_ST06_6A8C && (u8 *)(intptr_t)b == active + 0x4E0 && c == 8);
    }
    /* Each opaque call may change the state. Only the final value is incremented. */
    active[0xA] = expected[0xA] = (u8)(mode + phase * 73);
    active[0xD] = expected[0xD] = (u8)(mode + phase * 73);
    active[0x4E3] = expected[0x4E3] ^= 0xA5;
    phase++;
    return 0;
}
void functest_st06_St06_start_anim_4_select_table_8_stop_tick(void) {
    static const u8 modes[] = {0, 1, 126, 182, 255};
    u8 saved[sizeof expected];
    FtGenHook *old = ft_gen_hook;
    unsigned state, m, i;
    active = ps1ram + 0x140000;
    memcpy(saved, active, sizeof saved);
    ft_gen_hook = call;
    for (state = 0; state < 256; state++) for (m = 0; m < sizeof modes; m++) {
        for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 37 + state * 13 + m);
        expected[0xA] = (u8)state;
        memcpy(active, expected, sizeof expected);
        phase = 0; mode = modes[m];
        st06__St06_start_anim_4_select_table_8_stop_tick((StgRec *)active);
        if (state == 0) { expected[0xD]++; expected[0xA]++; }
        FT_CHECK(phase == (state == 0 ? 2u : 0u));
        FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
    }
    ft_gen_hook = old;
    memcpy(active, saved, sizeof saved);
}
