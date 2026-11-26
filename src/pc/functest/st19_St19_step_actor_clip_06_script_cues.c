/* DATA-OK: synthetic state records and stage-selector boundary values. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__St19_step_actor_clip_06_script_cues(StgRec *);
extern s32 D_800C4C58;
static u8 *active;
static u8 initial[sizeof(StgRec)], at_step[sizeof(StgRec)];
static s32 stage;
static u8 callback_state;
static int phase;
static long long animate(int kind, long long a, long long b, long long c) {
    FT_CHECK(phase == 0 && kind == FTG_22A8);
    FT_CHECK((u8 *)(intptr_t)a == active && b == 6 && c == 0);
    FT_CHECK(memcmp(active, initial, sizeof initial) == 0);
    active[0xA] = callback_state;
    active[0xD] = 0x7F;
    D_800C4C58 = stage;
    phase = 1;
    return 0;
}
static void step(void *rec, void *sub, s32 mode) {
    FT_CHECK(phase == (initial[0xA] == 0 ? 1 : 0));
    FT_CHECK(rec == active && sub == active + 0x4E0 && mode == 15);
    FT_CHECK(memcmp(active, at_step, sizeof at_step) == 0);
    active[0x4E0] = 0x91;
    phase = 2;
}
void functest_st19_St19_step_actor_clip_06_script_cues(void) {
    static const s32 stages[] = {-1, 9, 10, 11, 29, 30, 31, 0x1000000A};
    static const unsigned offsets[] = {0x170000, 0x184000};
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    s32 oldstage = D_800C4C58;
    FtGenHook *oldgen = ft_gen_hook;
    FtSt19SubStep *oldstep = ft_hook_st19_Stg_init_script_pair_cursor;
    unsigned place, state, selector, variant, i;
    ft_gen_hook = animate;
    ft_hook_st19_Stg_init_script_pair_cursor = step;
    for (place = 0; place < sizeof offsets / sizeof offsets[0]; place++) {
        active = ps1ram + offsets[place];
        memcpy(saved, active, sizeof saved);
        for (state = 0; state < 256; state++) for (selector = 0; selector < 8; selector++) for (variant = 0; variant < 2; variant++) {
            int runs;
            for (i = 0; i < sizeof initial; i++) initial[i] = (u8)(i * 13 + state + 5);
            initial[0xA] = state;
            initial[0xD] = 0x89;
            stage = stages[selector];
            callback_state = variant ? 255 : 1;
            D_800C4C58 = state == 0 ? (stage == 10 ? 0 : 10) : stage;
            memcpy(at_step, initial, sizeof at_step);
            if (state == 0) {
                at_step[0xD] = 0;
                at_step[0xA] = (u8)(callback_state + 1);
            }
            runs = stage == 10 || stage == 30;
            memcpy(expected, at_step, sizeof expected);
            if (runs) expected[0x4E0] = 0x91;
            memcpy(active, initial, sizeof initial);
            phase = 0;
            st19__St19_step_actor_clip_06_script_cues((StgRec *)active);
            FT_CHECK(phase == (runs ? 2 : (state == 0 ? 1 : 0)));
            FT_CHECK(D_800C4C58 == stage);
            FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
        }
        memcpy(active, saved, sizeof saved);
    }
    D_800C4C58 = oldstage;
    ft_gen_hook = oldgen;
    ft_hook_st19_Stg_init_script_pair_cursor = oldstep;
}
