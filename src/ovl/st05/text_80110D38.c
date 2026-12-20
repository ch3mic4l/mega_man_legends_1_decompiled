/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ovl/st05obj.h"
#include "nearobj.h"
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
void Stg_npc_pick_mode_by_distance(u8 *);

void Stg_talk_npc_setup(StgRec *);
void Stg_set_slot2_flag(u8 *, u8);
void Stg_set_slot01_flags(u8 *, u8);
void Stg_npc_set_turn_rate(StgRec *, s32);
void Stg_npc_turn_back_after_hits(StgRec *, s32);
s32 Stg_npc_move_or_free(StgRec *, u32 *);
/* Switch on f08, with the halfwords at +0x360/+0x362/+0x364 added to f54/f56/f58 in state 1 (f56 only in state 6). Common step of states 1, 3, 4, 5, 6: Stg_npc_move_or_free(rec, &hit) returns nonzero (low byte) -> return;
 * otherwise (states 1, 3, 4 only) pos.y = Record_height_probe(rec), f20 = pos.y << 16, then (states 1, 3, 4, 5) Stg_npc_set_turn_rate(rec, hit) when hit != 0. 0: Stg_talk_npc_setup, Actor_anim_select_yaw_pose(rec, 1, 0), Stg_set_slot01_flags(rec, 0),
 * Stg_set_slot2_flag(rec, 1), f08 = 1. 1: Stg_npc_pick_mode_by_distance, Actor_anim_tick_b; f09 == 0 -> f08 = 2, else f09--. 2: at f09 == 0xA: Stg_npc_set_turn_rate(rec, 0), f08 = 1, f09 = rand() & 0x3F; then in either case Stg_npc_pick_mode_by_distance, f09++.
 * 3: f56 turns toward the player (Bearing_step_yaw with pos, f56, f64), Stg_npc_pick_mode_by_distance, Actor_anim_tick_b. 4: when fA4 is 0 or 8: Sound_queue_command_at(0x109, pos), Actor_anim_select_yaw_pose(rec, 4, 0), Stg_set_slot01_flags(rec, 1),
 * Stg_set_slot2_flag(rec, 1), f46 = -0x100, f74 = 1, f08++, else Actor_anim_tick_b. 5: when fA7 < 0: Actor_anim_select_yaw_pose(rec, 3, 0), Stg_set_slot01_flags(rec, 1), Stg_set_slot2_flag(rec, 0), f08++, else Actor_anim_tick_b.
 * 6: f56 += the halfword at +0x362; f46 = -0x100 / 0x40 / 0 as pos.y (unsigned compare) is greater than / less than / equal to Record_height_probe(rec) - 0x258; Stg_npc_set_turn_rate when hit != 0 or (f09 & 0x3F) == 0; Stg_npc_turn_back_after_hits(rec, hit), f09++, Actor_anim_tick_b.
 * 8: f56 turns by Bearing_step_toward_angle(f66, f56, f64), f08 = 6 when that is 0, Actor_anim_tick_b. Ends by clearing the word at +0x348 (the returns above skip it). */
void Stg_roaming_npc_step(StgRec *obj, s32 *unused_context) {
    u32 query_value;
    u8 *sub;
    PL_WORK *pl;
    s32 y;
    s32 fa4;
    s32 py;

    sub = (u8 *)obj + 0x348; /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (obj->f08) {
    case 0:
        Stg_talk_npc_setup(obj);
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        Stg_set_slot01_flags((u8 *)obj, 0);
        Stg_set_slot2_flag((u8 *)obj, 1);
        obj->f08 = 1;
        break;
    case 1:
        obj->rot_x = ((u16)obj->rot_x + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        obj->f56 = ((u16)obj->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        obj->rot_z = ((u16)obj->rot_z + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        /* the & 0xFF on Stg_npc_move_or_free's result is kept in all five tests of this function: without it 44 lines change (1088 -> 1068 bytes) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 40 differing lines, size 1088 -> 1084 B. */
        if (Stg_npc_move_or_free(obj, &query_value) & 0xFF) {
            return;
        }
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (query_value != 0) {
            Stg_npc_set_turn_rate(obj, query_value);
        }
        Stg_npc_pick_mode_by_distance((u8 *)obj);
        Actor_anim_tick_b(obj);
        if (obj->f09 == 0) {
            obj->f08 = 2;
        } else {
            obj->f09--;
        }
        break;
    case 2:
        if (obj->f09 == 0xA) {
            Stg_npc_set_turn_rate(obj, 0);
            obj->f08 = 1;
            obj->f09 = rand() & 0x3F;
        }
        Stg_npc_pick_mode_by_distance((u8 *)obj);
        obj->f09++;
        break;
    case 3:
        /* the (s16) is kept: without it 40 lines change (1088 -> 1080 bytes) */
        /* NEEDED (formlint): cast `(s16)` removed: 40 differing lines, size 1088 -> 1080 B. */
        query_value = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + query_value) & 0xFFF;
        /* NEEDED (formlint): mask `& 0xFF` removed: 38 differing lines, size 1088 -> 1084 B. */
        if (Stg_npc_move_or_free(obj, &query_value) & 0xFF) { /* 38 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (query_value != 0) {
            Stg_npc_set_turn_rate(obj, query_value);
        }
        Stg_npc_pick_mode_by_distance((u8 *)obj);
        goto animate; /* the shared animation step: separate calls compile to a different delay-slot layout */
    case 4:
        fa4 = obj->fA4;
        if (fa4 == 0 || fa4 == 8) {
            Sound_queue_command_at(0x109, &obj->pos);
            Actor_anim_select_yaw_pose((u8 *)obj, 4, 0);
            Stg_set_slot01_flags((u8 *)obj, 1);
            Stg_set_slot2_flag((u8 *)obj, 1);
            obj->vel_y = -0x100;
            obj->f74 = 1;
            obj->f08++;
        } else {
            Actor_anim_tick_b(obj);
        }
        /* NEEDED (formlint): mask `& 0xFF` removed: 36 differing lines, size 1088 -> 1084 B. */
        if (Stg_npc_move_or_free(obj, &query_value) & 0xFF) { /* 36 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (query_value != 0) {
            Stg_npc_set_turn_rate(obj, query_value);
        }
        break;
    case 5:
        if (obj->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
            Stg_set_slot01_flags((u8 *)obj, 1);
            Stg_set_slot2_flag((u8 *)obj, 0);
            obj->f08++;
        } else {
            Actor_anim_tick_b(obj);
        }
        /* NEEDED (formlint): mask `& 0xFF` removed: 34 differing lines, size 1088 -> 1084 B. */
        if (Stg_npc_move_or_free(obj, &query_value) & 0xFF) { /* 34 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        if (query_value != 0) {
            Stg_npc_set_turn_rate(obj, query_value);
        }
        break;
    case 6:
        obj->f56 = ((u16)obj->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        /* the (s16) is kept: without it 33 lines change (1088 -> 1080 bytes) */
        /* NEEDED (formlint): cast `(s16)` removed: 33 differing lines, size 1088 -> 1080 B. */
        query_value = (s16)Record_height_probe((u8 *)obj) - 0x258;
        py = obj->pos.y;
        if (query_value < (u32)py) {
            obj->vel_y = -0x100;
        } else if ((u32)py < query_value) {
            obj->vel_y = 0x40;
        } else {
            obj->vel_y = 0;
        }
        /* NEEDED (formlint): mask `& 0xFF` removed: 30 differing lines, size 1088 -> 1084 B. */
        if (Stg_npc_move_or_free(obj, &query_value) & 0xFF) { /* 30 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        if (query_value != 0 || !(obj->f09 & 0x3F)) {
            Stg_npc_set_turn_rate(obj, query_value);
        }
        Stg_npc_turn_back_after_hits(obj, query_value);
        obj->f09++;
        goto animate; /* the shared animation step: separate calls compile to a different delay-slot layout */
    case 8:
        query_value = Bearing_step_toward_angle(obj->f66, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + query_value) & 0xFFF;
        if (query_value == 0) {
            obj->f08 = 6;
        }
animate:
        Actor_anim_tick_b(obj);
        break;
    }
    *(u32 *)sub = 0; /* PS1-layout: the word over flags, f2 and cnt of the StgSub tail */
}

s32 Stg_talk_npc_wait_select(StgRec *);

/* A five-phase greeting: phase 0 sets the object up (Stg_talk_npc_setup), phase 1 waits for Stg_talk_npc_wait_select, phase 2 turns the object
 * (f56) toward the player and, once the step is 0 and Camera_is_blending returns 0, calls Moji_start_stage_message(0, 0x2A) and Actor_anim_select_yaw_pose(rec, 8, 0), phase 3 waits
 * for bit 27 of D_80098A58 to clear and calls Camera_move_end_scene_restore, and phase 4 waits for Camera_is_blending to return 0, then clears bit 6 of the
 * player's fBD, sets bit 1 of its f00 and returns to phase 1. Every call ends with Hit_queue_test(rec, 1, -1, 0).
 * unused_context (the handler table St05_actor_slot_handlers's second argument) is unused.
 * Slot 1 of the two-entry actor handler table St05_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *obj, s32 *unused_context) {
    PL_WORK *pl;
    s32 turn;

    pl = (PL_WORK *)Player_work;
    switch (obj->f08) {
    case 0:
        Stg_talk_npc_setup(obj);
        obj->f08++;
        break;
    case 1:
        if (Stg_talk_npc_wait_select(obj) != 0) {
            obj->f08++;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + turn) & 0xFFF;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 9 differing lines, size 360 -> 356 B. */
        if ((s16)turn == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08++;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            obj->f08++;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0);
}

/* Sets the halfwords at +0x360 = 0, +0x362 = v, +0x364 = 0. hit_flags == 0: v = (((rand() * the halfword at scratchpad 0x2) & 0xF) - 8) * 4. Otherwise t = hit_flags >> 12: v = f362 unchanged, 0x10 when
 * t & 1, then negated when t & 2.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear). */
void Stg_npc_set_turn_rate(StgRec *obj, s32 hit_flags) {
    s32 turn_flags;
    s32 signed_turn;
    u16 turn;
    u8 *sub_bytes;

    turn = (u16)obj->f362;
    sub_bytes = (u8 *)obj + 0x348; /* PS1-layout */
    if (hit_flags == 0) {
        turn = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        turn_flags = hit_flags >> 0xC;
        if (turn_flags & 1) {
            turn = 0x10;
        }
        if (turn_flags & 2) {
            /* NEEDED (formlint): cast `(s16)` removed: 3 differing lines, size 136 -> 132 B. */
            signed_turn = (s16)turn;
            turn = -signed_turn;
        }
    }
    *(s16 *)(sub_bytes + 0x18) = 0; /* PS1-layout */
    *(s16 *)(sub_bytes + 0x1A) = turn; /* PS1-layout */
    *(s16 *)(sub_bytes + 0x1C) = 0; /* PS1-layout */
}

/* Picks the object's mode byte f08 by its distance to the player (Actor_position_distance): 4 when closer than 0x190, 3 up to 0x258 (restarting animation 2),
 * else 1 (restarting animation 1) unless it is already 1 or 2; a restart also clears the flag bytes at +0xFF/+0x103 and sets the one at +0x107. The st03 twin is func_8010C13C.
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(u8 *record_bytes) {
    StgRec *r = (StgRec *)record_bytes;
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)r);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (r->f08 != 4) {
                r->f08 = 4;
            }
        } else if (r->f08 != 3) {
            r->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose(record_bytes, 2, 0);
            Stg_set_slot01_flags(record_bytes, 0);
            Stg_set_slot2_flag(record_bytes, 1);
        }
    } else if ((u32)(r->f08 - 1) >= 2) {
        r->f08 = 1;
        Actor_anim_select_yaw_pose(record_bytes, 1, 0);
        Stg_set_slot01_flags(record_bytes, 0);
        Stg_set_slot2_flag(record_bytes, 1);
    }
}

/* Writes the slot flag byte f107 of the StgRec at record_bytes (its callers in this file pass a StgRec): 0 when enabled is nonzero, else -1. */
void Stg_set_slot2_flag(u8 *record_bytes, u8 enabled) {
    StgRec *r = (StgRec *)record_bytes;

    if (enabled) {
        r->f107 = 0;
    } else {
        r->f107 = -1;
    }
}

/* Writes the slot flag bytes fFF and f103 of the StgRec at record_bytes (its callers in this file pass a StgRec): 0 when enabled is nonzero, else -1. */
void Stg_set_slot01_flags(u8 *record_bytes, u8 enabled) {
    StgRec *r = (StgRec *)record_bytes;

    if (enabled) {
        r->fFF = 0;
        r->f103 = 0;
    } else {
        r->fFF = -1;
        r->f103 = -1;
    }
}

void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern s32 St05_talk_camera_target[4];

/* When this object is the one the player selected (D_800B5334): sets f64 to an eighth of the bearing from the object to the player (Bearing_step_yaw, measured from f56 within
 * 0x800), unbinds the player from it (f184 = 0, flag bit 1 cleared, fBD bit 0x40 set), copies the object's point f180[0] (lowered by 0x20) to St05_talk_camera_target and starts a camera
 * move to it (Camera_move_start_scene_hold) facing the object from the player; returns 1, else 0. The st06 variant St06_talk_npc_14_wait_select sets fBD bit 0x80.
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    if (pl->f184 == PS1_A(obj)) {
        SVECTOR *pos = (SVECTOR *)&obj->pos;
        SVECTOR *plpos = (SVECTOR *)&pl->pos;

        /* Matching form: the bearing call is repeated in each arm, as in the original; the sign test is not cached. The (s16) casts narrow the
         * result as the original does (sll/sra 16): without them 5, 9 and 6 lines change (304 -> 300/296 B). */
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 304 -> 300 B. */
        if ((s16)Bearing_step_yaw(pos, plpos, obj->f56, 0x800) < 0) {
            /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 304 -> 296 B. */
            turn = (u32)-(s16)Bearing_step_yaw(pos, plpos, obj->f56, 0x800) >> 3;
        } else {
            /* NEEDED (formlint): cast `(s16)` removed: 6 differing lines, size 304 -> 300 B. */
            turn = (s16)Bearing_step_yaw(pos, plpos, obj->f56, 0x800) >> 3; /* narrowed (see above) */
        }
        obj->f64 = turn;
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St05_talk_camera_target[0] = obj->f180[0].vx;
        St05_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St05_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St05_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When hit_flags != 0: f0C++; at (s8) f0C >= 0x3D: f0C = 0, f08 = 8, f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit ((s8)f0C >= 0x3D) it sends the NPC to mode 8 with the new heading f66 about half a turn away. */
void Stg_npc_turn_back_after_hits(StgRec *obj, s32 hit_flags) {
    s32 rec;

    if (hit_flags != 0) {
        obj->f0C++;
        if ((s8)obj->f0C >= 0x3D) {
            obj->f0C = 0;
            rec = (rand() & 0x3F) + 0x7D0;
            obj->f08 = 8;
            obj->f66 = (obj->f56 + rec) & 0xFFF;
        }
    }
}

s32 Map_test_point_outside(StgPos *);
s32 Contact_move_actor(u8 *);
/* Actor_move_by_heading(rec, f44, f46, 0); when Map_test_point_outside(pos) != 0, Pool_defer_class20_free and returns 1; otherwise *out = Contact_move_actor(rec) and returns 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *obj, u32 *out) {
    Actor_move_by_heading((u8 *) obj, (s32) obj->vel_x, (s32) obj->vel_y, 0);
    if (Map_test_point_outside(&obj->pos) != 0) {
        Pool_defer_class20_free((u8 *) obj);
        return 1;
    }
    *out = Contact_move_actor((u8 *) obj);
    return 0;
}

void Actor_pose_build_yxz(u8 *);

/* Raises the object's Y angle rot.y by 0x20 a frame up to 0x400 (a quarter turn) while f46 counts up by 4, then steps its animation and builds its matrix from the angles. */
void Stg_step_tilt_and_vertical_speed(StgRec *obj) {
    /* NEEDED (formlint): local `count`: s16 -> s32: 4 differing lines. */
    s16 count = obj->vel_y + 4; /* narrow locals: s32 locals change 4 lines (count) and 3 lines (angle, 100 -> 92 B) */
    /* NEEDED (formlint): local `angle`: s16 -> s32: 3 differing lines, size 100 -> 92 B. */
    s16 angle = obj->rot_x + 0x20; /* narrow (see above) */

    obj->rot_x = angle;
    obj->vel_y = count;
    if (angle > 0x400) {
        obj->rot_x = 0x400;
    }
    Actor_anim_step_pose(obj);
    Actor_pose_build_yxz((u8 *) obj);
}

extern u32 St05_npc_rise_away_handlers[];
/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St05_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St05_npc_rise_away_handlers[obj->f08])(obj);
}

/* Stg_talk_npc_setup, Actor_anim_select_yaw_pose(rec, 3, rand() & 3), Stg_set_slot01_flags(rec, 1), Stg_set_slot2_flag(rec, 0), f08++, f46 = -0x10, f74 = 1, pos.y -= 0x50, f20 = pos.y << 16, Sound_queue_command_at(0x109, pos).
 * Slot 0 of the rise-away actor's two-entry state table St05_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109. */
void Stg_npc_rise_away_init(StgRec *obj) {
    u16 y;
    u8 next_step; /* codegen: a byte copy of f08 + 1 (addiu, then sb); an s32 or u32 local changes 8 lines */

    Stg_talk_npc_setup(obj);
    Actor_anim_select_yaw_pose((u8 *) obj, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *) obj, 1U);
    Stg_set_slot2_flag((u8 *) obj, 0U);
    next_step = obj->f08 + 1;
    obj->vel_y = -0x10;
    obj->f74 = 1;
    y = obj->pos.y - 0x50;
    obj->pos.y = y;
    obj->f20 = (u32) y << 0x10;
    obj->f08 = next_step;
    Sound_queue_command_at(0x109, &obj->pos);
}

/* Pool_defer_class20_free when pos.y < Record_height_probe(rec) - 0x7D0; f46 -= 0x10; Actor_anim_tick_b unless Stg_npc_move_or_free(rec, &hit) returns nonzero.
 * Slot 1 of the rise-away actor's two-entry state table St05_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *rec) {
    u32 query_value;
    u32 height_limit;

    /* NEEDED (formlint): cast `(s16)` removed: 2 differing lines, size 120 -> 112 B. */
    height_limit = (s16) Record_height_probe((u8 *)rec) - 0x7D0;
    query_value = height_limit;
    if ((u32) rec->pos.y < height_limit) {
        Pool_defer_class20_free((u8 *)rec);
    }
    rec->vel_y = (s16) (rec->vel_y - 0x10);
    /* NEEDED (formlint): mask `& 0xFF` removed: 1 differing line, size 120 -> 116 B. */
    if (!(Stg_npc_move_or_free(rec, &query_value) & 0xFF)) {
        Actor_anim_tick_b(rec);
    }
}

extern u32 St05_actor_and_companion_handlers[];
extern MATRIX St05_aim_root_matrix, St05_aim_root_inverse_matrix, St05_aim_part_matrix, St05_aim_root_part_matrix, St05_aim_local_part_matrix;
s32 Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

/* Entry of the dispatch table St05_pool_20_kind_1A_subhandlers: the per-frame step of a stage object with the sub-record at +0x328 (St05Rec328) and a companion object. It runs the object's mode
 * routine St05_actor_and_companion_handlers[f08] (also once ahead of the first frame, when the mode is 0: the set-up St05_init_near_object_with_companion), keeps the position pairs (+0x14 -> +0x2C, +0x1C.. -> +0x34..,
 * +0x54 -> +0x5C) as the "previous frame" values, sets the colour f15E to 0x4210 (0x7FFF for one frame when bit 1 of f0F was set) and the sub-record's f2 to a random number.
 * With bit 5 of the sub-record's flags the object follows the near-object entry at sub-record +0x34 (its position +0x180 and its heading change). After the mode routine it
 * animates (Actor_anim_select_no_yaw_pose when the animation byte fAC changed, else Actor_anim_step_pose). Bit 2 of the flags turns two of the parts (the angles at the scratchpad words 0x120 + 8 * n for
 * n = 3 and 5, from the halfwords at sub-record +0x40) into the matrices +0x1E8 + 32 * n; bit 1 of f00 starts an effect (Shadow_queue_actor); the flags' bit 6 clear starts Hit_queue_test;
 * bit 7 moves the companion to the position +0x180 (x and z); bit 0 of f00 with bit 3 of the flags queues the shadow record Nearobj_append_single at +0x180 raised by 0x38. The word at
 * sub-record +0x14 is cleared at the end. Which objects use it was not seen on screen (it runs when the Leave choice of the SUPPORT screen is picked on the reference card). */
/* Run the actor's mode, update its animation and apply its per-part transforms.
 * Move the linked companion and enqueue the shadow when enabled. */
void Stg_update_actor_and_companion(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    St05Rec328 *work;

    if (actor->f08 == 0) {
        PS1_FN(StgFn, St05_actor_and_companion_handlers[0])(actor);
    }
    actor->prev_anim_id = actor->anim_id;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    work = (St05Rec328 *)((u8 *)actor + 0x328); /* PS1-layout */
    if (actor->f0F & 2) {
        actor->f15E = 0x7FFF;
        actor->f0F &= 0xFD;
    } else {
        actor->f15E = 0x4210;
    }
    work->rand_value = rand();
    if (work->flags & 0x20) {
        /* Caching work->near_entry: formlint 17 differing lines, size 1108 -> 1100 B. */
        *(St05P8 *)&actor->pos = *(St05P8 *)&PS1_P(StgRec, work->near_entry)->f180[0]; /* PS1-layout */
        actor->f1C = (u32)actor->pos.x << 16;
        actor->f20 = (u32)actor->pos.y << 16;
        actor->f24 = (u32)actor->pos.z << 16;
        actor->f56 = (actor->f56 + (PS1_P(StgRec, work->near_entry)->f56 - PS1_P(StgRec, work->near_entry)->prev_rot_y)) & 0xFFF;
    }
    PS1_FN(StgFn, St05_actor_and_companion_handlers[actor->f08])(actor);
    if (actor->prev_anim_id != *(u8 *)&actor->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)actor, *(u8 *)&actor->anim_id, 0);
    } else {
        Actor_anim_step_pose(actor);
    }
    if (work->flags & 4) {
        for (work->f48 = 3; work->f48 < 7; work->f48 += 2) {
            ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x120)))[work->f48].vx = work->aim_pitch[work->f48 >> 2];
            ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x120)))[work->f48].vy = 0;
            ((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x120)))[work->f48].vz = 0;
            RotMatrix((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x120)), &St05_aim_root_matrix);
            TransposeMatrix(&St05_aim_root_matrix, &St05_aim_root_inverse_matrix);
            RotMatrix(&((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0x120)))[work->f48], &St05_aim_part_matrix);
            MulMatrix0(&St05_aim_root_matrix, &St05_aim_part_matrix, &St05_aim_root_part_matrix);
            MulMatrix0(&St05_aim_root_inverse_matrix, (MATRIX *)((u8 *)actor + 0x1E8 + work->f48 * 0x20), &St05_aim_local_part_matrix); /* PS1-layout */
            MulMatrix0(&St05_aim_root_part_matrix, &St05_aim_local_part_matrix, (MATRIX *)((u8 *)actor + 0x1E8 + work->f48 * 0x20)); /* PS1-layout */
        }
    }
    Actor_pose_build_yaw((u8 *)actor);
    if (actor->f00 & 2) {
        Shadow_queue_actor((u8 *)actor, 0x80, 0x200, 1);
    }
    if (!(work->flags & 0x40)) {
        Hit_queue_test((u8 *)actor, 1, -1, 0x1000008);
    }
    if (work->flags & 0x80) {
        PS1_P_LOW(StgRec, work->companion)->f1C = (u32)actor->f180[0].vx << 16;
        PS1_P_LOW(StgRec, work->companion)->f24 = (u32)actor->f180[0].vz << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)PS1_P_LOW(StgRec, work->companion))->fix.values, ((StgMotionArr *)PS1_P_LOW(StgRec, work->companion))->pos.values);
    }
    if ((actor->f00 & 1) && (work->flags & 8)) {
        work->pos = *(St05P8 *)&actor->f180[0];
        work->pos.b += 0x38;
        Nearobj_append_single((u8 *)&work->pos, 0x100, 0, 0x8000, actor->f01, (u8 *)work + 0x14 /* PS1-layout */, work->f8 | 0x4880000, 0x800000, 0);
    }
    work->hit_word = 0;
}

extern u32 St05_actor_and_companion_collision_bounds[];
extern s32 St05_shooting_turn_kind;
/* Initializes the object from its kind and near-object entries, places it on the ground, and
 * selects its mode and animation. If a companion slot is free, gives it the saved position and
 * rotation and links it to the object. */
void St05_init_near_object_with_companion(StgRec *obj) {
    St05Rec328 *sub = (St05Rec328 *)((u8 *)obj + 0x328); /* PS1-layout */
    u8 *companion;
    u8 *near_entry;
    s32 ground;
    u32 kind;

    if (obj->f03 & 0x40) {
        sub->flags = 0x200;
    } else {
        sub->flags = 0;
    }
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    obj->f00 |= 2;
    obj->f03 = obj->f03 & 0x1F;
    obj->f56 = ((u32)obj->f0C << 9) & 0xE00;
    obj->f0C = obj->f0C & 0xF0;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    sub->f4.w = 0;
    STG_SET_HALF_PAIR(sub->f8, sub->timer, 0, 0);
    sub->hit_word = 0;
    sub->near_slots = 0;
    sub->flags |= 0xB2;
    near_entry = Nearobj_lookup_id(obj->f0D);
    sub->near_entry = PS1_A(near_entry);
    /* PS1-layout: chase record at sub+0x24 occupies 0x10 bytes through +0x33. */
    Chase_init((u8 *)sub + 0x24, PS1_P(u8, PS1_P(u32, D_80098844)[near_entry[2]])[0xF], -0x60);
    sub->aim_pitch_addr = PS1_A(&sub->aim_pitch[0]);
    sub->aim_pitch[0] = 0;
    sub->aim_pitch[1] = 0;
    sub->f48 = 0;
    sub->fx = 0;
    sub->shot = 0;
    sub->player = 0;
    sub->f58 = 0;
    sub->f5C = 0;
    sub->shot_cooldown = 0;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f78 = PS1_A(St05_actor_and_companion_collision_bounds);
    obj->f10 = 0;
    ground = Record_height_probe((u8 *)obj);
    obj->pos.y = ground;
    obj->f20 = (u32)ground << 16;
    if (PS1_P(u8, sub->near_entry)[0xF] & 4) {
        obj->f08 = 5;
        obj->f09 = 4;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    } else {
        obj->f08 = 1;
        kind = obj->f03;
        if (kind == 2) {
            obj->f09 = 3;
            St05_shooting_turn_kind = kind;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        } else {
            obj->f09 = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        }
    }
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f15E = 0x4210;
    companion = Pool_take_class20_actor();
    sub->companion = PS1_A(companion);
    if (companion != 0) {
        StgRec *child;
        *companion = 1;
        PS1_P(StgRec, sub->companion)->f02 = 0;
        PS1_P(StgRec, sub->companion)->f03 = 0x40;
        /* Snapshot each real quad base once; reload the link for the next store. */
        child = PS1_P(StgRec, sub->companion);
        STG_SET_BYTE_QUAD(child->f08, child->f09, child->state, child->f0B, 0, 0, 0, 0);
        child = PS1_P(StgRec, sub->companion);
        STG_SET_BYTE_QUAD(child->f0C, child->f0D, child->f0E, child->f0F, 0, 0, 0, 0);
        PS1_P(StgRec, sub->companion)->f1C = (u32)obj->f180[0].vx << 16;
        PS1_P(StgRec, sub->companion)->f20 = ((u32)(s32)obj->f180[0].vy - 0x180u) << 16;
        PS1_P(StgRec, sub->companion)->f24 = (u32)obj->f180[0].vz << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)PS1_P(StgRec, sub->companion))->fix.values, ((StgMotionArr *)PS1_P(StgRec, sub->companion))->pos.values);
        ((StgMove *)PS1_P(StgRec, sub->companion))->rot = ((StgMove *)obj)->rot;
    }
}
