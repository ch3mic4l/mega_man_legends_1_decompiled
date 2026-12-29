/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (800+ lines of code). */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgring.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgqueue.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "movecheck.h"
#include "ovl/st0a_decls.h"
#include "stage_id.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *rec);
void Stg_particle_fade_step(StgRec *);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void St0a_woods_boss_release(StgRec *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
extern u8 St0a_pool_20_handler_rows[];
extern u8 St0a_pool_40_handler_rows[];
extern u8 St0a_pool_60_handlers[];
extern u8 St0a_effect_kind_handlers[];
extern u8 St0a_pool_C0_handlers[];
extern u8 St0a_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
void Scene_apply_area_lock_rows(u8 *tab_a, u8 *tab_b);
extern s32 D_800989FC;
extern s32 St0a_area_lock_ids;
extern s32 St0a_area_lock_flag_rows;
extern s8 D_800C1B62[];
void St0a_setup_area_locks(void);
extern s8 D_800C1B61[];
extern u32 St0a_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St0a_idle_area_row_0(StgRec *r);
void Scene_spawn_list(void *);
s32 Sce_flag_test(u32 flag);
void Scene_update_paired_slot_flags(s32 slot, s32 enable_primary, s32 enable_secondary);
u8 *Pool_take_classC0_object(void);
extern u8 St0a_area_1_entry_0_spawn_list[];
void St0a_step_woods_entry_flags(StgRec *ctl);
void St0a_idle_area_row_2(StgRec *r);
void St0a_idle_area_row_3(StgRec *r);
void St0a_idle_area_row_4(StgRec *r);
void St0a_idle_area_row_5(StgRec *r);
extern u8 St0a_areas_6_to_7_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF4_0(StgRec *obj);
extern u8 St0a_area_8_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF8_0(StgRec *obj);
extern u8 St0a_area_9_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AFC_0(StgRec *obj);
extern u8 St0a_area_10_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4B00_0(StgRec *obj);
extern u32 St0a_cd_0A_scene_phases[];
void Stg_dispatch_f04(StgRec *obj);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
extern u32 D_800BC7F0;
extern u8 St0a_cd_0A_scene_after_load_camera_commands[];
extern u8 St0a_cd_0A_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_0A(StgRec *r);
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
void Stg_finish_woods_entry_scene(StgRec *scene);
void St0a_idle_placement_cue_0(StgRec *r);
void St0a_idle_placement_cue_1(StgRec *r);
void St0a_idle_placement_cue_2(StgRec *r);
void St0a_cue_place_actor_xz_heading_500(StgRec *r);
void St0a_cue_place_actor_xz_1A00_heading_500(StgRec *r);
void St0a_cue_place_actor_heading_900(StgRec *r);
void St0a_idle_placement_cue_6(StgRec *r);
void St0a_idle_placement_cue_7(StgRec *r);
extern u32 St0a_cd_09_scene_phases[];
void Stg_dispatch_f04_b(StgRec *obj);
void Hud_rows_clear(void);
extern u8 St0a_cd_09_scene_after_load_camera_commands[];
extern u8 St0a_cd_09_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_09(StgRec *r);
void Pool_apply_flags(s32 a, s32 b);
void Screen_fx_stop(s32 slot);
void Moji_stop_slot(s32);
void St0a_step_woods_scene_player_restore(StgRec *scene);
extern s16 Fade_timer;
void St0a_clear_woods_scene_skip_hold(StgRec *scene);
u8 *Scene_spawn_record(u8 *spawn_record);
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
void St0a_cue_free_scene_actors_spawn_three(StgRec *r);
void St0a_step_scene_player_mode_30_cue(StgRec *scene);
void St0a_cue_message_28_then_player_mode_81(StgRec *r);
typedef void StgU8Fn(u8 *);
extern u32 St0a_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *obj);
void Stg_actor_shadow_release(u8 *rec);
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void St0a_set_woods_actor_anim_9_move_on_scene_5(StgRec *r, u8 *owner_bytes, s16 *counters);
extern u32 St0a_woods_scene_actor_mode_handlers[];
/* The state handlers of St0a_woods_scene_actor_mode_handlers and St0a_woods_partner_mode_handlers take the record, a byte block (the handlers' owner_bytes[7]) and a halfword counter
 * array (the handlers' *counters and counters[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);
void St0a_step_woods_scene_actor_mode(StgRec *actor, u8 *owner_bytes, s16 *counters);
void St0a_set_woods_actor_anim_10_wait_scene_4(StgRec *r, u8 *owner_bytes, s16 *counters);
void Stg_step_woods_actor_approach_and_turn(StgRec *actor, u8 *owner_bytes, s16 *counters);
typedef struct {
    u8 pad0[0x110];
    u8 f110;
} StgRecF110;
STATIC_ASSERT(sizeof(StgRecF110) == 0x111, stgrecf110_size);
void St0a_step_woods_actor_timed_pause(StgRec *r, u8 *unused, s16 *counters);
void St0a_step_woods_actor_backstep_handoff(StgRec *actor, u8 *owner_bytes, s16 *counters);
extern u32 St0a_woods_partner_mode_handlers[];
void St0a_step_woods_partner_mode(StgRec *r, u8 *owner_bytes, s16 *counters);
extern u32 St0a_servbot_handlers[];
void St0a_servbot_obj_call(ObjHdr *header);
void St0a_defer_record_3C0_free_43B8(u8 *rec);
void Stg_advance_from_state_0_clear_fAC(StgRec *r);
extern u32 St0a_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_release(StgRec *rec);
extern u32 St0a_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St0a_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *r);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *r);
void Stg_idle_action_end(StgRec *r);
void Stg_idle_anim_wait(StgRec *r);
extern u32 St0a_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *r);
extern u8 St0a_near_mode1_delays[][16];
extern u8 St0a_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0a_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *r);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *r);
void Stg_near_mode1_wait(StgRec *hdr);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *r);
void Stg_near_mode1_leg_end_turn(StgRec *r);
void Stg_near_mode1_action_start(StgRec *r);
void Stg_near_mode1_action_wait(StgRec *r);
void Stg_near_mode1_turn_home(StgRec *r);
void Stg_near_mode1_blocked_wait(StgRec *r);
void Stg_near_mode1_anim_wait(StgRec *r);
extern u32 St0a_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *r);
extern u8 St0a_near_mode2_delays[][16];
extern u8 St0a_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *r);
void Stg_near_mode2_blocked_wait(StgRec *r);
extern u32 St0a_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *r);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *r);
void Stg_wander_turn(StgRec *r);
void Stg_wander_turn_away(StgRec *r);
extern u32 St0a_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *r);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St0a_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St0a_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *r);
void Stg_near_mode6_behind_end(StgRec *r);
extern u32 St0a_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *r);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *r);
void Stg_near_mode7_play_wait(StgRec *r);
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *r);
extern u32 St0a_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *r);
void Stg_near_mode8_face_track(StgRec *r);
void Stg_near_mode8_face_end(StgRec *r);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *r);
extern u8 St0a_near_walk_speeds[];
void Table_lookup_entry_alt(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Actor_move_by_heading(u8 *, s32, s32, s32);
extern u8 D_800C4C51;
extern s32 D_800C4C58;
void Stg_step_woods_rising_actor(ObjHdr *h);
void Stg_set_slot2_flag(u8 *rec, u8 enable);
void Stg_set_slot01_flags(u8 *rec, u8 enable);
extern u32 St0a_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *rec);
void Stg_set_f89_low6(StgRec89 *rec, s32 value);
extern u32 St0a_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *h);
void St0a_defer_record_3C0_free_9958(u8 *rec);
void St0a_defer_record_3C0_free_AEE4(StgRec *);
void Stg_leash_obj_wander(StgRec *r);
void Stg_leash_obj_release(StgRec *);
void Stg_leash_obj_pick_wander(StgRec *r);
void St0a_idle_woods_boss_3(StgRec *r);
void St0a_woods_boss_set_anim_A(StgRec *r);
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
s32 St0a_woods_boss_update_turn_from_player(StgRecF440 *actor);
u8 *Pool_take_class40_actor(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
void Hud_row_take(u8 *, s32, s32, s32, s32);
void St0a_release_woods_boss_F0D4(void *record_bytes);

void St0a_reset_timer_from_table(StgRec *, StgTimerRec *, s32);
void St0a_init_scripted_actor_timer_rows(StgRec *, StgTimerRec *);

/* Scripted step, state in f08, driven by the owner record owner (its f9 and f10, a step and a count) and the timer record timer. 0: mask 2 set in f00; Table_lookup_entry_stage (record, NULL); f158 = 0x01400140, the word at +0x15C = 0x140, f15E = 0x4210; fAC = 1, f78 = 0, fAD = 0xFF; St0a_reset_timer_from_table (record, timer, 0); f09, state and f0B = 0; advance. 1: fAD = 0xFF; at owner f9 = 2, f10 = 10 / 40 selects St0a_reset_timer_from_table row 1 / 2 and f10 = 45 advances. 2: while fA7 is not -1 and fA4 >= 0x25 Actor_move_by_heading (record, 0x48, 0, 0); at f9 = 3, f10 = 1: row 4, advance. 3: fAC = 2. 4: Actor_move_by_heading (record, 0x40, 0, 0); at fA7 = -1 advance. 5: fAC = 7. 6: at f9 = 4: f10 = 0x3C row 3, 0x82 row 4, 0x8C advance. 7: fAC = 3, row 5. 8: at f9 = 4, f10 = 0x96 row 6; at f9 = 5, f10 = 1 row 8 and advance. 9: fAC = 4, fAD = 0xFF; at f9 = 5, f10 = 0x6E advance. 10: f10 = 0x78 row 7; Actor_move_by_heading (record, 0xA0, 0, 0); at fA7 = -1 row 8 and advance. 11: fAC = 8. 12: at f9 = 6, f10 = 1: fAC = 5, row 0xA, advance. 13: fAD = 0xFF; f10 = 0xC8, 0x104, 0x6E, 0xA row 9; 0x15E row 9 and advance; 0x136, 0x64, 0xF0, 0xAA row 0xA. 14: at f9 = 6, f10 = 0x168 row 0xA; at f9 = 7, f10 = 0xA advance. 15: fAC = 6. 16: when fA4 >= 0x12: f56 += 0x14 and Actor_move_by_heading (record, -0xA0, 0, 0). */
/* Run the first scripted actor's movement and animation.
 * Select cues when the scene owner's phase and tick reach their marks. */
void Stg_step_timed_scene_actor(StgRec *actor, StgOwnerRec *owner, StgTimerRec *timer) {
    switch (actor->f08) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, NULL);
        actor->scale_xy = 0x01400140;
        /* The word store and the halfword store over its upper half are kept as the original has them. */
        STG_SET_SCALEZ_COLOUR(actor, 0x140, 0);
        actor->f15E = 0x4210;
        actor->anim_id = 1;
        actor->f78 = 0;
        actor->prev_anim_id = 0xFF;
        St0a_reset_timer_from_table(actor, timer, 0);
        actor->f09 = 0;
        actor->state = 0;
        actor->f0B = 0;
        actor->f08++;
        break;
    case 1:
        actor->prev_anim_id = 0xFF;
        if (owner->second_selector == 2) {
            switch (owner->record_frames) {
            case 10:
                St0a_reset_timer_from_table(actor, timer, 1);
                break;
            case 40:
                St0a_reset_timer_from_table(actor, timer, 2);
                break;
            case 45:
                actor->f08++;
                break;
            }
        }
        break;
    case 2:
        if (actor->fA7 != -1 && actor->fA4 >= 0x25) {
            Actor_move_by_heading((u8 *)actor, 0x48, 0, 0);
        }
        if (owner->second_selector == 3 && owner->record_frames == 1) {
            St0a_reset_timer_from_table(actor, timer, 4);
            actor->f08++;
        }
        break;
    case 3:
        actor->anim_id = 2;
        actor->f08++;
        break;
    case 4:
        Actor_move_by_heading((u8 *)actor, 0x40, 0, 0);
        if (actor->fA7 == -1) {
            actor->f08++;
        }
        break;
    case 5:
        actor->anim_id = 7;
        actor->f08++;
        break;
    case 6:
        if (owner->second_selector == 4) {
            switch (owner->record_frames) {
            case 0x3C:
                St0a_reset_timer_from_table(actor, timer, 3);
                break;
            case 0x82:
                St0a_reset_timer_from_table(actor, timer, 4);
                break;
            case 0x8C:
                actor->f08++;
                break;
            }
        }
        break;
    case 7:
        actor->anim_id = 3;
        St0a_reset_timer_from_table(actor, timer, 5);
        actor->f08++;
        break;
    case 8:
        if (owner->second_selector == 4 && owner->record_frames == 0x96) {
            St0a_reset_timer_from_table(actor, timer, 6);
            break;
        }
        if (owner->second_selector == 5 && owner->record_frames == 1) {
            St0a_reset_timer_from_table(actor, timer, 8);
            actor->f08++;
        }
        break;
    case 9:
        actor->anim_id = 4;
        actor->prev_anim_id = 0xFF;
        if (owner->second_selector == 5 && owner->record_frames == 0x6E) {
            actor->f08++;
        }
        break;
    case 10:
        if (owner->record_frames == 0x78) {
            St0a_reset_timer_from_table(actor, timer, 7);
        }
        Actor_move_by_heading((u8 *)actor, 0xA0, 0, 0);
        if (actor->fA7 == -1) {
            St0a_reset_timer_from_table(actor, timer, 8);
            actor->f08++;
        }
        break;
    case 11:
        actor->anim_id = 8;
        actor->f08++;
        break;
    case 12:
        if (owner->second_selector == 6 && owner->record_frames == 1) {
            actor->anim_id = 5;
            St0a_reset_timer_from_table(actor, timer, 0xA);
            actor->f08++;
        }
        break;
    case 13:
        actor->prev_anim_id = 0xFF;
        switch (owner->record_frames) {
        case 0xC8:
        case 0x104:
        case 0x6E:
        case 0xA:
            St0a_reset_timer_from_table(actor, timer, 9);
            break;
        case 0x15E:
            St0a_reset_timer_from_table(actor, timer, 9);
            actor->f08++;
            break;
        case 0x136:
        case 0x64:
        case 0xF0:
        case 0xAA:
            St0a_reset_timer_from_table(actor, timer, 0xA);
            break;
        }
        break;
    case 14:
        if (owner->second_selector == 6 && owner->record_frames == 0x168) {
            St0a_reset_timer_from_table(actor, timer, 0xA);
            break;
        }
        if (owner->second_selector == 7 && owner->record_frames == 0xA) {
            actor->f08++;
        }
        break;
    case 15:
        actor->anim_id = 6;
        actor->f08++;
        break;
    case 16:
        if (actor->fA4 >= 0x12) {
            actor->f56 = actor->f56 + 0x14;
            Actor_move_by_heading((u8 *)actor, -0xA0, 0, 0);
        }
        break;
    }
}

/* Scripted step, state in f08, driven by the owner record owner and the timer record timer. 0: mask 2 set in f00; Table_lookup_entry_stage (record, NULL); f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210; fAC = 0x10, f78 = 0, fAD = 0xFF; St0a_reset_timer_from_table (record, timer, 1); St0a_init_scripted_actor_timer_rows (record, timer); f09, state and f0B = 0; advance. 1: at owner f9 = 0: f10 = 0x2D or 0x5F row 0, 0x41 or 0xEB row 1; at f9 = 1 and f7 = 1: row 0, timer f0 = 0, advance. 2: fAC = 0x11, advance into 3. 3: when owner f7 = 2 advance. 4: timer f0 = 0, fAC = 0x12, advance. 5: when timer f0 >= 0x1F owner f7 = 3; f0 counts up; at fA7 = -1 advance; when fA4 >= 0x10 Actor_move_by_heading (record, -0x37, 0, 0). 6: fAC = 0x13, row 2, advance. 7: Pool_defer_class20_free on the record at timer f14, advance. 8: nothing. After the switch, while f08 (as updated) is below 6: Shadow_queue_actor (record, 0x40, 0x200, 0). */
/* Run the second scripted actor's cues and animation.
 * Advance on the owner's phase and handshake, then release the linked record. */
void Stg_step_scene_actor_reply(StgRec *actor, StgOwnerRec *owner, StgTimerRec *timer) {
    switch (actor->f08) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, NULL);
        actor->scale_xy = 0x02000200;
        /* The word store and the halfword store over its upper half are kept as the original has them: one store of the final word 0x42100200 changes 36 listing lines and the size. */
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
        actor->f15E = 0x4210;
        actor->anim_id = 0x10;
        actor->f78 = 0;
        actor->prev_anim_id = 0xFF;
        St0a_reset_timer_from_table(actor, timer, 1);
        St0a_init_scripted_actor_timer_rows(actor, timer);
        actor->f09 = 0;
        actor->state = 0;
        actor->f0B = 0;
        actor->f08++;
        break;
    case 1:
        if (owner->second_selector == 0) {
            switch (owner->record_frames) {
            case 0x2D:
            case 0x5F:
                St0a_reset_timer_from_table(actor, timer, 0);
                break;
            case 0x41:
            case 0xEB:
                St0a_reset_timer_from_table(actor, timer, 1);
                break;
            }
        } else if (owner->second_selector == 1 && owner->f07 == 1) {
            St0a_reset_timer_from_table(actor, timer, 0);
            timer->frame = 0;
            actor->f08++;
        }
        break;
    case 2:
        actor->anim_id = 0x11;
        actor->f08++;
    case 3: /* case 2 falls through */
        if (owner->f07 == 2) {
            actor->f08++;
        }
        break;
    case 4:
        timer->frame = 0;
        actor->anim_id = 0x12;
        actor->f08++;
        break;
    case 5:
        if (timer->frame >= 0x1F) {
            owner->f07 = 3;
        }
        timer->frame = timer->frame + 1;
        if (actor->fA7 == -1) {
            actor->f08++;
        }
        if (actor->fA4 >= 0x10) {
            Actor_move_by_heading((u8 *)actor, -0x37, 0, 0);
        }
        break;
    case 6:
        actor->anim_id = 0x13;
        St0a_reset_timer_from_table(actor, timer, 2);
        actor->f08++;
        break;
    case 7:
        Pool_defer_class20_free(PS1_P(u8, timer->row_table));
        actor->f08++;
        break;
    case 8:
        break;
    }
    if (actor->f08 < 6) {
        Shadow_queue_actor((u8 *)actor, 0x40, 0x200, 0);
    }
}

extern u32 St0a_first_model_row_sequences[3];
extern u32 St0a_second_model_row_sequences[3];
extern u32 St0a_variant_first_model_row_sequences[3];
extern u32 St0a_variant_second_model_row_sequences[3];

/* Resets the timer record timer (fE, fC, f11, fF = 0; f10 = fD = -1) and loads f4 and f8 from the row index of St0a_first_model_row_sequences and St0a_second_model_row_sequences when f03 is 0, else of St0a_variant_first_model_row_sequences and St0a_variant_second_model_row_sequences. */
void St0a_reset_timer_from_table(StgRec *r, StgTimerRec *timer, s32 index) {
    timer->first_index = 0; /* matching: the byte stores in the order fE, fC, f11, fF, f10, fD (field order changes four listing lines) */
    timer->first_value = 0;
    timer->second_index = 0;
    timer->second_value = 0;
    timer->second_previous = -1;
    timer->first_previous = -1;
    if (r->f03 == 0) {
        timer->first_script = St0a_first_model_row_sequences[index];
        timer->second_script = St0a_second_model_row_sequences[index];
    } else {
        timer->first_script = St0a_variant_first_model_row_sequences[index];
        timer->second_script = St0a_variant_second_model_row_sequences[index];
    }
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 first_script;        /* 0x04 */
    u32 second_script;        /* 0x08 */
    u8 first_value;          /* 0x0C */
    s8 first_previous;          /* 0x0D */
    s8 first_index;          /* 0x0E */
    u8 second_value;          /* 0x0F */
    s8 second_previous;         /* 0x10 */
    s8 second_index;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Model_rows_copy_with_delta(u32, u32, s32);
/* The same function as st17's Stg_step_model_row_script_pair_2A_40_a (identical asm: tools/families.py). */
void Stg_step_model_row_script_pair_2A_40(StgRec *rec, void *cur) {
    StgScriptCur *cursor = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = cursor->first_index;
    /* `cursor->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, cursor->first_script)[idx + 1] == 0x7F) {
            cursor->first_index = 0;
        } else {
            cursor->first_index = idx + 1;
        }
    }
    cursor->first_value = PS1_P(u8, cursor->first_script)[cursor->first_index];
    if ((s8)cursor->first_value != cursor->first_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled((s8)cursor->first_value, 0x2A, 0x40, 6));
    }
    cursor->first_previous = cursor->first_value;
    idx2 = cursor->second_index;
    /* `cursor->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, cursor->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, cursor->second_script)[idx2 + 1] == 0x7F) {
            cursor->second_index = 0;
        } else {
            cursor->second_index = idx2 + 1;
        }
    }
    cursor->second_value = PS1_P(u8, cursor->second_script)[cursor->second_index];
    if ((s8)cursor->second_value != cursor->second_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled((s8)cursor->second_value, 0x2A, 0x40, 6));
    }
    cursor->second_previous = cursor->second_value;
}

extern StgPos St0a_scripted_actor_row_offsets[]; /* eight-byte offsets, one per position */
u8 *Stg_row_table_alloc(StgRec *, s8, s32);

/* Allocates the kind-3 row table for the scripted actor timer.
 * Activates its six rows and positions them relative to the actor
 * using the offsets in St0a_scripted_actor_row_offsets. */
void St0a_init_scripted_actor_timer_rows(StgRec *actor, StgTimerRec *timer) {
    s8 index = 0; /* signed byte counter (D9): the asm sign-extends it (`sll v0,v0,24; sra v0,v0,24` before `slti v0,v0,6`, `sll`/`sra 21` for the entry offset) */

    timer->row_table = PS1_A(Stg_row_table_alloc(actor, 3, PS1_A(timer->positions)));
    PS1_P(u8, timer->row_table)[0xC] = 0x3F;
    for (; index < 6; index++) {
        timer->positions[index] = actor->pos;
        timer->positions[index].x = timer->positions[index].x + St0a_scripted_actor_row_offsets[index].x;
        timer->positions[index].y = timer->positions[index].y + St0a_scripted_actor_row_offsets[index].y;
        timer->positions[index].z = timer->positions[index].z + St0a_scripted_actor_row_offsets[index].z;
    }
}

/* The motion block's view from 0x8C (PS1-layout): the colour word, the saved position halfwords, two table bytes, the hit radius and the animation phase. */
typedef struct {
    u32 f8C;        /* 0x8C */
    u16 sample_x;        /* 0x90 */
    u16 sample_y;        /* 0x92 */
    u16 sample_z;        /* 0x94 */
    u8 f96;         /* 0x96 */
    u8 f97;         /* 0x97 */
    u16 base_radius;        /* 0x98 */
    u16 frame_phase;        /* 0x9A */
} StgFxView;
PS1_LAYOUT(StgFxView, 0x10);

/* st0a's view of the stage record for the handlers that reach its halfwords where StgRec keeps words (PS1-layout: offsets from the record start).
 * f1E/f22/f26: the high halfwords of the 16.16 position words f1C/f20/f24, i.e. the whole x/y/z (read by Stg_homing_orb_init,
 * Stg_step_woods_homing_object_launch, Stg_step_woods_homing_object, Stg_throwable_break, Stg_enemy_shot_init, Stg_shot_init and Stg_update_aimed_shot).
 * fx: the display block StgFxView at 0x8C (the sprite drop, homing orb, throwable and enemy-shot handlers write the position halfwords, the two
 * shape bytes, the size halfword and the frame counter; Stg_throwable_run and the enemy-shot fly handlers read the position back).
 * fA4: the homing orb's steering direction (Stg_homing_orb_grow stores it, Stg_homing_orb_fly reads it into Math_steer_direction and stores it).
 * trail: the homing orb's six-slot position history at 0xD4 (Stg_homing_orb_fly fills and shifts it; Stg_row_prims_emit reads its words into
 * its six packets, by address arithmetic it needs for codegen). */
typedef struct {
    u8 pad0[0x1E];
    u16 fix_x_hi;        /* 0x1E, the high half of StgRec f1C */
    u8 pad20[0x2];
    u16 fix_y_hi;        /* 0x22, the high half of StgRec f20 */
    u8 pad24[0x2];
    u16 fix_z_hi;        /* 0x26, the high half of StgRec f24 */
    u8 pad28[0x64];
    StgFxView fx;   /* 0x8C */
    u8 pad9C[0x8];  /* 0x9C, StgRec f9C/fA0 */
    StgPos steer_dir;     /* 0xA4 */
    u8 padAC[0x28];
    StgPos trail[6]; /* 0xD4 */
} St0aRecView;
PS1_LAYOUT(St0aRecView, 0x104);

/* The model block at 0x88 of st0a's model-drawn records, the same bytes as StgFxView and fA4 above in other kinds (PS1-layout: offsets from the
 * record start). mtx: the rotation-scale matrix (Stg_init_woods_homing_object scales it, St0a_prepare_pose_or_destroy and Stg_shot_init build it with
 * RotMatrixYXZ). fAC: the position copy the model is drawn at (Stg_step_woods_homing_object_launch, Stg_step_woods_homing_object, Stg_shot_init
 * and Stg_update_aimed_shot write x here and y, z in StgRec fAE, fB0). */
typedef struct {
    u8 pad0[0x8C];
    MATRIX mtx;     /* 0x8C */
    StgPos fAC;     /* 0xAC */
} St0aModelRec;
PS1_LAYOUT(St0aModelRec, 0xB4);

extern u32 St0a_sprite_drop_states[];
/* Per-frame update. pos2, fix2 and rot2 = pos, fix and rot, then runs the handler St0a_sprite_drop_states[f08]. */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St0a_sprite_drop_states[rec->f08])(rec);
}

extern u8 St0a_sprite_drop_flag8_clear_frame_bytes_96[12];
extern u8 St0a_sprite_drop_flag8_clear_frame_bytes_97[11];
extern u8 St0a_sprite_drop_flag8_set_frame_bytes_96[12];
extern u8 St0a_sprite_drop_flag8_set_frame_bytes_97[11];
/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St0a_sprite_drop_flag8_clear_frame_bytes_96 (flag 8 clear) / St0a_sprite_drop_flag8_set_frame_bytes_96 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St0a_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *r) {
    u32 flags;

    r->f00 |= 0x22;
    ((St0aRecView *)r)->fx.frame_phase = 0;
    /* `r->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = r->f0F;
    if (!(flags & 1)) {
        ((St0aRecView *)r)->fx.f96 = 0x40;
        ((St0aRecView *)r)->fx.f97 = 0x80;
        if (!(r->f0F & 0x10)) {
            r->f8C = 0x2C808080;
        } else {
            r->f8C = 0x2C6060C0;
        }
        r->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((St0aRecView *)r)->fx.f96 = St0a_sprite_drop_flag8_clear_frame_bytes_96[0];
            ((St0aRecView *)r)->fx.f97 = St0a_sprite_drop_flag8_clear_frame_bytes_97[0];
        } else {
            ((St0aRecView *)r)->fx.f96 = St0a_sprite_drop_flag8_set_frame_bytes_96[0];
            ((St0aRecView *)r)->fx.f97 = St0a_sprite_drop_flag8_set_frame_bytes_97[0];
        }
        r->f8C = 0x2C808080;
        r->f88 = 0x3D48000E;
    }
    ((St0aRecView *)r)->fx.sample_x = r->pos.x;
    ((St0aRecView *)r)->fx.sample_y = r->pos.y;
    ((St0aRecView *)r)->fx.sample_z = r->pos.z;
    if (!(r->f0F & 2)) {
        ((St0aRecView *)r)->fx.base_radius = 0x20;
        if (!(r->f0F & 0x10)) {
            r->f0E = 4;
        } else {
            r->f0E = 0x20;
        }
    } else {
        ((St0aRecView *)r)->fx.base_radius = 0x10;
        r->f0E = 8;
    }
    if (!(r->f0F & 0x20)) {
        r->f0B = 0xF0;
    } else {
        r->f0B = 0x4B;
    }
    r->f10 = 0;
    r->f78 = 0;
    STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
    Nearobj_append_single((u8 *)&r->pos, ((St0aRecView *)r)->fx.base_radius, 0, 0xA000, r->f01, (u8 *)r + 0xBC /* PS1-layout */,
                  *(s8 *)&r->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)r) != 0) {
        r->f08 = 2;
    } else {
        r->f08 = r->f08 + 1;
    }
}

void Stage_idx_damage_hit_mask(s32 a, s32 b);
s32 Contact_probe_actor(u8 *);
void Shadow_queue_at_ground(void *, s32, s32, s32);

/* A timed flying piece (f0B counts down, f0F bit 0 selects the flashing look): while the count runs, bit 0 of f0F set picks the colour bytes from the two-byte table entry
 * (0xF0 - count) % 6 (St0a_sprite_drop_flag8_clear_frame_bytes_96 or, with bit 3, St0a_sprite_drop_flag8_set_frame_bytes_96) and sets the colour word 0x2C808080 and the effect Shadow_queue_at_ground; bit 0 clear only advances the phase f9A by 8 (mod 0x40).
 * While the count is non-zero and y is negative the piece moves (its velocity f4C..f50 added to f44..f48, those added to the 16.16 position, which Math_round_fixed_to_s16 rounds
 * to pos; the rounded x, y, z are saved at 0x90..0x94); otherwise it is removed. Then it waits for the hit word at 0xBC (bit 0x02000000 set: the state steps), else
 * registers itself (Nearobj_append_single) and steps the state when Contact_probe_actor says so; bit 2 of f0F suppresses the sound Stage_idx_damage_hit_mask(.., 0x28).
 * Slot 1 of the sprite drop's state table (by f08) St0a_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *r) {
    u32 flags = r->f0F;
    s32 idx;
    s32 ret;

    r->f0B = r->f0B - 1;
    if (!(flags & 1)) {
        ((St0aRecView *)r)->fx.frame_phase = (((St0aRecView *)r)->fx.frame_phase + 8) & 0x3F;
    } else {
        idx = (0xF0 - r->f0B) % 6; /* the index doubled in each arm's expression: a shared idx * 2 changes the frame */
        if (!(flags & 8)) {
            ((St0aRecView *)r)->fx.f96 = St0a_sprite_drop_flag8_clear_frame_bytes_96[idx * 2];
            ((St0aRecView *)r)->fx.f97 = St0a_sprite_drop_flag8_clear_frame_bytes_97[idx * 2];
        } else {
            ((St0aRecView *)r)->fx.f96 = St0a_sprite_drop_flag8_set_frame_bytes_96[idx * 2];
            ((St0aRecView *)r)->fx.f97 = St0a_sprite_drop_flag8_set_frame_bytes_97[idx * 2];
        }
        ((St0aRecView *)r)->fx.f8C = 0x2C808080;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&r->pos, 0x30, 0x200, 0);
    }
    if (r->f0B != 0 && r->pos.y < 0) {
        /* Caching r->vel_x: formlint 17 differing lines. */
        r->vel_x = r->vel_x + r->accel_x;
        /* Caching r->vel_y: formlint 16 differing lines. */
        r->vel_y = r->vel_y + r->accel_y;
        /* Caching r->vel_z: formlint 21 differing lines. */
        r->vel_z = r->vel_z + r->f50;
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
        ((St0aRecView *)r)->fx.sample_x = r->pos.x;
        ((St0aRecView *)r)->fx.sample_y = r->pos.y;
        ((St0aRecView *)r)->fx.sample_z = r->pos.z;
    } else {
        r->f00 = 0;
        Pool_defer_class60_free((u8 *)r);
    }
    if (((StgRecWords *)r)->wBC & 0x02000000) { /* PS1-layout */
        STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    Nearobj_append_single((u8 *)&r->pos, ((St0aRecView *)r)->fx.base_radius, 0, 0xA000, r->f01, (u8 *)r + 0xBC /* PS1-layout */, (s8)r->f0E | 0x08000000, 0, 0x80);
    STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
    ret = Contact_probe_actor((u8 *)r);
    if (ret != 0) {
        r->f08 = r->f08 + 1;
    }
    if (!(r->f0F & 4)) {
        Stage_idx_damage_hit_mask(ret, 0x28);
    }
}

void Stg_sprite_drop_set_end_fx_kind7(StgRec *r, StgFx *effect);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *r, StgFx *effect);
/* Pool_take_small_effect () gives an effect record; when it is not NULL, mask 1 of f0F selects Stg_sprite_drop_set_end_fx_kind7 (record, effect) else Stg_sprite_drop_set_end_fx_kind3 (record, effect). f00 = 0 in every case (also when it gets none), then Pool_defer_class60_free (record).
 * Slot 2 of the sprite drop's state table (by f08) St0a_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *r) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (r->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(r, fx);
            r->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(r, fx);
            r->f00 = 0;
        }
    } else {
        r->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)r);
}

/* Fills the effect record: kind = 7, f2 = 0x80, f3 = 0x42, f38 = pos of the record. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *r, StgFx *effect) {
    effect->flag = 7;
    effect->kind = 0x80;
    effect->f3 = 0x42;
    effect->pos = r->pos;
}

/* Fills the effect record: kind = 3, f2 = 0x83, f3 = 0, f1C = pos.x, f1E = -1, f20 = pos.z of the record. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *r, StgFx *effect) {
    effect->flag = 3;
    effect->kind = 0x83;
    effect->f3 = 0;
    effect->f1C = r->pos.x;
    effect->f1E = -1;
    effect->f20 = r->pos.z;
}

extern u32 St0a_homing_orb_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0a_homing_orb_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0a_dispatch_homing_orb(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0a_homing_orb_handlers[obj->f08])(obj);
}

/* Init. f08 = 1, f0B = 0x18; the bytes at +0x96 = 0x60 and +0x97 = 0x20, the halfword at +0x98 = 8; mask 2 set in f00; f88 = 0x3D48002E, f8C = 0x2E40E040; f09, state, f0C, f0E, f0F, fCC, f9C = 0. pos and the halfwords at +0x90, +0x92 and +0x94 = the halfwords at +0x1E, +0x22 and +0x26 (x, y, z); pos2 and fix2 = pos and fix; Sound_queue_command_at (0xF0, pos).
 * Slot 0 of the homing orb's four-entry f08 table St0a_homing_orb_handlers (slots 1-3 grow, fly, fade). */
void Stg_homing_orb_init(StgRec *r) {
    s32 x;
    s32 y;
    s32 z;

    r->f08 = 1;
    r->f0B = 0x18;
    ((St0aRecView *)r)->fx.f96 = 0x60;
    ((St0aRecView *)r)->fx.f97 = 0x20;
    ((St0aRecView *)r)->fx.base_radius = 8;
    r->f00 |= 2;
    r->f88 = 0x3D48002E;
    r->f8C = 0x2E40E040;
    x = ((St0aRecView *)r)->fix_x_hi;
    y = ((St0aRecView *)r)->fix_y_hi;
    z = ((St0aRecView *)r)->fix_z_hi;
    r->f09 = 0;
    r->state = 0;
    r->f0C = 0;
    r->f0E = 0;
    r->f0F = 0;
    r->fCC = 0;
    r->pos.x = x;
    ((St0aRecView *)r)->fx.sample_x = x;
    r->pos.y = y;
    ((St0aRecView *)r)->fx.sample_y = y;
    r->pos.z = z;
    ((St0aRecView *)r)->fx.sample_z = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f9C = 0;
    Sound_queue_command_at(0xF0, &r->pos);
}

StgPos *Stg_unit_dir_to_player(StgPos *out, StgRec *rec);
void Stg_ring_rows_emit_expand(StgRec *, u16, u8);
/* fCC counts up; the halfwords at +0x90, +0x92 and +0x94 = pos x, y, z. When f0B is 0: f0C = 1, f08 advances, Stg_unit_dir_to_player gives a vector stored at +0xA4, Sound_queue_command_at (0xF1, pos). Otherwise Stg_ring_rows_emit_expand (record, pos.z, f0B).
 * Slot 1 of the homing orb's f08 table St0a_homing_orb_handlers: expands its rings while f0B counts, then aims (Stg_unit_dir_to_player) and moves to the flight slot. */
void Stg_homing_orb_grow(StgRec *r) {
    StgPos out;
    /* NEEDED (formlint plain variants): local pos_z: u16 -> u32: 7 differing lines, size 172 -> 176
     * B. local pos_z: u16 -> s32: 7 differing lines, size 172 -> 176 B.
     */
    u16 pos_z;

    r->fCC = r->fCC + 1;
    ((St0aRecView *)r)->fx.sample_x = r->pos.x;
    ((St0aRecView *)r)->fx.sample_y = r->pos.y;
    pos_z = r->pos.z;
    ((St0aRecView *)r)->fx.sample_z = pos_z;
    if (r->f0B == 0) {
        r->f0C = 1;
        r->f08 = r->f08 + 1;
        Stg_unit_dir_to_player(&out, r);
        ((St0aRecView *)r)->steer_dir = out;
        Sound_queue_command_at(0xF1, &r->pos);
        return;
    }
    Stg_ring_rows_emit_expand(r, pos_z, r->f0B);
}

extern u32 St0a_homing_orb_near_entry_bits[3];
extern u32 St0a_homing_orb_damage[3];
void Stg_row_prims_emit(u8 *obj);

/* Per-frame handler. Contact_probe_actor (record) gives ret; when it is not 0, Stage_idx_damage_hit_mask (ret, St0a_homing_orb_damage[f0D]). When ret is not 0 or f9C has mask 0x02000000: f0B = 0x18, fCC = 0, f08 advances, Sound_queue_command_at (0xF2, pos), return. Otherwise pos2 and fix2 = pos and fix. While f0C is not negative: the halfwords at +0x90..+0x94 = pos and the pos is copied into the six history slots +0xD4..+0xFC; return. Otherwise f0B counts down: at 0 Pool_defer_class60_free (record); else Stg_unit_dir_to_player (&vec, record) and Math_steer_direction (&out, vec, +0xA4, 0x32, 0x0FFFB10B) update +0xA4, f44, f46 and f48 = out * 0x19 >> 2, f1C, f20 and f24 += f44, f46 and f48 << 8, Math_round_fixed_to_s16 (fix, pos), Stg_row_prims_emit (record), the history slots at +0xD4..+0xFC shift by one with pos into +0xD4, and the halfwords at +0x90..+0x94 = pos. When f00 has mask 1: Nearobj_append_single (pos, 0xC0, 0, 0xA000, f01, +0x9C, St0a_homing_orb_near_entry_bits[f0D] | 0x49000000, 0, 0x80). f9C = 0.
 * Slot 2 of the homing orb's f08 table St0a_homing_orb_handlers: steers toward its target with a six-slot trail until it hits (damage) or runs out. */
void Stg_homing_orb_fly(StgRec *r) {
    SVECTOR out;
    StgPos vec;
    s32 ret;

    ret = Contact_probe_actor((u8 *)r);
    if (ret != 0) {
        Stage_idx_damage_hit_mask(ret, St0a_homing_orb_damage[r->f0D]);
    }
    if (ret != 0 || (r->f9C & 0x02000000)) {
        r->f0B = 0x18;
        r->fCC = 0;
        r->f08 = r->f08 + 1;
        Sound_queue_command_at(0xF2, &r->pos);
        return;
    }
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    if (r->f0C >= 0) {
        ((St0aRecView *)r)->fx.sample_x = r->pos.x;
        ((St0aRecView *)r)->fx.sample_y = r->pos.y;
        ((St0aRecView *)r)->fx.sample_z = r->pos.z;
        ((St0aRecView *)r)->trail[0] = r->pos;
        ((St0aRecView *)r)->trail[1] = ((St0aRecView *)r)->trail[0];
        ((St0aRecView *)r)->trail[2] = ((St0aRecView *)r)->trail[1];
        ((St0aRecView *)r)->trail[3] = ((St0aRecView *)r)->trail[2];
        ((St0aRecView *)r)->trail[4] = ((St0aRecView *)r)->trail[3];
        ((St0aRecView *)r)->trail[5] = ((St0aRecView *)r)->trail[4];
        return;
    }
    r->f0B = r->f0B - 1; /* reread, not cached in a local: a local is 14 differing lines, 1088 -> 1084 B (formlint) */
    if (r->f0B == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        Stg_unit_dir_to_player(&vec, r);
        Math_steer_direction(&out, (SVECTOR *)&vec, (SVECTOR *)&((St0aRecView *)r)->steer_dir, 0x32, 0x0FFFB10B);
        ((St0aRecView *)r)->steer_dir = *(StgPos *)&out;
        r->vel_x = (out.vx * 0x19) >> 2;
        r->vel_y = (out.vy * 0x19) >> 2;
        r->vel_z = (out.vz * 0x19) >> 2; /* stored before the position update */
        r->f1C = r->f1C + ((u32)(s32)r->vel_x << 8);
        r->f20 = r->f20 + ((u32)(s32)r->vel_y << 8);
        r->f24 = r->f24 + ((u32)(s32)r->vel_z << 8);
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
        Stg_row_prims_emit((u8 *)r);
        ((St0aRecView *)r)->trail[5] = ((St0aRecView *)r)->trail[4];
        ((St0aRecView *)r)->trail[4] = ((St0aRecView *)r)->trail[3];
        ((St0aRecView *)r)->trail[3] = ((St0aRecView *)r)->trail[2];
        ((St0aRecView *)r)->trail[2] = ((St0aRecView *)r)->trail[1];
        ((St0aRecView *)r)->trail[1] = ((St0aRecView *)r)->trail[0];
        ((St0aRecView *)r)->trail[0] = r->pos;
        ((St0aRecView *)r)->fx.sample_x = r->pos.x;
        ((St0aRecView *)r)->fx.sample_y = r->pos.y;
        ((St0aRecView *)r)->fx.sample_z = r->pos.z;
    }
    if (r->f00 & 1) {
        Nearobj_append_single((u8 *)&r->pos, 0xC0, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, St0a_homing_orb_near_entry_bits[r->f0D] | 0x49000000, 0, 0x80);
    }
    r->f9C = 0;
}

void Stg_ring_rows_emit_fade(u8 *);

/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks Pool_defer_class60_free
 * (0) or the next handler.
 * Slot 3 of the homing orb's f08 table St0a_homing_orb_handlers: fades its colour word over four steps, then frees the record or steps on by f0B. */
void Stg_homing_orb_fade(StgRec *r) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)r->fCC < 4) {
        c = 0x40 - r->fCC * 0x10;
        g = 0xE0 - r->fCC * 0x38;
        r->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        r->f8C = 0x2E000000;
        r->f00 &= 0xFD;
    }
    r->fCC = r->fCC + 1;
    if (r->f0B == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        Stg_ring_rows_emit_fade((u8 *)r);
    }
}

/* Writes to out the unit vector (VectorNormalS) from the record rec to the player (Player_work pos); when any component of the difference lies outside -0x687E..0x687E all three are shifted right by 2 first. Returns out. */
StgPos *Stg_unit_dir_to_player(StgPos *out, StgRec *rec) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)Player_work;

    d.vx = pl->pos.x - rec->pos.x;
    d.vy = pl->pos.y - rec->pos.y;
    d.vz = pl->pos.z - rec->pos.z;
    if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) { /* d.vx, d.vy reread, not cached: a local gives 6 / 15 differing lines (224 -> 212 B) */
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    /* VectorNormalS writes vx, vy, vz only: the fourth halfword copied below is original stack residue */
    PS1_RESIDUE(dir.pad);
    VectorNormalS(&d, &dir);
    *out = *(StgPos *)&dir;
    return out;
}

u32 *Effect_take_sprite_primitive(void);

/* Stg_row_prims_emit: fills six packets taken from Effect_take_sprite_primitive (the game's packet allocator), one per index k = 0..5, with fixed words (+0x04 0x2E80C080,
 * +0x0C 0x3D482080, +0x14 0x2E209F, +0x1C 0x3F80, +0x24 0x3F9F, +0x20 0), the two words at obj + 0xD4 + 8*k and +0xD8 + 8*k copied to +0x08 and +0x10, and
 * the word 0xC0 - 0x18*k at +0x18, so the six packets sit 0x18 apart. What the packet kind and its fields are is not known (the layout looks like a textured quad). */
void Stg_row_prims_emit(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 index;
    u32 entry;

    count = 0;
    do {
        PC_HOOK(key_part, count);
        packet = Effect_take_sprite_primitive();
        index = count & 0xFF;
        packet[1] = 0x2E80C080;
        /* codegen: the entry address is formed as a PS1 address (scaled index first), a pointer add puts the base first */
        entry = index * 8 + PS1_A(obj); /* PS1-layout: six two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D482080;
        packet[5] = 0x2E209F;
        packet[7] = 0x3F80;
        packet[9] = 0x3F9F;
        packet[6] = 0xC0 - index * 0x18;
        packet[8] = 0;
        count += 1;
    } while ((u32)(count & 0xFF) < 6U);
}

extern s16 St0a_ring_emission_rows[][4];
/* Draws the expanding ring: for each of the 24 rows of St0a_ring_emission_rows (start count, radius, angle, height) whose window
 * start < fCC < start + 16 holds, one sprite packet (Effect_take_sprite_primitive) at pos plus the row's shrinking radius turned by
 * its angle (rsin/rcos), brightening for 8 counts; when fCC reaches start + 16 the row ends: f0B counts down and the ring kind's
 * halfword f98 grows by 8. Called by the ring's state step while f0B is non-zero; the z and count arguments are unused. */
void Stg_ring_rows_emit_expand(StgRec *r, u16 unused_z, u8 unused_count) {
    u8 i; /* u8: the asm masks the counter with `andi 0xFF` at each row index and at the `sltiu 0x18` loop test */

    (void)unused_z;
    (void)unused_count;
    for (i = 0; i < 24; i++) {
        s16 phase = r->fCC; /* s16: the asm keeps phase as a halfword (`sh`/`lhu` at sp+0x18, `sll`/`sra` 16); s32: 79 differing lines, 648 B */

        if (St0a_ring_emission_rows[i][0] < phase && phase < St0a_ring_emission_rows[i][0] + 16) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* s16 each (s32: height 46 differing lines, radial 72 (664 B), angle 57): radial's `sll`/`sra` 16 before the mult */
            s16 radial;
            s16 angle;
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            phase = r->fCC - St0a_ring_emission_rows[i][0];
            angle = (St0a_ring_emission_rows[i][2] + phase * 24) & 0xFFF;
            height = St0a_ring_emission_rows[i][3] - phase * (St0a_ring_emission_rows[i][3] / 16);
            radial = St0a_ring_emission_rows[i][1] - phase * (St0a_ring_emission_rows[i][1] / 16);
            if (phase < 8) {
                red = (phase + 1) * 12;
                green = (phase + 1) * 28;
                blue = red;
            } else {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
            }
            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
            point.vy = r->pos.y + height;
            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
            packet[4] = point.vz;
            packet[3] = 0x3d482040;
            packet[7] = 0x3f40;
            packet[9] = 0x3f5f;
            packet[5] = 0x2e205f;
            packet[6] = 0x40;
            packet[8] = 0;
        }
        if (phase == St0a_ring_emission_rows[i][0] + 16) {
            r->f0B--;
            ((StgRingRec *)r)->f98 += 8;
        }
    }
}


/* Draws the fading ring: for each of the 24 rows of St0a_ring_emission_rows (start count, radius, angle, height) with fCC < start + 16, one
 * sprite packet (Effect_take_sprite_primitive) at pos plus the row's radius turned by its angle (rsin/rcos): growing at full colour
 * before the start, then dimming and growing at half speed; f0B counts down as each row ends (fCC == start + 16). Called by the ring's
 * state step (obj is the ring's StgRec). */
void Stg_ring_rows_emit_fade(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    u8 i; /* u8: the asm masks the counter with `andi 0xFF` at each row index and at the `sltiu 0x18` loop test (s32: 85 differing lines, 748 B) */

    for (i = 0; i < 24; i++) {
        if ((u32)r->fCC < (u32)(St0a_ring_emission_rows[i][0] + 16)) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* s16: 45 differing lines as s32 (768 B) */
            s16 radial; /* s16: the asm's `sll`/`sra` 16 before the mult (s32: 49 differing lines, 760 B) */
            s16 angle; /* s16: the asm narrows it with `sll`/`sra` 16 at the join (s32: 34 differing lines, 756 B) */
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            if ((u32)r->fCC < (u32)St0a_ring_emission_rows[i][0]) {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
                angle = St0a_ring_emission_rows[i][2];
                height = (St0a_ring_emission_rows[i][3] / 16) * r->fCC;
                radial = (St0a_ring_emission_rows[i][1] / 16) * r->fCC;
            } else {
                s16 phase = r->fCC - St0a_ring_emission_rows[i][0]; /* s16: the asm sign-extends it (`sll`/`sra` 16) for the colours (s32: 30 differing lines, 760 B) */

                red = 0x60 - phase * 6;
                green = -0x20 - phase * 14;
                blue = red;
                angle = St0a_ring_emission_rows[i][2];
                height = St0a_ring_emission_rows[i][0] * (St0a_ring_emission_rows[i][3] / 16);
                radial = St0a_ring_emission_rows[i][0] * (St0a_ring_emission_rows[i][1] / 16);
                height += phase * (St0a_ring_emission_rows[i][3] / 32);
                radial += phase * (St0a_ring_emission_rows[i][1] / 32);
            }
            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
            point.vy = r->pos.y + height;
            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
            packet[4] = point.vz;
            packet[3] = 0x3d482040;
            packet[7] = 0x3f40;
            packet[9] = 0x3f5f;
            packet[5] = 0x2e205f;
            packet[6] = 0x30;
            packet[8] = 0;
        }
        if (r->fCC == St0a_ring_emission_rows[i][0] + 16) {
            r->f0B--;
        }
    }
}


void St0a_prepare_pose_or_destroy(StgMove *motion);
void St0a_spawn_kind_5_fx_at_actor(StgRec *r);
void St0a_register_woods_homing_object_near(StgRec *);
extern u32 St0a_woods_homing_object_states[];

/* ObjCallR handler (objhdr.h): no result. */
void St0a_woods_homing_object_obj_call(ObjHdr *h) {
    StgPos tmp;

    if (((StgRec *)h)->f08 != 0) {
        St0a_prepare_pose_or_destroy((StgMove *)h);
    }
    PS1_FN(StgFn, St0a_woods_homing_object_states[((StgRec *)h)->f08])((StgRec *)h);
    St0a_register_woods_homing_object_near((StgRec *)h);
    ((StgRec *)h)->f88 = *(s32 *)((u8 *)(StgRec *)h + ((StgRec *)h)->state * 4 + 0xCC); /* PS1-layout: the word at 0xCC + 4 * state */
    tmp = ((StgRec *)h)->pos;
    tmp.y += 0x320;
    PC_HOOK(key_part, 0);
    Shadow_queue_at_ground(&tmp, 0x20, 0x200, 0);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern u8 St0a_woods_homing_object_collision_bounds[];

/* Initializes the Woods homing object's four animation words, pose and initial velocity. Starts
 * its movement and proximity timers, then publishes the setup and plays the spawn sound. */
void Stg_init_woods_homing_object(StgRec *rec) {
    VECTOR scale;
    u8 frame_index;
    u8 *model_block;

    model_block = (u8 *)rec + 0x88; /* PS1-layout: the base the target keeps in s1 for the 0x88 word, the matrix and the copy */
    rec->f00 |= 6;
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
    rec->f78 = PS1_A(St0a_woods_homing_object_collision_bounds);
    frame_index = 0;
    do {
        rec->f03 = frame_index;
        Table_lookup_entry_stage((u8 *)rec, &frame_index);
        *(s32 *)((u8 *)rec + frame_index * 4 + 0xCC) = *(s32 *)model_block; /* PS1-layout: the word at 0xCC + 4 * frame_index */
        frame_index++;
    } while (frame_index < 4);
    rec->pos.w = 0;
    rec->f1C = (u32)(s32)rec->pos.x << 16;
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    *(Bytes8 *)(model_block + 0x24) = *(Bytes8 *)&rec->pos; /* PS1-layout */
    *(s32 *)(model_block + 0x2C) = 0x808080; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, (MATRIX *)(model_block + 4) /* PS1-layout */);
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    ScaleMatrix(&((St0aModelRec *)rec)->mtx, &scale);
    rec->vel_x = (u32)(-rsin(rec->f56) * 5) >> 2;
    rec->vel_y = 0;
    rec->vel_z = (u32)(-rcos(rec->f56) * 5) >> 2;
    rec->accel_x = 0;
    rec->accel_y = -0x180;
    rec->f50 = 0;
    rec->state = 0;
    rec->f08++;
    rec->f0B = (rand() & 7) + 0x14;
    rec->f0C = (rand() & 0x1F) + 0xA;
    rec->f7C = 0;
    St0a_register_woods_homing_object_near(rec);
    Sound_queue_command_at(0xF9, &rec->pos);
}

/* Integrates the Woods homing object's launch velocity and gravity and cycles its first three
 * animation frames. When the launch timer expires, advances to the facing step. */
void Stg_step_woods_homing_object_launch(StgRec *obj) {
    s32 pos_x;
    s32 pos_y;
    s32 pos_z;
    u8 ticks_left; /* a u32/s32 local is 26 differing lines, 268 -> 264 B */

    obj->f1C += (u32)(s32)obj->vel_x << 8;
    obj->f20 += (u32)(s32)obj->vel_y << 8;
    obj->f24 += (u32)(s32)obj->vel_z << 8;
    ticks_left = obj->f0B - 1;
    obj->f0B = ticks_left;
    pos_x = ((St0aRecView *)obj)->fix_x_hi;
    pos_y = ((St0aRecView *)obj)->fix_y_hi;
    pos_z = ((St0aRecView *)obj)->fix_z_hi;
    obj->pos.x = pos_x;
    ((St0aModelRec *)obj)->fAC.x = pos_x;
    obj->pos.y = pos_y;
    obj->fAE = pos_y;
    obj->pos.z = pos_z;
    obj->fB0 = pos_z;
    obj->vel_x = obj->vel_x + obj->accel_x;
    obj->vel_y = obj->vel_y + obj->accel_y;
    obj->vel_z = obj->vel_z + obj->f50;
    if (ticks_left == 0) {
        obj->f08++;
        obj->f0B = (rand() & 0xF) + 0x28;
    }
    obj->state++;
    if (obj->state >= 3) {
        obj->state = 0;
    }
}

/* Turns the Woods homing object toward the player while it cycles its first three animation
 * frames. On timeout, completes the turn and switches to the homing movement step. */
void Stg_step_woods_homing_object_turn(StgRec *obj) {
    SVECTOR *pos;

    pos = (SVECTOR *)&obj->pos;
    obj->f56 += Bearing_step_yaw(pos, (SVECTOR *)((u8 *)(PL_WORK *)Player_work + 0x3A8) /* PS1-layout */, obj->f56 & 0xFFF, 0x40);
    obj->f0B--;
    if (obj->f0B == 0) {
        obj->f08++;
        obj->f0B = (rand() & 0x1F) + 0x64;
        obj->f56 += Bearing_step_yaw(pos, (SVECTOR *)((u8 *)(PL_WORK *)Player_work + 0x3A8) /* PS1-layout */, obj->f56 & 0xFFF, 0x800);
    }
    obj->state++;
    if (obj->state >= 3) {
        obj->state = 0;
    }
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 2) {
        Sound_queue_command_at(0xFA, &obj->pos);
    }
}

/* Steers the object toward the player and updates its X/Z velocity and rounded position. On
 * timeout or when the player is close enough, resets the timer and advances the object to its
 * next mode. */
void Stg_step_woods_homing_object(StgRec *obj) {
    s32 radius;

    obj->f56 += Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)((u8 *)(PL_WORK *)Player_work + 0x3A8) /* PS1-layout */, obj->f56 & 0xFFF, 0x20);
    obj->vel_x = (u32)(-rsin(obj->f56) * 5) >> 2;
    obj->vel_y = 0;
    obj->vel_z = (u32)(-rcos(obj->f56) * 5) >> 2;
    obj->f1C += (u32)(s32)obj->vel_x << 8;
    obj->f20 += (u32)(s32)obj->vel_y << 8;
    obj->f24 += (u32)(s32)obj->vel_z << 8;
    obj->pos.x = ((St0aRecView *)obj)->fix_x_hi;
    ((St0aModelRec *)obj)->fAC.x = obj->pos.x;
    obj->pos.y = ((St0aRecView *)obj)->fix_y_hi;
    obj->fAE = obj->pos.y;
    obj->pos.z = ((St0aRecView *)obj)->fix_z_hi;
    obj->fB0 = obj->pos.z;
    obj->f0B--;
    radius = obj->f0C * 4;
    if (obj->f0B == 0 || (u32)obj->f80 < (u32)(radius * radius)) {
        obj->f0B = 0xF0;
        obj->vel_x = 0;
        obj->vel_y = 0;
        obj->vel_z = 0;
        obj->accel_x = 0;
        obj->accel_y = 0x180;
        obj->f50 = 0;
        obj->f08++;
        Sound_queue_command_at(0xFB, &obj->pos);
    }
    obj->state++;
    if (obj->state >= 3) {
        obj->state = 0;
    }
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 2) {
        Sound_queue_command_at(0xFA, &obj->pos);
    }
}

void Hit_queue_target(u8 *rec);

/* Projectile step: adds f44/f46/f48 shifted left 8 to f1C/f20/f24, stores the high halfwords of those into pos and the halfwords at
 * +0xAC/+0xAE/+0xB0, adds f4C/f4E/f50 to f44/f46/f48 and caps f46 at 0x3200. Counts
 * f0B down; at 0 it calls St0a_spawn_kind_5_fx_at_actor and releases the record (Pool_defer_class60_free), otherwise sets state 3 and calls Hit_queue_target.
 * Functest st0a_St0a_step_homing_object_fall. */
/* FAKEMATCH(ps1-split, parked-const, edited body): the high halves of f1C/f20/f24 through PS1_GET_WORD_HI_U16 (R1, user 2026-11-19); the f46 cap parked in a local with no loop (D4, refused 2026-11-04) */
void St0a_step_homing_object_fall(StgRec *rec) {
    /* device: const local without a loop (D4), refused 2026-11-04 */
    s32 cap = 0x3200; /* the most f46 (the Y velocity) may reach; not const: const breaks the match */
    s32 tx;
    s32 ty;
    s32 tz;

    rec->f1C += (u32)(s32)rec->vel_x << 8;
    rec->f20 += (u32)(s32)rec->vel_y << 8;
    rec->f24 += (u32)(s32)rec->vel_z << 8;
    /* the new position is published before the velocities step: pos and +0xAC..+0xB0 show this frame's position */
    tx = PS1_GET_WORD_HI_U16(rec->f1C);
    ty = PS1_GET_WORD_HI_U16(rec->f20);
    tz = PS1_GET_WORD_HI_U16(rec->f24);
    rec->pos.x = tx;
    STG_SET_BYTE_PAIR_HALF(rec->anim_id, rec->prev_anim_id, tx);
    rec->pos.y = ty;
    rec->fAE = ty;
    rec->pos.z = tz;
    rec->fB0 = tz;
    rec->vel_x = rec->vel_x + rec->accel_x;
    rec->vel_y = rec->vel_y + rec->accel_y;
    rec->vel_z = rec->vel_z + rec->f50;
    if (rec->vel_y > cap) {
        rec->vel_y = cap;
    }
    rec->f0B--;
    if (rec->f0B == 0) {
        St0a_spawn_kind_5_fx_at_actor(rec);
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->state = 3;
    Hit_queue_target((u8 *)rec);
}

/* If (fC4 & 0x1A000000) is nonzero, Contact_probe_actor(rec) != 0 or f7C != 0: St0a_spawn_kind_5_fx_at_actor(rec),
 * Pool_defer_class60_free(rec) and return. Otherwise fix2 = fix, pos2 = pos, and the matrix at rec + 0x8C =
 * RotMatrixYXZ(rot) scaled by (0x200, 0x200, 0x200) with ScaleMatrix. */
void St0a_prepare_pose_or_destroy(StgMove *motion) {
    VECTOR vec;
    MATRIX *mtx;

    if ((((StgRec *)motion)->fC4 & 0x1A000000) || (Contact_probe_actor((u8 *)motion) != 0) || (((StgRec *)motion)->f7C != 0)) {
        St0a_spawn_kind_5_fx_at_actor((StgRec *)motion);
        Pool_defer_class60_free((u8 *)motion);
        return;
    }
    motion->fix2 = motion->fix;
    motion->pos2 = motion->pos;
    mtx = &((St0aModelRec *)motion)->mtx;
    RotMatrixYXZ((SVECTOR *)&motion->rot, mtx);
    /* Matching form: the scale vector is stored z, y, x (x, y, z order changes three store instructions). */
    vec.vz = 0x200;
    vec.vy = 0x200;
    vec.vx = 0x200;
    ScaleMatrix(mtx, &vec);
}


/* Nearobj_append_single (record + 0x14, 0x20, 0, 0x8000, f01, record + 0xC4, 0x04000005, 0, 0). */
void St0a_register_woods_homing_object_near(StgRec *r) {
    Nearobj_append_single((u8 *)&r->pos, 0x20, 0, 0x8000, r->f01, (u8 *)r + 0xC4 /* PS1-layout */, 0x04000005, 0, 0);
}

/* Pool_take_small_effect () gives an effect record; when it is not NULL: kind = 5, f2 = 0x80, f3 = 0x42, f38 = the 8 bytes at record + 0x14. */
void St0a_spawn_kind_5_fx_at_actor(StgRec *r) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        *(Bytes8 *)&fx->pos = *(Bytes8 *)&r->pos;
    }
}

extern u32 St0a_throwable_handlers[];
/* An object handler (row of D_8011A5D4): runs the state handler (the row St0a_throwable_handlers by byte +8), steps the animation frame +0xF (0..5) unless flag 1 of byte +3 is set and, with the flag
 * clear, starts the effect Nearobj_append_single at the three halfwords +0x90 (0x4000 when the state +0xA is set, else 0x8000) and calls Hit_queue_target, then Shadow_queue_actor.
 * The same function as st00's Stg_throwable_run (identical asm: tools/families.py).
 * The throwable object's per-frame wrapper: runs its five-entry handler row St0a_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    u16 at[4]; /* the fourth halfword stands for the original's unwritten stack padding: Nearobj_append_single reads eight bytes */

    PS1_FN(StgFn, St0a_throwable_handlers[r->f08])(r);
    /* NEEDED: caching `r->f03` in a local gives 9 differing lines, size 296 -> 276 B (formlint). */
    if (!(r->f03 & 1)) {
        r->f0F++;
    }
    if ((s8)r->f0F == 6) {
        r->f0F = 0;
    }
    at[0] = ((St0aRecView *)r)->fx.sample_x;
    at[1] = ((St0aRecView *)r)->fx.sample_y;
    at[2] = ((St0aRecView *)r)->fx.sample_z;
    if (!(r->f03 & 1)) { /* kept as a reread: a cached local changes 9 lines (296 -> 276 bytes) */
        if (r->state != 0) {
            Nearobj_append_single((u8 *)at, 0x20, 0, 0x4000, r->f01, (u8 *)r + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            Nearobj_append_single((u8 *)at, 0x20, 0, 0x8000, r->f01, (u8 *)r + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        Hit_queue_target((u8 *)r);
    }
    Shadow_queue_actor((u8 *)r, 0x3C, 0x200, 0);
}

extern u16 St0a_launched_mask80_shape_u[];
extern u16 St0a_launched_mask80_shape_v[];
extern u16 St0a_launched_shape_u[];
extern u16 St0a_launched_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *rec);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St0a_launched_mask80_shape_u with flag 0x80 of byte +3, else St0a_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's func_8010F47C (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_throwable_break, Stg_throwable_draw_still (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame has these 16 bytes */

    r->f0B = 0;
    r->state = 0;
    r->f0C = 0;
    r->f0E = 0;
    r->f0F = 0;
    r->f7C = 0;
    r->vel_x = (u32)(-rsin(r->f64) * r->f9C) >> 4;
    r->vel_y = -r->fA0 << 8;
    r->vel_z = (u32)(-rcos(r->f64) * r->f9C) >> 4;
    r->accel_x = 0;
    r->f50 = 0;
    r->f9C = 0;
    r->f88 = 0x3D48000E;
    r->accel_y = 0x200;
    r->f8C = 0x2C808080;
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    ((StgMove *)r)->fix2.x = r->f1C - ((u32)r->vel_x << 10);
    ((StgMove *)r)->fix2.y = r->f20;
    ((StgMove *)r)->fix2.z = r->f24 - ((u32)r->vel_z << 10);
    Math_round_fixed_to_s16(((StgMoveArr *)r)->fix2.values, ((StgMoveArr *)r)->pos2.values);
    r->f78 = 0;
    if (r->f03 & 0x80) {
        /* kept as written: reread `r->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        ((St0aRecView *)r)->fx.f96 = St0a_launched_mask80_shape_u[*(s8 *)&r->f0F * 2];
        ((St0aRecView *)r)->fx.f97 = St0a_launched_mask80_shape_v[*(s8 *)&r->f0F * 2];
    } else {
        ((St0aRecView *)r)->fx.f96 = St0a_launched_shape_u[*(s8 *)&r->f0F * 2];
        ((St0aRecView *)r)->fx.f97 = St0a_launched_shape_v[*(s8 *)&r->f0F * 2];
    }
    ((St0aRecView *)r)->fx.base_radius = 0x20;
    r->f74 = 1;
    r->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(r)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        r->f08 = 3;
        r->f0D = 0;
    }
    ((St0aRecView *)r)->fx.sample_x = r->pos.x;
    ((St0aRecView *)r)->fx.sample_y = r->pos.y - 0x10;
    ((St0aRecView *)r)->fx.sample_z = r->pos.z;
    r->f0E &= 0xFB;
    r->f08++;
}

void Stg_integrate_clamped_velocity(StgRec *rec);
void Stg_throwable_set_break_fx(StgRec *r, StgFx *effect);
/* The per-frame step of a thrown piece (stage 0a; the object is unknown). Bit 0x20000000 of the hit word f9C launches it (velocity f44/f48 from the player heading, f46 = -0x1000, state 1); a hit
 * word with 0x1C000000 (state 1) or 0x1A000000 (state 0), or the flag f7C, makes it spawn an effect (Stg_throwable_set_break_fx) and removes it (Pool_defer_class60_free). Otherwise it saves its
 * positions, sets the colour word 0x2C808080 and the two colour bytes from a table by the signed f0F (bit 0x80 of f03 picks the table), steps the motion (Stg_integrate_clamped_velocity,
 * Math_round_fixed_to_s16 for both positions), ends after 0x96 frames or on a hit (state 3) and saves its rounded position at 0x90..0x94 (y raised by 0x10). The matching form keeps
 * the gotos (the spawn block sits before the step body), an unused 0x18-byte frame local and the permuter's empty loop. */
#define FX(o) ((StgFxView *)((u8 *)(o) + 0x8C)) /* PS1-layout */
void Stg_throwable_fly(StgRec *obj);
/* Updates an object that a hit can launch along the player's heading.
 * On release, spawns its effect and frees the record. Otherwise saves
 * the position, integrates velocity and updates the effect position.
 * Same body as st00's Stg_throwable_fly (tools/families.py).
 * Slot 1 of the throwable's handler row St0a_throwable_handlers: its flight after a launch: integrates the velocity until a bounce or the f0C timeout moves it to slot 3; a 0x20000000 hit kicks it again, other hits end it. */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_throwable_fly(StgRec *r) {
    s32 pad[6]; /* unused: the original's frame has these 24 bytes */
    u32 f = r->f9C;
    StgFx *fx;

    if (f & 0x20000000) {
        r->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        r->vel_y = -0x1000;
        r->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        r->state = 1;
        r->f9C = 0;
    } else if (r->state != 0) {
        if (!(f & 0x1C000000)) {
            goto cont;
        }
        goto hit;
    } else if (f & 0x1A000000) {
        goto hit;
    }
cont:
    r->f9C = 0;
    if (!(r->f03 & 1)) {
        if (r->f7C != 0) {
hit:
            r->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                Stg_throwable_set_break_fx(r, fx);
            }
            r->f00 = 0;
            Pool_defer_class60_free((u8 *)r);
            return;
        }
    } else {
        r->f7C = 0;
    }
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = r->pos;
    r->f8C = 0x2C808080;
    if (r->f03 & 0x80) {
        /* kept as written: reread `r->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        ((StgEffectMotionRec *)r)->shape_u = St0a_launched_mask80_shape_u[(s8)r->f0F * 2];
        ((StgEffectMotionRec *)r)->shape_v = St0a_launched_mask80_shape_v[(s8)r->f0F * 2];
    } else {
        ((StgEffectMotionRec *)r)->shape_u = St0a_launched_shape_u[(s8)r->f0F * 2];
        ((StgEffectMotionRec *)r)->shape_v = St0a_launched_shape_v[(s8)r->f0F * 2];
    }
    Stg_integrate_clamped_velocity(r);
    Math_round_fixed_to_s16(((StgMoveArr *)r)->fix2.values, ((StgMoveArr *)r)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout */
    if ((s16)Stg_throwable_hit_bounce(r)) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        r->f08 = 3;
        r->f0D = 0;
    }
    if ((u8)r->f0C >= 0x96) {
        r->f08 = 3;
        r->f0D = 0;
    } else {
        r->f0C++;
    }
    ((StgEffectMotionRec *)r)->effect_x = r->pos.x;
    ((StgEffectMotionRec *)r)->effect_y = r->pos.y - 0x10;
    ((StgEffectMotionRec *)r)->effect_z = r->pos.z;
    r->f76 = 0;
}
#undef FX

/* Copies the halfwords at +0x1E/+0x22/+0x26 to pos and to the view's f90/f92/f94; sets f88 = 0x3D48000E, view f8C =
 * 0x2C808080 and f98 = 0x20; view f96/f97 = St0a_launched_mask80_shape_u/St0a_launched_mask80_shape_v (f03 mask 0x80 set) or St0a_launched_shape_u/St0a_launched_shape_v, at
 * (s8)f0F * 2. A record from Pool_take_small_effect, when it returns one, goes to Stg_throwable_set_break_fx; then f00 = 0 and
 * Pool_defer_class60_free(r). */
#define FX(o) ((StgFxView *)((u8 *)(o) + 0x8C)) /* PS1-layout
 * Slot 2 of the throwable's handler row St0a_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *r) {
    s32 tx;
    s32 ty;
    s32 tz;
    StgFx *spawned;
    /* unused frame slot shared with the sibling functions Stg_step_woods_partner_descent, Stg_throwable_launch, Stg_throwable_draw_still (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    tx = ((St0aRecView *)r)->fix_x_hi;
    ty = ((St0aRecView *)r)->fix_y_hi;
    tz = ((St0aRecView *)r)->fix_z_hi;
    r->f88 = 0x3D48000E;
    FX(r)->f8C = 0x2C808080;
    r->pos.x = tx;
    FX(r)->sample_x = tx;
    r->pos.y = ty;
    FX(r)->sample_y = ty;
    r->pos.z = tz;
    FX(r)->sample_z = tz;
    /* f0F is read again for each table byte, as the original does: caching it in a local changes 20 lines and shrinks the function from 268 to 248 bytes */
    if (r->f03 & 0x80) {
        FX(r)->f96 = St0a_launched_mask80_shape_u[(s8)r->f0F * 2];
        FX(r)->f97 = St0a_launched_mask80_shape_v[(s8)r->f0F * 2];
    } else {
        FX(r)->f96 = St0a_launched_shape_u[(s8)r->f0F * 2];
        FX(r)->f97 = St0a_launched_shape_v[(s8)r->f0F * 2];
    }
    FX(r)->base_radius = 0x20;
    spawned = (StgFx *)Pool_take_small_effect();
    if (spawned != NULL) {
        Stg_throwable_set_break_fx(r, spawned);
    }
    r->f00 = 0;
    Pool_defer_class60_free((u8 *)r);
}
#undef FX

/* Updates an object that a hit can launch along the player's heading.
 * Steps clamped velocity and flashes the colour while active. On a hit
 * or expiry, starts the effect and releases the record.
 * Same body as st00's Stg_step_launched_object_blink_out (tools/families.py).
 * Slot 3 of the throwable's handler row St0a_throwable_handlers (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *r) {
    s32 pad[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (r->f9C & 0x20000000) {
        r->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        r->vel_y = -0x1000;
        r->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        r->state = 1;
        r->f08 = 1;
        r->accel_x = 0;
        r->accel_y = 0x200;
        r->f50 = 0;
        r->f9C = 0;
    } else if (r->state != 0) {
        if (r->f9C & 0x1C000000) {
            r->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(r, fx);
            }
            r->f00 = 0;
            Pool_defer_class60_free((u8 *)r);
            return;
        }
    } else if (r->f9C & 0x1A000000) {
        r->f9C = 0;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(r, fx);
        }
        r->f00 = 0;
        Pool_defer_class60_free((u8 *)r);
        return;
    }
    r->f9C = 0;
    if (r->vel_x != 0 || r->vel_y != 0 || r->vel_z != 0) {
        if (r->f03 & 0x80) {
            /* kept as written: reread `r->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)r)->shape_u = St0a_launched_mask80_shape_u[(s8)r->f0F * 2];
            ((StgEffectMotionRec *)r)->shape_v = St0a_launched_mask80_shape_v[(s8)r->f0F * 2];
        } else {
            ((StgEffectMotionRec *)r)->shape_u = St0a_launched_shape_u[(s8)r->f0F * 2];
            ((StgEffectMotionRec *)r)->shape_v = St0a_launched_shape_v[(s8)r->f0F * 2];
        }
    }
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = r->pos;
    Stg_integrate_clamped_velocity(r);
    Math_round_fixed_to_s16(((StgMoveArr *)r)->fix2.values, ((StgMoveArr *)r)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(r);
    ((StgEffectMotionRec *)r)->effect_x = r->pos.x;
    ((StgEffectMotionRec *)r)->effect_y = r->pos.y - 0x10;
    ((StgEffectMotionRec *)r)->effect_z = r->pos.z;
    if (r->f0D < 0x1E) {
        if (r->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (r->f0D & m) {
            if ((u8)r->f8C == 0xFF) {
                r->f8C = 0x2C808080;
            } else {
                r->f8C = 0x2CFFFFFF;
            }
        }
        r->f0D = r->f0D + 1;
    } else {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(r, fx);
        }
        r->f00 = 0;
        Pool_defer_class60_free((u8 *)r);
    }
}

typedef struct {
    u32 w[4];
} Words16; /* a 16-byte word copy unit: the struct assignment loads all four words, then stores them */
PS1_LAYOUT(Words16, 0x10);

/* Init. f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, the byte at +0x76 = 0; Math_round_fixed_to_s16 (+0x1C, pos); the view at +0x8C gets f90, f92 and f94 = pos x, y - 0x10 and z; the 16 bytes at +0x1C are copied to +0x34 and pos to +0x2C; f96 and f97 come from St0a_launched_mask80_shape_u and St0a_launched_mask80_shape_v (mask 0x80 set in f03) else from St0a_launched_shape_u and St0a_launched_shape_v, indexed by (s8) f0F * 2; f98 = 0x20; mask 2 set in f00.
 * Slot 4 of the throwable's handler row St0a_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_step_woods_partner_descent, Stg_throwable_launch, Stg_throwable_break (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger */

    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->f7C = 0;
    r->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    /* the saved halfwords are stored x, y, z */
    ((St0aRecView *)r)->fx.sample_x = r->pos.x;
    ((St0aRecView *)r)->fx.sample_y = r->pos.y - 0x10;
    ((St0aRecView *)r)->fx.sample_z = r->pos.z;
    *(Words16 *)((u8 *)r + 0x34) = *(Words16 *)((u8 *)r + 0x1C); /* PS1-layout: the 16-byte copy of the fix block 0x1C..0x28 */
    ((StgMove *)r)->pos2 = r->pos; /* the copy of the position at +0x2C */
    /* f0F is read again from the record for each table entry: caching it in a local changes 13 lines and shrinks the function from 332 to 300 bytes */
    if (r->f03 & 0x80) {
        ((St0aRecView *)r)->fx.f96 = St0a_launched_mask80_shape_u[(s8)r->f0F * 2];
        ((St0aRecView *)r)->fx.f97 = St0a_launched_mask80_shape_v[(s8)r->f0F * 2];
    } else {
        ((St0aRecView *)r)->fx.f96 = St0a_launched_shape_u[(s8)r->f0F * 2];
        ((St0aRecView *)r)->fx.f97 = St0a_launched_shape_v[(s8)r->f0F * 2];
    }
    ((St0aRecView *)r)->fx.base_radius = 0x20;
    r->f00 = r->f00 | 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 Contact_move_actor(u8 *);
extern s8 Game_stage[];
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* Collision response; returns 1 when it comes to rest, else 0. hit = Contact_move_actor (record); when it is not 0: with mask 0x1000 in hit, when |f46| <= 0xA00 ret = 1 and f44, f46, f48, f4C, f4E and f50 = 0, else f46 = |f46 * 0xA0| >> 8 and f44 and f48 are halved; then, when Game_stage[0] is 0xB and pos.y is -1: Pool_defer_child_effect_free (record), Sound_queue_command_at (0x102, pos), Pool_take_small_effect gives an effect (when it gets one, it gets the block at +0x88 copied to +0x14), then in any case Stg_fill_position_effect_19 (record, effect); else Sound_queue_command_at (0xB3, pos) and, when Pool_take_small_effect gives an effect, one with kind = 1, f2 = 0x83, f3 = 0 and that block. Without mask 0x1000 the effect is made the same way, with the sound only unless Game_stage[0] is 0xB and pos.y is -1. Still when hit is not 0, at the end Contact_reflect_speed (record + 0x44, hit).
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

/* Fills the effect record effect: kind = 5, f2 = 0x80, f3 = 0x42 if r state == 0 else 2, f38 =
 * the position of r. */
void Stg_throwable_set_break_fx(StgRec *r, StgFx *effect) {
    effect->flag = 5;
    effect->kind = 0x80;
    if (r->state == 0) {
        effect->f3 = 0x42;
    } else {
        effect->f3 = 2;
    }
    effect->pos = r->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Fills the effect record effect: kind = 1, f2 = 0x19, f3 = 0, f38 = pos of the record r. */
void Stg_fill_position_effect_19(StgRec *r, StgFx *effect) {
    effect->flag = 1;
    effect->kind = 0x19;
    effect->f3 = 0;
    effect->pos = r->pos;
}

extern u32 St0a_enemy_shot_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0a_enemy_shot_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0a_dispatch_enemy_shot(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0a_enemy_shot_handlers[obj->f08])(obj);
}

/* Init, by f03. f88 = 0x3D08000E, f8C = 0x2C808080, f10 and f78 = 0, mask 0x22 set in f00; pos and the halfwords at +0x90, +0x92 and +0x94 = the halfwords at +0x1E, +0x22 and +0x26; fix2 and pos2 = fix and pos; the bytes at +0x96 = 0xE0 and +0x97 = 0x20, the halfword at +0x98 = 0x20, f0D = 0x14, the halfword at +0x9A = 0. f03 = 3: the halfword at +0x98 = 0x30, f8C = 0x2C8080FF, f0D = 0x28, then as 0. f03 = 0: f08 = 1, f09, state and f0E = 0, f0B = 0x78; f44 = -rsin (f64) * 9 >> 10, f46 = (player f3EA - pos.y) / ((Actor_position_distance (record, player) + 0x24) / 36), f48 = -rcos (f64) * 9 >> 10; f4C, f4E and f50 = 0. f03 = 1: f08 = 2, f0B = 0x3C, f09, state and f0E = 0, f44 = 0x200, f46, f48, f4C, f4E, f50, f54 and f58 = 0, f56 = f64. f03 = 2: f08 = 3, f0B = 0x3C, f09, state, f0E, f46, f48, f4C, f4E, f50, f54 and f58 = 0, f44 = the signed byte f0C * 16, f56 = f64. Then Pool_defer_class60_free (record) when Contact_probe_actor (record) is not 0; f9C = 0; Sound_queue_command_at (0x1AF, pos).
 * Slot 0 of the enemy shot's state table (by f08) St0a_enemy_shot_handlers. */
void Stg_enemy_shot_init(StgRec *r) {
    u32 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)Player_work; /* held in a register across the calls (matching form) */

    r->f88 = 0x3D08000E;
    r->f8C = 0x2C808080;
    r->f10 = 0;
    r->f78 = 0;
    r->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = ((St0aRecView *)r)->fix_x_hi;
    y = ((St0aRecView *)r)->fix_y_hi;
    z = ((St0aRecView *)r)->fix_z_hi;
    r->pos.x = x;
    ((St0aRecView *)r)->fx.sample_x = x;
    r->pos.y = y;
    ((St0aRecView *)r)->fx.sample_y = y;
    r->pos.z = z;
    ((St0aRecView *)r)->fx.sample_z = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    mode = r->f03;
    ((St0aRecView *)r)->fx.f96 = 0xE0;
    ((St0aRecView *)r)->fx.f97 = 0x20;
    ((St0aRecView *)r)->fx.base_radius = 0x20;
    r->f0D = 0x14;
    ((St0aRecView *)r)->fx.frame_phase = 0;
    switch (mode) {
    case 3:
        ((St0aRecView *)r)->fx.base_radius = 0x30;
        r->f8C = 0x2C8080FF;
        r->f0D = 0x28;
        /* fallthrough */
    case 0:
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0;
        r->f0B = 0x78;
        r->f0E = 0;
        r->vel_x = (u32)(-rsin(r->f64) * 9) >> 10;
        r->vel_y = (pl->f3EA - r->pos.y) / ((Actor_position_distance((Pos14 *)r, (Pos14 *)pl) + 0x24) / 36);
        r->vel_z = (u32)(-rcos(r->f64) * 9) >> 10;
        r->accel_x = 0;
        r->accel_y = 0;
        r->f50 = 0;
        break;
    case 1:
        r->f08 = 2;
        r->f0B = 0x3C;
        r->f09 = 0;
        r->state = 0;
        r->f0E = 0;
        r->vel_x = 0x200;
        r->vel_y = 0;
        r->vel_z = 0;
        r->accel_x = 0;
        r->accel_y = 0;
        r->f50 = 0;
        r->rot_x = 0;
        r->rot_z = 0;
        r->f56 = r->f64;
        break;
    case 2:
        r->f08 = 3;
        r->f0B = 0x3C;
        r->f09 = 0;
        r->state = 0;
        r->f0E = 0;
        r->vel_y = 0;
        r->vel_z = 0;
        r->accel_x = 0;
        r->accel_y = 0;
        r->f50 = 0;
        r->rot_x = 0;
        r->rot_z = 0;
        r->vel_x = (s32)((u32)(u8)r->f0C << 24) >> 20;
        r->f56 = r->f64;
        break;
    }
    if (Contact_probe_actor((u8 *)r) != 0) {
        Pool_defer_class60_free((u8 *)r);
    }
    r->f9C = 0;
    Sound_queue_command_at(0x1AF, &r->pos);
}

extern u8 St0a_enemy_shot_frame_bytes_96[];
extern u8 St0a_enemy_shot_frame_bytes_97[];
/* The step of a moving object: keeps the previous fix and pos, counts f0B down and ends the object at 0
 * (Pool_defer_class60_free); otherwise cycles the phase byte 0,2,4,6 (two lookup bytes at +0x96/+0x97, a counter at
 * +0x9A), moves by the velocity and runs Math_round_fixed_to_s16. Every second frame it drops a kind-1 effect at the
 * previous position. When Contact_probe_actor reports a hit or bit 25 of +0x9C is set it sets f08 = 4 and
 * +0x96/+0x97 = 0/0x40; otherwise, with bit 0 of f00, it adds a near-object entry (Nearobj_append_single).
 * The same function as st09's Stg_enemy_shot_fly_aimed (identical asm: tools/families.py).
 * Slot 1 of the enemy shot's state table (by f08) St0a_enemy_shot_handlers. */
void Stg_enemy_shot_fly_aimed(StgRec *rec) {
    StgFx *trail; /* the trail effect (kind 1) dropped every second frame */
    s32 step; /* the next phase of the 0,2,4,6 cycle */

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        if (rec->state == 6) {
            step = 0;
        } else {
            step = rec->state + 2;
        }
        rec->state = step;
        ((St0aRecView *)rec)->fx.f96 = St0a_enemy_shot_frame_bytes_96[(u8)step];
        ((St0aRecView *)rec)->fx.f97 = St0a_enemy_shot_frame_bytes_97[rec->state];
        ((St0aRecView *)rec)->fx.frame_phase = (((St0aRecView *)rec)->fx.frame_phase + 8) & 0x3F;
        ((StgMove *)rec)->fix.x += (u32)(rec->vel_x + rec->accel_x) << 16;
        ((StgMove *)rec)->fix.y += (u32)(s32)rec->vel_y << 16;
        ((StgMove *)rec)->fix.z += (u32)(rec->vel_z + rec->f50) << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        if (*(s8 *)&rec->f0E == 0 || (--*(s8 *)&rec->f0E, *(s8 *)&rec->f0E == 0)) { /* NEEDED: `rec->f0E` is read again at each of its 3 uses, as the original does: a local for it changes 4 differing lines */
            trail = (StgFx *)Pool_take_small_effect();
            if (trail != 0) {
                trail->flag = 1;
                trail->kind = 0xF;
                trail->f3 = 4;
                trail->f0C = 0;
                trail->f1C = ((St0aRecView *)rec)->fx.sample_x;
                trail->f1E = ((St0aRecView *)rec)->fx.sample_y;
                trail->f20 = ((St0aRecView *)rec)->fx.sample_z;
                rec->f0E = 2;
            }
        }
        ((St0aRecView *)rec)->fx.sample_x = rec->pos.x;
        ((St0aRecView *)rec)->fx.sample_y = rec->pos.y;
        ((St0aRecView *)rec)->fx.sample_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((St0aRecView *)rec)->fx.f96 = 0;
        ((St0aRecView *)rec)->fx.f97 = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, ((St0aRecView *)rec)->fx.base_radius + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}


/* Per-frame handler, same body as Stg_enemy_shot_fly_kind2. pos2 and fix2 = pos and fix; f0B counts down and at 0 Pool_defer_class60_free (record). Otherwise state steps by 2 and wraps to 0 after 6; the view at +0x8C gets f96 and f97 = St0a_enemy_shot_frame_bytes_96[state] and St0a_enemy_shot_frame_bytes_97[state], f9A = (f9A + 8) & 0x3F; Actor_move_by_heading (record, f44, f46, f48); the signed byte f0E counts down: when it is 0, or reaches 0 by the decrement, a Pool_take_small_effect effect (when not NULL) gets kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E and f20 = the view's f90, f92 and f94, and f0E = 2; then the view's f90, f92 and f94 = pos. When Contact_probe_actor (record) is not 0 or the word at +0x9C has mask 0x02000000: f08 = 4, the view's f96 = 0 and f97 = 0x40; else when f00 has mask 1: Nearobj_append_single (pos, view f98 + 0x10, 0, 0xA000, f01, +0x9C, f0D | 0x08000000, 0, 0x80). The word at +0x9C = 0.
 * Slot 2 of the enemy shot's state table (by f08) St0a_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind1(StgRec *r) {
    StgFx *fx;
    s8 cnt;
    s8 dec; /* matching: the countdown locals cnt and dec stay signed bytes (widening them separately changes ten or thirteen listing lines and shrinks the function by 4 or 12 bytes) */
    u32 st;
    s32 nst;

    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    /* NEEDED (formlint plain variants): f0B is read again after the store, as the original: caching it in a local of its type changes 11 lines, 536 -> 528 B. */
    r->f0B = r->f0B - 1;
    if (r->f0B == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        st = r->state;
        if (st == 6) {
            nst = 0;
        } else {
            nst = st + 2;
        }
        r->state = nst;
        ((St0aRecView *)r)->fx.f96 = St0a_enemy_shot_frame_bytes_96[r->state];
        ((St0aRecView *)r)->fx.f97 = St0a_enemy_shot_frame_bytes_97[r->state];
        ((St0aRecView *)r)->fx.frame_phase = (((St0aRecView *)r)->fx.frame_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
        cnt = *(s8 *)&r->f0E;
        if (cnt == 0 || (dec = cnt - 1, *(s8 *)&r->f0E = dec, dec == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St0aRecView *)r)->fx.sample_x;
                fx->f1E = ((St0aRecView *)r)->fx.sample_y;
                fx->f20 = ((St0aRecView *)r)->fx.sample_z;
                r->f0E = 2;
            }
        }
        ((St0aRecView *)r)->fx.sample_x = r->pos.x;
        ((St0aRecView *)r)->fx.sample_y = r->pos.y;
        ((St0aRecView *)r)->fx.sample_z = r->pos.z;
    }
    if (Contact_probe_actor((u8 *)r) != 0 || (r->f9C & 0x02000000)) {
        r->f08 = 4;
        ((St0aRecView *)r)->fx.f96 = 0;
        ((St0aRecView *)r)->fx.f97 = 0x40;
    } else if (r->f00 & 1) {
        Nearobj_append_single((u8 *)&r->pos, ((St0aRecView *)r)->fx.base_radius + 0x10, 0, 0xA000, r->f01, (u8 *)r + 0x9C, r->f0D | 0x08000000, 0, 0x80); /* PS1-layout */
    }
    r->f9C = 0;
}

/* Per-frame handler, same body as Stg_enemy_shot_fly_kind1: see there.
 * Slot 3 of the enemy shot's state table (by f08) St0a_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind2(StgRec *r) {
    StgFx *fx;
    s8 cnt; /* matching: the countdown locals cnt and dec stay signed bytes (widening them separately changes ten or thirteen listing lines and shrinks the function by 4 or 12 bytes) */
    s8 dec; /* matching: the countdown locals cnt and dec stay signed bytes (widening them separately changes ten or thirteen listing lines and shrinks the function by 4 or 12 bytes) */
    s32 st;
    s32 nst;

    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    /* NEEDED (formlint plain variants): f0B is read again after the store, as the original: caching it in a local of its type changes 11 lines, 536 -> 528 B. */
    r->f0B = r->f0B - 1;
    if (r->f0B == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        st = r->state;
        if (st == 6) {
            nst = 0;
        } else {
            nst = st + 2;
        }
        r->state = nst;
        ((St0aRecView *)r)->fx.f96 = St0a_enemy_shot_frame_bytes_96[r->state];
        ((St0aRecView *)r)->fx.f97 = St0a_enemy_shot_frame_bytes_97[r->state];
        ((St0aRecView *)r)->fx.frame_phase = (((St0aRecView *)r)->fx.frame_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
        cnt = *(s8 *)&r->f0E;
        if (cnt == 0 || (dec = cnt - 1, *(s8 *)&r->f0E = dec, dec == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St0aRecView *)r)->fx.sample_x;
                fx->f1E = ((St0aRecView *)r)->fx.sample_y;
                fx->f20 = ((St0aRecView *)r)->fx.sample_z;
                r->f0E = 2;
            }
        }
        ((St0aRecView *)r)->fx.sample_x = r->pos.x;
        ((St0aRecView *)r)->fx.sample_y = r->pos.y;
        ((St0aRecView *)r)->fx.sample_z = r->pos.z;
    }
    if (Contact_probe_actor((u8 *)r) != 0 || (r->f9C & 0x02000000)) {
        r->f08 = 4;
        ((St0aRecView *)r)->fx.f96 = 0;
        ((St0aRecView *)r)->fx.f97 = 0x40;
    } else if (r->f00 & 1) {
        Nearobj_append_single((u8 *)&r->pos, ((St0aRecView *)r)->fx.base_radius + 0x10, 0, 0xA000, r->f01, (u8 *)r + 0x9C, r->f0D | 0x08000000, 0, 0x80); /* PS1-layout */
    }
    r->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later.
 * Slot 4 of the enemy shot's state table (by f08) St0a_enemy_shot_handlers. */
void Stg_enemy_shot_release(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St0a_aimed_shot_handlers[];

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C. */
void Stg_dispatch_and_queue_contact(ObjHdr *h) {
    PS1_FN(StgFn, St0a_aimed_shot_handlers[((StgRec *)h)->f08])((StgRec *)h);
    Hit_queue_target((u8 *)(StgRec *)h);
}

extern u8 St0a_aimed_shot_collision_bounds[];
void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

/* The set-up of a shot (the same function as st05's Stg_shot_init, with a different store order): aim from the player's heading or the shot's own, spread by a random amount, velocity from the unit vector. */
void Stg_shot_init(StgRec *r) {
    SVECTOR rot;
    VECTOR vec;
    MATRIX *mtx;
    s32 x;
    s32 y;
    s32 z;

    r->fC4 = 0;
    *(s32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f78 = PS1_A(St0a_aimed_shot_collision_bounds);
    r->f00 |= 6;
    r->f06 |= 0x20;
    if (r->f03 & 0x40) {
        rot.vx = r->f66;
    } else {
        Nearobj_mask_clear(r->f0D);
        rot.vx = Camera_get_shot_pitch();
    }
    rot.vy = r->f64 & 0xFFF;
    rot.vz = 0;
    if (r->f03 & 0x40) {
        rot.vx += ((rand() & 7) - 4) * 2;
        rot.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (*(s8 *)((u8 *)(PL_WORK *)Player_work + 0x508)) /* PS1-layout */ {
        case 0:
            rot.vx += ((rand() & 3) - 2) * 2;
            rot.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rot.vx += ((rand() & 7) - 4) * 2;
            rot.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rot.vx += ((rand() & 0xF) - 8) * 2;
            rot.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    mtx = &((St0aModelRec *)r)->mtx;
    RotMatrixYXZ(&rot, mtx);
    vec.vy = 0x1000;
    vec.vz = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mtx, &vec);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mtx, &rot, &vec);
    if (!(r->f03 & 0x40) && *(s8 *)((u8 *)(PL_WORK *)Player_work + 0x507) >= 3 /* PS1-layout */) {
        r->vel_x = ((u32)vec.vx * 0xF) >> 1; /* each vec word read in both arms: a local changes 14 lines, 1032 -> 1012 B (formlint) */
        r->vel_y = ((u32)vec.vy * 0xF) >> 1; /* a local: 24 lines, 1004 B */
        r->vel_z = ((u32)vec.vz * 0xF) >> 1; /* a local: 24 lines, 1008 B */
    } else {
        r->vel_x = ((u32)vec.vx * 0x19) >> 2;
        r->vel_y = ((u32)vec.vy * 0x19) >> 2;
        r->vel_z = ((u32)vec.vz * 0x19) >> 2;
    }
    r->accel_x = 0;
    r->accel_y = 0;
    r->f50 = 0;
    r->f7C = 0;
    if (r->f03 & 0x40) {
        r->f1C = (u32)r->f1C + r->vel_x * 0x1C0;
        r->f20 = (u32)r->f20 + r->vel_y * 0x1C0;
        r->f24 = (u32)r->f24 + r->vel_z * 0x1C0;
    }
    x = ((St0aRecView *)r)->fix_x_hi; /* the high halfwords of the fixed-point words */
    y = ((St0aRecView *)r)->fix_y_hi;
    z = ((St0aRecView *)r)->fix_z_hi;
    r->pos.x = x;
    ((St0aModelRec *)r)->fAC.x = x;
    r->pos.y = y;
    r->fAE = y;
    r->pos.z = z;
    r->fB0 = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->fB4 = 0x02808080;
    r->f02 = 0x82;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f02 = 0x2E;
    r->f0B = Weapon_get_slot_range(Player_work, 2);
    r->f08++;
    Stg_shot_fx_spawn(r, 0);
    Stg_near_obj_register(r);
    Sound_queue_command_at(0x120, &r->pos);
}
/* Per-frame step of an aimed shot (shl_02's Shl_update_aimed_shot is the same code).
 * If Contact_probe_and_damage(r, 0) != 0 or f7C != 0: Pool_defer_class60_free(r) if f03 & 0x40 else Pool_defer_child_effect_free(r),
 * then Stg_shot_fx_spawn(r, 1) and return. Otherwise copies f1C, f20, f24, f28 to f34, +0x38, +0x3C,
 * f40 and the position to +0x2C. Then, if the old f0B (u8, decremented either way) is nonzero:
 * f1C, f20, f24 += f44, f46, f48 (sign-extended) << 8; the high halfwords of those three words
 * (+0x1E, +0x22, +0x26) go to pos x, y, z, and to the halfword at +0xAC, fAE and fB0; then
 * Stg_near_obj_register(r). If it was 0: Pool_defer_class60_free(r) if f03 & 0x40 else Pool_defer_child_effect_free(r),
 * with no register call. */
void Stg_update_aimed_shot(StgRec *r) {
    u32 x;
    u32 y;
    u32 z;

    if ((Contact_probe_and_damage((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
        } else {
            Pool_defer_child_effect_free((u8 *)r);
        }
        Stg_shot_fx_spawn(r, 1);
        return;
    }
    r->f34 = r->f1C;
    ((StgMove *)r)->fix2.y = r->f20; /* the words at +0x38 and +0x3C */
    ((StgMove *)r)->fix2.z = r->f24;
    r->f40 = r->f28;
    ((StgMove *)r)->pos2 = r->pos; /* the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        x = ((St0aRecView *)r)->fix_x_hi; /* the high halfwords of the fixed-point words */
        y = ((St0aRecView *)r)->fix_y_hi;
        z = ((St0aRecView *)r)->fix_z_hi;
        r->pos.x = x;
        ((St0aModelRec *)r)->fAC.x = x;
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
            return;
        }
        Pool_defer_child_effect_free((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with Nearobj_append_pair. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (Weapon_get_slot_hit_value(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* Nearobj_append_pair copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = Weapon_get_slot_hit_value(Player_work, 2);
    rel_pos[0] = obj->pos.x * 2 - (u16)((StgMove *)obj)->pos2.x; /* the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - (u16)((StgMove *)obj)->pos2.y;
    rel_pos[2] = obj->pos.z * 2 - (u16)((StgMove *)obj)->pos2.z;
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)&obj->pos, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    }
}

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up st05's Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42.
 * The same function as st05's Stg_shot_fx_spawn (identical asm: tools/families.py). */
void Stg_shot_fx_spawn(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->vel_x; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->vel_y; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->vel_z; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

/* The record at f2C is the parent. f0D counts down; when it is 0 or the parent's f08 is 2: f0D = 0 and f08 advances. The word at +0x18 = f0D * 0x10101 + 0x2E000000; the halfword at +0x24 += (s8) f0F; the halfword at +0x1E += f28. */
void Stg_particle_fade_step(StgRec *r) {
    StgRec *parent = PS1_P(StgRec, r->f2C);
    s32 c;

    r->f0D--;
    if (r->f0D == 0 || parent->f08 == 2) {
        r->f0D = 0;
        r->f08++;
    }
    c = r->f0D;
    ((StgFx *)r)->f18 = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000;
    /* (s8) kept: without it 5 differing lines (140 -> 132 B) (formlint) */
    ((StgFx *)r)->f24 += (s8)r->f0F;
    ((StgFx *)r)->f1E += r->f28;
}

/* Mask 2 set in f00; f08 advances; Stg_particle_fade_step (record). */
void Stg_particle_start(StgRec *r) {
    r->f00 |= 2;
    r->f08++;
    Stg_particle_fade_step(r);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0a_defer_record_48_free_3A48(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St0a_particle_handlers[];

/* Dispatch by f08 through St0a_particle_handlers.
 * The handlers initialize the particle, fade it and defer release. */
void Stg_dispatch_fading_particle_state(StgRec *obj) {
    PS1_FN(StgFn, St0a_particle_handlers[obj->f08])(obj);
}

/* f0B counts up; at 8 a Pool_take_small_effect effect (when not NULL) gets bytes 0 = 1, 3 = 1, 6 = f06, 0xC = 0, 0xD = (rand () & 7) * 2 + 0x40, the halfwords at +0x1C = the record's +0x1C + (rand () & 0xF), +0x1E = its +0x1E, +0x20 = its +0x20 + (rand () & 0xF), the word at +0x14 = 0x3D48004E, the byte at +0x22 = (rand () & 3) * 0x20 + 0x20, +0x23 = 0, the halfword at +0x24 = (s8) f0E, the byte at +0xF = f0F, the word at +0x28 = f28 and the word at +0x2C = the PS1 address of the record; Stg_dispatch_fading_particle_state (effect) runs once per count in the halfword at +0x26 of the record, which is then 0; f0B = rand () & 3. */
void Stg_particle_emitter_step(StgRec *rec) {
    StgFx *p;
    s32 i;
    s32 r;

    if (++rec->f0B == 8) {
        p = (StgFx *)Pool_take_small_effect();
        if (p != NULL) {
            p->flag = 1;
            p->f3 = 1;
            p->mask = rec->f06;
            p->f0C = 0;
            p->f0D = (rand() & 7) * 2 + 0x40;
            p->f1C = ((StgFx *)rec)->f1C + (rand() & 0xF);
            p->f1E = ((StgFx *)rec)->f1E;
            r = rand() & 0xF;
            p->f20 = ((StgFx *)rec)->f20 + r;
            p->f14 = 0x3D48004E;
            p->f22 = (rand() & 3) * 0x20 + 0x20;
            p->f23 = 0;
            p->f24 = (s8)rec->f0E;
            p->f0F = rec->f0F;
            p->f28 = rec->f28;
            p->f2C = PS1_A(rec);
            for (i = 0; i < ((StgFx *)rec)->f26; i++) {
                Stg_dispatch_fading_particle_state((StgRec *)p);
            }
            ((StgFx *)rec)->f26 = 0;
            rec->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (St0a_effect_kind_handlers[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_particle_emitter_run(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        Stg_dispatch_fading_particle_state((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        Stg_particle_emitter_step((StgRec *)h);
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* Makes an effect record with Pool_take_small_effect and returns it (NULL when none). When it gets one: bytes 0 = 1, 2 = 0, 3 = 0, 0xC = 0, 0xE = a, 0xF = b; the halfwords at +0x1C, +0x1E and +0x20 = pos[0..2], the halfword at +0x26 = n; mask 0x20 of byte 6 set when flag is not 0, else cleared; the word at +0x28 = w; then Stg_particle_emitter_step (effect) n times. */
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    StgFx *p = (StgFx *)Pool_take_small_effect();
    s32 i;

    if (p != NULL) {
        p->flag = 1;
        p->kind = 0;
        p->f3 = 0;
        p->f0C = 0;
        p->f0E = a;
        p->f0F = b;
        p->f1C = pos[0];
        p->f1E = pos[1];
        p->f20 = pos[2];
        p->f26 = n;
        if (flag != 0) {
            p->mask |= 0x20;
        } else {
            p->mask &= 0xDF;
        }
        p->f28 = w;
        for (i = 0; i < n; i++) {
            Stg_particle_emitter_step((StgRec *)p);
        }
    }
    return (u8 *)p;
}

extern u32 St0a_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0a_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0a_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0a_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st0a/nonmatchings/shots_and_particles", St0a_sprite_fx_case3_f24_bytes);

INCLUDE_RODATA("asm/us/ovl/st0a/nonmatchings/shots_and_particles", St0a_sprite_fx_case3_f0C_bytes);
