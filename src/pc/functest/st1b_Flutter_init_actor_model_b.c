/* DATA-OK: synthetic bytes only. PS1-layout record image.
 * ASM: OR byte +0 with 2 before F9C4(rec, NULL), then write words
 * +158/+15C and increment the byte +8 reloaded after the call.
 * No conditional branches. The call snapshot and final whole image check
 * all record stores, including byte wrap and callee-written state reload. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1b__Flutter_init_actor_model_b(StgRec *);
#define BASE 0x140000u
#define WIN 0x400u
static u8 expected[WIN];
static unsigned calls;
static u8 replacement;
static void put32(unsigned off, u32 value) { memcpy(expected + off, &value, 4); }
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_F9C4 && calls++ == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    /* Change both later destinations and an unrelated byte in the callee. */
    expected[8] = replacement; expected[0x70] ^= 0xA5;
    memset(expected + 0x158, 0xBD, 8);
    memcpy(ps1ram + BASE, expected, WIN);
    put32(0x158, 0x02000200u); put32(0x15C, 0x42100200u);
    expected[8]++;
    return 0;
}
void functest_st1b_Flutter_init_actor_model_b(void) {
    u8 saved[WIN];
    FtGenHook *old = ft_gen_hook;
    unsigned flags, state, i;
    memcpy(saved, ps1ram + BASE, WIN); ft_gen_hook = hook;
    for (flags = 0; flags < 256; flags++) for (state = 0; state < 256; state++) {
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + flags + state * 13);
        expected[0] = (u8)flags; expected[8] = (u8)(state ^ 0x69);
        memcpy(ps1ram + BASE, expected, WIN);
        expected[0] |= 2; calls = 0; replacement = (u8)state;
        st1b__Flutter_init_actor_model_b((StgRec *)(ps1ram + BASE));
        FT_CHECK(calls == 1 && memcmp(ps1ram + BASE, expected, WIN) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, WIN);
}
