/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "nearobj.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ovl/st05obj.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "rec16.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "actorhelpers.h"
extern u16 Game_stage;
void Contact_clear_carry_links(s32 arg0);
void Stg_spawn_list_by_index(s32);
s32 Chase_step_toward_player(void *, u8 *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
void St05_spawn_timed_offset_effect(StgRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
extern s8 Game_work[];
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u32 St05_pool_20_handler_rows[], St05_pool_40_handler_rows[], St05_pool_60_handlers[], St05_effect_kind_handlers[], St05_pool_C0_handlers[], St05_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern u32 St05_entry_backdrop_lists[], St05_entry_spawn_lists[], St05_entry_scratchpad50_words[], St05_entry_environment_indices[];
extern u32 St05_entry_environment_records[], St05_environment_blocks[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 St05_entry_tile_swap_cells[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void Map_overlay_select_stage_row(s32);
void St05_apply_chapter_lock_rows(void);
s32 Map_cell_tile(s16 *);
void Stg_entry_setup(void);
void Title_step_linked_actor_modes(TitleCtl *controller);
s32 Sound_queue_command_at(s32 arg0, StgPos *arg1);
extern u32 St05_player_work_addr;
void Title_step_actor_shift_z_and_sound_111(TitleCtl *h);
void Title_open_message_05_and_release_actor(TitleCtl *h);
void St05_idle_title_message_cue_1(TitleCtl *arg0);
void Title_open_message_0E_and_cue_paprika(TitleCtl *h);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern s8 St05_title_glyph_pair_first;
extern s8 St05_title_glyph_pair_second;
void Title_open_message_08_and_apply_model_cues(TitleCtl *h);
void Stg_run_row_handler(StgHdlRec *arg0);
void St05_idle_shared_title_cue(TitleCtl *arg0);
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
void St05_spawn_tron_talk_point_and_paprika(void);
extern u8 D_800A395A;
extern u8 D_800A395B;
extern s32 St05_title_camera_commands[0x1D];
extern s32 St05_title_scene_cues[4];
extern s8 St05_loader_eye_offset_mode;
extern s8 St05_loader_bg_enabled;
extern u32 D_800BC7F0;
void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *arg0);
void St05_init_title_scene_script(StgRec *arg0);
void Stg_run_row_handler_b(StgHdlRec *arg0);
void Cd_enqueue_6(s32 arg0);
void Pool_free_below_entry_area(u8 *);
extern s16 Player_work_kind;
void Title_request_stream_55(TitleCtl *handler);
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);
void St05_set_stage_5_entry_request(s32);
void Title_cue_request_entry_3_actor_mode_0(TitleCtl *h);
extern s8 St05_loader_tile_0_channel_0;
extern s8 St05_loader_tile_0_channel_1;
extern s8 St05_loader_tile_0_channel_2;
extern s8 St05_loader_tile_1_channel_0;
extern s8 St05_loader_tile_1_channel_1;
extern s8 St05_loader_tile_1_channel_2;
void Title_cue_three_actors_state_2(TitleCtl *h);
void Title_cue_request_entry_3_actors_f08_2(TitleCtl *h);
void Title_cue_actor_mode_0_state_2(TitleCtl *h);
void Title_cue_actor_state_3(TitleCtl *h);
void Title_cue_actor_state_4(TitleCtl *h);
void Title_cue_request_entry_1_clear_actor_flag_02(TitleCtl *h);
extern u16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;
void St05_step_title_scene_channel_ramp(TitleCtl *arg0);
void Title_step_actor_mode_5_and_fade(TitleCtl *handler);
extern s8 D_800B5224[];
extern s16 St05_loader_player_y_step;
void Title_step_scene_player_arc(TitleCtl *h);
void Title_finish_scene_player_arc(TitleCtl *h);
void Title_cue_bump_actor_then_release_at_122(TitleCtl *h);
void Title_cue_clear_player_f168_f169(TitleCtl *arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;
void Memory_copy_blocks32(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 St05_loader_bg_tiles[];
extern u8 St05_loader_bg_modes[];
void St05_draw_title_loader_background_tile(void);
extern u32 St05_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void St05_idle_intro_cue_0(TitleCtl *arg0);
void St05_select_cursor_cue_scripts(s32);
void St05_step_cursor_cue_scripts(u8 *);
void St05_step_intro_cursor_cues(TitleCtl *h);
void St05_advance_intro_actor_mode(StgRec *rec);
void St05_finish_intro_cursor_cues(TitleCtl *h);
void Pool_release_small_effect(u8 *arg0);
extern u8 Pool_class80_records[];
extern u8 St05_intro_pool_release_spawn_record[0x14];
void St05_release_effect_pool_and_spawn_intro_actor(TitleCtl *arg0);
extern u8 St05_intro_cue_spawn_record[];
void St05_spawn_intro_actor_on_cue(TitleCtl *h);
void St05_idle_intro_cue_5(TitleCtl *arg0);
void St05_idle_intro_cue_6(TitleCtl *arg0);
typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global St05_cue_cursor_a_previous */
    s16 idx;        /* 0x04, also the global St05_cue_cursor_a_index */
    u16 cur2;        /* 0x06 */
    u16 prev2;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global St05_cue_cursor_a_table */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);
extern StgCursor St05_cue_cursors;
extern u16 St05_cue_cursor_a_previous;
extern s16 St05_cue_cursor_a_index;
extern u32 St05_cue_cursor_a_table;
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot St05_scene_slots[8];
extern u32 St05_scene_0C_0E_state_handlers[];
void Sce_flag_clear(u32 n);
/* The title screen's per-frame step: the handler of the controller's state St05_scene_0C_0E_state_handlers[c->state], then the code of every live slot of St05_scene_slots (called with the
 * slot), then Sce_flag_clear on the four flags 0x619..0x61C. */
void St05_run_scene_0E_with_slots(TitleCtl *c);
extern u8 D_800A395C;
extern s8 D_800C1B11;
extern u32 St05_title_continue_callback[], St05_title_continue_camera_script[];
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Scene_reset_script_counters(void);
void Sound_queue_command(u16, s32, s32);
void Scene_advance_script_record(void);
s32 Scene_check_skip_request(void);
void Player_clear_request(void);
void Cd_enqueue_2(s32, s32, s32);
void Sound_key_off_voices_15_to_23(void);
void Stg_run_queued_obj_handlers(void);
void Stg_scene_slot_start(s32, s32);
void Stg_scene_slot_stop(s32);
void Stg_scene_slots_reset(void);
void Stg_step_title_continue(TitleCtl *c);
void St05_run_scene_0C_with_slots(TitleCtl *c);
void Stg_step_camera_and_scene_scripts(TitleCtl *arg0);
s32 Pool_class_of_id(u32 arg0);
extern u32 St05_pending_slot_mask;
extern u32 St05_spawned_slot_actors[];
extern u32 St05_scene_slot_handlers[];
void func_80106514(void);
void func_8010651C(void);
void Stg_run_row_handler_c(StgHdlRec *arg0);
void Fade_start_task(u32);
extern u32 D_80098A58;
void St05_scene_cue_message_78_then_fade(TitleCtl *h);
void St05_scene_cue_message_79_and_actor_anim_8(TitleCtl *h);
void St05_advance_scene_cue_after_message_frame_B6(TitleCtl *h);
void func_8010689C(void);
void Pool_apply_flags(s32 a, s32 b);
extern s32 St05_message_78_scene_cues;
void St05_init_scene_cue_script(StgRec *arg0);
void Stg_run_row_handler_d(StgHdlRec *arg0);
extern s32 St05_area_lock_ids;
extern StgEnt8 St05_area_lock_flag_rows[];
extern s32 D_800989FC;
extern s8 D_800C1B62[];
void Stg_bind_window_node_to_tile(void);
extern u32 St05_area_scene_handlers[], St05_area_handler_rows[];
extern TitleCtl D_800989F8;
/* Run the handler the current entry D_800C1B61 selects on the title controller: from the stage's own table while the scene
 * flag 0x1FF is clear (a stage byte of 0xB sets the flag instead), then from the table the stage byte D_800C1B62 selects
 * once the flag is set. */
void Stg_run_area_scene_handler(void);
extern s32 St05_area_lock_flag_rows_active, St05_area_lock_flag_rows_clear;
extern s16 St05_area_tile_swap_cell[];
void St05_spawn_uptown_kind_32_pair(void);
/* A title controller handler, a state machine on c->state: 0 starts the scene (flag 0x59 set: straight to 5, flag 9 set: to 3), 1 and 2 wait for the
 * flags 0x611 and 0x620, 3 applies a flag row, 4 waits for 0x660, 5 ends it (state 0xFF). The original has no jump table (cc1 makes
 * one for a six-way switch), only the balanced compare tree 3, 1, <2, 0, 5, <5, so the dispatch is written out with gotos. */
void Stg_step_uptown_attack(TitleCtl *c);
void St05_spawn_area_list_07(TitleCtl *arg0);
s32 Map_cell_tile_attr(s16 *point);
s32 St05_test_flag_200_and_arm_object(void);
extern s16 St05_area_list_probe_point[4]; /* a map point: x, y, z and a pad halfword */
void St05_spawn_area_list_08_once(TitleCtl *h);
void St05_spawn_area_lists_07_18(TitleCtl *h);
void St05_spawn_actor_list_0B_0854_2(TitleCtl *arg0);
void St05_spawn_actor_list_0B_0868_2(TitleCtl *arg0);
void St05_idle_area_entry_0868_4(TitleCtl *arg0);
void St05_spawn_actor_list_0C_087C_2(TitleCtl *arg0);
void St05_spawn_area_lists_0C_19(TitleCtl *arg0);
void St05_spawn_area_lists_0E_19(TitleCtl *arg0);
void St05_spawn_actor_list_0E_08B8_2(TitleCtl *arg0);
void St05_spawn_actor_list_0F_08CC_0(TitleCtl *h);
void St05_spawn_actor_list_10_08CC_2(TitleCtl *arg0);
void St05_spawn_actor_list_1A_08CC_4(TitleCtl *arg0);
void St05_spawn_actor_list_11_08E0_0(TitleCtl *h);
void St05_spawn_actor_list_12_08E0_2(TitleCtl *arg0);
void St05_spawn_actor_list_1A_08E0_4(TitleCtl *arg0);
void St05_spawn_actor_list_13_08F4_0(TitleCtl *h);
void St05_spawn_actor_list_14_08F4_2(TitleCtl *arg0);
void St05_spawn_actor_list_1B_08F4_4(TitleCtl *arg0);
void St05_spawn_actor_list_15_0908_0(TitleCtl *h);
s32 St05_reset_title_scenario_set_flag_1FF(TitleCtl *c);
/* Creates two objects of the pool Pool_take_class20_actor hands out: byte +0 = 1, +2 = 0x32, +3 and +4 = 0, +0xC = the index 0 or 1.
 * A full pool skips the object. */
u8 *Pool_take_classE0_object(void);
void Stg_roamer_clear_flag_02(StgRec *arg0);
extern u32 St05_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *h);
void Stg_actor_shadow_release(StgRec *h);
extern u32 St05_scene_cue_actor_handlers[];
void St05_scene_cue_actor_run(ObjHdr *arg0);
extern u8 D_800C4C4F;
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void St05_step_actor_cue_scene_3_then_free(StgRec *arg0);
extern u32 St05_offset_actor_handlers[];
void St05_dispatch_offset_actor(ObjHdr *arg0);
extern u32 St05_offset_actor_mode_handlers[];
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
void St05_offset_actor_frame_update(StgRec *arg0);
void St05_defer_record_3C0_free_BE44(StgRec *arg0);
void St05_step_offset_actor_animation_21(StgRec *arg0);
extern u32 St05_hopper_b_handlers[];
void Stg_run_state_clear_f35C_b(ObjHdr *h);
extern u32 D_80098844;
extern u8 St05_hopper_b_collision_bounds[];
void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
void St05_init_variant_actor(StgRec *arg0);
void St05_defer_record_3C0_free_C644(StgRec *h);
void St05_steer_with_ground_limit(StgRec *arg0);
extern u32 St05_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St05_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St05_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St05_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St05_near_mode1_delay_rows[][16];
extern u8 St05_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St05_near_mode1_turn_delays[];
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
extern u32 St05_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St05_near_mode2_delays[][16];
extern u8 St05_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St05_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St05_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St05_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St05_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St05_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St05_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St05_near_walk_speeds[];
extern u32 St05_mode_object_handlers[];
void St05_dispatch_mode_object(ObjHdr *arg0);
extern u32 St05_mode_object_mode_handlers[];
void Pool_defer_class20_free(u8 *);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);
void Hit_queue_test(u8 *, s32, s32, u32);
void St05_update_mode_object(StgRec *arg0);
void St05_defer_record_3C0_free_00BC(StgRec *arg0);
void Stg_advance_from_state_0_clear_fAC(StgRec *arg0);
void St05_step_raid_actor_animation_13(StgRec *arg0);
extern u32 St05_objcall_counter_object_handlers[];
s32 Record_height_probe(u8 *);
typedef struct {
    u16 speed_tick;
    s32 vertical_speed;
    u16 ramp;
    u16 ramp_step;
    u16 ramp_ticks;
} StgCnt;
PS1_LAYOUT(StgCnt, 0x10);
typedef void StgFnS(StgRec *, StgRec *, StgCnt *);
void St05_init_scene_actor_vertical_motion(StgRec *arg0, StgRec *arg1, StgCnt *arg2);
void St05_step_vertical_accelerate(StgRec *arg0, StgRec *arg1, StgCnt *arg2);
void St05_step_scene_actor_vertical_coast(StgRec *arg0, StgRec *arg1, StgCnt *arg2);
void St05_init_mode_actor_anim_9(StgRec *arg0);
void St05_step_actor_walk_hold_turn(StgRec *arg0);
void St05_defer_class40_free_0B78(StgRec *arg0);
extern u32 St05_actor_slot_handlers[];
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_slot_run(ObjHdr *h);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St05_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void St05_free_actor_and_companion(StgRec *arg0);
extern u32 St05_paired_actor_mode_handlers[];
void Stg_step_paired_actor_state_a(StgRec *arg0);
void Stg_step_paired_actor_state_b(StgRec *arg0);
void St05_step_paired_actor_wait_60_frames(StgRec *arg0);
extern u32 St05_paired_mode1_steps[];
void St05_set_state_and_dispatch_f03(StgRec *arg0);
extern u32 St05_paired_mode2_steps[];
void St05_set_state_and_dispatch_f03_b(StgRec *arg0);
extern u16 St05_route_walk_speeds[];
void St05_step_actor_brake_forward(StgRec *arg0);
void St05_step_actor_brake_reverse(StgRec *arg0);
void St05_step_actor_halt_then_wait_companion(StgRec *r);
extern u32 St05_leash_obj_handlers[];
typedef void StgFnW(StgRec *, u32);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
extern u32 St05_support_choice_actor_handlers[];
void St05_dispatch_support_choice_actor(ObjHdr *arg0);
extern u32 St05_support_choice_actor_mode_handlers[];
void St05_update_support_choice_actor(StgRec *arg0);
void St05_defer_record_3C0_free_6CD0(StgRec *arg0);
void Stg_advance_from_state_0_clear_fAC_b(StgRec *arg0);
extern u32 St05_talk_npc_kind_handlers[];
extern s32 St05_talk_npc_ground_reach_box[3];
void St05_init_talk_npc_on_ground(StgRec *arg0);
s32 St05_select_talk_message(void);
extern u32 St05_offset_actor_b_handlers[];
void St05_dispatch_offset_actor_b(ObjHdr *arg0);
extern u32 St05_offset_actor_b_mode_handlers[];
void St05_offset_actor_frame_update_b(StgRec *arg0);
void St05_defer_record_3C0_free_75C8(StgRec *arg0);
void Stg_advance_from_state_0_clear_fAC_c(StgRec *arg0);
void St05_step_paprika_text_cue(StgRec *arg0);
void St05_step_paprika_scene_flag(StgRec *arg0);
extern u8 D_800B526D;
extern u8 D_800C4C48[];
extern u8 Scene_mode;
extern s32 St05_paprika_pose_ticks[];
void St05_finish_paprika_scene(StgRec *arg0);
extern u32 St05_paprika_scene_mode_handlers[];
void St05_run_paprika_scene(StgRec *arg0);
void St05_step_actor_turn_and_advance_z(StgRec *arg0);
void St05_step_paprika_turning_trail(StgRec *arg0);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void St05_play_paprika_animation_11(StgRec *arg0);
extern u32 St05_phase_object_handlers[];
s32 Contact_move_actor(u8 *);
typedef void St05ObjFn(u8 *, u8 *);
/* The per-step driver of a stage object (PS1-layout: the record's offsets in the code, its sub-block at +0x328). Saves the animation index +0xAC
 * to +0xAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour +0x15E to 0x4210 and the random word +0x32A, and runs
 * the kind handler St05_phase_object_handlers[+8] on the record and the sub-block. Then it steps the animation: with sub-block flag 0x200 or index 1 it
 * restarts it (Actor_anim_select_yaw_pose when the index changed, else Actor_anim_tick_b); otherwise it continues it (Actor_anim_select_no_yaw_pose or Actor_anim_step_pose), puts the
 * halfword +0x54 (or +0x58 when that is zero) into the scratchpad halfwords 0x128/0x12C and runs Actor_pose_build_yaw. It stores the collision flags
 * Contact_move_actor returns in the sub-block (+0x18), sets +0x1C when the height Record_height_probe finds equals +0x16 and none of 0x1000 is set, and
 * starts the effect Nearobj_append_single on +0x180. FUNCTIONAL: 14 lines differ from the target (the argument set-up of the last call is scheduled
 * differently, a register for the 9th argument; hand score 611, permuter 390 on its own context, 15 minutes). Equivalence test:
 * src/pc/functest/st05_St05_step_phase_object_frame.c. */
void St05_step_phase_object_frame(ObjHdr *h);
extern u8 St05_attack_actor_collision_bounds[];
/* The stage object record the kind handlers of St05_step_phase_object_frame work on, the fields St05_init_kind0_stage_object sets (PS1-layout, offsets in the comments) and its
 * sub-block at +0x328; St05_kind0_object_starts is a table of 8-byte start entries (x, y, z, f56). */
#include "stgpos.h"
#include "ovl/stganim.h"
typedef struct {
    u8 f00;        /* 0x00 */
    u8 pad01;
    u8 kind;        /* 0x02 */
    u8 pad03[0x5];
    u8 f08;        /* 0x08 */
    u8 f09;        /* 0x09 */
    u8 state;        /* 0x0A */
    u8 pad0B;
    s8 start_index;        /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;    /* 0x14 */
    s32 x32;       /* 0x1C */
    s32 y32;       /* 0x20 */
    s32 z32;       /* 0x24 */
    u8 pad28[0x2C];
    s16 rot_x;       /* 0x54 */
    u16 f56;       /* 0x56 */
    s16 rot_z;       /* 0x58 */
    u8 pad5A[0xA];
    s32 f64;       /* 0x64 */
    u8 pad68[0x6];
    s16 life;       /* 0x6E */
    u8 pad70[0x8];
    u32 collision_bounds;       /* 0x78 */
    u8 pad7C[0x30];
    u8 anim_id;        /* 0xAC */
    u8 prev_anim_id;        /* 0xAD */
    u8 padAE[0x2];
    s16 life_max;       /* 0xB0 */
    s16 life_prev;       /* 0xB2 */
    u8 padB4[0xA4];
    u32 scale_xy;      /* 0x158 */
    s32 f15C;      /* 0x15C; its upper half is f15E ((s16 *)&f15C)[1], stored after it */
} St05Obj;
STATIC_ASSERT(sizeof(St05Obj) == 0x160, st05obj_size);
typedef struct {
    s16 flags;       /* 0x00 */
    u8 pad02[0x2];
    s16 f04;       /* 0x04 */
    s16 f06;       /* 0x06 */
    s16 f08;       /* 0x08 */
    u8 pad0A[0x2];
    s16 f0C;       /* 0x0C */
    u8 pad0E[0x2];
    s16 f10;       /* 0x10 */
    s16 f12;       /* 0x12 */
    s16 f14;       /* 0x14 */
    u8 pad16[0x2];
    s32 f18;       /* 0x18 */
    s32 on_ground;       /* 0x1C */
    s32 near_handle;       /* 0x20 */
    s32 f24;       /* 0x24 */
} St05Sub;
typedef struct {
    u16 x, y, z, heading;
} St05Start;
STATIC_ASSERT(sizeof(St05Start) == 8, st05start_size);
STATIC_ASSERT(sizeof(St05Sub) == 0x28, st05sub_size);
extern St05Start St05_kind0_object_starts[];
/* Kind handler 0 of the stage object's step driver St05_step_phase_object_frame (St05_phase_object_handlers[0]), the set-up run: o is the object record, s its sub-block at +0x328. It sets the
 * sub-block's counters, calls Chase_init on +0x28 and the bank wrapper Table_lookup_entry_stage, and fills the record's position (+0x14, from the start entry
 * St05_kind0_object_starts[+0xC], 8 bytes each), its 16.16 copies (+0x1C..+0x24), the colour and the height-derived +0x6E/+0xB0/+0xB2 (the record at +0x2's byte +8, times 16).
 * FUNCTIONAL: 41 lines differ from the target (the loads of the start entry are scheduled earlier; permuter 10 minutes, best 1695 on its own context). Equivalence
 * test: src/pc/functest/st05_St05_init_kind0_stage_object.c. */
void St05_init_kind0_stage_object(u8 *rec, u8 *sub);
extern u32 St05_phase_object_mode_handlers[];
/* The records St05_apply_hit_damage works on (PS1-layout, offsets in the comments): the object (position +0x14, the hit points +0x6E, their previous value +0xB2, the colour +0x15E) and its
 * sub-block (flag halfword +0, the damage word +0x20: the low 24 bits are the amount, 0x18000000 the kinds that hurt). */
typedef struct {
    u8 pad00[0x14];
    StgPos pos;   /* 0x14 */
    u8 pad1C[0x6E - 0x1C];
    u16 life;      /* 0x6E */
    u8 pad70[0xB2 - 0x70];
    u16 life_prev;      /* 0xB2 */
    u8 padB4[0x15E - 0xB4];
    u16 colour;     /* 0x15E */
} St05Hit;
PS1_LAYOUT(St05Hit, 0x160);
typedef struct {
    u16 flags;    /* 0x00 */
    u8 pad02[0x1E];
    u32 damage;      /* 0x20 */
} St05HitSub;
PS1_LAYOUT(St05HitSub, 0x24);
void St05_step_turn_angle_ramp(u8 *, u16 *);
typedef void St05PhaseFn(u8 *, u16 *);
/* A stage object's per-frame handler (PS1-layout: rec byte +9 is the phase, +0xAC the animation index, +0xA7 a signed counter; s the flag halfword of the sub-block, bit 1 = set
 * up the object, 2 = restart, 4 = key 1, 0x200 = hold, 0x400 = key 2, 1 = phase change). Runs the helpers, steps the animation index (0 -> 1 or 2 on the keys, 1 -> 0, 1 or 2 when
 * +0xA7 is -1, 2 -> 3 then), runs the phase handler St05_phase_object_mode_handlers[+9], and on the phase-change bit moves the phase on (0 and 2: 3 on hold else 1; 1: 3 on hold else 2; 3: the
 * counter +8 = 2 and phase 0; else only +0xA = 0) and clears the bit. */
void St05_step_phase_object_modes(u8 *rec, u8 *sub);
s32 Sound_queue_command_at(s32, StgPos *);
/* Applies the damage word of the sub-block to the object: with a nonzero amount (low 24 bits of +0x20) and a hurting kind (0x18000000) the hit points +0x6E go down by the
 * amount (the old value to +0xB2; at or below zero the flags get bit 9 and bit 0 set, bits 1, 5, 6 and 7 cleared), the effect 0xA0 starts at the position and the colour +0x15E
 * becomes 0x7FFF; a nonzero amount of another kind starts the effect 0xA3; either way flag bit 2 is set. With a zero amount flag bit 2 is cleared. */
void St05_apply_hit_damage(St05Hit *o, St05HitSub *s);
/* A stage object's timer and turn test (PS1-layout: s the flag halfword of the sub-block, +6 a signed counter; bit 0x10 = counting down, 8 = waiting for the turn): while bit 0x10 is
 * set the counter runs down by one per frame and the rest waits; at zero the bit is cleared. With bit 8 set, St05_is_outside_walk_bounds is asked about the position (x +0x14, z +0x18) and the
 * facing ((angle +0x56 + 0x200) & 0xFFF in quarters), and a non-zero answer clears the bit. */
void St05_tick_timer_and_test_walk_bounds(u8 *rec, u16 *s);
/* Is the point (x, z) outside the box the object may walk in when it faces the quarter d (0..3, from St05_tick_timer_and_test_walk_bounds)? Returns 1 outside, 0 inside (and for any other d). The
 * plane is cut at x = 0x200 and z = 0x1000 into three regions with their own limits (x -0x848 / 0x200..0x1A00, z 0x1000..0x20B4 / below -0x200); the quarters pick which limits
 * count. Matching: a switch per region, `if (a || b) return 1; break;` per case and one `return 0` at the end. */
s32 St05_is_outside_walk_bounds(s16 x, s16 z, u32 d);
void Stg_spawn_effect_pair_below(StgRec *, u16 *);
/* A stage object's turn (PS1-layout: s the flag halfword of the sub-block, +8 a halfword counter; bit 0x80 = turning, 0x100 = turned, 0x800 = effect started; rec +0xAC the
 * animation index, f54 the turn angle, f80 a 16.16 height): the animation index 1 clears bit 0x80; while it is set the angle runs up by 0x20 to 0x200 (then bit 0x100) and the
 * counter +8 counts, Stg_spawn_effect_pair_below every fourth step; when not, +8 and bit 0x100 are cleared and the angle runs down by 0x20 to 0. A height up to 0x8FFFF starts the effect 0x150
 * once (bit 0x800); above 0x240000 the bit is cleared. */
extern s16 St05_sway_lean_angles[36];
/* A stage object's sway (PS1-layout: s the flag halfword of the sub-block, +2 a halfword whose bits 4..5 are the rest frame, +0xC a signed frame counter, -1 = settling; rec f56
 * the yaw, f58 the lean): bit 0x40 / 0x20 turns the yaw by +0x20 / -0x20 (mod 0x1000) and leans it down to -0x80 / up to 0x80 in steps of 8, counter = -1; otherwise, counter -1: the
 * lean settles to 0 by 8, then the counter is the rest frame; else the lean follows the table St05_sway_lean_angles[counter % 36] and the counter runs up (mod 0x8000). */
void St05_turn_tilt_or_sway(u8 *rec, u16 *s);
s32 Map_probe_floor(u8 *, s32 *, s32, u32);
/* A stage object's bob toward the floor (PS1-layout: s the flag halfword of the sub-block, +0x12 / +0x14 the speeds down / up): Offset_rotate_y turns the offset (0, 0x300 with bits 0x60,
 * else 0x1800) by the yaw f56 (+0x80 with bits 0x60) into a vector, which is added to the 16.16 position (x +0x1C, z +0x24) and rounded to the halfword point `pos`; the height probe
 * Map_probe_floor (the vector St05_attack_actor_collision_bounds) then picks the limit -0x340 (floor at or above -0x27F) or -0x4C0, and the height pos.y (+0x16) moves toward it: down by the speed +0x12
 * (which grows by 8 up to 0x18 while moving, +0x14 reset to 8) or up by +0x14 (likewise), never past the limit; at the limit both speeds are 8. +0x20 = height << 16. The offset
 * function takes `s32` arguments (the asm passes yaw + 0x80 without narrowing it; Offset_rotate_y narrows the angle and offsets to halfwords itself); the probe's last argument is the all-ones mask 0xFFFF. */
#define SW ((StgRec *)rec)
void St05_ease_height_to_selected_level(u8 *rec, u16 *s);
#undef SW
extern s16 D_800BBCF8[];
/* A stage object's phase-0 handler (PS1-layout: s the flag halfword of the sub-block, +4 a halfword step counter): while the flag 0x610 is clear the height pos.y (+0x16) follows the
 * sine table D_800BBCF8 (a 2-byte stride, the counter's low six bits) times 3 / 0x200 below -0x400 and the counter runs up; when it is set the height is -0x400, the counter 0 and
 * the sub-block's bit 0 is set. +0x20 = height << 16. */
void Stg_obj_phase0_step(u8 *rec, u16 *s);
void St05_defer_record_3C0_free_A7C8(u8 *arg0, u8 *sub);
void St05_defer_class40_free_B094(StgRec *arg0);
void St05_idle_downtown_attack_2(StgRec *arg0);
void St05_idle_downtown_attack_4(StgRec *arg0);
void Stg_spawn_downtown_actor_shot(StgRec *);
s32 St05_turn_by_direction_test(StgRec *, s32, s32);
void Stg_step_downtown_burst_fire(StgRec *arg0);
void St05_step_ground_wave(StgRec *);
void St05_step_ground_wave_states(StgRec *arg0);
extern u32 St05_kind9_scene_actor_handlers[];
void St05_update_kind9_scene_actor(ObjHdr *h);
void St05_start_animation_2_once(StgRec *arg0);
void St05_step_animation_block_cue(StgRec *arg0);
extern u32 St05_animation_block_actor_mode_handlers[];
void St05_update_animation_block_actor(StgRec *arg0);
void St05_defer_class40_free_EBFC(StgRec *arg0);
void St05_step_halfword_table_pair(StgRec *, StgTabRec *);
typedef void StgFnT(StgRec *, StgTabRec *);
extern u32 St05_scene_actor_mode_handlers[];
void St05_spawn_effect_at_fixed_y(StgRec *);
void St05_spawn_eight_effects_above(StgRec *);
extern u8 St05_scene_actor_anim_ids[];
void St05_tab_obj_run_tables_0_and_1(StgRec *arg0, void *arg1);
void St05_step_timed_cue_animation(StgRec *arg0, void *arg1);
void St05_step_scene_actor_exit_animation(StgRec *arg0, void *arg1);
extern u32 St05_halfword_table_pair_first[];
extern u32 St05_halfword_table_pair_second[];
void St05_init_halfword_table_pair(u8 *arg0, s32 arg1);
extern u8 St05_burst_offsets_x[];
extern u8 St05_burst_offsets_z[];
void St05_spawn_eight_effects(StgRec *arg0);
extern u8 St05_burst_above_offsets_x[];
extern u8 St05_burst_above_offsets_y[];
extern u8 St05_burst_above_offsets_z[];
extern u32 St05_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St05_track_actor_handlers[];
void Stg_dispatch_track_actor_state(ObjHdr *arg0);
void St05_defer_record_10C_free_0E74(StgRec *arg0);
void Stg_idle_track_actor_3(StgRec *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St05_floater_mode_handlers[];
void Stg_floater_clear_flag_02(StgRec *arg0);
extern u32 St05_route_and_facing_actor_kinds[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void St05_defer_record_10C_free_354C(StgRec *arg0);
void St05_defer_record_10C_free_4474(StgRec *arg0);
s32 Stg_hoverer_chase_step_nonzero(u8 *arg0);
s32 Stg_hoverer_chase_step_zero(u8 *arg0);
s32 Math_heading_xz(s32, s32, s32, s32);
extern u32 St05_hoverer_mode_handlers[];
void Stg_hoverer_step(StgRec *arg0);
void St05_defer_record_10C_free_4C8C(StgRec *arg0);
void St05_build_scaled_rotation_matrix(u8 *arg0, s16 arg1);
void St05_init_actor_at_floor(StgRec *arg0);
void St05_step_slot_actor_tumble(StgRec *arg0);
extern u32 St05_slot_actor_launch_mode_handlers[];
void St05_dispatch_slot_actor_launch_phase(StgRec *arg0);
void St05_defer_record_10C_free_5390(StgRec *arg0);
extern u32 St05_slot_actor_handlers[];
void St05_dispatch_slot_actor_state(StgRec *arg0);
void Stg_advance_record_state(StgRec *arg0);
extern u32 St05_player_following_actor_handlers[];
void St05_dispatch_player_following_actor(StgRec *arg0);
extern u32 St05_f0C_handlers_a[];
void St05_dispatch_f0C_handler_a(ObjHdr *h);
extern u32 St05_hit_spin_actor_handlers[];
typedef void StgFnA(StgRec *, u32);
extern u16 St05_placed_model_x_positions[];
extern u16 St05_placed_model_y_positions[];
extern u16 St05_placed_model_z_positions[];
void St05_init_placed_model_actor(StgRec *arg0);
void St05_clear_carry_links_and_free(StgRec *);
void St05_idle_placed_hit_spin_actor_2(StgRec *);
void St05_set_mode_waypoint_approach(StgRec *arg0);
extern u8 St05_waypoint_x_coords[];
extern u8 St05_waypoint_z_coords[];
extern u8 St05_waypoint_route_entries[];
void St05_step_actor_turn_to_next_waypoint(StgRec *arg0);
extern u32 St05_hit_spin_sub_handlers[];
void Stg_dispatch_f0B_handler(StgRec *arg0);
extern u32 St05_f0C_handlers_b[];
void St05_dispatch_f0C_handler_b(StgRec *arg0);
void St05_idle_hit_spin_0(StgRec *arg0);
void St05_step_hit_spin_slowdown(StgRec *arg0);
void St05_wait_hit_and_set_spin_speed(StgRec *arg0);
void Camera_reset_to_player(void);
void St05_wait_burst_effect_free(StgRec *arg0);
void Actor_work_clear(u8 *arg0);
void St05_finish_hit_spin_and_reset_player(StgRec *arg0);
void Hit_queue_target(u8 *rec);
extern u32 St05_aimed_shot_handlers[];
void Stg_dispatch_and_queue_contact(ObjHdr *h);
extern u32 St05_block_pair_handlers[];
void Stg_dispatch_block_pair_cycle(ObjHdr *arg0);
void Stg_idle_block_pair_2(StgRec *arg0);
void Stg_idle_block_pair_3(StgRec *arg0);
extern u32 St05_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *h);
/* The record Stg_tile_cube_init sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (Model_table_entry on the model at +0x14) that receives eight words of (u, v) pairs (the UV rows, not colours) picked by the byte at +3. */
typedef struct {
    u8 flag;
    u8 pad01[2];
    u8 variant;
    u8 pad04[4];
    u8 mode;
    u8 pad09[3];
    s8 yaw_quarters;
    u8 pad0D[7];
    u32 model;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 uv_rows;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
u8 *Model_table_entry(u32, u32);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the byte at +0xC, the colour 0x808080 at +0x40, and
 * (after the counter at +8 goes up by one) the table entry of the model at +0x14, whose words are filled with the colour pattern of kind +3 (0..3). */
void Stg_tile_cube_init(StgRec *arg0);
void Stg_tile_cube_wait_event_set(StgRec *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St05_hit_kind_7_model_handlers[];
void St05_dispatch_hit_kind_7_model(ObjHdr *arg0);
void St05_step_queue_hit_kind_7(StgRec *arg0);
extern u32 St05_scaled_model_handlers[];
void St05_dispatch_scaled_model_on_signal(ObjHdr *arg0);
extern u8 St05_model_scale_vector[];
extern u16 St05_model_rotation_x;
void St05_step_timed_x_tilt(StgRec *arg0);
void St05_defer_classE0_free_7C28(StgRec *arg0);
/* The effect record Stg_step_and_queue_near_entry starts (PS1-layout, offsets in the comments): byte +1 is the effect's owner id, +8 the kind, +0x38 a position, +0x48 the word
 * Nearobj_append_single writes its handle into. */
typedef struct {
    u8 pad0;
    u8 owner_id;       /* 0x01 */
    u8 pad02[6];
    u8 f08;       /* 0x08 */
    u8 pad09[0x2F];
    StgPos position;   /* 0x38 */
    u32 f40;      /* 0x40 */
    u8 pad44[4];
    u32 near_handle;      /* 0x48 */
} St05Fx;
PS1_LAYOUT(St05Fx, 0x4C);
extern u32 St05_event_object_handlers[];
/* Runs the kind handler St05_event_object_handlers[+8] after Hit_queue_test(rec, 7, 0, 0), then starts the effect Nearobj_append_single at the record's +0x38 position lowered by
 * 0x50 (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void Stg_step_and_queue_near_entry(ObjHdr *h);
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 f09;
    u8 state;
    u8 pad0B;
    u8 f0C;
    s8 f0D;
    u8 pad0E;
    s8 f0F;
    u32 reach_box;      /* 0x10, the PS1 address of St05_event_object_reach_box / St05_award_a_reach_box */
    u8 pad14[4];
    u32 m[8];     /* 0x18 */
    u8 pad38[6];
    s16 spawn_flag;      /* 0x3E */
    u32 colour;      /* 0x40 */
    s32 f44;      /* 0x44 */
    u32 f48;      /* 0x48 */
    u32 near_slots;      /* 0x4C */
} St05Orb;
PS1_LAYOUT(St05Orb, 0x50);
extern u8 St05_event_object_reach_box[];
/* The two set-ups view their StgRec parameter as the orb record through a macro, not a local (a pointer local is the other spelling). */
#define ORB ((St05Orb *)arg0)
/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the low two bits of +3, the colour 0x808080 at +0x40, the
 * table at +0x10 and the counter +8 up by one; on stage 0x105 the flags 0x681.. of the owner in +0xD decide: the first calls Pool_defer_classE0_free, the second turns bit 1 of +0xC on and
 * moves +3 on by 4, the third sets bit 0 of +0xC. */
void Stg_event_object_init(StgRec *arg0);
u8 Stg_player_in_reach(StgRec *, StgRec *);
s32 Stg_selected_react(StgRec *);
#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
/* A stage object's hit test: when Stg_player_in_reach reports the player (Player_work) in reach, Stg_selected_react may advance the state (+8); then the word at +0x48 with bit 29 set
 * sets the mode +9 = 3 and +0xA = 0 and advances +8, and with bit 31 set (a negative word) the mode +9 = 3, +0xA = 0x1E, bit 3 of +0xC and advances +8. */
void Stg_event_object_wait_trigger(StgRec *arg0);
extern u32 St05_event_object_mode_handlers[];
void Stg_event_object_run(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 St05_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
extern u8 St05_award_a_reach_box[];
/* Sets up the record like Stg_event_object_init (bits 1 and 2 of the first byte, the bank wrapper on +3, the identity matrix turned about Y by +0xF, the colour 0x808080, the table at
 * +0x10, the counter +8 up by one), but first, when +3 is zero, moves the halfword +0x3E into the word +0x44 and clears it. */
void Stg_award_a_init(StgRec *arg0);
#undef ORB
extern u32 St05_award_a_subtype_handlers[];
/* The twin of Stg_step_and_queue_near_entry for the stage object whose kind is the byte +3: runs the handler St05_award_a_subtype_handlers[+3], then, unless the kind is 2, Hit_queue_test(rec, 7, 0, 0) and starts the effect
 * Nearobj_append_single at the record's +0x38 position lowered by 0x2D (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void Stg_award_a_update(StgRec *arg0);
void Stg_award_a_end(StgRec *arg0);
extern u32 St05_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
s32 Stg_award_a_ready(StgRec *);
void Stg_award_a_part_spawn(StgRec *);
/* A stage object's state 0 of its kind-8 table: the player's grab target (D_800B5334) being this object sets mode 1 and clears +0xA; otherwise the word at +0x48 with bit 29
 * set picks mode 2 when Stg_award_a_ready says so, else Stg_award_a_part_spawn and the effect 0x13D at the position (+0x38); a negative word sets mode 0 and advances +8. */
void Stg_award_a_wait(StgRec *arg0);
void Stg_award_b_end(StgRec *arg0);
extern u32 St05_route_group_handlers[];
void Stg_stage_slots_run(ObjHdr *arg0);
void Stg_idle_route_group_3(StgRec *arg0);
extern u32 St05_hold_marker_handlers[];
void Stg_run_state_clear_f48(ObjHdr *h);
void St05_step_actor_flag_670_wait(StgRec *arg0);
extern u32 St05_tossed_interaction_object_handlers[];
void St05_dispatch_tossed_interaction_object(ObjHdr *arg0);
void St05_wait_object_interaction_target(StgRec *arg0);
void St05_scale_model_matrix_0x200(StgRec *arg0);
void St05_set_trial_player_start_pose(StgRec *arg0);
void St05_end_message_step(StgRec *arg0);
void Sound_request_mix_fade(u8);
void St05_free_pool_kinds_0E_18_19_21(void);
extern u8 D_80098788;
extern s16 Fade_timer;
extern s16 D_800AD146;
void St05_step_timed_trial_opening(StgRec *arg0);
void Cd_enqueue_4_id(u32);
void St05_spawn_kind_1F_rows(StgRec *);
extern u8 St05_trial_setup_messages[];
extern u8 St05_trial_setup_choice_entries[];
/* A 0x30-byte record of the table D_800C1BA0, indexed by the entry index f0F; only its first word (a count that stops at 3) is used here. */
typedef struct {
    u32 count;
    u8 f04[0x2C];
} StgCountRec;
PS1_LAYOUT(StgCountRec, 0x30);
extern StgCountRec D_800C1BA0[];

/* The st05 timed-trial kind (St05_step_timed_trial_setup, St05_step_timed_trial; table row f0E, entry index f0F): its word at +0x48 is a 32-bit timer, cleared
 * as one word in state 3, counted up each frame while f0D is 0 (otherwise f0D itself counts down) and compared unsigned with
 * St05_timed_trial_courses[f0F].limit[count] (m7-union1 R1). */
typedef struct St05TrialRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F, the entry index, read as a signed byte */
    STG_REC_010_A
    u32 timer;      /* 0x48 */
} St05TrialRec;
PS1_LAYOUT(St05TrialRec, 0x4C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St05TrialRec, timer) == 0x48, st05trialrec_off_timer);
#endif

/* Reads the message selection for the trial row and sets the course entry.
 * Starts the course, clears the timer and pre-start countdown, then queues
 * the course messages. The attempt count is the first word of the
 * three-Rec16 group at Score_records[f0F * 3]. */
void St05_step_timed_trial_setup(StgRec *obj) {
    switch (obj->state) {
    case 0:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        /* NEEDED (formlint): reread `obj->f0E` x2 cached in a new local of the field's own type: 5 differing
         * lines. */
        Moji_start_stage_message(0, St05_trial_setup_messages[(s8)obj->f0E * 5]);
        obj->state += 1;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            /* the low byte is taken into a local before the row address is formed: written inside the index the compiler masks it after the adds (the original masks in the branch's delay slot) */
            /* NEEDED (formlint): mask `& 0xFF` removed: 1 differing line. */
            u32 pick = D_80098A58 & 0xFF;
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            u8 *row = (s8)obj->f0E * 5 + St05_trial_setup_choice_entries;
            /* NEEDED (formlint): local `entry`: u8 -> u32: 22 differing lines, size 584 -> 580 B. */
            /* NEEDED (formlint): local `entry`: u8 -> s32: 22 differing lines, size 584 -> 580 B. */
            u8 entry = row[pick]; /* narrow: a u32 or s32 local drops the `andi` that narrows the entry before the 0xFF test (22 differing lines, 584 -> 580 B) */

            if (entry == 0xFF) {
                obj->f09 = 0;
                obj->state = 0;
                obj->f08 += 1;
                return;
            }
            obj->f0F = entry;
            Fade_start_task(9);
            obj->state += 1;
        }
        return;
    case 2:
        if (Fade_timer == 0) {
            Pool_apply_flags(0x18, 0x80);
            St05_set_trial_player_start_pose(obj);
            obj->state += 1;
        }
        break;
    case 3:
        Fade_start_task(1);
        St05_spawn_kind_1F_rows(obj);
        obj->f0C = 0;
        ((St05TrialRec *)obj)->timer = 0;
        obj->f0D = 0;
        obj->state += 1;
        break;
    case 4:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 17 differing lines, size 584 -> 588 B. */
                u32 msg = Score_records[(s8)obj->f0F * 3].zero + 0x4E; /* summed first: in one expression the compiler adds index * 4 + 0x4E before the count */

                /* NEEDED (formlint): cast `(s8)` removed (expression): 21 differing lines, size 584 -> 588 B. */
                Moji_start_stage_message(0, (s8)obj->f0F * 4 + msg);
            }
            Sound_request_mix_fade(0x10);
            obj->state += 1;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000) && (D_80098788 == 0)) {
            Actor_work_clear(Player_work);
            Moji_start_stage_message(2, 0x39);
            {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 7 differing lines, size 584 -> 588 B. */
                u32 msg = Score_records[(s8)obj->f0F * 3].zero + 0x64; /* same split as in state 4 */

                /* NEEDED (formlint): cast `(s8)` removed (expression): 11 differing lines, size 584 -> 588 B. */
                Moji_start_stage_message(3, (s8)obj->f0F * 4 + msg);
            }
            Cd_enqueue_4_id(0x2001000D);
            obj->state = 0;
            obj->f09 += 1;
        }
        break;
    }
}

extern u8 St05_trial_time_rank;
void Moji_stop_slot(s32 slot);
u8 St05_test_gate_crossed(StgRec *r);
s32 St05_insert_trial_time(StgRec *r);
/* Counts down f0D before starting the frame timer, with a periodic cue.
 * Uses St05_test_gate_crossed and the course limit to select the follow-up
 * state. The attempt count and course flag select the gate-success message. */
void St05_step_timed_trial(StgRec *obj) {
    s32 entry;
    /* NEEDED (formlint): local `countdown`: s8 -> s32: 22 differing lines, size 640 -> 632 B. */
    s8 countdown; /* stays s8 like the field f0D: widening it to s32 changes 23 lines */

    countdown = obj->f0D;
    if (countdown == 0) {
        ((St05TrialRec *)obj)->timer += 1;
    } else {
        if (countdown % 7 == 0) {
            Sound_queue_command_at(0x169, &((PL_WORK *)Player_work)->pos);
        }
        obj->f0D -= 1;
    }
    switch (St05_test_gate_crossed(obj)) {
    case 1:
        obj->state = 0;
        obj->f09 += 1;
        break;
    case 2:
        Sound_queue_command_at(0x16A, &((PL_WORK *)Player_work)->pos);
        St05_trial_time_rank = St05_insert_trial_time(obj);
        obj->f09 += 1;
        if (St05_trial_time_rank != 0) {
            /* NEEDED (formlint): cast `(s8)` removed: 1 differing line. */
            entry = (s8)obj->f0F; /* the entry index is a signed byte (lb); without the cast it is read unsigned (lbu, 1 line) */
            if (Score_records[entry * 3].zero == 3 && Sce_flag_test(entry + 0x201) == 0) {
                obj->state = 3;
            } else {
                obj->state = 2;
            }
        } else {
            /* NEEDED (formlint): cast `(s8)` removed: 1 differing line. */
            entry = (s8)obj->f0F; /* the entry index is a signed byte (lb); without the cast it is read unsigned (lbu, 1 line) */
            if (Score_records[entry * 3].zero == 3 && Sce_flag_test(entry + 0x201) == 0) {
                obj->state = 5;
            } else {
                obj->state = 4;
            }
        }
        break;
    case 3:
        Sound_queue_command_at(0x167, &((PL_WORK *)Player_work)->pos);
        /* fall through */
    case 0:
        /* NEEDED (formlint): cast `(s8)` removed: 1 differing line. */
        entry = (s8)obj->f0F; /* the entry index is a signed byte (lb); without the cast it is read unsigned (lbu, 1 line) */
        if (((St05TrialRec *)obj)->timer >= St05_timed_trial_courses[entry].limit[Score_records[entry * 3].zero]) {
            obj->state = 1;
            obj->f09 += 1;
        }
        break;
    }
    if (obj->f09 == 2) {
        Moji_stop_slot(2);
        Moji_stop_slot(3);
        Sound_request_mix_fade(0x40);
    }
}

/* Sequence step of the st05 record (state byte f0B): state 0 waits for the player check Actor_end_check, requests message 0x32 and advances; state 1 waits for
 * the message window (D_80098A58 bit 0x08000000) and sound slot 0 to finish, then St05_end_message_step resets the record. */
s32 Sound_seq_slot_is_playing(s32 idx);

/* Switch on f0B: 0: when Actor_end_check(player) is nonzero, Moji_start_stage_message(0, 0x32) and f0B += 1; 1: when mask 0x08000000 of D_80098A58 is
 * clear and Sound_seq_slot_is_playing(0) is 0, calls St05_end_message_step(record). */
void St05_step_message_32(StgRec *obj) {
    switch (obj->f0B) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Moji_start_stage_message(0, 0x32);
            obj->f0B += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000) && (Sound_seq_slot_is_playing(0) == 0)) {
            St05_end_message_step(obj);
        }
        return;
    }
}

/* Same step as St05_step_message_32 with message 0x34: state 0 waits for Actor_end_check and requests it, state 1 waits for the message window and sound slot 0, then St05_end_message_step resets the record. */
void St05_step_message_34(StgRec *obj) {
    switch (obj->f0B) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Moji_start_stage_message(0, 0x34);
            obj->f0B += 1;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000) && (Sound_seq_slot_is_playing(0) == 0)) {
            St05_end_message_step(obj);
        }
        return;
    }
}


void Scene_add_fade_step(s32 which);
void Moji_set_call_index(s32 value);
void Moji_set_text_param(s32 value);

void St05_set_message_value_by_count(StgRec *);

/* Sequence step of the st05 record like St05_step_message_37 (state f0B, entry index f0F as a signed byte), with message 0x35: state 0 waits for Actor_end_check, sets the
 * record up (St05_set_message_value_by_count), starts sound 7 and counts D_800C1BA0[index].count up to 3; state 1 jumps to state 3 when St05_trial_time_rank is 3 or more, otherwise (and once
 * the message window D_80098A58 bit 0x08000000 is free) requests message 2 after Moji_set_text_param(index * 3 + St05_trial_time_rank); state 2 requests message index + 3;
 * state 3 waits for the window and sound slot 0, then St05_end_message_step resets the record. */
/* PS1EXACT(M1/D8): The signed f0F index selects a count through the mid-record extern D_800C1BA0. */
void St05_step_message_35(StgRec *rec) {
    u32 count;

    switch (rec->f0B) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            St05_set_message_value_by_count(rec);
            Scene_add_fade_step(7);
            Moji_start_stage_message(0, 0x35);
            /* device: mid-record extern view (D8), refused */
            count = D_800C1BA0[(s8)rec->f0F].count;
            if (count < 3) {
                /* device: mid-record extern view (D8), refused */
                D_800C1BA0[(s8)rec->f0F].count = count + 1;
            }
            rec->f0B += 1;
        }
        break;
    case 1:
        if (St05_trial_time_rank < 3U) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_set_text_param((s8)rec->f0F * 3 + St05_trial_time_rank);
                Moji_start_stage_message(0, 2);
                rec->f0B += 1;
            }
        } else {
            rec->f0B = 3;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, (s8)rec->f0F + 3);
            rec->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (Sound_seq_slot_is_playing(0) == 0)) {
            St05_end_message_step(rec);
        }
        break;
    }
}

/* Sets the course flag and opens message 0x36 when the player is ready.
 * The trial result selects whether to queue the course follow-up.
 * Once the message window and sound are idle, resets the record. */
void St05_step_message_36(StgRec *trial) {
    switch (trial->f0B) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Sce_flag_set((s8)trial->f0F + 0x201);
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Moji_set_call_index(St05_timed_trial_courses[(s8)trial->f0F].call_index);
            Scene_add_fade_step(7);
            Moji_start_stage_message(0, 0x36);
            trial->f0B += 1;
        }
        break;
    case 1:
        if (St05_trial_time_rank < 3U) {
            if (!(D_80098A58 & 0x08000000)) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                Moji_set_text_param((s8)trial->f0F * 3 + St05_trial_time_rank);
                Moji_start_stage_message(0, 2);
                trial->f0B += 1;
            }
        } else {
            trial->f0B = 3;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Moji_start_stage_message(0, (s8)trial->f0F + 3);
            trial->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (Sound_seq_slot_is_playing(0) == 0)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Sce_flag_set((s8)trial->f0F + 0x201);
            St05_end_message_step(trial);
        }
        break;
    }
}

/* Waits for the player, then opens message 0x37 and credits the attempt
 * up to three for this course. Queues the follow-up messages as the window
 * frees, then resets the trial record once the sound slot is clear. */
void St05_step_message_37(StgRec *obj) {
    u32 count;

    switch (obj->f0B) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            St05_set_message_value_by_count(obj);
            Scene_add_fade_step(7);
            Moji_start_stage_message(0, 0x37);
            /* NEEDED (formlint): cast `(s8)` removed (expression): 23 differing lines, size 400 -> 420 B. */
            count = Score_records[(s8)obj->f0F * 3].zero;
            if (count < 3) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 25 differing lines, size 400 -> 416 B. */
                Score_records[(s8)obj->f0F * 3].zero = count + 1;
            }
            obj->f0B += 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Moji_set_text_param((s8)obj->f0F * 3 + St05_trial_time_rank);
            Moji_start_stage_message(0, 2);
            obj->f0B += 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Moji_start_stage_message(0, (s8)obj->f0F + 3);
            obj->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (Sound_seq_slot_is_playing(0) == 0)) {
            St05_end_message_step(obj);
        }
        break;
    }
}


/* Sets the course flag and opens message 0x4D when the player is ready.
 * Queues the course follow-ups as the window clears, then waits for the
 * message and sound to finish before resetting the record. */
void St05_step_message_4D(StgRec *trial) {
    switch (trial->f0B) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Sce_flag_set((s8)trial->f0F + 0x201);
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Moji_set_call_index(St05_timed_trial_courses[(s8)trial->f0F].call_index); /* u8 table byte, widened by the s32 parameter */
            Scene_add_fade_step(7);
            Moji_start_stage_message(0, 0x4D);
            trial->f0B += 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Moji_set_text_param((s8)trial->f0F * 3 + St05_trial_time_rank);
            Moji_start_stage_message(0, 2);
            trial->f0B += 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            Moji_start_stage_message(0, (s8)trial->f0F + 3);
            trial->f0B += 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000) && (Sound_seq_slot_is_playing(0) == 0)) {
            St05_end_message_step(trial);
        }
        break;
    }
}

extern u32 St05_message_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_message_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St05_message_state_handlers[obj->state])(obj);
}

void Moji_set_timer_value(s32);
extern u32 St05_timed_trial_mode_handlers[];

/* St05_update_timed_trial, entry 1 of St05_timed_trial_object_handlers: runs the trial's step St05_timed_trial_mode_handlers[f09] (St05_step_timed_trial_setup,
 * St05_step_timed_trial, ...) and shows the word at f48 as the timer value (Moji_set_timer_value). */
void St05_update_timed_trial(StgRec *obj) {
    PS1_FN(StgFn, St05_timed_trial_mode_handlers[obj->f09])(obj);
    Moji_set_timer_value(*(s32 *)&obj->vel_z); /* PS1-layout */
}

extern s8 D_800C1B88;
extern u8 Stage_request_stage;
extern u8 Stage_request_entry;

/* Sequence step of an st05 record (state byte f09): state 0 requests message 0x38; state 1 waits for the message window (D_80098A58 bit 0x08000000), then
 * fills the request block D_800C3560..D_800C3571 (mode D_800C356C = 1); state 2, once that mode has reached 2, steps it to 3, sets D_800AD146 and the
 * flags 0x7E0 and 0x200, D_800C1B88 = 1, then calls Actor_work_clear on the player and Pool_defer_classE0_free on the record. */
void St05_step_message_38_exit_to_stage8(StgRec *obj) {
    switch (obj->f09) {
    case 0:
        Moji_start_stage_message(0, 0x38);
        obj->f09 += 1;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C356C = 1; /* the request block in the order Stg_run_row_handler_c (st05) fills it too */
            Stage_request_stage = 8;
            Stage_request_entry = 2;
            D_800C3560 = 0x35F;
            D_800C3562 = -0x41;
            D_800C3564 = 0x160;
            D_800C356A = 0xC00;
            D_800C356D[0] = 0;
            D_800C3571 = 0xA;
            D_800C3570 = 2;
            obj->f09 += 1;
        }
        return;
    case 2:
        if (D_800C356C == 2) {
            D_800C356C++;
            D_800AD146 = 0x7F;
            Sce_flag_clear(0x7E0);
            Sce_flag_clear(0x200);
            D_800C1B88 = 1;
            Actor_work_clear(Player_work);
            Pool_defer_classE0_free((u8 *)obj);
        }
        break;
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern u32 St05_timed_trial_object_handlers[];

/* St05_update_timed_trial_object, slot 50 of the object call table St05_pool_E0_handlers: the timed trial's per-frame step. It runs
 * the mode handler St05_timed_trial_object_handlers[f08] (St05_update_timed_trial is entry 1) and keeps the player's pos2 at +0x14. */
void St05_update_timed_trial_object(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, St05_timed_trial_object_handlers[obj->f08])(obj);
    *(Bytes8 *)&obj->pos = *(Bytes8 *)Player_work_pos2; /* copied as Bytes8 (lwl/lwr): the matching form */
}

extern u32 St05_puff_emitters[];
extern u32 St05_puff_particles[];

/* Calls the function at index f03 of St05_puff_emitters when f0D is 0, otherwise of St05_puff_particles, with the record.
 * The puff effect's step: emitter types (Stg_puff_emit_*) while f0D is 0, particle types (Stg_puff_particle_*) after. */
void Stg_puff_fx_step(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, St05_puff_emitters[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, St05_puff_particles[((StgRec *)h)->f03])((StgRec *)h);
    }
}

/* The effect-record steps below are entries of the tables St05_puff_emitters and St05_puff_particles (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))

/* Step of a short-lived spark effect record (called by the pool dispatcher Effect_step_stage_pool once a frame): every 4th count of its age (f09 below 7) it takes a free record
 * (Pool_take_small_effect) and copies its position words, colour (f0C) and owner bytes into it as a kind-3 trail record living 8 frames (f0E) with the fixed colour words
 * 0x3D48004E / 0x2E404040, a start brightness of 0x20 and a size of 1 or 2; the age advances by 0 or 1 a frame, and at 7 the record frees itself (Pool_release_small_effect). */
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

/* A third spark step with a life count (f0E, a signed byte of frames left; an odd/even count picks the drift): while it is above 0, every 3rd count the brightness f22 (below 0x80) rises by 0x20;
 * the position words f1C and f20 each drift by a random 0 or 1, f1E falls by 1 or 2 (the count's parity) plus a random 0 or 1, and on an even count the size f24 grows by 1; the word f18 steps by -0x20202
 * and the count falls by 1. At 0 or below the record frees itself (Pool_release_small_effect). */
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
 * 0..3 on each axis, its size is 2 or 3, and the age advances by 0..3 a frame. */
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

/* Step of a kind-3 trail record: f0E is its remaining life in frames. While it is above 0, every frame the position words f1C and f20 drift by a random 0 or 1 and f1E falls by
 * 1 or 2 plus a random 0 or 1 (2 on even lives, 1 on odd); on every 6th life (life % 6 == 0) the brightness f22 first grows by 0x20 while it is below 0x80; the size f24 grows on
 * even lives, the colour word f18 goes darker by 0x20202 and the life counts down. At 0 the record frees itself (Pool_release_small_effect). */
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
#undef FX

/* The same function as st08's Stg_puff_emit_continuous (identical asm: tools/families.py). */
/* When f0F enables the source update, advances f09 and uses mask 0x07 of that
 * counter to gate kind 3 allocation through Pool_take_small_effect. Copies source fields
 * into the new effect and varies its position, lifetime and size. */
void Stg_puff_emit_continuous(StgRec *rec) {
    StgFx *source = (StgFx *)rec;
    StgFx *child;

    if (source->f0F == 1) {
        if (!(source->f09 & 7)) {
            child = (StgFx *)Pool_take_small_effect();
            if (child != NULL) {
                child->flag = 3;
                child->kind = source->kind;
                child->f3 = source->f3;
                child->f0C = source->f0C; /* f0C copied before the f0D store: store order kept for the match */
                child->f0D = 1;
                child->f0E = 0x40 - (rand() & 0xF);
                child->f0F = source->f0F;
                child->f1C = source->f1C - (rand() & 0x7F);
                child->f20 = source->f20 - (rand() & 0x7F);
                child->f1E = source->f1E; /* f1E before f14/f18: store order kept for the match */
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        source->f09 += rand() & 3;
    }
}

/* Step of a rising kind-3 trail record (called through the tables St05_puff_emitters and St05_puff_particles as a StgFn): f0E is its remaining life in frames. While it is above 0, every frame the
 * position values f1C and f20 (X, Z) each drop by a random 0..7, f1E (Y) drops by 10 plus a random 0..7, so the puff rises (negative Y is up,
 * `docs/naming.md`, "Vertical direction"), the size f24 grows by 2, the colour word f18 goes darker by 0x10101 and the
 * life counts down. At 0 the record frees itself (Pool_release_small_effect). */
void Stg_puff_particle_fast(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s8 life = fx->f0E; /* signed byte local: the original tests the life with a signed byte load (lb); an s32 local changes 1 line (lbu) */

    if (life > 0) {
        fx->f1C -= rand() & 7;
        fx->f20 -= rand() & 7;
        fx->f1E -= 10 + (rand() & 7);
        fx->f0E--;
        fx->f24 += 2;
        fx->f18 += -0x10101;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* Step of a kind-3 trail spawner: f09 is its age. Below 7, every 4th age it takes a record from the pool (Pool_take_small_effect) and fills it as a kind-3 trail record
 * (colour words f14/f18, brightness f22 = 0x20, size f24 = 0xA0 + a random 0..31) at its own position, with the life f0E lowered by a random 0..15 and the positions f1C/f20 by a
 * random 0..63; the age then grows by a random 0 or 1. From age 7 the spawner frees itself (Pool_release_small_effect). */
void Stg_puff_emit_burst(StgRec *obj) {
    StgFx *fx; /* every use of obj is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

    if (((StgFx *)obj)->f09 < 7U) {
        if (!(((StgFx *)obj)->f09 & 3)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = ((StgFx *)obj)->kind;
                fx->f3 = ((StgFx *)obj)->f3;
                fx->f0C = ((StgFx *)obj)->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = ((StgFx *)obj)->f0E - (rand() & 0xF);
                fx->f0F = ((StgFx *)obj)->f0F;
                fx->f1C = ((StgFx *)obj)->f1C - (rand() & 0x3F);
                fx->f20 = ((StgFx *)obj)->f20 - (rand() & 0x3F);
                fx->f1E = ((StgFx *)obj)->f1E;
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x1F) + 0xA0;
            }
        }
        ((StgFx *)obj)->f09 += rand() & 1;
        return;
    }
    Pool_release_small_effect((u8 *)obj);
}

/* The same function as st08's Stg_puff_particle_burst (identical asm: tools/families.py). */
/* Steps a live effect by moving it with random offsets, increasing its size, adjusting
 * its packed colour and counting down its signed lifetime. Calls Pool_release_small_effect
 * when its lifetime is nonpositive. */
void Stg_puff_particle_burst(StgRec *obj) {
    if (*(s8 *)&((StgFx *)obj)->f0E > 0) {
        ((StgFx *)obj)->f1C = ((StgFx *)obj)->f1C - (rand() & 3);
        ((StgFx *)obj)->f20 = ((StgFx *)obj)->f20 - (rand() & 3);
        ((StgFx *)obj)->f1E = ((StgFx *)obj)->f1E - (((StgFx *)obj)->f0F + (rand() & 3));
        ((StgFx *)obj)->f0E--;
        ((StgFx *)obj)->f24 += 2;
        ((StgFx *)obj)->f18 += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)obj);
}

extern u32 St05_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St05_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_anim_handlers[obj->f08])(obj);
}

extern u32 St05_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);

/* State 0 of the animation slot (entry 0 of St05_anim_handlers, which Stg_anim_run dispatches on f08): starts the script St05_anim_scripts[script_id] (it is both the first and the current entry),
 * shows the first entry's frame for its ticks, steps once with Stg_anim_advance (the slot is released when the script is already over) and switches to state 1 (Stg_anim_update).
 * MATCHING; the order below is the one cc1 reloads script in (a read of script placed before the cur_image store was folded into the register). */
void Stg_anim_start(StgRec *obj) {
    StgAnim *a = (StgAnim *)obj;
    StgAnimCmd *first;
    u32 script;
    s32 ticks;

    script = St05_anim_scripts[obj->f03];
    a->entry = script;
    a->script = script;
    ticks = PS1_P(StgAnimCmd, a->entry)->dur;
    a->ticks_shown = 0;
    a->entry_ticks = ticks;
    first = PS1_P(StgAnimCmd, a->script);
    a->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance(a)) {
        Pool_defer_classC0_free((u8 *)a);
    }
    obj->f08 = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Adds 1 to f0D; when f0C is below f0D (both as signed bytes) calls Stg_anim_advance on the record and, if it returns nonzero,
 * Pool_defer_classC0_free(record). Stg_anim_palette_step(record) is called in every case. */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 St05_anim_palette_bases[];
extern u16 St05_anim_palette_counts[];
extern u16 St05_anim_palette_fades[];

/* The palette step of an animation slot (called by Stg_anim_update after the tick): the table entry St05_anim_palette_bases[script_id * 3] is three halfwords: the first word of the image-word table D_800AD168 to
 * write, how many words, and the mode. Mode nonzero: each of the words is blended per 5-bit colour channel from the word at prev_image towards the word at cur_image by ticks_shown / entry_ticks (integer division towards
 * zero), with bit 15 set. Mode 0: on the first tick of the entry (ticks_shown is 0) the words at prev_image are copied there, count / 16 blocks of 32 bytes (Memory_copy_blocks32). A zero entry_ticks traps (break 7) in the asm; the game never gives one. */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 text_80118B1C.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St05_anim_palette_bases[a->script_id * 3];
    s32 fade = St05_anim_palette_fades[a->script_id * 3];
    s32 n = St05_anim_palette_counts[a->script_id * 3];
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
 * Steps the animation entry: prev_image = cur_image, then by the control byte of the current entry: -1 returns -1 when entry_ticks equals
 * ticks_shown (nothing else is changed); another negative value sets entry to script + (ctl & 0x7F) * 4; a value >= 0 adds 4 to entry. Otherwise
 * it loads entry_ticks from the new entry's duration, clears ticks_shown, sets cur_image from the entry's frame index and returns 0. */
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
