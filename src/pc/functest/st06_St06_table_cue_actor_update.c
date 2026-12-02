/* DATA-OK: synthetic table/records and an instruction-order model of the 116-byte driver. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "r4.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st06__St06_table_cue_actor_update(ObjHdr *);
extern u32 St06_table_cue_actor_mode_handlers[];
static u8 *active;
static u8 initial[sizeof(StgRec)], after_handler[sizeof(StgRec)], before_final[sizeof(StgRec)];
static unsigned selected, control;
static int phase;

static void handler(unsigned index, StgRec *rec) {
    FT_CHECK(index == selected && phase == 0 && (u8 *)rec == active);
    FT_CHECK(memcmp(active, initial, sizeof initial) == 0);
    active[0xD] = control;
    active[9] = 0xFA;
    active[0x4E0] = (u8)(0xA5 + selected);
    phase = 1;
}
static void handler0(StgRec *r) { handler(0, r); }
static void handler1(StgRec *r) { handler(1, r); }
static void handler2(StgRec *r) { handler(2, r); }
static void handler3(StgRec *r) { handler(3, r); }
_Static_assert(__builtin_types_compatible_p(__typeof__(&handler0), StgFn *), "table adapter type");
_Static_assert(__builtin_types_compatible_p(__typeof__(&handler1), StgFn *), "table adapter type");
_Static_assert(__builtin_types_compatible_p(__typeof__(&handler2), StgFn *), "table adapter type");
_Static_assert(__builtin_types_compatible_p(__typeof__(&handler3), StgFn *), "table adapter type");
static Ps1FnEntry entries[] = {
    {0, (void (*)(void))handler0}, {0, (void (*)(void))handler1},
    {0, (void (*)(void))handler2}, {0, (void (*)(void))handler3}
};
static const char *const names[] = {"handler0", "handler1", "handler2", "handler3"};
static const Ps1FnTable table = {entries, names, 4, NULL, 0};

static long long animate(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_2488 && phase == 1 && control == 0);
    FT_CHECK((u8 *)(intptr_t)a == active && b == 0 && c == 0);
    FT_CHECK(memcmp(active, after_handler, sizeof after_handler) == 0);
    active[0xD] = 37;
    active[0x4E1] = 0x5A;
    phase = 2;
    return 0;
}
static void final_step(void *rec, void *sub) {
    FT_CHECK(rec == active && sub == active + 0x4E0);
    FT_CHECK(phase == (control == 0 ? 2 : 1));
    FT_CHECK(memcmp(active, before_final, sizeof before_final) == 0);
    active[0x4E2] = 0x72;
    phase = 3;
}
void functest_st06_St06_table_cue_actor_update(void) {
    static const unsigned offsets[] = {0x170000, 0x184000};
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    u32 oldtable[4];
    FtGenHook *oldgen = ft_gen_hook;
    FtSt06SubStep *oldfinal = ft_hook_st06_Stg_step_model_row_halfword_script_pair_2A_40;
    unsigned place, i;
    memcpy(oldtable, St06_table_cue_actor_mode_handlers, sizeof oldtable);
    for (i = 0; i < 4; i++) {
        entries[i].addr = PS1_A(ps1ram + 0x10020 + i * 4);
        St06_table_cue_actor_mode_handlers[i] = entries[i].addr;
    }
    pc_r4_install(&table);
    ft_gen_hook = animate;
    ft_hook_st06_Stg_step_model_row_halfword_script_pair_2A_40 = final_step;
    for (place = 0; place < sizeof offsets / sizeof offsets[0]; place++) {
        active = ps1ram + offsets[place];
        memcpy(saved, active, sizeof saved);
        for (selected = 0; selected < 4; selected++) for (control = 0; control < 256; control++) {
            for (i = 0; i < sizeof initial; i++) initial[i] = (u8)(i * 19 + control + 11);
            initial[9] = selected;
            initial[0xD] = control == 0 ? 1 : 0; /* decision must reload after the handler */
            memcpy(after_handler, initial, sizeof initial);
            after_handler[0xD] = control;
            after_handler[9] = 0xFA;
            after_handler[0x4E0] = (u8)(0xA5 + selected);
            memcpy(before_final, after_handler, sizeof before_final);
            if (control == 0) {
                before_final[0xD] = 37;
                before_final[0x4E1] = 0x5A;
            }
            memcpy(expected, before_final, sizeof expected);
            expected[0x4E2] = 0x72;
            memcpy(active, initial, sizeof initial);
            phase = 0;
            st06__St06_table_cue_actor_update((ObjHdr *)active);
            FT_CHECK(phase == 3);
            FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
        }
        memcpy(active, saved, sizeof saved);
    }
    memcpy(St06_table_cue_actor_mode_handlers, oldtable, sizeof oldtable);
    ft_gen_hook = oldgen;
    ft_hook_st06_Stg_step_model_row_halfword_script_pair_2A_40 = oldfinal;
    pc_r4_install(NULL);
}
