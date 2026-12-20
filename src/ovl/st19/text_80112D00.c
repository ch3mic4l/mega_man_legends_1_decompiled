#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/st19_rec14.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
#include "ovl/titlectl.h"
#include "stgreq_ids.h"
extern u16 Game_stage;
void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *rec);
void Stg_script_cursors_advance(void);
extern s32 D_800C4C58;
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St19_scene_lock_slot_ids;
extern StgEnt8 St19_area_lock_flag_rows[];
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern s8 D_800B5320[];
extern u8 St19_pool_20_handler_rows[];
extern u8 St19_pool_40_handler_rows[];
extern u8 St19_pool_60_handlers[];
extern u8 St19_effect_kind_handlers[];
extern u8 St19_pool_C0_handlers[];
extern u8 St19_pool_E0_handlers[];
void Stg_install_object_tables(void);
void Stg_entry_finish_tracking_and_flags(void);
extern s8 D_800C1B61[];
extern u32 St19_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Fade_start_task(u32 a);
void Sound_request_mix_fade(u8 a);
s32 Sce_flag_test(u32 a);
extern s16 Fade_timer;
extern u8 D_800B526D;
void St19_step_flag_52_transition_42(StgRec *arg0);
void St19_step_flag_34_transition_41(StgRec *arg0);
void St19_step_area_02_idle(StgRec *arg0);
void Scene_spawn_list(void *);
extern u8 St19_spawn_list_6BC0_2[];
void St19_spawn_list_set_FF_6BC0_2(StgRec *arg0);
extern u8 St19_spawn_list_6BC0_3[];
void St19_spawn_list_set_FF_6BC0_3(StgRec *arg0);
extern u8 St19_spawn_list_6BD0_2[];
void St19_spawn_list_set_FF_6BD0_2(StgRec *arg0);
extern u8 St19_spawn_list_6BD0_3[];
void St19_spawn_list_set_FF_6BD0_3(StgRec *arg0);
extern u8 St19_spawn_list_flag_52_clear[];
void St19_spawn_list_set_FF_6BE0_2(StgRec *arg0);
void Scene_release_spawned_actor(s32 arg0);
extern u8 St19_actor_release_spawn_list[];
void St19_spawn_scene_actors_release_0A_0B(StgRec *arg0);
void Sce_flag_set(u32 arg0);
void St19_set_flag_34_transition_41(StgRec *arg0);
extern u8 St19_spawn_list_flag_52_set[];
void St19_spawn_scene_actors_by_flag_52(StgRec *arg0);
void St19_release_scene_actors_by_flag_52(StgRec *arg0);
extern u8 St19_spawn_list_6C00_2[];
void St19_spawn_list_set_FF_6C00_2(StgRec *arg0);
extern u8 St19_spawn_list_6C00_3[];
void St19_spawn_list_set_FF_6C00_3(StgRec *arg0);
extern u32 St19_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St19_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St19_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St19_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St19_near_mode1_countdowns[][16];
extern u8 St19_near_mode1_actions[];
s32 Stg_near_walk_anim(u8);
extern u8 St19_near_mode1_turn_countdowns[];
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
extern u32 St19_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St19_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St19_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St19_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St19_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St19_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St19_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St19_near_walk_speeds[];
void St19_defer_record_3C0_free_4104(u8 *arg0);
void St19_unwind_two_angles_then_mode_2(u8 *arg0);
typedef struct {
    u8 pad0[0x16];
    s16 pos_y;
    u8 pad18[0x32C];
    u16 volley_timer;
    u8 pad346[0x5];
    u8 volley_step;
    u8 pad34C[0x1];
    u8 flags;
    u8 pad34E[0x1];
    u8 volleys;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);
void St19_countdown_then_wait_player_not_below(St19Rec344 *arg0);
void St19_start_clip_01_with_sound_1B4(StgRec *arg0);
void St19_reset_speed_y_on_fA6_mask_01(StgRec *arg0);
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);
s32 Contact_move_actor(u8 *);
void St19_step_actor_fall_and_impact(StgRec *arg0);
void St19_step_paired_part_actor_state_04_idle(StgRec *);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St19_kind_40_scene_actor_phases[];
void Stg_actor_phase_update(ObjHdr *h);
void Actor_pose_build_yxz(u8 *);
void St19_pose_kind_40_actor_at_y_minus_82(StgRec *arg0);
void St19_place_kind_40_actor_and_clear_f0D_at_count_2D(StgRec *arg0);
void St19_defer_record_3C0_free_5E10(u8 *arg0);
s32 Math_distance_3s16_rec(u8 *, u8 *);
extern u8 St19_waypoint_x[];
extern u8 St19_waypoint_z[];
void St19_walk_and_snap_to_waypoint(StgRec *arg0);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void St19_start_clip_05_or_04_on_fA6_bits(StgRec *arg0);
void St19_wrap_state_6_to_1_when_fA7_minus_1(StgRec *arg0);
void St19_back_to_choose_direction_when_fA7_minus_1(StgRec *arg0);
s32 Sound_queue_command_at(s32, StgPos *);
void St19_start_clip_06_with_sound_1B4(StgRec *arg0);
void St19_eight_point_state_01_wait_fA6_bit_0(StgRec *arg0);
void Hud_row_remove_object(void *);
void St19_step_move_reverse_heading(StgRec *arg0);
void St19_step_eight_point_actor_state_04_idle(StgRec *arg0);
extern u32 St19_kind_41_scene_actor_phases[];
void Stg_actor_phase_update_b(ObjHdr *h);
void St19_pose_kind_41_actor_at_y_minus_50(StgRec *arg0);
void St19_pose_kind_41_actor_at_y_0(StgRec *arg0);
void St19_place_actor_clear_f0D_on_scene_word_2D(StgRec *arg0);
extern u32 St19_proximity_actor_states[];
void St19_dispatch_proximity_actor(ObjHdr *arg0);
void St19_release_proximity_actor(StgRec *arg0);
void Stg_set_mode_1(StgRec *arg0);
void St19_count_down_f35E_then_step_1(StgRec *arg0);
void St19_step_sound_script(StgRec *r);
void St19_step_sound_script_after_first_tick(StgRec *arg0);
void St19_turn_to_player_then_state_1(StgRec *arg0);
extern u32 St19_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *arg0);
void Stg_idle_homing_shot_2(StgRec *arg0);
void Stg_play_sound_144_at_pos(StgRec *arg0);
void Stg_homing_shot_launch_sound_141(StgRec *arg0);
void Stg_idle_homing_shot_sound_0(StgRec *arg0);
void Stg_homing_shot_delayed_sound_142(StgRec *arg0);
void St19_spawn_kind5_effect_at_pos_9834(StgRec *arg0);
void St19_spawn_kind5_effect_at_pos_9854(StgRec *arg0);
extern u8 D_80117F17[];
extern u8 D_80117F19[];
void Stg_homing_shot_add_near_entry(StgRec *arg0);
extern u32 St19_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St19_homing_orb_handlers[];
void St19_dispatch_homing_orb(ObjHdr *arg0);
extern u32 St19_route_and_facing_actor_subtypes[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void St19_defer_record_10C_free_B320(u8 *arg0);
void St19_defer_record_10C_free_C248(StgRec *arg0);
extern u32 St19_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St19_event_object_handlers[];
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Stg_step_and_queue_near_entry(ObjHdr *h);
extern u32 St19_event_object_mode_handlers[];
void Stg_event_object_run(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 St19_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
extern u32 St19_award_b_handlers[];
extern u32 St19_award_a_subtype_handlers[];
void Stg_award_a_update(StgRec *arg0);
void Pool_defer_classE0_free(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 St19_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
void Stg_award_b_update(ObjHdr *h);
void Stg_award_b_end(StgRec *arg0);
void Stg_particle_start(StgRec *arg0);
void St19_defer_record_48_free_E798(StgRec *arg0);
extern u32 St19_fading_particle_states[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St19_colour_pulse_states[];
extern u32 St19_colour_pulse_source_handlers[];
void StgFx_dispatch_source_or_child(ObjHdr *h);
extern s32 D_80118308[];
void Stg_colour_pulse_step(StgRec *arg0);
void St19_defer_record_48_free_ED08(StgRec *h);
extern u32 St19_puff_emitters[];
extern u32 St19_puff_particles[];
void Stg_puff_fx_step(ObjHdr *h);
extern u32 St19_sprite_fx_handlers[];
void St19_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St19_spark_and_key_model_subtypes[];
void Stg_dispatch_subtype_b(ObjHdr *arg0);
extern u32 St19_timed_spark_states[];
void St19_dispatch_timed_sparks(StgFx *arg0);
extern u8 St19_spark_scene_keys[];
void St19_sparks_wait_scene_byte(StgRec *arg0);
extern u32 St19_scene_key_model_states[];
void St19_dispatch_scene_key_model(StgFx *arg0);
extern u16 St19_scene_model_start_keys[];
void St19_table_model_wait_scene_key_then_step_2(StgRec *arg0);
extern u8 St19_scene_model_release_keys[];
void St19_table_model_release_at_scene_key(StgRec *arg0);
extern u32 St19_kind_03_emitter_states[];
extern u32 St19_kind_03_particle_states[];
void St19_step_kind_03_emitter_or_particle(ObjHdr *h);
void St19_defer_record_48_free_0200(StgRec *h);
void St19_defer_record_48_free_0380(StgRec *h);
extern u32 St19_cd_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void Cd_enqueue_4_id(u32);
void Sound_key_off_voices_15_to_23(void);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
void Pool_apply_flags(s32, s32);
void Stg_select_script_pair(s32);
s32 Actor_end_check(u8 *);
u8 *Scene_spawn_record(u8 *);
extern s8 Player_work_kind;
extern u8 D_800B55F8;
extern s8 D_800B5224;
extern s8 Player_work_carry;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern s32 Player_work_saved_fix;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u32 D_800BC7F0;
extern u8 St19_scene_spawn_pair[];
extern s32 D_8011856C[0x14]; /* a camera script */
extern s32 D_801185BC[0x1F7]; /* a camera script */
extern u32 D_80118D98[];
extern u32 D_80118DA8[];
void St19_start_cd_scene(StgRec *arg0);
void St19_step_phase_00_cue_02_idle(StgHdlRec *arg0);
extern s32 St19_phase_00_cue_04_spawn_record;
void St19_phase_00_cue_04_start_linked_actors(StgHdlRec *h);
void Stg_script_pair_advance_player(u8 *);
void St19_phase_00_cue_06_select_player_script_0A(StgHdlRec *h);
void St19_phase_00_cue_07_restart_actor_and_select_scripts_0A_to_0C(StgHdlRec *h);
void St19_phase_00_cue_09_set_saved_x_and_select_script_0E(StgHdlRec *h);
void St19_phase_00_cue_0A_select_player_scripts(StgHdlRec *h);
void St19_phase_00_cue_0C_set_saved_x_and_restart_actor(StgHdlRec *h);
void St19_phase_00_cue_0F_set_saved_xz_and_restart_actor(StgHdlRec *h);
void St19_phase_00_cue_10_restart_actor_modes_0B_and_0C(StgHdlRec *h);
void St19_phase_00_cue_11_select_player_scripts(StgHdlRec *h);
void St19_phase_00_cue_12_set_linked_actor_state_0D(StgHdlRec *arg0);
extern s32 D_800BC7D4;
extern s16 St19_scene_eye_y_offsets[];
void St19_step_phase_03_linked_actor_cues(StgHdlRec *h);
void St19_spawn_kind_1F_pair(s32 mode);
void St19_phase_05_cue_01_spawn_pair_and_restart_actors(StgHdlRec *h);
void Pool_apply_flags(s32 a, s32 b);
void St19_phase_05_cue_02_spawn_pair_and_end_selector(StgHdlRec *h);
u8 *Pool_take_class20_actor(void);
void St19_spawn_kind_41_actor(void);
extern u32 St19_kind_1F_actors[];
extern u8 St19_script_cursor1_position;
extern u8 St19_script_cursor1_value;
extern s8 St19_script_cursor1_previous_value;
extern u32 St19_script_cursor1_scripts[];
extern u32 St19_script_cursor1_script;
void Stg_script_cursor1_select(s32 arg0);
extern u8 St19_script_cursor2_position;
extern u8 St19_script_cursor2_value;
extern s8 St19_script_cursor2_previous_value;
extern u32 St19_script_cursor2_scripts[];
extern u32 St19_script_cursor2_script;
void Stg_script_cursor2_select(s32 arg0);
void St19_actor_cue_02_select_scripts(StgHdlRec *h);
void St19_actor_cue_04_set_linked_actor_state(StgHdlRec *arg0);
void St19_actor_cue_05_select_scripts(StgHdlRec *h);
void St19_actor_cue_07_set_linked_actor_states(StgHdlRec *h);
void St19_actor_cue_08_set_linked_actor_state(StgHdlRec *arg0);
void St19_actor_cue_09_set_linked_actor_states(StgHdlRec *h);
void St19_actor_cue_0A_select_scripts_and_set_linked_actor_states(StgHdlRec *h);
void St19_actor_cue_0B_set_linked_actor_states(StgHdlRec *arg0);
void St19_actor_cue_0C_set_linked_actor_state(StgHdlRec *arg0);
void St19_actor_cue_0D_set_linked_actor_state(StgHdlRec *arg0);
void St19_actor_cue_0E_set_linked_actor_state_09(StgHdlRec *h);
void St19_actor_cue_0F_set_linked_actor_states(StgHdlRec *arg0);
void St19_actor_cue_10_set_linked_actor_state(StgHdlRec *arg0);
void St19_actor_cue_11_advance_three_linked_actors(StgHdlRec *h);
extern u8 St19_actor_cue_scene_camera_commands[];
extern u8 St19_actor_cue_scene_cues[];
extern u8 St19_actor_cue_scene_spawn_records[];
void St19_setup_actor_cue_table(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
s32 Cd_is_busy(void);
void Scene_add_fade_step(s32);
void Stage_queue_sound_entry(s16, s32, s32);
void Actor_work_clear(u8 *);
extern u8 D_80098788[];
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern u8 D_800C3570;
extern u8 D_800C3571;
extern u8 St19_saved_player_byte_170;
extern u8 St19_saved_player_byte_171;

void Math_round_fixed_to_s16(s32 *fix, s16 *pos);

/* Switch on state (the player record is Player_work).
 * 0: when D_80098788[0] == 0 and Actor_end_check(player) != 0: player kind = 3, f09 = 1, savedFix = (0x02300000, 0xFFFF0000, 0x017C0000), fBD |= 0x10, Math_round_fixed_to_s16(&savedFix, &savedPos); f170 and f171 are kept in St19_saved_player_byte_170 and St19_saved_player_byte_171, then cleared; savedRot = (0, 0x400, 0); f448 = 0x30; Scene_add_fade_step(0xF), Camera_init_scene_motion(0, 0, 0), Pool_apply_flags(0x56, 0x80), Moji_work_stop_all(); state++.
 * 1: Stage_queue_sound_entry(0xB6, 1, 1), state++. 2: when Cd_is_busy() == 0: Cd_enqueue_4_id(0x20010014), state++. 3: when Cd_is_reading() != 0: f0C = 5, state++. 4: when --f0C == 0: state++.
 * 5: Fade_start_task(5), player f00 |= 2, state++, falls into 6: St19_setup_actor_cue_table(rec), state++, falls into 7: when Fade_timer == 0 and (the byte at cb == 0xFF or Scene_check_skip_request() != 0): Fade_start_task(0xB), state = 0xA. Falls into 10.
 * 10: Stg_run_row_handler(rec), Camera_step_scene_script(), Scene_step_script_record(). When state == 0xA and Fade_timer == 0: sets D_800C356C = 2, Stage_request_stage = 0x19, Stage_request_entry = 3, D_800C3560, D_800C3562, D_800C3564, D_800C356A, D_800C356D[0] = 0, D_800C3571 = 0xFF, D_800C3570 = 2; f00 = 0; savedFix = (0x01040000, 0xFFFF0000, 0x017C0000); player f170 and f171 = St19_saved_player_byte_170 and St19_saved_player_byte_171; Math_round_fixed_to_s16(&savedFix, &savedPos); savedRot = 0; Pool_apply_flags(0x56, 0x80); Cd_enqueue_2(0, 1, 0); Actor_work_clear(player). */
/* Set the player pose and queue CD commands as the scene advances.
 * Wait for the callback, queue the Old City request and restore the saved player fields. */
void St19_step_cd_cued_scene(StgHdlRec *handler) {
    TitleCtl *scene = (TitleCtl *)handler;
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 saved_f170; /* u8: a full-width local (u32 or s32) differs by 1 line, same size (score 200) */
    u8 saved_f171; /* u8 as lo170: a full-width local differs by 1 line, same size (score 200) */

    switch (scene->state) {
    case 0:
        if (D_80098788[0] == 0 && Actor_end_check(Player_work) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->savedFix.x = 0x02300000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x017C0000;
            player->fBD |= 0x10;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
            saved_f170 = player->f170;
            saved_f171 = player->f171;
            player->savedRot.y = 0x400;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->f448 = 0x30;
            player->f171 = 0;
            player->f170 = 0;
            St19_saved_player_byte_170 = saved_f170;
            St19_saved_player_byte_171 = saved_f171;
            Scene_add_fade_step(0xF);
            Camera_init_scene_motion(0, 0, 0);
            Pool_apply_flags(0x56, 0x80);
            Moji_work_stop_all();
            scene->state++;
        }
        return;
    case 1:
        Stage_queue_sound_entry(0xB6, 1, 1);
        scene->state++;
        return;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010014);
            scene->state++;
        }
        return;
    case 3:
        if (Cd_is_reading() != 0) {
            scene->countdown = 5;
            scene->state++;
        }
        return;
    case 4:
        if (--scene->countdown == 0) {
            scene->state++;
        }
        return;
    case 5:
        Fade_start_task(5);
        player->f00 |= 2;
        scene->state++;
        /* fallthrough */
    case 6:
        St19_setup_actor_cue_table((StgHdlRec *)scene); /* via c, not hdl (no second copy of the pointer) */
        scene->state++;
        /* fallthrough */
    case 7:
        if (Fade_timer == 0 && (*PS1_P(u8, scene->script_record) == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(0xB);
            scene->state = 0xA;
        }
        /* fallthrough */
    case 10:
        Stg_run_row_handler((StgHdlRec *)scene);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (scene->state == 0xA && Fade_timer == 0) {
            D_800C356C = 2; /* stored first to match: the constant 2 is then loaded before 0x19 and 3 */
            Stage_request_stage = 0x19;
            Stage_request_entry = 3;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D[0] = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            scene->active = 0;
            player->savedFix.x = 0x01040000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x017C0000;
            player->f170 = St19_saved_player_byte_170;
            player->f171 = St19_saved_player_byte_171;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->savedRot.y = 0;
            Pool_apply_flags(0x56, 0x80);
            Cd_enqueue_2(0, 1, 0);
            Actor_work_clear(Player_work);
        }
        break;
    default:
        return;
    }
}

extern u32 St19_early_script_actor_phases[];
void Stg_step_model_row_halfword_script_pair_rows_10_12(void *arg0, void *arg1);

/* Per-frame step of st19's early script actor (an outer ObjCall handler, `St19_pool_40_kind_09_handlers[12]`): runs its state handler
 * St19_early_script_actor_phases[f09] (slot 0 St19_init_early_script_actor), then snapshots the position, fixed-point position and rotation that
 * handler left (pos2/fix2/rot2) before it steps the animation (Actor_anim_tick_b when f0D is 0, else Actor_anim_unpack_pose and
 * Actor_pose_build_yaw) and its script cursors at +0x4E0 (Stg_step_model_row_halfword_script_pair_rows_10_12).
 * Same family as St19_group_actor_frame_update (relocation-masked match). */
/* FAKEMATCH(D7): the +0x4E0 block address is formed at the top and passed once after the state handler and the animation calls (D7 pointer across calls, refused 2026-11-02; R2 covers one call of a real member, 2026-11-11) */
void St19_early_script_actor_frame_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *blk;

    blk = (u8 *)obj + 0x4E0; /* PS1-layout */
    PS1_FN(StgFn, St19_early_script_actor_phases[obj->f09])(obj);
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    if (obj->f0D == 0) {
        Actor_anim_tick_b((u8 *)obj);
    } else {
        Actor_anim_unpack_pose((u8 *)obj);
        Actor_pose_build_yaw((u8 *)obj);
    }
    Stg_step_model_row_halfword_script_pair_rows_10_12(obj, blk);
}

void Table_lookup_entry_stage(u8 *a, u8 *b);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Stg_init_script_pair_cursor(void *, St19Rec14 *, s32);

/* If state == 0: f54, f56, f58 = 0; f158 = 0x02000200; the word at +0x15C = 0x42100200; f00 |= 2; Table_lookup_entry_stage(rec, &f03); Actor_anim_select_yaw_pose(rec, 2, 0); Stg_init_script_pair_cursor(rec, f4E0, 0); f0D = 0; f0E++, f09++, state++. */
/* FAKEMATCH(D7): the f4E0 sub-record address is read at the top and passed once to Stg_init_script_pair_cursor after Table_lookup_entry_stage and Actor_anim_select_yaw_pose (D7 one-use pointer, refused 2026-11-02; R2 covers one call, 2026-11-11) */
void St19_init_early_script_actor(StgRec *r) {
    u8 *sub = r->f4E0;

    if (r->state == 0) {
        r->rot_x = 0;
        r->f56 = 0;
        r->rot_z = 0;
        r->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
        r->f00 |= 2;
        Table_lookup_entry_stage((u8 *)r, &r->f03);
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        Stg_init_script_pair_cursor((u8 *)r, (St19Rec14 *)sub, 0);
        r->f0D = 0;
        r->f0E++;
        r->f09++;
        r->state++;
    }
}

extern s32 D_800C4C58;

/* Switch on D_800C4C58. 0x5A: Stg_init_script_pair_cursor(rec, rec + 0x4E0, 1), f0E = 0. 0x9B: Actor_anim_select_yaw_pose(rec, 3, 0). Then if f0E != 0: the halfword at +0x18 -= 3. */
void St19_step_actor_negative_z_until_script_1_cue(StgRec *h) {
    u8 *p = (u8 *)h;
    u8 *buf;

    buf = p + 0x4E0;
    switch (D_800C4C58) {
    case 0x5A:
        Stg_init_script_pair_cursor(p, (St19Rec14 *)buf, 1);
        *(s8 *)(p + 0x0E) = 0;
        break;
    case 0x9B:
        Actor_anim_select_yaw_pose(p, 3, 0);
        break;
    }
    if (*(s8 *)(p + 0x0E) != 0) {
        *(u16 *)(p + 0x18) = *(u16 *)(p + 0x18) - 3; /* PS1-layout */
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 4, 0); Stg_init_script_pair_cursor(rec, rec + 0x4E0, 4); f108 = 0x13; pos.x = -100; the halfword at +0x18 = 100; f56 = 0x400; f0D = 0; state++. Then if D_800C4C58 == 0xA: Stg_init_script_pair_cursor(rec, rec + 0x4E0, 8); if it == 0x16: Stg_init_script_pair_cursor(rec, rec + 0x4E0, 7). */
/* FAKEMATCH(D7, addr-across-call): the raw +0x4E0 address is formed at the top and held across the calls (D7, refused 2026-11-02), and the D_800C4C58 address is held in a pointer local for two reads across a call (refused 2026-11-09) */
void St19_step_actor_clip_04_script_cues(StgRec *r) {
    s32 *mode;
    u8 *s1 = (u8 *)r + 0x4E0; /* PS1-layout */

    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        Stg_init_script_pair_cursor(r, (St19Rec14 *)s1, 4);
        r->f108 = 0x13;
        r->pos.x = -100;
        *(s16 *)((u8 *)r + 0x18) = 100; /* PS1-layout */
        r->f56 = 0x400;
        r->f0D = 0;
        r->state++;
    }
    mode = &D_800C4C58;
    if (*mode == 0xA) {
        Stg_init_script_pair_cursor(r, (St19Rec14 *)s1, 8);
    }
    if (*mode == 0x16) {
        Stg_init_script_pair_cursor(r, (St19Rec14 *)s1, 7);
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 5, 0); f108 = 4; Stg_init_script_pair_cursor(rec, rec + 0x4E0, 7); f0D = 0; state++. Then if D_800C4C58 == 0xA: Stg_init_script_pair_cursor(rec, rec + 0x4E0, 8). */
void St19_step_actor_clip_05_script_cues(StgRec *rec) {
    St19Rec14 *sub;

    sub = (St19Rec14 *)rec->f4E0;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
        rec->f108 = 4;
        Stg_init_script_pair_cursor(rec, sub, 7);
        rec->f0D = 0;
        rec->state = rec->state + 1;
    }
    if (D_800C4C58 == 0xA) {
        Stg_init_script_pair_cursor(rec, sub, 8);
    }
}


/* Switch on D_800C4C58, then Stg_init_script_pair_cursor(rec, rec + 0x4E0, v) with v = 0xB for 0x28 and 5, 0xC for 0x14, 0xD for 0x5A, 0xE for 0x69. Other values do nothing. */
void St19_select_actor_script_by_stage_id(StgRec *r) {
    s32 sel;
    u8 *sub = (u8 *)r + 0x4E0; /* PS1-layout */

    switch (D_800C4C58) {
    case 0x28:
    case 5:
        sel = 0xB;
        break;
    case 0x14:
        sel = 0xC;
        break;
    case 0x5A:
        sel = 0xD;
        break;
    case 0x69:
        sel = 0xE;
        break;
    default:
        return;
    }
    Stg_init_script_pair_cursor(r, (St19Rec14 *)sub, sel);
}

/* In state 0 calls Actor_anim_select_yaw_pose(rec, 6, 0), clears f0D and advances the state. Then, while D_800C4C58 is 0xA or 0x1E, calls Stg_init_script_pair_cursor
 * (argument 0xF) on the block at +0x4E0. */
/* FAKEMATCH(D7, edited body): the existing f4E0 view is formed at entry and used once after the optional animation call (ruling 2026-11-02; R2 2026-11-11 requires a real typed member). */
void St19_step_actor_clip_06_script_cues(StgRec *actor) {
    St19Rec14 *sub = (St19Rec14 *)actor->f4E0;

    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 6, 0);
        actor->f0D = 0;
        actor->state++;
    }
    if (D_800C4C58 == 0xA || D_800C4C58 == 0x1E) {
        Stg_init_script_pair_cursor(actor, sub, 0xF);
    }
}

/* When D_800C4C58 is 1, 0x1E, 0x32 or 0x50: calls Stg_init_script_pair_cursor(record, record + 0x4E0, 0x11). */
void St19_step_actor_script_11_cues(StgRec *r) {
    u8 *sub = r->f4E0;
    s32 stage = D_800C4C58;

    if (stage == 0x1E || (stage < 0x1F ? stage == 1 : (stage == 0x32 || stage == 0x50))) {
        Stg_init_script_pair_cursor((u8 *)r, (St19Rec14 *)sub, 0x11);
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 7, 0); Stg_init_script_pair_cursor(rec, rec + 0x4E0, 0x12); f0D = 0; state++. Then Stg_init_script_pair_cursor(rec, rec + 0x4E0, 0x13) when D_800C4C58 == 5, and (..., 0x12) when it == 0x3C. */
/* FAKEMATCH(D7, addr-across-call, edited body): +0x4E0 sub-record and scene timer addresses survive calls (refused 2026-11-02 / 11-09); redundant state cast removed. */
void St19_step_actor_clip_07_script_cues(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    u8 *sub;
    s32 *pv;

    sub = (u8 *)r + 0x4E0; /* PS1-layout */
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 7, 0);
        Stg_init_script_pair_cursor(r, (St19Rec14 *)sub, 0x12);
        r->f0D = 0;
        r->state = r->state + 1;
    }
    pv = &D_800C4C58;
    if (*pv == 5) {
        Stg_init_script_pair_cursor(r, (St19Rec14 *)sub, 0x13);
    }
    if (*pv == 0x3C) {
        Stg_init_script_pair_cursor(r, (St19Rec14 *)sub, 0x12);
    }
}

/* Starts clip 8 and script 0x14. Selects script cues 0x15, 0x16 and 0x17 at
 * scene counts 0x1E, 0x87 and 0x8C or 0x96. */
void St19_step_actor_clip_08_script_cues(StgRec *actor) {
    St19Rec14 *cursor;

    cursor = (St19Rec14 *)actor->f4E0;
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        Stg_init_script_pair_cursor(actor, cursor, 0x14);
        actor->f0D = 0;
        actor->state++;
    }
    switch (D_800C4C58) {
    case 0x1E:
        Stg_init_script_pair_cursor(actor, cursor, 0x15);
        break;
    case 0x87:
        Stg_init_script_pair_cursor(actor, cursor, 0x16);
        break;
    case 0x8C:
    case 0x96:
        Stg_init_script_pair_cursor(actor, cursor, 0x17);
        break;
    }
}

/* Sets the script actor's starting Z and clears its alternate animation flag. */
void St19_place_script_actor_at_z_300(StgRec *actor) {
    if (actor->state == 0) {
        actor->pos.z = 0x12C;
        actor->f0D = 0;
        actor->state += 1;
    }
}

/* Starts clip 9 and script 0x18 at Z = 0x64. Selects script cues 0x19, 0x1A
 * and 0x18 at their scene counts. */
void St19_step_actor_clip_09_script_cues(StgRec *actor) {
    St19Rec14 *cursor = (St19Rec14 *)actor->f4E0;

    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 9, 0);
        Stg_init_script_pair_cursor(actor, cursor, 0x18);
        actor->pos.z = 0x64;
        actor->f0D = 0;
        actor->state++;
    }
    switch (D_800C4C58) {
    case 0x69:
    case 0xA:
        Stg_init_script_pair_cursor(actor, cursor, 0x19);
        break;
    case 0x50:
        Stg_init_script_pair_cursor(actor, cursor, 0x1A);
        break;
    case 0xAA:
        Stg_init_script_pair_cursor(actor, cursor, 0x18);
        break;
    }
}

/* Starts clip 0xA and script 0x19 at scene count 0xA, then returns to script
 * 0x18 at count 0x69. */
void St19_step_actor_clip_0A_script_cues(StgRec *actor) {
    St19Rec14 *cursor = (St19Rec14 *)actor->f4E0;

    switch (D_800C4C58) {
    case 0xA:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
        Stg_init_script_pair_cursor((u8 *)actor, cursor, 0x19);
        break;
    case 0x69:
        Stg_init_script_pair_cursor((u8 *)actor, cursor, 0x18);
        break;
    }
}

/* At scene count 0x9B, starts clip 0xB and selects actor script 0x1B.
 * Takes script cues 0x1C and 0x1D at the later counts 0xAA and 0xC8. */
void St19_select_late_actor_script_cues(StgRec *actor) {
    St19Rec14 *cursor;

    cursor = (St19Rec14 *)actor->f4E0;
    switch (D_800C4C58) {
    case 0x9B:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xB, 0);
        actor->f114 = 0x14;
        Stg_init_script_pair_cursor(actor, cursor, 0x1B);
        actor->f0D = 0;
        break;
    case 0xAA:
        Stg_init_script_pair_cursor(actor, cursor, 0x1C);
        break;
    case 0xC8:
        Stg_init_script_pair_cursor(actor, cursor, 0x1D);
        break;
    }
}

/* First call (state 0): sets pos to (0x3C, 0, 0x96) and f56 to 0, calls Actor_anim_select_yaw_pose(rec, 1, 0), sets f114 to 7, calls Stg_init_script_pair_cursor
 * (argument 0x1F) on the block at +0x4E0, clears f0D and advances f0E and the state. Afterwards, while f0E is nonzero, subtracts 8 from
 * pos.z. */
/* FAKEMATCH(D7): the +0x4E0 sub-record address is held across Actor_anim_select_yaw_pose for one call (refused 2026-11-02). */
void St19_step_actor_clip_01_slide_z(StgRec *rec) {
    u8 *sub_rec;

    sub_rec = (u8 *)rec + 0x4E0; /* PS1-layout */
    if (rec->state == 0) {
        rec->pos.x = 0x3C;
        rec->pos.y = 0;
        rec->pos.z = 0x96;
        rec->f56 = 0;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->f114 = 7;
        Stg_init_script_pair_cursor(rec, (St19Rec14 *)sub_rec, 0x1F);
        rec->f0D = 0;
        /* NEEDED: rec->f0E cached in a local of its own type (for this store and the test below): 17 differing lines, 180 -> 176 B (formlint) */
        rec->f0E = rec->f0E + 1;
        rec->state = rec->state + 1;
    }
    if ((s8) rec->f0E != 0) {
        rec->pos.z = rec->pos.z - 8;
    }
}

extern s32 St19_first_model_row_sequences[];
extern s32 St19_second_model_row_sequences[];

/* Init of the record sub: f04, f00, f0A, f06 = 0; f08, f02 = -1; f0C = St19_first_model_row_sequences[idx]; f10 = St19_second_model_row_sequences[idx]. */
void Stg_init_script_pair_cursor(void *owner, St19Rec14 *sub, s32 idx) {
    sub->first_index = 0;
    sub->first_value = 0;
    sub->second_index = 0;
    sub->second_value = 0;
    sub->second_previous = -1;
    sub->first_previous = -1;
    sub->first_script = St19_first_model_row_sequences[idx];
    sub->second_script = St19_second_model_row_sequences[idx];
}

void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
/* Steps two halfword streams of the record tab. Stream A is at f0C with index f04, stream B at f10 with index f0A. For each: when the entry after the current one is not 0x3FFF, the index goes back to 0 if that entry is 0x7FFF, else index++. The current entry is stored in f00 (A) or f06 (B); when it differs from the last value (f02 or f08), Model_rows_copy_with_delta(rec->f88, 0x10000F for A, 0x120011 for B, Math_pack_divmod_scaled(value, 0x33, 0x37, 5)) is called. The last value (f02 or f08) is then updated.
 * Family 332: the same code as st0b's two copies (St19_early_script_actor_frame_update's +0x4E0 block). */
void Stg_step_model_row_halfword_script_pair_rows_10_12(void *rec, void *tab) {
    StgTabRec *scripts = (StgTabRec *)tab;
    u32 entry;

    /* NEEDED (formlint plain variants): reread scripts->f0C x3 cached in a new local of the field's own
     * type: 5 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2 + 2) == 0x7FFF) {
            scripts->f04 = 0;
        } else {
            scripts->f04 = scripts->f04 + 1;
        }
    }
    entry = *(u16 *)(PS1_P(u8, (u32)scripts->f0C) + scripts->f04 * 2);
    scripts->f00 = entry;
    if ((s16)entry != scripts->f02) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x10000F, Math_pack_divmod_scaled((s16)entry, 0x33, 0x37, 5));
    }
    scripts->f02 = scripts->f00;

    /* NEEDED (formlint plain variants): reread scripts->f10 x3 cached in a new local of the field's own
     * type: 10 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2 + 2) == 0x7FFF) {
            scripts->f0A = 0;
        } else {
            scripts->f0A = scripts->f0A + 1;
        }
    }
    entry = *(u16 *)(PS1_P(u8, (u32)scripts->f10) + scripts->f0A * 2);
    scripts->f06 = entry;
    if ((s16)entry != scripts->f08) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x120011, Math_pack_divmod_scaled((s16)entry, 0x33, 0x37, 5));
    }
    scripts->f08 = scripts->f06;
}

/* Slot 0 of the step table St19_group_09_phases. On its first call (state 0) turns the actor to yaw f56 = -0x600, starts clip 1
 * (Actor_anim_select_yaw_pose(rec, 1, 0)) and advances state; every call then unpacks the pose (Actor_anim_unpack_pose) and builds it
 * (Actor_pose_build_yaw). Copy: St19_turn_start_animation_1_then_unpack_pose_b (St19_actor_clip_phases). */
void St19_turn_start_animation_1_then_unpack_pose(StgRec *r) {
    if (r->state == 0) {
        r->f56 = -0x600;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state = r->state + 1;
    }
    Actor_anim_unpack_pose((u8 *)r);
    Actor_pose_build_yaw((u8 *)r);
}

/* Slot 1 of the group-09 step table St19_group_09_phases (before St19_group_09_step_clip_02). On its first call
 * (state 0) starts clip 1 (Actor_anim_select_yaw_pose(rec, 1, 0)) and advances state; every call then ticks the
 * animation (Actor_anim_tick_b). Copies: st16 Stg_step_animation_1, Stg_step_animation_1_b (group 0B). */
void Stg_step_animation_1(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state = rec->state + 1;
    }
    Actor_anim_tick_b(rec);
}

/* Places the group 09 actor, turns it and starts clip 2 on entry.
 * Updates the pose in phase 1 and ticks the animation in phase 2. */
void St19_group_09_step_clip_02(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x5A;
        actor->pos.y = -0x23;
        actor->pos.z = 0x154;
        actor->f56 = -0x1C0;
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
        actor->state++;
        /* fallthrough */
    case 1:
        Actor_anim_unpack_pose((u8 *)actor);
        Actor_pose_build_yaw((u8 *)actor);
        return;
    case 2:
        Actor_anim_tick_b(actor);
        return;
    }
}

/* Switch on state (byte +0x0A). 0: halfwords +0x14 = -0x1E, +0x16 = -1, +0x18 = 0x122, +0x56 = -0x200; Actor_anim_select_yaw_pose(rec, 3, 0); state++; falls into 1: Actor_anim_tick_b(rec). */
void St19_group_09_step_clip_03(StgRec *h) {
    u8 *p = (u8 *)h;
    u32 st;

    st = h->state;
    switch (st) {                              /* irregular */
    case 0:
        h->pos.x = -0x1E;
        h->pos.y = -1;
        h->pos.z = 0x122;
        h->f56 = -0x200;
        Actor_anim_select_yaw_pose(p, 3, 0);
        h->state = h->state + 1;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(p);
        return;
    }
}

/* Switch on state (byte +0x0A). 0: halfwords +0x14 = -0x1E, +0x16 = -1, +0x18 = 0x122, +0x56 = -0x3C0; Actor_anim_select_yaw_pose(rec, 4, 0); state++; falls into 1: Actor_anim_tick_b(rec). */
void St19_group_09_step_clip_04(StgRec *h) {
    u8 *p = (u8 *)h;
    u32 st;

    st = h->state;
    switch (st) {                              /* irregular */
    case 0:
        h->pos.x = -0x1E;
        h->pos.y = -1;
        h->pos.z = 0x122;
        h->f56 = -0x3C0;
        Actor_anim_select_yaw_pose(p, 4, 0);
        h->state = h->state + 1;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(p);
        return;
    }
}

/* Switch on state (byte +0x0A). 0: halfwords +0x14 = -0x1E, +0x16 = -1, +0x18 = 0x122, +0x56 = 0x400; Actor_anim_select_yaw_pose(rec, 5, 0); state++; falls into 1: Actor_anim_tick_b(rec). */
void St19_group_09_place_and_step_clip_05(StgRec *h) {
    u8 *p = (u8 *)h;
    u32 st;

    st = h->state;
    switch (st) {                              /* irregular */
    case 0:
        h->pos.x = -0x1E;
        h->pos.y = -1;
        h->pos.z = 0x122;
        h->f56 = 0x400;
        Actor_anim_select_yaw_pose(p, 5, 0);
        h->state = h->state + 1;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(p);
        return;
    }
}

/* Switch on state. 0: pos = (-0x1E, -1, 0x122), Actor_anim_select_yaw_pose(rec, 6, 0), state++, falls into 1: Actor_anim_tick_b(rec), pos.x -= 2. */
void St19_group_09_place_and_step_clip_06_negative_x(StgRec *r) {
    switch (r->state) {
    case 0:
        r->pos.x = -0x1E;
        r->pos.y = -1;
        r->pos.z = 0x122;
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        r->state++;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(r);
        r->pos.x -= 2;
        return;
    }
}

/* Switch on state. 0: pos.x = -0x4B0, Actor_anim_tick_b(rec), state++, falls into 1: Actor_anim_tick_b(rec), pos.x--. */
void St19_group_09_step_left_from_x_4B0(StgRec *r) {
    switch (r->state) {
    case 0:
        r->pos.x = -0x4B0;
        Actor_anim_tick_b(r);
        r->state++;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(r);
        r->pos.x--;
        return;
    }
}

/* Switch on state. 0: Actor_anim_select_yaw_pose(rec, 7, 0), state++, falls into 1: Actor_anim_tick_b(rec). */
void St19_group_09_step_clip_07(StgRec *r) {
    switch (r->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)r, 7, 0);
        r->state = r->state + 1;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b((u8 *)r);
        return;
    }
}

/* Switch on state. 0: Actor_anim_select_yaw_pose(rec, 8, 0), state++, falls into 1: Actor_anim_tick_b(rec). */
void St19_group_09_step_clip_08(StgRec *r) {
    switch (r->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
        r->state = r->state + 1;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b((u8 *)r);
        return;
    }
}

/* Switch on state. 0: Actor_anim_select_yaw_pose(rec, 9, 0), state++, falls into 1: Actor_anim_tick_b(rec). */
void St19_group_09_step_clip_09(StgRec *r) {
    switch (r->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)r, 9, 0);
        r->state = r->state + 1;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b((u8 *)r);
        return;
    }
}

/* Places the group 9 actor and starts clip 0x0A in the entry state.
 * The alternate state starts clip 0x0B. The remaining states
 * advance the active clip. */
void St19_group_09_step_clips_0A_and_0B(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0xA5A;
        actor->f56 = 0x4FC;
        actor->pos.z = 0x15E;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
        actor->state = 2;
        break;
    case 1:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xB, 0);
        actor->state = 3;
        break;
    case 2:
        Actor_anim_unpack_pose((u8 *)actor);
        Actor_pose_build_yaw((u8 *)actor);
        break;
    case 3:
        Actor_anim_tick_b((u8 *)actor);
        break;
    }
}

extern u32 St19_group_09_phases[];

/* Runs the state handler of a stage record: calls the function that the table St19_group_09_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St19_dispatch_group_09_phase(StgRec *obj) {
    PS1_FN(StgFn, St19_group_09_phases[obj->f09])(obj);
}
