/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/st05obj.h"
#include "ovl/stgrec.h"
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
s32 func_8003648C(void *, u8 *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
void St05_spawn_timed_offset_effect(StgRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
extern s8 D_800C1B10[];
void Pool_defer_classE0_free(u8 *arg0);
void func_800318D8(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void func_80031824(u8 *arg0);
extern u32 D_8012D9C4[], D_8012DB04[], D_8012DB2C[], D_8012DBEC[], D_8012DC1C[], D_8012DC30[];
void Stg_install_kind_handlers(void);
extern u32 D_8012DCFC[], D_8012DFB8[], D_8012E1F4[], D_8012E438[];
extern u32 D_8012E208[], D_8012E2D0[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 D_8012E44C[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void Map_overlay_select_stage_row(s32);
void St05_apply_chapter_lock_rows(void);
s32 Map_cell_tile(s16 *);
void Stg_entry_setup(void);
void Title_step_linked_actor_modes(TitleCtl *controller);
s32 func_8001A050(s32 arg0, StgPos *arg1);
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
void func_80030150(s32 *, s16 *);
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
extern s16 D_800B51B8;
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
extern u16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F0;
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
void func_800176DC(void *src, void *dst, s32 blocks);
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
void func_80031988(u8 *arg0);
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
    u16 f06;        /* 0x06 */
    u16 f08;        /* 0x08 */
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
extern u32 D_80130224[], D_801302AC[];
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void Scene_reset_script_counters(void);
void Sound_queue_command(u16, s32, s32);
void func_8001F158(void);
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
void func_8002EE90(s32 a, s32 b);
extern s32 St05_message_78_scene_cues;
void St05_init_scene_cue_script(StgRec *arg0);
void Stg_run_row_handler_d(StgHdlRec *arg0);
extern s32 St05_area_lock_ids;
extern StgEnt8 St05_area_lock_flag_rows[];
extern s32 D_800989FC;
extern s8 D_800C1B62[];
void Stg_bind_window_node_to_tile(void);
extern u32 St05_area_scene_handlers[], D_80130930[];
extern TitleCtl D_800989F8;
/* Run the handler the current entry D_800C1B61 selects on the title controller: from the stage's own table while the scene
 * flag 0x1FF is clear (a stage byte of 0xB sets the flag instead), then from the table the stage byte D_800C1B62 selects
 * once the flag is set. */
void Stg_run_area_scene_handler(void);
extern s32 D_80130A2C, D_80130A34;
extern s16 D_80130A3C[];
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
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void St05_step_actor_cue_scene_3_then_free(StgRec *arg0);
extern u32 St05_offset_actor_handlers[];
void St05_dispatch_offset_actor(ObjHdr *arg0);
extern u32 St05_offset_actor_mode_handlers[];
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032488(void *rec);
void St05_offset_actor_frame_update(StgRec *arg0);
void St05_defer_record_3C0_free_BE44(StgRec *arg0);
void St05_step_offset_actor_animation_21(StgRec *arg0);
extern u32 D_80130B3C[];
void Stg_run_state_clear_f35C_b(ObjHdr *h);
extern u32 D_80098844;
extern u8 D_80130B60[];
void func_8002F9C4(u8 *, u8 *);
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
extern u8 D_80131194[];
s32 Stg_near_walk_anim(u8);
extern u8 D_801311F4[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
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
extern u8 D_80131230[][16];
extern u8 D_80131220[];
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
void func_80063BC8(s32, s32, s32, s32);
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
u32 func_8003A13C(void);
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
void func_80031824(u8 *);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);
void func_80051B68(u8 *, s32, s32, u32);
void St05_update_mode_object(StgRec *arg0);
void St05_defer_record_3C0_free_00BC(StgRec *arg0);
void Stg_advance_from_state_0_clear_fAC(StgRec *arg0);
void St05_step_raid_actor_animation_13(StgRec *arg0);
/* Turn toward the player during two timed animation phases, advancing the
 * state when each countdown expires. */
#ifdef NON_MATCHING
/* FUNCTIONAL: cancelling pointer steps remain; plain decrement form is 12
 * lines / 300 B versus 304 B. Independent fixture covers all states and timer
 * wrap. Cast the countdown to u32 before shifting to keep top-bit values
 * defined; this preserves the 0-line / 304 B NON_MATCHING result. */
void Stg_run_turn_countdown(StgRec *rec) {
    u8 *countdown = (u8 *)rec + 0x368; /* PS1-layout: the countdown-record; its halfword at +4 is the step's countdown, at +0xA the wander angle */
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    char state = rec->state;
    u16 frames_left;
    int angle; /* sum of the two signed halfword angles */

    switch (state) {
    case 0:
        rec->anim_id = 1;
        rec->state = rec->state + 1;
        rec->f64 = 0x20;
        *(s16 *)(countdown + 4) /* PS1-layout */ = 0x28;
        /* fallthrough */
    case 1:
        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f64)) & 0xFFF;
        frames_left = *(u16 *)(countdown + 4) /* PS1-layout */ - 1;
        goto count;
    case 2:
        rec->anim_id = 0;
        rec->state = rec->state + 1;
        *(s16 *)(countdown + 4) /* PS1-layout */ = 0x14;
        break;
    case 3:
        angle = rec->f56 + *(s16 *)(countdown + 0xA) /* PS1-layout */;
        *(u16 *)(countdown + 0xA) /* PS1-layout */ = (*(u16 *)(countdown + 0xA) /* PS1-layout */ + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
        countdown++; /* the no-op pair is what the permuter found to give the original's schedule (the load of the countdown after the store) */
        countdown--;
        frames_left = *(u16 *)(countdown + 4) /* PS1-layout */ - 1;
    count:
        *(u16 *)(countdown + 4) /* PS1-layout */ = frames_left;
        if (((u32)frames_left << 16) == 0) {
            rec->state = rec->state + 1;
        }
        break;
    case 4:
        break; /* empty, for matching only: without the case the switch compiles to another dispatch (measured: 312 bytes against 304) */
    }
}
#else
/* PS1EXACT(M1/D2): the measured exact C: the cancelling countdown++/-- pair and the empty fifth case */
void Stg_run_turn_countdown(StgRec *rec) {
    u8 *countdown = (u8 *)rec + 0x368; /* PS1-layout: the countdown-record; its halfword at +4 is the step's countdown, at +0xA the wander angle */
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    char state = rec->state;
    u16 frames_left;
    int angle; /* sum of the two signed halfword angles */

    switch (state) {
    case 0:
        rec->anim_id = 1;
        rec->state = rec->state + 1;
        rec->f64 = 0x20;
        *(s16 *)(countdown + 4) /* PS1-layout */ = 0x28;
        /* fallthrough */
    case 1:
        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f64)) & 0xFFF;
        frames_left = *(u16 *)(countdown + 4) /* PS1-layout */ - 1;
        goto count;
    case 2:
        rec->anim_id = 0;
        rec->state = rec->state + 1;
        *(s16 *)(countdown + 4) /* PS1-layout */ = 0x14;
        break;
    case 3:
        angle = rec->f56 + *(s16 *)(countdown + 0xA) /* PS1-layout */;
        *(u16 *)(countdown + 0xA) /* PS1-layout */ = (*(u16 *)(countdown + 0xA) /* PS1-layout */ + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, angle & 0xFFF, rec->f64)) & 0xFFF;
        countdown++; /* the no-op pair is what the permuter found to give the original's schedule (the load of the countdown after the store) */
        countdown--;
        frames_left = *(u16 *)(countdown + 4) /* PS1-layout */ - 1;
    count:
        *(u16 *)(countdown + 4) /* PS1-layout */ = frames_left;
        if (((u32)frames_left << 16) == 0) {
            rec->state = rec->state + 1;
        }
        break;
    case 4:
        break; /* empty, for matching only: without the case the switch compiles to another dispatch (measured: 312 bytes against 304) */
    }
}
#endif

/* Switch on state. Case 0 sets state to 1 and fAC (+0xAC) to 0, then falls into case 1. Case 1
 * (also reached from 0) returns after setting fAC to 8 and incrementing state when D_80098A58 &
 * 0x200000 is set. Case 2 sets state to 1 and fAC to 0 when the signed byte fA7 (+0xA7) is
 * negative. */
void Stg_anim_8_on_window_flag_a(StgRec *r) {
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

/* A counter record: a halfword step (f00), a 16.16 accumulator (f04) and two halfwords (f08, f0A) and a halfword (f0C). */
typedef struct {
    u16 f00;
    s32 f04;
    u16 f08;
    u16 f0A;
    u16 f0C;
} StgCnt;
PS1_LAYOUT(StgCnt, 0x10);

extern u32 St05_objcall_counter_object_handlers[];
typedef void StgFnS(StgRec *, StgRec *, StgCnt *);

extern u8 D_800C4C48[];

/* Per-frame step of a stage object with a mode handler table (St05_objcall_counter_object_handlers, indexed by the byte at +0x08), the sibling of St05_update_objcall_mode_object: copies the position (+0x14), the fixed-point
 * position (+0x1C) and the heading (+0x54) to their previous-frame copies, calls the mode's handler with the scene record (D_800C4C48) and the group at +0x348, and queues a shadow
 * (func_8002C8CC, 0x100, 0x200). Called through the object call table by Actor_step_pool_20. */
void St05_update_objcall_counter_object(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFnS, St05_objcall_counter_object_handlers[obj->f08])(obj, (StgRec *)D_800C4C48, (StgCnt *)((u8 *)obj + 0x348)); /* PS1-layout: the group at +0x348 seen as a counter record */
    func_8002C8CC((u8 *)obj, 0x100, 0x200, 0);
}

void func_8002F9C4(u8 *, u8 *);
s32 func_80048E6C(u8 *);
void func_800322A8(u8 *, s32, s32);

/* Step 0 of the St05_objcall_counter_object_handlers table (St05_update_objcall_counter_object runs it with the counter record at +0x348): marks the record live, scale 0x200
 * and colour 0x4210, f78 = 0, adds func_80048E6C's result less 0x4C0 to pos.y and sets the 16.16 f20 from it,
 * sets the counter's accumulator to 0x88000 and its step to 0, starts animation 0 and steps f08. `owner` is not read. */
void St05_init_scene_actor_vertical_motion(StgRec *obj, StgRec *owner, StgCnt *motion) {
    s32 start_y;
    s32 ground;

    obj->f00 |= 2;
    func_8002F9C4((u8 *) obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    ground = func_80048E6C((u8 *) obj); /* called before pos.y is read, as in the asm */
    /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line (lh for the asm's lhu). */
    start_y = (u16)obj->pos.y + ground - 0x4C0;
    obj->pos.y = start_y;
    obj->f20 = (u32)start_y << 0x10;
    motion->f04 = 0x88000;
    motion->f00 = 0;
    func_800322A8((u8 *) obj, 0, 0);
    obj->f08 = obj->f08 + 1;
}

/* While motion f04 > 0x8000: pos.y += f04 >> 16, f20 += f04, motion f00++ and at 0x10 motion f00 = 0, f04 -= 0x8000. Otherwise, when owner f09 == 4 and owner f10 >= 0x79: motion f08 = 0, f0A = 0xE, f0C = 0, obj f08++.
 * Counter storage wraps at 16 bits; the signed halfword comparison controls the 16-tick reset.
 * Then func_80032488 (always). */
void St05_step_scene_actor_vertical_coast(StgRec *obj, StgRec *owner, StgCnt *motion) {
    s32 vertical_speed;
    u32 counter;

    vertical_speed = motion->f04;
    if (vertical_speed > 0x8000) {
        obj->pos.y = (obj->pos.y + (vertical_speed >> 16));
        obj->f20 = obj->f20 + motion->f04;
        counter = motion->f00 + 1;
        motion->f00 = counter;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 5 differing lines, size 204 -> 192 B. */
        if ((s16)counter == 0x10) {
            motion->f00 = 0;
            motion->f04 = motion->f04 - 0x8000;
        }
    } else if ((owner->f09 == 4) && (owner->f10 >= 0x79)) {
        motion->f08 = 0;
        motion->f0A = 0xE;
        motion->f0C = 0;
        obj->f08 = obj->f08 + 1;
    }
    func_80032488(obj);
}


/* Raise the scene actor counter toward 0x600 and increase its step every fourth tick.
 * At the limit reset the ramp and mark the scene ready. At scene phase 6 tick 0xB
 * advance the actor mode. Update its animation and publish the counter in scratchpad. */
void St05_step_scene_actor_counter_rise(StgRec *obj, StgRec *scene, StgCnt *group) {
    s16 angle; /* NEEDED: signed halfword f08; widening to s32 changes 13 lines, 240 -> 236 B. */
    u32 ticks;

    if (scene->f07 == 0) {
        angle = group->f08;
        if (angle < 0x600) {
            group->f08 = angle + group->f0A;
            ticks = group->f0C;
            ticks = ticks + 1;
            group->f0C = ticks;
            if ((ticks & 3) == 0) {
                group->f0A += 0x14;
            }
        } else {
            group->f08 = 0x600;
            group->f0A = 0xE;
            group->f0C = 0;
            scene->f07 = 1;
        }
    }
    if (scene->f09 == 6 && scene->f10 >= 0xB) {
        obj->f08 = obj->f08 + 1;
    }
    Actor_anim_step_pose(obj);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x130)) = group->f08;
    Actor_pose_build_yaw((u8 *)obj);
}

/* Lower the scene actor counter toward zero and increase its step every fourth tick.
 * At scene phase 6 tick 0x33 set up vertical motion and advance the actor mode.
 * Update its animation and publish the counter in scratchpad. */
void St05_step_scene_actor_counter_fall(StgRec *obj, StgRec *scene, StgCnt *group) {
    s16 angle; /* NEEDED: signed halfword f08; widening to s32 changes 15 lines, 204 -> 208 B. */
    u32 ticks;
    angle = group->f08;
    if (angle > 0) {
        group->f08 = angle - group->f0A;
        ticks = group->f0C;
        ticks = ticks + 1;
        group->f0C = ticks;
        if ((ticks & 3) == 0) { group->f0A += 0x14; }
    } else {
        group->f08 = 0;
    }
    if (scene->f09 == 6 && scene->f10 >= 0x33) {
        group->f00 = 0;
        group->f04 = 0x10000;
        obj->f08 = obj->f08 + 1;
    }
    Actor_anim_step_pose(obj);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x130)) = group->f08;
    Actor_pose_build_yaw((u8 *)obj);
}


void func_80032488(void *rec);

/* Mode 4 of St05_objcall_counter_object_handlers, run by St05_update_objcall_counter_object with the +0x348 counter group as `motion`: moves the
 * object vertically by the counter's speed each frame and adds 0x8000 to the speed every 5 frames (the sign of the
 * speed is not traced, so the name says neither up nor down), then steps the animation.
 * The halfword at +0x16 -= the halfword at motion +6; f20 -= motion f04; motion f00++ and at 5: motion f00 = 0, f04 += 0x8000. Then func_80032488. */
void St05_step_vertical_accelerate(StgRec *obj, StgRec *owner, StgCnt *motion) {
    u32 counter;
    s32 vertical_step;

    vertical_step = *(s16 *)((u8 *)motion + 6); /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x16) = *(u16 *)((u8 *)obj + 0x16) - vertical_step; /* PS1-layout */
    obj->f20 = (s32) (obj->f20 - motion->f04);
    counter = motion->f00 + 1;
    motion->f00 = counter;
    /* NEEDED (formlint): cast `(s16)` removed (expression): 5 differing lines, size 120 -> 112 B. */
    if ((s16) counter == 5) {
        motion->f00 = 0U;
        motion->f04 = (s32) (motion->f04 + 0x8000);
    }
    func_80032488(obj);
}

extern u32 St05_objcall_mode_object_handlers[];

/* Per-frame step of a stage object that has a mode handler table (St05_objcall_mode_object_handlers, indexed by the byte at +0x08; St05_init_mode_actor_anim_9 is the first entry): remembers the
 * animation number (+0xAC into +0xAD), copies the position (+0x14), the fixed-point position (+0x1C) and the heading (+0x54) to their previous-frame
 * copies, sets the colour halfword (+0x15E) to 0x4210 and the halfword at +0x34A to a random number, and calls the mode's handler. Then the
 * animation is restarted (func_800322A8, with 0 for the sub-frame) if the handler changed the number, stepped (func_80032488) if the flag 1 of
 * the group at +0x348 is set, and otherwise restarted at the byte +0xA4; last a shadow is queued (func_8002C8CC, 0x30, 0x200). Called through the
 * object call table by Actor_step_pool_20. What the object is in the game is not known. */
void St05_update_objcall_mode_object(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    *(u16 *)&obj->sub.f2 = rand(); /* PS1-layout */
    PS1_FN(StgFn, St05_objcall_mode_object_handlers[obj->f08])(obj);
    if (obj->prev_anim_id != (u8)obj->anim_id) {
        func_800322A8((u8 *)obj, (u8)obj->anim_id, 0);
    } else if (obj->sub.flags & 1) {
        func_80032488(obj);
    } else {
        func_800322A8((u8 *)obj, obj->prev_anim_id, obj->fA4);
    }
    func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
}

/* Init: f02 = 0, f00 |= 2, func_8002F9C4, then f02 = 0xC; f15C = 0x200, f54 = f58 = 0, word at +0x64 = 0, f158 = 0x02000200, sub flags = 1, sub f4/f6 = 0; func_800322A8(rec, 9, 0); f08++. */
void St05_init_mode_actor_anim_9(StgRec *obj) {
    obj->f02 = 0;
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f02 = 0xC;
    obj->f15C = 0x200;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->scale_xy = 0x02000200;
    obj->sub.flags = 1;
    STG_SET_HALF_PAIR(obj->sub.f4, obj->sub.f6, 0, 0);
    func_800322A8((u8 *)obj, 9, 0);
    obj->f08 = obj->f08 + 1;
}

/* First call (f0B == 0): f0B = 1, sub f4 = 0, then by state: 0 -> fAC = 9, f110 = 7, f44 = 0xC0, func_8002FEA4(rec, 0xC0, 0, 0); 1 -> fAC = 0, f110 = 6, f44 = 0; 2 -> fAC = 9, f110 = 7.
 * Later calls: sub f4++, then by state: 0 -> func_8002FEA4(rec, f44, 0, 0); 1 -> f110 = 7 when sub f4 is 5 or 0xF, f110 = 6 when it is 0xA or 0x14; 2 -> f56 = (f56 + 0x100) & 0xFFF. */
void func_80110A00(StgRec *obj) {
    StgSub *sub = &obj->sub;
    s16 signed_timer;
    /* NEEDED (formlint): local `timer`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `timer`: u16 -> s32: 1 differing line. */
    u16 timer;
    s32 state;

    if (obj->f0B == 0) {
        state = obj->state;
        obj->f0B = 1U;
        obj->sub.f4 = 0;
        switch (state) {
        case 0:
            obj->anim_id = 9;
            obj->f110 = 7;
            obj->vel_x = 0xC0;
            func_8002FEA4((u8 *)obj, 0xC0, 0, 0);
            return;
        case 1:
            obj->anim_id = 0;
            obj->f110 = 6;
            obj->vel_x = 0;
            return;
        case 2:
            obj->anim_id = 9;
            obj->f110 = 7;
            return;
        }
    } else {
        timer = obj->sub.f4 + 1;
        obj->sub.f4 = timer;
        switch (obj->state) {
        case 0:
            func_8002FEA4((u8 *)obj, (s32) obj->vel_x, 0, 0);
            return;
        case 1:
            /* NEEDED (formlint): cast `(s16)` removed (expression): 25 differing lines, size 376 -> 384 B. */
            /* NEEDED (formlint): cast `(s16)` removed (expression): 17 differing lines, size 376 -> 384 B. */
            if (((s16) timer == 5) || ((s16) timer == 0xF)) {
                obj->f110 = 7;
            }
            signed_timer = sub->f4;
            if ((signed_timer == 0xA) || (signed_timer == 0x14)) {
                obj->f110 = 6;
                return;
            }
            return;
        case 2:
            obj->f56 = (u16) ((obj->f56 + 0x100) & 0xFFF);
            break;
        }
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_class40_free_0B78(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

extern u32 St05_actor_slot_handlers[];
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);

/* Saves pos2, fix2 and rot2; calls St05_actor_slot_handlers[f03](rec, f28); if f00 & 2, func_8002C8CC(rec, 0xC, 0x200, 0).
 * Entry of the kind table St05_pool_20_kind_10_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    s32 context_address;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2.x = obj->f1C;
    ((StgMove *)obj)->fix2.y = obj->f20;
    ((StgMove *)obj)->fix2.z = obj->f24;
    context_address = obj->f28;
    ((StgMove *)obj)->fix2.w = context_address;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn2, St05_actor_slot_handlers[obj->f03])(obj, PS1_P(s32, context_address));
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0xC, 0x200, 0);
    }
}

extern u8 St05_talk_npc_collision_bounds[];
/* Init of a stage object (kind not known): mask 0x02 of f00, func_8002F9C4, the scale words and colour 0x4210, f64 = 0x40,
 * f78 = St05_talk_npc_collision_bounds, the object put on the ground (func_80048E6C, f20 its 16.16 copy), f360 = 0xA, f44 = 0x80, f354.x = 0x80;
 * the sub-record at +0x348, f350/f352 and the work fields cleared. Same form as st0c Stg_talk_npc_setup and st08 Stg_talk_npc_setup.
 * Called by Stg_talk_npc_step (f08 0) and the overlay's other NPC states: the talking NPC's shared set-up (ground height, scale, colour, f78 row). */
void Stg_talk_npc_setup(StgRec *obj) {
    s32 height;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(St05_talk_npc_collision_bounds);
    height = func_80048E6C((u8 *)obj);
    obj->pos.y = height;
    obj->f20 = (u32)(s32)(s16)height << 0x10;
    obj->f360 = 0xA;
    obj->vel_x = 0x80;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = 0;
    obj->f362 = 0;
    obj->f364 = 0;
    obj->f74 = 0;
    STG_SET_HALF_BYTE_BYTE(obj->sub.flags, obj->sub.f2, obj->sub.cnt, 0, 0, 0);
    STG_SET_HALF_PAIR(obj->sub.f4, obj->sub.f6, 0, 0);
    obj->vel_y = 0;
    obj->vel_z = 0;
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f354.x, obj->f354.y, 0x80, 0);
    obj->f09 = 0;
    obj->f0C = 0;
}
