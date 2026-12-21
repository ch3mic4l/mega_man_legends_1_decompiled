/* DATA-OK: synthetic stage-object records (seeded bytes), no game data. */
/* Behaviour tests of the D16 named-macro stores of m7-stgapply17 r1: the cast word and halfword stores over byte fields that
 * m7-stgapply12 r1 turned into STG_SET_BYTE_PAIR / STG_SET_BYTE_QUAD / STG_SET_BYTE_PAIR_HALF / STG_SET_HALF_BYTE_BYTE
 * (include/ovl/stgrec.h, include/ps1ops.h) and took back for want of a test. Each case below drives the path that holds the
 * converted store on seeded records: the fields the macro writes must hold the macro's values, the other bytes of the record's
 * first 0x10 (and of the macro's area) the function does not write must be unchanged, and a negative control (the seeded
 * bytes the store replaces) must differ from the result, so that a macro which leaves one of its fields unwritten fails.
 *   - st00 St00_step_actor_contact_dispatch: group flag mask 0x01 with f09 0 / 1 / 2 / 3 (f08..f0B, state + f0B); the handler row D_8011C00C is a
 *     logged stand-in (pc_r4_install). st00 St00_apply_hit_damage: a lethal hit (state + f0B), the sound through ft_hook_Sound_queue_command_at.
 *   - st06 St06_step_stage_flag_607_turn steps 3 and 4 and St06_step_timed_actor_mode_flag_609 steps 0 and 1 (the counter halfword f08/f09 minus 1, STG_SET_BYTE_PAIR_HALF),
 *     with counters 1 (the zero branch), 2, 0x100, 0x1234 and 0; St06_step_load_variant_scene_script step 1, St06_select_scene_script_by_flag_629 (both flag-0x629 arms) and
 *     St06_step_actor_effect_burst step 2 (the record from Pool_take_class20_actor, ft_hook_st08_hit; NULL once): f0C..f0F (and f08..f0B).
 *   - st08 Stg_step_actor_introduction step 1: the player's f0C..f0F once Actor_end_check answers 1 (and untouched when it answers 0).
 *   - st09 St09_mode_actor_run: flag masks 0x40 (f09 >= 2, not 6, f80 <= 0xAFC8), 0x80 and 0x01 (state + f0B); the handler row D_8011DEBC
 *     is the stand-in.
 *   - st0b St0b_step_lake_scene_intro step 0, St0b_step_entry_scene_table_switch step 2 (f0C..f0F) and St0b_step_timed_matrix_spin (f20 = 0x1000, f22 = f23 = 0; f20 is checked
 *     where no later store replaces it, f3 4 and 5); st0d St0d_step_boat_repair_scene_start step 0 and Stg_step_boat_shop_opening step 3 (f0C..f0F).
 * The generic callees are the logged doubles (ft_gen_hook with ft_st1a_wrap); Actor_end_check and Cd_is_reading answer as each case
 * needs. ps1ram, the player record and the script globals are saved first and restored at the end. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "plwork.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st00__St00_step_actor_contact_dispatch(StgRec *rec);
s32 st00__St00_apply_hit_damage(StgRec *rec);
void st06__St06_step_stage_flag_607_turn(StgRec *r);
void st06__St06_step_timed_actor_mode_flag_609(StgRec *r);
void st06__St06_step_load_variant_scene_script(StgRec *r);
void __real_st06__St06_select_scene_script_by_flag_629(StgRec *r);
void st06__St06_step_actor_effect_burst(StgRec *r);
void st08__Stg_step_actor_introduction(StgRec *r, u32 unused);
void st09__St09_mode_actor_run(StgRec *r);
void st0b__St0b_step_lake_scene_intro(StgRec *r);
void st0b__St0b_step_entry_scene_table_switch(StgRec *r);
void st0b__St0b_step_timed_matrix_spin(StgRec *rec);
void st0d__St0d_step_boat_repair_scene_start(StgRec *rec);
void st0d__Stg_step_boat_shop_opening(StgRec *rec);
extern u32 D_800BC7F0[];
extern s16 Fade_timer;

#define REC 0x1c0000u
#define OTHER 0x1c0800u
#define RSIZE 0x500u
#define HADDR (PS1_KSEG0_BASE + 0x12000u)
#define T_ST00 0x11C00Cu /* D_8011C00C, st00's handler row (PS1-layout: ps1ram offsets of the overlay window) */
#define T_ST09 0x11DEBCu /* D_8011DEBC, st09's handler row */
#define ST06_D 0x12BE98u /* St06_spawned_slot_4_actor, st06's linked record word */
#define ST09_CNT 0x11E948u /* St09_ground_offset_group_last_ticks / St09_ground_offset_group_timers, st09's byte pairs */

#define NLOG 32 /* the logger stores the first NLOG calls; ncall counts them all */
static int kinds[NLOG], ncall, handled, ret_42238, sce_629;
static long long args[NLOG][3];
static u8 seedrec[RSIZE], seedoth[RSIZE];

static long long logger(int kind, long long a, long long b, long long c) {
    if (ncall < NLOG) {
        kinds[ncall] = kind;
        args[ncall][0] = a;
        args[ncall][1] = b;
        args[ncall][2] = c;
    }
    ncall++;
    return kind == FTG_42238 ? ret_42238 : 0;
}
static long long st08_hook(int kind, long long a, long long b, long long c) {
    (void)a, (void)b, (void)c;
    return kind == FTG_ST08_31418 ? (long long)(intptr_t)(ret_42238 ? ps1ram + OTHER : NULL) : 0;
}
static s32 cd_ready(void) { return 1; }
static s32 flag_query(u32 n) { return n == 0x629 ? sce_629 : 0; }
static void sound(s16 id, void *pos) { (void)pos; logger(0xA050, id, 0, 0); }
static void handler(StgRec *r) { handled++; FT_CHECK((u8 *)r == ps1ram + REC); }
static const Ps1FnEntry handlers[] = {{HADDR, (void (*)(void))handler}};
static const char *const names[] = {"stgapply17_handler"};
static const Ps1FnTable table = {handlers, names, 1, NULL, 0};

static void w16(u32 o, u16 v) { memcpy(ps1ram + o, &v, 2); }
static void w32(u32 o, u32 v) { memcpy(ps1ram + o, &v, 4); }
static u16 r16(u32 o) { u16 v; memcpy(&v, ps1ram + o, 2); return v; }

static void seed(unsigned salt) {
    unsigned i;
    for (i = 0; i < RSIZE; i++) {
        ps1ram[REC + i] = (u8)(0x31 + salt + i * 11);
        ps1ram[OTHER + i] = (u8)(0x57 + salt * 3 + i * 7);
    }
    memcpy(seedrec, ps1ram + REC, RSIZE);
    memcpy(seedoth, ps1ram + OTHER, RSIZE);
    for (i = 0; i < NLOG; i++) {
        kinds[i] = -1; /* no stale entry of the previous case can match a kind */
    }
    memset(args, 0, sizeof args);
    ncall = 0;
    handled = 0;
}

/* the log holds at least n calls and did not overflow: guards every kinds[i] / args[i] read with i < n */
static int logged(int n) { return ncall >= n && ncall <= NLOG; }
/* the last logged call's kind, or -1 when there is none or the log overflowed */
static int last_kind(void) { return logged(1) ? kinds[ncall - 1] : -1; }

/* bytes [0, 0x10) of the record: the ones whose bit is set in `written` may differ from the seed, the others must equal it */
static int head_kept(u32 base, const u8 *before, unsigned written) {
    unsigned i;
    for (i = 0; i < 0x10; i++) {
        if (!(written >> i & 1) && ps1ram[base + i] != before[i]) {
            return 0;
        }
    }
    return 1;
}
/* the macro's bytes [first, first + n) hold vals, and (negative control) the seeded bytes there differ from them; a macro, so that
 * a failure names the case's line */
#define macro_bytes(base, before, first, n, vals)                                    \
    do {                                                                             \
        FT_CHECK(memcmp(ps1ram + (base) + (first), (vals), (n)) == 0);               \
        FT_CHECK(memcmp((before) + (first), (vals), (n)) != 0);                      \
    } while (0)
static int called(int kind) {
    int i;
    if (!logged(1)) {
        return 0; /* no call, or more than NLOG: a missing or extra call fails the check */
    }
    for (i = 0; i < ncall; i++) {
        if (kinds[i] == kind) {
            return 1;
        }
    }
    return 0;
}

static const u8 zero4[4] = {0, 0, 0, 0};
#define B(o) (1u << (o))

static void case_st00_contact(unsigned s) {
    unsigned f09 = s & 3;
    StgRec *r = (StgRec *)(ps1ram + REC);
    unsigned k;
    seed(s);
    for (k = 0; k < 4; k++) {
        w32(T_ST00 + 4 * k, HADDR);
    }
    ps1ram[REC + 9] = (u8)f09;
    w16(REC + 0x348, (u16)(0x01 | (s & 4 ? 0x10 : 0) | (s & 8 ? 0x0100 : 0))); /* PS1-layout: group flags, mask 0x40 and 0x02 clear */
    w16(REC + 0x352, (u16)(s & 4 ? 0 : 5));
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st00__St00_step_actor_contact_dispatch(r);
    FT_CHECK(handled == 1);
    FT_CHECK(ps1ram[REC + 0x0A] == 0 && ps1ram[REC + 0x0B] == 0); /* PS1-layout: state, f0B (STG_SET_BYTE_PAIR) */
    FT_CHECK(seedrec[0x0A] != 0 || seedrec[0x0B] != 0);
    FT_CHECK(r16(REC + 0x348) == (u16)(s & 8 ? 0x0100 : 0)); /* masks 0x01 and 0x10 cleared */
    FT_CHECK(r16(REC + 0x352) == (u16)(s & 4 ? 0 : 4));
    if (f09 == 0) {
        FT_CHECK(ps1ram[REC + 9] == 1);
        FT_CHECK(head_kept(REC, seedrec, B(9) | B(0xA) | B(0xB)));
    } else if (f09 == 1) {
        FT_CHECK(ps1ram[REC + 2] == 3 && ps1ram[REC + 3] == 0x40);
        macro_bytes(REC, seedrec, 8, 4, zero4); /* f08..f0B (STG_SET_BYTE_QUAD) */
        FT_CHECK(head_kept(REC, seedrec, B(2) | B(3) | B(8) | B(9) | B(0xA) | B(0xB)));
    } else {
        FT_CHECK(ps1ram[REC + 9] == f09);
        FT_CHECK(head_kept(REC, seedrec, B(0xA) | B(0xB)));
    }
}

static void case_st00_hit(unsigned s) {
    seed(s + 40);
    w32(REC + 0x35C, 0x08000000u | (0x10 + s)); /* PS1-layout: a hit mode and a damage above the health */
    w16(REC + 0x6E, (u16)(s & 1 ? 0x10 + s : 3));
    memcpy(seedrec, ps1ram + REC, RSIZE);
    ft_hook_Sound_queue_command_at = sound;
    st00__St00_apply_hit_damage((StgRec *)(ps1ram + REC));
    ft_hook_Sound_queue_command_at = NULL;
    FT_CHECK(ncall == 1 && kinds[0] == 0xA050 && args[0][0] == 0xA3);
    FT_CHECK(ps1ram[REC + 9] == 1);
    macro_bytes(REC, seedrec, 0x0A, 2, zero4); /* state, f0B (STG_SET_BYTE_PAIR) */
    FT_CHECK(head_kept(REC, seedrec, B(9) | B(0xA) | B(0xB)));
    FT_CHECK(r16(REC + 0x15E) == 0x7FFF);
}

/* the counter halfword f08/f09 minus 1 (STG_SET_BYTE_PAIR_HALF), st06 St06_step_stage_flag_607_turn steps 3 and 4 */
static void case_st06_timer(unsigned s) {
    static const u16 counts[5] = {1, 2, 0x100, 0x1234, 0};
    u16 c = counts[s % 5], next = (u16)(c - 1);
    unsigned step = 3 + (s / 5) % 2;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u16 rot = pl->savedRot.y;
    seed(s + 7);
    ps1ram[REC + 2] = (u8)step;
    w16(REC + 8, c);
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st06__St06_step_stage_flag_607_turn((StgRec *)(ps1ram + REC));
    if (next == 0) {
        static const u8 pair[2] = {0x10, 0};
        FT_CHECK(ps1ram[REC + 2] == step + 1);
        if (step == 3) {
            FT_CHECK(memcmp(ps1ram + REC + 8, pair, 2) == 0 && pl->f448 == 0xD);
        } else {
            FT_CHECK(r16(REC + 8) == 0 && pl->f448 == 0x30 && ncall == 1 && kinds[0] == FTG_DCD0 && args[0][0] == 0x608);
        }
    } else {
        u8 want[2] = {(u8)next, (u8)(next >> 8)};
        macro_bytes(REC, seedrec, 8, 2, want);
        FT_CHECK(ps1ram[REC + 2] == step);
        if (step == 4) {
            FT_CHECK(pl->savedRot.y == ((rot - 0x30) & 0xFFF));
        }
    }
    FT_CHECK(head_kept(REC, seedrec, B(2) | B(8) | B(9)));
}

/* st06 St06_step_timed_actor_mode_flag_609 steps 0 and 1 */
static void case_st06_remaining(unsigned s) {
    static const u16 counts[5] = {1, 2, 0x100, 0x1234, 0};
    unsigned step = s < 5 ? 1 : 0;
    u16 c = step ? counts[s % 5] : 0x0258, next = (u16)(c - 1);
    u8 want[2] = {(u8)next, (u8)(next >> 8)};
    u32 saved_d;
    memcpy(&saved_d, ps1ram + ST06_D, 4);
    seed(s + 11);
    w32(ST06_D, PS1_KSEG0_BASE + OTHER);
    ps1ram[REC + 2] = (u8)step;
    w16(REC + 8, c);
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st06__St06_step_timed_actor_mode_flag_609((StgRec *)(ps1ram + REC));
    memcpy(ps1ram + ST06_D, &saved_d, 4);
    macro_bytes(REC, seedrec, 8, 2, want);
    if (next == 0) {
        FT_CHECK(ps1ram[REC + 2] == step + 2 - (step == 1));
        FT_CHECK(ps1ram[OTHER + 9] == 2 && ps1ram[OTHER + 0xA] == 0 && ps1ram[OTHER + 0xB] == 0);
    } else {
        FT_CHECK(ps1ram[REC + 2] == 1);
        FT_CHECK(memcmp(ps1ram + OTHER, seedoth, 0x10) == 0);
    }
    FT_CHECK(head_kept(REC, seedrec, B(2) | B(8) | B(9)));
}

static void case_st06_variant(unsigned s) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    seed(s + 13);
    ps1ram[REC + 5] = 1;
    ps1ram[REC + 0x0B] = (u8)(s & 3);
    memcpy(seedrec, ps1ram + REC, RSIZE);
    ft_hook_cd_ready = cd_ready;
    st06__St06_step_load_variant_scene_script((StgRec *)(ps1ram + REC));
    ft_hook_cd_ready = NULL;
    macro_bytes(REC, seedrec, 0x0C, 4, zero4); /* f0C..f0F (STG_SET_BYTE_QUAD) */
    FT_CHECK(ps1ram[REC + 0x0A] == 0 && ps1ram[REC + 5] == 0 && ps1ram[REC + 4] == (u8)(seedrec[4] + 1));
    FT_CHECK(pl->kind == 3 && pl->f09 == 0 && !(pl->f00 & 2));
    FT_CHECK(ncall == 3 && kinds[0] == FTG_E6C0 && kinds[1] == FTG_EC0C && kinds[2] == FTG_F070);
    FT_CHECK(head_kept(REC, seedrec, B(4) | B(5) | B(0xA) | 0xF000u));
}

static void case_st06_scene(unsigned s) {
    FtFlagQuery *old_flag = ft_hook_Sce_flag_test;
    seed(s + 17);
    sce_629 = (int)(s & 1);
    ft_hook_Sce_flag_test = flag_query;
    __real_st06__St06_select_scene_script_by_flag_629((StgRec *)(ps1ram + REC));
    ft_hook_Sce_flag_test = old_flag;
    macro_bytes(REC, seedrec, 0x0C, 4, zero4);
    FT_CHECK(ps1ram[REC + 0x0A] == 0 && ps1ram[REC + 0x0B] == 0);
    FT_CHECK(logged(1) && kinds[0] == FTG_E6C0 && last_kind() == FTG_DA8C && args[ncall - 1][0] == 0x52C);
    FT_CHECK(head_kept(REC, seedrec, B(0xA) | B(0xB) | 0xF000u));
}

static void case_st06_burst(unsigned s) {
    seed(s + 19);
    ret_42238 = s != 3; /* pass 3: Pool_take_class20_actor answers NULL */
    ps1ram[REC + 9] = 2;
    memcpy(seedrec, ps1ram + REC, RSIZE);
    ft_hook_st08_hit = st08_hook;
    st06__St06_step_actor_effect_burst((StgRec *)(ps1ram + REC));
    ft_hook_st08_hit = NULL;
    FT_CHECK(ps1ram[REC + 0x0C] == (seedrec[0x0C] | 1));
    FT_CHECK(head_kept(REC, seedrec, B(0xC)));
    FT_CHECK(ncall == 1 && kinds[0] == FTG_47148);
    if (ret_42238) {
        FT_CHECK(ps1ram[OTHER] == 1 && ps1ram[OTHER + 2] == 0 && ps1ram[OTHER + 3] == 1 && ps1ram[OTHER + 4] == 1);
        macro_bytes(OTHER, seedoth, 8, 4, zero4); /* f08, f09, state, f0B */
        macro_bytes(OTHER, seedoth, 0x0C, 4, zero4); /* f0C..f0F */
        FT_CHECK(head_kept(OTHER, seedoth, B(0) | B(2) | B(3) | B(4) | 0xFF00u));
    } else {
        FT_CHECK(memcmp(ps1ram + OTHER, seedoth, RSIZE) == 0);
    }
}

static void case_st08_intro(unsigned s) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 plhead[0x10];
    unsigned i;
    seed(s + 23);
    for (i = 0; i < 0x10; i++) {
        ((u8 *)pl)[i] = (u8)(0x91 + s + i * 5); /* PS1-layout: the player's first 0x10 bytes */
    }
    memcpy(plhead, pl, 0x10);
    ret_42238 = (int)(s & 1);
    ps1ram[REC + 9] = 1;
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st08__Stg_step_actor_introduction((StgRec *)(ps1ram + REC), 0);
    FT_CHECK(ncall == 1 && kinds[0] == FTG_42238);
    if (ret_42238) {
        macro_bytes((u32)((u8 *)pl - ps1ram), plhead, 0x0C, 4, zero4); /* the player's f0C..f0F */
        FT_CHECK(pl->kind == 3 && pl->f09 == 0 && ps1ram[REC + 9] == 2);
        FT_CHECK(head_kept((u32)((u8 *)pl - ps1ram), plhead, B(8) | B(9) | 0xF000u));
    } else {
        FT_CHECK(memcmp(pl, plhead, 0x10) == 0 && ps1ram[REC + 9] == 1);
    }
    FT_CHECK(head_kept(REC, seedrec, B(9)));
}

static void case_st09_mode(unsigned s) {
    unsigned which = s % 3, i2;
    u16 flags = which == 0 ? 0x40 : which == 1 ? 0x80 : 0x01;
    unsigned f09 = which == 2 ? 6 : 2 + (s / 3) % 4; /* 2..5 for the 0x40 / 0x80 arms; 6 for the 0x01 arm (-> 7) */
    unsigned k;
    seed(s + 29);
    for (k = 0; k < 10; k++) {
        w32(T_ST09 + 4 * k, HADDR);
    }
    ps1ram[REC + 9] = (u8)f09;
    ps1ram[REC + 0x0D] = (u8)(s & 3);
    w32(REC + 0x80, 0x1000u + s);
    w16(REC + 0x348, flags); /* PS1-layout: tail flags */
    w16(REC + 0x352, 0);
    i2 = (s & 3) * 2;
    ps1ram[ST09_CNT + i2] = g_scratch[0]; /* the frame byte matches: no countdown */
    ps1ram[ST09_CNT + i2 + 1] = which == 1 ? 3 : 0;
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st09__St09_mode_actor_run((StgRec *)(ps1ram + REC));
    FT_CHECK(handled == 1);
    macro_bytes(REC, seedrec, 0x0A, 2, zero4); /* state, f0B (STG_SET_BYTE_PAIR) */
    FT_CHECK(ps1ram[REC + 9] == (which == 0 ? 5 : 7));
    FT_CHECK(r16(REC + 0x348) == 0);
    if (which == 0) {
        FT_CHECK(ps1ram[ST09_CNT + i2 + 1] == 0x96);
    }
    FT_CHECK(head_kept(REC, seedrec, B(9) | B(0xA) | B(0xB)));
}

static void case_st0b_entry(unsigned s) {
    seed(s + 31);
    ret_42238 = 0;
    ps1ram[REC + 5] = 0;
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st0b__St0b_step_lake_scene_intro((StgRec *)(ps1ram + REC));
    macro_bytes(REC, seedrec, 0x0C, 4, zero4);
    FT_CHECK(ps1ram[REC + 0x0A] == 0x80 && ps1ram[REC + 5] == 1);
    FT_CHECK(logged(2) && kinds[0] == FTG_EE90 && args[0][0] == 0x7E && args[0][1] == 0x80 && kinds[1] == FTG_E6C0);
    FT_CHECK(called(FTG_ENQ6) && called(FTG_DE84) && last_kind() == FTG_F070);
    FT_CHECK(head_kept(REC, seedrec, B(5) | B(0xA) | 0xF000u));
}

static void case_st0b_table(unsigned s) {
    s16 fade = Fade_timer;
    seed(s + 37);
    Fade_timer = 1;
    ps1ram[REC + 5] = 2;
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st0b__St0b_step_entry_scene_table_switch((StgRec *)(ps1ram + REC));
    Fade_timer = fade;
    macro_bytes(REC, seedrec, 0x0C, 4, zero4);
    FT_CHECK(ps1ram[REC + 5] == 3);
    FT_CHECK(logged(1) && kinds[0] == FTG_E6C0 && called(FTG_17C30) && last_kind() == FTG_F070);
    FT_CHECK(head_kept(REC, seedrec, B(5) | 0xF000u));
}

static void case_st0b_matrix(unsigned s) {
    unsigned f3 = 2 + s % 4;
    seed(s + 41);
    ps1ram[REC + 3] = (u8)f3;
    ps1ram[REC + 0x0A] = 0x80;
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st0b__St0b_step_timed_matrix_spin((StgRec *)(ps1ram + REC));
    macro_bytes(REC, seedrec, 0x22, 2, zero4); /* PS1-layout: f22, f23 (STG_SET_HALF_BYTE_BYTE), the matrix's m[1][2]: row 1 stays (0, m11, 0) under RotMatrixY */
    if (f3 >= 4) {
        FT_CHECK(r16(REC + 0x20) == 0x1000); /* f20: no later store replaces it */
        FT_CHECK(seedrec[0x20] != 0 || seedrec[0x21] != 0x10);
    }
    FT_CHECK(head_kept(REC, seedrec, B(9)));
}

static void case_st0d_shop(unsigned s) {
    seed(s + 43);
    ret_42238 = 0;
    ps1ram[REC + 5] = 0;
    memcpy(seedrec, ps1ram + REC, RSIZE);
    ft_st1a_tone_wrap = 1; /* Sound_request_mix_fade goes to the logger only with this switch */
    st0d__St0d_step_boat_repair_scene_start((StgRec *)(ps1ram + REC));
    ft_st1a_tone_wrap = 0;
    macro_bytes(REC, seedrec, 0x0C, 4, zero4);
    FT_CHECK(ps1ram[REC + 5] == 1);
    FT_CHECK(logged(1) && kinds[0] == FTG_E6C0 && called(FTG_D854) && called(FTG_42238));
    FT_CHECK(head_kept(REC, seedrec, B(5) | 0xF000u));
}

static void case_st0d_repair(unsigned s) {
    seed(s + 47);
    ps1ram[REC + 5] = 3;
    ps1ram[REC + 0x0B] = (u8)(s & 1);
    memcpy(seedrec, ps1ram + REC, RSIZE);
    st0d__Stg_step_boat_shop_opening((StgRec *)(ps1ram + REC));
    macro_bytes(REC, seedrec, 0x0C, 4, zero4);
    FT_CHECK(ps1ram[REC + 5] == 4);
    FT_CHECK(logged(1) && kinds[0] == FTG_E6C0 && called(FTG_17C30) && last_kind() == FTG_F070);
    FT_CHECK(called(FTG_ENQ6) == !(s & 1)); /* f0B 0: the read of chunk 0x8A */
    FT_CHECK(head_kept(REC, seedrec, B(5) | 0xF000u));
}

/* negative controls of the log guards: after seed() no call is logged (a stale kinds[0] of the previous case would have passed
 * the first-call checks), and past NLOG calls the log counts as overflowed, so a missing or extra call fails every check */
static void log_controls(void) {
    int i;
    seed(0);
    FT_CHECK(!logged(1) && last_kind() == -1 && !called(FTG_E6C0) && kinds[0] == -1);
    for (i = 0; i < NLOG; i++) {
        logger(FTG_E6C0, i, 0, 0);
    }
    FT_CHECK(logged(NLOG) && last_kind() == FTG_E6C0 && called(FTG_E6C0) && args[NLOG - 1][0] == NLOG - 1);
    logger(FTG_F070, 0, 0, 0);
    FT_CHECK(ncall == NLOG + 1 && !logged(1) && last_kind() == -1 && !called(FTG_E6C0));
    seed(0);
}

void functest_stgapply17_d16(void) {
    u8 *save = malloc(PS1_RAM_SIZE);
    u8 plsave[0x460];
    u32 script = D_800BC7F0[0];
    FtGenHook *old = ft_gen_hook;
    unsigned s;
    FT_CHECK(save != NULL);
    if (save == NULL) {
        return;
    }
    memcpy(save, ps1ram, PS1_RAM_SIZE);
    memcpy(plsave, Player_work, sizeof plsave);
    pc_r4_install(&table);
    ft_gen_hook = logger;
    ft_st1a_wrap = 1;
    for (s = 0; s < 16; s++) {
        case_st00_contact(s);
    }
    for (s = 0; s < 4; s++) {
        case_st00_hit(s);
        case_st06_variant(s);
        case_st06_scene(s);
        case_st06_burst(s);
        case_st08_intro(s);
        case_st0b_entry(s);
        case_st0b_table(s);
        case_st0b_matrix(s);
        case_st0d_shop(s);
        case_st0d_repair(s);
    }
    for (s = 0; s < 10; s++) {
        case_st06_timer(s);
        case_st06_remaining(s);
    }
    for (s = 0; s < 12; s++) {
        case_st09_mode(s);
    }
    log_controls();
    ft_st1a_wrap = 0;
    ft_gen_hook = old;
    pc_r4_install(NULL);
    D_800BC7F0[0] = script;
    memcpy(Player_work, plsave, sizeof plsave);
    memcpy(ps1ram, save, PS1_RAM_SIZE);
    free(save);
}
