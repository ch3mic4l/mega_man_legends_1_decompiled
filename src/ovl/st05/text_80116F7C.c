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
s32 Stg_talk_npc_wait_select_b(StgRec *);
extern u8 D_800987B5;

void St05_init_talk_npc_on_ground(StgRec *rec);
s32 St05_select_talk_message(void);

/* Switch on f08. Case 0: St05_init_talk_npc_on_ground(rec), f08++. Case 1: f08++ when Stg_talk_npc_wait_select_b(rec) is
 * nonzero. Case 2: turns f56 toward the player (f56 = (f56 + Bearing_step_yaw(&pos, &pl->pos, f56,
 * f64)) & 0xFFF); when the turn is 0 as an s16 and Camera_is_blending() is 0: Player_post_request(&pos, 3,
 * 0, St05_select_talk_message()), Actor_anim_select_yaw_pose(rec, 8, 0), f09 = 0, f08++. Case 3: when D_800987B0[0] is
 * 0: Camera_move_end_scene_restore(); when D_800987B5 is 0x48 also Sce_flag_clear(0x546),
 * Sce_flag_clear(0x235), Sce_flag_set(0x213), f08 = 0xA; then f08++. Case 4: when
 * Camera_is_blending() is 0: pl->fBD &= 0xBF, pl->f00 |= 2, f08 = 1. Always ends with
 * Hit_queue_test(rec, 1, -1, 0). */
void St05_step_talk_npc_turn_and_talk(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (obj->f08) {
    case 0:
        St05_init_talk_npc_on_ground(obj);
        obj->f08 = obj->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select_b(obj) != 0) {
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 12 differing lines, size 436 -> 432 B. */
        if ((s16)turn == 0) {
            if (Camera_is_blending() == 0) {
                Player_post_request((s32)PS1_A(&obj->pos), 3, 0, St05_select_talk_message());
                Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08 = obj->f08 + 1;
            }
        }
        break;
    case 3:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            if (D_800987B5 == 0x48) {
                Sce_flag_clear(0x546U);
                Sce_flag_clear(0x235U);
                Sce_flag_set(0x213U);
                obj->f08 = 0xA;
            }
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0U);
}

extern s32 St05_talk_npc_ground_reach_box[3];

/* Step 0 of St05_step_talk_npc_turn_and_talk: marks the record live (f00 mask 0x02), f64 = 0x80, scale 0x1D7 and colour 0x4210, puts it on
 * the ground (Record_height_probe: pos.y and the 16.16 f20), clears f6E/fB0/fB2/f78, f10 = &St05_talk_npc_ground_reach_box, starts animation 0
 * (Actor_anim_select_yaw_pose) and sets f09 = 0. */
void St05_init_talk_npc_on_ground(StgRec *rec) {
    s32 ground_y;

    rec->f64 = 0x80;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x1D701D7;
    STG_SET_SCALEZ_COLOUR(rec, 0x1D7, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ground_y = Record_height_probe((u8 *)rec);
    rec->pos.y = ground_y;
    rec->f20 = (s32)((u32)ground_y << 16);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = (s32)PS1_A(St05_talk_npc_ground_reach_box);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f09 = 0;
}

extern s32 St05_second_talk_camera_target[4];
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The Stg_talk_npc_wait_select family (same asm, tools/families.py --extent; m7-extfam3 r1): also st03, st04, st06, st08, st0a, st0c, st10, st11, st12, st1b and st05's own Stg_talk_npc_wait_select. The second copy in st05 (the suffix rule, docs/naming.md), with its own camera target St05_second_talk_camera_target. */
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
/* Starts the scene hold only for the actor identified by D_800B5334. Uses the player and
 * actor positions to record a turn amount and sets player fields before handing the actor's
 * first f180 vector, raised by 0x20 (y - 0x20), to Camera_move_start_scene_hold. */
s32 Stg_talk_npc_wait_select_b(StgRec *obj) {
    PL_WORK *pl = PS1_P(PL_WORK, PS1_A(Player_work));
    SVECTOR *actor_pos;
    SVECTOR *player_pos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(obj)) {
        actor_pos = (SVECTOR *)&obj->pos;
        player_pos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 304 -> 300 B. */
        /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 304 -> 296 B. */
        obj->f64 = ((s16)Bearing_step_yaw(actor_pos, player_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(actor_pos, player_pos, obj->f56, 0x800) >> 3)
                                                                     /* NEEDED (formlint): cast `(s16)` removed: 11 differing lines,
                                                                      * size 304 -> 296 B. */
                                                                     : ((s16)Bearing_step_yaw(actor_pos, player_pos, obj->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St05_second_talk_camera_target[0] = obj->f180[0].vx;
        St05_second_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St05_second_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St05_second_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* Picks the talk message St05_step_talk_npc_turn_and_talk passes to Player_post_request, by story flags.
 * Returns 0x4A when Sce_flag_test(0x679) is nonzero; otherwise 0x48 when Sce_flag_test(0x546) is
 * nonzero, else 0x46. */
s32 St05_select_talk_message(void) {
    s32 selection;

    if (Sce_flag_test(0x679) == 0) {
        if (Sce_flag_test(0x546) != 0) {
            selection = 0x48;
        } else {
            selection = 0x46;
        }
    } else {
        selection = 0x4A;
    }
    return selection;
}

extern u32 St05_offset_actor_b_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_offset_actor_b_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St05_dispatch_offset_actor_b(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_offset_actor_b_handlers[obj->f08])(obj);
}

extern u8 St05_offset_actor_b_collision_bounds[];
void St05_offset_actor_frame_update_b(StgRec *arg0);

/* Init: f00 |= 2, Table_lookup_entry_stage(rec, NULL), f158 = 0x02000200, the word at +0x15C = 0x200 then
 * f15E = 0x4210, f368 = 0, the word at +0x36C = 0; copies pos to the StgPos at +0x374 and calls
 * Position_add_rotated_offset on it with a local copy of fix, f56, 0x100, 0, 0; f6E, fB0, fB2 = 0x80; f78 =
 * the address of St05_offset_actor_b_collision_bounds; f10, f54, f58 and the words at +0x44 and +0x48 = 0; f08 = 1, f09 =
 * 0, the halfword at +0xA = 0; Actor_anim_select_yaw_pose(rec, 0, 0), then St05_offset_actor_frame_update_b(rec). */
/* The st05 kind whose state table is St05_offset_actor_b_handlers (init St05_init_offset_actor_b, then St05_offset_actor_frame_update_b and St05_defer_record_3C0_free_75C8; dispatcher
 * St05_dispatch_offset_actor_b): the generic record up to 0x373, then a position at 0x374 that the init copies from pos as one 8-byte record and
 * hands to Position_add_rotated_offset as the position it moves. Nothing else of the kind reads or writes 0x374..0x37B (the three handlers' asm). */
typedef struct St05HomeRec {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_GENERIC
    u32 f370;       /* 0x370 */
    StgPosArr home; /* 0x374, pos at init, moved by Position_add_rotated_offset (which indexes it [0..2]) */
} St05HomeRec;
PS1_LAYOUT(St05HomeRec, 0x37C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St05HomeRec, f370) == 0x370, st05homerec_off_f370);
STATIC_ASSERT(STG_OFF(St05HomeRec, home) == 0x374, st05homerec_off_home);
#endif

/* The cast stores at +0x15C, +0x36C, +0x44, +0x48 and +0xA are the pair macros (m7-matchsweep2); the position at +0x374 is the
 * kind's own (St05HomeRec, form 2, docs/record-kinds.md). */
void St05_init_offset_actor_b(StgRec *obj) {
    StgPos32Arr fix;

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* then f15E again below: the original stores the word, then the colour */
    obj->f15E = 0x4210;
    obj->f368 = 0;
    STG_SET_HALF_BYTE_BYTE(obj->f36C, obj->f36E, obj->f36F, 0, 0, 0);
    fix.point = ((StgMove *)obj)->fix;
    ((St05HomeRec *)obj)->home.point = ((StgMove *)obj)->pos;
    Position_add_rotated_offset(((St05HomeRec *)obj)->home.values, fix.values, obj->f56, 0x100, 0, 0);
    obj->f6E = 0x80;
    obj->fB0 = 0x80;
    obj->fB2 = 0x80;
    obj->f78 = (s32)PS1_A(St05_offset_actor_b_collision_bounds);
    obj->f10 = 0;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    St05_offset_actor_frame_update_b(obj);
}

extern u32 St05_offset_actor_b_mode_handlers[];

/* Per frame: fAD = fAC; pos2, fix2, rot2 = pos, fix, rot; f15E = 0x4210; f36A = rand(); calls
 * St05_offset_actor_b_mode_handlers[f09](rec). When f368 has mask 0x0001 set: f09 = 0, the halfword at state (+0xA) =
 * 0, mask 0x0001 of f368 cleared. Then Actor_anim_select_yaw_pose(rec, fAC, 0) when fAD differs from fAC,
 * otherwise Actor_anim_tick_b(rec); when f00 has mask 0x02 set: Shadow_queue_actor(rec, 0x30, 0x200, 0). */
void St05_offset_actor_frame_update_b(StgRec *obj) {
    u8 anim;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->f36A, obj->f36B, rand());
    PS1_FN(StgFn, St05_offset_actor_b_mode_handlers[obj->f09])(obj);
    if (obj->f368 & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->f368 = obj->f368 & 0xFFFE;
    }
    anim = obj->anim_id;
    if (obj->prev_anim_id != anim) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32) anim, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_3C0_free_75C8(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family (its c copy in st05 by the suffix rule): ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC_c(StgRec *obj) {
    if (obj->state == 0) {
        obj->state++;
        obj->anim_id = 0;
    }
}

/* Start animation 0x11. When it ends, clear the animation
 * until a seeded 0x10 to 0x2F countdown expires, then restart
 * the cycle. */
void St05_step_actor_pause_cycle(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->state++;
        actor->anim_id = 0x11;
        break;
    case 1:
        if (actor->fA7 < 0) {
            actor->anim_id = 0;
            actor->state++; /* stored before the countdown, as the original orders it */
            actor->f36C = (STG_GET_BYTE_PAIR_HALF(actor->f36A, actor->f36B) & 0x1F) + 0x10;
        }
        break;
    case 2:
        actor->f36C--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 11 differing lines, size 184 -> 156 B. */
        if ((s16)actor->f36C < 0) {
            actor->anim_id = 0x11;
            actor->state--;
        }
        break;
    }
}

extern SVECTOR St05_scene_mark_point[1]; /* the fixed point the record turns toward */

/* Wait for the current animation to end, then turn the scene actor
 * toward the fixed point St05_scene_mark_point. Advance the state once the
 * turn step is zero. */
void St05_step_actor_turn_to_scene_mark(StgRec *actor) {
    s32 angle_delta;
    s32 state = actor->state; /* signed: the range test is slti */

    /* a two-case switch (0 falls into 1) lowered to the compare chain the original has: == 1, >= 2, != 0 */
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        if (actor->fA7 >= 0) {
            return;
        }
        actor->state++;
        actor->anim_id = 0x10;
        actor->f64 = 0x1E;
    }
    angle_delta = Bearing_step_yaw((SVECTOR *)&actor->pos, St05_scene_mark_point, actor->f56, actor->f64);
    if ((s16)angle_delta != 0) {
        actor->f56 = (actor->f56 + angle_delta) & 0xFFF;
    } else {
        actor->state++;
    }
}

extern SVECTOR St05_delayed_walk_target[1];
extern s16 St05_delayed_walk_target_z;

/* Waits for the opening animation, then walks to St05_delayed_walk_target.
 * The walking cue follows fA6 and the actor stops on arrival. */
void St05_step_delayed_waypoint_walk(StgRec *actor) {
    s32 dx;
    s32 dz;
    s32 turn;

    switch (actor->state) {
    case 0:
        actor->state++;
        actor->anim_id = 0x12;
        actor->f36C = 0x10;
        break;
    case 1:
        actor->f36C = actor->f36C - 1;
        /* f36C is reread for the test, not cached in a local: the local changes 3 lines */
        if ((s16)actor->f36C < 0) {
            actor->anim_id = 1;
            actor->vel_x = 0x38;
            actor->f64 = 0x20;
            actor->state++;
        }
        break;
    case 2:
        if (actor->fA6 != 0) {
            Sound_queue_command(0x111, 0, 0);
        }
        /* The assembly reloads f56 after the turn callback; sequence the call before that read. */
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, &PS1_RAM_REF(SVECTOR, St05_delayed_walk_target[0]), actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, actor->vel_z);
        dx = actor->pos.x - PS1_RAM_REF(SVECTOR, St05_delayed_walk_target[0]).vx;
        dz = actor->pos.z - PS1_RAM_REF(s16, St05_delayed_walk_target_z);
        if (dx * dx + dz * dz < 0x800) {
            actor->anim_id = 0;
            actor->vel_x = 0;
            actor->state++;
        }
        break;
    }
}

extern u32 St05_downtown_contact_actor_handlers[]; /* per-kind init handlers (PS1_FN StgFn), indexed by f08 */

/* Save the actor pose and run its mode callback. Queue a shadow
 * when enabled and submit a kind-3 contact check. */
/* FAKEMATCH(frame-pad): the unused pad[2] gives the original's 32 B frame (sp+16..23 unused); the cited frame siblings are in other files (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void St05_step_downtown_contact_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header; /* called through St05_pool_20_kind_2A_subhandlers as an ObjHdr handler */
    /* unused frame slot shared with the sibling functions Title_step_glyph_cues, Title_init_object_tables, Stg_leash_obj_hover (in this unit): the same 32 B frame, registers saved at sp+24/28, unused local area sp+16..23 */
    s32 pad[2]; /* unused: the original's frame is 8 bytes larger than the C needs (0x20, not 0x18) */

    actor->f15E = 0x4210;
    ((StgMove *)header)->rot2 = ((StgMove *)header)->rot;
    ((StgMove *)header)->fix2 = ((StgMove *)header)->fix;
    ((StgMove *)header)->pos2 = ((StgMove *)header)->pos;
    PS1_FN(StgFn, St05_downtown_contact_actor_handlers[actor->f08])(actor);
    if (actor->f00 & 2) {
        Shadow_queue_actor((u8 *)header, 0x30, 0x100, 0);
    }
    Hit_queue_test((u8 *)header, 3, -1, 0);
}

extern u8 St05_paprika_reach_box[12];
extern u8 St05_paprika_collision_bounds[];
extern u32 St05_paprika_record;
extern s32 St05_paprika_pose_ticks[];

/* Places Paprika on the ground and initializes its model, heading, motion and first idle
 * animation. Publishes the object for the interaction sequence. */
void St05_init_paprika(StgRec *obj) {
    s32 ground_y;

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->f78 = (s32)PS1_A(St05_paprika_collision_bounds);
    obj->f10 = (s32)PS1_A(St05_paprika_reach_box);
    /* the original's store order: f158 after the call, then pos.y (review m7-retry22b r1) */
    ground_y = Record_height_probe((u8 *)obj);
    obj->scale_xy = 0x02000200;
    obj->pos.y = ground_y;
    obj->f56 = 0x400;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->vel_x = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->accel_x = 0;
    obj->accel_y = 0;
    obj->f50 = 0;
    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f0D = 0;
    obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f24 = (u32)(s32)obj->pos.z << 16;
    obj->f0E = St05_paprika_pose_ticks[0];
    Actor_anim_select_yaw_pose((u8 *)obj, *PS1_P(s32, PS1_A(St05_paprika_pose_ticks) + (obj->f0D * 2 - 1) * 4) /* PS1-layout: f0D is 0 here, so this is the word before the table */, 0);
    St05_paprika_record = PS1_A(obj);
    obj->f08 = obj->f08 + 1;
}

extern s32 St05_paprika_anim_rows[];
extern s32 St05_paprika_anim_row_1;
extern s32 St05_paprika_anim_row_2;

/* Cycles Paprika's idle animations and sound cues. When the player interacts, selects the growl
 * or the scene based on event 0x640. */
void St05_step_paprika_idle(StgRec *obj) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 tick = obj->f0E;
    s32 idle_pose = obj->f0D;

    obj->f0E = tick + 1;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 20 differing lines, size 548 -> 540 B. */
    if ((s8)tick == St05_paprika_pose_ticks[idle_pose * 2]) {
        switch (idle_pose) {
        case 0:
            if ((rand() & 3) == 0) {
                obj->f0D = 1;
                Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_row_1, 0);
                obj->f0E = 0;
                break;
            }
            if ((rand() & 3) == 0) {
                obj->f0D = 4;
                obj->f08 = 2;
                Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_pose_ticks[obj->f0D * 2 - 1], 0);
                obj->f0E = 0;
                break;
            }
            goto call_sound; /* case 0 without a roll shares the sound call at the end of case 3 (the original jumps into it) */
        case 1:
            obj->f0D = 2;
            Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_row_2, 0);
            obj->f0E = 0;
            break;
        case 2:
            if ((rand() & 1) == 0) {
                obj->f0D = 3;
            }
            Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_pose_ticks[obj->f0D * 2 - 1], 0);
            obj->f0E = 0;
            break;
        case 3:
            obj->f0D = 0;
            Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_rows[0], 0);
call_sound:
            Sound_queue_command_at(0x16F, &obj->pos);
            obj->f0E = 0;
            break;
        default:
            obj->f0E = 0;
            break;
        }
    } else {
        if ((*(u32 *)((u8 *)obj + 0xC) & 0xFFFF00) /* PS1-layout: the bytes f0D, f0E compared as one word */ == 0x80200) {
            Sound_queue_command_at(0x171, &obj->pos);
        }
        Actor_anim_tick_b(obj);
    }
    if (player->f184 == PS1_A(obj)) {
        player->f184 = 0;
        obj->f0D = 0;
        Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_rows[0], 0);
        if (Sce_flag_test(0x640U) != 0) {
            obj->f08 = 4;
            obj->f0B = 0;
        } else {
            obj->f08 = 3;
            player->f00 ^= 2;
        }
        obj->f09 = 0;
        player->fBD |= 0x20;
    }
}

/* Steps the actor hop and plays its frame-8 cue. The floor query
 * settles the actor at frame 11. The variant sets the return frame. */
void St05_step_actor_hop_with_sound(StgRec *actor) {
    Actor_anim_tick_b(actor);
    actor->f0E = actor->f0E + 1;
    /* NEEDED (formlint): reread `actor->vel_y` x2 cached in a new local of the field's own type: 7 differing lines. */
    actor->vel_y = actor->vel_y + actor->accel_y;
    /* f46 is reread, not cached in a local: the local changes 7 lines (the f46 store comes earlier) */
    actor->pos.y = actor->pos.y + actor->vel_y;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    if ((s8)actor->f0E == 8) {
        Sound_queue_command_at(0x171, &actor->pos);
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines, size 256 -> 252 B. */
    if ((s8)actor->f0E == St05_paprika_pose_ticks[actor->f0D * 2]) {
        actor->f0D = 0;
        actor->f0E = 0;
        Actor_anim_select_yaw_pose((u8 *)actor, *PS1_P(s32, PS1_A(St05_paprika_pose_ticks) + (actor->f0D * 2 - 1) * 4) /* PS1-layout: f0D is 0 here, so this is the word before the table */, 0);
        actor->f08 = actor->f08 - 1;
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 11 differing lines, size 256 -> 264 B. */
    if ((s8)actor->f0E == 3) {
        actor->vel_y = -0x24;
        actor->accel_y = 8;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 11 differing lines, size 256 -> 264 B. */
    } else if ((s8)actor->f0E == 11) {
        actor->vel_y = 0;
        actor->accel_y = 0;
        actor->pos.y = Record_height_probe((u8 *)actor);
    }
}

extern s32 D_800A3964;
extern s32 D_800A3988;
extern u8 St05_restore_camera_total_reduction;
extern u8 St05_restore_camera_follow_weight;
extern u8 D_800B526D;
extern u8 D_800C4C48[];
extern u8 Scene_mode;

/* Holds the camera on the actor and opens message 0x0B.
 * Releases the camera when the message clears, then restores the player
 * controls and the actor's idle state after the camera finishes. */
void St05_step_message_0B_camera(StgRec *obj) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 focus[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    /* NEEDED (formlint): local `step`: u8 -> u32: 29 differing lines, size 456 -> 436 B. */
    /* NEEDED (formlint): local `step`: u8 -> s32: 17 differing lines, size 456 -> 452 B. */
    u8 step; /* the byte stays narrow: case 2 stores step + 1 from the early load; s32 changes 17 lines (456 -> 452 B), u32 29 lines (456 -> 436 B) */

    Actor_anim_tick_b(obj);
    step = obj->f09;
    switch (step) {
    case 0:
        PS1_RAM_REF(u8, D_800C4C48[1]) = 0xFF; /* PS1-layout: Scene_work byte +1, the Scene_mode alias */
        PS1_RAM_REF(u8, D_800C4C48[0]) = 1;
        player->f00 &= 0xFD;
        focus[0] = obj->f180[0].vx;
        focus[1] = obj->f180[0].vy - 0x20;
        focus[2] = obj->f180[0].vz;
        PS1_RESIDUE(focus[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
        Camera_move_start_scene_hold(focus, 0x100, 0x400, D_800A396C + 0x40);
        obj->f09 = obj->f09 + 1;
        break;
    case 1:
        if (Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0xB);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f09 = step + 1;
            Camera_move_end_scene_restore();
        }
        break;
    case 3:
        if (Camera_is_blending() == 0) {
            D_800A395A = St05_restore_camera_follow_weight;
            D_800A395B = St05_restore_camera_total_reduction;
            D_800A3988 = D_800A3964;
            D_800B526D &= 0xDF;
            player->f00 |= 2;
            obj->f08 = 1;
            obj->f0E = St05_paprika_pose_ticks[obj->f0D * 2];
            PS1_RAM_REF(u8, Scene_mode) = 0;
            PS1_RAM_REF(u8, D_800C4C48[0]) = 0;
        }
        break;
    }
}

void Sound_request_mix_fade(u8 arg0);
extern u8 D_80098788;
extern s16 D_800AD146;

/* Waits until the player can enter the scene, changes the player mode and requests the scene
 * music. Advances when the request clears and plays the entry sound. */
void St05_step_paprika_scene_start(StgRec *obj) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (obj->f0B) {
    case 0:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            player->f448 = 0;
            Sound_request_mix_fade(0x10);
            D_800AD146 = 0x64;
            obj->f0B++;
        }
        break;
    case 1:
        if (D_80098788 == 0) {
            Sound_queue_command(0xB, 0, 0);
            obj->f0B = 0;
            obj->f09++;
        }
        break;
    }
}

extern s32 St05_paprika_push_x;
extern s32 St05_paprika_push_z;
u32 Stg_distance_3s16(StgPos *arg0, StgPos *arg1);

/* Camera cut for Paprika: holds the camera on the midpoint of her first point (f180[0]) and the player, 0x60 higher (negative Y is up),
 * at the player's bearing - 0x500; sets fB4 from Bearing_step_yaw and starts Actor_anim_select_yaw_pose (0x14). Within 0x80 of the player it sets
 * sub = 1 and the push step St05_paprika_push_z = -(rcos(b) * 0xA8) >> 10, St05_paprika_push_x = -(rsin(b) * 0xA8) >> 10, with b her bearing to the
 * player; otherwise sub = 0. Bumps f09. */
void St05_step_paprika_camera_hold(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 look_at[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR *pos = (SVECTOR *)&obj->pos;
    s32 bearing;
    s32 away_ang;

    D_800C4C48[1] = 0xFF;
    *D_800C4C48 = 1;
    look_at[0] = (obj->f180[0].vx + PS1_RAM_REF(s16, Player_work_pos[0])) >> 1;
    look_at[1] = ((obj->f180[0].vy + PS1_RAM_REF(s16, D_800B51C6[0])) >> 1) - 0x60;
    look_at[2] = (obj->f180[0].vz + PS1_RAM_REF(s16, D_800B51C8[0])) >> 1;
    /* m7-winproof1: the camera helper copies four words; the fourth is stack residue on the PS1 and was an unset host stack word (Windows put a
     * pointer's high half, 0x00007FF6, into Camera_work +0x94: route-attack's only Linux/Windows RAM difference, checkpoints 261-274); zero there */
    PS1_RESIDUE(look_at[3]);
    bearing = Bearing_between_svec((SVECTOR *)&pl->pos, pos);
    away_ang = Bearing_between_svec(pos, (SVECTOR *)&pl->pos);
    bearing -= 0x500;
    Camera_move_start_scene_hold(look_at, 0x180, bearing, D_800A396C);
    *(s16 *)&obj->fB4 = Bearing_step_yaw(pos, (SVECTOR *)&pl->pos, obj->f56, 0x80); /* PS1-layout */
    Actor_anim_select_yaw_pose((u8 *)obj, 0x14, 0);
    if (Stg_distance_3s16(&pl->pos, (StgPos *)pos) < 0x80) {
        *(u32 *)&obj->sub = 1; /* PS1-layout */
        St05_paprika_push_z = -(rcos(away_ang) * 0xA8) >> 10;
        St05_paprika_push_x = -(rsin(away_ang) * 0xA8) >> 10;
    } else {
        *(u32 *)&obj->sub = 0; /* PS1-layout */
    }
    obj->f09++;
}

/* Turns Paprika toward the player and pushes the saved player position during the close-range
 * cue. Once the camera settles and the distance reaches 0x80, the next cue starts. */
void St05_step_paprika_player_spacing(StgRec *obj) {
    PL_WORK *player;

    player = (PL_WORK *)Player_work;
    if (Camera_is_blending() == 0 && Stg_distance_3s16(&player->pos, &obj->pos) >= 0x80) {
        obj->f09 = obj->f09 + 1;
        PS1_RAM_REF(u8, D_800B55F8) = 0x82;
        obj->f0F = 0;
        Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_rows[0], 0);
        PS1_RAM_REF(u16, D_800B55F2) = Bearing_between_svec((SVECTOR *)&player->pos, (SVECTOR *)&obj->pos);
        obj->f56 = PS1_RAM_REF(u16, D_800B55F2) - 0x800;
        return;
    }
    if (Camera_is_blending() != 0) {
        if (obj->f56 - Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) < 0) {
            if (((Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos) - obj->f56) & 0xFFF) < 0x83) {
                goto track; /* the original's two near tests share one arm; a flag or a duplicated arm changes the layout */
            }
        } else if (((obj->f56 - Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos)) & 0xFFF) < 0x83) {
            goto track;
        }
        obj->f56 = *(u16 *)&obj->f56 + *(u16 *)&obj->fB4; /* PS1-layout: halfword views, the original loads both with lhu */
    } else {
track:
        obj->f56 = Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos);
    }
    if (Stg_distance_3s16(&player->pos, &obj->pos) < 0x80) {
        player->savedFix.x += (s32)((u32)St05_paprika_push_x << 8);
        player->savedFix.z += (s32)((u32)St05_paprika_push_z << 8);
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->f448 = 0xD;
        player->savedRot.y = Bearing_between_svec((SVECTOR *)&player->pos, (SVECTOR *)&obj->pos);
    }
}

/* Advances Paprika's delay counter; at 8, requests stage text entry 4 in slot 0,
 * clears the phase counters after the request and advances the actor state. */
void St05_step_paprika_text_cue(StgRec *obj) {
    u32 counter;

    /* The original sign-extends the incremented byte before comparing it. */
    counter = obj->f0F + 1;
    obj->f0F = counter;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 4 differing lines, size 100 -> 92 B. */
    if ((s8) counter == 8) {
        Moji_start_stage_message(0, 4);
        obj->f0C = 0;
        obj->f0E = 0;
        obj->f0F = 0U;
        obj->f09 = obj->f09 + 1;
    }
}

/* Runs Paprika's timed hop and landing, then steps through the follow-up animation cues. Advances
 * to the handler that signals event 0x641. */
void St05_step_paprika_hop(StgRec *obj) {
    u32 wait_ticks;
    s32 hop_tick;

    wait_ticks = obj->f0F;
    obj->f0F = wait_ticks + 1;
    if (wait_ticks >= 0xAA) {
        hop_tick = obj->f0E + 1;
        obj->f0E = hop_tick;
        switch (*(s8 *)&obj->f0C) {
        case 0:
            /* f46 is stored and read back (not a cached local): a local for it changes 6 lines */
            obj->vel_y = obj->vel_y + obj->accel_y;
            obj->pos.y = obj->pos.y + obj->vel_y;
            if (*(s8 *)&obj->f0E == 0x13) {
                obj->f0D = 2;
                obj->f0C = 1;
                obj->f0E = 0;
                Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_rows[obj->f0D * 2], 0);
            }
            if (*(s8 *)&obj->f0E == 3) {
                obj->vel_y = -0x24;
                obj->accel_y = 8;
            } else if (*(s8 *)&obj->f0E == 11) {
                obj->vel_y = 0;
                obj->accel_y = 0;
                obj->pos.y = Record_height_probe((u8 *)obj);
            }
            break;
        case 1:
            if ((s8)hop_tick == 0xC) {
                D_800B55F8 = 0x83;
                obj->f0D = 2;
                obj->f0C = 2;
                obj->f0E = 0;
                Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_rows[obj->f0D * 2], 0);
            }
            break;
        case 2:
            if ((s8)hop_tick == 0xC) {
                obj->f0D = 3;
                obj->f0C = 3;
                obj->f0E = 0;
                Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_rows[obj->f0D * 2], 0);
            }
            break;
        case 3:
            if ((s8)hop_tick == 6) {
                obj->f0D = 0;
                obj->f0C = 4;
                obj->f0E = 0;
                Actor_anim_select_yaw_pose((u8 *)obj, St05_paprika_anim_rows[obj->f0D * 2], 0);
                obj->f09 = obj->f09 + 1;
            }
            break;
        }
    }
}

/* Paprika scene step: while mask 0x08000000 is clear, advances f09
 * and requests scene flag 0x641 through Sce_flag_set. */
void St05_step_paprika_scene_flag(StgRec *obj) {
    if (!(D_80098A58 & 0x08000000)) {
        obj->f09 = obj->f09 + 1;
        Sce_flag_set(0x641U);
    }
}

/* When Camera_is_blending() is 0: D_800B526D &= 0xDF, f08 = 1, f0E = St05_paprika_pose_ticks[f0D * 2], Scene_mode
 * = 0, D_800C4C48[0] = 0. */
void St05_finish_paprika_scene(StgRec *obj) {
    if (Camera_is_blending() == 0) {
        D_800B526D &= 0xDF;
        obj->f08 = 1;
        obj->f0E = (u8) St05_paprika_pose_ticks[obj->f0D * 2];
        Scene_mode = 0;
        D_800C4C48[0] = 0;
    }
}

void Actor_anim_tick_b(void *rec);
extern u32 St05_paprika_scene_mode_handlers[];

/* Updates Paprika's animation and runs the current scene callback. */
void St05_run_paprika_scene(StgRec *obj) {
    Actor_anim_tick_b(obj);
    PS1_FN(StgFn, St05_paprika_scene_mode_handlers[obj->f09])(obj);
}

/* On the first step, place the actor at the fixed position and
 * heading and start St05_paprika_anim_rows[0]. On subsequent steps, advance
 * the current animation. */
void St05_step_actor_at_fixed_pose(StgRec *actor) {
    u8 next_step;

    if (actor->f09 == 0) {
        actor->f24 = 0x105F0000;
        actor->f1C = 0x07900000;
        Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
        next_step = actor->f09 + 1; /* read before the f56 store, as the original orders it */
        actor->f56 = 0x800;
        actor->f0F = 0;
        actor->f00 |= 2;
        actor->f09 = next_step;
        Actor_anim_select_yaw_pose((u8 *)actor, St05_paprika_anim_rows[0], 0);
        return;
    }
    Actor_anim_tick_b(actor);
}

/* Mode 6 of St05_downtown_contact_actor_handlers (St05_step_downtown_contact_actor's sub-state table): animation 0x14, turns f56 by -0x80 a frame
 * down to 0, then moves along z (f24 += -0x719 << 8 each frame).
 * Switch on f09. Case 0: Actor_anim_select_yaw_pose(rec, 0x14, 0), the halfword at +0xB4 = -0x80, f09++. Case
 * 1: Actor_anim_tick_b(rec); the halfword f56 += the halfword at +0xB4; when the new f56 is <= 0 as
 * an s16: f56 = 0, f48 = -0x719, f09++. Case 2: Actor_anim_tick_b(rec); f24 += f48 << 8;
 * Math_round_fixed_to_s16(&f1C, &pos). */
void St05_step_actor_turn_and_advance_z(StgRec *rec) {
    s32 yaw_sum;
    s32 phase;

    phase = rec->f09;
    switch (phase) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)rec, 0x14, 0);
        *(s16 *)&rec->fB4 = -0x80; /* PS1-layout */
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        Actor_anim_tick_b(rec);
        yaw_sum = *(u16 *)&rec->f56 + *(u16 *)&rec->fB4; /* PS1-layout */
        *(s16 *)&rec->f56 = yaw_sum;
        if ((s32)((u32)yaw_sum << 16) <= 0) {
            *(s16 *)&rec->f56 = 0;
            rec->vel_z = -0x719;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
        Actor_anim_tick_b(rec);
        rec->f24 = rec->f24 + ((u32)(s32)rec->vel_z << 8);
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        break;
    }
}

extern u16 St05_tossed_bounce_speeds[];
void Scene_add_fade_step(s32);

void Actor_anim_unpack_pose(u8 *);

s32 Contact_move_actor(u8 *);

/* Steps actor motion and responds to collision flags.
 * Reads the player and St05_tossed_bounce_speeds motion table; updates the record, player and control globals,
 * and calls movement, sound and effect helpers. The actor's game identity is unknown. */
/* FAKEMATCH(carry-temp, edited body): vertical carries the first bounce-table sample across the gravity and count stores (refused 2026-11-04). */
void St05_step_tossed_bounce(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 vertical;
    s32 hit;
    s32 count;
    StgFx *fx;

    switch ((s8)rec->f0F) {
    case 0:
        Sce_flag_set(0x42);
        Actor_anim_select_yaw_pose((u8 *)rec, 0x16, 0);
        rec->vel_z = (-(rcos(pl->rot.y) * 1024) >> 12);
        rec->vel_x = (-(rsin(pl->rot.y) * 1024) >> 12);
        vertical = St05_tossed_bounce_speeds[0];
        rec->accel_y = 0x80;
        rec->f0E = 0;
        rec->vel_y = vertical;
        rec->f0F++;
        pl->fBD |= 0x20;
        Sound_request_mix_fade(0x10);
        Scene_add_fade_step(3);
        D_800AD146 = 0x64;
        break;
    case 1:
        if (D_80098788 == 0) {
            Sound_queue_command(0xB, 0, 0);
            rec->f0F++;
        }
        break;
    }
    if ((s8)rec->f0F != 0) {
        rec->rot_x = ((u16)rec->rot_x + 0x200);
        rec->f56 = ((u16)rec->f56 + 0x100);
        Actor_anim_step_pose(rec);
        Actor_anim_unpack_pose((u8 *)rec);
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = rec->rot_x;
        Actor_pose_build_yaw((u8 *)rec);
        /* NEEDED: Y uses the updated velocity. Caching f46 changes 15 lines, 784 to 780 bytes. */
        rec->vel_y = ((u16)rec->vel_y + (u16)rec->accel_y);
        rec->f1C = (s32)((u32)rec->f1C + ((u32)(s32)rec->vel_x << 12));
        rec->f24 += (u32)(s32)rec->vel_z << 12;
        rec->f20 += (u32)(s32)rec->vel_y << 12;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    }
    hit = Contact_move_actor((u8 *)rec);
    if (hit != 0) {
        Sound_queue_command_at(0x129, &rec->pos);
        if (hit & 0x1000) {
            /* NEEDED: compare the signed bounce count. Removing the cast changes 16 lines, 784 to 780 bytes. */
            count = (s8)rec->f0E;
            if (count >= 2) {
                rec->f0E++;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->accel_x = 0;
                rec->accel_y = 0;
                rec->f50 = 0;
                rec->rot_x = 0;
                return;
            }
            rec->f0E++;
            /* The signed byte selects a halfword even before this symbol. */
            rec->vel_y = *PS1_P(s16, PS1_A(St05_tossed_bounce_speeds) + (u32)((s32)(s8)rec->f0E * 2));
            rec->vel_x = (rec->vel_x * 1024) >> 12;
            rec->vel_z = (rec->vel_z * 1024) >> 12;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                fx->f1C = rec->pos.x;
                fx->f1E = rec->pos.y;
                fx->f20 = rec->pos.z;
            }
        }
        Contact_reflect_speed(PS1_P(SVECTOR, PS1_A(rec) + 0x44), hit);
    }
    if ((s8)rec->f0E >= 3 && (s8)rec->f0F >= 2) {
        Sce_flag_set(0x642);
        pl->fBD &= 0xDF;
    }
}

/* Starts Paprika at the fixed route position, then moves and turns
 * on the scene timeline. Spawns a trail effect near the actor during
 * movement and advances its animation every frame. */
void St05_step_paprika_turning_trail(StgRec *rec) {
    s8 frame; /* s8 needed: s32 gives 1 differing line (formlint). */
    StgFx *effect;

    if ((s8)rec->f0F == 0x46) {
        *(u16 *)&rec->fB4 = 0x40;
    }
    if (rec->f56 >= 0x401) {
        *(u16 *)&rec->fB4 = 0;
    }
    frame = rec->f0F;
    if (frame == 0) {
        rec->f1C = 0x05430000;
        rec->f20 = 0xFFFF0000;
        rec->f24 = 0x11A00000;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        rec->f56 = 0;
        *(u16 *)&rec->fB4 = 0;
        rec->f0F = rec->f0F + 1;
    } else if (frame >= 0xA) {
        rec->f56 = rec->f56 + *(u16 *)&rec->fB4;
        Actor_move_by_heading((u8 *)rec, 0x500, 0, 0);
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 0x83;
            effect->f3 = 0;
            effect->f1C = (*(u16 *)((u8 *)rec + 0x14) + (rand() & 0x1F)) - 0xF; /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
            effect->f1E = *(u16 *)((u8 *)rec + 0x16) - (rand() & 0xF); /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
            effect->f20 = (*(u16 *)((u8 *)rec + 0x18) + (rand() & 0x1F)) - 0xF; /* PS1-layout: position halfwords at +0x14/+0x16/+0x18 */
        }
    }
    Actor_anim_tick_b(rec);
    rec->f0F = rec->f0F + 1;
}

/* The stage object record the kind handlers of St05_step_phase_object_frame work on, the fields St05_init_kind0_stage_object sets (PS1-layout, offsets in the comments) and its
 * sub-block at +0x328; St05_kind0_object_starts is a table of 8-byte start entries (x, y, z, f56). */
#include "stgpos.h"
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

void Actor_anim_tick_b(void *rec);

/* When f09 is 0: Actor_anim_select_yaw_pose(rec, 0x11, 0), f09++ and returns; otherwise Actor_anim_tick_b(rec). */
void St05_play_paprika_animation_11(StgRec *obj) {
    if (obj->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x11, 0);
        obj->f09 = obj->f09 + 1;
        return;
    }
    Actor_anim_tick_b(obj);
}

/* The distance between two s16 position triples (main's Math_distance_3s16 is the same code).
 * Returns SquareRoot0(dx * dx + dy * dy + dz * dz) for the difference of the two positions. */
u32 Stg_distance_3s16(StgPos *pos, StgPos *other_pos) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = pos->x - other_pos->x;
    dy = pos->y - other_pos->y;
    dz = pos->z - other_pos->z;
    return SquareRoot0((dx * dx) + (dy * dy) + (dz * dz));
}

extern u32 St05_phase_object_handlers[];



s32 Record_height_probe(u8 *);

typedef void St05ObjFn(u8 *, u8 *);

/* The per-step driver of a stage object (PS1-layout: the record's offsets in the code, its sub-block at +0x328). Saves the animation index +0xAC
 * to +0xAD, copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour +0x15E to 0x4210 and the random word +0x32A, and runs
 * the kind handler St05_phase_object_handlers[+8] on the record and the sub-block. Then it steps the animation: with sub-block flag 0x200 or index 1 it
 * restarts it (Actor_anim_select_yaw_pose when the index changed, else Actor_anim_tick_b); otherwise it continues it (Actor_anim_select_no_yaw_pose or Actor_anim_step_pose), puts the
 * halfword +0x54 (or +0x58 when that is zero) into the scratchpad halfwords 0x128/0x12C and runs Actor_pose_build_yaw. It stores the collision flags
 * Contact_move_actor returns in the sub-block (+0x18), sets +0x1C when the height Record_height_probe finds equals +0x16 and none of 0x1000 is set, and
 * starts the effect Nearobj_append_single on +0x180. Matching: the restart branch reads +0xAD and +0xAC again (it is also reached through the 0x200 test,
 * where +0xAC was not read; +0xAC kept in a local there: 2 differing lines), and of the last call's arguments only the ninth is computed into a
 * local first (the ninth written in the call too: 14 lines; the seventh in a local too: 14 lines). Equivalence test (kept):
 * src/pc/functest/st05_St05_step_phase_object_frame.c. */
void St05_step_phase_object_frame(ObjHdr *obj) {
    u8 *rec = (u8 *)obj;
    u8 *sub = rec + 0x328; /* PS1-layout */
    s32 hit;
    s32 anim;
    s16 val; /* s16: the height compare sign-extends the call's result through it (s32: 14 differing lines, 532 vs 536 B) */
    u16 *scratch;

    ((St05Obj *)rec)->prev_anim_id = ((St05Obj *)rec)->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    ((StgRec *)rec)->f15E = 0x4210;
    ((StgRec *)rec)->f32A = rand();
    PS1_FN(St05ObjFn, St05_phase_object_handlers[((St05Obj *)rec)->f08])(rec, sub);
    if ((*(u16 *)sub & 0x200) || ((St05Obj *)rec)->anim_id == 1) { /* PS1-layout: the sub-block's flags, lhu (St05Sub.f00 is signed) */
        if (((St05Obj *)rec)->prev_anim_id != ((St05Obj *)rec)->anim_id) {
            Actor_anim_select_yaw_pose(rec, ((St05Obj *)rec)->anim_id, 0);
        } else {
            Actor_anim_tick_b(rec);
        }
    } else {
        scratch = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x128));
        anim = ((St05Obj *)rec)->anim_id;
        if (((St05Obj *)rec)->prev_anim_id != anim) {
            Actor_anim_select_no_yaw_pose(rec, anim, 0);
        } else {
            Actor_anim_step_pose(rec);
        }
        scratch[0] = *(u16 *)(rec + 0x54); /* PS1-layout */
        val = 0;
        if (((St05Obj *)rec)->rot_x == 0) {
            val = *(u16 *)(rec + 0x58); /* PS1-layout */
        }
        scratch[2] = val;
        Actor_pose_build_yaw(rec);
    }
    ((St05Sub *)sub)->on_ground = 0;
    hit = Contact_move_actor(rec);
    ((St05Sub *)sub)->f18 = hit;
    if (!(hit & 0x1000)) {
        val = Record_height_probe(rec); /* the call first, then the read of +0x16, as the asm */
        if (((St05Obj *)rec)->pos.y == val) {
            ((St05Sub *)sub)->on_ground = 1;
        }
    }
    val = (*(u16 *)sub >> 2) & 0x80;
    /* PS1-layout: the record's +0x180 and +1, the sub-block's +0x20 and +0x10 */
    Nearobj_append_single(rec + 0x180, 0xC0, 0, 0x8000, rec[1], sub + 0x20, *(u16 *)(sub + 0x10) | 0x05880000, 0x800000, val);
    *(s32 *)(sub + 0x20) = 0;
}

extern u8 St05_attack_actor_collision_bounds[];
void Table_lookup_entry_stage(u8 *, u8 *);

extern St05Start St05_kind0_object_starts[];

/* Kind handler 0 of the stage object's step driver St05_step_phase_object_frame (St05_phase_object_handlers[0]), the set-up run: o is the object record, s its sub-block at +0x328. It sets the
 * sub-block's counters, calls Chase_init on +0x28 and the bank wrapper Table_lookup_entry_stage, and fills the record's position (+0x14, from the start entry
 * St05_kind0_object_starts[+0xC], 8 bytes each), its 16.16 copies (+0x1C..+0x24), the colour and the height-derived +0x6E/+0xB0/+0xB2 (the record at +0x2's byte +8, times 16).
 * Matching: the sub-block's four zero words are stored before its two 8s (after them: 6 differing lines, the registers of the call's first two arguments
 * are scheduled differently). Equivalence test (kept): src/pc/functest/st05_St05_init_kind0_stage_object.c. */
void St05_init_kind0_stage_object(u8 *rec, u8 *sub) {
    St05Obj *object = (St05Obj *)rec;
    St05Sub *sub_work = (St05Sub *)sub;
    St05Start *start_entry;
    u32 start_address;
    s32 descriptor_byte;
    s32 health;

    start_address = PS1_A(St05_kind0_object_starts) + (u32)((s32)object->start_index * 8); /* the asm reads +0xC first; the displacement is signed and may lie before the table */
    sub_work->flags = 0xA;
    sub_work->f04 = 0;
    sub_work->f06 = 0;
    sub_work->f08 = 0;
    sub_work->f0C = -1;
    descriptor_byte = PS1_P(u8, PS1_P(u32, D_80098844)[object->kind])[0xA]; /* the asm loads the type record's byte here, before the stores to +0x14, +0x12, +0x20.., which may overwrite it */
    sub_work->near_handle = 0;
    sub_work->f24 = 0;
    sub_work->f18 = 0;
    sub_work->on_ground = 0;
    sub_work->f14 = 8;
    sub_work->f12 = 8;
    start_entry = PS1_P(St05Start, start_address);
    sub_work->f10 = descriptor_byte;
    Chase_init((u8 *)sub_work + 0x28, 0xB, 0); /* PS1-layout */
    object->f00 |= 2;
    Table_lookup_entry_stage((u8 *)object, 0);
    object->scale_xy = 0x02000200;
    object->f15C = 0x200;
    ((s16 *)&object->f15C)[1] = 0x4210;
    object->rot_x = 0;
    object->f56 = start_entry->heading;
    object->rot_z = 0;
    object->pos.x = start_entry->x;
    object->pos.y = start_entry->y;
    object->pos.z = start_entry->z; /* the load-then-store form (user 2026-11-09, carry Q1 2026-11-11): the asm loads start_entry->z here, ahead of the stores below (the start entry may lie anywhere in RAM), and stores it after them */
    object->x32 = (u32)(s32)object->pos.x << 16;
    object->prev_anim_id = 0xFF;
    object->f64 = 0;
    object->anim_id = 0;
    object->y32 = (u32)(s32)object->pos.y << 16;
    object->z32 = (u32)(s32)object->pos.z << 16;
    health = PS1_P(u8, PS1_P(u32, D_80098844)[object->kind])[8] << 4;
    object->collision_bounds = PS1_A(St05_attack_actor_collision_bounds);
    object->f08 = 1;
    object->f09 = 0;
    object->state = 0;
    object->life = health;
    object->life_max = health;
    object->life_prev = health;
}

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
void St05_apply_hit_damage(St05Hit *, St05HitSub *);
void St05_tick_timer_and_test_walk_bounds(u8 *, u16 *);
s32 St05_is_outside_walk_bounds(s16, s16, u32);
void St05_step_turn_angle_ramp(u8 *, u16 *);
void St05_turn_tilt_or_sway(u8 *, u16 *);
void St05_ease_height_to_selected_level(u8 *, u16 *);
typedef void St05PhaseFn(u8 *, u16 *);

/* Updates the phase object's movement, hit state and animation each frame.
 * PS1-layout: phase at +9, phase timer at +0xA, animation at +0xAC and +0xAD, end marker at +0xA7.
 * Runs St05_phase_object_mode_handlers at the current phase and consumes mask 0x01 of the sub-block's flags.
 * Mask 0x200 holds movement and sends phases 0 through 2 straight to phase 3. */
void St05_step_phase_object_modes(u8 *rec, u8 *state_data) {
    u16 *phase_flags = (u16 *)state_data;
    u32 flags_after_handler;

    if (*phase_flags & 2) {
        St05_apply_hit_damage((St05Hit *)rec, (St05HitSub *)phase_flags);
    }
    St05_tick_timer_and_test_walk_bounds(rec, phase_flags);
    if (!(*phase_flags & 0x200)) {
        St05_step_turn_angle_ramp(rec, phase_flags);
        St05_turn_tilt_or_sway(rec, phase_flags);
        St05_ease_height_to_selected_level(rec, phase_flags);
    }
    switch (((St05Obj *)rec)->anim_id) {
    case 0:
        if (*phase_flags & 4) {
            ((St05Obj *)rec)->anim_id = 1;
        }
        if (*phase_flags & 0x400) {
            ((St05Obj *)rec)->anim_id = 2;
        }
        break;
    case 1:
        if ((s8)rec[0xA7] == -1) {
            if (*phase_flags & 4) {
                ((St05Obj *)rec)->anim_id = 1;
                ((St05Obj *)rec)->prev_anim_id = 0xFF;
            } else {
                ((St05Obj *)rec)->anim_id = 0;
            }
        }
        if (*phase_flags & 0x400) {
            ((St05Obj *)rec)->anim_id = 2;
        }
        break;
    case 2:
        if ((s8)rec[0xA7] == -1) {
            ((St05Obj *)rec)->anim_id = 3;
        }
        break;
    }
    PS1_FN(St05PhaseFn, St05_phase_object_mode_handlers[((St05Obj *)rec)->f09])(rec, phase_flags);
    flags_after_handler = *phase_flags;
    if (flags_after_handler & 1) {
        switch (((St05Obj *)rec)->f09) {
        case 0:
            if (flags_after_handler & 0x200) {
                ((St05Obj *)rec)->f09 = 3;
            } else {
                ((St05Obj *)rec)->f09 = 1;
            }
            break;
        case 1:
            if (flags_after_handler & 0x200) {
                ((St05Obj *)rec)->f09 = 3;
            } else {
                ((St05Obj *)rec)->f09 = 2;
            }
            break;
        case 2:
            if (flags_after_handler & 0x200) {
                ((St05Obj *)rec)->f09 = 3;
            } else {
                ((St05Obj *)rec)->f09 = 1;
            }
            break;
        case 3:
            ((St05Obj *)rec)->f08 = 2;
            ((St05Obj *)rec)->f09 = 0;
            break;
        }
        *(u16 *)(rec + 0xA) = 0;
        *phase_flags &= 0xFFFE;
    }
}

s32 Sound_queue_command_at(s32, StgPos *);

/* Applies the damage word of the sub-block to the object: with a nonzero amount (low 24 bits of +0x20) and a hurting kind (0x18000000) the hit points +0x6E go down by the
 * amount (the old value to +0xB2; at or below zero the flags get bit 9 and bit 0 set, bits 1, 5, 6 and 7 cleared), the effect 0xA0 starts at the position and the colour +0x15E
 * becomes 0x7FFF; a nonzero amount of another kind starts the effect 0xA3; either way flag bit 2 is set. With a zero amount flag bit 2 is cleared. */
void St05_apply_hit_damage(St05Hit *o, St05HitSub *s) {
    u32 w = s->damage;
    u32 amount = w & ((1U << 24) - 1); /* the low 24 bits */
    u32 f;

    if (amount != 0) {
        if (w & 0x18000000) {
            o->life_prev = o->life;
            o->life -= amount;
            if ((s32)((u32)o->life << 16) <= 0) {
                s->flags = (s->flags & 0xFF1D) | 0x201;
            }
            Sound_queue_command_at(0xA0, &o->pos);
            o->colour = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &o->pos);
        }
        f = s->flags | 4;
    } else {
        f = s->flags & 0xFFFB;
    }
    s->flags = f;
}

/* A stage object's timer and turn test (PS1-layout: s the flag halfword of the sub-block, +6 a signed counter; bit 0x10 = counting down, 8 = waiting for the turn): while bit 0x10 is
 * set the counter runs down by one per frame and the rest waits; at zero the bit is cleared. With bit 8 set, St05_is_outside_walk_bounds is asked about the position (x +0x14, z +0x18) and the
 * facing ((angle +0x56 + 0x200) & 0xFFF in quarters), and a non-zero answer clears the bit. */
void St05_tick_timer_and_test_walk_bounds(u8 *rec, u16 *s) {
    u32 f = s[0];
    s32 a;
    s16 c; /* the counter's own s16 type: an s32 local changes 14 lines (176 -> 172 B) */

    if (f & 0x10) {
        c = s[3];
        if (c > 0) {
            s[3] = c - 1;
            return;
        }
        s[0] = f & 0xFFEF;
    }
    if (s[0] & 8) {
        a = (((StgRec *)rec)->f56 + 0x200) & 0xFFF;
        if (St05_is_outside_walk_bounds(((StgRec *)rec)->pos.x, ((StgRec *)rec)->pos.z, a / 0x400)) {
            s[0] &= 0xFFF7;
        }
    }
}

/* Is the point (x, z) outside the box the object may walk in when it faces the quarter d (0..3, from St05_tick_timer_and_test_walk_bounds)? Returns 1 outside, 0 inside (and for any other d). The
 * plane is cut at x = 0x200 and z = 0x1000 into three regions with their own limits (x -0x848 / 0x200..0x1A00, z 0x1000..0x20B4 / below -0x200); the quarters pick which limits
 * count. Matching: a switch per region, `if (a || b) return 1; break;` per case and one `return 0` at the end. */
s32 St05_is_outside_walk_bounds(s16 x, s16 z, u32 d) {
    if (x < 0x200) {
        switch ((s16)d) {
        case 0:
            if (x < -0x848 || z < 0x1000) {
                return 1;
            }
            break;
        case 1:
            if (x < -0x848 || z < 0x1000 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 2:
            if (x < -0x848 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 3:
            if (z < 0x1000 || z >= 0x20B5) {
                return 1;
            }
            break;
        default:
            break;
        }
    } else if (z > 0x1000) {
        switch ((s16)d) {
        case 0:
            if (x >= 0x1A01) {
                return 1;
            }
            break;
        case 1:
            if (z >= 0x20B5) {
                return 1;
            }
            break;
        case 2:
            if (x >= 0x1A01 || z >= 0x20B5) {
                return 1;
            }
            break;
        case 3:
            if (x >= 0x1A01 || z >= 0x20B5) {
                return 1;
            }
            break;
        default:
            break;
        }
    } else {
        switch ((s16)d) {
        case 0:
            if (x < 0x200 || x >= 0x1A01 || z < -0x200) {
                return 1;
            }
            break;
        case 1:
            if (z < -0x200) {
                return 1;
            }
            break;
        case 2:
            if (x < 0x200 || x >= 0x1A01) {
                return 1;
            }
            break;
        case 3:
            if (x >= 0x1A01 || z < -0x200) {
                return 1;
            }
            break;
        default:
            break;
        }
    }
    return 0;
}

void Stg_spawn_effect_pair_below(StgRec *, u16 *);

/* A stage object's turn (PS1-layout: s the flag halfword of the sub-block, +8 a halfword counter; bit 0x80 = turning, 0x100 = turned, 0x800 = effect started; rec +0xAC the
 * animation index, f54 the turn angle, f80 a 16.16 height): the animation index 1 clears bit 0x80; while it is set the angle runs up by 0x20 to 0x200 (then bit 0x100) and the
 * counter +8 counts, Stg_spawn_effect_pair_below every fourth step; when not, +8 and bit 0x100 are cleared and the angle runs down by 0x20 to 0. A height up to 0x8FFFF starts the effect 0x150
 * once (bit 0x800); above 0x240000 the bit is cleared. */
void St05_step_turn_angle_ramp(u8 *rec, u16 *s) {
    if (rec[0xAC] == 1) {
        s[0] &= 0xFF7F;
    }
    if (s[0] & 0x80) {
        if (s[0] & 0x100) {
            if (!(s[4] & 3)) {
                Stg_spawn_effect_pair_below((StgRec *)rec, s);
            }
            s[4] = s[4] + 1;
        } else {
            if (((StgRec *)rec)->rot_x >= 0x200) {
                ((StgRec *)rec)->rot_x = 0x200;
                s[0] |= 0x100;
            } else {
                ((StgRec *)rec)->rot_x += 0x20;
            }
        }
    } else {
        s[4] = 0;
        s[0] &= 0xFEFF;
        if (((StgRec *)rec)->rot_x > 0) {
            ((StgRec *)rec)->rot_x -= 0x20;
        }
    }
    if ((u32)((StgRec *)rec)->f80 <= 0x8FFFF) {
        if (!(s[0] & 0x800)) {
            s[0] |= 0x800;
            Sound_queue_command_at(0x150, &((StgRec *)rec)->pos);
        }
    }
    if ((u32)((StgRec *)rec)->f80 > 0x240000) {
        s[0] &= 0xF7FF;
    }
}

/* Spawns two kind-0x24 records (pool Pool_take_class60_actor) 0xC80 ahead of the record, 0x1900 below it (Offset_rotate_y's
 * vertical argument: positive Y is down) and 0x480 to either side, turned by the heading f56; f44/f48 come from a 0x600
 * forward vector (Math_round_fixed_to_s16) and f46 = 0x6000. Sound 0xD0 when either came out. Called every fourth tick by St05_step_turn_angle_ramp. */
void Stg_spawn_effect_pair_below(StgRec *rec, u16 *unused) {
    s32 forward[4];
    StgPosArr angles;
    StgPos32 offset;
    StgRec *first;
    StgRec *second;
    s32 spawned = 0;

    Offset_rotate_y(forward, rec->f56, 0x600, 0, 0);
    Math_round_fixed_to_s16(forward, angles.values);
    first = (StgRec *)Pool_take_class60_actor();
    if (first != NULL) {
        first->f00 = 3;
        first->f02 = 1;
        first->f04 = 0;
        first->f0F = 0x24;
        Offset_rotate_y((s32 *)&offset, rec->f56, 0xC80, 0x1900, 0x480);
        ((StgMove *)first)->fix = offset;
        ((StgMove *)first)->fix.x += rec->f1C;
        ((StgMove *)first)->fix.y += rec->f20;
        ((StgMove *)first)->fix.z += rec->f24;
        Math_round_fixed_to_s16(((StgMotionArr *)first)->fix.values, ((StgMotionArr *)first)->pos.values);
        first->vel_x = (u32)(s32)angles.point.x << 8;
        first->vel_y = 0x6000;
        first->vel_z = (u32)(s32)angles.point.z << 8;
        spawned = 1;
        first->f4A = 0;
        first->f50 = 0;
        first->accel_y = 0;
        first->accel_x = 0;
    }
    second = (StgRec *)Pool_take_class60_actor();
    if (second != NULL) {
        second->f00 = 3;
        second->f02 = 1;
        second->f04 = 0;
        second->f0F = 0x24;
        Offset_rotate_y((s32 *)&offset, rec->f56, 0xC80, 0x1900, -0x480);
        ((StgMove *)second)->fix = offset;
        ((StgMove *)second)->fix.x += rec->f1C;
        ((StgMove *)second)->fix.y += rec->f20;
        ((StgMove *)second)->fix.z += rec->f24;
        Math_round_fixed_to_s16(((StgMotionArr *)second)->fix.values, ((StgMotionArr *)second)->pos.values);
        second->vel_x = (u32)(s32)angles.point.x << 8;
        second->vel_y = 0x6000;
        second->vel_z = (u32)(s32)angles.point.z << 8;
        spawned = 1;
        second->f4A = 0;
        second->f50 = 0;
        second->accel_y = 0;
        second->accel_x = 0;
    }
    if (spawned != 0) {
        /* second is NULL when only the first spawn succeeded: the original passes second + 0x14 unchecked (RAM 0x14; m7-sanplay1) */
        Sound_queue_command_at(0xD0, &PS1_LOW_IF_NULL(StgMove, (StgMove *)second)->pos);
    }
}

extern s16 St05_sway_lean_angles[36];

/* A stage object's sway (PS1-layout: s the flag halfword of the sub-block, +2 a halfword whose bits 4..5 are the rest frame, +0xC a signed frame counter, -1 = settling; rec f56
 * the yaw, f58 the lean): bit 0x40 / 0x20 turns the yaw by +0x20 / -0x20 (mod 0x1000) and leans it down to -0x80 / up to 0x80 in steps of 8, counter = -1; otherwise, counter -1: the
 * lean settles to 0 by 8, then the counter is the rest frame; else the lean follows the table St05_sway_lean_angles[counter % 36] and the counter runs up (mod 0x8000). */
void St05_turn_tilt_or_sway(u8 *rec, u16 *s) {
    u32 f = s[0];

    if (f & 0x40) {
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 + 0x20) & 0xFFF;
        if (((StgRec *)rec)->rot_z >= -0x7F) {
            ((StgRec *)rec)->rot_z -= 8;
        }
        *(s16 *)&s[6] = -1;
    } else if (f & 0x20) {
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 - 0x20) & 0xFFF;
        if (((StgRec *)rec)->rot_z < 0x80) {
            ((StgRec *)rec)->rot_z += 8;
        }
        *(s16 *)&s[6] = -1;
    } else if ((s16)s[6] == -1) {
        if (((StgRec *)rec)->rot_z != 0) {
            if (((StgRec *)rec)->rot_z > 0) {
                ((StgRec *)rec)->rot_z -= 8;
            } else {
                ((StgRec *)rec)->rot_z += 8;
            }
            if (((StgRec *)rec)->rot_z != 0) {
                return;
            }
        }
        s[6] = (s[1] >> 4) & 3;
    } else {
        ((StgRec *)rec)->rot_z = St05_sway_lean_angles[(s16)s[6] % 36];
        s[6] = (s[6] + 1) & 0x7FFF;
    }
}

void Math_round_fixed_to_s16(s32 *, s16 *);
s32 Map_probe_floor(u8 *, s32 *, s32, u32);

/* A stage object's bob toward the floor (PS1-layout: s the flag halfword of the sub-block, +0x12 / +0x14 the speeds down / up): Offset_rotate_y turns the offset (0, 0x300 with bits 0x60,
 * else 0x1800) by the yaw f56 (+0x80 with bits 0x60) into a vector, which is added to the 16.16 position (x +0x1C, z +0x24) and rounded to the halfword point `pos`; the height probe
 * Map_probe_floor (the vector St05_attack_actor_collision_bounds) then picks the limit -0x340 (floor at or above -0x27F) or -0x4C0, and the height pos.y (+0x16) moves toward it: down by the speed +0x12
 * (which grows by 8 up to 0x18 while moving, +0x14 reset to 8) or up by +0x14 (likewise), never past the limit; at the limit both speeds are 8. +0x20 = height << 16. The offset
 * function takes the yaw as a word (the asm passes yaw + 0x80 without narrowing it) and halfword offsets (Offset_rotate_y narrows them itself); the probe's last argument is the all-ones mask 0xFFFF. */
#define SW ((StgRec *)rec)
void St05_ease_height_to_selected_level(u8 *rec, u16 *s) {
    s32 off[4];
    s16 pos[4];
    s16 lim; /* a halfword: as an s32 the function differs in 7 lines, size 432 -> 428 B (formlint) */
    s32 h;

    if (s[0] & 0x60) {
        Offset_rotate_y(off, SW->f56 + 0x80, 0x300, 0, 0);
    } else {
        Offset_rotate_y(off, SW->f56, 0x1800, 0, 0);
    }
    off[0] += SW->f1C;
    off[2] += SW->f24;
    Math_round_fixed_to_s16(off, pos);
    h = Map_probe_floor((u8 *)pos, (s32 *)St05_attack_actor_collision_bounds, 0, 0xFFFF);
    lim = -0x4C0;
    if (h >= -0x27F) {
        lim = -0x340;
    }
    if (SW->pos.y > lim) {
        if ((s16)s[9] < 0x18) {
            s[9] = s[9] + 8;
        }
        s[10] = 8;
        SW->pos.y = (u16)SW->pos.y - s[9];
        if (SW->pos.y < lim) {
            SW->pos.y = lim;
        }
    } else if (SW->pos.y < lim) {
        if ((s16)s[10] < 0x18) {
            s[10] = s[10] + 8;
        }
        s[9] = 8;
        SW->pos.y = (u16)SW->pos.y + s[10];
        if (SW->pos.y > lim) {
            SW->pos.y = lim;
        }
    } else {
        s[10] = 8;
        s[9] = 8;
    }
    SW->f20 = (u32)(s32)SW->pos.y << 16;
}
#undef SW

s32 Bearing_between_vec(VECTOR *a, VECTOR *b);

/* Whether the object faces the player: 1 if its yaw f56 is within 0x50 of the bearing from its fixed position (+0x1C) to the player's, else 0.
 * The difference goes through an abs()-style ternary that evaluates its argument in the test and again in the chosen arm, so the original calls
 * Bearing_between_vec twice on either execution path (three static call sites; caching one bearing result changes 34 listing lines and shrinks the function from 172 to 108 bytes). The twin st0b:Stg_actor_faces_player has the same bytes. */
s32 Stg_actor_faces_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    VECTOR *pos = (VECTOR *)&((StgMove *)rec)->fix; /* the 16.16 position, as the player's fix beside it */

    if ((rec->f56 - Bearing_between_vec(pos, (VECTOR *)&pl->fix) < 0
             ? Bearing_between_vec(pos, (VECTOR *)&pl->fix) - rec->f56
             : rec->f56 - Bearing_between_vec(pos, (VECTOR *)&pl->fix)) < 0x50) {
        return 1;
    }
    return 0;
}

extern s16 D_800BBCF8[];

/* Entry 0 of the phase table St05_phase_object_mode_handlers (run by St05_step_phase_object_modes): the object bobs up and down until flag 0x610 is set, then
 * settles at -0x400 and asks for phase 1. A stage object's phase-0 handler (PS1-layout: s the flag halfword of the sub-block, +4 a halfword step counter): while the flag 0x610 is clear the height pos.y (+0x16) follows the
 * sine table D_800BBCF8 (a 2-byte stride, the counter's low six bits) times 3 / 0x200 below -0x400 and the counter runs up; when it is set the height is -0x400, the counter 0 and
 * the sub-block's bit 0 is set. +0x20 = height << 16. */
void Stg_obj_phase0_step(u8 *rec, u16 *s) {
    if (Sce_flag_test(0x610) == 0) {
        ((StgRec *)rec)->pos.y = ((D_800BBCF8[s[2] & 0x3F] * 3) >> 9) - 0x400;
        s[2] = s[2] + 1;
    } else {
        ((StgRec *)rec)->pos.y = -0x400;
        s[2] = 0;
        s[0] |= 1;
    }
    ((StgRec *)rec)->f20 = (u32)(s32)((StgRec *)rec)->pos.y << 16;
}

void Chase_reset(u8 *);

/* A stage object's phase-1 handler (entry 1 of the phase table St05_phase_object_mode_handlers, run by St05_step_phase_object_modes; PS1-layout: s the flag halfword of the sub-block, +2 a seed, +4 a halfword step counter, +0x28 a work block).
 * rec +0xA counts calls: the first one sets the counter to seed % 40 + 0x5A. */
void Stg_obj_phase1_step(u8 *rec, u16 *s) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 r;

    if (((StgRec *)rec)->state == 0) {
        s[2] = (s16)s[1] % 40 + 0x5A;
        ((StgRec *)rec)->state++;
    }
    if (s[0] & 8) {
        r = Chase_step_toward_player((u8 *)s + 0x28, rec); /* PS1-layout */
        Actor_move_by_heading(rec, 0x200, 0, 0);
        if (!(s[0] & 0x10)) {
            if (r == 0) {
                if ((s16)s[2] < 0) {
                    s[0] &= 0xFF7F;
                    /* the (s16) cast is the original's shift pair on the result: without it 4 lines differ and the function is 424 B, not 428 */
                    if ((s16)Bearing_step_yaw((SVECTOR *)&((StgRec *)rec)->pos, (SVECTOR *)&pl->pos, ((StgRec *)rec)->f56, 0x800) > 0) {
                        s[0] |= 0x41;
                    } else {
                        s[0] |= 0x21;
                    }
                }
            } else {
                s[0] |= 0x80;
            }
        }
        if (!(s[0] & 0x80)) {
            s[2]--;
        }
    } else {
        Chase_reset((u8 *)s + 0x28); /* PS1-layout */
        Actor_move_by_heading(rec, 0xC0, 0, 0);
        s[0] &= 0xFF7F;
        if (s[1] & 1) {
            s[0] |= 0x41;
        } else {
            s[0] |= 0x21;
        }
    }
}

/* A stage object's phase-2 handler (entry 2 of the phase table St05_phase_object_mode_handlers, run by St05_step_phase_object_modes; PS1-layout: s the flag halfword of the sub-block, +2 a seed, +4 a halfword countdown, +6 a halfword, +0x28 a work block).
 * The first call sets the countdown to (seed & 0x1F) + 0x40. With flag bit 3 the object ends the phase (flags: bits 5 and 6 cleared, bit 0 set) when it faces the player or the
 * countdown is 0; without it, when the countdown is 0 it sets +6 = 0x20 and the flags bits 5 and 6 cleared, bits 0, 3 and 4 set. The countdown goes down once a call. */
void Stg_obj_phase2_step(u8 *rec, u16 *s) {
    if (((StgRec *)rec)->state == 0) {
        s[2] = (s[1] & 0x1F) + 0x40;
        ((StgRec *)rec)->state++;
    }
    Actor_move_by_heading(rec, 0xC0, 0, 0);
    if (s[0] & 8) {
        Chase_step_toward_player((u8 *)s + 0x28, rec); /* PS1-layout */
        if (Stg_actor_faces_player((StgRec *)rec) != 0 || ((s16 *)s)[2] == 0) {
            s[0] = (s[0] & 0xFF9F) | 1;
        }
    } else {
        Chase_reset((u8 *)s + 0x28); /* PS1-layout */
        if (((s16 *)s)[2] == 0) {
            s[3] = 0x20;
            s[0] = (s[0] & 0xFF9F) | 0x19;
        }
    }
    s[2]--;
}
