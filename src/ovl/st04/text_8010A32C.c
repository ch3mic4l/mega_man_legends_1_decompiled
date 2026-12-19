#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
void Stg_spawn_list_by_index(s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 D_800C1B10;
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St04_pool_20_handler_rows[];
extern u8 St04_pool_40_handler_rows[];
extern u8 St04_pool_60_handlers[];
extern u8 St04_effect_kind_handlers[];
extern u8 St04_pool_C0_handlers[];
extern u8 St04_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
s32 Sce_flag_test(u32 arg0);
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);
extern u32 St04_area_lock_ids;
extern StgEnt8 St04_area_lock_flag_rows[];
extern s8 D_800C1B62[];
extern s32 D_800989FC;
void St04_setup_area_locks(void);
extern s8 D_800C1B61[];
extern u32 St04_area_handler_rows[];
extern u32 St04_flag_1FF_clear_entry_handlers[];
extern u8 D_800989F8[];
typedef s32 StgFnR(StgRec *);
void Stg_area_handler_run(void);
void Stg_spawn_queue_run_slot(s8);
void Stg_setup_junk_shop_area(StgRec *arg0);
void Stg_area_spawn_list_18_once(StgRec *arg0);
void St04_spawn_actor_list_0B_ADB4_3(StgRec *arg0);
void St04_spawn_actor_list_0C_ADB4_4(StgRec *arg0);
void St04_spawn_area_list_2F(StgRec *arg0);
void St04_spawn_area_list_08(StgRec *arg0);
void St04_spawn_area_list_0D(StgRec *arg0);
void Stg_area_step_mark_done(StgRec *arg0);
void Stg_area_spawn_list_20_once(StgRec *arg0);
void St04_spawn_actor_list_0C_ADCC_4(StgRec *arg0);
void St04_spawn_area_list_09(StgRec *arg0);
void St04_spawn_actor_list_0E_ADE4_1(StgRec *arg0);
void St04_spawn_actor_list_19_ADE4_2(StgRec *arg0);
void St04_spawn_actor_list_10_ADE4_3(StgRec *arg0);
void St04_spawn_actor_list_13_ADE4_4(StgRec *arg0);
void St04_spawn_actor_list_30_ADE4_5(StgRec *arg0);
void St04_spawn_area_list_09_to_step_1(StgRec *arg0);
void St04_spawn_actor_list_0E_ADFC_1(StgRec *arg0);
void St04_spawn_actor_list_19_ADFC_2(StgRec *arg0);
void St04_spawn_actor_list_10_ADFC_3(StgRec *arg0);
void St04_spawn_actor_list_13_ADFC_4(StgRec *arg0);
void St04_spawn_actor_list_30_ADFC_5(StgRec *arg0);
void St04_spawn_actor_list_0A_AE14_0(StgRec *arg0);
void St04_spawn_actor_list_1A_AE14_2(StgRec *arg0);
void St04_spawn_actor_list_11_AE14_3(StgRec *arg0);
void St04_spawn_actor_list_14_AE14_4(StgRec *arg0);
void St04_spawn_actor_list_31_AE14_5(StgRec *arg0);
void St04_spawn_actor_list_0A_AE2C_0(StgRec *arg0);
void St04_spawn_actor_list_1A_AE2C_2(StgRec *arg0);
void St04_spawn_actor_list_11_AE2C_3(StgRec *arg0);
void St04_spawn_actor_list_14_AE2C_4(StgRec *arg0);
void St04_spawn_actor_list_31_AE2C_5(StgRec *arg0);
void St04_spawn_actor_list_15_AE44_0(StgRec *arg0);
void St04_spawn_actor_list_17_AE44_1(StgRec *arg0);
void St04_spawn_actor_list_1B_AE44_2(StgRec *arg0);
void St04_spawn_actor_list_12_AE44_3(StgRec *arg0);
void St04_spawn_actor_list_16_AE44_4(StgRec *arg0);
void St04_spawn_actor_list_32_AE44_5(StgRec *arg0);
void St04_spawn_actor_list_15_AE5C_0(StgRec *arg0);
void St04_spawn_actor_list_17_AE5C_1(StgRec *arg0);
void St04_spawn_actor_list_1B_AE5C_2(StgRec *arg0);
void St04_spawn_actor_list_12_AE5C_3(StgRec *arg0);
void St04_spawn_actor_list_16_AE5C_4(StgRec *arg0);
void St04_spawn_actor_list_32_AE5C_5(StgRec *arg0);
void Sce_flag_set(u32 n);
void St04_spawn_area_list_1D_and_run_slot_3(StgRec *arg0);
void St04_spawn_actor_list_23_AE74_1(StgRec *arg0);
void St04_spawn_area_list_26(StgRec *arg0);
void St04_spawn_area_list_29(StgRec *arg0);
void St04_spawn_area_list_2C(StgRec *arg0);
void St04_spawn_area_list_33(StgRec *arg0);
void St04_spawn_area_list_1E_and_run_slot_3(StgRec *arg0);
void St04_spawn_actor_list_24_AE8C_1(StgRec *arg0);
void St04_spawn_area_list_27(StgRec *arg0);
void St04_spawn_area_list_2A(StgRec *arg0);
void St04_spawn_area_list_2D(StgRec *arg0);
void St04_spawn_area_list_34(StgRec *arg0);
void St04_spawn_area_list_1F_and_run_slot_3(StgRec *arg0);
void St04_spawn_area_list_25(StgRec *arg0);
void St04_spawn_area_list_28(StgRec *arg0);
void St04_spawn_area_list_2B(StgRec *arg0);
void St04_spawn_area_list_2E(StgRec *arg0);
void St04_spawn_area_list_35(StgRec *arg0);
void St04_spawn_area_list_38(StgRec *arg0);
void St04_spawn_area_list_39(StgRec *arg0);
s32 St04_flag_1FF_set_with_flags_7E2_7E7(StgRec *h);
s32 Stg_flag_1FF_set(StgRec *h);
extern u32 St04_player_message_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 St04_spawned_slot_mask;
extern u32 St04_spawned_slot_actors[];
extern u32 St04_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *h);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St04_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St04_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St04_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St04_near_mode1_delays[][16];
extern u8 St04_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St04_near_mode1_turn_delays[];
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
extern u32 St04_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St04_near_mode2_delays[][16];
extern u8 St04_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St04_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St04_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St04_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St04_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St04_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St04_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St04_near_walk_speeds[];
extern u32 St04_scene_mark_walker_handlers[];
void St04_dispatch_scene_mark_walker(ObjHdr *h);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *rec);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St04_scene_mark_walker_mode_handlers[];
void St04_step_scene_mark_walker(StgRec *arg0);
void St04_defer_record_3C0_free_4E08(StgRec *arg0);
extern u32 St04_watcher_handlers[];
void St04_dispatch_watcher(ObjHdr *h);
void St04_defer_record_3C0_free_5794(StgRec *arg0);
extern u32 St04_actor_action_substate_handlers[];
s32 St04_start_face_player_message_when_bound(StgRec *arg0);
void St04_step_actor_action_dispatch_reset(StgRec *arg0);
void St04_defer_record_3C0_free_6BCC(StgRec *arg0);
void St04_step_countdown_flag(StgRec *arg0);
void St04_step_anim_chain_10_11_17(StgRec *arg0);
extern u32 St04_waypoint_actor_handlers[];
void Stg_waypoint_actor_run(ObjHdr *obj);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u32 St04_route_phase_mode_handlers[];
void Stg_run_route_phase(StgRec *arg0);
void St04_defer_record_10C_free_7F60(StgRec *arg0);
extern u32 St04_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St04_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
extern u32 St04_award_a_subtype_handlers[];
void Stg_award_a_update(StgRec *arg0);
void Pool_defer_classE0_free(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 St04_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
extern u32 St04_award_b_handlers[];
void Stg_award_b_update(ObjHdr *h);
void Stg_award_b_end(StgRec *arg0);
extern u32 St04_held_player_message_music_handlers[];
void St04_dispatch_held_player_message_music(ObjHdr *arg0);
void Stg_set_mode_1(StgRec *arg0);
extern u8 D_800987B5;
extern u8 St04_request_selections[];
void St04_read_request_selection(StgRec *arg0);
extern u32 St04_child_scene_message_handlers[];
void St04_dispatch_child_scene_messages(ObjHdr *arg0);
u8 *Scene_spawn_record(u8 *arg0);
extern u8 St04_scene_child_spawn_record[0x14]; /* a 0x14-byte spawn record */
void St04_spawn_scene_child_actor(StgRec *arg0);
s32 St04_actor_in_scene_bounds(StgRec *arg0);
void St04_wait_child_in_scene_bounds(StgRec *arg0);
void Scene_add_fade_step(s32);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);

/* Sub-state machine (f09) of the record: waits for the message/pause bits of D_80098A58, hands the player to
 * kind 3, sets the player's f448 timer, requests the messages 0xD2 and 0xD3 of slot 0, and at the end restores
 * the player (Actor_work_clear) and flags it (f00 bit 1) once the stage is idle (Camera_is_blending); every step
 * advances f09 when done. */
void St04_step_held_player_messages_D2_D3(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->f09) {
    case 0:
        if ((D_80098A58 & 0x0F800000) == 0) {
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 2:
        pl->f448 = 0x30;
        obj->f09 = obj->f09 + 1;
        break;
    case 3:
        pl->f448 = 0x35;
        Moji_start_stage_message(0, 0xD2);
        obj->f09 = obj->f09 + 1;
        break;
    case 4:
        if (pl->fA7 < 0 && (D_80098A58 & 0x08000000) == 0) {
            Moji_start_stage_message(0, 0xD3);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 5:
        if ((D_80098A58 & 0x08000000) == 0) {
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 6:
        if (Camera_is_blending() == 0) {
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            Scene_add_fade_step(0x1A);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 7:
    case 8:
        break;
    }
}

extern s16 St04_scene_bounds_max_x;
extern s16 St04_scene_bounds_max_y;
extern s16 St04_scene_bounds_max_z;
extern s16 St04_scene_bounds_min_x;
extern s16 St04_scene_bounds_min_y;
extern s16 St04_scene_bounds_min_z;

/* Return whether the actor lies inside the scene bounds. St04_scene_bounds_max_x,
 * St04_scene_bounds_max_y and St04_scene_bounds_max_z are the inclusive maxima, and
 * St04_scene_bounds_min_x, St04_scene_bounds_min_y and St04_scene_bounds_min_z are the minima. */
s32 St04_actor_in_scene_bounds(StgRec *actor) {
    /* NEEDED (formlint): local `x`: s16 -> s32: 4 differing lines. */
    s16 x = actor->pos.x; /* s16: an s32 local sign-extends the halfword (4 lines) */

    if (St04_scene_bounds_max_x >= x && x >= St04_scene_bounds_min_x &&
        /* pos.y read twice: a local read up front hoists its load before the first test (lhu + sll/sra, 12 lines) */
        /* NEEDED (formlint): reread `actor->pos.y` x2 cached in a new local of the field's own type: 12 differing
         * lines. */
        St04_scene_bounds_max_y >= actor->pos.y && actor->pos.y >= St04_scene_bounds_min_y &&
        /* pos.z read twice: the same hoist (8 lines, 160 -> 156 B) */
        /* NEEDED (formlint): reread `actor->pos.z` x2 cached in a new local of the field's own type: 8 differing
         * lines, size 160 -> 156 B. */
        St04_scene_bounds_max_z >= actor->pos.z && actor->pos.z >= St04_scene_bounds_min_z) {
        return 1;
    }
    return 0;
}
