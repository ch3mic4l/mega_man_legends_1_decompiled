/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "gamehelpers.h"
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

/* The vector at index n of the record's f180 table, n a halfword the record holds (muzzle_index: the game sets 3 or 5, the asm takes any value and the test feeds -2..5): the address is the record's +0x180 plus a
 * signed byte displacement of 8 * n, which stays inside the record, not a pointer formed from the array outside its bounds. */
#define F180_AT(obj, n) ((SVECTOR *)((u8 *)(obj) + 0x180 + (s32)(n) * 8)) /* PS1-layout */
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
extern u32 St05_chase_substate_handlers[];
extern u32 St05_pair_action_on;
extern u32 St05_pair_check_delay;
/* Entry 1 of the mode table St05_actor_and_companion_handlers (the same step as St05_step_attack_mode_reset, with a hand-over of the sub-state at the end): the flags bit 8 of the sub-record at +0x328 is set when Chase_step_toward_player_with_yaw
 * (the block at +0x34C, the object, the heading +0x56) says so and cleared otherwise, and the sub-state routine St05_chase_substate_handlers[f09] runs. When it left bit 0 of the flags set, the next sub-state is
 * chosen from the one just done: sub-states 0, 6 and 8 (7 first sets St05_pair_action_on = 0 and St05_pair_check_delay = 0xF0) go to 6 when bit 0 of the byte +0xE, bit 8 of the flags or bit 0 of the byte +0xF is
 * set (that bit 0 of +0xF is then cleared), else back to 0; 1 and 3 go to 3 under the same condition (bit 0 of +0xF cleared), else to 1; any other sub-state keeps its number. The halfword
 * +0xA is cleared and bit 0 of the flags too. The two counters at sub-record +0xA and +0x38 count down to 0. */
void St05_step_chase_mode(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    u32 state;

    if (Chase_step_toward_player_with_yaw((u8 *)obj + 0x34C /* PS1-layout */, (u8 *)obj, obj->f56)) {
        sub->flags |= 0x100;
    } else {
        sub->flags &= 0xFEFF;
    }
    /* NEEDED (formlint): f09 read here and by the switch below; cached, 33 differing lines, size 460 -> 464 B. */
    PS1_FN(StgFn, St05_chase_substate_handlers[obj->f09])(obj);
    if (sub->flags & 1) {
        switch (obj->f09) {
        case 7:
            St05_pair_action_on = 0;
            St05_pair_check_delay = 0xF0;
        case 0:
        case 6:
        case 8:
            if ((obj->f0E & 1) || (sub->flags & 0x100) || (obj->f0F & 1)) {
                state = 6;
                obj->f09 = state;
                obj->f0F &= 0xFE;
            } else {
                obj->f09 = 0;
            }
            break;
        case 1:
        case 3:
            /* matching form: each arm stores f09 and clears f0F bit 0 itself; hoisting the clear after the if, or sharing the sub-state in a variable, loses MATCH (tried, as in the 0/6/8 arm) */
            if ((obj->f0E & 1) || (sub->flags & 0x100) || (obj->f0F & 1)) {
                obj->f09 = 3;
                obj->f0F &= 0xFE;
            } else {
                obj->f09 = 1;
                obj->f0F &= 0xFE;
            }
            break;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        sub->flags &= 0xFFFE;
    }
    if (sub->timer != 0) {
        sub->timer--;
    }
    if (sub->shot_cooldown != 0) {
        sub->shot_cooldown--;
    }
}

/* The attack mode of the chasing object: it runs the sub-state (throw, shoot, tracking fire, ...) and goes back to sub-state 1
 * when one is done. Entry 5 of the mode table St05_actor_and_companion_handlers (the mode of the objects whose table entry has bit 2 in its byte +0xF): the step of the sub-record at +0x328 by sub-state. It sets bit 8 of the
 * sub-record's flags when Chase_step_toward_player_with_yaw (the block at +0x34C, the object, the heading +0x56) says so and clears it otherwise, runs the sub-state routine St05_chase_substate_handlers[f09], and when the
 * routine left bit 0 of the flags set it goes back to sub-state 1 (halfword +0xA cleared, bit 0 cleared). The two counters at sub-record +0xA and +0x38 count down to 0. */
void St05_step_attack_mode_reset(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */

    if (Chase_step_toward_player_with_yaw((u8 *)obj + 0x34C /* PS1-layout */, (u8 *)obj, obj->f56)) {
        sub->flags |= 0x100;
    } else {
        sub->flags &= 0xFEFF;
    }
    PS1_FN(StgFn, St05_chase_substate_handlers[obj->f09])(obj);
    if (sub->flags & 1) {
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        sub->flags &= 0xFFFE;
    }
    if (sub->timer != 0) {
        sub->timer--;
    }
    if (sub->shot_cooldown != 0) {
        sub->shot_cooldown--;
    }
}

/* St05_free_actor_and_companion, mode 2 of the stage object's mode table St05_actor_and_companion_handlers: gives the object's pool slot back and then the slot of the object linked at +0x36C. The link is 0 when the allocation
 * of that companion failed (the pool was full); the original then still runs Pool_defer_class20_free on address 0 (PS1_P_LOW, as the companion update in Stg_update_actor_and_companion does). */
void St05_free_actor_and_companion(StgRec *obj) {
    Pool_defer_class20_free((u8 *)obj);
    Pool_defer_class20_free(PS1_P_LOW(u8, *(u32 *)((u8 *)obj + 0x36C))); /* PS1-layout: the link word at +0x36C (the member f36C is two bytes wide) */
}

/* Calls St05_turn_to_point_ahead_of_linked_object(rec). */
void St05_turn_to_point_ahead_of_linked_object_2264(StgRec *obj) {
    St05_turn_to_point_ahead_of_linked_object(obj);
}

extern s16 St05_turn_ahead_point[4];
extern s32 St05_turn_ahead_fix[4];
/* The work of sub-state 0 of St05_chase_substate_handlers (St05_turn_to_point_ahead_of_linked_object_2264 calls it): the approach of the stage object to the object linked at +0x35C, by its own state +0xA. State 0
 * (first frame): state 1, animation 0, the halfword +0x330 cleared and the countdown at sub-record +4 set to 0x20; the target's 16-bit position (+0x14) and its fixed-point words (+0x1C..+0x28)
 * go to the scratch globals St05_turn_ahead_point / St05_turn_ahead_fix, Position_add_rotated_offset moves that position by 0x100 along the target's heading +0x56, and the turn rate +0x66 is the heading to the target
 * (Bearing_step_yaw from the object to the scratch position, limit 0x800) divided by 32. State 1: the countdown at sub-record +4 steps down; while it is not negative the heading +0x56 turns
 * by +0x66, else the object goes to state 2 and takes the heading of the near-object entry at sub-record +0x34. State 2: only the last test. Last (states 0 to 2): bit 0 of the sub-record's
 * flags is set when bit 8 of the flags or bit 0 of +0xF or bit 0 of +0xE is set. */
void St05_turn_to_point_ahead_of_linked_object(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */

    switch (obj->state) {
    case 0:
        obj->state++;
        obj->anim_id = 0;
        obj->f330 = 0;
        obj->f32C = 0x20;
        /* matching form: the link word at +0x35C is loaded again at each of the three uses below, not kept in a local pointer; a target-pointer local loses MATCH (the original reloads it) */
        *(St05P8 *)St05_turn_ahead_point = *(St05P8 *)(PS1_P(u8, *(u32 *)((u8 *)obj + 0x35C)) + 0x14); /* PS1-layout: the link is a word (StgRec types its low half f35C) */
        *(St05P16 *)St05_turn_ahead_fix = *(St05P16 *)(PS1_P(u8, *(u32 *)((u8 *)obj + 0x35C)) + 0x1C); /* PS1-layout */
        Position_add_rotated_offset(St05_turn_ahead_point, St05_turn_ahead_fix, *(s16 *)(PS1_P(u8, *(u32 *)((u8 *)obj + 0x35C)) + 0x56), 0x100, 0, 0); /* PS1-layout */
        obj->f66 = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)St05_turn_ahead_point, obj->f56, 0x800) >> 5;
        /* fallthrough */
    case 1:
        if ((s16)(sub->f4.h = sub->f4.h - 1) < 0) {
            obj->state++;
            obj->f56 = PS1_P(StgRec, sub->near_entry)->f56;
        } else {
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        }
        /* fallthrough */
    case 2:
        if ((sub->flags & 0x100) || (obj->f0F & 1) || (obj->f0E & 1)) {
            sub->flags |= 1;
        }
        break;
    }
}

extern u32 St05_paired_throw_object;
void Actor_move_by_heading(u8 *, s32, s32, s32);
u8 *Pool_take_small_effect(void);
/* Starts the throw animation and releases the linked companion when the countdown reaches 0x2B.
 * On expiry it tries to spawn a follow-up effect and may release the source actor. A full
 * companion pool leaves a zero link, which the original follows into low RAM (PS1_P_LOW). */
void Stg_step_companion_throw(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    u16 heading; /* NEEDED: `heading` stays u16: as u32 or s32 it changes 1 differing line */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0xA;
        heading = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x35C))->f56; /* PS1-layout */
        obj->f32C = 0x3C;
        obj->f330 = 0;
        sub->flags |= 0x40;
        obj->f56 = heading;
        Contact_clear_carry_links(PS1_A(obj));
        PS1_P_LOW(u8, *(u32 *)((u8 *)obj + 0x36C))[9] = 0xF; /* PS1-layout */
    case 1:
        if (sub->f4.h == 0x2B) {
            sub->flags &= 0xFF7F;
            PS1_P_LOW(StgRec, sub->companion)->f08 = 0;
            PS1_P_LOW(StgRec, sub->companion)->f03 = 1;
            PS1_P_LOW(StgRec, sub->companion)->f04 = 1;
            PS1_P_LOW(StgRec, sub->companion)->f56 = PS1_P(StgRec, sub->near_entry)->f56;
            *(St05P8 *)&PS1_P_LOW(StgRec, sub->companion)->pos = *(St05P8 *)&obj->f180[1]; /* PS1-layout */
            PS1_P_LOW(StgRec, sub->companion)->f1C = (u32)PS1_P_LOW(StgRec, sub->companion)->pos.x << 16;
            PS1_P_LOW(StgRec, sub->companion)->f20 = (u32)PS1_P_LOW(StgRec, sub->companion)->pos.y << 16;
            PS1_P_LOW(StgRec, sub->companion)->f24 = (u32)PS1_P_LOW(StgRec, sub->companion)->pos.z << 16;
            Actor_move_by_heading(PS1_P_LOW(u8, sub->companion), -0x300, -0x400, 0);
            Sound_queue_command_at(0xE4, &obj->pos);
        }
        sub->f4.h--;
        if (sub->f4.h < 0) {
            if (obj->f0F & 0x40) {
                PS1_P(u8, St05_paired_throw_object)[9] = 3;
                ((StgStateHw *)PS1_P(u8, St05_paired_throw_object))->state_f0B = 0;
                *(St05P8 *)(PS1_P(u8, St05_paired_throw_object) + 0x14) = *(St05P8 *)&obj->pos; /* PS1-layout */
                *(St05P16 *)(PS1_P(u8, St05_paired_throw_object) + 0x1C) = *(St05P16 *)((u8 *)obj + 0x1C); /* PS1-layout: the four words at 0x1C..0x28 */
            }
            sub->fx = PS1_A(Pool_take_small_effect());
            if (sub->fx != 0) { /* NEEDED: `sub->f4C` reread x5: one cached local changes 67 differing lines, size 648 -> 636 B */
                *PS1_P(u8, sub->fx) = 5;
                PS1_P(StgRec, sub->fx)->f02 = 0x80;
                PS1_P(StgRec, sub->fx)->f03 = 0x42;
                *(St05P8 *)(PS1_P(u8, sub->fx) + 0x38) = *(St05P8 *)&obj->f180[0]; /* PS1-layout */
            }
            if (sub->flags & 0x200) {
                Pool_defer_class20_free((u8 *)obj);
            }
            obj->f0F = 0;
            obj->f00 &= 0xFC;
        }
        break;
    }
}

extern u32 St05_paired_companions[];
extern u32 St05_paired_companion_1;
extern u32 St05_paired_companion_2;
extern s32 St05_shooting_turn_kind;
extern u8 St05_turn_shoot_delays[];
extern u8 Player_work[];
/* Sub-state 3 of the sub-record at +0x328 (St05_chase_substate_handlers[3], f09 = 3; the part that turns toward the player and drops a shot): the sub-record's word +0x54 is set to the address
 * of the player's record every frame. State 0 starts it: state 1, counter +8 cleared, flags bit 2, Chase_reset on the block at sub-record +0x24, the halfword +6 set to 0x5A, and bit 0 of the byte +0xF
 * of the three objects St05_paired_companions / St05_paired_companion_1 / St05_paired_companion_2 set. State 1 picks the side: the turn (Bearing_step_yaw from the object to the player's position +0x14, limit 0x800) decides between the
 * vector index 3 (negative; the pitch angle is the halfword at sub-record +0x40) and 5 (the one at +0x42), whose address goes to +0x3C. State 2 turns the heading +0x56 (limit 0x20) and that pitch angle (Bearing_step_pitch,
 * limit 0x10) toward the vector at +0x3E8 of the player's record; when sub-record +0x38 is 0 and both turns came to less than their limits, state 3 and the countdown +4 is read from the byte table St05_turn_shoot_delays
 * by the byte +3. State 3 keeps turning the pitch; when St05_shooting_turn_kind equals the byte +3, +0x38 is 0 and +0x80 is below 0xC80000, a shot object (Pool_take_class60_actor: byte +0 = 1, +2 = 0x2E, +3 = 0x40 or 0x41
 * by the side, the heading and the pitch angle plus 0x400 as +0x64 / +0x66, the vector copied as its position and as its 16.16 position, sound 0xE3) is made and +0x38 set to 5; then the countdown
 * +4 runs out, and either state 4 comes (+4 = 0x1E) or, when St05_shooting_turn_kind is another number, the flags bit 0 is set and the byte +0xF bit 0 cleared. State 4 counts +4 down and, below 0, sets the flags bit 0, steps
 * St05_shooting_turn_kind modulo 3 and clears the byte +0xF bit 0. Named Stg_turn_shoot_substate since m7-swfix16 (from the behaviour: it turns a vector of the object toward the player and drops a shot; which stage object this is
 * is not known). Matching: the shot's byte +3 is stored in each branch of an if/else on the side (each branch reads the shot's address +0x50 again);
 * from a local after the if, the FUNCTIONAL form: 18 differing lines, 1156 vs 1164 B. Equivalence test (kept): src/pc/functest/st05_Stg_turn_shoot_substate.c. */
void Stg_turn_shoot_substate(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;
    u16 pitch; /* u16: the turn's result is truncated where the asm keeps it (s32 or u32: 21 differing lines, 1160 vs 1164 B) */
    u16 *ang;

    sub->player = PS1_A(Player_work);
    switch (obj->state) {
    case 0:
        obj->state = 1;
        sub->f8 = 0;
        sub->flags |= 4;
        Chase_reset((u8 *)sub + 0x24); /* PS1-layout */
        sub->f4.hs[1] = 0x5A;
        PS1_P(u8, St05_paired_companions[0])[0xF] |= 1;
        PS1_P(u8, St05_paired_companion_1)[0xF] |= 1;
        PS1_P(u8, St05_paired_companion_2)[0xF] |= 1;
    case 1:
        if (Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, sub->player) + 0x14), obj->f56, 0x800) < 0) {
            sub->muzzle_index = 3;
            sub->aim_pitch_addr = PS1_A(&sub->aim_pitch[0]);
        } else {
            sub->muzzle_index = 5;
            sub->aim_pitch_addr = PS1_A(&sub->aim_pitch[1]);
        }
        obj->state = 2;
    case 2:
        /* muzzle_index is 3 or 5 in the game, but the asm takes any halfword (the functest feeds -2..5): the vector is F180_AT, a byte displacement inside the record (see its definition) */
        yaw = Bearing_step_yaw(F180_AT(obj, sub->muzzle_index), (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), obj->f56, 0x20);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        pitch = Bearing_step_pitch(F180_AT(obj, sub->muzzle_index), (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->aim_pitch_addr), 0x10);
        ang = PS1_P(u16, sub->aim_pitch_addr);
        *ang = (*ang + pitch) & 0xFFF;
        if (sub->shot_cooldown == 0) {
            if ((s16)yaw >= 0 ? (s16)yaw < 0x20 : -(s16)yaw < 0x20) {
                if ((s16)pitch >= 0 ? (s16)pitch < 0x10 : -(s16)pitch < 0x10) {
                    obj->state = 3;
                    sub->f4.h = St05_turn_shoot_delays[obj->f03];
                }
            }
        }
        break;
    case 3:
        pitch = Bearing_step_pitch(F180_AT(obj, sub->muzzle_index), (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->aim_pitch_addr), 0x10);
        ang = PS1_P(u16, sub->aim_pitch_addr);
        *ang = (*ang + pitch) & 0xFFF;
        if (St05_shooting_turn_kind == obj->f03 && sub->shot_cooldown == 0 && (u32)obj->f80 <= 0xC7FFFF) {
            sub->shot = PS1_A(Pool_take_class60_actor());
            /* the shot's address is read from +0x50 again for every store, as the asm does (cached in a local: 50 differing lines, 1108 vs 1164 B; tools/diff.py on the built tree after that temporary edit) */
            if (sub->shot != 0) {
                PS1_P(StgRec, sub->shot)->f00 = 1;
                PS1_P(StgRec, sub->shot)->f02 = 0x2E;
                if (sub->muzzle_index == 3) {
                    PS1_P(StgRec, sub->shot)->f03 = 0x40;
                } else {
                    PS1_P(StgRec, sub->shot)->f03 = 0x41;
                }
                PS1_P(StgRec, sub->shot)->f64 = obj->f56;
                PS1_P(StgRec, sub->shot)->f66 = (*PS1_P(u16, sub->aim_pitch_addr) + 0x400) & 0xFFF;
                *(St05P8 *)&PS1_P(StgRec, sub->shot)->pos = *(St05P8 *)F180_AT(obj, sub->muzzle_index);
                PS1_P(StgRec, sub->shot)->f1C = (u32)PS1_P(StgRec, sub->shot)->pos.x << 16;
                PS1_P(StgRec, sub->shot)->f20 = (u32)PS1_P(StgRec, sub->shot)->pos.y << 16;
                PS1_P(StgRec, sub->shot)->f24 = (u32)PS1_P(StgRec, sub->shot)->pos.z << 16;
                sub->shot_cooldown = 5;
                Sound_queue_command_at(0xE3, &obj->pos);
            }
        }
        if (sub->f4.h != 0) {
            sub->f4.h--;
            break;
        }
        if (St05_shooting_turn_kind == obj->f03) {
            obj->state++;
            sub->f4.h = 0x1E;
            break;
        }
        sub->flags |= 1;
        obj->f0F &= 0xFE;
        break;
    case 4:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            sub->flags |= 1;
            St05_shooting_turn_kind = (St05_shooting_turn_kind + 1) % 3;
            obj->f0F &= 0xFE;
        }
        break;
    }
}

extern u32 St05_tracking_fire_f80_limits[];
extern u8 St05_tracking_fire_delays[];
/* Chooses a firing side, tracks the player and fires a burst. Starts the companion
 * sequence when the player enters the view cone. A full companion pool leaves a
 * zero link, which the original follows into low RAM (PS1_P_LOW, m7-lowram2). */
void Stg_step_tracking_fire(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;
    u16 pitch; /* NEEDED: `pitch` stays u16: as u32 it changes 23 differing lines, size 1448 -> 1444 B */
    u16 *pitch_field;
    u8 *shot;

    sub->player = PS1_A(Player_work);
    switch (obj->state) {
    case 0:
        obj->state = 1;
        sub->f8 = 0;
        sub->flags |= 4;
        Chase_reset((u8 *)obj + 0x34C); /* PS1-layout */
        sub->f4.hs[1] = 0x5A;
    case 1:
        if (Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, sub->player) + 0x14), obj->f56, 0x800) < 0) {
            sub->muzzle_index = 3;
            sub->aim_pitch_addr = PS1_A(&sub->aim_pitch[0]);
        } else {
            sub->muzzle_index = 5;
            sub->aim_pitch_addr = PS1_A(&sub->aim_pitch[1]);
        }
        obj->state = 2;
    case 2:
        /* muzzle_index is 3 or 5 in the game, but the asm takes any halfword (the functest feeds -2..5): the vector is F180_AT, a byte displacement inside the record (see its definition) */
        yaw = Bearing_step_yaw(F180_AT(obj, sub->muzzle_index), (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), obj->f56, 0x20);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        pitch = Bearing_step_pitch(F180_AT(obj, sub->muzzle_index), (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->aim_pitch_addr), 0x10);
        pitch_field = PS1_P(u16, sub->aim_pitch_addr);
        *pitch_field = (*pitch_field + pitch) & 0xFFF;
        if (sub->shot_cooldown == 0) {
            if ((s16)yaw >= 0 ? (s16)yaw < 0x20 : -(s16)yaw < 0x20) {
                if ((s16)pitch >= 0 ? (s16)pitch < 0x10 : -(s16)pitch < 0x10) {
                    obj->state = 3;
                    sub->f4.h = St05_tracking_fire_delays[obj->f03];
                }
            }
        }
        break;
    case 3:
        pitch = Bearing_step_pitch(F180_AT(obj, sub->muzzle_index), (SVECTOR *)(Player_work + 0x3E8 /* PS1-layout: the player's vector */), *PS1_P(s16, sub->aim_pitch_addr), 0x10);
        pitch_field = PS1_P(u16, sub->aim_pitch_addr);
        *pitch_field = (*pitch_field + pitch) & 0xFFF;
        if (sub->shot_cooldown == 0 && (u32)obj->f80 < St05_tracking_fire_f80_limits[obj->f03]) {
            shot = Pool_take_class60_actor();
            sub->shot = PS1_A(shot);
            if (shot != 0) {
                *shot = 1;
                PS1_P(StgRec, sub->shot)->f02 = 0x2E;
                /* matching form: the if/else with a store in each arm; a conditional expression (f03 = cond ? 0x40 : 0x41) is 16 bytes shorter and does not match (tried) */
                if (3 == obj->f362) {
                    PS1_P(StgRec, sub->shot)->f03 = 0x40;
                } else {
                    PS1_P(StgRec, sub->shot)->f03 = 0x41;
                }
                PS1_P(StgRec, sub->shot)->f64 = obj->f56;
                PS1_P(StgRec, sub->shot)->f66 = (*PS1_P(u16, sub->aim_pitch_addr) + 0x400) & 0xFFF;
                *(St05P8 *)&PS1_P(StgRec, sub->shot)->pos = *(St05P8 *)F180_AT(obj, sub->muzzle_index);
                PS1_P(StgRec, sub->shot)->f1C = (u32)PS1_P(StgRec, sub->shot)->pos.x << 16;
                PS1_P(StgRec, sub->shot)->f20 = (u32)PS1_P(StgRec, sub->shot)->pos.y << 16;
                PS1_P(StgRec, sub->shot)->f24 = (u32)PS1_P(StgRec, sub->shot)->pos.z << 16;
                sub->shot_cooldown = 5;
                Sound_queue_command_at(0xE3, &obj->pos);
            }
        }
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->state = 1;
            sub->shot_cooldown = 0x2D;
            if (!(sub->flags & 0x100)) {
                sub->flags |= 1;
            }
        }
        break;
    }
    if (!(obj->f0F & 0x40) && !(sub->flags & 0x200) && sub->f4.hs[1] == 0) {
        switch (obj->f0B) {
        case 0:
            if ((u32)obj->f80 > 0x200000) {
                break;
            }
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), PS1_P(StgRec, sub->near_entry)->f56, 0x600, (VECTOR *)(PS1_P(u8, sub->player) + 0x1C /* PS1-layout */), PS1_P(StgRec, sub->player)->f56, 0x800) != 0) {
                break;
            }
            obj->f0B = 1;
            obj->f0E |= 0x88;
            *(St05P8 *)(PS1_P_LOW(u8, sub->companion) + 0x54) = *(St05P8 *)((u8 *)obj + 0x54); /* PS1-layout: the 8 bytes at +0x54 */
            PS1_P_LOW(StgRec, sub->companion)->pos.y = obj->f180[0].vy - 0xD0;
            PS1_P_LOW(StgRec, sub->companion)->f20 = (u32)PS1_P_LOW(StgRec, sub->companion)->pos.y << 16;
        case 1:
            obj->f0B = 2;
            obj->f0C = 8;
            obj->anim_id = 1;
            Sound_queue_command_at(0xDF, &obj->pos);
        case 2:
            obj->f0C--;
            if (obj->f0C != 0) {
                break;
            }
            obj->f0B = 3;
            PS1_P_LOW(StgRec, sub->companion)->f09 = 0x11;
            ((StgStateHw *)PS1_P_LOW(u8, sub->companion))->state_f0B = 0;
            break;
        case 3:
            if (PS1_P_LOW(StgRec, sub->companion)->f0D == 1) {
                obj->f0B = 4;
                obj->f0C = 8;
                obj->anim_id = 2;
            }
            break;
        case 4:
            obj->f0C--;
            if (obj->f0C != 0) {
                break;
            }
            obj->f0B = 0;
            obj->anim_id = 0;
            obj->f0E &= 0x7F;
            sub->f4.hs[1] = 0x5A;
            obj->f0E &= 0xF7;
            break;
        }
    }
    if (sub->f4.hs[1] != 0) {
        sub->f4.hs[1]--;
    }
}

/* Sub-state 7 of the sub-record at +0x328 (St05_chase_substate_handlers[7], so StgFn): selected by f09 = 7; no store of 7 into f09 of this object class was found in the overlay's C or asm (the 7 and 8 of Stg_near_selected_mode_set and St05_paired_actor_take_hit belong to the classes with the sub-record at +0x348 and +0x308 and their own tables), so the byte can only come from the object's creation data [A] (docs/pc-card-t9.md, T9ze). State 0 sets the state 1, the byte +0xAC to 1 and
 * clears the counter +8 of the sub-record; state 1 turns the heading +0x56 toward the vector +0x14 of the object St05_paired_companions holds for the byte +0xD (Bearing_step_yaw, limit 0x20) and, when the turn
 * comes to 0, goes to state 2 with bit 4 of the byte +0xE set; state 2 waits until that object has the bit 4 of its byte +0xE (state 3) and counts the halfword +0xCA down while it is not 0; state 3
 * does the countdown and, at 0, goes to state 4 with the byte +0xF bit 6 set, +0xAC = 2, the sub-record's halfword +4 = 8 and, in the record St05_paired_throw_object names, the byte +9 = 1 and the halfword +0xA = 0;
 * state 4 counts the halfword +4 down and, below 0, clears the byte +0xAC and the bits 1 and 4 of the byte +0xE and sets the sub-record's flags bit 0. */
void Stg_step_aimed_signal(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        sub->f8 = 0;
    case 1:
        /* NEEDED (formlint): reread `obj->f0D` x2 cached in a new local of the field's own type: 30 differing lines, size 428 -> 436 B. */
        yaw = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, St05_paired_companions[obj->f0D]) + 0x14), obj->f56, 0x20);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        if ((s16)yaw < 0) {
            break;
        }
        if ((s16)yaw != 0) {
            break;
        }
        obj->state = 2;
        obj->f0E |= 0x10;
    case 2:
        if (PS1_P(u8, St05_paired_companions[obj->f0D])[0xE] & 0x10) {
            obj->state = 3;
        }
        if (*(s16 *)((u8 *)obj + 0xCA) != 0) { /* PS1-layout: the halfword countdown at +0xCA (fCA is its low byte) */
            *(s16 *)((u8 *)obj + 0xCA) = *(s16 *)((u8 *)obj + 0xCA) - 1;
        }
        break;
    case 3:
        if (*(s16 *)((u8 *)obj + 0xCA) == 0) { /* PS1-layout */
            obj->state = 4;
            obj->f0F |= 0x40;
            obj->anim_id = 2;
            sub->f4.h = 8;
            PS1_P(u8, St05_paired_throw_object)[9] = 1;
            ((StgStateHw *)PS1_P(u8, St05_paired_throw_object))->state_f0B = 0;
        } else {
            *(s16 *)((u8 *)obj + 0xCA) = *(s16 *)((u8 *)obj + 0xCA) - 1; /* PS1-layout */
        }
        break;
    case 4:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->anim_id = 0;
            obj->f0E &= 0xED;
            sub->flags |= 1;
        }
        break;
    }
}

/* Aims at the selected target, configures the companion and waits for
 * its acknowledgement before the closing countdown. The companion
 * link can be zero when its pool is full (m7-lowram2). The original
 * follows it into low RAM through PS1_P_LOW. */
void Stg_step_aimed_companion_release(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        sub->f8 = 0;
        sub->f4.h = 8;
        obj->f0E |= 0x80;
    case 1:
        yaw = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, St05_paired_companions[obj->f0D]) + 0x14), obj->f56, 0x20); /* NEEDED: `obj->f0D` reread: one cached local changes 35 lines, 564 -> 556 B */
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        if (sub->f4.h == 0) {
            if ((s16)yaw >= 0) {
                if ((s16)yaw == 0) {
                    if (PS1_P(u8, St05_paired_companions[obj->f0D])[0xE] & 0x50) {
                        obj->state = 2;
                        PS1_P_LOW(StgRec, sub->companion)->f0E = obj->f0D; /* NEEDED: `sub->companion` reread at each follow: one cached local changes 37 differing lines, size 564 -> 532 B */
                        *(St05P8 *)(PS1_P_LOW(u8, sub->companion) + 0x54) = *(St05P8 *)((u8 *)obj + 0x54); /* PS1-layout: the 8 bytes at +0x54 */
                        PS1_P_LOW(StgRec, sub->companion)->pos.y = obj->f180[0].vy - 0xD0;
                        PS1_P_LOW(StgRec, sub->companion)->f20 = (u32)PS1_P_LOW(StgRec, sub->companion)->pos.y << 16;
                        PS1_P_LOW(StgRec, sub->companion)->f09 = 0x12;
                        ((StgStateHw *)PS1_P_LOW(u8, sub->companion))->state_f0B = 0;
                    }
                }
            }
        } else {
            sub->f4.h--;
        }
        break;
    case 2:
        if (PS1_P_LOW(StgRec, *(u32 *)((u8 *)obj + 0x36C))->f0D == 1) { /* PS1-layout: the link word at +0x36C */
            obj->state = 3;
            obj->anim_id = 2;
            sub->f4.h = 8;
            obj->f0E |= 0x10;
        }
        break;
    case 3:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->anim_id = 0;
            obj->f0E &= 0x7F;
            sub->flags |= 1;
            obj->f0E &= 0xED;
        }
        break;
    }
}

extern u8 Player_work[];
/* After the near-object signal, turns one heading and two pitch angles
 * toward the player. All three must settle before it advances to mode 5. */
void St05_step_near_object_face_player(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 yaw;
    s32 pitch_a;
    s32 pitch_b;

    sub->player = PS1_A(Player_work);
    switch (obj->state) {
    case 0:
        if (!(PS1_P(u8, sub->near_entry)[0xF] & 8)) {
            break;
        }
        /* fall through */
    case 1:
        obj->state++;
        sub->shot_cooldown = 7;
        sub->f8 = 0;
        sub->flags |= 4;
        Sound_queue_command_at(0xE1, &obj->pos);
        Sound_queue_command_at(0xE2, &obj->pos);
        /* fall through */
    case 2:
        yaw = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), obj->f56, 0x80);
        obj->f56 = (obj->f56 + yaw) & 0xFFF;
        pitch_a = Bearing_step_pitch((SVECTOR *)&obj->f180[3], (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), sub->aim_pitch[0], 0x80);
        sub->aim_pitch[0] = (sub->aim_pitch[0] + pitch_a) & 0xFFF;
        pitch_b = Bearing_step_pitch((SVECTOR *)&obj->f180[5], (SVECTOR *)(PS1_P(u8, sub->player) + 0x3E8 /* PS1-layout: the player's vector */), sub->aim_pitch[1], 0x80);
        sub->aim_pitch[1] = (sub->aim_pitch[1] + pitch_b) & 0xFFF;
        if ((s16)yaw == 0 && (s16)pitch_a == 0 && (s16)pitch_b == 0) {
            obj->f09 = 5;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        }
        break;
    }
}

/* Entry 5 of the sub-state table St05_chase_substate_handlers (the stage object with the sub-record at +0x328; the turn of St05_step_near_object_face_player is entry 4):
 * the two sounds of its part. Argument: the object. State 0 looks at the flag byte at +0xF of the record that sub +0x34 points
 * to: bit 0x20 sends the object to f08 = 1, f09 = 3 (state byte cleared); bit 0x10 starts the first phase. The first phase (state 1)
 * sets fAC = 1, an eight-frame countdown in sub f4, clears sub f8 and the bit 0x10, and plays sound 0xDF at the object; state 2 waits
 * until the bit 0x10 comes again, clears it, and state 3 plays sound 0xE0 (fAC = 2, another eight frames); state 4 counts them
 * down and then sets fAC = 0 and the state back to 0. What the linked record is was not seen. */
void St05_step_linked_signal_sounds(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    u32 b;

    switch (obj->state) {
    case 0:
        b = PS1_P(u8, sub->near_entry)[0xF];
        if (b & 0x20) {
            obj->f08 = 1;
            obj->f09 = 3;
            ((StgStateHw *)obj)->state_f0B = 0;
            break;
        }
        if (!(b & 0x10)) {
            break;
        }
        /* fall through */
    case 1:
        obj->anim_id = 1;
        obj->state++;
        sub->f4.h = 8;
        sub->f8 = 0;
        PS1_P(u8, sub->near_entry)[0xF] &= 0xEF;
        Sound_queue_command_at(0xDF, &obj->pos);
        /* fall through */
    case 2:
        if (!(PS1_P(u8, sub->near_entry)[0xF] & 0x10)) {
            break;
        }
        PS1_P(u8, sub->near_entry)[0xF] &= 0xEF;
        /* fall through */
    case 3:
        obj->state = 4;
        obj->anim_id = 2;
        sub->f4.h = 8;
        sub->f8 = 0;
        Sound_queue_command_at(0xE0, &obj->pos);
        /* fall through */
    case 4:
        sub->f4.h--;
        if (sub->f4.h < 0) {
            obj->anim_id = 0;
            obj->state = 0;
        }
        break;
    }
}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
typedef struct {
    u16 flags;      /* 0x00: bit 3 = queue the shadow, bit 8 = turn the other way; bit 9 = no table entry (set-up by Stg_init_actor_companion) */
    u16 f2;         /* 0x02 */
    u16 f4;         /* 0x04 */
    u16 f6;         /* 0x06 */
    u16 f8;         /* 0x08: or-ed into the shadow record's word g */
    u16 fA;         /* 0x0A */
    P8 pos;         /* 0x0C */
    u32 near_handle;        /* 0x14 */
    u32 f18;        /* 0x18 */
    u8 pad1C[0x18];
    u32 comp;       /* 0x34, address of the companion object made by the set-up Stg_init_actor_companion (PS1_P) */
    u32 first_row;        /* 0x38, address of a 0x14-byte table entry */
    u32 second_row;        /* 0x3C, address of a 0x14-byte table entry */
    u16 f40;        /* 0x40 */
    u16 f42;        /* 0x42 */
    u16 f44;        /* 0x44 */
    u8 pad46[2];
    u8 f48;         /* 0x48 */
    u8 f49;         /* 0x49 */
    u8 walk_direction;         /* 0x4A */
    u8 f4B;         /* 0x4B */
    u16 f4C;        /* 0x4C */
    u16 travel_angle;        /* 0x4E */
    u16 f50;        /* 0x50 */
    u16 f52;        /* 0x52 */
    u32 f54;        /* 0x54 */
} St05Rec308;
PS1_LAYOUT(St05Rec308, 0x58);
extern u32 St05_paired_actor_frame_handlers[];
s32 Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

/* Entry 0 of the dispatch table St05_pool_20_kind_1C_subhandlers: the per-frame step of a stage object with a sub-record at +0x308 (the twin of Stg_roamer_frame for the +0x348 kind). It runs
 * the object's mode routine St05_paired_actor_frame_handlers[f08] (also once ahead of the first frame, when the mode is 0), copies the position pairs (+0x14 -> +0x2C, +0x1C.. -> +0x34..,
 * +0x54 -> +0x5C) as the "previous frame" values, sets f15E to 0x4210 and f30A to a random number, then animates (Actor_anim_select_no_yaw_pose when the animation byte
 * fAC changed, else Actor_anim_step_pose), turns the angle at +0x4E of the sub-record by a quarter of the turn rate f44 (negated when bit 8 of the sub-record's flags is set),
 * and publishes that angle (and its double) in the scratchpad words 0x138 / 0x148 for the draw. Bit 1 of f00 starts an effect (Shadow_queue_actor); bit 0 with bit 3 of
 * the flags queues the shadow record Nearobj_append_single at the position +0x180 lowered by 0x40. The word at +0x14 of the sub-record is cleared at the end. Which
 * objects use it was not seen on screen. */
void St05_step_paired_actor_frame(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    St05Rec308 *sub;

    if (obj->f08 == 0) {
        PS1_FN(StgFn, St05_paired_actor_frame_handlers[0])(obj);
    }
    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f30A = rand();
    PS1_FN(StgFn, St05_paired_actor_frame_handlers[obj->f08])(obj);
    sub = (St05Rec308 *)((u8 *)obj + 0x308); /* PS1-layout */
    if (obj->prev_anim_id != *(u8 *)&obj->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, *(s8 *)&obj->f350); /* PS1-layout */
    } else {
        Actor_anim_step_pose(obj);
    }
    sub->f48 = 0;
    if (sub->flags & 0x100) {
        sub->travel_angle = (sub->travel_angle + ((-obj->vel_x) >> 2)) & 0xFFF; /* NEEDED: `obj->vel_x` reread x2: one cached local changes 17 differing lines, size 576 -> 588 B */
    } else {
        sub->travel_angle = (sub->travel_angle + (obj->vel_x >> 2)) & 0xFFF;
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x138)) = *(u16 *)((u8 *)sub + 0x4E); /* PS1-layout: NEEDED; typed f4E makes ST05 four bytes short (subrec84). */
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x148)) = *(u16 *)((u8 *)sub + 0x4E) * 2; /* PS1-layout: same codegen constraint. */
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x80, 0x200, 1);
    }
    if ((obj->f00 & 1) && (sub->flags & 8)) {
        sub->pos = *(P8 *)((u8 *)obj + 0x180); /* PS1-layout */
        sub->pos.b -= 0x40;
        Nearobj_append_single((u8 *)&sub->pos, 0xC8, 0, 0x8000, ((u8 *)obj)[1], (u8 *)sub + 0x14 /* PS1-layout */, sub->f8 | 0x4880000, 0x800000, 0);
    }
    sub->near_handle = 0;
}

u8 *Pool_take_class60_actor(void);
extern u16 St05_route_walk_speeds[];
extern u16 St05_route_walk_accels[];
extern u16 St05_route_walk_turn_limits[];
extern u32 St05_route_walk_rows[];
extern u8 St05_route_walk_first_rows[];
extern u8 St05_route_walk_start_directions[];
extern u8 St05_route_walk_second_rows[];
extern u8 St05_paired_actor_collision_bounds[];
extern u32 St05_paired_actors[];
extern u32 St05_pair_check_frame;

/* Initializes the actor and companion from its kind/mode bits and table rows.
 * Records both objects, copies the source position and starts animation zero.
 * Kind 2 may allocate an extra child; companion allocation failure releases it. */
/* FAKEMATCH(ps1-split, edited body): the companion's f0C..f0F word copy through PS1_SET_BYTE_QUAD_WORD / PS1_GET_BYTE_QUAD_WORD (wide-store, R1) and its pos from f180[0] through PS1_COPY_BYTES8_VIEW (incompatible-view, R1); the +0xA, +0x8, +0x64 and sub +4/+8 stores through the pair/quad macros (no hand casts); functest st05_Stg_init_actor_companion */
void Stg_init_actor_companion(StgRec *obj) {
    St05Rec308 *sub = (St05Rec308 *)((u8 *)obj + 0x308); /* PS1-layout */

    if (obj->f03 & 0x20) {
        obj->f08 = 6;
        obj->f09 = 0;
        sub->flags = 8;
    } else if (obj->f03 & 0x40) {
        obj->f08 = 4;
        obj->f09 = 0;
        sub->flags = 0x208;
    } else if (!(obj->f03 & 0x80)) {
        obj->f08 = 1;
        obj->f09 = 5;
        sub->flags = 8;
    } else {
        obj->f08 = 5;
        obj->f09 = 0;
        sub->flags = 0;
    }
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    sub->comp = PS1_A(Pool_take_class20_actor());
    if (sub->comp != 0) {
        PS1_P(StgRec, sub->comp)->f00 = 1;
        PS1_P(StgRec, sub->comp)->f02 = 0x1A;
        PS1_P(StgRec, sub->comp)->f03 = obj->f03;
        {
            StgRec *companion = PS1_P(StgRec, sub->comp);
            STG_SET_BYTE_QUAD(companion->f08, companion->f09, companion->state, companion->f0B, 0, 0, 0, 0);
        }
        PS1_SET_BYTE_QUAD_WORD(PS1_P(StgRec, sub->comp)->f0C, PS1_P(StgRec, sub->comp)->f0D, PS1_P(StgRec, sub->comp)->f0E, PS1_P(StgRec, sub->comp)->f0F,
                               PS1_GET_BYTE_QUAD_WORD(obj->f0C, obj->f0D, obj->f0E, obj->f0F)); /* the bytes f0C..f0F as one word */
        PS1_P(StgRec, sub->comp)->f1C = (u32)(s32)obj->f180[0].vx << 16;
        PS1_P(StgRec, sub->comp)->f20 = (u32)(s32)obj->f180[0].vy << 16;
        PS1_P(StgRec, sub->comp)->f24 = (u32)(s32)obj->f180[0].vz << 16;
        PS1_COPY_BYTES8_VIEW(PS1_P(StgRec, sub->comp)->pos, obj->f180[0]); /* StgPos from an SVECTOR */
        PS1_P(StgRec, sub->comp)->f0D = obj->f01;
    } else {
        Pool_defer_class20_free((u8 *)obj);
        return;
    }
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    obj->f03 = obj->f03 & 0x1F;
    obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    if (!(sub->flags & 0x200)) {
        obj->vel_x = St05_route_walk_speeds[obj->f03];
        obj->accel_x = St05_route_walk_accels[obj->f03];
        obj->f66 = St05_route_walk_turn_limits[obj->f03];
    }
    obj->f0C = obj->f0C & 0xF0;
    {
        s32 entry = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[obj->f03 + 0xA] << 5;
        obj->f78 = PS1_A(St05_paired_actor_collision_bounds);
        obj->f10 = 0;
        obj->f6E = entry;
        obj->fB0 = entry;
        obj->fB2 = entry;
    }
    {
        s32 ground = Record_height_probe((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
    }
    obj->f15E = 0x4210;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    STG_SET_HALF_PAIR(sub->f4, sub->f6, 0, 0);
    STG_SET_HALF_PAIR(sub->f8, sub->fA, 0, 0);
    sub->near_handle = 0;
    sub->f18 = 0;
    sub->flags |= 6;
    Chase_init((u8 *)sub + 0x24, PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0xF], -0x200); /* PS1-layout */
    if (!(sub->flags & 0x200)) {
        sub->first_row = St05_route_walk_rows[obj->f03] + St05_route_walk_first_rows[obj->f03] * 0x14;
        sub->second_row = St05_route_walk_rows[obj->f03] + St05_route_walk_second_rows[obj->f03] * 0x14;
        sub->f49 = 3;
        /* f38 read twice: caching it in a local gives 14 differing lines (1152 -> 1148 B) (formlint) */
        sub->f40 = PS1_P(u16, sub->first_row)[2];
        sub->f42 = 0;
        sub->f44 = PS1_P(u16, sub->first_row)[3];
        sub->walk_direction = St05_route_walk_start_directions[obj->f03];
        St05_paired_companions[obj->f03] = sub->comp;
        St05_paired_actors[obj->f03] = PS1_A(obj);
        St05_pair_check_delay = 0;
        St05_pair_check_frame = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        if (obj->f03 == 2) {
            St05_paired_throw_object = PS1_A(Pool_take_class60_actor());
            if (St05_paired_throw_object != 0) {
                PS1_P(u8, St05_paired_throw_object)[0] = 1;
                PS1_P(u8, St05_paired_throw_object)[2] = 0xD;
                PS1_P(u8, St05_paired_throw_object)[3] = 0;
                PS1_P(u8, St05_paired_companion_1)[0xF] |= 0x40;
            }
        }
    }
    sub->f4C = 0;
    sub->travel_angle = 0;
    sub->f48 = 0;
    sub->f52 = 0;
    sub->f54 = 0x140;
    sub->f50 = 0;
    sub->f4B = 0;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
}
