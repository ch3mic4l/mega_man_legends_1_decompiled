/* DATA-OK: synthetic complete record, no game data.
 * Asm has no conditional branch: F9C4(rec, 0), two word stores, then
 * increment the byte reloaded after the call. Raw offsets are PS1-layout. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st15__St15_init_actor_model_b(StgRec *);
#define REC 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned calls, returned_state;
static long long hook(int kind, long long a, long long b, long long c) {
    unsigned i;
    FT_CHECK(kind == FTG_F9C4 && (u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
    FT_CHECK(calls++ == 0 && memcmp(expected, ps1ram + REC, WIN) == 0);
    /* The callee can change the state and the fields subsequently overwritten. */
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 19 + 7);
    expected[8] = (u8)returned_state;
    memcpy(ps1ram + REC, expected, WIN);
    return 0;
}
void functest_st15_St15_init_actor_model_b(void) {
    u8 saved[WIN];
    FtGenHook *old = ft_gen_hook;
    unsigned seed, i;
    u32 value;
    memcpy(saved, ps1ram + REC, WIN); ft_gen_hook = hook;
    for (seed = 0; seed < 256; seed++) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(seed * 31 + i * 43 + (i >> 3));
        expected[8] = (u8)(seed ^ 0xA5); returned_state = seed; calls = 0;
        memcpy(ps1ram + REC, expected, WIN);
        st15__St15_init_actor_model_b((StgRec *)(ps1ram + REC));
        value = 0x02000200; memcpy(expected + 0x158, &value, 4);
        value = 0x42100200; memcpy(expected + 0x15C, &value, 4);
        expected[8] = (u8)(seed + 1);
        FT_CHECK(calls == 1 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + REC, saved, WIN);
}
