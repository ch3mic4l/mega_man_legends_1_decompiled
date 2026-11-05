/* DATA-OK: synthetic bytes. Assembly model: state zero calls script 6 before
 * clearing +D and incrementing the reloaded state; the reloaded scene word
 * selects script 7 only at 0x37. Check full images at calls and on return. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__func_80109FD4(StgRec *);
extern s32 D_800C4C58;
#define REC 0x140000u
#define SIZE 0x580u
static u8 expected[SIZE];
static unsigned calls, want_init, want_tail, mode;
static s32 scene_after;
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_ST17_A364 && (void *)(intptr_t)a == ps1ram + REC);
    FT_CHECK((void *)(intptr_t)b == ps1ram + REC + 0x4E0); /* PS1-layout */
    FT_CHECK(memcmp(expected, ps1ram + REC, SIZE) == 0);
    FT_CHECK(c == (calls == 0 && want_init ? 6 : 7));
    FT_CHECK(calls < want_init + want_tail);
    calls++;
    /* Stand-ins leave distinct state/byte values so post-call stores must reload. */
    expected[0xA] = ps1ram[REC + 0xA] = mode ? 0xFF : 0x37;
    expected[0xD] = ps1ram[REC + 0xD] = mode ? 0xFE : 0x51;
    expected[0x4E2] = ps1ram[REC + 0x4E2] = (u8)(0x80 + calls);
    D_800C4C58 = scene_after;
    if (c == 6) { expected[0xD] = 0; expected[0xA]++; }
    return 0;
}
static void exercise(u8 state, s32 scene, s32 after, unsigned m) {
    unsigned i;
    for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 29 + m * 71);
    expected[0xA] = state;
    memcpy(ps1ram + REC, expected, SIZE);
    D_800C4C58 = scene; scene_after = after; mode = m;
    calls = 0; want_init = state == 0;
    want_tail = (want_init ? after : scene) == 0x37;
    st17__func_80109FD4((StgRec *)(ps1ram + REC));
    FT_CHECK(calls == want_init + want_tail);
    FT_CHECK(D_800C4C58 == (calls ? after : scene));
    FT_CHECK(memcmp(expected, ps1ram + REC, SIZE) == 0);
}
void functest_st17_func_80109FD4(void) {
    static const u8 states[] = {0, 1, 0x80, 0xFF};
    static const s32 scenes[] = {-1, 0, 0x36, 0x37, 0x38, 0x10037};
    u8 saved[SIZE]; s32 saved_scene = D_800C4C58;
    unsigned i, j, k, m;
    memcpy(saved, ps1ram + REC, SIZE); ft_gen_hook = hook;
    for (i = 0; i < sizeof(states); i++)
        for (j = 0; j < sizeof(scenes)/sizeof(*scenes); j++)
            for (k = 0; k < sizeof(scenes)/sizeof(*scenes); k++)
                for (m = 0; m < 2; m++) exercise(states[i], scenes[j], scenes[k], m);
    ft_gen_hook = NULL; D_800C4C58 = saved_scene; memcpy(ps1ram + REC, saved, SIZE);
}
