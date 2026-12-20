#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/st19ent.h"
#include "ovl/st19_scriptcur.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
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
void Table_lookup_entry_stage(u8 *a, u8 *b);
typedef struct {
    s16 first_value;
    s16 first_previous;
    s16 first_index;
    s16 second_value;
    s16 second_previous;
    s16 second_index;
    s32 first_script;
    s32 second_script;
} St19Rec14;
PS1_LAYOUT(St19Rec14, 0x14);
void Stg_init_script_pair_cursor(void *, St19Rec14 *, s32);
void St19_init_early_script_actor(StgRec *arg0);
void St19_step_actor_negative_z_until_script_1_cue(StgRec *arg0);
void St19_step_actor_clip_04_script_cues(StgRec *arg0);
void St19_step_actor_clip_05_script_cues(StgRec *arg0);
void St19_select_actor_script_by_stage_id(StgRec *arg0);
void St19_step_actor_clip_06_script_cues(StgRec *arg0);
void St19_step_actor_script_11_cues(StgRec *arg0);
void St19_step_actor_clip_07_script_cues(StgRec *arg0);
void St19_place_script_actor_at_z_300(StgRec *actor);
void St19_step_actor_clip_09_script_cues(StgRec *actor);
void St19_select_late_actor_script_cues(StgRec *arg0);
void St19_step_actor_clip_01_slide_z(StgRec *arg0);
extern s32 St19_first_model_row_sequences[];
extern s32 St19_second_model_row_sequences[];
void St19_group_09_step_clip_02(StgRec *arg0);
void St19_group_09_step_clip_03(StgRec *h);
void St19_group_09_step_clip_04(StgRec *h);
void St19_group_09_place_and_step_clip_05(StgRec *h);
void St19_group_09_place_and_step_clip_06_negative_x(StgRec *arg0);
void St19_group_09_step_left_from_x_4B0(StgRec *arg0);
void St19_group_09_step_clip_07(StgRec *arg0);
void St19_group_09_step_clip_08(StgRec *arg0);
void St19_group_09_step_clip_09(StgRec *arg0);
void St19_group_09_step_clips_0A_and_0B(StgRec *actor);
extern u32 St19_group_09_phases[];
void St19_dispatch_group_09_phase(StgRec *arg0);
void Stg_step_model_row_script_pair_rows_10_12(StgRec *, St19ScriptCur *);
extern u8 D_800C4C48[];
extern u8 D_800C4C50;
void Stg_start_first_script_cursor(void *arg0, St19ScriptCur *arg1, s32 arg2);
void Stg_start_second_script_cursor(void *arg0, St19ScriptCur *arg1, s32 arg2);

/* Saves the actor transform and initializes its cursors on entry.
 * Selects scripts from the group 9 scene cue and frame, then advances the cursors. */
/* FAKEMATCH(addr-across-call, edited body): `scene`, the address of the scene record, is taken once and kept across the calls for its one field f10 (refused 2026-11-09, st19 St19_step_actor_clip_07_script_cues). */
void St19_step_group_09_actor_cues(ObjHdr *h) {
    SceneRec *scene;
    St19ScriptCur *sub;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    sub = &((St19ScriptRec *)h)->cur;
    scene = (SceneRec *)D_800C4C48;
    if (((StgRec *)h)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)h, NULL);
        ((StgRec *)h)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)h, 0x200, 0);
        ((StgRec *)h)->f15E = 0x4210;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->anim_id = 0;
        ((StgRec *)h)->prev_anim_id = 0xFF;
        sub->f02 = 0;
        sub->frame = 0;
        Stg_start_first_script_cursor(h, sub, 0);
        Stg_start_second_script_cursor(h, sub, 0);
        ((StgRec *)h)->f08 += 1;
    }
    St19_dispatch_group_09_phase((StgRec *)h);
    switch (D_800C4C50) {
    case 0:
        if (scene->record_frames == 1) {
            Stg_start_second_script_cursor(h, sub, 0);
            Stg_start_first_script_cursor(h, sub, 0);
        }
        break;
    case 7:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor(h, sub, 1);
        }
        if (scene->record_frames == 0x14) {
            Stg_start_second_script_cursor(h, sub, 1);
            Stg_start_first_script_cursor(h, sub, 2);
        }
        break;
    case 9:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor(h, sub, 3);
        }
        if (scene->record_frames == 0x18) {
            Stg_start_first_script_cursor(h, sub, 4);
        }
        if (scene->record_frames == 0x20) {
            Stg_start_first_script_cursor(h, sub, 0xC);
        }
        break;
    case 11:
        if (scene->record_frames == 1) {
            Stg_start_second_script_cursor(h, sub, 3);
            Stg_start_first_script_cursor(h, sub, 5);
        }
        if (scene->record_frames == 0x14) {
            Stg_start_first_script_cursor(h, sub, 5);
        }
        if (scene->record_frames == 0x32) {
            Stg_start_first_script_cursor(h, sub, 5);
        }
        break;
    case 12:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor(h, sub, 5);
            Stg_start_second_script_cursor(h, sub, 3);
        }
        if (scene->record_frames == 0x32) {
            Stg_start_first_script_cursor(h, sub, 5);
        }
        if (scene->record_frames == 0x8C) {
            Stg_start_first_script_cursor(h, sub, 7);
        }
        break;
    case 14:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor(h, sub, 8);
            Stg_start_second_script_cursor(h, sub, 4);
        }
        if (scene->record_frames == 0xA) {
            Stg_start_first_script_cursor(h, sub, 9);
            Stg_start_second_script_cursor(h, sub, 5);
        }
        break;
    case 16:
        if (scene->record_frames == 0xA) {
            Stg_start_first_script_cursor(h, sub, 0xA);
            Stg_start_second_script_cursor(h, sub, 2);
        }
        if (scene->record_frames == 0x29) {
            Stg_start_first_script_cursor(h, sub, 0xA);
            Stg_start_second_script_cursor(h, sub, 2);
        }
        if (scene->record_frames == 0x32) {
            Stg_start_first_script_cursor(h, sub, 0xA);
        }
        if (scene->record_frames == 0x46) {
            Stg_start_first_script_cursor(h, sub, 0xA);
            Stg_start_second_script_cursor(h, sub, 7);
        }
        break;
    case 17:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor(h, sub, 0xB);
            Stg_start_second_script_cursor(h, sub, 6);
        }
        break;
    }
    Stg_step_model_row_script_pair_rows_10_12((StgRec *)h, sub);
    sub->frame += 1;
}

extern u32 St19_first_script_cursor_scripts[];
/* Sets fE = 0, fC = 0, fD = -1 and loads the word f04 from St19_first_script_cursor_scripts[idx]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor(void *rec, St19ScriptCur *ini, s32 idx) {
    ini->first_index = 0;
    ini->first_value = 0;
    ini->first_previous = -1;
    ini->first_script = St19_first_script_cursor_scripts[idx];
}

extern u32 St19_second_script_cursor_scripts[];
/* Sets f11 = 0, fF = 0, f10 = -1 and loads the word f08 from St19_second_script_cursor_scripts[idx]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor(void *rec, St19ScriptCur *ini, s32 idx) {
    ini->second_index = 0;
    ini->second_value = 0;
    ini->second_previous = -1;
    ini->second_script = St19_second_script_cursor_scripts[idx];
}

void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);

/* Advances two byte-string cursors. For the string at f04 with position fE: when the s8 at [fE +
 * 1] is not 0x7E, fE becomes 0 if that byte is 0x7F and fE + 1 otherwise; fC = the byte at [fE];
 * when (s8)fC differs from fD calls Model_rows_copy_with_delta(rec->f88, 0x10000F, Math_pack_divmod_scaled((s8)fC, 0x33,
 * 0x37, 5)); fD = fC. The same for the string at f08 with f11, fF, f10, calling Model_rows_copy_with_delta with
 * 0x120011. */
void Stg_step_model_row_script_pair_rows_10_12(StgRec *r, St19ScriptCur *sc) {
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = sc->first_index;
    /* `sc->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->first_script)[idx + 1] == 0x7F) {
            sc->first_index = 0;
        } else {
            sc->first_index = idx + 1;
        }
    }
    sc->first_value = PS1_P(u8, sc->first_script)[sc->first_index];
    if ((s8)sc->first_value != sc->first_previous) {
        Model_rows_copy_with_delta(r->f88, 0x10000F, Math_pack_divmod_scaled((s8)sc->first_value, 0x33, 0x37, 5));
    }
    sc->first_previous = sc->first_value;
    idx2 = sc->second_index;
    /* `sc->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->second_script)[idx2 + 1] == 0x7F) {
            sc->second_index = 0;
        } else {
            sc->second_index = idx2 + 1;
        }
    }
    sc->second_value = PS1_P(u8, sc->second_script)[sc->second_index];
    if ((s8)sc->second_value != sc->second_previous) {
        Model_rows_copy_with_delta(r->f88, 0x120011, Math_pack_divmod_scaled((s8)sc->second_value, 0x33, 0x37, 5));
    }
    sc->second_previous = sc->second_value;
}

/* Slot 0 of the step table St19_actor_clip_phases, the copy of St19_turn_start_animation_1_then_unpack_pose (St19_group_09_phases). On
 * state 0 turns the actor to yaw f56 = -0x600, starts clip 1 (Actor_anim_select_yaw_pose(rec, 1, 0)) and advances state; every
 * call then unpacks the pose (Actor_anim_unpack_pose) and builds it (Actor_pose_build_yaw). */
void St19_turn_start_animation_1_then_unpack_pose_b(StgRec *r) {
    if (r->state == 0) {
        r->f56 = -0x600;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state = r->state + 1;
    }
    Actor_anim_unpack_pose((u8 *)r);
    Actor_pose_build_yaw((u8 *)r);
}

/* Places and turns the actor into clip 2, then updates its pose.
 * The following step advances the animation. */
void St19_step_actor_clip_02(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x50;
        actor->pos.y = -1;
        actor->pos.z = 0x258;
        actor->f56 = -0x300;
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

/* Places the actor and selects clip 3 on entry. Each update ticks
 * the animation and subtracts two from X. */
void St19_step_actor_clip_03_walk_left(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x50;
        actor->pos.y = -1;
        actor->pos.z = 0x258;
        actor->f56 = 0x480;
        Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
        actor->state++;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(actor);
        actor->pos.x -= 2;
        return;
    }
}

/* Places the actor at X = -0x514 when the cue starts.
 * Ticks the current clip and moves the actor one unit left per update. */
void St19_step_actor_left_from_x_514(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x514;
        Actor_anim_tick_b(actor);
        actor->state++;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(actor);
        actor->pos.x--;
        return;
    }
}

/* Places the actor and selects clip 4 on entry. Updates the pose
 * in the next phase, then ticks the animation in phase 2. */
void St19_step_actor_clip_04(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x672;
        actor->pos.y = -0xA;
        actor->pos.z = 0x28A;
        Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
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

/* Sets the actor's X, Z and facing before selecting clip 5.
 * Applies the pose or ticks the animation according to the phase. */
void St19_step_actor_clip_05(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x9F6;
        actor->pos.z = 0x186;
        actor->f56 = 0x200;
        Actor_anim_select_yaw_pose((u8 *)actor, 5, 0);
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

extern u32 St19_actor_clip_phases[];

/* Runs the state handler of a stage record: calls the function that the table St19_actor_clip_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St19_dispatch_actor_clip_phase(StgRec *obj) {
    PS1_FN(StgFn, St19_actor_clip_phases[obj->f09])(obj);
}

void Table_lookup_entry_stage(u8 *a, u8 *b);

/* Saves the previous position, fixed-point position and rotation (pos2, fix2, rot2) and fAC in fAD. When f08 is 0:
 * Table_lookup_entry_stage, the scale (f158 x/y 0x200, f15C z 0x200 via STG_SET_SCALEZ_COLOUR, then the colour f15E 0x4210, its
 * own halfword store in the asm), f78 = 0, fAC = 0, fAD = 0xFF, f08++. Then the state handler (St19_dispatch_actor_clip_phase). */
void St19_step_group_0A_actor(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    if (((StgRec *)h)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)h, (u8 *)0);
        ((StgRec *)h)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)h, 0x200, 0);
        ((StgRec *)h)->f15E = 0x4210;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->anim_id = 0;
        ((StgRec *)h)->prev_anim_id = 0xFF;
        ((StgRec *)h)->f08++;
    }
    St19_dispatch_actor_clip_phase((StgRec *)h);
}

extern u32 St19_group_actor_phases[];
void Stg_step_model_row_halfword_script_pair_2A_40(void *arg0, void *arg1);
/* Per-frame step of st19's group actor (an outer ObjCall handler, `St19_pool_40_kind_0B_handlers[7]`): runs its state handler
 * St19_group_actor_phases[f09] (slot 0 St19_init_group_actor_script_cursors), then snapshots the position, fixed-point position and rotation
 * that handler left (pos2/fix2/rot2) before it steps the animation (Actor_anim_tick_b when f0D is 0, else Actor_anim_unpack_pose and
 * Actor_pose_build_yaw) and its script cursors at +0x4E0 (Stg_step_model_row_halfword_script_pair_2A_40). Same family as St19_early_script_actor_frame_update (relocation-masked match). */
/* FAKEMATCH(D7): the +0x4E0 block address is formed at the top and passed once after the state handler and the animation calls (D7 pointer across calls, refused 2026-11-02; R2 covers one call of a real member, 2026-11-11) */
void St19_group_actor_frame_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *blk;

    /* device: early address held across calls (D7), refused */
    blk = (u8 *)obj + 0x4E0; /* PS1-layout */
    PS1_FN(StgFn, St19_group_actor_phases[obj->f09])(obj);
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    if (obj->f0D == 0) {
        Actor_anim_tick_b((u8 *)obj);
    } else {
        Actor_anim_unpack_pose((u8 *)obj);
        Actor_pose_build_yaw((u8 *)obj);
    }
    Stg_step_model_row_halfword_script_pair_2A_40(obj, blk);
}

void Stg_select_halfword_script_pair(u8 *arg0, St19Ent *arg1, s32 arg2);

/* When state is 0: f54 = 0, f56 = 0x400, f58 = 0, f158 = 0x02000200, the word at 0x15C =
 * 0x42100200, f00 |= 2, Table_lookup_entry_stage, Actor_anim_select_yaw_pose(rec, 1, 0), Stg_select_halfword_script_pair on the sub-record
 * at f4E0 with index 1, f0D = 0, f09++, state++. */
/* FAKEMATCH(D7): the f4E0 sub-record address is read at the top and passed once after Table_lookup_entry_stage and Actor_anim_select_yaw_pose (D7 one-use pointer, refused 2026-11-02; R2 covers one call, 2026-11-11) */
void St19_init_group_actor_script_cursors(StgRec *r) {
    u8 *sub = r->f4E0;

    if (r->state == 0) {
        r->rot_x = 0;
        r->f56 = 0x400;
        r->rot_z = 0;
        r->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
        r->f00 |= 2;
        Table_lookup_entry_stage((u8 *)r, NULL);
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        Stg_select_halfword_script_pair((u8 *)r, (St19Ent *)sub /* PS1-layout */, 1);
        r->f0D = 0;
        r->f09++;
        r->state++;
    }
}

void Actor_anim_select_yaw_pose(u8 *, s32, s32);

void Actor_anim_select_yaw_pose(u8 *, s32, s32);

/* Per-stage setup: switch on the stage id D_800C4C58. Some ids start sound slot n
 * with Actor_anim_select_yaw_pose(rec, n, 0); some reset the sub-record at +0x4E0 with
 * Stg_select_halfword_script_pair and the table index 4..8. Ids 0x168 and 0x214 share index 8. */
void St19_setup_stage_entry(StgRec *rec) {
    /* Typed sub-record pointer, used by the five Stg_select_halfword_script_pair calls, whose second
     * parameter really is St19Ent * (it writes all its fields): ruling (b), 2026-11-01. */
    St19Ent *ent = (St19Ent *)rec->f4E0; /* PS1-layout */

    switch (D_800C4C58) {
    case 0xBA:
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        Stg_select_halfword_script_pair((u8 *)rec, ent, 4);
        break;
    case 0xEB:
        Stg_select_halfword_script_pair((u8 *)rec, ent, 5);
        break;
    case 0x104:
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        Stg_select_halfword_script_pair((u8 *)rec, ent, 6);
        break;
    case 0x17C:
        Stg_select_halfword_script_pair((u8 *)rec, ent, 7);
        break;
    case 0x1F4:
        Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
        break;
    case 0x168:
    case 0x214:
        Stg_select_halfword_script_pair((u8 *)rec, ent, 8);
        break;
    case 0x258:
        Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
        break;
    }
}

extern s32 St19_halfword_script_pair_scripts[];

/* Restarts the two halfword-script cursors of the St19Ent at +0x4E0 on script pair idx: f08 = f02 = -1, f04,
 * f00, f0A, f06 = 0, and both scripts f0C and f10 = St19_halfword_script_pair_scripts[idx]; the owner argument is unused. Called by
 * St19_setup_stage_entry and St19_init_group_actor_script_cursors; st17's copy is the same function (relocation-masked match). */
void Stg_select_halfword_script_pair(u8 *rec, St19Ent *ini, s32 idx) {
    ini->second_previous = -1;
    ini->first_previous = -1;
    ini->first_index = 0;
    ini->first_value = 0;
    ini->second_index = 0;
    ini->second_value = 0;
    ini->first_script = St19_halfword_script_pair_scripts[idx];
    ini->second_script = St19_halfword_script_pair_scripts[idx];
}

/* Advances two halfword-string cursors in a StgTabRec. For the string at f0C with index f04: when
 * the s16 at [f04 + 1] is not 0x3FFF, f04 becomes 0 if that value is 0x7FFF and f04 + 1 otherwise;
 * f00 = the u16 at [f04]; when (s16)f00 differs from f02 calls Model_rows_copy_with_delta(rec->f88, 0x110010,
 * Math_pack_divmod_scaled(value, 0x2A, 0x40, 6)); f02 = f00. The same for the string at f10 with f0A, f06,
 * f08, using 0x130012. */
void Stg_step_model_row_halfword_script_pair_2A_40(void *rec, void *tab) {
    StgTabRec *t = (StgTabRec *)tab;
    u32 val;

    /* NEEDED (formlint plain variants): reread t->f0C x3 cached in a new local of the field's own
     * type: 5 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x110010, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = t->f00;

    /* NEEDED (formlint plain variants): reread t->f10 x3 cached in a new local of the field's own
     * type: 10 differing lines.
     */
    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        Model_rows_copy_with_delta(((StgRec *)rec)->f88, 0x130012, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = t->f06;
}

/* Group 0B actor mode 0 (St19_group_0B_phases[0]): on entry sets the heading f56 to -0x380 and selects clip 1 (Actor_anim_select_yaw_pose);
 * every frame it only unpacks and poses the current frame (Actor_anim_unpack_pose, Actor_pose_build_yaw) without ticking the clip, so the
 * actor holds the clip's pose. */
void St19_group_0B_hold_clip_01_pose(StgRec *actor) {
    if (actor->state == 0) {
        actor->f56 = -0x380;
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        actor->state = actor->state + 1;
    }
    Actor_anim_unpack_pose((u8 *)actor);
    Actor_pose_build_yaw((u8 *)actor);
}

/* Slot 1 of the group-0B step table St19_group_0B_phases (before St19_group_0B_step_clip_02). On its first call
 * (state 0) starts clip 1 (Actor_anim_select_yaw_pose(rec, 1, 0)) and advances state; every call then ticks the
 * animation (Actor_anim_tick_b). The group-09 copy is Stg_step_animation_1. */
void Stg_step_animation_1_b(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state = rec->state + 1;
    }
    Actor_anim_tick_b(rec);
}
void Actor_anim_tick_b(void *);

/* Group 0B actor mode 2 (St19_group_0B_phases[2]): selects clip 2 on entry, then ticks it each frame (Actor_anim_tick_b). */
void St19_group_0B_step_clip_02(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
        actor->state += 1;
    }
    Actor_anim_tick_b(actor);
}
void Actor_anim_tick_b(void *);

/* Group 0B actor mode 3 (St19_group_0B_phases[3]): sets the heading f56 to -0x400 and selects clip 3 on entry, then ticks it each frame. */
void St19_group_0B_step_clip_03(StgRec *actor) {
    if (actor->state == 0) {
        actor->f56 = -0x400;
        Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
        actor->state = actor->state + 1;
    }
    Actor_anim_tick_b(actor);
}

/* Group 0B actor mode 4 (St19_group_0B_phases[4]): selects clip 4 on entry, then ticks it each frame (Actor_anim_tick_b). */
void St19_group_0B_step_clip_04(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
        actor->state = actor->state + 1;
    }
    Actor_anim_tick_b(actor);
}

/* The group 0B pose table selects this empty callback.
 * St19_group_0B_phases word 5. */
void St19_step_group_0B_pose_05_idle(StgRec *unused) {}

/* The group 0B pose table selects this empty callback.
 * St19_group_0B_phases word 6. */
void St19_step_group_0B_pose_06_idle(StgRec *unused) {}

/* The group 0B pose table selects this empty callback.
 * St19_group_0B_phases word 7. */
void St19_step_group_0B_pose_07_idle(StgRec *unused) {}

/* The group 0B mode 8 handler selects one of clips 5 through 0xA from the requested state.
 * State 1 continues the selected clip. */
void St19_group_0B_step_clips_05_to_0A(StgRec *actor) {
    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 5, 0);
        actor->state = 1;
        break;
    case 2:
        Actor_anim_select_yaw_pose((u8 *)actor, 6, 0);
        actor->state = 1;
        break;
    case 3:
        Actor_anim_select_yaw_pose((u8 *)actor, 7, 0);
        actor->state = 1;
        break;
    case 4:
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->state = 1;
        break;
    case 5:
        Actor_anim_select_yaw_pose((u8 *)actor, 9, 0);
        actor->state = 1;
        break;
    case 6:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
        actor->state = 1;
        break;
    }
    Actor_anim_tick_b(actor);
}

/* The group 0B pose table selects this empty callback.
 * St19_group_0B_phases word 9. */
void St19_step_group_0B_pose_09_idle(StgRec *unused) {}

/* Sets entry yaw and selects clip 0x0B. Reloads the pose in state one
 * and ticks the animation in state two. */
void St19_step_actor_clip_0B(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->f56 = -0x200;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xB, 0);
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

/* Selects clip 0x0C on entry. Reloads the pose in state one and
 * ticks the animation in state two. */
void St19_step_actor_clip_0C(StgRec *actor) {
    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xC, 0);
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

/* Sets entry yaw and selects clip 0x0D. Reloads the pose in state one
 * and ticks the animation in state two. */
void St19_step_actor_clip_0D(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->f56 = -0x300;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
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

/* Selects clip 0x0E with yaw -0x300 on entry. Advances the
 * clip immediately and on each subsequent active update. */
void St19_step_actor_clip_0E(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->f56 = -0x300;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xE, 0);
        actor->state++;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(actor);
        return;
    }
}

/* Sets entry yaw and selects clip 0x0F. Each update ticks the
 * animation and subtracts two from X. */
void St19_step_actor_clip_0F_walk_left(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->f56 = 0x480;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xF, 0);
        actor->state++;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(actor);
        actor->pos.x -= 2;
        return;
    }
}

/* Places the actor at X = -0x4E2 on entry and ticks the current
 * clip. The active state ticks the clip and subtracts one from X. */
void St19_place_actor_and_step_left(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0x4E2;
        Actor_anim_tick_b(actor);
        actor->state++;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b(actor);
        actor->pos.x--;
        return;
    }
}

/* Calls Actor_anim_unpack_pose and Actor_pose_build_yaw on the record. */
void St19_rebuild_actor_pose_yaw(StgRec *h) {
    u8 *p = (u8 *)h;
    Actor_anim_unpack_pose(p);
    Actor_pose_build_yaw(p);
}

/* Starts clip 0x10 on entry and advances it each tick.
 * Used by group 0B at actor mode 0x11. */
void St19_step_actor_clip_10(StgRec *actor) {
    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 0x10, 0);
        actor->state = actor->state + 1;
        /* fallthrough */
    case 1:
        Actor_anim_tick_b((u8 *)actor);
        return;
    }
}

/* The group 0B mode 0x12 handler sets X and yaw on entry and selects clips 0x11 through 0x13.
 * State 3 continues the selected clip. */
void St19_group_0B_step_clips_11_to_13(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->pos.x = -0xAF0;
        actor->f56 = -0x400;
        Actor_anim_select_yaw_pose((u8 *)actor, 0x11, 0);
        actor->state = 3;
        break;
    case 1:
        Actor_anim_select_yaw_pose((u8 *)actor, 0x12, 0);
        actor->state = 3;
        break;
    case 2:
        Actor_anim_select_yaw_pose((u8 *)actor, 0x13, 0);
        actor->state = 3;
        break;
    case 3:
        Actor_anim_tick_b(actor);
        break;
    }
}

extern u32 St19_group_0B_phases[];

/* Runs the state handler of a stage record: calls the function that the table St19_group_0B_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St19_dispatch_group_0B_phase(StgRec *obj) {
    PS1_FN(StgFn, St19_group_0B_phases[obj->f09])(obj);
}

void Stg_step_model_row_script_pair_2A_40(StgRec *, St19ScriptCur *);
void Stg_start_second_script_cursor_b(void *arg0, St19ScriptCur *arg1, s32 arg2);
void Stg_start_first_script_cursor_b(void *arg0, St19ScriptCur *arg1, s32 arg2);

/* Saves the actor transform and initializes its cursors on entry.
 * Selects scripts from the group 0x0B scene cue and frame, then advances the cursors. */
/* FAKEMATCH(addr-across-call, edited body): `scene`, the address of the scene record, is taken once and kept across the calls for its one field f10 (refused 2026-11-09, st19 St19_step_actor_clip_07_script_cues). */
void St19_step_group_0B_actor_cues(ObjHdr *h) {
    SceneRec *scene;
    St19ScriptCur *sub;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    sub = &((St19ScriptRec *)h)->cur;
    scene = (SceneRec *)D_800C4C48;
    if (((StgRec *)h)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)h, NULL);
        ((StgRec *)h)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)h, 0x200, 0);
        ((StgRec *)h)->f15E = 0x4210;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->anim_id = 0;
        ((StgRec *)h)->prev_anim_id = 0xFF;
        sub->f02 = 0;
        sub->frame = 0;
        Stg_start_first_script_cursor_b(h, sub, 0);
        Stg_start_second_script_cursor_b(h, sub, 0x1B);
        ((StgRec *)h)->f08 += 1;
    }
    St19_dispatch_group_0B_phase((StgRec *)h);
    switch (D_800C4C50) {
    case 0:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0x32) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0x46) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0x5A) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0x6E) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0x82) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0x96) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0xD2) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0xE6) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0xFA) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        break;
    case 1:
        if (scene->record_frames == 1) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0xA) {
            Stg_start_second_script_cursor_b(h, sub, 0);
        }
        if (scene->record_frames == 0x1E) {
            Stg_start_second_script_cursor_b(h, sub, 1);
            Stg_start_first_script_cursor_b(h, sub, 2);
        }
        break;
    case 3:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor_b(h, sub, 3);
            Stg_start_second_script_cursor_b(h, sub, 2);
        }
        break;
    case 4:
        if (scene->record_frames == 1) {
            Stg_start_second_script_cursor_b(h, sub, 2);
            Stg_start_first_script_cursor_b(h, sub, 3);
        }
        if (scene->record_frames == 0xA) {
            Stg_start_second_script_cursor_b(h, sub, 3);
        }
        if (scene->record_frames == 0x14) {
            Stg_start_second_script_cursor_b(h, sub, 4);
            Stg_start_first_script_cursor_b(h, sub, 4);
        }
        break;
    case 6:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor_b(h, sub, 5);
        }
        if (scene->record_frames == 0x14) {
            Stg_start_second_script_cursor_b(h, sub, 6);
        }
        if (scene->record_frames == 0x3C) {
            Stg_start_second_script_cursor_b(h, sub, 0x11);
        }
        if (scene->record_frames == 0x5A) {
            Stg_start_second_script_cursor_b(h, sub, 0x11);
        }
        if (scene->record_frames == 0xC8) {
            Stg_start_second_script_cursor_b(h, sub, 0x12);
        }
        if (scene->record_frames == 0x118) {
            Stg_start_second_script_cursor_b(h, sub, 0x12);
        }
        if (scene->record_frames == 0x145) {
            Stg_start_second_script_cursor_b(h, sub, 0x13);
        }
        if (scene->record_frames == 0x186) {
            Stg_start_second_script_cursor_b(h, sub, 0x14);
        }
        break;
    case 7:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor_b(h, sub, 3);
        }
        if (scene->record_frames == 5) {
            Stg_start_second_script_cursor_b(h, sub, 2);
        }
        break;
    case 8:
        if (scene->record_frames == 1) {
            Stg_start_first_script_cursor_b(h, sub, 6);
        }
        if (scene->record_frames == 5) {
            Stg_start_second_script_cursor_b(h, sub, 7);
        }
        if (scene->record_frames == 0x14) {
            Stg_start_second_script_cursor_b(h, sub, 8);
        }
        if (scene->record_frames == 0x46) {
            Stg_start_second_script_cursor_b(h, sub, 0x15);
        }
        if (scene->record_frames == 0xAA) {
            Stg_start_second_script_cursor_b(h, sub, 0x16);
        }
        if (scene->record_frames == 0xFA) {
            Stg_start_second_script_cursor_b(h, sub, 0x17);
        }
        if (scene->record_frames == 0x12C) {
            Stg_start_second_script_cursor_b(h, sub, 0x17);
        }
        if (scene->record_frames == 0x17C) {
            Stg_start_second_script_cursor_b(h, sub, 0x18);
        }
        break;
    case 9:
        if (scene->record_frames == 1) {
            Stg_start_second_script_cursor_b(h, sub, 9);
            Stg_start_first_script_cursor_b(h, sub, 7);
        }
        if (scene->record_frames == 0xA) {
            Stg_start_second_script_cursor_b(h, sub, 0xA);
        }
        if (scene->record_frames == 0x20) {
            Stg_start_second_script_cursor_b(h, sub, 0xC);
            Stg_start_first_script_cursor_b(h, sub, 8);
        }
        if (scene->record_frames == 0x32) {
            Stg_start_second_script_cursor_b(h, sub, 0xD);
            Stg_start_first_script_cursor_b(h, sub, 9);
        }
        break;
    case 15:
        if (scene->record_frames == 1) {
            Stg_start_second_script_cursor_b(h, sub, 0xC);
            Stg_start_first_script_cursor_b(h, sub, 7);
        }
        if (scene->record_frames == 0x28) {
            Stg_start_second_script_cursor_b(h, sub, 0xE);
            Stg_start_first_script_cursor_b(h, sub, 0xA);
        }
        if (scene->record_frames == 0x46) {
            Stg_start_second_script_cursor_b(h, sub, 0xE);
        }
        if (scene->record_frames == 0x6E) {
            Stg_start_second_script_cursor_b(h, sub, 0x1A);
        }
        break;
    case 17:
        if (scene->record_frames == 1) {
            Stg_start_second_script_cursor_b(h, sub, 0xF);
            Stg_start_first_script_cursor_b(h, sub, 0xB);
        }
        if (scene->record_frames == 0xE6) {
            Stg_start_second_script_cursor_b(h, sub, 5);
        }
        break;
    }
    Stg_step_model_row_script_pair_2A_40((StgRec *)h, sub);
    sub->frame += 1;
}

extern u32 St19_second_script_cursor_scripts_b[];
/* Sets f11 = 0, fF = 0, f10 = -1 and loads the word f08 from St19_second_script_cursor_scripts_b[idx]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_b(void *rec, St19ScriptCur *ini, s32 idx) {
    ini->second_index = 0;
    ini->second_value = 0;
    ini->second_previous = -1;
    ini->second_script = St19_second_script_cursor_scripts_b[idx];
}

extern u32 St19_first_script_cursor_scripts_b[];
/* Sets fE = 0, fC = 0, fD = -1 and loads the word f04 from St19_first_script_cursor_scripts_b[idx]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_b(void *rec, St19ScriptCur *ini, s32 idx) {
    ini->first_index = 0;
    ini->first_value = 0;
    ini->first_previous = -1;
    ini->first_script = St19_first_script_cursor_scripts_b[idx];
}

/* The same function as st17's Stg_step_model_row_script_pair_2A_40_a (identical asm: tools/families.py).
 * The same function as st0a's Stg_step_model_row_script_pair_2A_40 (identical asm: tools/families.py). */
void Stg_step_model_row_script_pair_2A_40(StgRec *r, St19ScriptCur *sc) {
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = sc->first_index;
    /* `sc->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->first_script)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->first_script)[idx + 1] == 0x7F) {
            sc->first_index = 0;
        } else {
            sc->first_index = idx + 1;
        }
    }
    sc->first_value = PS1_P(u8, sc->first_script)[sc->first_index];
    if ((s8)sc->first_value != sc->first_previous) {
        Model_rows_copy_with_delta(r->f88, 0x110010, Math_pack_divmod_scaled((s8)sc->first_value, 0x2A, 0x40, 6));
    }
    sc->first_previous = sc->first_value;
    idx2 = sc->second_index;
    /* `sc->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, sc->second_script)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->second_script)[idx2 + 1] == 0x7F) {
            sc->second_index = 0;
        } else {
            sc->second_index = idx2 + 1;
        }
    }
    sc->second_value = PS1_P(u8, sc->second_script)[sc->second_index];
    if ((s8)sc->second_value != sc->second_previous) {
        Model_rows_copy_with_delta(r->f88, 0x130012, Math_pack_divmod_scaled((s8)sc->second_value, 0x2A, 0x40, 6));
    }
    sc->second_previous = sc->second_value;
}
