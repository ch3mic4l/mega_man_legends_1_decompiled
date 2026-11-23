/* DATA-OK: synthetic bytes. Assembly model: B7A4 first; state/gate zero
 * invokes D854 then 5D4E8 and increments the reloaded state. Inline signed
 * halfword +4E2 decrements modulo 16 bits, or gate/state select four byte stores. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__St17_step_orbit_actor_defeated(StgRec *);
extern u8 D_80098788;
#define REC 0x140000u
#define SIZE 0x580u
static u8 expected[SIZE], state_after, gate_after;
static u16 timer_after;
static unsigned calls, pending, mode;
static void p16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static u16 g16(unsigned o) { u16 v; memcpy(&v, expected + o, 2); return v; }
static void poke(unsigned o, u8 v) { expected[o] = ps1ram[REC + o] = v; }
static void finish(u8 gate) {
    u16 t = g16(0x4E2);
    if (t) p16(0x4E2, (u16)(t - 1));
    else if (expected[0xA] && gate == 0) {
        expected[0xC] = 1; expected[8] = 2; expected[9] = 0; expected[0xA] = 0;
    }
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    FT_CHECK(b == 0 && c == 0);
    calls++;
    if (pending == 0) {
        FT_CHECK(kind == FTG_ST17_B7A4 && (void *)(intptr_t)a == ps1ram + REC);
        poke(0xA, state_after); D_80098788 = gate_after;
        p16(0x4E2, timer_after); memcpy(ps1ram + REC + 0x4E2, expected + 0x4E2, 2); /* PS1-layout */
        if (state_after == 0 && gate_after == 0) pending = 1;
        else { pending = 3; finish(gate_after); }
    } else if (pending == 1) {
        FT_CHECK(kind == FTG_1D854 && a == 0x10);
        poke(0xA, 0x33); poke(0xC, 0xA6); pending = 2;
    } else {
        FT_CHECK(pending == 2 && kind == FTG_5D4E8 && a == 0);
        poke(0xA, mode & 1 ? 0xFF : 2);
        gate_after = mode & 2 ? 0x80 : 0; D_80098788 = gate_after;
        /* Prove that the timer is loaded after both calls. */
        timer_after = mode & 4 ? 0 : mode & 1 ? 0x8000 : 1;
        p16(0x4E2, timer_after); memcpy(ps1ram + REC + 0x4E2, expected + 0x4E2, 2);
        expected[0xA]++; finish(gate_after); pending = 3;
    }
    return 0;
}
void functest_st17_St17_step_orbit_actor_defeated(void) {
    static const u8 states[] = {0, 1, 0x80, 0xFF};
    static const u8 gates[] = {0, 1, 0x80, 0xFF};
    static const u16 timers[] = {0, 1, 2, 0x7FFF, 0x8000, 0xFFFF};
    u8 saved[SIZE], saved_gate = D_80098788; unsigned s, g, t, m, i;
    memcpy(saved, ps1ram + REC, SIZE); ft_gen_hook = hook;
    ft_st17_timer_wrap = 1; ft_st05_collision_wrap = 1;
    for (s = 0; s < sizeof(states); s++) for (g = 0; g < sizeof(gates); g++)
        for (t = 0; t < sizeof(timers)/sizeof(*timers); t++) for (m = 0; m < 8; m++) {
            for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 31 + s * 71 + t * 17 + m);
            expected[0xA] = states[s] ^ 0xFF; p16(0x4E2, timers[t] ^ 0xFFFF);
            memcpy(ps1ram + REC, expected, SIZE); D_80098788 = gates[g] ^ 0xFF;
            state_after = states[s]; gate_after = gates[g]; timer_after = timers[t]; mode = m; calls = pending = 0;
            st17__St17_step_orbit_actor_defeated((StgRec *)(ps1ram + REC));
            FT_CHECK(pending == 3 && calls == (states[s] == 0 && gates[g] == 0 ? 3u : 1u));
            FT_CHECK(D_80098788 == gate_after && memcmp(ps1ram + REC, expected, SIZE) == 0);
        }
    ft_gen_hook = NULL; ft_st17_timer_wrap = 0; ft_st05_collision_wrap = 0;
    D_80098788 = saved_gate; memcpy(ps1ram + REC, saved, SIZE);
}
