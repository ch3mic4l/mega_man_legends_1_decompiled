/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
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
extern u32 St05_pair_action_on, St05_pair_check_delay, St05_pair_check_frame;
extern u32 St05_pair_distances_sq[], St05_paired_companions[], St05_paired_actors[];
extern u32 St05_pair_first_companion, St05_pair_second_companion, St05_pair_first_actor, St05_pair_second_actor;
extern u8 St05_pair_member_indices[][2], St05_paired_next_modes[];
void St05_swap_route_descriptors(StgRec *);
/* The actor's control block at +0x308: flag halfword, first countdown, the query block, second countdown. */
typedef struct St05Ctrl {
    u16 flags;
    u8 pad02[8];
    s16 timer;
    u8 pad0C[0x18];
    u8 query[0x2E];
    s16 timer2;
} St05Ctrl;
PS1_LAYOUT(St05Ctrl, 0x54);
STATIC_ASSERT(STG_OFF(St05Ctrl, query) == 0x24, st05ctrl_off_query);
STATIC_ASSERT(STG_OFF(St05Ctrl, timer2) == 0x52, st05ctrl_off_timer2);
/* Once per scratchpad frame, selects a nearby actor pair and starts its actions.
 * Updates this actor through collision, state dispatch and transition handling,
 * then advances the two countdowns. */
void Stg_update_paired_actor(StgRec *obj) {
    int pair;
    StgRec *first, *second;
    u32 dx, dz;
    St05Ctrl *ctrl = (St05Ctrl *)((u8 *)obj + 0x308); /* PS1-layout */
    if (St05_pair_action_on == 0 && St05_pair_check_frame != *(u8 *)MEMMAP_PTR(SCRATCHPAD(0))) {
        if (St05_pair_check_delay != 0) {
            St05_pair_check_delay--;
        } else {
            for (pair = 0; pair < 3; pair++) {
                first = PS1_P(StgRec, St05_paired_companions[St05_pair_member_indices[pair][0]]);
                St05_pair_first_companion = PS1_A(first);
                second = PS1_P(StgRec, St05_paired_companions[St05_pair_member_indices[pair][1]]);
                St05_pair_second_companion = PS1_A(second);
                dx = (u32)((s32)first->pos.x - second->pos.x);
                dz = (u32)((s32)first->pos.z - second->pos.z);
                St05_pair_distances_sq[pair] = dx * dx + dz * dz;
            }
            for (pair = 0; pair < 3; pair++) {
                if (St05_pair_distances_sq[pair] > 0x7FFFFFu) continue;
                St05_pair_first_companion = St05_paired_companions[St05_pair_member_indices[pair][0]];
                St05_pair_second_companion = St05_paired_companions[St05_pair_member_indices[pair][1]];
                St05_pair_first_actor = St05_paired_actors[St05_pair_member_indices[pair][0]];
                St05_pair_second_actor = St05_paired_actors[St05_pair_member_indices[pair][1]];
                if (!((PS1_P(StgRec, St05_pair_first_companion)->f0F | PS1_P(StgRec, St05_pair_second_companion)->f0F) & 0x40) ||
                    (PS1_P(StgRec, St05_pair_first_companion)->f0E & 0x4C) || (PS1_P(StgRec, St05_pair_second_companion)->f0E & 0x4C)) continue;
                PS1_P(StgRec, St05_pair_first_companion)->f0D = St05_pair_member_indices[pair][1];
                PS1_P(StgRec, St05_pair_first_companion)->f0E |= 2;
                /* Each arm ends with the partner's state 10 ([M15]): with one shared copy after the if, cc1 2.7.2 keeps a
                 * pointer for the distance table in this loop (1,392 B against the original's 1,388 B). */
                if (PS1_P(StgRec, St05_pair_first_companion)->f0F & 0x40) {
                    PS1_P(StgRec, St05_pair_first_companion)->f0E = (s8)PS1_P(StgRec, St05_pair_first_companion)->f0E | 0x80;
                    PS1_P(StgRec, St05_pair_first_companion)->f09 = 8;
                    PS1_P(StgRec, St05_pair_first_actor)->f09 = 10;
                } else {
                    PS1_P(StgRec, St05_pair_first_companion)->f09 = 7;
                    PS1_P(StgRec, St05_pair_first_actor)->f09 = 10;
                }
                *PS1_P(u16, St05_pair_first_companion + 0xA) = 0; /* PS1-layout: halfword +0xA. */
                *PS1_P(u16, St05_pair_first_actor + 0xA) = 0; /* PS1-layout: halfword +0xA. */
                PS1_P(StgRec, St05_pair_second_companion)->f0D = St05_pair_member_indices[pair][0];
                PS1_P(StgRec, St05_pair_second_companion)->f0E |= 2;
                if (PS1_P(StgRec, St05_pair_second_companion)->f0F & 0x40) {
                    PS1_P(StgRec, St05_pair_second_companion)->f0E = (s8)PS1_P(StgRec, St05_pair_second_companion)->f0E | 0x80;
                    PS1_P(StgRec, St05_pair_second_companion)->f09 = 8;
                    PS1_P(StgRec, St05_pair_second_actor)->f09 = 10;
                } else {
                    PS1_P(StgRec, St05_pair_second_companion)->f09 = 7;
                    PS1_P(StgRec, St05_pair_second_actor)->f09 = 10;
                }
                *PS1_P(u16, St05_pair_second_companion + 0xA) = 0; /* PS1-layout: halfword +0xA. */
                *PS1_P(u16, St05_pair_second_actor + 0xA) = 0; /* PS1-layout: halfword +0xA. */
                St05_pair_action_on = 1;
                break;
            }
        }
        St05_pair_check_frame = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    }
    if (Chase_step_toward_player(ctrl->query, (u8 *)obj)) ctrl->flags |= 0x10;
    else ctrl->flags &= ~0x10;
    if (ctrl->flags & 2) St05_paired_actor_take_hit(obj);
    /* The mode byte is read again for the handler and for the switch (one cached copy: 88 differing lines). */
    PS1_FN(StgFn, St05_paired_actor_mode_handlers[obj->f09])(obj);
    if (ctrl->flags & 1) {
        switch (obj->f09) {
        case 1: obj->f09 = St05_paired_next_modes[obj->f03]; break;
        case 9:
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C) /* PS1-layout: four fixed-position words. */, obj->f56, 0x400,
                    (VECTOR *)&((PL_WORK *)Player_work)->fix, ((PL_WORK *)Player_work)->rot.y, 0x800)) St05_swap_route_descriptors(obj);
            else ctrl->flags &= ~0x20;
            obj->f09 = 5; break;
        case 6: case 7: obj->f09 = 5; break;
        case 5:
            if (!(ctrl->flags & 0x20)) { obj->f09 = 1; break; }
            /* fall through */
        case 4: obj->f09 = 2; break;
        case 3: obj->f09 = 1; break;
        case 10: ctrl->flags &= ~0x80; obj->f09 = 5; break;
        default: obj->f09 = 0; break;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        ctrl->flags &= ~1;
    }
    if (ctrl->timer) ctrl->timer--;
    if (ctrl->timer2) ctrl->timer2--;
}

/* Sub-record at +0x308 (flags halfword first). Mask 0x10 of f308 is set when Chase_step_toward_player(rec + 0x32C, rec) != 0, else cleared. When f308 & 2: St05_paired_actor_take_hit(rec). Calls St05_paired_actor_mode_handlers[f09]. When f308 & 1: f09 = 0, state halfword = 0,
 * that bit cleared. Then the halfword at +0x312 counts down to 0 and so does the one at +0x35A. */
void Stg_step_paired_actor_state_a(StgRec *rec) {
    s16 block_timer;
    s16 record_timer; /* NEEDED (formlint): as s32, 11 differing lines, size 252 -> 248 B */
    u32 updated_flags;
    St05Ctrl *state_block;

    state_block = (St05Ctrl *)((u8 *)rec + 0x308); /* PS1-layout: sub-record at +0x308, arg +0x32C */
    if (Chase_step_toward_player((u8 *)rec + 0x32C, (u8 *)rec) != 0) { /* PS1-layout: sub-record at +0x308, arg +0x32C */
        /* NEEDED (formlint): f308 read in each arm; cached, 17 differing lines, size 252 -> 244 B. */
        updated_flags = rec->f308 | 0x10;
    } else {
        updated_flags = rec->f308 & 0xFFEF;
    }
    rec->f308 = updated_flags;
    if (state_block->flags & 2) {
        St05_paired_actor_take_hit(rec);
    }
    PS1_FN(StgFn, St05_paired_actor_mode_handlers[rec->f09])(rec);
    if (state_block->flags & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        state_block->flags = state_block->flags & 0xFFFE;
    }
    block_timer = state_block->timer;
    if (block_timer != 0) {
        state_block->timer = block_timer - 1;
    }
    record_timer = state_block->timer2;
    if (record_timer != 0) {
        state_block->timer2 = record_timer - 1;
    }
}


/* As Stg_step_paired_actor_state_a (sub-record at +0x308, St05_paired_actor_mode_handlers[f09]) but calls St05_paired_actor_take_counted_hit(rec) when f308 & 2. */
void Stg_step_paired_actor_state_b(StgRec *rec) {
    s16 block_timer;
    s16 record_timer; /* NEEDED (formlint): as s32, 11 differing lines, size 252 -> 248 B */
    u32 updated_flags;
    St05Ctrl *state_block;

    state_block = (St05Ctrl *)((u8 *)rec + 0x308); /* PS1-layout: sub-record at +0x308, arg +0x32C */
    if (Chase_step_toward_player((u8 *)rec + 0x32C, (u8 *)rec) != 0) { /* PS1-layout: sub-record at +0x308, arg +0x32C */
        /* NEEDED (formlint): f308 read in each arm; cached, 17 differing lines, size 252 -> 244 B. */
        updated_flags = rec->f308 | 0x10;
    } else {
        updated_flags = rec->f308 & 0xFFEF;
    }
    rec->f308 = updated_flags;
    if (state_block->flags & 2) {
        St05_paired_actor_take_counted_hit(rec);
    }
    PS1_FN(StgFn, St05_paired_actor_mode_handlers[rec->f09])(rec);
    if (state_block->flags & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        state_block->flags = state_block->flags & 0xFFFE;
    }
    block_timer = state_block->timer;
    if (block_timer != 0) {
        state_block->timer = block_timer - 1;
    }
    record_timer = state_block->timer2;
    if (record_timer != 0) {
        state_block->timer2 = record_timer - 1;
    }
}

extern u32 St05_paired_throw_object;
/* Queue release of the actor, then start the companion in mode 2
 * and run its object handler. If the companion has mask 0x40 in
 * f0F, queue release of the extra class-0x60 slot. */
void St05_step_companion_handoff(StgRec *actor) {
    StgRec *companion;

    Pool_defer_class20_free((u8 *)actor);
    /* NEEDED: caching actor->f33C changes 14 listing lines (156 -> 144 B). */
    PS1_P(StgRec, actor->f33C)->f08 = 2;
    companion = PS1_P(StgRec, actor->f33C);
    PS1_FN(ObjCall, (PS1_P(u32, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58))))[companion->f02]))[companion->f04])((ObjHdr *)companion);
    if (PS1_P(StgRec, actor->f33C)->f0F & 0x40) {
        Pool_defer_class60_free(PS1_P(u8, St05_paired_throw_object));
    }
}

/* Arms a 60-frame wait, then decrements the signed countdown.
 * A negative result sets completion bit 0 in the actor control flags. */
void St05_step_paired_actor_wait_60_frames(StgRec *obj) {
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 5 differing lines, size 128 -> 120 B. */
    s16 countdown;
    StgArea308 *sub;

    sub = (StgArea308 *)((u8 *)obj + 0x308); /* PS1-layout */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0;
        obj->vel_x = 0;
        obj->f30C = 0x3C;
        obj->f310 = 0;
        obj->f308 = obj->f308 & 0xFEFF;
        /* fallthrough */
    case 1:
        countdown = sub->f30C - 1;
        sub->f30C = countdown;
        if (countdown < 0) {
            sub->f308 |= 1;
        }
        return;
    }
}

extern u32 St05_paired_mode1_steps[];

/* Slot 1 of the f09 table St05_paired_actor_mode_handlers (run by Stg_update_paired_actor): state = f03, then runs the route step St05_paired_mode1_steps[f03]
 * (St05_step_route_walk_and_swap, St05_step_route_walk, St05_step_route_walk_with_range_gate).
 * Copy: St05_set_state_and_dispatch_f03_b (slot 2, table St05_paired_mode2_steps). */
void St05_set_state_and_dispatch_f03(StgRec *obj) {
    u32 idx;

    idx = obj->f03;
    obj->state = idx;
    PS1_FN(StgFn, St05_paired_mode1_steps[idx])(obj);
}

extern u32 St05_paired_mode2_steps[];

/* Slot 2 of the f09 table St05_paired_actor_mode_handlers: state = f03, then runs the route step St05_paired_mode2_steps[f03]
 * (St05_step_route_walk_and_retreat_0, an empty slot 1, St05_step_route_walk_and_retreat_2).
 * The same code as St05_set_state_and_dispatch_f03 with its own table. */
void St05_set_state_and_dispatch_f03_b(StgRec *obj) {
    u32 idx;

    idx = obj->f03;
    obj->state = idx;
    PS1_FN(StgFn, St05_paired_mode2_steps[idx])(obj);
}

/* The box (centre x, z and extent w, h) that the sub-record's box address points at. */
typedef struct {
    u8 pad0[4];
    s16 x;
    s16 z;
    u16 w;
    u16 h;
} St05Box;
PS1_LAYOUT(St05Box, 0xC);

/* The sub-record at +0x308 of the record as St05_step_chase_retreat uses it. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[6];
    s16 f08;        /* 0x08 */
    u8 pad0A[0x2A];
    u32 comp;       /* 0x34, address of an object whose byte +0xE holds flags (PS1_P) */
    u32 f38;        /* 0x38 */
    u32 box;        /* 0x3C, address of a St05Box (PS1_P) */
    SVECTOR target; /* 0x40, the point the record turns toward */
} St05Chase308;
PS1_LAYOUT(St05Chase308, 0x48);

extern u16 St05_route_walk_speeds[];

/* Moves forward into the approach box, reducing speed when outside it.
 * Inside the box, turns toward the chase target while moving.
 * Sets the completion flag when the turn reaches the target. */
void St05_step_chase_approach(StgRec *actor) {
    St05Chase308 *sub;
    St05Box *box;
    s32 box_width;
    s32 box_height;
    s32 dx;
    s32 dz;
    s32 turn;
    s16 speed; /* speed stays s16: widening it changes the code (as in St05_step_chase_retreat) */

    sub = (St05Chase308 *)((u8 *)actor + 0x308); /* PS1-layout */
    switch (actor->state) {
    case 0:
        actor->state = 1;
        sub->f08 = 0;
        sub->flags &= 0xFEFF;
        /* fallthrough */
    case 1:
        box = PS1_P(St05Box, sub->box);
        box_width = box->w;
        box_height = box->h;
        /* dx and dz are both computed before the tests: written inside the && they are formed after the first test */
        dx = actor->pos.x - (box->x - ((s16)box_width >> 1));
        dz = actor->pos.z - (box->z - ((s16)box_height >> 1));
        if ((u32)dx < (u32)(s16)box_width && (u32)dz < (u32)(s16)box_height) {
            actor->state = 2;
            goto face; /* the box hit enters the facing case at once, in the same call */
        }
        speed = actor->vel_x;
        if (((s16)St05_route_walk_speeds[0] >> 1) < speed) {
            actor->vel_x = speed - actor->accel_x;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        return;
    case 2:
face:
        /* the bearing is narrowed to s16 as the asm does (sll/sra 16): without the cast 5 lines differ and the function shrinks from 464 to 460 bytes */
        if ((((actor->f56 - (s16)Bearing_between_svec((SVECTOR *)&actor->pos, &sub->target)) + 0x200) & 0xFFF) < 0x400) {
            actor->state = 3;
        }
        /* fallthrough */
    case 3:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, &sub->target, actor->f56, actor->f66);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        if ((s16)turn == 0) {
            sub->flags |= 1;
            PS1_P(u8, sub->comp)[0xE] &= 0xFB;
        }
        return;
    }
}

/* Backs into the retreat box and turns toward the target with a half-turn yaw offset.
 * Sets the retreat flag on entry and marks completion when the turn reaches its target. */
void St05_step_chase_retreat(StgRec *actor) {
    St05Chase308 *sub;
    St05Box *box;
    s32 box_width;
    s32 box_height;
    s32 dx;
    s32 dz;
    s32 ang;
    s32 turn;
    s16 speed; /* speed stays s16: widening it changes 16 listing lines and shrinks the function from 420 to 416 bytes */

    sub = (St05Chase308 *)((u8 *)actor + 0x308); /* PS1-layout */
    switch (actor->state) {
    case 0:
        actor->state = 1;
        sub->f08 = 0;
        sub->flags |= 0x100;
        /* fallthrough */
    case 1:
        box = PS1_P(St05Box, sub->box);
        box_width = box->w;
        box_height = box->h;
        /* dx and dz are both computed before the tests: written inside the && they are formed after the first test */
        dx = actor->pos.x - (box->x - ((s16)box_width >> 1));
        dz = actor->pos.z - (box->z - ((s16)box_height >> 1));
        if ((u32)dx < (u32)(s16)box_width && (u32)dz < (u32)(s16)box_height) {
            actor->state = 2;
            goto chase; /* the box hit enters the chase case at once, in the same call */
        }
        speed = actor->vel_x;
        if (((s16)St05_route_walk_speeds[0] >> 1) < speed) {
            actor->vel_x = speed - actor->accel_x;
        }
        Actor_move_by_heading((u8 *)actor, -actor->vel_x, 0, 0);
        return;
    case 2:
chase:
        ang = actor->f56;
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, &sub->target, (ang + 0x800) & 0xFFF, actor->f66);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)actor, -actor->vel_x, 0, 0);
        if ((s16)turn == 0) {
            sub->flags |= 1;
            PS1_P(u8, sub->comp)[0xE] &= 0xFB;
        }
        return;
    }
}

/* Mode 5 of St05_paired_actor_mode_handlers (the modes of St05_step_chase_approach / St05_step_chase_retreat): a timed wait between moves.
 * State step: on entry (state 0) it arms the timer and the half angle from the per-kind table; then counts the timer down
 * and, when it runs out, sets flag bit 0 and moves to mode 4. */
void St05_step_chase_timed_wait(StgRec *obj) {
    /* NEEDED (formlint): local `timer`: s16 -> s32: 5 differing lines, size 172 -> 164 B. */
    s16 timer; /* s16: the timer is a halfword; s32 changes 5 lines and shrinks the function from 172 to 164 bytes */
    /* NEEDED (formlint): local `ang`: s16 -> s32: 3 differing lines, size 172 -> 168 B. */
    s16 ang;   /* s16: the table angle, read before the stores so its load is hoisted; s32 changes 3 lines and shrinks it from 172 to 168 bytes */
    StgTabRec *tab;

    tab = (StgTabRec *)((u8 *)obj + 0x308); /* PS1-layout */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 3;
        ang = St05_route_walk_speeds[obj->f03];
        obj->f30C = 5;
        obj->f310 = 0;
        obj->f308 = obj->f308 & 0xFEFF;
        obj->vel_x = ang >> 1;
        /* fallthrough */
    case 1:
        timer = tab->f04 - 1;
        tab->f04 = timer;
        if (timer < 0) {
            *(u16 *)tab |= 1;
            obj->anim_id = 4;
        }
        return;
    }
}


/* Switch on state, sub = the record at +0x308. 0: state = 1, fAC = 5, sub f08 = 0, f308 &= 0xFEFF; falls into state 1. 1: when St05_route_walk_speeds[f03] / 2 < f44: f44 -= f4C, Actor_move_by_heading(rec, f44, 0, 0) and return (one step per call, not a loop);
 * otherwise state = 2, fAC = 6, f44 = 0, sub f04 = 0xA and falls into state 2. 2: sub f04 counts down, below 0 sets mask 0x01 of f308. */
void St05_step_actor_brake_forward(StgRec *obj) {
    /* NEEDED (formlint): local `next_speed`: s16 -> s32: 16 differing lines, size 276 -> 264 B. */
    s16 next_speed;
    /* NEEDED (formlint): local `speed`: s16 -> s32: 13 differing lines, size 276 -> 272 B. */
    s16 speed;
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 7 differing lines, size 276 -> 268 B. */
    s16 countdown;
    /* NEEDED (formlint): local `state`: u8 -> u32: 13 differing lines, size 276 -> 256 B. */
    u8 state;
    StgTabRec *sub;

    state = obj->state;
    sub = (StgTabRec *)((u8 *)obj + 0x308); /* PS1-layout */
    switch (state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 5;
        sub->f08 = 0;
        obj->f308 = (u16) (obj->f308 & 0xFEFF);
        /* fallthrough */
    case 1:
        speed = obj->vel_x;
        if (((s32) ((u32) St05_route_walk_speeds[obj->f03] << 0x10) >> 0x11) < speed) {
            next_speed = speed - obj->accel_x;
            obj->vel_x = next_speed;
            Actor_move_by_heading((u8 *) obj, (s32) next_speed, 0, 0);
            return;
        }
        obj->state = 2;
        obj->anim_id = 6;
        obj->vel_x = 0;
        sub->f04 = 0xA;
        /* fallthrough */
    case 2:
        countdown = sub->f04 - 1;
        sub->f04 = countdown;
        if (countdown < 0) {
            *(u16 *)sub |= 1;
        }
        return;
    }
}

/* As St05_step_actor_brake_forward but state 0 sets f308 |= 0x100 and state 1 calls Actor_move_by_heading(rec, -f44, 0, 0). */
void St05_step_actor_brake_reverse(StgRec *obj) {
    /* NEEDED (formlint): local `next_speed`: s16 -> s32: 16 differing lines, size 280 -> 268 B. */
    s16 next_speed;
    /* NEEDED (formlint): local `speed`: s16 -> s32: 13 differing lines, size 280 -> 276 B. */
    s16 speed;
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 7 differing lines, size 280 -> 272 B. */
    s16 countdown;
    /* NEEDED (formlint): local `state`: u8 -> u32: 13 differing lines, size 280 -> 260 B. */
    u8 state;
    StgTabRec *sub;

    state = obj->state;
    sub = (StgTabRec *)((u8 *)obj + 0x308); /* PS1-layout */
    switch (state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 5;
        sub->f08 = 0;
        obj->f308 = (u16) (obj->f308 | 0x100);
        /* fallthrough */
    case 1:
        speed = obj->vel_x;
        if (((s32) ((u32) St05_route_walk_speeds[obj->f03] << 0x10) >> 0x11) < speed) {
            next_speed = speed - obj->accel_x;
            obj->vel_x = next_speed;
            Actor_move_by_heading((u8 *) obj, (s32) -next_speed, 0, 0);
            return;
        }
        obj->state = 2;
        obj->anim_id = 6;
        obj->vel_x = 0;
        sub->f04 = 0xA;
        /* fallthrough */
    case 2:
        countdown = sub->f04 - 1;
        sub->f04 = countdown;
        if (countdown < 0) {
            *(u16 *)sub |= 1;
        }
        return;
    }
}

extern u32 St05_route_walk_rows[];
extern u16 St05_route_walk_accels[];
void Chase_reset(u8 *arg0);

/* Route rows hold signed x/z coordinates and byte-sized links (including the
 * sentinel slot at +0x10 used when the selector returns 4). */
typedef struct {
    u16 id, unused02;
    s16 x, z;
    u8 unused08[4];
    s8 links[8];
} St05WalkRow;
PS1_LAYOUT(St05WalkRow, 0x14);

/* Route state at actor +0x308; stored addresses retain their PS1 width. */
typedef struct {
    u16 flags, random;
    s16 timer;
    u8 unused06[0x2E];
    u32 companion, current, previous;
    SVECTOR target;
    u8 unused48, previous_id;
    s8 direction, old_direction;
    u8 unused4C[4];
    u16 blocked;
    s16 cooldown;
    u8 unused54[4];
} St05WalkSub;
PS1_LAYOUT(St05WalkSub, 0x58);

/* Walks the linked route and selects the next exit within the waypoint
 * threshold. The route flag and cooldown can trigger a descriptor swap
 * through St05_swap_route_descriptors after movement. */
void St05_step_route_walk_and_swap(StgRec *obj) {
    St05WalkSub *sub;
    St05WalkRow *waypoint;
    s32 dx;
    s32 dz;
    /* NEEDED (formlint): local `exit_offset`: s16 -> s32: 14 differing lines. */
    s16 exit_offset; /* NEEDED: s32 changes 14 listing lines. */
    /* NEEDED (formlint): local `direction`: s8 -> s32: 12 differing lines, size 572 -> 568 B. */
    s8 direction; /* NEEDED: s32 changes 12 lines, 572 -> 568 B. */

    sub = (St05WalkSub *)((u8 *)obj + 0x308); /* PS1-layout */
    switch (obj->f0B) {
    case 0:
        obj->f0B = 1;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines, size 572 -> 568 B. */
        obj->accel_x = (s16)St05_route_walk_accels[obj->f03] >> 1; /* store order kept for the match: the original loads the table entry before it clears f310 */
        /* Signed table value; removing the cast changes 10 lines, 572 -> 568 B. */
        obj->f310 = 0;
        Chase_reset((u8 *)obj + 0x32C); /* PS1-layout */
        obj->f308 &= 0xFEEF;
        /* fallthrough */
    case 1:
        waypoint = PS1_P(St05WalkRow, sub->current);
        dx = obj->pos.x - waypoint->x;
        dz = obj->pos.z - waypoint->z;
        if (dx * dx + dz * dz <= 0x1FFFFF) {
            exit_offset = St05_select_actor_exit_direction(obj);
            sub->previous_id = PS1_P(St05WalkRow, sub->current)->id;
            sub->previous = sub->current;
            sub->current = PS1_A(PS1_P(St05WalkRow, St05_route_walk_rows[obj->f03]) + PS1_P(St05WalkRow, sub->current + exit_offset)->links[0]); /* the waypoint picked by the byte offset exit_offset */
            sub->target.vx = PS1_P(St05WalkRow, sub->current)->x;
            sub->target.vy = 0;
            sub->target.vz = PS1_P(St05WalkRow, sub->current)->z;
            direction = exit_offset & 3;
            if (sub->direction != direction) {
                obj->f09 = 3;
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
                *(u8 *)PS1_P(u8, sub->companion + 0xE) |= 4;
            }
            sub->direction = direction;
            sub->flags &= 0xFFEF;
        } else {
            obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, &sub->target, obj->f56, 0x800)) & 0xFFF;
        }
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if (obj->vel_x < (s16)St05_route_walk_speeds[obj->f03]) { /* Signed limit; removing the cast changes 1 listing line. */
            obj->vel_x = obj->vel_x + obj->accel_x;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        if (sub->cooldown == 0) {
            if (sub->flags & 0x10) {
                sub->flags |= 0x21;
                St05_swap_route_descriptors(obj);
            }
        }
        return;
    }
}



/* Walks to the current waypoint, selects a linked exit on arrival and
 * updates the turn state when the new direction differs. The acceleration
 * and speed limit come from the actor's route variant. */
void St05_step_route_walk(StgRec *obj) {
    St05WalkSub *sub;
    St05WalkRow *waypoint;
    s32 dx;
    s32 dz;
    /* NEEDED (formlint): local `exit_offset`: s16 -> s32: 14 differing lines. */
    s16 exit_offset; /* stays s16: widening it changes 14 listing lines */
    /* NEEDED (formlint): local `direction`: s8 -> s32: 11 differing lines, size 500 -> 496 B. */
    s8 direction; /* stays s8: widening it changes 11 lines and shrinks the function from 500 to 496 bytes */
    s32 turn;

    sub = (St05WalkSub *)((u8 *)obj + 0x308); /* PS1-layout */
    switch (obj->f0B) {
    case 0:
        obj->f0B = 1;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 9 differing lines, size 500 -> 496 B. */
        turn = (s16)St05_route_walk_accels[obj->f03] >> 1; /* read before the flag stores: the original loads the table entry first */
        /* Signed table value; removing the cast changes 9 lines, 500 -> 496 B. */
        obj->f310 = 0;
        obj->f308 &= 0xFEFF;
        obj->accel_x = turn;
        /* fallthrough */
    case 1:
        waypoint = PS1_P(St05WalkRow, sub->current);
        dx = obj->pos.x - waypoint->x;
        dz = obj->pos.z - waypoint->z;
        if (dx * dx + dz * dz <= 0x1FFFFF) {
            exit_offset = St05_select_actor_exit_direction(obj);
            sub->previous_id = PS1_P(St05WalkRow, sub->current)->id;
            sub->previous = sub->current;
            sub->current = PS1_A(PS1_P(St05WalkRow, St05_route_walk_rows[obj->f03]) + PS1_P(St05WalkRow, sub->current + exit_offset)->links[0]); /* the waypoint picked by the byte offset exit_offset */
            sub->target.vx = PS1_P(St05WalkRow, sub->current)->x;
            sub->target.vy = 0;
            sub->target.vz = PS1_P(St05WalkRow, sub->current)->z;
            direction = exit_offset & 3;
            if (sub->direction != direction) {
                obj->f09 = 3;
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
                *(u8 *)PS1_P(u8, sub->companion + 0xE) |= 4;
            }
            sub->direction = direction;
        } else {
            obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, &sub->target, obj->f56, 0x800)) & 0xFFF;
        }
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if (obj->vel_x < (s16)St05_route_walk_speeds[obj->f03]) { /* Signed limit; removing the cast changes 1 listing line. */
            obj->vel_x = obj->vel_x + obj->accel_x;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        return;
    }
}

/* Walks the linked route with movement probe setup on entry.
 * After movement, requests the next action with flags 0x21 when the
 * route flag, cooldown and f80 threshold all allow it. */
void St05_step_route_walk_with_range_gate(StgRec *obj) {
    St05WalkSub *sub;
    St05WalkRow *waypoint;
    s32 dx;
    s32 dz;
    /* NEEDED (formlint): local `exit_offset`: s16 -> s32: 14 differing lines. */
    s16 exit_offset; /* NEEDED: s32 changes 14 listing lines. */
    /* NEEDED (formlint): local `direction`: s8 -> s32: 11 differing lines, size 584 -> 580 B. */
    s8 direction; /* NEEDED: s32 changes 11 lines, 584 -> 580 B. */

    sub = (St05WalkSub *)((u8 *)obj + 0x308); /* PS1-layout */
    switch (obj->f0B) {
    case 0:
        obj->f0B = 1;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 9 differing lines, size 584 -> 580 B. */
        obj->accel_x = (s16)St05_route_walk_accels[obj->f03] >> 1; /* store order kept for the match: the original loads the table entry before it clears f310 */
        /* Signed table value; removing the cast changes 9 lines, 584 -> 580 B. */
        obj->f310 = 0;
        Chase_reset((u8 *)obj + 0x32C); /* PS1-layout */
        obj->f308 &= 0xFEFF;
        /* fallthrough */
    case 1:
        waypoint = PS1_P(St05WalkRow, sub->current);
        dx = obj->pos.x - waypoint->x;
        dz = obj->pos.z - waypoint->z;
        if (dx * dx + dz * dz <= 0x1FFFFF) {
            exit_offset = St05_select_actor_exit_direction(obj);
            sub->previous_id = PS1_P(St05WalkRow, sub->current)->id;
            sub->previous = sub->current;
            sub->current = PS1_A(PS1_P(St05WalkRow, St05_route_walk_rows[obj->f03]) + PS1_P(St05WalkRow, sub->current + exit_offset)->links[0]); /* the waypoint picked by the byte offset exit_offset */
            sub->target.vx = PS1_P(St05WalkRow, sub->current)->x;
            sub->target.vy = 0;
            sub->target.vz = PS1_P(St05WalkRow, sub->current)->z;
            direction = exit_offset & 3;
            if (sub->direction != direction) {
                obj->f09 = 3;
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
                *(u8 *)PS1_P(u8, sub->companion + 0xE) |= 4;
            }
            sub->direction = direction;
            sub->flags &= 0xFFEF;
        } else {
            obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, &sub->target, obj->f56, 0x800)) & 0xFFF;
        }
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if (obj->vel_x < (s16)St05_route_walk_speeds[obj->f03]) { /* Signed limit; removing the cast changes 1 listing line. */
            obj->vel_x = obj->vel_x + obj->accel_x;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        if (sub->cooldown == 0) {
            if ((sub->flags & 0x10) && (u32)obj->f80 <= 0x120000) {
                sub->flags |= 0x21;
            }
        }
        return;
    }
}

/* Steps a route-following actor (route slot 0 of St05_paired_mode2_steps, run by St05_set_state_and_dispatch_f03_b on f03): selects the
 * next row near a waypoint and turns while approaching it; re-entered after a turn (route flag 0x40) with
 * a link back from the previous row, it backs away from that row instead, then waits out a pause
 * (animation 6, 10 ticks), sets f09 = 5 and swaps the route (St05_swap_route_descriptors). */
/* FAKEMATCH(parked-const, carry-temp, edited body): `value` parks the constant -1 for one test with no loop (refused 2026-11-04) and is then reused for the distance; `old` carries the old direction across the `route->direction` store (a carry temp, refused 2026-11-02, stagebig1 `old_dir` ruling). */
void St05_step_route_walk_and_retreat_0(StgRec *rec) {
    /* Unused frame slot sp+0x10..0x1F, shared at the same offsets with the same-file siblings St05_step_route_walk_and_retreat_2, Stg_step_paired_actor_state_a and
     * Stg_step_paired_actor_state_b (11-07 rule): their original frames are also 0x30 with s0 at 0x20, and nothing touches sp+0x10..0x1F. */
    s32 unused[2];
    s32 value = -1; /* -1 (no link) for the link test of case 0, then the squared distance of cases 2 and 3: the asm holds -1 in a1 from the prologue and sums the distance into a1 */
    St05WalkSub *route = (St05WalkSub *)((u8 *)rec + 0x308); /* PS1-layout */
    St05WalkRow *row;
    s32 dx, dz;
    s16 direction; /* asm sign-extends both selector returns before comparing */

    switch (rec->f0B) {
    case 0:
        /* Initialize the actor's movement state before its route flags. */
        rec->f0B = 2;
        rec->accel_x = (s16)St05_route_walk_accels[rec->f03] >> 1;
        route->flags |= 0x100;
        if (route->flags & 0x40) {
            if (PS1_P(St05WalkRow, route->previous)->links[(route->direction + 2) & 3] != value) {
                rec->f0B = 3;
                route->blocked |= 0x8000 >> ((route->old_direction + 2) & 3);
                goto retreat;
            }
        }
        route->flags &= ~0x40;
        /* fallthrough */
    case 2:
        row = PS1_P(St05WalkRow, route->current);
        dx = rec->pos.x - row->x;
        dz = rec->pos.z - row->z;
        /* MULT/ADDU keep the low word, even for extreme s16 coordinates. */
        value = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
        if (value <= 0x1FFFFF) {
            direction = St05_select_adjacent_route_exit(rec);
            if (direction != 4) {
                rec->f0B = 3;
                direction = route->direction;
            } else {
                direction = St05_select_actor_exit_direction(rec);
                if (route->direction != direction) {
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    route->flags |= 0x40;
                    PS1_P(u8, route->companion)[0xE] |= 4;
                }
            }
            route->previous_id = PS1_P(St05WalkRow, route->current)->id;
            route->previous = route->current;
            route->current = St05_route_walk_rows[rec->f03] + (s32)PS1_P(St05WalkRow, route->current)->links[direction] * 0x14;
            route->target.vx = PS1_P(St05WalkRow, route->current)->x;
            route->target.vy = 0;
            route->target.vz = PS1_P(St05WalkRow, route->current)->z;
            {
                s8 old = route->direction; /* the asm stores the new direction first, so the old one is read before that store */
                direction &= 3;
                route->direction = direction;
                route->old_direction = old;
            }
        } else {
            s32 heading = rec->f56;
            s32 turn = Bearing_step_yaw((SVECTOR *)&rec->pos, &route->target, (heading + 0x800) & 0xFFF, 0x800);
            rec->f56 = (rec->f56 + (u32)turn) & 0xFFF;
        }
        goto move;
    case 3:
retreat:
        row = PS1_P(St05WalkRow, route->previous);
        dx = rec->pos.x - row->x;
        dz = rec->pos.z - row->z;
        value = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
        if (value > 0x200000) {
            rec->f0B = 4;
            rec->anim_id = 6;
            rec->vel_x = 0;
            route->timer = 10;
            goto wait;
        }
move:
        if (rec->vel_x < (s16)St05_route_walk_speeds[rec->f03]) {
            rec->vel_x = (u16)rec->vel_x + (u16)rec->accel_x;
        }
        Actor_move_by_heading((u8 *)rec, -rec->vel_x, 0, 0);
        break;
    case 4:
wait:
        route->timer = (u16)route->timer - 1; /* the test reloads the stored halfword: a cached local of its type gives 3 differing lines */
        if (route->timer < 0) {
            rec->f09 = 5;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            route->flags &= ~0x20;
            if (!(route->flags & 0x40)) {
                route->blocked |= 0x8000 >> ((route->direction + 2) & 3);
            }
            St05_swap_route_descriptors(rec);
            route->cooldown = 0x78;
            route->flags &= ~0x40;
        }
        break;
    }
}

/* Slot 2 of St05_paired_mode2_steps: the same code as St05_step_route_walk_and_retreat_0 (selects/turns/moves,
 * retreats, then expires the pause through the same route flags and helpers). */
/* FAKEMATCH(parked-const, carry-temp, edited body): `value` parks the constant -1 for one test with no loop (refused 2026-11-04) and is then reused for the distance; `old` carries the old direction across the `route->direction` store (a carry temp, refused 2026-11-02, stagebig1 `old_dir` ruling). */
void St05_step_route_walk_and_retreat_2(StgRec *rec) {
    /* Unused frame slot sp+0x10..0x1F, shared at the same offsets with the same-file siblings St05_step_route_walk_and_retreat_0, Stg_step_paired_actor_state_a and
     * Stg_step_paired_actor_state_b (11-07 rule): their original frames are also 0x30 with s0 at 0x20, and nothing touches sp+0x10..0x1F. */
    s32 unused[2];
    s32 value = -1; /* -1 (no link) for the link test of case 0, then the squared distance of cases 2 and 3: the asm holds -1 in a1 from the prologue and sums the distance into a1 */
    St05WalkSub *route = (St05WalkSub *)((u8 *)rec + 0x308); /* PS1-layout */
    St05WalkRow *row;
    s32 dx, dz;
    s16 direction; /* asm sign-extends both selector returns before comparing */

    switch (rec->f0B) {
    case 0:
        /* Initialize the actor's movement state before its route flags. */
        rec->f0B = 2;
        rec->accel_x = (s16)St05_route_walk_accels[rec->f03] >> 1;
        route->flags |= 0x100;
        if (route->flags & 0x40) {
            if (PS1_P(St05WalkRow, route->previous)->links[(route->direction + 2) & 3] != value) {
                rec->f0B = 3;
                route->blocked |= 0x8000 >> ((route->old_direction + 2) & 3);
                goto retreat;
            }
        }
        route->flags &= ~0x40;
        /* fallthrough */
    case 2:
        row = PS1_P(St05WalkRow, route->current);
        dx = rec->pos.x - row->x;
        dz = rec->pos.z - row->z;
        /* MULT/ADDU keep the low word, even for extreme s16 coordinates. */
        value = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
        if (value <= 0x1FFFFF) {
            direction = St05_select_adjacent_route_exit(rec);
            if (direction != 4) {
                rec->f0B = 3;
                direction = route->direction;
            } else {
                direction = St05_select_actor_exit_direction(rec);
                if (route->direction != direction) {
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    route->flags |= 0x40;
                    PS1_P(u8, route->companion)[0xE] |= 4;
                }
            }
            route->previous_id = PS1_P(St05WalkRow, route->current)->id;
            route->previous = route->current;
            route->current = St05_route_walk_rows[rec->f03] + (s32)PS1_P(St05WalkRow, route->current)->links[direction] * 0x14;
            route->target.vx = PS1_P(St05WalkRow, route->current)->x;
            route->target.vy = 0;
            route->target.vz = PS1_P(St05WalkRow, route->current)->z;
            {
                s8 old = route->direction; /* the asm stores the new direction first, so the old one is read before that store */
                direction &= 3;
                route->direction = direction;
                route->old_direction = old;
            }
        } else {
            s32 heading = rec->f56;
            s32 turn = Bearing_step_yaw((SVECTOR *)&rec->pos, &route->target, (heading + 0x800) & 0xFFF, 0x800);
            rec->f56 = (rec->f56 + (u32)turn) & 0xFFF;
        }
        goto move;
    case 3:
retreat:
        row = PS1_P(St05WalkRow, route->previous);
        dx = rec->pos.x - row->x;
        dz = rec->pos.z - row->z;
        value = (u32)dx * (u32)dx + (u32)dz * (u32)dz;
        if (value > 0x200000) {
            rec->f0B = 4;
            rec->anim_id = 6;
            rec->vel_x = 0;
            route->timer = 10;
            goto wait;
        }
move:
        if (rec->vel_x < (s16)St05_route_walk_speeds[rec->f03]) {
            rec->vel_x = (u16)rec->vel_x + (u16)rec->accel_x;
        }
        Actor_move_by_heading((u8 *)rec, -rec->vel_x, 0, 0);
        break;
    case 4:
wait:
        route->timer = (u16)route->timer - 1; /* the test reloads the stored halfword: a cached local of its type gives 3 differing lines */
        if (route->timer < 0) {
            rec->f09 = 5;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            route->flags &= ~0x20;
            if (!(route->flags & 0x40)) {
                route->blocked |= 0x8000 >> ((route->direction + 2) & 3);
            }
            St05_swap_route_descriptors(rec);
            route->cooldown = 0x78;
            route->flags &= ~0x40;
        }
        break;
    }
}

/* Arms the linked actor and runs two countdowns. After the waits,
 * the position threshold clears its temporary flags and ends the step. */
void St05_step_actor_timed_release_gate(StgRec *actor) {
    s16 *route_state = (s16 *)((u8 *)actor + 0x308); /* PS1-layout: the route_state-record at +0x308 (flags +0, counter +4) */

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 6;
        actor->vel_x = 0;
        actor->f30C = 0xA;
        actor->f310 = 0;
        *(u8 *)PS1_P(u8, actor->f33C + 0xE) |= 5;
        actor->f308 &= 0xFEFF;
        /* fallthrough */
    case 1:
        route_state[2]--;
        if (route_state[2] >= 0) {
            return;
        }
        actor->state = 2;
        route_state[2] = 0x78;
        /* fallthrough */
    case 2:
        route_state[2]--;
        if (route_state[2] >= 0) {
            return;
        }
        actor->state = 3;
        /* fallthrough */
    case 3:
        if ((u32)actor->f80 > 0x120000U) {
            ((St05WalkSub *)route_state)->flags |= 1;
            *PS1_P(u8, ((St05WalkSub *)route_state)->companion + 0xE) &= 0xFA; /* PS1-layout: add the byte offset before address translation */
        }
        break;
    }
}

void Stage_pickup_drop_first(void *, void *);
u8 *Pool_take_small_effect(void);

/* State 0: state = 1, fAC = 0xD, f30C = 0x3C, f310 = 0, the record at f33C gets f09 = 2 and its +0xA halfword = 0, f308 &= 0xFEFF; falls into state 1. State 1: the counter at +0x30C counts down; below 0: fx = Pool_take_small_effect(), and when it is
 * not NULL: kind = 5, f2 = 0x80, f3 = 0x42, f38 = the position at f180. Then Pool_defer_class20_free(rec) when f308 & 0x200; f0E = 0, f0F = 0, f00 &= 0xFC, Stage_pickup_drop_first(rec, &pos). */
void St05_step_timed_actor_fx_and_drop(StgRec *r) {
    StgFx *fx;
    s16 *sub = (s16 *)((u8 *)r + 0x308); /* PS1-layout: the sub-record at +0x308 (flags +0, counter +4) */

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0xD;
        r->f30C = 0x3C;
        r->f310 = 0;
        PS1_P(StgRec, r->f33C)->f09 = 2;
        *(u16 *)((u8 *)PS1_P(StgRec, r->f33C) + 0xA) = 0; /* PS1-layout: state and f0B */
        r->f308 &= 0xFEFF;
        /* fallthrough */
    case 1:
        sub[2]--;
        if (sub[2] >= 0) {
            return;
        }
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x42;
            fx->pos = *(StgPos *)r->f180;
        }
        if (*(u16 *)sub & 0x200) {
            Pool_defer_class20_free((u8 *)r);
        }
        r->f0E = 0;
        r->f0F = 0;
        r->f00 &= 0xFC;
        Stage_pickup_drop_first(r, &r->pos);
        break;
    }
}

/* State 0: state = 1, fAC = 6, f44 = 0, f30C = 0xA, f310 = 0, f308 &= 0xFEFF; falls into state 1. State 1: the counter at +0x30C counts down; below 0: state = 2, and (state 2 as well) when the word at +0xC of the record at f33C,
 * masked with 0x420000, is not 0x20000: f308 |= 1. */
void St05_step_actor_halt_then_wait_companion(StgRec *r) {
    u32 countdown;
    s32 state;
    u8 *sub_bytes;

    state = r->state;
    sub_bytes = (u8 *)r + 0x308; /* PS1-layout: the flags and timer at 0x308 */
    switch (state) {
    case 0:
        r->state = 1U;
        r->anim_id = 6;
        r->vel_x = 0;
        r->f30C = 0xA;
        r->f310 = 0;
        r->f308 = r->f308 & 0xFEFF;
        /* fallthrough */
    case 1:
        /* PS1-layout: record views use the explicit byte offsets below. */
        countdown = *(u16 *)(sub_bytes + 4) - 1;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u16 *)(sub_bytes + 4) = countdown;
        if ((s32) ((u32) countdown << 16) < 0) {
            r->state = 2U;
        case 2:
            /* PS1-layout: the companion word spans the four bytes at +0xC. */
            if ((*(u32 *)(PS1_P(u8, ((St05WalkSub *)sub_bytes)->companion) + 0xC) & 0x420000) != 0x20000) {
                ((St05WalkSub *)sub_bytes)->flags |= 1;
            }
        }
        return;
    }
}

/* Four flag bytes: a byte-aligned type so that the copy of St05_eligible_exits_zero is an lwl/lwr pair. */
typedef struct { u8 b[4]; } St05Hit4;
PS1_LAYOUT(St05Hit4, 4);
extern const St05Hit4 St05_eligible_exits_zero; /* four zero bytes of .rodata, also copied by St05_select_adjacent_route_exit */

/* Picks an eligible route link using the movement mode and player bearing.
 * Clears the temporary blocked-direction mask and returns 4 if no link qualifies. */
s32 St05_select_actor_exit_direction(StgRec *obj) {
    St05Hit4 eligible_exits = St05_eligible_exits_zero;
    St05WalkSub *sub = (St05WalkSub *)((u8 *)obj + 0x308); /* PS1-layout: sub-record at +0x308 */
    s16 eligible_count; /* eligible_count, direction and exit_index stay s16: widening any of them to s32 changes the code (25, 39 and 10 listing lines) */
    s16 direction; /* asm: `sll v1,a1,16; sra a0,v1,16` narrows the counter (a1/a0) that an addiu steps */
    s16 exit_index;
    s32 exit_id;

    if (obj->f03 == 1) {
        u32 player_direction = (u32)((Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos) + 0x200) & 0xFFF) >> 0xA;
        exit_id = PS1_P(St05WalkRow, obj->f340)->links[player_direction];
        if (exit_id != -1 && *(s8 *)((u8 *)obj + 0x351) != exit_id && !(*(u16 *)((u8 *)obj + 0x358) & (0x8000 >> player_direction))) { /* PS1-layout */
            eligible_exits.b[player_direction] = 1;
            eligible_count = 1;
            goto clear_flags; /* the shared tail: skip the scan */
        }
    }
    eligible_count = 0;
    direction = 0;
    do { /* a do-while with direction++ at the end: the for form puts the skip branch on a different target */
        exit_id = PS1_P(St05WalkRow, sub->current)->links[direction];
        if (exit_id != -1) {
            if (*(s8 *)((u8 *)sub + 0x49) != exit_id) { /* PS1-layout: lb, existing previous_id is u8 */
                if (!(sub->blocked & (0x8000 >> direction))) {
                    eligible_exits.b[direction] = 1;
                    eligible_count++;
                }
            }
        }
        direction++;
    } while (direction < 4);
    if (obj->f03 == 0) {
        u8 *player_exit = &eligible_exits.b[(u32)((Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos) + 0x200) & 0xFFF) >> 0xA];
        if (*player_exit != 0 && eligible_count >= 2) {
            *player_exit = 0;
            eligible_count--;
        }
    }
clear_flags:
    sub->blocked = 0;
    if (eligible_count == 0) {
        return 4;
    }
    exit_index = (s32)(sub->random & 3) % eligible_count;
    eligible_count = 0;
    for (direction = 0; direction < 4; direction++) {
        eligible_count += eligible_exits.b[direction];
        if (exit_index < eligible_count) {
            break;
        }
    }
    return direction;
}

/* Selects one of the available exits next to the current direction.
 * The low seed bits choose among them. Returns 4 if the current
 * direction has no link or neither adjacent exit is usable. */
s16 St05_select_adjacent_route_exit(StgRec *actor) {
    St05Hit4 eligible_exits = St05_eligible_exits_zero;
    s16 eligible_count; /* eligible_count, direction, scanned_count and exit_index stay s16: widening any of them changes the code (9, 19, 6 and 17 listing lines) */
    s16 direction; /* asm: `sll v0,a1,16; sra v1,v0,16` narrows the counter (a1/v1) that an addiu steps */
    s16 scanned_count;
    s16 exit_index;
    u32 previous_direction;
    u32 next_direction; /* a second local for the +1 neighbour: sharing previous_direction gives it a0 instead of v1 (3 lines) */
    s8 *descriptor; /* the descriptor table, loaded before the f352 read for the last test; the plain expression loads f352 first (9 lines) */

    previous_direction = (*(s8 *)&actor->f352 - 1) & 3;
    eligible_count = 0;
    /* f340 and f352 are read afresh in each test: caching f340 in a local changes 19 lines and shrinks the function from 348 to 344 bytes */
    if ((PS1_P(s8, actor->f340) + previous_direction)[0xC] != -1) { /* PS1-layout: byte +0xC of the descriptor */
        eligible_exits.b[previous_direction] = 1;
        eligible_count = 1;
    }
    next_direction = (*(s8 *)&actor->f352 + 1) & 3;
    if ((PS1_P(s8, actor->f340) + next_direction)[0xC] != -1) { /* PS1-layout */
        eligible_exits.b[next_direction] = 1;
        eligible_count += 1;
    }
    descriptor = PS1_P(s8, actor->f340);
    descriptor += *(s8 *)&actor->f352;
    if (descriptor[0xC] == -1) { /* PS1-layout: the low byte of f352 indexes the descriptor table */
        return 4;
    }
    if (eligible_count == 0) { /* split from the test above: one return per arm, as in the asm */
        return 4;
    }
    scanned_count = 0;
    exit_index = (actor->f30A & 3) % eligible_count;
    for (direction = 0; direction < 4; direction++) {
        scanned_count = scanned_count + eligible_exits.b[direction];
        if (exit_index < scanned_count) {
            break;
        }
    }
    return direction;
}

/* The hit reaction of the paired actors (the objects whose state table is St05_paired_actor_mode_handlers: called by Stg_update_paired_actor and Stg_step_paired_actor_state_a while bit 1 of the
 * sub-record +0x308's flags is set). The word at +0x31C is the hit it took: the low
 * 24 bits are the damage, bits 27 to 29 say the hit was one that hurts (else only the sound 0xA3 plays). A hurting hit sets bit 0 of the byte +0xF of the companion object (+0x33C);
 * the object's life +0x6E (the old value kept in +0xB2) is reduced by the damage, and when it is used up and the companion's byte +0xE has not bit 7 the object is done for: sound
 * 0xA2, mode +9 = 8, the sub-record's flags lose bit 1 and get bit 2, the companion's byte +0xE = 0x40. Otherwise sound 0xA0. Either way the colour +0x15E is white (0x7FFF) and bit 1 of the
 * companion's byte +0xF is set. It always returns 1 (the callers ignore it). The `done` label is the matching form's shared tail. */
s32 St05_paired_actor_take_hit(StgRec *obj) {
    s32 hit = *(s32 *)((u8 *)obj + 0x31C); /* PS1-layout: a word over f31C and f31E */
    s32 dmg = hit & 0x00FFFFFF; /* the damage taken, 24 bits */
    St05WalkSub *sub = (St05WalkSub *)((u8 *)obj + 0x308); /* PS1-layout: flags and companion address */

    if (dmg != 0) {
        if (hit & 0x38000000) {
            PS1_P(u8, obj->f33C)[0xF] |= 1;
            if (obj->f6E <= 0 || (obj->fB2 = obj->f6E, obj->f6E = (u16)obj->f6E - dmg, obj->f6E <= 0)) {
                if (!(*(s8 *)(PS1_P(u8, obj->f33C) + 0xE) & 0x80)) {
                    Sound_queue_command_at(0xA2, &obj->pos);
                    obj->f09 = 8;
                    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
                    sub->flags = (sub->flags & 0xFFFD) | 4;
                    PS1_P(u8, obj->f33C)[0xE] = 0x40;
                    goto done;
                }
            }
            Sound_queue_command_at(0xA0, &obj->pos);
done:
            obj->f15E = 0x7FFF;
            PS1_P(StgRec, sub->companion)->f0F |= 2;
        } else {
            Sound_queue_command_at(0xA3, &obj->pos);
        }
    }
    return 1;
}

extern u32 St05_pair_action_on;
extern u32 St05_pair_check_delay;
extern u32 St05_pair_check_frame;
extern u8 St05_paired_hud_row_h1A[];
extern s32 St05_paired_hud_row_words[];
void Hud_row_take(u8 *, s32, s32, s32, s32);
/* The paired actors' hit reaction with a damage counter at +0x35C (the sibling of St05_paired_actor_take_hit, called by Stg_step_paired_actor_state_b, which runs the same state table St05_paired_actor_mode_handlers, while bit 1 of the sub-record's
 * flags is set). The word at +0x31C is the hit it took: the low 24 bits are the damage, bits 27 to 29 say the hit hurts (else only the sound 0xA3 plays). A hurting hit sets bit 0 of the byte +0xF of
 * the companion object (+0x33C) and takes the damage off the counter +0x35C; while the counter is above 0, or the companion's byte +0xE has bit 7, the sound is 0xA0. When it is used up the sound is
 * 0xA2, scene flag 0x605 is set and, if flag 0x610 was not set, the request (4, 5) of Moji_start_stage_message is made, flag 0x610 is set and the globals St05_pair_action_on, St05_pair_check_delay and St05_pair_check_frame are set
 * to 0, 8 and the scratchpad byte 0. Either way the colour +0x15E is white (0x7FFF) and bit 1 of the companion's byte +0xF is set. Last, whenever scene flag 0x605 is set the object goes to mode 1,
 * state 5, its and the companion's state and halfword at +9 / +0xA are cleared and Hud_row_take is called (what that does is not known). It always returns 1. */
s32 St05_paired_actor_take_counted_hit(StgRec *obj) {
    s32 hit = *(s32 *)((u8 *)obj + 0x31C); /* PS1-layout: a word over f31C and f31E */
    s32 dmg = hit & 0x00FFFFFF; /* the damage taken, 24 bits */
    u8 *sub = (u8 *)obj + 0x308; /* PS1-layout */
    s32 left;

    if (dmg != 0) {
        if (hit & 0x38000000) {
            /* obj->f33C read again below, not kept: cached in a local, 11 differing lines (424 -> 416 B) */
            PS1_P(u8, obj->f33C)[0xF] |= 1;
            left = *(s32 *)((u8 *)obj + 0x35C) - dmg; /* PS1-layout */
            STG_SET_HALF_PAIR_WORD(obj->f35C, obj->f35E, left);
            if (left <= 0 && !(*(s8 *)(PS1_P(u8, obj->f33C) + 0xE) & 0x80)) {
                Sound_queue_command_at(0xA2, &obj->pos);
                Sce_flag_set(0x605);
                if (Sce_flag_test(0x610) == 0) {
                    Moji_start_stage_message(4, 5);
                    Sce_flag_set(0x610);
                    St05_pair_action_on = 0;
                    St05_pair_check_delay = 8;
                    St05_pair_check_frame = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
                }
            } else {
                Sound_queue_command_at(0xA0, &obj->pos);
            }
            obj->f15E = 0x7FFF;
            PS1_P(StgRec, *(u32 *)(sub + 0x34))->f0F |= 2; /* PS1-layout: companion address */
        } else {
            Sound_queue_command_at(0xA3, &obj->pos);
        }
    }
    if (Sce_flag_test(0x605) != 0) {
        s32 kind;

        obj->f08 = 1;
        obj->f09 = 5;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        PS1_P(StgRec, *(u32 *)(sub + 0x34))->f09 = 0; /* PS1-layout: companion address */
        *(u16 *)(PS1_P(u8, *(u32 *)(sub + 0x34)) + 0xA) = 0; /* PS1-layout */
        kind = obj->f03;
        Hud_row_take((u8 *)obj, 0, St05_paired_hud_row_h1A[kind], 0x60, St05_paired_hud_row_words[kind]);
    }
    return 1;
}

/* Swaps the descriptor pointers f340 and f344. Copies halfword 0 of the old f340 descriptor to byte +0x351, halfword 2 of the old f344 one to the flags at +0x348 and its halfword 3 to +0x34C, clears the halfword at +0x34A, and
 * advances byte +0x352 by 2 (mod 4). */
void St05_swap_route_descriptors(StgRec *r) {
    u32 old_descriptor;
    u32 cur;
    u32 next_countdown;

    /* NEEDED (formlint): reread `r->f344` x3 cached in a new local of the field's own type: 8 differing lines,
     * size 80 -> 72 B. */
    cur = r->f344; /* read first and kept: the original loads f344 up front and stores it to f340 at the end */
    /* NEEDED (formlint): reread `r->f340` x2 cached in a new local of the field's own type: 8 differing lines,
     * size 80 -> 76 B. */
    *((u8 *)r + 0x351) = *PS1_P(u16, r->f340); /* PS1-layout */
    r->sub.flags = PS1_P(u16, r->f344)[2]; /* PS1-layout: descriptor halfword 2 */
    old_descriptor = r->f340;
    STG_SET_BYTE_PAIR(r->sub.f2, r->sub.cnt, 0, 0);
    next_countdown = PS1_P(u16, r->f344)[3]; /* PS1-layout: descriptor halfword 3 */
    r->f340 = cur;
    r->f344 = old_descriptor;
    *((u8 *)r + 0x352) = (*((u8 *)r + 0x352) + 2) & 3; /* PS1-layout */
    r->sub.f4 = next_countdown;
}

extern u32 St05_leash_obj_handlers[];
typedef void StgFnW(StgRec *, u32);

/* Per-frame wrapper of the stage object St05_pool_20_kind_4E_subhandlers names (the st03 Stg_leash_obj_run body): keeps last frame's position, fix and turn (pos2, fix2,
 * rot2), runs the state handler St05_leash_obj_handlers[f08], the shadow (Shadow_queue_actor, size 0xC) while flag bit 1 is set, and from the second frame on Actor_anim_tick_b.
 * The leashed object's per-frame wrapper (entry of St05_pool_20_kind_4E_subhandlers): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *h) {
    /* the record is viewed through a cast at each use (a StgRec * local copy of h: 12 differing lines, 240 -> 252 B) */
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St05_leash_obj_handlers[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0xC, 0x200, 0);
    }
    if (((StgRec *)h)->f0B != 0) {
        Actor_anim_tick_b(h);
    } else {
        ((StgRec *)h)->f0B++;
    }
}

/* Starts the leash object at its ground-relative height and saves that position as home. */
void Stg_leash_obj_init(StgRec *rec) {
    s32 ground_y;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x80;
    rec->f00 |= 2;
    rec->f66 = (rand() & 0xF) - 8;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x01800180;
    STG_SET_SCALEZ_COLOUR(rec, 0x180, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ground_y = Record_height_probe((u8 *)rec) - 0x64;
    rec->pos.y = ground_y;
    rec->f20 = (u32)(s32)ground_y << 0x10;
    ((StgLeashRec *)rec)->home = rec->pos;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->vel_x = 0x10;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->sub.f4 = (rand() & 0x7F) | 1;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08 = 1;
    rec->f0B = 0;
}

/* f56 = (f56 + f66) & 0xFFF; the halfword at +0x34C counts down and at 0 sets f08 = 3, f09 = 0. Then Stg_leash_obj_hover(rec).
 * Slot 1 of the leashed object's state table St05_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *obj) {
    obj->f56 = ((u16)obj->f56 + (u16)obj->f66) & 0xFFF;
    if (--obj->sub.f4 == 0) {
        obj->f08 = 3;
        obj->f09 = 0;
    }
    Stg_leash_obj_hover(obj);
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
void Stg_leash_obj_pick_wander(StgRec *arg0);
/* dist = Math_distance_3s16_rec(&pos, the position at +0x364) >> 7, stored at +0x350. Switch on f09. 0: when dist >= f0D and f0D != 0: f09 = 1; else reset. 1: f56 += Bearing_step_yaw(pos, the +0x364 position, f56, f64)
 * (& 0xFFF); stays unless dist < 2, then reset. Reset = Stg_leash_obj_pick_wander(rec), f08 = 1, f09 = 0. Ends with Stg_leash_obj_hover(rec).
 * Slot 3 of the leashed object's state table St05_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *obj) {
    s32 distance_steps;
    s32 distance_limit;
    /* NEEDED (formlint): local `step`: u8 -> u32: 7 differing lines, size 224 -> 220 B. */
    /* NEEDED (formlint): local `step`: u8 -> s32: 7 differing lines, size 224 -> 220 B. */
    u8 step; /* codegen: the state byte copy; a 32-bit local gives 7 differing lines, 224 -> 220 B */

    distance_steps = Math_distance_3s16_rec((u8 *)&obj->pos, (u8 *)&((StgLeashRec *)obj)->home) >> 7;
    ((StgLeashRec *)obj)->home_dist = distance_steps;
    step = obj->f09;
    switch (step) {
    case 0:
        distance_limit = obj->f0D;
        if (((u32)distance_steps >= (u32)distance_limit) && (distance_limit != 0)) {
            obj->f09 = step + 1;
            break;
        }
        goto reset_state;
    case 1:
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&((StgLeashRec *)obj)->home, obj->f56, obj->f64)) & 0xFFF;
        if ((u32)((StgLeashRec *)obj)->home_dist >= 2U) {
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(obj);
        obj->f08 = 1;
        obj->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(obj);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_leash_obj_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

s32 Map_test_point_outside(StgPos *);
extern u16 St05_ground_height_jitter[];

/* Float step: applies the velocity (f44, f46); if the probe at the position hits, the record releases its slot. Otherwise it reads
 * the ground height under the record and keeps pos.y within (h - 0x64 .. h - 0x190) of it, bouncing the vertical speed f46 at
 * either bound; the per-frame drift comes from the 8-entry table St05_ground_height_jitter picked by the frame counter.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *obj) {
    /* NEEDED (formlint): local `h`: s16 -> s32: 14 differing lines, size 220 -> 212 B. */
    s16 h;    /* s16: the height is a halfword (the probe's result narrowed); s32 changes 14 lines and shrinks the function from 220 to 212 bytes */
    s32 lift;

    Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
    if (Map_test_point_outside(&obj->pos) != 0) {
        Pool_defer_class20_free((u8 *)obj);
    } else {
        h = Record_height_probe((u8 *)obj);
        lift = St05_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
        if (obj->pos.y > h - 0x64) {
            obj->pos.y = h - 0x64 + lift;
            obj->vel_y = -0x10;
        } else if (obj->pos.y < h - 0x190) {
            obj->pos.y = h - 0x190 + lift;
            obj->vel_y = 0x10;
        } else {
            obj->pos.y = obj->pos.y + lift;
        }
    }
}

/* The halfword at +0x34C = (rand() & 0x7F) | 1, f46 = (rand() & 0xF) + 8, f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *obj) {
    obj->sub.f4 = (rand() & 0x7F) | 1;
    obj->vel_y = (rand() & 0xF) + 8;
    obj->f66 = (rand() & 0xF) - 8;
}

extern u32 St05_support_choice_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_support_choice_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St05_dispatch_support_choice_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_support_choice_actor_handlers[obj->f08])(obj);
}

extern StgPos32 St05_support_choice_start_fix[];
extern u32 St05_support_choice_collision_bounds[];

/* The area at 0x348 of the record as Stg_init_support_choice_actor addresses it, through one pointer (PS1-layout: the same bytes as StgRec's sub, f350, f352
 * and f354). */
typedef struct {
    StgSub sub;     /* 0x00 (StgRec 0x348) */
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
} St05SupportArea;
PS1_LAYOUT(St05SupportArea, 0x14);

/* Init of a stage object (not known; proposed name Stg_init_support_choice_actor): sets mask 0x02 of f00, Table_lookup_entry_stage (with &f03
 * when f03 != 0), the scale words and colour 0x4210, clears the +0x348 area, places it at pos moved from the fixed-point position
 * (Position_add_rotated_offset, f56, 0x100), f6E/fB0/fB2 = 0x80, f78 = St05_support_choice_collision_bounds, mode 1; then animation 0 and the step St05_update_support_choice_actor. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the fixed-point position is copied to St05_support_choice_start_fix through a snapshot, since the two overlap partly when the record sits just
 * below St05_support_choice_start_fix (a partly overlapping struct assignment is undefined). The PS1 compiler keeps the StgPos32 snapshot on the stack:
 * 25 differing lines, 356 B against 324 B; four s32 locals: 17 lines, 336 B (stores through absolute addresses). */
void Stg_init_support_choice_actor(StgRec *rec) {
    St05SupportArea *support = (St05SupportArea *)((u8 *)rec + 0x348); /* PS1-layout */
    StgPos32 fix;

    rec->f00 |= 2;
    if (rec->f03 != 0) {
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    } else {
        Table_lookup_entry_stage((u8 *)rec, 0);
    }
    rec->scale_xy = 0x021A021A;
    STG_SET_SCALEZ_COLOUR(rec, 0x21A, 0);
    rec->f15E = 0x4210;
    support->sub.flags = 0;
    STG_SET_HALF_PAIR(support->sub.f4, support->sub.f6, 0, 0);
    fix = ((StgMove *)rec)->fix; /* all four words read before any store, as the asm does */
    St05_support_choice_start_fix[0] = fix;
    support->pos = rec->pos; /* read after those stores (in the overlapping placements they reach it) */
    Position_add_rotated_offset((s16 *)&support->pos, (s32 *)St05_support_choice_start_fix, rec->f56, 0x100, 0, 0);
    support->fA = 0;
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(St05_support_choice_collision_bounds);
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St05_update_support_choice_actor(rec);
}
#else
/* PS1EXACT(P5 overlap): copy the position directly despite possible partial overlap. */
void Stg_init_support_choice_actor(StgRec *rec) {
    St05SupportArea *support = (St05SupportArea *)((u8 *)rec + 0x348); /* PS1-layout */

    rec->f00 |= 2;
    if (rec->f03 != 0) {
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    } else {
        Table_lookup_entry_stage((u8 *)rec, 0);
    }
    rec->scale_xy = 0x021A021A;
    STG_SET_SCALEZ_COLOUR(rec, 0x21A, 0);
    rec->f15E = 0x4210;
    support->sub.flags = 0;
    STG_SET_HALF_PAIR(support->sub.f4, support->sub.f6, 0, 0);
    St05_support_choice_start_fix[0] = ((StgMove *)rec)->fix;
    support->pos = rec->pos; /* read after those stores (in the overlapping placements they reach it) */
    Position_add_rotated_offset((s16 *)&support->pos, (s32 *)St05_support_choice_start_fix, rec->f56, 0x100, 0, 0);
    support->fA = 0;
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(St05_support_choice_collision_bounds);
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St05_update_support_choice_actor(rec);
}
#endif

extern u32 St05_support_choice_actor_mode_handlers[];

void Hit_queue_test(u8 *, s32, s32, u32);

/* St05_update_support_choice_actor, the per-frame step of the support-choice actor (St05_support_choice_actor_handlers[1], after its init
 * Stg_init_support_choice_actor, which also runs it once): saves the motion, runs the mode handler St05_support_choice_actor_mode_handlers[f09], resets the
 * mode when the handler asks, then runs the animation and the calls func_8003346C,
 * Shadow_queue_actor (with mask 0x02 of f00) and Hit_queue_test. */
/* fAD = fAC; copies pos to +0x2C, f1C to f34, f20 to +0x38, f24 to +0x3C, f28 to f40 and the position at +0x54 to +0x5C; f15E = 0x4210; the halfword at +0x34A = rand(). Calls St05_support_choice_actor_mode_handlers[f09](rec). When mask 0x01 of the
 * halfword at +0x348 is set: f09 = 0, the state halfword = 0 and that mask cleared. Actor_anim_select_no_yaw_pose(rec, fAC, 0) when fAC != fAD, else Actor_anim_step_pose(rec). Scratchpad 0x132 halfword = f352, Actor_pose_build_yaw(rec), Shadow_queue_actor(rec, 0x30,
 * 0x200, 0) when f00 & 2, then Hit_queue_test(rec, 3, -1, 0). */
void St05_update_support_choice_actor(StgRec *rec) {
    u8 animation;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f34 = rec->f1C;
    STG_SET_HALF_PAIR_WORD(rec->f38.x, rec->f38.y, rec->f20);
    STG_SET_HALF_PAIR_WORD(rec->f38.z, rec->f38.w, rec->f24);
    rec->f40 = rec->f28;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St05_support_choice_actor_mode_handlers[rec->f09])(rec);
    if (rec->sub.flags & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->sub.flags = rec->sub.flags & 0xFFFE;
    }
    animation = rec->anim_id;
    if (rec->prev_anim_id != animation) {
        Actor_anim_select_no_yaw_pose((u8 *)rec, (s32)animation, 0);
    } else {
        Actor_anim_step_pose((u8 *)rec);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = rec->f352;
    Actor_pose_build_yaw((u8 *)rec);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    Hit_queue_test((u8 *)rec, 3, -1, 0U);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_3C0_free_6CD0(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family (its b copy in st05 by the suffix rule): ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC_b(StgRec *obj) {
    if (obj->state == 0) {
        obj->state++;
        obj->anim_id = 0;
    }
}

/* State 0: state = 1, fAC = 0, falls into state 1. State 1: when D_80098A58 & 0x200000, fAC = 8, state = 2; it returns either way. State 2: when (s8)fA7 < 0: state = 1, fAC = 0. */
void Stg_anim_8_on_window_flag_b(StgRec *r) {
    u8 st;

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->anim_id = 0;
        /* fallthrough */
    case 1:
        if (D_80098A58 & 0x200000) {
            r->anim_id = 8;
            r->state = r->state + 1;
        }
        return;
    case 2:
        if (r->fA7 < 0) {
            r->state = st - 1;
            r->anim_id = 0;
        }
        break;
    }
}

/* A step handler of the stage object that the Item Development / Leave choices start (the state machine of Stg_init_support_choice_actor's object, one of the handlers St05_support_choice_actor_mode_handlers picks by +9): step 0 (state byte +0xA = 0) moves to step 1,
 * clears the animation byte +0xAC and copies the halfword at +0xC into the turn limit +0x64; steps 0 and 1 then turn the wander angle (the halfword at +0x352, the sub-record's +0xA) toward the player: Bearing_step_yaw
 * turns from the object's position (+0x14) to the player's (Player_work +0x14), starting from the heading +0x56 plus the wander angle, limited to +0x64, and the result is added to the wander angle (mod 0x1000).
 * Then, while bit 2 of +0xF is set, +0xAC becomes 8 when bit 0x200000 of D_80098A58 (the text state) is set, otherwise 0 when the signed byte +0xA7 is negative. No result. Entry 2 of
 * St05_support_choice_actor_mode_handlers; the name follows the object's init (Stg_init_support_choice_actor) and what the step does, not what the object looks like (not seen on screen). */
void St05_step_support_choice_actor_face_player(StgRec *obj) {
    u8 *sub = (u8 *)obj + 0x348; /* PS1-layout: the sub-record; its halfword at +0xA is the wander angle */
    PL_WORK *pl = (PL_WORK *)Player_work;
    char st = obj->state; /* plain char and int: the types that match (permuter) */
    int base;

    switch (st) {
    case 0:
        obj->state = st + 1;
        obj->anim_id = 0;
        obj->f64 = STG_GET_BYTE_PAIR_HALF(obj->f0C, obj->f0D);
        /* fallthrough */
    case 1:
        base = obj->f56 + *(s16 *)(sub + 0xA);
        *(u16 *)(sub + 0xA) = (*(u16 *)(sub + 0xA) + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, base & 0xFFF, obj->f64)) & 0xFFF;
        break;
    }
    if (obj->f0F & 2) {
        if (D_80098A58 & 0x200000) {
            obj->anim_id = 8;
        } else if (obj->fA7 < 0) {
            obj->anim_id = 0;
        }
    }
}

extern u32 St05_talk_npc_kind_handlers[];

/* Copies pos, fix and rot to pos2, fix2 and rot2. Calls St05_talk_npc_kind_handlers[f03](rec). When f00 & 2: Shadow_queue_actor(rec, 0x30, 0x200, 0). When f09 != 0: Actor_anim_tick_b(rec), else f09++. */
void Stg_kind_dispatch_frame_update(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St05_talk_npc_kind_handlers[((StgRec *)h)->f03])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        Actor_anim_tick_b(h);
    } else {
        ((StgRec *)h)->f09++;
    }
}

INCLUDE_RODATA("asm/us/ovl/st05/nonmatchings/text_80113E6C", St05_eligible_exits_zero);

