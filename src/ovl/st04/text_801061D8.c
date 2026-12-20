#include "common.h"
#include "bearing.h"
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
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
#include "mojislot.h"
#include "camerawork.h"
void Stg_spawn_list_by_index(s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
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
void Actor_anim_step_pose(void *rec);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St04_scene_mark_walker_mode_handlers[];
void St04_step_scene_mark_walker(StgRec *arg0);
void St04_defer_record_3C0_free_4E08(StgRec *arg0);
extern u32 St04_watcher_handlers[];
void St04_dispatch_watcher(ObjHdr *h);
void St04_defer_record_3C0_free_5794(StgRec *arg0);
void St04_init_north_gate_camera_actor(StgRec *arg0);
s32 Sound_queue_command_at(s32 arg0, StgPos *arg1);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern s8 D_800A395C;
extern u8 Camera_eye_object[]; /* an object record (PS1-layout) */
/* A view of the camera object Camera_eye_object (m7-subrec23): the eye words at 0x10..0x18.
 * Readers (lw): main Camera_build_eye (Camera_motion_pos_x..48) and Camera_step_scene_script (its OW(0x10..0x18)).
 * The words at 0x40..0x48 stay padding (m7-subrec23fix1): only Camera_step_scene_script reads them as words;
 * Camera_build_eye reads halfwords at 0x42/0x46 and its target words at 0x70..0x78, so no second same-width reader. */
typedef struct {
    u8 pad00[0x10];
    s32 eye[3];   /* 0x10 */
    u8 pad1C[0x30];
} St04CamObj;
PS1_LAYOUT(St04CamObj, 0x4C);

/* Runs an unidentified actor's scripted player/camera sequence, gated by flags
 * and byte timers, then restores control and releases the actor.
 * Cancel input from step 21 onward skips to the release state. */
/* Set the camera and turn the player for the Apple Market north-gate scene.
 * Follow the dialogue and actor exit, or jump to release on cancel.
 * Restore the player and retire the scene actor. */
void Stg_step_north_gate_camera(StgRec *actor) {
    St04CamObj *camera = (St04CamObj *)Camera_eye_object;
    PL_WORK *player = (PL_WORK *)Player_work;
    SVECTOR *target_pos;
    s32 heading_delta;
    /* Shared unused slot: the sibling Stg_tile_cube_flatten (in this file; frame 0x30, registers saved at sp+0x28/0x2C, unused sp+0x10..0x27)
     * covers this function's unused sp+0x10..0x1F at the same offsets; this function saves registers at sp+0x20..0x2F. */
    s32 shared_frame[4];

    if (actor->f08 >= 0x15U && Scene_check_skip_request() != 0) {
        Sce_flag_set(0x618U);
        Sce_flag_set(0x20U);
        Moji_stop_slot(0);
        actor->f08 = 0x1D;
    }
    switch (actor->f08) {
    case 0:
        St04_init_north_gate_camera_actor(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x60FU) != 0) {
            target_pos = &((StgProbeRec *)actor)->probe;
            target_pos->vx = -0xCB8;
            target_pos->vy = -1;
            target_pos->vz = 0x111D;
            actor->f08 = 0x14;
        }
        break;
    case 20:
        Camera_init_scene_motion(0, 0, 0);
        camera->eye[0] = 0xF2180000;
        camera->eye[1] = 0xFF380000;
        camera->eye[2] = 0x0BDB0000;
        *(s32 *)((u8 *)camera + 0x44) = 0x01800000; /* PS1-layout */
        *(s32 *)((u8 *)camera + 0x40) = 0; /* PS1-layout */
        *(s32 *)((u8 *)camera + 0x48) = 0x02000000; /* PS1-layout */
        heading_delta = Bearing_step_yaw((SVECTOR *)&player->pos, (SVECTOR *)&actor->pos, player->rot.y, 0x800);
        player->f448 = 0x30;
        player->savedRot.y = (player->savedRot.y + heading_delta) & 0xFFF;
        actor->f08 = actor->f08 + 1;
        break;
    case 21:
        if (Camera_is_blending() == 0) {
            Player_post_request((s32)PS1_A(&actor->pos), 2, 0, 0x48);
            Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
            actor->f09 = 1;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 22:
        if (D_800987B0[0] == 0) {
            Sce_flag_set(0x611U);
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 23:
        if (Sce_flag_test(0x615U) != 0) {
            Player_post_request((s32)PS1_A(&actor->pos), 2, 0, 0x4D);
            Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
            actor->f09 = 1;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 24:
        if (D_800987B0[0] == 0) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 25:
        heading_delta = Bearing_step_yaw((SVECTOR *)&actor->pos, &((StgProbeRec *)actor)->probe, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + heading_delta) & 0xFFF;
        /* NEEDED (formlint): removing (s16) changes 36 lines, 912 -> 908 B. */
        if ((s16)heading_delta == 0) {
            actor->vel_x = 0x140;
            actor->state = 0x14;
            actor->f08 = actor->f08 + 1;
            Sce_flag_set(0x20U);
        }
        break;
    case 26:
        actor->state = actor->state - 1;
        if (actor->state == 0) {
            Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
            actor->f09 = 0;
            actor->state = 0x3C;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 27:
        actor->state = actor->state - 1;
        if (actor->state == 0) {
            actor->state = 0x1E;
            actor->f00 &= 0xFD;
            actor->f08++;
            break;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        {
            u32 status = actor->fA4;

            if (status == 3 || status == 0xA) {
                Sound_queue_command_at(0x10C, &actor->pos);
            }
        }
        break;
    case 28:
        actor->state = actor->state - 1;
        if (actor->state == 0) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 29:
        if (Camera_is_blending() == 0) {
            D_800A395C = 1;
            Camera_reset_to_player();
            Actor_work_clear((u8 *)player);
            player->f00 |= 2;
            Pool_defer_class20_free((u8 *)actor);
        }
        break;
    }
}


void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);

/* Case 0 of Stg_step_north_gate_camera: sets up the actor: turn step f64 = 0x80, mask 0x02 of f00, the model (Table_lookup_entry_stage with
 * &f03), scale and colour 0x4210, stands it on the floor (Record_height_probe into pos.y and the fixed-point f20), then animation 0
 * and f09 = 0. Same family as st03 St03_init_forest_dialog_partner and St04_init_north_gate_tutorial_actor (relocation-masked match); St04_init_talk_npc is this set-up plus an f10 table. */
void St04_init_north_gate_camera_actor(StgRec *obj) {
    s32 floor_height;

    obj->f64 = 0x80;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    floor_height = Record_height_probe((u8 *)obj);
    obj->pos.y = floor_height;
    obj->f20 = (u32)floor_height << 0x10;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f09 = 0;
}

extern u32 St04_kind_13_handlers[];
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);
s32 Nearobj_append_single(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

/* The tail of the record from +0x348 as St04_step_quarter_turn_hit_check sees it (PS1-layout): the StgSub group, then two halfwords at +0x3C and +0x3E (StgRec's padding at 0x384 and 0x386).
 * m7-subrec23: reached as (StgSub64 *)&rec->sub (as St04_step_face_player_message does) by St04_step_kind_13 (f3E, lhu), Stg_step_waypoint_box_tour
 * (f3C, lhu; f8) and St04_step_quarter_turn_hit_check (f3E; f8). */
typedef struct {
    StgSub sub;     /* 0x00 */
    u16 f8;         /* 0x08 (StgRec f350); its one read, St04_step_kind_13's, is lhu (the other users only clear it) */
    u8 padA[0x32];
    u16 f3C;        /* 0x3C (record 0x384) */
    u16 f3E;        /* 0x3E (record 0x386) */
} StgSub64;
PS1_LAYOUT(StgSub64, 0x40);

/* Record prefix for the actor initialized by St04_init_kind_13. Its +0x384
 * and +0x386 slots are addressed as halfwords in st04. m7-subrec23: f384 (lhu) is read through this view by Stg_step_waypoint_box_tour (state 0),
 * Stg_step_face_tour_waypoint and Stg_pick_weighted_branch (and as StgSub64 f3C by Stg_step_waypoint_box_tour's step). */
typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    u16 f36C;
    u8 f36E;
    u8 f36F;
    u32 f370;
    u16 f374;
    u16 f376;
    u16 f378;
    u16 f37A;
    s16 f37C;
    s16 f37E;
    s16 f380;
    s16 f382;
    u16 f384;
    u16 f386;
} St04Kind13Rec;
PS1_LAYOUT(St04Kind13Rec, 0x388);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St04Kind13Rec, f384) == 0x384, st04_actor_off_f384);
STATIC_ASSERT(STG_OFF(St04Kind13Rec, f386) == 0x386, st04_actor_off_f386);
#endif

/* Per-frame step of the kind 0x13 stage object (class entry St04_pool_20_kind_13_subhandlers[2]; the mode handlers are the table St04_kind_13_handlers, indexed by f08,
 * from St04_init_kind_13): copies fAC to fAD (the previous animation number), saves
 * the position, fixed-point position and rotation (pos2, fix2, rot2), sets the colour halfword f15E to 0x4210 and stores a random halfword (rand) at +0x34A. After the mode handler
 * it restarts the animation when fAC changed (Actor_anim_select_no_yaw_pose; the plain tick Actor_anim_step_pose otherwise), copies the halfword at +0x3E of the group at +0x348 (record +0x386) to the scratchpad
 * halfword 0x132 and runs Actor_pose_build_yaw. With bit 3 of the group's flags it copies the vector at +0x180 into the group (+0xC) and queues the effect Nearobj_append_single (0x20, flags
 * 0x8000, the group's halfword at +8 or 0x4880000). Finally it draws the object (Shadow_queue_actor), queues the hit test Hit_queue_test (kind 1, no id) and clears the group's word at +0x14. */
void St04_step_kind_13(ObjHdr *obj) {
    StgRec *rec = (StgRec *)obj;
    StgMove *mv = (StgMove *)obj;
    StgSub64 *grp = (StgSub64 *)&rec->sub;

    rec->prev_anim_id = rec->anim_id;
    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St04_kind_13_handlers[rec->f08])(rec);
    if ((u8)rec->prev_anim_id != (u8)rec->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    } else {
        Actor_anim_step_pose(rec);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = grp->f3E;
    Actor_pose_build_yaw((u8 *)rec);
    if (grp->sub.flags & 8) {
        *(SVECTOR *)((u8 *)grp + 0xC) = rec->f180[0]; /* PS1-layout */
        /* PS1-layout: grp + 0xC (record +0x354) and grp + 0x14 (+0x35C) are views into the tail group */
        Nearobj_append_single((u8 *)grp + 0xC, 0x20, 0, 0x8000, rec->f01, (u8 *)grp + 0x14, grp->f8 | 0x4880000, 0x800000, 0x80);
    }
    Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    Hit_queue_test((u8 *)rec, 1, -1, 0);
    *(u32 *)((u8 *)grp + 0x14) = 0; /* PS1-layout: NEEDED, through the tail base (a typed store off the record base changes the base register) */
}

void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St04_kind_13_collision_bounds[];
extern u8 St04_kind_13_reach_box[];


/* Initializes the kind 0x13 actor and selects its starting animation.
 * Init: f54 = f58 = 0, word at +0x64 cleared, f00 |= 2, f56 = (f0C << 9) & 0xE00, Table_lookup_entry_stage, words at +0x158/+0x15C set, sub flags = 0x1E, words at +0x34C, +0x350 and +0x35C cleared,
 * Chase_init(rec + 0x36C, 0, -0x60), halfwords at +0x384/+0x386 cleared. The descriptor D_80098844[f02] gives its byte 8 to f6E, fB0 and fB2; f78 = St04_kind_13_collision_bounds, f10 = St04_kind_13_reach_box.
 * Switch on f03: 0 -> f08 = 1, f09 = 2, animation 1; 1 -> f08 = 5, f09 = 0, animation 0; 2 -> f08 = 4, f09 = 3, animation 0. Every case sets f15E = 0x4210; cases 0 to 2 also clear the state halfword (state and f0B). */
void St04_init_kind_13(StgRec *obj) {
    s32 descriptor_byte;

    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    obj->f56 = (u32)obj->f0C << 9 & 0xE00;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03); /* PS1-layout */
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->sub.flags = 0x1E;
    STG_SET_HALF_PAIR(obj->sub.f4, obj->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
    Chase_init((u8 *)obj + 0x36C, 0, -0x60); /* PS1-layout */
    ((St04Kind13Rec *)obj)->f384 = 0;
    ((St04Kind13Rec *)obj)->f386 = 0;
    descriptor_byte = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8]; /* PS1-layout: descriptor byte +8 */
    obj->f78 = PS1_A(St04_kind_13_collision_bounds);
    obj->f10 = PS1_A(St04_kind_13_reach_box);
    obj->f6E = descriptor_byte;
    obj->fB0 = descriptor_byte;
    obj->fB2 = descriptor_byte;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 2;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        obj->f15E = 0x4210;
        break;
    case 1:
        obj->f08 = 5;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        obj->f15E = 0x4210;
        break;
    case 2:
        obj->f08 = 4;
        obj->f09 = 3;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        obj->f15E = 0x4210;
        break;
    default:
        obj->f15E = 0x4210;
        break;
    }
}

extern u32 St04_actor_action_substate_handlers[];
s32 St04_start_face_player_message_when_bound(StgRec *arg0);
/* Updates the current action and cooldown. When the sub-record
 * signals a change, remaps the action and resets its step counters. */
void St04_step_actor_action_dispatch(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 16 differing lines, size 268 -> 264 B. */
    s16 countdown; /* codegen: an s32 countdown gives 16 differing lines, 268 -> 264 B */
    s32 action;

    if (sub->flags & 0x10) {
        St04_start_face_player_message_when_bound(obj);
    }
    /* NEEDED (formlint): reread `obj->f09` x2 cached in a new local of the field's own type: 24 differing lines. */
    PS1_FN(StgFn, St04_actor_action_substate_handlers[obj->f09])(obj);
    countdown = obj->f352;
    if (countdown != 0) {
        obj->f352 = countdown - 1;
    }
    if (sub->flags & 1) {
        action = obj->f09;
        /* the halfword store is written in each arm, as the original has it (a single store after the switch compiles differently) */
        switch (action) {
        case 1:
            obj->f09 = 4;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            break;
        case 2:
        case 4:
            obj->f09 = 2;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            break;
        case 0:
            obj->f09 = 0;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            break;
        default:
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            break;
        }
        sub->flags = sub->flags & 0xFFFE;
    }
}

s32 Stg_pick_weighted_branch(StgRec *);

/* Updates the sentinel gate action. The sub-record signal can move it
 * to the waypoint or choose a weighted branch before resetting its step. */
void St04_step_sentinel_gate_dispatch(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 22 differing lines, size 260 -> 256 B. */
    s16 countdown; /* codegen: an s32 countdown gives 22 differing lines, 260 -> 256 B */
    s32 action;

    if (sub->flags & 0x10) {
        St04_start_face_player_message_when_bound(obj);
    }
    /* codegen: f09 is read again for the switch below; one local for both reads gives 34 differing lines, 260 -> 264 B */
    /* NEEDED (formlint): reread `obj->f09` x2 cached in a new local of the field's own type: 34 differing lines,
     * size 260 -> 264 B. */
    PS1_FN(StgFn, St04_actor_action_substate_handlers[obj->f09])(obj);
    countdown = obj->f352;
    if (countdown != 0) {
        obj->f352 = countdown - 1;
    }
    if (sub->flags & 1) {
        action = obj->f09;
        switch (action) {
        case 5:
            obj->f09 = 3;
            break;
        case 3:
        case 4:
            Stg_pick_weighted_branch(obj);
            break;
        case 1:
            obj->f09 = 4;
            break;
        case 0:
            obj->f09 = 0;
            break;
        default:
            break;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        sub->flags = sub->flags & 0xFFFE;
    }
}

/* Per frame: St04_start_face_player_message_when_bound if sub flags & 0x10; call St04_actor_action_substate_handlers[f09]; count f352 down when non-zero. When sub flags & 1: f09 = 0, the state halfword and mask 0x01 of the sub flags are cleared. */
void St04_step_actor_action_dispatch_reset(StgRec *obj) {
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 9 differing lines, size 164 -> 160 B. */
    s16 countdown; /* codegen: an s32 countdown gives 9 differing lines, 164 -> 160 B */

    if (obj->sub.flags & 0x10) {
        St04_start_face_player_message_when_bound(obj);
    }
    PS1_FN(StgFn, St04_actor_action_substate_handlers[obj->f09])(obj);
    countdown = *(s16 *)&obj->f352;
    if (countdown != 0) {
        *(s16 *)&obj->f352 = countdown - 1;
    }
    if (obj->sub.flags & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->sub.flags = obj->sub.flags & 0xFFFE;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St04_defer_record_3C0_free_6BCC(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* State 0: state = 1, fAC = 0, sub f4 = 0x1E, f350 = 0, then falls through into state 1 in the same call. State 1: count sub f4 down; sub flags |= 1 when it goes below 0. */
void St04_step_countdown_flag(StgRec *obj) {
    StgSub *sub;

    sub = &obj->sub;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0;
        obj->sub.f4 = 0x1E;
        obj->f350 = 0;
        /* fallthrough */
    case 1:
        sub->f4 -= 1;
        if (sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

extern u16 St04_tour_waypoint_x[];
extern u16 St04_tour_waypoint_z[];
extern u16 St04_tour_waypoint_widths[];
extern u16 St04_tour_waypoint_depths[];

/* Walks toward the centers of four waypoint boxes. Turns back on collision or a height
 * discontinuity and signals the dispatcher when a waypoint box is reached. */
void Stg_step_waypoint_box_tour(StgRec *actor) {
    StgSub64 *tour = (StgSub64 *)&actor->sub;
    u16 *waypoint_index;
    s32 collision;
    s32 ground_height;
    s32 delta_y;
    s32 pos_y;
    s32 offset_x;
    s32 offset_z;

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->anim_id = 1;
        actor->vel_x = 0x31;
        waypoint_index = &((St04Kind13Rec *)actor)->f384;
        actor->f37C = St04_tour_waypoint_x[*waypoint_index * 4] + ((s16)St04_tour_waypoint_widths[*waypoint_index * 4] >> 1);
        actor->f37E = 0;
        actor->f380 = St04_tour_waypoint_z[*waypoint_index * 4] + ((s16)St04_tour_waypoint_depths[*waypoint_index * 4] >> 1);
        tour->f8 = 0;
    case 1:
        actor->f56 = (actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)((u8 *)tour + 0x34), actor->f56, 8)) & 0xFFF; /* PS1-layout */
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        collision = Contact_move_actor((u8 *)actor);
        ground_height = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_height;
        actor->f20 = (u32)ground_height << 16;
        pos_y = actor->pos.y;
        delta_y = pos_y - ((StgMove *)actor)->pos2.y;
        if ((delta_y < 0 ? -(pos_y - ((StgMove *)actor)->pos2.y) : delta_y) >= 0x21) {
            actor->f56 = (actor->f56 + 0x800) & 0xFFF;
            actor->pos.y = ((StgMove *)actor)->pos2.y;
            actor->f20 = ((StgMove *)actor)->fix2.y;
            return;
        }
        if (collision & 0xF00) {
            actor->f56 = (actor->f56 + 0x800) & 0xFFF;
        }
        waypoint_index = &tour->f3C;
        offset_x = actor->pos.x - (s16)St04_tour_waypoint_x[*waypoint_index * 4];
        offset_z = actor->pos.z - (s16)St04_tour_waypoint_z[*waypoint_index * 4];
        if ((u32)offset_x < (u32)(s16)St04_tour_waypoint_widths[*waypoint_index * 4] && (u32)offset_z < (u32)(s16)St04_tour_waypoint_depths[*waypoint_index * 4]) {
            (*waypoint_index)++;
            if (*waypoint_index >= 4) {
                *waypoint_index = 0;
            }
            tour->sub.flags |= 1;
        }
        break;
    }
}

/* State chain 0 -> 1 -> 2 -> 3. State 0: fAC = 0x10, sub f4 = 0x14. Next: fAC = 0x11, sub f4 = (sub f2 & 3) * 0x17. Next: fAC = 0x17, sub f4 = 0x14. Last: sub flags |= 1.
 * State 0 (which also sets f350 = 0) and each state that expires fall through into the next state's countdown in the same call. */
void St04_step_anim_chain_10_11_17(StgRec *obj) {
    StgSub *subrec;

    subrec = &obj->sub;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0x10;
        subrec->f4 = 0x14;
        obj->f350 = 0;
        /* fallthrough */
    case 1:
        subrec->f4 = subrec->f4 - 1;
        if (subrec->f4 < 0) {
            obj->state = 2;
            obj->anim_id = 0x11;
            subrec->f4 = (STG_GET_BYTE_PAIR_HALF(subrec->f2, subrec->cnt) & 3) * 0x17;
    case 2:
            subrec->f4 = subrec->f4 - 1;
            if (subrec->f4 < 0) {
                obj->state = 3;
                obj->anim_id = 0x17;
                subrec->f4 = 0x14;
    case 3:
                subrec->f4 = subrec->f4 - 1;
                if (subrec->f4 < 0) {
                    subrec->flags = subrec->flags | 1;
                }
            }
        }
        break;
    }
}


/* St04_actor_action_substate_handlers handler: wait, turn a quarter turn, then move and check hits.
 * Store the hit class in the tail, count down and undo the turn.
 * Uses the StgSub64 tail fields and sets completion mask 0x0001 when finished. */
void St04_step_quarter_turn_hit_check(StgRec *obj) {
    StgSub64 *extended_sub;
    s32 hit;

    extended_sub = (StgSub64 *)&obj->sub;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->f56 = ((obj->f56 + 0x10) & 0xF00);
        if (extended_sub->sub.flags & 0x40) {
            obj->anim_id = 0x12;
        } else {
            obj->anim_id = 0x13;
        }
        extended_sub->sub.f4 = 0x27;
        extended_sub->f8 = 0;
        /* fallthrough */
    case 1:
        extended_sub->sub.f4 = (extended_sub->sub.f4 - 1);
        if (extended_sub->sub.f4 < 0) {
            if (extended_sub->sub.flags & 0x40) {
                obj->f56 = ((obj->f56 + 0x400) & 0xFFF);
                extended_sub->f3E = 0xE53;
            } else {
                obj->f56 = ((obj->f56 - 0x400) & 0xFFF);
                extended_sub->f3E = 0x1AD;
            }
            obj->state = 2;
            obj->anim_id = 0x14;
            obj->vel_x = 0x26;
            extended_sub->sub.f6 = (((STG_GET_BYTE_PAIR_HALF(extended_sub->sub.f2, extended_sub->sub.cnt) & 3) + 1) << 5); /* one lhu over f2 and cnt */
            extended_sub->sub.f4 = extended_sub->sub.f6;
        } else {
            if (extended_sub->sub.flags & 0x40) {
                extended_sub->f3E = (extended_sub->f3E - 0xB);
            } else {
                extended_sub->f3E = (extended_sub->f3E + 0xB);
            }
            break;
        }
    case 2:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        extended_sub->sub.f4 = (extended_sub->sub.f4 - 1);
        if (extended_sub->sub.f4 < 0) {
            obj->state = 3;
            if (extended_sub->sub.flags & 0x40) {
                obj->anim_id = 0x13;
            } else {
                obj->anim_id = 0x12;
            }
            extended_sub->f3C = 0;
            extended_sub->sub.f4 = 0x27;
        }
        if (hit & 0xF00) {
            obj->state = 3;
            if (extended_sub->sub.flags & 0x40) {
                obj->anim_id = 0x13;
                extended_sub->f3C = 1;
            } else {
                obj->anim_id = 0x12;
                extended_sub->f3C = 2;
            }
            extended_sub->sub.f4 = 0x27;
        }
        break;
    case 3:
        /* NEEDED (formlint): reread `obj->sub.f4` x2 cached in a new local of the field's own type: 11 differing
         * lines, size 724 -> 720 B. */
        obj->sub.f4 = (obj->sub.f4 - 1);
        if (obj->sub.f4 < 0) {
            obj->anim_id = 0;
            /* NEEDED (formlint): reread `obj->sub.flags` x2 cached in a new local of the field's own type: 17
             * differing lines, size 724 -> 700 B. */
            if (obj->sub.flags & 0x40) {
                obj->f56 = ((obj->f56 - 0x400) & 0xFFF);
            } else {
                obj->f56 = ((obj->f56 + 0x400) & 0xFFF);
            }
            extended_sub->f3E = 0;
            extended_sub->sub.flags = (extended_sub->sub.flags | 1);
        } else {
            if (obj->sub.flags & 0x40) {
                extended_sub->f3E = (extended_sub->f3E + 0xB);
            } else {
                extended_sub->f3E = (extended_sub->f3E - 0xB);
            }
        }
        break;
    }
}

extern u8 St04_saved_camera_f02;
extern u8 St04_saved_camera_f03;

/* Faces the player and holds the camera on the scene for a message. State 0 starts the turn, keeps the camera's f02 and f03 bytes in
 * St04_saved_camera_f02 / St04_saved_camera_f03, sets f02 = 0x10 (a countdown), f03 = 0xF0, the camera target to the object's f180 point, f30 = 0x100,
 * f34 = the bearing from the player to the object plus a half turn, f38 = cameraDistance, and clears the player's flag bit 0x02.
 * State 1 turns by f64 a frame until the countdown reaches 1, then sets animation 8 and calls Moji_start_stage_message(0, f0D); state 2 waits
 * for bit 0x08000000 of D_80098A58 to clear; state 3 counts f02 back up to 0x10, then restores the camera bytes, sets
 * f30 = followDistance, clears the player's f184 and bit 0x80 of fBD, sets the flag bit 0x02 again and sets bits 0x11 of the tail's flags. */
void St04_step_face_player_message(StgRec *obj) {
    StgSub64 *tail = (StgSub64 *)&obj->sub;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 turn;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
        if (turn < 0) {
            turn = -Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
        } else {
            turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
        }
        obj->f64 = (u32)turn >> 3;
        tail->f3E = 0;
        St04_saved_camera_f02 = Camera_work.blendWeight;
        Camera_work.blendWeight = 0x10;
        player->f00 &= 0xFD;
        St04_saved_camera_f03 = Camera_work.f03;
        Camera_work.f03 = 0xF0;
        Camera_work.blendPosition.w[0] = obj->f180[0].vx;
        Camera_work.blendPosition.w[1] = obj->f180[0].vy;
        Camera_work.blendPosition.w[2] = obj->f180[0].vz;
        Camera_work.blendDistance = 0x100;
        Camera_work.blendYaw = Bearing_between_svec((SVECTOR *)&player->pos, (SVECTOR *)&obj->pos) + 0x800;
        Camera_work.blendPitch = Camera_work.pitch;
        break;
    case 1:
        if (Camera_work.blendWeight != 0) {
            Camera_work.blendWeight = Camera_work.blendWeight - 1;
        }
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (Camera_work.blendWeight == 1) {
                obj->state = 2;
                obj->anim_id = 8;
                Moji_start_stage_message(0, obj->f0D);
                tail->sub.f4 = 0x78;
            }
        }
        break;
    case 2:
        tail->sub.f4 = tail->sub.f4 - 1;
        if (tail->sub.f4 < 0) { /* read again: a cached value changes 3 lines */
            obj->prev_anim_id = 0xFF;
            tail->sub.f4 = 0x78;
        }
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = 3;
        }
        break;
    case 3:
        if (Camera_work.blendWeight >= 0x10) {
            player->f184 = 0;
            Camera_work.blendWeight = St04_saved_camera_f02;
            Camera_work.f03 = St04_saved_camera_f03;
            Camera_work.blendDistance = Camera_work.followDistance;
            player->fBD &= 0x7F;
            player->f00 |= 2;
            tail->sub.flags |= 0x11;
        } else {
            Camera_work.blendWeight = Camera_work.blendWeight + 1;
        }
        break;
    }
}


/* Faces the selected waypoint over eight ticks and sets the completion bit. The alternate
 * path turns toward a point just ahead of the actor. */
void Stg_step_face_tour_waypoint(StgRec *obj) {
    StgTail348 *tail = (StgTail348 *)&obj->sub;
    SVECTOR *pos;
    SVECTOR *target;
    s32 remaining_turn;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        if (obj->f03 == 0) {
            /* NEEDED (formlint): cast `(s16)` removed (expression): 14 differing lines, size 420 -> 416 B. */
            obj->f37C = St04_tour_waypoint_x[((St04Kind13Rec *)obj)->f384 * 4] + ((s16)St04_tour_waypoint_widths[((St04Kind13Rec *)obj)->f384 * 4] >> 1);
            obj->f37E = 0; /* store position kept for the match (between the two table reads) */
            /* NEEDED (formlint): cast `(s16)` removed (expression): 5 differing lines, size 420 -> 416 B. */
            obj->f380 = St04_tour_waypoint_z[((St04Kind13Rec *)obj)->f384 * 4] + ((s16)St04_tour_waypoint_depths[((St04Kind13Rec *)obj)->f384 * 4] >> 1);
        } else {
            obj->f37E = 0;
            obj->f37C = obj->pos.x;
            obj->f380 = obj->pos.z - 0x100;
        }
        pos = (SVECTOR *)&obj->pos;
        target = (SVECTOR *)((u8 *)tail + 0x34); /* PS1-layout */
        /* |remaining_turn|: the call is repeated in each arm, as in the original (a shared call folds differently) */
        if (Bearing_step_yaw(pos, target, obj->f56, 0x800) < 0) {
            remaining_turn = -Bearing_step_yaw(pos, target, obj->f56, 0x800);
        } else {
            remaining_turn = Bearing_step_yaw(pos, target, obj->f56, 0x800);
        }
        obj->f64 = (u32)remaining_turn >> 3;
        tail->timer = 8;
        tail->f8 = 0;
    case 1:
        tail->timer--;
        if (tail->timer <= 0) {
            tail->flags |= 1;
        }
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)((u8 *)tail + 0x34), obj->f56, obj->f64)) & 0xFFF; /* PS1-layout */
        break;
    }
}

extern u8 St04_tour_branch_weights[][3];

/* Sums the three byte weights of row +0x384 of St04_tour_branch_weights until the sum passes
 * the low nibble of +0x34A: weight 0 sets f09 = 3, weight 1 or 2 sets f09 = 5 and
 * sets / clears sub flags mask 0x40, none leaves the record as it is. Returns 1.
 * St04_step_sentinel_gate_dispatch calls it when f09 is 3 or 4; the branch meanings are unknown. */
s32 Stg_pick_weighted_branch(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s16 sum = 0;
    s16 i; /* asm: `sll v0,a1,16; sra v0,v0,16` narrows the counter (a1/v0) that an addiu steps */
    u32 idx = ((St04Kind13Rec *)rec)->f384;

    for (i = 0; i < 3; i++) {
        sum += St04_tour_branch_weights[idx][i];
        if ((STG_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0xF) < sum) {
            break;
        }
    }
    switch (i) {
    case 0:
        rec->f09 = 3;
        break;
    case 1:
        rec->f09 = 5;
        sub->flags |= 0x40;
        break;
    case 2:
        rec->f09 = 5;
        sub->flags &= 0xFFBF;
        break;
    }
    return 1;
}

/* The word at +0x35C holds the tick in its low 24 bits (mask 0x00FFFFFF). When the tick is nonzero
 * and the word has a bit of mask 0x18000000: fB2 = f6E; f6E -= tick; if f6E <= 0, sub.flags =
 * (flags & 0xFFFD) | 4 (clears mask 0x0002, sets mask 0x0004); f15E = 0x7FFF. Always returns 1. */
s32 St04_apply_hit_damage(StgRec *obj) {
    u32 hit;
    s32 amount;

    hit = PS1_GET_HALF_PAIR_WORD(obj->f35C, obj->f35E);
    amount = hit & 0x00FFFFFF;
    if ((amount != 0) && (hit & 0x18000000)) {
        obj->fB2 = obj->f6E;
        obj->f6E -= amount;
        if (obj->f6E <= 0) {
            obj->sub.flags = (obj->sub.flags & 0xFFFD) | 4;
        }
        obj->f15E = 0x7FFF;
    }
    return 1;
}

/* Selected-object reaction: when this record is the selected one, start state 1 at f09, set bit 0x80 of Player_work fBD and clear bit 0x10 of the sub group's flags; always returns 1. */
s32 St04_start_face_player_message_when_bound(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (D_800B5334 == PS1_A(rec)) {
        rec->f09 = 1;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        pl->fBD |= 0x80;
        rec->sub.flags = rec->sub.flags & 0xFFEF;
    }
    return 1;
}

extern u32 St04_north_gate_tutorial_subtype_handlers[];

/* Saves pos2, fix2 and rot2; calls St04_north_gate_tutorial_subtype_handlers[f03]; if f00 & 2, Shadow_queue_actor(rec, 0x30, 0x200, 0); if f09 != 0, Actor_anim_tick_b, else f09++. */
void Stg_kind_dispatch_frame_update_d(ObjHdr *h) {
    StgMove *m = (StgMove *)h;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, St04_north_gate_tutorial_subtype_handlers[((StgRec *)h)->f03])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        Actor_anim_tick_b(h);
    } else {
        ((StgRec *)h)->f09++;
    }
}

void St04_init_north_gate_tutorial_actor(StgRec *arg0);

/* Run the north gate tutorial actor's two lines. When the gate cue
 * arrives, turn toward the exit, walk out and release the actor. */
void Stg_step_north_gate_tutorial_actor(StgRec *obj) {
    PL_WORK *player = (PL_WORK *)Player_work;
    SVECTOR *exit_pos;
    s32 turn;

    if (Sce_flag_test(0x618U) != 0) {
        obj->f08 = 0x1A;
    }
    switch (obj->f08) {
    case 0:
        St04_init_north_gate_tutorial_actor(obj);
        obj->f08 = obj->f08 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x60FU) != 0) {
            /* the halfword position is stored first, then read back for the 16.16 copy (the original store/reload order) */
            player->savedPos.x = -0xE10;
            player->savedPos.y = -1;
            player->savedPos.z = 0xE10;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 16;
            player->savedFix.y = (u32)(s32)player->savedPos.y << 16;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
            exit_pos = &((StgProbeRec *)obj)->probe;
            /* fixed store order: x, z, y */
            exit_pos->vx = -0xD80;
            exit_pos->vz = 0x111D;
            exit_pos->vy = -1;
            obj->f08 = 0x14;
        }
        break;
    case 20:
        if (Sce_flag_test(0x611U) != 0) {
            Player_post_request((s32)PS1_A(&obj->pos), 2, 0, 0x49);
            Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
            obj->f09 = 1;
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 21:
        if (D_800987B0[0] == 0) {
            Sce_flag_set(0x612U);
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 22:
        if (Sce_flag_test(0x613U) != 0) {
            Player_post_request((s32)PS1_A(&obj->pos), 2, 0, 0x4B);
            Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
            obj->f09 = 1;
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 23:
        if (D_800987B0[0] == 0) {
            Sce_flag_set(0x614U);
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 24:
        if (Sce_flag_test(0x20U) != 0) {
            turn = Bearing_step_yaw((SVECTOR *)&obj->pos, &((StgProbeRec *)obj)->probe, obj->f56, obj->f64);
            obj->f56 = (obj->f56 + turn) & 0xFFF;
            /* NEEDED (formlint): cast `(s16)` removed (expression): 31 differing lines, size 660 -> 656 B. */
            if ((s16)turn == 0) {
                Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
                obj->vel_x = 0x140;
                obj->f09 = 1;
                obj->state = 0x28;
                obj->f08 = obj->f08 + 1;
            }
        }
        break;
    case 25:
        /* `obj->state` is read 2 times: cached in a local it gives 36 differing lines (660 -> 656 B) (formlint) */
        /* NEEDED (formlint): reread `obj->state` x2 cached in a new local of the field's own type: 36 differing
         * lines, size 660 -> 656 B. */
        obj->state = obj->state - 1;
        if (obj->state == 0) {
            obj->f08 = obj->f08 + 1;
            break;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        {
            s32 anim_frame = obj->fA4;

            if (anim_frame == 3 || anim_frame == 0xA) {
                Sound_queue_command_at(0x10C, &obj->pos);
            }
        }
        break;
    case 26:
        Pool_defer_class20_free((u8 *)obj);
        break;
    }
}

/* Case 0 of Stg_step_north_gate_tutorial_actor: sets up the actor: turn step f64 = 0x80, mask 0x02 of f00, the model (Table_lookup_entry_stage with
 * &f03), scale and colour 0x4210, stands it on the floor (Record_height_probe into pos.y and the fixed-point f20), then animation 0
 * and f09 = 0. Same family as st03 St03_init_forest_dialog_partner and St04_init_north_gate_camera_actor (relocation-masked match); St04_init_talk_npc is this set-up plus an f10 table. */
void St04_init_north_gate_tutorial_actor(StgRec *obj) {
    s32 floor_height;

    obj->f64 = 0x80;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    floor_height = Record_height_probe((u8 *)obj);
    obj->pos.y = floor_height;
    obj->f20 = (u32)floor_height << 0x10;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f09 = 0;
}

extern u32 St04_waypoint_actor_handlers[];

/* The record's pose as RotMatrixYXZ sees it (m7-subrec23): the rotation SVECTOR at 0x54 (StgRec rot_x, f56, rot_z, f5A) and the MATRIX at 0x8C
 * that it builds. Readers (each hands both to RotMatrixYXZ): Stg_waypoint_actor_run, Stg_waypoint_actor_init and St04_init_collision_actor_matrix;
 * the matrix also goes to ScaleMatrix in each. */
typedef struct {
    u8 pad00[0x54];
    SVECTOR rot;    /* 0x54 */
    u8 pad5C[0x30];
    MATRIX m;       /* 0x8C */
} St04PoseRec;
PS1_LAYOUT(St04PoseRec, 0xAC);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St04PoseRec, m) == 0x8C, st04_pose_rec_m);
#endif

/* Saves pos2, fix2 and rot2; fBE = rand(); calls St04_waypoint_actor_handlers[f08]; rebuilds the matrix at +0x8C (RotMatrixYXZ of +0x54, scale 0x200); Hit_queue_test(rec, 1, -1, 0x01000008). */
void Stg_waypoint_actor_run(ObjHdr *obj) {
    StgRec *record = (StgRec *)obj;
    VECTOR scale;
    MATRIX *matrix;

    ((StgMove *)record)->pos2 = ((StgMove *)record)->pos;
    ((StgMove *)record)->fix2 = ((StgMove *)record)->fix;
    ((StgMove *)record)->rot2 = ((StgMove *)record)->rot;
    matrix = &((St04PoseRec *)record)->m;
    record->fBE = rand();
    PS1_FN(StgFn, St04_waypoint_actor_handlers[record->f08])(record);
    RotMatrixYXZ(&((St04PoseRec *)record)->rot, matrix);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(matrix, &scale);
    Hit_queue_test((u8 *)record, 1, -1, 0x01000008);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u8 St04_waypoint_actor_collision_bounds[];
/* Init: 8 bytes at +0x14 copied to +0xAC; rotation and speed fields zeroed; f00 |= 4; f56 = (f0C << 9) & 0xE00; Table_lookup_entry_stage(rec, NULL); fBC = 0; word at +0xC0 = 0; matrix at +0x8C scaled 0x200;
 * f6E = 0x400; f78 = St04_waypoint_actor_collision_bounds; f10 = 0; f08 = 1, f09 = 0, state halfword 0; word at +0xB4 = 0x808080. */
void Stg_waypoint_actor_init(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    s32 scale[3];
    MATRIX *matrix;

    *(Bytes8 *)(record_bytes + 0xAC) = *(Bytes8 *)(record_bytes + 0x14); /* PS1-layout */
    STG_SET_HALF_PAIR(h->rot_x, h->f56, 0, 0);
    STG_SET_HALF_PAIR(h->rot_z, h->f5A, 0, 0);
    STG_SET_HALF_PAIR(h->vel_x, h->vel_y, 0, 0);
    STG_SET_HALF_PAIR(h->vel_z, h->f4A, 0, 0);
    STG_SET_HALF_PAIR(h->f64, h->f66, 0, 0);
    *(s32 *)(record_bytes + 0x70) = 0; /* PS1-layout */
    *(s32 *)(record_bytes + 0x74) = 0; /* PS1-layout */
    h->rot_x = 0;
    h->rot_z = 0;
    h->f00 |= 4;
    h->f56 = ((u8)h->f0C << 9) & 0xE00;
    Table_lookup_entry_stage(record_bytes, NULL);
    matrix = &((St04PoseRec *)h)->m;
    h->fBC = 0;
    h->fC0 = 0;
    RotMatrixYXZ(&((St04PoseRec *)h)->rot, matrix);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(matrix, (VECTOR *)scale);
    h->f6E = 0x400;
    h->f78 = (s32)PS1_A(St04_waypoint_actor_collision_bounds);
    h->f10 = 0;
    h->f08 = 1;
    h->f09 = 0;
    ((StgStateHw *)h)->state_f0B = 0;
    h->fB4 = 0x808080;
}


/* The block at 0xBC of the record (PS1-layout): flag halfword, a halfword masked by 3, the index of the waypoint in the box table. */
typedef struct {
    u16 flags;        /* 0x00 (StgRec fBC) */
    u16 random;        /* 0x02 (fBE) */
    u8 pad04[0x4];
    s16 waypoint_index;        /* 0x08 (fC4), the box number */
} St04Blk;
PS1_LAYOUT(St04Blk, 0xA);
/* The record seen through the block at 0xBC (m7-subrec23): blk.f00 (lhu) is read by Stg_run_route_phase and Stg_follow_waypoint_route. */
typedef struct {
    u8 pad00[0xBC];
    St04Blk blk;    /* 0xBC */
} St04BlkRec;
PS1_LAYOUT(St04BlkRec, 0xC6);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St04BlkRec, blk) == 0xBC, st04_blk_rec_blk);
#endif

extern u32 St04_route_phase_mode_handlers[];

/* f00 |= 2 when Sce_flag_test(4); calls St04_route_phase_mode_handlers[f09]; copies 8 bytes from +0x14 to +0xAC; when mask 0x01 of the halfword at +0xBC is set: f09 = 0, state halfword 0, that mask cleared. */
void Stg_run_route_phase(StgRec *obj) {
    if (Sce_flag_test(4) != 0) {
        obj->f00 = obj->f00 | 2;
    }
    PS1_FN(StgFn, St04_route_phase_mode_handlers[obj->f09])(obj);
    /* PS1-layout: record views use the explicit byte offsets below. */
    *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)((u8 *)obj + 0x14);
    if (((St04BlkRec *)obj)->blk.flags & 1) {
        obj->f09 = 0;
        ((StgStateHw *)obj)->state_f0B = 0;
        ((St04BlkRec *)obj)->blk.flags = (((St04BlkRec *)obj)->blk.flags & 0xFFFE);
    }
}

/* Calls Pool_defer_class60_free(rec). */
void St04_defer_record_10C_free_7F60(StgRec *obj) {
    Pool_defer_class60_free((u8 *)obj);
}

/* State 0: state = 1, halfword at +0xC0 = 0x1E, f44 = f46 = f48 = 0, then falls through into state 1. State 1: count the halfword at +0xC0 down; set mask 0x01 of the halfword at +0xBC when it goes negative. */
void Stg_route_phase_pause(StgRec *r) {
    u16 *p = (u16 *)((u8 *)r + 0xBC); /* PS1-layout */
    u32 n;

    switch (r->state) {
    case 0:
        r->state = 1;
        p[2] = 0x1E;
        r->vel_x = 0;
        r->vel_y = 0;
        r->vel_z = 0;
        /* fallthrough */
    case 1:
        n = p[2] - 1;
        p[2] = n;
        if ((s32)((u32)n << 16) < 0) {
            p[0] |= 1;
        }
        return;
    }
}


/* A box of the waypoint tables: centre x, z and the two extents. */
typedef struct {
    s16 x, z;
    u16 w, h;
} St04Box;
PS1_LAYOUT(St04Box, 8);

extern St04Box St04_route_waypoints[6];
extern St04Box St04_route_mask40_waypoints[5];

/* One burst offset of the sparkle table: three halfword offsets (and a padding halfword), 4 per variant (blk->f02 & 3). */
typedef struct {
    s16 a, b, c, pad;
} St04Spark;
PS1_LAYOUT(St04Spark, 8);

extern St04Spark St04_route_effect_offsets[4][4];
extern StgPos32 St04_route_effect_fix[1];
extern SVECTOR St04_route_waypoint_vector[1];
extern StgPos St04_route_effect_pos[1];
extern u8 St04_route_last_waypoint;

/* Follows a waypoint route (one of two tables, by f0F mask 0x40): steers toward the current point's centre
 * (Bearing_step_yaw), speeds up far from it and slows near it, steps to the next point inside its rectangle and sets the
 * done flag (mask 0x01 at +0xBC) and stops at the last one; every fourth frame up to 4 trail effects. Also in st03, st06. */
void Stg_follow_waypoint_route(StgRec *r) {
    St04Blk *blk = &((St04BlkRec *)r)->blk;
    St04Box *box;
    s32 turn;
    u16 var; /* narrow: widening it to s32/u32 changes 11 lines */
    s16 i; /* narrow loop index (the table offset is (s16)i * 8): widening it to s32 changes 34 lines and shrinks the function from 1008 to 996 bytes; asm: `sll v0,v0,16; sra a2,v0,16` narrows the counter (v0/a2) that an addiu steps */
    u32 dx;
    u32 dz;
    s32 w;
    s32 h;

    switch (r->state) {
    case 0:
        r->state = 1;
        *(s16 *)((u8 *)r + 0xC0) = 0x1E; /* PS1-layout */
        r->f00 |= 2;
        if (r->f0F & 0x40) {
            r->vel_x = 0;
            St04_route_last_waypoint = 4;
        } else {
            r->vel_x = 0x240;
            St04_route_last_waypoint = 5;
        }
        r->accel_x = 0x16;
        r->vel_z = 0;
        blk->waypoint_index = 1;
        /* fallthrough */
    case 1:
        /* r->f0F is read in both tests, not cached: a local changes 34 lines and shrinks the function from 1008 to 1000 bytes */
        if (r->f0F & 0x40) { /* the same table lookup in both arms, as the original */
            box = St04_route_mask40_waypoints + blk->waypoint_index;
        } else {
            box = St04_route_waypoints + blk->waypoint_index;
        }
        St04_route_waypoint_vector[0].vx = box->x;
        St04_route_waypoint_vector[0].vy = 0;
        St04_route_waypoint_vector[0].vz = box->z;
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, St04_route_waypoint_vector, r->f56, 0x20);
        r->vel_z = turn * 4;
        r->rot_z = ((u32)turn << 0x13) >> 0x14;
        r->f56 = (r->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, r->vel_z);
        w = box->w;
        h = box->h;
        /* r->pos.x / r->pos.z are read here and again below, not cached in locals: that changes 35 and 48 lines */
        dx = r->pos.x - (box->x - ((s16)w >> 1));
        dz = r->pos.z - (box->z - ((s16)h >> 1));
        if (dx < (u32)(s16)w && dz < (u32)(s16)h) {
            if (blk->waypoint_index == St04_route_last_waypoint) {
                blk->flags |= 1;
                r->vel_x = 0;
                r->vel_y = 0;
                r->vel_z = 0;
                r->rot_x = 0;
                r->rot_z = 0;
            }
            blk->waypoint_index = blk->waypoint_index + 1;
        }
        /* the vector is re-read from the global in each term, not cached: a local changes 17 lines and grows the function from 1008 to 1012 bytes (vz: 16 lines) */
        St04_route_waypoint_vector[0].vx = St04_route_waypoint_vector[0].vx - r->pos.x;
        St04_route_waypoint_vector[0].vz = St04_route_waypoint_vector[0].vz - r->pos.z;
        if (St04_route_waypoint_vector[0].vx * St04_route_waypoint_vector[0].vx + St04_route_waypoint_vector[0].vz * St04_route_waypoint_vector[0].vz >= 0x4001) {
            /* r->accel_x is read in each arm, not cached: a local changes 19 lines and shrinks the function from 1008 to 996 bytes */
            if (r->vel_x < 0x320) {
                r->vel_x = r->vel_x + r->accel_x;
            }
        } else {
            if (r->vel_x >= 0x161) {
                r->vel_x = r->vel_x - r->accel_x;
            }
        }
        break;
    }
    i = 0;
    if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
        do {
            u8 *p = Pool_take_small_effect();
            if (p == NULL) {
                break;
            }
            p[0] = 1; /* PS1-layout: the pool record's type byte, parameter and flag */
            p[2] = 0x83; /* PS1-layout */
            p[3] = 1; /* PS1-layout */
            St04_route_effect_pos[0] = r->pos;
            St04_route_effect_fix[0] = ((StgMove *)r)->fix;
            var = blk->random & 3; /* the variant, read once (the stack argument stores keep the compiler from sharing a field read) */
            Position_add_rotated_offset((s16 *)&St04_route_effect_pos[0], (s32 *)St04_route_effect_fix, r->f56, St04_route_effect_offsets[var][i].a, St04_route_effect_offsets[var][i].b, St04_route_effect_offsets[var][i].c); /* PS1-layout: the whole StgPos (x, y, z), which Math_round_fixed_to_s16 writes by index */
            *(u16 *)(p + 0x1C) = St04_route_effect_pos[0].x; /* PS1-layout: the position written back */
            *(u16 *)(p + 0x1E) = St04_route_effect_pos[0].y; /* PS1-layout */
            i++; /* between the second and third store, as in the original */
            *(u16 *)(p + 0x20) = St04_route_effect_pos[0].z; /* PS1-layout */
        } while (i < 4);
    }
}

extern u32 St04_thrown_object_handlers[];

/* Calls St04_thrown_object_handlers[f08]; clears the word at +0xBC; copies pos to +0xAC; Nearobj_append_single(pos, 0x20, 0, 0x8000, f01, rec + 0xBC, 0x04000000, 0, 0x80); Shadow_queue_actor(rec, 0x14, 0x200, 0). */
void St04_thrown_object_update(ObjHdr *obj) {
    StgRec *record = (StgRec *)obj;
    /* unused frame slot shared with the sibling functions st02:Stg_texture_sequence_pair4, st02:Stg_texture_sequence_pair5, st02:Stg_texture_sequence_pair6 (in other stage overlays): the same 56 B frame, registers saved at sp+48/52, unused local area sp+36..47 */
    s32 pad[2]; /* unused: the original frame is 8 bytes larger */
    PS1_FN(StgFn, St04_thrown_object_handlers[record->f08])(record);
    STG_SET_HALF_PAIR(record->fBC, record->fBE, 0, 0);
    *(StgPos *)((u8 *)record + 0xAC) = record->pos; /* PS1-layout */
    Nearobj_append_single((u8 *)&record->pos, 0x20, 0, 0x8000, record->f01, (u8 *)record + 0xBC, 0x04000000, 0, 0x80); /* PS1-layout */
    Shadow_queue_actor((u8 *)record, 0x14, 0x200, 0);
}

extern u8 St04_thrown_object_collision_bounds[];

/* Init: f00 |= 6; Table_lookup_entry_stage(rec, NULL); +0x54 = 0x400; +0x58 = 0; matrix words +0x8C, +0x94 and +0x9C set to 0x1000, the other words +0x90, +0x98, +0xA0..+0xA8 cleared; +0x56 = f0F * 0x10; RotMatrixYXZ and ScaleMatrix 0x200; +0x64 = 0x200;
 * halfwords +0x44, +0x46, +0x48, +0x4C, +0x4E and +0x50 cleared; +0x66 = 0x80; +0xBC..+0xC8 cleared; word at +0xB4 = 0x808080; fix2 = fix, pos2 = pos; f78 = St04_thrown_object_collision_bounds; Contact_move_actor(rec); +0x74 = 0; f08++. */
void St04_init_collision_actor_matrix(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    s32 scale[3];
    MATRIX *matrix;

    h->f00 |= 6;
    Table_lookup_entry_stage(record_bytes, NULL);
    matrix = &((St04PoseRec *)h)->m;
    h->rot_x = 0x400;
    h->rot_z = 0;
    /* the matrix is initialised with raw word stores, as in the original: typed halfword stores (with the padding halfword cleared) change 10 lines and grow the function */
    *(s32 *)(record_bytes + 0x8C) = 0x1000; /* PS1-layout */
    *(s32 *)(record_bytes + 0x90) = 0; /* PS1-layout */
    *(s32 *)(record_bytes + 0x94) = 0x1000; /* PS1-layout */
    *(s32 *)(record_bytes + 0x98) = 0; /* PS1-layout */
    *(s32 *)(record_bytes + 0x9C) = 0x1000; /* PS1-layout */
    *(s32 *)(record_bytes + 0xA0) = 0; /* PS1-layout */
    *(s32 *)(record_bytes + 0xA4) = 0; /* PS1-layout */
    *(s32 *)(record_bytes + 0xA8) = 0; /* PS1-layout */
    h->f56 = *(s8 *)&h->f0F * 0x10;
    RotMatrixYXZ(&((St04PoseRec *)h)->rot, matrix);
    scale[2] = 0x200; /* stored last-to-first like the original */
    scale[1] = 0x200;
    scale[0] = 0x200;
    ScaleMatrix(matrix, (VECTOR *)scale);
    h->f64 = 0x200;
    h->vel_x = 0;
    h->vel_y = 0;
    h->vel_z = 0;
    h->accel_x = 0;
    h->accel_y = 0;
    h->f50 = 0;
    h->f66 = 0x80;
    *(s32 *)(record_bytes + 0xC8) = 0; /* PS1-layout */
    h->fC4 = 0;
    h->fC0 = 0;
    STG_SET_HALF_PAIR(h->fBC, h->fBE, 0, 0);
    h->fB4 = 0x808080;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    h->f78 = (s32)PS1_A(St04_thrown_object_collision_bounds);
    Contact_move_actor(record_bytes);
    h->f74 = 0;
    h->f08 = h->f08 + 1;
}

/* Four words (0x1C..0x2B and 0x34..0x43 of the record). */
typedef struct {
    u32 w0, w1, w2, w3;
} St04Quad;
PS1_LAYOUT(St04Quad, 0x10);
void Stg_integrate_thrown_object(StgRec *arg0);
s32 Stg_collide_thrown_object(StgRec *arg0);

/* Advance and spin the thrown object, then resolve its collision.
 * A hit launches it away from the player's heading. */
void Stg_step_thrown_object(StgRec *obj) {
    MATRIX *matrix;
    VECTOR scale;
    /* unused frame slot shared with the sibling functions st06:Stg_step_bounded_turning_move (in other stage overlays): the same 64 B frame, registers saved at sp+40/44/48/52/56, unused local area sp+28..39, sp+60..63 */
    s32 pad[2]; /* unused frame local: without it the frame is 8 bytes smaller than the original (0x38 instead of 0x40) */

    *(St04Quad *)((u8 *)obj + 0x34) = *(St04Quad *)((u8 *)obj + 0x1C); /* PS1-layout: the four words +0x1C..+0x28 to +0x34..+0x40 */
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    Stg_integrate_thrown_object(obj);
    if (obj->state != 0) {
        obj->f74 = 1;
        obj->rot_z = 0;
        obj->rot_x = (obj->rot_x + obj->f64) & 0xFFF;
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
    } else {
        obj->f74 = 0;
    }
    matrix = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54), matrix); /* PS1-layout */
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    ScaleMatrix(matrix, &scale);
    Stg_collide_thrown_object(obj);
    if (*(u32 *)((u8 *)obj + 0xBC) & 0x20000000) { /* PS1-layout */
        s32 horizontal_speed = (rand() & 0xF) + 0x20;
        s32 vertical_speed = (rand() & 0xF) + 0x28;
        s16 *heading = &((PL_WORK *)Player_work)->rot.y;
        obj->vel_x = (-rsin(*heading) * horizontal_speed) >> 4;
        obj->vel_y = -vertical_speed * 0x100;
        obj->vel_z = (-rcos(*heading) * horizontal_speed) >> 4;
        obj->accel_y = 0x300;
        obj->state = 1;
        Sound_queue_command_at(0x138, &obj->pos);
    }
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

/* Land from a slow floor hit and bounce from a faster one. Apply
 * the collision mask to velocity and return the landing flag. */
s32 Stg_collide_thrown_object(StgRec *obj) {
    s32 landed = 0;
    s32 hit;
    s32 vertical_speed;
    hit = Contact_move_actor((u8 *)obj);
    if (hit != 0) {
        if (hit & 0x1000) {
            if ((obj->vel_y < 0 ? -obj->vel_y : obj->vel_y) < 0xA01) { /* the magnitude test spelled out: each arm compares, as the original does */
                landed = 1;
                obj->vel_x = 0;
                obj->vel_y = 0;
                obj->vel_z = 0;
                obj->accel_x = 0;
                obj->accel_y = 0;
                obj->f50 = 0;
                obj->state = 0;
                obj->rot_x = 0x400;
                Sound_queue_command_at(0x13A, &obj->pos); /* one sound call per arm: a shared call with the id in a local hoists the argument setup out of the arms */
            } else {
                vertical_speed = obj->vel_y * 0xA0;
                if (vertical_speed < 0) {
                    vertical_speed = -vertical_speed;
                }
                vertical_speed = (u32)vertical_speed >> 8; /* shifted in the local before the store: shifting in the store expression puts the value in another register (19 lines) */
                obj->vel_y = vertical_speed;
                obj->vel_x = obj->vel_x >> 1;
                obj->vel_z = obj->vel_z >> 1;
                Sound_queue_command_at(0x139, &obj->pos);
            }
        } else {
            Sound_queue_command_at(0x13B, &obj->pos);
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)obj + 0x44) /* PS1-layout */, hit);
    }
    return landed;
}

/* Integrate the thrown object's acceleration and clamp each
 * velocity component before updating its position. */
void Stg_integrate_thrown_object(StgRec *obj) {
    obj->vel_x = obj->vel_x + obj->accel_x;
    obj->vel_y = obj->vel_y + obj->accel_y;
    obj->vel_z = obj->vel_z + obj->f50;
    if (obj->vel_x < -0x6000) {
        obj->vel_x = -0x6000;
    } else if (obj->vel_x > 0x6000) {
        obj->vel_x = 0x6000;
    }
    if (obj->vel_y < -0x6000) {
        obj->vel_y = -0x6000;
    } else if (obj->vel_y > 0x6000) {
        obj->vel_y = 0x6000;
    }
    if (obj->vel_z < -0x6000) {
        obj->vel_z = -0x6000;
    } else if (obj->vel_z > 0x6000) {
        obj->vel_z = 0x6000;
    }
    obj->f1C = obj->f1C + ((u32)(s32)obj->vel_x << 8);
    obj->f20 = obj->f20 + ((u32)(s32)obj->vel_y << 8);
    obj->f24 = obj->f24 + ((u32)(s32)obj->vel_z << 8);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
}

extern u32 St04_tile_cube_handlers[];

/* Dispatch the tile cube by f08. The state table waits on the event flag
 * and switches between the flattened and restored tile shapes. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St04_tile_cube_handlers[obj->f08])(obj);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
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
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->uv_rows + (n)) = (v))
u8 *Model_table_entry(u32, u32);
/* Init (St05Cube): f00 |= 6; Table_lookup_entry_stage; matrix words m[0..4] = 0x1000, 0, 0x1000, 0, 0x1000; RotMatrixY(f0C << 10); f40 = 0x808080; f08++; f44 = PS1 address of Model_table_entry(f14, 0x10000);
 * then 8 colour words are written into that entry according to f03 (0..3).
 * Slot 0 of the tile cube's seven-entry handler table St04_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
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

s32 Map_cell_tile(s16 *);
/* When Map_cell_tile of the position at f38 equals that of Player_work_pos and Sce_flag_test(0x7B1) is non-zero: f0B = 0x18, f08++.
 * Slot 1 of the tile cube's handler table St04_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *obj) {
    s32 a = Map_cell_tile((s16 *)&obj->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        obj->f0B = 0x18;
        obj->f08 = obj->f08 + 1;
    }
}

/* One 4-byte-stride table; the game names each of the four byte columns separately (PS1-layout: St04_tile_vertex_1_v_offsets..7 lie inside St04_tile_vertex_0_v_offsets). */
extern u8 St04_tile_vertex_0_v_offsets[13];
extern u8 St04_tile_vertex_1_v_offsets[13];
extern u8 St04_tile_vertex_2_v_offsets[13];
extern u8 St04_tile_vertex_3_v_offsets[13];

/* One 12-byte entry of the model table Stg_tile_cube_init fills (CUBE_W, two words per entry: the u, v bytes of four vertices) as the
 * flatten and restore handlers see it (m7-subrec23): the v bytes at 1, 3, 5 and 7 (lbu), read by Stg_tile_cube_flatten and Stg_tile_cube_restore;
 * the u bytes have no reader and stay padding. */
typedef struct {
    u8 pad0;
    u8 v0;          /* 0x1 */
    u8 pad2;
    u8 v1;          /* 0x3 */
    u8 pad4;
    u8 v2;          /* 0x5 */
    u8 pad6;
    u8 v3;          /* 0x7 */
    u8 pad8[4];
} St04TileUv;
PS1_LAYOUT(St04TileUv, 0xC);

/* While f0B != 0: f0B--, rebuild the matrix at +0x18 (scale (f0B << 12) / 24, RotMatrixY(f0C << 10)) and add the column bytes St04_tile_vertex_0_v_offsets..7 to the 4 colour entries behind +0x44 (stride 0xC);
 * otherwise f08++.
 * Slot 2 of the tile cube's handler table St04_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *obj) {
    s32 i;
    s32 tab;
    s32 ent;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger */

    if (obj->f0B != 0) {
        obj->f0B--;
        /* raw word stores for the matrix, as in the original: typed halfword stores change 16 lines and grow the function */
        obj->f1C = 0;
        obj->f24 = 0;
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        *(s16 *)((u8 *)obj + 0x20) /* PS1-layout */ = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 0xA), (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
        i = 0;
        tab = 0;
        ent = 0;
        do {
            St04TileUv *p = PS1_P(St04TileUv, ((St05Cube *)obj)->uv_rows + ent);

            p->v0 = p->v0 + St04_tile_vertex_0_v_offsets[tab];
            i++;
            p->v1 = p->v1 + St04_tile_vertex_1_v_offsets[tab];
            ent += 0xC;
            p->v2 = p->v2 + St04_tile_vertex_2_v_offsets[tab];
            p->v3 = p->v3 + St04_tile_vertex_3_v_offsets[tab];
            tab += 4;
        } while (i < 4);
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

/* When Map_cell_tile of the position at f38 equals that of Player_work_pos and Sce_flag_test(0x7B1) is zero: f0B = 0, f08++.
 * Slot 3 of the tile cube's handler table St04_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *obj) {
    s32 cell_tile;

    cell_tile = Map_cell_tile((s16 *)&obj->f38); /* PS1-layout */
    if ((cell_tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        obj->f0B = 0;
        obj->f08 =  (obj->f08 + 1);
    }
}

/* The fade-in twin of Stg_tile_cube_flatten: for 24 passes it steps f0B up, rebuilds the scaled Y rotation matrix at +0x18 and darkens the four
 * 12-byte colour entries behind +0x44 by the table's column bytes; once f0B reaches 24 it moves on to state 1.
 * Slot 4 of the tile cube's handler table St04_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *obj) {
    s32 i;
    s32 tab;
    s32 ent;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger */

    if (obj->f0B < 0x18) {
        obj->f0B++;
        /* raw word stores for the matrix, as in the original (Stg_tile_cube_flatten has the same form) */
        obj->f1C = 0;
        obj->f24 = 0;
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        *(s16 *)((u8 *)obj + 0x20) /* PS1-layout */ = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 0xA), (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
        i = 0;
        tab = 0;
        ent = 0;
        do {
            St04TileUv *p = PS1_P(St04TileUv, ((St05Cube *)obj)->uv_rows + ent);

            p->v0 = p->v0 - St04_tile_vertex_0_v_offsets[tab];
            i++;
            p->v1 = p->v1 - St04_tile_vertex_1_v_offsets[tab];
            ent += 0xC;
            p->v2 = p->v2 - St04_tile_vertex_2_v_offsets[tab];
            p->v3 = p->v3 - St04_tile_vertex_3_v_offsets[tab];
            tab += 4;
        } while (i < 4);
    } else {
        obj->f08 = 1;
    }
}

/* Slot 5 of the tile cube table St04_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_5(StgRec *obj) {}

/* Slot 6 of the tile cube table St04_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_6(StgRec *obj) {}

extern u32 St04_award_a_handlers[];

/* The per-frame step of the record whose state table starts Stg_award_a_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St04_award_a_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_award_a_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St04_award_a_handlers[obj->f08])(obj);
}

/* The record func_80127D08 and func_80128B0C set up (PS1-layout, offsets in the comments): +0x18 is a MATRIX (rotation part 0x18..0x2C, translation 0x2C..0x34 zeroed here). */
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
    u32 reach_box;      /* 0x10, the PS1 address of St04_award_a_reach_box / St04_award_b_reach_box */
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
#define ORB ((St05Orb *)obj)
extern u8 St04_award_a_reach_box[];
/* Init (St05Orb): f00 |= 6; when f03 == 0, f3E moves to f44 and f3E is cleared; Table_lookup_entry_stage; matrix m[0..7]; RotMatrixY(f0F << 6); f40 = 0x808080; f10 = St04_award_a_reach_box; f48 = f4C = 0; f08++. */
void Stg_award_a_init(StgRec *obj) {
    /* unused frame slot shared with the sibling functions Stg_award_b_init (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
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
    ORB->reach_box = PS1_A(St04_award_a_reach_box);
    ORB->f48 = 0;
    ORB->near_slots = 0;
    ORB->f08 = ORB->f08 + 1;
}

void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St04_award_a_subtype_handlers[];

/* Calls St04_award_a_subtype_handlers[f03]. When f03 != 2: Hit_queue_test(rec, 7, 0, 0); copies 8 bytes from +0x38 with y -= 0x2D; Nearobj_append_single(tmp, 0x28, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80);
 * clears the word at +0x48. */
void Stg_award_a_update(StgRec *obj) {
    union {
        StgPos p;
        Bytes8 b;
    } tmp;

    /* NEEDED (formlint): reread `obj->f03` x2 cached in a new local of the field's own type: 22 differing lines,
     * size 208 -> 212 B. */
    PS1_FN(StgFn, St04_award_a_subtype_handlers[obj->f03])(obj);
    if (obj->f03 != 2) {
        Hit_queue_test((u8 *)obj, 7, 0, 0);
        tmp.b = *(Bytes8 *)((u8 *)obj + 0x38); /* PS1-layout: the position at 0x38 and the 2 bytes after it */
        tmp.p.y -= 0x2D;
        /* PS1-layout: +0x48 is handed to Nearobj_append_single as its output block. */
        Nearobj_append_single((u8 *)&tmp, 0x28, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x04000000, 0, 0x80);
        STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    }
}

void Pool_defer_classE0_free(u8 *);
/* Allocates a record with Pool_take_small_effect; if non-null: f00 = 5, f02 = 0x80, f03 = 0x41, f38 = this f38 with y - 0x28. Releases this record with Pool_defer_classE0_free (also only when non-null). */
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

extern u32 St04_award_a_mode_handlers[];

/* Kind 0 of award object A (slot 0 of the kind table Stg_award_a_update runs by +3): runs the state by f09 (Stg_award_a_wait, _give, _turn).
 * Runs the state handler of a stage record: calls the function that the table St04_award_a_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_award_a_state_run(StgRec *obj) {
    PS1_FN(StgFn, St04_award_a_mode_handlers[obj->f09])(obj);
}

#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
s32 Stg_award_a_ready(StgRec *arg0);
void Stg_award_a_part_spawn(StgRec *arg0);
/* If D_800B5334 == PS1_A(rec): f09 = 1, state = 0. Otherwise with w = the word at +0x48: if w & 0x20000000, then Stg_award_a_ready non-zero (low byte) -> f09 = 2, else Stg_award_a_part_spawn and sound 0x13D
 * at f38; else if w < 0, f09 = 0 and f08++. */
void Stg_award_a_wait(StgRec *obj) {
    s32 w;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f09 = 1;
        obj->state = 0;
        return;
    }
    w = W48(obj);
    if ((w & 0x20000000) != 0) {
        /* NEEDED (formlint): cast `(u8)` removed: 4 differing lines, size 164 -> 160 B. */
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

s32 Actor_end_check(u8 *);
/* Award object A, entry 1: holds the player (kind 3); when Stg_award_a_ready posts f0E through Player_post_request (f0D 0) or shows the item / Zenny
 * message (Moji_start_row_message modes 0 / 1) and sets scene flag 0x400 + f0C, else the empty message (mode 2); then waits for the message window
 * (D_80098A58 mask 0x08000000) and releases the player (Actor_work_clear). The same function as st05's Stg_award_a_give (identical asm: tools/families.py). */
void Stg_award_a_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    /* NEEDED (formlint): local `v`: s8 -> s32: 24 differing lines, size 480 -> 476 B. */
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
        /* NEEDED (formlint): mask `& 0xFF` removed: 10 differing lines, size 480 -> 476 B. */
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
                /* NEEDED (formlint): cast `(s8)` removed (expression): 47 differing lines, size 480 -> 460 B. */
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
