#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"
#include "stage_id.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Stg_init_script_pair_cursor_b(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor_c(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor_d(void *, StgTabRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void St0b_free_multi_part_actor_and_child(StgRec *arg0);
void Scene_advance_script_record(void);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
u8 *Scene_spawn_record(u8 *arg0);
extern u8 St0b_boat_arrival_second_spawn_record[];
extern u8 St0b_pool_20_handler_rows[];
extern u8 St0b_pool_40_handler_rows[];
extern u8 St0b_pool_60_handlers[];
extern u8 St0b_effect_kind_handlers[];
extern u8 St0b_pool_C0_handlers[];
extern u8 St0b_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
void St0b_reset_spawn_tracking_and_entry_word(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St0b_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
s32 Sce_flag_test(u32 arg0);
void St0b_step_lake_flag_transition(StgRec *arg0);
void St0b_step_lake_flag_1D_transition(StgRec *arg0);
void Scene_spawn_list(void *);
extern u8 St0b_entry_2_spawn_list[];
void St0b_spawn_list_set_FF_97D4_2(StgRec *arg0);
extern u32 St0b_lake_entry_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 arg0);
s32 Cd_is_busy(void);
void Pool_apply_flags(s32 a, s32 b);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *arg0);
extern u8 D_800A395C;
extern u8 Player_work_carry;
extern s16 Fade_timer;
void St0b_load_lake_stage_request_placed(s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void St0b_step_lake_stage_reload_request(StgRec *arg0);
void Stg_draw_color_overlay_a(u8 r, u8 g, u8 b, u16 t);
extern u8 St0b_scene_overlay_level;
void St0b_step_scene_overlay_fade(StgHdlRec *h);
void St0b_cue_mode_2_then_clear_f0D_at_28_32(StgHdlRec *h);
void Pool_defer_class40_free(u8 *arg0);
void St0b_cue_release_actors_and_reload_stage(StgHdlRec *h);
extern u8 St0b_lake_entry_scene_cue_spawn_records[];
void St0b_cue_spawn_five_entries(StgHdlRec *h);
extern u8 St0b_lake_entry_scene_spawn_records[];
void St0b_cue_release_five_and_spawn_three_actors(StgHdlRec *h);
void St0b_cue_clear_f0D_at_0A(StgHdlRec *h);
void St0b_cue_set_two_actor_modes(StgHdlRec *h);
void St0b_cue_child_mode_5(StgHdlRec *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
extern u32 St0b_boat_arrival_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void St0b_cue_set_actor_mode_2(StgHdlRec *h);
void St0b_step_cue_set_child_mode_2(StgHdlRec *h);
void St0b_cue_set_actor_mode_3(StgHdlRec *h);
void St0b_cue_set_actor_mode_4(StgHdlRec *h);
void Fade_start_task(u32);
void Stg_spawn_lake_scene_effects(StgRec *);
void St0b_load_lake_stage_request(s8 arg0);
extern u8 St0b_boat_arrival_fourth_spawn_record[];
void St0b_cue_release_actors_request_stage0b_entry5(StgHdlRec *h);
void St0b_cue_actor_and_spawn(StgHdlRec *h);
void St0b_cue_increment_actor_f0D(StgHdlRec *h);
void Pool_defer_class60_free(u8 *rec);
extern u8 St0b_boat_arrival_scene_spawn_records[];
void St0b_cue_release_actors_request_stage0b_entry1(StgHdlRec *h);
void St0b_cue_set_actor_mode_7_clear_second_f0D(StgHdlRec *h);
extern u8 St0b_boat_arrival_third_spawn_record[];
void St0b_cue_swap_actors_spawn_seven_request_entry5(StgHdlRec *h);
extern u32 St0b_boat_shop_scene_phases[];
void Stg_dispatch_f04_c(StgRec *arg0);
void Stg_scene_run_until_fade_done(StgRec *h);
void St0b_advance_scene_script_record_26E4(StgHdlRec *arg0);
void Actor_anim_tick_b(void *rec);
void Stg_step_model_row_halfword_script_pair_rows_10_12(void *, void *);
extern u32 St0b_variant_script_actor_mode_handlers[];
void St0b_variant_script_actor_update(ObjHdr *h);
void St0b_init_variant_script_actor(StgRec *arg0);
extern s32 D_800C4C58;
void St0b_step_animation_8_script_rows_3_0(StgRec *arg0);
void St0b_step_animation_9_script_rows_1_2_5(StgRec *arg0);
void St0b_step_animation_0a_script_cues(StgRec *actor);
extern u8 D_800C4C51;
void St0b_step_animation_0b_variant_script_cues(StgRec *actor);
extern u32 St0b_first_model_row_sequences[];
extern u32 St0b_second_model_row_sequences[];
void Stg_step_model_row_halfword_script_pair_rows_10_12_b(void *, void *);
extern u32 St0b_script_actor_A570_mode_handlers[];
void St0b_script_actor_A570_update(ObjHdr *h);
void St0b_step_animation_1_script_rows_1_0(StgRec *arg0);
void St0b_start_mode_3_anim_2_script_row_B(StgRec *arg0);
void St0b_idle_animation_script_4(StgRec *arg0);
void St0b_step_animation_3_script_cues(StgRec *arg0);
extern u32 St0b_first_model_row_sequences_b[];
extern u32 St0b_second_model_row_sequences_b[];
void Stg_step_model_row_halfword_script_pair_2A_40_a(void *, void *);
extern u32 St0b_lake_cued_actor_mode_handlers[];
void St0b_lake_cued_actor_update(ObjHdr *h);
void St0b_step_animation_8_script_rows_1_0(StgRec *arg0);
void St0b_start_animation_A_script_row_3(StgRec *arg0);
void St0b_step_animation_B_script_rows_4_5(StgRec *arg0);
void Stg_step_lake_actor_timed_cues(StgRec *arg0);
void St0b_idle_lake_cued_actor_7(StgRec *arg0);
extern s32 St0b_first_model_row_sequences_c[];
extern s32 St0b_second_model_row_sequences_c[];
void Stg_step_model_row_halfword_script_pair_2A_40_b(void *, void *);
extern u8 D_800C4C4F;
extern u32 St0b_payload_script_actor_mode_handlers[];
void St0b_step_mode_and_payload(ObjHdr *h);
void St0b_step_animation_1_script_cues(StgRec *arg0);
void St0b_step_animation_2_script_rows_3_2(StgRec *arg0);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void St0b_start_mode_4_anim_3(StgRec *arg0);
void St0b_step_animation_3_script_rows_4_5_4(StgRec *arg0);
void St0b_step_animation_4_script_cues(StgRec *arg0);
void St0b_step_animation_5_script_cues(StgRec *arg0);
void St0b_step_animation_6_script_rows_9_A(StgRec *arg0);
void St0b_step_animation_7_script_rows_9_B(StgRec *arg0);
void Table_lookup_entry_alt(u8 *rec, u8 *key);
void St0b_start_animation_0_script_row_0(StgRec *arg0);
extern s32 St0b_first_model_row_sequences_d[];
extern s32 St0b_second_model_row_sequences_d[];
void Stg_advance_from_state_0_clear_fAC(StgRec *arg0);
void St0b_spawn_burst_at_sub_point(StgRec *arg0);
void St0b_on_part_4_destroyed(StgRec *arg0);
void St0b_free_multi_part_actor_and_child_70B0(void *arg0);
void St0b_init_actor_anim_0_mode_1(StgRec *arg0, s32 *arg1);
void St0b_step_drift_x_and_up(StgRec *arg0, s32 *arg1);
void St0b_idle_drift_actor_3(StgRec *arg0, s32 *arg1);
extern u32 St0b_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St0b_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St0b_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St0b_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St0b_near_mode1_delays[][16];
extern u8 St0b_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0b_near_mode1_turn_delays[];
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
extern u32 St0b_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St0b_near_mode2_delays[][16];
extern u8 St0b_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St0b_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St0b_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St0b_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St0b_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St0b_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St0b_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St0b_near_walk_speeds[];
void Stg_set_f89_low6(StgRec89 *arg0, s32 arg1);
extern u32 St0b_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *arg0);
typedef void StgSubFn(StgRec *, s32);
typedef void StgSubFn2(s32, s32);
extern u32 St0b_spark_motion_handlers[];
extern u32 St0b_spark_packet_writers[];
void Stg_spark_entry_step_and_draw(StgRec *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *);
extern u32 St0b_phase_and_animate_a_handlers[];
void St0b_step_phase_and_animate_a(ObjHdr *h);
void Stg_start_animation_2(StgRec *arg0);
void St0b_start_anim_3_once(StgRec *arg0);
extern u32 Scene_slot_actors[];
void St0b_place_below_first_spawned_actor(StgRec *arg0);
extern u32 St0b_phase_and_animate_b_handlers[];
void St0b_step_phase_and_animate_b(ObjHdr *h);
void St0b_init_actor_anim_1_mode_1(StgRec *arg0);
void Stg_start_animation_1(StgRec *arg0);
void St0b_set_actor_or_parts_tint(StgRec *arg0, s16 arg1);
s32 Chase_step_toward_player(void *arg0, u8 *arg1);
void St0b_step_lake_actor_chase(StgRec *arg0, s32 *arg1);
void Stg_step_lake_actor_sweeping_shot(u8 *arg0, u8 *arg1);
void St0b_step_lake_actor_shoot(StgRec *arg0, s32 *arg1);
void St0b_defer_record_3C0_free_CC38(StgRec *h, s32 *arg1);
extern u32 St0b_lake_multipart_companion_handlers[];
void St0b_dispatch_lake_multipart_companion(ObjHdr *arg0);
void St0b_step_lake_multipart_companion(StgRec *);
extern StgPos32Arr St0b_lake_multipart_companion_fix_position[];
void St0b_init_lake_multipart_companion(StgRec *arg0);
extern u32 St0b_lake_multipart_companion_mode_handlers[];
void St0b_defer_record_3C0_free_CEA0(StgRec *arg0);
void Stg_advance_from_state_0_clear_fAC_b(StgRec *arg0);
extern u32 St0b_ground_probe_actor_handlers[];
void Actor_anim_select_no_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_step_pose(void *rec);
void Actor_pose_build_yaw(u8 *arg0);
s32 Record_height_probe(u8 *arg0);
s32 Contact_move_actor(u8 *rec);
void St0b_step_ground_probe_actor_dispatch(ObjHdr *h);
void St0b_step_lake_advance_and_turn_flags(StgRec *arg0, u8 *arg1);
void St0b_defer_record_3C0_free_E34C(StgRec *arg0, s32 *arg1);
void Stg_init_lake_scene_sway(StgRec *arg0);
extern u8 D_800C4C48[];
void St0b_step_lake_sway_phase_0(StgRec *arg0);
void St0b_step_lake_sway_phase_1(StgRec *actor);
void St0b_step_lake_sway_phase_2(StgRec *actor);
void St0b_step_lake_sway_phase_3(StgRec *actor);
void Stg_start_animation_0(StgRec *arg0);
extern u32 St0b_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *arg0);
void Stg_idle_homing_shot_2(StgRec *arg0);
void Stg_play_sound_144_at_pos(StgRec *arg0);
void Stg_homing_shot_launch_sound_141(StgRec *arg0);
void Stg_idle_homing_shot_sound_0(StgRec *arg0);
void Stg_homing_shot_delayed_sound_142(StgRec *arg0);
void St0b_spawn_kind5_effect_at_pos_F1B4(StgRec *arg0);
void St0b_spawn_kind5_effect_at_pos_F1D4(StgRec *arg0);
extern u8 St0b_homing_shot_near_radii[];
extern u8 St0b_homing_shot_near_entry_bits[];
void Stg_homing_shot_add_near_entry(StgRec *arg0);
extern u32 St0b_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St0b_homing_orb_handlers[];
void St0b_dispatch_homing_orb(ObjHdr *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St0b_slot0_follower_handlers[];
void St0b_dispatch_slot0_follower(ObjHdr *arg0);
extern u32 St0b_bob_variant_frame_updates[];
void Stg_variant_dispatch(ObjHdr *h);
extern u32 St0b_bob_accelerate_state_handlers[];
extern s32 St0b_shared_actor_scale[4];
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Stg_bob_accelerate_frame_update(StgRec *arg0, s32 *arg1);
void Stg_actor_queue_near_pair(StgRec *, s32 *);
extern u32 St0b_aim_state_handlers[];
void Stg_aim_frame_update(StgRec *arg0, s32 *arg1);
void St0b_register_homing_trail_near(StgRec *);
extern u32 St0b_homing_trail_handlers[];
void St0b_homing_trail_obj_call(ObjHdr *h);
extern u32 Stage_class_60_kind_table;
void Stg_particle_start(StgRec *arg0);
void St0b_defer_record_48_free_34D0(StgRec *arg0);
extern u32 St0b_particle_handlers[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St0b_colour_pulse_fx_handlers[];
extern u32 St0b_colour_pulse_source_handlers[];
void StgFx_dispatch_source_or_child(ObjHdr *h);
extern s32 St0b_colour_pulse_steps[];
void Stg_colour_pulse_step(StgRec *arg0);
void St0b_defer_record_48_free_3A40(StgRec *h);
extern u32 St0b_puff_emitters[];
extern u32 St0b_puff_particles[];
void Stg_puff_fx_step(ObjHdr *h);
extern u32 St0b_sprite_fx_handlers[];
void St0b_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St0b_matrix_effect_handlers[];
void St0b_dispatch_matrix_effect(ObjHdr *arg0);
void St0b_defer_record_48_free_4B24(StgRec *arg0);
void St0b_defer_record_48_free_4E3C(StgRec *arg0);
void St0b_defer_record_48_free_5048(u8 *arg0);
extern u32 St0b_spiral_emitter_handlers[];
void St0b_dispatch_spiral_emitter(StgRec *arg0);
void St0b_defer_record_48_free_5760(StgRec *arg0);
extern u32 St0b_spread_emitter_handlers[];
void St0b_dispatch_spread_emitter(StgRec *arg0);
extern u32 St0b_single_emitter_handlers[];
void St0b_dispatch_single_emitter(StgRec *arg0);
extern u32 St0b_phased_sprite_fx_handlers[];
void St0b_dispatch_phased_sprite_fx(ObjHdr *arg0);
extern u32 St0b_anim_handlers[];
void Stg_anim_run(ObjHdr *arg0);
s32 Stg_anim_advance(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void Stg_anim_update(StgRec *arg0);
extern u32 St0b_lake_boat_encounter_handlers[];
void St0b_dispatch_lake_boat_encounter(ObjHdr *arg0);
extern u32 St0b_lake_boat_encounter_mode_handlers[];
void Stg_lake_step_run(StgRec *arg0);
void St0b_defer_record_24_free_6A68(StgRec *arg0);
s32 Stg_lake_trigger_row_reached(StgRec *, s32);
void St0b_enter_mode_5_when_health_bar_empty(StgRec *);
extern u8 D_800B526D[];
void Stg_lake_wait_encounter_cue(StgRec *arg0);
void Sound_queue_command(u16, s32, s32);
void Sound_request_mix_fade(u8);
void Actor_action_flags_reset(u8 *);
void Moji_stop_slot(s32 window_index);
extern s8 D_800B5325;
extern s8 D_800B55F9;
extern s8 D_800C1B11;
void St0b_show_message_12_then_set_game_work_0A(StgRec *h);
u8 *Pool_take_class60_actor(void);
extern u32 St0b_kind_12_actor;
void St0b_spawn_kind_12_actor(StgRec *arg0);
extern s16 D_800C1B6C;
extern u32 St0b_vram_strips_handlers[];
void St0b_dispatch_vram_strips(ObjHdr *arg0);
void St0b_init_vram_strip_scroll(StgRec *arg0);
void Stg_idle_turn_z_offset_xplus_0(StgRec *arg0);
void Stg_idle_turn_z_offset_xplus_2(StgRec *arg0);
extern u32 St0b_turn_z_offset_xplus_phases[];
void Stg_dispatch_turn_z_offset_xplus_phase(StgRec *arg0);
void Stg_idle_turn_z_offset_xminus_0(StgRec *arg0);
void Stg_idle_turn_z_offset_xminus_2(StgRec *arg0);
extern u32 St0b_turn_z_offset_xminus_phases[];
void Stg_dispatch_turn_z_offset_xminus_phase(StgRec *arg0);
void Stg_idle_turn_z_mode_0(void);
void Stg_run_row_handler(StgHdlRec *arg0);
void Cd_enqueue_4_id(u32);
void Sound_key_off_voices_15_to_23(void);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
s32 Actor_end_check(u8 *);
void Stg_cue_player_run(u8 *);
void Stg_stage_start_setup_cue_script(StgHdlRec *);
extern u8 D_80098788;
extern s8 Game_stage[];

/* Stage handler, steps by f04. 0: when Actor_end_check(player) is not 0: Sound_request_mix_fade(0x10), Sound_key_off_voices_15_to_23(), Cd_enqueue_4_id(0x20010013) when Game_stage is 0xB, else
 * 0x2000000E. 1: when Cd_is_reading() is not 0, the word at 0x0C = 0x17. 2: counts that word down to 0. 3: Stg_stage_start_setup_cue_script(rec), f04++, then 4 runs in the same pass. 4: when Fade_timer is 0 and byte
 * *fA4 is 0xFF or Scene_check_skip_request() is not 0: Fade_start_task(0xA), f04++; then 5 runs in the same pass in any case. 5: Stg_run_row_handler(rec), Stg_cue_player_run(player); when D_800C356C is -1, D_800C3560..64 take the upper halves
 * of the player's savedFix and D_800C356A its savedRot.y; Camera_step_scene_script(), Scene_step_script_record(). When still in step 5 with Fade_timer and D_80098788 both 0, D_800C356C = 2
 * and Stage_request_stage, D_800C3560/62/64, D_800C356A are set (Game_stage 0xB: 0x14, (0x100, -1, -0x7300), 0; else 0xE, (-0xC6B, -0x181, 0xB00), 0x400), Stage_request_entry = 0,
 * D_800C356D = 0, D_800C3571 = 0xFF, D_800C3570 = 2; then f00 = 0, Cd_enqueue_2(0, 1, 0), mask 1 of the player's f00 set and Actor_work_clear(player). */
void Stg_stage_start_step(StgHdlRec *rec) {
    s8 *mode; /* the byte's address is kept in a register (s1) across the case-5 code; D_800C356C used directly is re-formed at each access */
    switch (((StgRec *)rec)->f04) {
    case 0:
        if (Actor_end_check((u8 *)Player_work) != 0) {
            Sound_request_mix_fade(0x10U);
            Sound_key_off_voices_15_to_23();
            if (Game_stage[0] == STAGE_LAKE_JYUN) {
                Cd_enqueue_4_id(0x20010013);
            } else {
                Cd_enqueue_4_id(0x2000000E);
            }
            ((StgRec *)rec)->f04 += 1;
        }
        return;
    case 1:
        if (Cd_is_reading() != 0) {
            *(s32 *)((u8 *)rec + 0xC) = 0x17; /* PS1-layout */
            ((StgRec *)rec)->f04 += 1;
        }
        return;
    case 2:
        *(s32 *)((u8 *)rec + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)((u8 *)rec + 0xC) == 0) { /* PS1-layout */
            ((StgRec *)rec)->f04 += 1;
        }
        return;
    case 3:
        Stg_stage_start_setup_cue_script(rec);
        ((StgRec *)rec)->f04 += 1;
        /* fallthrough */
    case 4:
        if (Fade_timer == 0 && (*PS1_P(u8, rec->script_record) == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(0xAU);
            ((StgRec *)rec)->f04 += 1;
        }
        /* fallthrough */
    case 5:
        Stg_run_row_handler(rec);
        Stg_cue_player_run((u8 *)Player_work);
        mode = &D_800C356C;
        if (*mode == -1) {
            /* Whole-unit part of the 16.16 saved position. */
            D_800C3560 = ((PL_WORK *)Player_work)->savedFix.x >> 16;
            D_800C3562 = ((PL_WORK *)Player_work)->savedFix.y >> 16;
            D_800C3564 = ((PL_WORK *)Player_work)->savedFix.z >> 16;
            D_800C356A = ((PL_WORK *)Player_work)->savedRot.y;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        if (((StgRec *)rec)->f04 == 5 && Fade_timer == 0 && D_80098788 == 0) {
            if (Game_stage[0] == STAGE_LAKE_JYUN) {
                *mode = 2;
                Stage_request_stage = 0x14;
                D_800C3560 = 0x100;
                D_800C3562 = -1;
                D_800C3564 = -0x7300;
                Stage_request_entry = 0;
                D_800C356A = 0;
                /* the three stores below are written in both arms (cross-jumped back); a shared tail loads the constants after the join */
                D_800C356D = 0;
                D_800C3571 = 0xFF;
                D_800C3570 = 2;
            } else {
                *mode = 2;
                Stage_request_stage = 0xE;
                D_800C3560 = -0xC6B;
                D_800C3562 = -0x181;
                D_800C3564 = 0xB00;
                D_800C356A = 0x400;
                Stage_request_entry = 0;
                D_800C356D = 0;
                D_800C3571 = 0xFF;
                D_800C3570 = 2;
            }
            ((StgRec *)rec)->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear((u8 *)Player_work);
        }
        return;
    default:
        return;
    }
}
