/* DATA-OK: synthetic stage-object records (seeded bytes), no game data. */
/* Behaviour tests of the D16 named-macro stores of m7-stgapply12 r1 (the cast word and halfword stores turned into STG_SET_BYTE_PAIR /
 * STG_SET_BYTE_QUAD, include/ovl/stgrec.h). Each function below runs on a seeded record; the fields its macro writes must hold the macro's
 * values, every byte the function does not write must be unchanged, and a negative control (a model that writes only half of the macro's
 * fields, the narrower store the cast once spelled) must disagree with the result.
 *   - st00 St00_set_paired_effect_timer: f0C = 0xF4, f0D = 1 (STG_SET_BYTE_PAIR, the halfword 0x01F4), state + 1.
 *   - st00 St00_init_rise_set_scene_obj_mode_1: f0C..f0F = 0 (STG_SET_BYTE_QUAD), state + 1; the record at D_800C4C94 gets f09 = 1, state = 0.
 *   - st06 St06_setup_intro_scene_cues: f0B = state = 0, f0C..f0F = 0, fA4 written; Camera_init_scene_motion(0, 0, 0) then Pool_apply_flags(0x56, 0x80).
 *   - st06 St06_init_scene_selection_cues: fA4 written, f0B = state = f07 = 0, f0C..f0F = 0, f06 = the flag search's index, then
 *     St06_collect_flags_243_to_245_mask ORs f05 with the mask of flags 0x243..0x245; Pool_apply_flags(0x56, 5). Each pass sets its
 *     own flag state through ft_hook_Sce_flag_test (none, each single flag, two, all three), restored afterwards.
 * The intro case writes the script global D_800BC7F0[0] (checked nonzero from a zero start); both st06 cases save and restore it.
 * The callees Camera_init_scene_motion and Pool_apply_flags are the generic doubles (ft_gen_hook), which log their kind and arguments. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include <string.h>

void st00__St00_set_paired_effect_timer(StgRec *rec);
void st00__St00_init_rise_set_scene_obj_mode_1(StgRec *rec);
void __real_st06__St06_setup_intro_scene_cues(StgRec *r);
void st06__St06_init_scene_selection_cues(StgRec *r);
extern u32 D_800C4C94;
extern u32 D_800BC7F0[];

#define REC 0x1c0000u
#define OTHER 0x1c0200u
#define RSIZE 0x100u

static int kinds[8], ncall;
static long long args[8][3];

static long long logger(int kind, long long a, long long b, long long c) {
    if (ncall < 8) {
        kinds[ncall] = kind;
        args[ncall][0] = a;
        args[ncall][1] = b;
        args[ncall][2] = c;
    }
    ncall++;
    return 0;
}

/* the scene flags 0x243..0x245 of the selection case: bit 0, 1, 2 of flag_mask; every other flag reads clear */
static unsigned flag_mask;

static s32 flag_query(u32 n) {
    if (n >= 0x243 && n <= 0x245) {
        return (flag_mask >> (n - 0x243)) & 1;
    }
    return 0;
}

static void seed(unsigned off, unsigned salt) {
    unsigned i;
    for (i = 0; i < RSIZE; i++) {
        ps1ram[off + i] = (u8)(0x31 + salt + i * 11);
    }
}

/* the bytes [lo, hi) of the record may differ from the seed; every other byte must equal it */
static int unchanged_except(const u8 *before, unsigned off, const unsigned (*skip)[2], int nskip) {
    unsigned i;
    int k;
    for (i = 0; i < RSIZE; i++) {
        int sk = 0;
        for (k = 0; k < nskip; k++) {
            if (i >= skip[k][0] && i < skip[k][1]) {
                sk = 1;
            }
        }
        if (!sk && ps1ram[off + i] != before[i]) {
            return 0;
        }
    }
    return 1;
}

/* negative control: the half-width model (only the first half of the macro's fields written) must not match the result */
static int half_model_differs(const u8 *before, unsigned first, unsigned n, const u8 *vals) {
    unsigned i;
    u8 model[4];
    for (i = 0; i < n; i++) {
        model[i] = i < n / 2 ? vals[i] : before[first + i];
    }
    return memcmp(model, ps1ram + REC + first, n) != 0;
}

static void case_paired_timer(unsigned s) {
    static const u8 vals[2] = {0xF4, 0x01};
    static const unsigned skip[][2] = {{0x0A, 0x0B}, {0x0C, 0x0E}};
    u8 before[RSIZE];
    seed(REC, s * 17);
    memcpy(before, ps1ram + REC, RSIZE);
    st00__St00_set_paired_effect_timer((StgRec *)(ps1ram + REC));
    FT_CHECK(ps1ram[REC + 0x0C] == 0xF4 && ps1ram[REC + 0x0D] == 0x01); /* PS1-layout: f0C, f0D */
    FT_CHECK(ps1ram[REC + 0x0A] == (u8)(before[0x0A] + 1)); /* PS1-layout: state */
    FT_CHECK(unchanged_except(before, REC, skip, 2));
    FT_CHECK(half_model_differs(before, 0x0C, 2, vals) || before[0x0D] == 0x01);
}

static void case_rise_mode_1(unsigned s) {
    static const u8 vals[4] = {0, 0, 0, 0};
    static const unsigned skip[][2] = {{0x0A, 0x0B}, {0x0C, 0x10}};
    static const unsigned skip_other[][2] = {{0x09, 0x0B}};
    u8 before[RSIZE], before_other[RSIZE];
    u32 saved = D_800C4C94;
    seed(REC, s * 13);
    seed(OTHER, s * 29 + 5);
    memcpy(before, ps1ram + REC, RSIZE);
    memcpy(before_other, ps1ram + OTHER, RSIZE);
    D_800C4C94 = PS1_KSEG0_BASE + OTHER;
    st00__St00_init_rise_set_scene_obj_mode_1((StgRec *)(ps1ram + REC));
    D_800C4C94 = saved;
    FT_CHECK(ps1ram[REC + 0x0C] == 0 && ps1ram[REC + 0x0D] == 0 && ps1ram[REC + 0x0E] == 0 && ps1ram[REC + 0x0F] == 0); /* PS1-layout */
    FT_CHECK(ps1ram[REC + 0x0A] == (u8)(before[0x0A] + 1)); /* PS1-layout: state */
    FT_CHECK(ps1ram[OTHER + 0x09] == 1 && ps1ram[OTHER + 0x0A] == 0); /* PS1-layout: f09, state */
    FT_CHECK(unchanged_except(before, REC, skip, 2));
    FT_CHECK(unchanged_except(before_other, OTHER, skip_other, 1));
    FT_CHECK(half_model_differs(before, 0x0C, 4, vals));
}

static void case_intro_cues(unsigned s) {
    static const u8 vals[4] = {0, 0, 0, 0};
    static const unsigned skip[][2] = {{0x0A, 0x10}, {0xA4, 0xA8}};
    u8 before[RSIZE];
    FtGenHook *old = ft_gen_hook;
    seed(REC, s * 7 + 3);
    memcpy(before, ps1ram + REC, RSIZE);
    ncall = 0;
    u32 saved_script = D_800BC7F0[0];
    D_800BC7F0[0] = 0;
    ft_gen_hook = logger;
    __real_st06__St06_setup_intro_scene_cues((StgRec *)(ps1ram + REC));
    ft_gen_hook = old;
    FT_CHECK(D_800BC7F0[0] != 0); /* the intro script pointer was stored */
    D_800BC7F0[0] = saved_script;
    FT_CHECK(ps1ram[REC + 0x0A] == 0 && ps1ram[REC + 0x0B] == 0); /* PS1-layout: state, f0B */
    FT_CHECK(ps1ram[REC + 0x0C] == 0 && ps1ram[REC + 0x0D] == 0 && ps1ram[REC + 0x0E] == 0 && ps1ram[REC + 0x0F] == 0); /* PS1-layout */
    FT_CHECK(ncall == 2 && kinds[0] == FTG_E6C0 && args[0][0] == 0 && args[0][1] == 0 && args[0][2] == 0);
    FT_CHECK(ncall == 2 && kinds[1] == FTG_EE90 && args[1][0] == 0x56 && args[1][1] == 0x80);
    FT_CHECK(unchanged_except(before, REC, skip, 2));
    FT_CHECK(half_model_differs(before, 0x0C, 4, vals));
}

static void case_selection_cues(unsigned s) {
    static const u8 vals[4] = {0, 0, 0, 0};
    /* the masks of passes 0..7: none, each single flag, two, all three (and two again) */
    static const unsigned masks[8] = {0, 1, 2, 4, 3, 6, 7, 5};
    /* the bytes the function and its two callees write: f05 (the flag mask OR), f06 (flag search), f07, state..f0F, fA4 */
    static const unsigned skip[][2] = {{0x05, 0x08}, {0x0A, 0x10}, {0xA4, 0xA8}};
    unsigned m = masks[s & 7];
    int want_f06 = (m & 1) ? 0 : (m & 2) ? 1 : (m & 4) ? 2 : -1;
    u8 before[RSIZE];
    FtGenHook *old = ft_gen_hook;
    FtFlagQuery *old_flag = ft_hook_Sce_flag_test;
    u32 saved_script = D_800BC7F0[0];
    seed(REC, s * 19 + 1);
    memcpy(before, ps1ram + REC, RSIZE);
    ncall = 0;
    flag_mask = m;
    ft_gen_hook = logger;
    ft_hook_Sce_flag_test = flag_query;
    st06__St06_init_scene_selection_cues((StgRec *)(ps1ram + REC));
    ft_hook_Sce_flag_test = old_flag;
    ft_gen_hook = old;
    FT_CHECK(D_800BC7F0[0] == saved_script); /* this case does not write the script global */
    D_800BC7F0[0] = saved_script;
    FT_CHECK(ps1ram[REC + 0x0A] == 0 && ps1ram[REC + 0x0B] == 0 && ps1ram[REC + 0x07] == 0); /* PS1-layout: state, f0B, f07 */
    FT_CHECK(ps1ram[REC + 0x0C] == 0 && ps1ram[REC + 0x0D] == 0 && ps1ram[REC + 0x0E] == 0 && ps1ram[REC + 0x0F] == 0); /* PS1-layout */
    FT_CHECK(ps1ram[REC + 0x05] == (u8)(before[0x05] | m)); /* PS1-layout: f05, the expected mask byte */
    FT_CHECK(ps1ram[REC + 0x06] == (u8)want_f06); /* PS1-layout: f06, the first set flag's index or -1 */
    FT_CHECK(ncall == 1 && kinds[0] == FTG_EE90 && args[0][0] == 0x56 && args[0][1] == 5);
    FT_CHECK(unchanged_except(before, REC, skip, 3));
    FT_CHECK(half_model_differs(before, 0x0C, 4, vals));
}

void functest_stgapply12_d16(void) {
    u8 saved[0x300];
    unsigned s;
    memcpy(saved, ps1ram + REC, sizeof saved);
    for (s = 0; s < 4; s++) {
        case_paired_timer(s);
        case_rise_mode_1(s);
        case_intro_cues(s);
    }
    for (s = 0; s < 8; s++) {
        case_selection_cues(s);
    }
    memcpy(ps1ram + REC, saved, sizeof saved);
}
