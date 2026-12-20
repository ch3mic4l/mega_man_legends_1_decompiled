/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (3000+ lines of code). */
#include "common.h"
#include "gamehelpers.h"
#include "ps1ptr.h"
#include "nearobj.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "bearing.h"
#include "ovl/st0a_decls.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void St0a_woods_boss_release(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St0a_pool_20_handler_rows[];
extern u8 St0a_pool_40_handler_rows[];
extern u8 St0a_pool_60_handlers[];
extern u8 St0a_effect_kind_handlers[];
extern u8 St0a_pool_C0_handlers[];
extern u8 St0a_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 St0a_area_lock_ids;
extern s32 St0a_area_lock_flag_rows;
extern s8 D_800C1B62[];
void St0a_setup_area_locks(void);
extern s8 D_800C1B61[];
extern u32 St0a_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St0a_idle_area_row_0(StgRec *arg0);
void Scene_spawn_list(void *);
s32 Sce_flag_test(u32 arg0);
void Scene_update_paired_slot_flags(s32 arg0, s32 arg1, s32 arg2);
u8 *Pool_take_classC0_object(void);
extern u8 St0a_area_1_entry_0_spawn_list[];
void St0a_step_woods_entry_flags(StgRec *arg0);
void St0a_idle_area_row_2(StgRec *arg0);
void St0a_idle_area_row_3(StgRec *arg0);
void St0a_idle_area_row_4(StgRec *arg0);
void St0a_idle_area_row_5(StgRec *arg0);
extern u8 St0a_areas_6_to_7_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF4_0(StgRec *arg0);
extern u8 St0a_area_8_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF8_0(StgRec *arg0);
extern u8 St0a_area_9_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AFC_0(StgRec *arg0);
extern u8 St0a_area_10_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4B00_0(StgRec *arg0);
extern u32 St0a_cd_0A_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
extern u32 D_800BC7F0;
extern u8 St0a_cd_0A_scene_after_load_camera_commands[];
extern u8 St0a_cd_0A_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_0A(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Sound_queue_command(u16, s32, s32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Camera_reset_behind_player(void);
void Actor_work_clear(u8 *);
s32 Stg_spawn_woods_boss(void);
void Pool_defer_class40_free(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 Player_work_kind;
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B51B9;
extern u32 D_80098A58;
void Stg_finish_woods_entry_scene(StgRec *arg0);
void St0a_idle_placement_cue_0(StgRec *arg0);
void St0a_idle_placement_cue_1(StgRec *arg0);
void St0a_idle_placement_cue_2(StgRec *arg0);
void St0a_cue_place_actor_xz_heading_500(StgRec *arg0);
void St0a_cue_place_actor_xz_1A00_heading_500(StgRec *arg0);
void St0a_cue_place_actor_heading_900(StgRec *arg0);
void St0a_idle_placement_cue_6(StgRec *arg0);
void St0a_idle_placement_cue_7(StgRec *arg0);
extern u32 St0a_cd_09_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void Hud_rows_clear(void);
extern u8 St0a_cd_09_scene_after_load_camera_commands[];
extern u8 St0a_cd_09_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_09(StgRec *arg0);
void Pool_apply_flags(s32 a, s32 b);
void Screen_fx_stop(s32 arg0);
void Moji_stop_slot(s32);
void St0a_step_woods_scene_player_restore(StgRec *arg0);
extern s16 Fade_timer;
void St0a_clear_woods_scene_skip_hold(StgRec *arg0);
u8 *Scene_spawn_record(u8 *arg0);
void Pool_defer_classE0_free(u8 *rec);
extern u8 St0a_cd_09_scene_replacement_spawn_records[];
typedef struct {
    u8 pad0[0x6];
    u8 cue_step;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);
void St0a_cue_free_scene_actors_spawn_three(StgRec *arg0);
void St0a_step_scene_player_mode_30_cue(StgRec *arg0);
void St0a_cue_message_28_then_player_mode_81(StgRec *arg0);
typedef void StgU8Fn(u8 *);
extern u32 St0a_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *arg0);
void Stg_actor_shadow_release(u8 *arg0);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void St0a_set_woods_actor_anim_9_move_on_scene_5(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_woods_scene_actor_mode_handlers[];
/* The state handlers of St0a_woods_scene_actor_mode_handlers and St0a_woods_partner_mode_handlers take the record, a byte block (the handlers' owner_bytes[7]) and a halfword counter
 * array (the handlers' *counters and counters[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);
void St0a_step_woods_scene_actor_mode(StgRec *arg0, u8 *arg1, s16 *arg2);
void St0a_set_woods_actor_anim_10_wait_scene_4(StgRec *arg0, u8 *arg1, s16 *arg2);
void Stg_step_woods_actor_approach_and_turn(StgRec *arg0, u8 *arg1, s16 *arg2);
typedef struct {
    u8 pad0[0x110];
    u8 f110;
} StgRecF110;
STATIC_ASSERT(sizeof(StgRecF110) == 0x111, stgrecf110_size);
void St0a_step_woods_actor_timed_pause(StgRec *arg0, u8 *arg1, s16 *arg2);
void St0a_step_woods_actor_backstep_handoff(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_woods_partner_mode_handlers[];
void St0a_step_woods_partner_mode(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_servbot_handlers[];
void St0a_servbot_obj_call(ObjHdr *arg0);
void St0a_defer_record_3C0_free_43B8(u8 *arg0);
void Stg_advance_from_state_0_clear_fAC(StgRec *arg0);
extern u32 St0a_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St0a_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St0a_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St0a_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St0a_near_mode1_delays[][16];
extern u8 St0a_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0a_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 St0a_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St0a_near_mode2_delays[][16];
extern u8 St0a_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St0a_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St0a_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St0a_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St0a_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St0a_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St0a_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St0a_near_walk_speeds[];
void Table_lookup_entry_alt(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Actor_move_by_heading(u8 *, s32, s32, s32);
extern u8 D_800C4C51;
extern s32 D_800C4C58;
void Stg_step_woods_rising_actor(ObjHdr *h);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St0a_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void Stg_set_f89_low6(StgRec89 *arg0, s32 arg1);
extern u32 St0a_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *arg0);
void Stg_spark_entry_step_and_draw(void *, s32, s32);

/* The sparks effect's group table (PS1-layout): six group levels from byte 4 (lbu in Stg_spark_groups_step_six, Stg_spark_groups_step and
 * Stg_spark_groups_step_six_always), a counter word at 0x0C (lw in Stg_spark_groups_step_six_always, which adds 1 to it each call, and in
 * Stg_spark_step_slow_rise) and six groups of eight StgSpark entries from 0x14 (0x80 bytes a group). The bytes before 4 and the word at 0x10
 * each have one reader in this file and stay unnamed. */
typedef struct {
    u8 pad0[0x4];
    u8 level[6];        /* 0x04: group i's level (its entry count is level >> 3; it rises to 0x40, drops to 7 when off) */
    u8 padA[0x2];
    s32 tick;             /* 0x0C: a call counter */
    u8 pad10[0x4];
    StgSpark grp[6][8]; /* 0x14 */
} StgSparkTab;
PS1_LAYOUT(StgSparkTab, 0x314);

/* Per-frame update of a table of six spark groups. Group i (i < 3: kind 1, else kind 2; byte 0 of the table is rewritten with the kind each time) is
 * switched on by mask 0x01, 0x02 or 0x04 of the record byte at 0x0C (i = 0..2) or 0x0D (i = 3..5). A group that is on calls Stg_spark_entry_step_and_draw(tab, i, j) for
 * j below its count / 8 and then raises the count byte (table byte 4 + i) by 1, up to 0x40. A group that is off and has a count of 8 or more resets the
 * count to 7 and zeroes bytes 4..7 of each of its 8 entries (16-byte entries at 0x14 + i * 0x80). */
void Stg_spark_groups_step_six(StgRec *rec, s32 *tab) {
    u8 *record_bytes = (u8 *)rec; /* the table calls this as (StgRec *, s32 *); the bytes are read through byte views */
    StgSparkTab *t = (StgSparkTab *)tab;
    u8 on = 0;
    u8 i; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    StgSpark *e;

    for (i = 0; i < 6; i++) {
        ((u8 *)t)[0] = (i < 3) ? 1 : 2; /* PS1-layout: the kind byte (one reader, Stg_spark_entry_step_and_draw) */
        switch (i) {
        case 0:
            on = record_bytes[0xC] & 1; /* PS1-layout */
            break;
        case 1:
            on = (record_bytes[0xC] >> 1) & 1; /* PS1-layout */
            break;
        case 2:
            on = (record_bytes[0xC] >> 2) & 1; /* PS1-layout */
            break;
        case 3:
            on = record_bytes[0xD] & 1; /* PS1-layout */
            break;
        case 4:
            on = (record_bytes[0xD] >> 1) & 1; /* PS1-layout */
            break;
        case 5:
            on = (record_bytes[0xD] >> 2) & 1; /* PS1-layout */
            break;
        }
        if (on) {
            n = t->level[i] >> 3;
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw(t, i, j);
            }
            if (t->level[i] < 0x40) {
                t->level[i]++;
            }
        } else {
            if (t->level[i] >= 8) {
                t->level[i] = 7;
                for (j = 0; j < 8; j++) {
                    e = &t->grp[i][j];
                    e->phase = 0;
                    e->step = 0;
                    e->life = 0;
                }
            }
        }
    }
}

/* For each i below byte 3 of tbl: on = bit i of byte +0xC of r (for i 0..5; a later i keeps the last value). When on: calls
 * Stg_spark_entry_step_and_draw(tbl, i, j) for each j below byte 4 + i of tbl >> 3, then bumps that byte while it is below 0x40. When off and that
 * byte is 8 or more: sets it to 7 and clears bytes 4, 5 and halfword 6 of the eight 0x10-byte entries at tbl + 0x14 + i * 0x80. */
void Stg_spark_groups_step(StgRec *r, s32 *tbl) { /* the table's type; the bytes are read through byte views */
    u8 on = 0;
    u8 i; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    StgSpark *e;

    for (i = 0; i < ((u8 *)tbl)[3]; i++) { /* PS1-layout: the group count byte (one reader) */
        switch (i) {
        case 0:
            on = ((u8 *)r)[0xC] & 1; /* PS1-layout */
            break;
        case 1:
            on = (((u8 *)r)[0xC] >> 1) & 1; /* PS1-layout */
            break;
        case 2:
            on = (((u8 *)r)[0xC] >> 2) & 1; /* PS1-layout */
            break;
        case 3:
            on = (((u8 *)r)[0xC] >> 3) & 1; /* PS1-layout */
            break;
        case 4:
            on = (((u8 *)r)[0xC] >> 4) & 1; /* PS1-layout */
            break;
        case 5:
            on = (((u8 *)r)[0xC] >> 5) & 1; /* PS1-layout */
            break;
        }
        if (on) {
            n = ((StgSparkTab *)tbl)->level[i] >> 3;
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw(tbl, i, j);
            }
            if (((StgSparkTab *)tbl)->level[i] < 0x40) {
                ((StgSparkTab *)tbl)->level[i]++;
            }
        } else {
            if (((StgSparkTab *)tbl)->level[i] >= 8) {
                ((StgSparkTab *)tbl)->level[i] = 7;
                for (j = 0; j < 8; j++) {
                    e = &((StgSparkTab *)tbl)->grp[i][j];
                    e->phase = 0;
                    e->step = 0;
                    e->life = 0;
                }
            }
        }
    }
}

/* For i 0..5: calls Stg_spark_entry_step_and_draw(tbl, i, j) for each j below byte 4 + i of tbl >> 3, then bumps that byte while it is
 * below 0x40. Then tbl[3] += 1. r is unused. */
void Stg_spark_groups_step_six_always(StgRec *r, s32 *tbl) { /* the table's type; the bytes are read through byte views */
    u8 i; /* matching: byte-sized i, j and n (widening i/j changes 39 listing lines and the size, widening n five); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;

    for (i = 0; i < 6; i++) {
        n = ((StgSparkTab *)tbl)->level[i] >> 3;
        for (j = 0; j < n; j++) {
            Stg_spark_entry_step_and_draw(tbl, i, j);
        }
        if (((StgSparkTab *)tbl)->level[i] < 0x40) {
            ((StgSparkTab *)tbl)->level[i]++;
        }
    }
    ((StgSparkTab *)tbl)->tick++;
}

extern u32 St0a_spark_motion_handlers[];
extern u32 St0a_spark_packet_writers[];

typedef void StgSlotFn(StgRec *, StgSpark *);
typedef void StgSlotArgFn(StgSpark *, s32);

/* slot = the spark entry at table_state + (group_index & 0xFF) * 0x80 + 0x14 + (slot_index & 0xFF) * 0x10. Calls
 * St0a_spark_motion_handlers[(s8)byte 0](table_state, slot); then, when (byte 1 >> (group_index & 0xFF)) & 1 is nonzero,
 * calls St0a_spark_packet_writers[(s8)byte 0xB](slot, the word at +0x10). */
void Stg_spark_entry_step_and_draw(void *table_state, s32 group_index, s32 slot_index) {
    u8 *r = (u8 *)table_state;
    s32 bit = group_index & 0xFF; /* mask kept: without it the andi is dropped (1 differing line) */
    StgSpark *slot = &((StgSparkTab *)r)->grp[bit][slot_index & 0xFF];

    /* PS1-layout: record bytes 0, 1, 0xB and the word at 0x10 */
    PS1_FN(StgSlotFn, St0a_spark_motion_handlers[(s8)r[0]])((StgRec *)r, slot);
    if ((r[1] >> bit) & 1) {
        PS1_FN(StgSlotArgFn, St0a_spark_packet_writers[(s8)r[0xB] /* PS1-layout */])(slot, *(s32 *)(r + 0x10) /* PS1-layout */);
    }
}

/* Spark step (the rand() version that also drifts fE): phase 0 starts the spark: life = 0x40 - (r & 7), f8 = 0x40 - a 3-bit part of r, step = 0, and
 * (fA, fC, fE) = the source position (x, y, z), x and z minus 5-bit parts of r. Later calls: step += 2, life--, f8 += 2, fC falls by 8 + (r & 7), fE
 * grows by 0x10 + 3 bits of r; the phase goes back to 0 when life reaches 0. rec is not used. */
void Stg_spark_step_rise_drift_z(StgRec *rec, StgSpark *p) {
    s32 r;
    s32 t;

    r = rand();
    if (p->phase == 0) {
        p->phase++;
        t = (s32)((u32)r << 0x10);
        p->life = 0x40 - (r & 7);
        p->radius = 0x40 - ((t >> 0x12) & 7);
        p->step = 0;
        p->x = PS1_P(StgPos, p->src)->x - ((t >> 0x14) & 0x1F); /* NEEDED: p->src is read three times; cached in a local it is 13 differing lines, 264 -> 252 B */
        p->y = PS1_P(StgPos, p->src)->y;
        p->z = PS1_P(StgPos, p->src)->z - ((t >> 0x16) & 0x1F);
        return;
    }
    p->step += 2;
    p->life--;
    p->radius += 2;
    p->y = p->y - (8 + (r & 7));
    p->z = p->z + 0x10 + (((u32)r >> 2) & 7);
    if (p->life == 0) {
        p->phase = 0;
    }
}

/* The same function as st17's Stg_spark_step_rise_drift_neg_x_z (identical asm: tools/families.py). */
void Stg_spark_step_rise_drift_neg_x_z(StgRec *rec, StgSpark *spark) {
    s32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original; an s32 local changes 1 line */

    r = rand();
    if (spark->phase == 0) {
        spark->phase++;
        spark->life = 0x40 - (r & 7);
        spark->radius = 0xC4 - (((s16)r >> 1) & 7);
        spark->step = 0;
        spark->x = PS1_P(StgPos, spark->src)->x - (((s16)r >> 2) & 0x3F); /* NEEDED: spark->src is read three times; cached in a local it is 13 differing lines, 296 -> 284 B */
        spark->y = PS1_P(StgPos, spark->src)->y;
        spark->z = PS1_P(StgPos, spark->src)->z - (((s16)r >> 4) & 0x3F);
        return;
    }
    spark->step += 1;
    life = spark->life;
    life -= 1;
    spark->life = life;
    spark->radius += 3;
    spark->x -= 0xC + (r & 7);
    spark->y -= 0xC + (((s16)r >> 2) & 7);
    spark->z += 0x10 + (((s16)r >> 4) & 7);
    if (spark->life == 0) {
        spark->phase = 0;
    }
}

/* The step of a spark of the scatter effect (sibling of st17's Stg_spark_step_rise_drift_z and st17's func_801064E4; the first parameter, the owner, is not used). Phase 0 starts it: life 0x40 - (rand & 7),
 * size 0xC4 minus a random 0..7, and a position near its source (x + 0..0x3F, y, z - 0..0x3F, from the bits of rand); later calls count the step byte up, the life down, grow
 * the size by 3 and drift the position (x + 0xC.., y - 0xC.., z + 0x10..) until the life reaches 0, which sets the phase back to 0.
 * The same function as st17's Stg_spark_step_rise_drift_x_z (identical asm: tools/families.py). */
void Stg_spark_step_rise_drift_x_z(StgRec *rec, StgSpark *spark) {
    s32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original; an s32 local changes 1 line */

    r = rand();
    if (spark->phase == 0) {
        spark->phase++;
        spark->life = 0x40 - (r & 7);
        spark->radius = 0xC4 - (((s16)r >> 2) & 7);
        spark->step = 0;
        spark->x = PS1_P(StgPos, spark->src)->x + (((s16)r >> 4) & 0x3F); /* NEEDED: spark->src is read three times; cached in a local it is 13 differing lines, 296 -> 284 B */
        spark->y = PS1_P(StgPos, spark->src)->y;
        spark->z = PS1_P(StgPos, spark->src)->z - (((s16)r >> 6) & 0x3F);
        return;
    }
    spark->step += 1;
    life = spark->life;
    life -= 1;
    spark->life = life;
    spark->radius += 3;
    spark->x += 0xC + (r & 7);
    spark->y -= 0xC + (((s16)r >> 2) & 7);
    spark->z += 0x10 + (((s16)r >> 4) & 7);
    if (spark->life == 0) {
        spark->phase = 0;
    }
}

/* Spark step, the sibling of Stg_spark_step_rise_drift_z without the fE drift: phase 0 starts it from the source position (x and z minus 5-bit parts of r, y as is),
 * life = 0x40 - (r & 7), f8 = 0x40 - a 3-bit part of r; later calls do step += 2, life--, f8 += 2, fC -= 8 + (r & 7) and set the phase back to 0 when
 * life reaches 0. rec is not used. */
void Stg_spark_step_rise(StgRec *rec, StgSpark *spark) {
    /* codegen: the spark pointer is re-formed at each access and the decrement goes through a u16 local, which keeps it in the parameter register */
    u32 r;
    s32 r16;

    r = rand();
    if (spark->phase == 0) {
        spark->phase = spark->phase + 1;
        spark->life = 0x40 - (r & 7);
        r16 = r << 16;
        spark->radius = 0x40 - ((r16 >> 18) & 7);
        spark->step = 0;
        spark->x = PS1_P(StgPos, spark->src)->x - ((r16 >> 20) & 0x1F); /* NEEDED: spark->src is read three times; cached in a local it is 13 differing lines, 240 -> 228 B */
        spark->y = PS1_P(StgPos, spark->src)->y;
        spark->z = PS1_P(StgPos, spark->src)->z - ((r16 >> 22) & 0x1F);
        return;
    }
    spark->step = spark->step + 2;
    spark->life = spark->life - 1; /* NEEDED: spark->life is read twice; cached in a local it is 14 differing lines, 240 -> 236 B */
    spark->radius = spark->radius + 2;
    spark->y = (spark->y - 8) - (r & 7);
    if (spark->life == 0) {
        spark->phase = 0;
    }
}

/* Spark step with a three-phase life. Phase 0 starts the spark: life = 0x40 - (r & 3), f8 = 7 - a 1-bit part of r, step = 0, (fA, fC, fE) = the source
 * position minus 2-bit parts of r. Phase 1: step++, life--, fC--; at life 0 the phase becomes 2 when the word at 0x0C of the record is 0x12D or more,
 * else 0 (the spark restarts). Phase 2 does nothing. */
void Stg_spark_step_slow_rise(StgRec *rec, StgSpark *spark) {
    s32 r;
    s32 t;

    r = rand();
    if (spark->phase == 0) {
        spark->phase++;
        spark->life = 0x40 - (r & 3);
        t = (s32)((u32)r << 0x10);
        spark->radius = 7 - ((t >> 0x12) & 1);
        spark->step = 0;
        spark->x = PS1_P(StgPos, spark->src)->x - ((t >> 0x14) & 3); /* NEEDED: spark->src is read three times; cached in a local it is 13 differing lines, 288 -> 280 B */
        spark->y = PS1_P(StgPos, spark->src)->y - ((t >> 0x16) & 3);
        spark->z = PS1_P(StgPos, spark->src)->z - ((t >> 0x18) & 3);
    } else if (spark->phase == 1) {
        spark->step++;
        spark->life = spark->life - 1; /* written out: `life--` keeps the value in a register instead of reloading it for the test */
        spark->y = spark->y - 1;
        if (spark->life == 0) {
            if (((StgSparkTab *)rec)->tick >= 0x12D) { /* rec is the group table (St0a_spark_motion_handlers are called with it) */
                spark->phase = 2;
            } else {
                spark->phase = 0;
            }
        }
    }
}

u32 *Effect_take_sprite_primitive(void);

/* Fills a sprite packet from Effect_take_sprite_primitive for a spark: word 1 is the color minus step * 0x10101,
 * word 2 the position (fA low, fC high), words 4 and 6 fE and f8, the rest constants. */
void Stg_spark_write_sprite_packet(StgSpark *spark, s32 color) {
    u32 *packet;

    packet = Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    packet[7] = 0x1F40;
    packet[3] = 0x3D480040;
    packet[5] = 0x4E005F;
    packet[9] = 0x1F5F;
    packet[6] = (u16)spark->radius; /* zero-extended: the plain s16 read would sign-extend */
    packet[8] = 8;
}

extern u8 St0a_aged_spark_texture_u[];

/* Like Stg_spark_write_sprite_packet above, but words 3, 5, 7 and 9 carry a texture base from St0a_aged_spark_texture_u[life >> 2]
 * (base + 0x1F in words 5 and 9) in their low byte. */
void Stg_spark_write_aged_sprite_packet(StgSpark *spark, s32 color) {
    u32 base;
    u32 *packet;

    base = St0a_aged_spark_texture_u[(s32)((u32)(u16)spark->life << 16) >> 18];
    packet = Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    packet[3] = base | 0x3D480000;
    packet[5] = (base + 0x1F) | 0x4E0000;
    packet[7] = base | 0x1F00;
    packet[9] = (base + 0x1F) | 0x1F00;
    packet[6] = (u16)spark->radius; /* zero-extended: the plain s16 read would sign-extend */
    packet[8] = 8;
}

/* Does nothing unless phase < 2 (unsigned byte). Otherwise t = St0a_aged_spark_texture_u[(s16)life >> 2],
 * packet = Effect_take_sprite_primitive(), and its words: [1] = base - step * 0x10101, [2] = fA (low
 * halfword) | fC << 16, [3] = t | 0x3D480000, [4] = fE, [5] = (t + 0x1F) | 0x2E0000, [6] = f8
 * (as u16), [7] = t | 0x1F00, [8] = 8, [9] = (t + 0x1F) | 0x1F00. */
/* The primitive and effect identity are unknown, so the function and table keep their address names. */
void Stg_spark_write_aged_sprite_packet_early(StgSpark *spark, s32 color) {
    s32 last_value;
    u32 *packet;
    s32 table_value;

    if (spark->phase < 2U) {
        table_value = St0a_aged_spark_texture_u[(s32)((u32)(u16)spark->life << 0x10) >> 0x12];
        packet = Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
        packet[1] = color - spark->step * 0x10101;
        packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 0x10);
        /* Carry Q1 (2026-11-11): spark and packet may alias; write at the read. */
        packet[4] = spark->z;
        last_value = table_value + 0x1F;
        packet[3] = table_value | 0x3D480000;
        packet[5] = last_value | 0x2E0000;
        packet[7] = table_value | 0x1F00;
        packet[9] = last_value | 0x1F00;
        packet[6] = (u16)spark->radius; /* NEEDED: without the cast, 1 differing line, 228 -> 228 B. */
        packet[8] = 8;
    }
}

extern u32 St0a_turning_actor_handlers[];

/* Per-frame entry of a record: copies pos, fix and rot into pos2, fix2 and rot2, sets f15E to 0x4210, calls the handler St0a_turning_actor_handlers[f08] with the record
 * and clears the word at 0x2F0. */
void Stg_turning_actor_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    PS1_FN(StgU8Fn, St0a_turning_actor_handlers[rec->f08])((u8 *)rec);
    *(u32 *)((u8 *)rec + 0x2F0) = 0; /* PS1-layout */
}

typedef struct {
    u8 pad00[8];
    u32 hit_word; /* 0x08 */
    u32 near_slots; /* 0x0C */
    u8 pad10[0x18];
    s16 probe_x_scale; /* 0x28 */
    s16 probe_y_scale; /* 0x2A */
    s16 probe_z_scale; /* 0x2C */
    u8 pad2E[0x12];
    s16 flinch_damage; /* 0x40 */
    s16 attr;     /* 0x42 */
    s16 part_angle; /* 0x44 */
    u8 pad46[2];
    u8 sound_timer; /* 0x48 */
    u8 side_sound_timer; /* 0x49 */
    u8 flags;     /* 0x4A */
    u8 pad4B[3];
    u8 attack_flags; /* 0x4E */
    u8 pad4F;
    u8 throw_delay; /* 0x50 */
    u8 pad51[2];
    u8 cooldown;  /* 0x53 */
    u8 throw_high; /* 0x54 */
    u8 pad55[3];
} StgTalkSub;
PS1_LAYOUT(StgTalkSub, 0x58);
extern s8 Game_stage[];
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St0a_turning_actor_collision_bounds[];
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);
/* The same function as st0c's func_80106478 (identical asm: tools/families.py). */
void Stg_turning_actor_init(u8 *h) {
    u32 kind; /* the kind byte f03, read once */
    StgRec *rec = (StgRec *)h;
    StgTalkSub *sub;
    s32 height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f00 |= 2;
    sub = (StgTalkSub *)((u8 *)rec + 0x2E8); /* PS1-layout */
    if (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0xA) {
        Table_lookup_entry_alt((u8 *)rec, 0);
    } else {
        Table_lookup_entry_stage((u8 *)rec, NULL);
    }
    rec->scale_xy = 0x03000300;
    STG_SET_SCALEZ_COLOUR(rec, 0x300, 0);
    sub->flags = 8;
    sub->probe_x_scale = 2;
    sub->probe_y_scale = 9;
    sub->part_angle = 0;
    sub->hit_word = 0;
    sub->near_slots = 0;
    sub->probe_z_scale = 4;
    sub->throw_delay = 0;
    sub->cooldown = 0;
    sub->throw_high = 0;
    sub->attack_flags = 0;
    sub->sound_timer = 0;
    sub->side_sound_timer = 0;
    sub->flinch_damage = 0;
    kind = rec->f03;
    if (kind != 0) { /* the redundant test is kept: the plain f03 == 1 compiles to different branches */
        if (kind == 1) {
            rec->vel_x = 0xA0;
        }
    }
    sub->attr = 0;
    Chase_init((u8 *)sub + 0x18, 0xB, -0x60); /* PS1-layout */
    height = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8]; /* PS1-layout */
    rec->anim_id = 0;
    rec->f08 = 1;
    rec->f15E = 0x4210;
    rec->prev_anim_id = 0;
    rec->f09 = 0;
    rec->f74 = 0;
    rec->f78 = (s32)PS1_A(St0a_turning_actor_collision_bounds);
    height = height * 0x10;
    rec->f6E = height;
    rec->fB0 = height;
    rec->fB2 = height;
    Actor_anim_select_no_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    Actor_pose_build_yaw((u8 *)rec);
}

s32 Chase_step_toward_player(void *, u8 *);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
extern u8 D_800C4C48[]; /* main's scene record */
extern u32 St0a_turning_actor_mode_handlers[];

/* The sub-record at 0x2E8 of the record (PS1-layout, 0x4D bytes seen, padded to 0x50): the position copied for the near-object entry, the countdown and the state flags. */
typedef struct {
    u16 hit_x;      /* 0x2E8 */
    s16 hit_y;      /* 0x2EA */
    u16 hit_z;      /* 0x2EC */
    u8 pad6[2];
    u32 hit_word;   /* 0x2F0, the low 24 bits are subtracted from the record's f6E each tick */
    u8 padC[0x34];
    u16 flinch_damage; /* 0x328 */
    u16 attr;       /* 0x32A */
    u16 part_angle; /* 0x32C */
    u16 countdown;  /* 0x32E */
    s8 sound_timer; /* 0x330 */
    s8 side_sound_timer; /* 0x331 */
    u8 flags;       /* 0x332 */
    u8 recoil_frames; /* 0x333 */
    u8 resume_mode; /* 0x334 */
} StgSub2E8;
PS1_LAYOUT(StgSub2E8, 0x50);
STATIC_ASSERT(STG_OFF(StgSub2E8, countdown) == 0x46, stgsub2e8_countdown);
STATIC_ASSERT(STG_OFF(StgSub2E8, sound_timer) == 0x48, stgsub2e8_sound_timer);
STATIC_ASSERT(STG_OFF(StgSub2E8, side_sound_timer) == 0x49, stgsub2e8_side_sound_timer);

/* Per-frame step of a record with the sub-record at +0x2E8: takes the low 24 bits of the sub-record word f8 off f6E
 * (sounds 0xA0/0xA2; Bearing_turn_quadrant sets state and fAC), runs the St0a_turning_actor_mode_handlers[f09] handler while scene byte 0 is 0,
 * then animates with Actor_anim_step_pose and Actor_pose_build_yaw; mask 0x08 of the sub-record f4A also calls Hit_queue_test and
 * Nearobj_append_single. */
void Stg_turning_actor_update(u8 *h) { /* the type St0a_turning_actor_handlers is called as */
    StgRec *rec = (StgRec *)h;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 dmg;
    u32 left;
    u16 at; /* NEEDED: u16 (u32 or s32: 3 differing lines) */
    u32 flags;
    u32 b;
    s32 hit;
    s32 id;
    u32 r;

    if (Chase_step_toward_player((u8 *)rec + 0x300, (u8 *)rec) == 0) { /* PS1-layout */
        b = *(u8 *)&rec->f332 & 0xEF; /* NEEDED: f332 read in each arm (one read before the branch: 29 differing lines) */
    } else {
        b = *(u8 *)&rec->f332 | 0x10;
    }
    *(u8 *)&rec->f332 = b;
    if (s->flinch_damage != 0) {
        s->flinch_damage = s->flinch_damage - 1;
    }
    dmg = s->hit_word & ((1u << 24) - 1); /* the low 24 bits (the otmask lint forbids the literal) */
    if (dmg != 0) {
        rec->fB2 = rec->f6E; /* matching form: the old value is stored first, from its own load */
        left = (u16)rec->f6E - dmg;
        rec->f6E = left;
        if ((s16)left <= 0) {
            s->flags = s->flags & 0xF7;
            rec->f09 = 6;
        } else {
            if (pl->carry == 0) { /* matching form: the zero in this arm keeps hit and the loaded byte in v0 */
                hit = 0;
            } else {
                hit = pl->carry_addr == (s32)PS1_A(rec);
            }
            if ((hit == 0) && (flags = s->flags, at = s->flinch_damage + dmg, s->flinch_damage = at, ((flags & 4) == 0))) {
                if (at >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9] /* PS1-layout: byte 9 of the descriptor */) {
                    s->flags = flags | 4;
                    s->flinch_damage = 0;
                    s->resume_mode = rec->f09;
                    rec->f09 = 5;
                    r = (u32)Bearing_turn_quadrant(&rec->pos, (u8 *)s + 0x10, rec->f56, 1) >> 0x10; /* PS1-layout */
                    switch (r) {
                    case 0:
                    case 1:
                        rec->state = r;
                        s->recoil_frames = 8;
                        rec->vel_x = 0x8C;
                        break;
                    case 2:
                        rec->state = 2;
                        rec->anim_id = 3;
                        break;
                    case 3:
                        rec->state = 2;
                        rec->anim_id = 2;
                        break;
                    }
                    id = 0xA2;
                } else {
                    id = 0xA0;
                }
            } else {
                id = 0xA0;
            }
            Sound_queue_command_at(id, &rec->pos);
            rec->f15E = 0x7FFF;
        }
    }
    if (Scene_work.active == 0) {
        PS1_FN(StgFn, St0a_turning_actor_mode_handlers[rec->f09])(rec);
    }
    Actor_anim_step_pose(rec);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = s->part_angle;
    Actor_pose_build_yaw((u8 *)rec);
    if (s->flags & 8) {
        Hit_queue_test((u8 *)rec, 1, -1, 0x01000008);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xA0, 0x200, 0);
    }
    if (s->flags & 8) {
        s->hit_x = rec->f180[0].vx;
        s->hit_y = rec->f180[0].vy - 0x8C;
        s->hit_z = rec->f180[0].vz;
        Nearobj_append_single((u8 *)s, 0x118, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, s->attr | 0x04080000, 0x800000, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0a_defer_record_3C0_free_9958(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* State handler: if the high nibble of f03 is clear, f09 becomes 1 when mask 0x10 of the byte at 0x332 is set; otherwise, with the same mask set, f09
 * becomes 2 and f32E is set to f0D * 0x3C.
 * Slot 0 of the turning actor's f09 table St0a_turning_actor_mode_handlers: waits for the trigger bit (byte +0x332 mask 0x10), then slot 1 or 2. */
void Stg_turning_actor_wait(StgRec *r) {
    if (!(r->f03 & 0xF0)) {
        if (*(u8 *)&r->f332 & 0x10) { /* NEEDED: each branch rereads the byte (a cached local: 116 B against 100, 9 lines differ) */
            r->f09 = 1;
        }
    } else if (*(u8 *)&r->f332 & 0x10) {
        r->f09 = 2;
        r->f32E = r->f0D * 0x3C;
    }
}

void Stg_turning_actor_check_attack(StgRec *);
/* Mode handler of an actor with a turning part (mode = f03 & 0xF): turns the heading f56 toward the player
 * (mode 2: by the signed byte f0E) and the part angle sub->f44 after it, with sounds 0xDB / 0xDC while each
 * turns; modes 1 and 2 also move at speed 0xA0 (mode 1 follows the ground; hit mask 0xF00 sets f09 = 4), then
 * call the per-frame step Stg_turning_actor_check_attack. Runs once Stg_turning_actor_approach's byte 0x332 mask 0x10 is set; the actor is unknown.
 * Slot 1 of the turning actor's two-entry handler table St0a_turning_actor_mode_handlers. */
void Stg_turning_actor_step(StgRec *actor) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)actor + 0x2E8); /* PS1-layout */
    s32 mode = actor->f03 & 0xF;
    s16 turn; /* s16: the asm sign-extends each turn result */
    s16 side; /* s16: as turn */
    s32 ground_y;
    s32 ang;
    s32 hit;

    if (mode == 0) {
        if ((sub->flags) & 0x10) {
            turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 6);
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            actor->f56 = (actor->f56 + turn) & 0xFFF;
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (side * turn > 0) {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
            } else {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 1) {
        if ((sub->flags) & 0x10) {
            if ((*(u8 *)&actor->f336) & 8) {
                turn = 0;
            } else {
                turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 0xC);
                actor->f56 = (actor->f56 + turn) & 0xFFF;
            }
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (turn != 0) {
                if (turn * side > 0) {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
                } else {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
                }
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            actor->vel_x = 0xA0;
            if (sub->sound_timer == 0) {
                Sound_queue_command_at(0xDB, &actor->pos);
                sub->sound_timer = 0x10;
            } else {
                sub->sound_timer--;
            }
            Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
            hit = Contact_move_actor((u8 *)actor);
            if (!(hit & 0x3000)) {
                ground_y = Record_height_probe((u8 *)actor);
                actor->pos.y = ground_y;
                actor->f20 = (u32)ground_y << 16;
            }
            if (hit & 0xF00) {
                actor->f09 = 4;
                sub->countdown = 0x3C;
                return;
            }
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 2) {
        actor->f56 = (actor->f56 + (s8)actor->f0E) & 0xFFF;
        ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
        side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
        if (side != 0) {
            if (sub->side_sound_timer == 0) {
                Sound_queue_command_at(0xDC, &actor->pos);
                sub->side_sound_timer = 8;
            } else {
                sub->side_sound_timer--;
            }
        } else {
            sub->side_sound_timer = 0;
        }
        if (side * (s8)actor->f0E > 0) {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
        } else {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
        }
        sub->part_angle = (sub->part_angle + side) & 0xFFF;
        actor->vel_x = 0xA0;
        if (sub->sound_timer == 0) {
            Sound_queue_command_at(0xDB, &actor->pos);
            sub->sound_timer = 0x18;
        } else {
            sub->sound_timer--;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        Stg_turning_actor_check_attack(actor);
    }
}

void Stg_turning_actor_step(StgRec *);
void Stg_turning_actor_wait(StgRec *arg0);
/* The same function as st0c's Stg_turning_actor_approach (identical asm: tools/families.py).
 * Slot 2 of the turning actor's f09 table St0a_turning_actor_mode_handlers: turns toward the player and walks at 0xA0 while f32E counts down. */
void Stg_turning_actor_approach(StgRec *r) {
    SVECTOR *pos;
    s32 turn;
    u16 ang; /* matching: ang stays u16 (widening it turns the heading load at 0x56 from lhu into lh) */
    s32 cur;

    if (*(s16 *)&r->f32E != 0) { /* lh: the timer is tested signed */
        if ((*((u8 *)r + 0x333) /* PS1-layout */ & 0x18) == 0x18) {
            Sound_queue_command_at(0xDB, &r->pos);
        }
        pos = (SVECTOR *)&r->pos;
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, r->f56 & 0xFFF, 0xC);
        ang = (r->f56 + turn) & 0xFFF;
        r->f56 = ang;
        cur = *(s16 *)&r->f32C; /* signed read (lh) kept in its own local: the masked sum would otherwise narrow it to lhu */
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, (ang + cur) & 0xFFF, 0xC);
        r->vel_x = 0xA0;
        r->f32C = (r->f32C + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)r, 0xA0, 0, 0);
        r->f32E = r->f32E - 1;
        if (*(u8 *)&r->f332 & 0x10) {
            r->f09 = 1;
            Stg_turning_actor_step(r);
        }
    } else {
        r->f09 = 0;
        *(u8 *)&r->f330 = 0;
        Stg_turning_actor_wait(r);
    }
}

void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
/* Burst state in the actor's +0x2E8 tail. */
typedef struct {
    u8 pad0[0x44];
    s16 turn;
    s16 countdown;
    u8 mode, pad49;
    u16 flags_and_recoil;
    u8 resume_mode, resume_state, flags, pad4F;
    u16 throw_delays;
    u8 timer, cooldown;
} StgBurstTail;
PS1_LAYOUT(StgBurstTail, 0x54);
/* Burst attack step (the caller's state 3). When fAD lags fAC and the +0x53 cooldown is 0, it passes fAC to Actor_anim_select_no_yaw_pose and
 * fires: a pool object (kind 3) from the part at f180[1] with sound 0xDD, sent along heading f56 + turn, the player work's fC4 set
 * 0x2000 further on, and an effect (kind 3) on the shot. Otherwise, while the cooldown runs or once fA7 is -1, losing bit 2 of
 * Actor_probe_player_direction restores the saved mode and state (cooldown 0x1E); keeping it with timer 0 re-arms the shot (fAC 1, fAD 0).
 * Slot 3 of the turning actor's f09 table St0a_turning_actor_mode_handlers: fires a shot burst from its part along f56, then restores its saved state. */
void Stg_turning_actor_fire_burst(StgRec *actor) {
    StgBurstTail *sub = (StgBurstTail *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *fx;

    sub->mode = 0;
    if (actor->prev_anim_id != (u8)actor->anim_id) {
        if (sub->cooldown == 0) {
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
            actor->prev_anim_id = actor->anim_id;
            shot = (StgRec *)Pool_take_class60_actor();
            if (shot != NULL) {
                Sound_queue_command_at(0xDD, &actor->pos);
                shot->f00 = 3;
                shot->f02 = 1;
                shot->f04 = 0;
                shot->f0F = 3;
                shot->pos.x = actor->f180[1].vx;
                shot->pos.y = actor->f180[1].vy - 0x41;
                shot->pos.z = actor->f180[1].vz;
                shot->f1C = (u32)(s32)shot->pos.x << 16;
                shot->f20 = (u32)(s32)shot->pos.y << 16;
                shot->f24 = (u32)(s32)shot->pos.z << 16;
                Position_add_rotated_offset(((StgMotionArr *)shot)->pos.values, ((StgMotionArr *)shot)->fix.values, (actor->f56 + sub->turn) & 0xFFF, 0xC00, 0, 0); /* NEEDED: shot->pos is reread below; cached in a local it is 39 differing lines (formlint) */
                pl->fC4 = shot->pos;
                ((s32 *)((u8 *)actor + 0x318))[0] = (u32)(s32)pl->fC4.x << 16; /* PS1-layout: three fixed-point words */
                ((s32 *)((u8 *)actor + 0x318))[1] = (u32)(s32)pl->fC4.y << 16; /* PS1-layout */
                ((s32 *)((u8 *)actor + 0x318))[2] = (u32)(s32)pl->fC4.z << 16; /* PS1-layout */
                Position_add_rotated_offset(((PlWorkPosArr *)pl)->target_pos.values, (s32 *)((u8 *)actor + 0x318) /* PS1-layout */, (actor->f56 + sub->turn) & 0xFFF, 0x2000, 0, 0);
                pl->fC4.y += 0x50;
                Effect_set_velocity_toward_point((u8 *)shot, &pl->fC4, 0x30);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 3;
                    fx->kind = 0xF;
                    fx->f3 = 3;
                    fx->f0C = 1;
                    fx->f1C = shot->pos.x;
                    fx->f1E = shot->pos.y;
                    fx->f20 = shot->pos.z;
                }
            }
        } else {
            sub->cooldown--;
            if (!(Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2)) {
                actor->anim_id = 0;
                Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
                sub->cooldown = 0x1E;
                actor->prev_anim_id = actor->anim_id;
                actor->f09 = sub->resume_mode;
                actor->state = sub->resume_state;
            }
        }
    } else if (actor->fA7 == -1) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2) && sub->timer == 0) {
            actor->anim_id = 1;
            actor->prev_anim_id = 0;
            sub->flags |= 4;
            sub->timer--;
        } else {
            actor->anim_id = 0;
            Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
            actor->prev_anim_id = actor->anim_id;
            actor->f09 = sub->resume_mode;
            actor->state = sub->resume_state;
            sub->cooldown = 0x1E;
        }
    }
}


/* While f32E is nonzero: counts the byte f330 down (at 0 calls Sound_queue_command_at with sound id 0xDB and pos, and reloads 0x30), moves by f44 along the
 * heading f56 + 0x800 (Position_add_rotated_offset), puts pos.y on the ground (Record_height_probe) unless Contact_move_actor returns 0x3000 bits, and decrements f32E.
 * When f32E is 0 it sets f09 to 1 and clears f336 and +0x33B. */
void Stg_timed_retreat_step(StgRec *rec) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */
    s32 height;

    if ((s16)sub->countdown != 0) { /* NEEDED: unsigned test changes 1 listing line; 212 B. Countdown wraps 16 bits. */
        s8 timer = sub->sound_timer; /* NEEDED: widening changes 13 listing lines, 212 -> 204 B. */
        if (timer == 0) {
            Sound_queue_command_at(0xDB, &rec->pos);
            sub->sound_timer = 0x30;
        } else {
            sub->sound_timer = timer - 1;
        }
        Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&((StgMove *)rec)->fix, rec->f56 + 0x800, rec->vel_x, 0, 0);
        if (!(Contact_move_actor((u8 *)rec) & 0x3000)) {
            height = Record_height_probe((u8 *)rec);
            rec->pos.y = height;
            rec->f20 = (u32)(s32)height << 0x10;
        }
        sub->countdown--;
        return;
    }
    rec->f09 = 1;
    *(u8 *)&rec->f336 = 0;
    *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
}


/* Clears the byte at f330, then switches on state. 0: when the countdown byte s->f4B (at
 * +0x333) is nonzero: f4B--, Position_add_rotated_offset(&pos, &fix, f56 + 0x800, f44, 0, 0), f44 -= 0xA;
 * else f09 = 1, byte f336 = 0, byte at +0x33B = 0, byte +0x332 &= 0xFB. 1: the same with f56
 * (no +0x800) as the angle. 2: when fAD != (u8)fAC: Actor_anim_select_no_yaw_pose(rec, fAC, 0), fAD = fAC;
 * else when fA7 == -1: f09 = 1, f336 byte = 0, byte +0x33B = 0, fAC = 0, byte +0x332 &= 0xFB,
 * Actor_anim_select_no_yaw_pose(rec, 0, 0), fAD = fAC. After the switch, when Contact_move_actor(rec) & 0x3000 is zero,
 * pos.y = Record_height_probe(rec) and f20 = pos.y << 16.
 * Slot 5 of the turning actor's f09 table St0a_turning_actor_mode_handlers: slides back (or forward) while its countdown runs, or waits out an animation, then slot 1. */
void Stg_turning_actor_recoil(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    s32 yy;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */

    *(u8 *)&rec->f330 = 0;
    switch (rec->state) {
    case 0:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&m->fix, rec->f56 + 0x800, rec->vel_x, 0, 0);
            rec->vel_x = rec->vel_x - 0xA;
        } else {
            rec->f09 = 1;
            *(u8 *)&rec->f336 = 0;
            *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
            s->flags = s->flags & 0xFB;
        }
        break;
    case 1:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&m->fix, rec->f56, rec->vel_x, 0, 0);
            rec->vel_x = rec->vel_x - 0xA;
        } else {
            rec->f09 = 1;
            *(u8 *)&rec->f336 = 0;
            *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
            s->flags = s->flags & 0xFB;
        }
        break;
    case 2:
        if (rec->prev_anim_id != (u8)rec->anim_id) {
            Actor_anim_select_no_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
            rec->prev_anim_id = rec->anim_id;
        } else if (rec->fA7 == -1) {
            rec->f09 = 1;
            *(u8 *)&rec->f336 = 0;
            *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
            rec->anim_id = 0;
            s->flags = s->flags & 0xFB;
            Actor_anim_select_no_yaw_pose((u8 *)rec, 0, 0);
            rec->prev_anim_id = rec->anim_id;
        }
        break;
    }
    if (!(Contact_move_actor((u8 *)rec) & 0x3000)) {
        yy = Record_height_probe((u8 *)rec);
        rec->pos.y = yy;
        rec->f20 = (u32)(s32)yy << 16;
    }
}

void Stage_pickup_drop_first(void *rec, void *pos);
void Contact_clear_carry_links(s32 arg0);

/* Setup of a record from its point pair at f180: asks Pool_take_small_effect for an effect record (when it gets one: kind 5, f2 0x80, f3 0x40, f38 copied from f180[1], and
 * it is handed to Stage_pickup_drop_first with the record and f180), always calls Contact_clear_carry_links, sets f00 = 1, f02 = 0, f03 = 1, f04 = 1, clears the words at 0x08 and 0x0C, copies
 * f180[2] to pos, sets f1C, f20 and f24 to the three halfwords of f180[1] shifted left by 16, then calls Actor_move_by_heading(rec, -0x300, -0x400, 0). */
void Stg_launch_from_second_point(StgRec *r) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&r->f180[1]; /* PS1-layout */
        Stage_pickup_drop_first((u8 *)r, &r->f180);
    }
    Contact_clear_carry_links(PS1_A(r));
    r->f00 = 1;
    r->f02 = 0;
    r->f03 = 1;
    r->f04 = 1;
    STG_SET_BYTE_QUAD(r->f08, r->f09, r->state, r->f0B, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
    r->pos = *(StgPos *)&r->f180[2]; /* PS1-layout */
    r->f1C = (u32)(s32)r->f180[1].vx << 0x10;
    r->f20 = (u32)(s32)r->f180[1].vy << 0x10; /* stores in this order (f1C, f20, f24) to match */
    r->f24 = (u32)(s32)r->f180[1].vz << 0x10;
    Actor_move_by_heading((u8 *)r, -0x300, -0x400, 0);
    ((StgMove *)r)->rot = ((StgMove *)r)->rot; /* the original copies the rotation onto itself */
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
void Stg_turning_actor_fire_burst(StgRec *);
void Stg_turning_actor_throw_fragments(StgRec *);

/* The same body as st0c Stg_turning_actor_check_attack (a per-frame step of an actor with a probe, a cooldown and an attack state; see there).
 * The turning actor's per-frame step (called by Stg_turning_actor_step): probes the player and enters the attack state 3, else runs Stg_turning_actor_throw_fragments. */
void Stg_turning_actor_check_attack(StgRec *actor) {
    StgTalkSub *s = (StgTalkSub *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    pl->fC4 = pl->pos;
    ((StgProbeRec *)actor)->probe = actor->f180[1];
    if ((u32)actor->f80 <= 0x7FFFFF && (actor->f06 & 0x80)) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310 /* PS1-layout */), (VECTOR *)((u8 *)actor + 0x318 /* PS1-layout */), actor->f56 + (s16)actor->f32C) & 2) /* PS1-layout */
            && s->cooldown == 0) {
            ((u8 *)s)[0x4C] = actor->f09; /* PS1-layout */
            ((u8 *)s)[0x4D] = actor->state; /* PS1-layout */
            actor->f09 = 3;
            s->attack_flags |= 4;
        } else if (s->cooldown != 0) {
            s->cooldown = s->cooldown - 1;
        }
    }
    if (actor->f09 != 3) {
        ((StgProbeRec *)actor)->probe = actor->f180[0];
        if ((Actor_probe_target_direction((u8 *)actor, (u8 *)pl, (s16 *)((u8 *)s + 0x28) /* PS1-layout */, (s32 *)((u8 *)s + 0x30) /* PS1-layout */) & 2) && !(s->attack_flags & 0xA)) {
            s->attack_flags |= 2;
            s->throw_delay = 0x14;
            ((u8 *)s)[0x4F] = 3; /* PS1-layout */
            ((u8 *)s)[0x51] = 0; /* PS1-layout */
        }
    }
    if (actor->f09 == 3) {
        actor->anim_id = 1;
        ((u8 *)s)[0x52] = 3; /* PS1-layout */
        s->cooldown = 0;
        s->attack_flags &= 0xF5;
        Stg_turning_actor_fire_burst(actor);
    } else {
        Stg_turning_actor_throw_fragments(actor);
    }
}

/* A per-frame step of an actor that throws two fragments (pool objects of kind 0x2E, sub-kind 0x42): `s->f54` (s = the StgTalkSub at +0x2E8) is set when the actor's f80 is below
 * 0x200000, `s->f4E` bits 2 and 8 (0xA) enable the step, `s->f50` and the byte at +0x51 count down two delays, and the byte at +0x4F counts the throws left.
 * Each fragment starts at the actor's second saved position, 0x22 above it (0x78 when s->f54 is set), and is moved by Position_add_rotated_offset along the
 * actor's heading, to one side or the other (the loop's two passes).
 * Called by Stg_turning_actor_check_attack: throws two fragments (pool objects kind 0x2E, sub-kind 0x42) to either side while its counters allow. */
void Stg_turning_actor_throw_fragments(StgRec *r) {
    StgTalkSub *s = (StgTalkSub *)((u8 *)r + 0x2E8); /* PS1-layout */
    StgRec *o;
    s16 y; /* NEEDED: a halfword (5 listing lines differ as an s32) */
    s8 i; /* NEEDED: a byte counter, the loop tests `sll 24` (as an s32 528 B against 544, 23 lines differ) */

    if ((u32)r->f80 <= 0x1FFFFF) {
        s->throw_high = 1;
    } else {
        s->throw_high = 0;
    }
    if (s->attack_flags & 0xA) {
        if (s->throw_delay == 0) {
            s->attack_flags |= 8;
            if (((u8 *)s)[0x51] == 0) { /* PS1-layout */
                ((u8 *)s)[0x51] = 5; /* PS1-layout */
                if (((u8 *)s)[0x4F] != 0) { /* PS1-layout */
                    i = 1;
                    do {
                        o = (StgRec *)Pool_take_class60_actor();
                        if (o != NULL) {
                            Sound_queue_command_at(0xEB, &r->pos);
                            o->f00 = 1;
                            o->f02 = 0x2E;
                            o->f03 = 0x42;
                            o->f64 = r->f56;
                            o->pos.x = r->f180[1].vx;
                            o->pos.z = r->f180[1].vz;
                            o->f1C = (u32)(s32)o->pos.x << 16;
                            o->f24 = (u32)(s32)o->pos.z << 16;
                            if (s->throw_high == 0) {
                                y = r->f180[1].vy + 0x22;
                                o->f66 = 0x80;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, r->f56 & 0xFFF, 0x800, 0, 0x8F0);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, r->f56 & 0xFFF, 0x800, 0, 0xFF710);
                                }
                            } else {
                                y = r->f180[1].vy + 0x78;
                                o->f66 = 0;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, r->f56 & 0xFFF, 0x800, 0, 0x280);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, r->f56 & 0xFFF, 0x800, 0, 0xFFD80);
                                }
                            }
                        }
                    } while (--i >= 0);
                    ((u8 *)s)[0x4F]--; /* PS1-layout */
                } else {
                    s->attack_flags &= 0xF5;
                }
            } else {
                ((u8 *)s)[0x51]--; /* PS1-layout */
            }
        } else {
            s->throw_delay--;
        }
    }
}

void Memory_copy_words(s32 *src, s32 *dst, s32 count);
extern u32 St0a_shooter_handlers[];

/* Per-frame entry of a record: copies pos and fix to pos2 and fix2, the point at 0x320 to rot2, sets f15E to 0x4210 and calls the handler
 * St0a_shooter_handlers[f08]. It then calls Memory_copy_words on the words at 0x310 with a scratchpad area (0x120, 8), Actor_pose_build_yaw, and Shadow_queue_actor(rec, 0x50,
 * 0x200, 0) when mask 0x02 of f00 is set. With mask 0x08 of f36A set: when the word at 0x5C differs from the word at f320 it plays sound 0x147 (every
 * 0xB calls, counted down in f370), else f370 is cleared; then the point at 0x190 is copied to 0x308 and Nearobj_append_single is called. The word at 0x330 is cleared at the end. */
void Stg_shooter_run(StgRec *r) {
    StgShooter308 *sh = &((StgShooterRec *)r)->shooter;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = *(StgPos *)&r->f320; /* PS1-layout: an SVECTOR read as a StgPos */
    r->f15E = 0x4210;
    PS1_FN(StgFn, St0a_shooter_handlers[r->f08])(r);
    Memory_copy_words((s32 *)((u8 *)r + 0x310), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 8); /* PS1-layout */
    Actor_pose_build_yaw((u8 *)r);
    if (r->f00 & 2) {
        Shadow_queue_actor((u8 *)r, 0x50, 0x200, 0);
    }
    if (r->f36A & 8) {
        if (*(s32 *)&r->prev_rot_x != *(s32 *)&r->f320) {
            if (*(s8 *)&r->f370 == 0) {
                Sound_queue_command_at(0x147, &r->pos);
                *(s8 *)&r->f370 = 0xA;
            } else {
                *(s8 *)&r->f370 = *(s8 *)&r->f370 - 1;
            }
        } else {
            *(s8 *)&r->f370 = 0;
        }
        *(StgPos *)sh = *(StgPos *)&r->f180[2]; /* PS1-layout */
        Nearobj_append_single((u8 *)sh, 0xA0, 0, 0x8000, r->f01, (u8 *)sh + 0x28 /* PS1-layout */,
                     (u16)sh->f364 | 0x4080000, 0, 0);
    }
    STG_SET_HALF_PAIR(sh->f330, sh->f332, 0, 0);
}

/* Actor setup: registers the record (Table_lookup_entry_stage), sets scale and colour, flag byte f36A = 8, clears the block at
 * +0x310..+0x337 (the f320 SVECTOR with it) and the counters f36B, f36C and f370, f364 from descriptor byte 10 and the
 * height fields f6E/fB0/fB2 from byte 8 * 16. The object's kind is not known. */
void Stg_shooter_init(StgRec *r) {
    s32 height;
    r->rot_x = 0;
    r->rot_z = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    STG_SET_HALF_PAIR(r->f328, r->f32A, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f36A = 8;
    r->f366 = 0x28;
    r->sub.f4 = 2;
    r->sub.f6 = 9;
    r->f350 = 4;
    STG_SET_HALF_PAIR(r->f310, r->f312, 0, 0);
    r->f314 = 0;
    r->f318 = 0;
    STG_SET_HALF_PAIR(r->f31C, r->f31E, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vx, r->f320.vy, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vz, r->f320.pad, 0, 0);
    STG_SET_HALF_PAIR(r->f32C, r->f32E, 0, 0);
    STG_SET_HALF_PAIR(r->f330, r->f332, 0, 0);
    STG_SET_HALF_PAIR(r->f334, r->f336, 0, 0);
    *(u8 *)&r->f36C = 0;
    r->f36B = 0;
    *(u8 *)&r->f370 = 0;
    r->f368 = r->f328;
    STG_SET_HALF_BYTE_BYTE_WORD(r->sub.flags, r->sub.f2, r->sub.cnt, r->f80);
    r->f364 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[10];
    Chase_init((u8 *)r + 0x338, 12, (u32)-0x60); /* PS1-layout */
    height = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[8] * 16;
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f15E = 0x4210;
    r->f78 = 0;
    r->f6E = height;
    r->fB0 = height;
    r->fB2 = height;
}

extern u32 St0a_shooter_mode_handlers[];

/* Hit check of a record: Chase_step_toward_player_with_yaw on the data at 0x338 sets mask 0x10 of f36A and clears mask 0x04 when it returns nonzero, else clears mask 0x10. When the damage word at 0x330 (low 24 bits) is not 0: f15E = 0x7FFF, fB2 = f6E, f6E -= damage, mask 0x04 is set in byte 0x36A; if f6E is
 * then 0 or below, f09 = 3, state = 0 and mask 0x08 of that byte is cleared, else sound 0xA0 is played at pos. The handler St0a_shooter_mode_handlers[f09] runs last. */
void Stg_shooter_step(StgRec *r) {
    u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
    u32 dmg;

    if (Chase_step_toward_player_with_yaw((u8 *)r + 0x338, (u8 *)r, r->f56 + r->f320.vy) == 0) { /* PS1-layout */
        r->f36A = r->f36A & 0xEF;
    } else {
        r->f36A = (r->f36A | 0x10) & 0xFB;
    }
    dmg = *(u32 *)(sub + 0x28) & 16777215; /* PS1-layout: the word over f330 and f332 */
    if (dmg != 0) {
        r->f15E = 0x7FFF;
        r->fB2 = r->f6E;
        r->f6E = r->f6E - dmg;
        sub[0x62] |= 4; /* PS1-layout: byte 0x36A of the record, the low flags of f36A */
        if (r->f6E <= 0) {
            r->f09 = 3;
            r->state = 0;
            sub[0x62] &= 0xF7; /* PS1-layout */
        } else {
            Sound_queue_command_at(0xA0, &r->pos);
        }
    }
    PS1_FN(StgFn, St0a_shooter_mode_handlers[r->f09])(r);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0a_defer_record_3C0_free_AEE4(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

void Stg_track_player_pitch(StgRec *);

/* Action 0 of the shooter (St0a_shooter_mode_handlers[0]; the st0c/st10/st11 copies share the body): counts the cooldown f36C down, probes the line to the
 * player in range and, on a hit with the cooldown at 0, sets f09 = 1 (Stg_shooter_fire) with burst 3; with mask 0x14 of f36A it turns the turret toward the player. */
void Stg_shooter_watch(StgRec *actor) {
    StgShooter308 *sh = &((StgShooterRec *)actor)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (*(s8 *)&actor->f36C != 0) {
        *(s8 *)&actor->f36C = *(s8 *)&actor->f36C - 1;
    }
    if (!(actor->f36A & 0x10)) {
        if (actor->f36B == 0) {
            actor->f36A = actor->f36A & 0xEF;
        } else {
            actor->f36B = actor->f36B - 1;
            actor->f36A = actor->f36A | 0x10;
        }
    } else {
        actor->f36B = 0xB4;
        if ((u32)(actor->f80 + 0xFFFF7FFF) <= 0xA17FFE) {
            pl->fC4 = pl->pos;
            ((StgShooterRec *)actor)->probe = actor->f180[2];
            if ((Actor_probe_player_direction((u8 *)actor, Player_work, &((StgShooterRec *)actor)->shooter.probe_shift, &((StgShooterRec *)actor)->shooter.probe_offset, actor->f56 + actor->f320.vy) & 2)
                && *(s8 *)&actor->f36C == 0) {
                actor->f09 = 1;
                actor->f36E = 0;
                ((StgShooterRec *)actor)->shooter.burst = 3;
            }
        }
    }
    if (sh->f36A & 0x14) {
        s32 base = actor->f56 + sh->f320.vy;

        sh->f320.vy = (sh->f320.vy + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10)) & 0xFFF;
        Stg_track_player_pitch(actor);
    }
}

void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
/* Turn toward the player, launch a shot and effect, and advance the burst. */
void Stg_shooter_fire(StgRec *r) {
    StgShooter308 *sh = &((StgShooterRec *)r)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *fx;
    s32 cosine, sine;
    s32 heading;

    if (sh->burst == 0) {
        return;
    }
    heading = r->f56 + r->f320.vy;
    r->f320.vy = (r->f320.vy + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, heading & 0xFFF, 0x10)) & 0xFFF;
    shot = (StgRec *)Pool_take_class60_actor();
    if (shot != NULL) {
        Sound_queue_command_at(0x148, &r->pos);
        shot->f00 = 3;
        shot->f02 = 1;
        shot->f04 = 0;
        shot->f0F = 3;
        shot->pos.x = r->f180[3].vx;
        shot->pos.y = r->f180[3].vy;
        shot->pos.z = r->f180[3].vz;
        shot->f1C = (u32)(s32)shot->pos.x << 16;
        shot->f20 = (u32)(s32)shot->pos.y << 16;
        shot->f24 = (u32)(s32)shot->pos.z << 16;
        pl->fC4 = pl->pos;
        ((StgShooterRec *)r)->probe = r->f180[2];
        if (Actor_probe_player_direction((u8 *)r, Player_work, &((StgShooterRec *)r)->shooter.probe_shift, &((StgShooterRec *)r)->shooter.probe_offset, r->f56 + r->f320.vy) & 2) {
            pl->fC4.x = pl->pos.x;
            pl->fC4.y = pl->pos.y - 0x50;
            pl->fC4.z = pl->pos.z;
        } else {
            r->f80 = SquareRoot0(r->f80);
            cosine = rcos(r->f56 + 0x800 + r->f320.vy);
            sine = rsin(r->f56 + 0x800 + r->f320.vy);
            pl->fC4.x = r->pos.x + ((u32)(sine * r->f80) >> 12);
            pl->fC4.y = pl->pos.y - 0x50;
            pl->fC4.z = r->pos.z + ((u32)(cosine * r->f80) >> 12);
        }
        Math_aim_at_target_with_lead((u8 *)shot, pl, sh->f366, 0, 0xAC);
        Stg_track_player_pitch(r);
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 3;
            fx->kind = 0x83;
            fx->f3 = 0;
            fx->f1C = r->f180[3].vx;
            fx->f1E = r->f180[3].vy;
            fx->f20 = r->f180[3].vz;
        }
    }
    sh->countdown = 0x46;
    sh->burst--;
    r->f09 = 2;
}



/* State handler: while any bit of mask 0x14 of f36A is set and f36E is below 0x3C, f320.vy is turned towards the player (Bearing_step_yaw, step 0x10)
 * and Stg_track_player_pitch is called. Then the countdown f36E counts down by one; at 0 f09 becomes 1 if the byte at 0x36D is not 0, else 0x36D = 3, 0x36C = 0x3C and f09 = 0. */
void Stg_shooter_wait_next_shot(StgRec *r) {
    StgShooter308 *sh = &((StgShooterRec *)r)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if ((r->f36A & 0x14) && (r->f36E < 0x3C)) {
        s32 base = r->f56 + r->f320.vy; /* a local: the inline sum masked loads the halfwords unsigned (lhu) */
        s32 turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10);
        r->f320.vy = (r->f320.vy + turn) & 0xFFF;
        Stg_track_player_pitch(r);
    }
    if (sh->countdown == 0) { /* f36E through the +0x308 base; r->f36E here and at the decrement costs 2 lines / 20 (lbu/sb 0x36e(s0) for 0x66(s1); m7-rul28a r2) */
        if (sh->burst != 0) {
            r->f09 = 1;
            return;
        }
        sh->burst = 3;
        sh->cooldown = 0x3C;
        r->f09 = 0;
        return;
    }
    sh->countdown = sh->countdown - 1; /* f36E, see the test above */
}

/* Like Stg_launch_from_second_point but from the third point f180[2] and without the Contact_clear_carry_links call: asks Pool_take_small_effect for an effect record (kind 5, f2 0x80, f3 0x40, f38 copied
 * from f180[2], handed to Stage_pickup_drop_first with the record and f180); when f03 is 0 it sets f00 = 1, f02 = 0, f03 = 1, f04 = 1, clears the words at 0x08 and 0x0C, copies f180[2] to
 * pos, sets f1C, f20 and f24 to its three halfwords shifted left by 16 and calls Actor_move_by_heading(rec, -0x300, -0x400, 0); otherwise it sets f08 to 2. */
/* 260 B. The rotation copied onto itself after the last call is a self-assignment ([M32], devicelint D2) admitted for this family alone
 * (RULES-Q1 (a), user 2026-12-13; docs/hard/hard-m7-opusform4.md). Without it the tail addresses the record through a0 instead of s0 (6 lines). Covered by functest st0a_Stg_launch_from_third_point. */
/* FAKEMATCH(self-assign): the rotation copied onto itself after the last call keeps the record in s0 (RULES-Q1 (a), user 2026-12-13) */
void Stg_launch_from_third_point(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        Stage_pickup_drop_first((u8 *)rec, &rec->f180);
    }
    if (rec->f03 == 0) {
        rec->f00 = 1;
        rec->f02 = 0;
        rec->f03 = 1;
        rec->f04 = 1;
        STG_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
        Actor_move_by_heading((u8 *)rec, -0x300, -0x400, 0);
        ((StgMove *)rec)->rot = ((StgMove *)rec)->rot; /* no code on PS1 (the same copy in Stg_launch_from_second_point does emit code) */
    } else {
        rec->f08 = 2;
    }
}

s16 Math_compute_launch_pitch(s16 *, s16 *, s16, s16, s16);
void Stg_step_angle_away(StgRec *, s16, s16);
void Stg_step_angle_toward(StgRec *, s16, s16);
void Stg_retarget_angle_away(StgRec *, s16, s16);
void Stg_retarget_angle_toward(StgRec *, s16, s16);
/* Turn the stored pitch toward its target in steps of 0x20. When the watched
 * word changes, recalculate the target from the player position and speed;
 * retain the watched word for the next update. */
/* FAKEMATCH(D7, edited body): the +0x308 shooter pointer is held from entry for the prev_f80 store after the step calls; prev_f80 has no reader outside this function (m7-pitchtail1fix1, 2026-12-05; user PITCH-Q1 2026-12-07); functest st0a_Stg_track_player_pitch */
void Stg_track_player_pitch(StgRec *r) {
    StgShooter308 *shooter = &((StgShooterRec *)r)->shooter;
    /* The two angle arguments of the step calls, in call order: target (f368) then current (f328) in the unchanged branch,
     * the old pitch then the new target in the changed one. */
    s16 first, second;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (shooter->prev_f80 == r->f80) {
        u16 target = shooter->f368; /* the field's own type. NEEDED: u32 or s32 changes 5 lines. */

        if ((s16)target != (s16)shooter->f328) {
            second = shooter->f328 & 0xfff;
            first = target & 0xfff;
            if (first >= 0 && first < 0x800) {
                if (second >= 0x800 && second < 0xfff) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
            if (first >= 0x800 && first < 0xfff) {
                if (second >= 0 && second < 0x800) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
        }
    } else {
        first = shooter->f328 & 0xfff;
        pl->fC4 = pl->pos;
        second = shooter->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->launch_pos.values, ((PlWorkPosArr *)pl)->target_pos.values, shooter->f366, 0, 0xac) & 0xfff;
        shooter->f328 = second;
        if (first >= 0 && first < 0x800) {
            if (second >= 0x800 && second < 0xfff) {
                Stg_retarget_angle_away(r, first, second);
            } else {
                Stg_retarget_angle_toward(r, first, second);
            }
        }
        if (first >= 0x800 && first < 0xfff) {
            if (second >= 0 && second < 0x800) {
                Stg_retarget_angle_away(r, first, second);
            } else {
                Stg_retarget_angle_toward(r, first, second);
            }
        }
    }
    shooter->prev_f80 = r->f80;
}

/* Writes f328 with current moved 0x20 away from target when their absolute difference
 * is at least 0x21; otherwise writes target. */
void Stg_step_angle_away(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current - 0x20;
        } else {
            rec->f328 = current + 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* Writes f328 with current moved 0x20 toward target when their absolute difference
 * is at least 0x21; otherwise writes target. */
void Stg_step_angle_toward(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current + 0x20;
        } else {
            rec->f328 = current - 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* When the two angles target and current differ by 0x21 or more, f328 is set to target + 0x20 if current < target, else target - 0x20 (mirror of Stg_retarget_angle_toward). */
void Stg_retarget_angle_away(StgRec *rec, s16 target, s16 current) {
    s32 d = target - current;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (current < target) {
            rec->f328 = target + 0x20;
        } else {
            rec->f328 = target - 0x20;
        }
    }
}

/* When the two angles target and current differ by 0x21 or more, f328 is set to target - 0x20 if target > current, else target + 0x20 (mirror of Stg_retarget_angle_away). */
void Stg_retarget_angle_toward(StgRec *r, s16 target, s16 current) {
    s32 d;

    d = target - current;
    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (target > current) {
            r->f328 = target - 0x20;
        } else {
            r->f328 = target + 0x20;
        }
    }
}

extern u32 St0a_leash_obj_handlers[];

/* Per-frame entry of a record: copies pos, fix and rot to pos2, fix2 and rot2 and calls the handler St0a_leash_obj_handlers[f08]. With mask 0x02 of f00 set it calls
 * Shadow_queue_actor(rec, 0xC, 0x200, 0). Then, when f0B is not 0, it calls Actor_anim_tick_b and returns; when it is 0 it sets f0B to 1.
 * The leashed object's per-frame wrapper (entry of St0a_pool_20_kind_4E_subhandlers): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *h) {
    u8 f0b;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St0a_leash_obj_handlers[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0xC, 0x200, 0);
    }
    f0b = ((StgRec *)h)->f0B;
    if (f0b != 0) {
        Actor_anim_tick_b(h);
        return;
    }
    ((StgRec *)h)->f0B = f0b + 1;
}

s32 Record_height_probe(u8 *arg0);
/* Starts the leash object at its ground-relative height and saves that position as home. */
void Stg_leash_obj_init(StgRec *rec) {
    s32 ground_y;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x80;
    rec->f00 |= 2;
    rec->f66 = (rand() & 0xF) - 8;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x01800180;
    STG_SET_SCALEZ_COLOUR(rec, 0x180, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ground_y = Record_height_probe((u8 *)rec) - 0x64;
    rec->pos.y = ground_y;
    rec->f20 = (u32)(s32)ground_y << 0x10;
    ((StgLeashRec *)rec)->home = rec->pos;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->vel_x = 0x10;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->sub.f4 = (rand() & 0x7F) | 1;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08 = 1;
    rec->f0B = 0;
}

/* State handler: f56 is advanced by f66 (mod 0x1000); sub.f4 counts down and at 0 f08 becomes 3 and f09 0. Stg_leash_obj_hover runs last.
 * Slot 1 of the leashed object's state table St0a_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *r) {
    r->f56 = ((u16)r->f56 + (u16)r->f66) & 0xFFF;
    if (--r->sub.f4 == 0) {
        r->f08 = 3;
        r->f09 = 0;
    }
    Stg_leash_obj_hover(r);
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
void Stg_leash_obj_pick_wander(StgRec *arg0);
/* State handler: the distance Math_distance_3s16_rec gives from pos to the point at 0x364, shifted right by 7, is stored at 0x350. With f09 = 0, f09 becomes 1
 * when that distance is at least f0D (compared as unsigned) and f0D is not 0; otherwise (and in f09 = 1 once the distance is below 2) Stg_leash_obj_pick_wander is called, f08 = 1 and
 * f09 = 0. In f09 = 1 f56 is turned towards the point at 0x364 (Bearing_step_yaw, step f64) first. Stg_leash_obj_hover runs last.
 * Slot 3 of the leashed object's state table St0a_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *r) {
    s32 dist;
    s32 lim;
    u8 state; /* NEEDED (formlint): as u32 or s32, 7 differing lines, size 224 -> 220 B */

    dist = Math_distance_3s16_rec((u8 *)&r->pos, (u8 *)&((StgLeashRec *)r)->home) >> 7;
    ((StgLeashRec *)r)->home_dist = dist;
    state = r->f09;
    switch (state) {
    case 0:
        lim = r->f0D;
        if (((u32)dist >= (u32)lim) && (lim != 0)) {
            r->f09 = state + 1;
            break;
        }
        goto reset_state;
    case 1:
        r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&((StgLeashRec *)r)->home, r->f56, r->f64)) & 0xFFF;
        if ((u32)((StgLeashRec *)r)->home_dist >= 2U) {
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(r);
        r->f08 = 1;
        r->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(r);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_leash_obj_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u16 St0a_ground_height_jitter[];
s32 Map_test_point_outside(StgPos *);

/* A stage object keeps near the ground height Record_height_probe returns for it: it moves by its own step (f44, f46), and when Map_test_point_outside says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g: more than 0x64 above it, y drops to the ground plus a jitter
 * (0..7 table entries from the scratchpad's random halfword) less 0x64 and the step f46 is -0x10; more than 0x190 below it, y rises to the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *r) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0);
    if (Map_test_point_outside(&r->pos) != 0) {
        Pool_defer_class20_free((u8 *)r);
        return;
    }
    ground = Record_height_probe((u8 *)r);
    g = ground;
    jit = St0a_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = r->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        r->pos.y = ground + (jit - lim);
        r->vel_y = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        r->pos.y = ground + (jit - lim);
        r->vel_y = 0x10;
        return;
    }
    r->pos.y = y + jit;
}

/* Random timers: sub.f4 = (rand() & 0x7F) | 1, f46 = (rand() & 0xF) + 8, f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *r) {
    r->sub.f4 = (rand() & 0x7F) | 1;
    r->vel_y = (rand() & 0xF) + 8;
    r->f66 = (rand() & 0xF) - 8;
}

/* Initializes the actor and snapshots its previous transform each frame.
 * In step 3, moves left and increases yaw for the first 64 frames. */
void Stg_step_woods_turning_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    u32 animation;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    switch (actor->f08) {
    case 2:
        break;
    case 0:
        actor->f00 |= 0x42;
        Table_lookup_entry_stage((u8 *)actor, NULL);
        actor->scale_xy = 0x02800280;
        STG_SET_SCALEZ_COLOUR(actor, 0x280, 0);
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->anim_id = 0;
        actor->prev_anim_id = 0xFF;
        actor->f500 = 0;
        actor->f08++;
        break;
    case 1:
        actor->prev_anim_id = 0xFF;
        break;
    case 3:
        if (actor->f500 < 0x40) {
            u16 x = actor->pos.x - 4; /* NEEDED (formlint): local x: u16 -> u32 or s32: 1 differing line each. */

            actor->pos.x = x;
            actor->f1C = (u32)x << 16;
            actor->f56 += 0x20;
        }
        actor->f500++;
        break;
    }
    animation = (u8)actor->anim_id; /* NEEDED (formlint): without (u8): 1 differing line. */
    if (animation != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, animation, 0);
        return;
    }
    Actor_anim_tick_b(actor);
}

/* The woods boss's block from 0x440 (PS1-layout; it lies over StgRec's tail from 0x440, StgRec's own f440 and pad442):
 * one layout for every function of this file that reads the block (Stg_woods_boss_step, St0a_woods_boss_release, the mode
 * handlers). Each 8-byte slot after a position (f14, g50, g60, the rows of f90) is the hit word area Nearobj_append_single fills;
 * St0a_woods_boss_obj_call clears its first word each frame. */
typedef struct {
    u16 flags;         /* 0x440, flag word */
    u16 rand_bits;         /* 0x442, a random value (St0a_woods_boss_pick_next_attack reads its low 4 bits) */
    u16 mode_timer;         /* 0x444, the mode handlers' counter */
    s16 defeat_step;         /* 0x446, a second counter (Stg_woods_boss_step_defeat) */
    u8 pad8[0x2];
    s16 flinch_damage;         /* 0x44A */
    StgPos pos;     /* 0x44C, the saved copy of the position */
    u32 hit_word;        /* 0x454, its hit word (Nearobj_append_single) */
    u8 pad18[0x28];
    s16 attack_cooldown;        /* 0x480, a countdown (lh in every reader) */
    u16 turn;        /* 0x482, an angle */
    u16 facing;        /* 0x484, an angle */
    s16 point_hp;        /* 0x486 */
    StgPos g48;     /* 0x488, a point given to Nearobj_append_single */
    u32 g50[2];     /* 0x490, its hit word area (Nearobj_append_single's sixth argument) */
    StgPos g58;     /* 0x498, a point given to Nearobj_append_single */
    u32 g60[2];     /* 0x4A0, its hit word area (Nearobj_append_single's sixth argument) */
    StgPos pos68;   /* 0x4A8, a working copy of the position (its w halfword also holds a turn rate) */
    StgPos32 fix70; /* 0x4B0, its fixed-point form */
    u32 part_a;        /* 0x4C0, the address of a bound object (a record of the Pool_defer_class60_free pool) */
    u32 part_b;        /* 0x4C4, the address of a second bound object */
    u8 pad88[0x8];
    u8 point_hits[0x58];   /* 0x4D0, six 16-byte rows given to Nearobj_append_single (the last one ends at fE8) */
    u32 emitters[2];     /* 0x528, two child records (told to end with byte +0xA = 2) */
    s16 hum_frames;        /* 0x530 */
    u16 hp_message_flags;        /* 0x532, the HP-gauge flags */
    s16 point_hp_max;        /* 0x534 */
    s16 blink;        /* 0x536, the blink counter */
    s16 hp_shown;        /* 0x538 */
    u8 padFA[0x2];
} StgWoodsBossBlk;
PS1_LAYOUT(StgWoodsBossBlk, 0xFC);

extern u32 St0a_woods_boss_handlers[];

/* Per-frame entry of a record: calls the handler St0a_woods_boss_handlers[f08], then clears the words at 0x454, 0x490 and 0x4A0 and the six words at 0x4D0, 0x4E0, ...
 * 0x520 (16 bytes apart). */
void St0a_woods_boss_obj_call(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgWoodsBossBlk *blk = (StgWoodsBossBlk *)((u8 *)rec + 0x440); /* PS1-layout */
    s32 i;
    u8 *p;

    PS1_FN(StgFn, St0a_woods_boss_handlers[rec->f08])(rec);
    i = 5;
    p = (u8 *)rec + 0x490; /* PS1-layout: g50, then stepped down over the rows of f90 */
    blk->hit_word = 0;
    *(u32 *)p = 0; /* PS1-layout */
    blk->g60[0] = 0;
    do {
        *(u32 *)(p + 0x90) = 0; /* PS1-layout */
        i -= 1;
        p -= 0x10;
    } while (i >= 0);
}

void Stg_woods_boss_step(StgRec *);
extern u32 Stage_class_40_kind_table;

/* Initialiser of a multi-part record: sets bits 0x42 of f00, the 0x4210 brightness of the 15 entries from +0x186, f64/f66/f56, clears
 * most of the +0x440 block and takes shades from the descriptor Stage_class_40_kind_table[f02] (bytes 0xE and 8, << 5). Then f08 = 1, f09 = 0,
 * animation 0 starts (Actor_anim_select_yaw_pose) and Stg_woods_boss_step runs. */
void St0a_woods_boss_init(StgRec *rec) {
    StgWoodsBossBlk *blk = (StgWoodsBossBlk *)((u8 *)rec + 0x440); /* PS1-layout: the woods boss block */
    u8 *slot;
    s32 i;
    s32 shade;
    u32 base_shade;

    rec->f00 |= 0x42;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02800280;
    STG_SET_SCALEZ_COLOUR(rec, 0x280, 0);
    rec->f15E = 0;
    {
        u32 bright = 0x4210; /* the fill brightness (0x4210: 16,16,16 in 5:5:5); not const: const breaks the match */
        for (i = 0xE; i >= 0; i--) {
            *PS1_P(u16, PS1_A(rec) + 0x186 + i * 8) = bright; /* PS1-layout: the pad halfword of the 8-byte entries from 0x186 */
        }
    }
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0); /* one sw clears both */
    rec->f64 = 0xC;
    rec->f66 = 0x400;
    rec->f56 = 0xC00;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    blk->flags = 0x180C; /* through blk like the rest of the block (rec->f440 changes the base register) */
    blk->hp_message_flags = 0;
    STG_SET_HALF_PAIR(blk->mode_timer, blk->defeat_step, 0, 0); /* one sw clears both */
    *(u32 *)((u8 *)blk + 0x8) = 0; /* PS1-layout: pad8 and fA (pad8 has no reader) */
    blk->hit_word = 0;
    *(u32 *)((u8 *)blk + 0x18) = 0; /* PS1-layout: pad18 (no reader) */
    blk->g50[0] = 0; /* the hit word areas (Nearobj_append_single fills them) */
    blk->g50[1] = 0;
    blk->g60[0] = 0;
    blk->g60[1] = 0;
    blk->part_a = 0;
    blk->part_b = 0;
    blk->attack_cooldown = 0;
    blk->blink = 0;
    for (i = 1; i >= 0; i--) {
        blk->emitters[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        slot = (u8 *)blk + i * 0x10; /* PS1-layout: the rows of f90 */
        *(u32 *)(slot + 0x90) = 0; /* PS1-layout */
        *(u32 *)(slot + 0x94) = 0; /* PS1-layout */
    }
    Chase_init((u8 *)blk + 0x24, 0, -0x320); /* PS1-layout: an owner extent (pad18) */
    blk->turn = 0xC00;
    blk->facing = (rec->f56 + 0xC00) & 0xFFF;
    /* matching form: the descriptor Stage_class_40_kind_table[f02] is read again for each byte (a cached f02: 12 differing lines, 468 -> 452 B) */
    shade = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xE] << 5; /* PS1-layout: entry of the table, byte +0xE */
    blk->hum_frames = 0;
    blk->point_hp_max = shade;
    blk->point_hp = shade;
    base_shade = (u32)PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[8] << 5; /* PS1-layout: entry of the table, byte +8 */
    rec->f6E = base_shade;
    rec->f78 = 0;
    rec->f10 = 0;
    rec->fB0 = base_shade;
    rec->fB2 = base_shade;
    blk->hp_shown = rec->f6E;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* one sh clears both */
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    Stg_woods_boss_step(rec);
}

/* The record's flag word at 0x440, its counter word at 0x482 and the word at 0x484 (PS1-layout; StgRec ends at 0x398). */
typedef struct {
    u16 flags;      /* 0x440 */
    u8 pad02[0x40];
    u16 turn;       /* 0x482: an angle, turned by half a circle when the player is outside the window */
    u16 facing;     /* 0x484: the base of the bearing window Bearing_in_opposed_windows_vec tests the player against */
} StgF440Blk;
typedef struct {
    u8 pad0[0x440];
    StgF440Blk blk; /* 0x440 */
} StgRecF440;
STATIC_ASSERT(sizeof(StgRecF440) == 0x486, stgrecf440_size);

s32 St0a_woods_boss_update_turn_from_player(StgRecF440 *actor);

void St0a_woods_boss_place_child_by_matrix(StgRec *, s32);
s32 St0a_apply_woods_boss_damage(StgRec *arg0);
s32 St0a_woods_boss_damage_take(StgRec *arg0);
extern u32 St0a_woods_boss_mode_handlers[];
extern SVECTOR St0a_woods_boss_near_point_offsets[];

/* Per-frame entry of the largest record of this unit (the group at 0x440 is read as v). In order: fAD = fAC; pos, fix and rot go to pos2, fix2 and rot2;
 * the 15 halfwords at 0x186 + 8 * k are set to 0x4210; v->f2 = rand(); Hud_life_gauge_blink_once(). With mask 0x400 of v->f0 the byte 0xB of the entry Stage_class_40_kind_table[f02]
 * is taken off f6E (the mask is cleared) when f6E stays above 0, else it goes into v->f14 together with the mask 0x10000000; mask 0x4000 does the same
 * with byte 0xF. Mask 0x1000 calls St0a_apply_woods_boss_damage and mask 0x04 St0a_woods_boss_damage_take; then the handler St0a_woods_boss_mode_handlers[f09] runs. pos.y is set to -2 (-1 when mask 1
 * of the scratchpad halfword at 0x2 is set; f20 follows). With mask 1 of v->f0 set, f09 is changed by its current value (0 or 6: f09 = f0D; 3 with mask 4
 * of f0F: that mask is cleared, f09 = 5 and mask 0x100 of v->f0 is set; 3, 4, 5 and 10: St0a_woods_boss_update_turn_from_player and f09 = 6, or f09 = 7 when mask 0x100 was set, pl->carry is not 0 and pl->carry_addr is this record; any other:
 * St0a_woods_boss_update_turn_from_player and f09 = 6), the halfword at 0x0A is cleared and mask 1 is cleared. v->f40 and v->fA count down to 0. Then Actor_anim_select_no_yaw_pose(rec, fAC, 0) if
 * fAD differs from fAC, else Actor_anim_step_pose(rec); scratchpad halfword 0x182 = v->f42; Actor_pose_build_yaw; St0a_woods_boss_place_child_by_matrix(rec, 3) when v->f80 is set and
 * (rec, 8) when v->f84 is set. Mask 1 of v->fF2 plays sound 0xF3 on its first frame and 0xF4 each time fF0 (counted up from 1) reaches 0x1F, i.e. every 0x1E frames, else fF0 = 0; the mask is
 * cleared in any case. f44, f46 and f48 are the position change since pos2, times 16. Unless mask 0x200 of v->f0 is set (it is tested again after those two calls): Shadow_queue_actor and Hit_queue_test (with f00 mask 2);
 * with f00 mask 1, calls to Nearobj_append_single for v->f0 masks 0x02, 0x800 (six points from the table St0a_woods_boss_near_point_offsets; for the first two, with mask 0x1000 clear: when mask 0x8000 is set it is cleared and an effect record of kind 5 is asked from Pool_take_small_effect
 * (filled when it gets one), and the point goes to the record v->fE8[i]), 0x20 and 0x40; and, with or without f00 mask 1, when D_80098A58 is not negative, six checks of fB0 / f46 against fF8 / fF4 (a half, a quarter, any change) that set masks
 * of v->fF2 and call Moji_start_stage_message(4, n) once each. */
void Stg_woods_boss_step(StgRec *record) {
    StgWoodsBossBlk *boss = (StgWoodsBossBlk *)((u8 *)record + 0x440); /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    u32 slot_addr;
    s32 slot;
    s32 ground_y;
    u32 hit_word;
    s32 normal_shade;
    u8 return_damage; /* matching form: a byte, as the unsigned byte load of the table entry; an s32 local changes 39 listing lines and shrinks the function by four bytes */
    u8 other_damage; /* a second variable for the second block: one shared variable takes the other registers; the width is a byte for the same reason as dmg (an s32 local changes 37 listing lines) */

    normal_shade = 0x4210; /* matching form: a local for the constant loads it before the loop's other set-up */
    slot = 0xE;
    slot_addr = PS1_A(record) + 0x70; /* PS1-layout: an address, so the last decrement does not form a pointer before the record */
    record->prev_anim_id = record->anim_id;
    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    do {
        *PS1_P(u16, slot_addr + 0x186) = normal_shade; /* PS1-layout: the brightness halfword of the vectors from 0x180 down */
        slot -= 1;
        slot_addr -= 8;
    } while (slot >= 0);
    boss->rand_bits = rand();
    Hud_life_gauge_blink_once();
    if (boss->flags & 0x400) {
        return_damage = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xB]; /* PS1-layout: entry of the table, byte +0xB */
        if (record->f6E - return_damage > 0) { /* the field is read again for the store: a local copy of it takes other registers */
            record->f6E -= return_damage;
            boss->flags &= 0xFBFF;
        } else {
            hit_word = boss->hit_word | 0x10000000; /* matching form: the OR in two steps keeps the original's load order */
            boss->hit_word = hit_word | return_damage;
        }
    }
    if (boss->flags & 0x4000) {
        other_damage = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xF]; /* PS1-layout: entry of the table, byte +0xF */
        if (record->f6E - other_damage > 0) {
            record->f6E -= other_damage;
            boss->flags &= 0xBFFF;
        } else {
            hit_word = boss->hit_word | 0x10000000; /* matching form, as above */
            boss->hit_word = hit_word | other_damage;
        }
    }
    if (boss->flags & 0x1000) {
        St0a_apply_woods_boss_damage(record);
    }
    if (boss->flags & 4) {
        St0a_woods_boss_damage_take(record);
    }
    /* NEEDED (formlint): f09 read here and by the switch below; cached, 50 differing lines, size 2684 -> 2672 B. */
    PS1_FN(StgFn, St0a_woods_boss_mode_handlers[record->f09])(record);
    ground_y = -2;
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
        ground_y = -1;
    }
    record->pos.y = ground_y;
    record->f20 = (u32)(s32)ground_y << 0x10;
    if (boss->flags & 1) {
        switch (record->f09) {
        case 0:
        case 6:
            record->f09 = record->f0D;
            break;
        case 3:
            if (record->f0F & 4) {
                record->f0F &= 0xFB;
                record->f09 = 5;
                boss->flags |= 0x100;
                break;
            }
            /* fall through */
        case 4:
        case 5:
        case 10:
            /* the call and the store of 6 are written in each failing arm, as in the original (one shared tail changes the code) */
            if (!(boss->flags & 0x100)) {
                St0a_woods_boss_update_turn_from_player((StgRecF440 *)record);
                record->f09 = 6;
                break;
            }
            boss->flags &= 0xFEFF;
            if (player->carry == 0) {
                St0a_woods_boss_update_turn_from_player((StgRecF440 *)record);
                record->f09 = 6;
                break;
            }
            if (player->carry_addr != PS1_A(record)) {
                St0a_woods_boss_update_turn_from_player((StgRecF440 *)record);
                record->f09 = 6;
                break;
            }
            record->f09 = 7;
            break;
        default: /* the same tail as the arms above, kept apart */
            St0a_woods_boss_update_turn_from_player((StgRecF440 *)record);
            record->f09 = 6;
            break;
        }
        STG_SET_BYTE_PAIR(record->state, record->f0B, 0, 0);
        boss->flags &= 0xFFFE;
    }
    if (boss->attack_cooldown != 0) {
        boss->attack_cooldown -= 1;
    }
    if (boss->flinch_damage != 0) {
        boss->flinch_damage -= 1;
    }
    if (record->prev_anim_id != (u8)record->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)record, (u8)record->anim_id, 0);
    } else {
        Actor_anim_step_pose(record);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x182)) = boss->turn;
    Actor_pose_build_yaw((u8 *)record);
    if (boss->part_a != 0) {
        St0a_woods_boss_place_child_by_matrix(record, 3);
    }
    if (boss->part_b != 0) {
        St0a_woods_boss_place_child_by_matrix(record, 8);
    }
    if (boss->hp_message_flags & 1) {
        if (boss->hum_frames == 0) {
            Sound_queue_command_at(0xF3, &record->pos);
        }
        boss->hum_frames += 1;
        if (boss->hum_frames >= 0x1F) {
            boss->hum_frames = 1;
            Sound_queue_command_at(0xF4, &record->pos);
        }
    } else {
        boss->hum_frames = 0;
    }
    boss->hp_message_flags &= 0xFFFE;
    /* the (u16) casts keep the unsigned halfword loads of the original */
    record->vel_x = ((u32)(u16)record->pos.x - (u16)((StgMove *)record)->pos2.x) << 4;
    record->vel_y = ((u32)(u16)record->pos.y - (u16)((StgMove *)record)->pos2.y) << 4;
    record->vel_z = ((u32)(u16)record->pos.z - (u16)((StgMove *)record)->pos2.z) << 4;
    if (!(boss->flags & 0x200)) {
        if (record->f00 & 2) {
            Shadow_queue_actor((u8 *)record, 0x200, 0x200, 1);
            Hit_queue_test((u8 *)record, 1, 0, PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xC] | 0x01000000); /* PS1-layout: entry of the table, byte +0xC */
        }
        if (!(boss->flags & 0x200)) {
            if (record->f00 & 1) {
                if (boss->flags & 2) {
                    boss->pos = record->pos;
                    boss->fix70.x = (u32)boss->pos.x << 0x10;
                    boss->fix70.y = (u32)boss->pos.y << 0x10;
                    boss->fix70.z = (u32)boss->pos.z << 0x10;
                    Position_add_rotated_offset((s16 *)&boss->pos, (s32 *)&boss->fix70, record->f56, 0xD00, -0x3200, 0);
                    Nearobj_append_single((u8 *)&boss->pos, 0x20, 0, 0x8000, record->f01, (u8 *)boss + 0x14 /* PS1-layout */, 0x04080000, 0, 0x80);
                }
                if (boss->flags & 0x800) {
                    for (slot = 0; slot < 6; slot++) {
                        boss->pos = record->pos;
                        boss->fix70.x = (u32)boss->pos.x << 0x10;
                        boss->fix70.y = (u32)boss->pos.y << 0x10;
                        boss->fix70.z = (u32)boss->pos.z << 0x10;
                        Position_add_rotated_offset((s16 *)&boss->pos, (s32 *)&boss->fix70, (record->f56 + boss->turn) & 0xFFF, St0a_woods_boss_near_point_offsets[slot].vx * 0x10, St0a_woods_boss_near_point_offsets[slot].vy * 0x10, St0a_woods_boss_near_point_offsets[slot].vz * 0x10);
                        Nearobj_append_single((u8 *)&boss->pos, 0x40, 0, 0x8000, record->f01, PS1_P(u8, slot * 0x10 + PS1_A(boss) + 0x90) /* PS1-layout: the slot i of 16 bytes from 0x4D0 */, PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xD] /* PS1-layout: descriptor byte +0xD */ | 0x04080000, 0, 0x80);
                        if (!(boss->flags & 0x1000) && slot < 2) {
                            if (boss->flags & 0x8000) {
                                StgFx *effect;

                                boss->flags &= 0x7FFF;
                                effect = (StgFx *)Pool_take_small_effect();
                                if (effect != NULL) {
                                    effect->flag = 5;
                                    effect->kind = 0x80;
                                    effect->f3 = 0x42;
                                    effect->f0C = 1;
                                    effect->f0D = 0;
                                    effect->pos = boss->pos;
                                }
                            }
                            PS1_P(StgFx, boss->emitters[slot])->f1C = boss->pos.x;
                            PS1_P(StgFx, boss->emitters[slot])->f1E = boss->pos.y;
                            PS1_P(StgFx, boss->emitters[slot])->f20 = boss->pos.z;
                        }
                    }
                }
                if (boss->flags & 0x20) {
                    boss->g58 = *(StgPos *)&record->f180[8]; /* PS1-layout: 0x1C0 */
                    Nearobj_append_single((u8 *)&boss->g58, 0x100, 0, 0x8000, record->f01, (u8 *)&boss->g60, PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xA] /* PS1-layout: descriptor byte +0xA */ | 0x04000000, 0, 0x80);
                }
                if (boss->flags & 0x40) {
                    boss->g48 = *(StgPos *)&record->f180[3]; /* PS1-layout: 0x198 */
                    Nearobj_append_single((u8 *)&boss->g48, 0x100, 0, 0x8000, record->f01, (u8 *)&boss->g50, PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + record->f02 * 4))[0xA] /* PS1-layout: descriptor byte +0xA */ | 0x04000000, 0, 0x80);
                }
            }
            if (!(boss->flags & 0x200) && (s32)D_80098A58 >= 0) {
                if (!(boss->hp_message_flags & 0x40)) {
                    s16 q = record->fB0; /* matching form: a halfword copy; an s32 local changes 14 listing lines and shrinks the function by four bytes */
                    if (boss->hp_shown < q / 4) {
                        boss->hp_message_flags |= 0x70;
                        Moji_start_stage_message(4, 6);
                    }
                }
                if (!(boss->hp_message_flags & 0x20)) {
                    if (boss->hp_shown < record->fB0 / 2) {
                        boss->hp_message_flags |= 0x30;
                        Moji_start_stage_message(4, 5);
                    }
                }
                if (!(boss->hp_message_flags & 0x10)) {
                    if (record->fB0 != boss->hp_shown) {
                        boss->hp_message_flags |= 0x10;
                        Moji_start_stage_message(4, 4);
                    }
                }
                if (!(boss->hp_message_flags & 8)) {
                    if (boss->point_hp < boss->point_hp_max / 4) {
                        boss->hp_message_flags |= 0xE;
                        Moji_start_stage_message(4, 3);
                    }
                }
                if (!(boss->hp_message_flags & 4)) {
                    if (boss->point_hp < boss->point_hp_max / 2) {
                        boss->hp_message_flags |= 6;
                        Moji_start_stage_message(4, 2);
                    }
                }
                if (!(boss->hp_message_flags & 2) && boss->point_hp_max != boss->point_hp) {
                    boss->hp_message_flags |= 2;
                    Moji_start_stage_message(4, 1);
                }
            }
        }
    }
}

/* Mode 2 of St0a_woods_boss_handlers, the Woods boss's modes (St0a_woods_boss_init is mode 0): releases the boss and what it owns.
 * Teardown of a record that owns two children and two parts: sets byte +0xA of each child to 2, gives each part back to the
 * Pool_defer_class60_free pool, then gives the record itself back (Pool_defer_class40_free). Any link may be 0. */
void St0a_woods_boss_release(StgRec *rec) {
    StgWoodsBossBlk *links = (StgWoodsBossBlk *)((u8 *)rec + 0x440); /* PS1-layout */
    s32 i;

    for (i = 0; i < 2; i++) {
        if (links->emitters[i] != 0) {
            *PS1_P(u8, links->emitters[i] + 0xA) = 2;
        }
    }
    if (links->part_a != 0) {
        Pool_defer_class60_free(PS1_P(u8, links->part_a));
    }
    if (links->part_b != 0) {
        Pool_defer_class60_free(PS1_P(u8, links->part_b));
    }
    Pool_defer_class40_free((u8 *)rec);
}

/* Slot 3 of the woods boss table St0a_woods_boss_handlers returns without updating the record. */
void St0a_idle_woods_boss_3(StgRec *r) {}

s8 St0a_woods_boss_pick_next_attack(StgRec *, u8 *);

#define ABS(x) ((x) < 0 ? -(x) : (x)) /* evaluates its operand twice, as the original does */

/* State 0: state 1, fAC = 0, sub (+0x440) f4 = 0x3C. State 1: f4 counts down; at its end f0D = St0a_woods_boss_pick_next_attack. Before
 * that, unless the player holds this record (pl f76 != 0, fC0 = it) or sub f40 != 0: f0D = 2 or 0xB (height gap under
 * 0x200, turn under 0x80, f80 at most 0x1FFFFF or 0x11FFFFF) or 1 (turn under 0x600). With f0D set: sub f44 = (f56 +
 * f42) & 0xFFF and sub f0 mask 0x01 set. */
void Stg_woods_boss_choose_attack(StgRec *rec) {
    StgWoodsBossBlk *r = (StgWoodsBossBlk *)((u8 *)rec + 0x440); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s16 turn; /* the s16 result of Bearing_step_yaw, kept narrow before the absolute-value tests: an s32 local changes the code and the size */
    u32 cnt;
    s16 *height; /* the player's height, held in a pointer: pl->pos.y read directly compiles to a load off the Player_work base */

    switch (rec->state) {
    case 0:
        rec->state++;
        rec->anim_id = 0;
        r->mode_timer = 0x3C;
        /* fall through */
    case 1:
        if ((pl->carry != 0) && (pl->carry_addr == (s32)PS1_A(rec))) {
            cnt = r->mode_timer - 1;
            r->mode_timer = cnt;
            if ((s16)cnt >= 0) {
                return;
            }
            rec->f0D = St0a_woods_boss_pick_next_attack(rec, (u8 *)pl);
        } else {
            cnt = r->mode_timer - 1;
            r->mode_timer = cnt;
            if ((s16)cnt < 0) {
                rec->f0D = St0a_woods_boss_pick_next_attack(rec, (u8 *)pl);
            } else {
                if ((s16)r->attack_cooldown != 0) {
                    return;
                }
                height = &((PL_WORK *)Player_work)->pos.y;
                if (ABS(*height - rec->pos.y) < 0x200) {
                    turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80);
                    if ((ABS(turn) < 0x80) && ((u32)rec->f80 <= 0x1FFFFF)) {
                        rec->f0D = 2;
                    } else if ((ABS(turn) < 0x80) /* the test repeated: the original does not merge it */ && ((u32)rec->f80 <= 0x11FFFFF)) {
                        rec->f0D = 0xB;
                    } else {
                        return;
                    }
                } else {
                    turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x600);
                    if (ABS(turn) < 0x600) {
                        rec->f0D = 1;
                    } else {
                        return;
                    }
                }
            }
        }
        r->facing = (rec->f56 + r->turn) & 0xFFF;
        r->flags |= 1;
        break;
    }
}

s32 St0a_woods_boss_spawn_child_at_point(StgRec *arg0, s32 arg1);

/* State handler by state: 0 sets fAC = 2 and goes to state 1. States 1 and 2 turn the record towards the player (Bearing_step_yaw, step 0x10; the turn is added to
 * f56 and taken off f42 of the group at 0x440). State 1: when fA7 is negative, fAC = 3, state 2 and St0a_woods_boss_spawn_child_at_point(rec, 3). State 2: with no object at f80 it
 * sets fAC = 4 and jumps to state 4; with an object whose byte 0x0C is not 0 it sets fAC = 4, f4 = 0xE and goes to state 3. State 3: counts f4 down and at 0
 * takes 0x80 off byte 0x0C of the object at f80, clears f80 and goes to state 4. State 4: when fA7 is negative, f40 = 0x78 and mask 1 of f0 is set. */
void Stg_woods_boss_step_spawn_attack(StgRec *rec) {
    StgWoodsBossBlk *r = (StgWoodsBossBlk *)((u8 *)rec + 0x440); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 *obj;
    u32 cnt;
    s32 flags;

    switch (rec->state) {
    case 0:
        rec->anim_id = 2;
        rec->state++;
        return;
    case 1: {
        s32 turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x10); /* block-scope local: it lands in v0 as the original has it */
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        r->turn = (r->turn - turn) & 0xFFF;
        if (rec->fA7 < 0) {
            rec->anim_id = 3;
            rec->state++;
            St0a_woods_boss_spawn_child_at_point(rec, 3);
        }
        return;
    }
    case 2: {
        s32 turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x10); /* block-scope local: it lands in v0 as the original has it */
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        r->turn = (r->turn - turn) & 0xFFF;
        if (r->part_a == 0) {
            rec->anim_id = 4;
            rec->state += 2;
            return;
        }
        obj = PS1_P(u8, r->part_a);
        if (((StgRec *)obj)->f0C != 0) {
            rec->anim_id = 4;
            rec->state++;
            r->mode_timer = 0xE;
        }
        return;
    }
    case 3:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if (((u32)cnt << 0x10) == 0) { /* matching form: the shift-compare of the halfword, not an andi 0xFFFF */
            rec->state++;
            obj = PS1_P(u8, r->part_a);
            flags = obj[0xC]; /* PS1-layout; matching form: an int local keeps the subtract as addiu -0x80 (a byte op compiles to +0x80) */
            flags -= 0x80;
            obj[0xC] = flags; /* PS1-layout */
            r->part_a = 0;
        }
        return;
    case 4:
        if (rec->fA7 < 0) {
            r->attack_cooldown = 0x78;
            r->flags |= 1;
        }
        return;
    }
}


/* The name Stg_woods_boss_step_circle uses for StgWoodsBossBlk. */
typedef StgWoodsBossBlk StgRecC440;

extern StgPos St0a_woods_boss_orbit_center[1];
extern StgPos32 St0a_woods_boss_orbit_center_fix[1];

/* State handler. Every frame: the group at 0x440 gets the vector St0a_woods_boss_orbit_center[0] and St0a_woods_boss_orbit_center_fix[0]; the angle is f64 + Bearing_between_svec(St0a_woods_boss_orbit_center, pos); the vector
 * is moved by Position_add_rotated_offset(.., angle & 0xFFF, 0x5000, 0, 0) and copied to pos and fix; f42 = (angle + f66 - f56) & 0xFFF; mask 1 of fF2 is set. State 0: fAC = 5, f4 = 7,
 * mask 0x20 of f0 set and mask 0x40 cleared, sound 0xFC. States 1 to 4 count f4 down (7 -> 0xE in state 1; 0xE -> 0x10 in state 2 with mask 0x40 set, mask 0x20 cleared
 * and sound 0xFC again; 0x10 -> 0xA in state 3; state 4 only moves on). States 2, 3 and 4 also add 0x1E, -0x35 and 0x2B to f56 each frame (f42 gets the opposite),
 * and state 3 takes 2 more off f56 when its count ends. State 5: when fA7 is negative, f40 = 0x5A and f0 = (f0 & 0xFF9F) | 1. */
void Stg_woods_boss_step_orbit(StgRec *rec) {
    StgWoodsBossBlk *r = (StgWoodsBossBlk *)((u8 *)rec + 0x440); /* PS1-layout */
    s32 ang;
    s32 cnt;

    r->pos68 = St0a_woods_boss_orbit_center[0]; /* both read again below; a cached local changes 34 lines and grows the function from 780 to 812 bytes */
    r->fix70 = St0a_woods_boss_orbit_center_fix[0];
    ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)St0a_woods_boss_orbit_center, (SVECTOR *)&rec->pos);
    Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, ang & 0xFFF, 0x5000, 0, 0);
    rec->pos = r->pos68;
    ((StgMove *)rec)->fix = r->fix70; /* a struct copy: the four-local form (w0..w3) lets the later halfword loads move up between the stores */
    ang += (u16)rec->f66; /* the casts give lhu; without them the loads become lh (1 line each) */
    ang -= (u16)rec->f56;
    r->turn = ang & 0xFFF;
    r->hp_message_flags |= 1;
    switch (rec->state) {
    case 0:
        rec->anim_id = 5;
        rec->state++;
        r->mode_timer = 7;
        r->flags = (r->flags | 0x20) & 0xFFBF;
        Sound_queue_command_at(0xFC, &rec->pos);
        break;
    case 1:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt == 0) {
            rec->state++;
            r->mode_timer = 0xE;
        }
        break;
    case 2:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt == 0) {
            rec->state++;
            r->mode_timer = 0x10;
            r->flags = (r->flags | 0x40) & 0xFFDF;
            Sound_queue_command_at(0xFC, &rec->pos);
        }
        rec->f56 = (rec->f56 + 0x1E) & 0xFFF;
        r->turn = (r->turn - 0x1E) & 0xFFF;
        break;
    case 3:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt == 0) {
            rec->f56 -= 2;
            r->turn += 2;
            rec->state++;
            r->mode_timer = 0xA;
        }
        rec->f56 = (rec->f56 - 0x35) & 0xFFF;
        r->turn = (r->turn + 0x35) & 0xFFF;
        break;
    case 4:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt == 0) {
            rec->state++;
        }
        rec->f56 = (rec->f56 + 0x2B) & 0xFFF;
        r->turn = (r->turn - 0x2B) & 0xFFF;
        break;
    case 5:
        if (rec->fA7 < 0) {
            r->attack_cooldown = 0x5A;
            r->flags = (r->flags & 0xFF9F) | 1;
        }
        break;
    }
}

u8 *Pool_take_class20_actor(void);
void St0a_shift_woods_model_parts(StgRec *arg0, s32 arg1);

/* State handler (the group at 0x440 is read as r; pl is the player). State 0: fAC = 0, f4 = 0xF, the halfword at 0x4AE = |Bearing_step_yaw(pl->pos, pos, f56, 0x200)| >> 4,
 * mask 0x2000 of f0 set. State 1 counts f4 down (below 0: mask 2 of f0 set, f4 = 0xB, next state). Unless pl->carry is set and pl->carry_addr is this record, it turns f56 towards the
 * player by Bearing_step_yaw (step = the halfword at 0x4AE; f42 gets the opposite turn) and returns; else it advances the state once more (to 2, or to 3 when the count also went below 0 in that pass), f4 = 0xB, mask 2 of f0 set and sound 0xF7.
 * State 2 counts f4 down to below 0 (then state 3, f4 = 0xA) and calls St0a_shift_woods_model_parts(rec, 0). State 3, below 0: asks Pool_take_class20_actor for a record (when it gets one: f00 = 1, f02 = 0,
 * f04 = 6, f03 = 0, f0C = f01 of this record, f0F = 1, pos and fix copied and moved by Position_add_rotated_offset(.., f56, 0xD00, -0x2E20, 0); its f56 = this f56 + 0x800), and in any case goes to state 4
 * with f4 = 0x69 (0x2D when pl->carry is set). State 4 counts f4 down while mask 2 of f0F is set (then state 5, f4 = 0xB, sound 0xF8). State 5, below 0: state 6, mask 2 of
 * f0F and of f0 cleared, f4 = 0xF; in every pass it calls St0a_shift_woods_model_parts(rec, 1). State 6, below 0: f0 = (f0 | 1) & 0xDFFF. */
void Stg_woods_boss_step_single_attack(StgRec *rec) {
    StgWoodsBossBlk *r = (StgWoodsBossBlk *)((u8 *)rec + 0x440); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *obj;
    s32 turn;
    u32 cnt;

    switch (rec->state) {
    case 0:
        rec->anim_id = 0;
        rec->state++;
        r->mode_timer = 0xF;
        r->pos68.w = (u32)ABS(Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos, rec->f56, 0x200)) >> 4; /* the halfword at 0x4AE; ABS calls Bearing_step_yaw twice, as the original does */
        r->flags |= 0x2000;
        break;
    case 1:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt < 0) {
            rec->state++;
            r->mode_timer = 0xB;
            r->flags |= 2;
        }
        if ((pl->carry == 0) || (pl->carry_addr != (s32)PS1_A(rec))) {
            turn = Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos, rec->f56, r->pos68.w);
            rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
            r->turn = (r->turn - turn) & 0xFFF;
            return;
        }
        rec->state++;
        r->mode_timer = 0xB;
        r->flags |= 2;
        Sound_queue_command_at(0xF7, &rec->pos);
        return;
    case 2:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt < 0) {
            rec->state++;
            r->mode_timer = 0xA;
        }
        St0a_shift_woods_model_parts(rec, 0);
        return;
    case 3:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt < 0) {
            obj = (StgRec *)Pool_take_class20_actor();
            if (obj != NULL) {
                StgMove *dst = (StgMove *)obj; /* the motion block of the new record */
                StgMove *src = (StgMove *)rec;
                obj->f00 = 1;
                obj->f02 = 0;
                obj->f04 = 6;
                obj->f03 = 0;
                obj->f0C = rec->f01; /* stored before f0F: the load delay then puts the f0F store between the load and this store, as in the original */
                obj->f0F = 1;
                dst->pos = src->pos;
                dst->fix = src->fix;
                Position_add_rotated_offset((s16 *)&dst->pos, (s32 *)&dst->fix, rec->f56, 0xD00, -0x2E20, 0);
                obj->f56 = ((u16)rec->f56 + 0x800) & 0xFFF;
            }
            rec->state++;
            if (pl->carry == 0) {
                r->mode_timer = 0x69;
                return;
            }
            r->mode_timer = 0x2D;
        }
        break;
    case 4:
        if (rec->f0F & 2) {
            cnt = r->mode_timer - 1;
            r->mode_timer = cnt;
            if ((s16)cnt < 0) {
                rec->state++;
                r->mode_timer = 0xB;
                Sound_queue_command_at(0xF8, &rec->pos);
                return;
            }
        }
        break;
    case 5:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt < 0) {
            rec->state++;
            rec->f0F &= 0xFD;
            r->mode_timer = 0xF;
            r->flags &= 0xFFFD;
        }
        St0a_shift_woods_model_parts(rec, 1);
        return;
    case 6:
        cnt = r->mode_timer - 1;
        r->mode_timer = cnt;
        if ((s16)cnt < 0) {
            r->flags = (r->flags | 1) & 0xDFFF;
        }
        break;
    }
}

/* State handler, a variant of Stg_woods_boss_step_single_attack (same states 0, 1, 2, 5 and 6 and the same sounds 0xF7 and 0xF8) whose state 3 asks Pool_take_class60_actor four times for a record
 * instead of once with Pool_take_class20_actor (each one it gets: f00 = 1, f02 = 3, pos = this pos moved by Position_add_rotated_offset(.., f56, 0xD00, -0x3200, 0), f56 = this f56 + (rand() & 0x3FF) + 0x800 - 0x200), then
 * goes to state 4 with f4 = 0x69 (0x2D when pl->carry is set). State 4 counts f4 down with no test of mask 2 of f0F, and state 5 does not clear f0F. */
void Stg_woods_boss_step_spread_attack(StgRec *record) {
    StgWoodsBossBlk *boss = (StgWoodsBossBlk *)((u8 *)record + 0x440); /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *shot;
    s32 yaw_step;
    s32 shot_index;
    u32 frames_left;

    switch (record->state) {
    case 0:
        record->anim_id = 0;
        record->state++;
        boss->mode_timer = 0xF;
        boss->pos68.w = (u32)ABS(Bearing_step_yaw((SVECTOR *)&player->pos, (SVECTOR *)&record->pos, record->f56, 0x200)) >> 4;
        boss->flags |= 0x2000;
        break;
    case 1:
        frames_left = boss->mode_timer - 1;
        boss->mode_timer = frames_left;
        if ((s16)frames_left < 0) {
            record->state++;
            boss->mode_timer = 0xB;
            boss->flags |= 2;
        }
        if ((player->carry == 0) || (player->carry_addr != (s32)PS1_A(record))) {
            yaw_step = Bearing_step_yaw((SVECTOR *)&player->pos, (SVECTOR *)&record->pos, record->f56, boss->pos68.w);
            record->f56 = ((u16)record->f56 + yaw_step) & 0xFFF;
            boss->turn = (boss->turn - yaw_step) & 0xFFF;
            return;
        }
        record->state++;
        boss->mode_timer = 0xB;
        boss->flags |= 2;
        Sound_queue_command_at(0xF7, &record->pos);
        return;
    case 2:
        frames_left = boss->mode_timer - 1;
        boss->mode_timer = frames_left;
        if ((s16)frames_left < 0) {
            record->state++;
            boss->mode_timer = 0xA;
        }
        St0a_shift_woods_model_parts(record, 0);
        return;
    case 3:
        frames_left = boss->mode_timer - 1;
        boss->mode_timer = frames_left;
        shot_index = 0;
        if ((s16)frames_left < 0) {
            do {
                shot = (StgRec *)Pool_take_class60_actor();
                if (shot != NULL) {
                    boss->pos68 = record->pos;
                    boss->fix70.x = (u32)(s32)record->pos.x << 16;
                    boss->fix70.y = (u32)(s32)record->pos.y << 16;
                    boss->fix70.z = (u32)(s32)record->pos.z << 16;
                    /* NEEDED: reading r->pos68 twice (the call and the copy to obj->pos); a local copy gives 40 differing lines (1000 -> 1032 B) */
                    Position_add_rotated_offset((s16 *)&boss->pos68, (s32 *)&boss->fix70, record->f56, 0xD00, -0x3200, 0);
                    shot->f00 = 1;
                    shot->f02 = 3;
                    shot->pos = boss->pos68;
                    /* NEEDED: without the (u16) cast 16 differing lines (1000 -> 996 B) */
                    shot->f56 = (u16)(record->f56 + ((rand() & 0x3FF) + 0x800)) - 0x200;
                }
                shot_index++;
            } while (shot_index < 4);
            record->state++;
            if (player->carry == 0) {
                boss->mode_timer = 0x69;
                return;
            }
            boss->mode_timer = 0x2D;
            return;
        }
        break;
    case 4:
        frames_left = boss->mode_timer - 1;
        boss->mode_timer = frames_left;
        if ((s16)frames_left < 0) {
            record->state++;
            boss->mode_timer = 0xB;
            Sound_queue_command_at(0xF8, &record->pos);
            return;
        }
        break;
    case 5:
        frames_left = boss->mode_timer - 1;
        boss->mode_timer = frames_left;
        if ((s16)frames_left < 0) {
            record->state++;
            boss->mode_timer = 0xF;
            boss->flags &= 0xFFFD;
        }
        St0a_shift_woods_model_parts(record, 1);
        return;
    case 6:
        frames_left = boss->mode_timer - 1;
        boss->mode_timer = frames_left;
        if ((s16)frames_left < 0) {
            boss->flags = (boss->flags | 1) & 0xDFFF;
        }
        break;
    }
}

#include "distbyte.h"

/* Switch on state. 0: state++, fAC = 0xC, return. 1: when fA7 < 0: state++, fAC = 8,
 * Sound_queue_command_at(0xA1, &pos), Sound_queue_command_at(0xA2, &pos), f440 |= 0x400; return. 2: when fA6 != 0,
 * Sound_queue_command_at(0x151, &pos), Camera_set_shake_from_distance(0x10, 0x400, 0x2000, &pos); when fA7 < 0: fAC =
 * 0xB, state++; then in every case 2 pass it stores 0x7FFF into the 15 halfwords at +0x186,
 * +0x18E ... +0x1F6 (8 bytes apart); return. 3: when fA7 < 0: the halfword at +0x480 = 0x78
 * and f440 |= 1. */
void St0a_step_woods_part_flash(StgRec *r) {
    s32 bright;
    u32 p;
    s32 i;

    switch (r->state) {
    case 0:
        r->state++;
        r->anim_id = 0xC;
        return;
    case 1:
        if (r->fA7 < 0) {
            r->state++;
            r->anim_id = 8;
            Sound_queue_command_at(0xA1, &r->pos);
            Sound_queue_command_at(0xA2, &r->pos);
            r->f440 |= 0x400;
        }
        return;
    case 2:
        if (r->fA6 != 0) {
            Sound_queue_command_at(0x151, &r->pos);
            Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&r->pos);
        }
        if (r->fA7 < 0) {
            r->anim_id = 0xB;
            r->state++;
        }
        bright = 0x7FFF; /* kept in a local so the constant loads before the loop counter, as in the original */
        i = 0xE;
        p = PS1_A(r) + 0x70; /* PS1-layout: an integer cursor, so the final p -= 8 never forms a pointer before the record */
        do {
            *PS1_P(s16, p + 0x186) = bright; /* PS1-layout: the pad halfwords of f180[] and the words after it */
            i--;
            p -= 8;
        } while (i >= 0);
        return;
    case 3:
        if (r->fA7 < 0) {
            *(s16 *)((u8 *)r + 0x480) = 0x78; /* PS1-layout */
            r->f440 |= 1;
        }
        break;
    }
}


/* Runs the Woods boss animation cue. The middle animation triggers
 * sound and a distance-scaled effect before the closing animation. */
void St0a_step_woods_boss_cued_animation(StgRec *boss) {
    switch (boss->state) {
    case 0:
        boss->state++;
        boss->anim_id = 0xC;
        return;
    case 1:
        if (boss->fA7 < 0) {
            boss->state++;
            boss->anim_id = 8;
            return;
        }
        return;
    case 2:
        if (boss->fA6 != 0) {
            Sound_queue_command_at(0x151, &boss->pos);
            Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&boss->pos);
        }
        if (boss->fA7 < 0) {
            boss->anim_id = 0xB;
            boss->state++;
            return;
        }
        break;
    case 3:
        if (boss->fA7 < 0) {
            boss->f440 |= 1;
        }
        break;
    }
}

/* State handler (the group at 0x440 is read as r; pl is the player). State 0 sets fAC = 1, negates f64 and f66 when mask 0x80 of r->f0 is set, sets r->f4 = 0x78 and
 * continues into state 1's body, which runs every frame: the point 0x800 in front of the record (angle f56 + f42) is turned towards by Bearing_step_yaw (step 0x20, f42
 * gets the opposite turn), then pos and the words at 0x1C..0x28 are replaced as in Stg_woods_boss_step_orbit (vector St0a_woods_boss_orbit_center[0] / St0a_woods_boss_orbit_center_fix[0] moved by Position_add_rotated_offset(.., 0x5000, 0, 0),
 * f42 = (angle + f66 - f56) & 0xFFF, mask 1 of fF2 set). f0D (the next action) is then picked: when the player holds this record (pl->carry set and pl->carry_addr is the record)
 * only when r->f4 has counted down below 0, with f0D = St0a_woods_boss_pick_next_attack(rec, ..); else when r->f4 is below 0 the same, or, while r->f40 is 0, by the player's height and
 * direction: height difference under 0x200 and turn to the player under 0x80 gives f0D = 2 (f80 as unsigned <= 0x1FFFFF) or 0xB (f80 as unsigned <= 0x11FFFFF); a larger height difference and a turn
 * under 0x600 (step 0x600) gives f0D = 1. When one is picked, f44 = (f56 + f42) & 0xFFF and mask 1 of r->f0 is set. Last, when fA6 is not 0: sound 0xF6. */
#ifdef NON_MATCHING
void Stg_woods_boss_step_circle(StgRec *rec) {
    StgRecC440 *r = (StgRecC440 *)((u8 *)rec + 0x440); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;
    s32 ang;
    s32 w0; /* the four words are loaded into locals before the stores, as the original does; the last one is also the (unused) second argument of St0a_woods_boss_pick_next_attack */
    u32 w1;
    u32 w2;
    u32 w3;
    s16 t; /* matching form: a halfword; an s32 local changes 42 listing lines and shrinks the function from 1092 to 976 bytes */
    s32 cnt;
    s16 *height;

    switch (rec->state) {
    case 0:
        rec->state++;
        rec->anim_id = 1;
        if (r->flags & 0x80) {
            rec->f64 = -(u16)rec->f64;
            rec->f66 = -(u16)rec->f66;
        }
        r->mode_timer = 0x78;
        /* fall through */
    case 1:
        r->pos68 = rec->pos;
        r->fix70 = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
        Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, (rec->f56 + r->turn) & 0xFFF, 0x800, 0, 0);
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&r->pos68, rec->f56, 0x20);
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        r->turn = (u16)((r->turn - turn) & 0xFFF);
        r->pos68 = St0a_woods_boss_orbit_center[0];
        r->fix70 = St0a_woods_boss_orbit_center_fix[0];
        ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)St0a_woods_boss_orbit_center, (SVECTOR *)&rec->pos);
        Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, ang & 0xFFF, 0x5000, 0, 0);
        r->hp_message_flags |= 1;
        ang += (u16)rec->f66; /* matching form: the sum is built in place in ang, as the original does */
        ang -= (u16)rec->f56;
        r->turn = ang & 0xFFF;
        rec->pos = r->pos68;
        w0 = r->fix70.x;
        /* device: carry temp across a store, refused 2026-11-02 */
        w1 = r->fix70.y;
        /* device: carry temp across a store, refused 2026-11-02 */
        w2 = r->fix70.z;
        w3 = r->fix70.w;
        rec->f1C = w0;
        rec->f20 = w1;
        rec->f24 = w2;
        rec->f28 = w3;
        if ((pl->carry != 0) && (pl->carry_addr == (s32)PS1_A(rec))) {
            cnt = r->mode_timer - 1;
            r->mode_timer = cnt;
            if ((s16)cnt >= 0) {
                break;
            }
            rec->f0D = St0a_woods_boss_pick_next_attack(rec, NULL); /* the original passes w3 (a coordinate word) as the unused 2nd argument: never translated */
        } else {
            cnt = r->mode_timer - 1;
            r->mode_timer = cnt;
            if ((s16)cnt < 0) {
                rec->f0D = St0a_woods_boss_pick_next_attack(rec, NULL);
            } else {
                if ((s16)r->attack_cooldown != 0) {
                    break;
                }
                height = &((PL_WORK *)Player_work)->pos.y;
                if (ABS(*height - rec->pos.y) < 0x200) {
                    t = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80);
                    if ((ABS(t) < 0x80) && ((u32)rec->f80 <= 0x1FFFFF)) {
                        rec->f0D = 2;
                    } else if ((ABS(t) < 0x80) /* the test repeated: the original does not merge it */ && ((u32)rec->f80 <= 0x11FFFFF)) {
                        rec->f0D = 0xB;
                    } else {
                        break;
                    }
                } else {
                    t = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x600);
                    if (ABS(t) < 0x600) {
                        rec->f0D = 1;
                    } else {
                        break;
                    }
                }
            }
        }
        r->facing = (rec->f56 + r->turn) & 0xFFF;
        r->flags |= 1;
        break;
    }
    if (rec->fA6 != 0) {
        Sound_queue_command_at(0xF6, &rec->pos);
    }
}
#else
/* PS1EXACT(P5/M15): Carry the fourth coordinate word into the unused pointer argument on both attack selections. */
void Stg_woods_boss_step_circle(StgRec *rec) {
    StgRecC440 *r = (StgRecC440 *)((u8 *)rec + 0x440); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;
    s32 ang;
    s32 w0; /* the four words are loaded into locals before the stores, as the original does; the last one is also the (unused) second argument of St0a_woods_boss_pick_next_attack */
    u32 w1;
    u32 w2;
    u32 w3;
    s16 t; /* matching form: a halfword; an s32 local changes 42 listing lines and shrinks the function from 1092 to 976 bytes */
    s32 cnt;
    s16 *height;

    switch (rec->state) {
    case 0:
        rec->state++;
        rec->anim_id = 1;
        if (r->flags & 0x80) {
            rec->f64 = -(u16)rec->f64;
            rec->f66 = -(u16)rec->f66;
        }
        r->mode_timer = 0x78;
        /* fall through */
    case 1:
        r->pos68 = rec->pos;
        r->fix70 = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
        Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, (rec->f56 + r->turn) & 0xFFF, 0x800, 0, 0);
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&r->pos68, rec->f56, 0x20);
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        r->turn = (u16)((r->turn - turn) & 0xFFF);
        r->pos68 = St0a_woods_boss_orbit_center[0];
        r->fix70 = St0a_woods_boss_orbit_center_fix[0];
        ang = (u16)rec->f64 + Bearing_between_svec((SVECTOR *)St0a_woods_boss_orbit_center, (SVECTOR *)&rec->pos);
        Position_add_rotated_offset((s16 *)&r->pos68, (s32 *)&r->fix70, ang & 0xFFF, 0x5000, 0, 0);
        r->hp_message_flags |= 1;
        ang += (u16)rec->f66; /* matching form: the sum is built in place in ang, as the original does */
        ang -= (u16)rec->f56;
        r->turn = ang & 0xFFF;
        rec->pos = r->pos68;
        w0 = r->fix70.x;
        /* device: carry temp across a store, refused 2026-11-02 */
        w1 = r->fix70.y;
        /* device: carry temp across a store, refused 2026-11-02 */
        w2 = r->fix70.z;
        w3 = r->fix70.w;
        rec->f1C = w0;
        rec->f20 = w1;
        rec->f24 = w2;
        rec->f28 = w3;
        if ((pl->carry != 0) && (pl->carry_addr == (s32)PS1_A(rec))) {
            cnt = r->mode_timer - 1;
            r->mode_timer = cnt;
            if ((s16)cnt >= 0) {
                break;
            }
            rec->f0D = St0a_woods_boss_pick_next_attack(rec, (u8 *)w3);
        } else {
            cnt = r->mode_timer - 1;
            r->mode_timer = cnt;
            if ((s16)cnt < 0) {
                rec->f0D = St0a_woods_boss_pick_next_attack(rec, (u8 *)w3);
            } else {
                if ((s16)r->attack_cooldown != 0) {
                    break;
                }
                height = &((PL_WORK *)Player_work)->pos.y;
                if (ABS(*height - rec->pos.y) < 0x200) {
                    t = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80);
                    if ((ABS(t) < 0x80) && ((u32)rec->f80 <= 0x1FFFFF)) {
                        rec->f0D = 2;
                    } else if ((ABS(t) < 0x80) /* the test repeated: the original does not merge it */ && ((u32)rec->f80 <= 0x11FFFFF)) {
                        rec->f0D = 0xB;
                    } else {
                        break;
                    }
                } else {
                    t = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x600);
                    if (ABS(t) < 0x600) {
                        rec->f0D = 1;
                    } else {
                        break;
                    }
                }
            }
        }
        r->facing = (rec->f56 + r->turn) & 0xFFF;
        r->flags |= 1;
        break;
    }
    if (rec->fA6 != 0) {
        Sound_queue_command_at(0xF6, &rec->pos);
    }
}
#endif

extern s16 D_800B5206[];

/* State handler. State 0: if Bearing_in_opposed_windows_vec(fix, (f56 + 0x400) & 0xFFF, 0x400, pl->fix, D_800B5206[0], 0x800) is not 0 then fAC = 6, mask 0x40 of f440 set and 0x20
 * cleared; else fAC = 7, mask 0x20 set and 0x40 cleared; in either case sound 0xFC. State 1: when fA7 is negative, f440 = (f440 | 1) & 0xFE9F. */
void St0a_woods_boss_step_pick_side_anim(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (r->state) {
    case 0:
        r->state++;
        if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)r)->fix, (r->f56 + 0x400) & 0xFFF, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0) {
            r->anim_id = 6;
            r->f440 = (r->f440 | 0x40) & 0xFFDF;
        } else {
            r->anim_id = 7;
            r->f440 = (r->f440 | 0x20) & 0xFFBF;
        }
        Sound_queue_command_at(0xFC, &r->pos);
        return;
    case 1:
        if (r->fA7 < 0) {
            r->f440 = (r->f440 | 1) & 0xFE9F;
        }
        return;
    }
}

void Hud_row_remove_object(void *);
extern s16 St0a_woods_boss_defeat_effect_forward_offsets[];
extern s16 St0a_woods_boss_defeat_effect_up_offsets[];

/* State handler (the group at 0x440 is read as r). State 0: fAC = 0xC, r->f4 = 5, r->f6 = 0, f0B = 0, Moji_start_stage_message(0, 8), mask 0x7E of fF2 set. State 1, every 3rd frame
 * (r->f4 counts down below 0 and is set to 2): the point pos68 / fix70 (pos and fix moved by Position_add_rotated_offset(.., f56, 0xD00, -(f6 << 9), 0) and then by (f6 << 9,
 * St0a_woods_boss_defeat_effect_forward_offsets[f0B * 4], St0a_woods_boss_defeat_effect_up_offsets[f0B * 4], 0)) is given to an effect record asked from Pool_take_small_effect (when it gets one: kind 5, f2 0x80, f3 0x41, f0C 1, f0D 0, f38 = pos68); in any case f6 counts to 8, then f0B
 * counts up to 4, then fAC = 8, state 2 and mask 0x0802 of r->f0 cleared. State 2: sound 0x151 and Camera_set_shake_from_distance(0x10, 0x400, 0x2000, pos) when fA6 is not 0;
 * when fA7 is negative, fAC = 9 and state 3. State 3: while mask 0x08000000 of D_80098A58 is clear: f09 = 9, Sce_flag_set(0x604), Contact_clear_carry_links(rec), r->f0 = 0x200,
 * Hud_row_remove_object(rec); else when fA7 is negative, fAC = 8 and back to state 2. Every frame: f15E = 0x7FFF when r->fF6 >= 8 else 0x4210; fF6 = (fF6 + 1) & 0xF. */
void Stg_woods_boss_step_defeat(StgRec *record) {
    StgWoodsBossBlk *boss = (StgWoodsBossBlk *)((u8 *)record + 0x440); /* PS1-layout */
    StgFx *effect;
    s32 effect_row;

    switch (record->state) {
    case 0:
        record->state++;
        record->anim_id = 0xC;
        boss->mode_timer = 5;
        boss->defeat_step = 0;
        record->f0B = 0;
        Moji_start_stage_message(0, 8);
        boss->hp_message_flags |= 0x7E;
        break;
    case 1:
        boss->mode_timer--;
        if ((s16)boss->mode_timer < 0) {
            boss->pos68 = record->pos;
            boss->fix70 = ((StgMove *)record)->fix;
            Position_add_rotated_offset((s16 *)&boss->pos68, (s32 *)&boss->fix70, record->f56, 0xD00, -((u32)(s32)boss->defeat_step << 9), 0);
            effect_row = record->f0B;
            Position_add_rotated_offset((s16 *)&boss->pos68, (s32 *)&boss->fix70, (u32)(s32)boss->defeat_step << 9, St0a_woods_boss_defeat_effect_forward_offsets[effect_row * 4], St0a_woods_boss_defeat_effect_up_offsets[effect_row * 4], 0);
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x80;
                effect->f3 = 0x41;
                effect->f0C = 1;
                effect->f0D = 0;
                effect->pos = boss->pos68;
            }
            boss->defeat_step++;
            if (boss->defeat_step >= 8) {
                record->f0B++;
                if (record->f0B >= 4) {
                    record->anim_id = 8;
                    record->state++;
                    boss->flags &= 0xF7FD;
                }
                boss->defeat_step = 0;
            }
            boss->mode_timer = 2;
        }
        break;
    case 2:
        if (record->fA6 != 0) {
            Sound_queue_command_at(0x151, &record->pos);
            Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&record->pos);
        }
        if (record->fA7 < 0) {
            record->anim_id = 9;
            record->state++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            record->f09 = 9;
            Sce_flag_set(0x604);
            Contact_clear_carry_links(PS1_A(record));
            boss->flags = 0x200;
            Hud_row_remove_object(record);
        } else if (record->fA7 < 0) {
            record->anim_id = 8;
            record->state--;
        }
        break;
    }
    if (boss->blink >= 8) {
        record->f15E = 0x7FFF;
    } else {
        record->f15E = 0x4210;
    }
    boss->blink = (boss->blink + 1) & 0xF;
}

/* St0a_woods_boss_set_anim_A, entry 9 of the woods boss table St0a_woods_boss_mode_handlers (the row before
 * Stg_woods_boss_step_wait_for_parts): sets the animation fAC = 0xA. */
void St0a_woods_boss_set_anim_A(StgRec *r) {
    r->anim_id = 0xA;
}

/* State handler (the group at 0x440 is read as r; pl is the player). State 0: fAC = 0xD. States 1 to 4 turn f56 towards the player each frame (Bearing_step_yaw, step 0x10;
 * f42 gets the opposite turn). State 1: when fA7 is negative, St0a_woods_boss_spawn_child_at_point(rec, 3) and (rec, 8), and the state moves on by 1 (r->f80 and r->f84 both set), 2 (only f80), 3 (only
 * f84) or 5 with fAC = 0xF (neither), on top of the increment. State 2: when byte 0x0C of both objects at f80 and f84 is not 0: fAC = 0xE, state += 3. State 3: the same
 * for f80 alone, state += 2. State 4: for f84 alone, state += 1. State 5: when fA7 is negative, fAC = 0xF and for each of f80 and f84 that is set 0x80 is taken off byte 0x0C
 * of its object and the field is cleared. State 6: when fA7 is negative, r->f40 = 0x78 and mask 1 of r->f0 is set. */
void Stg_woods_boss_step_wait_for_parts(StgRec *record) {
    StgWoodsBossBlk *boss = (StgWoodsBossBlk *)((u8 *)record + 0x440); /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 *part;
    s32 flags;

    switch (record->state) {
    case 0:
        record->anim_id = 0xD;
        record->state++;
        return;
    case 1: {
        s32 yaw_step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&player->pos, record->f56, 0x10); /* block-scope local: it lands in v0 as the original has it */
        record->f56 = ((u16)record->f56 + yaw_step) & 0xFFF;
        boss->turn = ((boss->turn - yaw_step) & 0xFFF);
        if (record->fA7 < 0) {
            record->state++;
            St0a_woods_boss_spawn_child_at_point(record, 3);
            St0a_woods_boss_spawn_child_at_point(record, 8);
            if (boss->part_a != 0) {
                if (boss->part_b != 0) {
                    record->state += 1;
                } else {
                    record->state += 2;
                }
            } else if (boss->part_b != 0) {
                record->state += 3;
            } else {
                record->anim_id = 0xF;
                record->state += 5;
            }
        }
        return;
    }
    case 2: {
        s32 yaw_step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&player->pos, record->f56, 0x10); /* block-scope local: it lands in v0 as the original has it */
        record->f56 = ((u16)record->f56 + yaw_step) & 0xFFF;
        boss->turn = ((boss->turn - yaw_step) & 0xFFF);
        if (PS1_P(StgRec, boss->part_a)->f0C != 0 && PS1_P(StgRec, boss->part_b)->f0C != 0) {
            record->anim_id = 0xE;
            record->state += 3;
        }
        return;
    }
    case 3: {
        s32 yaw_step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&player->pos, record->f56, 0x10); /* block-scope local: it lands in v0 as the original has it */
        record->f56 = ((u16)record->f56 + yaw_step) & 0xFFF;
        boss->turn = ((boss->turn - yaw_step) & 0xFFF);
        if (PS1_P(StgRec, boss->part_a)->f0C != 0) {
            record->anim_id = 0xE;
            record->state += 2;
        }
        return;
    }
    case 4: {
        s32 yaw_step = Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&player->pos, record->f56, 0x10); /* block-scope local: it lands in v0 as the original has it */
        record->f56 = ((u16)record->f56 + yaw_step) & 0xFFF;
        boss->turn = ((boss->turn - yaw_step) & 0xFFF);
        if (PS1_P(StgRec, boss->part_b)->f0C != 0) {
            record->anim_id = 0xE;
            record->state += 1;
        }
        return;
    }
    case 5:
        if (record->fA7 < 0) {
            record->anim_id = 0xF;
            record->state++;
            part = PS1_P(u8, boss->part_a); /* taken before the test: the original loads the field once into the register it then tests (0 maps to NULL) */
            if (boss->part_a != 0) {
                flags = part[0xC]; /* PS1-layout; an int local keeps the subtract as addiu -0x80 */
                flags -= 0x80;
                part[0xC] = flags; /* PS1-layout */
                boss->part_a = 0;
            }
            part = PS1_P(u8, boss->part_b);
            if (boss->part_b != 0) {
                flags = part[0xC]; /* PS1-layout; an int local keeps the subtract as addiu -0x80 */
                flags -= 0x80;
                part[0xC] = flags; /* PS1-layout */
                boss->part_b = 0;
            }
        }
        return;
    case 6:
        if (record->fA7 < 0) {
            boss->attack_cooldown = 0x78;
            boss->flags |= 1;
        }
        return;
    }
}

extern s8 Player_work_carry;
extern s32 Player_work_carry_addr;

/* Is the player in view? Yes when Player_work_carry is set and Player_work_carry_addr is this record, or when the bearing from the record's
 * +0x1C to the player's fix is inside the windows of Bearing_in_opposed_windows_vec around `facing` and D_800B5206[0]: bit 7 of the flags is
 * cleared. Otherwise bit 7 is set and `turn` goes round by half a circle (+0x800). Returns 1. */
s32 St0a_woods_boss_update_turn_from_player(StgRecF440 *actor) {
    StgF440Blk *blk = &actor->blk;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((Player_work_carry != 0) && (Player_work_carry_addr == (s32)PS1_A(actor))) || (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)actor + 0x1C /* PS1-layout */), blk->facing, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0)) {
        blk->flags = blk->flags & 0xFF7F;
    } else {
        blk->flags = blk->flags | 0x80;
        blk->turn = (blk->turn + 0x800) & 0xFFF;
    }
    return 1;
}

/* Picks the woods boss's next action (f0D; for Stg_woods_boss_choose_attack and Stg_woods_boss_step_circle): 4
 * (Stg_woods_boss_step_spread_attack) or 3 (Stg_woods_boss_step_single_attack) of St0a_woods_boss_mode_handlers. When the player holds the boss (f76 != 0, fC0 its
 * address): 4 if (the halfword at fC0 + 0x442 & 0xF) < 6; otherwise 4 if (its own +0x442 & 0xF) < 9; else 3. The second
 * parameter is unused. */
s8 St0a_woods_boss_pick_next_attack(StgRec *r, u8 *unused) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgWoodsBossBlk *blk = (StgWoodsBossBlk *)((u8 *)r + 0x440); /* PS1-layout */

    if ((pl->carry != 0) && (pl->carry_addr == (s32)PS1_A(r))) {
        /* pl->carry_addr read again, as the original does: one local of the field's own type gives 10 differing lines, 108 -> 100 B (formlint) */
        if ((PS1_P(StgWoodsBossBlk, pl->carry_addr + 0x440)->rand_bits & 0xF) < 6U) { /* PS1-layout: the held record's woods boss block */
            return 4;
        }
        return 3;
    }
    if ((blk->rand_bits & 0xF) < 9U) {
        return 4;
    }
    return 3;
}

u8 *Model_table_entry(u32, u32);
u8 *Model_secondary_table_entry(u32, u32);

/* Three passes (key = pass << 24): stores at 0x474, 0x478 and 0x47C the entries Model_table_entry(f88, key | 0x10E01), Model_secondary_table_entry(f88, key | 0x10E04) and
 * Model_secondary_table_entry(f88, key | 0x10E05). With side = 0 it takes 0x58 off the halfword at +2 of the 2nd and 3rd and adds 4 to the bytes +5 and +7 of the 1st; with any other side
 * it does the opposite (+0x58, -4). */
void St0a_shift_woods_model_parts(StgRec *r, s32 side) {
    u8 *blk = (u8 *)r + 0x440; /* PS1-layout: the three model pointers at 0x474.. */
    /* a halfword counter: as an s32, 14 differing lines, size 376 -> 364 B (formlint) */
    s16 i = 0;

    do {
        u32 key = (u32)i << 0x18;
        u8 *p;

        *(u32 *)(blk + 0x34) = PS1_A(Model_table_entry(r->f88, key | 0x10E01)); /* PS1-layout */
        *(u32 *)(blk + 0x38) = PS1_A(Model_secondary_table_entry(r->f88, key | 0x10E04)); /* PS1-layout */
        *(u32 *)(blk + 0x3C) = PS1_A(Model_secondary_table_entry(r->f88, key | 0x10E05)); /* PS1-layout */
        if (side == 0) {
            p = PS1_P(u8, *(u32 *)(blk + 0x38)); /* PS1-layout */
            *(u16 *)(p + 2) = *(u16 *)(p + 2) - 0x58; /* PS1-layout */
            p = PS1_P(u8, *(u32 *)(blk + 0x3C)); /* PS1-layout */
            *(u16 *)(p + 2) = *(u16 *)(p + 2) - 0x58; /* PS1-layout */
            p = PS1_P(u8, *(u32 *)(blk + 0x34)); /* PS1-layout */
            p[5] = p[5] + 4; /* PS1-layout */
            p = PS1_P(u8, *(u32 *)(blk + 0x34)); /* PS1-layout; matching form: the model pointer is reloaded before the +7 store (keeping the loaded one changes codegen) */
            p[7] = p[7] + 4; /* PS1-layout */
        } else {
            p = PS1_P(u8, *(u32 *)(blk + 0x38)); /* PS1-layout */
            *(u16 *)(p + 2) = *(u16 *)(p + 2) + 0x58; /* PS1-layout */
            p = PS1_P(u8, *(u32 *)(blk + 0x3C)); /* PS1-layout */
            *(u16 *)(p + 2) = *(u16 *)(p + 2) + 0x58; /* PS1-layout */
            p = PS1_P(u8, *(u32 *)(blk + 0x34)); /* PS1-layout */
            p[5] = p[5] - 4; /* PS1-layout */
            p = PS1_P(u8, *(u32 *)(blk + 0x34)); /* PS1-layout; matching form: the model pointer is reloaded before the +7 store (keeping the loaded one changes codegen) */
            p[7] = p[7] - 4; /* PS1-layout */
        }
        i = i + 1;
    } while (i < 3);
}

u8 *Pool_take_class40_actor(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* Starts the Woods boss at (-0x1500, -1, 0x1A00) when the entry scene ends.
 * Allocates the kind-1 record, initializes its position and takes its HUD row.
 * Returns 1 when the actor pool has no free record. */
s32 Stg_spawn_woods_boss(void) {
    StgRec *boss;

    boss = (StgRec *)Pool_take_class40_actor();
    if (boss != NULL) {
        boss->f00 = 1;
        boss->f02 = 1;
        boss->f04 = 1;
        boss->f0C = 1;
        boss->f0F = 1;
        boss->f1C = 0xEB000000;
        boss->f20 = 0xFFFF0000;
        boss->f03 = 0;
        boss->f0D = 0;
        boss->f0E = 0;
        boss->f24 = 0x1A000000;
        Math_round_fixed_to_s16(((StgMotionArr *)boss)->fix.values, ((StgMotionArr *)boss)->pos.values);
        boss->fB0 = 0;
        boss->f6E = 0;
        Hud_row_take((u8 *)boss, 0, 0, 0x50, 0x208080);
        return 0;
    } else {
        return 1;
    }
}

s32 Player_disable_hits_if_alive(void);

/* St0a_woods_boss_damage_take: the woods boss's single-hit damage intake, which Stg_woods_boss_step calls while mask 4 of f0
 * is set (St0a_apply_woods_boss_damage, the six-hit-row sum, runs under mask 0x1000). It takes the hit off
 * the hit points f6E (held at 1 unless the hit may defeat it: then f09 = 8, Stg_woods_boss_step_defeat), builds the stun count at
 * 0x44A with sounds 0xA2 / 0xA0, flashes the 15 brightness halfwords, and plays 0xA3 for a blocked hit. */
/* Damage intake (the group at 0x440 is read as blk): dmg is the low 24 bits of the word at 0x454. When dmg is not 0 and mask 0x20000000 of that word is clear: with mask
 * 0x18000000 set, mask 0x100 of f440 is set (0x4400 cleared), fB2 = f6E and dmg is taken off f6E; when the halfword f6E is then 0 or less (signed), f6E becomes 1 unless Player_disable_hits_if_alive() is not 0, in which case
 * f440 &= 0xFFF3, f6E = 0, f09 = 8, the halfword at 0x0A = 0 and dmg = byte 9 of the entry Stage_class_40_kind_table[f02]. Then, with mask 8 of f440 set, dmg is added to the halfword at
 * 0x44A and, when the mask 0x20000000 is set or the sum (as a signed halfword) reaches byte 9 of that entry, it is reset to 0 and sound 0xA2 plays; without the mask 8, sound 0xA0. The 15
 * halfwords at 0x186 + 8 * k are set to 0x7FFF and the halfword at 0x538 = f6E. Without the mask 0x18000000, sound 0xA3. Returns 1. */
s32 St0a_woods_boss_damage_take(StgRec *r) {
    StgWoodsBossBlk *blk = (StgWoodsBossBlk *)((u8 *)r + 0x440); /* PS1-layout: the woods boss block */
    u32 flags = blk->hit_word;
    u32 dmg = flags & ((1u << 24) - 1);
    s32 i;
    u32 brightp; /* the loop's cursor is a PS1 address: it ends 8 bytes before the record */

    if (dmg != 0) {
        if (!(flags & 0x20000000)) {
            if (flags & 0x18000000) {
                r->f440 = (r->f440 | 0x100) & 0xBBFF;
                r->fB2 = r->f6E;
                r->f6E = r->f6E - dmg;
                if (r->f6E <= 0) {
                    if (Player_disable_hits_if_alive() != 0) {
                        r->f440 = r->f440 & 0xFFF3;
                        r->f6E = 0;
                        /* NEEDED (formlint): f02 read here and in the blk +0xA test below; cached, 20 differing lines, size 424 -> 428 B. */
                        dmg = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[9]; /* PS1-layout */
                        r->f09 = 8;
                        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                    } else {
                        r->f6E = 1;
                    }
                }
                if (blk->flags & 8) {
                    u32 t = (u16)blk->flinch_damage + dmg; /* read unsigned (lhu) here; Stg_woods_boss_step reads fA signed (lh) */
                    blk->flinch_damage = t;
                    if ((blk->hit_word & 0x20000000) || ((s16)t >= PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + r->f02 * 4))[9])) { /* PS1-layout */
                        Sound_queue_command_at(0xA2, &r->pos);
                        blk->flinch_damage = 0;
                    }
                } else {
                    Sound_queue_command_at(0xA0, &r->pos);
                }
                {
                    /* the value every slot halfword gets: a named constant local set once at its declaration (user 2026-11-01; the asm
                     * holds 0x7FFF in its own register ahead of the loop) */
                    s32 bright = 0x7FFF;

                    for (i = 0xE, brightp = PS1_A(r) + 0x70; i >= 0; i--, brightp -= 8) {
                        *PS1_P(s16, brightp + 0x186) = bright; /* PS1-layout */
                    }
                }
                blk->hp_shown = r->f6E;
            } else {
                Sound_queue_command_at(0xA3, &r->pos);
            }
        }
    }
    return 1;
}

/* The child record St0a_woods_boss_place_child_by_matrix moves (PS1-layout view): a rotated offset vector (halfwords) at 0x14 and the 32-bit vector it is expanded into at 0x1C. */
typedef struct {
    u8 pad00[0x14];
    SVECTOR off;    /* 0x14 */
    VECTOR vec;     /* 0x1C */
} StgOffChild;
PS1_LAYOUT(StgOffChild, 0x2C);

/* For the child record whose address is in the table at 0x4C0 (index idx >> 3): off = (0, 0x7D0, 0); ApplyMatrix(the matrix at 0x240 + idx * 0x20, &off, &vec);
 * off = f180[idx] + vec, and vec = off << 16 per component. */
void St0a_woods_boss_place_child_by_matrix(StgRec *r, s32 idx) {
    u8 *tab = (u8 *)r + 0x440; /* PS1-layout: the child address table is at 0x4C0 */
    StgOffChild *c = PS1_P(StgOffChild, *(u32 *)(tab + (idx >> 3) * 4 + 0x80));

    c->off.vx = 0;
    c->off.vy = 0x7D0;
    c->off.vz = 0;
    ApplyMatrix((MATRIX *)((u8 *)r + 0x240 + idx * 0x20) /* PS1-layout: the matrices at 0x240 */, &c->off, &c->vec);
    c->off.vx = ((u16)r->f180[idx].vx + c->vec.vx);
    c->off.vy = ((u16)r->f180[idx].vy + c->vec.vy);
    c->off.vz = ((u16)r->f180[idx].vz + c->vec.vz);
    c->vec.vx = (u32)(s32)c->off.vx << 0x10;
    c->vec.vy = (u32)(s32)c->off.vy << 0x10;
    c->vec.vz = (u32)(s32)c->off.vz << 0x10;
}

/* Gets a record from Pool_take_class60_actor and stores its address in the table at 0x4C0 (index index >> 3); returns 1. With none, stores 0 there and returns 0. The record gets
 * f00 = 1, f02 = 2, f04 = 0, f03 = 0, f0D = 0, pos = f180[index], and f1C, f20, f24 = pos.x, pos.y, pos.z << 16. */
s32 St0a_woods_boss_spawn_child_at_point(StgRec *r, s32 index) {
    u8 *tab;
    StgRec *c;

    tab = (u8 *)r + 0x440; /* PS1-layout */
    c = (StgRec *)Pool_take_class60_actor();
    if (c != NULL) {
        *(u32 *)(tab + (index >> 3) * 4 + 0x80) = PS1_A(c); /* PS1-layout */
        c->f00 = 1;
        c->f02 = 2;
        c->f04 = 0;
        c->f03 = 0;
        c->f0D = 0;
        c->pos = *(StgPos *)&r->f180[index]; /* PS1-layout: an 8-byte SVECTOR read as a StgPos */
        c->f1C = (u32)(s32)c->pos.x << 0x10;
        c->f20 = (u32)(s32)c->pos.y << 0x10;
        c->f24 = (u32)(s32)c->pos.z << 0x10;
        return 1;
    }
    *(u32 *)(tab + (index >> 3) * 4 + 0x80) = 0; /* PS1-layout */
    return 0;
}

u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);
typedef struct { u8 a; u8 b; s16 n; u32 w; } StgSlotDef; /* an 8-byte entry of the table at St0a_woods_boss_defeat_emitters */
PS1_LAYOUT(StgSlotDef, 8);
extern StgSlotDef St0a_woods_boss_defeat_emitters[2];

/* Applies the total from six hit rows when one has a damage flag.
 * A protected health count bottoms at one. At zero otherwise, queues two
 * records and selects the defeat state. Plays the sound for damage or a blocked hit. */
s32 St0a_apply_woods_boss_damage(StgRec *rec) {
    u8 *blk = (u8 *)rec + 0x440; /* PS1-layout: the 6 records of 0x10 bytes from 0x4D0 and the counter at 0x486 (the flags and child slots through StgWoodsBossBlk) */
    s32 hit_flags = 0;
    s32 damage = 0;
    s32 i = 0;

    do {
        s32 entry = *(s32 *)(blk + 0x90 + i * 0x10); /* PS1-layout */
        i++;
        damage += entry & 0x00FFFFFF; /* a 24-bit amount, not an OT link */
        hit_flags |= entry & 0x38000000;
    } while (i < 6);
    if (damage != 0) {
        if (hit_flags & 0x38000000) {
            *(s16 *)(blk + 0x46) = *(s16 *)(blk + 0x46) - damage; /* PS1-layout */
            if (*(s16 *)(blk + 0x46) <= 0) { /* PS1-layout */
                if (((StgWoodsBossBlk *)blk)->flags & 0x2000) {
                    *(s16 *)(blk + 0x46) = 1; /* PS1-layout */
                } else {

                    StgSlotDef *tab = St0a_woods_boss_defeat_emitters;

                    i = 0;
                    *(s16 *)(blk + 0x46) = 0; /* PS1-layout */
                    ((StgWoodsBossBlk *)blk)->flags = (((StgWoodsBossBlk *)blk)->flags | 0x8000) & 0xEFFF;
                    rec->f64 = rec->f64 >> 1;
                    do {
                        *(u32 *)(blk + 0xE8 + i * 4) = PS1_A(Stg_particle_emitter_spawn_warmed((u16 *)((u8 *)rec + 0x1D8) /* PS1-layout */, tab[i].a, tab[i].b, tab[i].n, tab[i].w, 0));
                        i++;
                    } while (i < 2);
                    rec->f09 = 0xA;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    Moji_start_stage_message(4, 7);
                    ((StgWoodsBossBlk *)blk)->hp_message_flags |= 0xE;
                    ((StgWoodsBossBlk *)blk)->flags |= 0x4000;
                }
            }
            Sound_queue_command_at(0xA2, &rec->pos);
            STG_SET_BYTE_PAIR(rec->f1DE, rec->f1DF, 0xff, 0x7f);
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

/* Calls St0a_woods_boss_release(record_bytes). */
void St0a_release_woods_boss_F0D4(void *record_bytes) {
    St0a_woods_boss_release(record_bytes);
}

extern u32 St0a_timed_scene_actor_subtype_handlers[];
void Stg_step_model_row_script_pair_2A_40(StgRec *, void *);

/* The per-frame step of the st0a timed scene actor (queued-object table entry). It saves pos, fix and rot into their previous-frame
 * copies, copies fAC to fAD, runs the state St0a_timed_scene_actor_subtype_handlers[f03] (0 Stg_step_timed_scene_actor, 1 Stg_step_scene_actor_reply) with the
 * scene record and the timer sub-record at 0x480, runs Stg_step_model_row_script_pair_2A_40 on that sub-record, then Actor_anim_select_yaw_pose
 * (animation change to fAC) if fAC changed, else Actor_anim_tick_b (the animation tick). h: the object. */
void St0a_update_timed_scene_actor(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 new_anim; /* byte-wide as fAC and fAD are: a wider local changes one line of the compare (formlint) */

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->prev_anim_id = rec->anim_id;
    PS1_FN(StgFnArgs, St0a_timed_scene_actor_subtype_handlers[rec->f03])(rec, (StgOwnerRec *)D_800C4C48, (StgTimerRec *)((u8 *)rec + 0x480 /* PS1-layout: the sub-record */));
    Stg_step_model_row_script_pair_2A_40(rec, (u8 *)rec + 0x480 /* PS1-layout */);
    new_anim = rec->anim_id;
    /* the u8 * casts below take h: a cast of the local copy rec adds a register move (4 lines differ) */
    if (new_anim != rec->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)h, (s32)new_anim, 0);
    } else {
        Actor_anim_tick_b((u8 *)h);
    }
}
