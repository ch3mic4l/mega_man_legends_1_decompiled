#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/st08_subhit.h"
#include "ovl/stgcount.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "gamehelpers.h"
#include "sndseq.h"
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Record_height_probe(u8 *arg0);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u16 Game_stage;
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work[];
void Stg_update_score_scene(void *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St08_pool_20_handler_rows[];
extern u8 St08_pool_40_handler_rows[];
extern u8 St08_pool_60_handlers[];
extern u8 St08_effect_kind_handlers[];
extern u8 St08_pool_C0_handlers[];
extern u8 St08_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Sce_flag_clear(u32);
void Scene_clear_spawned_actor_tracking(void);
void Scene_update_paired_slot_flags(s32, s32, s32);
void Scene_apply_area_lock_rows(u8 *, u8 *);
s32 Sce_flag_test(u32 arg0);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St08_scene_lock_slot_ids;
extern StgEnt8 St08_scene_lock_rows[];
void St08_setup_area_locks(void);
extern u8 D_800989F8[];
extern u32 St08_area_handler_rows[];
extern u32 St08_area_handlers_flag_1FF_clear[];
typedef s32 StgFnR(StgRec *);
void Stg_area_handler_run(void);
void St08_unlock_museum_door_on_flag_225_or_37(StgRec *arg0);
void Stg_area_step_mark_done(StgRec *arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C3570;
extern s8 D_800C3571;
void St08_set_stage_entry_request(s8 arg0, s8 arg1, s16 arg2, s16 arg3, u16 arg4);
void Scene_spawn_list(void *);
extern u8 St08_area_5_spawn_list[];
void St08_spawn_list_set_FF_2FC8_5(StgRec *arg0);
extern u8 St08_area_1_spawn_list[];
void St08_spawn_list_set_FF_2FE0_1(StgRec *arg0);
void St08_spawn_list_set_FF_2FF8_1(StgRec *arg0);
void St08_spawn_list_set_FF_3010_1(StgRec *arg0);
void St08_spawn_list_set_FF_3028_1(StgRec *arg0);
s32 St08_flag_1FF_set_with_flag_22F(StgRec *arg0);
extern u8 St08_area_1_spawn_flags_22E_22F;
extern u8 St08_area_1_spawn_flag_55;
u8 *Scene_spawn_preserving_slot(u8 *);
s32 St08_flag_1FF_set_with_flag_7E6(StgRec *arg0);
void Scene_add_fade_step(s32);
extern u8 St08_area_5_spawn_flag_234_clear[];
extern u8 St08_area_5_spawn_flag_234_set[];
extern u8 St08_area_5_spawn_pair[];
s32 St08_flag_1FF_set_with_flag_233_spawns(StgRec *arg0);
s32 Stg_flag_1FF_set(StgRec *arg0);
void St08_set_uptown_entry_request(s16 arg0, s16 arg1, s16 arg2, s16 arg3);
typedef struct {
    u8 flag; /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 kind; /* 0x02 */
    u8 f3;   /* 0x03 */
} St08Obj;
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
void St08_place_player_at_saved_pose(s32, s32, s32, s32);
void Stg_spawn_score_scene_objects(void);
void St08_update_score_scene_1F84(void *arg0);
extern u32 St08_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Fade_start_task(u32);
void St08_step_scene_script_skippable(StgRec *arg0);
void St08_idle_fade_cue(StgRec *arg0);
void Scene_advance_script_record();
extern s16 Fade_timer;
void St08_fade_and_advance_scene_script(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 D_800B5206[];
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 Player_work_saved_pos;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern s8 D_80118514;
s32 Actor_end_check(u8 *);
void Stg_setup_painter_scene(StgRec *arg0);
extern u32 St08_painter_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
extern u32 St08_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St08_idle_state_handlers[];
void Stg_dispatch_state(StgRec *arg0);
extern u8 St08_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St08_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St08_near_mode1_delays[][16];
extern u8 St08_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St08_near_mode1_turn_delays[];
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
extern u32 St08_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St08_near_mode2_delays[][16];
extern u8 St08_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St08_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St08_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St08_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St08_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St08_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St08_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St08_near_walk_speeds[];
extern u32 St08_paired_mover_states[];
void Stg_paired_mover_run(StgRec *arg0);
typedef struct {
    u8 b[8];
} StgBytes8; /* unaligned-capable 8-byte copy unit */
void St08_add_actor_near_entry_raised(StgRec *arg0, StgSubHit *arg1);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void St08_init_react_or_slide_actor(StgRec *arg0);
extern u32 St08_react_or_slide_states[];
void Stg_react_or_slide_run(StgRec *arg0);
extern u32 St08_inward_slide_states[];
void Stg_inward_slide_run(StgRec *arg0);
extern u32 St08_scene_mover_run_handlers[];
void Stg_run_scene_object_until_phase_B_a(ObjHdr *h);
typedef void StgFnRecU32(StgRec *, u32);
extern u32 St08_actor_slot_handlers[];
void Stg_actor_slot_run(ObjHdr *h);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St08_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void St08_init_fade_message_actor(StgRec *);
void St08_step_actor_motion_with_fade_message(StgRec *arg0);
extern u32 St08_introduction_actor_states[];
typedef void StgFnPA(StgRec *, u32);
void Actor_anim_tick_b(void *);
void Stg_state_dispatch_frame_update_b(ObjHdr *arg0);
void St08_init_introduction_actor(StgRec *arg0);
void Stg_leash_obj_wander(StgRec *arg0, u32 arg1);
void Stg_leash_obj_release(StgRec *h, u32 arg1);
void Stg_leash_obj_pick_wander(StgRec *arg0);
/* One 0x3C0-byte slot of the 16-slot pool at D_8009F108 (PS1-layout): the signed byte at 0 (zero when the slot is free) and the
 * byte at 2 (0x50 for the slot this routine looks for); the rest is not understood yet. */
typedef struct {
    s8 f0;
    u8 f1;
    u8 f2;
    u8 pad3[0x3BD];
} StgPoolSlot0;
PS1_LAYOUT(StgPoolSlot0, 0x3C0);
extern StgPoolSlot0 D_8009F108[];
StgPoolSlot0 *St08_find_actor_kind_50(void);
void Actor_anim_tick_b(void *rec);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void St08_step_painter_move_and_anim(StgRec *arg0);
extern u32 St08_painter_mode1_states[];
void Stg_animated_object_mode1_run(StgRec *arg0);
void St08_defer_record_3C0_free_857C(StgRec *h);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 St08_painter_handlers[];
void Stg_actor_run_state_queue_shadow(ObjHdr *h);
void St08_defer_record_3C0_free_88EC(StgRec *arg0);
void Stg_walker_enter_step(StgRec *arg0);
extern u32 St08_track_actor_handlers[];
void Stg_dispatch_track_actor_state(ObjHdr *arg0);
void Stg_track_actor_tilt_to_ground(StgRec *, s32);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St08_track_actor_mode_handlers[];
void Stg_track_actor_step(StgRec *arg0);
void St08_defer_record_10C_free_9B1C(StgRec *arg0);
void Stg_idle_track_actor_3(StgRec *arg0);
extern u8 D_80113FEC[];
void St08_init_eighth_scale_actor(StgRec *arg0, u32 arg1);
void St08_idle_eighth_scale_actor_1(StgRec *h, u32 arg1);
void St08_defer_record_10C_free_A8F0(StgRec *h, u32 arg1);
extern u32 St08_route_and_facing_actor_subtypes[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void St08_defer_record_10C_free_AD74(StgRec *arg0);
extern u32 St08_facing_actor_handlers[];
void Stg_facing_actor_run(StgFx *arg0);
void St08_defer_record_10C_free_BC9C(StgRec *arg0);
void St08_add_struck_object_near_entry(StgRec *arg0);
extern u32 St08_struck_object_handlers[];
void Stg_run_scene_object_until_phase_B_b(ObjHdr *h);
void St08_add_thrown_object_near_entry(StgRec *arg0);
extern u32 St08_trial_thrown_object_handlers[];
typedef void StgObjFn(StgRec *, u8 *);
void St08_run_trial_thrown_object(ObjHdr *h);
extern u32 St08_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St08_event_object_handlers[];
void Stg_step_and_queue_near_entry(ObjHdr *h);
extern u32 St08_event_object_mode_handlers[];
void Stg_event_object_run(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 St08_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
extern u32 St08_award_a_subtype_handlers[];
void Stg_award_a_update(StgRec *arg0);
void Pool_defer_classE0_free(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 St08_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
extern u32 St08_award_b_handlers[];
void Stg_award_b_update(ObjHdr *h);
void Stg_award_b_end(StgRec *arg0);
extern u32 St08_route_group_handlers[];
void Stg_stage_slots_run(ObjHdr *arg0);
extern StgCountEnt St08_route_group_counts[];
extern u32 St08_route_group_actors[];
void Stg_group_release_members(StgRec *arg0);
void Stg_idle_route_group_3(StgRec *arg0);
void Stg_route_member_check_stop(StgRec *);
extern u8 Pool_class60_records[];
extern u8 St08_route_group_pool_indices[];
void Stg_route_group_check_stops(StgRec *arg0);
void St08_init_static_model_once(StgFx *h);
extern u32 St08_ground_effect_and_static_model_kinds[];
void Stg_dispatch_subtype_b(ObjHdr *arg0);
void Sound_queue_command(u16, s32, s32);
void Sound_request_mix_fade(u8);
void St08_place_player_at_saved_pose_b(s32, s32, s32, s32);
void Stg_spawn_trial_round_objects(void *);
extern u8 D_80098788;
void Stg_step_trial_start(StgRec *arg0);
extern s16 D_800AD146;
extern s32 D_800C1C60[];
extern s32 St08_trial_round_time_limits[]; /* the second word of the 8-byte entries of St08_trial_round_prices */
extern u8 St08_trial_time_rank;
void Cd_enqueue_4_id(u32);
void Actor_work_clear(u8 *);
void Moji_set_timer_value(s32);
u8 St08_insert_trial_time_rank(u32 *, u32);
void St08_set_trial_message_value(StgRec *);
s32 St08_trial_round_over(StgRec *);
/*
 * Step handler (`obj->f09` is the step, 0..9) of a stage-8 object that walks through a small table indexed by D_800C1C60 (0..3; rows of
 * two words at St08_trial_round_time_limits + 8 * index) and puts up numbered messages (Moji_start_stage_message: slot 0 the main line, slots 2 and 3 a pair set
 * up in step 1 and taken down in step 3). Step 0 first line; 1 reset the counter word at +0x48, queue the CD request 0x2001000E and
 * set the pair; 2 run St08_trial_round_over each frame (counter + 1) until it reports done; 3 take the pair down and pick the line by
 * comparing the counter with the row's limit; 4 judge (St08_insert_trial_time_rank -> St08_trial_time_rank, 0xFF when no judgement was made), pick the
 * reply and advance D_800C1C60 up to 3; 5 reply line, with Moji_set_text_param(St08_trial_time_rank + 0xC) when the judgement is under 3; 6 wait for
 * Sound_seq_slot_is_playing(0) to finish, then either restart at step 0 and advance obj->f08 or call Fade_start_task(9); 7 Pool_apply_flags(0x18, 0x80);
 * 8 Stg_spawn_trial_round_objects, St08_place_player_at_saved_pose_b and Fade_start_task(1); 9 wait for Fade_timer to clear and restart at 0. Every frame ends by handing the
 * word at +0x48 to Moji_set_timer_value. What the scene is (the meaning of the messages and judgements) is not known from the code.
 */
/* Start a round, count its frames and compare the result with its time limit.
 * Play the result cues and advance the round or exit when the reply ends. */
void Stg_step_timed_trial(StgRec *trial) {
    PL_WORK *player;
    u8 verdict;
    s32 *round_ptr; /* D_800C1C60 held in a register through the counter tests of step 4, as the original does */
    s32 *round_bump; /* the counter bump goes through its own pointer in the original */

    switch (trial->f09) {
    case 0:
        if (!(D_80098A58 & 0x08000000)) {
            Sound_request_mix_fade(0x10);
            Moji_start_stage_message(0, D_800C1C60[0] + 0x16);
            trial->f09 = trial->f09 + 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
            player = (PL_WORK *)Player_work;
            Actor_work_clear((u8 *)player);
            Sound_queue_command_at(0x16D, &player->pos);
            D_800AD146 = 0x50;
            Cd_enqueue_4_id(0x2001000E);
            STG_SET_HALF_PAIR(trial->vel_z, trial->f4A, 0, 0);
            trial->f0C = 0;
            Moji_start_stage_message(2, 0x1A);
            Moji_start_stage_message(3, D_800C1C60[0] + 0x28);
            trial->f09 = trial->f09 + 1;
        }
        break;
    case 2:
        /* `& 0xFF` kept: without it 39 differing lines (1192 -> 1188 B) (formlint) */
        if ((St08_trial_round_over(trial) & 0xFF) == 0) {
            *(u32 *)((u8 *)trial + 0x48) = *(u32 *)((u8 *)trial + 0x48) + 1; /* PS1-layout */
        } else {
            trial->f09 = trial->f09 + 1;
        }
        break;
    case 3:
        player = (PL_WORK *)Player_work;
        if (Actor_end_check((u8 *)player) != 0) {
            Sound_queue_command_at(0x16D, &player->pos);
            Sound_request_mix_fade(0x40);
            Moji_stop_slot(2);
            Moji_stop_slot(3);
            /* two calls: the original sets the message number in each arm and shares one jal */
            if (*(u32 *)((u8 *)trial + 0x48) >= (u32)St08_trial_round_time_limits[D_800C1C60[0] * 2]) { /* PS1-layout */
                Moji_start_stage_message(0, 0x20);
            } else {
                Moji_start_stage_message(0, 0x1F);
            }
            trial->f09 = trial->f09 + 1;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
            round_ptr = D_800C1C60;
            if (*(u32 *)((u8 *)trial + 0x48) >= (u32)St08_trial_round_time_limits[*round_ptr * 2]) { /* PS1-layout */
                Moji_start_stage_message(0, 0x10);
                Sound_queue_command(0x22, 1, 0);
                St08_trial_time_rank = 0xFF;
            } else {
                Scene_add_fade_step(7);
                if (Sce_flag_test(0x315) == 0) {
                    if (*round_ptr == 3) {
                        Moji_set_call_index(0x5C);
                        Moji_start_stage_message(0, 0x12);
                        Sce_flag_set(0x315);
                    } else {
                        St08_set_trial_message_value(trial);
                        Moji_start_stage_message(0, 0x11);
                    }
                    Sound_queue_command(0x23, 1, 0);
                    St08_trial_time_rank = 0xFF;
                } else {
                    verdict = St08_insert_trial_time_rank(PS1_P(u32, PS1_A(round_ptr) - 12), *(u32 *)((u8 *)trial + 0x48)); /* PS1-layout */
                    St08_trial_time_rank = verdict;
                    if (verdict == 0) {
                        St08_set_trial_message_value(trial);
                        Moji_start_stage_message(0, 0x13);
                        Sound_queue_command(0x24, 1, 0);
                        Sound_queue_command_at(0x16E, (StgPos *)&PS1_RAM_REF(s16, Player_work_pos[0]));
                    } else {
                        St08_set_trial_message_value(trial);
                        Moji_start_stage_message(0, 0x11);
                        Sound_queue_command(0x23, 1, 0);
                    }
                }
                round_bump = D_800C1C60;
                if ((u32)*round_bump < 3) {
                    *round_bump = *round_bump + 1;
                }
            }
            trial->f09 = trial->f09 + 1;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            if (St08_trial_time_rank < 3) {
                Moji_set_text_param(St08_trial_time_rank + 0xC);
                Moji_start_stage_message(0, 0x24);
            } else {
                Moji_start_stage_message(0, 0x1D);
            }
            trial->f09 = trial->f09 + 1;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000) && Sound_seq_slot_is_playing(0) == 0) {
            if ((u8)D_80098A58 != 0) {
                trial->f09 = 0;
                trial->f08 = trial->f08 + 1;
            } else {
                Fade_start_task(9);
                trial->f09 = trial->f09 + 1;
            }
        }
        break;
    case 7:
        if (Fade_timer == 0) {
            Pool_apply_flags(0x18, 0x80);
            trial->f09 = trial->f09 + 1;
        }
        break;
    case 8:
        Stg_spawn_trial_round_objects(trial);
        St08_place_player_at_saved_pose_b(0, -1, 0x300, 0);
        Fade_start_task(1);
        trial->f09 = trial->f09 + 1;
        break;
    case 9:
        if (Fade_timer == 0) {
            trial->f09 = 0;
        }
        break;
    }
    Moji_set_timer_value(*(u32 *)((u8 *)trial + 0x48)); /* PS1-layout */
}

extern u8 Stage_request_stage;
extern u8 Stage_request_entry;

/* Row 2 of the timed-trial step table St08_timed_trial_states, after Stg_step_timed_trial: puts up message 0x15, then (with the
 * D_80098A58 bit 0x08000000 clear) requests stage 8 entry 2 at (-0xBE, -0x41, 0x296), angle 0x800, through the Stg_req
 * record; once that request reaches state 2 it advances it, stops the player, sets D_800AD146 to 0x7F and frees the object.
 */
void St08_step_trial_exit_request(StgRec *obj) {
    switch (obj->f09) {
    case 0:
        Moji_start_stage_message(0, 0x15);
        obj->f09 = obj->f09 + 1;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C356C = 1;
            Stage_request_stage = 8;
            Stage_request_entry = 2; /* stored in the order of the other request fillers (356C, 356E, 356F, then the position): written after D_800C356A, the li v1,2 lands later than in the original (3 differing lines) */
            D_800C3560 = -0xBE;
            D_800C3562 = -0x41;
            D_800C3564 = 0x296;
            D_800C356A = 0x800;
            D_800C356D = 0;
            D_800C3571 = 0xA;
            D_800C3570 = 2;
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 2:
        if (D_800C356C == 2) {
            D_800C356C++;
            Actor_work_clear((u8 *)(PL_WORK *)Player_work);
            D_800AD146 = 0x7F;
            Pool_defer_classE0_free((u8 *)obj);
        }
        break;
    }
}

extern u32 St08_timed_trial_states[];

/* Runs the state handler of a stage record: calls the function that the table St08_timed_trial_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St08_dispatch_timed_trial(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_timed_trial_states[obj->f08])(obj);
}

extern u32 St08_drop_selection_object_handlers[];

/* Calls the handler St08_drop_selection_object_handlers[f08] with the record, then clears the word at +0x48 (f48 and the 2 pad bytes after it). */
void Stg_run_state_clear_f48(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St08_drop_selection_object_handlers[rec->f08])(rec);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
}

extern u8 D_801143A8[];

/* The record St08_init_y_turned_model_object sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words (identity scale and a
 * Y rotation), +0x30/+0x34 the translation words, +0x10 the address of a table. */
typedef struct {
    u8 flag;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 mode;
    u8 pad09[6];
    s8 quarter;
    u32 reach_box;
    u8 pad14[4];
    u32 m[6];
    u32 f30;
    u32 f34;
    u8 pad38[8];
    u32 f40;
    u8 pad44[4];
    u32 f48;
    u32 f4C;
} St08Rec;
PS1_LAYOUT(St08Rec, 0x50);

/* Init: ORs mask 6 into f00, calls Table_lookup_entry_stage with the record and &f03, sets the six words m[0..5] to 0x1000,0,0x1000,0,0x1000,0, clears f30/f34, builds a Y rotation matrix at +0x18 from f0F << 10, sets f40 = 0x808080, f10 = address of D_801143A8, clears f48/f4C and advances f08. */
void St08_init_y_turned_model_object(StgRec *r) {
    St08Rec *o = (St08Rec *)r;
    /* unused frame slot shared with the sibling functions Stg_award_a_init, Stg_award_b_init (defined in st08/text_8010B248.c, not in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused frame-size local: the original's frame is 0x10 bytes larger */

    o->flag |= 6;
    Table_lookup_entry_stage((u8 *)o, &o->f03);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    o->m[5] = 0;
    o->f30 = 0;
    o->f34 = 0;
    RotMatrixY((s32)((u32)(s32)o->quarter << 10), (MATRIX *)((u8 *)o + 0x18)); /* PS1-layout: a MATRIX (0x20 bytes) at +0x18 of the record, over m[] and f30/f34 */
    o->f40 = 0x808080;
    o->reach_box = PS1_A(D_801143A8);
    o->f48 = 0;
    o->f4C = 0;
    o->mode = o->mode + 1;
}

void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 D_800B5334;

/* Calls Hit_queue_test(rec, 7, 0, 0), clears D_800B5334 when it holds this record, then calls Nearobj_append_single on the area at +0x38 (arguments 0x28, 0, 0x8000, f01, +0x48, 0x04000000, 0, 0x80). */
void St08_step_contact_object_drop_selection(StgRec *r) {
    Hit_queue_test((u8 *)r, 7, 0, 0);
    if (D_800B5334 == PS1_A(r)) {
        D_800B5334 = 0;
    }
    /* PS1-layout: +0x38, +0x48 */
    Nearobj_append_single((u8 *)r + 0x38, 0x28, 0, 0x8000, r->f01, (u8 *)r + 0x48, 0x04000000, 0, 0x80);
}

extern u32 St08_puff_emitters[];
extern u32 St08_puff_particles[];

/* Dispatches on f0D and f03: St08_puff_emitters[f03] when f0D == 0, else St08_puff_particles[f03]; the handler gets the record.
 * The puff effect's step: emitter types (Stg_puff_emit_*) while f0D is 0, particle types (Stg_puff_particle_*) after. */
void Stg_puff_fx_step(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u32 fn;

    if (rec->f0D == 0) {
        fn = St08_puff_emitters[rec->f03]; /* NEEDED (formlint): `rec->f03` is read in each arm; caching it in one local gives 10 differing lines, size 108 -> 84 B */
    } else {
        fn = St08_puff_particles[rec->f03];
    }
    PS1_FN(StgFn, fn)(rec);
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
void Pool_release_small_effect(u8 *arg0);
/* Step of a short-lived spark effect record (called by the pool dispatcher Effect_step_stage_pool once a frame): every 4th count of its age (f09 below 7) it takes a free record
 * (Pool_take_small_effect) and copies its position words, colour (f0C) and owner bytes into it as a kind-3 trail record living 8 frames (f0E) with the fixed colour words
 * 0x3D48004E / 0x2E404040, a start brightness of 0x20 and a size of 1 or 2; the age advances by 0 or 1 a frame, and at 7 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_emit_short (identical asm: tools/families.py). */
void Stg_puff_emit_short(StgRec *rec) {
    StgFx *child;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 7) {
        if ((age & 3) == 0) {
            child = (StgFx *)Pool_take_small_effect();
            if (child != NULL) {
                child->flag = 3;
                child->kind = FX(rec)->kind;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 8;
                child->f20 = FX(rec)->f20;
                child->f1C = FX(rec)->f1C;
                child->f1E = FX(rec)->f1E;
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 1;
            }
        }
        FX(rec)->f09 += rand() & 1;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* A third spark step with a life count (f0E, a signed byte of frames left; an odd/even count picks the drift): while it is above 0, every 3rd count the brightness f22 (below 0x80) rises by 0x20;
 * the position words f1C and f20 each drift by a random 0 or 1, f1E falls by 1 or 2 (the count's parity) plus a random 0 or 1, and on an even count the size f24 grows by 1; the word f18 steps by -0x20202
 * and the count falls by 1. At 0 or below the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_short (identical asm: tools/families.py). */
void Stg_puff_particle_short(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte local: an s32 gives 300 B (9 differing lines) instead of 316 B */

    if (life > 0) {
        if (life % 3 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E -= 2 + (rand() & 1);
        } else {
            FX(rec)->f1E -= 1 + (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += 0xFFFDFDFE;
        FX(rec)->f0E--;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The same step with a longer life (age below 0x30, a trail record every 16th count): the new kind-3 record lives 0x10 frames, its position is the parent's plus a random
 * 0..3 on each axis, its size is 2 or 3, and the age advances by 0..3 a frame.
 * The same function as st05's Stg_puff_emit_long (identical asm: tools/families.py). */
void Stg_puff_emit_long(StgRec *rec) {
    StgFx *child;
    s32 r;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 0x30) {
        if ((age & 0xF) == 0) {
            child = (StgFx *)Pool_take_small_effect();
            if (child != NULL) {
                child->flag = 3;
                child->kind = FX(rec)->kind;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 0x10;
                child->f20 = FX(rec)->f20 + (rand() & 3);
                child->f1C = FX(rec)->f1C + (rand() & 3);
                r = rand();
                child->f1E = FX(rec)->f1E + (r & 3);
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 2;
            }
        }
        FX(rec)->f09 += rand() & 3;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a kind-3 trail record: f0E is its remaining life in frames. While it is above 0, every frame the position words f1C and f20 drift by a random 0 or 1 and f1E falls by
 * 1 or 2 plus a random 0 or 1 (2 on even lives, 1 on odd); on every 6th life (life % 6 == 0) the brightness f22 first grows by 0x20 while it is below 0x80; the size f24 grows on
 * even lives, the colour word f18 goes darker by 0x20202 and the life counts down. At 0 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_long (identical asm: tools/families.py). */
void Stg_puff_particle_long(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte: the sign test and the `% 6` narrow to a byte in the original (s32 gives 304 B) */

    if (life > 0) {
        if (life % 6 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E += -2 - (rand() & 1);
        } else {
            FX(rec)->f1E += -1 - (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += -0x20202;
        FX(rec)->f0E--;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* Only runs while f0F == 1. Every frame whose f09 has mask 7 clear it asks Pool_take_small_effect for a new effect record (kind 3) and, when it gets one, fills it from this one (f2, f3, f0C, f0F, f1C/f20 minus rand() & 0x7F, f1E) plus constants (f0D = 1, f14, f18, f22 = 0x20, f23 = 0) and rand-based f0E (0x40 - (rand() & 0xF)) and f24 (0xDC + (rand() & 0x3F)). Whether or not it got a record, f09 += rand() & 3 (every frame f0F is 1). */
void Stg_puff_emit_continuous(StgRec *r) {
    StgFx *self = (StgFx *)r;
    StgFx *fx;

    if (self->f0F == 1) {
        if (!(self->f09 & 7)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = self->kind;
                fx->f3 = self->f3;
                fx->f0C = self->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = 0x40 - (rand() & 0xF);
                fx->f0F = self->f0F;
                fx->f1C = self->f1C - (rand() & 0x7F);
                fx->f20 = self->f20 - (rand() & 0x7F);
                fx->f1E = self->f1E; /* f1E before f14/f18: store order kept for the match */
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        self->f09 += rand() & 3;
    }
}

/* The record func_8011408C steps (a falling debris piece: PS1-layout, 0x26 bytes seen): a life counter at 0xE, a word at 0x18 and four halfwords at 0x1C..0x24. */
typedef struct {
    u8 pad00[0x0E];
    s8 life;    /* 0x0E */
    u8 pad0F[0x09];
    s32 f18;    /* 0x18 */
    u16 f1C;    /* 0x1C */
    u16 f1E;    /* 0x1E */
    u16 f20;    /* 0x20 */
    u8 pad22[2];
    u16 f24;    /* 0x24 */
} Stg114Debris;
PS1_LAYOUT(Stg114Debris, 0x28);
/* While `life` is positive: f1C and f20 each drop by rand() & 7, f1E drops by 0xA plus rand() & 7, life is decremented, f24 += 2, f18 += 0xFFFEFEFF. When life is 0 or less the record is released with Pool_release_small_effect. */
void Stg_puff_particle_fast(StgRec *h) {
    Stg114Debris *debris = (Stg114Debris *)h; /* PS1-layout */

    if (debris->life > 0) {
        debris->f1C = debris->f1C - (rand() & 7);
        debris->f20 = debris->f20 - (rand() & 7);
        debris->f1E = (u16)(debris->f1E - 0xA) - (rand() & 7); /* the narrow cast of the first step keeps cc1 from folding 0xA into the random term */
        debris->life--;
        debris->f24 += 2;
        debris->f18 += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* The same function as st05's Stg_puff_emit_burst (identical asm: tools/families.py). */
/* While f09 < 7, spawns a kind-3 StgFx (Pool_take_small_effect) copied from this record with rand offsets whenever f09 & 3 is 0, and
 * adds rand() & 1 to f09; after that frees the record (Pool_release_small_effect). */
void Stg_puff_emit_burst(StgRec *r) {
    StgFx *fx; /* every use of arg0 is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

    if (((StgFx *)r)->f09 < 7U) {
        if (!(((StgFx *)r)->f09 & 3)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = ((StgFx *)r)->kind;
                fx->f3 = ((StgFx *)r)->f3;
                fx->f0C = ((StgFx *)r)->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = ((StgFx *)r)->f0E - (rand() & 0xF);
                fx->f0F = ((StgFx *)r)->f0F;
                fx->f1C = ((StgFx *)r)->f1C - (rand() & 0x3F);
                fx->f20 = ((StgFx *)r)->f20 - (rand() & 0x3F);
                fx->f1E = ((StgFx *)r)->f1E;
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x1F) + 0xA0;
            }
        }
        ((StgFx *)r)->f09 += rand() & 1;
        return;
    }
    Pool_release_small_effect((u8 *)r);
}

/* Like Stg_puff_particle_fast with the signed byte f0E as the countdown: while it is positive f1C and f20 each drop by rand() & 3, f1E drops by f0F + (rand() & 3), f0E--, f24 += 2, f18 += 0xFFFEFEFF. Otherwise the record is released with Pool_release_small_effect. */
void Stg_puff_particle_burst(StgRec *r) {
    if (*(s8 *)&((StgFx *)r)->f0E > 0) {
        ((StgFx *)r)->f1C = ((StgFx *)r)->f1C - (rand() & 3);
        ((StgFx *)r)->f20 = ((StgFx *)r)->f20 - (rand() & 3);
        ((StgFx *)r)->f1E = ((StgFx *)r)->f1E - (((StgFx *)r)->f0F + (rand() & 3));
        ((StgFx *)r)->f0E--;
        ((StgFx *)r)->f24 += 2;
        ((StgFx *)r)->f18 += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)r);
}

extern u32 St08_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St08_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_anim_handlers[obj->f08])(obj);
}

extern u8 D_800AD168[]; /* main's image-word table */
extern u32 St08_anim_scripts[];
s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);

/* Starts the animation script of the object (the script table St08_anim_scripts, indexed by the script number script_id): the script address goes to both the first entry (script) and the current entry (entry),
 * the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the first entry's frame index (Stg_anim_advance then runs the first step; a non-zero result
 * hands the object to Pool_defer_classC0_free), and the state f08 becomes 1. (It takes the StgRec * of the dispatch type StgFn and works on its StgAnim view. The cleared ticks_shown comes before the
 * duration store: the matching form keeps the duration in a local.) */
void Stg_anim_start(StgRec *obj) {
    StgAnimCmd *first;
    u32 script;
    u32 ticks;

    script = St08_anim_scripts[((StgAnim *)obj)->script_id];
    ((StgAnim *)obj)->entry = script;
    ((StgAnim *)obj)->script = script;
    ticks = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry)->dur;
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->entry_ticks = ticks;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)obj)) {
        Pool_defer_classC0_free((u8 *)obj);
    }
    ((StgAnim *)obj)->mode = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Increments f0D; when f0C is below the signed f0D and Stg_anim_advance(rec) returns non-zero, frees the record with Pool_defer_classC0_free. Then calls Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 St08_anim_palette_bases[];
extern u16 St08_anim_palette_counts[];
extern u16 St08_anim_palette_fades[];

/* Per-frame step of an animation slot (the same as st17 Stg_anim_palette_step): the script number (byte +3) selects a row of three halfwords in St08_anim_palette_bases: the index of the first
 * halfword of the slot's area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at the address
 * in +0x14 is blended toward the one at the address in +0x18: each 5-bit channel moves by ticks_shown of entry_ticks, and the result is stored with bit 15 set. With the flag clear
 * the halfwords at the address in +0x14 are copied into the area in blocks of 32 bytes (Memory_copy_blocks32), only when the tick ticks_shown is 0. */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 text_80118B1C.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St08_anim_palette_bases[a->script_id * 3];
    s32 fade = St08_anim_palette_fades[a->script_id * 3];
    s32 n = St08_anim_palette_counts[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop, as in the st00 sibling */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed, as in st00 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Steps an animation: prev_image = cur_image; with ctl the s8 control byte of the current entry: ctl == -1 returns -1
 * when entry_ticks == ticks_shown; another negative ctl sets the entry to script + (ctl & 0x7F) * 4; ctl >= 0 moves the
 * entry on by 4. Then entry_ticks = the entry's duration byte, ticks_shown = 0, cur_image = D_800AD168 + the entry's
 * frame index * 2, and returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

extern u32 St08_five_tile_animation_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St08_five_tile_animation_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St08_dispatch_five_tile_animation(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_five_tile_animation_handlers[obj->f08])(obj);
}

s32 Stage_hed_find_node(s32);
extern u8 D_80118345;
extern u8 D_8011837F[];
extern u8 D_801183B9[];
extern u8 D_801183F3[];
extern u8 D_8011842D[];

/* Init: Stage_hed_find_node(0x40100) is stored at +0x20; a 0 result frees the record with Pool_defer_classC0_free and returns. Otherwise clears bytes +0x14..+0x18, sets +0x19 = D_80118345 and +0x1A..+0x1D from the tables D_8011837F, D_801183B9, D_801183F3, D_8011842D indexed by twice bytes +0x15..+0x18, and advances f08. */
void Stg_five_tile_anim_init(StgRec *h) {
    s32 node;
    u32 frame_ticks;

    node = Stage_hed_find_node(0x40100);
    *(s32 *)((u8 *)h + 0x20) = node; /* PS1-layout: HED node word at +0x20 */
    if (node == 0) {
        Pool_defer_classC0_free((u8 *)h);
        return;
    }
    ((u8 *)h)[0x15] = 0;
    ((u8 *)h)[0x18] = 0;
    ((u8 *)h)[0x17] = 0;
    ((u8 *)h)[0x16] = 0;
    ((u8 *)h)[0x14] = 0;
    ((u8 *)h)[0x19] = D_80118345;
    ((u8 *)h)[0x1A] = D_8011837F[((u8 *)h)[0x15] * 2];
    ((u8 *)h)[0x1B] = D_801183B9[((u8 *)h)[0x16] * 2];
    ((u8 *)h)[0x1C] = D_801183F3[((u8 *)h)[0x17] * 2];
    frame_ticks = D_8011842D[((u8 *)h)[0x18] * 2]; /* PS1-layout */
    h->f08 = h->f08 + 1;
    ((u8 *)h)[0x1D] = frame_ticks; /* PS1-layout */
}

typedef struct { u8 frame; u8 ticks; } StgFramePair;
extern StgFramePair St08_five_tile_frame_pairs[][29];
extern u8 St08_five_tile_base_u0[];
extern u8 St08_five_tile_base_u1[];
extern u8 St08_five_tile_base_u2[];
extern u8 St08_five_tile_base_u3[];
s32 *Stage_node_pair_read(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *Table_copy_row8(u8 *arg0, u32 arg1, s32 arg2);
void Table_set_row8(s32 (*arg0)[2], s32 arg1, s32 *arg2);

/* Per-frame step of the five animated tiles of this object (the twin of Stg_tile_anim_step): each slot counts its ticks down and, at zero, takes the
   next (frame, ticks) pair of its table and rewrites the slot's four texture corners from the frame (frame * 0x30 added to the base corners). */
void Stg_step_uptown_texture_frames(StgRec *r) {
    u8 buf[8];
    s32 vec[4];
    s16 i; /* s16: as s32 the loop differs in 53 lines (540 -> 500 B); asm: `sll v0,s3,16; sra s1,v0,16` narrows the counter (s3/s1) that an addiu steps */
    u8 *slot;
    u8 next; /* u8: as u32 or s32, 21 differing lines (540 -> 536 B) */

    Stage_node_pair_read(vec, *(s32 *)((u8 *)r + 0x20), 0, 6); /* PS1-layout */
    for (i = 0; i < 5; i++) {
        slot = (u8 *)r + i;
        /* PS1-layout: the five slots' bytes are interleaved in the record: slot[0x14] is the frame index and slot[0x19] the tick counter of slot i */
        if (--slot[0x19] == 0) {
            next = slot[0x14] + 1; /* PS1-layout */
            slot[0x14] = next; /* PS1-layout */
            if (St08_five_tile_frame_pairs[i][next].frame == 0xFF) {
                slot[0x14] = 0; /* PS1-layout */
            }
            slot[0x19] = St08_five_tile_frame_pairs[i][slot[0x14]].ticks; /* PS1-layout */
            Table_copy_row8(buf, vec[2], i);
            buf[0] = St08_five_tile_base_u0[i * 4] + St08_five_tile_frame_pairs[i][slot[0x14]].frame * 0x30; /* PS1-layout */
            buf[2] = St08_five_tile_base_u1[i * 4] + St08_five_tile_frame_pairs[i][slot[0x14]].frame * 0x30; /* PS1-layout */
            buf[4] = St08_five_tile_base_u2[i * 4] + St08_five_tile_frame_pairs[i][slot[0x14]].frame * 0x30; /* PS1-layout */
            buf[6] = St08_five_tile_base_u3[i * 4] + St08_five_tile_frame_pairs[i][slot[0x14]].frame * 0x30; /* PS1-layout */
            Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)vec[2]), i, (s32 *)buf);
        }
    }
}

extern u32 St08_two_tile_animation_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St08_two_tile_animation_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St08_dispatch_two_tile_animation(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_two_tile_animation_handlers[obj->f08])(obj);
}

extern u8 D_80118485;
extern u8 D_801184BF[];
extern u8 D_801184F9[];
extern u8 D_80118533[];
extern u8 D_8011856D[];

/* Same shape as Stg_five_tile_anim_init: Stage_hed_find_node(0x30100) is stored at +0x1C (0 frees the record). Clears bytes +0x14..+0x18, sets +0x16 = D_80118485 and +0x17..+0x1A from the tables D_801184BF, D_801184F9, D_80118533, D_8011856D indexed by twice bytes +0x15..+0x18, and advances f08. */
void Stg_two_tile_anim_init(StgRec *h) {
    s32 node;
    u32 frame_ticks;

    node = Stage_hed_find_node(0x30100);
    h->f1C = node;
    if (node == 0) {
        Pool_defer_classC0_free((u8 *)h);
        return;
    }
    ((u8 *)h)[0x15] = 0;
    ((u8 *)h)[0x18] = 0;
    ((u8 *)h)[0x17] = 0;
    ((u8 *)h)[0x16] = 0;
    ((u8 *)h)[0x14] = 0;
    ((u8 *)h)[0x16] = D_80118485;
    ((u8 *)h)[0x17] = D_801184BF[((u8 *)h)[0x15] * 2];
    ((u8 *)h)[0x18] = D_801184F9[((u8 *)h)[0x16] * 2];
    ((u8 *)h)[0x19] = D_80118533[((u8 *)h)[0x17] * 2];
    frame_ticks = D_8011856D[((u8 *)h)[0x18] * 2]; /* PS1-layout */
    h->f08 = h->f08 + 1;
    ((u8 *)h)[0x1A] = frame_ticks; /* PS1-layout */
}

/* One table per slot, 29 (frame, ticks) pairs; a frame of 0xFF wraps the slot to its first pair. As a pair array the
   second read of the frame is not hoisted into a register, as in the original (a plain u8 array: 14 to 21 differing lines). */
extern StgFramePair St08_two_tile_frame_pairs[][29];
extern u8 St08_two_tile_base_u0[];
extern u8 St08_two_tile_base_u2[];
extern u8 St08_two_tile_base_u3[];
extern u8 St08_two_tile_base_v0[];
extern u8 St08_two_tile_base_v1[];
extern u8 St08_two_tile_base_v2[];
extern u8 St08_two_tile_base_v3[];

/* Per-frame step of the two animated tiles of this object: each slot counts its ticks down and, at zero, takes the next
   (frame, ticks) pair of its table and rewrites the slot's four texture corners from the frame: frame & 3 selects the
   column (64 across), frame >> 2 the row (48 down). The slot index i is the byte offset of the slot's frame index (+0x14)
   and tick counter (+0x16) in the record. */
void Stg_tile_anim_step(StgRec *r) {
    u8 buf[8];
    s32 vec[4];
    s16 i;    /* s16: as s32 the loop differs in 49 lines (512 -> 472 B); asm: `sll v0,s3,16; sra s2,v0,16` narrows the counter (s3/s2) that an addiu steps */
    u8 *slot;
    u8 next;  /* u8: as u32 or s32, 22 differing lines (512 -> 508 B) */
    u32 frame16;
    u32 col;
    u32 row;

    for (i = 0; i < 2; i++) {
        slot = (u8 *)r + i;
        /* PS1-layout: the two slots' bytes are interleaved in the record: slot[0x14] is the frame index and slot[0x16] the tick counter of slot i */
        if (--slot[0x16] == 0) {
            next = slot[0x14] + 1; /* PS1-layout */
            slot[0x14] = next; /* PS1-layout */
            if (St08_two_tile_frame_pairs[i][next].frame == 0xFF) {
                slot[0x14] = 0; /* PS1-layout */
            }
            slot[0x16] = St08_two_tile_frame_pairs[i][slot[0x14]].ticks; /* PS1-layout */
            Stage_node_pair_read(vec, r->f1C, 0, 5);
            Table_copy_row8(buf, vec[2], i);
            /* the frame goes through a left shift by 16 first: with plain shifts (frame << 6, (frame >> 2) * 48) the original's
               sll/srl pair is lost (16 differing lines) */
            frame16 = St08_two_tile_frame_pairs[i][slot[0x14]].frame << 16; /* PS1-layout */
            col = frame16 >> 10;
            row = (frame16 >> 18) * 3 << 4;
            buf[0] = St08_two_tile_base_u0[i * 4] + col;
            buf[2] = D_801184F9[i * 4] + col;
            buf[4] = St08_two_tile_base_u2[i * 4] + col;
            buf[6] = St08_two_tile_base_u3[i * 4] + col;
            buf[1] = St08_two_tile_base_v0[i * 4] + row;
            buf[3] = St08_two_tile_base_v1[i * 4] + row;
            buf[5] = St08_two_tile_base_v2[i * 4] + row;
            buf[7] = St08_two_tile_base_v3[i * 4] + row;
            Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)vec[2]), i, (s32 *)buf);
        }
    }
}
