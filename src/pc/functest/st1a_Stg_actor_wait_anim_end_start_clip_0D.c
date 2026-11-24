/* DATA-OK: synthetic actor images and an independent instruction-derived model.
 * ASM reads signed byte +A7, calls 322A8(actor, 13, 0) when nonzero,
 * then reloads and increments byte +A. Otherwise it calls 32488(actor).
 * The recording callees change both bytes to expose pre-call caching. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st1a__Stg_actor_wait_anim_end_start_clip_0D(StgRec *);
#define REC 0x1e0000u
#define SIZE 0x200u
static u8 initial[SIZE], expected[SIZE];
static unsigned calls, selected, callback_state, callback_flag;

static long long hook(int kind, long long a, long long b, long long c) {
    u8 *actor = (u8 *)(intptr_t)a;
    FT_CHECK(actor == ps1ram + REC);
    FT_CHECK(kind == (selected ? FTG_22A8 : FTG_2488));
    FT_CHECK(b == (selected ? 13 : 0) && c == 0);
    ++calls;
    /* PS1-layout: state +0xA, flag +0xA7, fixture marker +0x1FF. */
    actor[10] = (u8)callback_state;
    actor[0xa7] = (u8)callback_flag;
    actor[0x1ff] ^= 0x5a;
    return 0;
}

void functest_st1a_Stg_actor_wait_anim_end_start_clip_0D(void) {
    u8 saved[SIZE];
    unsigned n, i, cached_diff = 0, flag_diff = 0, wrap_cases = 0;
    memcpy(saved, ps1ram + REC, SIZE);
    FT_CHECK(ft_gen_hook == NULL);
    ft_gen_hook = hook;
    /* All 256 flag values and all 256 initial counter values. */
    for (n = 0; n < 65536; ++n) {
        for (i = 0; i < SIZE; ++i) initial[i] = (u8)(i * 29u + n * 7u);
        initial[0xa7] = (u8)(n >> 8);
        initial[10] = (u8)n;
        selected = initial[0xa7] != 0;
        callback_state = (n * 17u + (n >> 8) + 3u) & 255;
        callback_flag = selected ? 0 : 0x80;
        /* Model the helper effects, then the instruction's post-call reload. */
        memcpy(expected, initial, SIZE);
        expected[10] = (u8)(callback_state + selected);
        expected[0xa7] = (u8)callback_flag;
        expected[0x1ff] ^= 0x5a;
        calls = 0;
        memcpy(ps1ram + REC, initial, SIZE);
        st1a__Stg_actor_wait_anim_end_start_clip_0D((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 1);
        FT_CHECK(memcmp(expected, ps1ram + REC, SIZE) == 0);
        cached_diff += selected && (u8)(initial[10] + 1u) != expected[10];
        flag_diff += selected != (callback_flag != 0);
        wrap_cases += selected && callback_state == 255;
    }
    ft_gen_hook = NULL;
    FT_CHECK(cached_diff > 60000 && flag_diff == 65536 && wrap_cases == 255);
    memcpy(ps1ram + REC, saved, SIZE);
}
