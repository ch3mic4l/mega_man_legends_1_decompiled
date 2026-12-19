#ifndef OVL_ST0E_DECLS_H
#define OVL_ST0E_DECLS_H

#include "ovl/stage_request.h"

#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "gte.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "mojislot.h"
#include "bearing.h"
#include "stagedata.h"
#include "gamehelpers.h"
#include "stgreq_ids.h"

/* The declarations shared by the code files of the st0e overlay (src/ovl/st0e/): its types, the data its code reads and every function it calls. */
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
typedef void StgFnV1(StgRec *, s32);
typedef void StgFn3(StgRec *, s32, s32);
/* Four words (0x34..0x43 of the record, 0x1C..0x2B). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);
/* A 0x18-byte entry of the stage's spawn list (PS1-layout); the list ends at a first byte of -1. */
typedef struct {
    s8 id;       /* 0x00: becomes the object's byte 0 */
    u8 cls;      /* 0x01: the object class: 0x20, 0x40, 0x60 or 0xE0 (any other: the entry is skipped) */
    u8 b2, b3;   /* 0x02, 0x03: the object's bytes 2 and 3 */
    u8 b4, b5;   /* 0x04, 0x05: its bytes 4 and 5 (classes 0x20 and 0x40 only) */
    u8 pad6;
    u8 b7;       /* 0x07: the object's halfwords +0x56 and +0x5E get it << 4 (classes 0x20, 0x40, 0x60) */
    u32 w8;      /* 0x08: the object's word +0xC */
    s16 x, y, z; /* 0x0C, 0x0E, 0x10: the position */
    u16 pad12;
    u32 flag;    /* 0x14: a scene flag number: when set, the entry is skipped */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x18);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
/* The header of a stage's spawn list (PS1-layout): the list at +8. */
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);
extern u32 D_8008CE74;
extern u32 D_80098844;
extern u32 Stage_class_60_kind_table;
extern u8 D_800989F8[];
extern u32 D_800989FC;
extern s32 D_80098A58;
extern s16 Fade_timer;
extern s8 D_800A395C;
extern u8 Player_work_fix[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
extern s16 D_800B5206[];
extern s8 Player_work_carry;
extern u8 D_800B526D;
extern u32 Player_work_carry_addr;
extern u32 D_800B5334;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u16 D_800C1C84;
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C;
extern s32 D_800C4C58;
extern u8 St0e_pool_20_handler_rows[];
extern u8 St0e_pool_40_handler_rows[];
extern u8 St0e_pool_60_handlers[];
extern u8 St0e_effect_kind_handlers[];
extern u8 St0e_pool_C0_handlers[];
extern u8 St0e_pool_E0_handlers[];
extern u32 St0e_area_handler_rows[];
extern u32 St0e_cutscene_phases[];
extern u32 St0e_title_controller_phases[];
extern s32 St0e_first_model_row_sequences[];
extern s32 St0e_second_model_row_sequences[];
extern u32 St0e_actor_slot_handlers[];
extern u32 St0e_interactive_object_handlers[];
extern u8 St0e_interactive_object_reach_box[];
extern u8 St0e_interactive_object_ground_probe_vector[];
extern u8 St0e_scene_actor_ground_probe_vector[];
extern u8 St0e_scene_actor_trigger_probe_vector[];
extern u32 St0e_cardon_scene_actor_handlers[];
extern u32 St0e_variant_actor_state_handlers[];
extern u32 St0e_patrol_states[];
extern u32 St0e_close_range_states[];
extern u32 St0e_actor_hop_handlers[];
extern u32 St0e_actor_reaction_handlers[];
extern u32 St0e_spawned_child_actor_states[];
extern u8 St0e_spawned_child_actor_ground_probe_vector[];
extern u32 St0e_spawned_child_actor_mode_handlers[];
extern u16 St0e_child_rise_x_velocities[];
extern u32 St0e_eighth_scale_actor_frame_handlers[];
extern u32 St0e_floater_mode_handlers[];
extern u32 St0e_leaper_handlers[];
extern u8 St0e_leaper_ground_probe_vector[];
extern u32 St0e_leaper_mode_handlers[];
extern u16 St0e_leaper_bob_steps[];
extern u16 St0e_leaper_action_durations[];
extern u8 St0e_hoverer_ground_probe_vector[];
extern u32 St0e_hoverer_mode_handlers[];
extern u32 St0e_hoverer_handlers[];
extern u32 St0e_hit_reaction_marker_states[];
extern u32 St0e_hit_reaction_marker_modes[];
extern u32 St0e_tilting_object_handlers[];
extern u32 St0e_tilting_object_mode_handlers[];
extern u16 St0e_child_spawn_count;
extern u32 St0e_cardon_burst_actor_handlers[];
extern u16 St0e_proximity_burst_delays[];
extern u8 St0e_scattered_burst_position_offsets[];
extern u32 St0e_watch_handlers[];
extern VECTOR St0e_spin_object_scale[];
extern u32 St0e_spinning_object_handlers[];
extern u32 St0e_object_subtype_handlers[];
extern u32 St0e_entry_object_handlers[];
extern u32 St0e_entry_object_phases[];
extern u32 St0e_burst_object_handlers[];
extern u32 St0e_held_burst_phases[];
extern u32 St0e_player_contact_states[];
extern u32 St0e_player_contact_phases[];
extern u32 St0e_model_effect_subtype_handlers[];
extern u32 St0e_eighth_scale_actor_handlers[];
extern u32 St0e_eighth_scale_actor_mode_handlers[];
extern u32 St0e_flagged_model_effect_states[];
extern s32 St0e_cardon_flag_tally_spawn_lists[];
extern s32 St0e_lake_flag_tally_spawn_lists[];
extern u32 St0e_rising_sprite_effect_states[];
extern u32 St0e_sparks_handlers[];
extern u32 St0e_vram_strip_scroll_handlers[];
extern u32 St0e_zone_prompt_handlers[];
extern u32 St0e_zone_prompt_phases[];
extern u8 St0e_prompt_zone_boxes[];
extern u8 St0e_prompt_zone_message_ids[];
extern u32 St0e_spinning_object_effect_slots[];
extern s8 Game_stage[];
void Cd_enqueue_2(s32, s32, s32);
void Fade_start_task(u32);
void Sound_request_mix_fade(u8);
void Game_advance_pending_chapter(void);
void Sce_flag_set(u32);
void Sce_flag_clear(u32 arg0);
void Scene_add_fade_step(s32);
s32 Math_heading_xz(s32 x0, s32 z0, s32 x1, s32 z1);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Shadow_queue_at_ground(void *, s32, s32, s32);
u32 *Effect_take_sprite_primitive(void);
void Pool_apply_flags(s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
s32 Math_distance_3s16_rec(u8 *, u8 *);
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_small_effect(void);
u8 *Pool_take_classE0_object(void);
u8 *Pool_take_classE0_object_at(s32 arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_defer_class40_free(u8 *);
void Pool_defer_class60_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
s32 Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
void Chase_init(u8 *, u8, u32);
s32 Chase_step_toward_player(void *, u8 *);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
s32 Stage_idx_swap_node(s32 slot, s32 key);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Stage_pickup_drop_first(void *, void *);
s32 Map_tile_in_stage_rect(s32 arg0, s16 *arg1);
s32 Record_height_probe(u8 *);
s32 Contact_move_actor(u8 *rec);
u16 Stage_trigger_test(u8 *);
void Hit_queue_test(u8 *, s32, s32, u32);
void Contact_clear_carry_links(s32);
s32 Moji_start_stage_message(s32, s32);
void Moji_work_stop_all(void);
void Stg_install_kind_handlers(void);
void Stg_clear_entry_word(void);
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *arg0);
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *arg0);
void Stg_area_start_transition_0_on_flag_7B0_3(StgRec *arg0);
void Stg_area_start_transition_0_on_flag_7B0_4(StgRec *arg0);
void Stg_area_start_transition_0_on_flag_7B0_5(StgRec *arg0);
void Stg_dispatch_f04(StgRec *arg0);
void St0e_finish_cutscene_and_advance_chapter(StgRec *rec);
void St0e_idle_linked_actor_cue_1(StgRec *rec);
void Stg_cue_cardon_actor_phase_5(StgRec *arg0);
void Stg_title_controller_run(ObjHdr *h);
void Stg_init_script_pair_cursor(s32 rec_addr, StgTabRec *tab, s32 index);
void Stg_step_model_row_sequence_pair(void *, void *);
void Stg_actor_slot_run(ObjHdr *h);
void Stg_interactive_object_setup(StgRec *rec);
void St0e_defer_record_3C0_free_1D00(StgRec *);
s32 Stg_interactive_object_available(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
s32 Stg_interactive_object_facing_test(StgRec *arg0);
void Stg_interactive_object_take_damage(StgRec *);
void *Stg_turn_offset_by_heading(void *, s32, s16, s16, s32);
s32 Stg_interactive_object_spawn_ahead(StgRec *arg0);
void St0e_run_cardon_scene_actor(ObjHdr *h);
void St0e_free_actor_drop_selection(StgRec *h, s32 arg1, s32 arg2);
void Stg_actor_variant_run(ObjHdr *h);
void Stg_actor_variant_release(StgRec *arg0);
void Stg_actor_reaction_turn_quarter(StgRec *);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_patrol_turn_back(StgRec *);
void Stg_actor_approach_give_up(StgRec *);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(StgRec *);
void St0e_dispatch_spawned_child_actor_state(ObjHdr *hdr);
void St0e_apply_child_hit_damage(StgRec *);
void St0e_update_move_contact_flags(StgRec *);
void St0e_add_actor_near_entry(StgRec *);
void St0e_start_child_move_substate_3(StgRec *arg0);
void St0e_step_child_rise_to_ceiling(StgRec *arg0);
void St0e_step_child_turn_countdown(StgRec *arg0);
void St0e_step_velocity_actor(StgRec *arg0);
void St0e_step_child_until_contact(u8 *);
void St0e_step_timed_substate(StgRec *arg0);
void St0e_step_turn_to_player_and_move(StgRec *arg0);
void St0e_test_child_move_end(StgRec *arg0);
void St0e_step_child_death_fall(StgRec *arg0);
void St0e_reset_move_state(StgRec *arg0);
void St0e_start_child_turn_countdown(StgRec *arg0);
void St0e_enter_rising_mode(StgRec *arg0);
void St0e_clamp_actor_below_ceiling(StgRec *arg0);
void St0e_clamp_actor_to_floor(StgRec *arg0);
void St0e_free_spawned_child_actor(StgRec *h);
void Stg_floater_mode_step(StgRec *arg0);
void St0e_defer_record_10C_free_5B40(StgRec *);
void Stg_floater_clear_flag_02(StgRec *arg0);
void St0e_dispatch_leaper(ObjHdr *arg0);
void Stg_leaper_frame_update(StgRec *);
void Stg_leaper_pick_action(StgRec *);
void Stg_start_hit_knockback(StgRec *);
void Stg_leaper_check_wall_and_ground(StgRec *);
void Stg_leaper_queue_hit_test(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_leaper_tilt_forward(StgRec *);
void Stg_leaper_walk_step(StgRec *arg0);
s32 Stg_leaper_check_blocked(StgRec *arg0);
void Stg_leaper_turn_back_start(StgRec *arg0);
void Stg_leaper_leap_start(StgRec *arg0);
void Stg_dispatch_zero_or_other_state_b(StgRec *arg0);
void Stg_leaper_turn_to_player(StgRec *arg0);
void Stg_leaper_approach_step(StgRec *);
void Stg_dispatch_zero_or_other_state_c(StgRec *arg0);
void Stg_leaper_leap_air(StgRec *arg0);
void Stg_leaper_leap_rebound_fall(StgRec *arg0);
void St0e_defer_record_10C_free_6E34(StgRec *arg0);
s32 Stg_hoverer_chase_step_nonzero(u8 *arg0);
s32 Stg_hoverer_chase_step_zero(u8 *arg0);
void St0e_defer_record_10C_free_764C(StgRec *arg0, s32 arg1);
void Stg_hoverer_run(ObjHdr *h);
void Stg_draw_cardon_stacked_billboards(StgRec *arg0);
void St0e_defer_record_3C0_free_7B94(StgRec *arg0);
void St0e_idle_object_kind_0(StgRec *unused);
void St0e_idle_object_kind_1(StgRec *unused);
void St0e_idle_object_kind_2(StgRec *unused);
void St0e_dispatch_cardon_hit_reaction_markers(StgRec *arg0);
void St0e_defer_record_3C0_free_8084(StgRec *arg0);
void St0e_idle_spinning_object_0(StgRec *arg0);
void Stg_reset_cardon_spinning_object(StgRec *arg0);
void St0e_step_and_build_rotation(StgRec *arg0);
void St0e_init_tilting_object(StgRec *arg0);
void St0e_dispatch_mode_saving_rotation(StgRec *arg0);
void St0e_wait_player_ahead_and_set_tile(StgRec *arg0);
void St0e_step_tilt_z_to_C00(StgRec *arg0);
void St0e_idle_tile_tilt_2(StgRec *arg0);
void St0e_defer_classE0_free_857C(StgRec *h);
void St0e_idle_object_kind_5(StgRec *unused);
void St0e_idle_object_kind_6(StgRec *unused);
void St0e_idle_object_kind_7(StgRec *unused);
void St0e_run_cardon_hit_reaction_markers(StgRec *arg0);
void St0e_dispatch_cardon_burst_actor(ObjHdr *arg0);
void St0e_apply_burst_actor_damage(StgRec *arg0);
void St0e_step_cardon_proximity_bursts(StgRec *arg0);
void St0e_spawn_child_at_pos(StgRec *src);
void Stg_spawn_cardon_scattered_bursts(StgRec *arg0);
void St0e_defer_record_10C_free_8C94(StgRec *arg0);
void St0e_defer_record_10C_free_9038(StgRec *arg0);
void St0e_dispatch_watch(ObjHdr *arg0);
void Stg_dispatch_held_burst_phase(StgRec *arg0);
void Stg_scene_flag_wait_and_shrink(StgRec *h);
void Stg_row_spawn_walk(StgRec *, s32);
void Stg_row_spawn_walk_all(StgRec *, u32);
void Stg_fx_spawn_radial_burst(s32, s32, s32, void *);
s32 St0e_test_pos_in_zone_box(void *, void *);
extern u16 D_800B55EA;
extern s32 D_800B55DC;
typedef struct {
    u8 val;
    u8 pad1;
    u16 h2;
    u16 h4;
    u16 pad6;
} Stg5A64Row;
PS1_LAYOUT(Stg5A64Row, 8);
extern Stg5A64Row St0e_sparks_subtype_parameters[];
extern u32 St0e_approach_states[];

#endif
