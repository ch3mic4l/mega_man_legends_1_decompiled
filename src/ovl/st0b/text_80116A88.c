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
#include "psyq/libgpu.h"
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
void Stg_spawn_lake_encounter_actor(StgRec *, s32, s32, u8 *);
s32 Stg_lake_trigger_row_reached(StgRec *, s32);
void St0b_enter_mode_5_when_health_bar_empty(StgRec *);
s32 Actor_has_weapon_action(s8 *);
void Moji_stop_slot(s32);
void Sound_queue_command(u16, s32, s32);
extern s16 D_800C1B6C;
extern u16 D_800C1B6E;
extern u8 St0b_encounter_kind_2C_spawn_poses[0xD0];
extern u8 St0b_encounter_kind_32_spawn_poses[0x40];
extern u32 St0b_encounter_kind_32_actors[8];

/* A 16-state sequence: from state 1 on each step waits for Stg_lake_trigger_row_reached, then hands a run of 8-byte table entries (St0b_encounter_kind_2C_spawn_poses: kind 0x2C; St0b_encounter_kind_32_spawn_poses: kind 0x32) to Stg_spawn_lake_encounter_actor and moves on. Every step ends with the same tail (clear f1C, count f0C, next state), written out in each case because the compiler merges them. */
/* Progress through the spawn tables when the encounter is ready for another wave.
 * Play the timed cues and hand off to the scene exit after the last group. */
void Stg_lake_step_spawn_waves(StgRec *owner) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 ready;
    s32 slot;
    s32 ticks;
    u8 *active_object;

    ready = Stg_lake_trigger_row_reached(owner, 0);
    switch (owner->state) {
    case 0:
        ticks = owner->f1C;
        if ((u32)ticks < 0x14) {
            owner->f1C = ticks + 1;
        } else {
            Moji_start_stage_message(4, 1);
            owner->f1C = 0;
            owner->state = owner->state + 1;
        }
        break;
    case 1:
        if (ready != 0) {
            Stg_spawn_lake_encounter_actor(owner, 0x2C, 0, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])));
            owner->f0C = (u8)owner->f0C + 1;
            owner->f1C = 0;
            if (D_80098A58 & 0x800000) {
                Moji_stop_slot(4);
                Cd_enqueue_2(0, 1, 0);
            }
            Moji_start_stage_message(4, 0);
            owner->state = owner->state + 1;
        }
        break;
    case 2:
        if ((ready != 0) && !(D_80098A58 & 0x800000)) {
            owner->f1C = 0;
            player->fBD = player->fBD | 0x40;
            owner->state = owner->state + 1;
        }
        break;
    case 3:
        if (Actor_has_weapon_action((s8 *)player) == 0) {
            Sound_queue_command(0x101, 0, 0);
            Moji_start_stage_message(0, 0x18);
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            player->fBD = player->fBD & 0xBF;
            Sound_queue_command(0x100, 0, 0);
            Sound_queue_command(0xE, 0, 0);
            owner->state = owner->state + 1;
        }
        break;
    case 5:
        if (ready != 0) {
            for (slot = 1; slot < 4; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x2C, slot, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + slot * 8);
            }
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 6:
        if (ready != 0) {
            for (slot = 4; slot < 7; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x2C, slot, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + slot * 8);
            }
            for (slot = 0; slot < 4; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x32, slot, St0b_encounter_kind_32_spawn_poses + slot * 8);
            }
            Moji_start_stage_message(4, 0x19);
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 7:
        if (ready != 0) {
            for (slot = 0; slot < 4; slot++) {
                active_object = PS1_P(u8, St0b_encounter_kind_32_actors[slot]);
                if ((*(s8 *)active_object != 0) && (active_object[2] == 0x32)) { /* PS1-layout: the stage object record, kind byte 2 */
                    Pool_defer_class20_free(active_object);
                }
            }
            for (slot = 7; slot < 0xA; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x2C, slot, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + slot * 8);
            }
            Moji_start_stage_message(4, 0x1A);
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 8:
        ticks = owner->f1C;
        if ((u32)ticks >= 0x258) {
            if ((ticks == 0x258) && (D_800B51C8[0] > 0) /* D_800B51C8 preserves the matching address load. Reading player->pos.z uses the hoisted base register. */) {
                Moji_start_stage_message(4, 0xB);
                owner->f1C = owner->f1C + 1;
            }
        } else {
            owner->f1C = ticks + 1;
        }
        if (ready != 0) {
            for (slot = 4; slot < 8; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x32, slot, St0b_encounter_kind_32_spawn_poses + slot * 8);
            }
            Moji_start_stage_message(4, 0x1B);
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 9:
        if (ready != 0) {
            for (slot = 0xA; slot < 0xD; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x2C, slot, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + slot * 8);
            }
            Moji_start_stage_message(4, 0x1A);
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 10:
        if (ready != 0) {
            for (slot = 0xD; slot < 0x11; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x2C, slot, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + slot * 8);
            }
            Moji_start_stage_message(4, 0x19);
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 11:
        ticks = owner->f1C;
        if ((u32)ticks >= 0x352) {
            if (ticks == 0x352) {
                if (((s16)D_800C1B6E / 2) < D_800C1B6C) {
                    Moji_start_stage_message(4, 0xC);
                }
                owner->f1C = owner->f1C + 1;
            }
        } else {
            owner->f1C = ticks + 1;
        }
        if (ready != 0) {
            for (slot = 0x11; slot < 0x14; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x2C, slot, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + slot * 8);
            }
            Moji_start_stage_message(4, 0x1A);
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 12:
        if (ready != 0) {
            for (slot = 0x14; slot < 0x18; slot++) {
                Stg_spawn_lake_encounter_actor(owner, 0x2C, slot, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + slot * 8);
            }
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 13:
        if (ready != 0) {
            Stg_spawn_lake_encounter_actor(owner, 0x2C, 0x18, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + 0x18 * 8);
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 14:
        if (ready != 0) {
            Stg_spawn_lake_encounter_actor(owner, 0x2C, 0x19, (&PS1_RAM_REF(u8, St0b_encounter_kind_2C_spawn_poses[0])) + 0x19 * 8);
            for (slot = 4; slot < 8; slot++) {
                StgRec *ending_object = PS1_P(StgRec, St0b_encounter_kind_32_actors[slot]); /* A separate local preserves the loop registers. Reusing active_object swaps them. */
                if ((*(s8 *)ending_object != 0) && (ending_object->f02 == 0x32)) { /* PS1-layout: signed f00 load (lb) */
                    ending_object->f0F = 1;
                }
            }
            owner->f1C = 0;
            owner->f0C = (u8)owner->f0C + 1;
            owner->state = owner->state + 1;
        }
        break;
    case 15:
        if (ready != 0) {
            owner->f1C = 0;
            owner->f09 = 1;
            owner->state = 0;
            owner->f0C = (u8)owner->f0C + 1;
        }
        break;
    }
    St0b_enter_mode_5_when_health_bar_empty(owner);
}

s32 Actor_end_check(u8 *);
void Hud_row5_clear(void);
s32 Stg_health_bar_lock_if_alive(void);
void Sound_request_mix_fade(u8);
void Sce_flag_set(u32);
extern u8 D_80098788;

/* Stg_lake_finish_spawn_waves, row 1 of the lake encounter table St0b_lake_boat_encounter_mode_handlers (after Stg_lake_step_spawn_waves): once the
 * health bar locks it starts message 2, waits for the message window, plays sound 0x101, waits for Fade_timer and D_80098788
 * to clear, clears HUD row 5, releases the player with its motion fields cleared and sets flag 0x1B; else f09 = 5. */
/* Steps by state (pl is the player). 0: when Stg_health_bar_lock_if_alive() is not 0: mask 0x40 of fBD set, Moji_start_stage_message(0, 2), f1C = 0, state++; otherwise f09 = 5 and state = 0.
 * 1: when mask 0x08000000 of D_80098A58 is clear: Sound_queue_command(0x101, 0, 0), state++. 2: Sound_request_mix_fade(0x10), Fade_start_task(0xA), state++.
 * 3: when Fade_timer and D_80098788 are both 0: Hud_row5_clear(), state++. 4: when Actor_end_check(pl) is not 0: kind = 3, f09 = 0 of the player, state++.
 * 5: f76, f449 and the halfwords at 0x44, 0x46 and 0x48 of the player = 0, mask 0x03 of its f00 cleared, Sce_flag_set(0x1B), f08 = 2, f09 = 0, state = 0. */
void Stg_lake_finish_spawn_waves(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    switch (rec->state) {
    case 0:
        if (Stg_health_bar_lock_if_alive() != 0) {
            pl->fBD = pl->fBD | 0x40;
            Moji_start_stage_message(0, 2);
            rec->f1C = 0;
            rec->state = rec->state + 1;
            return;
        }
        rec->f09 = 5;
        rec->state = 0;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Sound_queue_command(0x101, 0, 0);
            rec->state = rec->state + 1;
            return;
        }
        break;
    case 2:
        Sound_request_mix_fade(0x10U);
        Fade_start_task(0xAU);
        rec->state = rec->state + 1;
        return;
    case 3:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            Hud_row5_clear();
            rec->state = rec->state + 1;
            return;
        }
        break;
    case 4:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            rec->state = rec->state + 1;
            return;
        }
        break;
    case 5:
        pl->carry = 0;
        pl->f449 = 0;
        *(u16 *)((u8 *)pl + 0x44) = 0; /* PS1-layout */
        *(u16 *)((u8 *)pl + 0x46) = 0; /* PS1-layout */
        *(u16 *)((u8 *)pl + 0x48) = 0; /* PS1-layout */
        pl->f00 &= 0xFC;
        Sce_flag_set(0x1BU);
        rec->f08 = 2;
        rec->f09 = 0;
        rec->state = 0;
        return;
    default:
        break;
    }
}

extern u8 D_800B526D[];

/* Cue event (4, 3) after 0x168 ticks, then wait for Lake Jyun
 * trigger row 1 before advancing the encounter. Keep stepping
 * the actor while the wait is active. */
void Stg_lake_wait_encounter_cue(StgRec *actor) {
    s32 count;
    u32 step;

    step = actor->state;
    switch (step) {                              /* irregular */
    case 0:
        count = actor->f1C;
        if ((u32) count < 0x168U) {
            actor->f1C = count + 1;
        } else {
            Moji_start_stage_message(4, 3);
            actor->f1C = 0;
            actor->state += 1;
        }
        break;
    case 1:
        if (Stg_lake_trigger_row_reached(actor, 1) != 0) {
            D_800B526D[0] |= 0x40;
            actor->f1C = 0;
            actor->f09 = 3;
            actor->state = 0;
            actor->f0C = (u8) actor->f0C + 1;
        }
        break;
    }
    if ((u8) actor->state < 2U) {
        St0b_enter_mode_5_when_health_bar_empty(actor);
    }
}

void Cd_enqueue_2(s32, s32, s32);
extern u32 D_800C1C84[];

/* Steps by state (pl is the player). 0: when Stg_health_bar_lock_if_alive() is not 0: mask 0x40 of fBD set, state++; otherwise f09 = 5, state = 0.
 * 1: when Actor_has_weapon_action(pl) is 0: Pool_apply_flags(0x7F, 1); when mask 0x08000000 of D_80098A58 is set, Moji_stop_slot(0) and Cd_enqueue_2(0, 1, 0); then Moji_start_stage_message(0, 4),
 * Sound_queue_command(0x101, 0, 0), f1C = 0, state++. 2: when that mask is clear: Pool_apply_flags(0x7F, 2); when Sce_flag_test(0x604) is not 0: Moji_start_stage_message(4, 5), state = 4;
 * otherwise Moji_start_stage_message(4, 6), Sound_queue_command(0x100, 0, 0), state = 3. 3: the halfword at D_800C1C84 = 0, mask 0x40 of fBD cleared, f09 = 4, state = 0.
 * 4: when mask 0x800000 of D_80098A58 is clear: Sound_request_mix_fade(0x10), Fade_start_task(0xA), state++. 5: when Fade_timer and D_80098788 are both 0: Hud_row5_clear(), state++.
 * 6: when Actor_end_check(pl) is not 0: kind = 3, f09 = 0 of the player, state++. 7: f76, f449 and the halfwords at 0x44, 0x46 and 0x48 of the player = 0, mask 0x03 of its f00
 * cleared, Sce_flag_set(0x1F), f08 = 2, f09 = 0, state = 0. */
/* Stop the active audio when needed and play the next cue.
 * Flag 0x604 selects the scene exit or the next encounter. */
void Stg_lake_step_encounter_branch(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;
    switch (controller->state) {
    case 0:
        if (Stg_health_bar_lock_if_alive() != 0) {
            player->fBD = (player->fBD | 0x40);
            controller->state = (controller->state + 1);
            return;
        }
        controller->f09 = 5;
        controller->state = 0;
        return;
    case 1:
        if (Actor_has_weapon_action((s8 *)player) == 0) {
            Pool_apply_flags(0x7F, 1);
            if (D_80098A58 & 0x08000000) {
                Moji_stop_slot(0);
                Cd_enqueue_2(0, 1, 0);
            }
            Moji_start_stage_message(0, 4);
            Sound_queue_command(0x101, 0, 0);
            controller->f1C = 0;
            controller->state = (controller->state + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Pool_apply_flags(0x7F, 2);
            if (Sce_flag_test(0x604U) != 0) {
                Moji_start_stage_message(4, 5);
                controller->state = 4;
                return;
            }
            Moji_start_stage_message(4, 6);
            Sound_queue_command(0x100, 0, 0);
            controller->state = 3;
            return;
        }
        break;
    case 3:
        *(s16 *)D_800C1C84 = 0; /* PS1-layout */
        player->fBD = (player->fBD & 0xBF);
        controller->f09 = 4;
        controller->state = 0;
        return;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            Sound_request_mix_fade(0x10U);
            Fade_start_task(0xAU);
            controller->state = (controller->state + 1);
            return;
        }
        break;
    case 5:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            Hud_row5_clear();
            controller->state = (controller->state + 1);
            return;
        }
        break;
    case 6:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            controller->state = (controller->state + 1);
            return;
        }
        break;
    case 7:
        player->carry = 0;
        player->f449 = 0;
        *(u16 *)((u8 *)player + 0x44) = 0; /* PS1-layout */
        *(u16 *)((u8 *)player + 0x46) = 0; /* PS1-layout */
        *(u16 *)((u8 *)player + 0x48) = 0; /* PS1-layout */
        player->f00 &= 0xFC;
        Sce_flag_set(0x1FU);
        controller->f08 = 2;
        controller->f09 = 0;
        controller->state = 0;
        return;
    default:
        break;
    }
}

void Hud_row_take(u8 *, s32, s32, s32, s32);
void Hud_row_remove_object(void *);
void St0b_step_encounter_sound_cue(StgRec *);
extern u32 St0b_kind_0C_actor;

/* Steps by state (pl is the player; R is the record at St0b_kind_0C_actor). 0: when D_800C1B61[0] is 3: f0C = 0, state++. 1: when Stg_lake_trigger_row_reached(rec, 2) is not 0: Moji_start_stage_message(4, 7),
 * f0C++, state++. 2: when Stg_lake_trigger_row_reached(rec, 2) is not 0: when mask 0x800000 of D_80098A58 is set, Moji_stop_slot(4) and Cd_enqueue_2(0, 1, 0); Moji_start_stage_message(4, 9),
 * Hud_row_take(R, 0, 0, 0x50, 0x2C400040), R f0E = 1, f1C = 0, f0B = 0, f0C++, state++. 3: St0b_step_encounter_sound_cue(rec); once R f6E is 0 or below: when Stg_health_bar_lock_if_alive() is not 0
 * (with the same mask test and calls as in step 2), f0B = 0 and state++; otherwise f09 = 5 and state = 0. 4: when Actor_end_check(pl) is not 0: Moji_start_stage_message(0, 0x1F), state++.
 * 5: when mask 0x08000000 of D_80098A58 is clear: Sound_request_mix_fade(0x10), Sound_queue_command(0x101, 0, 0), Fade_start_task(0xA), state++. 6: when Fade_timer and D_80098788 are both 0:
 * R f08 = 2, func_8005D87C(), Hud_row_remove_object(R), state++. 7: when Actor_end_check(pl) is not 0: kind = 3, f09 = 0 of the player, state++. 8: Sce_flag_set(0x1D), f08 = 2, f09 = 0,
 * state = 0. While state is below 4 it ends with St0b_enter_mode_5_when_health_bar_empty(rec). */
/* Register the encounter's HUD row and wait for the tracked actor to lose its HP.
 * Run the exit cues and set scene flag 0x1D when the player is ready. */
void Stg_lake_step_hud_encounter(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;
    switch (controller->state) {
    case 0:
        if (D_800C1B61[0] == 3) {
            controller->f0C = 0;
            controller->state = controller->state + 1;
        }
        break;
    case 1:
        if (Stg_lake_trigger_row_reached(controller, 2) != 0) {
            Moji_start_stage_message(4, 7);
            controller->f0C = controller->f0C + 1;
            controller->state = controller->state + 1;
        }
        break;
    case 2:
        if (Stg_lake_trigger_row_reached(controller, 2) != 0) {
            if (D_80098A58 & 0x800000) {
                Moji_stop_slot(4);
                Cd_enqueue_2(0, 1, 0);
            }
            Moji_start_stage_message(4, 9);
            Hud_row_take(PS1_P(u8, St0b_kind_0C_actor), 0, 0, 0x50, 0x2C400040);
            PS1_P(StgRec, St0b_kind_0C_actor)->f0E = 1;
            controller->f1C = 0;
            controller->f0B = 0;
            controller->f0C = controller->f0C + 1;
            controller->state = controller->state + 1;
        }
        break;
    case 3:
        St0b_step_encounter_sound_cue(controller);
        if (PS1_P(StgRec, St0b_kind_0C_actor)->f6E <= 0) {
            if (Stg_health_bar_lock_if_alive() != 0) {
                if (D_80098A58 & 0x800000) {
                    Moji_stop_slot(4);
                    Cd_enqueue_2(0, 1, 0);
                }
                controller->f0B = 0;
                controller->state = controller->state + 1;
            } else {
                controller->f09 = 5;
                controller->state = 0;
            }
        }
        break;
    case 4:
        if (Actor_end_check((u8 *)player) != 0) {
            Moji_start_stage_message(0, 0x1F);
            controller->state = controller->state + 1;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            Sound_request_mix_fade(0x10U);
            Sound_queue_command(0x101, 0, 0);
            Fade_start_task(0xAU);
            controller->state = controller->state + 1;
        }
        break;
    case 6:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            PS1_P(StgRec, St0b_kind_0C_actor)->f08 = 2;
            Hud_row5_clear();
            Hud_row_remove_object(PS1_P(u8, St0b_kind_0C_actor));
            controller->state = controller->state + 1;
        }
        break;
    case 7:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            controller->state = controller->state + 1;
        }
        break;
    case 8:
        Sce_flag_set(0x1DU);
        controller->f08 = 2;
        controller->f09 = 0;
        controller->state = 0;
        break;
    }
    if (controller->state < 4) {
        St0b_enter_mode_5_when_health_bar_empty(controller);
    }
}

void Actor_action_flags_reset(u8 *);
extern s8 D_800B5325;
extern s8 D_800B55F9;
extern s8 D_800C1B11;

/* 0: Actor_action_flags_reset(Player_work), D_800B55F9 = 1, D_800B5325 = 0, Sound_request_mix_fade(0x10); when mask 0x8000000 of D_80098A58 is set, Moji_stop_slot(0) and Cd_enqueue_2(0, 1, 0);
 * Moji_start_stage_message(0, 0x12), state++. 1: when that mask is clear: Sound_queue_command(0x101, 0, 0), Game_work = 10, D_800C1B11 = 0, f08 = 2, f09 = 0, state = 0. */
void St0b_show_message_12_then_set_game_work_0A(StgRec *h) {
    switch (h->state) {
    case 0:
        Actor_action_flags_reset(Player_work);
        D_800B55F9 = 1;
        D_800B5325 = 0;
        Sound_request_mix_fade(0x10);
        if (D_80098A58 & 0x8000000) {
            Moji_stop_slot(0);
            Cd_enqueue_2(0, 1, 0);
        }
        Moji_start_stage_message(0, 0x12);
        h->state = h->state + 1;
        break;
    case 1:
        if ((D_80098A58 & 0x8000000) == 0) {
            Sound_queue_command(0x101, 0, 0);
            Game_work = 10;
            D_800C1B11 = 0;
            h->f08 = 2;
            h->f09 = 0;
            h->state = 0;
        }
        break;
    }
}

u8 *Pool_take_class60_actor(void);
extern u32 St0b_kind_12_actor;

/* Allocates the kind 0x12 actor and places it at the start pose for
 * the caller variant. Publishes the initialized record in St0b_kind_12_actor. */
void St0b_spawn_kind_12_actor(StgRec *parent) {
    u8 *child;

    child = Pool_take_class60_actor();
    if (child != NULL) {
        child[0] = 1;
        child[2] = 0x12;
        if (parent->f03 == 0) {
            ((StgMove *)child)->pos.x = 0x3200;
            child[3] = 1;
            ((StgMove *)child)->pos.z = 0x400;
            ((StgMove *)child)->rot.y = 0x400;
        } else {
            child[3] = 2;
            ((StgMove *)child)->pos.x = 0xA00;
            ((StgMove *)child)->pos.z = -0x2000;
            ((StgMove *)child)->rot.y = 0x600;
            child[6] |= 0x20;
        }
        ((StgMove *)child)->pos.y = -1;
        ((StgMove *)child)->rot.z = 0;
        ((StgMove *)child)->rot.x = 0;
        *(u16 *)(child + 0x44) = 0; /* PS1-layout: ang.x low half */
        *(u16 *)(child + 0x46) = 0; /* PS1-layout: ang.x high half */
        *(u16 *)(child + 0x48) = 0; /* PS1-layout: ang.y low half */
        ((StgMove *)child)->fix.x = (s32)((u32)((StgMove *)child)->pos.x << 0x10);
        ((StgMove *)child)->fix.y = (s32)((u32)((StgMove *)child)->pos.y << 0x10);
        ((StgMove *)child)->fix.z = (s32)((u32)((StgMove *)child)->pos.z << 0x10);
        ((StgMove *)child)->pos2 = ((StgMove *)child)->pos;
        ((StgMove *)child)->fix2 = ((StgMove *)child)->fix;
        ((StgMove *)child)->rot2 = ((StgMove *)child)->rot;
        St0b_kind_12_actor = PS1_A(child);
    }
}

u8 *Pool_take_class40_actor(void);

/* Takes a record from Pool_take_class40_actor(); when it is not NULL: f02 = 0xC, pos = (-0x200, -1, -0x1600), f56 = 0xC00, f00 = 1, f04 = 1, f03 = 0, f1C, f20 and f24 = pos << 16 per axis,
 * f0C = byte 1 of the record at St0b_kind_12_actor, f0F = 1, and St0b_kind_0C_actor = the record's address. `caller` (the record of Stg_setup_lake_boat_encounter, passed in a0) is unused. */
void St0b_spawn_kind_C_actor(StgRec *caller) {
    StgRec *r;

    r = (StgRec *)Pool_take_class40_actor();
    if (r != NULL) {
        r->f02 = 0xC;
        r->pos.x = -0x200;
        r->pos.y = -1;
        r->pos.z = -0x1600;
        r->f56 = 0xC00;
        r->f00 = 1;
        r->f04 = 1;
        r->f03 = 0;
        r->f1C = (s32)((u32)r->pos.x << 0x10);
        r->f20 = (u32)r->pos.y << 0x10;
        r->f24 = (u32)r->pos.z << 0x10;
        r->f0C = PS1_P(u8, St0b_kind_12_actor)[1];
        r->f0F = 1; /* store order kept for the match: with f0F before f0C cc1 hoists the store and the pointer lands in a0 */
        St0b_kind_0C_actor = PS1_A(r);
    }
}

extern u8 St0b_lake_trigger_rows_0[], St0b_lake_trigger_rows_1[], St0b_lake_trigger_rows_2[];

/* Whether the player has reached the trigger row of record `rec` (row f0C of 6 bytes in St0b_lake_trigger_rows_0 for mode 0, St0b_lake_trigger_rows_1 for mode 1,
 * St0b_lake_trigger_rows_2 otherwise). Row: [0] kind (0xFF: no row, returns 0; 1: only the z test; else the x test first), [1] second test
 * (3: z below the row's, 5 or kind 1: z above, other: none), halfwords +2 (x) and +4 (z). The player's x and z are Player_work_pos/C8. */
typedef struct { u8 kind, direction; s16 x, z; } StgTriggerRow;
STATIC_ASSERT(sizeof(StgTriggerRow)==6, stgtriggerrow_size);
/* FAKEMATCH(F1): isolate the player load in each reversed comparison (ruling 2026-11-18). */
s32 Stg_lake_trigger_row_reached(StgRec *rec, s32 table_index) {
    const StgTriggerRow *row;
    s32 ready = 0;
    s32 hit;
    s16 *playerX;
    s32 current;
    s32 edge;
    u32 kind;

    /* NEEDED (formlint): caching the row index costs 19 differing lines (316 to 304 bytes). */
    switch (table_index) {
    case 0: row = (StgTriggerRow *)St0b_lake_trigger_rows_0 + rec->f0C; break;
    case 1: row = (StgTriggerRow *)St0b_lake_trigger_rows_1 + rec->f0C; break;
    default: row = (StgTriggerRow *)St0b_lake_trigger_rows_2 + rec->f0C; break;
    }
    kind = row->kind;
    if (kind == 0xFF) return 0;
    playerX = Player_work_pos;
    if (kind == 1) {
        /* NEEDED (formlint): caching the direction costs 13 differing lines (316 to 312 bytes). */
        if (row->direction != 3) goto above;
    below:
        /* NEEDED (formlint): caching Z costs 20 differing lines (316 to 328 bytes). */
        hit = D_800B51C8[0] > row->z;
        goto test_z;
    }
    if (kind == 0) {
        /* NEEDED (formlint): caching X costs 16 differing lines (316 to 328 bytes). */
        hit = *playerX > row->x;
    } else {
        do { current = *playerX; } while (0);
        edge = row->x;
        hit = current < edge;
    }
    if (!hit) goto done;
    if (row->direction == 3) goto below;
    if (row->direction != 5) goto found;
above:
    do { current = D_800B51C8[0]; } while (0);
    edge = row->z;
    hit = current < edge;
test_z:
    if (!hit) goto done;
found:
    ready = 1;
done:
    return ready;
}

u8 *Pool_take_class20_actor(void);
extern u8 St0b_encounter_kind_32_bytes_0C[];
extern u8 St0b_encounter_kind_32_bytes_0D[]; /* the original addresses each byte of the 4-byte rows as its own symbol (a lui each); one base would share the address */
extern u8 St0b_encounter_kind_32_bytes_0E[];
typedef struct StgSpawnEnt {
    s32 variant;
    u8 top_speed;
    u8 distance;
    u8 turn_flags;
    u8 rise_delay;
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 8);
extern StgSpawnEnt St0b_encounter_kind_2C_setups[];
extern u32 St0b_encounter_kind_2C_actors[];

/* Takes a record from Pool_take_class20_actor(); when it is not NULL: byte 0 = 1, pos.x, pos.y, pos.z and rot.y = the halfwords at +0, +2, +4 and +6 of spawn_entry, fix = pos << 16 per axis,
 * rot.x = rot.z = 0. When kind is 0x2C: St0b_encounter_kind_2C_actors[index] = the record's address, byte 2 = 0x2C, byte 4 = 0, byte 3 = St0b_encounter_kind_2C_setups[index].f0, bytes 0xC to 0xF = its f4 to f7.
 * Otherwise: St0b_encounter_kind_32_actors[index] = the address, byte 2 = 0x32, byte 3 = 0, byte 4 = 2, bytes 0xC to 0xE = St0b_encounter_kind_32_bytes_0C, St0b_encounter_kind_32_bytes_0D and St0b_encounter_kind_32_bytes_0E at index index * 4.
 * The word at 0x308 = owner's address. */
void Stg_spawn_lake_encounter_actor(StgRec *owner, s32 kind, s32 index, u8 *spawn_entry) {
    StgRec *rec;
    StgSpawnEnt *e;

    rec = (StgRec *)Pool_take_class20_actor();
    if (rec != NULL) {
        rec->f00 = 1;
        /* PS1-layout: spawn_entry is an 8-byte table entry, the halfwords at +0, +2, +4 and +6 go to pos.x, pos.y, pos.z and rot.y */
        ((StgMove *)rec)->pos.x = *(u16 *)(spawn_entry + 0);
        ((StgMove *)rec)->pos.y = *(u16 *)(spawn_entry + 2);
        ((StgMove *)rec)->pos.z = *(u16 *)(spawn_entry + 4);
        ((StgMove *)rec)->fix.x = (u32)((StgMove *)rec)->pos.x << 16;
        ((StgMove *)rec)->fix.y = (u32)((StgMove *)rec)->pos.y << 16;
        ((StgMove *)rec)->fix.z = (u32)((StgMove *)rec)->pos.z << 16;
        ((StgMove *)rec)->rot.z = 0; /* store order kept for the match: rot.z before rot.x (the swap changes 2 lines) */
        ((StgMove *)rec)->rot.x = 0;
        ((StgMove *)rec)->rot.y = *(u16 *)(spawn_entry + 6);
        if (kind == 0x2C) {
            St0b_encounter_kind_2C_actors[index] = PS1_A(rec);
            rec->f02 = 0x2C;
            e = &St0b_encounter_kind_2C_setups[index];
            rec->f04 = 0;
            rec->f03 = e->variant;
            ((u8 *)rec)[0xC] = e->top_speed; /* PS1-layout */
            ((u8 *)rec)[0xD] = e->distance; /* PS1-layout */
            rec->f0E = e->turn_flags;
            rec->f0F = e->rise_delay;
        } else {
            St0b_encounter_kind_32_actors[index] = PS1_A(rec);
            rec->f02 = 0x32;
            rec->f03 = 0;
            rec->f04 = 2;
            ((u8 *)rec)[0xC] = St0b_encounter_kind_32_bytes_0C[index * 4]; /* PS1-layout */
            ((u8 *)rec)[0xD] = St0b_encounter_kind_32_bytes_0D[index * 4]; /* PS1-layout */
            rec->f0E = St0b_encounter_kind_32_bytes_0E[index * 4];
        }
        *(u32 *)((u8 *)rec + 0x308) = PS1_A(owner); /* PS1-layout */
    }
}


/* When D_800C1B6C is 0: f09 = 5, state = 0. */
void St0b_enter_mode_5_when_health_bar_empty(StgRec *rec) {
    if (D_800C1B6C == 0) {
        rec->f09 = 5;
        rec->state = 0;
    }
}

/* When D_800C1B6C is greater than 0: the halfword at D_800C1C84 = 0xFFFF and the result is 1; otherwise 0. */
s32 Stg_health_bar_lock_if_alive(void) {
    if (D_800C1B6C > 0) {
        *(u16 *)D_800C1C84 = 0xFFFF; /* PS1-layout */
        return 1;
    }
    return 0;
}

/* Wait 0x3C frames and request the sequence fade. Once the
 * mixer clears the pending fade, play sound 0x2A once. */
void St0b_step_encounter_sound_cue(StgRec *controller) {
    s32 step; /* signed: the original compares with slti, a u8 gives sltiu */

    step = controller->f0B;
    if (step != 1) {
        if (step >= 2) {
            return;
        }
        if (step != 0) {
            return;
        }
        if ((u32)controller->f1C < 0x3CU) {
            controller->f1C = controller->f1C + 1;
            return;
        }
        Sound_request_mix_fade(0x10U);
        controller->f1C = 0;
        controller->f0B += 1;
        return;
    }
    if (D_80098788 == 0) {
        Sound_queue_command(0x2A, 0, 0);
        controller->f0B += 1;
    }
}

extern u32 St0b_vram_strips_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_vram_strips_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_vram_strips(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0b_vram_strips_handlers[obj->f08])(obj);
}

/* f09, state, f0B, f0C and f0D = 0, f08++. */
void St0b_init_vram_strip_scroll(StgRec *rec) {
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0C = 0;
    rec->f0D = 0;
    rec->f08 = rec->f08 + 1;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): the ordering-table entry the screen-copy packets are linked into, at 0x88. */
typedef struct {
    u8 pad0[0x88];
    u32 ot;
} StgDB88;
PS1_LAYOUT(StgDB88, 0x8C);
extern u32 D_80098934;

/* Builds and links the four wrapping VRAM strips from the object's scroll bytes,
 * then advances them by one or two rows. D_80098934 supplies the display OT;
 * scratchpad +70 is the packet cursor. The owning screen is not identified. */
void Stg_scroll_vram_strips(StgRec *obj) {
    DR_MOVE *dm;
    RECT rc;

    {
        s32 scroll = obj->state;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 *ot;
        rc.x = 0x2D0;
        *prim_ptr += sizeof(*dm);
        dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
        rc.w = 0x10;
        rc.y = scroll + 0x140;
        rc.h = 0x40 - scroll;
        SetDrawMove(dm, &rc, 0x2D0, 0x100);
        ot = &PS1_P(StgDB88, D_80098934)->ot;
        addPrim(ot, dm);
        if (scroll != 0) {
            *prim_ptr += sizeof(*dm);
            dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
            rc.y = 0x140;
            rc.h = scroll;
            SetDrawMove(dm, &rc, 0x2D0, 0x140 - scroll);
            ot = &PS1_P(StgDB88, D_80098934)->ot;
            addPrim(ot, dm);
        }
        if (scroll == 0)
            obj->state = 0x3E;
        else
            obj->state -= 2;
    }

    {
        s32 scroll = obj->f0B;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 *ot;
        rc.x = 0x2C8;
        *prim_ptr += sizeof(*dm);
        dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
        rc.w = 0x8;
        rc.y = scroll + 0x120;
        rc.h = 0x20 - scroll;
        SetDrawMove(dm, &rc, 0x2C8, 0x100);
        ot = &PS1_P(StgDB88, D_80098934)->ot;
        addPrim(ot, dm);
        if (scroll != 0) {
            *prim_ptr += sizeof(*dm);
            dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
            rc.y = 0x120;
            rc.h = scroll;
            SetDrawMove(dm, &rc, 0x2C8, 0x120 - scroll);
            ot = &PS1_P(StgDB88, D_80098934)->ot;
            addPrim(ot, dm);
        }
        if (scroll == 0)
            obj->f0B = 0x1F;
        else
            obj->f0B -= 1;
    }

    {
        s32 scroll = obj->f0C;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 *ot;
        rc.x = 0x370;
        *prim_ptr += sizeof(*dm);
        dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
        rc.w = 0x10;
        rc.y = scroll + 0x140;
        rc.h = 0x40 - scroll;
        SetDrawMove(dm, &rc, 0x370, 0x100);
        ot = &PS1_P(StgDB88, D_80098934)->ot;
        addPrim(ot, dm);
        if (scroll != 0) {
            *prim_ptr += sizeof(*dm);
            dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
            rc.y = 0x140;
            rc.h = scroll;
            SetDrawMove(dm, &rc, 0x370, 0x140 - scroll);
            ot = &PS1_P(StgDB88, D_80098934)->ot;
            addPrim(ot, dm);
        }
        if (scroll == 0)
            obj->f0C = 0x3E;
        else
            obj->f0C -= 2;
    }

    {
        s32 scroll = obj->f0D;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 *ot;
        rc.x = 0x368;
        *prim_ptr += sizeof(*dm);
        dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
        rc.w = 0x8;
        rc.y = scroll + 0x160;
        rc.h = 0x20 - scroll;
        SetDrawMove(dm, &rc, 0x368, 0x140);
        ot = &PS1_P(StgDB88, D_80098934)->ot;
        addPrim(ot, dm);
        if (scroll != 0) {
            *prim_ptr += sizeof(*dm);
            dm = PS1_P(DR_MOVE, *prim_ptr - sizeof(*dm));
            rc.y = 0x160;
            rc.h = scroll;
            SetDrawMove(dm, &rc, 0x368, 0x160 - scroll);
            ot = &PS1_P(StgDB88, D_80098934)->ot;
            addPrim(ot, dm);
        }
        if (scroll == 0)
            obj->f0D = 0x1F;
        else
            obj->f0D -= 1;
    }
}


/* Slot 0 of the turn z offset xplus table St0b_turn_z_offset_xplus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xplus_0(StgRec *unused) {}

/* f38.x += 2 and f38.y -= 1; when f38.y is then -100, f09++. */
void Stg_turn_z_offset_slide_xplus_up(StgRec *rec) {
    u16 x = rec->f38.x + 2;
    s16 y = rec->f38.y - 1; /* y stays s16 (the asm's width): s32 changes 6 differing lines, size 68 -> 56 B (formlint NEEDED) */

    rec->f38.y = y;
    rec->f38.x = x;
    if (y == -100) {
        rec->f09++;
    }
}

/* Slot 2 of the turn z offset xplus table St0b_turn_z_offset_xplus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xplus_2(StgRec *unused) {}

/* f38.x -= 2 and f38.y += 1; when f38.y is then 0, f09 = 0. */
void Stg_turn_z_offset_return_xminus_down(StgRec *rec) {
    u16 x = rec->f38.x;
    s16 y; /* y stays s16 (the asm's width): s32 changes 2 differing lines (formlint NEEDED) */

    rec->f38.x = x - 2;
    y = rec->f38.y + 1;
    rec->f38.y = y;
    if ((u16) y == 0) {
        rec->f09 = 0;
    }
}

extern u32 St0b_turn_z_offset_xplus_phases[];

/* Runs the state handler of a stage record: calls the function that the table St0b_turn_z_offset_xplus_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_dispatch_turn_z_offset_xplus_phase(StgRec *obj) {
    PS1_FN(StgFn, St0b_turn_z_offset_xplus_phases[obj->f09])(obj);
}

/* Slot 0 of the turn z offset xminus table St0b_turn_z_offset_xminus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xminus_0(StgRec *unused) {}

/* f09 phase 1 of the turn object's variant 1 (St0b_turn_z_offset_xminus_phases[1]), the mirror of Stg_turn_z_offset_slide_xplus_up: each
 * tick slides the offset f38 left and down (x -= 2, y += 1; negative Y is up); when y reaches 100 f09++ moves on
 * to the empty hold phase 2. Stg_turn_z_offset_return_xplus_up (phase 3) slides it back. */
void Stg_turn_z_offset_slide_xminus_down(StgRec *r) {
    /* the asm's widths (formlint NEEDED): new_y as s32 is 6 differing lines, size 68 -> 56 B; new_x as u32 or s32
     * 10 differing lines */
    u16 new_x = r->f38.x - 2;
    s16 new_y = r->f38.y + 1;

    r->f38.y = new_y;
    r->f38.x = new_x;
    if (new_y == 0x64) {
        r->f09++;
    }
}

/* Slot 2 of the turn z offset xminus table St0b_turn_z_offset_xminus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xminus_2(StgRec *unused) {}

/* f38.x += 2 and f38.y -= 1; when f38.x is then 0, f09 = 0. */
void Stg_turn_z_offset_return_xplus_up(StgRec *rec) {
    rec->f38.x = (u16)rec->f38.x + 2;
    rec->f38.y = (u16)rec->f38.y - 1;
    if (rec->f38.x == 0) {
        rec->f09 = 0;
    }
}

extern u32 St0b_turn_z_offset_xminus_phases[];

/* Runs the state handler of a stage record: calls the function that the table St0b_turn_z_offset_xminus_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_dispatch_turn_z_offset_xminus_phase(StgRec *obj) {
    PS1_FN(StgFn, St0b_turn_z_offset_xminus_phases[obj->f09])(obj);
}

/* Stg_turn_z_unless_mode_0 calls this empty hook when the mode byte is zero. */
void Stg_idle_turn_z_mode_0(void) {}

/* The halfword at 0x0C += 0x11 (over the byte fields f0C/f0D: the computed-pair store of the pair read, user 2026-11-24): the Z angle
 * the kind runner Stg_turn_z_variant_update passes to RotMatrixZ. The same code as st0c Stg_turn_z_step (m7-stgapply57 r1, the m7-stgpair8 r1 proposal). */
void Stg_turn_z_step(StgRec *rec) {
    STG_SET_BYTE_PAIR_HALF(rec->f0C, rec->f0D, STG_GET_BYTE_PAIR_HALF(rec->f0C, rec->f0D) + 0x11);
}

void Stg_turn_z_step(StgRec *arg0);
/* When f09 is 0 it calls Stg_idle_turn_z_mode_0(); otherwise Stg_turn_z_step(r). */
void Stg_turn_z_unless_mode_0(StgRec *r) {
    if (r->f09 == 0) {
        Stg_idle_turn_z_mode_0();
    } else {
        Stg_turn_z_step(r);
    }
}

extern u32 St0b_turn_z_variant_handlers[];

/* When f08 is 0: mask 4 of f00 set, Table_lookup_entry_stage(h, &f03), the halfword at 0x10 = 0, f40 = 0x808080, f08++. Then it calls the handler St0b_turn_z_variant_handlers[f03](h), stores the words
 * 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 at 0x18 to 0x34, scales that matrix (ScaleMatrix with 0x1000 on each axis), builds a local matrix with 0x1000 on the diagonal and 0 elsewhere,
 * RotMatrixZ(the halfword at 0x0C, &m) on it, and MulMatrix(the matrix at 0x18, &m). */
/* FAKEMATCH(frame-pad): the two unused frame locals give the original's 152 B frame (sp+28..39 and sp+72..135 unused); its frame sibling is in another overlay (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_turn_z_variant_update(ObjHdr *variant_actor) {
    VECTOR scale;
    /* unused frame slot shared with the sibling functions st0c:Stg_turn_z_variant_update (in other stage overlays): the same 152 B frame, registers saved at sp+16/20/24/40/48/56/136/140/144/148, unused local area sp+28..39, sp+72..135 */
    s32 pad1[2]; /* unused frame locals: the original frame is 0x48 bytes larger than the locals it uses (8 bytes between scale and m, 0x40 above m) */
    MATRIX m;
    /* unused frame slot shared with the sibling functions st0c:Stg_turn_z_variant_update (in other stage overlays): the same 152 B frame, registers saved at sp+16/20/24/40/48/56/136/140/144/148, unused local area sp+28..39, sp+72..135 */
    s32 pad2[16];
    MATRIX *mat;

    if (((StgRec *)variant_actor)->f08 == 0) {
        ((StgRec *)variant_actor)->f00 |= 4;
        Table_lookup_entry_stage((u8 *)variant_actor, &((StgRec *)variant_actor)->f03);
        *(s16 *)((u8 *)variant_actor + 0x10) = 0; /* PS1-layout */
        ((StgRec *)variant_actor)->f40 = 0x808080;
        ((StgRec *)variant_actor)->f08 = ((StgRec *)variant_actor)->f08 + 1;
    }
    PS1_FN(StgFn, St0b_turn_z_variant_handlers[((StgRec *)variant_actor)->f03])((StgRec *)variant_actor);
    mat = (MATRIX *)((u8 *)variant_actor + 0x18); /* PS1-layout: matrix view at +0x18 (8 words) */
    *(u32 *)((u8 *)variant_actor + 0x18) = 0x1000; /* PS1-layout */
    ((StgRec *)variant_actor)->f1C = 0;
    ((StgRec *)variant_actor)->f20 = 0x1000;
    ((StgRec *)variant_actor)->f24 = 0;
    ((StgRec *)variant_actor)->f28 = 0x1000;
    ((StgRec *)variant_actor)->f2C = 0;
    ((StgRec *)variant_actor)->f30 = 0;
    ((StgRec *)variant_actor)->f34 = 0;
    /* matching form: the scale is stored z, y, x (the original's store order) */
    scale.vz = 0x1000;
    scale.vy = 0x1000;
    scale.vx = 0x1000;
    ScaleMatrix(mat, &scale);
    /* matching form: the matrix is initialised with word stores in this order (halfword stores, padding included, change the code) */
    *(s32 *)&m = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x8) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x10) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0xC) = 0; /* PS1-layout */
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    RotMatrixZ(*(s16 *)((u8 *)variant_actor + 0xC), &m); /* PS1-layout */
    MulMatrix(mat, &m);
}

extern s8 Game_stage[];
/* Requests entry point `entry` of the current stage: resets the six bytes at D_800C356C (D_800C356C = -1, D_800C356D = 0,
 * Stage_request_stage = the current stage, Stage_request_entry = entry, D_800C3570 = D_800C3571 = 0xFF; include/stgreq_ids.h). The cue
 * entries call it (Stg_cue_request_entry_place_player with 2 on stage 0xB and 0 elsewhere). */
void Stg_request_entry_in_current_stage(s32 entry) {
    Stage_request_stage = *Game_stage;
    D_800C356C = -1;
    Stage_request_entry = entry;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* When f0D is 0: the byte at 0x448 = 0, f0D++. */
void Stg_cue_player_idle(StgRec *rec) {
    if (rec->f0D == 0) {
        ((PL_WORK *)rec)->f448 = 0;
        rec->f0D = (u8)rec->f0D + 1;
    }
}

/* By f0D. 0: the byte at 0x448 = 0xD, f0E = 0, f0D++. 1: f0E++ and the word at 0x430 += 0xFFFB0000; when f0E is then 0x1E, f0C = 0 and f0D = 0. */
void Stg_cue_player_walk_neg_z_30_ticks(StgRec *rec) {
    s32 step;

    step = rec->f0D;
    switch (step) {
    case 0:
        ((PL_WORK *)rec)->f448 = 0xD;
        rec->f0E = 0;
        rec->f0D = rec->f0D + 1;
        return;
    case 1:
        /* matching form: `rec->f0E` read twice (cached in a local: 19 differing lines, 124 -> 128 B) */
        rec->f0E = rec->f0E + 1;
        ((PL_WORK *)rec)->savedFix.z = (s32)(((PL_WORK *)rec)->savedFix.z + 0xFFFB0000);
        if ((s8) rec->f0E == 0x1E) {
            rec->f0C = 0;
            rec->f0D = 0;
        }
        return;
    }
}

/* By f0D. 0: the byte at 0x448 = 0xC, f0D++. 1: the word at 0x430 += 0x50000 on every call. */
void Stg_cue_player_walk_pos_z(StgRec *rec) {
    s32 step;

    step = rec->f0D;
    switch (step) {
    case 0:
        ((PL_WORK *)rec)->f448 = 0xC;
        rec->f0D = rec->f0D + 1;
        return;
    case 1:
        ((PL_WORK *)rec)->savedFix.z += 0x50000;
        return;
    }
}

/* When f0D is 0: the byte at 0x448 = 0x80, the bytes at 0x168 and 0x169 = 0, f0D++. */
void Stg_cue_player_clear_script_bytes(StgRec *rec) {
    if (rec->f0D == 0) {
        ((PL_WORK *)rec)->f448 = 0x80;
        ((PL_WORK *)rec)->f168 = 0;
        ((PL_WORK *)rec)->f169 = 0;
        rec->f0D = (u8)rec->f0D + 1;
    }
}

extern u32 St0b_scene_player_handlers[];

/* Calls the handler St0b_scene_player_handlers[f0C](player), then Math_round_fixed_to_s16 on (the word at 0x428, the halfword at 0x438) and on (fix, pos). */
void Stg_cue_player_run(u8 *player) {
    PS1_FN(StgFn, St0b_scene_player_handlers[((StgRec *)player)->f0C])((StgRec *)player);
    Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
    Math_round_fixed_to_s16(((StgMotionArr *)player)->fix.values, ((StgMotionArr *)player)->pos.values);
}

/* When f10 is 0, calls Stg_request_entry_in_current_stage(2) if *Game_stage is 0xB and Stg_request_entry_in_current_stage(0) otherwise, and sets the player's savedFix and savedRot.y = 0x800:
 * stage 0xB: x = z = 0xFE000000, y = 0xFEFF0000; other stages: x = 0x0C000000, z = 0x14000000, y = 0xFFFF0000. When f10 is 0xA, sets the player's f0C = 1 and f0D = 0. */
void Stg_cue_request_entry_place_player(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (rec->f10 == 0) {
        if (*Game_stage == STAGE_LAKE_JYUN) {
            Stg_request_entry_in_current_stage(2);
            pl->savedFix.x = 0xFE000000;
            pl->savedFix.z = 0xFE000000;
            pl->savedFix.y = 0xFEFF0000; /* stored in each arm: a shared temporary takes another register */
        } else {
            Stg_request_entry_in_current_stage(0);
            pl->savedFix.x = 0x0C000000;
            pl->savedFix.z = 0x14000000;
            pl->savedFix.y = 0xFFFF0000;
        }
        pl->savedRot.y = 0x800;
    }
    if (rec->f10 == 0xA) {
        pl->f0C = 1;
        pl->f0D = 0;
    }
}

void Stg_request_entry_in_current_stage(s32 arg0);
/* By f10. 0: Stg_request_entry_in_current_stage(6) if *Game_stage is 0xB, else Stg_request_entry_in_current_stage(1), then mask 2 ORed into f00 of the record at f24.
 * 5: Pool_take_small_effect() allocates an effect; when it returns one, sets kind = 1, f2 = 5, f0C = 5, f0E = 2, f1C = 0x85, f1E = -0x16E, f0D = 0, f20 = -0xC8.
 * 0x72: f09 = 1 on the record at f24. 0xAC: f09 = 0 on it. */
void Stg_cue_request_entry_and_spawn_fx(StgHdlRec *h) {
    s32 stage_arg;
    StgFx *fx;
    StgRec *obj;

    if (((StgRec *)h)->f10 == 0) {
        stage_arg = 1;
        if (Game_stage[0] == STAGE_LAKE_JYUN) {
            stage_arg = 6;
        }
        Stg_request_entry_in_current_stage(stage_arg);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 5) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = 0x85;
            fx->f1E = -0x16E;
            fx->f0D = 0;
            fx->f20 = -0xC8;
        }
    }
    if (((StgRec *)h)->f10 == 0x72) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 1;
    }
    if (((StgRec *)h)->f10 == 0xAC) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 0;
    }
}

/* By f10. 0: Stg_request_entry_in_current_stage(2) if *Game_stage is 0xB, else Stg_request_entry_in_current_stage(0); f00 of the record at f24 &= 0xFD; the player's f0C = 3, f0D = 0.
 * 1: the player's f00 &= 0xFE. 0x14: the player's f00 |= 1. */
void Stg_cue_request_entry_clear_link(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((StgRec *)h)->f10 == 0) {
        if (Game_stage[0] == STAGE_LAKE_JYUN) {
            Stg_request_entry_in_current_stage(2);
        } else {
            Stg_request_entry_in_current_stage(0);
        }
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 &= 0xFD;
        pl->f0C = 3;
        pl->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 1) {
        pl->f00 &= 0xFE;
    }
    if (((StgRec *)h)->f10 == 0x14) {
        pl->f00 |= 1;
    }
}

/* The same function as st0c's Stg_cue_request_entry_two_links (identical asm: tools/families.py). */
/* At age zero, sets mask 0x02 in two linked records, calls the stage-selected
 * event helper and clears the saved player fixed position. Later ages advance
 * the linked states and player f0C/f0D; the event identity is unknown. */
void Stg_cue_request_entry_two_links(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *player = (PL_WORK *)Player_work;

    if (rec->f10 == 0) {
        PS1_P(StgRec, rec->f28)->f00 |= 2;
        PS1_P(StgRec, rec->f2C)->f00 |= 2;
        if (*Game_stage == STAGE_LAKE_JYUN) {
            Stg_request_entry_in_current_stage(7);
        } else {
            Stg_request_entry_in_current_stage(2);
        }
        player->savedFix.x = 0; /* matching: the saved fixed-position clear in the order x, z, y (x, y, z order changes two listing lines) */
        player->savedFix.z = 0;
        player->savedFix.y = 0;
        player->f0D = 0;
        player->f0C = 0;
    }
    if (rec->f10 == 0xF) {
        PS1_P(StgRec, rec->f28)->f09 = PS1_P(StgRec, rec->f28)->f09 + 1;
        PS1_P(StgRec, rec->f2C)->f09 = PS1_P(StgRec, rec->f2C)->f09 + 1;
    }
    if (rec->f10 == 0x46) {
        player->f0C = 2;
        player->f0D = 0;
    }
}

void Camera_init_scene_motion(s32, s32, s32);
extern u32 D_800BC7F0;
extern u8 St0b_stage_start_lake_jyun_camera_commands[];
extern u8 St0b_stage_start_other_camera_commands[];
extern u8 St0b_stage_start_scene_cues[];
extern u8 St0b_stage_start_spawn_records[10 * 0x14];
/* Step 3 of the stage-start scene: sets up its cue script. Camera_init_scene_motion(0, 0, 0), Pool_apply_flags(0x56, 0x80), the
 * camera stop-word address D_800BC7F0 = St0b_stage_start_lake_jyun_camera_commands at Lake Jyun (stage 0xB), else St0b_stage_start_other_camera_commands; the cue script St0b_stage_start_scene_cues goes
 * into fA4 (run by the step handler each frame); Scene_spawn_record on the ten 0x14-byte spawn records at St0b_stage_start_spawn_records; then
 * the player's kind = 3, f09 = 1 and the word at +0x0C = 0. Copy: st0c (family 907). */
void Stg_stage_start_setup_cue_script(StgHdlRec *handler) {
    PL_WORK *pl;
    s32 i;
    u8 *p;

    Camera_init_scene_motion(0, 0, 0);
    Pool_apply_flags(0x56, 0x80);
    if (*Game_stage == STAGE_LAKE_JYUN) {
        D_800BC7F0 = PS1_A(St0b_stage_start_lake_jyun_camera_commands);
    } else {
        D_800BC7F0 = PS1_A(St0b_stage_start_other_camera_commands);
    }
    handler->script_record = PS1_A(St0b_stage_start_scene_cues);
    i = 0;
    p = St0b_stage_start_spawn_records;
    do {
        Scene_spawn_record(p);
        i += 1;
        p += 0x14; /* PS1-layout: 0x14-byte spawn records */
    } while (i < 10);
    pl = (PL_WORK *)Player_work;
    pl->kind = 3;
    pl->f09 = 1;
    STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
}

/* When f08 is not 0xFF, calls the handler stored in word 1 of the table at fA4 with handler. */
void Stg_run_row_handler(StgHdlRec *handler) {
    if (handler->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, handler->script_record)[1])(handler);
    }
}
