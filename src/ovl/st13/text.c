/* st13 (ST13.BIN): STAGE_CLOZER_RUINS, the game's save label "Clozer Ruins" (docs/stages.md). */
/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "objhdr.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "nearobj.h"
#include "gamehelpers.h"
#include "stage_id.h"
s32 Nearobj_append_single(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

void Stg_actor_reaction_turn_quarter(StgRec *arg0);


void Pool_release_small_effect(u8 *arg0);

s16 Stg_near_move_speed(StgRec *, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
void Stage_pickup_drop_first(void *, void *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
extern u32 Stage_class_40_kind_table;
extern u8 St13_chaser_ground_probe_vector[];

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;

void Stg_actor_enter_phase1_clip_0F(void *arg0);


void Pool_defer_classC0_free(u8 *arg0);

void Pool_defer_class20_free(u8 *arg0);

void Pool_defer_classE0_free(u8 *arg0);

void Pool_defer_class60_free(u8 *arg0);

void Pool_defer_class40_free(u8 *arg0);

extern u8 St13_pool_20_handler_rows[];
extern u8 St13_pool_40_handler_rows[];
extern u8 St13_pool_60_handlers[];
extern u8 St13_stage_effect_kind_handlers[];
extern u8 St13_pool_C0_handlers[];
extern u8 St13_pool_E0_handlers[];
/* Stores the PS1 addresses of St13_pool_20_handler_rows, St13_pool_40_handler_rows, St13_pool_60_handlers, St13_stage_effect_kind_handlers, St13_pool_C0_handlers and St13_pool_E0_handlers into the
 * scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St13_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St13_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St13_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St13_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St13_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St13_pool_E0_handlers);
}

void Stg_apply_scene_area_locks(void);
extern u32 St13_entry_spawn_lists[], St13_entry_scratchpad50_words[], St13_entry_environment_block_indices[], St13_entry_map_rows[];
extern u8 St13_entry_environment_records[], St13_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C356D[];
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st13's copy of the family in the st0f..st1e overlays, without the Backdrop_load_layers list and with the sound
 * request Sce_flag_clear(0x642) for the entries from 10 on, which clear D_800B55FE where the lower ones set it): the entry's rectangle (include/ovl/stgrect.h)
 * goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50; then the spawn list (Stage_spawn_entry_list),
 * the block and record (Scene_apply_environment), Map_overlay_select_stage_row on the entry's word and the controller's next step Stg_apply_scene_area_locks follow. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry;

    rect_off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    if (D_800C1B61[0] < 10) {
        D_800B55FE[0] = 1;
    } else {
        D_800B55FE[0] = 0;
        Sce_flag_clear(0x642);
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St13_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St13_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St13_environment_blocks[St13_entry_environment_block_indices[entry] * 8], &St13_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(St13_entry_map_rows[D_800C1B61[0]]);
    Stg_apply_scene_area_locks();
}

extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern u8 St13_scene_lock_slot_ids[];
extern u8 St13_area_lock_flag_rows[];
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);

/* Calls Scene_apply_area_lock_rows(St13_scene_lock_slot_ids, St13_area_lock_flag_rows + D_800C1B62[0] * 8), then sets D_800989FC to 0. */
void Stg_apply_scene_area_locks(void) {
    Scene_apply_area_lock_rows(St13_scene_lock_slot_ids, St13_area_lock_flag_rows + D_800C1B62[0] * 8);
    D_800989FC = 0;
}

extern s8 D_800C1B61[];
extern u8 D_800989F8[];
extern u32 St13_entry_scene_handlers[];
extern u32 St13_area_handler_rows[];

/* The handlers of St13_entry_scene_handlers return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

/* When Sce_flag_test(0x1FF) is 0: calls the code St13_entry_scene_handlers[D_800C1B61[0]] with the title controller D_800989F8.
 * Then tests the flag again; when it is nonzero: calls the code at index D_800C1B61[0] of the table that
 * St13_area_handler_rows[D_800C1B62[0]] points to, with the same controller. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(TitleFnR, St13_entry_scene_handlers[D_800C1B61[0]])((TitleCtl *)D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, St13_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])((TitleCtl *)D_800989F8);
    }
}

extern s16 D_800C1CA4[];
extern s16 D_800C1CA6;
extern s16 D_800C1CA8;
extern s16 D_800C1CAA;

/* Clears the area counter on entry and initializes three shared counters once under flag 0x642.
 * Later starts scene 0 if flag 0x7B0 is set. */
void St13_init_area_0_counters(TitleCtl *area) {
    u32 state = area->state;

    switch (state) {
    case 0:
        D_800C1CA4[0] = 0;
        if (Sce_flag_test(0x642) == 0) {
            D_800C1CA6 = 0;
            D_800C1CA8 = 0;
            D_800C1CAA = 0;
            Sce_flag_set(0x642);
        }
        area->state = (area->state + 1);
        break;
    case 1:
        if (Sce_flag_test(0x7B0) != 0) {
            Scene_start_transition(0);
        }
        break;
    }
}

void Scene_update_paired_slot_flags(s32 arg0, s32 arg1, s32 arg2);

/* Enables entry 3 once if flag 0x4C is clear. Flag 0x7B0 selects scene 0. */
void St13_enable_area_1_entry_3(TitleCtl *area) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
        return;
    }
    if ((area->state == 0) && (Sce_flag_test(0x4C) == 0)) {
        Scene_update_paired_slot_flags(3, 1, 0);
        area->state = 0xFF;
    }
}

/* Enables the console entry and disables it once flag 0x4C is set.
 * Starts scene 0x38 once flag 0x44 is set. */
void St13_step_console_exit_gate(TitleCtl *area) {
    StgRec *controller = (StgRec *)area;
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
        return;
    }
    switch (controller->f04) {
    case 0:
        if (Sce_flag_test(0x21) == 0) {
            Scene_update_paired_slot_flags(2, 1, 0);
            controller->f04 = controller->f04 + 1;
        } else {
            controller->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x4C) != 0) {
            Scene_update_paired_slot_flags(2, 0, 0);
            controller->f04 = controller->f04 + 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x44) != 0) {
            Scene_start_transition(0x38);
            controller->f04 = controller->f04 + 1;
        }
        break;
    }
}

/* When Sce_flag_test(0x7B0) is nonzero, calls Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0(TitleCtl *h) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* Entries 0xA and 0xD of the area table St13_shared_area_scene_handlers, which Stg_area_handler_run calls by the area D_800C1B61[0] once
 * scene flag 0x1FF is set (St13_area_handler_rows picks the table by D_800C1B62[0]; the other rows use Scene_idle_handler).
 * Empty: those two areas have no per-frame area code. */
void St13_idle_area_0A_and_0D(TitleCtl *h) {}

void Scene_spawn_list(void *);
extern u8 St13_area_11_spawn_list[];

/* When state is 0: Scene_spawn_list(St13_area_11_spawn_list) and state = 0xFF. */
void St13_spawn_list_set_FF_72A4_11(TitleCtl *h) {
    if (h->state == 0) {
        Scene_spawn_list(St13_area_11_spawn_list);
        h->state = 0xFF;
    }
}

void St13_clear_scene_flags_621_to_63A(void);

extern s32 St13_area_12_spawn_list;

/* Starts the scene script at St13_area_12_spawn_list and clears flags 0x621–0x63A.
 * Marks the entry controller complete so it only runs once. */
void St13_start_entry_script_and_clear_scene_flags(TitleCtl *controller) {
    if (controller->state == 0) {
        Scene_spawn_list(&PS1_RAM_REF(s32, St13_area_12_spawn_list));
        St13_clear_scene_flags_621_to_63A();
        controller->state = 0xFF;
    }
}

void St13_step_flag_23A_23B_phase_and_spawn_records(void);
u8 *Scene_spawn_preserving_slot(u8 *);
extern u8 St13_flag_phase_spawn_records[];

/* When the byte at +4 is 0 and flag 0x238 is set: if flag 0x239 is set, St13_step_flag_23A_23B_phase_and_spawn_records(); otherwise sets flag 0x239
 * (Sce_flag_set) and calls Scene_spawn_preserving_slot(St13_flag_phase_spawn_records). In every case then sets flag 0x1FF and returns 0. */
s32 Stg_flag_1FF_set_with_flag_238_spawn(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x238) != 0)) {
        if (Sce_flag_test(0x239) != 0) {
            St13_step_flag_23A_23B_phase_and_spawn_records();
        } else {
            Sce_flag_set(0x239);
            Scene_spawn_preserving_slot(St13_flag_phase_spawn_records);
        }
    }
    Sce_flag_set(0x1FF);
    return 0;
}


/* When the byte at +4 is 0 and flag 0x239 is set, calls St13_step_flag_23A_23B_phase_and_spawn_records(). In every case then sets flag 0x1FF
 * (Sce_flag_set) and returns 0. */
s32 Stg_flag_1FF_set_with_flag_239_step(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x239) != 0)) {
        St13_step_flag_23A_23B_phase_and_spawn_records();
    }
    Sce_flag_set(0x1FF);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (Sce_flag_set), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(TitleCtl *h) {
    Sce_flag_set(0x1FF);
    return 0;
}

void Sce_flag_clear(u32 arg0);

/* Clears scene flags 0x621 through 0x63A inclusive. */
void St13_clear_scene_flags_621_to_63A(void) {
    s32 flag;

    flag = 0x621;
    do {
        Sce_flag_clear(flag & 0xFFFF);
        flag += 1;
    } while ((u32) (flag & 0xFFFF) < 0x63BU);
}

extern u16 D_800C1B72[];
extern u8 St13_flag_phase_spawn_counts[];
extern u8 St13_entry_0D_flag_phase_spawn_counts[];

/* sel = Sce_flag_test(0x23B) * 2 | Sce_flag_test(0x23A). Switch on sel: for 0, 1 and 2, when the u16 timer
 * D_800C1B72 has reached 0xB, 0x15 and 0x1F respectively, the timer is reset to 0 after calls on flags 0x23A and
 * 0x23B: Sce_flag_set, Sce_flag_clear (sel 0); Sce_flag_clear, Sce_flag_set (sel 1); Sce_flag_set on both (sel 2).
 * sel 3 does nothing. Then reads the count byte St13_entry_0D_flag_phase_spawn_counts[sel] (when D_800C1B61[0] is 0xD, base 9) or
 * St13_flag_phase_spawn_counts[sel] (base 1) and calls Scene_spawn_preserving_slot(St13_flag_phase_spawn_records + (base + i) * 0x14) for i = 0 up to that count. */
void St13_step_flag_23A_23B_phase_and_spawn_records(void) {
    s32 hi;
    s32 sel;
    u8 *cnt;
    s32 base;
    u32 i;

    hi = Sce_flag_test(0x23BU);
    sel = (hi * 2) | Sce_flag_test(0x23AU);
    /* matching form: each arm takes its own pointer to the timer and the reset tail is written in each arm (one shared pointer or a goto tail moves the registers) */
    switch (sel & 0xFF) {
    case 0: {
        u16 *t = D_800C1B72;
        if (*t >= 0xBU) {
            Sce_flag_set(0x23AU);
            Sce_flag_clear(0x23BU);
            *t = 0;
        }
        break;
    }
    case 1: {
        u16 *t = D_800C1B72;
        if (*t >= 0x15U) {
            Sce_flag_clear(0x23AU);
            Sce_flag_set(0x23BU);
            *t = 0;
        }
        break;
    }
    case 2: {
        u16 *t = D_800C1B72;
        if (*t >= 0x1FU) {
            Sce_flag_set(0x23AU);
            Sce_flag_set(0x23BU);
            *t = 0;
        }
        break;
    }
    }
    if (D_800C1B61[0] == 0xD) {
        cnt = St13_entry_0D_flag_phase_spawn_counts + (sel & 0xFF);
        base = 9;
    } else {
        cnt = St13_flag_phase_spawn_counts + (sel & 0xFF);
        base = 1;
    }
    i = 0;
    if (*cnt != 0) {
        do {
            Scene_spawn_preserving_slot(St13_flag_phase_spawn_records + (((base & 0xFF) + (i & 0xFF)) * 0x14));
            i++;
        } while ((i & 0xFF) < *cnt);
    }
}

extern u32 St13_actor_chaser_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_actor_chaser_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_actor_chaser(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_actor_chaser_handlers[obj->f08])(obj);
}

/* Actor sub-record at +0x4E0 (PS1-layout), through the pursuit counters at +0x518 and the turn step at +0x51A. */
typedef struct {
    u8 pad0[0x10];
    u32 chase_probe_result;             /* 0x10 */
    u8 pad14[0xC];
    u32 hit_word;             /* 0x20, the low 24 bits are the damage taken */
    u8 pad24[4];
    SVECTOR bearing_pos; /* 0x28 */
    u32 hit_attributes;             /* 0x30 */
    u16 phase_timer;             /* 0x34 */
    u16 attack_cooldown;             /* 0x36 */
    u16 flag80_frames;             /* 0x38 */
    s16 turn_step;             /* 0x3A, the turn step Stg_actor_charge_until_anim_end sets (+-0x20: s16, so -0x20 stays addiu -0x20) and Stg_actor_turn_until_anim_end adds to f56 */
} StgActorTail4E0;
PS1_LAYOUT(StgActorTail4E0, 0x3C);

/* The chaser's record as the handlers that reach its +0x4E0 sub-record from the record base see it (PS1-layout; the bytes before 0x4E0 are the
 * common StgRec fields): Stg_actor_chaser_init clears tail.f20 and tail.f30, Stg_actor_charge_until_anim_end clears tail.f30 and sets tail.f3A,
 * Stg_actor_queue_hit_test clears tail.f20, Stg_actor_chaser_init clears tail.f10 and Stg_actor_idle_until_hit and Stg_actor_walk_toward_player
 * test it (u32, as their word accesses at +0x4F0; StgTabRec f10 is s32) (Stg_take_hit_knock_back and Stg_actor_chase_player hold the sub-record's address instead).
 * Signed accesses stay raw, since the fields are unsigned: Stg_actor_start_charge's s16 store at +0x516 and s32 store at +0x510, and
 * Stg_actor_queue_hit_test's s32 read of +0x510. */
typedef struct {
    u8 pad0[0x4E0];        /* the common StgRec fields */
    StgActorTail4E0 tail;  /* 0x4E0 */
} St13ChaserRec;
PS1_LAYOUT(St13ChaserRec, 0x51C);

/* Init: halfwords at +0x158 and +0x15A = 0x200, f15C = 0x200, f15E = 0x4210; zeroes f54, f58, f48, f46, f44, f50,
 * f4E, f4C; f00 |= 2; Table_lookup_entry_stage(rec, rec + 3); Chase_init(f4E0, 7, -0x60); f78 = address of St13_chaser_ground_probe_vector. t =
 * (byte +8 of the record that entry f02 of the word table Stage_class_40_kind_table points to) * 0x10 (halfword). fB2 = 0, f74 =
 * 0, words at +0x4F0, +0x4F4, +0x500, +0x504 and +0x510 = 0, fB0 = f6E = t; Actor_anim_select_yaw_pose(rec, 3, 0); f08 = 1, f09
 * = 0, state = 0, f0B = 0. */
void Stg_actor_chaser_init(StgRec *rec) {
    s32 v;

    *(u16 *)((u8 *)rec + 0x158) = 0x200; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    rec->f15E = 0x4210;
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3 /* PS1-layout */);
    Chase_init(rec->f4E0, 7, -0x60);
    rec->f78 = (s32)PS1_A(&St13_chaser_ground_probe_vector);
    v = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[8] * 0x10; /* PS1-layout: entry of the table, byte +8 */
    rec->fB2 = 0;
    rec->f74 = 0;
    ((St13ChaserRec *)rec)->tail.chase_probe_result = 0;
    rec->f4F4 = 0;
    ((St13ChaserRec *)rec)->tail.hit_word = 0;
    *(u32 *)((u8 *)rec + 0x504) = 0; /* PS1-layout */
    ((St13ChaserRec *)rec)->tail.hit_attributes = 0;
    rec->fB0 = v;
    rec->f6E = v;
    Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}

void Stg_take_hit_knock_back(StgRec *arg0);
void Stg_actor_chaser_check_wall_and_ground(StgRec *r);
void Stg_actor_queue_hit_test(StgRec *arg0);
s32 Chase_step_toward_player(void *, u8 *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 St13_actor_chaser_mode_handlers[];

/* The chaser's frame update: f08 slot 1 of St13_actor_chaser_handlers (slot 0 Stg_actor_chaser_init). Saves pos/fix/rot to the *2 copies,
 * calls Stg_take_hit_knock_back, stores 1 (f0C == 0) or Chase_step_toward_player(the StgTabRec sub-record at +0x4E0) in its word f10 (+0x4F0), then runs the state handler St13_actor_chaser_mode_handlers[f09];
 * unless f08 == 2 it also calls Stg_actor_chaser_check_wall_and_ground and Stg_actor_queue_hit_test, and Shadow_queue_actor(0x118, 0x200) when f00 & 2.
 * The same function as st1a Stg_actor_chaser_frame_update (identical asm, F789). */
/* Functest: src/pc/functest/st13_Stg_actor_chaser_frame_update.c. With tab set after Stg_take_hit_knock_back it is 16 lines off, 304 vs 316 B (docs/hard/hard-m7-rul111c.md). */
/* FAKEMATCH(addr-across-call, edited body): the sub-record's address tab is formed at entry and held across Stg_take_hit_knock_back for the call and the f10 stores (D7 R1, refused 2026-11-09) */
void Stg_actor_chaser_frame_update(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    StgTabRec *tab = (StgTabRec *)rec->f4E0;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    rec->f15E = 0x4210;
    rec->prev_anim_id = rec->anim_id;
    *((u8 *)rec + 0x75) /* PS1-layout */ = rec->f74;
    Stg_take_hit_knock_back(rec);
    if (rec->f0C == 0) {
        tab->f10 = 1;
    } else {
        tab->f10 = Chase_step_toward_player(tab, (u8 *)rec);
    }
    PS1_FN(StgFn, St13_actor_chaser_mode_handlers[rec->f09])(rec);
    if (rec->f08 != 2) {
        Stg_actor_chaser_check_wall_and_ground(rec);
        Stg_actor_queue_hit_test(rec);
        if (rec->f00 & 2) {
            Shadow_queue_actor((u8 *)rec, 0x118, 0x200, 0);
        }
    }
}

void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);


/* Hit response of a stage actor, called each frame by its update; with f0D set, fB2 cools down while the scratchpad halfword +2 has no mask 3; the
 * damage in the low 24 bits of tail +0x500 lowers f6E and raises fB2 (sound 0xA0, f15E = 0x7FFF; in f09 6 only sound 0xA3).
 * At zero health or fB2 >= 16 * byte 9 of the kind's record: animation 0xB, a heading away from tail's point (Bearing_turn_quadrant),
 * a knock-back (f44 = -0x400, f46 = -0x100, up since negative Y is up; f4E = 0x40 falls), f09 = 6, state 0. */
void Stg_take_hit_knock_back(StgRec *rec) {
    s16 hit_meter;
    s32 bearing;
    s32 damage;
    s32 start_recoil;
    StgActorTail4E0 *tail;

    tail = (StgActorTail4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: view from the enclosing actor; f20, f30 and bearing_pos are distinct fields */
    if (rec->f0D != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
            hit_meter = rec->fB2;
            if (hit_meter != 0) {
                rec->fB2 = hit_meter - 1;
            }
        }
        damage = tail->hit_word & ((1u << 24) - 1);
        if (damage != 0) {
            start_recoil = 0;
            if (rec->f09 == 6) {
                Sound_queue_command_at(0xA3, &rec->pos);
                return;
            }
            rec->f6E -= damage;
            rec->fB2 += damage;
            Sound_queue_command_at(0xA0, &rec->pos);
            rec->f15E = 0x7FFF;
            if (rec->f6E <= 0) {
                rec->f6E = 0;
                start_recoil = 1;
            } else if (rec->fB2 >= (PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[9] * 0x10)) {
                start_recoil = 1;
            }
            if (start_recoil != 0) {
                Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
                rec->fB2 = 0;
                tail->hit_attributes = 0;
                bearing = Bearing_turn_quadrant(&rec->pos, (u8 *)&tail->bearing_pos, rec->f56, 0);
                if (bearing & 0xFFFF0000) {
                    rec->f56 = bearing;
                } else {
                    rec->f56 = (bearing + 0x800) & 0xFFF;
                }
                rec->vel_x = -0x400;
                rec->vel_y = -0x100;
                rec->accel_y = 0x40;
                rec->f74 = 1;
                Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
                rec->f09 = 6;
                rec->state = 0;
                rec->vel_y += rec->accel_y;
            }
        }
    }
}

/* When f0D is nonzero: word at +0x500 = 0; copies pos to the StgPos at +0x4F8 and subtracts 0x80 from its y; calls
 * Nearobj_append_single(rec + 0x4F8, 0x80, 0, 0x8000, f01, rec + 0x500, (word at +0x510) | 0x04080000, 0x800000, 0). */
void Stg_actor_queue_hit_test(StgRec *rec) {
    if (rec->f0D != 0) {
        ((St13ChaserRec *)rec)->tail.hit_word = 0;
        *(StgPos *)((u8 *)rec + 0x4F8) = rec->pos; /* PS1-layout */
        ((StgPos *)((u8 *)rec + 0x4F8))->y -= 0x80; /* PS1-layout */
        Nearobj_append_single((u8 *)rec + 0x4F8 /* PS1-layout */, 0x80, 0, 0x8000, rec->f01, (u8 *)rec + 0x500 /* PS1-layout */, *(s32 *)((u8 *)rec + 0x510 /* PS1-layout */) | 0x04080000, 0x800000, 0);
    }
}

/* The chaser's wall and ground check, called each frame by Stg_actor_chaser_frame_update (the same work as
 * Stg_leaper_check_wall_and_ground). Clears the flag word at +0x4F4 and ORs 1 into it when Contact_move_actor returns any of the 0xF00 bits. When byte +0x74 is 0 it reads
 * Record_height_probe. If that height differs from the s16 at +0x2E, then with byte +0x75 equal to 0 pos and fix are restored from pos2 and fix2 and
 * 4 is ORed into the flag word; if it is equal, the height is stored in pos.y and (<< 16) in the word at +0x38. In that +0x74 == 0 case it
 * finally ORs 2 into the flag word. */
/* FAKEMATCH(ps1-split, D7, edited body): the f2C high half through PS1_GET_WORD_HI_S16, and the final OR of 2 into the declared flag word f4F4 through PS1_OR_WORD_VIA, which the original makes through the record tail base at 0x4E0 (+0x14); PC: the declared word (R1, user 2026-11-19). That base is formed before Contact_move_actor and used once after the later calls (D7, refused 2026-11-02). Functest st13_Stg_actor_chaser_check_wall_and_ground. */
void Stg_actor_chaser_check_wall_and_ground(StgRec *r) {
    StgMove *m;
    u8 *tail;
    s32 ground_y;

    tail = (u8 *)r + 0x4E0; /* PS1-layout: the record tail at 0x4E0, the base the original ORs f4F4 through */
    r->f4F4 = 0;
    if (Contact_move_actor((u8 *)r) & 0xF00) {
        r->f4F4 |= 1;
    }
    if ((s8)r->f74 == 0) {
        ground_y = Record_height_probe((u8 *)r);
        if (ground_y != PS1_GET_WORD_HI_S16(r->f2C)) {
            if ((s8)r->f75 == 0) {
                m = (StgMove *)r;
                m->pos = m->pos2;
                m->fix = m->fix2;
                r->f4F4 |= 4;
            }
        } else {
            r->pos.y = ground_y;
            STG_SET_HALF_PAIR_WORD(r->f38.x, r->f38.y, (u32)ground_y << 0x10);
        }
        PS1_OR_WORD_VIA(tail, 0x14, r->f4F4, 2);
    }
}

void Stg_actor_idle_until_hit(StgRec *);
void Stg_actor_anim_then_return_to_chase(StgRec *);
void Actor_anim_tick_b(void *rec);
void Stg_actor_return_to_chase(u8 *arg0);
void Stg_actor_start_spark_attack(StgRec *arg0);

/* Calls Stg_actor_idle_until_hit(rec) when state is 0, otherwise Stg_actor_anim_then_return_to_chase(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state(StgRec *rec) {
    if (rec->state == 0) {
        Stg_actor_idle_until_hit(rec);
    } else {
        Stg_actor_anim_then_return_to_chase(rec);
    }
}

/* flag = 0; when f0D is nonzero, flag = (word at +0x4F0 != 0). When f6E != fB0, flag = 1. When flag is set:
 * Actor_anim_select_yaw_pose(r, 4, 0) and state += 1; otherwise Actor_anim_tick_b(r). */
void Stg_actor_idle_until_hit(StgRec *r) {
    s32 flag;

    flag = 0;
    if (r->f0D != 0) {
        flag = ((St13ChaserRec *)r)->tail.chase_probe_result != 0;
    }
    if (r->f6E != r->fB0) {
        flag = 1;
    }
    if (flag != 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        r->state += 1;
    } else {
        Actor_anim_tick_b(r);
    }
}

/* The hit reaction's second state (after Stg_actor_idle_until_hit, mode 0): ticks the animation (Actor_anim_tick_b) until the
 * tick it ends (fA7 set), then goes back to the chase (Stg_actor_return_to_chase). The plain copy of a
 * family of four, two per unit in st13 and st1a (tools/families.py --extent); the _b copy ends the spark attack. */
void Stg_actor_anim_then_return_to_chase(StgRec *rec) {
    if (rec->fA7 != 0) {
        Stg_actor_return_to_chase((u8 *)rec);
        return;
    }
    Actor_anim_tick_b(rec);
}

void Stg_actor_chase_lead_in(StgRec *);
void Stg_actor_chase_player(StgRec *);

/* Calls Stg_actor_chase_lead_in(rec) when state is 0, otherwise Stg_actor_chase_player(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_b(StgRec *rec) {
    if (rec->state == 0) {
        Stg_actor_chase_lead_in(rec);
    } else {
        Stg_actor_chase_player(rec);
    }
}

/* When fA7 is nonzero: Actor_anim_select_yaw_pose(rec, 2, 0), state += 1 and return. Otherwise Actor_anim_tick_b(rec) and
 * Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_chase_lead_in(StgRec *rec) {
    if (rec->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->state += 1;
        return;
    }
    Actor_anim_tick_b(rec);
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, (s32) rec->vel_z);
}

extern u8 Player_work[];
extern s16 D_800B5206[];
void Stg_actor_set_anim_keep_frame(StgRec *arg0, s32 arg1);
void Stg_actor_enter_phase2_clip_01(StgRec *arg0);
void Stg_actor_start_charge(StgRec *r);

/* State 1 of a stage actor (state 0 Stg_actor_chase_lead_in waits for fA7): turns toward the player and tests it against
 * a bearing window (Bearing_in_opposed_windows_vec). The attack cooldown tail f36 counts down while non-zero; only at tail->f36 == 0,
 * after 0x1E frames with f06 mask 0x80, within 0x9C400 and in the window, it attacks at random (Stg_actor_start_spark_attack or Stg_actor_start_charge);
 * else counts the +0x4E0 tail's timers, picks turn animation 2, 7 or 8 (Stg_actor_set_anim_keep_frame) by f56 against
 * f5E and moves (Actor_move_by_heading), sound 0x1B8 when fA4 is 2. */
void Stg_actor_chase_player(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgActorTail4E0 *tail = (StgActorTail4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: view from the enclosing actor; f10, f34, f36 and f38 are distinct fields */
    s32 new_heading;
    s32 in_window;
    u32 action_wait;
    u32 flagged_frames;
    u32 step_wait;
    u32 heading_bits;
    u32 reference_bits;
    /* matching form: s16 `heading_delta` (as s32: 16 differing lines, 548 -> 544 B); s16 `delta_magnitude` (as s32: 21 differing lines, 548 -> 544 B) */
    s16 heading_delta;
    s16 delta_magnitude;

    new_heading = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, 0x20)) & 0xFFF;
    rec->f56 = new_heading;
    in_window = Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, (s32)new_heading, 0x400, (VECTOR *)&player->fix, (s32)D_800B5206[0], 0x800);
    if (rec->f06 & 0x80) {
        flagged_frames = tail->flag80_frames;
        if (flagged_frames < 0x1EU) {
            tail->flag80_frames = flagged_frames + 1;
        }
    } else {
        tail->flag80_frames = 0U;
    }
    action_wait = tail->attack_cooldown;
    if (action_wait != 0) {
        tail->attack_cooldown = action_wait - 1;
    } else if ((tail->flag80_frames >= 0x1EU) && ((u32)rec->f80 <= 0x9C400U) && (in_window != 0)) {
        if ((rand() & 0xF) < 7) {
            Stg_actor_start_spark_attack(rec);
            return;
        }
        Stg_actor_start_charge(rec);
        return;
    }
    step_wait = tail->phase_timer - 1;
    tail->phase_timer = step_wait;
    if (!(step_wait & 0xFFFF)) {
        if (tail->chase_probe_result == 0) {
            Stg_actor_enter_phase2_clip_01(rec);
            Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
            return;
        }
        tail->phase_timer = 0x3CU;
    }
    /* matching form: the two `(u16)` casts (without one: 21 differing lines, 548 -> 540 B) */
    heading_bits = (u16)rec->f56;
    reference_bits = (u16)rec->prev_rot_y;
    heading_delta = heading_bits - reference_bits;
    delta_magnitude = heading_delta;
    if (heading_delta < 0) {
        delta_magnitude = -heading_delta;
    }
    if (delta_magnitude < 0x11) {
        Stg_actor_set_anim_keep_frame(rec, 2);
    } else if ((s16)heading_bits > (s16)reference_bits) {
        Stg_actor_set_anim_keep_frame(rec, 7);
    } else {
        Stg_actor_set_anim_keep_frame(rec, 8);
    }
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
    if (rec->fA4 == 2) {
        Sound_queue_command_at(0x1B8, &rec->pos);
    }
}

/* f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, 0x40)) & 0xFFF. When the word at +0x4F0 is nonzero and f06 has
 * mask 0x80: Stg_actor_start_spark_attack if rand() & 1 (then return), else Stg_actor_return_to_chase and Actor_move_by_heading (then return).
 * Otherwise Actor_anim_tick_b, Actor_move_by_heading, and when fA4 is 5 or 0x13, Sound_queue_command_at(0x1B7, &pos). */
void Stg_actor_walk_toward_player(StgRec *rec) {
    s32 hit;
    u32 kind;

    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)((u8 *)rec + 0x14), (SVECTOR *)Player_work_pos, rec->f56, 0x40)) & 0xFFF; /* PS1-layout */
    if ((((St13ChaserRec *)rec)->tail.chase_probe_result != 0) && (rec->f06 & 0x80)) {
        if (rand() & 1) {
            Stg_actor_start_spark_attack(rec);
            return;
        }
        Stg_actor_return_to_chase((u8 *)rec);
        Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
        return;
    }
    Actor_anim_tick_b(rec);
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
    kind = rec->fA4;
    hit = kind == 5;
    if (kind == 0x13) {
        hit = 1;
    }
    if (hit != 0) {
        Sound_queue_command_at(0x1B7, &rec->pos);
    }
}

/* Mode 3 of the chaser's f09 table St13_actor_chaser_mode_handlers, which Stg_actor_chaser_frame_update runs each frame (mode 2
 * Stg_actor_walk_toward_player, mode 4 Stg_actor_spark_attack_run): an empty mode, so the chaser does nothing in it.
 * The same slot and body as st1a's Stg_step_actor_chaser_mode_03_idle. */
void Stg_step_actor_chaser_mode_03_idle(StgRec *unused) {}

u8 *Pool_take_class60_actor(void);
void Stg_actor_spark_attack_backstep(StgRec *);
void Stg_actor_anim_then_return_to_chase_b(StgRec *);

/* Switch on state. Case 0: Stg_actor_spark_attack_backstep. Case 1: o = Pool_take_class60_actor(); when non-NULL, its bytes 0, 2, 3 and 0xF =
 * 1, 5, 0 and f01, its pos = the StgPos at rec + 0x188 and its fix x, y, z = pos x, y, z << 16; then (regardless
 * of o) Sound_queue_command_at(0x1BA, &pos) and state += 1. Case 2 and default: Stg_actor_anim_then_return_to_chase_b. */
void Stg_actor_spark_attack_run(StgRec *rec) {
    u8 *p;
    StgMove *m;

    switch (rec->state) {
    case 0:
        Stg_actor_spark_attack_backstep(rec);
        return;
    case 1:
        p = Pool_take_class60_actor();
        if (p != NULL) {
            m = (StgMove *)p;
            ((StgRec *)p)->f00 = 1;
            ((StgRec *)p)->f02 = 5;
            ((StgRec *)p)->f03 = 0;
            ((StgRec *)p)->f0F = rec->f01;
            m->pos = *(StgPos *)((u8 *)rec + 0x188); /* PS1-layout */
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
        }
        Sound_queue_command_at(0x1BA, &rec->pos);
        rec->state += 1;
        return;
    case 2: /* kept next to default: without it the switch compiles to a different compare order */
    default:
        Stg_actor_anim_then_return_to_chase_b(rec);
        return;
    }
}

/* f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, 0x80)) & 0xFFF. When fA7 is nonzero: Actor_anim_select_yaw_pose(rec, 5,
 * 0), state += 1 and return. Otherwise f44 = -0x600 when fA4 == 3, -0x400 when fA4 == 9, 0 when fA4 == 0xB; then
 * Actor_anim_tick_b and Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_spark_attack_backstep(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80)) & 0xFFF;
    if (rec->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
        rec->state++;
        return;
    }
    /* matching form: `rec->fA4` read 3 times (cached in a local: 6 differing lines, 216 -> 212 B) */
    if (rec->fA4 == 3) {
        rec->vel_x = -0x600;
    }
    if (rec->fA4 == 9) {
        rec->vel_x = -0x400;
    }
    if (rec->fA4 == 0xB) {
        rec->vel_x = 0;
    }
    Actor_anim_tick_b(rec);
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
}

/* State 2 of Stg_actor_spark_attack_run: ticks the animation (Actor_anim_tick_b) until the tick it ends (fA7 set), then goes
 * back to the chase (Stg_actor_return_to_chase). The _b copy (suffix rule) of
 * Stg_actor_anim_then_return_to_chase, the same body; two copies per unit in st13 and st1a. */
void Stg_actor_anim_then_return_to_chase_b(StgRec *rec) {
    if (rec->fA7 != 0) {
        Stg_actor_return_to_chase((u8 *)rec);
        return;
    }
    Actor_anim_tick_b(rec);
}

void Stg_actor_charge_until_anim_end(StgRec *);
void Stg_actor_turn_until_anim_end(StgRec *);

/* Calls Stg_actor_charge_until_anim_end(rec) when state is 0, otherwise Stg_actor_turn_until_anim_end(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_c(StgRec *rec) {
    if (rec->state == 0) {
        Stg_actor_charge_until_anim_end(rec);
    } else {
        Stg_actor_turn_until_anim_end(rec);
    }
}

/* When fA7 is nonzero: Actor_anim_select_yaw_pose(rec, 0xA, 0), the word at +0x510 = 0, the halfword at +0x51A = 0x20 if
 * rand() & 1 else -0x20, state += 1 and return. Otherwise Actor_anim_tick_b and Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_charge_until_anim_end(StgRec *rec) {
    if (rec->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0xA, 0);
        ((St13ChaserRec *)rec)->tail.hit_attributes = 0;
        /* matching form: the store is written in each arm (a ?: or a local for the value moves the registers) */
        if (rand() & 1) {
            ((St13ChaserRec *)rec)->tail.turn_step = 0x20;
        } else {
            ((St13ChaserRec *)rec)->tail.turn_step = -0x20;
        }
        rec->state += 1;
        return;
    }
    Actor_anim_tick_b(rec);
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
}

/* When fA7 is nonzero: Stg_actor_enter_phase1_clip_0F(r) and return. Otherwise f56 = (f56 + the halfword at +0x51A) & 0xFFF and
 * Actor_anim_tick_b(r). */
void Stg_actor_turn_until_anim_end(StgRec *r) {
    if (r->fA7 != 0) {
        Stg_actor_enter_phase1_clip_0F(r);
        return;
    }
    r->f56 = ((u16)r->f56 + *(u16 *)((u8 *)r + 0x51A) /* PS1-layout */) & 0xFFF;
    Actor_anim_tick_b(r);
}

extern u32 St13_actor_chaser_knockdown_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_actor_chaser_knockdown_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St13_actor_chaser_knockdown_handlers[obj->state])(obj);
}

/* When (s8)f74 is 0: Sound_queue_command_at(0x1BC, &pos). If f6E is 0: fx = Pool_take_small_effect(); when non-NULL, fx kind = 5, f2
 * = 0x80, f3 = 0, f38 = pos; then Stage_pickup_drop_first(r, &pos), f08 = 2, f09 = 0, state = 0 and return. Otherwise
 * Actor_anim_select_yaw_pose(r, 0xC, 0), state += 1 and return. When f74 is nonzero: f74 = 1, Actor_move_by_heading(r, f44, f46, f48),
 * f46 += f4E, Actor_anim_tick_b(r). */
void Stg_fall_arc_then_check_life(StgRec *r) {
    StgFx *fx;

    if ((s8)r->f74 == 0) {
        Sound_queue_command_at(0x1BC, &r->pos);
        if (r->f6E == 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0;
                fx->pos = r->pos;
            }
            Stage_pickup_drop_first(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        Actor_anim_select_yaw_pose((u8 *)r, 0xC, 0);
        r->state++;
        return;
    }
    r->f74 = 1;
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
    r->vel_y = (u16)r->vel_y + r->accel_y;
    Actor_anim_tick_b((u8 *)r);
}

/* Sub-state 1 of the chaser's knocked-down phase (St13_actor_chaser_knockdown_handlers[1]; 0 Stg_fall_arc_then_check_life, 2 Stg_actor_get_up_turn_then_chase).
 * If fA7 is nonzero, calls Actor_anim_select_yaw_pose(rec, 0xD, 0) and adds 1 to the byte at +0x0A; otherwise calls Actor_anim_tick_b. */
void Stg_actor_wait_anim_end_start_clip_0D(StgRec *rec) {
    if (rec->fA7 != 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0xD, 0);
        rec->state = rec->state + 1;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* Sub-state 2 of the chaser's knocked-down phase (St13_actor_chaser_knockdown_handlers[2]), after Stg_actor_wait_anim_end_start_clip_0D: when the
 * get-up clip ends (fA7 set) turns the heading f56 a quarter turn (-0x400) and goes back to the chase
 * (Stg_actor_return_to_chase); until then it only ticks the animation (Actor_anim_tick_b). */
void Stg_actor_get_up_turn_then_chase(StgRec *rec) {
    if (rec->fA7 != 0) {
        rec->f56 -= 0x400;
        Stg_actor_return_to_chase((u8 *) rec);
        return;
    }
    Actor_anim_tick_b(rec);
}


/* When the byte at +0xAD != mode: Actor_anim_select_yaw_pose(rec, mode, the byte at +0xA4) and the state byte (+0xA) += 1.
 * Otherwise Actor_anim_tick_b(rec). */
void Stg_actor_set_anim_keep_frame(StgRec *rec, s32 mode) {
    if (rec->prev_anim_id != mode) {
        Actor_anim_select_yaw_pose((u8 *)rec, mode, rec->fA4);
        rec->state += 1;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* Actor_anim_select_yaw_pose(r, 0xF, 0); halfword at +0x514 = 0x3C; f44 = 0x200; f46 = 0; f4E = 0; f09 = 1; state = 0. */
void Stg_actor_enter_phase1_clip_0F(void *p) {
    StgRec *r = (StgRec *)p;

    Actor_anim_select_yaw_pose((u8 *)r, 0xF, 0);
    *(s16 *)((u8 *)r + 0x514) /* PS1-layout */ = 0x3C;
    r->vel_x = 0x200;
    r->vel_y = 0;
    r->accel_y = 0;
    r->f09 = 1;
    r->state = 0;
}

/* Clears the halfword at +0x516, then calls Stg_actor_enter_phase1_clip_0F(p). */
void Stg_actor_return_to_chase(u8 *p) {
    /* PS1-layout: halfword at +0x516 of an unidentified record */
    *(s16 *)(p + 0x516) = 0;
    Stg_actor_enter_phase1_clip_0F(p);
}


/* Enters phase 2 (f09 = 2; the twin of Stg_actor_enter_phase1_clip_0F, which enters phase 1): Actor_anim_select_yaw_pose(rec, 1, 0) (clip 1); halfword at +0x514 = 0x78; f44 = 0x100;
 * f46 = 0; f4E = 0; f09 = 2; state = 0. */
void Stg_actor_enter_phase2_clip_01(StgRec *rec) {
    Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    *(s16 *)((u8 *)rec + 0x514) /* PS1-layout */ = 0x78;
    rec->vel_x = 0x100;
    rec->vel_y = 0;
    rec->accel_y = 0;
    rec->f09 = 2;
    rec->state = 0;
}

void Actor_anim_select_yaw_pose(u8 *, s32, s32);

/* Actor_anim_select_yaw_pose(rec, 6, 0); f44 = 0; f46 = 0; f4E = 0; f09 = 4; state = 0. */
void Stg_actor_start_spark_attack(StgRec *rec) {
    Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
    rec->vel_x = 0;
    rec->vel_y = 0;
    rec->accel_y = 0;
    rec->f09 = 4;
    rec->state = 0;
}

/* Actor_anim_select_yaw_pose(r, 9, 0); halfword at +0x516 = 0x3C; f44 = 0x400; f46 = 0; f4E = 0; the word at +0x510 = (byte
 * +0xA of the entry-f02 record of Stage_class_40_kind_table) | 0x01000000; Sound_queue_command_at(0x1B9, &pos); f09 = 5; state = 0. */
void Stg_actor_start_charge(StgRec *r) {
    s32 flags;

    Actor_anim_select_yaw_pose((u8 *)r, 9, 0);
    flags = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[0xA];
    *(s16 *)((u8 *)r + 0x516) = 0x3C; /* PS1-layout */
    r->vel_x = 0x400;
    r->vel_y = 0;
    r->accel_y = 0;
    *(s32 *)((u8 *)r + 0x510) = flags | 0x01000000; /* PS1-layout */
    Sound_queue_command_at(0x1B9, &r->pos);
    r->f09 = 5;
    r->state = 0;
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_class40_free_1D1C(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern u32 St13_spark_emitter_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_spark_emitter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_spark_emitter(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_spark_emitter_handlers[obj->f08])(obj);
}

/* The display block at +0x90 of the throwable and enemy-shot records (offsets from the record start; PS1-layout): the trail position x/y/z
 * halfwords at +0x90..+0x94 (Stg_throwable_run reads them, Stg_throwable_launch, Stg_throwable_break, Stg_throwable_draw_still, Stg_enemy_shot_init
 * and the Stg_enemy_shot_fly_* handlers write them; the fly handlers also read them into the trail effect), the two shape bytes at +0x96/+0x97
 * (written by the same handlers from their frame tables), the halfword at +0x98 (set to 0x20/0x30 at set-up, read back plus 0x10 by the fly
 * handlers), the frame counter at +0x9A (Stg_enemy_shot_init clears it, the fly handlers step it by 8) and the word at +0x9C (StgRec f9C, reached
 * here only by address: Nearobj_append_single uses 8 bytes from it). The same block as st09's St09Tail90 and st1d's StgTail90 (twin handlers). Stg_spark_emitter_init's
 * stores to +0x90..+0x94 are s16 and stay raw (the fields are u16). */
typedef struct {
    u8 pad0[0x90];
    u16 sample_x;        /* 0x90 */
    u16 sample_y;        /* 0x92 */
    u16 sample_z;        /* 0x94 */
    u8 f96;         /* 0x96 */
    u8 f97;         /* 0x97 */
    u16 base_radius;        /* 0x98 */
    u16 frame_phase;        /* 0x9A */
    u8 pad9C[0x4];  /* 0x9C, the word below: reached only by address (Nearobj_append_single uses 8 bytes from it) */
} St13Tail90;
PS1_LAYOUT(St13Tail90, 0xA0);

/* Sets f08 to 1 and f09, state, f0B, f0C, f0D to 0, f0E to 0x18; copies the halfwords at +0x1E, +0x22, +0x26 into
 * pos.x, pos.y, pos.z and into the halfwords at +0x90, +0x92, +0x94. Sets fix2 = fix and pos2 = pos, then fCC =
 * ratan2(*Player_work_pos - pos.x, *D_800B51C8 - pos.z). */
void Stg_spark_emitter_init(StgRec *rec) {
    StgMove *m;
    u32 y;
    u32 z;
    u32 x;

    m = (StgMove *)rec;
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0C = 0;
    rec->f0D = 0;
    rec->f0E = 0x18;
    rec->pos.x = x;
    *(s16 *)((u8 *)rec + 0x90) = x; /* PS1-layout */
    rec->pos.y = y;
    *(s16 *)((u8 *)rec + 0x92) = y; /* PS1-layout */
    rec->pos.z = z;
    *(s16 *)((u8 *)rec + 0x94) = z; /* PS1-layout */
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    rec->fCC = ratan2(*Player_work_pos - rec->pos.x, *D_800B51C8 - rec->pos.z);
}

/* anchor = Nearobj_lookup_id((s8)f0F) and fx = Pool_take_small_effect(). When fx is non-NULL: fx kind = 1, f2 = 0x13, f3 = 0,
 * f0C = rec f01, f0D = rec f0D, f28 = rec fCC, f1C/f1E/f20 = the halfwords at anchor+0x188/0x18A/0x18C; then rec
 * f0C += 1 and f0E -= 1, and f08 += 1 when (s8)f0E reaches 0. Whether or not fx was allocated, f0D += 1. */
void Stg_spark_emitter_spawn_step(StgRec *rec) {
    StgRec *anchor;
    StgFx *fx;
    /* matching form: s8 `left` (as s32: 3 differing lines, 228 -> 224 B) */
    s8 left;

    anchor = (StgRec *)Nearobj_lookup_id((s8)rec->f0F);
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != 0) {
        fx->flag = 1;
        fx->kind = 0x13;
        fx->f3 = 0;
        fx->f0C = rec->f01;
        fx->f0D = rec->f0D;
        fx->f28 = rec->fCC;
        fx->f1C = *(u16 *)((u8 *)anchor + 0x188); /* PS1-layout */
        fx->f1E = *(u16 *)((u8 *)anchor + 0x18A); /* PS1-layout */
        fx->f20 = *(u16 *)((u8 *)anchor + 0x18C); /* PS1-layout */
        rec->f0C = rec->f0C + 1;
        left = rec->f0E - 1;
        rec->f0E = left;
        if (left == 0) {
            rec->f08 = rec->f08 + 1;
        }
    }
    rec->f0D = rec->f0D + 1;
}

/* When the s8 at +0xC is 0, calls Pool_defer_class60_free(rec). */
void Stg_spark_emitter_release_when_idle(StgRec *rec) {
    if (rec->f0C == 0) {
        Pool_defer_class60_free((u8 *)rec);
    }
}

void Hit_queue_target(u8 *);
extern u32 St13_throwable_handlers[];

/* Calls St13_throwable_handlers[f08](rec) through a PS1_FN table. When mask 0x01 of f03 is clear: f0F += 1, and f0F = 0 once
 * (s8)f0F is 6. Copies the halfwords at +0x90/+0x92/+0x94 into a local vector; when mask 0x01 of f03 is clear,
 * calls Nearobj_append_single(vec, 0x20, 0, 0x4000 if state != 0 else 0x8000, f01, rec+0x9C, 0x08000000, 0, 0x80) and
 * Hit_queue_target(rec). Always calls Shadow_queue_actor(rec, 0x3C, 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row St13_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    u16 sp[4]; /* 8 bytes read by Nearobj_append_single; the 4th halfword is never written */

    PS1_FN(StgFn, St13_throwable_handlers[((StgRec *)h)->f08])((StgRec *)h);
    if (!(((StgRec *)h)->f03 & 1)) {
        ((StgRec *)h)->f0F = ((StgRec *)h)->f0F + 1;
    }
    if (*(s8 *)&((StgRec *)h)->f0F == 6) {
        ((StgRec *)h)->f0F = 0;
    }
    sp[0] = ((St13Tail90 *)h)->sample_x;
    sp[1] = ((St13Tail90 *)h)->sample_y;
    sp[2] = ((St13Tail90 *)h)->sample_z;
    PS1_RESIDUE(sp[3]);
    if (!(((StgRec *)h)->f03 & 1)) {
        /* the call is written in both arms (matching form): one call with a selected argument compiles differently */
        if (((StgRec *)h)->state != 0) {
            Nearobj_append_single((u8 *)sp, 0x20, 0, 0x4000, ((StgRec *)h)->f01, (u8 *)h + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            Nearobj_append_single((u8 *)sp, 0x20, 0, 0x8000, ((StgRec *)h)->f01, (u8 *)h + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        Hit_queue_target((u8 *)h);
    }
    Shadow_queue_actor((u8 *)h, 0x3C, 0x200, 0);
}

extern u16 St13_launched_mask80_shape_u[];
extern u16 St13_launched_mask80_shape_v[];
extern u16 St13_launched_shape_u[12];
extern u16 St13_launched_shape_v[11];
s32 Stg_throwable_hit_bounce(StgRec *arg0);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St13_launched_mask80_shape_u with flag 0x80 of byte +3, else St13_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's Stg_throwable_launch (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_break, Stg_throwable_draw_still (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->vel_x = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->vel_y = -rec->fA0 << 8;
    rec->vel_z = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->accel_x = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->accel_y = 0x200;
    rec->f8C = 0x2C808080;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    ((StgMove *)rec)->fix2.x = rec->f1C - ((u32)rec->vel_x << 10);
    ((StgMove *)rec)->fix2.y = rec->f20;
    ((StgMove *)rec)->fix2.z = rec->f24 - ((u32)rec->vel_z << 10);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        ((St13Tail90 *)rec)->f96 = St13_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((St13Tail90 *)rec)->f97 = St13_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((St13Tail90 *)rec)->f96 = St13_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((St13Tail90 *)rec)->f97 = St13_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St13Tail90 *)rec)->base_radius = 0x20;
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    ((St13Tail90 *)rec)->sample_x = rec->pos.x;
    ((St13Tail90 *)rec)->sample_y = rec->pos.y - 0x10;
    ((St13Tail90 *)rec)->sample_z = rec->pos.z;
    rec->f0E &= 0xFB;
    rec->f08++;
}

void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);

/* Two tables of 4-byte entries: the halfword at +0 and the halfword at +2 are read through their own symbols. */
void Stg_integrate_clamped_velocity(StgRec *arg0);

/* Steps a stage actor whose kind is unknown: contact flags start recoil from
 * the player's yaw or release it with an optional hit effect. Otherwise saves
 * and advances its motion, selects frame-table bytes and updates the screen
 * position; collision or age selects state 3. */
/* FAKEMATCH(frame-pad): shared_frame[6] pads sp+0x10..0x27, covered only by the cross-overlay sibling st00 Stg_throwable_fly (refused 2026-11-04 / 11-07) */
void Stg_throwable_fly(StgRec *rec) {
    StgFx *hit_effect;
    s32 player_yaw;
    u32 contact_flags;
    u8 frames_alive; /* NEEDED: widening to s32/u32 changes 1 line (628 B); the asm uses an unsigned byte. */
    /* Shared unused frame slot: sibling st00 Stg_throwable_fly has the same
     * sp+0x10..0x27 gap and saves s0/s1/ra at sp+0x28/0x2C/0x30. */
    s32 shared_frame[6];

    contact_flags = rec->f9C;
    if (contact_flags & 0x20000000) {
        player_yaw = D_800B5206[0];
        rec->vel_x = (-rsin(player_yaw) * 0x20) >> 4;
        rec->vel_y = -0x1000;
        player_yaw = D_800B5206[0];
        rec->vel_z = (-rcos(player_yaw) * 0x20) >> 4;
        rec->state = 1;
        rec->f9C = 0;
        goto step;
    }
    if (rec->state != 0) {
        if (!(contact_flags & 0x1C000000)) {
            goto step;
        }
        goto hit;
    }
    if (contact_flags & 0x1A000000) {
        goto hit;
    }
step:
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
hit:
            rec->f9C = 0;
            hit_effect = (StgFx *)Pool_take_small_effect();
            if (hit_effect != NULL) {
                Stg_throwable_set_break_fx(rec, hit_effect);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    /* NEEDED: caching the f0F reads changes 36 lines (628 -> 636 B). */
    if (rec->f03 & 0x80) {
        *((u8 *)rec + 0x96) = St13_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = St13_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)rec + 0x96) = St13_launched_shape_u[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *((u8 *)rec + 0x97) = St13_launched_shape_v[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    }
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if (((u32)Stg_throwable_hit_bounce(rec) << 0x10) != 0) {
        rec->f08 = 3;
        rec->f0D = 0;
    }
    frames_alive = rec->f0C;
    if (frames_alive >= 0x96U) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C = frames_alive + 1;
    }
    /* Independent stores to the screen position and its flag byte. */
    *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y - 0x10; /* PS1-layout */
    rec->f76 = 0;
    *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
}


/* Sets f88 = 0x3D48000E and f8C = 0x2C808080; copies the halfwords at +0x1E, +0x22, +0x26 into pos and into the
 * halfwords at +0x90/+0x92/+0x94. The bytes at +0x96/+0x97 come from St13_launched_mask80_shape_u/St13_launched_mask80_shape_v when mask 0x80 of f03
 * is set, else from St13_launched_shape_u/St13_launched_shape_v, indexed by (s8)f0F * 2; the halfword at +0x98 = 0x20. fx =
 * Pool_take_small_effect(); when non-NULL calls Stg_throwable_set_break_fx(rec, fx). Then f00 = 0 and Pool_defer_class60_free(rec).
 * Slot 2 of the throwable's handler row St13_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *rec) {
    s32 x, y, z;
    StgFx *fx;
    /* unused frame slot shared with the sibling functions Stg_throwable_launch, Stg_throwable_draw_still, Stg_state_tint_step (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 16 bytes larger (matching form) */

    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->pos.x = x;
    ((St13Tail90 *)rec)->sample_x = x;
    rec->pos.y = y;
    ((St13Tail90 *)rec)->sample_y = y;
    rec->pos.z = z;
    ((St13Tail90 *)rec)->sample_z = z;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 48 lines (268 -> 276 B) */
        ((St13Tail90 *)rec)->f96 = St13_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((St13Tail90 *)rec)->f97 = St13_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((St13Tail90 *)rec)->f96 = St13_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((St13Tail90 *)rec)->f97 = St13_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St13Tail90 *)rec)->base_radius = 0x20;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        Stg_throwable_set_break_fx(rec, fx);
    }
    rec->f00 = 0;
    Pool_defer_class60_free((u8 *)rec);
}


/* Handles throw/hit flags, motion history and a signed lifetime counter.
 * Reads player yaw and shape tables; updates motion, colour and position copies.
 * Calls movement and collision helpers, then allocates a hit effect and releases
 * the record on a hit or timeout. The actor's game identity is unknown.
 * Slot 3 of the throwable's handler row St13_throwable_handlers (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *rec) {
    s32 shared_frame_slot[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 blink_mask; /* asm: sll v0,v1,16; sra v0,v0,16 before the lifetime AND; NEEDED: s32 is 10 lines off, 660 -> 652 B. */

    if (rec->f9C & 0x20000000) {
        rec->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->accel_x = 0;
        rec->accel_y = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(rec, fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (rec->vel_x != 0 || rec->vel_y != 0 || rec->vel_z != 0) {
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)rec)->shape_u = St13_launched_mask80_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St13_launched_mask80_shape_v[(s8)rec->f0F * 2];
        } else {
            ((StgEffectMotionRec *)rec)->shape_u = St13_launched_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St13_launched_shape_v[(s8)rec->f0F * 2];
        }
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(rec);
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            blink_mask = 1;
        } else {
            blink_mask = -1;
        }
        if (rec->f0D & blink_mask) {
            /* NEEDED colour byte: removing the cast changes 1 line. */
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
}

/* Sets f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0 and pad75[1] = 0, calls Math_round_fixed_to_s16(&fix, &pos); the
 * halfwords at +0x90/+0x92/+0x94 = pos.x, pos.y - 0x10, pos.z; fix2 = fix, pos2 = pos. The bytes at +0x96/+0x97
 * come from the St13_launched_shape_u or St13_launched_mask80_shape_u tables as in Stg_throwable_break (by mask 0x80 of f03), the halfword at +0x98 =
 * 0x20, and f00 |= 2.
 * Slot 4 of the throwable's handler row St13_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* unused frame slot shared with the sibling functions Stg_throwable_launch, Stg_throwable_break, Stg_state_tint_step (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is larger (matching form) */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    rec->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)m)->fix.values, ((StgMotionArr *)m)->pos.values); /* kept as written: reread `m->fix` x2 cached in a local changes 31 lines (332 -> 364 B) */
    ((St13Tail90 *)rec)->sample_x = m->pos.x;
    ((St13Tail90 *)rec)->sample_y = m->pos.y - 0x10;
    ((St13Tail90 *)rec)->sample_z = m->pos.z;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 31 lines (332 -> 336 B) */
        ((St13Tail90 *)rec)->f96 = St13_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((St13Tail90 *)rec)->f97 = St13_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((St13Tail90 *)rec)->f96 = St13_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((St13Tail90 *)rec)->f97 = St13_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St13Tail90 *)rec)->base_radius = 0x20;
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 Contact_move_actor(u8 *);
extern s8 Game_stage[];
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* hit = Contact_move_actor(rec). When hit is nonzero: with mask 0x1000 set, if |f46| <= 0xA00 sets ret = 1 and zeroes
 * f44, f46, f48, f4C, f4E, f50, else f46 = (|f46 * 0xA0|) >> 8 (stored to the s16) and f44, f48 >>= 1; then, still
 * in the mask 0x1000 case, for Game_stage[0] == STAGE_LAKE_JYUN and pos.y == -1 calls Pool_defer_child_effect_free(rec), Sound_queue_command_at(0x102,
 * &pos), allocates fx with Pool_take_small_effect, copies the StgBlk52 at +0x88 into fx+0x14 when fx is non-NULL and calls
 * Stg_fill_position_effect_19(rec, fx) either way; otherwise calls Sound_queue_command_at(0xB3, &pos) and allocates an fx (kind 1, f2
 * 0x83, f3 0, same block copy when non-NULL). Without mask 0x1000: Sound_queue_command_at(0xB3) unless that stage/pos.y
 * case holds, then the same fx fill. Last, for any nonzero hit, Contact_reflect_speed(rec+0x44, hit). Returns ret.
 * The bounce hit test of a throwable object (called from Stg_throwable_launch and the flight states). */
s32 Stg_throwable_hit_bounce(StgRec *rec) {
    s32 ret = 0;
    s32 hit = Contact_move_actor((u8 *)rec);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (rec->vel_y >= 0 ? rec->vel_y <= 0xA00 : -rec->vel_y <= 0xA00) {
                ret = 1;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->accel_x = 0;
                rec->accel_y = 0;
                rec->f50 = 0;
            } else {
                s32 t = rec->vel_y * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                rec->vel_y = r;
                rec->vel_x = rec->vel_x >> 1;
                rec->vel_z = rec->vel_z >> 1;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                Pool_defer_child_effect_free((u8 *)rec);
                Sound_queue_command_at(0x102, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(rec, fx);
            } else {
                Sound_queue_command_at(0xB3, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
                Sound_queue_command_at(0xB3, &rec->pos);
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->vel_x += rec->accel_x;
    rec->vel_y += rec->accel_y;
    rec->vel_z += rec->f50;
    if (rec->vel_x < -0x6000) {
        rec->vel_x = -0x6000;
    } else if (rec->vel_x > 0x6000) {
        rec->vel_x = 0x6000;
    }
    if (rec->vel_y < -0x6000) {
        rec->vel_y = -0x6000;
    } else if (rec->vel_y > 0x6000) {
        rec->vel_y = 0x6000;
    }
    if (rec->vel_z < -0x6000) {
        rec->vel_z = -0x6000;
    } else if (rec->vel_z > 0x6000) {
        rec->vel_z = 0x6000;
    }
    rec->f1C += (u32)rec->vel_x << 8;
    rec->f20 += (u32)rec->vel_y << 8;
    rec->f24 += (u32)rec->vel_z << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* Sets fx kind = 5, f2 = 0x80, f3 = 0x42 when rec state is 0 else 2, and copies rec pos into fx f38. */
void Stg_throwable_set_break_fx(StgRec *rec, StgFx *fx) {
    fx->flag = 5;
    fx->kind = 0x80;
    if (rec->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->pos = rec->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Sets fx kind = 1, f2 = 0x19, f3 = 0 and copies rec pos into fx f38. */
void Stg_fill_position_effect_19(StgRec *rec, StgFx *fx) {
    fx->flag = 1;
    fx->kind = 0x19;
    fx->f3 = 0;
    fx->pos = rec->pos;
}

extern u32 St13_enemy_shot_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_enemy_shot_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_enemy_shot(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_enemy_shot_handlers[obj->f08])(obj);
}

s32 Contact_probe_actor(u8 *);

/* Sets f88 = 0x3D08000E, f8C = 0x2C808080, f10 = 0, f78 = 0, f00 |= 0x22; copies the halfwords at +0x1E, +0x22,
 * +0x26 into pos and the halfwords at +0x90/+0x92/+0x94; fix2 = fix, pos2 = pos; the bytes at +0x96/+0x97 =
 * 0xE0/0x20, the +0x98 halfword = 0x20, f0D = 0x14, the +0x9A halfword = 0. Switch on f03: case 3 sets +0x98 =
 * 0x30, f8C = 0x2C8080FF, f0D = 0x28 and falls into case 0, which sets f08 = 1, f09 = 0, state = 0, f0B = 0x78,
 * f0E = 0, f44/f48 from -rsin/-rcos(f64) * 9 >> 10, f46 = (pl->f3EA - pos.y) / ((Actor_position_distance(rec, pl) + 0x24) /
 * 36), f4C/f4E/f50 = 0. Case 1: f08 = 2, f0B = 0x3C, f44 = 0x200, f46/f48/f4C/f4E/f50/f54/f58 = 0, f56 = (u16)f64.
 * Case 2: f08 = 3, f0B = 0x3C, f44 = (s32)((u32)(u8)f0C << 24) >> 20 (the signed low byte of f0C times 16), the others
 * zeroed as in case 1, f56 = (u16)f64. After
 * the switch: Pool_defer_class60_free(rec) when Contact_probe_actor(rec) is nonzero; always f9C = 0 and Sound_queue_command_at(0x1AF,
 * &pos).
 * Slot 0 of the enemy shot's state table (by f08) St13_enemy_shot_handlers. */
void Stg_enemy_shot_init(StgRec *rec) {
    u32 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)Player_work; /* held in a register across the calls (matching form) */

    rec->f88 = 0x3D08000E;
    rec->f8C = 0x2C808080;
    rec->f10 = 0;
    rec->f78 = 0;
    rec->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->pos.x = x;
    ((St13Tail90 *)rec)->sample_x = x;
    rec->pos.y = y;
    ((St13Tail90 *)rec)->sample_y = y;
    rec->pos.z = z;
    ((St13Tail90 *)rec)->sample_z = z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    mode = rec->f03;
    ((St13Tail90 *)rec)->f96 = 0xE0;
    ((St13Tail90 *)rec)->f97 = 0x20;
    ((St13Tail90 *)rec)->base_radius = 0x20;
    rec->f0D = 0x14;
    ((St13Tail90 *)rec)->frame_phase = 0;
    switch (mode) {
    case 3:
        ((St13Tail90 *)rec)->base_radius = 0x30;
        rec->f8C = 0x2C8080FF;
        rec->f0D = 0x28;
        /* fallthrough */
    case 0:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0B = 0x78;
        rec->f0E = 0;
        rec->vel_x = (u32)(-rsin(rec->f64) * 9) >> 10;
        rec->vel_y = (pl->f3EA - rec->pos.y) / ((Actor_position_distance((Pos14 *)rec, (Pos14 *)pl) + 0x24) / 36);
        rec->vel_z = (u32)(-rcos(rec->f64) * 9) >> 10;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        break;
    case 1:
        rec->f08 = 2;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_x = 0x200;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->f56 = rec->f64;
        break;
    case 2:
        rec->f08 = 3;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->vel_x = (s32)((u32)(u8)rec->f0C << 24) >> 20;
        rec->f56 = rec->f64;
        break;
    }
    if (Contact_probe_actor((u8 *)rec) != 0) {
        Pool_defer_class60_free((u8 *)rec);
    }
    rec->f9C = 0;
    Sound_queue_command_at(0x1AF, &rec->pos);
}

extern u8 St13_enemy_shot_frame_pairs[8];
extern u8 St13_enemy_shot_frame_pairs_second[7]; /* PS1-layout: the same 8-byte table as St13_enemy_shot_frame_pairs, from its element 1 (the state is 0, 2, 4 or 6, so the index stays inside it) */

/* Per-frame step of a moving stage record (rec) that leaves a trail: saves its previous position, then counts f0B down;
 * at 0 Pool_defer_class60_free ends it. Otherwise it cycles state through 0/2/4/6 (animation bytes from St13_enemy_shot_frame_pairs), moves by
 * f44/f46/f48 plus f4C/f50 (Math_round_fixed_to_s16) and every third frame spawns an StgFx (kind 1) at the last trail position.
 * Contact_probe_actor nonzero or f9C mask 0x02000000 sets f08 = 4; else, with f00 mask 0x01, it calls Nearobj_append_single. Clears f9C.
 * Slot 1 of the enemy shot's state table (by f08) St13_enemy_shot_handlers. */
void Stg_enemy_shot_fly_aimed(StgRec *rec) {
    StgFx *fx;
    s32 next;

    /* word by word, not a struct copy: a struct copy shares the address of fix with the call below and moves its argument set-up */
    ((StgMove *)rec)->fix2.x = ((StgMove *)rec)->fix.x;
    ((StgMove *)rec)->fix2.y = ((StgMove *)rec)->fix.y;
    ((StgMove *)rec)->fix2.z = ((StgMove *)rec)->fix.z;
    ((StgMove *)rec)->fix2.w = ((StgMove *)rec)->fix.w;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        /* the value set in each arm: one expression with a later override takes another register */
        if (rec->state == 6) {
            next = 0;
        } else {
            next = rec->state + 2;
        }
        rec->state = next;
        ((St13Tail90 *)rec)->f96 = St13_enemy_shot_frame_pairs[(u8)next];
        ((St13Tail90 *)rec)->f97 = St13_enemy_shot_frame_pairs_second[rec->state];
        ((St13Tail90 *)rec)->frame_phase = (((St13Tail90 *)rec)->frame_phase + 8) & 0x3F;
        ((StgMove *)rec)->fix.x += (u32)(rec->vel_x + rec->accel_x) << 16;
        ((StgMove *)rec)->fix.y += (u32)rec->vel_y << 16;
        ((StgMove *)rec)->fix.z += (u32)(rec->vel_z + rec->f50) << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E -= 1, *(s8 *)&rec->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St13Tail90 *)rec)->sample_x;
                fx->f1E = ((St13Tail90 *)rec)->sample_y;
                fx->f20 = ((St13Tail90 *)rec)->sample_z;
                rec->f0E = 2;
            }
        }
        ((St13Tail90 *)rec)->sample_x = ((StgMove *)rec)->pos.x;
        ((St13Tail90 *)rec)->sample_y = ((StgMove *)rec)->pos.y;
        ((St13Tail90 *)rec)->sample_z = ((StgMove *)rec)->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((St13Tail90 *)rec)->f96 = 0;
        ((St13Tail90 *)rec)->f97 = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&((StgMove *)rec)->pos, ((St13Tail90 *)rec)->base_radius + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Sets fix2 = fix, pos2 = pos and f0B -= 1. When f0B is then 0, calls Pool_defer_class60_free(rec); otherwise: state = 0 if
 * it was 6 else state + 2, the bytes at +0x96/+0x97 = St13_enemy_shot_frame_pairs/St13_enemy_shot_frame_pairs_second[state], the +0x9A halfword = (+0x9A +
 * 8) & 0x3F, Actor_move_by_heading(rec, f44, f46, f48); when (s8)f0E is 0, or becomes 0 after f0E -= 1, allocates an StgFx
 * (kind 1, f2 0xF, f3 4, f0C = 0, f1C/f1E/f20 from the halfwords at +0x90/+0x92/+0x94) and, only when it is
 * non-NULL, sets f0E = 2; then copies pos.x/y/z into +0x90/+0x92/+0x94. Whichever branch ran: when
 * Contact_probe_actor(rec) is nonzero or f9C has mask 0x02000000, f08 = 4 with +0x96 = 0 and +0x97 = 0x40; else when
 * mask 0x01 of f00 is set, calls Nearobj_append_single(&pos, (+0x98 halfword) + 0x10, 0, 0xA000, f01, rec+0x9C, f0D |
 * 0x08000000, 0, 0x80). Always f9C = 0.
 * Slot 2 of the enemy shot's state table (by f08) St13_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind1(StgRec *rec) {
    StgFx *fx;
    s32 next;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        /* the value set in each arm: one expression with a later override takes another register */
        if (rec->state == 6) {
            next = 0;
        } else {
            next = rec->state + 2;
        }
        rec->state = next;
        ((St13Tail90 *)rec)->f96 = St13_enemy_shot_frame_pairs[(u8)next];
        ((St13Tail90 *)rec)->f97 = St13_enemy_shot_frame_pairs_second[rec->state];
        ((St13Tail90 *)rec)->frame_phase = (((St13Tail90 *)rec)->frame_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E -= 1, *(s8 *)&rec->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St13Tail90 *)rec)->sample_x;
                fx->f1E = ((St13Tail90 *)rec)->sample_y;
                fx->f20 = ((St13Tail90 *)rec)->sample_z;
                rec->f0E = 2;
            }
        }
        ((St13Tail90 *)rec)->sample_x = ((StgMove *)rec)->pos.x;
        ((St13Tail90 *)rec)->sample_y = ((StgMove *)rec)->pos.y;
        ((St13Tail90 *)rec)->sample_z = ((StgMove *)rec)->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((St13Tail90 *)rec)->f96 = 0;
        ((St13Tail90 *)rec)->f97 = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&((StgMove *)rec)->pos, ((St13Tail90 *)rec)->base_radius + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Same body as Stg_enemy_shot_fly_kind1: sets fix2 = fix, pos2 = pos and f0B -= 1. When f0B is then 0, calls
 * Pool_defer_class60_free(rec); otherwise: state = 0 if it was 6 else state + 2, the bytes at +0x96/+0x97 =
 * St13_enemy_shot_frame_pairs/St13_enemy_shot_frame_pairs_second[state], the +0x9A halfword = (+0x9A + 8) & 0x3F, Actor_move_by_heading(rec, f44, f46, f48); when
 * (s8)f0E is 0, or becomes 0 after f0E -= 1, allocates an StgFx (kind 1, f2 0xF, f3 4, f0C = 0, f1C/f1E/f20 from
 * the halfwords at +0x90/+0x92/+0x94) and, only when it is non-NULL, sets f0E = 2; then copies pos.x/y/z into
 * +0x90/+0x92/+0x94. Whichever branch ran: when Contact_probe_actor(rec) is nonzero or f9C has mask 0x02000000, f08 = 4
 * with +0x96 = 0 and +0x97 = 0x40; else when mask 0x01 of f00 is set, calls Nearobj_append_single(&pos, (+0x98 halfword) +
 * 0x10, 0, 0xA000, f01, rec+0x9C, f0D | 0x08000000, 0, 0x80). Always f9C = 0.
 * Slot 3 of the enemy shot's state table (by f08) St13_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind2(StgRec *rec) {
    StgFx *fx;
    s32 next;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        /* the value set in each arm: one expression with a later override takes another register */
        if (rec->state == 6) {
            next = 0;
        } else {
            next = rec->state + 2;
        }
        rec->state = next;
        ((St13Tail90 *)rec)->f96 = St13_enemy_shot_frame_pairs[(u8)next];
        ((St13Tail90 *)rec)->f97 = St13_enemy_shot_frame_pairs_second[rec->state];
        ((St13Tail90 *)rec)->frame_phase = (((St13Tail90 *)rec)->frame_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E -= 1, *(s8 *)&rec->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St13Tail90 *)rec)->sample_x;
                fx->f1E = ((St13Tail90 *)rec)->sample_y;
                fx->f20 = ((St13Tail90 *)rec)->sample_z;
                rec->f0E = 2;
            }
        }
        ((St13Tail90 *)rec)->sample_x = ((StgMove *)rec)->pos.x;
        ((St13Tail90 *)rec)->sample_y = ((StgMove *)rec)->pos.y;
        ((St13Tail90 *)rec)->sample_z = ((StgMove *)rec)->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((St13Tail90 *)rec)->f96 = 0;
        ((St13Tail90 *)rec)->f97 = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&((StgMove *)rec)->pos, ((St13Tail90 *)rec)->base_radius + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later.
 * Slot 4 of the enemy shot's state table (by f08) St13_enemy_shot_handlers. */
void Stg_enemy_shot_release(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St13_leaper_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_leaper_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_leaper(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_leaper_handlers[obj->f08])(obj);
}

extern u8 St13_leaper_ground_probe_vector[];
void Stg_leaper_pick_action(StgRec *);
/* The leaper's record (the st13 kind of Stg_leaper_init; 0x10C bytes, one slot of the actor pool) as its handlers see it (PS1-layout; the
 * bytes before 0x8C are the common StgRec fields; the same layout as st09's leaper copies, cf. St09Tail8C there):
 * mat (0x8C), the rotation Stg_leaper_frame_update builds (RotMatrixYXZ) and scales (ScaleMatrix);
 * pos_draw (0xAC), the 8 bytes of pos Stg_leaper_frame_update copies after the mode handler;
 * fCD (0xCD), the turn side Stg_leaper_walk_step tests (s8); Stg_leaper_pick_action draws it (rand() & 1) through a u8 store, kept raw;
 * fCE (0xCE), the walk time Stg_leaper_pick_action sets and Stg_leaper_walk_step counts down;
 * fD0 (0xD0), the wait time Stg_leaper_pick_action, Stg_leaper_approach_step, Stg_leaper_leap_air and Stg_leaper_leap_rebound_fall set and
 *   Stg_leaper_wait_step counts down (its StgSubCC f04 low half); Stg_leaper_leap_air's s16 store stays raw;
 * fD2 (0xD2), the approach count Stg_leaper_approach_step counts down (Stg_leaper_start_approach sets it through an s16 store, kept raw);
 * fF0 (0xF0), the hit-test position Stg_leaper_queue_hit_test copies from pos and hands to Nearobj_append_single (its u16 y less 0x28 at +0xF2
 *   stays raw: StgPos y is s16);
 * f108 (0x108), the hit flags Stg_leaper_queue_hit_test ORs into Nearobj_append_single's mask, set by Stg_leaper_leap_start and cleared by
 *   Stg_leaper_init and Stg_leaper_leap_air;
 * f10A (0x10A), the rock step Stg_leaper_approach_step adds to f54 and flips (Stg_leaper_start_approach sets it through an s16 store,
 *   kept raw). */
typedef struct {
    u8 pad00[0x8C];  /* the common StgRec fields */
    MATRIX mat;      /* 0x8C */
    StgPos pos_draw; /* 0xAC */
    u8 padB4[0x19];  /* 0xB4 (StgRec fB4 ...; the byte at 0xCC, which Stg_leaper_init clears) */
    s8 turn_side;          /* 0xCD */
    u16 walk_timer;         /* 0xCE */
    u16 wait_timer;         /* 0xD0 */
    u16 approach_timer;         /* 0xD2 */
    u8 padD4[0x1C];  /* 0xD4 (the heading target 0xD6, StgSubCC f0A; the chase record at 0xD8; StgRec fE8, fEC) */
    StgPos hit_pos;      /* 0xF0 */
    u8 padF8[0x10];  /* 0xF8 (StgRec fF8, fFC: Nearobj_append_single's 8-byte result area) */
    u16 hit_attributes;        /* 0x108 */
    u16 tilt_step;        /* 0x10A */
} St13LeaperRec;
PS1_LAYOUT(St13LeaperRec, 0x10C);

/* Zeroes f54, f58, f48, f46, f44, f50, f4E, f4C and sets f00 |= 6; calls Table_lookup_entry_stage(rec, NULL) and
 * Chase_init(rec+0xD8, 9, -0x60). Sets f78 = PS1_A(&St13_leaper_ground_probe_vector), f74 = 0, clears the byte at +0xCC, fE8, the
 * words at +0xEC, fF8 and +0xFC and the halfword at +0x108; f08 = 1, f09 = 0, state = 0, f0B = 0; then calls
 * Stg_leaper_pick_action(rec). */
void Stg_leaper_init(StgRec *rec) {
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Chase_init((u8 *)rec + 0xD8 /* PS1-layout */, 9, -0x60);
    rec->f78 = (s32)PS1_A(&St13_leaper_ground_probe_vector);
    rec->f74 = 0;
    *(u8 *)((u8 *)rec + 0xCC) = 0; /* PS1-layout */
    rec->fE8 = 0;
    rec->fEC = 0;
    rec->fF8 = 0;
    *(u32 *)((u8 *)rec + 0xFC) = 0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x108) = 0; /* PS1-layout */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    Stg_leaper_pick_action(rec);
}

void Stg_start_hit_knockback(StgRec *);
extern u32 St13_leaper_mode_handlers[];
extern u16 St13_leaper_vertical_offsets[];
void Stg_leaper_check_wall_and_ground(StgRec *);
void Stg_leaper_queue_hit_test(StgRec *);

/* Sets pos2 = pos, fix2 = fix, rot2 = rot, fB4 = 0x808080 and pad75[0] = f74; calls Stg_start_hit_knockback(rec) and sets
 * fE8 = Chase_step_toward_player(rec+0xD8, rec); calls St13_leaper_mode_handlers[f09](rec). When f08 != 2: copies pos to +0xAC, adds a
 * St13_leaper_vertical_offsets entry (index from the post-incremented low byte of fCC, masked 0x1F) to fAE, builds a
 * RotMatrixYXZ(&rot, rec+0x8C) and ScaleMatrix(0x200, 0x200, 0x200), calls Stg_leaper_check_wall_and_ground(rec), Stg_leaper_queue_hit_test(rec)
 * unless f09 is 6, and Shadow_queue_actor(rec, 0x28, 0x200, 0) when mask 0x02 of f00 is set. */
void Stg_leaper_frame_update(StgRec *rec) {
    VECTOR scale;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->fB4 = 0x808080;
    rec->f75 = rec->f74;
    Stg_start_hit_knockback(rec);
    rec->fE8 = Chase_step_toward_player((u8 *)rec + 0xD8 /* PS1-layout */, (u8 *)rec);
    PS1_FN(StgFn, St13_leaper_mode_handlers[rec->f09])(rec);
    if (rec->f08 != 2) {
        ((St13LeaperRec *)rec)->pos_draw = ((StgMove *)rec)->pos;
        rec->fAE = rec->fAE + St13_leaper_vertical_offsets[(*(u8 *)&rec->fCC)++];
        *(u8 *)&rec->fCC = *(u8 *)&rec->fCC & 0x1F;
        RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, &((St13LeaperRec *)rec)->mat);
        scale.vx = 0x200;
        scale.vy = 0x200;
        scale.vz = 0x200;
        ScaleMatrix(&((St13LeaperRec *)rec)->mat, &scale);
        Stg_leaper_check_wall_and_ground(rec);
        if (rec->f09 != 6) {
            Stg_leaper_queue_hit_test(rec);
        }
        if (rec->f00 & 2) {
            Shadow_queue_actor((u8 *)rec, 0x28, 0x200, 0);
        }
    }
}

extern u16 St13_leaper_action_durations[];

/* Picks the next action: 14 times in 16 (rand() & 0xF below 0xE) walk (mode 0, f44 = 0x64, f46 = f4E = 0, a random
 * turn side at +0xCD, a duration from St13_leaper_action_durations at +0xCE); otherwise wait (mode 2, a duration from the same table at
 * fD0). Then state 0 and one Stg_leaper_frame_update. Called by the init and at the end of every mode.
 * Copies: st09, st0e, st13 (family 531). */
void Stg_leaper_pick_action(StgRec *rec) {
    u32 pick_ce;
    u32 pick_d0;

    if ((rand() & 0xF) < 0xE) {
        *(u8 *)((u8 *)rec + 0xCD) /* PS1-layout */ = rand() & 1;
        rec->vel_x = 0x64;
        rec->vel_y = 0;
        rec->accel_y = 0;
        pick_ce = St13_leaper_action_durations[rand() & 7];
        rec->f09 = 0;
        ((St13LeaperRec *)rec)->walk_timer = pick_ce;
    } else {
        pick_d0 = St13_leaper_action_durations[rand() & 7];
        rec->f09 = 2;
        ((St13LeaperRec *)rec)->wait_timer = pick_d0;
    }
    rec->state = 0;
    Stg_leaper_frame_update(rec);
}

/* Start an approach (mode 4) when the probe word fE8 is set: tilt f54 = 0x40, forward speed f44 = 0xC8, the rock step
 * +0x10A = 0x20, the approach count +0xD2 = 0x5A, f46 = f4E = 0, mode 4, state 0. Called from the walk step and the
 * mode-2 wait. Copies: st09, st0e, st13 (family 604). */
void Stg_leaper_start_approach(StgRec *rec) {
    if (rec->fE8 != 0) {
        rec->rot_x = 0x40;
        rec->vel_x = 0xC8;
        *(s16 *)((u8 *)rec + 0x10A) = 0x20; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0xD2) = 0x5A; /* PS1-layout */
        rec->vel_y = 0;
        rec->accel_y = 0;
        rec->f09 = 4;
        rec->state = 0;
    }
}


/* The same function as st0e's Stg_start_hit_knockback (identical asm: tools/families.py).
 * The same function as st09's Stg_start_hit_knockback (identical asm: tools/families.py). */
/* On a hit outside reaction mode 6, computes facing from the hit record,
 * sets movement and reaction fields, and starts the reaction step. */
/* FAKEMATCH(D7, edited body): the motion member address is held across Bearing_turn_quadrant for the hit countdown store (2026-11-08), as in the st09 copy (Stg_start_hit_knockback, 0x80116104); functest st13_Stg_start_hit_knockback */
void Stg_start_hit_knockback(StgRec *rec) {
    s32 facing;
    StgTurnMotionCC *motion = &((StgTurnMotionRec *)rec)->motion;

    if ((rec->f09 != 6) && (rec->fF8 & 0x38000000)) {
        ((StgTurnMotionRec *)rec)->motion.proximity_flags = 0;
        facing = Bearing_turn_quadrant(&rec->pos, (u8 *)&((StgTurnMotionRec *)rec)->motion.hit_bearing, rec->f56, 0);
        if (facing & 0xFFFF0000) {
            rec->f56 = (facing + 0x800) & 0xFFF;
        } else {
            rec->f56 = facing;
        }
        rec->vel_x = 0x80; /* store order kept for the match: f44 first loads the 0x80 register before the -0x300 one */
        rec->vel_y = -0x300;
        rec->accel_y = 0x80;
        motion->hit_countdown = 8;
        rec->f74 = 1;
        Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, (s32) rec->vel_z);
        rec->f09 = 6;
        rec->state = 0;
        rec->vel_y = (u16) rec->vel_y + (u16) rec->accel_y;
    }
}

/* Saves the halfword at +0x54 and zeroes it, clears the flag word at +0xEC and ORs 1 into it when Contact_move_actor returns any of the 0xF00
 * bits. When byte +0x74 is 0 it reads Record_height_probe. If that height differs from the s16 at +0x2E, then with byte +0x75 equal to 0 pos and
 * fix are restored from pos2 and fix2 and 4 is ORed into the flag word; if it is equal, the height is stored in pos.y and (<< 16) in the
 * word at +0x38. In that +0x74 == 0 case it ORs 2 into the flag word. It then restores the halfword at +0x54. */
/* FAKEMATCH(ps1-split, D7, edited body): the high half of f2C through PS1_GET_WORD_HI_S16, and the final OR of 2 into the declared flag word fEC through PS1_OR_WORD_VIA, which the original makes through the block base at 0xCC (+0x20); PC: the declared word (R1, user 2026-11-19). That base is formed before Contact_move_actor and used once after the later calls (D7, refused 2026-11-02). Functest st13_Stg_leaper_check_wall_and_ground. */
void Stg_leaper_check_wall_and_ground(StgRec *rec) {
    StgMove *m;
    u16 saved_f54; /* NEEDED: u16; a u32 or s32 local changes one line */
    u8 *blk;
    s32 ground_y;

    saved_f54 = rec->rot_x;
    rec->rot_x = 0;
    rec->fEC = 0;
    blk = (u8 *)rec + 0xCC; /* PS1-layout: the block at 0xCC, the base the original ORs fEC through */
    if (Contact_move_actor((u8 *)rec) & 0xF00) {
        rec->fEC |= 1;
    }
    if ((s8)rec->f74 == 0) {
        ground_y = Record_height_probe((u8 *)rec);
        if (ground_y != PS1_GET_WORD_HI_S16(rec->f2C)) {
            if ((s8)rec->f75 == 0) {
                m = (StgMove *)rec;
                m->pos = m->pos2;
                m->fix = m->fix2;
                rec->fEC |= 4;
            }
        } else {
            rec->pos.y = ground_y;
            STG_SET_HALF_PAIR_WORD(rec->f38.x, rec->f38.y, (u32)ground_y << 0x10);
        }
        PS1_OR_WORD_VIA(blk, 0x20, rec->fEC, 2);
    }
    rec->rot_x = saved_f54;
}


/* Sets fF8 = 0, copies the 8 bytes of pos to +0xF0 and subtracts 0x28 from the halfword at +0xF2, then calls
 * Nearobj_append_single(rec+0xF0, 0x28, 0, 0x8000, f01, rec+0xF8, (u16 at +0x108) | 0x04080000, 0x800000, 0). */
void Stg_leaper_queue_hit_test(StgRec *rec) {
    rec->fF8 = 0;
    ((St13LeaperRec *)rec)->hit_pos = ((StgMove *)rec)->pos;
    *(u16 *)((u8 *)rec + 0xF2) -= 0x28; /* PS1-layout */
    Nearobj_append_single((u8 *)&((St13LeaperRec *)rec)->hit_pos, 0x28, 0, 0x8000, rec->f01, (u8 *)rec + 0xF8 /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, ((St13LeaperRec *)rec)->hit_attributes | 0x04080000, 0x800000, 0);
}

void Stg_leaper_tilt_forward(StgRec *arg0);
void Stg_leaper_walk_step(StgRec *);

/* Calls Stg_leaper_tilt_forward(rec) when state is 0, else Stg_leaper_walk_step(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_d(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_tilt_forward(rec);
    } else {
        Stg_leaper_walk_step(rec);
    }
}

/* When f54 is 0xC0 increments state; otherwise adds 0x20 to f54. */
void Stg_leaper_tilt_forward(StgRec *rec) {
    s16 ang54;

    ang54 = rec->rot_x;
    if (ang54 == 0xC0) {
        rec->state += 1;
        return;
    }
    rec->rot_x = ang54 + 0x20;
}

s32 Stg_leaper_check_blocked(StgRec *arg0);
void Stg_leaper_turn_back_start(StgRec *arg0);
void Stg_leaper_leap_start(StgRec *arg0);

/* When Stg_leaper_check_blocked(rec) is 0, decrements the +0xCE halfword; when it reaches 0 calls Stg_leaper_pick_action(rec) and
 * returns. Otherwise, when (rand() & 0xF) >= 0xA, adds 0x40 to f56 if the s8 at +0xCD is nonzero (else subtracts
 * 0x40) and masks f56 with 0xFFF. Then Actor_move_by_heading and Stg_leaper_start_approach(rec). */
void Stg_leaper_walk_step(StgRec *rec) {
    u16 cnt;

    if (Stg_leaper_check_blocked(rec) == 0) {
        cnt = ((St13LeaperRec *)rec)->walk_timer;
        cnt--;
        ((St13LeaperRec *)rec)->walk_timer = cnt;
        if (cnt == 0) {
            Stg_leaper_pick_action(rec);
            return;
        }
        if ((rand() & 0xF) >= 0xA) {
            if (((St13LeaperRec *)rec)->turn_side != 0) {
                rec->f56 += 0x40;
            } else {
                rec->f56 -= 0x40;
            }
            rec->f56 &= 0xFFF;
        }
        Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
        Stg_leaper_start_approach(rec);
    }
}

/* Returns 1 after Stg_leaper_turn_back_start(rec) when mask 0x1 of fEC is set; else returns -1 after Stg_leaper_leap_start(rec) when
 * mask 0x4 is set; else 0. */
s32 Stg_leaper_check_blocked(StgRec *rec) {
    u32 flags = rec->fEC;

    if (flags & 1) {
        Stg_leaper_turn_back_start(rec);
        return 1;
    }
    if (flags & 4) {
        Stg_leaper_leap_start(rec);
        return -1;
    }
    return 0;
}

/* Four words (0x34..0x43 of the record, 0x1C..0x2B). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);
/* Turn back at a wall (Stg_leaper_check_blocked, fEC bit 0): restores the position (8 bytes at +0x14) and the 16 bytes
 * after it from the previous frame's copies at +0x2C / +0x34, aims the target heading +0xD6 half a turn from f56,
 * then mode 1 (the turn-back step), state 0. Copies: st09, st0e, st13 (family 575). */
void Stg_leaper_turn_back_start(StgRec *rec) {
    rec->pos = ((StgMove *)rec)->pos2;
    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2; /* a whole 16-byte StgPos32 copy: no signed access (BASE copied it as the u32 StgQuad) */
    rec->f09 = 1;
    rec->state = 0;
    *(s16 *)((u8 *)rec + 0xD6) = (rec->f56 + 0x800) & 0xFFF; /* PS1-layout */
}

extern u32 Stage_class_60_kind_table;

/* Leap off an edge (Stg_leaper_check_blocked, fEC bit 2) or at the end of an approach: forward speed f44 = 0x180,
 * upward speed f46 = -0x200 (negative Y is up), gravity f4E = 0x50, nose up f54 = 0xE80, sound 0x15C at the position,
 * airborne f74 = 1, one move (Actor_move_by_heading) and f46 += f4E. +0x108 keeps the state byte of the record at entry f02 of
 * the table Stage_class_60_kind_table holds; then mode 5 (the leap), state 0. Copies: st09, st0e, st13 (family 532). */
void Stg_leaper_leap_start(StgRec *rec) {
    u32 st;

    rec->vel_x = 0x180;
    rec->vel_y = -0x200;
    rec->accel_y = 0x50;
    rec->rot_x = 0xE80;
    Sound_queue_command_at(0x15C, &rec->pos);
    rec->f74 = 1;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
    rec->vel_y += rec->accel_y;
    st = PS1_P(StgRec, PS1_P(u32, Stage_class_60_kind_table)[rec->f02])->state;
    rec->f09 = 5;
    rec->state = 0;
    *(u16 *)((u8 *)rec + 0x108) = st; /* PS1-layout */
}

/* Steps heading f56 toward the target at +0xD6 and eases angle f54 toward zero.
 * When heading already equals the target, calls Stg_leaper_pick_action before changing either angle.
 * The same function as st09 Stg_leaper_turn_back_step (identical asm, F537). */
void Stg_leaper_turn_back_step(StgRec *r) {
    StgSubCC *cc = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout; D7 R1 (2026-11-11): one field (f0A, record +0xD6); the asm forms the base once at the top (addiu a1, a0, 0xCC in the delay slot of the Stg_leaper_pick_action call, which returns) and reads f0A through it on the stepping path */
    s32 angle;

    if (r->f56 == cc->heading_target) {
        Stg_leaper_pick_action(r);
        return;
    }
    angle = r->rot_x;
    if (angle != 0) {
        if (angle >= 0x800) {
            r->rot_x += 0x20;
        } else {
            r->rot_x -= 0x20;
        }
        r->rot_x &= 0xFFF;
    }
    if (cc->heading_target < r->f56) {
        r->f56 -= 0x40;
    } else {
        r->f56 += 0x40;
    }
    r->f56 &= 0xFFF;
}

/* Modes 2 (wait) and 3 (rest after a landing): levels the tilt f54 by 0x20 toward 0 / 0x1000. When the counter (low
 * halfword at +0xD0) is already 0, picks the next action (Stg_leaper_pick_action) and returns; otherwise counts it down and, in
 * mode 2, tries to start an approach (Stg_leaper_start_approach; acts only when the probe word fE8 is set).
 * Copies: st09, st0e, st13 (family 555). */
void Stg_leaper_wait_step(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record at +0xCC, viewed as StgSubCC */
    s32 angle;

    angle = rec->rot_x;
    if (angle != 0) {
        if (angle >= 0x800) {
            rec->rot_x += 0x20;
        } else {
            rec->rot_x -= 0x20;
        }
        rec->rot_x &= 0xFFF;
    }
    if (*(u16 *)&sub->f04 == 0) { /* PS1-layout: the low halfword of the word at +0xD0 is the counter */
        Stg_leaper_pick_action(rec);
        return;
    }
    *(u16 *)&sub->f04 = *(u16 *)&sub->f04 - 1;
    if (rec->f09 == 2) {
        Stg_leaper_start_approach(rec);
    }
}

void Stg_leaper_turn_to_player(StgRec *);
void Stg_leaper_approach_step(StgRec *arg0);

/* Calls Stg_leaper_turn_to_player(rec) when state is 0, else Stg_leaper_approach_step(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_e(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_turn_to_player(rec);
    } else {
        Stg_leaper_approach_step(rec);
    }
}

/* r = Bearing_step_yaw(&pos, Player_work_pos, f56, 0x80). When (r << 16) is nonzero, f56 = (f56 + r) & 0xFFF; otherwise
 * state += 1. */
void Stg_leaper_turn_to_player(StgRec *rec) {
    s32 turn;

    turn = Bearing_step_yaw((SVECTOR *) &rec->pos, (SVECTOR *) Player_work_pos, rec->f56, 0x80);
    if (((u32)turn << 0x10) != 0) {
        rec->f56 = ((u16) rec->f56 + turn) & 0xFFF;
        return;
    }
    rec->state += 1;
}

/* Does nothing unless Stg_leaper_check_blocked(rec) is 0. Then f54 = (u16)f54 + the +0x10A halfword; at f54 == 0x40 sets
 * +0x10A = 0x20, at f54 == 0x180 sets +0x10A = -0x20. When the +0xD2 halfword is nonzero: decrements it, calls
 * Actor_move_by_heading, and tests Bearing_in_opposed_windows_vec(rec+0x1C, f56, 0x400, &pl->fix, D_800B5206[0], 0x800): a nonzero result
 * calls Stg_leaper_leap_start(rec) only when (u32)f80 <= 0x9C40; a zero result with (u32)f80 > 0x3D08F falls to the same
 * code as a zero +0xD2 halfword, which sets the +0xD0 halfword = 0x1E, f09 = 3, state = 0. */
void Stg_leaper_approach_step(StgRec *rec) {
    s16 ang;
    u32 cnt;
    u8 *pl = Player_work; /* PS1-layout: Player_work base, kept across the calls */

    if (Stg_leaper_check_blocked(rec) == 0) {
        ang = rec->rot_x + ((St13LeaperRec *)rec)->tilt_step;
        rec->rot_x = ang;
        if (ang == 0x40) {
            ((St13LeaperRec *)rec)->tilt_step = 0x20;
        }
        if (rec->rot_x == 0x180) {
            /* NEEDED (subrec8): through the u16 field f10A this store compiles as ori 0xFFE0 instead of addiu -0x20 (1 differing line, make check red
             * at db31854610); the field stays u16 for the lhu read above */
            *(s16 *)((u8 *)rec + 0x10A) = -0x20; /* PS1-layout */
        }
        cnt = ((St13LeaperRec *)rec)->approach_timer;
        if (cnt != 0) {
            cnt--;
            ((St13LeaperRec *)rec)->approach_timer = cnt;
            Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&((PL_WORK *)pl)->fix, (s32) D_800B5206[0], 0x800) != 0) {
                if ((u32) rec->f80 <= 0x9C40U) {
                    Stg_leaper_leap_start(rec);
                }
            } else if ((u32) rec->f80 > 0x3D08FU) {
                goto block_10;
            }
        } else {
block_10:
            ((St13LeaperRec *)rec)->wait_timer = 0x1E;
            rec->f09 = 3;
            rec->state = 0;
        }
    }
}

void Stg_leaper_leap_air(StgRec *);
void Stg_leaper_leap_rebound_fall(StgRec *);

/* Calls Stg_leaper_leap_air(rec) when state is 0, else Stg_leaper_leap_rebound_fall(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_f(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_leap_air(rec);
    } else {
        Stg_leaper_leap_rebound_fall(rec);
    }
}

/* Sub-state 0 of the leap (mode 5): a wall (fEC bit 0) stops the forward speed f44. Landed (f74 is 0): +0x108 = 0,
 * then mode 3 (the rest) for 0x1E frames (+0xD0). A contact (fF8 mask 0x02000000): +0x108 = 0, half a turn of f56 and
 * the next sub-state. Otherwise one move (Actor_move_by_heading) and the gravity f4E added to the vertical speed f46.
 * Copies: st09, st0e, st13 (family 524). */
void Stg_leaper_leap_air(StgRec *rec) {
    if (rec->fEC & 1) {
        rec->vel_x = 0;
    }
    if ((s8) rec->f74 == 0) {
        *(s16 *)((u8 *)rec + 0xD0) = 0x1E; /* PS1-layout */
        ((St13LeaperRec *)rec)->hit_attributes = 0;
        rec->f09 = 3;
        rec->state = 0;
        return;
    }
    if (rec->fF8 & 0x02000000) {
        /* matching form: u8 `st` (as u32 or s32: 6 differing lines, same size) */
        u8 st = rec->state + 1;
        ((St13LeaperRec *)rec)->hit_attributes = 0;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        rec->state = st;
        return;
    }
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, (s32) rec->vel_z);
    rec->vel_y += rec->accel_y;
}

/* Sets f44 = 0 when mask 0x1 of the word at +0xEC is set. When (s8)f74 is 0: +0xD0 = 0x1E, f09 = 3, state = 0;
 * otherwise calls Actor_move_by_heading and adds (u16)f4E to f46. */
void Stg_leaper_leap_rebound_fall(StgRec *rec) {
    if (rec->fEC & 1) {
        rec->vel_x = 0;
    }
    if ((s8) rec->f74 == 0) {
        *(s16 *)((u8 *)rec + 0xD0) = 0x1E; /* PS1-layout */
        rec->f09 = 3;
        rec->state = 0;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    rec->vel_y = (u16) rec->vel_y + (u16) rec->accel_y;
}

/* Decrements the +0xD4 halfword and adds 0x200 to f54 (masked 0xFFF). When that count reaches 0, mask 0x1 of fEC
 * is set or (s8)f74 is 0: allocates an StgFx and, only when it is non-NULL, fills it (kind 5, f2 0x80, f3 0, f38 =
 * pos); then, whether or not fx was allocated, calls Stage_pickup_drop_first(rec, &pos) and sets f08 = 2, f09 = 0, state =
 * 0. Otherwise calls Actor_move_by_heading and adds (u16)f4E to f46. */
void Stg_leaper_hit_spin_and_explode(StgRec *r) {
    u16 cnt;
    s32 done;
    StgFx *fx;

    cnt = *(u16 *)&r->fD4 - 1;
    done = cnt == 0;
    r->rot_x = (r->rot_x + 0x200) & 0xFFF;
    *(u16 *)&r->fD4 = cnt;
    if (r->fEC & 1) {
        done = 1;
    }
    if ((s8)r->f74 == 0) {
        done = 1;
    }
    if (done) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != 0) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0;
            fx->pos = r->pos;
        }
        Stage_pickup_drop_first(r, &r->pos);
        r->f08 = 2;
        r->f09 = 0;
        r->state = 0;
        return;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
    r->vel_y = (u16)r->vel_y + r->accel_y;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_record_10C_free_45F8(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St13_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_sprite_fx_handlers[obj->f08])(obj);
}

/* A 3-byte lookup table in .data (head.data.s), copied to the stack by value (lb/sb), as the original does. */
typedef struct {
    u8 v[3];
} Tab3;
PS1_LAYOUT(Tab3, 3);

extern Tab3 St13_sprite_fx_case3_f24_bytes;
extern Tab3 St13_sprite_fx_case3_f0C_bytes;

/* The Stg_sprite_fx_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st00, st09, st0a, st0b, st0c, st10, st11, st14, st19, st1a, st1d. */
/* Sets kind |= 2 on the StgFx and switches on f3; every case also sets f14, f22, f23 and f18 to constants. Case 0:
 * f08 = 1, f24 = 0x30, f0B = 3. Case 1: f08 = 2, f09 = 1, f24 = 1, the +0xA halfword = 0, and f18/f26 chosen by
 * (s8)f0C of 0, 1, 2. Case 2: f08 = 3, f09 = f3, f26 = 0x10, f24 = 0x28, +0xA = 0. Case 3: f08 = 4, f09 = 0xC, f26
 * = 0, +0xA = 0, f24 and f0C from the Tab3 tables St13_sprite_fx_case3_f24_bytes and St13_sprite_fx_case3_f0C_bytes at (s8)f0C, kind |= 0x20. Case 4: f08
 * = 3, f09 = 0, f26 = 0, f24 = 0x28, +0xA = 0, kind |= 0x20. */
void Stg_sprite_fx_init(StgRec *rec) {
    StgFx *h = (StgFx *)rec;
    s32 c;

    h->flag |= 2;
    /* matching form: `h->f3` read twice (cached in a local: 12 differing lines, same size) */
    switch (h->f3) {
    case 0:
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f23 = 0x20;
        h->f24 = 0x30;
        h->f08 = 1;
        h->f18 = 0x2E808080;
        h->f0B = 3;
        return;
    case 1:
        /* Matching form: the sign-extended f0C is read into an s32 local first, then f24 and f14 are stored (the store order is kept for the
         * match; reading it in the switch or after f14 schedules the load elsewhere). */
        c = *(s8 *)&h->f0C;
        h->f24 = 1;
        h->f14 = 0x3D48000E;
        h->f08 = 2;
        h->f09 = 1;
        h->f22 = 0x40;
        h->f23 = 0x20;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        switch (c) {
        case 0:
            h->f18 = 0x2E000080;
            h->f26 = 8;
            return;
        case 1:
            h->f18 = 0x2E008000;
            h->f26 = 0x800;
            return;
        case 2:
            h->f18 = 0x2E008080;
            h->f26 = 0x808;
            return;
        }
        break;
    case 2:
        /* Matching form: f22 is stored between f14 and f18 (the store order is kept for the match). */
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f18 = 0x2E000080;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f26 = 0x10;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        h->f24 = 0x28;
        h->f09 = h->f3;
        return;
    case 3:
        h->f14 = 0x3D48002E;
        h->f22 = 0xE0;
        h->f23 = 0x60;
        h->f08 = 4;
        h->f09 = 0xC;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        h->f18 = 0x2E808080;
        h->f26 = 0;
        {
            /* the two lookup tables are copied from .data at this point of the case, after the stores above */
            Tab3 a = St13_sprite_fx_case3_f24_bytes;
            Tab3 b = St13_sprite_fx_case3_f0C_bytes;

            h->f24 = a.v[*(s8 *)&h->f0C];
            h->f0C = b.v[*(s8 *)&h->f0C];
            h->flag |= 0x20;
        }
        return;
    case 4:
        h->f14 = 0x3D08000E;
        h->f22 = 0xE0;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f18 = 0x2E000080;
        h->f09 = 0;
        STG_SET_BYTE_PAIR(h->f0A, h->f0B, 0, 0);
        h->f26 = 0;
        h->f24 = 0x28;
        h->flag |= 0x20;
        return;
    }
}

/* Decrements f0B; at 0 calls Pool_release_small_effect(rec), else adds 0xFFDFDFE0 to the word at +0x18 and 8 to the halfword
 * at +0x24.
 * Slot 1 of the sprite effect's state table (by f08) St13_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)rec)->f24_lo += 8; /* PS1-layout */
}

/* Switch on f09. For f09 of 0: sets f09 = 1, picks f18 and f26 by (s8)f0C (0, 1, 2), then continues into the step
 * below; for f09 of 1 goes straight to it; for f09 >= 2 returns. The step: when (s16)f24 >= 0x20 sets f09 = 2 and
 * f24 = 0, else f24 = (s16)f24 + 6 and f18 += f26.
 * Slot 2 of the sprite effect's state table (by f08) St13_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the original extra move and the eight-byte frame, changes twelve listing lines and shrinks the function from 228 to 216 bytes) */
    s32 mode;

    mode = fx->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        fx->f09 = 1;
        switch (*(s8 *)&fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            break;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            break;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            break;
        }
    }
    temp = fx->f24;
    if (temp >= 0x20) {
        fx->f09 = 2;
        fx->f24 = 0;
        return;
    }
    fx->f24 = temp + 6;
    fx->f18 += fx->f26;
}

/* When f24 (signed) is <= 0 calls Pool_release_small_effect(rec); otherwise subtracts 8 from f24 and f26 from f18.
 * Slot 3 of the sprite effect's state table (by f08) St13_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0 calls Pool_release_small_effect(rec); otherwise adds 0xFFF5F5F6 to the word at +0x18, adds f0C to the halfword
 * at +0x24 and decrements f09.
 * Slot 4 of the sprite effect's state table (by f08) St13_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *rec) {
    if (rec->f09 == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)rec)->f24_lo += rec->f0C; /* PS1-layout */
    rec->f09--;
}

extern u32 St13_fx_subtype_handlers[];

/* Calls St13_fx_subtype_handlers[f3](h) through a PS1_FN(StgFxFn) table. */
void Stg_dispatch_subtype(ObjHdr *h) {
    PS1_FN(StgFxFn, St13_fx_subtype_handlers[((StgFx *)h)->f3])(((StgFx *)h));
}

extern u32 St13_wandering_spark_handlers[];

/* Calls St13_wandering_spark_handlers[f08](h) through a PS1_FN(StgFn) table. */
void St13_dispatch_wandering_spark(StgFx *h) {
    PS1_FN(StgFn, St13_wandering_spark_handlers[((StgRec *)h)->f08])(((StgRec *)h));
}

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as the spark initialiser fills it in. */
typedef struct {
    u8 kind;         /* 0x00 */
    u8 link_high_byte;          /* 0x01 */
    u8 pad2[6];
    u8 handler_index;          /* 0x08 */
    u8 f09;          /* 0x09 */
    u8 f0A;          /* 0x0A */
    u8 f0B;          /* 0x0B */
    u8 pad0C;
    s8 phase_seed;          /* 0x0D */
    u8 pad0E[6];
    u32 f14;         /* 0x14 */
    u32 f18;         /* 0x18 */
    u16 pos_x;         /* 0x1C */
    u16 pos_y;         /* 0x1E */
    u16 pos_z;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 radius;         /* 0x24 */
    u8 pad26[6];
    u16 bob_phase;         /* 0x2C */
    s16 life_timer;         /* 0x2E */
    u32 hit_word;         /* 0x30 */
    u32 owner_slots;         /* 0x34 */
    u16 f38;         /* 0x38 */
    u16 base_y;         /* 0x3A */
    u16 f3C;         /* 0x3C */
    u8 pad3E[2];
    u8 shade;          /* 0x40 */
    u8 frame_index;          /* 0x41 */
    s16 wander_phase;         /* 0x42 */
    u8 pad44[4];
} StgFxSparkInit;
extern u8 St13_spark_frame_pairs[0x10];
extern u8 St13_spark_frame_pairs_second[];

/* Sets f08 = 1, f40 = 0x80, f2E = 0x24, clears f09, f0A, f0B, f2C, f30 and f34, kind |= 2, f42 = f0D, f41 = rand()
 * & 3, f38/f3A/f3C = f1C/f1E/f20. f14 = 0x3D08002E, f18 = 0x2E000000 with f40 in each colour byte, f22/f23 from
 * St13_spark_frame_pairs/St13_spark_frame_pairs_second[f41 * 2], f24 = 0x20; calls Nearobj_append_single(rec+0x1C, 0x20, 0, 0xA000, f01, rec+0x30,
 * 0x68000010, 0, 0x80). */
void Stg_fx_spark_init(StgRec *h) {
    StgFxSparkInit *init = (StgFxSparkInit *)h;
    u32 shade;

    init->handler_index = 1;
    init->shade = 0x80;
    init->life_timer = 0x24;
    init->f09 = 0;
    init->f0A = 0;
    init->f0B = 0;
    init->bob_phase = 0;
    init->kind = init->kind | 2;
    init->wander_phase = init->phase_seed;
    init->frame_index = rand() & 3;
    init->hit_word = 0;
    init->owner_slots = 0;
    init->f38 = init->pos_x;
    init->base_y = init->pos_y;
    init->f3C = init->pos_z;
    shade = init->shade;
    init->f14 = 0x3D08002E;
    init->f18 = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
    /* f41 is read again for f23 (not cached in a local): caching it changes 8 lines and shrinks the function from 308 to 300 bytes */
    init->f22 = St13_spark_frame_pairs[init->frame_index * 2];
    init->f23 = St13_spark_frame_pairs_second[init->frame_index * 2];
    init->radius = 0x20;
    Nearobj_append_single((u8 *)init + 0x1C /* PS1-layout */, 0x20, 0, 0xA000, init->link_high_byte, (u8 *)init + 0x30 /* PS1-layout */, 0x68000010, 0, 0x80);
}

s32 Map_probe_floor(u8 *, s32 *, s32, u32);
s32 Map_probe_move_blocked(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);
extern s32 St13_spark_ground_probe_vector[3];

/* PS1-layout: the effect record (the StgFx slot, 0x48 bytes) as this handler sees the part before 0x28 and the flags. */
typedef struct {
    u8 pad0;
    u8 link_high_byte;          /* 0x01 */
    u8 pad2[6];
    u8 handler_index;          /* 0x08 */
    u8 pad9[0xF];
    u32 f18;         /* 0x18 */
    u16 pos_x;         /* 0x1C */
    u16 pos_y;         /* 0x1E */
    u16 pos_z;         /* 0x20 */
    u8 f22;          /* 0x22 */
    u8 f23;          /* 0x23 */
    u16 radius;         /* 0x24 */
    u8 pad26[8];
    s16 life_timer;         /* 0x2E */
    u32 hit_word;         /* 0x30 */
    u8 pad34[0xC];
    u8 shade;          /* 0x40 */
    u8 pad41[3];
} StgFxSpark;
PS1_LAYOUT(StgFxSpark, 0x44);

/* PS1-layout: the part of the same record from 0x28 (angle, timers, the animation block at +8, the height base +0x12, the colour and frame bytes). */
typedef struct {
    s32 base_heading;          /* 0x28 */
    u16 bob_phase;          /* 0x2C */
    s16 life_timer;          /* 0x2E */
    s32 hit_word;          /* 0x30 */
    u8 padC[6];
    u16 base_y;         /* 0x3A */
    u8 pad14[4];
    u8 shade;          /* 0x40 */
    u8 frame_index;          /* 0x41 */
    u16 wander_phase;         /* 0x42 */
} StgFxSparkTail;
PS1_LAYOUT(StgFxSparkTail, 0x1C);

/* When Map_probe_move_blocked(rec+0x1C, rec+0x1C, St13_spark_ground_probe_vector, f01) is 0 and mask 0x02000000 of f30 is clear: f40 = 0x80
 * when the s16 at +0x2E is >= 6, else that value * 0x10; f18 = 0x2E000000 with f40 in each colour byte; steps the
 * byte at +0x41 (back to 0 at 7) and loads f22/f23 from St13_spark_frame_pairs/St13_spark_frame_pairs_second[that * 2]; f24 += 2; moves f1C/f20
 * by rsin/rcos terms and sets f1E from the halfword at +0x3A plus an rsin term (lowered to Map_probe_floor's height
 * when that is lower); calls Nearobj_append_single; clears the word at +0x30, decrements the halfword at +0x2E and does
 * f08 += 1 when it reaches 0. Otherwise f08 += 1. */
void Stg_spark_wander_step(StgRec *h) {
    StgFxSpark *fx = (StgFxSpark *)h;
    StgFxSparkTail *t = (StgFxSparkTail *)((u8 *)fx + 0x28 /* PS1-layout */);
    StgPos sp; /* Map_probe_floor copies all eight bytes of the position; w is never written (stack residue on the PS1) */
    s32 ang;
    s32 scale_input;
    s32 shade;
    s16 ground_height; /* kept s16: s32 changes 4 lines (628 -> 624 bytes) */

    if (Map_probe_move_blocked((u8 *)fx + 0x1C /* PS1-layout */, (u8 *)fx + 0x1C /* PS1-layout */, St13_spark_ground_probe_vector, fx->link_high_byte) == 0 && !(fx->hit_word & 0x02000000)) {
        scale_input = fx->life_timer;
        if (scale_input >= 6) {
            fx->shade = 0x80;
        } else {
            fx->shade = scale_input * 0x10;
        }
        shade = t->shade;
        fx->f18 = 0x2E000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
        t->frame_index = t->frame_index + 1;
        if (t->frame_index >= 7) {
            t->frame_index = 0;
        }
        fx->f22 = St13_spark_frame_pairs[t->frame_index * 2];
        fx->f23 = St13_spark_frame_pairs_second[t->frame_index * 2];
        fx->radius = fx->radius + 2;
        t->wander_phase = t->wander_phase + 1;
        ang = (t->base_heading + ((s32)((u32)rsin((u32)(t->wander_phase & 0x3F) << 6) << 8) >> 12)) & 0xFFF;
        fx->pos_x = fx->pos_x + ((rsin(ang) * 0x28) >> 12);
        fx->pos_z = fx->pos_z + ((rcos(ang) * 0x28) >> 12);
        t->bob_phase = (t->bob_phase + 0x20) & 0xFFF;
        fx->pos_y = t->base_y + ((rsin(t->bob_phase) * 0x50) >> 12);
        sp.x = fx->pos_x;
        sp.y = fx->pos_y;
        sp.z = fx->pos_z;
        PS1_RESIDUE(sp.w);
        sp.y = Map_probe_floor((u8 *)&sp, St13_spark_ground_probe_vector, 0, fx->link_high_byte);
        ground_height = sp.y;
        if (ground_height < (s16)fx->pos_y) {
            fx->pos_y = ground_height;
        }
        Nearobj_append_single((u8 *)fx + 0x1C /* PS1-layout */, fx->radius, 0, 0xA000, fx->link_high_byte, (u8 *)t + 8 /* PS1-layout */, 0x68000010, 0, 0x80);
        t->hit_word = 0;
        /* NEEDED: caching `t->f6` in a local gives 6 differing lines, size 628 -> 620 B (formlint). */
        t->life_timer = t->life_timer - 1;
        if (t->life_timer == 0) {
            fx->handler_index = fx->handler_index + 1;
        }
    } else {
        fx->handler_index = fx->handler_index + 1;
    }
}

/* obj = Nearobj_lookup_id((s8)f0C); decrements the byte at obj+0xC, then calls Pool_release_small_effect(rec). */
void Stg_spark_release_from_emitter(StgRec *rec) {
    StgRec *obj = (StgRec *)Nearobj_lookup_id(*(s8 *)&rec->f0C);
    obj->f0C--;
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St13_watch_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_watch_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_watch(ObjHdr *hdr) {
    PS1_FN(StgFn, St13_watch_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}
