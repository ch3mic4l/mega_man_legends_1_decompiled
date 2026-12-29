/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "ovl/stgcount.h"
#include "ovl/st05obj.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "stagedata.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "stgreq_ids.h"
#include "actorhelpers.h"
#include "actorhit.h"
#include "stage_id.h"
extern u16 Game_stage;
void Contact_clear_carry_links(s32 object_addr);
void Stg_spawn_list_by_index(s32);
s32 Chase_step_toward_player(void *, u8 *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
void St05_spawn_timed_offset_effect(StgRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
extern s8 Game_work[];
void Pool_defer_classE0_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class40_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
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
s32 Sound_queue_command_at(s32 id, StgPos *at);
extern u32 St05_player_work_addr;
void Title_step_actor_shift_z_and_sound_111(TitleCtl *h);
void Title_open_message_05_and_release_actor(TitleCtl *h);
void St05_idle_title_message_cue_1(TitleCtl *ctl);
void Title_open_message_0E_and_cue_paprika(TitleCtl *h);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern s8 St05_title_glyph_pair_first;
extern s8 St05_title_glyph_pair_second;
void Title_open_message_08_and_apply_model_cues(TitleCtl *h);
void Stg_run_row_handler(StgHdlRec *handler);
void St05_idle_shared_title_cue(TitleCtl *ctl);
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
u8 *Scene_spawn_record(u8 *spawn_record);
void St05_init_title_scene_script(StgRec *rec);
void Stg_run_row_handler_b(StgHdlRec *handler);
void Cd_enqueue_6(s32 file);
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
void St05_step_title_scene_channel_ramp(TitleCtl *header);
void Title_step_actor_mode_5_and_fade(TitleCtl *handler);
extern s8 D_800B5224[];
extern s16 St05_loader_player_y_step;
void Title_step_scene_player_arc(TitleCtl *h);
void Title_finish_scene_player_arc(TitleCtl *h);
void Title_cue_bump_actor_then_release_at_122(TitleCtl *h);
void Title_cue_clear_player_f168_f169(TitleCtl *h);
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
void Stg_dispatch_f04(StgRec *obj);
void St05_idle_intro_cue_0(TitleCtl *ctl);
void St05_select_cursor_cue_scripts(s32);
void St05_step_cursor_cue_scripts(u8 *);
void St05_step_intro_cursor_cues(TitleCtl *h);
void St05_advance_intro_actor_mode(StgRec *rec);
void St05_finish_intro_cursor_cues(TitleCtl *h);
void Pool_release_small_effect(u8 *rec);
extern u8 Pool_class80_records[];
extern u8 St05_intro_pool_release_spawn_record[0x14];
void St05_release_effect_pool_and_spawn_intro_actor(TitleCtl *scene);
extern u8 St05_intro_cue_spawn_record[];
void St05_spawn_intro_actor_on_cue(TitleCtl *h);
void St05_idle_intro_cue_5(TitleCtl *ctl);
void St05_idle_intro_cue_6(TitleCtl *ctl);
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
void Stg_step_camera_and_scene_scripts(TitleCtl *ctl);
s32 Pool_class_of_id(u32 id);
extern u32 St05_pending_slot_mask;
extern u32 St05_spawned_slot_actors[];
extern u32 St05_scene_slot_handlers[];
void func_80106514(void);
void func_8010651C(void);
void Stg_run_row_handler_c(StgHdlRec *handler);
void Fade_start_task(u32);
extern u32 D_80098A58;
void St05_scene_cue_message_78_then_fade(TitleCtl *h);
void St05_scene_cue_message_79_and_actor_anim_8(TitleCtl *h);
void St05_advance_scene_cue_after_message_frame_B6(TitleCtl *h);
void func_8010689C(void);
void Pool_apply_flags(s32 a, s32 b);
extern s32 St05_message_78_scene_cues;
void St05_init_scene_cue_script(StgRec *obj);
void Stg_run_row_handler_d(StgHdlRec *handler);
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
void St05_spawn_area_list_07(TitleCtl *ctl);
s32 Map_cell_tile_attr(s16 *point);
s32 St05_test_flag_200_and_arm_object(void);
extern s16 St05_area_list_probe_point[4]; /* a map point: x, y, z and a pad halfword */
void St05_spawn_area_list_08_once(TitleCtl *h);
void St05_spawn_area_lists_07_18(TitleCtl *h);
void St05_spawn_actor_list_0B_0854_2(TitleCtl *h);
void St05_spawn_actor_list_0B_0868_2(TitleCtl *h);
void St05_idle_area_entry_0868_4(TitleCtl *ctl);
void St05_spawn_actor_list_0C_087C_2(TitleCtl *h);
void St05_spawn_area_lists_0C_19(TitleCtl *area);
void St05_spawn_area_lists_0E_19(TitleCtl *area);
void St05_spawn_actor_list_0E_08B8_2(TitleCtl *h);
void St05_spawn_actor_list_0F_08CC_0(TitleCtl *h);
void St05_spawn_actor_list_10_08CC_2(TitleCtl *h);
void St05_spawn_actor_list_1A_08CC_4(TitleCtl *h);
void St05_spawn_actor_list_11_08E0_0(TitleCtl *h);
void St05_spawn_actor_list_12_08E0_2(TitleCtl *h);
void St05_spawn_actor_list_1A_08E0_4(TitleCtl *h);
void St05_spawn_actor_list_13_08F4_0(TitleCtl *h);
void St05_spawn_actor_list_14_08F4_2(TitleCtl *h);
void St05_spawn_actor_list_1B_08F4_4(TitleCtl *h);
void St05_spawn_actor_list_15_0908_0(TitleCtl *h);
s32 St05_reset_title_scenario_set_flag_1FF(TitleCtl *c);
/* Creates two objects of the pool Pool_take_class20_actor hands out: byte +0 = 1, +2 = 0x32, +3 and +4 = 0, +0xC = the index 0 or 1.
 * A full pool skips the object. */
u8 *Pool_take_classE0_object(void);
void Stg_roamer_clear_flag_02(StgRec *obj);
extern u32 St05_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *h);
void Stg_actor_shadow_release(StgRec *h);
extern u32 St05_scene_cue_actor_handlers[];
void St05_scene_cue_actor_run(ObjHdr *h);
extern u8 D_800C4C4F;
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void St05_step_actor_cue_scene_3_then_free(StgRec *obj);
extern u32 St05_offset_actor_handlers[];
void St05_dispatch_offset_actor(ObjHdr *hdr);
extern u32 St05_offset_actor_mode_handlers[];
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
void St05_offset_actor_frame_update(StgRec *obj);
void St05_defer_record_3C0_free_BE44(StgRec *rec);
void St05_step_offset_actor_animation_21(StgRec *obj);
extern u32 St05_hopper_b_handlers[];
void Stg_run_state_clear_f35C_b(ObjHdr *h);
extern u32 D_80098844;
extern u8 St05_hopper_b_collision_bounds[];
void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u8 St05_hoverer_ground_probe_vector[];
void St05_init_variant_actor(StgRec *obj);
void St05_defer_record_3C0_free_C644(StgRec *h);
void St05_steer_with_ground_limit(StgRec *rec);
extern u32 St05_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_release(StgRec *rec);
extern u32 St05_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St05_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *obj);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *obj);
void Stg_idle_action_end(StgRec *obj);
void Stg_idle_anim_wait(StgRec *obj);
extern u32 St05_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *obj);
extern u8 St05_near_mode1_delay_rows[][16];
extern u8 St05_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St05_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *rec);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *obj);
void Stg_near_mode1_wait(StgRec *hdr);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *obj);
void Stg_near_mode1_leg_end_turn(StgRec *obj);
void Stg_near_mode1_action_start(StgRec *obj);
void Stg_near_mode1_action_wait(StgRec *rec);
void Stg_near_mode1_turn_home(StgRec *obj);
void Stg_near_mode1_blocked_wait(StgRec *obj);
void Stg_near_mode1_anim_wait(StgRec *obj);
extern u32 St05_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *obj);
extern u8 St05_near_mode2_delays[][16];
extern u8 St05_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *obj);
void Stg_near_mode2_blocked_wait(StgRec *obj);
extern u32 St05_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *obj);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *obj);
void Stg_wander_turn(StgRec *obj);
void Stg_wander_turn_away(StgRec *obj);
extern u32 St05_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *obj);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St05_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St05_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *obj);
void Stg_near_mode6_behind_wait(StgRec *obj);
void Stg_near_mode6_behind_end(StgRec *obj);
extern u32 St05_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *rec);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *obj);
void Stg_near_mode7_play_wait(StgRec *obj);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *obj);
extern u32 St05_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *obj);
void Stg_near_mode8_face_track(StgRec *obj);
void Stg_near_mode8_face_end(StgRec *obj);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *record);
extern u8 St05_near_walk_speeds[];
extern u32 St05_mode_object_handlers[];
void St05_dispatch_mode_object(ObjHdr *hdr);
extern u32 St05_mode_object_mode_handlers[];
void Pool_defer_class20_free(u8 *);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);
void Hit_queue_test(u8 *, s32, s32, u32);
void St05_update_mode_object(StgRec *obj);
void St05_defer_record_3C0_free_00BC(StgRec *rec);
void Stg_advance_from_state_0_clear_fAC(StgRec *obj);
void St05_step_raid_actor_animation_13(StgRec *obj);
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
void St05_init_scene_actor_vertical_motion(StgRec *obj, StgRec *owner, StgCnt *motion);
void St05_step_vertical_accelerate(StgRec *obj, StgRec *owner, StgCnt *motion);
void St05_step_scene_actor_vertical_coast(StgRec *obj, StgRec *owner, StgCnt *motion);
void St05_init_mode_actor_anim_9(StgRec *obj);
void St05_step_actor_walk_hold_turn(StgRec *obj);
void St05_defer_class40_free_0B78(StgRec *rec);
extern u32 St05_actor_slot_handlers[];
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_slot_run(ObjHdr *h);
void Stg_set_slot2_flag(u8 *record_bytes, u8 enabled);
void Stg_set_slot01_flags(u8 *record_bytes, u8 enabled);
extern u32 St05_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *obj);
void St05_free_actor_and_companion(StgRec *obj);
extern u32 St05_paired_actor_mode_handlers[];
void Stg_step_paired_actor_state_a(StgRec *rec);
void Stg_step_paired_actor_state_b(StgRec *rec);
void St05_step_paired_actor_wait_60_frames(StgRec *obj);
extern u32 St05_paired_mode1_steps[];
void St05_set_state_and_dispatch_f03(StgRec *obj);
extern u32 St05_paired_mode2_steps[];
void St05_set_state_and_dispatch_f03_b(StgRec *obj);
extern u16 St05_route_walk_speeds[];
void St05_step_actor_brake_forward(StgRec *obj);
void St05_step_actor_brake_reverse(StgRec *obj);
void St05_step_actor_halt_then_wait_companion(StgRec *r);
extern u32 St05_leash_obj_handlers[];
typedef void StgFnW(StgRec *, u32);
void Stg_leash_obj_wander(StgRec *obj);
void Stg_leash_obj_release(StgRec *rec);
void Stg_leash_obj_pick_wander(StgRec *obj);
extern u32 St05_support_choice_actor_handlers[];
void St05_dispatch_support_choice_actor(ObjHdr *hdr);
extern u32 St05_support_choice_actor_mode_handlers[];
void St05_update_support_choice_actor(StgRec *rec);
void St05_defer_record_3C0_free_6CD0(StgRec *rec);
void Stg_advance_from_state_0_clear_fAC_b(StgRec *obj);
extern u32 St05_talk_npc_kind_handlers[];
extern s32 St05_talk_npc_ground_reach_box[3];
void St05_init_talk_npc_on_ground(StgRec *rec);
s32 St05_select_talk_message(void);
extern u32 St05_offset_actor_b_handlers[];
void St05_dispatch_offset_actor_b(ObjHdr *hdr);
extern u32 St05_offset_actor_b_mode_handlers[];
void St05_offset_actor_frame_update_b(StgRec *obj);
void St05_defer_record_3C0_free_75C8(StgRec *rec);
void Stg_advance_from_state_0_clear_fAC_c(StgRec *obj);
void St05_step_paprika_text_cue(StgRec *obj);
void St05_step_paprika_scene_flag(StgRec *obj);
extern u8 D_800B526D;
extern u8 D_800C4C48[];
extern u8 Scene_mode;
extern s32 St05_paprika_pose_ticks[];
void St05_finish_paprika_scene(StgRec *obj);
extern u32 St05_paprika_scene_mode_handlers[];
void St05_run_paprika_scene(StgRec *obj);
void St05_step_actor_turn_and_advance_z(StgRec *rec);
void St05_step_paprika_turning_trail(StgRec *rec);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void St05_play_paprika_animation_11(StgRec *obj);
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
#include "stgqueue.h"
#include "gamehelpers.h"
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
u8 *Pool_take_small_effect(void);
void Stage_pickup_drop_first(void *rec, void *pos);
/* A stage object's phase handler with its own state byte (rec +0xA; PS1-layout: s the flag halfword of the sub-block, +4 a halfword countdown, +0xA a frame counter, +0x16 the
 * height step, the words +0x18 / +0x1C two hit fields). State 0 starts the effect 0xA1 (a kind-5 record 0x41 at the position), arms the countdown (0x78), sets flag bit 2 and picks
 * state 1 or 2 by St05_is_outside_walk_bounds at the point 0x3C00 ahead (the facing in quarters). State 1 turns by 0x20 and moves 0xC0; with the point inside, the countdown is re-armed, flag
 * bit 3 set and the state moves on. State 2 moves 0x100; with the point inside and the floor probe Map_probe_floor at or above -0x27F, flag 0x400 and the next state; with the point
 * outside it turns and moves 0xC0. In states 1 and 2 the countdown runs down and at zero the state is 4. State 3 adds the step to the height (8, 0xC at frame 30, 0x10 at 50),
 * moving while the frame counter is below 0x3C, until the height reaches -0xBF or a hit field fires. State 4 keeps adding it, spawns a companion record (Pool_take_class20_actor) and calls
 * Stage_pickup_drop_first at count 4, the effect 0xA1 (a kind-5 record 0x42 at a random point near the position) every fourth count, and moves on after count 9. State 5 sets flag
 * bit 0. Below state 4 an effect record (kind 1, 0xB) is spawned at the position each frame. */
#define SW ((StgRec *)rec)
void St05_phase_wander_then_rise_and_spawn(u8 *rec, u16 *s) {
    s32 off[4];
    s16 pos[4];
    StgFx *fx;
    StgRec *n;

    switch (SW->state) {
    case 0:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x41;
            fx->pos = SW->pos;
        }
        Sound_queue_command_at(0xA1, &SW->pos);
        s[2] = 0x78;
        s[11] = 8;
        s[5] = 0;
        s[0] |= 4;
        Offset_rotate_y(off, SW->f56, 0x3C00, 0, 0);
        off[0] += SW->f1C;
        off[2] += SW->f24;
        Math_round_fixed_to_s16(off, pos);
        SW->state = St05_is_outside_walk_bounds(pos[0], pos[2], ((SW->f56 + 0x200) & 0xFFF) / 0x400) ? 1 : 2;
        break;
    case 1:
        SW->f56 = (SW->f56 + 0x20) & 0xFFF;
        Actor_move_by_heading(rec, 0xC0, 0, 0);
        Offset_rotate_y(off, SW->f56, 0x3C00, 0, 0);
        off[0] += SW->f1C;
        off[2] += SW->f24;
        Math_round_fixed_to_s16(off, pos);
        if (St05_is_outside_walk_bounds(pos[0], pos[2], ((SW->f56 + 0x200) & 0xFFF) / 0x400) == 0) {
            s[2] = 0x78;
            s[0] |= 8;
            SW->state++;
        } else if ((s16)s[2] <= 0) {
            s[2] = 0;
            SW->state = 4;
        } else {
            s[2]--;
        }
        break;
    case 2:
        Actor_move_by_heading(rec, 0x100, 0, 0);
        Offset_rotate_y(off, SW->f56, 0x3C00, 0, 0);
        off[0] += SW->f1C;
        off[2] += SW->f24;
        Math_round_fixed_to_s16(off, pos);
        if (St05_is_outside_walk_bounds(pos[0], pos[2], ((SW->f56 + 0x200) & 0xFFF) / 0x400) == 0) {
            if (Map_probe_floor((u8 *)pos, (s32 *)St05_attack_actor_collision_bounds, 0, 0xFFFF) >= -0x27F) {
                s[5] = 0;
                s[0] |= 0x400;
                SW->state++;
                break;
            }
        } else {
            SW->f56 = (SW->f56 + 0x20) & 0xFFF;
            Actor_move_by_heading(rec, 0xC0, 0, 0);
        }
        if ((s16)s[2] <= 0) {
            s[2] = 0;
            SW->state = 4;
        } else {
            s[2]--;
        }
        break;
    case 3:
        if ((s16)s[5] == 10) {
            s[11] = 8;
        }
        if ((s16)s[5] == 30) {
            s[11] = 0xC;
        } else if ((s16)s[5] == 50) {
            s[11] = 0x10;
        }
        if ((s16)s[5] < 0x3C) {
            Actor_move_by_heading(rec, 0x100, 0, 0);
        }
        SW->pos.y += s[11];
        SW->f20 = (u32)(s32)SW->pos.y << 16;
        if (SW->pos.y >= -0xBF || (*(u32 *)&s[12] & 0x1000) || *(s32 *)&s[14] == 1) { /* PS1-layout: the words +0x18 and +0x1C */
            s[2] = 0;
            SW->state++;
        }
        break;
    case 4:
        SW->pos.y += s[11];
        SW->f20 = (u32)(s32)SW->pos.y << 16;
        if ((s16)s[2] == 4) {
            SW->f00 &= 0xFD;
            n = (StgRec *)Pool_take_class20_actor();
            if (n != NULL) {
                n->f00 = 1;
                n->f02 = 0;
                n->f04 = 1;
                n->f03 = 1;
                STG_SET_BYTE_QUAD(n->f08, n->f09, n->state, n->f0B, 0, 0, 0, 0);
                STG_SET_BYTE_QUAD(n->f0C, n->f0D, n->f0E, n->f0F, 0, 0, 0, 0);
                n->pos = SW->pos;
                n->f20 -= 0xC8; /* the original adjusts the word and overwrites it below */
                n->f1C = (u32)(s32)n->pos.x << 16;
                n->f20 = (u32)(s32)n->pos.y << 16;
                n->f24 = (u32)(s32)n->pos.z << 16;
                ((StgMove *)n)->rot = ((StgMove *)rec)->rot;
                Actor_move_by_heading((u8 *)n, -0x300, -0x400, 0);
            }
            Stage_pickup_drop_first(rec, &SW->pos);
        }
        if (!(s[2] & 3)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x42;
                fx->pos.x = SW->pos.x + (rand() & 0x3F);
                fx->pos.y = SW->pos.y + (rand() & 0x3F);
                fx->pos.z = SW->pos.z + (rand() & 0x3F);
            }
            /* the original calls this unconditionally: with no effect allocated fx is 0 and the position read is low RAM at +0x38, which the PC maps explicitly */
            Sound_queue_command_at(0xA1, &PS1_P_LOW(StgFx, PS1_A(fx))->pos);
        }
        if ((s16)s[2] == 9) {
            SW->state++;
        } else {
            s[2]++;
        }
        break;
    case 5:
        s[0] |= 1;
        break;
    }
    if (SW->state < 4) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0xB;
            fx->f3 = 3;
            fx->f0E = 0x14;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f0F = 8;
            fx->f1C = SW->pos.x;
            fx->f1E = SW->pos.y;
            fx->f20 = SW->pos.z;
            fx->f09 = s[1] & 0xF;
        }
    }
    s[5]++;
}
#undef SW

/* Calls Pool_defer_class20_free with the record. */
void St05_defer_record_3C0_free_A7C8(u8 *record_bytes, u8 *sub) {
    Pool_defer_class20_free(record_bytes);
}

extern u32 St05_shadow_and_hit_actor_states[];

/* Sets the halfword f15E to 0x4210; with the flag 0x02 of f00 set it calls Shadow_queue_actor(rec, 0x30, 0x200, 0). Runs the handler St05_shadow_and_hit_actor_states[f08] on the record, then calls
 * Hit_queue_test(rec, 3, -1, 0) when the byte f09 is not 0, else Hit_queue_test(rec, 1, -1, 0). */
void Stg_actor_step_shadow_and_hit(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, St05_shadow_and_hit_actor_states[((StgRec *)h)->f08])((StgRec *)h);
    /* Matching form: keep one call per arm; a shared call with a conditional argument changes codegen. */
    if (((StgRec *)h)->f09 != 0) {
        Hit_queue_test((u8 *)h, 3, -1, 0);
    } else {
        Hit_queue_test((u8 *)h, 1, -1, 0);
    }
}

/* Initializes the record. Sets the flag 0x02 of f00, calls Table_lookup_entry_stage(rec, NULL), sets f158, f15C and f15E, clears the fields f54, f58, f78, f10, f44, f46, f48, f4C, f4E, f50 and
 * f09, copies the position into the fixed words f1C/f20/f24 (<< 16) and into the second position pos2, f54/f56/f58 into rot2 and the three fixed words into fix2. Then it calls
 * Actor_anim_select_yaw_pose(rec, f0E, 0), clears f0D and adds 1 to f08. */
void Stg_actor_init_with_anim_f0E(StgRec *obj) {
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f78 = 0;
    obj->f10 = 0;
    obj->vel_x = 0;
    obj->vel_y = 0;
    /* NEEDED (formlint): reread `obj->pos.x` x2 cached in a new local of the field's own type: 54 differing lines,
     * size 268 -> 264 B. */
    obj->f1C = (u32)obj->pos.x << 0x10;
    /* `obj->pos.y` is read 2 times: cached in a local it gives 37 differing lines (268 -> 264 B) (formlint) */
    /* NEEDED (formlint): reread `obj->pos.y` x2 cached in a new local of the field's own type: 37 differing lines,
     * size 268 -> 264 B. */
    obj->f20 = (u32)obj->pos.y << 0x10;
    ((StgMove *)obj)->pos2.y = obj->pos.y;
    /* `obj->pos.z` is read 2 times: cached in a local it gives 33 differing lines (268 -> 264 B) (formlint) */
    /* NEEDED (formlint): reread `obj->pos.z` x2 cached in a new local of the field's own type: 33 differing lines,
     * size 268 -> 264 B. */
    obj->f24 = (u32)obj->pos.z << 0x10;
    obj->f15E = 0x4210;
    ((StgMove *)obj)->pos2.z = obj->pos.z;
    ((StgMove *)obj)->rot2.x = obj->rot_x;
    ((StgMove *)obj)->rot2.y = obj->f56;
    ((StgMove *)obj)->rot2.z = obj->rot_z;
    ((StgMove *)obj)->fix2.x = obj->f1C;
    ((StgMove *)obj)->fix2.y = obj->f20;
    ((StgMove *)obj)->fix2.z = obj->f24; /* store order kept for the match: fix2.z before pos2.x */
    ((StgMove *)obj)->pos2.x = obj->pos.x;
    obj->vel_z = 0;
    obj->accel_x = 0;
    obj->accel_y = 0;
    obj->f50 = 0;
    obj->f09 = 0;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    Actor_anim_select_yaw_pose((u8 *)obj, (s8)obj->f0E, 0);
    obj->f0D = 0;
    obj->f08 = obj->f08 + 1;
}

/* Moves the record with Actor_move_by_heading(rec, f44, 0, 0). If f0D is 0 it calls Actor_anim_tick_b(rec); otherwise it calls Actor_anim_select_yaw_pose(rec, f0E, 0) and clears f0D. */
void Stg_move_forward_and_animate(StgRec *obj) {
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    if (obj->f0D == 0) {
        Actor_anim_tick_b(obj);
        return;
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    Actor_anim_select_yaw_pose((u8 *)obj, (s8)obj->f0E, 0);
    obj->f0D = 0;
}

extern u32 St05_attack_actor_shadow_handlers[];
/* One row of St05_attack_cell_windows: the window of a map cell (a position >> 9 on x and z) as signed bytes. */
typedef struct {
    s8 minx, minz, maxx, maxz;
} St05Win;
PS1_LAYOUT(St05Win, 4);
extern St05Win St05_attack_cell_windows[16]; /* the windows of x and z */
void Shadow_queue_at_ground(void *, s32, s32, s32);
s32 St05_append_attack_near_objects(StgRec *obj);

/* The per-frame step of a stage object of the St05_attack_actor_shadow_handlers mode table (the twin of St05_actor_shadow_step for St05_shadow_actor_mode_handlers): the previous-frame copies (the animation +0xAD, the position, fixed position and rotation), the 14
 * halfwords at +0x186 (stride 8) set to 0x4210, a random halfword and the square root of +0x80 in the sub-record at +0x440, the mode handler St05_attack_actor_shadow_handlers[f08], the animation start (Actor_anim_tick_b, or Actor_anim_select_yaw_pose with the
 * new animation), the effect St05_append_attack_near_objects with sub flag 8, the window of St05_attack_cell_windows the player (+0xEC, 0..16) and the object (+0xED, 0..3) stand in, and with sub flags 0x100 and 0x80 the shadow draws
 * (Shadow_queue_at_ground) at the f180 vectors 0 and 3, 6, 9, 12 lifted by 0x1E0 and 0xA0. Reached after a poke (f09 := 4, f0A := 0 on a St05_floater_mode_handlers object, T9zk): Actor_step_pool_40's object loop then runs it for another record. */
/* ObjCall handler (objhdr.h): the slot loop of Actor_step_pool_40 calls it with the record as an ObjHdr. */
/* FAKEMATCH(D7): the raw +0x440 sub-record address is formed at entry and held across the rand, SquareRoot0, handler, animation and effect calls (early address retained across calls, refused 2026-10-26) */
void St05_step_attack_actor_shadow(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 *sub;
    u32 prev;
    u32 cur;
    s16 i; /* asm: `sll v0,s0,16; sra v0,v0,16` narrows the counter (s0/v0) that an addiu steps */
    s32 px;
    s32 pz;
    s32 ox;
    s32 oz;
    SVECTOR v;

    sub = (u8 *)obj + 0x440; /* PS1-layout */
    i = 0;
    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    do {
        *(u16 *)((u8 *)obj + ((u32)(s32)i << 3) + 0x186) = 0x4210; /* PS1-layout */
        i++;
    } while (i < 14);
    *(u16 *)(sub + 2) = rand(); /* PS1-layout */
    *(s32 *)(sub + 0xE0) = SquareRoot0(obj->f80); /* PS1-layout */
    PS1_FN(StgFn, St05_attack_actor_shadow_handlers[obj->f08])(obj);
    prev = obj->prev_anim_id;
    cur = *(u8 *)&obj->anim_id;
    if (prev != cur) {
        Actor_anim_select_yaw_pose((u8 *)obj, cur, 0);
    } else if (*(u16 *)sub & 0x10) {
        Actor_anim_tick_b(obj);
    } else {
        Actor_anim_select_yaw_pose((u8 *)obj, prev, obj->fA4);
    }
    if (*(u16 *)sub & 8) {
        St05_append_attack_near_objects(obj);
    }
    px = (s16)pl->pos.x >> 9;
    for (i = 0; i < 16; i++) {
        if (!(px < St05_attack_cell_windows[i].minx) && px < St05_attack_cell_windows[i].maxx && !((pz = (s16)pl->pos.z >> 9) < St05_attack_cell_windows[i].minz) && pz < St05_attack_cell_windows[i].maxz) {
            break;
        }
    }
    *(s8 *)(sub + 0xEC) = i; /* PS1-layout */
    ox = (s16)obj->pos.x >> 9;
    for (i = 0; i < 4; i++) {
        if (!(ox < St05_attack_cell_windows[i].minx) && ox < St05_attack_cell_windows[i].maxx && !((oz = (s16)obj->pos.z >> 9) < St05_attack_cell_windows[i].minz) && oz < St05_attack_cell_windows[i].maxz) {
            break;
        }
    }
    if (i == 4) {
        i = 3;
    }
    *(s8 *)(sub + 0xED) = i; /* PS1-layout */
    if (*(u16 *)sub & 0x100) {
        v = *(SVECTOR *)((u8 *)obj + 0x180); /* PS1-layout */
        v.vy += 0x1E0;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&v, 0x12C, 0x200, 0);
    }
    if (*(u16 *)sub & 0x80) {
        i = 3;
        do {
            v = *(SVECTOR *)((u8 *)obj + i * 8 + 0x180); /* PS1-layout */
            v.vy += 0xA0;
            PC_HOOK(key_part, i);
            Shadow_queue_at_ground(&v, 0xC8, 0x155, obj->f56);
            i += 3;
        } while (i < 0xD);
    }
}

extern u8 St05_landing_actor_collision_bounds[];
extern u32 Stage_class_40_kind_table;
void Table_lookup_entry_alt(u8 *, u8 *);

/* The landing actor clears two words in each hit row and initializes the chase
 * controller immediately after the ninth row. The colour lane is the fourth
 * halfword in each of the fourteen eight-byte segment records. */
typedef struct {
    u32 hit, payload;
    u8 tail[8];
} LandingHitRow;
PS1_LAYOUT(LandingHitRow, 0x10);

typedef struct {
    u16 flags, f02, blend, f06, step, sum;
    u8 pad0C[4];
    LandingHitRow rows[9];
    u8 chase[0x10];
    u8 padB0[0x30];
    u32 target_distance;        /* 0xE0 (record +0x520): SquareRoot0(f80), the distance St05_step_attack_actor_shadow stores each frame; read by
                     * St05_step_landing_actor_states (at most 0x1800: the life gauge blinks), Stg_step_spinning_attack (0x300 or more:
                     * shots) and St05_step_actor_response_transition */
    u8 padE4[2];
    s16 shot_aim;        /* 0xE6 (record +0x526): the shot's aim parameter; Stg_step_downtown_burst_fire and Stg_step_spinning_attack set it,
                     * Stg_spawn_downtown_actor_shot reads it (<< 9) */
    u8 burst_mode;         /* 0xE8 (record +0x528): the burst mode (2 or 3; bits 1 and 2 pick the shot's speed and effect in
                     * Stg_spawn_downtown_actor_shot); Stg_step_downtown_burst_fire and Stg_step_spinning_attack test it */
    u8 fE9;         /* 0xE9 (record +0x529): the shot count of a burst (Stg_step_downtown_burst_fire), the spin's shot flag
                     * (Stg_step_spinning_attack) */
    u8 fEA, fEB, fEC, point, goal;
    u8 padEF;
} LandingCycle;
PS1_LAYOUT(LandingCycle, 0xF0);

typedef struct {
    u8 prefix[0x180];
    SVECTOR segments[14];
    u8 pad1F0[0x250];
    LandingCycle cycle;
} LandingActor;
PS1_LAYOUT(LandingActor, 0x530);

/* The route state at 0x440 of the record of the landing actor (Stg_route_choose_move_state steers it) (PS1-layout: offsets from 0x440 in the
 * comments; its flag halfword is StgRec f440). */
typedef struct {
    u16 flags;      /* 0x00: 0x40 set when a move to a route point starts; 0x200 tested before stopping at route point 1 */
    u8 pad02[0x2];
    u16 wait;       /* 0x04: a countdown the chosen state sets (0, 1, 10, 0xF, 0x1E or 0x5A) */
    u8 pad06[0x2];
    u16 f08;        /* 0x08 (record +0x448): cleared with the countdown by St05_step_wait_for_actor_response and
                     * St05_step_damage_limit_reaction */
    u8 pad0A[0xAE];

    StgPos from;    /* 0xB8: the actor's position when the move starts; w its heading f56 */
    StgPos to;      /* 0xC0: the route point it moves to; w the heading to turn to */
    s16 probe_args[4]; /* 0xC8: the three halfwords Actor_probe_target_direction takes; the fourth is not written here */
    s32 probe_out[6]; /* 0xD0: where it writes its answer (the extent is not known) */
    u8 burst_mode;         /* 0xE8: cleared when a move starts */
    u8 padE9[0x4];
    u8 point;       /* 0xED: index of the route point the actor is at (St05_dash_route_points) */
    u8 goal;        /* 0xEE: index of the route point it heads for */
    s8 turn_sign;   /* 0xEF: 1 or -1, the direction St05_step_dash_to_point_face_player turns in */
} St05RouteState;
PS1_LAYOUT(St05RouteState, 0xF0);

/* The landing actor's record as far as St05_step_dash_to_point_face_player needs more than StgRec declares. */
typedef struct {
    u8 head[0xC4];
    StgPos probe;   /* 0xC4: the position Actor_probe_target_direction reads */
    u8 padCC[0x374];
    St05RouteState route; /* 0x440 */
} St05LandingRec;
PS1_LAYOUT(St05LandingRec, 0x530);

/* Entry 0 of St05_attack_actor_shadow_handlers (the mode table of St05_step_attack_actor_shadow): sets up the object whose state 3 is Stg_landing_sequence_step. Heading
 * from f0C when f03 is 0, bank Table_lookup_entry_stage (Table_lookup_entry_alt for f03 1), draw words f158 = 0x04000400 and f15C = 0x400 (scale z,
 * colour f15E 0), the sub-record at +0x440 (flags 0x19E, nine 16-byte rows cleared, Chase_init on +0xA0), hit points from
 * byte 8 of Stage_class_40_kind_table[f02] << 6, mode f08 = 1 (f03 0) or 3 (f03 1 or 2), animation 0, the 14 colour halfwords at +0x186 = 0x4210. */
void St05_init_landing_actor(StgRec *obj) {
    LandingCycle *sub;
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter; using s32 gives 48 differing lines, 472/492 B */
    s32 hp;
    u32 mode;

    obj->f00 |= 2;
    sub = &((LandingActor *)obj)->cycle;
    obj->rot_x = 0;
    if (obj->f03 == 0) {
        obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    }
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f0C = obj->f0C & 0xF0;
    if (obj->f03 == 1) {
        Table_lookup_entry_alt((u8 *)obj, 0);
    } else {
        Table_lookup_entry_stage((u8 *)obj, 0);
    }
    obj->scale_xy = 0x04000400;
    STG_SET_SCALEZ_COLOUR(obj, 0x400, 0);
    sub->flags = 0x19E;
    PS1_SET_HALF_PAIR(sub->blend, sub->f06, 0, 0);
    PS1_SET_HALF_PAIR(sub->step, sub->sum, 0, 0);
    i = 0;
    do {
        sub->rows[i].hit = 0;
        sub->rows[i].payload = 0;
        i++;
    } while (i < 9);
    Chase_init(sub->chase, 0xA, -0x1F4);
    hp = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * sizeof(u32)))[8] << 6;
    obj->f78 = PS1_A(St05_landing_actor_collision_bounds);
    obj->f6E = hp;
    obj->fB0 = hp;
    obj->fB2 = hp;
    /* Subtypes 1 and 2 have distinct dispatch targets in the original. */
    switch (obj->f03) {
    case 0:
        mode = 1;
        break;
    case 1:
        mode = 3;
        break;
    case 2:
        mode = 3;
        break;
    default:
        goto start_animation;
    }
    obj->f08 = mode;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);

start_animation:
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    i = 0;
    do {
        ((LandingActor *)obj)->segments[i].pad = 0x4210;
        i++;
    } while (i < 14);
    obj->f15E = 0;
    sub->point = 1;
    sub->goal = 1;
    sub->fEB = 0;
    sub->fEA = 0;
    sub->blend = 0xF;
}

extern u32 St05_landing_actor_mode_handlers[];
void Hud_life_gauge_blink_once(void);

/* Mode 1 of the landing actor (St05_attack_actor_shadow_handlers[1], after St05_init_landing_actor), its state machine (St05_landing_actor_mode_handlers indexed by the byte +9, f09): with the word at +0x520
 * at most 0x1800 it calls Hud_life_gauge_blink_once (no arguments); with bit 1 of the flag halfword f440 set it calls Stg_actor_apply_hit_damage; then the
 * handler St05_landing_actor_mode_handlers[byte +9] runs. If bit 0 of f440 is set it calls Stg_route_choose_move_state, clears the halfword at +0xA (state and the byte after it) and the bit. The halfword at +0x44A counts
 * down to zero, a hit test is queued (Hit_queue_test), and the nine words at +0x450, +0x460 .. +0x4D0 (every 0x10) are cleared. */
void St05_step_landing_actor_states(StgRec *obj) {
    s32 left;
    u8 *row;

    if (((LandingActor *)obj)->cycle.target_distance <= 0x1800) {
        Hud_life_gauge_blink_once();
    }
    if (obj->f440 & 2) {
        Stg_actor_apply_hit_damage(obj);
    }
    PS1_FN(StgFn, St05_landing_actor_mode_handlers[obj->f09])(obj);
    if (obj->f440 & 1) {
        Stg_route_choose_move_state(obj);
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->f440 &= 0xFFFE;
    }
    if ((s16)((LandingActor *)obj)->cycle.sum != 0) {
        ((LandingActor *)obj)->cycle.sum -= 1;
    }
    Hit_queue_test((u8 *)obj, 1, 0, 0x01000008);
    left = 8;
    /* Byte walk kept: a typed LandingHitRow cursor ends before rows[0] (UB) and
     * in-bounds index forms fold the base into the store (0x450(a0), not 0x10). */
    row = (u8 *)obj + 0x4C0; /* PS1-layout */
    do {
        *(s32 *)(row + 0x10) /* PS1-layout */ = 0;
        left -= 1;
        row -= 0x10;
    } while (left >= 0);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_class40_free_B094(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern StgPos St05_dash_route_points[];
s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);

/* Entry 3 of D_80131988: steps the landing actor `obj` by its state byte f09 (0 to 7). Reads and writes the landing
 * cycle record (`LandingActor.cycle`: its flags and the blend countdown), the position with its 16.16 copies f1C/f20/f24
 * and the speeds; states 3 and 5 set the pad word of the fourteen segments to 0x2108. Calls Actor_move_by_heading (move by the
 * Y speed) and St05_spawn_kind3_fx_at_four_points (state 2 on odd countdown values, state 6 once pos.y is no longer negative). */
void Stg_landing_sequence_step(StgRec *obj) {
    LandingCycle *cycle;
    s16 segment; /* NEEDED: sll/sra 16 sign-extends the loop index in the asm; s32 differs in 40 lines (792 -> 744 B). */
    s16 speed_y; /* NEEDED: as s32, 23 differing lines (776 B) */
    u32 countdown;

    cycle = &((LandingActor *)obj)->cycle;
    switch (obj->f09) {
    case 0:
        break;
    case 1:
        obj->anim_id = 0x10;
        if (obj->fA4 == 4) {
            cycle->blend = 0x78;
            cycle->flags &= 0xFFEF;
            obj->f09++;
        }
        break;
    case 2:
        if (cycle->blend & 1) {
            St05_spawn_kind3_fx_at_four_points(obj);
        }
        countdown = cycle->blend - 1;
        cycle->blend = countdown;
        if ((s16)countdown == 2) {
            cycle->flags |= 0x10;
        }
        if ((s16)cycle->blend == 0) {
            obj->vel_y = -0x1000;
            obj->f09++;
        }
        obj->f56 = (obj->f56 + 6) & 0xFFF;
        break;
    case 3:
        obj->anim_id = 0x11;
        speed_y = obj->vel_y + 0x80;
        obj->vel_y = speed_y;
        Actor_move_by_heading((u8 *)obj, 0, speed_y, 0);
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        if (obj->state != 0) {
            segment = 0;
            do {
                ((LandingActor *)obj)->segments[segment].pad = 0x2108;
                segment++;
            } while (segment < 14);
        }
        break;
    case 4:
        cycle->flags = (cycle->flags & 0xFE7F) | 0x10;
        obj->pos.x = 0x800;
        obj->pos.y = -1;
        obj->pos.z = 0x2A00;
        obj->prev_anim_id = 0;
        obj->vel_y = -0x1400;
        obj->f56 = 0;
        obj->f09 = 3;
        obj->f1C = (u32)(s32)obj->pos.x << 16;
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        obj->f24 = (u32)(s32)obj->pos.z << 16;
        break;
    case 5:
        cycle->flags |= 0x180;
        obj->pos.x = 0x400;
        obj->pos.y = -0x2800;
        obj->pos.z = 0x2100;
        obj->f09 = 3;
        obj->prev_anim_id = 0;
        obj->vel_y = 0;
        obj->f1C = (u32)(s32)obj->pos.x << 16;
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        obj->f24 = (u32)(s32)obj->pos.z << 16;
        obj->state = 1;
        segment = 0;
        do {
            ((LandingActor *)obj)->segments[segment].pad = 0x2108;
            segment++;
        } while (segment < 14);
        break;
    case 6:
        speed_y = obj->vel_y + 0x80;
        obj->vel_y = speed_y;
        Actor_move_by_heading((u8 *)obj, 0, speed_y, 0);
        if (obj->pos.y >= 0) {
            obj->pos.y = -1;
            obj->vel_z = 0;
            obj->vel_y = 0;
            obj->vel_x = 0;
            obj->anim_id = 0x13;
            obj->f09 = 0;
            St05_spawn_kind3_fx_at_four_points(obj);
        }
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        break;
    case 7:
        cycle->flags &= 0xFE7F;
        obj->f09 = 0;
        break;
    }
}

/* Entry 0 of St05_landing_actor_mode_handlers (the handler table of St05_step_landing_actor_states, selected by the byte f09 = 0): waits out the halfword counter at +0x444, decrementing it; at zero the state f09 becomes 1. */
void St05_step_landing_actor_wait(StgRec *obj) {
    s16 count = ((St05LandingRec *)obj)->route.wait;

    if (count != 0) {
        ((St05LandingRec *)obj)->route.wait = count - 1;

    } else {
        obj->f09 = 1;
    }
}

s32 St05_select_actor_response(StgRec *);
void St05_step_actor_response_transition(StgRec *);

/* Opens a timed window for another actor to respond. Advances with
 * the chosen response slot, or falls back to slot 1 on cancellation. */
void St05_step_wait_for_actor_response(StgRec *obj) {
    switch (obj->state) {
    case 0:
        ((St05LandingRec *)obj)->route.wait -= 1;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines. */
        if ((s16)((St05LandingRec *)obj)->route.wait <= 0) {
            obj->anim_id = 0;
            obj->state = obj->state + 1;
        }
        break;
    case 1:
        obj->state = obj->state + 1;
        ((St05LandingRec *)obj)->route.wait = 0x96;
        ((St05LandingRec *)obj)->route.f08 = 0;
        break;
    case 2:
        if (obj->f440 & 0x200) {
            if (((St05LandingRec *)obj)->route.point != 1) {
                goto cancel;
            }
            goto step;
        }
        if (St05_select_actor_response(obj) != 0) {
            obj->f440 = obj->f440 | 1;
            break;
        }
        ((St05LandingRec *)obj)->route.wait -= 1;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines. */
        if ((s16)((St05LandingRec *)obj)->route.wait <= 0) {
cancel:
            ((St05LandingRec *)obj)->route.goal = 1;

            obj->f440 = obj->f440 | 1;
            break;
        }
step:
        St05_step_actor_response_transition(obj);
        break;
    }
}

/* Slot 2 of the downtown attack table St05_landing_actor_mode_handlers returns without updating the record. */
void St05_idle_downtown_attack_2(StgRec *obj) {}


extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */

/* Dashes the landing actor to its goal point, then turns it to face the player (entry 3 of St05_landing_actor_mode_handlers).
 * States: 0 turns to the route heading over 14 frames, 1 moves 0x400 a frame until the count ends and snaps to the point,
 * 2 turns 64 units a frame toward the player, 3 waits for the animation's end and sets flag 1. */
/* FAKEMATCH(ps1-split, edited body): the two positions reach Bearing_between_svec as SVECTOR through PS1_STGPOS_VECTOR_ARG (incompatible-view, R1 2026-11-19); functest st05_St05_step_dash_to_point_face_player kept. */
void St05_step_dash_to_point_face_player(StgRec *obj) {
    St05RouteState *route = &((St05LandingRec *)obj)->route;
    void *player_object = Player_work; /* typed below without a hand cast, as Stg_route_choose_move_state */
    PL_WORK *player = player_object;
    s32 contact;
    u16 bearing; /* a 12-bit angle. NEEDED: as u32 or s32, 6 to 11 lines */
    s16 turn;    /* a 12-bit angle. NEEDED: as s32, 11 lines */
    s32 step;

    if (obj->f0B == 0) {
        obj->f0B = 1;
        switch (obj->state) {
        case 0:
            obj->anim_id = 2;
            break;
        case 1:
            obj->anim_id = 3;
            Sound_queue_command_at(0xCB, &obj->pos);
            break;
        case 3:
            obj->anim_id = 4;
            break;
        }
    } else {
        switch (obj->state) {
        case 0:
            /* NEEDED: the count is read signed (1 line off without the cast); to.w is read again below, as the asm does (51 lines when cached). */
            step = (s16)route->wait;
            obj->f56 = (step * route->to.w + (14 - step) * route->from.w) / 14;
            route->wait++;
            if (obj->fA7 == -1) {
                obj->state += 1;
                obj->f0B = 0;
                obj->f56 = route->to.w;
                route->wait = St05_dash_route_points[route->goal].w + St05_dash_route_points[route->point].w;
            }
            break;
        case 1:
            if (route->wait & 1) {
                St05_spawn_kind3_fx_at_four_points(obj);
            }
            obj->vel_x = 0x400;
            Actor_move_by_heading((u8 *)obj, 0x400, 0, 0);
            route->wait--;
            /* NEEDED: the count is compared as a signed halfword (1 line off without the cast). */
            if ((s16)route->wait == 0) {
                obj->vel_x = 0;
                obj->pos = St05_dash_route_points[route->goal];
                D_800B5274 = player->pos;
                ((St05LandingRec *)obj)->probe = obj->pos;
                route->probe_args[0] = 2;
                route->probe_args[1] = 9;
                route->probe_args[2] = 4;
                contact = Actor_probe_target_direction((u8 *)obj, (u8 *)player, route->probe_args, route->probe_out);
                bearing = (Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(obj->pos), PS1_STGPOS_VECTOR_ARG(player->pos)) + 0x1000) & 0xFFF;
                if (contact & 1) {
                    route->turn_sign = -1;
                    turn = (obj->f56 - (bearing - 0x1000)) & 0xFFF;
                } else {
                    route->turn_sign = 1;
                    turn = (bearing - ((u16)obj->f56 - 0x1000)) & 0xFFF;
                }
                route->wait = turn / 64;
                obj->state += 1;
            }
            break;
        case 2:
            if (route->wait & 1) {
                St05_spawn_kind3_fx_at_four_points(obj);
            }
            obj->f56 = (obj->f56 + route->turn_sign * 64) & 0xFFF;
            route->wait--;
            if ((s16)route->wait <= 0) {
                obj->f0B = 0;
                obj->state += 1;
            }
            break;
        case 3:
            if (obj->fA7 == -1) {
                route->flags |= 1;
            }
            break;
        }
    }
}

/* Slot 4 of the downtown attack table St05_landing_actor_mode_handlers returns without updating the record. */
void St05_idle_downtown_attack_4(StgRec *obj) {}

void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);

/* A state handler of a stage object (PS1-layout: a sub-block at +0x440 with a step counter at +4, a start position at +0xB8, a target at +0xC0 and a mode byte at +0xE8). The first call of a
 * state (f0B == 0) sets the animation fAC to 0x10, 0x11 (with sound 0xC9 at the position) or 0x12 for state 0, 1 or 2. Later calls move on from state 0 and 1 when fA7 is -1 (state 0 also sets
 * f74 to 1, f46 to -0x700 or -0xE00 by the mode byte and clears the counter); in state 3 they set the flag 1 of f440. While the signed byte f74 is nonzero, f46 grows by 0x80 and
 * Actor_move_by_heading(rec, 0, f46, 0) moves the record; pos.x, pos.z and the heading f56 are blended from the start to the target by counter / n (n is 0x1C, or 0x38 when the mode byte is not 0,
 * the heading corrected by 0x1000 across the wrap) and the counter runs up. At pos.y >= 0 the record lands on the target position and heading, the target is copied to the start,
 * state becomes 3, f44/f46/f48/f74 are cleared, fAC is 0x13, sound 0xCA plays and St05_spawn_kind3_fx_at_four_points and Camera_set_shake_from_distance(0x1E, 0x400, 0x2800, &pos) are called. Last the fixed words f1C/f20/f24 are
 * taken from the position. */
/* Prepare the jump, blend the actor's position and heading toward the target and apply gravity.
 * On landing, snap to the target, stop motion and play the sound and impact effects. */
void Stg_step_targeted_jump(StgRec *actor) {
    St05RouteState *work = &((St05LandingRec *)actor)->route; /* the counter is wait (+4), the start from (+0xB8), the target to (+0xC0) */
    s16 duration; /* narrow local: with an s32 the divisor is copied into a0 and the code differs */
    s16 vertical_speed; /* narrow local: a wider one changes four lines even with the explicit (s16) truncation */
    s16 from_heading; /* the start heading, read once (formlint: plain) */
    u16 start_heading; /* u16: keeps the unsigned halfword load; a u32 changes 16 lines (1020 -> 1024 bytes) */
    s16 target_heading; /* narrow local: the heading to blend towards, 0x1000 added when the short way round wraps; an s32 shrinks the function to 1008 bytes */

    if (actor->f0B == 0) {
        actor->f0B = 1;
        switch (actor->state) {
        case 0:
            actor->anim_id = 0x10;
            break;
        case 1:
            actor->anim_id = 0x11;
            Sound_queue_command_at(0xC9, &actor->pos);
            break;
        case 2:
            actor->anim_id = 0x12;
            break;
        }
    } else {
        switch (actor->state) {
        case 0:
            /* Keep the fA7 reads in each case. Caching them changes 20 assembly
               lines and grows the function from 1020 to 1024 bytes. */
            if (actor->fA7 == -1) {
                actor->state += 1;
                actor->f0B = 0;
                actor->f74 = 1;
                if (work->burst_mode == 0) {
                    actor->vel_y = -0x700;
                } else {
                    actor->vel_y = -0xE00;
                }
                work->wait = 0;
            }
            break;
        case 1:
            if (actor->fA7 == -1) {
                actor->state += 1;
                actor->f0B = 0;
            }
            break;
        case 3:
            if (actor->fA7 == -1) {
                actor->f440 |= 1;
            }
            break;
        }
    }
    if (*(s8 *)&actor->f74 != 0) { /* the asm tests the byte signed (lb) */
        duration = 0x38;
        if (work->burst_mode == 0) {
            duration = 0x1C;
        }
        vertical_speed = actor->vel_y + 0x80;
        actor->vel_y = vertical_speed;
        Actor_move_by_heading((u8 *)actor, 0, vertical_speed, 0);
        /* Caching work->wait: formlint 52 differing lines. */
        actor->pos.x = ((s16)work->wait * work->to.x + (duration - (s16)work->wait) * work->from.x) / duration;
        actor->pos.z = ((s16)work->wait * work->to.z + (duration - (s16)work->wait) * work->from.z) / duration;
        from_heading = work->from.w;
        start_heading = from_heading;
        /* Caching work->to.w: formlint 60 differing lines. */
        target_heading = work->to.w;
        if (target_heading - from_heading >= 0x800) {
            start_heading += 0x1000;
        } else if (from_heading - target_heading >= 0x800) {
            target_heading += 0x1000;
        }
        actor->f56 = ((s16)work->wait * target_heading + (duration - (s16)work->wait) * (s16)start_heading) / duration;
        work->wait += 1;
        if (actor->pos.y >= 0) {
            /* Caching work->to: formlint 27 differing lines, size 1020 -> 1052 B. */
            actor->pos = work->to;
            actor->pos.w = 0;
            actor->f56 = work->to.w;
            work->from = work->to;

            actor->state = 3;
            actor->vel_z = 0;
            actor->vel_y = 0;
            actor->vel_x = 0;
            actor->f74 = 0;
            actor->anim_id = 0x13;
            Sound_queue_command_at(0xCA, &actor->pos);
            St05_spawn_kind3_fx_at_four_points(actor);
            Camera_set_shake_from_distance(0x1E, 0x400, 0x2800, (s16 *)&actor->pos);
        }
        /* matching form: y (0x20) is stored before z (0x24) */
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
    }
}

void Stg_spawn_downtown_actor_shot(StgRec *);
s32 St05_turn_by_direction_test(StgRec *, s32, s32);

/* Selects the windup, burst or finish animation and keeps turning.
 * The sub-record and actor flags select the shot count and firing mode.
 * Each shot advances the burst; state 0xFF signals completion. */
void Stg_step_downtown_burst_fire(StgRec *obj) {
    LandingCycle *burst;
    /* NEEDED (formlint): local `state`: u8 -> u32: 14 differing lines, size 536 -> 532 B. */
    /* NEEDED (formlint): local `state`: u8 -> s32: 14 differing lines, size 536 -> 532 B. */
    u8 state;
    u32 shot_index;
    s32 mode;
    s32 step_size;

    burst = &((LandingActor *)obj)->cycle;
    if (obj->f0B == 0) {
        mode = obj->state;
        obj->f0B = 1;
        switch (mode) {
        case 0x0:
            obj->anim_id = 0x40;
            break;
        case 0xFF:
            obj->anim_id = 0x42;
            break;
        default:
            obj->anim_id = 0x41;
            break;
        }
    } else {
        state = obj->state;
        switch (state) {
        case 0x0:
            /* NEEDED (formlint): reread `obj->fA7` x3 cached in a new local of the field's own type: 8 differing
             * lines. */
            if (obj->fA7 == -1) {
                obj->state = state + 1;
                obj->f0B = 0;
                /* burst mode and count fE8/fE9, variant counters fEA/fEB */
                if (burst->f02 & 1) {
                    if ((obj->pad502[0x28] != 3) && !(burst->flags & 0x400)) {
                        obj->pad502[0x26] = 0;
                        obj->pad502[0x27] = 8;
                    } else {
                        burst->burst_mode = 2;
                        burst->fE9 = 0x20;
                    }
                    burst->fEA = (burst->fEA + 1) & 3;
                } else {
                    if ((obj->pad502[0x29] != 3) && !(burst->flags & 0x400)) {
                        obj->pad502[0x26] = 1;
                        obj->pad502[0x27] = 4;
                    } else {
                        burst->burst_mode = 3;
                        burst->fE9 = 8;
                    }
                    burst->fEB = (burst->fEB + 1) & 3;
                }
            }
            break;
        case 0xFF:
            if (obj->fA7 == -1) {
                obj->f440 |= 1;
            }
            break;
        default:
            if ((burst->burst_mode == 2) || (obj->fA7 == -1)) {
                burst->shot_aim = 0;
                Stg_spawn_downtown_actor_shot(obj);
                shot_index = obj->state;
                obj->state = (shot_index < burst->fE9) ? shot_index + 1 : 0xFF;
                obj->f0B = 0;
                obj->prev_anim_id = 0xFF;
            }
            break;
        }
    }
    step_size = 0x18;
    if (!(burst->flags & 0x400)) {
        step_size = 8;
    }
    St05_turn_by_direction_test(obj, 2, step_size);

}

void St05_step_ground_wave(StgRec *);

/* A state handler of a stage object (PS1-layout: flags in the halfword at +0x440, a halfword counter at +0x444). The first call of a state sets the animation fAC to 8 for state 0, 0xA for
 * state 0xFF, else 9 (state 1 also plays sound 0xCF at the position). In state 0, once fA7 is -1, it moves on, clears the counter and sets the flag 0x40. In state 0xFF it sets the flag 1 when fA7
 * is -1. In other states it moves the state up by 1 and counts the counter up; when the count is even it calls St05_step_ground_wave(rec) and, if the flag 0x40 is clear, sets the state to 0xFF and f0B to 0.
 * Last it calls St05_turn_by_direction_test(rec, 2, 6), or 2 when the flag 0x400 is clear. */
void St05_step_ground_wave_states(StgRec *obj) {
    St05RouteState *sub_words;
    s32 step_size;
    s32 state_value;
    u32 counter;
    u32 state_byte;
    s32 initial_state;

    sub_words = &((St05LandingRec *)obj)->route;
    if (obj->f0B == 0) {
        initial_state = obj->state;
        obj->f0B = 1U;
        switch (initial_state) {
        case 0x0:
            obj->anim_id = 8;
            break;
        case 0xFF:
            obj->anim_id = 0xA;
            break;
        case 0x1:
            Sound_queue_command_at(0xCF, &obj->pos);
            /* fallthrough */
        default:
            obj->anim_id = 9;
            break;
        }
    } else {
        state_byte = obj->state;
        /* NEEDED (formlint): the mask stays: without it 11 lines differ and the function is 396 B, not 400. */
        state_value = state_byte & 0xFF;
        switch (state_value) {
        case 0x0:
            /* NEEDED (formlint): reread `obj->fA7` x2 cached in a new local of the field's own type: 4 differing
             * lines. */
            if (obj->fA7 == -1) {
                obj->state = state_byte + 1;
                obj->f0B = 0U;
                sub_words->wait = 0;
                sub_words->flags = sub_words->flags | 0x40;
            }
            break;
        case 0xFF:
            if (obj->fA7 == -1) {
                sub_words->flags = sub_words->flags | 1;
            }
            break;
        default:
            obj->state = obj->state + 1;
            counter = sub_words->wait + 1;
            sub_words->wait = counter;
            if (!(counter & 1)) {
                St05_step_ground_wave(obj);
                if (!(sub_words->flags & 0x40)) {
                    obj->state = 0xFFU;
                    obj->f0B = 0U;
                }
            }
            break;
        }
    }
    step_size = 6;
    if (!(sub_words->flags & 0x400)) {
        step_size = 2;
    }
    St05_turn_by_direction_test(obj, 2, step_size);
}

void Stg_spawn_player_orbit_shot(StgRec *);

/* Advances an actor through its animation gate and periodic child-spawn phase.
 * A signed timer threshold sets mask 0x01, while mask 0x400 selects the final
 * turn step. The cycle record holds the real flag, parameter and timer fields. */
typedef struct {
    u16 flags;
    u16 parameter;
    u16 timer;
} St05SpawnCycle;
PS1_LAYOUT(St05SpawnCycle, 6);
STATIC_ASSERT(STG_OFF(St05SpawnCycle, flags) == 0, spawn_cycle_flags);
STATIC_ASSERT(STG_OFF(St05SpawnCycle, timer) == 4, spawn_cycle_timer);

void Stg_run_periodic_spawn(StgRec *rec) {
    s32 mode;
    u32 timer;
    St05SpawnCycle *cycle = (St05SpawnCycle *)((u8 *)rec + 0x440); /* PS1-layout */

    if (rec->f0B == 0) {
        rec->f0B = 1;
        rec->anim_id = 0x43;
    } else {
        switch (rec->state) {
        case 0:
            if (rec->fA4 == 0x10) {
                rec->state += 1;
                cycle->timer = 0;
            }
            break;
        case 1:
            timer = cycle->timer + 1;
            cycle->timer = timer;
            if (!(timer & 3)) {
                Stg_spawn_player_orbit_shot(rec);
            }
            /* NEEDED: signed halfword threshold; removing the cast differs by 2 lines. */
            if ((s16)cycle->timer >= 0x3D) {
                cycle->flags |= 1;
            }
            break;
        }
    }
    mode = 0x10;
    if (!(cycle->flags & 0x400)) {
        mode = 4;
    }
    St05_turn_by_direction_test(rec, 2, mode);
}

/* A state handler of a stage object (PS1-layout: a sub-block at +0x440 with flags +0, a halfword +2, a counter +4, mode bytes +0xE8/+0xE9, and the halfword spin f52). The first call of
 * a state sets the animation fAC to 2, 3 (with sound 0xCC) or 4 for state 0, 1 or 3. State 0, once fA7 is -1, sets the counter to 0x3C (0x78 when the flag 0x400 is set), clears the spin and
 * goes to state 1. State 1 runs the counter down (calling St05_spawn_kind3_fx_at_four_points on odd values) and at 0 goes to state 2 with the counter 0x70 or 0x90 by the mode byte (the low bit of the halfword +2);
 * it calls St05_turn_by_direction_test(rec, 2, 0x10 or 8) and, when that returns the mask 2 and the byte +0xE9 is 0, goes to state 4 with the counter 0x40. State 2 runs the counter down, plays sound 0xCD every 10th
 * count, ramps the spin up (by 4 to 0x80, or by 2 to 0x40), then sets f44 from the halfword +2 (masked 0x3FF or 0x1FF) unless the flag 0x200 is set, may call Stg_spawn_downtown_actor_shot late in the count, adds the spin to the heading
 * f56 and moves with Actor_move_by_heading(rec, f44, 0, 0); at the end it clears f44 and the spin and goes to state 3. State 3 sets the flag 1 when fA7 is -1. State 4 calls St05_turn_by_direction_test(rec, 2, 0x20 or 0x10), counts
 * down, calls Stg_spawn_downtown_actor_shot every fourth count and at the end clears f44 and the spin and returns to state 3. */
/* Wind up the spinning attack, increase turn speed and move during the timed spin.
 * Switch to the alternate timed effect on its mode cue, then wait for the final animation. */
void Stg_step_spinning_attack(StgRec *actor) {
    u8 *work;
    s32 step_size;
    /* NEEDED (formlint): local `count`: u16 -> u32: 5 differing lines. */
    /* NEEDED (formlint): local `count`: u16 -> s32: 5 differing lines. */
    u16 count; /* u16: an s32 (with the explicit unsigned halfword loads) changes five lines and register choices */
    /* NEEDED (formlint): local `count_test`: s16 -> s32: 29 differing lines, size 1088 -> 1084 B. */
    s16 count_test; /* narrow: the original tests the halfword result (sll 16) after the store / remainder */
    s32 next_spin; /* s32: a u16 here swaps the v0/v1 registers of the counter */
    s32 state;

    work = (u8 *)actor + 0x440; /* PS1-layout */
    if (actor->f0B == 0) {
        state = actor->state;
        actor->f0B = 1;
        switch (state) {
        case 0:
            actor->anim_id = 2;
            return;
        case 1:
            actor->anim_id = 3;
            Sound_queue_command_at(0xCC, &actor->pos);
            return;
        case 3:
            actor->anim_id = 4;
            return;
        }
    } else {
        state = actor->state;
        switch (state) {
        case 0:
            if (actor->fA7 == -1) {
                work[0xEE] = work[0xED]; /* PS1-layout */
                if (!(*(u16 *)work & 0x400)) {
                    *(u16 *)(work + 4) = 0x3C; /* PS1-layout */
                    work[0xE9] = work[2] & 3; /* PS1-layout */
                } else {
                    *(u16 *)(work + 4) = 0x78; /* PS1-layout */
                    work[0xE9] = 0; /* PS1-layout */
                }
                actor->f52 = 0;
                actor->state = 1;
                actor->f0B = 0;
            }
            return;
        case 1:
            if (*(u16 *)(work + 4) & 1) { /* PS1-layout */
                St05_spawn_kind3_fx_at_four_points(actor);
            }
            count_test = *(u16 *)(work + 4) - 1; /* PS1-layout */
            *(u16 *)(work + 4) = count_test; /* PS1-layout */
            if (count_test == 0) {
                actor->state = 2;
                work[0xE8] = work[2] & 1; /* PS1-layout */
                if (work[0xE8] != 0) { /* PS1-layout */
                    *(u16 *)(work + 4) = 0x70; /* PS1-layout */
                } else {
                    *(u16 *)(work + 4) = 0x90; /* PS1-layout */
                }
            }
            step_size = 0x10;
            if (!(*(u16 *)work & 0x400)) {
                step_size = 8;
            }
            if ((St05_turn_by_direction_test(actor, 2, step_size) & 2) && (work[0xE9] == 0)) { /* PS1-layout */
                *(u16 *)(work + 4) = 0x40; /* PS1-layout */
                work[0xE8] = 0; /* PS1-layout */
                actor->state = 4;
                return;
            }
            break;
        case 2:
            if (*(u16 *)(work + 4) & 1) { /* PS1-layout */
                St05_spawn_kind3_fx_at_four_points(actor);
            }
            count_test = *(s16 *)(work + 4) % 10; /* PS1-layout */
            if (count_test == 0) {
                Sound_queue_command_at(0xCD, &actor->pos);
            }
            count = *(u16 *)(work + 4); /* PS1-layout */
            *(u16 *)(work + 4) = count - 1; /* PS1-layout */
            if (count != 0) {
                if (work[0xE8] != 0) { /* PS1-layout */
                    if (actor->f52 < 0x80) {
                        actor->f52 += 4;
                    } else {
                        if (!(*(u16 *)work & 0x200)) {
                            actor->vel_x = *(u16 *)(work + 2) & 0x3FF; /* PS1-layout */
                        } else {
                            actor->vel_x = 0;
                        }
                        if (*(s16 *)(work + 4) >= 0x30) { /* PS1-layout */
                            if (*(u32 *)(work + 0xE0) >= 0x300) { /* PS1-layout */
                                *(u16 *)(work + 0xE6) = 5; /* PS1-layout */
                                Stg_spawn_downtown_actor_shot(actor);
                            }
                        }
                    }
                } else {
                    if (actor->f52 < 0x40) {
                        actor->f52 += 2;
                    } else {
                        if (!(*(u16 *)work & 0x200)) {
                            actor->vel_x = *(u16 *)(work + 2) & 0x1FF; /* PS1-layout */
                        } else {
                            actor->vel_x = 0;
                        }
                        if ((u32)(*(u16 *)(work + 4) - 0x30) < 0x21) { /* PS1-layout */
                            if (*(u32 *)(work + 0xE0) >= 0x300) { /* PS1-layout */
                                Stg_spawn_downtown_actor_shot(actor);
                            }
                        }
                    }
                }
                actor->f56 = (actor->f56 + actor->f52) & 0xFFF;
                Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
                return;
            }
            actor->vel_x = 0;
            actor->f52 = 0;
            actor->state = 3;
            actor->f0B = 0;
            return;
        case 3:
            if (actor->fA7 == -1) {
                *(u16 *)work |= 1;
                return;
            }
            break;
        case 4:
            if (*(u16 *)(work + 4) & 1) { /* PS1-layout */
                St05_spawn_kind3_fx_at_four_points(actor);
            }
            step_size = 0x20;
            if (!(*(u16 *)work & 0x400)) {
                step_size = 0x10;
            }
            St05_turn_by_direction_test(actor, 2, step_size);
            count = *(u16 *)(work + 4); /* PS1-layout */
            next_spin = count - 1;
            *(u16 *)(work + 4) = next_spin; /* PS1-layout */
            if (count != 0) {
                if (!(next_spin & 3)) {
                    Stg_spawn_downtown_actor_shot(actor);
                    return;
                }
            } else {
                actor->vel_x = 0;
                actor->f52 = 0;
                actor->state = 3;
                actor->f0B = 0;
                return;
            }
            break;
        }
    }
}

/* Entry 10 (0xA) of St05_landing_actor_mode_handlers: the object's reaction when the damage it has taken adds up to its type's limit (Stg_actor_apply_hit_damage sets f09 = 0xA). State 0 starts it: animation 0x20, the turn
 * f44 = 0, the counter at +0x444 = 0x1C frames and flag 4 of f440 cleared (the flag Stg_actor_apply_hit_damage needs to add up damage: no new sum during the reaction). Every frame (state 1, also the first) the counter runs down and at 0 or less flags 1 and 4 are set (flag 1
 * makes St05_step_landing_actor_states call Stg_route_choose_move_state and pick the next state, St05_step_actor_response_transition), the object moves by f44 * 8 (Actor_move_by_heading), takes the ground height Record_height_probe finds as pos.y (and the word f20),
 * and when that height is more than 0x20 away from the halfword at +0x2E (the y of the position copy at +0x2C..+0x33, with the words +0x34..+0x40 behind it) it goes back to that saved position and
 * its fixed-point words (+0x1C..+0x28). The name says what triggers it; "stagger" for the motion is only a guess from the animation and the counter. */
void St05_step_damage_limit_reaction(StgRec *obj) {
    s32 y;
    s32 saved_y;
    s32 dy;
    s32 ground;
    St05RouteState *blk = &((St05LandingRec *)obj)->route;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0x20;
        obj->vel_x = 0;
        ((St05LandingRec *)obj)->route.wait = 0x1C;
        ((St05LandingRec *)obj)->route.f08 = 0;
        obj->f440 &= 0xFFFB;
        /* fall through */
    case 1:
        blk->wait -= 1;
        if ((s16)blk->wait <= 0) {
            blk->flags |= 5;
        }
        Actor_move_by_heading((u8 *)obj, (s32)((u32)(s32)obj->vel_x << 3), 0, 0);
        Contact_move_actor((u8 *)obj);
        ground = Record_height_probe((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
        y = obj->pos.y;
        saved_y = ((StgMove *)obj)->pos2.y;
        dy = y - saved_y;
        if (dy >= 0) {
            if (dy < 0x21) {
                return;
            }
            goto copy;
        }
        if (saved_y - y >= 0x21) {
copy:
            obj->pos = ((StgMove *)obj)->pos2;
            obj->f1C = ((StgMove *)obj)->fix2.x;
            obj->f20 = ((StgMove *)obj)->fix2.y;
            obj->f24 = ((StgMove *)obj)->fix2.z;
            obj->f28 = ((StgMove *)obj)->fix2.w;

        }
        break;
    }
}

void Sound_stop_used_slots(void);
extern StgPos St05_downtown_spark_start_position;
extern u8 St05_downtown_spark_vertex_indices[12];

/* Sets scene flag 0x660 while the player is alive. Emits sparks from the model's vectors every
 * fourth frame, turns through the descent, then emits the final ground effect and advances the
 * mode. */
void Stg_step_downtown_spark_sequence(StgRec *obj) {
    StgFx *effect;
    StgPos effect_pos;
    u32 vertex_index;
    /* NEEDED (formlint): local `turn_angle`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `turn_angle`: u16 -> s32: 1 differing line. */
    u16 turn_angle; /* f46 + 0x80 as an unsigned halfword: the stored value and the s16 argument come from one register (matching form) */
    s32 vertex_offset; /* vertex_index * 4 kept in its own variable: written inline, the base and the offset are added in the other order (matching form) */
    /* NEEDED (formlint): local `next_state`: u8 -> u32: 9 differing lines. */
    /* NEEDED (formlint): local `next_state`: u8 -> s32: 9 differing lines. */
    u8 next_state; /* state + 1 read before the position copy is used: stored last, but a direct state++ there is scheduled after the loads (matching form) */

    if (((PL_WORK *)Player_work)->life >= 0) {
        Sce_flag_set(0x660);
        Sound_stop_used_slots();
    }
    switch (obj->state) {
    case 0:
        obj->pos = St05_downtown_spark_start_position;
        next_state = obj->state + 1;
        obj->f1C = (u32)obj->pos.x << 0x10;
        obj->f20 = (u32)obj->pos.y << 0x10;
        obj->f24 = (u32)obj->pos.z << 0x10;
        obj->state = next_state;
        break;
    case 1:
        obj->anim_id = 0x20;
        if (!(obj->f0B & 3)) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 7;
                effect->kind = 0x80;
                effect->f3 = 2;
                vertex_index = St05_downtown_spark_vertex_indices[obj->f0B >> 2];
                vertex_offset = vertex_index * 4;
                effect_pos = *(StgPos *)&obj->f180[vertex_index];
                effect->pos = effect_pos;
                *((s8 *)obj + vertex_offset + 0xF9) = -1; /* PS1-layout */
            }
        }
        obj->f0B = obj->f0B + 1;
        if (obj->f0B >= 0x30) {
            obj->f0B = 0;
            obj->vel_y = 0;
            obj->state = obj->state + 1;
        }
        break;
    case 2:
        turn_angle = obj->vel_y + 0x80;
        obj->vel_y = turn_angle;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 7 differing lines, size 656 -> 652 B. */
        Actor_move_by_heading((u8 *)obj, 0, (s16)turn_angle, 0);
        if (obj->f180[0].vy >= -0x64) {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        effect_pos = obj->pos;
        effect_pos.y = -1;
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 7;
            effect->kind = 0x80;
            effect->f3 = 0x24;
            effect->pos = effect_pos;
        }
        obj->f08 = 2;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Contact_clear_carry_links((s32)PS1_A(obj));
        break;
    }
}

void Math_aim_at_target(u8 *, u8 *, s32, s32);
void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
void St05_spawn_shot_effect(StgRec *obj, s32 variant);

/* Allocates a kind-3 shot and places it along the actor's heading
 * with the selected spread. Uses the player's height to place the aim
 * point, then selects the aim routine, sound and follow-up effect. */
void Stg_spawn_downtown_actor_shot(StgRec *rec) {
    StgRec *allocated; /* the pool record Pool_take_class60_actor hands out (0 when the pool is full) */
    StgRec *shot;
    s32 angle_offset;
    /* Widening `spread`: s16 -> s32: formlint 7 differing lines, size 692 -> 684 B. */
    s16 spread;
    s32 cos_yaw;
    s32 sin_yaw;
    PL_WORK *player;
    LandingCycle *flags;

    allocated = (StgRec *)Pool_take_class60_actor();
    flags = &((LandingActor *)rec)->cycle;
    player = (PL_WORK *)Player_work;
    shot = allocated; /* a second name for the pointer: needed for the match (the permuter's finding) */
    if (shot != NULL) {
        shot->f00 = 3;
        shot->f02 = 1;
        shot->f04 = 0;
        shot->f0F = rec->pad502[0x26] & 1;
        /* Caching flags->f02: formlint 18 differing lines, size 692 -> 676 B. */
        spread = shot->f0F == 0 ? (!(rec->pad502[0x26] & 2) ? (flags->f02 & 0x1F) - 0x10 : (flags->f02 & 0x7F) - 0x40) : 0;
        angle_offset = spread + 0x800;
        cos_yaw = rcos(rec->f56 + angle_offset);
        sin_yaw = rsin(rec->f56 + angle_offset);
        ((St05LandingRec *)rec)->probe.x = rec->pos.x + ((u32)(sin_yaw * (s32)flags->target_distance) >> 0xC);
        if ((s8)shot->f0F == 1) {
            /* Caching player->f3AA: formlint 32 differing lines, size 692 -> 684 B. */
            ((St05LandingRec *)rec)->probe.y = player->f3AA + 0x50;
        } else {
            ((St05LandingRec *)rec)->probe.y = player->f3AA;
        }
        ((St05LandingRec *)rec)->probe.z = rec->pos.z + ((u32)(cos_yaw * (s32)flags->target_distance) >> 0xC);
        if ((s8)shot->f0F == 1) {
            shot->f1C = rec->f180[0].vx + ((sin_yaw * 3) >> 5);
            shot->f20 = rec->f180[0].vy - 0x3C;
            shot->f24 = rec->f180[0].vz + ((cos_yaw * 3) >> 5);
        } else {
            shot->f1C = rec->f180[0].vx + (sin_yaw >> 4);
            shot->f20 = rec->f180[0].vy + 0x100;
            shot->f24 = rec->f180[0].vz + (cos_yaw >> 4);
        }
        shot->f1C = (u32)shot->f1C << 0x10;
        shot->f20 = (u32)shot->f20 << 0x10;
        shot->f24 = (u32)shot->f24 << 0x10;
        Math_round_fixed_to_s16(((StgMotionArr *)shot)->fix.values, ((StgMotionArr *)shot)->pos.values);
        player->fC4.x = ((St05LandingRec *)rec)->probe.x;
        player->fC4.y = ((St05LandingRec *)rec)->probe.y;
        player->fC4.z = ((St05LandingRec *)rec)->probe.z;
        if ((s8)shot->f0F != 0) {
            Math_aim_at_target((u8 *)shot, (u8 *)player, (flags->burst_mode & 2) ? 0x78 : 0x28, (u32)(s32)flags->shot_aim << 9);
            Sound_queue_command_at(0xCE, &rec->pos);
        } else {
            Effect_set_velocity_toward_point((u8 *)shot, &player->fC4, (flags->burst_mode & 2) ? 0x80 : 0x60);
            Sound_queue_command_at(0xE3, &rec->pos);
        }
        St05_spawn_shot_effect(shot, flags->burst_mode & 1);
    }
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
void Stage_idx_damage_hit_mask(s32 a, s32 b);

/* St05_step_ground_wave_states calls this on even counts to place an effect ahead. When allocation
 * fails the original still probes low RAM +0x24 and reads slot byte +1 on the
 * height path. Range, a damaging hit, or height below -0x80 ends the wave. */
/* FAKEMATCH(addr-across-call, ps1-split, edited body): f440's early address survives multiple calls (D7, 2026-11-11). The four-byte threshold read at +0x520 and the unset position halfword use the R1/R2 macros (2026-11-19). */
void St05_step_ground_wave(StgRec *rec) {
    StgFx *effect;
    s32 sample; /* Consume the cosine first, then reuse the local for the probe address. */
    StgPos position_storage;
    s32 hit_mask;
    s32 radial_product;
    u16 *flags = &rec->f440;

    sample = 0;
    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        effect->flag = 7;
        effect->kind = 0x80;
        effect->f3 = 0xFE;
        sample = rcos(rec->f56 + 0x800);
        PS1_RESIDUE(position_storage.w);
        radial_product = rsin(rec->f56 + 0x800) * (rec->state + 4);
        position_storage.x = rec->pos.x + (radial_product >> 6);
        position_storage.y = -1;
        position_storage.z = rec->pos.z + ((sample * (rec->state + 4)) >> 6);
        /* The probe adds 0x24 to this base, including after a failed allocation. */
        sample = (s32)(PS1_A(&effect->pos) - 0x24);
        PS1_COPY_BYTES8(effect->pos, position_storage);
    }
    if ((u32)Math_distance_3s16_rec((u8 *)&rec->pos, PS1_P_LOW(u8, sample + 0x24)) > PS1_GET_BYTE_QUAD_WORD(rec->pad502[0x1E], rec->pad502[0x1F], rec->pad502[0x20], rec->pad502[0x21]) + 0x200 &&
        rec->state >= 0x3D) {
        rec->f440 &= 0xFFBF;
    }
    sample += 0x24; /* the effect's position copy at +0x38 */
    hit_mask = Map_probe_move_blocked(PS1_P_LOW(u8, sample), PS1_P_LOW(u8, sample), NULL, 0xFFFF);
    if (hit_mask != 0) {
        if ((s16)Stage_idx_hit_mask_hp(hit_mask) != 0) { /* The asm tests the low signed halfword. */
            Stage_idx_damage_hit_mask(hit_mask, 0x190);
            *flags &= 0xFFBF;
        } else if (Map_probe_floor(PS1_P_LOW(u8, sample), NULL, 0, PS1_LOW_IF_NULL(StgFx, effect)->pool_id) < -0x80) {
            *flags &= 0xFFBF;
        }
    }
}


/* Allocate a child and launch it toward a radius/heading-selected point
 * around the player, copying the source vector to its fixed position. */
/* PS1EXACT(M1/D10): The three raw stores precede their shifted readbacks. The views at +0x442 and +0xC4 use byte offsets. */
void Stg_spawn_player_orbit_shot(StgRec *rec) {
    StgRec *child;
    StgPos *target;
    u32 heading;
    s32 cosine;
    s32 sine;
    s32 radius;

    child = (StgRec *)Pool_take_class60_actor();
    if (child != NULL) {
        child->f00 = 3;
        child->f02 = 1;
        child->f04 = 0;
        child->f0F = 1;
        heading = *(u16 *)((u8 *)rec + 0x442); /* PS1-layout */
        cosine = rcos(heading & 0xFFF);
        sine = rsin(heading & 0xFFF);
        radius = ((heading << 0x12) >> 0x16) + 0x80;
        target = (StgPos *)((u8 *)rec + 0xC4); /* PS1-layout */
        target->x = ((PL_WORK *)Player_work)->pos.x + ((sine * radius) >> 0xC);
        target->y = ((PL_WORK *)Player_work)->pos.y;
        target->z = ((PL_WORK *)Player_work)->pos.z + ((cosine * radius) >> 0xC);
        child->f1C = rec->f180[0].vx;
        child->f20 = rec->f180[0].vy - 0x104;
        child->f24 = rec->f180[0].vz; /* all three raw stores come before the shifts, read back from the record: the other order schedules differently */
        child->f1C = (u32)child->f1C << 0x10;
        child->f20 = (u32)child->f20 << 0x10;
        child->f24 = (u32)child->f24 << 0x10;
        Math_round_fixed_to_s16(((StgMotionArr *)child)->fix.values, ((StgMotionArr *)child)->pos.values);
        ((PL_WORK *)Player_work)->fC4.x = target->x;
        ((PL_WORK *)Player_work)->fC4.y = target->y;
        ((PL_WORK *)Player_work)->fC4.z = target->z;
        Math_aim_at_target((u8 *)child, Player_work, 0x32, 0);
        Sound_queue_command_at(0xCE, &rec->pos);
    }
}

/* Tries to allocate four kind-3 effects with Pool_take_small_effect; a full pool skips that effect.
 * Reads x/z halfwords at obj + 0x198/0x19C, then every 0x18 bytes, and sets each effect's y to -0x14.
 * Called on odd counter frames by the landing, dash and spinning-attack states of this file, and once on landing (no parity
 * test) by Stg_landing_sequence_step and Stg_step_targeted_jump.
 * The name says what it does: what kind 3 looks like on screen is not known. */
void St05_spawn_kind3_fx_at_four_points(StgRec *obj) {
    s16 i; /* NEEDED (formlint): s32 gives 39 differing lines, 184 -> 172 B; the asm sign-extends the counter by 16. */
    StgFx *fx;

    for (i = 0; i < 4; i++) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            u8 *step = (u8 *)obj + (i + 1) * 0x18; /* PS1-layout: the (i + 1)-th 0x18-byte step from the record's start */

            fx->flag = 3;
            fx->kind = 0x83;
            *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
            fx->f3 = 3;
            fx->f1C = *(u16 *)(step + 0x180); /* PS1-layout */
            fx->f1E = -0x14;
            fx->f20 = *(u16 *)(step + 0x184); /* PS1-layout */
        }
    }
}

/* The shot's effect, from Stg_spawn_downtown_actor_shot for each new shot (variant: mask 0x01 of the shooter's +0xE8 flags).
 * Makes an effect record (Pool_take_small_effect; nothing happens when the pool is full) with kind 1. When the low byte of variant is 0 it
 * gets f2 0x84, f3 1 and f0C 0x20, else f2 0x83 and f3 3; the byte at +4 is cleared in both. Its f1C, f1E and f20
 * halfwords are the x, y and z halfwords of the record's position. */
void St05_spawn_shot_effect(StgRec *obj, s32 variant) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx == NULL) {
        return;
    }
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines. */
    if (!(variant & 0xFF)) {
        fx->flag = 1;
        fx->kind = 0x84;
        fx->f3 = 1;
        *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
        fx->f0C = 0x20;
    } else {
        fx->flag = 1;
        fx->kind = 0x83;
        *((u8 *)fx + 4) = 0; /* PS1-layout: the unnamed byte at 0x04 */
        fx->f3 = 3;
    }
    fx->f1C = *(u16 *)&((StgMove *)obj)->pos.x;
    fx->f1E = *(u16 *)&((StgMove *)obj)->pos.y;
    fx->f20 = *(u16 *)&((StgMove *)obj)->pos.z;
}

extern u8 D_800B5558[];

/* Adjusts the record's heading by the answer of Actor_probe_target_direction (asm): copies the 6 bytes at D_800B5558 into the player record's fC4 (D_800B5274) and the record's f180[0]
 * vector into its own fC4, stores query_value, 9 and 4 as the halfwords at +0x508, +0x50A and +0x50C, and calls Actor_probe_target_direction with the record, the player record, the halfwords at +0x508
 * and the words at +0x510. Unless bit 1 of its result is set, the heading f56 (12 bits) goes down by turn_step when bit 0 is set and up otherwise (kept to 12 bits). Returns the result. What
 * Actor_probe_target_direction computes is not known, so the name says only that the record turns by the test's answer; query_value is only known to be passed through. */
s32 St05_turn_by_direction_test(StgRec *obj, s32 query_value, s32 turn_step) {
    s32 result;

    D_800B5274 = *(StgPos *)D_800B5558;
    ((St05LandingRec *)obj)->probe = *(StgPos *)&obj->f180[0];
    ((St05LandingRec *)obj)->route.probe_args[1] = 9;
    ((St05LandingRec *)obj)->route.probe_args[0] = query_value;
    ((St05LandingRec *)obj)->route.probe_args[2] = 4;
    result = Actor_probe_target_direction((u8 *)obj, Player_work, ((St05LandingRec *)obj)->route.probe_args, ((St05LandingRec *)obj)->route.probe_out);

    if (!(result & 2)) {
        if (result & 1) {
            obj->f56 = obj->f56 - turn_step;
        } else {
            obj->f56 = obj->f56 + turn_step;
        }
        obj->f56 = obj->f56 & 0xFFF;
    }
    return result;
}

/* Picks the landing actor's next movement state by its state f09 (St05_step_landing_actor_states calls it when bit 0 of f440 is set):
 * starts a move from its position to the route point St05_dash_route_points[goal] or [point] (the heading to turn to: by the route indices, or
 * Bearing_between_svec to the player), sets a wait count, or hands state 3 to St05_step_actor_response_transition. Reads the route state
 * at +0x440 and the player record; writes f09, the halfword +0xA and the route state. The actor's identity in the game is not known. */
/* FAKEMATCH(ps1-split, edited body): the route point and the player position reach Bearing_between_svec as SVECTOR through PS1_STGPOS_VECTOR_ARG (incompatible-view, R1 2026-11-19); functest st05_Stg_route_choose_move_state kept. */
void Stg_route_choose_move_state(StgRec *rec) {
    St05RouteState *route = (St05RouteState *)((u8 *)rec + 0x440); /* PS1-layout */
    void *player_object = Player_work; /* the player record (plwork.h), typed below without a hand cast in this split body, as st0d Stg_camera_scene_step */
    PL_WORK *pl = player_object; /* the asm forms this address in the prologue (lui/addiu $a2) for the two bearing calls ([M14]) */
    u8 goal, point;
    s16 angle;
    s32 turn, heading, back, gap, around;

    route->wait = 0;
    switch (rec->f09) {
    case 1:
        goal = route->goal;
        point = route->point;
        if (point == goal) {
            break;
        }
        angle = (point - goal + 4) << 10;
        if (goal == 3) {
            angle += 0x800;
        }
        angle &= 0xFFF;
        /* NEEDED: the masked direction is compared while angle may still gain a full turn (4 lines off when angle is compared
         * itself; 7 when back is folded into around). */
        turn = angle;
        heading = rec->f56;
        back = heading - 0x1000;
        around = turn - back;
        gap = turn - heading;
        if (gap >= 0 ? around < gap : around < heading - turn) {
            angle += 0x1000;
        }
        route->from = rec->pos;
        route->to = St05_dash_route_points[route->point];
        route->from.w = rec->f56;
        route->to.w = angle;
        if (rec->pos.x == St05_dash_route_points[route->point].x && rec->pos.z == St05_dash_route_points[route->point].z) {
            rec->f09 = 3;
        } else {
            rec->f09 = 5;
            route->burst_mode = 0;
            route->flags |= 0x40;
        }
        break;
    case 5:
        if (route->flags & 0x40) {
            rec->f09 = 3;
            route->flags &= 0xFFBF;
        } else {
            rec->f09 = 1;
            route->wait = 0x1E;
        }
        break;
    case 3:
        route->wait = 10;
        St05_step_actor_response_transition(rec);
        break;
    case 6:
        rec->f09 = 1;
        route->wait = 0xF;
        break;
    case 7:
        rec->f09 = 1;
        route->wait = 0x1E;
        break;
    case 8:
        rec->f09 = 1;
        route->wait = 0x5A;
        break;
    case 9:
        if ((route->flags & 0x200) && rec->pos.x == St05_dash_route_points[1].x && rec->pos.z == St05_dash_route_points[1].z) {
            rec->f09 = 1;
            PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            route->wait = 10;
            break;
        }
        route->from = rec->pos;
        route->to = St05_dash_route_points[route->goal];
        angle = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(route->to), PS1_STGPOS_VECTOR_ARG(pl->pos));
        route->from.w = rec->f56;
        route->to.w = angle;
        route->burst_mode = 0;
        rec->f09 = 5;
        break;
    case 10:
        route->flags &= 0xFFBF;
        if (rec->f6E <= 0) {
            route->flags &= 0xFF3F;
            rec->f09 = 0xB;
            PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        }
        if (route->point == route->goal) {
            rec->f09 = 1;
            PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            route->wait = 1;
            break;
        }
        route->from = rec->pos;
        route->to = St05_dash_route_points[route->point];
        angle = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(route->to), PS1_STGPOS_VECTOR_ARG(pl->pos));
        route->from.w = rec->f56;
        route->to.w = angle;
        route->burst_mode = 0;
        rec->f09 = 5;
        break;
    }
}

/* Selects the response slot used by the waiting actor. The actor kind,
 * input value and low mode bits decide when a response is available.
 * Returns 1 and writes the slot only for an accepted combination. */
s32 St05_select_actor_response(StgRec *obj) {
    LandingCycle *work = &((LandingActor *)obj)->cycle;
    s32 accepted = 0;
    s32 kind = ((LandingActor *)obj)->cycle.point; /* the route point the actor is at (St05RouteState point) */
    /* NEEDED (formlint): local `input`: u8 -> u32: 30 differing lines, size 376 -> 356 B. */
    /* NEEDED (formlint): local `input`: u8 -> s32: 30 differing lines, size 376 -> 356 B. */
    u8 input = ((LandingActor *)obj)->cycle.fEC;
    s32 mode_bits = ((LandingActor *)obj)->cycle.f02 & 3;
    s32 mode_bits_copy = mode_bits; /* the original keeps a second copy for case 1 */

    switch (kind) {
    case 0:
        if (input == 1 || input == 5 || input == 8 || (input == 4 && mode_bits == 0)) {
            work->goal = 1; /* the goal point (St05RouteState goal) */
            accepted = 1;
        }
        break;
    case 1:
        if (input == 0 || (input == 4 && mode_bits_copy == 0)) {
            work->goal = 0; /* the goal point (St05RouteState goal) */
            accepted = 1;
        } else if (input == 2 || (input == 5 && mode_bits_copy == 0)) {
            work->goal = 2; /* the goal point (St05RouteState goal) */
            accepted = 1;
        } else if (input == 3 || input == 0xE || (input == 8 && mode_bits_copy == 0)) {
            work->goal = 3; /* the goal point (St05RouteState goal) */
            accepted = 1;
        }
        break;
    case 2:
        if (input == 1 || input == 4 || input == 8 || (input == 5 && mode_bits == 0)) {
            work->goal = 1; /* the goal point (St05RouteState goal) */
            accepted = 1;
        }
        break;
    case 3:
        if (input == 1 || input == 4 || input == 5 || (input == 8 && mode_bits == 0)) {
            work->goal = 1; /* the goal point (St05RouteState goal) */
            accepted = 1;
        }
        break;
    }
    return accepted;
}

extern u8 St05_response_transition_actions[][4];

/* Selects the next action from the response row. When the action
 * can turn toward the player, saves the pose and sets up that turn. */
/* Keep the permuter's separate action_row, self and actor_bytes
 * spellings, including the direct casts at the other accesses. */
void St05_step_actor_response_transition(StgRec *obj) {
    u8 *actor_bytes = (u8 *)obj; /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 *action_row;
    StgRec *self;
    s32 row = (s32)(*(u32 *)((u8 *)obj + 0x520) << 6) >> 16; /* PS1-layout */

    if (row >= 6) {
        obj->f09 = 1;
    } else {
        obj->f09 = (action_row = St05_response_transition_actions[row])[*(u16 *)((u8 *)obj + 0x442) & 3]; /* PS1-layout */
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        if (obj->f09 != 9 && !(St05_turn_by_direction_test(obj, 9, 0) & 2)) {
            *(StgPos *)((u8 *)obj + 0x4F8) = obj->pos; /* PS1-layout */
            *(StgPos *)(actor_bytes + 0x500) = St05_dash_route_points[((u8 *)obj)[0x52E]]; /* PS1-layout */
            *(s16 *)((u8 *)obj + 0x506) = Bearing_between_svec((SVECTOR *)((u8 *)obj + 0x500), (SVECTOR *)&player->pos); /* PS1-layout */
            ((u8 *)obj)[0x528] = 0; /* PS1-layout */
            obj->f09 = 5;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            self = obj;
            *(u16 *)((u8 *)obj + 0x4FE) = self->f56; /* PS1-layout */
        }
    }
}


/* Appends eight near-object rows from the actor vectors, then one from
 * the forward projection. The model entry supplies the hit value
 * for each row. The actor update enables this with sub-record flag 8. */
s32 St05_append_attack_near_objects(StgRec *obj) {
    u8 *effect = (u8 *)obj + 0x440; /* PS1-layout: the effect sub-record */
    /* NEEDED (formlint): local `row`: s16 -> s32: 77 differing lines, size 476 -> 452 B. */
    s16 row; /* halfword index: the asm re-extends it (sll/sra 16) each pass */

    *(s16 *)(effect + 8) = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + obj->f02 * 4))[0xA]; /* PS1-layout */
    for (row = 0; row < 8; row++) {
        /* vector_source is formed in each arm: one shared pointer is hoisted and the addu operands swap */
        if (row < 4) {
            u8 *vector_source = (u8 *)obj + row * 0x18;
            *(St05P8 *)(effect + 0xB0) = *(St05P8 *)(vector_source + 0x198); /* PS1-layout */
        } else {
            u8 *vector_source = (u8 *)obj + row * 0x18;
            *(St05P8 *)(effect + 0xB0) = *(St05P8 *)(vector_source + 0x130); /* PS1-layout */
        }
        Nearobj_append_single(effect + 0xB0 /* PS1-layout */, 0xC8, 0, 0x8000, obj->f01, effect + 0x10 /* PS1-layout */ + row * 16, *(u16 *)(effect + 8) /* PS1-layout */ | 0x4880000, 0x800000, 0);
    }
    *(St05P8 *)(effect + 0xB0) = *(St05P8 *)((u8 *)obj + 0x180); /* PS1-layout */
    *(u16 *)(effect + 0xB0) += rsin(obj->f56 + 0x800) >> 5; /* PS1-layout */
    *(u16 *)(effect + 0xB4) += rcos(obj->f56 + 0x800) >> 5; /* PS1-layout */
    Nearobj_append_single(effect + 0xB0 /* PS1-layout */, 0xC8, 0, 0x8000, obj->f01, effect + 0x90 /* PS1-layout */, *(u16 *)(effect + 8) /* PS1-layout */ | 0x4880000, 0x800000, 0);
    return 1;
}

/* PS1-layout views of the stage record for Stg_actor_apply_hit_damage. StgDmgRows: the 8-byte vectors from 0x180 as one run of 14 (StgRec declares f180[11], and this
 * function's rows reach the pad halfword of the 14th, +0x1EE; the view keeps a bounds-checked build in bounds). StgDmgSub: the damage block at +0x440. */
#define HIT_DAMAGE_MASK 0xFFFFFF /* the damage: the low 24 bits of a hit word (StgHitRow), not an OT link */
typedef struct {
    u8 head[0x180];
    SVECTOR row[14]; /* 0x180; the pad halfword of each is a brightness */
} StgDmgRows;
PS1_LAYOUT(StgDmgRows, 0x1F0);
typedef struct {
    u32 w; /* the damage in the low 24 bits (HIT_DAMAGE_MASK); it counts with bit 0x08000000 or 0x10000000 */
    u8 pad[12];
} StgHitRow;
PS1_LAYOUT(StgHitRow, 0x10);
typedef struct {
    u16 flags;        /* +0x00 (the record's f440) */
    u8 pad2[8];
    u16 sum;          /* +0x0A (record +0x44A), the damage added up while flag 4 is set */
    u8 padC[4];
    StgHitRow hit[9]; /* +0x10 (record +0x450) */
    u8 padA0[0x4D];
    u8 leave;         /* +0xED (record +0x52D), 1: the object leaves at 0 hit points */
    u8 padEE[2];
} StgDmgSub;
PS1_LAYOUT(StgDmgSub, 0xF0);

/* Apply the actor's nine queued hit rows while f440 mask 2 is set.
 * Update hit points, reaction sounds, and the type-specific health thresholds.
 * Mode 3 uses the rows for sound cues; the other modes can also change state. */
/* MATCHING (m7-swfix16; was FUNCTIONAL, "matching not tried"): the two groups are loops of their own with an s16 counter, the hit words are a typed
 * row array of the damage block (held in a pointer), each row store indexes the vectors with its own `i * 3 + n` (an ARRAY_REF: cc1 keeps the
 * `+ n` before the multiply as the original does), and the hit word is read twice where the test needs it. Measured in place with
 * tools/diff.py Stg_actor_apply_hit_damage --unit st05/stage_objects (the FUNCTIONAL form with --nonmatching): the FUNCTIONAL form, 171 differing lines,
 * 744 vs 1004 B; the two loops and the block pointer with byte-offset stores, 74 lines, 948 B; the row index in a variable of its own, 82 (same
 * size); the stores as vector elements indexed by a shared `k = i * 3`, 52; the typed hit rows, 49; the hit word read twice, 34, 1000 B; mode
 * 3 the same way, 31, 996 B; each store with its own `i * 3 + n`, MATCH. The row view held in a local pointer instead of the cast: 57, 1008 B. */
s32 Stg_actor_apply_hit_damage(StgRec *obj) {
    StgDmgSub *sub = (StgDmgSub *)((u8 *)obj + 0x440); /* PS1-layout */
    s32 sum = 0;
    s16 i; /* s16: as an s32, 139 differing lines, 932 B (tools/formlint.py); asm: `sll v0,s1,16; sra a1,v0,16` narrows the counter (s1/a1) that an addiu steps */
    u32 hit_word;
    s32 damage;
    s32 sound;
    s16 total; /* s16: as an s32, 2 differing lines (tools/formlint.py) */
    u8 *kind_info;

    obj->fB2 = obj->f6E;
    if (obj->f09 != 3) {
        for (i = 0; i < 4; i++) {
            damage = sub->hit[i].w & HIT_DAMAGE_MASK;
            if (damage != 0 && (sub->hit[i].w & 0x18000000)) {
                obj->f6E -= damage;
                ((StgDmgRows *)obj)->row[i * 3 + 1].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[i * 3 + 2].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[i * 3 + 3].pad = 0x7FFF;
                if (i == 0) {
                    sum += damage;
                    sound = 0xA2;
                } else {
                    sound = 0xA0;
                }
                Sound_queue_command_at(sound, &obj->pos);
            }
        }
        for (i = 4; i < 8; i++) {
            damage = sub->hit[i].w & HIT_DAMAGE_MASK;
            if (damage != 0 && (sub->hit[i].w & 0x18000000)) {
                obj->f6E -= damage;
                ((StgDmgRows *)obj)->row[(i - 4) * 3 + 1].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[(i - 4) * 3 + 2].pad = 0x7FFF;
                ((StgDmgRows *)obj)->row[(i - 4) * 3 + 3].pad = 0x7FFF;
                if (i == 4) {
                    sum += damage;
                    sound = 0xA2;
                } else {
                    sound = 0xA0;
                }
                Sound_queue_command_at(sound, &obj->pos);
            }
        }
        hit_word = sub->hit[8].w;
        damage = hit_word & HIT_DAMAGE_MASK;
        if (damage != 0 && (hit_word & 0x18000000)) {
            ((StgDmgRows *)obj)->row[0].pad = 0x7FFF;
            ((StgDmgRows *)obj)->row[13].pad = 0x7FFF;
            obj->f6E -= damage;
            Sound_queue_command_at(0xA0, &obj->pos);
        }
        if ((s8)obj->f74 == 1) {
            sum = 0;
        }
    } else {
        for (i = 0; i < 9; i++) {
            damage = sub->hit[i].w & HIT_DAMAGE_MASK;
            if (damage != 0 && (sub->hit[i].w & 0x18000000)) {
                Sound_queue_command_at(0xA3, &obj->pos);
            }
        }
    }
    if (obj->fB2 == obj->f6E) {
        return 1;
    }
    if (obj->f6E <= 0) {
        if (sub->leave == 1) {
            sub->flags = (sub->flags | 4) & 0xFF7D; /* read twice: cached in a local, 18 differing lines, 988 B (tools/formlint.py) */
            obj->f09 = 0xB;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return 1;
        }
        obj->f6E = 1;
    }
    if (sub->flags & 4) {
        total = sub->sum + sum;
        sub->sum = total;
        kind_info = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02]); /* f02 and the table read again each time: cached, 24 lines, 984 B (tools/formlint.py) */
        if (!(total < kind_info[9] * 4)) { /* PS1-layout */
            obj->f09 = 0xA;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            sub->sum = 0;
        }
    }
    kind_info = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02]);
    if (!(kind_info[0xB] * 64 < obj->f6E)) { /* PS1-layout */
        sub->flags |= 0x200;
    }
    kind_info = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02]);
    if (!(kind_info[0xC] * 64 < obj->f6E)) { /* PS1-layout */
        sub->flags |= 0x400;
    }
    return 1;
}

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 St05_kind9_scene_actor_handlers[];

/* Scratchpad +0x5C dispatches kind 9 in 0x5A4-byte slots. St05_kind9_scene_actor_handlers
 * uses +0x520 as a pool-slot address and +0x524 to enable the draw queue. */
typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_PREFIX
    u8 f4E0[0x14];
    u8 pad4F4[0xC];
    s16 f500;
    u8 pad502[0x1E];
    u32 linked_slot;
    s32 draw_enabled;
} St05Kind9Rec;
PS1_LAYOUT(St05Kind9Rec, 0x528);
STATIC_ASSERT(STG_OFF(St05Kind9Rec, linked_slot) == 0x520, st05_kind9_link);
STATIC_ASSERT(STG_OFF(St05Kind9Rec, draw_enabled) == 0x524, st05_kind9_draw);

/* Slot 5 of the object call table St05_pool_40_kind_09_subhandlers: the per-frame update of the kind-9 scene actor (St05_init_kind9_scene_actor and
 * St05_step_kind9_animation are its first modes). Runs the state handler that the table St05_kind9_scene_actor_handlers holds at the byte f08 with the record. Then, when the mask 2 of f00 is set and
 * the word at +0x524 is not 0, calls Shadow_queue_actor(rec, 0x20, 0x200, 0). */
void St05_update_kind9_scene_actor(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, St05_kind9_scene_actor_handlers[obj->f08])(obj);
    if ((obj->f00 & 2) && (((St05Kind9Rec *)obj)->draw_enabled != 0)) {

        Shadow_queue_actor((u8 *)obj, 0x20, 0x200, 0);
    }
}

/* One 0x3C0-byte slot of the 16-slot object pool at D_8009F108 (PS1-layout): the flag byte at 0 (bit 0: in use) and the kind byte at 2. */
typedef struct {
    u8 flags;
    u8 f1;
    u8 kind;
    u8 pad3[0x3BD];
} StgPoolSlot;
PS1_LAYOUT(StgPoolSlot, 0x3C0);
extern StgPoolSlot D_8009F108[];
extern s32 St05_kind9_anim_rows[]; /* 8-byte entries: animation number, step count */
extern u8 St05_kind9_scene_actor_reach_box[];
extern s16 St05_kind9_model_row_pair_index;
extern u32 St05_kind9_scene_actor_record;

/* Places the kind 9 actor on the ground and starts its opening animation.
 * Records the live kind 0x2A slot for later animation steps and clears
 * the draw flag before publishing the actor as the current owner. */
/* FAKEMATCH(F1, edited body): one-statement loop keeps the draw flag clear before the owner store (ruling 2026-11-18). */
void St05_init_kind9_scene_actor(StgRec *obj) {
    s32 ground;
    /* NEEDED (formlint): local `slot`: s16 -> s32: 27 differing lines, size 352 -> 324 B. */
    s16 slot; /* a signed halfword, as in the original: an s32 pool index changes the loop code; asm: `sll v0,a0,16; sra v0,v0,16` narrows the counter (a0/v0) that an addiu steps */

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f00 |= 2;
    obj->f56 = obj->f0C * 0x10;
    St05_kind9_model_row_pair_index = 0;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    obj->f10 = (s32)PS1_A(St05_kind9_scene_actor_reach_box);
    ground = Record_height_probe((u8 *)obj);
    obj->pos.y = ground;
    obj->f20 = (u32)ground << 0x10;
    obj->f0D = 0;
    obj->f0E = St05_kind9_anim_rows[1];
    Actor_anim_select_yaw_pose((u8 *)obj, St05_kind9_anim_rows[obj->f0D * 2], 0);
    for (slot = 0; slot < 0x10; slot++) {
        if ((D_8009F108[slot].flags & 1) && D_8009F108[slot].kind == 0x2A) {
            ((St05Kind9Rec *)obj)->linked_slot = PS1_A(&D_8009F108[slot]);
        }
    }
    obj->f09 = 0;
    do {
        ((St05Kind9Rec *)obj)->draw_enabled = 0;
    } while (0);
    St05_kind9_scene_actor_record = PS1_A(obj);
    obj->f08 = obj->f08 + 1;
}

extern s8 St05_kind9_model_row_0F_values[];
extern s8 St05_kind9_model_row_11_values[];
extern s32 St05_kind9_anim_row_3[];
void St05_step_kind9_camera(StgRec *);

/* Ticks the kind-9 animation and sound cues, advancing or looping the selected row. Redirects the
 * animation when the linked slot changes kind and starts the next camera step when the player
 * link is handed back. */
void St05_step_kind9_animation(StgRec *rec) {
    u32 frame_tick;
    s32 cue_row;
    PL_WORK *pl = (PL_WORK *)Player_work;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    frame_tick = rec->f0E;
    cue_row = rec->f0D;
    rec->f0E = frame_tick + 1;
    if ((s8)frame_tick == St05_kind9_anim_rows[cue_row * 2 + 1]) {
        switch (cue_row) {
        case 0:
            rec->f0D = rec->f0D + 1;
            Actor_anim_select_yaw_pose((u8 *)rec, St05_kind9_anim_rows[rec->f0D * 2], 0);
            break;
        case 1:
            rec->f0D = rec->f0D + 1;
            Actor_anim_select_yaw_pose((u8 *)rec, St05_kind9_anim_rows[rec->f0D * 2], 0);
            break;
        case 2:
            rec->f0D = 9;
            break;
        case 4:
            St05_kind9_model_row_pair_index = 0;
            rec->f0D = rec->f0D + 1;
            Actor_anim_select_yaw_pose((u8 *)rec, St05_kind9_anim_rows[rec->f0D * 2], 0);
            break;
        case 3:
        case 5:
            rec->f0D = rec->f0D + 1;
            break;
        case 7:
            rec->f0D = rec->f0D + 1;
            Actor_anim_select_yaw_pose((u8 *)rec, St05_kind9_anim_rows[rec->f0D * 2], 0);
            break;
        case 8:
            St05_kind9_model_row_pair_index = 1;
            rec->f0D = 3;
            Actor_anim_select_yaw_pose((u8 *)rec, St05_kind9_anim_row_3[0], 0);
            break;
        case 6:
        case 9:
            rec->f0D = 0;
            Actor_anim_select_yaw_pose((u8 *)rec, St05_kind9_anim_rows[0], 0);
            break;
        }
        rec->f0E = 0;
    } else if (((u8 *)PS1_P(StgPoolSlot, ((St05Kind9Rec *)rec)->linked_slot))[8] == 2 && St05_kind9_model_row_pair_index != 1) { /* PS1-layout: byte 8 of the slot */
        St05_kind9_model_row_pair_index = 1;
        rec->f0D = 3;
        rec->f0E = 0;
        Actor_anim_select_yaw_pose((u8 *)rec, St05_kind9_anim_rows[rec->f0D * 2], 0);
    } else if (St05_kind9_anim_rows[rec->f0D * 2] != -1) {
        Actor_anim_tick_b(rec);
    }
    Model_rows_copy_with_delta(rec->f88, 0x10000F, Math_pack_divmod_scaled(St05_kind9_model_row_0F_values[St05_kind9_model_row_pair_index * 2], 0x33, 0x37, 5));
    Model_rows_copy_with_delta(rec->f88, 0x120011, Math_pack_divmod_scaled(St05_kind9_model_row_11_values[St05_kind9_model_row_pair_index * 2], 0x33, 0x37, 5));
    if (pl->f184 == PS1_A(rec)) {
        rec->f09 = 1;
        rec->state = 0;
        rec->f0F = 0;
        pl->f184 = 0;
        pl->fBD |= 0x20;
        pl->f00 ^= 2;
    }
    if (rec->f09 == 1) {
        St05_step_kind9_camera(rec);
    }
}

extern s32 St05_kind9_anim_row_10;

/* Steps the animation table St05_kind9_anim_rows (8-byte rows: animation, frame count) for f0D. f0E is counted up; when its old value
 * equals the row's count the row is changed and f0E cleared. Rows 9, 10, 11, 13 and 15 start an animation (row 9 goes to row
 * 0xA with St05_kind9_anim_row_10, the others to the next row with its own animation); row 15 also sets the word +0x524 to 1. Rows 12, 14
 * and 16 only move to the next row; row 17 and others do nothing. When the count is not reached, a row whose animation is not
 * -1 gets Actor_anim_tick_b(rec), else the animation fAC is started again with fA4 (Actor_anim_select_yaw_pose). */
void St05_step_kind9_animation_rows(StgRec *obj) {
    u32 e = obj->f0E++;
    /* NEEDED (formlint): local `d`: s8 -> s32: 36 differing lines, size 348 -> 344 B. */
    s8 d; /* a signed byte, with the casts below: an s32 local changes the code */

    d = obj->f0D;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 32 differing lines, size 348 -> 340 B. */
    if ((s8)e == St05_kind9_anim_rows[d * 2 + 1]) {
        /* NEEDED (formlint): cast `(s8)` removed (expression): 40 differing lines, size 348 -> 336 B. */
        switch ((s8)(d - 9)) {
        case 0:
            obj->f0D = 0xA;
            Actor_anim_select_yaw_pose((u8 *)obj, St05_kind9_anim_row_10, 0);
            break;
        case 1:
        case 2:
        case 4:
            obj->f0D = obj->f0D + 1;
            Actor_anim_select_yaw_pose((u8 *)obj, St05_kind9_anim_rows[obj->f0D * 2], 0);
            break;
        case 6:
            obj->f0D = obj->f0D + 1;
            Actor_anim_select_yaw_pose((u8 *)obj, St05_kind9_anim_rows[obj->f0D * 2], 0);
            ((St05Kind9Rec *)obj)->draw_enabled = 1;

            break;
        case 3:
        case 5:
        case 7:
            obj->f0D = obj->f0D + 1;
            break;
        case 8: /* kept empty: the jump table has nine entries */
        default:
            break;
        }
        obj->f0E = 0;
    } else {
        if (St05_kind9_anim_rows[d * 2] != -1) {
            Actor_anim_tick_b(obj);
            return;
        }
        /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
        Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, obj->fA4);
    }
}

/* A five-state effect step: state f0D 0 starts the animation and spawns one spark (kind 1, id 0x83, near the position), 1..3 count f0F frames (0x3C, 0x3C, 0x78), turn the
 * heading by -0x10 in states 2 and 3, move by 0x166 and spawn a spark each frame, then advance f0D. The spark block is written in each arm: cc1 merges the tails again. */
void Stg_step_downtown_spark_trail(StgRec *obj) {
    StgFx *fx;
    u8 c;

    if (obj->fA4 == 4 || obj->fA4 == 0xA) {
        Sound_queue_command_at(0x112, &obj->pos);
    }
    switch (obj->f0D) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)obj, 6, 4);
        Actor_move_by_heading((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        obj->f0F = obj->f0F + 1;
        obj->f0D = (u8)obj->f0D + 1; /* lbu/addiu/sb: f0D is read unsigned here, a plain ++ takes lb */
        break;
    case 1:
        Actor_anim_tick_b(obj);
        c = obj->f0F + 1;
        obj->f0F = c;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines. */
        if ((s8)c == 0x3C) {
            obj->f0F = 0;
            obj->f0D = (u8)obj->f0D + 1;
            break;
        }
        Actor_move_by_heading((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        break;
    case 2:
        Actor_anim_tick_b(obj);
        c = obj->f0F + 1;
        obj->f0F = c;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines. */
        if ((s8)c == 0x3C) {
            obj->f0F = 0;
            obj->f0D = (u8)obj->f0D + 2;
            break;
        }
        obj->f56 = (obj->f56 - 0x10) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        break;
    case 3:
        Actor_anim_tick_b(obj);
        c = obj->f0F + 1;
        obj->f0F = c;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines. */
        if ((s8)c == 0x78) {
            obj->f0D = (u8)obj->f0D + 1;
            break;
        }
        obj->f56 = (obj->f56 - 0x10) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x166, 0, 0);
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + (rand() & 0x3F) - 0x1F;
            fx->f1E = obj->pos.y + (rand() & 0x1F) - 0xF;
            fx->f20 = obj->pos.z + (rand() & 0x3F) - 0x1F;
        }
        break;
    case 4:
        break;
    }
}

void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

/* St05_start_animation_2_once, entry 4 of St05_kind9_scene_actor_handlers: the first call starts the animation 2 (Actor_anim_select_yaw_pose) and
 * sets f0F to 1, so later calls do nothing until f0F is cleared again. */
void St05_start_animation_2_once(StgRec *obj) {
    if (*(s8 *)&obj->f0F == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
        *(s8 *)&obj->f0F = *(s8 *)&obj->f0F + 1;
    }
}

void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern u32 St05_paprika_record;

/* Holds the scene camera on the kind-9 actor and then on its linked actor. Waits for each cue
 * before restoring the camera and giving the player control again. */
void St05_step_kind9_camera(StgRec *obj) {
    s32 focus[4]; /* Camera_move_start_scene_hold passes the pointer on to a copy of four words; the fourth is stack residue in the original */
    PL_WORK *player = (PL_WORK *)Player_work;

    PS1_RESIDUE(focus[3]);
    switch (obj->state) {
    case 0:
        D_800C4C48[1] = 0xFF; /* PS1-layout: the byte after D_800C4C48 (Scene_mode); written as the scalar the store is scheduled after the call setup */
        *D_800C4C48 = 1;
        player->f00 &= 0xFD;
        focus[0] = obj->f180[0].vx;
        focus[1] = obj->f180[0].vy + 0x10;
        focus[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(focus, 0x100, 0xC00, D_800A396C);
        obj->f0F = 0;
        obj->state = obj->state + 1;
        return;
    case 1:
        if (Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 1);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f0F = 0;
            obj->state = obj->state + 1;
            focus[0] = PS1_P(StgRec, St05_paprika_record)->f180[0].vx;
            focus[1] = PS1_P(StgRec, St05_paprika_record)->f180[0].vy;
            focus[2] = PS1_P(StgRec, St05_paprika_record)->f180[0].vz;
            Camera_move_start_scene_hold(focus, 0x100, 0x400, 0x100);
        }
        return;
    case 3:
        if (Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0xB);
            obj->state = obj->state + 1;
        }
        return;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = obj->state + 1;
            Camera_move_end_scene_restore();
        }
        return;
    case 5:
        if (Camera_is_blending() == 0) {
            player->fBD &= 0xDF;
            player->f00 |= 2;
            obj->f09 = 0;
            PS1_RAM_REF(u8, Scene_mode) = 0;
            *D_800C4C48 = 0;
        }
        return;
    }
}

extern u32 St05_anim_cue_table;
extern u32 St05_anim_cue_table_previous;
/* the animation block at 0x500 of the record (PS1-layout): the flags and their previous value, the two table indices at 0x0A and 0x0C with the values read
 * from them (0x10, previous 0x0E and 0x12) and a random halfword at 0x14; f04 is the step's frame counter (Stg_step_actor_anim_timeline) */
typedef struct {
    u16 flags;
    u16 prev_flags;
    s16 frame;
    u16 f06;
    u16 f08;
    u16 cue_index;
    u16 cue_a;
    u16 prev_cue_a;
    u16 cue_b;
    u16 prev_cue_b;
    u16 f14;
} StgAnimBlk;
PS1_LAYOUT(StgAnimBlk, 0x16);
/* The record as far as the animation-block handlers need it: StgAnimBlk at 0x500. Users: Stg_step_animation_block, Stg_init_animation_block,
 * Stg_step_actor_anim_timeline, Stg_step_animation_state, St05_step_animation_block_cue. */
typedef struct {
    u8 head[0x500];
    StgAnimBlk anim; /* 0x500 */
} St05AnimRec;
PS1_LAYOUT(St05AnimRec, 0x516);


extern u32 St05_animation_block_handlers[];
extern u32 D_80137F80;
extern u32 D_80137F88;

/* Matching: the colour is stored to f15E in each branch (one store of a local after the if: 7 differing lines, the colour in v1 instead of v0). Equivalence
 * test (kept): src/pc/functest/st05_func_8011E92C.c. */
/* ObjCall step for the object set up by Stg_init_animation_block.
 * Snapshots motion, animation and cue state before dispatching the current
 * state handler. D_80137F88..St05_anim_cue_table_previous must be set before dispatch for
 * St05_step_animation_block_cue. Steps or restarts the animation and plays changed cues. */
void Stg_step_animation_block(ObjHdr *header) {
    StgRec *obj = (StgRec *)header;
    StgAnimBlk *animation = &((St05AnimRec *)obj)->anim;
    s32 previous_animation;
    s32 current_animation;
    s16 cue; /* codegen: s16 (s32: 4 differing lines) */

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    if (obj->f09 == 0) {
        if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 1) {
            obj->f15E = 0x3126;
        } else {
            obj->f15E = 0x3547;
        }
    } else {
        obj->f15E = 0x4210;
    }
    animation->prev_flags = animation->flags;
    animation->f14 = rand();
    animation->prev_cue_a = animation->cue_a;
    animation->prev_cue_b = animation->cue_b;
    D_80137F88 = D_80137F80;
    St05_anim_cue_table_previous = St05_anim_cue_table;
    PS1_FN(StgFn, St05_animation_block_handlers[obj->f08])(obj);
    previous_animation = obj->prev_anim_id;
    current_animation = *(u8 *)&obj->anim_id;
    if (previous_animation != current_animation) {
        Actor_anim_select_yaw_pose((u8 *)obj, current_animation, 0);
    } else if (animation->flags & 1) {
        Actor_anim_tick_b(obj);
    } else {
        Actor_anim_select_yaw_pose((u8 *)obj, previous_animation, obj->fA4);
    }
    cue = animation->cue_a;
    if ((s16)animation->prev_cue_a != cue) {
        Model_rows_copy_with_delta(obj->f88, 0x10000F, Math_pack_divmod_scaled((u32)cue, 0x33, 0x37, 5));
    }
    cue = animation->cue_b;
    if ((s16)animation->prev_cue_b != cue) {
        Model_rows_copy_with_delta(obj->f88, 0x120011, Math_pack_divmod_scaled((u32)cue, 0x33, 0x37, 5));
    }
}

void St05_update_animation_block_actor(StgRec *obj);

/* Initializes the actor's movement and animation block, then starts its first
 * state handler. The block's current and previous flags start at 1; its frame
 * counters and values start at zero. The engine initializes and selects motion
 * before the state byte advances and the animation dispatcher runs. */
void Stg_init_animation_block(StgRec *rec) {
    StgAnimBlk *animation = &((St05AnimRec *)rec)->anim;

    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    animation->flags = animation->prev_flags = 1;
    STG_SET_HALF_PAIR(animation->frame, animation->f06, 0, 0);
    STG_SET_HALF_PAIR(animation->f08, animation->cue_index, 0, 0);
    STG_SET_HALF_PAIR(animation->cue_a, animation->prev_cue_a, 0, 0);
    STG_SET_HALF_PAIR(animation->cue_b, animation->prev_cue_b, 0, 0);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08 = rec->f08 + 1;
    St05_update_animation_block_actor(rec);
}

void St05_step_animation_block_cue(StgRec *actor);
extern u32 St05_animation_block_actor_mode_handlers[];

/* St05_update_animation_block_actor, entry 1 of St05_animation_block_handlers (after Stg_init_animation_block): the per-frame step of an
 * animation-block actor. Calls the handler that the table St05_animation_block_actor_mode_handlers holds at the byte f09 with the record, then St05_step_animation_block_cue(rec). */
void St05_update_animation_block_actor(StgRec *obj) {
    PS1_FN(StgFn, St05_animation_block_actor_mode_handlers[obj->f09])(obj);
    St05_step_animation_block_cue(obj);
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_class40_free_EBFC(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern u32 St05_anim_cue_table_cell_a[];
extern u32 St05_anim_cue_table_cell_b[];
extern u32 St05_anim_cue_table_cell_c[];
extern u32 St05_anim_cue_table_cell_d[];

/* Start the mode's animation by selecting its frame table and initial indices.
 * On later ticks advance the block counter and update the frame-step flag
 * and table indices at the mode's cue frames. */
void Stg_step_actor_anim_timeline(StgRec *obj) {
    StgAnimBlk *anim = &((St05AnimRec *)obj)->anim;
    u32 frame_table;

    if (obj->f0B == 0) {
        obj->f0B = 1;
        anim->frame = 0;
        switch (obj->state) { /* reread: caching state changes 4 listing lines (formlint) */
        case 0:
            obj->anim_id = 1;
            anim->flags &= 0xFFFE;
            frame_table = St05_anim_cue_table_cell_d[0];
            anim->cue_b = 0xC;
            anim->cue_a = 7;
            break;
        case 1:
            obj->anim_id = 1;
            anim->flags &= 0xFFFE;
            frame_table = St05_anim_cue_table_cell_a[0];
            anim->cue_b = 3;
            anim->cue_a = 0;
            break;
        case 2:
            obj->anim_id = 1;
            anim->flags &= 0xFFFE;
            frame_table = St05_anim_cue_table_cell_a[0];
            anim->cue_b = 3;
            anim->cue_a = 1;
            break;
        case 3:
            anim->flags |= 1;
            frame_table = St05_anim_cue_table_cell_b[0];
            anim->cue_b = 4;
            anim->cue_a = 4;
            break;
        case 4:
            obj->anim_id = 2;
            frame_table = St05_anim_cue_table_cell_c[0];
            anim->cue_b = 9;
            anim->cue_a = 6;
            break;
        default:
            return;
        }
        St05_anim_cue_table = frame_table;
    } else {
        /* The cue cases reread f04 after the increment. A cached local changes 61 lines (988 -> 1016 B). */
        anim->frame = anim->frame + 1;
        switch (obj->state) {
        case 0:
            switch (anim->frame) {
            case 0xA:
                anim->flags |= 4;
                break;
            case 0xD2:
                anim->cue_b = 0xC;
                anim->flags &= 0xFFFB;
                break;
            }
            break;
        case 1:
            switch (anim->frame) {
            case 0x28:
                anim->flags |= 4;
                break;
            case 0x46:
                anim->cue_b = 3;
                anim->flags &= 0xFFFB;
                break;
            }
            break;
        case 2:
            switch (anim->frame) {
            case 0xF:
            case 0x73:
                anim->flags |= 4;
                break;
            case 0x55:
            case 0xC3:
                anim->cue_b = 3;
                anim->flags &= 0xFFFB;
                break;
            case 0xDD:
                anim->cue_a = 3;
                break;
            case 0xDC:
            case 0xE0:
                anim->cue_a = 2;
                break;
            }
            break;
        case 3:
            switch (anim->frame) {
            case 0x14:
            case 0x64:
                anim->flags |= 4;
                break;
            case 0x50:
            case 0xD2:
                anim->cue_b = 4;
                anim->flags &= 0xFFFB;
                break;
            }
            if (anim->frame == 0xFF) {
                anim->cue_a = 5;
                anim->cue_b = 5;
            }
            break;
        case 4:
            switch (anim->frame) {
            case 0xA:
                anim->cue_b = 7;
                break;
            case 0x23:
                anim->cue_b = 8;
                break;
            case 0x2D:
                anim->flags |= 4;
                break;
            case 0x64:
                anim->cue_b = 9;
                anim->flags &= 0xFFFB;
                break;
            case 0x73:
            case 0xBE:
                anim->flags |= 4;
                break;
            case 0xAA:
            case 0x17E:
                anim->cue_b = 0xC;
                anim->flags &= 0xFFFB;
                break;
            }
            if (anim->frame == 0x6E) {
                obj->anim_id = 3;
                frame_table = St05_anim_cue_table_cell_d[0];
                anim->cue_b = 0xC;
                anim->cue_a = 7;
                St05_anim_cue_table = frame_table;
            }
            break;
        }
    }
}

/* Per-frame animation script of a stage object, by mode (rec->state).
 * f0D set: restart in mode f0E. First frame of a mode: animation number fAC, sequence f0C and the
 * frame table St05_anim_cue_table (one of St05_anim_cue_table_cell_c/B90/B94). Later frames: set or clear flag bits of the
 * block at +0x500 when its frame counter f04 reaches fixed values. Mode meanings are unknown. */
extern u32 St05_anim_cue_table_cell_e[];

/* Run the animation mode selected by the stage actor.
 * On entry, set the animation and frame table. Update the flags at the mode's frame cues. */
void Stg_step_animation_state(StgRec *actor) {
    StgAnimBlk *animation_state = &((St05AnimRec *)actor)->anim;

    if (actor->f0D != 0) {
        u32 mode = actor->f0E;

        actor->f0D = 0;
        actor->f0B = 0;
        actor->state = mode;
    }
    if (actor->f0B == 0) {
        actor->f0B = 1;
        animation_state->frame = 0;
        /* rec->state is read again here; a local copy gives 3 differing lines (formlint) */
        switch (actor->state) {
        case 0:
            actor->anim_id = 4;
            animation_state->flags &= 0xFFFE;
            animation_state->cue_a = 7;
            St05_anim_cue_table = St05_anim_cue_table_cell_d[0];
            animation_state->cue_b = 0xC;
            animation_state->prev_cue_a = 0xFF;
            animation_state->prev_cue_b = 0xFF;
            break;
        case 3:
            actor->anim_id = 5;
            animation_state->cue_a = 8;
            break;
        case 5:
            actor->anim_id = 6;
            actor->f108 = 0x13;
            St05_anim_cue_table = St05_anim_cue_table_cell_e[0];
            animation_state->cue_b = 0xF;
            animation_state->cue_a = 9;
            break;
        case 6:
            actor->anim_id = 7;
            actor->f108 = 4;
            break;
        case 8:
            St05_anim_cue_table = St05_anim_cue_table_cell_d[0];
            animation_state->cue_b = 4;
            animation_state->cue_a = 0xB;
            break;
        case 9:
            animation_state->cue_a = 7;
            St05_anim_cue_table = St05_anim_cue_table_cell_c[0];
            animation_state->flags |= 4;
            break;
        }
    } else {
        /* f04 is read again at each use below; caching it in a local gives 85 differing lines (1448 -> 1484 B) (formlint) */
        animation_state->frame = animation_state->frame + 1;
        switch (actor->state) {
        case 0:
            switch (animation_state->frame) {
            case 0x28:
                animation_state->flags |= 4;
                break;
            case 0x4B:
                animation_state->cue_b = 0xC;
                animation_state->flags &= 0xFFFB;
                break;
            }
            if (animation_state->frame == 0x10) {
                animation_state->flags |= 1;
                actor->f09 = 1;
            }
            break;
        case 1:
            switch (animation_state->frame) {
            case 0xA:
                animation_state->flags |= 4;
                break;
            case 0x50:
                animation_state->cue_b = 0xC;
                animation_state->flags &= 0xFFFB;
                break;
            }
            break;
        case 3:
            switch (animation_state->frame) {
            case 5:
            case 0x32:
            case 0x5A:
                animation_state->flags |= 4;
                break;
            case 0x1E:
            case 0x55:
            case 0x94:
                animation_state->cue_b = 0xC;
                animation_state->flags &= 0xFFFB;
                break;
            }
            break;
        case 5:
            switch (animation_state->frame) {
            case 0xA:
                animation_state->flags |= 4;
                break;
            case 0x32:
            case 0xB4:
                animation_state->cue_a = 0xA;
                break;
            case 0xAA:
                animation_state->cue_b = 0xF;
                animation_state->flags &= 0xFFFB;
                break;
            case 0x36:
            case 0xB8:
                animation_state->cue_a = 9;
                break;
            }
            break;
        case 6:
            switch (animation_state->frame) {
            case 5:
            case 0xAA:
                animation_state->flags |= 4;
                break;
            case 0x87:
            case 0xFF:
                animation_state->cue_b = 0xF;
                animation_state->flags &= 0xFFFB;
                break;
            case 0x28:
            case 0xC8:
                animation_state->cue_a = 0xA;
                break;
            case 0x2C:
            case 0xCC:
                animation_state->cue_a = 9;
                break;
            }
            break;
        case 8:
            switch (animation_state->frame) {
            case 0x1E:
            case 0x46:
            case 0x78:
            case 0xC8:
                animation_state->flags |= 4;
                break;
            case 0x41:
            case 0x73:
            case 0xB9:
            case 0xFF:
                animation_state->cue_b = 0xC;
                animation_state->flags &= 0xFFFB;
                break;
            }
            switch (animation_state->frame) {
            case 0x1E:
                actor->anim_id = 8;
                animation_state->cue_a = 7;
                break;
            case 0x46:
                actor->anim_id = 9;
                break;
            case 0x5A:
            case 0x7D:
                actor->prev_anim_id = 0;
                break;
            case 0xD2:
                actor->anim_id = 0xA;
                break;
            }
            break;
        case 9:
            switch (animation_state->frame) {
            case 1:
                actor->anim_id = 0xB;
                break;
            case 0xBE:
            case 0x113:
                actor->anim_id = 0xC;
                break;
            case 0xF5:
                actor->anim_id = 0xD;
                animation_state->cue_a = 0xC;
                animation_state->cue_b = 0x10;
                animation_state->flags &= 0xFFFB;
                break;
            }
            break;
        }
    }
}

/* Reset the cue index when the table or mask 0x04 changes.
 * While the mask is active, read one cue every three ticks
 * from the current table and wrap the index at 16. */
void St05_step_animation_block_cue(StgRec *actor) {
    StgAnimBlk *animation = &((St05AnimRec *)actor)->anim;
    /* NEEDED (formlint): reread `animation->f00` x2 cached in a new local of the field's own type: 18 differing lines,
     * size 192 -> 180 B. */
    if ((St05_anim_cue_table != St05_anim_cue_table_previous) || ((animation->flags ^ animation->prev_flags) & 4)) {
        animation->cue_index = 0;
    }
    if (animation->flags & 4) {
        /* NEEDED (formlint): cast `(s16)` removed (expression): 22 differing lines, size 192 -> 220 B. */
        if ((s16)animation->cue_index % 3 == 0) {
            /* NEEDED (formlint): cast `(s16)` removed (expression): 23 differing lines, size 192 -> 216 B. */
            animation->cue_b = PS1_P(u16, St05_anim_cue_table)[(s16)animation->cue_index / 3];
        }
        animation->cue_index = (animation->cue_index + 1) & 0xF;
    }
}

void St05_step_halfword_table_pair(StgRec *, StgTabRec *);
typedef void StgFnT(StgRec *, StgTabRec *);
typedef void StgTabFn(StgRec *, void *); /* how the St05_scene_actor_mode_handlers handlers are defined */
/* The block at +0x4E0 the St05_scene_actor_mode_handlers handlers get as their second argument: the StgTabRec that
 * St05_init_halfword_table_pair fills and three counter bytes behind it (offsets from +0x4E0). */
typedef struct {
    StgTabRec tab;  /* 0x00 */
    u8 phase;         /* 0x14: a phase byte: cleared by St05_tab_obj_run_tables_0_and_1 and St05_step_actor_animated_advance, read by the latter */
    u8 ticks;         /* 0x15: a frame count: St05_step_scene_actor_intro, St05_tab_obj_run_tables_0_and_1, St05_step_actor_move_with_sparkles,
                     * St05_step_timed_cue_animation (below 0xAA, the cue animation repeats) */
    u8 step;         /* 0x16: a frame count the cue switches test: St05_step_scene_actor_timed_tables, St05_step_timed_cue_animation */
    u8 pad17;
} St05SceneBlk;
PS1_LAYOUT(St05SceneBlk, 0x18);

extern u32 St05_scene_actor_mode_handlers[];

/* The per-frame step of the scene actor whose mode table is St05_scene_actor_mode_handlers (St05_step_scene_actor_intro, ...,
 * St05_step_scene_actor_exit_animation): copies the position, fix and rotation to their second copies (pos2, fix2, rot2),
 * calls the mode handler St05_scene_actor_mode_handlers[f08] with the record and the block at +0x4E0, then St05_step_halfword_table_pair with the same two. */
void St05_step_scene_actor_frame(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgTabFn, St05_scene_actor_mode_handlers[obj->f08])(obj, obj->f4E0);
    St05_step_halfword_table_pair(obj, (StgTabRec *)obj->f4E0);
}

extern u8 D_800C4C4D;
extern u8 D_800C4C51;
extern s32 D_800C4C58;
extern u8 St05_scene_actor_anim_ids[];
void St05_init_halfword_table_pair(u8 *, s32);
void St05_spawn_eight_effects(StgRec *);
void St05_spawn_eight_effects_above(StgRec *);

/* Initializes the actor and its scene cursor, plays the opening animations and emits their
 * effects. Advances to the next mode when the scene flags allow it. */
void St05_step_scene_actor_intro(StgRec *obj, void *sub_record) {
    St05SceneBlk *sub = (St05SceneBlk *)sub_record;
    /* NEEDED (formlint): local `height`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `height`: u16 -> s32: 1 differing line. */
    u16 height; /* matching: an unsigned halfword copy of the height (s32 changes one listing line) */

    switch (obj->f09) {
    case 0:
        if (obj->state == 0) {
            obj->f00 |= 2;
            Table_lookup_entry_stage((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
            obj->scale_xy = 0x02000200;
            STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
            obj->f15E = 0x4210;
            obj->f78 = 0;
            height = obj->pos.y + Record_height_probe((u8 *)obj);
            obj->pos.y = height;
            obj->f20 = (u32)height << 0x10;
            sub->ticks = 0;
            St05_init_halfword_table_pair((u8 *)sub, 0);
            Actor_anim_select_yaw_pose((u8 *)obj, (s32)St05_scene_actor_anim_ids[obj->f08], 0);
            St05_spawn_eight_effects(obj);
            obj->state = obj->state + 1;
        } else {
            if (!(obj->fA4 & 1)) {
                St05_spawn_eight_effects(obj);
            }
            Actor_anim_tick_b(obj);
        }
        break;
    case 1:
        if (obj->state == 0) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0x19, 0);
            St05_spawn_eight_effects(obj);
            obj->state = obj->state + 1;
        } else { /* same body as case 0's else arm, kept apart: cc1 merges the tails */
            if (!(obj->fA4 & 1)) {
                St05_spawn_eight_effects(obj);
            }
            Actor_anim_tick_b(obj);
        }
        break;
    case 2:
        if (sub->ticks & 1) {
            St05_spawn_eight_effects(obj);
        }
        sub->ticks = sub->ticks + 1;
        Actor_anim_select_yaw_pose((u8 *)obj, 0x1A, 0);
        break;
    case 3:
        if (obj->state == 0) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0x1A, 0);
            obj->state = obj->state + 1;
        } else {
            if (obj->fA4 == 9) {
                St05_spawn_eight_effects_above(obj);
            }
            Actor_anim_tick_b(obj);
            if ((D_800C4C4D == 4) && (D_800C4C51 == 0)) {
                if (D_800C4C58 == 1) {
                    obj->f09 = 0;
                    obj->state = 0;
                    obj->f08 = obj->f08 + 1;
                }
            }
        }
        break;
    }
    Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
}

void St05_spawn_effect_at_fixed_y(StgRec *);

/* A handler of the table St05_scene_actor_mode_handlers with the block at +0x4E0 as the second argument. When f09 is 0 it clears the block's bytes +0x15 and
 * +0x14, calls St05_init_halfword_table_pair(sub, 0) and St05_spawn_eight_effects_above(rec), starts the animation St05_scene_actor_anim_ids[f08] and adds 1 to f09; otherwise it calls
 * Actor_anim_tick_b. Then, when the byte +9 of D_800C4C48 is 0 and its word +0x10 is 0xE, 0x18 or 0x28, calls St05_init_halfword_table_pair(sub, 1) and
 * St05_spawn_effect_at_fixed_y(rec). Ends with Shadow_queue_actor(rec, 0x30, 0x200, 0). */
void St05_tab_obj_run_tables_0_and_1(StgRec *obj, void *sub_record) {
    u8 *scene = D_800C4C48;

    if (obj->f09 == 0) {
        ((St05SceneBlk *)sub_record)->ticks = 0;
        ((St05SceneBlk *)sub_record)->phase = 0;
        St05_init_halfword_table_pair(sub_record, 0);
        St05_spawn_eight_effects_above(obj);
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)St05_scene_actor_anim_ids[obj->f08], 0);
        obj->f09 = obj->f09 + 1;
    } else {
        Actor_anim_tick_b(obj);
    }
    if ((scene[9] == 0) && ((*(s32 *)&scene[0x10] == 0xE) || (*(s32 *)&scene[0x10] == 0x18) || (*(s32 *)&scene[0x10] == 0x28))) {
        St05_init_halfword_table_pair(sub_record, 1);
        St05_spawn_effect_at_fixed_y(obj);
    }
    Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
}

/* A handler of the table St05_scene_actor_mode_handlers. When f09 is 0 it calls St05_init_halfword_table_pair(sub, 5), starts the animation St05_scene_actor_anim_ids[f08], clears the
 * block's byte +0x16 and adds 1 to f09. Otherwise it switches on that byte: 0x14, 0x50 and 0x5 call St05_init_halfword_table_pair(sub, 2); 0x87, 0x46
 * and 0xA call St05_init_halfword_table_pair(sub, 5); then it calls Actor_anim_tick_b and adds 1 to the byte. Ends with Shadow_queue_actor(rec, 0x30, 0x200, 0). */
void St05_step_scene_actor_timed_tables(StgRec *obj, void *sub_record) {
    if (obj->f09 == 0) {
        St05_init_halfword_table_pair(sub_record, 5);
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)St05_scene_actor_anim_ids[obj->f08], 0);
        ((St05SceneBlk *)sub_record)->step = 0;
        obj->f09 = obj->f09 + 1;
    } else {
        switch (((St05SceneBlk *)sub_record)->step) {
        case 0x14:
        case 0x50:
        case 0x5:
            St05_init_halfword_table_pair(sub_record, 2);
            break;
        case 0x87:
        case 0x46:
        case 0xA:
            St05_init_halfword_table_pair(sub_record, 5);
            break;
        }
        Actor_anim_tick_b(obj);
        ((St05SceneBlk *)sub_record)->step = ((St05SceneBlk *)sub_record)->step + 1;
    }
    Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
}

/* A handler of the table St05_scene_actor_mode_handlers. When the byte D_800C4C4F is 3, adds 1 to f09 and to that byte. When f09 is 0 it calls
 * St05_init_halfword_table_pair(sub, 3) and starts the animation St05_scene_actor_anim_ids[f08]; otherwise, when fA7 is -1, it clears f09, adds 0x80 to f56 and adds 1 to
 * f08, then calls Actor_anim_tick_b. Ends with Shadow_queue_actor(rec, 0x30, 0x200, 0). */
void St05_step_scene_actor_turn_after_animation(StgRec *obj, void *sub_record) {
    if (D_800C4C4F == 3) {
        /* NEEDED (formlint): reread `obj->f09` x2 cached in a new local of the field's own type: 16 differing
         * lines, size 228 -> 216 B. */
        obj->f09 = obj->f09 + 1;
        D_800C4C4F += 1;
    }
    if (obj->f09 == 0) {
        St05_init_halfword_table_pair(sub_record, 3);
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)St05_scene_actor_anim_ids[obj->f08], 0);
    } else {
        if (obj->fA7 == -1) {
            obj->f09 = 0;
            obj->f56 += 0x80;
            obj->f08++;
        }
        Actor_anim_tick_b(obj);
    }
    Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
}

/* Starts the animation and moves forward along z. The first end
 * marker latches the phase. The second advances the actor state. */
void St05_step_actor_animated_advance(StgRec *actor, void *sub_record) {
    /* NEEDED (formlint): local `phase`: u8 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `phase`: u8 -> s32: 1 differing line. */
    u8 phase;

    if (actor->f09 == 0) {
        actor->f56 = 0x800;
        Actor_anim_select_yaw_pose((u8 *)actor, (s32)St05_scene_actor_anim_ids[actor->f08], 0);
        ((St05SceneBlk *)sub_record)->phase = 0;
        actor->f09 += 1;
    } else {
        if (actor->fA7 & 0x80) {
            phase = ((St05SceneBlk *)sub_record)->phase;
            if (phase != 0) {
                actor->f09 = 0;
                actor->f08 += 1;
            } else {
                ((St05SceneBlk *)sub_record)->phase = phase + 1;
                goto advance;
            }
        } else {
advance:
            actor->f24 += 0x43E1D;
            ((StgMove *)actor)->pos.z += 4;
        }
        Actor_anim_tick_b(actor);
    }
    if (actor->fA6 != 0) {
        Sound_queue_command(0x111, 0, 0);
    }
    Shadow_queue_actor((u8 *)actor, 0x30, 0x200, 0);
}

/* A handler of the table St05_scene_actor_mode_handlers. When f09 is 0 it starts the animation St05_scene_actor_anim_ids[f08], clears the block's byte +0x15 and adds 1 to
 * f09. Otherwise, when fA7 is -1 it clears f09 and adds 1 to f08; else, while the byte +0x15 is below 0x28, it moves the position by
 * (+3, -4, f1C += 0x30000, f20 -= 0x40000) on an even count and (+3, -3, f20 -= 0x68000) on an odd one, then adds 1 to the byte. Then
 * Actor_anim_tick_b. Shadow_queue_actor(rec, 0x30, 0x200, 0) is called only while the byte is below 8. */
void St05_step_actor_move_with_sparkles(StgRec *obj, void *sub_record) {
    St05SceneBlk *ex = (St05SceneBlk *)sub_record;
    u32 t;

    if (obj->f09 == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)St05_scene_actor_anim_ids[obj->f08], 0);
        ex->ticks = 0;
        obj->f09 = obj->f09 + 1;
    } else {
        if (obj->fA7 == -1) {
            obj->f09 = 0;
            obj->f08 = obj->f08 + 1;
        } else {
            t = ex->ticks;
            if (t < 0x28) {
                if (!(t & 1)) {
                    obj->f20 += 0xFFFC0000;
                    obj->pos.y -= 4;
                } else {
                    obj->f20 += 0xFFF98000;
                    obj->pos.y -= 3;
                }
                obj->f1C += 0x30000;
                obj->pos.x += 3;
            }
            ex->ticks = ex->ticks + 1;
        }
        Actor_anim_tick_b(obj);
    }
    if (ex->ticks < 8) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
}

/* A handler of the table St05_scene_actor_mode_handlers. When f09 is 0 it adds 0x200 to f56, calls St05_init_halfword_table_pair(sub, 6), starts the animation
 * St05_scene_actor_anim_ids[f08], clears the block's bytes +0x15 and +0x16, adds 1 to f09 and returns. Otherwise, when fA7 is -1 it clears f09 and adds
 * 1 to f08; it switches on the byte +0x16 (0x41, 0xAA and 0 call St05_init_halfword_table_pair(sub, 4); 0xFF, 0xA5 and 0x3C call St05_init_halfword_table_pair(sub, 6))
 * and adds 1 to it. When the byte +0x15 is below 0xAA and fA4 is 0xE it restarts the animation St05_scene_actor_anim_ids[f08] from frame 0xE, adds 1
 * to the byte +0x15 and returns; else it calls Actor_anim_tick_b. */
void St05_step_timed_cue_animation(StgRec *obj, void *sub_record) {
    s32 table_index;
    s32 timer;

    if (obj->f09 == 0) {
        *(u16 *)&obj->f56 += 0x200;
        St05_init_halfword_table_pair(sub_record, 6);
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)St05_scene_actor_anim_ids[obj->f08], 0);
        ((St05SceneBlk *)sub_record)->ticks = 0;
        ((St05SceneBlk *)sub_record)->step = 0;
        obj->f09 = obj->f09 + 1;
        return;
    }
    if (obj->fA7 == -1) {
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
    timer = ((St05SceneBlk *)sub_record)->step;
    switch (timer) {
    case 0x41:
    case 0xAA:
    case 0x0:
        table_index = 4;
        St05_init_halfword_table_pair(sub_record, table_index);
        break;
    case 0xFF:
    case 0xA5:
    case 0x3C:
        table_index = 6;
        St05_init_halfword_table_pair(sub_record, table_index);
        break;
    }
    ((St05SceneBlk *)sub_record)->step += 1;
    if ((((St05SceneBlk *)sub_record)->ticks < 0xAA) && (obj->fA4 == 0xE)) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)St05_scene_actor_anim_ids[obj->f08], 0xE);
        ((St05SceneBlk *)sub_record)->ticks += 1;
        return;
    }
    Actor_anim_tick_b(obj);
}

/* Entry 7 of St05_scene_actor_mode_handlers (the scene actor's modes): selects the final cue tables, plays the slot's last animation and, at its
 * end (fA7 = -1), gives the actor back to the pool. When f09 is 0 it calls St05_init_halfword_table_pair(sub, 3), starts the animation St05_scene_actor_anim_ids[f08], adds 1 to f09
 * and returns. Otherwise it calls Pool_defer_class40_free(rec) when fA7 is -1, then Actor_anim_tick_b. */
void St05_step_scene_actor_exit_animation(StgRec *obj, void *sub_record) {
    if (obj->f09 == 0) {
        St05_init_halfword_table_pair(sub_record, 3);
        Actor_anim_select_yaw_pose((u8 *)obj, St05_scene_actor_anim_ids[obj->f08], 0);
        obj->f09 = obj->f09 + 1;
        return;
    }
    if (obj->fA7 == -1) {
        Pool_defer_class40_free((u8 *)obj);
    }
    Actor_anim_tick_b(obj);
}

extern u32 St05_halfword_table_pair_first[];
extern u32 St05_halfword_table_pair_second[];

/* Clears the six halfwords at +0 to +0xA of the block and sets its words +0xC and +0x10 from St05_halfword_table_pair_first[arg1] and St05_halfword_table_pair_second[arg1]. */
void St05_init_halfword_table_pair(u8 *block, s32 table_index) {
    StgTabRec *tab = (StgTabRec *)block;

    tab->f04 = 0;
    tab->f02 = 0;
    tab->f00 = 0;
    tab->f0A = 0;
    tab->f08 = 0;
    tab->f06 = 0;
    tab->f0C = St05_halfword_table_pair_first[table_index];
    tab->f10 = St05_halfword_table_pair_second[table_index];
}

/* Steps two halfword tables of the block (StgTabRec). For the first, f00 is saved to f02 and the index f04 advances along the halfwords
 * at the address f0C: unless the next entry is 0x3FFF it adds 1, or clears the index when that entry is 0x7FFF; f00 is then the entry at
 * the index. When it changed, Model_rows_copy_with_delta(f88, 0x10000F, Math_pack_divmod_scaled(value, 0x33, 0x37, 5)) is called. The second table does the
 * same with f06, f08, f0A and the address f10, and the call uses 0x120011. */
void St05_step_halfword_table_pair(StgRec *obj, StgTabRec *table_record) {
    StgTabRec *t = table_record;
    u32 val;

    t->f02 = t->f00;
    /* NEEDED (formlint): reread `t->f0C` x3 cached in a new local of the field's own type: 13 differing lines. */
    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    /* NEEDED (formlint): cast `(s16)` removed (expression): 13 differing lines, size 328 -> 332 B. */
    if ((s16)val != t->f02) {
        /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines. */
        Model_rows_copy_with_delta(obj->f88, 0x10000F, Math_pack_divmod_scaled((s16)val, 0x33, 0x37, 5));
    }

    t->f08 = t->f06;
    /* NEEDED (formlint): reread `t->f10` x3 cached in a new local of the field's own type: 10 differing lines. */
    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    /* NEEDED (formlint): cast `(s16)` removed (expression): 12 differing lines, size 328 -> 332 B. */
    if ((s16)val != t->f08) {
        /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines. */
        Model_rows_copy_with_delta(obj->f88, 0x120011, Math_pack_divmod_scaled((s16)val, 0x33, 0x37, 5));
    }
}

extern u8 St05_burst_offsets_x[];
extern u8 St05_burst_offsets_z[];

/* A burst of eight effects around the scene actor, from St05_step_scene_actor_intro (cases 0 and 1); a failed allocation
 * skips that one. Eight times, takes an effect record from Pool_take_small_effect and, when there is one, sets f00 to 1, f02 to 0xB, f03 to 1, clears f0C and f0D,
 * puts the halfwords +0x1C, +0x1E and +0x20 at the caller's pos.x + (s8)St05_burst_offsets_x[i], pos.y + (rand() & 0x3F) - 0x20 and
 * pos.z + (s8)St05_burst_offsets_z[i], and sets f09 to rand() & 0xF. */
void St05_spawn_eight_effects(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0xB;
            fx->f03 = 1;
            fx->f0C = 0;
            fx->f0D = 0;
            /* NEEDED (formlint): cast `(s8)` removed (expression): 8 differing lines, size 224 -> 220 B. */
            *(s16 *)&fx->f1C = *(u16 *)&obj->pos.x + (s8)St05_burst_offsets_x[i]; /* PS1-layout */
            ((s16 *)&fx->f1C)[1] = (*(u16 *)&obj->pos.y + (rand() & 0x3F)) - 0x20; /* PS1-layout */
            /* NEEDED (formlint): cast `(s8)` removed (expression): 6 differing lines, size 224 -> 220 B. */
            *(s16 *)&fx->f20 = *(u16 *)&obj->pos.z + (s8)St05_burst_offsets_z[i]; /* PS1-layout */
            fx->f09 = rand() & 0xF;
        }
        i += 1;
    } while (i < 8);
}

extern u8 St05_burst_above_offsets_x[];
extern u8 St05_burst_above_offsets_y[];
extern u8 St05_burst_above_offsets_z[];

/* St05_spawn_eight_effects higher up (y - 0x78; negative Y is up), from St05_tab_obj_run_tables_0_and_1's first frame and the intro's case 3.
 * Like St05_spawn_eight_effects: eight effect records, each placed at the caller's pos.x + (s8)St05_burst_above_offsets_x[i], pos.y + (s8)St05_burst_above_offsets_y[i] - 0x78 and
 * pos.z + (s8)St05_burst_above_offsets_z[i], with f09 set to rand() & 0xF. */
void St05_spawn_eight_effects_above(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0xB;
            fx->f03 = 1;
            fx->f0C = 0;
            fx->f0D = 0;
            /* NEEDED (formlint): cast `(s8)` removed (expression): 10 differing lines, size 236 -> 232 B. */
            *(s16 *)&fx->f1C = *(u16 *)&obj->pos.x + (s8)St05_burst_above_offsets_x[i]; /* PS1-layout */
            /* NEEDED (formlint): cast `(s8)` removed (expression): 9 differing lines, size 236 -> 232 B. */
            ((s16 *)&fx->f1C)[1] = (*(u16 *)&obj->pos.y + (s8)St05_burst_above_offsets_y[i]) - 0x78; /* PS1-layout */
            /* NEEDED (formlint): cast `(s8)` removed (expression): 6 differing lines, size 236 -> 232 B. */
            *(s16 *)&fx->f20 = *(u16 *)&obj->pos.z + (s8)St05_burst_above_offsets_z[i]; /* PS1-layout */
            fx->f09 = rand() & 0xF;
        }
        i += 1;
    } while (i < 8);
}

/* One effect at a fixed height (y = -0x84) beside the actor, from St05_tab_obj_run_tables_0_and_1 for scene words 0xE, 0x18 and 0x28.
 * Takes one effect record from Pool_take_small_effect and, when there is one, sets f00 to 1, f02 to 0xB, f03 to 0, clears f0C and f0D, puts the
 * halfwords +0x1C, +0x1E and +0x20 at pos.x + (rand() & 1) - 8, -0x84 and pos.z + (rand() & 1) - 0xF, and clears f09. */
void St05_spawn_effect_at_fixed_y(StgRec *obj) {
    StgRec *fx;
    s32 dx;
    s32 dz;

    fx = (StgRec *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->f00 = 1;
        fx->f02 = 0xB;
        fx->f03 = 0;
        fx->f0C = 0;
        fx->f0D = 0;
        dx = (rand() & 1) - 8;
        *(s16 *)&fx->f1C = *(u16 *)&obj->pos.x + dx; /* PS1-layout */
        ((s16 *)&fx->f1C)[1] = -0x84; /* PS1-layout */
        dz = (rand() & 1) - 0xF;
        *(s16 *)&fx->f20 = *(u16 *)&obj->pos.z + dz; /* PS1-layout */
        fx->f09 = 0; /* store order (this byte after the +0x20 halfword) kept for the match */
    }
}

extern u32 St05_sprite_drop_states[];
/* Copies pos, fix and rot to pos2, fix2 and rot2, then runs the handler that the table St05_sprite_drop_states holds at f08 with the record.
 * The same function as st0c's Stg_sprite_drop_run (identical asm: tools/families.py): copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its table. */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St05_sprite_drop_states[obj->f08])(obj);
}


/* Two tables of six (byte, byte) pairs back to back; the second byte of each pair has its own symbol (element 1 of the table before it, indices stay >= 1 byte in). */
extern u8 St05_sprite_drop_flag8_clear_frame_bytes_96[12];
extern u8 St05_sprite_drop_flag8_clear_frame_bytes_97[11];
extern u8 St05_sprite_drop_flag8_set_frame_bytes_96[12];
extern u8 St05_sprite_drop_flag8_set_frame_bytes_97[11];
/* A sprite-drawing record past StgRec's words f88/f8C (the sprite packet's header and colour): the packet's position and texture bytes,
 * its size and scroll halfwords, and the sprite drop's hit word Nearobj_append_single fills. Readers: Stg_sprite_drop_init and Stg_sprite_drop_step
 * (each field); draw and size also Stg_throwable_run, Stg_throwable_launch, Stg_throwable_break and Stg_throwable_draw_still. */

typedef struct {
    u8 head[0x90];
    StgPosUV draw;  /* 0x90: x, y, z copied from pos; u, v the texture bytes (0x40/0x80 or the frame tables) */
    u16 size;       /* 0x98: 0x20 or 0x10, also Nearobj_append_single's second argument */
    u16 scroll;     /* 0x9A: cleared at set-up, then (+8) & 0x3F each step when f0F bit 0 is clear */
    u8 pad9C[0x20];
    u32 hit;        /* 0xBC: the area word Nearobj_append_single fills; mask 0x02000000 ends the drop */
} St05SpriteRec;
PS1_LAYOUT(St05SpriteRec, 0xC0);


/* Sets up the effect record that Stg_sprite_drop_run steps from its table St05_sprite_drop_states (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St05_sprite_drop_flag8_clear_frame_bytes_96 (flag 8 clear) / St05_sprite_drop_flag8_set_frame_bytes_96 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * Slot 0 of the sprite drop's state table (by f08) St05_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *obj) {
    u32 flags;

    obj->f00 |= 0x22;
    ((St05SpriteRec *)obj)->scroll = 0;
    /* `obj->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    /* NEEDED (formlint): reread `obj->f0F` x5 cached in a new local of the field's own type: 33 differing lines,
     * size 452 -> 436 B. */
    flags = obj->f0F;
    if (!(flags & 1)) {
        ((St05SpriteRec *)obj)->draw.u = 0x40;
        ((St05SpriteRec *)obj)->draw.v = 0x80;
        if (!(obj->f0F & 0x10)) {
            obj->f8C = 0x2C808080;
        } else {
            obj->f8C = 0x2C6060C0;
        }
        obj->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((St05SpriteRec *)obj)->draw.u = St05_sprite_drop_flag8_clear_frame_bytes_96[0];
            ((St05SpriteRec *)obj)->draw.v = St05_sprite_drop_flag8_clear_frame_bytes_97[0];
        } else {
            ((St05SpriteRec *)obj)->draw.u = St05_sprite_drop_flag8_set_frame_bytes_96[0];
            ((St05SpriteRec *)obj)->draw.v = St05_sprite_drop_flag8_set_frame_bytes_97[0];
        }
        obj->f8C = 0x2C808080;
        obj->f88 = 0x3D48000E;
    }
    ((St05SpriteRec *)obj)->draw.x = obj->pos.x;
    ((St05SpriteRec *)obj)->draw.y = obj->pos.y;
    ((St05SpriteRec *)obj)->draw.z = obj->pos.z;
    if (!(obj->f0F & 2)) {
        ((St05SpriteRec *)obj)->size = 0x20;
        if (!(obj->f0F & 0x10)) {
            obj->f0E = 4;
        } else {
            obj->f0E = 0x20;
        }
    } else {
        ((St05SpriteRec *)obj)->size = 0x10;
        obj->f0E = 8;
    }
    if (!(obj->f0F & 0x20)) {
        obj->f0B = 0xF0;
    } else {
        obj->f0B = 0x4B;
    }
    obj->f10 = 0;
    obj->f78 = 0;
    ((St05SpriteRec *)obj)->hit = 0;
    Nearobj_append_single((u8 *)&obj->pos, ((St05SpriteRec *)obj)->size, 0, 0xA000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */,
                  *(s8 *)&obj->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)obj) != 0) {
        obj->f08 = 2;
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

/* The step of the effect that Stg_sprite_drop_init sets up. f0B is counted down. With the mask 1 of f0F clear, the halfword +0x9A moves up by 8
 * (masked with 0x3F); with it set, the texture bytes +0x96 and +0x97 come from St05_sprite_drop_flag8_clear_frame_bytes_96/CC5 (or St05_sprite_drop_flag8_set_frame_bytes_96/CD1 when the mask 8 of f0F
 * is set) at ((0xF0 - f0B) % 6) * 2, f8C is 0x2C808080 and Shadow_queue_at_ground(&pos, 0x30, 0x200, 0) is called. While f0B is not 0 and
 * pos.y is below 0, f44, f46 and f48 gain f4C, f4E and f50, f1C, f20 and f24 gain those shifted left by 8, Math_round_fixed_to_s16 is called
 * on them and pos, and pos is copied to +0x90..+0x94; otherwise f00 is cleared and Pool_defer_class60_free is called. When the mask 0x02000000
 * of the word +0xBC is set, that word is cleared, f08 moves up by 1 and it returns. Else Nearobj_append_single registers the area again,
 * +0xBC is cleared, and when Contact_probe_actor returns nonzero f08 moves up; when the mask 4 of f0F is clear it calls
 * Stage_idx_damage_hit_mask(result, 0x28).
 * Slot 1 of the sprite drop's state table (by f08) St05_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *rec) {
    u32 flags;
    /* Widening `t`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `t`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 t;
    s32 rem;
    s32 r;

    flags = rec->f0F;
    t = rec->f0B - 1; /* narrow copy of the stored byte: the % 6 below reads it from the register, not from memory */
    rec->f0B = t;
    if (!(flags & 1)) {
        ((St05SpriteRec *)rec)->scroll = (((St05SpriteRec *)rec)->scroll + 8) & 0x3F;
    } else {
        rem = (0xF0 - t) % 6;
        if (!(flags & 8)) {
            ((St05SpriteRec *)rec)->draw.u = St05_sprite_drop_flag8_clear_frame_bytes_96[rem * 2];
            ((St05SpriteRec *)rec)->draw.v = St05_sprite_drop_flag8_clear_frame_bytes_97[rem * 2];
        } else {
            ((St05SpriteRec *)rec)->draw.u = St05_sprite_drop_flag8_set_frame_bytes_96[rem * 2];
            ((St05SpriteRec *)rec)->draw.v = St05_sprite_drop_flag8_set_frame_bytes_97[rem * 2];
        }
        rec->f8C = 0x2C808080;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);
    }
    if ((rec->f0B != 0) && (rec->pos.y < 0)) {
        /* Caching rec->vel_x: formlint 17 differing lines. */
        rec->vel_x = rec->vel_x + rec->accel_x;
        /* Caching rec->vel_y: formlint 16 differing lines. */
        rec->vel_y = rec->vel_y + rec->accel_y;
        /* Caching rec->vel_z: formlint 21 differing lines. */
        rec->vel_z = rec->vel_z + rec->f50;
        rec->f1C = rec->f1C + (s32)((u32)(s32)rec->vel_x << 8);
        rec->f20 = rec->f20 + ((u32)(s32)rec->vel_y << 8);
        rec->f24 = rec->f24 + ((u32)(s32)rec->vel_z << 8);
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        ((St05SpriteRec *)rec)->draw.x = rec->pos.x;
        ((St05SpriteRec *)rec)->draw.y = rec->pos.y;
        ((St05SpriteRec *)rec)->draw.z = rec->pos.z;
    } else {
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
    if (((St05SpriteRec *)rec)->hit & 0x02000000) {
        ((St05SpriteRec *)rec)->hit = 0;
        rec->f08 = rec->f08 + 1;
        return;
    }
    Nearobj_append_single((u8 *)&rec->pos, ((St05SpriteRec *)rec)->size, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */,
                  *(s8 *)&rec->f0E | 0x08000000, 0, 0x80);
    ((St05SpriteRec *)rec)->hit = 0;
    r = Contact_probe_actor((u8 *)rec);
    if (r != 0) {
        rec->f08 = rec->f08 + 1;
    }
    if (!(rec->f0F & 4)) {
        Stage_idx_damage_hit_mask(r, 0x28);
    }
}

void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx);

/* The end of a stage object: takes an effect record from the pool of Pool_take_small_effect and, when there is one, fills it from the object's position (Stg_sprite_drop_set_end_fx_kind7, kind 7, when
 * bit 0 of the flag byte f0F is set, else Stg_sprite_drop_set_end_fx_kind3, kind 3); then clears the object's f00 and frees it with Pool_defer_class60_free.
 * Slot 2 of the sprite drop's state table (by f08) St05_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != 0) {
        if (obj->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(obj, fx);
        } else {
            Stg_sprite_drop_set_end_fx_kind3(obj, fx);
        }
    }
    obj->f00 = 0;
    Pool_defer_class60_free((u8 *)obj);
}

/* Fills the effect record fx (kind 7, f2 0x80, f3 0x42) and copies the position of obj into its f38. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx) {
    fx->flag = 7;
    fx->kind = 0x80;
    fx->f3 = 0x42;
    fx->pos = obj->pos;
}

/* Fills the effect record fx (kind 3, f2 0x83, f3 0) with the halfwords f1C = pos.x of obj, f1E = -1 and f20 = pos.z of obj. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx) {
    fx->flag = 3;
    fx->kind = 0x83;
    fx->f3 = 0;
    fx->f1C = obj->pos.x;
    fx->f1E = -1;
    fx->f20 = obj->pos.z;
}

extern u32 St05_track_actor_handlers[];

/* Dispatch by f08 through St05_track_actor_handlers.
 * The handlers initialize the track actor, advance it along its route and defer release. */
void Stg_dispatch_track_actor_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_track_actor_handlers[obj->f08])(obj);
}

#define ST06_ENT(r) PS1_P(u8, (r)->f0D * 8 + (r)->fD0) /* PS1-layout: 8-byte table entries */
extern u32 St05_track_cell_tables[];
extern u32 St05_track_entry_tables[];
extern u32 St05_track_cell_sequences[];
void Stg_track_actor_tilt_to_ground(StgRec *, s32);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* A record that draws its model with a matrix of its own: the rotation matrix at 0x8C (RotMatrix / RotMatrixYXZ of rot, then ScaleMatrix)
 * and a copy of the position at 0xAC. Readers: Stg_track_actor_init, Stg_track_actor_step, the eighth-scale actor and the route actor. */
typedef struct {
    u8 head[0x8C];
    MATRIX mtx;     /* 0x8C */
    StgPos pos_copy; /* 0xAC: the position as of the last step */
} St05ModelRec;
PS1_LAYOUT(St05ModelRec, 0xB4);
/* The track actor's record: St05ModelRec and the step of its cell sequence. Readers of cell_step: Stg_track_actor_init and Stg_cell_select_next. */
typedef struct {
    St05ModelRec m;
    u8 padB4[0x32];
    s16 cell_step;  /* 0xE6: the index into the cell sequence at fD4 (type 6 entries), modulo its length */
} St05TrackRec;
PS1_LAYOUT(St05TrackRec, 0xE8);


/* Slot 0 of the track actor's f08 table: takes its track tables (fCC, fD0, fD4) by f0C, places itself from its entry bytes (x, z,
 * heading quarter, fDC, f03), clears the motion, sets pos.y to the ground height and tilts to it (Stg_track_actor_tilt_to_ground),
 * builds its 0x200-scaled rotation matrix at +0x8C, then f09 = 0 and the next f08 state (Stg_track_actor_step). */
void Stg_track_actor_init(StgRec *rec) {
    VECTOR scale;
    MATRIX *matrix;
    u32 quarter;

    /* f0C is reread for each table: caching it in a local changes 17 lines and shrinks the function from 656 to 644 bytes */
    /* NEEDED (formlint): reread `rec->f0C` x3 cached in a new local of the field's own type: 17 differing lines,
     * size 656 -> 644 B. */
    rec->fCC = St05_track_cell_tables[rec->f0C];
    rec->fD0 = St05_track_entry_tables[rec->f0C];
    rec->fD4 = St05_track_cell_sequences[rec->f0C];
    rec->f00 |= 2;
    ((StgMove *)rec)->pos.x = (s32)((u32)(ST06_ENT(rec)[0] - 0x40) << 9);
    ((StgMove *)rec)->pos.y = 0;
    ((StgMove *)rec)->pos.z = (s32)((u32)(ST06_ENT(rec)[1] - 0x40) << 9);
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    rec->rot_x = 0; /* store order kept for the match: here, after fix.y, the halfword store lands where the asm has it */
    ((StgMove *)rec)->fix.x = (s32)((u32)((StgMove *)rec)->pos.x << 16);
    ((StgMove *)rec)->fix.z = (s32)((u32)((StgMove *)rec)->pos.z << 16);
    rec->f56 = (ST06_ENT(rec)[3] & 0x30) << 6;
    rec->rot_z = 0;
    quarter = (u32)(ST06_ENT(rec)[3] & 0x30) >> 4;
    rec->fD9 = quarter;
    rec->fD8 = quarter;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    *(Bytes8 *)&((StgMove *)rec)->pos2 = *(Bytes8 *)&((StgMove *)rec)->pos; /* copied as Bytes8 (lwl/lwr): the matching form */
    *(Bytes8 *)&((StgMove *)rec)->rot2 = *(Bytes8 *)&((StgMove *)rec)->rot;
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    ((StgMove *)rec)->ang.z = 0;
    ((StgMove *)rec)->ang.w = 0;
    rec->fDC = ST06_ENT(rec)[2] << 4;
    rec->fDB = 0;
    rec->f78 = 0;
    ((StgMove *)rec)->pos.y = Map_ground_height((s16 *)&((StgMove *)rec)->pos);
    Stg_track_actor_tilt_to_ground(rec, 0x100);
    matrix = &((St05TrackRec *)rec)->m.mtx;
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    *(Bytes8 *)&((St05TrackRec *)rec)->m.pos_copy = *(Bytes8 *)&((StgMove *)rec)->pos;
    RotMatrix((SVECTOR *)&((StgMove *)rec)->rot, matrix);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(matrix, &scale);
    rec->f03 = ST06_ENT(rec)[4];
    rec->fB4 = 0x808080;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    *(u16 *)((u8 *)rec + 0xE8) = 0; /* PS1-layout */
    ((St05TrackRec *)rec)->cell_step = 0;
    rec->f09 = 0;

    rec->f08++;
}

extern u32 St05_track_actor_mode_handlers[];

/* Slot 1 of the track actor's f08 table, every frame: saves the motion block, runs the f09 step (select the next cell, move along it,
 * turn at its corner), sets pos.y from the ground and tilts to it (Stg_track_actor_tilt_to_ground), copies the position to +0xAC,
 * rebuilds the rotation matrix at +0x8C and queues the hit test (Hit_queue_test). */
void Stg_track_actor_step(StgRec *rec) {
    u8 *bytes = (u8 *)rec;
    StgMove *motion = (StgMove *)bytes;
    VECTOR scale;
    MATRIX *mtx;

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    rec->rot_z = 0;
    rec->rot_x = 0;
    PS1_FN(StgFn, St05_track_actor_mode_handlers[rec->f09])(rec);
    rec->pos.y = Map_ground_height((s16 *)&rec->pos);
    Stg_track_actor_tilt_to_ground(rec, 0x100);
    mtx = &((St05TrackRec *)bytes)->m.mtx;
    rec->f20 = (u32)rec->pos.y << 0x10;
    ((St05TrackRec *)bytes)->m.pos_copy = rec->pos;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)bytes)->rot, mtx);

    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    Hit_queue_test((u8 *)rec, 1, -1, 0x01000008);
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_10C_free_0E74(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Slot 3 of the track actor table St05_track_actor_handlers returns without updating the record. */
void Stg_idle_track_actor_3(StgRec *obj) {}

void Stg_cell_select_next(StgRec *);

/* Track actor step 0: takes the next cell of its track (Stg_cell_select_next) and goes to step 1 (Stg_track_actor_move). */
void Stg_track_actor_select_cell(StgRec *rec) {
    Stg_cell_select_next(rec);
    rec->f09 = rec->f09 + 1;
}

s32 Stg_route_check_entry(u8 *);
void Stg_track_place_record(StgRec *);
void Stg_route_update_speed(u8 *);

/* Track actor step 1: updates the speed (Stg_route_update_speed); until Stg_route_check_entry reports the cell's entry reached it
 * moves forward by f44 (Actor_move_by_heading); then goes to step 2 (Stg_track_actor_turn_corner), starts the blend fDE and places the record. */
void Stg_track_actor_move(StgRec *rec) {
    Stg_route_update_speed((u8 *)rec);
    if (((u32)Stg_route_check_entry((u8 *)rec) << 0x10) == 0) {
        /* NEEDED (formlint): reread `rec->vel_x` x2 cached in a new local of the field's own type: 24 differing
         * lines, size 124 -> 144 B. */
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0); /* f44 read twice: cached in a local it is 24 differing lines, 144 B against 124 */
        return;
    }
    rec->f09 = 2;
    *(u16 *)&rec->fDE = *(u16 *)&rec->fDE + ((s32)(rec->vel_x * 3) >> 5); /* the unsigned halfword load (lhu) of the asm */

    Stg_track_place_record(rec);
}

/* The sub-record at 0xCC as Stg_route_check_entry sees it (PS1-layout: offsets from 0xCC, with the StgRec offsets the same bytes have). */
typedef struct {
    u32 tbl;        /* 0x00 (fCC), address of the cell table (PS1_P) */
    u8 pad04[0x8];
    u8 dir;         /* 0x0C (0xD8) */
    u8 turn;        /* 0x0D (0xD9) */
    u8 idx;         /* 0x0E (0xDA) */
    u8 flags;       /* 0x0F (0xDB) */
    u8 pad10[0x2];
    s16 corner_angle;        /* 0x12 (0xDE) */
    u8 pad14[0x2];
    s16 pivot_x;        /* 0x16 (0xE2) */
    s16 pivot_z;        /* 0x18 (0xE4) */
} StgSubCCCell;
PS1_LAYOUT(StgSubCCCell, 0x1C);

/* Track actor step 2: advances the blend fDE by (f44 * 3) >> 5 and places the record on the track (Stg_track_place_record); once it
 * passes 0x400 the actor turns a quarter (left or right by cell flag 0x10), is put on the next cell's edge, takes the next cell
 * (Stg_cell_select_next) and goes back to step 1. */
void Stg_track_actor_turn_corner(StgRec *rec) {
    s8 side;
    u32 cell_dir;
    StgSubCCCell *cell = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout */

    Stg_route_update_speed((u8 *)rec);
    rec->fE0 = 0x7FFF;
    rec->fDE = rec->fDE + ((rec->vel_x * 3) >> 5);
    if (rec->fDE > 0x400) {
        rec->fDE = rec->fDE - 0x400;
        if (PS1_P(u8, rec->fCC)[rec->fDA * 8 + 2] & 0x10) {
            side = -1;
            rec->f56 = ((rec->fD8 << 10) + 0xC00) & 0xFFF; /* NEEDED: fD8 read in each arm, as the asm does: cached in one local it changes 15 differing lines, size 508 -> 496 B */
        } else {
            side = 1;
            rec->f56 = ((rec->fD8 << 10) + 0x400) & 0xFFF;
        }
        rec->pos.x = cell->pivot_x;
        rec->pos.z = cell->pivot_z;
        cell_dir = cell->dir;
        /* f12 read in each arm: cached in a local it is 46 differing lines, 476 B against 508 */
        if (cell_dir == 0) {
            rec->pos.x -= side * cell->corner_angle;
            rec->pos.z -= 0x200;
        } else if (cell_dir == 1) {
            rec->pos.x -= 0x200;
            rec->pos.z += side * cell->corner_angle;
        } else if (cell_dir == 2) {
            rec->pos.x += side * cell->corner_angle;
            rec->pos.z += 0x200;
        } else {
            rec->pos.x += 0x200;
            rec->pos.z -= side * cell->corner_angle;
        }
        rec->f1C = (u32)(s32)rec->pos.x << 16;
        rec->f24 = (u32)(s32)rec->pos.z << 16;
        Stg_cell_select_next(rec);
        cell->flags &= 0xFE;
        cell->corner_angle = 0;
        rec->f09 = 1;
    } else {
        Stg_track_place_record(rec);
    }
}

/* Returns 1 at the selected route cell and sets the edge coordinates for the turn.
 * Odd directions adjust z and even directions adjust x. When the route flags request
 * the next cell, Stg_cell_select_next advances the entry and this step returns 0. */
s32 Stg_route_check_entry(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    StgSubCCCell *sub = (StgSubCCCell *)(record_bytes + 0xCC); /* PS1-layout */
    u8 direction; /* A word changes 24 lines, 456 -> 452 B. */
    u8 turn_bit; /* A word changes 22 lines, 456 -> 452 B. */
    s16 cell_z; /* s32 changes 20 lines at 456 B. */
    s16 cell_x; /* s32 changes 10 lines, 456 -> 452 B. */
    s32 cell_offset_sum;
    s32 reached_entry;
    u32 cell_table;
    u32 entry_index;

    if ((sub->flags & 0xE0) == 0x40) {
        Stg_cell_select_next(obj);
        sub->flags &= 0xBF;
        return 0;
    }
    reached_entry = 0;
    direction = obj->f56 >> 10;
    sub->dir = direction;
    /* Caching x changes 39 lines and caching z changes 28 (456 -> 452 B each). */
    cell_x = (obj->pos.x >> 9) + 0x40;
    cell_z = (obj->pos.z >> 9) + 0x40;
    if (direction == 0) {
        cell_z += 1;
    } else if (direction == 1) {
        cell_x += 1;
    }
    cell_table = sub->tbl;
    entry_index = sub->idx;
    if (cell_x == PS1_P(u8, cell_table)[entry_index * 8] && cell_z == PS1_P(u8, cell_table)[entry_index * 8 + 1]) {
        turn_bit = (PS1_P(u8, cell_table)[entry_index * 8 + 2] & 0x10) >> 4;
        cell_offset_sum = (obj->pos.x & 0x1FF) + (obj->pos.z & 0x1FF);
        sub->corner_angle = cell_offset_sum;
        /* Caching the stored direction changes 25 lines, 456 -> 444 B. */
        if (sub->dir < 2) {
            sub->corner_angle = 0x200 - cell_offset_sum;
        }
        sub->pivot_x = cell_x - 0x40;
        sub->pivot_z = cell_z - 0x40;
        if (sub->dir & 1) {
            s32 direction_axis = (sub->dir >> 1) & 1;
            cell_z -= 0x41;
            sub->pivot_z = cell_z + (((turn_bit + direction_axis + 1) & 1) * 2);
        } else {
            s32 turn_axis = turn_bit + ((sub->dir >> 1) & 1);
            sub->pivot_x += ((turn_axis & 1) * 2) - 1;
        }
        sub->pivot_x = (u32)(s32)sub->pivot_x << 9;
        sub->pivot_z = (u32)(s32)sub->pivot_z << 9;
        if (turn_bit) {
            sub->turn = (sub->dir + 3) & 3;
        } else {
            sub->turn = (sub->dir + 1) & 3;
        }
        reached_entry = 1;
    }
    return reached_entry;
}

/* Places the record at the point offset from its centre by a (cos, sin) step of its heading, then snaps it with Math_round_fixed_to_s16. */
/* FAKEMATCH(volatile, edited body): reload the stored Z centre for the turn (volatile ruling 2026-11-03). */
void Stg_track_place_record(StgRec *rec) {
    const volatile StgRec *coords = rec;
    s8 sign = 1; /* NEEDED: s32 sign differs by 19 lines (360/396 B). */
    u32 cosv; /* unsigned steps preserve the MIPS low-word coordinate updates */
    u32 sinv;
    u32 direction;
    StgSubCCCell *sub = (StgSubCCCell *)((u8 *)rec + 0xCC); /* PS1-layout: centre, direction and heading cell */

    if (*PS1_P(u8, sub->tbl + sub->idx * 8 + 2) & 0x10) {
        sign = -1;
    }
    cosv = (u32)rcos(sub->corner_angle) * 8192;
    sinv = rsin(sub->corner_angle);
    rec->f1C = sub->pivot_x * 65536; /* PS1-layout */
    rec->f24 = sub->pivot_z * 65536; /* PS1-layout */
    sinv *= 8192;
    direction = rec->fD8;
    if (direction == 0) {
        rec->f24 = coords->f24 - sinv; /* NEEDED: caching Z changes 36 lines (392/396 B). */
        rec->f1C += sign * cosv;
    } else if (direction == 1) {
        rec->f1C -= sinv;
        rec->f24 = coords->f24 - sign * cosv;
    } else if (direction == 2) {
        rec->f24 = coords->f24 + sinv;
        rec->f1C -= sign * cosv;
    } else {
        rec->f1C += sinv;
        rec->f24 = coords->f24 + sign * cosv;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    rec->f56 = (sub->dir << 10) + sign * sub->corner_angle;
}

/* Route-walker state block at +0xCC (per-kind record cast, form 2; fields match StgRec +0xCC..+0xEC). */
typedef struct {
    s32 f00;       /* 0x00 (StgRec +0xCC) */
    s32 f04;       /* 0x04 (+0xD0) */
    s16 f08;       /* 0x08 (+0xD4) */
    s16 f0A;       /* 0x0A (+0xD6) */
    u8 f0C;        /* 0x0C (+0xD8) */
    u8 f0D;        /* 0x0D (+0xD9) */
    u8 f0E;        /* 0x0E (+0xDA) */
    u8 flags;        /* 0x0F (+0xDB) */
    s16 f10;       /* 0x10 (+0xDC) */
    s16 f12;       /* 0x12 (+0xDE) */
    s16 f14;       /* 0x14 (+0xE0) */
    s16 f16;       /* 0x16 (+0xE2) */
    s16 heading;   /* 0x18 (+0xE4) */
    s16 turn_rem;  /* 0x1A (+0xE6) */
    s16 turn_half; /* 0x1C (+0xE8) */
    u8 pad1E[2];
    u8 point;      /* 0x20 (+0xEC) */
    u8 pad21[3];
} St05RouteCC;
PS1_LAYOUT(St05RouteCC, 0x24);

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    St05RouteCC route; /* 0xCC..0xEF */
} St05RouteRec;
PS1_LAYOUT(St05RouteRec, 0xF0);

/* Updates route speed and acceleration toward the target halfword at fDC.
 * The route entry and distance select braking thresholds and masks 0x01/0x10
 * in the cell flags; mask 0x04 of fDB raises the acceleration limit. */
void Stg_route_update_speed(u8 *record_bytes) {
    StgRec *obj = (StgRec *)record_bytes;
    St05RouteCC *route;
    u32 flags = obj->fDB;
    s16 target_speed = obj->fDC;
    s32 accel_limit = 8;
    s16 distance_sum; /* NEEDED: s16 -> s32 changes 85 lines, 720 -> 700 B */
    s32 braking_distance;
    u32 row_mode;

    distance_sum = abs(((PS1_P(u8, obj->fCC)[obj->fDA * 8] - 0x40) * 512) - obj->pos.x);
    distance_sum += abs(((PS1_P(u8, obj->fCC)[obj->fDA * 8 + 1] - 0x40) * 512) - obj->pos.z);
    row_mode = PS1_P(u8, obj->fCC)[obj->fDA * 8 + 2];
    route = &((St05RouteRec *)obj)->route; /* early addiu t1, a2, 0xcc; leaf function, no call (D7 R1) */
    obj->fE0 = distance_sum + 0x1FF;
    if (flags & 4) {
        accel_limit = 0x20;
    }
    if ((flags & 0x11) == 0) {
        u32 route_mode = row_mode & 0xE0;
        if (route_mode != 0) {
            s32 base;

            braking_distance = obj->vel_x;
            base = (braking_distance * ((braking_distance >> 4) + 6)) >> 4;
            braking_distance = base + 0x180;
            if (route_mode == 0x40) {
                braking_distance = base + 0x380;
            } else if (route_mode == 0x60) {
                braking_distance = base + 0x580;
            }
            if (braking_distance >= distance_sum) {
                route->flags |= 0x10;
                obj->accel_x = 0;
            }
        } else {
            braking_distance = obj->vel_x - 0x140;
            braking_distance = (((braking_distance * braking_distance) >> 7) - braking_distance) + 0x400;
            if (braking_distance >= distance_sum) {
                obj->fDB = flags | 1;
                if (obj->accel_x > 0) {
                    obj->accel_x = 0;
                }
            }
        }
    }
    if (obj->vel_x < target_speed) {
        if (obj->accel_x < 0) {
            obj->accel_x = 0;
        }
        if (obj->vel_x < (target_speed - 0xD)) {
            if (obj->accel_x < accel_limit) {
                obj->accel_x++;
            }
        } else if (obj->accel_x >= 3) {
            obj->accel_x -= 2;
        } else {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
        obj->vel_x += obj->accel_x;
        if (obj->vel_x > target_speed) {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
    } else if (target_speed < obj->vel_x) {
        if (obj->accel_x > 0) {
            obj->accel_x = 0;
        }
        if ((target_speed + 0xD) < obj->vel_x) {
            if (-accel_limit < obj->accel_x) {
                obj->accel_x--;
            }
        } else if (obj->accel_x < -2) {
            obj->accel_x += 2;
        } else {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
        obj->vel_x += obj->accel_x;
        if (obj->vel_x < target_speed) {
            obj->vel_x = target_speed;
            obj->accel_x = 0;
        }
    }
}

/* Tilts the track actor to the ground slope: samples Map_ground_height step apart along x or z (f56 bit 10) around its position and
 * adds three times the height difference, signed by f56 bit 11, to the pitch f54, less the speed f4C (halved when positive, else
 * doubled). Called with step 0x100 by Stg_track_actor_init and Stg_track_actor_step; step 0 does nothing. */
void Stg_track_actor_tilt_to_ground(StgRec *rec, s32 step) {
    s16 probe[4]; /* probe[3] is never written: Map_ground_height copies all 8 bytes to scratchpad 0xC0, and nothing reads 0xC6 (user 2026-11-16) */
    s16 dir_bits; /* NEEDED s16 (f56 >> 10 kept narrow): s32 costs 17 lines, 308 -> 304 B */
    s16 h_back;   /* NEEDED s16 (heights truncated to halfwords): s32 costs 16 lines, 308 -> 300 B */
    s16 h_fwd;    /* NEEDED s16 likewise: s32 costs 17 lines, 308 -> 304 B */
    s32 speed;
    if ((s16)step) {
        dir_bits = rec->f56 >> 10;
        probe[0] = rec->pos.x;
        probe[1] = rec->pos.y - 0x80;
        probe[2] = rec->pos.z;
        if (dir_bits & 1) {
            probe[0] = probe[0] - ((s16)step >> 1);
            h_back = Map_ground_height(probe);
            probe[0] += step;
            h_fwd = Map_ground_height(probe);
        } else {
            probe[2] = probe[2] - ((s16)step >> 1);
            h_back = Map_ground_height(probe);
            probe[2] += step;
            h_fwd = Map_ground_height(probe);
        }
        rec->rot_x += ((dir_bits & 2) - 1) * (h_fwd - h_back) * 3;
        speed = rec->accel_x;
        if (speed > 0) {
            rec->rot_x -= speed >> 1;
        } else {
            rec->rot_x -= (u32)speed << 1;
        }
    }
}

extern s16 St05_track_cell_sequence_lengths[][4];

/* Selects the next cell when a track starts or crosses a cell boundary.
 * Type 6 steps the sequence at fD4; other types try random cell transitions.
 * St05_track_cell_sequence_lengths supplies the sequence length in each 8-byte row; the other
 * columns and shared record fields are not decoded here. */
void Stg_cell_select_next(StgRec *rec) {
    StgSubCC *track = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout */
    s32 entry_index = rec->f0D;
    u8 *entry = PS1_P(u8, entry_index * 8 + (u32)rec->fD0);
    /* NEEDED: sll/sra 16 sign-extends the loop index in the asm; s32 differs in 37 lines (420 -> 392 B). */
    s16 choice;
    u32 next_cell;

    if (entry[4] == 6) { /* PS1-layout: type byte of the 8-byte entry */
        /* NEEDED: caching f09 differs in 38 lines (420 -> 416 B). */
        if (rec->f09 == 0) {
            ((St05TrackRec *)rec)->cell_step = entry[5]; /* PS1-layout: the entry's byte 5 */
        }
        rec->fDA = PS1_P(u8, rec->fD4)[((St05TrackRec *)rec)->cell_step];
        ((St05TrackRec *)rec)->cell_step =
            (((St05TrackRec *)rec)->cell_step + 1) % St05_track_cell_sequence_lengths[rec->f0C][0];

        return;
    }
    for (choice = 0; choice < 4; choice++) {
        u8 *choices;
        s32 random_bits;
        s32 threshold;
        if (rec->f09 == 0) {
            choices = PS1_P(u8, rec->f0D * 8 + (u32)track->f04 + choice);
            next_cell = choices[5]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 2) {
                break;
            }
        } else {
            choices = PS1_P(u8, track->cell * 8 + (u32)track->cell_table + choice);
            next_cell = choices[4]; /* PS1-layout: transition bytes of the 8-byte entry */
            if (choice == 3) {
                break;
            }
        }
        random_bits = rand() >> (choice * 4);
        threshold = PS1_P(u8, track->cell_table)[next_cell * 8 + 2] & 0xF;
        if ((random_bits & 0xF) < threshold || threshold == 0) {
            break;
        }
    }
    track->cell = next_cell;
}



extern u32 St05_throwable_handlers[];
void Hit_queue_target(u8 *rec);

/* Runs the handler that the table St05_throwable_handlers holds at f08 with the record. When the mask 1 of f03 is clear f0F moves up by 1; when f0F is 6 it
 * is cleared. The halfwords f90, +0x92 and f94 are gathered into a position; when the mask 1 of f03 is clear, Nearobj_append_single registers a
 * 0x20 area there (flag 0x4000 when the state byte is not 0, else 0x8000, handle word +0x9C) and Hit_queue_target(rec) is called. Ends with
 * Shadow_queue_actor(rec, 0x3C, 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row St05_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u16 effect_pos[4]; /* Nearobj_append_single copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */

    PS1_RESIDUE(effect_pos[3]);
    PS1_FN(StgFn, St05_throwable_handlers[obj->f08])(obj);
    /* NEEDED (formlint): reread `obj->f03` x2 cached in a new local of the field's own type: 9 differing lines,
     * size 296 -> 276 B. */
    if (!(obj->f03 & 1)) {
        /* NEEDED (formlint): reread `obj->f0F` x2 cached in a new local of the field's own type: 10 differing
         * lines, size 296 -> 292 B. */
        obj->f0F = obj->f0F + 1;
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    if ((s8)obj->f0F == 6) {
        obj->f0F = 0;
    }
    effect_pos[0] = *(u16 *)&obj->f90;
    effect_pos[1] = *(u16 *)&((St05SpriteRec *)obj)->draw.y; /* the upper half of f90 */

    effect_pos[2] = *(u16 *)&obj->f94;
    if (!(obj->f03 & 1)) {
        /* the call is written in each arm: one call with a shared argument takes other registers */
        if (obj->state != 0) {
            Nearobj_append_single((u8 *)effect_pos, 0x20, 0, 0x4000, (s32)obj->f01, (u8 *)obj + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout: +0x9C is the handle word */
        } else {
            Nearobj_append_single((u8 *)effect_pos, 0x20, 0, 0x8000, (s32)obj->f01, (u8 *)obj + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        Hit_queue_target((u8 *)obj);
    }
    Shadow_queue_actor((u8 *)obj, 0x3C, 0x200, 0);
}

extern u16 St05_launched_mask80_shape_u[];
extern u16 St05_launched_mask80_shape_v[];
extern u16 St05_launched_shape_u[];
extern u16 St05_launched_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *obj);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St05_launched_mask80_shape_u with flag 0x80 of byte +3, else St05_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's Stg_throwable_launch (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_break, Stg_throwable_draw_still (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->vel_x = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->vel_y = -rec->fA0 << 8;
    rec->vel_z = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->accel_x = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->accel_y = 0x200;
    rec->f8C = 0x2C808080;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    ((StgMove *)rec)->fix2.x = rec->f1C - ((u32)rec->vel_x << 10);
    ((StgMove *)rec)->fix2.y = rec->f20;
    ((StgMove *)rec)->fix2.z = rec->f24 - ((u32)rec->vel_z << 10);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        ((St05SpriteRec *)rec)->draw.u = St05_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((St05SpriteRec *)rec)->draw.v = St05_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((St05SpriteRec *)rec)->draw.u = St05_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((St05SpriteRec *)rec)->draw.v = St05_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St05SpriteRec *)rec)->size = 0x20;
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    ((St05SpriteRec *)rec)->draw.x = rec->pos.x;
    ((St05SpriteRec *)rec)->draw.y = rec->pos.y - 0x10;
    ((St05SpriteRec *)rec)->draw.z = rec->pos.z;
    rec->f0E &= 0xFB;
    rec->f08++;
}

/* Two tables of 4-byte entries (two halfwords each); the second halfword has its own symbol, so it is indexed through it (entry index * 2). */
void Stg_throwable_set_break_fx(StgRec *obj, StgFx *fx);
void Stg_integrate_clamped_velocity(StgRec *rec);

/* Reads the hit flags f9C. With the mask 0x20000000 it sets f44 and f48 from the player's heading
 * (-rsin and -rcos times 0x20, shifted down by 4), f46 to -0x1000 and the state to 1 (then it goes on to the f7C test
 * below). Otherwise a hit mask (0x1C000000 in state 1,
 * 0x1A000000 in state 0) ends the record: f9C is cleared, an effect record from Pool_take_small_effect is filled by Stg_throwable_set_break_fx when there
 * is one, f00 is cleared and Pool_defer_class60_free is called; so does a nonzero f7C when the mask 1 of f03 is clear (with the mask set f7C is
 * cleared instead). Otherwise it copies fix and pos to fix2 and pos2, sets f8C to 0x2C808080, takes the shape bytes +0x96 and +0x97
 * from St05_launched_mask80_shape_u/5A (the mask 0x80 of f03 set) or St05_launched_shape_u/42 at (s8)f0F * 2, calls Stg_integrate_clamped_velocity, Math_round_fixed_to_s16 on both pairs and
 * Stg_throwable_hit_bounce; a nonzero (s16) result sets f08 to 3 and clears f0D; then f0C at 0x96 or more does the same, else f0C
 * moves up by 1. Last the
 * halfwords +0x90..+0x94 get the position (+0x92 less 0x10) and the byte +0x76 is cleared.
 * Slot 1 of the throwable's handler row St05_throwable_handlers: its flight after a launch: integrates the velocity until a bounce or the f0C timeout moves it to slot 3; a 0x20000000 hit kicks it again, other hits end it. */
/* FAKEMATCH(frame-pad, D7, edited body): unused local sizes the original frame (2026-11-07), and the player yaw address is held across rsin for rcos (2026-10-26). */
void Stg_throwable_fly(StgRec *rec) {
    u32 flags;
    StgFx *fx;
    u8 life; /* unsigned copy of the s8 f0C: the compare is sltiu, not slti (matching form) */
    s32 pad[6]; /* unused: the original frame is 0x18 bytes larger than the C needs */

    flags = rec->f9C;
    if (flags & 0x20000000) {
        /* a pointer to the heading: the original holds its address in s0 across the rsin/rcos calls, direct pl->rot.y expressions reload it */
        s16 *heading = &((PL_WORK *)Player_work)->rot.y;

        rec->vel_x = (-rsin(*heading) * 0x20) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (-rcos(*heading) * 0x20) >> 4;
        rec->state = 1;
        rec->f9C = 0; /* matching: f9C is cleared again at step/despawn on paths that share these labels; dropping the first reset changes 17 listing lines and the size, the despawn one changes a line */
        goto step;
    }
    if (rec->state != 0) {
        if (!(flags & 0x1C000000)) {
            goto step;
        }
        goto despawn;
    }
    if (flags & 0x1A000000) {
        goto despawn;
    }
step:
    rec->f9C = 0;
    if (rec->f03 & 1) {
        goto clear;
    }
    if (rec->f7C == 0) {
        goto body;
    }
despawn:
    rec->f9C = 0;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        Stg_throwable_set_break_fx(rec, fx);
    }
    rec->f00 = 0;
    Pool_defer_class60_free((u8 *)rec);
    return;
clear:
    rec->f7C = 0;
body:
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 23 lines (628 -> 604 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St05_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St05_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St05_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St05_launched_shape_v[(s8)rec->f0F * 2];
    }
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((s16)Stg_throwable_hit_bounce(rec) != 0) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    life = rec->f0C;
    if (life >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C = life + 1;
    }
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    rec->f76 = 0;
}

/* Ends the object with an effect. The position and the halfwords +0x90..+0x94 are set from the high halfwords at +0x1E, +0x22 and +0x26,
 * f88 and f8C are 0x3D48000E and 0x2C808080, the shape bytes +0x96 and +0x97 come from St05_launched_mask80_shape_u/5A (the mask 0x80 of f03 set) or
 * St05_launched_shape_u/42 at (s8)f0F * 2, and the halfword +0x98 is 0x20. An effect record from Pool_take_small_effect is filled by Stg_throwable_set_break_fx when
 * there is one; then f00 is cleared and Pool_defer_class60_free is called.
 * Slot 2 of the throwable's handler row St05_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *obj) {
    s32 x;
    s32 y;
    s32 z;
    StgFx *fx;
    /* unused frame slot shared with the sibling functions Stg_step_aimed_signal, St05_step_kind9_animation_rows, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    x = ((StgRecPosHalves *)obj)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
    y = ((StgRecPosHalves *)obj)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)obj)->f24_hi; /* PS1-layout */
    obj->f88 = 0x3D48000E;
    obj->f8C = 0x2C808080;
    obj->pos.x = x;
    ((St05SpriteRec *)obj)->draw.x = x;
    obj->pos.y = y;
    ((St05SpriteRec *)obj)->draw.y = y;
    obj->pos.z = z;
    ((St05SpriteRec *)obj)->draw.z = z;
    if (obj->f03 & 0x80) {
        /* kept as written: reread `obj->f0F` x4 cached in a local changes 20 lines (268 -> 248 B) */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        /* NEEDED (formlint): reread `obj->f0F` x4 cached in a new local of the field's own type: 20 differing
         * lines, size 268 -> 248 B. */
        ((St05SpriteRec *)obj)->draw.u = St05_launched_mask80_shape_u[(s8)obj->f0F * 2];
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        ((St05SpriteRec *)obj)->draw.v = St05_launched_mask80_shape_v[(s8)obj->f0F * 2];
    } else {
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        ((St05SpriteRec *)obj)->draw.u = St05_launched_shape_u[(s8)obj->f0F * 2];
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        ((St05SpriteRec *)obj)->draw.v = St05_launched_shape_v[(s8)obj->f0F * 2];
    }
    ((St05SpriteRec *)obj)->size = 0x20;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        Stg_throwable_set_break_fx(obj, fx);
    }
    obj->f00 = 0;
    Pool_defer_class60_free((u8 *)obj);
}

extern s16 D_800B5206[];
/* State 1 of the record's other handler row (see func_8010F674, of which this is the variant without the +0x7C and flag-1 test): the flags +0x9C decide.
 * Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48 = -sin/-cos * 32 >> 4, +0x46 = -0x1000, states +8 and +0xA = 1, +0x4E = 0x200).
 * Else any hit flag (0x1C000000 in state 1, 0x1A000000 in state 0) ends the record: effect Stg_throwable_set_break_fx, byte +0 = 0 and Pool_defer_class60_free. Otherwise
 * the shape bytes +0x96/+0x97 come from the frame tables (as in func_8010F47C) while the speeds +0x44/+0x48 are not both 0, +0x34/+0x2C take the
 * positions, Stg_integrate_clamped_velocity steps, Stg_throwable_hit_bounce may hit, +0x90..+0x94 get the position (+0x92 less 0x10), and the counter +0xD (at most 0x1E, flashing
 * the colour word +0x8C on every frame whose bit it shares with 1 or, from 0xF on, -1) runs out into the hit code, written out at each of its three places (a goto to one copy does not match).
 * The same function as st00's Stg_step_launched_object_blink_out (identical asm: tools/families.py).
 * Slot 3 of the throwable's handler row St05_throwable_handlers (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *rec) {
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (rec->f9C & 0x20000000) {
        rec->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->accel_x = 0;
        rec->accel_y = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(rec, fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (rec->vel_x != 0 || rec->vel_y != 0 || rec->vel_z != 0) {
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)rec)->shape_u = St05_launched_mask80_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St05_launched_mask80_shape_v[(s8)rec->f0F * 2];
        } else {
            ((StgEffectMotionRec *)rec)->shape_u = St05_launched_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St05_launched_shape_v[(s8)rec->f0F * 2];
        }
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(rec);
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (rec->f0D & m) {
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
}

/* Sets f88 and f8C to 0x3D48000E and 0x2C808080, clears f7C and the byte +0x76, calls Math_round_fixed_to_s16 on the words +0x1C and the position at
 * +0x14, sets the halfwords +0x90..+0x94 to the position (+0x92 less 0x10), copies fix and pos to fix2 and pos2, takes the shape bytes
 * +0x96 and +0x97 from St05_launched_mask80_shape_u/5A (the mask 0x80 of f03 set) or St05_launched_shape_u/42 at (s8)f0F * 2, sets the halfword +0x98 to 0x20 and sets
 * the mask 2 in f00.
 * Slot 4 of the throwable's handler row St05_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* unused frame slot shared with the sibling functions Stg_step_aimed_signal, St05_step_kind9_animation_rows, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    rec->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    ((St05SpriteRec *)rec)->draw.x = m->pos.x;
    ((St05SpriteRec *)rec)->draw.y = m->pos.y - 0x10;
    ((St05SpriteRec *)rec)->draw.z = m->pos.z;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 19 lines (332 -> 300 B) */
        ((St05SpriteRec *)rec)->draw.u = St05_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((St05SpriteRec *)rec)->draw.v = St05_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((St05SpriteRec *)rec)->draw.u = St05_launched_shape_u[(s8)rec->f0F * 2];
        ((St05SpriteRec *)rec)->draw.v = St05_launched_shape_v[(s8)rec->f0F * 2];
    }
    ((St05SpriteRec *)rec)->size = 0x20;
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* Returns 1 only in the hit-mask 0x1000 branch when |f46| is at most 0xA00 (it then clears f44, f46, f48, f4C, f4E and f50), else 0.
 * It gets the hit mask from Contact_move_actor; with the mask 0x1000 and a larger |f46|, f46 becomes |f46 * 0xA0| >> 8 and f44 and f48 are
 * halved. Effects follow when the mask is nonzero. With 0x1000 and Game_stage 0xB with pos.y -1, the record is freed (Pool_defer_child_effect_free),
 * sound 0x102 plays (Sound_queue_command_at) and Stg_fill_position_effect_19 fills an effect record from Pool_take_small_effect, which first gets the 0x34 bytes at +0x88
 * copied to its +0x14. Otherwise sound 0xB3 plays (skipped without 0x1000 when that stage and pos.y hold) and the effect record gets
 * kind 1, f2 0x83, f3 0 and the same copy. Last Contact_reflect_speed is called on the words at +0x44 with the hit mask.
 * The bounce hit test of a throwable object (called from Stg_throwable_launch and the flight states). */
s32 Stg_throwable_hit_bounce(StgRec *obj) {
    s32 ret = 0;
    s32 hit = Contact_move_actor((u8 *)obj);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (obj->vel_y >= 0 ? obj->vel_y <= 0xA00 : -obj->vel_y <= 0xA00) {
                ret = 1;
                obj->vel_x = 0;
                obj->vel_y = 0;
                obj->vel_z = 0;
                obj->accel_x = 0;
                obj->accel_y = 0;
                obj->f50 = 0;
            } else {
                s32 t = obj->vel_y * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                obj->vel_y = r;
                obj->vel_x = obj->vel_x >> 1;
                obj->vel_z = obj->vel_z >> 1;
            }
            if (*(s8 *)&Game_stage == STAGE_LAKE_JYUN && obj->pos.y == -1) {
                Pool_defer_child_effect_free((u8 *)obj);
                Sound_queue_command_at(0x102, &obj->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)obj + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(obj, fx);
            } else {
                Sound_queue_command_at(0xB3, &obj->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)obj + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(*(s8 *)&Game_stage == STAGE_LAKE_JYUN && obj->pos.y == -1)) {
                Sound_queue_command_at(0xB3, &obj->pos);
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)obj + 0x88); /* PS1-layout */
            }
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)obj + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->vel_x += rec->accel_x;
    rec->vel_y += rec->accel_y;
    rec->vel_z += rec->f50;
    if (rec->vel_x < -0x6000) {
        rec->vel_x = -0x6000;
    } else if (rec->vel_x > 0x6000) {
        rec->vel_x = 0x6000;
    }
    if (rec->vel_y < -0x6000) {
        rec->vel_y = -0x6000;
    } else if (rec->vel_y > 0x6000) {
        rec->vel_y = 0x6000;
    }
    if (rec->vel_z < -0x6000) {
        rec->vel_z = -0x6000;
    } else if (rec->vel_z > 0x6000) {
        rec->vel_z = 0x6000;
    }
    rec->f1C += (u32)rec->vel_x << 8;
    rec->f20 += (u32)rec->vel_y << 8;
    rec->f24 += (u32)rec->vel_z << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* Fills the effect record: kind 5, f2 0x80, f3 0x42 when the record's state is 0 else 2, and f38 = the record's position. */
void Stg_throwable_set_break_fx(StgRec *obj, StgFx *fx) {
    fx->flag = 5;
    fx->kind = 0x80;
    if (obj->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->pos = obj->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Fills the effect record: kind 1, f2 0x19, f3 0 and f38 = the record's position. */
void Stg_fill_position_effect_19(StgRec *obj, StgFx *fx) {
    fx->flag = 1;
    fx->kind = 0x19;
    fx->f3 = 0;
    fx->pos = obj->pos;
}

extern u32 St05_eighth_scale_actor_frame_handlers[];

/* Per-frame step of a stage object the Leave choice runs (an entry of the dispatch table St05_pool_60_handlers, an ObjCall; the object that
 * Stg_eighth_scale_actor_init sets up). Argument: the object slot. It first keeps last frame's values (the position at +0x14, the fixed-point
 * position at +0x1C..+0x28 and the rotation at +0x54 are copied to +0x2C, +0x34 and +0x5C), draws a random halfword into +0xBE,
 * and runs the sub-handler St05_eighth_scale_actor_frame_handlers[f08] (Stg_eighth_scale_actor_init is entry 0). Then it rebuilds the object's rotation matrix at +0x8C from
 * the three angles at +0x54 (RotMatrixYXZ) and scales it by 0x200 on every axis. With flag 2 set it calls Shadow_queue_actor with
 * values derived from the angle at +0x58 (what that call does is not known). With flag 1 and bit 2 of +0xBC set it lowers the
 * position by 0x20, appends a record to the near-object table with Nearobj_append_single (nearobj_table.c) and puts the position back.
 * Which object this is on screen was not seen (the name says what it does). The word stores and views over the record are PS1 layout.
 * codegen: the slot is viewed through a cast at each use; a local StgRec * copy of the slot takes a second register (the original has one). */
#define OBJ ((StgRec *)obj)
#define MOVE ((StgMove *)obj)
void Stg_eighth_scale_actor_frame_update(ObjHdr *obj) {
    s32 scale_words[3];
    MATRIX *mtx;

    MOVE->pos2 = MOVE->pos;
    MOVE->fix2 = MOVE->fix;
    MOVE->rot2 = MOVE->rot;
    mtx = &((St05ModelRec *)obj)->mtx;
    OBJ->fBE = rand();
    PS1_FN(StgFn, St05_eighth_scale_actor_frame_handlers[OBJ->f08])(OBJ);
    RotMatrixYXZ((SVECTOR *)&MOVE->rot, mtx);
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix(mtx, (VECTOR *)scale_words);
    if (OBJ->f00 & 2) {
        s32 angle = OBJ->rot_z;

        Shadow_queue_actor((u8 *)obj, 0x32 - (angle >> 6), 0x2C0 - (angle >> 4) * 3, 0);
    }
    if ((OBJ->f00 & 1) && (OBJ->fBC & 2)) {
        OBJ->pos.y -= 0x20;
        MOVE->fix.y = OBJ->pos.y << 16;
        Nearobj_append_single((u8 *)&OBJ->pos, 0x20, 0, 0x8000, OBJ->f01, (u8 *)obj + 0xC4, 0x04880000, 0, 0x80); /* PS1-layout */
        OBJ->pos.y += 0x20;
        MOVE->fix.y = OBJ->pos.y << 16;
    }
}
#undef OBJ
#undef MOVE

extern u8 St05_eighth_scale_actor_ground_probe_vector[];

/* Entry 0 of the sub-handler table St05_eighth_scale_actor_frame_handlers (called by Stg_eighth_scale_actor_frame_update through the record's byte +8): the set-up of the stage object Stg_eighth_scale_actor_frame_update runs
 * object. Argument: the object record. It stores the starting position at +0xAC, clears the motion words (+0x44, +0x48, +0x54,
 * +0x58, +0x64, +0x70, +0x74), sets the angle +0x54 to 0x400 and the heading +0x56 from the low three bits of f0C, turns flags 2 and 4
 * on, looks the object's table entry up (Table_lookup_entry_stage), clears fBC and fC0, builds the rotation matrix at +0x8C scaled by 0x200,
 * points +0x78 at St05_eighth_scale_actor_ground_probe_vector and leaves the object in sub-handler 1 (f08, f09 = 1) with the colour 0x808080. What St05_eighth_scale_actor_ground_probe_vector
 * holds was not read. */
void Stg_eighth_scale_actor_init(StgRec *obj) {
    s32 scale_words[3];
    MATRIX *mtx;

    ((St05ModelRec *)obj)->pos_copy = obj->pos;
    STG_SET_HALF_PAIR(obj->rot_x, obj->f56, 0, 0);
    STG_SET_HALF_PAIR(obj->rot_z, obj->f5A, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->rot_x = 0x400;
    obj->rot_z = 0;
    obj->f00 |= 6;
    obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    mtx = &((St05ModelRec *)obj)->mtx;
    obj->fBC = 0;
    obj->fC0 = 0;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)obj)->rot, mtx);
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix(mtx, (VECTOR *)scale_words);
    obj->f78 = (s32)PS1_A(St05_eighth_scale_actor_ground_probe_vector);
    obj->f6E = 0x400;
    obj->f10 = 0;
    obj->f08 = 1;
    obj->f09 = 1;
    ((StgStateHw *)obj)->state_f0B = 0;
    obj->fB4 = 0x808080;
}

extern u32 St05_floater_mode_handlers[];

/* Entry 1 of the floater's state table St05_eighth_scale_actor_frame_handlers (same asm as the st03 and st0e copies). Runs the mode handler that St05_floater_mode_handlers holds
 * at f09 with the record, then stores the position at +0xAC. When the flag 1 of fBC is set it clears f09 and the halfword of state and
 * f0B (+0xA) and clears that flag. */
void Stg_floater_mode_step(StgRec *obj) {
    PS1_FN(StgFn, St05_floater_mode_handlers[obj->f09])(obj);
    ((St05ModelRec *)obj)->pos_copy = obj->pos;
    if (obj->fBC & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->fBC = obj->fBC & 0xFFFE;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_10C_free_2C34(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Mode 0 of a floating object (f09 table St05_floater_mode_handlers, run by Stg_floater_mode_step): state 0 sets the timer +0xC0 to 0x3C, state 1
 * moves it up 2 a frame (pos.y - 2; negative Y is up) until the timer runs out, state 2 bobs it about that height
 * (f46 = 0x10 times D_800BBCF8) and spins f54/f56/f58. A player within 0x80 vertically and 0x20 across: sound 5, mode 4.
 * Matching form (m7-swfix16): the three differences in a row, |dy| as a ternary. Test: st05_Stg_floater_rise_and_bob.c. */
void Stg_floater_rise_and_bob(StgRec *rec) {
    StgSub *sub = (StgSub *)((u8 *)rec + 0xBC); /* PS1-layout: the flag/counter group at +0xBC */
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 dx;
    s32 dz;
    s32 dy;
    s16 next_state; /* s16: as an s32, 4 differing lines (tools/diff.py Stg_floater_rise_and_bob --unit st05/stage_objects) */

    switch (rec->state) {
    case 0:
        *(s16 *)&rec->fC0 = 0x3C;
        next_state = rec->state + 1;
        rec->f00 |= 2;
        rec->state = next_state;
        /* fallthrough */
    case 1:
        *(u16 *)&sub->f4 = *(u16 *)&sub->f4 - 1;
        if ((s16)*(u16 *)&sub->f4 < 0) {
            rec->vel_y = 0x10;
            rec->state = rec->state + 1;
            rec->accel_y = rec->pos.y;
            *(u16 *)&sub->f4 = 0;
        } else {
            rec->pos.y = rec->pos.y - 2;
            rec->f20 = (s32)((u32)rec->vel_y << 12);
            goto done;
        }
        /* fallthrough */
    case 2:
        if ((s16)*(u16 *)&sub->f4 == 0x40) {
            *(u16 *)&sub->f4 = 0;
        }
        if (rec->rot_x != 0) {
            rec->rot_x = (rec->rot_x - 0x10) & 0xFFF;
        }
        rec->f56 = (rec->f56 + 0x20) & 0xFFF;
        if (rec->rot_z != 0x400) {
            rec->rot_z = (rec->rot_z + 0x10) & 0xFFF;
        }
        rec->pos.y = rec->accel_y + ((rec->vel_y * D_800BBCF8[(s16)*(u16 *)&sub->f4]) >> 12);
        rec->f20 = (s32)((u32)rec->vel_y << 12);
        *(u16 *)&sub->f4 = (*(u16 *)&sub->f4 + 1) & 0x3F;
    }
done:
    dx = rec->pos.x - player->pos.x;
    dy = rec->pos.y - player->pos.y;
    dz = rec->pos.z - player->pos.z;
    if ((dy < 0 ? -dy : dy) < 0x80 && dx * dx + dz * dz < 0x400) {
        Sound_queue_command(5, 0, 0);
        rec->f09 = 4;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    }
}

/* Floater mode 1 (St05_floater_mode_handlers slot 1): clears mask 0x02 of f00 only; slot 5, Stg_floater_set_flag_02, sets it. */
void Stg_floater_clear_flag_02(StgRec *obj) {
    obj->f00 &= 0xFD;
}

/* Sets the mask 2 in the first byte (f00). */
void Stg_floater_set_flag_02(StgRec *obj) {
    obj->f00 |= 2;
}

/* Stg_move_hit_step: per-frame movement step of a stage record (obj), a mode handler reached through the overlay's handler table. In state 0 it first sets state 1,
 * f66 = 0x400 and bit 1 of the flags byte f00. Each frame adds the three accelerations f4C/f4E/f50 to the three speeds f44/f46/f48, adds each speed shifted left by
 * 8 to the matching fixed-point position word (+0x1C..+0x24), rounds the 16-bit position with Math_round_fixed_to_s16 and asks Contact_move_actor for the hit mask; when its
 * bit 0x1000 is set: bit 0 of fBC is set if f66 is 0, the accelerations f4C and f50 are cleared, the speeds f44 and f48 are halved, the heading f56 advances by f66
 * (modulo 0x1000), f66 drops by 0x20 and bit 1 of fBC is set. What f66 and fBC stand for is not known. */
void Stg_move_hit_step(StgRec *obj) {
    s32 state;

    state = obj->state;
    if (state != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (mode 1 first, then the range, then mode 0) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        obj->state = 1;
        obj->f66 = 0x400;
        obj->f00 |= 2;
    }
    obj->vel_x = obj->vel_x + obj->accel_x;
    /* Caching obj->vel_y: formlint 19 differing lines. */
    obj->vel_y = obj->vel_y + obj->accel_y;
    obj->vel_z = obj->vel_z + obj->f50;
    ((StgMove *)obj)->fix.x = ((StgMove *)obj)->fix.x + (s32)((u32)obj->vel_x << 8);
    ((StgMove *)obj)->fix.y = ((StgMove *)obj)->fix.y + (s32)((u32)obj->vel_y << 8);
    ((StgMove *)obj)->fix.z = ((StgMove *)obj)->fix.z + (s32)((u32)obj->vel_z << 8);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    if (Contact_move_actor((u8 *)obj) & 0x1000) {
        if (obj->f66 == 0) {
            obj->fBC = obj->fBC | 1;
        }
        obj->accel_x = 0;
        obj->f50 = 0;
        obj->vel_x = obj->vel_x >> 1;
        obj->vel_z = obj->vel_z >> 1;
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        obj->f66 = obj->f66 - 0x20;
        obj->fBC = obj->fBC | 2;
    }
}

/* Slot 3 of the floater's f09 table St05_floater_mode_handlers (run by Stg_floater_mode_step, after Stg_move_hit_step): a hop
 * that ends on the floor. State 0: state 1, speed f46 = -0x32, acceleration f4E = 4, bit 1 of f00; each frame
 * pos.y += f46 (negative Y is up: it rises first), the word +0x20 = pos.y << 16, f46 += f4E; when Contact_move_actor
 * reports the floor (bit 12), state 2 and bit 0 of fBC (the mode step then returns the record to mode 0). Copy: st0e's. */
void Stg_floater_hop_to_floor(StgRec *obj) {
    s32 state;
    u16 y; /* matching: y stays an unsigned halfword (an s32 y turns the position/velocity loads from lhu into lh) */

    state = obj->state;
    if (state != 1) { /* the two-case switch written as the compare chain the original dispatch produces (see Stg_move_hit_step) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        obj->state = 1;
        obj->vel_y = -0x32;
        obj->f00 |= 2;
        obj->accel_y = 4;
    }
    y = ((StgMove *)obj)->pos.y + obj->vel_y;
    ((StgMove *)obj)->pos.y = y;
    obj->f20 = (u32)y << 16;
    obj->vel_y = obj->vel_y + obj->accel_y;
    if (Contact_move_actor((u8 *)obj) & 0x1000) {
        obj->state = 2;
        obj->fBC = obj->fBC | 1;
    }
}

/* f09 mode 4 of the floater's mode table St05_floater_mode_handlers, which Stg_floater_rise_and_bob selects when the player touches
 * it: in state 0 only, returns its own pool slot (Pool_defer_class60_free), sets scene flag 0x611 (Sce_flag_set) and does
 * state++; after that it does nothing. */
void Stg_floater_collect(StgRec *obj) {
    if (obj->state == 0) {
        Pool_defer_class60_free((u8 *)obj);
        Sce_flag_set(0x611U);
        obj->state++;
    }
}

extern u32 St05_route_and_facing_actor_kinds[];

/* Runs the function that the table St05_route_and_facing_actor_kinds holds at the effect record's f3, with the record. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *effect = (StgFx *)h;
    PS1_FN(StgFxFn, St05_route_and_facing_actor_kinds[effect->f3])(effect);
}

extern u32 St05_route_actor_handlers[];
/* The route actor's block at +0xCC (offsets from 0xCC, record offsets in the comments). St05RouteCC types the same block for the track
 * actor (Stg_route_update_speed), where +0xDC..+0xE3 are halfwords; the route actor keeps two distance words there. heading, turn_rem,
 * turn_half and point are the halfwords and byte Stg_route_turn_advance reads through St05RouteCC. */
typedef struct {
    u8 pad00[0x10]; /* 0x00 (+0xCC): four link addresses (Stg_route_actor_check_links) */
    s32 dist;       /* 0x10 (+0xDC): distance to the route point (Math_distance_3s16_rec); Stg_route_aim_point, Stg_route_walk_to_point,
                     * Stg_route_point_event, Stg_route_curve_to_point */
    s32 prev_dist;  /* 0x14 (+0xE0): the distance one step before (the same four) */
    s16 heading;    /* 0x18 (+0xE4): the bearing to the next point (Stg_route_walk_to_point; Stg_route_turn_advance) */
    s16 turn_rem;   /* 0x1A (+0xE6): the turn still to make (Stg_route_walk_to_point; Stg_route_turn_advance) */
    s16 turn_half;  /* 0x1C (+0xE8): half the turn (Stg_route_walk_to_point; Stg_route_turn_advance) */
    s16 speed;      /* 0x1E (+0xEA): the speed f44 steps toward (Stg_route_actor_init, Stg_route_walk_to_point, Stg_route_curve_to_point) */
    u8 point;       /* 0x20 (+0xEC): the route point index (Stg_route_actor_init, Stg_route_aim_point, Stg_route_walk_to_point,
                     * Stg_route_point_event, Stg_route_curve_to_point) */
    s8 wait;        /* 0x21 (+0xED): a countdown (Stg_route_curve_to_point sets 0x3C, Stg_route_point_event counts it down) */
    u8 contact;     /* 0x22 (+0xEE): contact masks 1, 2, 4, 8 (Stg_route_actor_init, Stg_route_actor_check_links, Stg_route_point_event) */
    u8 sound_once;  /* 0x23 (+0xEF): set once sound 0x17D played (Stg_route_actor_init, Stg_route_point_event) */
} St05RouteActorCC;
PS1_LAYOUT(St05RouteActorCC, 0x24);
typedef struct {
    St05ModelRec m;
    u8 padB4[0x18];
    St05RouteActorCC cc; /* 0xCC */
} St05RouteActorRec;
PS1_LAYOUT(St05RouteActorRec, 0xF0);


/* Per-frame step of a stage effect (kind unknown): saves the previous position, rotation and fixed-point position, runs the mode handler St05_route_actor_handlers[f08], rebuilds the
 * matrix at +0x8C from the angles at +0x54 scaled to 0x200 in all three axes, copies the position to +0xAC, and queues the hit test (bit 0 of the flags) and the draw (bit 1).
 * Kind 0 of the two-entry kind table St05_route_and_facing_actor_kinds (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *h) {
    MATRIX *orient;
    s32 scale_xyz[3];

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St05_route_actor_handlers[((StgRec *)h)->f08])((StgRec *)h);
    orient = &((St05ModelRec *)h)->mtx;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)h)->rot, orient);
    scale_xyz[0] = 0x200;
    scale_xyz[1] = 0x200;
    scale_xyz[2] = 0x200;
    ScaleMatrix(orient, (VECTOR *)scale_xyz);
    ((St05ModelRec *)h)->pos_copy = ((StgMove *)h)->pos;
    if (((StgRec *)h)->f00 & 1) {
        Hit_queue_test((u8 *)h, 1, -1, 0x01000008);
    }
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0x104, 0x200, 1);
    }
}

extern u8 St05_route_and_facing_collision_bounds[];
extern u8 St05_route_and_facing_reach_box[];
void Stg_route_actor_step(StgRec *);
/* Set-up of a stage object. It copies the position to +0xAC, clears f54, f56, f58, the words +0x44, +0x48, +0x64 and +0x74 and f70, sets
 * f4C to 2, calls Table_lookup_entry_stage, sets the byte +0xEC to 1 and the halfword +0xEA to 0x140, builds the rotation matrix at +0x8C scaled by
 * 0x200 on every axis, sets f6E to 0x400, +0x78 and f10 to the addresses of St05_route_and_facing_collision_bounds and St05_route_and_facing_reach_box, f08 to 1, f09 to 0, fB4 to
 * 0x808080, the byte +0xEE to 0xF and the bytes +0xEF..+0xF2 to 0, then calls Stg_route_actor_step.
 * Slot 0 of the route actor's four-entry f08 table St05_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(StgRec *obj) {
    s32 scale_words[3];

    ((St05RouteActorRec *)obj)->m.pos_copy = obj->pos;
    obj->rot_x = 0;
    obj->f56 = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->accel_x = 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    ((St05RouteActorRec *)obj)->cc.point = 1;
    ((St05RouteActorRec *)obj)->cc.speed = 0x140;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)obj)->rot, &((St05RouteActorRec *)obj)->m.mtx);
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix(&((St05RouteActorRec *)obj)->m.mtx, (VECTOR *)scale_words);
    obj->f6E = 0x400;
    obj->f78 = (s32)PS1_A(St05_route_and_facing_collision_bounds);
    obj->f10 = (s32)PS1_A(St05_route_and_facing_reach_box);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->fB4 = 0x808080;
    ((St05RouteActorRec *)obj)->cc.contact = 0xF;
    ((St05RouteActorRec *)obj)->cc.sound_once = 0;
    *(u8 *)&obj->fF0 = 0; /* the byte Stg_route_actor_step tests */
    *(u8 *)((u8 *)obj + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF2) = 0; /* PS1-layout */
    Stg_route_actor_step(obj);
}

extern u32 St05_route_actor_mode_handlers[];
extern u8 St05_route_actor_message_ids[];
void Stg_route_actor_check_links(StgRec *obj);

/* Does nothing unless f0C is 0. Then it calls Stg_route_actor_check_links and the handler St05_route_actor_mode_handlers[f09]. If the byte fF0 is 0, the player's life is below
 * half of its fB0 and the mask 0x08000000 of D_80098A58 is clear, it plays Moji_start_stage_message(0, 0x15) and sets fF0 to 1. The player's f71
 * drives the byte +0xF1 of the record: a nonzero value is cleared when f71 is not negative; when f71 is negative, the value is 0 and the mask is
 * clear, Moji_start_stage_message(0, St05_route_actor_message_ids[+0xF2]) plays, +0xF1 becomes 1 and +0xF2 counts up to 2. When the player's f184 holds this record's
 * address it is cleared and, if the mask is clear, the player's fBD gets the mask 0x40, Actor_end_check is called on the player,
 * Moji_start_stage_message(0, 0x13) plays and the record goes to f08 3, f09 0.
 * Slot 1 of the route actor's f08 table St05_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(StgRec *obj) {
    StgSubCC *sub = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (obj->f0C != 0) {
        return;
    }
    Stg_route_actor_check_links(obj);
    PS1_FN(StgFn, St05_route_actor_mode_handlers[obj->f09])(obj);
    if (*(u8 *)&obj->fF0 == 0 && *(s16 *)((u8 *)pl + 0x6E) < pl->life_max / 2 && !(D_80098A58 & 0x08000000)) { /* PS1-layout: the halfword at +0x6E */
        Moji_start_stage_message(0, 0x15);
        *(u8 *)&obj->fF0 = 1;
    }
    if (sub->message_latched != 0) {
        /* NEEDED (formlint): reread `pl->f71` x2 cached in a new local of the field's own type: 12 differing
         * lines, size 456 -> 444 B. */
        if (pl->f71 >= 0) {
            sub->message_latched = 0;
        }
    }
    if (pl->f71 < 0) {
        if (sub->message_latched == 0 && !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, St05_route_actor_message_ids[sub->message_index]);
            sub->message_latched = 1;
            if (sub->message_index != 2) {
                sub->message_index = sub->message_index + 1;
            }
        }
    }
    if (pl->f184 == PS1_A(obj)) {
        pl->f184 = 0;
        if (!(D_80098A58 & 0x08000000)) {
            pl->fBD = pl->fBD | 0x40;
            Actor_end_check((u8 *)pl);
            Moji_start_stage_message(0, 0x13);
            obj->f08 = 3;
            obj->f09 = 0;
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_10C_free_354C(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern s16 Fade_timer;

/* With the mask 0x08000000 of D_80098A58 clear. f09 0 calls Fade_start_task(0xA) and moves to f09 1 (returns). f09 1 stores constants in
 * D_800C3560..D_800C3571 and D_800C1B89/8A and moves to f09 2 (returns). Otherwise, when D_800C356C is 2 and Fade_timer is 0, it adds 1
 * to D_800C356C and calls Actor_work_clear on the player's record. */
void Stg_route_actor_request_stage_change(StgRec *obj) {
    if (!(D_80098A58 & 0x08000000)) {
        if (obj->f09 == 0) {
            Fade_start_task(0xA);
            obj->f09 = obj->f09 + 1;
            return;
        }
        if (obj->f09 == 1) {
            D_800C356C = 1;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356D[0] = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            obj->f09 = obj->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (Fade_timer == 0)) {
            D_800C356C += 1;
            Actor_work_clear(Player_work);
        }
    }
}

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern u8 St05_route_points[];
/* Sets f56 to the Bearing_between_svec angle (mask 0xFFF) from the position to the entry of St05_route_points at the byte +0xEC (8 bytes an entry),
 * f09 to 1, and the words +0xDC and +0xE0 to the Math_distance_3s16_rec result for the previous entry and that entry.
 * Slot 0 of the route actor's mode table St05_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *obj) {
    s32 waypoint_offset;
    s32 segment_distance;

    obj->f56 = Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)(St05_route_points + ((St05RouteActorRec *)obj)->cc.point * 8) /* PS1-layout: 8-byte entries */) & 0xFFF;
    obj->f09 = 1;
    waypoint_offset = ((St05RouteActorRec *)obj)->cc.point * 8;
    segment_distance = Math_distance_3s16_rec(St05_route_points + waypoint_offset - 8, St05_route_points + waypoint_offset);
    ((St05RouteActorRec *)obj)->cc.dist = segment_distance;
    ((St05RouteActorRec *)obj)->cc.prev_dist = segment_distance;
}

void Stg_route_actor_hit_on_contact(StgMove *obj);
/* Steps f44 up by f4C until it equals the halfword +0xEA, calls Actor_move_by_heading with f44, Stg_route_actor_hit_on_contact, then moves the word +0xDC to +0xE0 and
 * sets +0xDC to Math_distance_3s16_rec from the position to the St05_route_points entry at the byte +0xEC. When the new value is greater than the old,
 * +0xEC goes up by 1. At 0xD the record goes to f09 3 with f4C 0x200 and sound 0x180 (Sound_queue_command_at), returns. Otherwise f09 is 2,
 * +0xE4 is the Bearing_between_svec angle to the next entry (mask 0xFFF), +0xE6 is |f56 - +0xE4| masked by 0xFFF (reduced to 0x1000 minus
 * that when it is 0x800 or more) and +0xE8 is half of it.
 * Slot 1 of the route actor's mode table St05_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *obj) {
    s32 target_heading;
    /* NEEDED (formlint): local `speed`: s16 -> s32: 12 differing lines. */
    s16 speed;
    s32 turn_magnitude;
    s32 distance;
    s32 heading_delta;
    u8 *pos_bytes;
    /* NEEDED (formlint): local `next_waypoint`: u8 -> u32: 7 differing lines, size 352 -> 348 B. */
    /* NEEDED (formlint): local `next_waypoint`: u8 -> s32: 7 differing lines, size 352 -> 348 B. */
    u8 next_waypoint;

    speed = obj->vel_x;
    if (speed != ((St05RouteActorRec *)obj)->cc.speed) {
        obj->vel_x = speed + (u16) obj->accel_x;
    }
    Actor_move_by_heading((u8 *)obj, (s32) obj->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *) obj);
    pos_bytes = (u8 *)&obj->pos;
    ((St05RouteActorRec *)obj)->cc.prev_dist = ((St05RouteActorRec *)obj)->cc.dist;
    distance = Math_distance_3s16_rec(pos_bytes, St05_route_points + ((St05RouteActorRec *)obj)->cc.point * 8 /* PS1-layout: 8-byte entries */);
    ((St05RouteActorRec *)obj)->cc.dist = distance;
    if (((St05RouteActorRec *)obj)->cc.prev_dist < distance) {
        next_waypoint = ((St05RouteActorRec *)obj)->cc.point + 1;
        ((St05RouteActorRec *)obj)->cc.point = next_waypoint;
        if (next_waypoint == 0xD) {
            obj->f09 = 3;
            obj->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) pos_bytes);
            return;
        }
        obj->f09 = 2;
        target_heading = Bearing_between_svec((SVECTOR *) pos_bytes, (SVECTOR *) (St05_route_points + ((St05RouteActorRec *)obj)->cc.point * 8 /* PS1-layout: 8-byte entries */)) & 0xFFF;
        ((St05RouteActorRec *)obj)->cc.heading = target_heading;
        heading_delta = obj->f56 - target_heading;
        turn_magnitude = (heading_delta < 0 ? -heading_delta : heading_delta) & 0xFFF;
        ((St05RouteActorRec *)obj)->cc.turn_rem = turn_magnitude;
        if (turn_magnitude >= 0x800) {
            ((St05RouteActorRec *)obj)->cc.turn_rem = 0x1000 - turn_magnitude;
        }
        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 352 -> 336 B. */
        ((St05RouteActorRec *)obj)->cc.turn_half = (s16) (u16) ((St05RouteActorRec *)obj)->cc.turn_rem / 2;
    }
}

void Stg_route_point_event(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls Stg_route_point_event. Then f44 -= f4C or += f4C (by turn_rem vs turn_half),
 * Actor_move_by_heading, Stg_route_actor_hit_on_contact and the new heading from Bearing_between_svec against route point St05_route_points[point]. */
void Stg_route_turn_advance(StgRec *rec) {
    St05RouteCC *route = &((St05RouteRec *)rec)->route;
    s32 diff;

    diff = rec->f56 - ((St05RouteRec *)rec)->route.heading;
    if (abs(diff) >= 0x800) {
        if (((St05RouteRec *)rec)->route.heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            if (abs(rec->f56 - ((St05RouteRec *)rec)->route.heading) < 0x800 && rec->f56 >= ((St05RouteRec *)rec)->route.heading) {
                rec->f56 = ((St05RouteRec *)rec)->route.heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            if (abs(rec->f56 - ((St05RouteRec *)rec)->route.heading) < 0x800 && rec->f56 <= ((St05RouteRec *)rec)->route.heading) {
                rec->f56 = ((St05RouteRec *)rec)->route.heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        }
    } else if (((St05RouteRec *)rec)->route.heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (rec->f56 <= ((St05RouteRec *)rec)->route.heading) {
            rec->f56 = ((St05RouteRec *)rec)->route.heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (rec->f56 >= ((St05RouteRec *)rec)->route.heading) {
            rec->f56 = ((St05RouteRec *)rec)->route.heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    if (route->turn_rem > route->turn_half) {
        rec->vel_x = rec->vel_x - rec->accel_x; /* NEEDED: caching rec->accel_x in a local changes 9 lines, 424 -> 420 B */
    } else {
        rec->vel_x = rec->vel_x + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)rec);
    route->heading = Bearing_between_svec((SVECTOR *)&rec->pos,
                                          (SVECTOR *)(St05_route_points + route->point * 8)) & 0xFFF;
}

void Cd_enqueue_7_id(u32);
extern u8 St05_route_segment_origins[];

/* Runs on the byte +0xEC (the table index) of the record; the byte +0xEE holds contact masks. Case 2 by state: 0 plays Moji_start_stage_message(0, 0x17)
 * and clears f44, 1 waits for the mask 1 of +0xEE to clear and calls Cd_enqueue_7_id(0x140006), 2 plays Moji_start_stage_message(0, 0x16), 3 sets f09 0,
 * plays sound 0x17C, clears f44, calls Stg_route_aim_point and sets state 0 (states 0, 1 and 3 only with the mask 0x08000000
 * of D_80098A58 clear; states 0 to 2 move the state up by 1).
 * Cases 5, 7 and 10 test the mask 2, 4 and 8 of +0xEE: when it is clear the state goes up by 1, else sound 0x17D plays once (guard +0xEF)
 * and f44 is cleared; with a nonzero state it sets f09 0, plays sound 0x17C if f44 is 0, clears +0xEF, calls Stg_route_aim_point, sets state 0
 * (case 10 then calls Cd_enqueue_7_id(0x140009)). Case 12: state 0 sets the words +0xDC and +0xE0 from Math_distance_3s16_rec on St05_route_segment_origins
 * entries and clears f44, state 1 sets f09 4 with sound 0x17B, then +0xED counts down and at 0 f09 is 1, f4C 0xF, sound 0x17E, state 0.
 * Case 13 steps the record with Actor_move_by_heading while f44 is above 0 (f44 drops by f4C), else it sets f03 1, clears f44, f08, f09 and the
 * state and sets D_800C1B89[0] 0xC and D_800C1B8A[0] 0. Other values set f09 0 and call Stg_route_aim_point.
 * Slot 3 of the route actor's mode table St05_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *obj) {
    St05RouteActorCC *sub = &((St05RouteActorRec *)obj)->cc;
    /* NEEDED (formlint): local `st`: u8 -> u32: 35 differing lines, size 1036 -> 1032 B. */
    /* NEEDED (formlint): local `st`: u8 -> s32: 35 differing lines, size 1036 -> 1032 B. */
    u8 st; /* byte state like the original's; an s32 changes 35 lines (1036 -> 1032 bytes) */

    switch (((St05RouteActorRec *)obj)->cc.point) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                obj->vel_x = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub->contact & 1) && !(D_80098A58 & 0x08000000)) {
                obj->state = st + 1;
                Cd_enqueue_7_id(0x140006);
            }
        } else if (st == 2) {
            Moji_start_stage_message(0, 0x16);
            obj->state = obj->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 0;
                Sound_queue_command_at(0x17C, &obj->pos);
                obj->vel_x = 0;
                Stg_route_aim_point(obj);
                obj->state = 0;
            }
        }
        break;
    case 5: /* cases 5 and 7 keep separate bodies, as in the twin st08 Stg_route_point_event */
        if (!(sub->contact & 2)) {
            obj->state = obj->state + 1;
        } else {
            if (sub->sound_once == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->sound_once = 1;
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            sub->sound_once = 0;
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub->contact & 4)) {
            obj->state = obj->state + 1;
        } else {
            if (sub->sound_once == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->sound_once = 1;
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            sub->sound_once = 0;
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub->contact & 8)) {
            obj->state = obj->state + 1;
        } else {
            if (sub->sound_once == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->sound_once = 1;
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            sub->sound_once = 0;
            Stg_route_aim_point(obj);
            obj->state = 0;
            Cd_enqueue_7_id(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (sub->sound_once == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->sound_once = 1;
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                u32 point;
                obj->state = obj->state + 1;
                Moji_start_stage_message(0, 0x18);
                point = sub->point;
                dist = Math_distance_3s16_rec(St05_route_segment_origins + point * 8, St05_route_segment_origins + 0x10 + point * 8); /* PS1-layout: 8-byte entries */
                sub->dist = dist;
                sub->prev_dist = dist;
                obj->vel_x = 0;
            }
        } else if (obj->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 4;
                Sound_queue_command_at(0x17B, &obj->pos);
                obj->state = obj->state + 1;
            }
        } else {
            if (sub->wait != 0) {
                sub->wait = sub->wait - 1;
            } else {
                obj->f09 = 1;
                obj->accel_x = 0xF;
                Sound_queue_command_at(0x17E, &obj->pos);
                obj->state = 0;
            }
        }
        break;
    case 13:
        if (obj->vel_x > 0) {
            Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
            obj->vel_x = (u16)obj->vel_x - (u16)obj->accel_x;
        } else {
            obj->f03 = 1;
            obj->vel_x = 0;
            obj->f08 = 0;
            obj->f09 = 0;
            obj->state = 0;
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
        break;
    default:
        obj->f09 = 0;
        Stg_route_aim_point(obj);
        break;
    }
}

extern u8 St05_route_segment_targets[];
/* Raises f44 by f4C up to 0x140, lowers f56 by 10 down to 0x800, moves the position with Position_add_rotated_offset (angle f56 + 0x800, distance
 * f44) and calls Stg_route_actor_hit_on_contact. It stores in +0xDC the Math_distance_3s16_rec distance from the position to the St05_route_segment_targets entry at the byte +0xEC
 * (8 bytes an entry). Below 0x25D it stores the distance to the entry before it in +0xDC and +0xE0, sets f09 3, the byte +0xED to 0x3C,
 * the halfword +0xEA to 0x400 and f44 to 0.
 * Slot 4 of the route actor's mode table St05_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    St05RouteActorCC *sub;
    s32 v;

    sub = &((St05RouteActorRec *)r)->cc;
    if (r->vel_x != 0x140) {
        r->vel_x = r->vel_x + (u16)r->accel_x;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    Position_add_rotated_offset((s16 *)&r->pos, (s32 *)&((StgMove *)r)->fix /* three fixed-point words */, r->f56 + 0x800, r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)r);
    v = Math_distance_3s16_rec((u8 *)&r->pos, St05_route_segment_targets + sub->point * 8);
    sub->dist = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St05_route_segment_targets + sub->point * 8 - 8);
        sub->dist = v;
        sub->prev_dist = v;
        r->f09 = 3;
        sub->wait = 0x3C;
        sub->speed = 0x400;
        r->vel_x = 0;
    }
}

void Sce_flag_set(u32 n);
/* If Contact_probe_actor reports a hit on the record, it calls Stage_idx_hit_mask_hp with the record, Stage_idx_damage_hit_mask with the hit and 0x8000,
 * Sce_flag_set(0x30), Sce_flag_set(0x31C) and plays sound 0x17F at the position. */
void Stg_route_actor_hit_on_contact(StgMove *obj) {
    s32 hit;

    s32 Sound_queue_command_at(s32 id, StgPos *pos);

    hit = Contact_probe_actor((u8 *)obj);
    if (hit != 0) {
        Stage_idx_hit_mask_hp(PS1_A(obj)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(hit, 0x8000);
        Sce_flag_set(0x30U);
        Sce_flag_set(0x31CU);
        Sound_queue_command_at(0x17F, &obj->pos);
    }
}

/* For each of the four addresses at +0xCC, +0xD0, +0xD4 and +0xD8, whose target's byte 2 is not 0x33, it clears the mask 1, 2, 4 and 8
 * of the byte +0xEE.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *obj) {
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xCC))[2] != 0x33) { /* PS1-layout */
        ((St05RouteActorRec *)obj)->cc.contact &= 0xFE;
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD0))[2] != 0x33) { /* PS1-layout */
        ((St05RouteActorRec *)obj)->cc.contact &= 0xFD;
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD4))[2] != 0x33) { /* PS1-layout */
        ((St05RouteActorRec *)obj)->cc.contact &= 0xFB;
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD8))[2] != 0x33) { /* PS1-layout */
        ((St05RouteActorRec *)obj)->cc.contact &= 0xF7;
    }
}

extern u32 St05_facing_actor_handlers[];

/* Per-frame step of a stage effect: saves the previous position, rotation and fixed-point position, runs the handler St05_facing_actor_handlers[f08],
 * rebuilds the matrix at +0x8C from the angles at +0x54 scaled to 0x200 on every axis and copies the position to +0xAC. Mask 1 of f00
 * calls Hit_queue_test (1, -1, 0x20000008), mask 2 calls Shadow_queue_actor (0x104, 0x200, 1).
 * Kind 1 of the two-entry kind table St05_route_and_facing_actor_kinds (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *obj) {
    s32 scale_words[3];
    StgMove *m = (StgMove *)obj;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, St05_facing_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    RotMatrixYXZ((SVECTOR *)&m->rot, &((St05ModelRec *)obj)->mtx);
    scale_words[0] = 0x200;
    scale_words[1] = 0x200;
    scale_words[2] = 0x200;
    ScaleMatrix(&((St05ModelRec *)obj)->mtx, (VECTOR *)scale_words);
    ((St05ModelRec *)obj)->pos_copy = m->pos;
    if (((StgRec *)obj)->f00 & 1) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x20000008);
    }
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x104, 0x200, 1);
    }
}

/* Set-up of a stage object. It copies the position to +0xAC, clears f54, f58, the words +0x44, +0x48, +0x64 and +0x74 and f70, sets the
 * mask 6 in f00, calls Table_lookup_entry_stage, sets +0x78 and f10 to the addresses of St05_route_and_facing_collision_bounds and St05_route_and_facing_reach_box, f08 to 3 when f0D is not 0
 * else 1, the state to 0 and fB4 to 0x808080.
 * Slot 0 of the facing actor's f08 table St05_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request). */
void Stg_facing_actor_init(StgRec *obj) {
    /* the four clears at +0x44, +0x48, +0x64, +0x74 are word stores over the halfword/byte fields; narrower stores covering the same bytes grow the function 184 -> 200 bytes */
    ((St05ModelRec *)obj)->pos_copy = obj->pos;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->f78 = (s32)PS1_A(St05_route_and_facing_collision_bounds);
    obj->f10 = (s32)PS1_A(St05_route_and_facing_reach_box);
    if (obj->f0D != 0) {
        obj->f08 = 3;
    } else {
        obj->f08 = 1;
    }
    obj->state = 0;
    obj->fB4 = 0x808080;
}

extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, Player_post_request is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (*(s8 *)&Game_stage == STAGE_CARDON_FOREST_FLUTTER) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if (((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    Player_post_request((s32)PS1_A(Player_work), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                /* the mask is needed: without `& 0xFF` the function differs (1 differing line) */
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if ((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

/* By state. 0 adds 1 to the state, clears the words +0x44 and +0x48 and continues as state 1. 1 waits for the player's f184 to hold this
 * record's address, then calls Player_post_request with the position, 0, 0 and f0C and adds 1 to the state. 2 sets the state back to 1 when
 * D_800987B0[0] is 0.
 * Slot 3 of the facing actor's f08 table (the second entry of St05_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
void Stg_facing_actor_select_request(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 state_byte = obj->state;
    /* NEEDED (formlint): mask `& 0xFF` removed: 10 differing lines, size 188 -> 184 B. */
    s32 state = state_byte & 0xFF;

    switch (state) {
    case 0:
        obj->state = state_byte + 1;
        STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
        STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(obj)) {
            Player_post_request((s32)PS1_A(&obj->pos), 0, 0, obj->f0C);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            obj->state = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_10C_free_4474(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Returns whether Chase_step_toward_player(record + 0xCC, record) is nonzero. */
s32 Stg_hoverer_chase_step_nonzero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) != 0;
}

/* Returns whether Chase_step_toward_player(record + 0xCC, record) is zero. */
s32 Stg_hoverer_chase_step_zero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) == 0;
}

/* Set-up of a stage object. It sets the mask 6 in f00, calls Table_lookup_entry_stage, sets +0x78 to the address of St05_hoverer_ground_probe_vector, f74 to 1 and f0C, f44
 * to 0, f56 and fDC to rand() & 0xFFF, fB4 to 0x808080, fE4 to 0x02000000, fE8 and fEC to 0 and calls Chase_init on the sub-record at +0xCC
 * (1, -0x60). Record_height_probe gives a height h that is stored in fDE; if pos.y is greater than h - 0x82 (signed), pos.y is set to h - 0x82 and fE0 to 0x82,
 * else fE0 is pos.y - h. The halfword +0xE2 is set to -0x82 and f08 goes up by 1. */
/* Initializes animation and motion, clamps the height against ground minus 0x82 and seeds the sub-record.
 * The object kind and motion table are unidentified, so their offset names stay. */
void Stg_hoverer_init(StgRec *rec) {
    s32 ground_height;
    StgSubCC *sub;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->f78 = PS1_A(St05_hoverer_ground_probe_vector);
    rec->f74 = 1;
    rec->f0C = 0;
    rec->vel_x = 0;
    rec->f56 = rand() & 0xFFF;
    sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout; small Q5 (2026-11-11): one pass plus the f16 store. */
    rec->fB4 = 0x808080;
    rec->fE4 = 0x02000000;
    Chase_init((u8 *)sub, 1, -0x60);
    rec->fEC = 0;
    rec->fE8 = 0;
    rec->fDC = rand() & 0xFFF;
    ground_height = Record_height_probe((u8 *)rec);
    rec->fDE = ground_height;
    if ((s16)ground_height - 0x82 < rec->pos.y) { /* NEEDED: signed return halfword (sll/sra 16); removing (s16): 13 lines, 256 -> 244 B. */
        rec->pos.y = ground_height - 0x82;
        rec->fE0 = 0x82;
    } else {
        rec->fE0 = rec->pos.y - ground_height;
    }
    sub->f16 = -0x82;
    rec->f08++;
}

s32 Stg_hoverer_chase_step_nonzero(u8 *record_bytes);
/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; Position_add_rotated_offset moves the object and, while Contact_move_actor reports no hit, the height Record_height_probe returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and Math_round_fixed_to_s16 rounds the position.
 * The same function as st0e's Stg_hoverer_idle (identical asm: tools/families.py). */
void Stg_hoverer_idle(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (Stg_hoverer_chase_step_nonzero((u8 *)r) != 0) {
        r->f09 = 1;
        r->vel_y = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->vel_x -= 5;
    if (r->vel_x < 0) {
        r->vel_x = 0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->vel_x, 0, 0);
    if (Contact_move_actor((u8 *)r) == 0) {
        h = Record_height_probe((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                sub->f12 += 0xA;
            } else {
                sub->f12 -= 0xA;
            }
        } else {
            sub->f12 = h;
        }
        r->f20 = ((u32)(sub->f12 + sub->f14) << 16) + (u32)(rsin(sub->f10) * 0x190);
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    }
}

s32 Map_reflect_collision_heading(u16 *angle, s32 flags);
/* Steps the record's vertical offset and movement while turning f56.
 * f66 turns toward the player; Contact_move_actor supplies collision flags.
 * Without a collision, the saved height approaches the floor probe; otherwise
 * Map_reflect_collision_heading updates f66. The object identity is unknown. */
/* The same function in st03 (func_801125F8), st0e (func_8010714C), st14 (func_801115E0), st1a (func_80120950) is in other files (refused as a frame sibling 2026-11-07). */
/* FAKEMATCH(frame-pad): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x20..0x2F (unused pad locals, refused 2026-11-03; no same-file frame sibling covers the gap, refused 2026-11-07) */
void Stg_hoverer_chase_player(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 floor_height_bits; /* the floor height as a halfword: the asm compares and stores its low 16 bits */
    s16 height_delta; /* the height difference narrowed to 16 bits, as the asm tests it */
    s32 collision_flags;
    s32 velocity_step;
    s16 limit;
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR here; /* written, never read: the original stores the position words' high halves at sp+0x18 */
    s32 pad[4]; /* never read or written: the frame bytes sp+0x20..0x2F */

    if (Stg_hoverer_chase_step_zero((u8 *)rec) != 0) {
        rec->f09 = 0;
    }
    rec->fDC += 0x22;
    rec->f20 = (u32)(rec->fDE + rec->fE0) << 16;
    velocity_step = 5;
    if ((s32)((u32)pl->fix.y - rec->f20) < 0) {
        velocity_step = -5;
    }
    rec->vel_y = rec->vel_y + velocity_step;
    if (rec->vel_y >= 0 ? rec->vel_y > 0xA0 : -rec->vel_y > 0xA0) {
        if (rec->vel_y > 0) {
            rec->vel_y = 0xA0;
        } else {
            rec->vel_y = -0xA0;
        }
    }
    sub->f14 += rec->vel_y >> 4;
    limit = sub->f16;
    if (sub->f14 > limit) {
        sub->f14 = limit;
        rec->vel_y = 0;
    }
    rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
    rec->f20 += (u32)(rsin(sub->f10) * 0x190);
    rec->f56 = (rec->f56 + 0x14) & 0xFFF;
    here.vx = ((StgMove *)rec)->fix.x >> 16;
    here.vy = ((StgMove *)rec)->fix.y >> 16;
    here.vz = ((StgMove *)rec)->fix.z >> 16;
    rec->f66 = (rec->f66 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f66, 0x20)) & 0xFFF;
    rec->vel_x += 5;
    if (rec->vel_x > 0xA0) {
        rec->vel_x = 0xA0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, rec->f66, rec->vel_x, 0, 0);
    collision_flags = Contact_move_actor((u8 *)rec);
    if (collision_flags == 0) {
        floor_height_bits = Record_height_probe((u8 *)rec);
        if ((s16)floor_height_bits != sub->f12) {
            height_delta = floor_height_bits - sub->f12;
            if (height_delta >= 0 ? height_delta >= 0xB : -height_delta >= 0xB) {
                if (height_delta >= 0) {
                    sub->f12 += 0xA;
                } else {
                    sub->f12 -= 0xA;
                }
            } else {
                sub->f12 = floor_height_bits;
            }
            rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
            rec->f20 += (u32)(rsin(sub->f10) * 0x190);
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        }
    } else {
        Map_reflect_collision_heading((u16 *)&rec->f66, collision_flags);
    }
}

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (Position_add_rotated_offset). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and Stage_pickup_drop_first is told of r and its position. Contact_move_actor runs on r every frame.
 * The same function as st03's Stg_hoverer_spin_then_release (identical asm: tools/families.py). */
void Stg_hoverer_spin_then_release(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->rot_x = r->rot_x + 0x190;
        Position_add_rotated_offset((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x42;
            fx->pos = r->pos;
        }
        r->f08 = 2;
        Stage_pickup_drop_first(r, &r->pos);
    }
    Contact_move_actor((u8 *)r);
}

s32 Math_heading_xz(s32, s32, s32, s32);
extern u32 St05_hoverer_mode_handlers[];

/* Per-frame step of a stage object. When fE8 is nonzero: the mask 0x20000000 sets f0C 1, f09 2 and f66 from Math_heading_xz(0, 0, fF0, fF4); the
 * mask 0x02000000 sets f09 2; the mask 0x08000000 together with a nonzero low 24 bits sets f09 2. It then runs the handler St05_hoverer_mode_handlers[f09], registers
 * the record with Nearobj_append_single (0x20 and the position at +0x14) and clears the word +0xE8. */
void Stg_hoverer_step(StgRec *obj) {
    u32 hit_flags;
    u8 *sub_bytes;

    hit_flags = obj->fE8;
    sub_bytes = (u8 *)obj + 0xCC; /* PS1-layout */
    if (hit_flags != 0) {
        if (hit_flags & 0x20000000) {
            obj->f0C = 1;
            obj->f09 = 2;
            obj->f66 = Math_heading_xz(0, 0, *(s16 *)&obj->fF0, *(s16 *)&obj->fF4); /* PS1-layout */
        }
        if (obj->fE8 & 0x02000000) {
            obj->f09 = 2;
        }
        hit_flags = obj->fE8;
        if ((hit_flags & 0x08000000) && (hit_flags & (~0U >> 8))) {
            obj->f09 = 2;
        }
    }
    PS1_FN(StgFn, St05_hoverer_mode_handlers[obj->f09])(obj);
    /* PS1-layout: record views use the explicit byte offsets below. */
    Nearobj_append_single((u8 *)obj + 0x14, 0x20, 0, 0x8000, obj->f01, sub_bytes + 0x1C, 0x04080000, 0x800000, 0);
    *(u32 *)(sub_bytes + 0x1C) = 0; /* PS1-layout */
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_10C_free_4C8C(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St05_hoverer_handlers[];

/* Per-frame step of a scaled stage object (kind unknown): saves the previous position, rotation and fixed-point position, runs the mode handler St05_hoverer_handlers[f08], then
 * rebuilds the object's matrix from scratch: the scale (the halfword at +0xE6 in all three axes) times the rotation from the angles at +0x54, with the position
 * copy at +0xAC; draws it (Shadow_queue_at_ground) when bit 2 of the flags is set. `ident` is the stack copy of an identity matrix the rotation is built in. */
void Stg_hoverer_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    MATRIX *orient;
    s32 size;
    s32 ident[8];

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St05_hoverer_handlers[obj->f08])(obj);
    ((St05ModelRec *)obj)->pos_copy = ((StgMove *)obj)->pos;
    orient = &((St05ModelRec *)obj)->mtx;
    size = ((StgRecPosHalves *)obj)->fE4_hi; /* PS1-layout */
    obj->f8C = 0x1000;
    obj->f90 = 0;
    obj->f94 = 0x1000;
    obj->f98 = 0;
    obj->f9C = 0x1000;
    obj->fA0 = 0;
    ((St05ModelRec *)obj)->mtx.t[1] = 0;
    obj->fA8 = 0;
    *(s32 *)((u8 *)obj + 0x100) = size; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0xFC) = size; /* PS1-layout */
    obj->fF8 = size;
    ScaleMatrix(orient, (VECTOR *)((u8 *)obj + 0xF8)); /* PS1-layout */
    ident[0] = 0x1000;
    ident[1] = 0;
    ident[2] = 0x1000;
    ident[3] = 0;
    ident[4] = 0x1000;
    ident[5] = 0;
    ident[6] = 0;
    ident[7] = 0;
    RotMatrix((SVECTOR *)&((StgMove *)obj)->rot, (MATRIX *)ident);
    MulMatrix(orient, (MATRIX *)ident);
    if (obj->f00 & 2) {
        Shadow_queue_at_ground((u8 *)&((St05ModelRec *)obj)->pos_copy, 0x30, 0x200, obj->f56);
    }
}

/* St05_build_scaled_rotation_matrix: builds the matrix at +0x8C of the record with RotMatrixYXZ from the angles at +0x54,
 * then scales it by scale on all three axes (callers: St05_init_actor_at_floor, St05_step_slot_actor_tumble, ...). */
void St05_build_scaled_rotation_matrix(u8 *record_bytes, s16 scale) {
    VECTOR sc;

    RotMatrixYXZ((SVECTOR *)&((StgMove *)record_bytes)->rot, &((St05ModelRec *)record_bytes)->mtx);
    sc.vx = scale;
    sc.vy = scale;
    sc.vz = scale;
    ScaleMatrix(&((St05ModelRec *)record_bytes)->mtx, &sc);
}

/* Snaps the actor to the floor and stores the starting pose.
 * Resets motion, registers the actor, and enters the next state. */
void St05_init_actor_at_floor(StgRec *rec) {
    s32 fixed_x;
    s32 fixed_z;
    s32 floor_y;
    s32 fixed_y;

    rec->f00 |= 6;
    fixed_x = (s32)((u32)((StgMove *)rec)->pos.x << 16);
    ((StgMove *)rec)->fix2.x = fixed_x;
    ((StgMove *)rec)->fix.x = fixed_x;
    fixed_z = (s32)((u32)((StgMove *)rec)->pos.z << 16);
    ((StgMove *)rec)->fix2.z = fixed_z;
    ((StgMove *)rec)->fix.z = fixed_z;
    floor_y = Record_height_probe((u8 *)rec);
    ((StgMove *)rec)->pos.y = floor_y;
    fixed_y = (s32)((u32)floor_y << 16);
    ((StgMove *)rec)->fix2.y = fixed_y;
    ((StgMove *)rec)->fix.y = fixed_y;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((St05ModelRec *)rec)->pos_copy = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->rot.x = 0;
    STG_SET_HALF_PAIR(rec->rot_z, rec->f5A, 0, 0);
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    St05_build_scaled_rotation_matrix((u8 *)rec, 0x200);
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: byte view beginning at record offset +0x03 */
    rec->fB4 = 0x808080;
    rec->f08 = rec->f08 + 1;
}

/* Uses the entry Nearobj_lookup_id(f0E). While f03 is below 4 (unsigned): fB4 is 0x404040 when the entry's byte +0xC is below f0F (both
 * signed), 0x808080 when it is above, and a grey that varies with the halfword at scratchpad offset 2 when equal; then Hit_queue_test(rec, 1, -1, 0)
 * and return. Otherwise, if the word fBC has the mask 0x22000000, it plays sound 0x168 at the player's position, sets the entry's byte +0xD
 * to 0x1E, f09 to 0 and adds 1 to f08; else it registers the record with Nearobj_append_single (position y lowered by 0x32, 0x32, 0, 0x8000, f01,
 * the word +0xBC, 0x08800000, 0, 0x80) and clears the word fBC. */
void St05_step_slot_brightness_or_volume(StgRec *obj) {
    StgPos effect_pos;
    u8 *ent;
    /* NEEDED (formlint): local `c`: u8 -> u32: 13 differing lines. */
    /* NEEDED (formlint): local `c`: u8 -> s32: 13 differing lines. */
    u8 c; /* narrow local: the brightness byte, masked to 0xFF as the asm does (andi 0xFF) */

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    ent = Nearobj_lookup_id((s8)obj->f0E);
    if (obj->f03 < 4U) {
        /* NEEDED (formlint): cast `(s8)` removed (expression): 14 differing lines, size 392 -> 400 B. */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 12 differing lines, size 392 -> 400 B. */
        if ((s8)ent[0xC] < (s8)obj->f0F) { /* PS1-layout */
            obj->fB4 = 0x404040;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 21 differing lines, size 392 -> 396 B. */
        } else if ((s8)ent[0xC] == (s8)obj->f0F) { /* PS1-layout */
            /* NEEDED (formlint): local `t`: u16 -> u32: 1 differing line. */
            u16 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
            c = (t & 0x10) ? (((t & 0xF) * 8) | 0x80) : (-0x10 - ((t & 0xF) * 8));
            obj->fB4 = c | ((u32)c << 8) | ((u32)c << 0x10);
        } else {
            obj->fB4 = 0x808080;
        }
        Hit_queue_test((u8 *)obj, 1, -1, 0);
        return;
    }
    if (((StgRecWords *)obj)->wBC /* PS1-layout */ & 0x22000000) {
        Sound_queue_command_at(0x168, &((PL_WORK *)Player_work)->pos);
        ent[0xD] = 0x1E; /* PS1-layout */
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
        return;
    }
    effect_pos = *(StgPos *)((u8 *)obj + 0x14) /* PS1-layout */;
    effect_pos.y -= 0x32;
    Nearobj_append_single((u8 *)&effect_pos, 0x32, 0, 0x8000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */, 0x08800000, 0, 0x80);
    ((StgRecWords *)obj)->wBC /* PS1-layout */ = 0;
}

/* Mode 0 of St05_slot_actor_launch_mode_handlers (before St05_step_slot_actor_tumble): launches the actor: 0x600 against the player's heading (sine and cosine negated) and
 * upwards (f46 = -0x640; negative Y is up), twice as far horizontally in the cases below.
 * State step: sets the object's offset (f44, f46, f48) from the player's heading (rot.y): 0x600 times its sine and cosine as 4.12 values, negated, and f46 = -0x640; f4E = 0x80.
 * The two horizontal offsets are doubled when flag 0x20000000 of the word at +0xBC is set or the halfword at the player's +0x44 is 0x259 or more. Advances f09. */
void St05_step_slot_actor_launch(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    obj->vel_z = -(rcos(pl->rot.y) * 0x600) >> 12;
    obj->vel_x = -(rsin(pl->rot.y) * 0x600) >> 12;
    obj->vel_y = -0x640;
    obj->accel_y = 0x80;
    if ((((StgRecWords *)obj)->wBC /* PS1-layout */ & 0x20000000) || *(s16 *)&pl->ang.x /* PS1-layout: the low halfword */ >= 0x259) {
        obj->vel_x = (u16)obj->vel_x << 1;
        obj->vel_z = (u16)obj->vel_z << 1;
    }
    obj->f09++;
}

/* Spins and moves the launched actor with vertical acceleration.
 * Copies its position to the rendering work area, then advances the
 * actor and clears motion when the collision routine reports a hit. */
void St05_step_slot_actor_tumble(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    ((StgMove *)rec)->rot.x = ((StgMove *)rec)->rot.x + 0x200;
    ((StgMove *)rec)->rot.y = ((StgMove *)rec)->rot.y + 0x100;
    St05_build_scaled_rotation_matrix((u8 *)rec, 0x200);
    /* Caching rec->vel_y: formlint 12 differing lines, size 344 -> 340 B. */
    rec->vel_y = rec->vel_y + rec->accel_y;
    ((StgMove *)rec)->fix.x = ((StgMove *)rec)->fix.x + (s32)((u32)rec->vel_x << 12);
    ((StgMove *)rec)->fix.z = ((StgMove *)rec)->fix.z + (s32)((u32)rec->vel_z << 12);
    ((StgMove *)rec)->fix.y = ((StgMove *)rec)->fix.y + (s32)((u32)rec->vel_y << 12);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    ((St05ModelRec *)rec)->pos_copy = ((StgMove *)rec)->pos;
    if (Contact_move_actor((u8 *)rec) != 0) {
        rec->vel_x = 0;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->f08 = rec->f08 + 1;
    }
}

extern u32 St05_slot_actor_launch_mode_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_slot_actor_launch_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St05_dispatch_slot_actor_launch_phase(StgRec *obj) {
    PS1_FN(StgFn, St05_slot_actor_launch_mode_handlers[obj->f09])(obj);
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_10C_free_5390(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St05_slot_actor_handlers[];

/* Dispatch by f08 through St05_slot_actor_handlers.
 * The handlers place the slot actor at the floor, adjust brightness or volume, run the launch phase and defer release. */
void St05_dispatch_slot_actor_state(StgRec *obj) {
    PS1_FN(StgFn, St05_slot_actor_handlers[obj->f08])(obj);
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family: eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    /* PS1-layout: byte counter at +8 of an unidentified record */
    record_bytes[8]++;
}

/* Clears the player flag and starts this actor at the player pose.
 * Registers the temporary class before assigning its running class. */
void St05_init_actor_at_player_position(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgMove *movement = (StgMove *)actor;

    player->f00 &= 0xFD;
    movement->pos = player->pos;
    actor->f00 |= 6;
    ((St05ModelRec *)actor)->pos_copy = movement->pos;
    movement->rot.x = 0;
    STG_SET_HALF_PAIR(actor->rot_z, actor->f5A, 0, 0);
    movement->ang.x = 0;
    movement->ang.y = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    STG_SET_BYTE_QUAD(actor->f70, actor->f71, actor->f72, actor->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f74, actor->f75, actor->f76, actor->f77, 0, 0, 0, 0);
    STG_SET_HALF_PAIR(actor->fBC, actor->fBE, 0, 0);
    movement->fix2.x = (u32)(s32)movement->pos.x << 16;
    movement->fix.x = movement->fix2.x;
    movement->fix2.y = (u32)(s32)movement->pos.y << 16;
    movement->fix.y = movement->fix2.y;
    movement->fix2.z = (u32)(s32)movement->pos.z << 16;
    movement->fix.z = movement->fix2.z;
    St05_build_scaled_rotation_matrix((u8 *)actor, 0x100);
    actor->f02 = 4;
    Table_lookup_entry_stage((u8 *)actor, (u8 *)actor + 3); /* PS1-layout */
    actor->f02 = 0x1F;
    actor->fB4 = 0x808080;
    actor->f08 += 1;
}

/* Mode 2 of St05_player_following_actor_handlers (after St05_init_actor_at_player_position): the actor follows the player's pose every frame.
 * Copies the player's rotation and position to the record, calls St05_build_scaled_rotation_matrix(rec, 0x100), sets both fixed-point positions from pos shifted
 * left by 16, copies pos to +0xAC and calls Shadow_queue_actor(rec, 0x30, 0x200, 0). */
void St05_step_actor_follow_player_pose(StgRec *rec) {
    u8 *record_bytes = (u8 *)rec;
    StgMove *m = (StgMove *)rec;
    PL_WORK *pl = (PL_WORK *)Player_work;

    m->rot = pl->rot;
    m->pos = pl->pos;
    St05_build_scaled_rotation_matrix(record_bytes, 0x100);
    m->fix.x = m->fix2.x = (u32)(s32)m->pos.x << 16;
    m->fix.y = m->fix2.y = (u32)(s32)m->pos.y << 16;
    m->fix.z = m->fix2.z = (u32)(s32)m->pos.z << 16;
    ((St05ModelRec *)record_bytes)->pos_copy = m->pos;
    Shadow_queue_actor(record_bytes, 0x30, 0x200, 0);
}

extern u32 St05_player_following_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_player_following_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St05_dispatch_player_following_actor(StgRec *obj) {
    PS1_FN(StgFn, St05_player_following_actor_handlers[obj->f08])(obj);
}

extern u32 St05_f0C_handlers_a[];

/* ObjCallR handler (objhdr.h; word 0x1F of St05_pool_60_handlers), no result: runs the handler that the table St05_f0C_handlers_a holds at f0C. */
void St05_dispatch_f0C_handler_a(ObjHdr *h) {
    PS1_FN(StgFn, St05_f0C_handlers_a[((StgRec *)h)->f0C])((StgRec *)h);
}

extern u32 St05_hit_spin_actor_handlers[];
typedef void StgFnA(StgRec *, u32);

/* Slot 34 of the object call table St05_pool_60_handlers: the per-frame update of the hit-spin actor (Stg_hit_spin_step is mode 1 of its table).
 * Copies the fixed-point position to fix2, f28 to f40, and saves pos2 and rot2, runs the handler St05_hit_spin_actor_handlers[f08] and clears
 * the word +0xBC. */
void St05_update_hit_spin_actor(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->fix2.x = ((StgMove *)obj)->fix.x;
    ((StgMove *)obj)->fix2.y = ((StgMove *)obj)->fix.y;
    ((StgMove *)obj)->fix2.z = ((StgMove *)obj)->fix.z;
    obj->f40 = obj->f28;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St05_hit_spin_actor_handlers[obj->f08])(obj);
    ((StgRecWords *)obj)->wBC = 0; /* PS1-layout: fBC and fBE */
}

extern u16 St05_placed_model_x_positions[];
extern u16 St05_placed_model_y_positions[];
extern u16 St05_placed_model_z_positions[];

/* St05_init_placed_model_actor, entry 0 of St05_hit_spin_actor_handlers: places a model object at its table position (entry f03 of St05_placed_model_x_positions)
 * on the ground, builds its scaled model matrix and hands it to the next mode (f08 = 1). */
/* Set-up of a stage record from the table entry f03 (8 bytes an entry) of the halfwords St05_placed_model_x_positions, St05_placed_model_y_positions and St05_placed_model_z_positions: they give pos.x,
 * pos.y and pos.z; f1C, f20 and f24 are those shifted left by 16 (the y word from the table's y), then pos.y is replaced by Map_ground_height. It sets
 * the mask 6 in f00, f4C to 0x10, f64 to 0x40, clears f44-f4E, f50, f54, f58, fCC and f78, copies pos to +0xAC, builds the matrix at +0x8C (RotMatrix
 * of the angles at +0x54, scaled by 0x200), sets fB4 to 0x808080, calls Table_lookup_entry_stage, sets f08 to 1 and f09, state and f0B to 0. */
void St05_init_placed_model_actor(StgRec *obj) {
    VECTOR sc;
    MATRIX *matrix;
    u32 initial_z;

    obj->f00 |= 6;
    /* NEEDED (formlint): reread `obj->f03` x3 cached in a new local of the field's own type: 10 differing lines,
     * size 348 -> 340 B. */
    obj->pos.x = St05_placed_model_x_positions[obj->f03 * 4];
    obj->pos.y = St05_placed_model_y_positions[obj->f03 * 4];
    initial_z = St05_placed_model_z_positions[obj->f03 * 4];
    obj->f1C = (s32)((u32)obj->pos.x << 0x10);
    obj->accel_x = 0x10;
    obj->f64 = 0x40;
    obj->vel_z = 0;
    obj->vel_y = 0;
    obj->vel_x = 0;
    obj->f50 = 0;
    obj->accel_y = 0;
    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->fCC = 0;
    obj->f78 = 0;
    obj->pos.z = initial_z;
    obj->f20 = (s32)((u32)obj->pos.y << 0x10);
    obj->f24 = (s32)((u32)obj->pos.z << 0x10);
    /* NEEDED (formlint): reread `obj->pos` x2 cached in a new local of the field's own type: 23 differing lines,
     * size 348 -> 380 B. */
    obj->pos.y = Map_ground_height((s16 *)&obj->pos);
    ((St05ModelRec *)obj)->pos_copy = obj->pos;
    matrix = &((St05ModelRec *)obj)->mtx;
    RotMatrix((SVECTOR *)&((StgMove *)obj)->rot, matrix);
    sc.vx = 0x200;
    sc.vy = 0x200;
    sc.vz = 0x200;
    ScaleMatrix(matrix, &sc);
    obj->fB4 = 0x808080;
    /* PS1-layout: record views use the explicit byte offsets below. */
    Table_lookup_entry_stage((u8 *)obj, (u8 *)obj + 3);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->state = 0;
    obj->f0B = 0;
}


void Scene_add_fade_step(s32);
/* Mode 1 of the hit-spin actor (St05_hit_spin_actor_handlers[1], run by St05_update_hit_spin_actor): runs its mode handler, then counts hits from its
 * hit-status word (spin up, a sound from St05_hit_spin_message_ids/St05_hit_spin_alt_message_ids, the life count f0C) and the player's touch (|dy| < 0x10, the cooldown
 * f0E); moves it, rebuilds its matrix with the spin added to its heading, draws it and links its collision effect (Nearobj_append_single),
 * then clears the hit-status word. The actor's identity in the game and the sound tables' entries are not known. */
extern u32 St05_hit_spin_mode_handlers[];
extern u8 St05_hit_spin_message_ids[], St05_hit_spin_alt_message_ids[];
extern u16 St05_hit_spin_turn_steps[];
void Stg_dispatch_f0B_handler(StgRec *);
void St05_dispatch_f0C_handler_b(StgRec *);
typedef void St05HitStep(StgRec *);
/* The actor's coordinate block at +0x88: a flag word, its matrix and the saved position. */
typedef struct St05Coord {
    u32 flag;
    MATRIX matrix;
    StgPos saved;
} St05Coord;
PS1_LAYOUT(St05Coord, 0x2C);
STATIC_ASSERT(STG_OFF(St05Coord, matrix) == 4, st05coord_off_matrix);
STATIC_ASSERT(STG_OFF(St05Coord, saved) == 0x24, st05coord_off_saved);
/* The record Stg_hit_spin_step steps, typed for the areas it reaches as a whole (PS1-layout): the rotation (rot_x, f56, rot_z, f5A
 * of StgRec as one SVECTOR for RotMatrixYXZ), the coordinate block and the hit-status word (StgRec fBC/fBE as one word). */
typedef struct St05SpinRec {
    u8 pad00[0x54];
    SVECTOR rot;     /* 0x54 */
    u8 pad5C[0x2C];
    St05Coord coord; /* 0x88 */
    u8 padB4[0x8];
    struct {
        u32 status;  /* 0xBC: the hit status (0x08000000 hit, 0x20000000 ignored, 0x02000000 touched) over a 24-bit amount */
        s32 f04;     /* 0xC0: the word after it, which Nearobj_append_single also reads and writes through the area it is given */
    } hit;           /* 0xBC: the area Nearobj_append_single links the collision effect to */
} St05SpinRec;
PS1_LAYOUT(St05SpinRec, 0xC4);
STATIC_ASSERT(STG_OFF(St05SpinRec, rot) == 0x54, st05spinrec_off_rot);
STATIC_ASSERT(STG_OFF(St05SpinRec, coord) == 0x88, st05spinrec_off_coord);
STATIC_ASSERT(STG_OFF(St05SpinRec, hit) == 0xBC, st05spinrec_off_hit);
STATIC_ASSERT(sizeof(((St05SpinRec *)0)->hit) == 8, st05spinrec_hit_size);
#ifdef NON_MATCHING
void Stg_hit_spin_step(StgRec *obj) {
    St05Coord *coord;
    PL_WORK *player;
    StgPos effectPos;
    VECTOR scale;
    u32 hit;
    u32 spin;
    u32 decay;
    s32 delta;
    s8 cooldown; /* NEEDED: as s32, 24 differing lines (976 B) */
    s8 phase;    /* NEEDED: as s32, 29 differing lines */
    s8 count;    /* NEEDED: as s32, 32 differing lines (976 B) */
    u16 heading; /* NEEDED: as u32 or s32, 7 differing lines (976 B) */

    PS1_FN(St05HitStep, St05_hit_spin_mode_handlers[obj->f09])(obj);
    player = (PL_WORK *)Player_work;
    coord = &((St05SpinRec *)obj)->coord; /* the record typed for the three areas it reaches as a whole ([M34]) */
    if (obj->f0B != 0 && obj->f03 == 0) {
        Stg_dispatch_f0B_handler(obj);
        St05_dispatch_f0C_handler_b(obj);
    } else {
        hit = ((St05SpinRec *)obj)->hit.status;
        if ((hit & 0x28000000) == 0x08000000 && (hit & 0x00FFFFFF) != 0) {
            obj->fCC = (u32)obj->fCC + 0x100;
            if (!(D_80098A58 & 0x08000000)) {
                s32 sound;

                if (obj->f03 == 0) {
                    phase = obj->f0F;
                    count = obj->f0C - 1;
                    sound = St05_hit_spin_message_ids[phase];
                    obj->f0C = count;
                    obj->f0F = (phase + 1) % 6;
                    if (count == 0) {
                        sound = 0;
                        obj->rot_z = 0;
                        obj->f0B = 1;
                    }
                } else {
                    phase = obj->f0F;
                    sound = St05_hit_spin_alt_message_ids[phase];
                    obj->f0F = (phase + 1) % 4;
                    Scene_add_fade_step(0x1C);
                }
                if (sound != 0) Moji_start_stage_message(0, sound);
            }
        }
        cooldown = obj->f0E;
        if (cooldown == 0) {
            if (((St05SpinRec *)obj)->hit.status & 0x02000000) {
                delta = player->pos.y - obj->pos.y;
                if ((delta < 0 ? -delta : delta) < 0x10) {
                    if (obj->f03 == 0 && (obj->f0C = obj->f0C - 1) == 0) {
                        obj->rot_z = 0;
                        obj->f0B = 1;
                    } else {
                        obj->f0E = 0x18;
                    }
                    Sound_queue_command_at(0x189, &obj->pos);
                }
            }
        } else {
            if (cooldown >= 9) {
                obj->f56 = obj->f56 + St05_hit_spin_turn_steps[cooldown & 7];
                St05_spawn_timed_offset_effect(obj, 0);
            }
            obj->f0E--;
        }
    }
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    coord->saved = obj->pos;
    heading = obj->f56;
    obj->f56 = heading + ((u32)obj->fCC & 0xFFF);
    RotMatrixYXZ(&((St05SpinRec *)obj)->rot, &coord->matrix);
    scale.vz = scale.vy = scale.vx = 0x200;
    ScaleMatrix(&coord->matrix, &scale);
    decay = (s32)obj->f64;
    spin = obj->fCC;
    obj->fCC = decay < spin ? spin - decay : 0;
    obj->f56 = heading;
    Hit_queue_test((u8 *)obj, 1, -1, 0x01000008);
    heading = obj->f56;
    effectPos = obj->pos;
    effectPos.y -= 0x50;
    /* Both library calls occur in the original path; their results are unused. The original also reloads and stores
     * effectPos.x and .z around them; no device-free C form reproduces that, so this body stays FUNCTIONAL. */
    rsin((s16)heading);
    rcos((s16)heading);
    Nearobj_append_single((u8 *)&effectPos, 0x80, 0, 0x8000, obj->f01,
                 (u8 *)&((St05SpinRec *)obj)->hit, 0x08880000, 0, 0x80);
    ((St05SpinRec *)obj)->hit.status = 0;
}
#else
/* PS1EXACT(M1 D2): cancelling updates retain both coordinate reloads and stores. */
void Stg_hit_spin_step(StgRec *obj) {
    St05Coord *coord;
    PL_WORK *player;
    StgPos effectPos;
    VECTOR scale;
    u32 hit;
    u32 spin;
    u32 decay;
    s32 delta;
    s8 cooldown; /* NEEDED: as s32, 24 differing lines (976 B) */
    s8 phase;    /* NEEDED: as s32, 29 differing lines */
    s8 count;    /* NEEDED: as s32, 32 differing lines (976 B) */
    u16 heading; /* NEEDED: as u32 or s32, 7 differing lines (976 B) */

    PS1_FN(St05HitStep, St05_hit_spin_mode_handlers[obj->f09])(obj);
    player = (PL_WORK *)Player_work;
    coord = &((St05SpinRec *)obj)->coord; /* the record typed for the three areas it reaches as a whole ([M34]) */
    if (obj->f0B != 0 && obj->f03 == 0) {
        Stg_dispatch_f0B_handler(obj);
        St05_dispatch_f0C_handler_b(obj);
    } else {
        hit = ((St05SpinRec *)obj)->hit.status;
        if ((hit & 0x28000000) == 0x08000000 && (hit & 0x00FFFFFF) != 0) {
            obj->fCC = (u32)obj->fCC + 0x100;
            if (!(D_80098A58 & 0x08000000)) {
                s32 sound;

                if (obj->f03 == 0) {
                    phase = obj->f0F;
                    count = obj->f0C - 1;
                    sound = St05_hit_spin_message_ids[phase];
                    obj->f0C = count;
                    obj->f0F = (phase + 1) % 6;
                    if (count == 0) {
                        sound = 0;
                        obj->rot_z = 0;
                        obj->f0B = 1;
                    }
                } else {
                    phase = obj->f0F;
                    sound = St05_hit_spin_alt_message_ids[phase];
                    obj->f0F = (phase + 1) % 4;
                    Scene_add_fade_step(0x1C);
                }
                if (sound != 0) Moji_start_stage_message(0, sound);
            }
        }
        cooldown = obj->f0E;
        if (cooldown == 0) {
            if (((St05SpinRec *)obj)->hit.status & 0x02000000) {
                delta = player->pos.y - obj->pos.y;
                if ((delta < 0 ? -delta : delta) < 0x10) {
                    if (obj->f03 == 0 && (obj->f0C = obj->f0C - 1) == 0) {
                        obj->rot_z = 0;
                        obj->f0B = 1;
                    } else {
                        obj->f0E = 0x18;
                    }
                    Sound_queue_command_at(0x189, &obj->pos);
                }
            }
        } else {
            if (cooldown >= 9) {
                obj->f56 = obj->f56 + St05_hit_spin_turn_steps[cooldown & 7];
                St05_spawn_timed_offset_effect(obj, 0);
            }
            obj->f0E--;
        }
    }
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    coord->saved = obj->pos;
    heading = obj->f56;
    obj->f56 = heading + ((u32)obj->fCC & 0xFFF);
    RotMatrixYXZ(&((St05SpinRec *)obj)->rot, &coord->matrix);
    scale.vz = scale.vy = scale.vx = 0x200;
    ScaleMatrix(&coord->matrix, &scale);
    decay = (s32)obj->f64;
    spin = obj->fCC;
    obj->fCC = decay < spin ? spin - decay : 0;
    obj->f56 = heading;
    Hit_queue_test((u8 *)obj, 1, -1, 0x01000008);
    heading = obj->f56;
    effectPos = obj->pos;
    effectPos.y -= 0x50;
    effectPos.x += (rsin((s16)heading) * 0) >> 12;
    effectPos.z += (rcos((s16)heading) * 0) >> 12;
    Nearobj_append_single((u8 *)&effectPos, 0x80, 0, 0x8000, obj->f01,
                 (u8 *)&((St05SpinRec *)obj)->hit, 0x08880000, 0, 0x80);
    ((St05SpinRec *)obj)->hit.status = 0;
}
#endif

/* Calls Contact_clear_carry_links with the record's address, then frees the record with Pool_defer_class60_free. */
void St05_clear_carry_links_and_free(StgRec *obj) {
    Contact_clear_carry_links(PS1_A(obj));
    Pool_defer_class60_free((u8 *)obj);
}

/* Slot 2 of the placed hit spin actor table St05_hit_spin_actor_handlers returns without updating the record. */
void St05_idle_placed_hit_spin_actor_2(StgRec *obj) {}

/* Calls Hit_queue_test(rec, 1, -1, 0), calls rsin and rcos on f56 and drops the results, then registers a copy of the position with y lowered
 * by 0x50 through Nearobj_append_single (0x80, 0, 0x8000, f01, the word +0xBC, 0x08880000, 0, 0x80) and clears the word fBC. */
void St05_step_actor_append_near_object(StgRec *obj) {
    StgPos p;
    /* NEEDED (formlint): local `h`: s16 -> s32: 15 differing lines, size 208 -> 200 B. */
    s16 h;
    s32 t;

    Hit_queue_test((u8 *)obj, 1, -1, 0);
    h = obj->f56;
    p = obj->pos;
    p.y -= 0x50;
    rsin(h);
    t = p.x;
    p.x = t; /* the original writes x and z back to the stack copy; via an s32 local so they load signed (the plain p.x = p.x loads lhu) */
    rcos(h);
    t = p.z;
    p.z = t;
    Nearobj_append_single((u8 *)&p, 0x80, 0, 0x8000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */, 0x08880000, 0, 0x80);
    ((StgRecWords *)obj)->wBC = 0; /* PS1-layout: fBC and fBE together */
}

/* Sets f09 to 1. */
void St05_set_mode_waypoint_approach(StgRec *obj) {
    obj->f09 = 1;
}

s32 Stg_route_point_reached(StgRec *);
extern u8 St05_waypoint_x_coords[];
extern u8 St05_waypoint_z_coords[];
extern u8 St05_waypoint_route_entries[];

/* Accelerates and steers toward the current route point. The
 * reach test advances the action to the next phase. */
void St05_step_actor_waypoint_approach(StgRec *actor) {
    SVECTOR target;
    u8 *route_entry;

    actor->vel_x += actor->accel_x;
    if (actor->vel_x > 0x300) {
        actor->vel_x = 0x300;
    }
    route_entry = St05_waypoint_route_entries + actor->state * 4;
    target.vx = (u32)St05_waypoint_x_coords[*route_entry * 2] << 8;
    target.vz = (u32)St05_waypoint_z_coords[*route_entry * 2] << 8;
    target.vy = actor->pos.y;
    actor->f56 = (actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, &target, actor->f56, actor->f64)) & 0xFFF;
    /* The asm tests the result's low 16 bits (sll 16); without the cast, 2 differing lines (240 -> 236 B). */
    if ((s16)Stg_route_point_reached(actor) != 0) {
        actor->f09 = 2;
    }
}

/* Same turn toward a target as St05_step_actor_waypoint_approach, but the target comes from the entry's fourth byte (St05_waypoint_route_entries[state] byte 3). When Bearing_step_yaw
 * returns 0 the state goes up by 1 (back to 0 once it reaches 0xE) and f09 becomes 1. */
void St05_step_actor_turn_to_next_waypoint(StgRec *obj) {
    SVECTOR sp;
    u8 *route_entry;
    s32 turn_step;
    u32 next_state;

    route_entry = St05_waypoint_route_entries + obj->state * 4;
    sp.vx = St05_waypoint_x_coords[route_entry[3] * 2] << 8;
    sp.vz = St05_waypoint_z_coords[route_entry[3] * 2] << 8;
    sp.vy = *(u16 *)&obj->pos.y; /* PS1-layout */
    turn_step = Bearing_step_yaw((SVECTOR *)&obj->pos, &sp, obj->f56, obj->f64);
    *(u16 *)&obj->f56 = (*(u16 *)&obj->f56 + turn_step) & 0xFFF; /* PS1-layout */
    if (turn_step == 0) {
        next_state = obj->state + 1;
        obj->state = next_state;
        if ((next_state & 0xFF) >= 0xE) {
            obj->state = 0;
        }
        obj->f09 = 1;
    }
}

/* Returns 1 when the object is within 0x200 of its route point on both x and z:
 * the point is the St05_waypoint_x_coords/St05_waypoint_z_coords byte pair (times 256) picked by the first
 * byte of entry St05_waypoint_route_entries[state]. St05_step_actor_waypoint_approach then sets f09 to 2. */
s32 Stg_route_point_reached(StgRec *obj) {
    u8 *entry;
    s32 x;
    s32 z;
    s32 dx;
    s32 dz;
    s32 px;
    s32 pz;

    entry = St05_waypoint_route_entries + obj->state * 4;
    /* The coordinates are signed 16-bit: the asm sign-extends each shifted
     * byte (sll 24, sra 16); without the z cast 2 differing lines (136 -> 132 B),
     * without the x cast 13. */
    z = (s16)(St05_waypoint_z_coords[*entry * 2] << 8);
    x = (s16)(St05_waypoint_x_coords[*entry * 2] << 8);
    px = obj->pos.x;
    pz = obj->pos.z;
    dx = x - px;
    if ((dx < 0 ? -dx : dx) < 0x200) {
        dz = z - pz;
        if ((dz < 0 ? -dz : dz) < 0x200) {
            return 1;
        }
    }
    return 0;
}

extern u32 St05_hit_spin_sub_handlers[];

/* Runs the handler that the table St05_hit_spin_sub_handlers holds at f0B. */
void Stg_dispatch_f0B_handler(StgRec *obj) {
    PS1_FN(StgFn, St05_hit_spin_sub_handlers[obj->f0B])(obj);
}

extern u32 St05_f0C_handlers_b[];

/* Runs the handler that the table St05_f0C_handlers_b holds at f0C. */
void St05_dispatch_f0C_handler_b(StgRec *obj) {
    PS1_FN(StgFn, St05_f0C_handlers_b[obj->f0C])(obj);
}

/* Slot 0 of the hit spin table St05_hit_spin_sub_handlers returns without updating the record. */
void St05_idle_hit_spin_0(StgRec *obj) {}

/* Decelerate the Downtown actor after the hit-spin cue.
 * Advance the hit response when speed is low, play cue 0x18B
 * at the threshold crossing, and service the recurring effect. */
void St05_step_hit_spin_slowdown(StgRec *actor) {
    /* NEEDED (formlint): local `speed`: s16 -> s32: 14 differing lines, size 148 -> 136 B. */
    s16 speed = actor->vel_x;

    if (speed < 0x20) {
        actor->f0B = actor->f0B + 1;
        actor->vel_x = 0;
        actor->accel_x = 0;
    } else {
        actor->vel_x = speed - 0x20;
    }
    if (actor->vel_x < 0x100) {
        if (speed >= 0x101) {
            Sound_queue_command_at(0x18B, &actor->pos);
        }
    }
    St05_spawn_timed_offset_effect(actor, 1);
}


/* When the word fBC has the value 0x08000000 in the bits of the mask 0x08FFFFFF, it clears f44 and f4C of the record at the address fB8 and
 * sets its f08 to 4, sets f44 to 0x300, clears f4C, f4E and f50, adds 1 to f0B and plays sound 0x18A at the position. Ends with
 * St05_spawn_timed_offset_effect(rec, 1). */
void St05_wait_hit_and_set_spin_speed(StgRec *rec) {
    StgRec *target;

    if (rec->fBC == 0 && (rec->fBE & 0x08FF) == 0x0800) {
        /* NEEDED: Caching the target address changes 8 lines (144 -> 140 B). */
        target = PS1_P(StgRec, rec->fB8);
        target->accel_x = 0;
        target->vel_x = 0;
        PS1_P(StgRec, rec->fB8)->f08 = 4;
        rec->vel_x = 0x300;
        rec->f50 = 0;
        rec->accel_y = 0;
        rec->accel_x = 0;
        rec->f0B = rec->f0B + 1;
        Sound_queue_command_at(0x18A, &rec->pos);
    }
    St05_spawn_timed_offset_effect(rec, 1);
}

extern u8 St05_downtown_burst_spawn_records[];
u8 *Scene_spawn_preserving_slot(u8 *);

/* Handles the Downtown object's burst phase. Turns and drains f44 until a hit or the cutoff, then
 * spawns fragments and a marker, links the effect and advances. */
void Stg_step_downtown_object_burst(StgRec *obj) {
    StgRec *fragment;
    StgRec *marker;
    StgRec *effect;

    if (obj->vel_x < 0x20 || Contact_move_actor((u8 *)obj) != 0) {
        fragment = (StgRec *)Scene_spawn_preserving_slot(St05_downtown_burst_spawn_records);
        fragment->pos = obj->pos;
        ((StgMove *)fragment)->fix = ((StgMove *)obj)->fix;
        ((StgMove *)fragment)->rot = ((StgMove *)obj)->rot;
        fragment->f56 = fragment->f56 + (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x1FF);
        fragment->vel_y = -0xC0;
        fragment = (StgRec *)Scene_spawn_preserving_slot(St05_downtown_burst_spawn_records);
        fragment->pos = obj->pos;
        ((StgMove *)fragment)->fix = ((StgMove *)obj)->fix;
        ((StgMove *)fragment)->rot = ((StgMove *)obj)->rot;
        fragment->f56 = fragment->f56 - (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x1FF);
        fragment->vel_y = -0xC0;
        marker = (StgRec *)Scene_spawn_preserving_slot(St05_downtown_burst_spawn_records + 0x14);
        marker->f38 = obj->pos;
        marker->f0F = (u8)obj->f56 >> 6;
        fragment = (StgRec *)Scene_spawn_preserving_slot(St05_downtown_burst_spawn_records + 0x28);
        fragment->pos = PS1_P(StgRec, obj->fB8)->pos; /* obj->fB8 is read three times: a local for it differs in 57 lines (728 B vs 736 B) */
        ((StgMove *)fragment)->fix = PS1_P(StgMove, obj->fB8)->fix;
        ((StgMove *)fragment)->rot = PS1_P(StgMove, obj->fB8)->rot;
        Actor_move_by_heading((u8 *)fragment, 0, 0, -0xC80);
        effect = (StgRec *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->f00 = 5;
            effect->f02 = 0x80;
            effect->f03 = 0x41;
            effect->f38 = obj->pos;
            effect->f38.y = obj->pos.y - 0x64;
            obj->fB8 = PS1_A(effect);
            obj->vel_x = 0;
            obj->f00 &= 0xFD;
            obj->f0B++;
        }
    } else {
        obj->f56 = (obj->f56 + 0x40) & 0xFFF;
        obj->vel_x = obj->vel_x - 0x20;
    }
    St05_spawn_timed_offset_effect(obj, 1);
}

void Camera_reset_to_player(void);

/* When the byte at the address fB8 is 0 it sets D_800A395C to 1, calls Camera_reset_to_player and adds 1 to f0B. */
void St05_wait_burst_effect_free(StgRec *obj) {
    if (*PS1_P(s8, obj->fB8) == 0) {
        D_800A395C = 1;
        Camera_reset_to_player();
        obj->f0B = obj->f0B + 1;
    }
}

u32 Camera_is_blending(void);
void Actor_work_clear(u8 *actor);

/* Wait for the camera gate to clear. Reset player work,
 * enable the player flag, and advance the hit-spin actor to
 * mode 3 with a fresh substate. */
void St05_finish_hit_spin_and_reset_player(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Actor_work_clear((u8 *)player);
        player->f00 |= 2;
        actor->f08 = 3;
        actor->f09 = 0;
        actor->state = 0;
        actor->f0B = 0;
    }
}

/* When Actor_end_check on the player returns nonzero it sets the player's kind to 3, its f09 to 0 and its word at +0xC to 0, and adds 1 to this
 * record's f0C. */
void St05_hold_player_when_free(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Actor_end_check((u8 *)pl) != 0) {
        pl->kind = 3;
        pl->f09 = 0;
        STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
        obj->f0C = obj->f0C + 1;
    }
}

s32 Actor_probe_player_from_heading(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b);
extern u16 D_800C0F96[];
extern s16 D_800C0F9A;

/* Drive the scripted player input for the actor's pad sequence.
 * Choose a held mask from the player's side relative to the actor,
 * feed it into both pad rows, then advance the actor after 11 ticks. */
void St05_step_player_pad_sequence(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;
    SVECTOR probe_scales;
    VECTOR player_offset;

    D_800C0F9A = 0;
    D_800C0F96[0] = 0;
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)player->f0C) {
    case 0:
        player->f09++;
        player->f0C++;
        break;
    case 1:
        player->fBD |= 0x20;
        player->f0C++;
        break;
    case 2:
        probe_scales.vx = 2;
        probe_scales.vy = 9;
        probe_scales.vz = 2;
        if (Actor_probe_player_from_heading((u8 *)actor, (u8 *)player, &probe_scales, &player_offset) & 1) {
            /* btn_turn_left and btn_jump read again in each case: caching btn_turn_left in a local changes 54 lines (388 -> 404 B), btn_jump 45 lines */
            /* NEEDED (formlint): reread `player->btn_turn_left` x2 cached in a new local of the field's own type: 54 differing
             * lines, size 388 -> 404 B. */
            /* NEEDED (formlint): reread `player->btn_jump` x4 cached in a new local of the field's own type: 45 differing
             * lines. */
            s32 held = player->btn_turn_left | player->btn_jump;

            player->f0C = 10;
            D_800C0F9A = held;
            D_800C0F96[0] = held;
        } else {
            s32 held = player->btn_turn_right | player->btn_jump;

            player->f0C = 20;
            D_800C0F9A = held;
            D_800C0F96[0] = held;
        }
        break;
    case 10: {
        /* NEEDED (formlint): local `held`: u16 -> u32: 29 differing lines, size 388 -> 400 B. */
        /* NEEDED (formlint): local `held`: u16 -> s32: 29 differing lines, size 388 -> 400 B. */
        u16 held = player->btn_turn_left | player->btn_jump; /* stays u16: s32 or u32 changes 29 lines (388 -> 400 B) */

        D_800C0F9A = held;
        D_800C0F96[0] = held;
        player->f0C++;
    }
        /* fall through */
    case 11:
        player->f0D++;
        break;
    case 20: {
        /* NEEDED (formlint): local `held`: u16 -> u32: 32 differing lines, size 388 -> 400 B. */
        /* NEEDED (formlint): local `held`: u16 -> s32: 32 differing lines, size 388 -> 400 B. */
        u16 held = player->btn_turn_right | player->btn_jump; /* stays u16: s32 or u32 changes 32 lines (388 -> 400 B) */

        D_800C0F9A = held;
        D_800C0F96[0] = held;
        player->f0C++;
    }
        /* fall through */
    case 21:
        player->f0D++;
        break;
    }
    /* NEEDED (formlint): cast `(s8)` removed (expression): 2 differing lines. */
    if ((s8)player->f0D >= 11) {
        PS1_SET_BYTE_QUAD(player->f0C, player->f0D, player->f0E, player->f0F, 0, 0, 0, 0);
        actor->f0C++;
    }
}

extern s32 Camera_motion_pos_x[];
extern s32 Camera_motion_pos_y[];
extern s32 Camera_motion_pos_z[];
extern s32 Camera_motion_angle_x[];
extern s32 Camera_motion_angle_y[];
extern s32 Camera_motion_angle_z[];

/* Cut to the actor once its hit sequence reaches step 4.
 * Place the scripted camera below the actor and turn it by
 * actor heading plus 0x600, then advance the camera phase.
 * Array accesses retain the original camera load/store order. */
void St05_step_actor_camera_cut(StgRec *actor) {
    s32 yaw;
    if (actor->f0B >= 4U) {
        Camera_init_scene_motion(0, 0, 0);
        Camera_motion_pos_x[0] = (u32)(s32)actor->pos.x << 0x10;
        PC_HOOK(interp_event, 27);
        Camera_motion_pos_y[0] = (u32)(s32)(actor->pos.y - 0x12C) << 0x10;
        Camera_motion_pos_z[0] = (u32)(s32)actor->pos.z << 0x10;
        yaw = actor->f56 + 0x600; /* read before the two constant stores, as in the original */
        Camera_motion_angle_y[0] = 0x01000000;
        Camera_motion_angle_z[0] = 0x03000000;
        Camera_motion_angle_x[0] = (u32)yaw << 0x10;
        *(u8 *)&actor->f0C += 1; /* f0C is s8 in StgRec, the original reads it unsigned (lbu) */
    }
}

/* If f0D is not 0, counts it down and returns. Otherwise allocates an effect record (Pool_take_small_effect) and, when the low byte of variant is 0, sets it to kind 3 / 0x83
 * at the record's x and z plus a per-axis offset (the 16-bit player-minus-record difference when it is 0..15, else 0x64, or -0x64 when the difference is negative)
 * and y - 0x50, with f0D = 2. For any other variant it sets kind 1 / 0xB, f3 3, f0E 0x14 and f0F 8 at x, y - 0x50 and z - 0x28, with f0D = 8. */
void St05_spawn_timed_offset_effect(StgRec *obj, s32 variant) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgFx *fx;
    /* NEEDED (formlint): local `dx`: s16 -> s32: 12 differing lines, size 400 -> 396 B. */
    s16 dx;
    /* NEEDED (formlint): local `dz`: s16 -> s32: 8 differing lines, size 400 -> 396 B. */
    s16 dz;

    if (obj->f0D != 0) {
        obj->f0D = obj->f0D - 1;
        return;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines. */
        if (!(variant & 0xFF)) {
            /* NEEDED (formlint): local `d`: s16 -> s32: 18 differing lines, size 400 -> 376 B. */
            s16 d; /* narrow local: the difference is truncated to 16 bits before the test and the sign check, as the asm does */
            /* NEEDED (formlint): reread `obj->pos.x` x3 cached in a new local of the field's own type: 19
             * differing lines, size 400 -> 384 B. */
            d = pl->pos.x - obj->pos.x;
            dx = d;
            if ((d >> 4) != 0) {
                dx = 0x64;
                if (d < 0) {
                    dx = -0x64;
                }
            }
            /* NEEDED (formlint): reread `obj->pos.z` x3 cached in a new local of the field's own type: 27
             * differing lines, size 400 -> 380 B. */
            d = pl->pos.z - obj->pos.z;
            dz = d;
            if ((d >> 4) != 0) {
                dz = 0x64;
                if (d < 0) {
                    dz = -0x64;
                }
            }
            fx->flag = 3;
            fx->kind = 0x83;
            fx->f3 = 0;
            fx->f1C = obj->pos.x + dx;
            /* NEEDED (formlint): reread `obj->pos.y` x2 cached in a new local of the field's own type: 18
             * differing lines, size 400 -> 380 B. */
            fx->f1E = obj->pos.y - 0x50;
            fx->f20 = obj->pos.z + dz;
            obj->f0D = 2;
            return;
        }
        fx->flag = 1;
        fx->kind = 0xB;
        fx->f3 = 3;
        fx->f0C = 0;
        fx->f0D = 0;
        fx->f0E = 0x14;
        fx->f0F = 8;
        fx->f1C = obj->pos.x;
        fx->f1E = obj->pos.y - 0x50;
        fx->f20 = obj->pos.z - 0x28;
        fx->f09 = 4; /* store order (this byte after the +0x20 halfword) kept for the match */
        obj->f0D = 8;
    }
}

extern u32 St05_aimed_shot_handlers[];

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C. */
void Stg_dispatch_and_queue_contact(ObjHdr *h) {
    PS1_FN(StgFn, St05_aimed_shot_handlers[((StgRec *)h)->f08])((StgRec *)h);
    Hit_queue_target((u8 *)(StgRec *)h);
}


void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);
extern s8 D_800B56B7[], D_800B56B8[];
extern u8 St05_aimed_shot_collision_bounds[];

/* Unsigned high halves of the shot's fixed-point position. Each field is read
 * with lhu by Stg_shot_init (cb28/cb2c/cb30) and Stg_update_aimed_shot
 * (cd00/cd08/cd0c), offsets in the st05 object. Low halves remain padding. */
typedef struct {
    u8 pad00[0x1E];
    u16 x_hi;       /* 0x1E */
    u8 pad20[2];
    u16 y_hi;       /* 0x22 */
    u8 pad24[2];
    u16 z_hi;       /* 0x26 */
} St05ShotPosHi;
PS1_LAYOUT(St05ShotPosHi, 0x28);
STATIC_ASSERT(STG_OFF(St05ShotPosHi, x_hi) == 0x1E, st05shotposhi_x);
STATIC_ASSERT(STG_OFF(St05ShotPosHi, y_hi) == 0x22, st05shotposhi_y);
STATIC_ASSERT(STG_OFF(St05ShotPosHi, z_hi) == 0x26, st05shotposhi_z);

/* Initializes a shot from its heading or the player aim, with random spread.
 * Builds its matrix and velocity, saves its starting position, advances the shot
 * state, spawns its effect, registers it nearby, and plays sound 0x120. */
void Stg_shot_init(StgRec *shot) {
    SVECTOR rotation;
    VECTOR vector;
    MATRIX *matrix;
    u32 position_x;
    u32 position_y;
    u32 position_z;

    shot->fC4 = 0;
    *(s32 *)((u8 *)shot + 0xC8) = 0; /* PS1-layout */
    shot->f78 = PS1_A(St05_aimed_shot_collision_bounds);
    shot->f00 |= 6;
    shot->f06 |= 0x20;
    if (shot->f03 & 0x40) {
        rotation.vx = shot->f66;
    } else {
        Nearobj_mask_clear(shot->f0D);
        rotation.vx = Camera_get_shot_pitch();
    }
    rotation.vy = shot->f64 & 0xFFF;
    rotation.vz = 0;
    /* matching form: the f03 bit 6 test is made twice and every arm of the switch adds the spread to both angles itself, `case 2` sharing `default` (the range check of the
     * jump needs the case). Tried and not matching: one mask and base chosen first and a single pair of additions (900 B against 1,032); one switch on `(f03 & 0x40) ? 1 : level`
     * (984 B); the permuter (37,000 iterations, best score 1,845) found nothing nearer. */
    if (shot->f03 & 0x40) {
        rotation.vx += ((rand() & 7) - 4) * 2;
        rotation.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (D_800B56B8[0]) {
        case 0:
            rotation.vx += ((rand() & 3) - 2) * 2;
            rotation.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rotation.vx += ((rand() & 7) - 4) * 2;
            rotation.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rotation.vx += ((rand() & 0xF) - 8) * 2;
            rotation.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    matrix = &((St05ModelRec *)shot)->mtx;
    RotMatrixYXZ(&rotation, matrix);
    /* Independent vector fields may be initialized in any order (11-01 ruling). */
    vector.vy = 0x1000;
    vector.vz = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(matrix, &vector);
    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = -0x1000;
    ApplyMatrix(matrix, &rotation, &vector);
    /* Unsigned products retain the PS1 word result before the logical shift. */
    if (!(shot->f03 & 0x40) && D_800B56B7[0] >= 3) {
        /* `vector.vx` is read 2 times: cached in a local it gives 14 differing lines (1032 -> 1012 B) (formlint) */
        shot->vel_x = ((u32)vector.vx * 0xF) >> 1;
        /* `vector.vy` is read 2 times: cached in a local it gives 24 differing lines (1032 -> 1004 B) (formlint) */
        shot->vel_y = ((u32)vector.vy * 0xF) >> 1;
        /* `vector.vz` is read 2 times: cached in a local it gives 24 differing lines (1032 -> 1008 B) (formlint) */
        shot->vel_z = ((u32)vector.vz * 0xF) >> 1;
    } else {
        shot->vel_x = ((u32)vector.vx * 0x19) >> 2;
        shot->vel_y = ((u32)vector.vy * 0x19) >> 2;
        shot->vel_z = ((u32)vector.vz * 0x19) >> 2;
    }
    shot->accel_x = 0;
    shot->accel_y = 0;
    shot->f50 = 0;
    shot->f7C = 0;
    /* Fixed-point position advances wrap at one PS1 word. */
    if (shot->f03 & 0x40) {
        shot->f1C = (u32)shot->f1C + shot->vel_x * 0x1C0;
        shot->f20 = (u32)shot->f20 + shot->vel_y * 0x1C0;
        shot->f24 = (u32)shot->f24 + shot->vel_z * 0x1C0;
    }
    position_x = ((St05ShotPosHi *)shot)->x_hi;
    position_y = ((St05ShotPosHi *)shot)->y_hi;
    position_z = ((St05ShotPosHi *)shot)->z_hi;
    shot->pos.x = position_x;
    *(u16 *)((u8 *)shot + 0xAC) = position_x; /* PS1-layout: fAC/fAD as one halfword */
    shot->pos.y = position_y;
    shot->fAE = position_y;
    shot->pos.z = position_z;
    shot->fB0 = position_z;
    *(St05P16 *)((u8 *)shot + 0x34) = *(St05P16 *)((u8 *)shot + 0x1C); /* PS1-layout: the four words 0x1C..0x28 saved at 0x34..0x40 */
    ((StgMove *)shot)->pos2 = shot->pos;
    shot->fB4 = 0x02808080;
    shot->f02 = 0x82;
    Table_lookup_entry_stage((u8 *)shot, NULL);
    shot->f02 = 0x2E;
    shot->f0B = Weapon_get_slot_range(Player_work, 2);
    shot->f08++;
    Stg_shot_fx_spawn(shot, 0);
    Stg_near_obj_register(shot);
    Sound_queue_command_at(0x120, &shot->pos);
}

/* Per-frame step of an aimed shot (shl_02's Shl_update_aimed_shot is the same code).
 * Step of the shot: if Contact_probe_and_damage(rec, 0) is not 0 or f7C is not 0, frees the record (Pool_defer_class60_free when the mask 0x40 of f03 is set, else Pool_defer_child_effect_free)
 * and spawns the end effect (Stg_shot_fx_spawn with 1). Otherwise saves the fixed-point words 0x1C..0x28 at 0x34..0x40 and the position at +0x2C and, when the
 * counter f0B (post-decremented) was not 0, adds the velocity f44/f46/f48 shifted left by 8 to the words f1C/f20/f24, copies their high halves into pos and
 * fAC/fAE/fB0 and re-registers the record (Stg_near_obj_register). When the counter was 0 it frees the record as above. */
void Stg_update_aimed_shot(StgRec *r) {
    u32 x;
    u32 y;
    u32 z;

    if ((Contact_probe_and_damage((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
        } else {
            Pool_defer_child_effect_free((u8 *)r);
        }
        Stg_shot_fx_spawn(r, 1);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    ((StgMove *)r)->pos2 = r->pos;
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        x = ((St05ShotPosHi *)r)->x_hi;
        y = ((St05ShotPosHi *)r)->y_hi;
        z = ((St05ShotPosHi *)r)->z_hi;
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
            return;
        }
        Pool_defer_child_effect_free((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with Nearobj_append_pair. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (Weapon_get_slot_hit_value(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* Nearobj_append_pair copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = Weapon_get_slot_hit_value(Player_work, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321[0] == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14 /* PS1-layout */, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14 /* PS1-layout */, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14 /* PS1-layout */, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    }
}

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42. */
void Stg_shot_fx_spawn(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->vel_x; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->vel_y; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->vel_z; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

extern u32 St05_block_pair_handlers[];

/* Dispatch by f08 through St05_block_pair_handlers.
 * The first two handlers initialize and advance the block pair cycle. */
void Stg_dispatch_block_pair_cycle(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_block_pair_handlers[obj->f08])(obj);
}

extern u32 St05_block_pair_first_block;
extern u32 St05_block_pair_second_block;
void Pool_defer_classC0_free(u8 *rec);

/* Looks up Stage_hed_find_node(0x50000). If that is 0, calls Pool_defer_classC0_free(rec). Otherwise adds 1 to f08, takes the node at the returned address (masked with
 * PSX_TAG_ADDR_MASK), stores its two sub words in St05_block_pair_first_block and St05_block_pair_second_block, and loads the record's f1C and f20 from word 9 of the data each one points at. */
void Stg_block_pair_cycle_init(StgRec *obj) {
    StgNode *n;
    s32 key = Stage_hed_find_node(0x50000);
    u32 b;

    if (key == 0) {
        Pool_defer_classC0_free((u8 *)obj);
    } else {
        key = key & PSX_TAG_ADDR_MASK;
        obj->f08++;
        n = PS1_KUSEG_P(StgNode, key);
        St05_block_pair_first_block = n->sub[0];
        b = n->sub[1];
        obj->f1C = PS1_P(u32, n->sub[0])[9];
        St05_block_pair_second_block = b;
        obj->f20 = PS1_P(u32, n->sub[1])[9];
    }
}

/* Twice over (record words +0x1C and +0x20): takes the 8-word block that the word points at, adds 0x10001 to its words 0 and 1 and, when the first sum exceeds
 * 0xC0C0FEBF, resets them to 0xC080FE80 and 0xC0BFFEBF. The pair is then written to all four word pairs of the block. */
void Stg_block_pair_cycle_step(StgRec *obj) {
    u8 *p;
    s32 i;
    u32 a;
    u32 b;
    u32 *temp;

    p = (u8 *)obj;
    i = 0;
    do {
        temp = PS1_P(u32, *(u32 *)(p + 0x1C));
        a = temp[0];
        b = temp[1];
        a += 0x10001;
        b += 0x10001;
        if (a > 0xC0C0FEBFU) {
            a = 0xC080FE80;
            b = 0xC0BFFEBF;
        }
        p += 4;
        i += 1;
        temp[0] = a;
        temp[1] = b;
        temp[2] = a;
        temp[3] = b;
        temp[4] = a;
        temp[5] = b;
        temp[6] = a;
        temp[7] = b;
    } while (i < 2);
}

/* Slot 2 of the block pair table St05_block_pair_handlers returns without updating the record. */
void Stg_idle_block_pair_2(StgRec *obj) {}

/* Slot 3 of the block pair table St05_block_pair_handlers returns without updating the record. */
void Stg_idle_block_pair_3(StgRec *obj) {}

extern u32 St05_tile_cube_handlers[];

/* Dispatch the tile cube by f08. The state table waits on the event flag
 * and switches between the flattened and restored tile shapes. */
void Stg_dispatch_tile_cube_state(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgFn, St05_tile_cube_handlers[obj->f08])(obj);
}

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

#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->uv_rows + (n)) = (v))

/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the byte at +0xC, the colour 0x808080 at +0x40, and
 * (after the counter at +8 goes up by one) the table entry of the model at +0x14, whose words are filled with the colour pattern of kind +3 (0..3).
 * Slot 0 of the tile cube's seven-entry handler table St05_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *obj) {
    St05Cube *o = (St05Cube *)obj;

    o->flag |= 6;
    Table_lookup_entry_stage((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->yaw_quarters << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->mode = o->mode + 1;
    o->uv_rows = PS1_A(Model_table_entry(o->model, 0x10000));
    switch (o->variant) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

/* When the stage object's sector (Map_cell_tile of its position +0x38) is the player's (Player_work_pos) and scenario flag 0x7B1 is set: sets +0x0B to 0x18 and advances +0x08.
 * Slot 1 of the tile cube's handler table St05_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *obj) {
    s32 a = Map_cell_tile((s16 *)&obj->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        obj->f0B = 0x18;
        obj->f08 = obj->f08 + 1;
    }
}

extern u8 St05_tile_vertex_0_v_offsets[13];
extern u8 St05_tile_vertex_1_v_offsets[13];
extern u8 St05_tile_vertex_2_v_offsets[13];
extern u8 St05_tile_vertex_3_v_offsets[13];

/* Twelve-byte entries read by Stg_tile_cube_flatten (d508/d518/d534/d550)
 * and Stg_tile_cube_restore (d6a0/d6b0/d6cc/d6e8), all lbu with sb writes
 * in the BASE st05 object. The other byte lanes remain padding. */
typedef struct {
    u8 pad00;
    u8 byte01;
    u8 pad02;
    u8 byte03;
    u8 pad04;
    u8 byte05;
    u8 pad06;
    u8 byte07;
    u8 pad08[4];
} St05TileByteRow;
PS1_LAYOUT(St05TileByteRow, 0xC);
STATIC_ASSERT(STG_OFF(St05TileByteRow, byte01) == 1, st05tilebyterow_01);
STATIC_ASSERT(STG_OFF(St05TileByteRow, byte03) == 3, st05tilebyterow_03);
STATIC_ASSERT(STG_OFF(St05TileByteRow, byte05) == 5, st05tilebyterow_05);
STATIC_ASSERT(STG_OFF(St05TileByteRow, byte07) == 7, st05tilebyterow_07);

/* Counts the byte at +0xB down to 0 (then the byte at +8 is advanced): the matrix at +0x18 is scaled on one axis by the count and turned about Y by the byte at +0xC, and the four
 * 12-byte table entries behind +0x44 have the colour bytes of the table at St05_tile_vertex_0_v_offsets added.
 * Slot 2 of the tile cube's handler table St05_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *obj) {
    s32 i;
    s32 k; /* the byte offset into the tables, kept as its own counter beside i (stride 4 against 0xC) */
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* the frame is 0x10 larger than the locals need: unused local kept for the match */

    if (obj->f0B != 0) {
        obj->f0B--;
        /* matrix start written as five words, as the original: halfword stores (with the padding halfword) change 16 lines and the size */
        obj->f1C = 0;
        obj->f24 = 0;
        *(u32 *)&obj->pos.z = 0x1000; /* PS1-layout: matrix word at +0x18 */
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        *(s16 *)&obj->f20 = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 10), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        for (i = 0, k = 0; i < 4; i++, k += 4) {
            St05TileByteRow *e = PS1_P(St05TileByteRow, ((St05Cube *)obj)->uv_rows) + i;

            e->byte01 += St05_tile_vertex_0_v_offsets[k];
            e->byte03 += St05_tile_vertex_1_v_offsets[k];
            e->byte05 += St05_tile_vertex_2_v_offsets[k];
            e->byte07 += St05_tile_vertex_3_v_offsets[k];
        }
        return;
    }
    obj->f08 = obj->f08 + 1;
}

/* Compares Map_cell_tile of the halfwords at +0x38 with Map_cell_tile(Player_work_pos); when they are equal and Sce_flag_test(0x7B1) is 0, clears f0B and adds 1 to f08.
 * Slot 3 of the tile cube's handler table St05_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *obj) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&obj->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        obj->f0B = 0;
        obj->f08 =  (obj->f08 + 1);
    }
}

/* Counts the byte at +0xB up to 0x18 (then the byte at +8 is set to 1): the matrix at +0x18 is scaled on one axis by the count and turned about Y by the byte at +0xC, and the four
 * 12-byte table entries behind +0x44 have the colour bytes of the table at St05_tile_vertex_0_v_offsets taken off.
 * Slot 4 of the tile cube's handler table St05_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *obj) {
    s32 i;
    s32 k; /* the byte offset into the tables, kept as its own counter beside i (stride 4 against 0xC) */
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* the frame is 0x10 larger than the locals need: unused local kept for the match */

    if (obj->f0B < 0x18U) {
        obj->f0B++;
        obj->f1C = 0;
        obj->f24 = 0;
        *(u32 *)&obj->pos.z = 0x1000; /* PS1-layout: matrix word at +0x18 */
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        *(s16 *)&obj->f20 = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 10), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        for (i = 0, k = 0; i < 4; i++, k += 4) {
            St05TileByteRow *e = PS1_P(St05TileByteRow, ((St05Cube *)obj)->uv_rows) + i;

            e->byte01 -= St05_tile_vertex_0_v_offsets[k];
            e->byte03 -= St05_tile_vertex_1_v_offsets[k];
            e->byte05 -= St05_tile_vertex_2_v_offsets[k];
            e->byte07 -= St05_tile_vertex_3_v_offsets[k];
        }
        return;
    }
    obj->f08 = 1;
}

/* Slot 5 of the tile cube table St05_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_5(StgRec *obj) {}

/* Slot 6 of the tile cube table St05_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_6(StgRec *obj) {}

extern u32 St05_hit_kind_7_model_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_hit_kind_7_model_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St05_dispatch_hit_kind_7_model(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_hit_kind_7_model_handlers[obj->f08])(obj);
}

/* Mode 0 of St05_hit_kind_7_model_handlers: sets the model up at one eighth scale (0x200 of 0x1000) and goes on to mode 1; St05_init_scaled_model_on_signal
 * without the wait. Sets the matrix at +0x18 to identity (the words 0x18, 0x20, 0x28 = 0x1000, the rest 0), sets the mask 6 in f00, scales it by 0x200 on each axis, calls
 * Table_lookup_entry_stage(rec, NULL), sets the colour word f40 to 0x808080 and adds 1 to f08. */
void St05_init_scaled_model(StgRec *obj) {
    VECTOR sc;

    *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
    obj->f20 = 0x1000;
    obj->f28 = 0x1000;
    obj->f1C = 0;
    obj->f24 = 0;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    obj->f00 |= 6;
    sc.vz = 0x200;
    sc.vy = 0x200;
    sc.vx = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), &sc); /* PS1-layout */
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->f40 = 0x808080;
    obj->f08++;
}

void Hit_queue_test(u8 *, s32, s32, u32);

/* One-line wrapper: Hit_queue_test(rec, 7, 0, 0). */
void St05_step_queue_hit_kind_7(StgRec *obj) {
    Hit_queue_test((u8 *)obj, 7, 0, 0);
}

extern u32 St05_scaled_model_handlers[];

/* Dispatch by f08 through St05_scaled_model_handlers.
 * The handlers initialize the model, wait for its signal and defer releasing it. */
void St05_dispatch_scaled_model_on_signal(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_scaled_model_handlers[obj->f08])(obj);
}

extern u8 St05_model_scale_vector[];
extern u16 St05_model_rotation_x;
extern s32 St05_model_scale_vector_y;
extern s32 St05_model_scale_vector_z;

/* Mode 0 of St05_scaled_model_handlers: waits for the signal byte f0F, then sets the model up at quarter scale (0x400) and goes on to mode 1.
 * Waits for f0F (signed) to be not 0. Then sets the matrix at +0x18 to identity, sets the mask 6 in f00, stores 0x400 in St05_model_scale_vector, St05_model_scale_vector_y and St05_model_scale_vector_z
 * and scales the matrix by them, calls Table_lookup_entry_stage(rec, NULL), clears St05_model_rotation_x, sets the colour word f40 to 0x808080, f0E to 0x10, f0F and f09 to 0, and adds 1 to f08. */
void St05_init_scaled_model_on_signal(StgRec *obj) {
    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    if ((s8)obj->f0F != 0) {
        *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        obj->f1C = 0;
        obj->f24 = 0;
        obj->f2C = 0;
        obj->f30 = 0;
        obj->f34 = 0;
        obj->f00 |= 6;
        /* matching form: the scale is stored z, y, x (forward order changes four lines) */
        PS1_RAM_REF(s32, St05_model_scale_vector_z) = 0x400;
        PS1_RAM_REF(s32, St05_model_scale_vector_y) = 0x400;
        *(s32 *)St05_model_scale_vector = 0x400;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), (VECTOR *)St05_model_scale_vector); /* PS1-layout */
        Table_lookup_entry_stage((u8 *)obj, NULL);
        St05_model_rotation_x = 0;
        obj->f40 = 0x808080;
        obj->f0E = 0x10;
        obj->f0F = 0;
        obj->f09 = 0;
        obj->f08++;
    }
}

/* Switch on f09. 0: while f0E (signed) is not 0 counts it down and takes 0x40 off St05_model_rotation_x, then sets f09 to 1. 1: when f0F is not 0 sets f09 to 2, f0E to 8 and
 * f0F to 0. 2: while f0E is not 0 counts it down and adds 0x80 to St05_model_rotation_x, then adds 1 to f08. After the switch it rebuilds the matrix at +0x18 as identity,
 * turns it about X by (s16)St05_model_rotation_x (RotMatrixX) and scales it by the vector at St05_model_scale_vector. */
void St05_step_timed_x_tilt(StgRec *obj) {
    MATRIX *matrix;
    /* NEEDED (formlint): local `first_countdown`: s8 -> s32: 17 differing lines, size 344 -> 340 B. */
    s8 first_countdown;
    /* NEEDED (formlint): local `second_countdown`: s8 -> s32: 16 differing lines, size 344 -> 340 B. */
    s8 second_countdown;
    /* NEEDED (formlint): local `state`: u8 -> u32: 17 differing lines, size 344 -> 324 B. */
    u8 state;

    state = obj->f09;
    switch (state) {
    case 0:
        first_countdown = (s8)obj->f0E;
        if (first_countdown != 0) {
            obj->f0E = (u8)(first_countdown - 1);
            St05_model_rotation_x -= 0x40;
        } else {
            obj->f09 = 1;
        }
        break;
    case 1:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        if ((s8)obj->f0F != 0) {
            obj->f09 = 2;
            obj->f0E = 8;
            obj->f0F = 0;
        }
        break;
    case 2:
        second_countdown = (s8)obj->f0E;
        if (second_countdown != 0) {
            obj->f0E = (u8)(second_countdown - 1);
            St05_model_rotation_x += 0x80;
        } else {
            obj->f08 = (u8)(obj->f08 + 1);
        }
        break;
    }
    matrix = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
    /* PS1-layout: record views use the explicit byte offsets below. */
    *(s32 *)((u8 *)obj + 0x18) = 0x1000;
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    RotMatrixX((s32)(s16)St05_model_rotation_x, matrix);
    ScaleMatrix(matrix, (VECTOR *)St05_model_scale_vector);
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_classE0_free_7C28(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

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
void Stg_step_and_queue_near_entry(ObjHdr *h) {
    St05Fx *rec = (St05Fx *)h;
    StgPos p;

    Hit_queue_test((u8 *)rec, 7, 0, 0);
    PS1_FN(StgFn, St05_event_object_handlers[rec->f08])((StgRec *)rec);
    p = rec->position;
    p.y -= 0x50;
    Nearobj_append_single((u8 *)&p, 0x64, 0, 0x8000, rec->owner_id, (u8 *)h + 0x48 /* PS1-layout: the handle word, a record member of the enclosing object */, 0x4000000, 0, 0x80);
    rec->near_handle = 0;
}

/* The record Stg_event_object_init and Stg_award_a_init set up (PS1-layout, offsets in the comments): +0x18 is a MATRIX (rotation part 0x18..0x2C, translation 0x2C..0x34 zeroed here). */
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
#define ORB ((St05Orb *)obj)

/* Sets up the record: bit 1 and 2 of its first byte, the bank wrapper on +3, an identity matrix turned about Y by the low two bits of +3, the colour 0x808080 at +0x40, the
 * table at +0x10 and the counter +8 up by one; on stage 0x105 the flags 0x681.. of the owner in +0xD decide: the first calls Pool_defer_classE0_free, the second turns bit 1 of +0xC on and
 * moves +3 on by 4, the third sets bit 0 of +0xC. */
void Stg_event_object_init(StgRec *obj) {
    /* unused frame slot shared with the sibling function Stg_tile_cube_flatten (in this file; frame 0x30, registers saved at sp+40/44, unused local area sp+16..39, which covers this function's unused sp+16..31 at the same offsets; this function saves registers at sp+32/36/40/44) */
    s32 pad[4]; /* unused: the original keeps 16 bytes of locals here (frame 0x30) */
    s32 t;

    ORB->f00 |= 6;
    Table_lookup_entry_stage((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((ORB->f03 & 3) << 10, (MATRIX *)ORB->m);
    ORB->colour = 0x808080;
    ORB->reach_box = PS1_A(St05_event_object_reach_box);
    ORB->f48 = 0;
    ORB->near_slots = 0;
    ORB->f09 = 0;
    ORB->state = 0;
    ORB->f0C = 0;
    ORB->f0F = 0x28;
    ORB->f08 = ORB->f08 + 1;
    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1)) {
        t = (s32)((u32)(s32)ORB->f0D << 2); /* the signed byte sign-extended, shifted unsigned (no left shift of a negative value) */
        if (Sce_flag_test(t + 0x681) != 0) {
            Pool_defer_classE0_free((u8 *)ORB);
            return;
        }
        if (Sce_flag_test(t + 0x682) != 0) {
            ORB->f0C |= 2;
            ORB->f03 += 4;
            Table_lookup_entry_stage((u8 *)ORB, (u8 *)ORB + 3);
            return;
        }
        if (Sce_flag_test(t + 0x683) != 0) {
            ORB->f0C |= 1;
        }
    }
}

u8 Stg_player_in_reach(StgRec *, StgRec *);
s32 Stg_selected_react(StgRec *);

/* The word at +0x48 (the s16 pair f48/f4A read together; PS1-layout, taken from the whole record's bytes, not from the two-byte field). */
#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))

/* A stage object's hit test: when Stg_player_in_reach reports the player (Player_work) in reach, Stg_selected_react may advance the state (+8); then the word at +0x48 with bit 29 set
 * sets the mode +9 = 3 and +0xA = 0 and advances +8, and with bit 31 set (a negative word) the mode +9 = 3, +0xA = 0x1E, bit 3 of +0xC and advances +8. */
void Stg_event_object_wait_trigger(StgRec *obj) {
    if (Stg_player_in_reach(obj, (StgRec *)Player_work) != 0) {
        if (Stg_selected_react(obj) != 0) {
            obj->f08 = obj->f08 + 1;
        }
        if ((W48(obj) & 0x20000000) != 0) {
            obj->f09 = 3;
            obj->state = 0;
            obj->f08 = obj->f08 + 1;
        }
    }
    if (W48(obj) < 0) {
        obj->f09 = 3;
        obj->state = 0x1E;
        obj->f0C |= 8;
        obj->f08++;
    }
}

extern u32 St05_event_object_mode_handlers[];

/* Slot 2 of the event object's state table, after Stg_event_object_init and Stg_event_object_wait_trigger: runs the
 * event kind's handler from St05_event_object_mode_handlers by the record's f09 (0 and 1 Stg_message_event_step, 2 Stg_paid_heal_event_step,
 * 3 Stg_chance_event_step), with the record as its argument. */
void Stg_event_object_run(StgRec *obj) {
    PS1_FN(StgFn, St05_event_object_mode_handlers[obj->f09])(obj);
}

extern s32 Moji_script_table[];

/* Switch on the state byte. 0: sets f09 of the player work to 0x10, clears its byte +0xA and advances. 1: Moji_start_slot_message(0, Moji_script_table[f0B], -1) and advances.
 * 2: advances once the mask 0x08000000 of D_80098A58 is clear. 3: when Camera_is_blending() returns 0 clears the player's f184, f09 and byte +0xA, sets f08 to 1,
 * f09 to 0 and the state to 0. After the switch, if the player's f09 is 0xB or 0xC it calls Moji_work_stop_all, clears the player's f184 and sets f08 to 1, f09 to 0 and the state to 0. */
void Stg_message_event_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->state) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        obj->state = obj->state + 1;
        break;
    case 1:
        Moji_start_slot_message(0, Moji_script_table[obj->f0B], -1);
        obj->state = obj->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (Camera_is_blending() == 0) {
            pl->f184 = 0;
            pl->f09 = 0;
            pl->f0A = 0;
            obj->f08 = 1;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
    }
}

extern u32 D_8008CE08;
extern u32 D_8008CE00;
extern u32 D_8008CE04;
void Player_change_life(s32, s32);
void Stg_flag_681_set(u8 group, u8 index);
extern u32 D_8008CE3C;
/* The paid heal event: shows the message Moji_script_table[f0B]; when the low byte of D_80098A58 (the choice) is 0,
 * Game_zenny_cannot_pay(-0xA) < 0 (too few zenny) shows D_8008CE08, otherwise Game_zenny_add(-0xA, 0, 0) pays 10 zenny and
 * case 8 calls Player_change_life(pl->life_max, 0), which refills the life to life_max, and Stg_flag_681_set(f0D, 2).
 * The same function as st08's Stg_paid_heal_event_step (identical asm: tools/families.py). */
void Stg_paid_heal_event_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->state) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        obj->state++;
        break;
    case 1:
        Moji_start_slot_message(0, Moji_script_table[obj->f0B], -1);
        obj->state++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines. */
            if (!(D_80098A58 & 0xFF)) {
                obj->state++;
            } else {
                obj->state = 0x14;
            }
        }
        break;
    case 3:
        if (Game_zenny_cannot_pay(-0xA) < 0) {
            Moji_start_slot_message(0, D_8008CE08, -1);
            obj->state = 0x14;
        } else {
            Game_zenny_add(-0xA, 0, 0);
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 4:
        pl->f09 = 0x11;
        pl->f0A = 0;
        obj->state++;
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 6:
        if (*(s8 *)&obj->f0E == 0) {
            Sound_queue_command_at(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E = *(s8 *)&obj->f0E - 1;
        }
        break;
    case 7:
        if (*(s8 *)&obj->f0E != 0) {
            obj->f0E = *(s8 *)&obj->f0E - 1;
        } else {
            Moji_start_slot_message(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            pl->f0A = 0;
            Moji_start_slot_message(0, D_8008CE04, -1);
            Sound_queue_command_at(0x13F, &obj->f38);
            Player_change_life(pl->life_max, 0);
            obj->f0C |= 1;
            Stg_flag_681_set((u8)obj->f0D, 2);
            obj->state++;
        }
        break;
    case 9:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 11:
        if (!(D_80098A58 & 0x08000000) && pl->fA7 < 0) {
            obj->state = 0x14;
        }
        break;
    case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        break;
    case 20:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state++;
        }
        break;
    case 21:
        if (Camera_is_blending() == 0) {
            pl->f09 = 0;
            pl->f0A = 0;
            pl->f184 = 0;
            obj->f08 = 1;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
    }
}

s32 Actor_has_weapon_action(s8 *);
extern s16 St05_chance_event_x_offsets[4][2];
extern u32 D_8008CE0C;
void Stg_flags_220_advance(void);
/* The same function as st10's Stg_chance_event_step (identical asm: tools/families.py).
 * Slot 3 of the event object's four-entry handler table St05_event_object_mode_handlers. */
void Stg_chance_event_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *p;
    u32 *m;
    StgPos *q;

    switch (obj->state) {
    case 0:
        pl->fBD |= 0x40;
        if (Actor_has_weapon_action((s8 *)pl) == 0) {
            pl->f09 = 0x10;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 1:
        if (obj->f0C & 2) {
            obj->state = 0x1E;
        } else if (rand() & 1) {
            Stg_flag_681_set(obj->f0D, 1);
            obj->state = 0x14;
            obj->f0C |= 2;
        } else {
            obj->f0E = 0x10;
            obj->state = 0xA;
        }
        break;
    case 10:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 90 differing lines, size 1408 -> 1416 B. */
        if ((s8)obj->f0E == 0) {
            Sound_queue_command_at(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E--;
        }
        break;
    case 11:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 88 differing lines, size 1408 -> 1416 B. */
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else {
            Moji_start_slot_message(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            pl->f0A = 0;
            Moji_start_slot_message(0, D_8008CE04, -1);
            Sound_queue_command_at(0x13F, &obj->f38);
            Player_change_life(pl->life_max, 0);
            obj->state++;
        }
        break;
    case 13:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 14:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_add_fade_step(0);
            obj->state++;
        }
        break;
    case 15:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            pl->f09 = 0x10;
            pl->f0A = 0;
            obj->state++;
        }
        break;
    case 17:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            obj->state = 0x28;
        }
        break;
    case 20:
        obj->f03 += 4;
        Table_lookup_entry_stage((u8 *)obj, &obj->f03);
        m = (u32 *)((u8 *)obj + 0x18); /* PS1-layout: the MATRIX at 0x18 is cleared with word stores, as the original does; matching form: named component stores (with the alignment halfword and the translation words) change 67 listing lines and grow the function from 1408 to 1428 bytes */
        m[0] = 0x1000;
        m[1] = 0;
        m[2] = 0x1000;
        m[3] = 0;
        m[4] = 0x1000;
        m[5] = 0;
        m[6] = 0;
        m[7] = 0;
        RotMatrixY((u32)(obj->f03 & 3) << 10, (MATRIX *)m);
        obj->f0B = 0;
        obj->state++;
        Sound_queue_command_at(0xA4, &obj->f38);
        break;
    case 21:
        p = (StgRec *)Pool_take_small_effect();
        if (p != NULL) {
            p->f00 = 1;
            p->f02 = 0xB;
            p->f03 = 3;
            p->f0E = 0x14;
            p->f0C = 0;
            p->f0D = 0;
            p->f0F = 8;
            q = (StgPos *)((u8 *)p + 0x1C); /* PS1-layout */
            q->x = obj->f38.x + St05_chance_event_x_offsets[obj->f03 & 3][0];
            q->y = obj->f38.y - 0xC8;
            q->z = obj->f38.z;
            p->f09 = 4;
            obj->f0E = 2;
            obj->state++;
        }
        break;
    case 22:
        /* NEEDED (formlint): cast `(s8)` removed (expression): 91 differing lines, size 1408 -> 1416 B. */
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else if (obj->f0B < 8) {
            obj->state--;
            obj->f0B++;
        } else {
            obj->f0B = 0;
            obj->state++;
        }
        break;
    case 23:
        Moji_start_slot_message(0, D_8008CE0C, -1);
        obj->state++;
        break;
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = 0x28;
        }
        break;
    case 30:
        p = (StgRec *)Pool_take_small_effect();
        if (p != NULL) {
            p->f00 = 5;
            p->f02 = 0x80;
            p->f03 = 0x41;
            p->f38 = obj->f38;
            p->f38.y = obj->f38.y - 0x64;
            ((StgRecWords *)obj)->w44 = PS1_A(p); /* PS1-layout */
            obj->f00 &= 0xFD;
            if (!(obj->f0C & 8)) {
                Stg_flags_220_advance();
            }
            Scene_add_fade_step(1);
            obj->f0C |= 4;
            Stg_flag_681_set(obj->f0D, 0);
            obj->state++;
        }
        break;
    case 31:
        p = PS1_P(StgRec, ((StgRecWords *)obj)->w44) /* PS1-layout */;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        if ((s8)p->f00 == 0) {
            obj->state = 0x28;
        }
        break;
    case 40:
        if (Camera_is_blending() == 0) {
            if (!(obj->f0C & 8)) {
                pl->f09 = 0x10;
                pl->f0A = 2;
                pl->f184 = 0;
                pl->fBD &= 0xBF;
            }
            obj->state++;
        }
        break;
    case 41:
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            Pool_defer_classE0_free((u8 *)obj);
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        pl->fBD &= 0xBF;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            Pool_defer_classE0_free((u8 *)obj);
        }
    }
}

/* Is the player (arg1, a record with the same layout) within reach of the stage object obj's position (+0x38) in the direction its byte +3 gives (Bearing_in_opposed_windows_svec, limits 0x1FF)? */
u8 Stg_player_in_reach(StgRec *obj, StgRec *pl) {
    return Bearing_in_opposed_windows_svec((SVECTOR *)&obj->f38, ((obj->f03 << 10) - 0x400) & 0xC00, 0x1FF, (SVECTOR *)&pl->pos, pl->f56, 0x1FF);
}

/* Stg_selected_react: if obj (a stage record) is the player's current selection (D_800B5334 holds its address) it picks a reaction from the flag byte f0C and returns 1,
 * else it returns 0. Bit 1 of f0C gives f09 = 0 and f0B = 0xCB; otherwise bit 0 gives f09 = 1 and f0B = 0xCA; otherwise f09 = 2 and f0B = 0xCC. What f09 and the
 * 0xCA..0xCC values in f0B stand for is not known. */
s32 Stg_selected_react(StgRec *obj) {
    u8 cflags;
    s32 selected;

    /* codegen: the selection test goes through a local; written inline the compiler reuses the loaded address for the later field accesses */
    selected = D_800B5334 == PS1_A(obj);
    if (selected) {
        cflags = obj->f0C;
        if (cflags & 2) {
            obj->f09 = 0;
            obj->f0B = 0xCB;
        } else if (cflags & 1) {
            obj->f09 = 1;
            obj->f0B = 0xCA;
        } else {
            obj->f09 = 2;
            obj->f0B = 0xCC;
        }
        return 1;
    }
    return 0;
}

void Sce_flag_select_in_group(u32 selected_flag);

/* Scene flags 0x220 and 0x221 (Sce_flag_set sets a scene flag, Sce_flag_clear clears one). When both are set: clears both and calls Sce_flag_select_in_group(0x2E0). When only
 * 0x220 is set: clears 0x220 and sets 0x221. When 0x220 is clear: sets 0x220. */
void Stg_flags_220_advance(void) {
    if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) != 0) {
        Sce_flag_clear(0x220U);
        Sce_flag_clear(0x221U);
        Sce_flag_select_in_group(0x2E0);
        return;
    }
    if (Sce_flag_test(0x220U) != 0 || Sce_flag_test(0x221U) == 0) {
        if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) == 0) {
            Sce_flag_clear(0x220U);
            Sce_flag_set(0x221U);
            return;
        }
    }
    Sce_flag_set(0x220U);
}

/* When Game_stage is 0x105: sets scene flag group * 4 + 0x681 + index (Sce_flag_set). */
void Stg_flag_681_set(u8 group, u8 index) {
    s32 t;
    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1)) {
        t = group * 4 + 0x681;
        Sce_flag_set(t + index);
    }
}

extern u32 St05_award_a_handlers[];

/* The per-frame step of the record whose state table starts Stg_award_a_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St05_award_a_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_award_a_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_award_a_handlers[obj->f08])(obj);
}

extern u8 St05_award_a_reach_box[];

/* Sets up the record like Stg_event_object_init (bits 1 and 2 of the first byte, the bank wrapper on +3, the identity matrix turned about Y by +0xF, the colour 0x808080, the table at
 * +0x10, the counter +8 up by one), but first, when +3 is zero, moves the halfword +0x3E into the word +0x44 and clears it. */
void Stg_award_a_init(StgRec *obj) {
    /* unused frame slot shared with the sibling functions Stg_step_aimed_signal, St05_step_kind9_animation_rows, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */
    s32 h;

    ORB->f00 |= 6;
    if (ORB->f03 == 0) {
        h = ORB->spawn_flag;
        ORB->spawn_flag = 0;
        ORB->f44 = h;
    }
    Table_lookup_entry_stage((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((s32)((u32)(s32)ORB->f0F << 6), (MATRIX *)ORB->m);
    ORB->colour = 0x808080;
    ORB->reach_box = PS1_A(St05_award_a_reach_box);
    ORB->f48 = 0;
    ORB->near_slots = 0;
    ORB->f08 = ORB->f08 + 1;
}
#undef ORB

extern u32 St05_award_a_subtype_handlers[];

/* The twin of Stg_step_and_queue_near_entry for the stage object whose kind is the byte +3: runs the handler St05_award_a_subtype_handlers[+3], then, unless the kind is 2, Hit_queue_test(rec, 7, 0, 0) and starts the effect
 * Nearobj_append_single at the record's +0x38 position lowered by 0x2D (a local copy), owner id +1, handle word +0x48, which it clears afterwards. */
void Stg_award_a_update(StgRec *obj) {
    StgPos p;

    /* NEEDED (formlint): reread `obj->f03` x2 cached in a new local of the field's own type: 22 differing lines,
     * size 208 -> 212 B. */
    PS1_FN(StgFn, St05_award_a_subtype_handlers[obj->f03])(obj);
    if (obj->f03 != 2) {
        Hit_queue_test((u8 *)obj, 7, 0, 0);
        p = obj->f38;
        p.y -= 0x2D;
        /* PS1-layout: record views use the explicit byte offsets below. */
        Nearobj_append_single((u8 *)&p, 0x28, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x4000000, 0, 0x80);
        W48(obj) = 0;
    }
}

/* Allocates a record (Pool_take_small_effect); when that works, sets its f00 to 5, f02 to 0x80 and f03 to 0x41, copies the position at +0x38 from this record with y lowered
 * by 0x28, and releases this record (Pool_defer_classE0_free). */
void Stg_award_a_end(StgRec *obj) {
    StgRec *p = (StgRec *)Pool_take_small_effect();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)obj);
    }
}

extern u32 St05_award_a_mode_handlers[];

/* Kind 0 of award object A (slot 0 of the kind table Stg_award_a_update runs by +3): runs the state by f09 (Stg_award_a_wait, _give, _turn).
 * Runs the state handler of a stage record: calls the function that the table St05_award_a_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_award_a_state_run(StgRec *obj) {
    PS1_FN(StgFn, St05_award_a_mode_handlers[obj->f09])(obj);
}

s32 Stg_award_a_ready(StgRec *obj);
void Stg_award_a_part_spawn(StgRec *parent);

/* A stage object's state 0 of its kind-8 table: the player's grab target (D_800B5334) being this object sets mode 1 and clears +0xA; otherwise the word at +0x48 with bit 29
 * set picks mode 2 when Stg_award_a_ready says so, else Stg_award_a_part_spawn and the effect 0x13D at the position (+0x38); a negative word sets mode 0 and advances +8. */
void Stg_award_a_wait(StgRec *obj) {
    s32 w;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f09 = 1;
        obj->state = 0;
        return;
    }
    w = W48(obj);
    if ((w & 0x20000000) != 0) {
        /* NEEDED (formlint): cast `(u8)` removed: 6 differing lines, size 164 -> 160 B. */
        if ((u8)Stg_award_a_ready(obj) != 0) {
            obj->f09 = 2;
            return;
        }
        Stg_award_a_part_spawn(obj);
        Sound_queue_command_at(0x13D, &obj->f38);
        return;
    }
    if (w < 0) {
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
}

/* Switch on the state byte. 0: when Actor_end_check(player) is not 0, sets the player's kind to 3, f09 to 0, f448 to 0x30 and its word at +0xC to 0, and advances.
 * 1: if Stg_award_a_ready(rec) returns a nonzero low byte, acts on the signed f0D: 0 calls Player_post_request(&f38, 2, 0, f0E); 1 does nothing; any other value with the mask
 * 0x80 calls Moji_start_row_message(0, 1, n * 10 / 10, 0) with n = ((f0D & 0x7F) << 8) | f0E and sets scene flag f0C + 0x400; otherwise, when f0E (signed) is not -1, calls
 * Moji_start_row_message(0, 0, f0E, 0) and sets the same flag, and when it is -1 calls Moji_start_row_message(0, 2, 0, 0). A zero return from Stg_award_a_ready also calls
 * Moji_start_row_message(0, 2, 0, 0). Then advances. 2: once the mask 0x08000000 of D_80098A58 is clear, calls Actor_work_clear(player), clears its f184, sets the mask 2 in its
 * f00, and sets f09 and the state to 0. */
void Stg_award_a_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    /* NEEDED (formlint): local `v`: s8 -> s32: 25 differing lines, size 480 -> 476 B. */
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    u32 n;
    u32 scaled;

    switch (obj->state) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->state = obj->state + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 11 differing lines, size 480 -> 476 B. */
        if (Stg_award_a_ready(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                Player_post_request(PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(0, 1, scaled / 10, 0);
                    Sce_flag_set((s8)obj->f0C + 0x400);
                /* NEEDED (formlint): cast `(s8)` removed (expression): 48 differing lines, size 480 -> 460 B. */
                } else if ((s8)obj->f0E != -1) {
                    Moji_start_row_message(0, 0, obj->f0E, 0);
                    Sce_flag_set((s8)obj->f0C + 0x400);
                } else {
                    Moji_start_row_message(0, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(0, 2, 0, 0);
        }
        obj->state = obj->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
}

extern u16 St05_award_a_roll_angles[];


/* Steps a turning actor through sound, matrix rotation, event posting and reset states.
 * Reads the signed heading table St05_award_a_roll_angles and scene flags; updates the record matrix
 * and heading bytes. The actor's game identity is unknown. */
void Stg_award_a_turn(StgRec *rec) {
    MATRIX *matrix;
    s32 table_index;

    switch (rec->state) {
    case 0:
        if (rec->f0D != 1) {
            Sound_queue_command_at(0x13C, &rec->f38);
        }
        rec->f0F = (rec->f0B + 0x10) & 0x3F;
        rec->state++;
    case 1:
        rec->state = rec->state + 1;
    case 2:
        /* NEEDED signed byte: removing the cast changes 1 line. */
        if ((s8)rec->f0F != rec->f0B) {
            ((St05Orb *)rec)->m[0] = 0x1000;
            ((St05Orb *)rec)->m[1] = 0;
            ((St05Orb *)rec)->m[2] = 0x1000;
            ((St05Orb *)rec)->m[3] = 0;
            ((St05Orb *)rec)->m[4] = 0x1000;
            ((St05Orb *)rec)->m[5] = 0;
            ((St05Orb *)rec)->m[6] = 0;
            ((St05Orb *)rec)->m[7] = 0;
            table_index = rec->f0B & 7;
            matrix = (MATRIX *)((u8 *)rec + 0x18); /* PS1-layout */
            /* NEEDED signed lh: removing the cast changes 8 lines, 420 -> 416 B. */
            RotMatrixZ((s16)St05_award_a_roll_angles[table_index] >> 2, matrix);
            RotMatrixY((u32)rec->f0B << 6, matrix);
            rec->f0B = (rec->f0B + 1) & 0x3F;
        } else if (rec->state == 2) {
            rec->state = rec->state + 1;
        }
        break;
    case 3:
        /* NEEDED signed sentinel: comparison/call casts cost 12/18 lines, 420 -> 408/428 B. */
        if (rec->f0D == 1 && (s8)rec->f0E != -1) {
            Player_post_request((s32)PS1_A(&rec->f38), 2, 0, (s8)rec->f0E);
        }
        rec->state = rec->state + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f09 = 0;
            rec->state = 0;
            ((St05Orb *)rec)->f48 = 0;
        }
        break;
    }
}

/* Spawns a companion with Pool_take_classE0_object, copying the parent's f00/f02 and pose with y lowered by 0x50.
 * Links the companion to the parent, starts it at state 2 and advances the parent to state 1.
 * Calls Table_lookup_entry_stage for both records and initializes the parent's matrix with its f0F Y rotation.
 * Nothing happens when no record is free. */
void Stg_award_a_part_spawn(StgRec *parent) {
    StgRec *child;

    child = (StgRec *)Pool_take_classE0_object();
    if (child != NULL) {
        /* Carry Q1: child may alias parent. The asm reads parent->f00 before the child
         * state store, and parent->f38.y before the child link/byte stores below. */
        child->f00 = parent->f00;
        child->f03 = 2;
        child->f02 = parent->f02;
        child->f38 = parent->f38;
        child->f38.y = parent->f38.y - 0x50;
        child->f09 = 0;
        child->f0B = 0;
        STG_SET_HALF_PAIR_WORD(child->vel_x, child->vel_y, PS1_A(parent));
        Table_lookup_entry_stage((u8 *)child, &child->f03);
        parent->f03 = 1;
        Table_lookup_entry_stage((u8 *)parent, &parent->f03);
        STG_SET_HALF_PAIR(parent->pos.z, parent->pos.w, 0x1000, 0); /* the matrix start: m[0][0] = 0x1000, m[0][1] = 0 */
        parent->f1C = 0;
        parent->f20 = 0x1000;
        parent->f24 = 0;
        parent->f28 = 0x1000;
        parent->f2C = 0;
        parent->f30 = 0;
        parent->f34 = 0;
        /* NEEDED (formlint): removing the signed-byte cast changes 1 instruction line. */
        RotMatrixY((s8)parent->f0F * 64, (MATRIX *)((u8 *)parent + 0x18)); /* PS1-layout: matrix view at +0x18 (8 words), libgte call */
        parent->f09 = 0;
    }
}

/* Builds the matrix at +0x18 as identity, turns it about Z by the entry (f0B & 7) of St05_award_a_roll_angles (cast to s16) shifted right by 2 and then about Y by f0B times 64. */
void Stg_award_a_part_pose(StgRec *obj) {
    MATRIX *m;
    u32 k;

    k = obj->f0B & 7; /* read before the matrix stores, for the match */
    m = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
    ((St05Orb *)obj)->m[0] = 0x1000;
    ((St05Orb *)obj)->m[1] = 0;
    ((St05Orb *)obj)->m[2] = 0x1000;
    ((St05Orb *)obj)->m[3] = 0;
    ((St05Orb *)obj)->m[4] = 0x1000;
    ((St05Orb *)obj)->m[5] = 0;
    ((St05Orb *)obj)->m[6] = 0;
    ((St05Orb *)obj)->m[7] = 0;
    /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines, size 140 -> 136 B. */
    RotMatrixZ((s16)St05_award_a_roll_angles[k] >> 2, m);
    RotMatrixY((s32)((u32)obj->f0B << 6), m);
}

void Stg_award_a_burst_spawn(StgRec *obj);

/* Switch on f09 with fallthrough, the companion record child being the one whose address is the word at +0x44. 0: sets the word +0x4C to 0x200000, f09 to 1 and
 * the word +0x48 to f38.y << 16. 1: when the child's word +0xC masked with 0xFFFF00 is 0x100100 calls Stg_award_a_burst_spawn(child); adds 1 to f09. 2: takes
 * the word +0x4C off the word +0x48, stores its high half in f38.y and adds -0x40000 to +0x4C. If child f38.y - 0x50 is (signed) below the new f38.y the child gets
 * f03 0, f08 1, f09 0, words +0x48 and +0x4C 0, Table_lookup_entry_stage(child, child + 3) and an identity matrix at +0x18 rotated about X by 0, Y by f0B << 6 and Z by 0,
 * and this record is released (Pool_defer_classE0_free). Otherwise this record gets an identity matrix at +0x18 turned about Z by the entry (child f0B & 7) of St05_award_a_roll_angles
 * (as s16) and about Y by the signed f0F times 64, and the child's f0B goes up by 1. */
void Stg_award_a_part_move(StgRec *obj) {
    StgRec *child = PS1_P(StgRec, ((StgRecWords *)obj)->w44); /* PS1-layout: +0x44 holds the address of the companion record */
    MATRIX *cm; /* two matrix pointers (companion's and own) rather than one: one shared pointer takes another register */
    MATRIX *am;
    /* NEEDED (formlint): local `top`: u16 -> u32: 15 differing lines, size 504 -> 496 B. */
    /* NEEDED (formlint): local `top`: u16 -> s32: 15 differing lines, size 504 -> 496 B. */
    u16 top;
    /* NEEDED (formlint): local `lim`: s16 -> s32: 17 differing lines, size 504 -> 496 B. */
    s16 lim;

    switch (obj->f09) {
    case 0:
        *(s32 *)((u8 *)obj + 0x4C) = 0x200000; /* PS1-layout */
        obj->f09 = 1;
        *(s32 *)((u8 *)obj + 0x48) = (s32)((u32)(s32)obj->f38.y << 16); /* PS1-layout */
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)child + 0xC) /* PS1-layout */ & 0xFFFF00) == 0x100100) {
            Stg_award_a_burst_spawn(child);
        }
        obj->f09 = obj->f09 + 1;
        /* fallthrough */
    case 2:
        lim = child->f38.y - 0x50; /* computed first and kept in a halfword local: written inline in the condition, the compare is scheduled after the stores */
        *(s32 *)((u8 *)obj + 0x48) = *(s32 *)((u8 *)obj + 0x48) - *(s32 *)((u8 *)obj + 0x4C); /* PS1-layout */
        top = obj->f4A; /* read once into a local: the original reuses the loaded register for the store and the compare */
        obj->f38.y = top;
        *(s32 *)((u8 *)obj + 0x4C) = *(s32 *)((u8 *)obj + 0x4C) + (s32)0xFFFC0000; /* PS1-layout */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 15 differing lines, size 504 -> 496 B. */
        if (lim < (s16)top) {
            child->f03 = 0;
            child->f08 = 1;
            child->f09 = 0;
            *(s32 *)((u8 *)child + 0x48) = 0; /* PS1-layout */
            *(s32 *)((u8 *)child + 0x4C) = 0; /* PS1-layout */
            Table_lookup_entry_stage((u8 *)child, &child->f03);
            /* matching: the matrix is initialised word by word in this order (typed matrix entries change 26 listing lines and the size) */
            cm = (MATRIX *)((u8 *)child + 0x18); /* PS1-layout */
            ((St05Orb *)child)->m[0] = 0x1000;
            ((St05Orb *)child)->m[1] = 0;
            ((St05Orb *)child)->m[2] = 0x1000;
            ((St05Orb *)child)->m[3] = 0;
            ((St05Orb *)child)->m[4] = 0x1000;
            ((St05Orb *)child)->m[5] = 0;
            ((St05Orb *)child)->m[6] = 0;
            ((St05Orb *)child)->m[7] = 0;
            RotMatrixX(0, cm);
            RotMatrixY((s32)((u32)child->f0B << 6), cm);
            RotMatrixZ(0, cm);
            Pool_defer_classE0_free((u8 *)obj);
            return;
        }
        /* matching: word-wise matrix initialisation as above (typed entries change 26 listing lines and the size) */
        ((St05Orb *)obj)->m[0] = 0x1000;
        ((St05Orb *)obj)->m[1] = 0;
        ((St05Orb *)obj)->m[2] = 0x1000;
        ((St05Orb *)obj)->m[3] = 0;
        ((St05Orb *)obj)->m[4] = 0x1000;
        ((St05Orb *)obj)->m[5] = 0;
        ((St05Orb *)obj)->m[6] = 0;
        ((St05Orb *)obj)->m[7] = 0;
        am = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        RotMatrixZ((s16)St05_award_a_roll_angles[child->f0B & 7], am);
        RotMatrixY((s32)((u32)(s32)(*(s8 *)&obj->f0F) << 6), am);
        child->f0B += 1;
        return;
    }
}

s32 Sce_flag_test(u32 flag);
/* Returns 1 when the word +0xC masked with 0xFFFF00 is not 0x100100, the word +0x44 is 0 or names a set scene flag (Sce_flag_test), scene flag f0C + 0x400
 * (f0C signed) is clear and the signed f0E is not -1; otherwise 0. */
s32 Stg_award_a_ready(StgRec *obj) {
    u32 scene_flag;

    scene_flag = ((StgRecWords *)obj)->w44 /* PS1-layout */;
    if ((*(u32 *)((u8 *)obj + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (scene_flag == 0 || Sce_flag_test(scene_flag) != 0) {
            if (Sce_flag_test((s8)obj->f0C + 0x400) == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 3 differing lines, size 136 -> 128 B. */
                if ((s8)obj->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Three times (counter 0..2): allocates a record (Pool_take_class20_actor) and, when that works, sets f00 to 1, f02 to 0x10 and f04 to 1, copies the position at +0x38
 * of obj into its pos, sets f56 to the counter times 0x600 and loads the words f1C/f20/f24 with pos.x/y/z << 16. */
void Stg_award_a_burst_spawn(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)Pool_take_class20_actor();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0x10;
            fx->f04 = 1;
            fx->pos = obj->f38;
            /* NEEDED (formlint): mask `& 0xFF` removed (expression): 36 differing lines, size 200 -> 196 B. */
            fx->f56 = (i & 0xFF) * 0x600;
            fx->f1C = (s32)((u32)fx->pos.x << 16);
            fx->f20 = (s32)((u32)fx->pos.y << 16);
            fx->f24 = (s32)((u32)fx->pos.z << 16);
        }
        i += 1;
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines, size 200 -> 196 B. */
    } while ((u32) (i & 0xFF) < 3U);
}

extern u32 St05_award_b_handlers[];

/* Same shape as Stg_step_and_queue_near_entry: the kind handler St05_award_b_handlers[+8], then the effect Nearobj_append_single at the +0x38 position lowered by 0x2D (a local copy). */
void Stg_award_b_update(ObjHdr *h) {
    St05Fx *rec = (St05Fx *)h;
    StgPos p;

    Hit_queue_test((u8 *)rec, 7, 0, 0);
    PS1_FN(StgFn, St05_award_b_handlers[rec->f08])((StgRec *)rec);
    p = rec->position;
    p.y -= 0x2D;
    Nearobj_append_single((u8 *)&p, 0x32, 0, 0x8000, rec->owner_id, (u8 *)h + 0x48 /* PS1-layout: the handle word, a record member of the enclosing object */, 0x4000000, 0, 0x80);
    rec->near_handle = 0;
}

extern u8 St05_award_b_reach_box[];

/* Sets the mask 6 in f00, moves the word f38.w to the word +0x44 and clears it, calls Table_lookup_entry_stage(rec, &f03), sets an identity matrix at +0x18 turned about Y
 * by the signed f0F << 10, sets f40 to 0x808080 and f10 to the address of St05_award_b_reach_box, clears the words +0x48 and +0x4C and adds 1 to f08. */
void Stg_award_b_init(StgRec *obj) {
    s32 scene_flag;
    u8 *r = (u8 *)obj;
    /* unused frame slot shared with the sibling functions Stg_step_aimed_signal, St05_step_kind9_animation_rows, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: keeps the original's 0x28-byte frame */

    obj->f00 |= 6;
    scene_flag = obj->f38.w;
    obj->f38.w = 0;
    ((St05Orb *)obj)->f44 = scene_flag;
    Table_lookup_entry_stage(r, &obj->f03);
    /* the matrix is initialised word by word (including the alignment halfword and translation words); component stores grow the function 164 -> 184 bytes */
    *(s32 *)(r + 0x18) = 0x1000; /* PS1-layout */
    *(s32 *)(r + 0x1C) = 0; /* PS1-layout */
    *(s32 *)(r + 0x20) = 0x1000; /* PS1-layout */
    *(s32 *)(r + 0x24) = 0; /* PS1-layout */
    *(s32 *)(r + 0x28) = 0x1000; /* PS1-layout */
    *(s32 *)(r + 0x2C) = 0; /* PS1-layout */
    *(s32 *)(r + 0x30) = 0; /* PS1-layout */
    *(s32 *)(r + 0x34) = 0; /* PS1-layout */
    RotMatrixY((s32)((u32)(s32)*(s8 *)&obj->f0F << 10), (MATRIX *)(r + 0x18)); /* PS1-layout */
    obj->f40 = 0x808080;
    obj->f10 = (s32)PS1_A(St05_award_b_reach_box);
    *(s32 *)(r + 0x48) = 0; /* PS1-layout */
    *(s32 *)(r + 0x4C) = 0; /* PS1-layout */
    obj->f08 = obj->f08 + 1;
}

/* Adds 1 to f08 when D_800B5334 equals this record's address; then, if the word +0x48 is negative, sets f08 to 3. */
void Stg_award_b_wait(StgRec *obj) {
    if (D_800B5334 == PS1_A(obj)) {
        obj->f08 = obj->f08 + 1;
    }
    if (W48(obj) < 0) {
        obj->f08 = 3;
    }
}

s32 Stg_award_b_ready(StgRec *obj);

/* Same steps as Stg_award_a_give, driven by f09 instead of the state byte and with Stg_award_b_ready as the check; the Moji_start_row_message calls take 1 as their first
 * argument, and the last step sets f08 to 1 and f09 to 0 once the mask 0x08000000 of D_80098A58 is clear (after Actor_work_clear(player), the player's f184 cleared and
 * the mask 2 set in its f00). */
void Stg_award_b_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    /* NEEDED (formlint): local `v`: s8 -> s32: 25 differing lines, size 492 -> 488 B. */
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    s32 n;
    s32 scaled;

    switch (obj->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 11 differing lines, size 492 -> 488 B. */
        if (Stg_award_b_ready(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                Player_post_request(PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(1, 1, scaled / 10, 0);
                    Sce_flag_set((s8)obj->f0C + 0x400);
                /* NEEDED (formlint): cast `(s8)` removed (expression): 51 differing lines, size 492 -> 472 B. */
                } else if ((s8)obj->f0E != -1) {
                    Moji_start_row_message(1, 0, obj->f0E, 0);
                    Sce_flag_set((s8)obj->f0C + 0x400);
                } else {
                    Moji_start_row_message(1, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(1, 2, 0, 0);
        }
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f08 = 1;
            obj->f09 = 0;
        }
        break;
    }
}

/* Same body as Stg_award_a_end: allocates a record (Pool_take_small_effect), sets its f00 to 5, f02 to 0x80, f03 to 0x41, copies the position at +0x38 with y lowered by 0x28
 * and releases this record (Pool_defer_classE0_free). */
void Stg_award_b_end(StgRec *obj) {
    StgRec *p = (StgRec *)Pool_take_small_effect();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)obj);
    }
}

/* Returns 1 when the word +0x44 is 0 or names a set scene flag (Sce_flag_test), scene flag f0C + 0x400 is clear and the signed f0E is not -1; otherwise 0. */
s32 Stg_award_b_ready(StgRec *obj) {
    u32 scene_flag = ((StgRecWords *)obj)->w44; /* PS1-layout */

    if (scene_flag == 0 || Sce_flag_test(scene_flag) != 0) {
        if (Sce_flag_test(obj->f0C + 0x400) == 0) {
            if (*(s8 *)&obj->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 St05_route_group_handlers[];

/* The per-frame step of the record whose state table starts Stg_stage_slots_create: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St05_route_group_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_stage_slots_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_route_group_handlers[obj->f08])(obj);
}

extern StgCountEnt St05_route_group_counts[];
extern u32 St05_route_group_actors[];
/* The 32-slot record pool (0x10C bytes a slot) starting at Pool_class60_records. */
extern u8 Pool_class60_records[];
/* Creates record-pool slots for the stage and entry-point selection.
 * St05_route_group_counts supplies each group count; St05_route_group_actors holds the slots.
 * A nonzero entry point or unsupported stage releases this record.
 * The spawned objects have no established game name. */
void Stg_stage_slots_create(StgRec *rec) {
    s16 index; /* halfword loop index: widening it to s32 changes 51 lines and shrinks the function from 536 to 508 bytes; asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    StgRec *slot;
    /* Game_work (the byte array Game_work) as a one-use pointer: the asm holds its
     * address from entry to the +0x51 entry-point read, no call between (11-02 ruling).
     * A direct Game_work[0x51] read gives 532/536 B and 25 differing lines. */
    const s8 *game_work = Game_work;

    switch (*(s8 *)&Game_stage) {
    case STAGE_DOWNTOWN:
        if (D_800C1B62[0] == 0) {
            rec->f03 = 0;
        } else if (D_800C1B62[0] == 1) {
            rec->f03 = 1;
        } else if (D_800C1B62[0] < 8) {
            rec->f03 = 2;
        } else {
            rec->f03 = 3;
        }
        break;
    case STAGE_CITY_HALL:
        if (D_800C1B62[0] == 0) {
            rec->f03 = 4;
        } else if (D_800C1B62[0] < 6) {
            rec->f03 = 5;
        } else if (D_800C1B62[0] < 8) {
            rec->f03 = 6;
        } else {
            rec->f03 = 7;
        }
        break;
    case STAGE_UPTOWN:
        if (D_800C1B62[0] < 8) {
            rec->f03 = 8;
        } else {
            rec->f03 = 9;
        }
        break;
    case STAGE_OLD_CITY:
        rec->f03 = 0xA;
        break;
    default:
        rec->f03 = 0xFF;
        break;
    }
    if (game_work[0x51] /* Game_work entry point */ != 0) {
        rec->f03 = 0xFF;
    }
    if (rec->f03 == 0xFF) {
        Pool_defer_classE0_free((u8 *)rec);
        return;
    }
    for (index = 0; index < St05_route_group_counts[rec->f03].count; index++) {
        slot = (StgRec *)Pool_take_class60_actor();
        if (slot == NULL) {
            continue;
        }
        slot->f00 = 5;
        slot->f02 = 4;
        slot->f0C = rec->f03;
        slot->f0D = index;
        *((u8 *)rec + 0x14 + index) = ((u32)PS1_A(slot) - (u32)PS1_A(Pool_class60_records)) / 0x10C; /* PS1-layout */
        St05_route_group_actors[index] = PS1_A(slot);
    }
    rec->f08++;
}

void Stg_route_group_unpack_slots(u8 *);
void Stg_route_group_keep_distance(StgRec *);
void Stg_route_group_check_stops(StgRec *);

/* Calls Stg_route_group_unpack_slots(rec), Stg_route_group_keep_distance(rec) and Stg_route_group_check_stops(rec). */
void Stg_route_group_step(StgRec *obj) {
    Stg_route_group_unpack_slots((u8 *)obj);
    Stg_route_group_keep_distance(obj);
    Stg_route_group_check_stops(obj);
}


/* For each index below the count of the table entry St05_route_group_counts[f03] calls Pool_defer_class60_free on the record whose address St05_route_group_actors[index] holds, then releases this record
 * (Pool_defer_classE0_free). */
void Stg_group_release_members(StgRec *obj) {
    /* NEEDED (formlint): local `i`: s16 -> s32: 32 differing lines, size 176 -> 156 B. */
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */

    for (i = 0; i < St05_route_group_counts[obj->f03].count; i++) {
        Pool_defer_class60_free(PS1_P(u8, St05_route_group_actors[i]));
    }
    Pool_defer_classE0_free((u8 *)obj);
}

/* Slot 3 of the route group table St05_route_group_handlers returns without updating the record. */
void Stg_idle_route_group_3(StgRec *obj) {}

extern u8 St05_route_group_pool_indices[];

/* For each index below the count of St05_route_group_counts[byte 3], unpacks the bytes of the words at +0x14 into St05_route_group_pool_indices[index] (the low byte of word index >> 2 shifted right by
 * (index & 3) * 8). */
void Stg_route_group_unpack_slots(u8 *record_bytes) {
    /* NEEDED (formlint): local `i`: s16 -> s32: 31 differing lines, size 176 -> 144 B. */
    s16 i; /* asm: `sll v1,a1,16; sra v1,v1,16` narrows the counter (a1/v1) that an addiu steps */
    u32 word;

    word = 0;
    for (i = 0; i < St05_route_group_counts[((StgRec *)record_bytes)->f03].count; i++) {
        if ((i & 3) == 0) {
            word = ((u32 *)(record_bytes + 0x14))[i >> 2]; /* PS1-layout */
            St05_route_group_pool_indices[i] = word;
        } else {
            St05_route_group_pool_indices[i] = word >> ((i & 3) * 8);
        }
    }
}

/* The flag byte and the timer halfword of the sub-record at 0xCC (PS1-layout: StgRec 0xDB and 0xE8). */
typedef struct {
    u8 pad00[0xF];
    u8 flags;         /* 0x0F (StgRec fDB) */
    u8 pad10[0xC];
    s16 timer;        /* 0x1C (StgRec fE8) */
} StgSubCCTimer;
PS1_LAYOUT(StgSubCCTimer, 0x1E);
void Stg_route_check_separation(StgRec *, StgRec *);
s16 Stg_route_way_clear(StgRec *, StgRec *);
/* Per-frame spacing pass over the route actors of a group (the record's f03 picks the group): each actor's flags 0x06 (fDB) are
 * cleared and Stg_route_check_separation runs it against every other one. A waiting actor (sub flag 0x20) moves on (flag 0x01,
 * unless 0x40; 0x30 cleared) when its counter fE8 reaches 16: +1 per update in which Stg_route_way_clear holds against all the others,
 * 0 when one blocks. With 0x50 set it first counts fE8 down, then seeds it to 15 and checks in that update: one clear check releases it. */
void Stg_route_group_keep_distance(StgRec *obj) {
    StgRec *actor;
    StgSubCCTimer *sub;
    /* NEEDED (formlint): local `j`: s16 -> s32: 63 differing lines, size 744 -> 712 B. */
    s16 j;   /* narrow loop index kept: widening it to s32 changes 54 lines and shrinks the function from 744 to 712 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */
    /* NEEDED (formlint): local `hit`: s16 -> s32: 35 differing lines, size 744 -> 740 B. */
    s16 hit; /* narrow result kept: s32 changes 33 lines and shrinks the function from 744 to 740 bytes */
    /* NEEDED (formlint): local `i`: s16 -> s32: 76 differing lines, size 744 -> 704 B. */
    s16 i;   /* narrow loop index kept: s32 changes 60 lines and shrinks the function from 744 to 704 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */

    hit = 0;
    for (i = 0; i < St05_route_group_counts[obj->f03].count; i++) {
        actor = (StgRec *)(Pool_class60_records + St05_route_group_pool_indices[i] * 0x10C); /* PS1-layout: 0x10C-byte slots */
        actor->fDB &= 0xF9;
        sub = (StgSubCCTimer *)((u8 *)actor + 0xCC); /* PS1-layout */
        for (j = 0; j < St05_route_group_counts[obj->f03].count; j++) {
            if (i != j) {
                Stg_route_check_separation(actor, (StgRec *)(Pool_class60_records + St05_route_group_pool_indices[j] * 0x10C)); /* PS1-layout */
            }
        }
        if (sub->flags & 0x20) {
            if ((sub->flags & 0x50) == 0x50) {
                if (sub->timer > 0) {
                    sub->timer--;
                    continue;
                }
                sub->flags &= 0xEF;
                sub->timer = 0xF;
            }
            for (j = 0; j < St05_route_group_counts[obj->f03].count; j++) {
                if (i != j) {
                    hit = Stg_route_way_clear(actor, (StgRec *)(Pool_class60_records + St05_route_group_pool_indices[j] * 0x10C)); /* PS1-layout */
                    if (hit == 0) {
                        break;
                    }
                }
            }
            if (hit != 0) {
                sub->timer = (u16)sub->timer + 1;
                if (sub->timer >= 0x10) {
                    sub->timer = 0;
                    if (!(sub->flags & 0x40)) {
                        sub->flags |= 1;
                    }
                    sub->flags &= 0xCF;
                }
            } else {
                sub->timer = 0;
            }
        }
    }
}

/* Compares route actors on the same axis cell using signed separation.
 * A nearer accepted actor can lower the target speed and sets mask 0x02;
 * separation below 0x3C0 sets mask 0x04 and a zero target speed. Saves the accepted distance. */
/* FAKEMATCH(F1, edited body): single-statement boundaries around the speed comparison and the mask 0x02 store (ruling 2026-11-18). */
void Stg_route_check_separation(StgRec *obj, StgRec *other) {
    StgSubCC *cell = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    StgSubCC *other_cell = (StgSubCC *)((u8 *)other + 0xCC); /* PS1-layout */
    /* Four flag bytes combine to at most 0x3FFF. Widening directions gives 568 B
     * instead of 572 B and 33 differing lines. */
    u16 directions;
    s16 obj_axis_cell;
    s16 other_axis_cell; /* Widening either axis cell gives 568 B and 34 or 35 differing lines. */
    s32 distance_limit;
    s32 signed_distance;
    s32 speed_delta;
    s32 narrow_distance;
    s16 other_speed; /* Widening the speed cache gives 560 B instead of 572 B (37 differing lines). */

    directions = obj->fD9 | (obj->fD8 << 2) | (other->fD9 << 4) | (other->fD8 << 6);
    if (directions & 1) {
        obj_axis_cell = (obj->pos.z >> 9) + 0x40;
        /* See docs/hard/hard-m7-retry45o.md for the position and f09 cache trials. */
        other_axis_cell = (other->pos.z >> 9) + 0x40;
        if (obj->f09 == 2 && (directions & 0xC) == 8) {
            obj_axis_cell += 1;
        }
        /* The same log records the separate other->f09 cache trial. */
        if (other->f09 == 2 && ((directions & 0x30) == 0 || (directions & 0xF3) == 0xB3 || (directions & 0xF3) == 0x91)) {
            other_axis_cell += 1;
        }
    } else {
        obj_axis_cell = (obj->pos.x >> 9) + 0x40;
        other_axis_cell = (other->pos.x >> 9) + 0x40;
        if (obj->f09 == 2 && (directions & 0xC) == 0xC) {
            obj_axis_cell += 1;
        }
        if (other->f09 == 2 && ((directions & 0x30) == 0x10 || (directions & 0xF3) == 0xE2 || (directions & 0xF3) == 0xC0)) {
            other_axis_cell += 1;
        }
    }
    if (obj_axis_cell != other_axis_cell) {
        return;
    }
    /* See docs/hard/hard-m7-retry45o.md for the obj->vel_x cache trial. */
    speed_delta = obj->vel_x - other->vel_x;
    distance_limit = (speed_delta * ((speed_delta >> 4) + 6)) >> 4;
    if (obj->vel_x > 0x100 || obj->vel_x == 0) {
        distance_limit += 0x600;
    } else {
        distance_limit += 0x400;
    }
    if (directions & 1) {
        signed_distance = ((directions & 3) - 2) * (other->pos.x - obj->pos.x);
        narrow_distance = (s32)((u32)signed_distance << 16) >> 16;
    } else {
        signed_distance = ((directions & 3) - 1) * (other->pos.z - obj->pos.z);
        narrow_distance = (s32)((u32)signed_distance << 16) >> 16;
    }
    if (narrow_distance < 0 || narrow_distance >= distance_limit || narrow_distance >= cell->f14) {
        return;
    }
    other_speed = other_cell->f10;
    do {
        if (obj->vel_x > other_speed) {
            cell->f10 = other_speed;
        }
    } while (0);
    do {
        cell->flags |= 2;
    } while (0);
    if (narrow_distance < 0x3C0) {
        cell->flags |= 4;
        cell->f10 = 0;
    }
    cell->f14 = signed_distance;
}

/* Four halfwords of a box (PS1-layout, 8 bytes). */
typedef struct {
    s16 w0, w1, w2, w3;
} StgBox;
PS1_LAYOUT(StgBox, 8);

s16 Stg_route_cell_clear(StgBox *box, s16 direction, s16 forward_gap, s16 side_gap);

/* Whether the way of the route actor `actor` is clear of `other`: takes the actor's grid cell (pos >> 9, one further along when
 * its heading fD9 is 2 or 3) and the other's, and runs Stg_route_cell_clear for each cell that `entry_flags`, the flag byte of the
 * actor's current route entry, marks (up to eight tests); returns 0 when one is taken, else 1. */
s16 Stg_route_way_clear(StgRec *actor, StgRec *other) {
    StgBox box;
    StgSubCC *sub = (StgSubCC *)((u8 *)actor + 0xCC); /* PS1-layout */
    s16 heading; /* s16 needed: s32 is 17 differing lines, 568 -> 564 B */
    u32 entry_flags;
    s32 ok;
    s32 cx;
    s32 cz;

    heading = actor->fD9;
    cx = (actor->pos.x >> 9) + 0x40;
    if (heading == 3) {
        box.w0 = cx + 1;
    } else {
        box.w0 = cx;
    }
    cz = (actor->pos.z >> 9) + 0x40;
    if (heading == 2) {
        box.w1 = cz + 1;
    } else {
        box.w1 = cz;
    }
    box.w2 = (other->pos.x >> 9) + 0x40;
    box.w3 = (other->pos.z >> 9) + 0x40;
    entry_flags = PS1_P(u8, sub->cell_table + sub->cell * 8)[3]; /* PS1-layout */
    ok = 1;
    if ((!(entry_flags & 1) || Stg_route_cell_clear(&box, heading, 1, 0x10) != 0)
        && (!(entry_flags & 0x10) || Stg_route_cell_clear(&box, (heading + 2) & 3, -1, 0x10) != 0)
        && (!(entry_flags & 2) || Stg_route_cell_clear(&box, heading, 2, 0x10) != 0)
        && (!(entry_flags & 0x20) || Stg_route_cell_clear(&box, (heading + 2) & 3, -2, 0x10) != 0)
        && (!(entry_flags & 4) || Stg_route_cell_clear(&box, heading, 3, 0x10) != 0)
        && (!(entry_flags & 0x40) || Stg_route_cell_clear(&box, (heading + 2) & 3, -3, 0x10) != 0)
        && (!(entry_flags & 8) || Stg_route_cell_clear(&box, (heading + 3) & 3, -1, 0x10) != 0)) {
        if ((entry_flags & 0x80) && Stg_route_cell_clear(&box, (heading + 3) & 3, 0, 6) == 0) {
            ok = 0;
        }
    } else {
        ok = 0;
    }
    return ok;
}

/* One cell test of Stg_route_way_clear. The box holds the route actor's cell (x, z) and the other actor's cell (x, z); returns 0 when
 * the other's cell lies the given number of cells from the actor's along the side (0..3) and within the span beside it, else 1. The result and every local are s16
 * (the callers sign-extend the result); the figures of an s32 local are on its line. */
s16 Stg_route_cell_clear(StgBox *box, s16 direction, s16 forward_gap, s16 side_gap) {
    /* NEEDED (formlint): local `actor_x`: s16 -> s32: 43 differing lines, size 408 -> 384 B. */
    s16 actor_x = box->w0; /* s32 here: 43 differing lines, 408 -> 384 B (the sign extensions fold away) */
    /* NEEDED (formlint): local `actor_z`: s16 -> s32: 44 differing lines, size 408 -> 384 B. */
    s16 actor_z = box->w1; /* s32: 44 lines, 384 B */
    /* NEEDED (formlint): local `other_x`: s16 -> s32: 41 differing lines, size 408 -> 376 B. */
    s16 other_x = box->w2; /* s32: 41 lines, 376 B */
    /* NEEDED (formlint): local `other_z`: s16 -> s32: 40 differing lines, size 408 -> 376 B. */
    s16 other_z = box->w3; /* s32: 40 lines, 376 B */
    /* NEEDED (formlint): local `res`: s16 -> s32: 9 differing lines, size 408 -> 404 B. */
    s16 res = 1; /* s32: 9 lines, 404 B (the constant 1 is shared with the switch compare) */
    /* NEEDED (formlint): local `lo`: s16 -> s32: 17 differing lines. */
    s16 lo; /* s32: 17 lines (lo and hi swap registers) */
    /* NEEDED (formlint): local `hi`: s16 -> s32: 7 differing lines. */
    s16 hi; /* s32: 7 lines */

    switch (direction) {
    case 0:
        if (other_z == actor_z - forward_gap) {
            lo = other_x;
            hi = actor_x;
            if (lo >= hi - side_gap && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    case 1:
        if (other_x == actor_x - forward_gap) {
            lo = other_z;
            if (lo >= actor_z - 1 && actor_z + side_gap >= lo) {
                res = 0;
            }
        }
        break;
    case 2:
        if (other_z == actor_z + forward_gap) {
            lo = other_x;
            if (lo >= actor_x - 1 && actor_x + side_gap >= lo) {
                res = 0;
            }
        }
        break;
    case 3:
        if (other_x == actor_x + forward_gap) {
            lo = other_z;
            hi = actor_z;
            if (lo >= hi - side_gap && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    }
    return res;
}


void Stg_route_member_check_stop(StgRec *);

/* For each index below the count of the table entry St05_route_group_counts[f03], calls Stg_route_member_check_stop on the record at Pool_class60_records + St05_route_group_pool_indices[index] * 0x10C. */
void Stg_route_group_check_stops(StgRec *obj) {
    /* NEEDED (formlint): local `i`: s16 -> s32: 27 differing lines, size 196 -> 180 B. */
    s16 i; /* asm: `sll v0,s0,16; sra v0,v0,16` narrows the counter (s0/v0) that an addiu steps */

    for (i = 0; i < St05_route_group_counts[obj->f03].count; i++) {
        Stg_route_member_check_stop((StgRec *)(Pool_class60_records + St05_route_group_pool_indices[i] * 0x10C /* PS1-layout */));
    }
}

/* Reads the byte 2 of the 8-byte entry fDA of the table at fCC (a). Returns at once if the mask 0x20 of fDB is set. If the mask 0x10 of fDB is set: clears fDC and,
 * when f44 is 0, either sets the masks 0x60 in fDB (mask 0x80 of a set; the halfword fE8 becomes 0xF, 0x1E or 0xF0 for a & 0xE0 equal to 0x80, 0xA0 or anything else) or
 * sets the mask 0x20 in fDB (mask 0x80 clear), then clears f4C. If the mask 0x10 is clear and the mask 2 of fDB is clear, sets fDC to 0x140 when the mask 1 of fDB is set,
 * else to the byte 2 of the 8-byte entry f0D of the table at fD0, shifted left by 4. */
void Stg_route_member_check_stop(StgRec *obj) {
    u32 a = PS1_P(u8, obj->fCC + obj->fDA * 8)[2]; /* PS1-layout */
    u32 f = obj->fDB;
    u32 m = a & 0xE0;

    if (f & 0x20) {
        return;
    }
    if (f & 0x10) {
        obj->fDC = 0;
        if (obj->vel_x != 0) {
            return;
        }
        if (a & 0x80) {
            obj->fDB |= 0x60;
            /* NEEDED (formlint): cast `(u8)` removed (expression): 3 differing lines. */
            if ((u8) m == 0x80) {
                *(s16 *)&obj->fE8 = 0xF;
            /* NEEDED (formlint): cast `(u8)` removed (expression): 3 differing lines. */
            } else if ((u8) m == 0xA0) {
                *(s16 *)&obj->fE8 = 0x1E;
            } else {
                *(s16 *)&obj->fE8 = 0xF0;
            }
        } else {
            obj->fDB |= 0x20;
        }
        obj->accel_x = 0;
    } else if (!(f & 2)) {
        s32 v;

        if (f & 1) {
            v = 0x140;
        } else {
            v = PS1_P(u8, obj->fD0 + obj->f0D * 8)[2] << 4; /* PS1-layout */
        }
        obj->fDC = v;
    }
}

extern u32 St05_hold_marker_handlers[];

/* Calls the handler that St05_hold_marker_handlers holds at f08 with the record, then clears the word at f48. */
void Stg_run_state_clear_f48(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St05_hold_marker_handlers[rec->f08])(rec);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
}

extern u8 St05_scaled_model_on_ground_reach_box[];

/* Mode 0 of St05_hold_marker_handlers: sets the model up at quarter scale and places it 0xA above the ground height under it (negative Y is up),
 * then goes on to mode 1. Sets the mask 6 in f00, calls Table_lookup_entry_stage(rec, NULL) and builds the matrix at +0x18 (entries 0x1000 at +0x18, f20 and f28, zeros in f1C, f24, f2C, f30 and f34)
 * scaled by 0x400 on each axis (ScaleMatrix). Sets f38.y to Map_probe_floor(&f38, NULL, 0, f01) - 0xA, f40 to 0x808080 and f10 to the address of St05_scaled_model_on_ground_reach_box, clears the words
 * +0x48 and +0x4C and f09, and adds 1 to f08. */
void St05_init_scaled_model_on_ground(StgRec *obj) {
    VECTOR sc;
    s32 h;

    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    ((St05Orb *)obj)->m[0] = 0x1000;
    obj->f20 = 0x1000;
    obj->f28 = 0x1000;
    obj->f1C = 0;
    obj->f24 = 0;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    /* matching form: the scale is stored z, y, x (forward order swaps two stack-store offsets) */
    sc.vz = 0x400;
    sc.vy = 0x400;
    sc.vx = 0x400;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), &sc); /* PS1-layout */
    h = Map_probe_floor((u8 *)obj + 0x38 /* PS1-layout */, NULL, 0, obj->f01);
    obj->f40 = 0x808080;
    obj->f38.y = h - 0xA;
    obj->f10 = PS1_A(St05_scaled_model_on_ground_reach_box);
    ((St05Orb *)obj)->f48 = 0;
    ((St05Orb *)obj)->near_slots = 0;
    obj->f09 = 0;
    obj->f08++;
}


/* Waits on the scenario flag while registering contact. Player
 * contact or the timeout sets flag 0x670 and advances the actor. */
void St05_step_actor_flag_670_wait(StgRec *actor) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Sce_flag_test(0x670) == 0) {
        if (actor->f0D != 0) {
            actor->f0D = actor->f0D - 1;
        } else if (actor->f0C == 0) {
            actor->f09 = 0;
            actor->f08 += 1;
            Sce_flag_set(0x670);
            return;
        } else {
            actor->f0C = actor->f0C - 1;
            actor->f0D = 0x3C;
        }
    }
    if (PS1_P(StgRec, pl->f184) == actor) {
        actor->f09 = 0xA;
        actor->f08 += 1;
        Sce_flag_set(0x670);
        return;
    }
    /* PS1-layout: record views use the explicit byte offsets below. */
    Nearobj_append_single((u8 *)actor + 0x38, 0x28, 0, 0x8000, actor->f01, (u8 *)actor + 0x48, 0x04000000, 0, 0x80);
}
