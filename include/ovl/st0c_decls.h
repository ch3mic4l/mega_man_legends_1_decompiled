#ifndef OVL_ST0C_DECLS_H
#define OVL_ST0C_DECLS_H

#include "common.h"
#include "gamehelpers.h"
#include "mojislot.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "stgreq_ids.h"

/* The declarations shared by the code files of the st0c overlay (src/ovl/st0c/): its types, the data its code reads and every function it calls. */
/* The handlers of St0c_entry_scene_handlers return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);
typedef void StgU8Fn(u8 *);
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[2];
    s16 puff_frame;         /* 0x04 */
    u8 pad6[2];
    s16 f8;         /* 0x08 */
    u8 padA[0xA];
    u32 hit_word;        /* 0x14 */
    u8 pad18[0x1C];
    s16 drops;        /* 0x34 */
} StgSubHit;
PS1_LAYOUT(StgSubHit, 0x38);
/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
/* The block at 0x2E8 of the record as Stg_turning_actor_update keeps its address in a register (PS1-layout: offsets from 0x2E8 in the comments; StgRec's f2F0, f328, f32A,
 * f32C, f332, f333 and f334). The word at +8 collects the damage taken (low 24 bits). */
typedef struct {
    u16 hit_x;      /* 0x00 (the effect position x, copied from f180[0]) */
    u16 hit_y;      /* 0x02 (y) */
    u16 hit_z;      /* 0x04 (z) */
    u8 pad06[2];
    u32 hit_word;   /* 0x08 (StgRec f2F0) */
    u8 pad0C[0x34];
    u16 flinch_damage; /* 0x40 (StgRec f328): hit counter */
    u16 attr;       /* 0x42 */
    u16 part_angle; /* 0x44 (StgRec f32C), copied to the scratchpad halfword 0x132 */
    u8 pad46[4];
    u8 flags;       /* 0x4A (StgRec f332): flag bits */
    u8 recoil_frames; /* 0x4B */
    u8 resume_mode; /* 0x4C */
    u8 pad4D[3];
} StgBlk2E8;
STATIC_ASSERT(sizeof(StgBlk2E8) == 0x50, stgblk2e8_size);
typedef struct {
    s8 b[3];
} Tri3;
PS1_LAYOUT(Tri3, 3);
extern u8 D_80098788;
extern s8 D_800987B0[];
extern u32 D_80098844;
extern u8 D_800989F8[];
extern s32 D_800989FC;
extern u32 D_80098A58;
extern s16 Fade_timer;
extern s32 D_800A396C;
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 D_800B5206[];
extern s32 Player_work_fix, D_800B51D0, D_800B51D4; /* Player_work + 0x1C, +0x20, +0x24: symbols of their own in the original */
extern s32 Player_work_saved_fix, D_800B55DC, D_800B55E0;
extern s16 Player_work_saved_pos, D_800B55EA, D_800B55EC, Player_work_saved_rot, D_800B55F2, D_800B55F4;
extern u32 St0c_subgate_scene_lead_actor; /* the address of the stage record (a StgRec) */
extern s8 D_800B5321;
extern u32 D_800B5334;
extern s8 Game_work;
extern s8 D_800C1B62[];
extern s8 D_800C1B91;
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern u8 D_800C3570;
extern u8 D_800C3571;
extern Tri3 St0c_sprite_fx_case3_f24_bytes;
extern Tri3 St0c_sprite_fx_case3_f0C_bytes;
extern u8 St0c_pool_20_handler_rows[];
extern u8 St0c_pool_40_handler_rows[];
extern u8 St0c_pool_60_handlers[];
extern u8 St0c_effect_kind_handlers[];
extern u8 St0c_pool_C0_handlers[];
extern u8 St0c_pool_E0_handlers[];
extern u32 St0c_area_handler_rows[];
extern u32 St0c_entry_scene_handlers[];
extern u8 St0c_spawn_list_C7A8_C7B8[];
extern u8 St0c_scene_spawn_list_ab[];
extern u8 St0c_scene_spawn_list_c[];
extern u8 St0c_scene_spawn_list_d[];
extern u8 St0c_scene_spawn_list_e[];
extern u8 St0c_scene_spawn_list_f[];
extern u8 St0c_area0_spawn_record[];
extern u8 St0c_scene_lock_slot_ids[8];
extern StgEnt8 St0c_area_lock_flag_rows[];
extern u8 St0c_flag30_lock_flags[];
extern u32 St0c_hopper_handlers[];
extern u8 St0c_hopper_puff_frames[4];
extern u8 St0c_hopper_puff_points[][4];
extern u8 St0c_hopper_burst_points[4];
extern s32 St0c_near_actor_draw_parameters[][3];
extern u8 St0c_near_walk_speeds[];
extern u8 St0c_near_actor_reach_box[];
extern u32 St0c_near_actor_handlers[];
extern u32 St0c_near_actor_mode_handlers[];
extern u32 St0c_idle_state_handlers[];
extern u8 St0c_idle_wait_delays[][16];
extern u32 St0c_near_mode1_state_handlers[];
extern u8 St0c_near_mode1_action_choices[];
extern u8 St0c_near_mode1_delays[][16];
extern u8 St0c_near_mode1_turn_delays[];
extern u32 St0c_near_mode2_state_handlers[];
extern u8 St0c_near_mode2_action_choices[];
extern u8 St0c_near_mode2_delays[][16];
extern u32 St0c_wander_state_handlers[];
extern u32 St0c_near_mode4_step_handlers[];
extern u32 St0c_near_mode5_step_handlers[];
extern u32 St0c_near_mode6_step_handlers[];
extern u32 St0c_near_mode7_step_handlers[];
extern u32 St0c_near_mode8_step_handlers[];
extern u32 St0c_actor_slot_handlers[];
extern u32 St0c_npc_rise_away_handlers[];
extern u32 St0c_turning_actor_handlers[];
extern u32 St0c_shooter_handlers[];
extern u32 St0c_shooter_mode_handlers[];
extern u32 St0c_leash_obj_handlers[];
extern u8 St0c_sprite_drop_frame_u[12];
extern u8 St0c_sprite_drop_frame_v[11]; /* PS1-layout: elements 1, 3, .. 11 of the 12-byte pair table St0c_sprite_drop_frame_u */
extern u8 St0c_sprite_drop_mask8_frame_u[12];
extern u8 St0c_sprite_drop_mask8_frame_v[11]; /* PS1-layout: the same for the table St0c_sprite_drop_mask8_frame_u */
extern u32 St0c_sprite_drop_states[];
extern u32 St0c_route_and_facing_actor_subtypes[];
extern u32 St0c_route_actor_handlers[];
extern u32 St0c_route_actor_mode_handlers[];
extern u32 St0c_facing_actor_handlers[];
extern u8 St0c_route_segment_origins[];
extern u8 St0c_route_points[];
extern u8 St0c_route_segment_targets[];
extern u8 St0c_route_actor_message_ids[];
extern u8 St0c_route_and_facing_collision_bounds[];
extern u8 St0c_route_and_facing_reach_box[];
extern u32 St0c_aimed_shot_handlers[];
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with Nearobj_append_pair. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (Weapon_get_slot_hit_value(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
extern u32 St0c_colour_pulse_fx_handlers[];
extern u32 St0c_colour_pulse_source_handlers[];
extern s32 St0c_colour_pulse_fade_steps[];
extern u32 St0c_sprite_fx_handlers[];
extern u32 St0c_turn_z_offset_xplus_phases[];
extern u32 St0c_turn_z_offset_xminus_phases[];
extern u32 St0c_turn_z_variant_handlers[];
extern u32 St0c_hold_marker_handlers[];
extern u32 St0c_hold_marker_set_flags[];
extern u32 St0c_hold_marker_message_ids[];
extern s8 Game_stage[];
void Memory_copy_words(s32 *src, s32 *dst, s32 count);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
void Sound_key_off_voices_15_to_23(void);
void Cd_enqueue_7_id(u32);
void Sound_request_mix_fade(u8);
s32 Cd_is_reading(void);
s32 Sce_flag_test(u32 arg0);
void Sce_flag_set(u32 n);
s32 Scene_check_skip_request(void);
void Scene_clear_spawned_actor_tracking(void);
void Scene_spawn_list(void *);
u8 *Scene_spawn_record(u8 *rec);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Shadow_queue_at_ground(void *, s32, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
s32 Math_distance_3s16_rec(u8 *, u8 *);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
void Pool_defer_class20_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *);
s32 Bearing_step_toward_angle(s32, s32, s32);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Actor_pose_build_yaw(u8 *);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
void Stage_idx_clear_hp(u16);
s32 Camera_move_end_scene_restore(void);
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
u32 Camera_is_blending(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
s32 Map_test_point_outside(StgPos *);
s32 Record_height_probe(u8 *);
s32 Contact_move_actor(u8 *);
void Hit_queue_test(u8 *, s32, s32, u32);
void Hit_queue_target(u8 *rec);
s32 Moji_start_stage_message(s32, s32);
void Moji_work_stop_all(void);
void Player_post_request(s32, s32, s32, s32);
void Stg_install_kind_handlers(void);
void Stg_entry_finish_tracking_and_flags(void);
void Stg_area_handler_run(void);
void St0c_spawn_area_record_and_swap_tile_node(StgRec *arg0);
void St0c_spawn_list_set_FF_C7A8_0(StgRec *arg0);
void St0c_idle_area_entry_C7A8_1(StgRec *arg0);
void St0c_spawn_list_set_FF_C7B8_0(StgRec *arg0);
void St0c_idle_area_entry_C7B8_1(StgRec *arg0);
void Stg_step_subgate_flag_transition(StgRec *arg0);
void St0c_step_flag_28_transition(StgRec *arg0);
void St0c_scene_spawn_list_once_a(StgRec *arg0);
void St0c_scene_spawn_list_once_b(StgRec *arg0);
void St0c_scene_spawn_list_once_c(StgRec *arg0);
void St0c_scene_spawn_list_once_d(StgRec *arg0);
void St0c_scene_spawn_list_once_e(StgRec *arg0);
void St0c_scene_spawn_list_once_f(StgRec *arg0);
s32 Stg_flag_1FF_set(StgRec *h);
void Stg_request_entry_in_current_stage(s32 arg0);
void Stg_cue_player_idle(StgRec *arg0);
void Stg_cue_player_walk_neg_z_30_ticks(StgRec *arg0);
void Stg_cue_player_walk_pos_z(StgRec *arg0);
void Stg_cue_player_clear_script_bytes(StgRec *arg0);
void Stg_cue_player_run(u8 *);
void Stg_cue_request_entry_and_spawn_fx(StgHdlRec *h);
void Stg_cue_request_entry_clear_link(StgHdlRec *h);
void Stg_stage_start_setup_cue_script(StgHdlRec *);
void Stg_run_row_handler(StgHdlRec *arg0);
void Stg_run_state_clear_f35C(ObjHdr *arg0);
void St0c_defer_record_3C0_free_2114(u8 *arg0);
void Stg_hopper_chase_player(StgRec *arg0);
s32 Stg_actor_shadow_take_hit(StgRec *arg0);
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_init(StgRec *arg0);
void Stg_near_actor_step(StgRec *arg0);
void Stg_near_actor_release(StgRec *arg0);
void Stg_idle_run(StgRec *arg0);
void Stg_idle_wait_start(StgRec *arg0);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
void Stg_near_mode1_pick(StgRec *arg0);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_walk(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_walk(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
void Stg_near_mode4_run(StgRec *arg0);
void Stg_near_mode4_face_begin(StgRec *arg0);
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *arg0);
void Stg_near_mode4_face_end(StgRec *arg0);
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
void Stg_near_mode7_run(StgRec *arg0);
void Stg_near_mode7_camera_begin(StgRec *arg0);
void Stg_near_mode7_request_post(StgRec *arg0);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
void Stg_near_mode7_face_end(StgRec *arg0);
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
void Stg_near_selected_mode_set(StgRec *arg0);
s32 Stg_near_action_anim(s32 arg0);
s32 Stg_near_stand_anim(s32 arg0);
s32 Stg_near_walk_anim(u8 arg0);
s16 Stg_near_move_speed(StgRec *arg0, s32 arg1);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_actor_slot_run(ObjHdr *h);
void Stg_talk_npc_setup(StgRec *);
void Stg_npc_set_turn_rate(StgRec *arg0, s32 arg1);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
s32 Stg_talk_npc_wait_select(StgRec *);
s32 Stg_npc_move_or_free(StgRec *arg0, u32 *arg1);
void Stg_npc_rise_away_run(StgRec *arg0);
void Stg_npc_rise_away_init(StgRec *arg0);
void Stg_npc_rise_away_step(StgRec *r);
void Stg_turning_actor_run(ObjHdr *h);
void St0c_defer_record_3C0_free_68D8(u8 *arg0);
void Stg_turning_actor_wait(StgRec *arg0);
void Stg_shooter_run(ObjHdr *h);
void Stg_shooter_step(StgRec *arg0);
void St0c_defer_record_3C0_free_7E64(StgRec *arg0);
void Stg_retarget_angle_away(StgRec *arg0, s16 arg1, s16 arg2);
void Stg_leash_obj_run(ObjHdr *arg0);
void Stg_leash_obj_init(StgRec *arg0);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_return_home(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_hover(StgRec *);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_step(StgRec *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
void Stg_dispatch_subtype(ObjHdr *arg0);
void Stg_route_actor_run(StgFx *arg0);
void Stg_route_actor_init(StgRec *arg0);
void Stg_route_actor_step(StgRec *arg0);
void St0c_defer_record_10C_free_9648(StgRec *arg0);
void Stg_route_aim_point(StgRec *arg0);
void Stg_route_walk_to_point(StgRec *arg0);
void Stg_route_curve_to_point(StgRec *r);
void Stg_route_actor_hit_on_contact(StgRec *arg0);
void Stg_route_actor_check_links(StgRec *arg0);
void Stg_facing_actor_run(StgFx *arg0);
void Stg_facing_actor_select_request(StgRec *arg0);
void St0c_defer_record_10C_free_A570(StgRec *arg0);
void Stg_dispatch_and_queue_contact(ObjHdr *h);
void Stg_update_aimed_shot(StgRec *r);
void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void StgFx_dispatch_source_or_child(ObjHdr *h);
void Stg_colour_pulse_emit_step(StgRec *arg0);
void Stg_colour_pulse_step(StgRec *arg0);
void St0c_defer_record_48_free_B008(StgRec *h);
void St0c_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_grow(StgRec *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
void Stg_sprite_fx_fade_spread(StgRec *arg0);
void Stg_idle_turn_z_offset_xplus_0(StgRec *arg0);
void Stg_turn_z_offset_slide_xplus_up(StgRec *arg0);
void Stg_idle_turn_z_offset_xplus_2(StgRec *arg0);
void Stg_turn_z_offset_return_xminus_down(StgRec *arg0);
void Stg_dispatch_turn_z_offset_xplus_phase(StgRec *arg0);
void Stg_idle_turn_z_offset_xminus_0(StgRec *arg0);
void Stg_turn_z_offset_slide_xminus_down(StgRec *r);
void Stg_idle_turn_z_offset_xminus_2(StgRec *arg0);
void Stg_turn_z_offset_return_xplus_up(StgRec *arg0);
void Stg_dispatch_turn_z_offset_xminus_phase(StgRec *arg0);
void Stg_idle_turn_z_mode_0(void);
void Stg_turn_z_step(StgRec *arg0);
void Stg_turn_z_unless_mode_0(StgRec *r);
void Stg_turn_z_variant_update(ObjHdr *arg0);
void Stg_run_state_clear_f48(ObjHdr *arg0);
void Stg_hold_marker_wait_interact(StgRec *h);
void Stg_hold_marker_cycle_sprite_u(StgFx *fx);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32);
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, Player_post_request is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj);
void Stg_near_obj_register(StgRec *obj);
/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * Bearing_step_toward_angle returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and Actor_move_by_heading is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj);
extern u8 St0c_wander_kind_2A_action_choices[];
extern u8 St0c_wander_kind_2A_fast_walk_choices[];
extern u8 St0c_wander_action_choices[];
extern u8 St0c_wander_fast_walk_choices[];
extern u8 St0c_wander_delays[];
void Chase_init(u8 *, u8, u32);
extern u8 St0c_hopper_collision_bounds[]; /* data whose address goes to +0x78 */
void Stg_actor_shadow_step(u8 *obj);
extern s32 St0c_talk_camera_target[4];

#endif
