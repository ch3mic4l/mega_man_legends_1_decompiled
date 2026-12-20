#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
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
#include "stgreq_ids.h"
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
extern s8 D_800B55F8;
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
void St0a_defer_record_3C0_free_9958(u8 *arg0);
void St0a_defer_record_3C0_free_AEE4(StgRec *);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void St0a_idle_woods_boss_3(StgRec *arg0);
void St0a_woods_boss_set_anim_A(StgRec *arg0);
extern s16 D_800B5206[];
extern s8 Player_work_carry;
extern s32 Player_work_carry_addr;
typedef struct {
    u8 pad0[0x440];
    u16 flags;       /* 0x440 */
    u8 pad442[0x40];
    u16 turn;       /* 0x482 */
    u16 facing;       /* 0x484 */
} StgRecF440;
STATIC_ASSERT(sizeof(StgRecF440) == 0x486, stgrecf440_size);
s32 St0a_woods_boss_update_turn_from_player(StgRecF440 *arg0);
u8 *Pool_take_class40_actor(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
void Hud_row_take(u8 *, s32, s32, s32, s32);
void St0a_release_woods_boss_F0D4(void *arg0);
extern u32 St0a_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St0a_homing_orb_handlers[];
void St0a_dispatch_homing_orb(ObjHdr *arg0);
void Shadow_queue_at_ground(void *, s32, s32, s32);
void St0a_register_woods_homing_object_near(StgRec *);
extern u32 St0a_woods_homing_object_states[];
void St0a_woods_homing_object_obj_call(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void St0a_spawn_kind_5_fx_at_actor(StgRec *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St0a_enemy_shot_handlers[];
void St0a_dispatch_enemy_shot(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
void Hit_queue_target(u8 *rec);
extern u32 St0a_aimed_shot_handlers[];
void Stg_dispatch_and_queue_contact(ObjHdr *h);
void Stg_particle_start(StgRec *arg0);
void St0a_defer_record_48_free_3A48(StgRec *arg0);
extern u32 St0a_particle_handlers[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St0a_sprite_fx_handlers[];
void St0a_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St0a_woods_boss_exit_kinds[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void Sound_request_mix_fade(u8);
void Sce_flag_set(u32 n);

void Fade_start_task(u32);
void Pool_defer_classC0_free(u8 *);
s32 Player_disable_hits_if_alive(void);
s32 Actor_end_check(u8 *);
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];

/* Scripted step, state in f08. 0: f1C = 0, advances. 1: when the player's pos.x is below -0x900: Player_disable_hits_if_alive nonzero sets mask 0x40 in the player's fBD, calls Sound_request_mix_fade (0x10) and Sce_flag_set (0x26) and advances; zero releases the record (Pool_defer_classC0_free). 2: when Sce_flag_test (0x604) is nonzero: sets mask 0x40 in fBD, Moji_work_stop_all (), advances. 3: Fade_start_task (0xE), Sound_request_mix_fade (0x10), advances and falls through to run 4 in the same pass. 4: every fifth count of f1C (0, 5, ...) Sound_queue_command (0xA1, 0, 0); f1C counts up and at 0x2E advances. 5: when Fade_timer and D_80098788 are both 0: Sce_flag_set (0x10) and the record is released. */
void Stg_step_woods_boss_exit_cue(StgFx *fx) {
    StgRec *rec = (StgRec *)fx;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f08) {
    case 0:
        rec->f1C = 0;
        rec->f08++;
        return;
    case 1:
        if (pl->pos.x < -0x900) {
            if (Player_disable_hits_if_alive() != 0) {
                pl->fBD |= 0x40;
                Sound_request_mix_fade(0x10);
                Sce_flag_set(0x26);
                rec->f08++;
                return;
            }
            Pool_defer_classC0_free((u8 *)rec);
        }
        return;
    case 2:
        if (Sce_flag_test(0x604) != 0) {
            pl->fBD |= 0x40;
            Moji_work_stop_all();
            rec->f08++;
        }
        return;
    case 3:
        Fade_start_task(0xE);
        Sound_request_mix_fade(0x10);
        rec->f08++;
        /* fallthrough */
    case 4:
        if ((u32)rec->f1C == (u32)rec->f1C / 5 * 5) {
            Sound_queue_command(0xA1, 0, 0);
        }
        rec->f1C = rec->f1C + 1;
        if (rec->f1C == 0x2E) {
            rec->f08++;
        }
        return;
    case 5:
        if (Fade_timer == 0 && D_80098788 == 0) {
            Sce_flag_set(0x10);
            Pool_defer_classC0_free((u8 *)rec);
        }
        return;
    }
}

/* Scripted step, state in f08. 0: while the player's pos.x is below -0x7CF: nothing (the step returns); at -0x7CF or more, Player_disable_hits_if_alive nonzero sets mask 0x40 in the player's fBD and advances, zero releases the record (Pool_defer_classC0_free). 1: when Actor_end_check (player) is nonzero: the player's kind = 3, f09 = 0, advance. 2: Moji_start_stage_message (0, 0xB), advance. 3: when mask 0x08000000 of D_80098A58 is clear: Fade_start_task (0xA), advance. 4: when Fade_timer is 0, advance. 5: Actor_work_clear (player); D_800C356C[0] = 2, Stage_request_stage = 7, Stage_request_entry = 5, the entries D_800C3560, 3562, 3564, 356A and 356D [0] = 0 and D_800C3571[0] = D_800C3570[0] = 0xFF; the record is released. */
void Stg_step_woods_return_to_stage7(StgFx *fx) {
    StgRec *rec = (StgRec *)fx;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f08) {
    case 0:
        if (pl->pos.x < -0x7CF) {
            return;
        }
        if (Player_disable_hits_if_alive() != 0) {
            pl->fBD |= 0x40;
            rec->f08++;
            return;
        }
        Pool_defer_classC0_free((u8 *)rec);
        return;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            rec->f08++;
        }
        return;
    case 2:
        Moji_start_stage_message(0, 0xB);
        rec->f08++;
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Fade_start_task(0xA);
            rec->f08++;
        }
        return;
    case 4:
        if (Fade_timer == 0) {
            rec->f08++;
        }
        return;
    case 5:
        Actor_work_clear((u8 *)pl);
        D_800C356C[0] = 2;
        Stage_request_stage = 7;
        Stage_request_entry = 5;
        D_800C3560[0] = 0;
        D_800C3562[0] = 0;
        D_800C3564[0] = 0;
        D_800C356A[0] = 0;
        D_800C356D[0] = 0;
        D_800C3571[0] = 0xFF;
        D_800C3570[0] = 0xFF;
        Pool_defer_classC0_free((u8 *)rec);
        return;
    }
}

extern VECTOR St0a_model_matrix_scale;

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Effect step: on the first call (f08 0) it ORs 6 into f00, calls Table_lookup_entry_alt for the object, sets f40 to 0x808080 and goes
 * to state 1. Every call it writes an identity matrix into +0x18..+0x34, scales it by the vector St0a_model_matrix_scale and, when f03 is
 * 0, calls Shadow_queue_at_ground for +0x38 with 0x140 and 0x200. */
void St0a_update_scaled_model(ObjHdr *h) {
    VECTOR scale = St0a_model_matrix_scale;

    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 |= 6;
        Table_lookup_entry_alt((u8 *)h, &((StgRec *)h)->f03);
        ((StgRec *)h)->f40 = 0x808080;
        ((StgRec *)h)->f08++;
    }
    /* the identity matrix words at 0x18..0x34 */
    *(u32 *)((u8 *)h + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)h + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)h + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)h + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)h + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)h + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)h + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)h + 0x34) = 0; /* PS1-layout */
    ScaleMatrix((MATRIX *)((u8 *)h + 0x18), &scale); /* PS1-layout */
    if (((StgRec *)h)->f03 == 0) {
        Shadow_queue_at_ground((u8 *)h + 0x38, 0x140, 0x200, 0); /* PS1-layout */
    }
}

INCLUDE_RODATA("asm/us/ovl/st0a/nonmatchings/text_80114268", St0a_model_matrix_scale);
