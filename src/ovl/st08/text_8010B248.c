/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (3,000+ lines of code). */
#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/st08_subhit.h"
#include "ovl/stgcount.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "mojislot.h"
#include "stage_id.h"
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Record_height_probe(u8 *arg0);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u16 Game_stage;
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work[];
void Stg_update_score_scene(void *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St08_pool_20_handler_rows[];
extern u8 St08_pool_40_handler_rows[];
extern u8 St08_pool_60_handlers[];
extern u8 St08_effect_kind_handlers[];
extern u8 St08_pool_C0_handlers[];
extern u8 St08_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Sce_flag_clear(u32);
void Scene_clear_spawned_actor_tracking(void);
void Scene_update_paired_slot_flags(s32, s32, s32);
void Scene_apply_area_lock_rows(u8 *, u8 *);
s32 Sce_flag_test(u32 arg0);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St08_scene_lock_slot_ids;
extern StgEnt8 St08_scene_lock_rows[];
void St08_setup_area_locks(void);
extern u8 D_800989F8[];
extern u32 St08_area_handler_rows[];
extern u32 St08_area_handlers_flag_1FF_clear[];
typedef s32 StgFnR(StgRec *);
void Stg_area_handler_run(void);
void St08_unlock_museum_door_on_flag_225_or_37(StgRec *arg0);
void Stg_area_step_mark_done(StgRec *arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C3570;
extern s8 D_800C3571;
void St08_set_stage_entry_request(s8 arg0, s8 arg1, s16 arg2, s16 arg3, u16 arg4);
void Scene_spawn_list(void *);
extern u8 St08_area_5_spawn_list[];
void St08_spawn_list_set_FF_2FC8_5(StgRec *arg0);
extern u8 St08_area_1_spawn_list[];
void St08_spawn_list_set_FF_2FE0_1(StgRec *arg0);
void St08_spawn_list_set_FF_2FF8_1(StgRec *arg0);
void St08_spawn_list_set_FF_3010_1(StgRec *arg0);
void St08_spawn_list_set_FF_3028_1(StgRec *arg0);
s32 St08_flag_1FF_set_with_flag_22F(StgRec *arg0);
extern u8 St08_area_1_spawn_flags_22E_22F;
extern u8 St08_area_1_spawn_flag_55;
u8 *Scene_spawn_preserving_slot(u8 *);
s32 St08_flag_1FF_set_with_flag_7E6(StgRec *arg0);
void Scene_add_fade_step(s32);
extern u8 St08_area_5_spawn_flag_234_clear[];
extern u8 St08_area_5_spawn_flag_234_set[];
extern u8 St08_area_5_spawn_pair[];
s32 St08_flag_1FF_set_with_flag_233_spawns(StgRec *arg0);
s32 Stg_flag_1FF_set(StgRec *arg0);
void St08_set_uptown_entry_request(s16 arg0, s16 arg1, s16 arg2, s16 arg3);
typedef struct {
    u8 flag; /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 kind; /* 0x02 */
    u8 f3;   /* 0x03 */
} St08Obj;
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
void St08_place_player_at_saved_pose(s32, s32, s32, s32);
void Stg_spawn_score_scene_objects(void);
void St08_update_score_scene_1F84(void *arg0);
extern u32 St08_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Fade_start_task(u32);
void St08_step_scene_script_skippable(StgRec *arg0);
void St08_idle_fade_cue(StgRec *arg0);
void Scene_advance_script_record();
extern s16 Fade_timer;
void St08_fade_and_advance_scene_script(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 D_800B5206[];
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 Player_work_saved_pos;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern s8 D_80118514;
s32 Actor_end_check(u8 *);
void Stg_setup_painter_scene(StgRec *arg0);
extern u32 St08_painter_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
extern u32 St08_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St08_idle_state_handlers[];
void Stg_dispatch_state(StgRec *arg0);
extern u8 St08_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St08_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St08_near_mode1_delays[][16];
extern u8 St08_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St08_near_mode1_turn_delays[];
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
extern u32 St08_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St08_near_mode2_delays[][16];
extern u8 St08_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St08_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St08_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St08_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St08_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St08_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St08_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St08_near_walk_speeds[];
extern u32 St08_paired_mover_states[];
void Stg_paired_mover_run(StgRec *arg0);
typedef struct {
    u8 b[8];
} StgBytes8; /* unaligned-capable 8-byte copy unit */
void St08_add_actor_near_entry_raised(StgRec *arg0, StgSubHit *arg1);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void St08_init_react_or_slide_actor(StgRec *arg0);
extern u32 St08_react_or_slide_states[];
void Stg_react_or_slide_run(StgRec *arg0);
extern u32 St08_inward_slide_states[];
void Stg_inward_slide_run(StgRec *arg0);
extern u32 St08_scene_mover_run_handlers[];
void Stg_run_scene_object_until_phase_B_a(ObjHdr *h);
typedef void StgFnRecU32(StgRec *, u32);
extern u32 St08_actor_slot_handlers[];
void Stg_actor_slot_run(ObjHdr *h);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St08_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void St08_init_fade_message_actor(StgRec *);
void St08_step_actor_motion_with_fade_message(StgRec *arg0);
extern u32 St08_introduction_actor_states[];
typedef void StgFnPA(StgRec *, u32);
void Actor_anim_tick_b(void *);
void Stg_state_dispatch_frame_update_b(ObjHdr *arg0);
void St08_init_introduction_actor(StgRec *arg0);
void Stg_leash_obj_wander(StgRec *arg0, u32 arg1);
void Stg_leash_obj_release(StgRec *h, u32 arg1);
void Stg_leash_obj_pick_wander(StgRec *arg0);
/* One 0x3C0-byte slot of the 16-slot pool at D_8009F108 (PS1-layout): the signed byte at 0 (zero when the slot is free) and the
 * byte at 2 (0x50 for the slot this routine looks for); the rest is not understood yet. */
typedef struct {
    s8 occupancy;
    u8 f1;
    u8 kind;
    u8 pad3[0x3BD];
} StgPoolSlot0;
PS1_LAYOUT(StgPoolSlot0, 0x3C0);
extern StgPoolSlot0 D_8009F108[];
StgPoolSlot0 *St08_find_actor_kind_50(void);
void Actor_anim_tick_b(void *rec);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void St08_step_painter_move_and_anim(StgRec *arg0);
extern u32 St08_painter_mode1_states[];
void Stg_animated_object_mode1_run(StgRec *arg0);
void St08_defer_record_3C0_free_857C(StgRec *h);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 St08_painter_handlers[];
void Stg_actor_run_state_queue_shadow(ObjHdr *h);
void St08_defer_record_3C0_free_88EC(StgRec *arg0);
void Stg_walker_enter_step(StgRec *arg0);
extern u32 St08_track_actor_handlers[];
void Stg_dispatch_track_actor_state(ObjHdr *arg0);
void Stg_track_actor_tilt_to_ground(StgRec *, s32);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St08_track_actor_mode_handlers[];
void Stg_track_actor_step(StgRec *arg0);
void St08_defer_record_10C_free_9B1C(StgRec *arg0);
void Stg_idle_track_actor_3(StgRec *arg0);
extern u8 D_80113FEC[];
void St08_init_eighth_scale_actor(StgRec *arg0, u32 arg1);
void St08_idle_eighth_scale_actor_1(StgRec *h, u32 arg1);
void St08_defer_record_10C_free_A8F0(StgRec *h, u32 arg1);
extern u32 St08_route_and_facing_actor_subtypes[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void St08_defer_record_10C_free_AD74(StgRec *arg0);
void Cd_enqueue_7_id(u32);
void Stg_route_aim_point(StgRec *);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
s32 Math_distance_3s16_rec(u8 *, u8 *);
extern u8 St08_route_segment_origins[];

/* Sub-record at +0xCC of a st08 route actor (offsets from +0xCC in the comments; StgRec +0xDC..+0xEF).
 * Readers in st08 (all fields >= 2 readers):
 *   dist (+0x10 / +0xDC), prev_dist (+0x14 / +0xE0): Stg_route_point_event, Stg_route_curve_to_point, Stg_route_aim_point, Stg_route_walk_to_point
 *   top_speed (+0x1E / +0xEA): Stg_route_curve_to_point, Stg_route_actor_init, Stg_route_walk_to_point
 *   wp (+0x20 / +0xEC): Stg_route_point_event, Stg_route_curve_to_point, Stg_route_actor_init, Stg_route_aim_point, Stg_route_walk_to_point
 *   wait (+0x21 / +0xED): Stg_route_point_event, Stg_route_curve_to_point
 *   link_mask (+0x22 / +0xEE): Stg_route_point_event, Stg_route_actor_check_links, Stg_route_actor_init
 *   paused (+0x23 / +0xEF): Stg_route_point_event, Stg_route_actor_init */
typedef struct {
    u8 pad00[0x10];
    s32 dist;       /* 0x10 (StgRec +0xDC) */
    s32 prev_dist;  /* 0x14 (StgRec +0xE0) */
    u8 pad18[0x6];
    s16 top_speed;  /* 0x1E (StgRec +0xEA) */
    u8 wp;          /* 0x20 (StgRec +0xEC) */
    s8 wait;        /* 0x21 (StgRec +0xED) */
    u8 link_mask;   /* 0x22 (StgRec +0xEE) */
    u8 paused;      /* 0x23 (StgRec +0xEF) */
} St08RouteSubCC;
PS1_LAYOUT(St08RouteSubCC, 0x24);

typedef struct {
    u8 pad00[0xCC];
    St08RouteSubCC route; /* 0xCC..0xEF */
} St08RouteRec;
PS1_LAYOUT(St08RouteRec, 0xF0);

/* Behaviour step of a stage object that goes through scripted modes, selected by the byte at +0xEC (the twin of st0c Stg_route_point_event). Mode 2 is a four-state sequence on f0A (sound 0x17, wait for
 * bit 0 of sub[0x22], sound 0x16, effect 0x17C and the handler Stg_route_aim_point); modes 5, 7 and 10 wait for one bit (2, 4, 8) of sub[0x22] to clear, holding the speed f44 at 0 meanwhile; mode 12 is
 * a three-state sequence that stores the distance between two table entries (index sub[0x20]); mode 13 slows f44 by f4C, then stops the object. Any other mode resets f09 and calls the handler.
 * Slot 3 of the route actor's mode table St08_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *obj) {
    St08RouteSubCC *sub = &((St08RouteRec *)obj)->route;
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */

    switch (((St08RouteRec *)obj)->route.wp) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                obj->vel_x = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub->link_mask & 1) && !(D_80098A58 & 0x08000000)) {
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
    case 5: /* matching form: cases 5 and 7 keep separate bodies; sharing one body with a mode-selected mask changes 45 listing lines and shrinks the function from 1036 to 1020 bytes */
        if (!(sub->link_mask & 2)) {
            obj->state = obj->state + 1;
        } else {
            if (sub->paused == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->paused = 1;
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            sub->paused = 0;
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub->link_mask & 4)) {
            obj->state = obj->state + 1;
        } else {
            if (sub->paused == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->paused = 1;
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            sub->paused = 0;
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub->link_mask & 8)) {
            obj->state = obj->state + 1;
        } else {
            if (sub->paused == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->paused = 1;
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            sub->paused = 0;
            Stg_route_aim_point(obj);
            obj->state = 0;
            Cd_enqueue_7_id(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (sub->paused == 0) {
                Sound_queue_command_at(0x17D, &obj->pos);
                sub->paused = 1;
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                u32 wp;
                obj->state = obj->state + 1;
                Moji_start_stage_message(0, 0x18);
                wp = sub->wp;
                dist = Math_distance_3s16_rec(St08_route_segment_origins + wp * 8, St08_route_segment_origins + 0x10 + wp * 8);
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

void Stg_route_actor_hit_on_contact(StgMove *arg0);
extern u8 St08_route_segment_targets[];
/* Per-frame: f44 steps by f4C unless it is already 0x140; f56 drops by 10 per frame, clamped at 0x800 (not touched when it is 0x800); Position_add_rotated_offset(&pos, rec + 0x1C, f56 + 0x800, f44, 0, 0) and Stg_route_actor_hit_on_contact(rec). The distance (Math_distance_3s16_rec) from pos to waypoint St08_route_segment_targets[byte +0xEC] (8-byte entries) is stored at +0xDC; below 0x25D it is recomputed against the previous entry and stored at +0xDC and +0xE0, with f09 = 3, byte +0xED = 0x3C, halfword +0xEA = 0x400 and f44 = 0.
 * Slot 4 of the route actor's mode table St08_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    St08RouteSubCC *sub;
    s32 v;

    sub = &((St08RouteRec *)r)->route;
    if (r->vel_x != 0x140) {
        r->vel_x = r->vel_x + (u16)r->accel_x;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    Position_add_rotated_offset((s16 *)&r->pos, ((StgMotionArr *)r)->fix.values, r->f56 + 0x800, r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)r);
    v = Math_distance_3s16_rec((u8 *)&r->pos, St08_route_segment_targets + sub->wp * 8);
    sub->dist = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St08_route_segment_targets + sub->wp * 8 - 8);
        sub->dist = v;
        sub->prev_dist = v;
        r->f09 = 3;
        sub->wait = 0x3C;
        sub->top_speed = 0x400;
        r->vel_x = 0;
    }
}

void Stage_idx_damage_hit_mask(s32 a, s32 b);
void Sce_flag_set(u32 n);
/* When Contact_probe_actor(rec) returns non-zero: Stage_idx_hit_mask_hp(rec), Stage_idx_damage_hit_mask(result, 0x8000), Sce_flag_set(0x30), Sce_flag_set(0x31C) and Sound_queue_command_at(0x17F, &pos). */
void Stg_route_actor_hit_on_contact(StgMove *mv) {
    s32 hit;

    hit = Contact_probe_actor((u8 *)mv);
    if (hit != 0) {
        Stage_idx_hit_mask_hp(PS1_A(mv)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(hit, 0x8000);
        Sce_flag_set(0x30U);
        Sce_flag_set(0x31CU);
        Sound_queue_command_at(0x17F, &mv->pos);
    }
}

/* Checks the four object words at +0xCC, +0xD0, +0xD4 and +0xD8: when the byte 2 of the object is not 0x33 the matching mask (1, 2, 4, 8) is cleared from the byte at +0xEE.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *rec) {
    if (PS1_P(StgRec, (u32)rec->fCC)->f02 != 0x33) {
        ((St08RouteRec *)rec)->route.link_mask &= 0xFE;
    }
    if (PS1_P(StgRec, (u32)rec->fD0)->f02 != 0x33) {
        ((St08RouteRec *)rec)->route.link_mask &= 0xFD;
    }
    if (PS1_P(StgRec, (u32)rec->fD4)->f02 != 0x33) {
        ((St08RouteRec *)rec)->route.link_mask &= 0xFB;
    }
    if (PS1_P(u8, *(u32 *)((u8 *)rec + 0xD8))[2] != 0x33) { /* PS1-layout: kept, +0xD8 word has only this one reader in st08 (StgRec.fD8 is u8) */
        ((St08RouteRec *)rec)->route.link_mask &= 0xF7;
    }
}

extern u32 St08_facing_actor_handlers[];

/* Per-frame tail: copies 8 bytes from +0x14 to +0x2C, fix to fix2, f28 to f40 and 8 bytes from +0x54 to +0x5C; calls the handler St08_facing_actor_handlers[f08](rec, f28); builds RotMatrixYXZ from the angles at +0x54 into the matrix at +0x8C scaled by 0x200 on each axis; copies 8 bytes from +0x14 to +0xAC. Mask 1 of f00 -> Hit_queue_test(rec, 1, -1, 0x20000008); mask 2 -> Shadow_queue_actor(rec, 0x104, 0x200, 1).
 * Kind 1 of the two-entry kind table St08_route_and_facing_actor_subtypes (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *obj) {
    VECTOR scale;
    MATRIX *m;
    u32 v;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)obj + 0x2C) = *(Bytes8 *)((u8 *)obj + 0x14);
    fx = ((StgMove *)obj)->fix.x;
    fy = ((StgMove *)obj)->fix.y;
    fz = ((StgMove *)obj)->fix.z;
    v = ((StgRec *)obj)->f28;
    ((StgMove *)obj)->fix2.x = fx;
    ((StgMove *)obj)->fix2.y = fy;
    ((StgMove *)obj)->fix2.z = fz;
    ((StgRec *)obj)->f40 = v;
    *(Bytes8 *)((u8 *)obj + 0x5C) = *(Bytes8 *)((u8 *)obj + 0x54);
    PS1_FN(StgFnPA, St08_facing_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj, v);
    m = (MATRIX *)((u8 *)obj + 0x8C);
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54), m);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(m, &scale);
    *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)((u8 *)obj + 0x14);
    if (((StgRec *)obj)->f00 & 1) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x20000008U);
    }
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x104, 0x200, 1);
    }
}

/* Model-actor view of a StgRec (offsets in the comments; all fields >= 3 readers in st08):
 *   rot (+0x54): Stg_facing_actor_run, Stg_fx_matrix_build, St08_build_thrown_object_matrix, Stg_route_actor_init
 *   mtx (+0x8C): Stg_facing_actor_run, Stg_fx_matrix_build, St08_build_thrown_object_matrix, Stg_route_actor_init
 *   fAC (+0xAC): Stg_facing_actor_run, Stg_facing_actor_init, Stg_fx_matrix_build, St08_build_thrown_object_matrix, Stg_route_actor_init
 *   hit_flags (+0xBC): Stg_react_with_periodic_effect, St08_step_struck_object_flight, Stg_step_trial_thrown_object */
typedef struct {
    u8 pad00[0x54];
    SVECTOR rot;    /* 0x54 */
    u8 pad5C[0x30];
    MATRIX mtx;     /* 0x8C */
    StgPos fAC;     /* 0xAC */
    u8 padB4[0x8];
    u32 hit_flags;  /* 0xBC */
} St08ModelRec;
PS1_LAYOUT(St08ModelRec, 0xC0);

extern u8 St08_route_and_facing_collision_bounds[];
extern u8 St08_route_and_facing_reach_box[];
/* The same function as st05's Stg_facing_actor_init (identical asm: tools/families.py). */
/* Set-up: keeps pos at +0xAC, clears the rotation and motion words, sets f00 mask 0x06, calls Table_lookup_entry_stage, points f78/f10 at
 * St08_route_and_facing_collision_bounds/St08_route_and_facing_reach_box and starts at f08 3 when f0D is set, else 1.
 * Slot 0 of the facing actor's f08 table St08_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request). */
void Stg_facing_actor_init(StgRec *rec, u32 unused) {
    /* the four clears at +0x44, +0x48, +0x64, +0x74 are word stores over the halfword/byte fields; narrower stores covering the same bytes grow the function 184 -> 200 bytes */
    ((St08ModelRec *)rec)->fAC = rec->pos;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->f78 = (s32)PS1_A(St08_route_and_facing_collision_bounds);
    rec->f10 = (s32)PS1_A(St08_route_and_facing_reach_box);
    if (rec->f0D != 0) {
        rec->f08 = 3;
    } else {
        rec->f08 = 1;
    }
    rec->state = 0;
    rec->fB4 = 0x808080;
}

extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, Player_post_request is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj, u32 unused_arg) { /* unused_arg is unused: the handler table calls it with a second argument */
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

/* State byte. 0: state = 1, clears the words at +0x44 and +0x48 and falls into 1. 1: when player f184 is this record it calls Player_post_request(&pos, 0, 0, f0C) and state++ (the case returns either way). 2: when D_800987B0[0] is 0 state = 1.
 * Slot 3 of the facing actor's f08 table (the second entry of St08_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
void Stg_facing_actor_select_request(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 st = rec->state; /* a byte: as u32 or s32 the match breaks (9 differing lines) */
    s32 st32 = st;

    switch (st32) {
    case 0:
        rec->state = st + 1;
        STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
        STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            Player_post_request((s32)PS1_A(&rec->pos), 0, 0, rec->f0C);
            rec->state = rec->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            rec->state = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St08_defer_record_10C_free_BC9C(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Copies 8 bytes from +0x14 to +0xAC and builds RotMatrixYXZ from the angles at +0x54 into the matrix at +0x8C, scaled by factor on each axis. */
void Stg_fx_matrix_build(StgFx *fx, s16 factor) {
    VECTOR scale;
    MATRIX *m;

    ((St08ModelRec *)(StgRec *)fx)->fAC = ((StgRec *)fx)->pos;
    m = &((St08ModelRec *)(StgRec *)fx)->mtx;
    RotMatrixYXZ(&((St08ModelRec *)(StgRec *)fx)->rot, m);
    scale.vx = factor;
    scale.vy = factor;
    scale.vz = factor;
    ScaleMatrix(m, &scale);
}


/* Copies 8 bytes from +0x14 to a local and calls Nearobj_append_single(&local, 0x1E, 0, 0x8000, f01, rec + 0xBC, 0x0C800000, 0x800000, 0x80), then clears the word at +0xBC. */
void St08_add_struck_object_near_entry(StgRec *r) {
    Bytes8 buf;

    /* PS1-layout: +0x14, +0xBC */
    buf = *(Bytes8 *)((u8 *)r + 0x14);
    Nearobj_append_single((u8 *)&buf, 0x1E, 0, 0x8000, r->f01, (u8 *)r + 0xBC, 0x0C800000, 0x800000, 0x80);
    STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
}

/* Init: pos = (0x1F4, -0x10, -0xA0), f03 = 0, clears the words at +0x64 and +0x74 and the rot.x/rot.z words, ang.x, ang.y and f70; ORs mask 6 into f00; fix and fix2 = pos << 16 per axis; pos2 = pos, rot2 = rot; fB4 = 0x808080; Stg_fx_matrix_build(rec, 0x200), Table_lookup_entry_stage(rec, NULL), clears the word at +0xBC and f08++. */
void St08_init_struck_object(StgRec *r) {
    StgMove *m = (StgMove *)r;

    m->pos.x = 0x1F4;
    m->pos.y = -0x10;
    m->pos.z = -0xA0;
    r->f03 = 0;
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_HALF_PAIR(m->rot.x, m->rot.y, 0, 0);
    STG_SET_HALF_PAIR(m->rot.z, m->rot.w, 0, 0);
    m->ang.x = 0;
    m->ang.y = 0;
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0); /* the repeated zero store stays for the match, removing the second one changes three lines */
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->f00 |= 6;
    m->fix.x = m->fix2.x = (u32)(s32)m->pos.x << 0x10; /* the copy is stored first; the x, z, y component order is the original's, any other order changes six lines */
    m->fix.z = m->fix2.z = (u32)(s32)m->pos.z << 0x10;
    m->fix.y = m->fix2.y = (u32)(s32)m->pos.y << 0x10;
    m->pos2 = m->pos;
    m->rot2 = m->rot;
    r->fB4 = 0x808080;
    Stg_fx_matrix_build((StgFx *)r, 0x200);
    Table_lookup_entry_stage((u8 *)r, NULL);
    STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
    r->f08 += 1;
}

extern u8 D_800C4C53;
extern s32 D_800C4C58;

/* The twin of Stg_react_or_slide_actor for this record (hit word at +0xBC, state
 * f08): on a hit, sound 0x160 and the D_800C4C58 count; every fifth count spawns
 * a Pool_take_class20_actor record (kind 8), the others a Pool_take_class60_actor one (kind 0x21).
 * Otherwise slide pos.x down by 0x14 to 0 (f58 -= 0x100). Then matrix and draw. */
void Stg_react_with_periodic_effect(StgRec *rec) {
    s32 *count;
    s32 bearing;
    u8 *spark;
    u8 *spark2;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    if (((St08ModelRec *)rec)->hit_flags & 0x20000000) {
        Sound_queue_command_at(0x160, &((StgMove *)rec)->pos);
        count = &D_800C4C58;
        /* add modulo 32 bits as the MIPS addiu does */
        *count = (s32)((u32)*count + 1u);
        if (*count % 5 == 0) {
            spark = Pool_take_class20_actor();
            if (spark != NULL) {
                ((StgRec *)spark)->f00 = 1;
                ((StgRec *)spark)->f02 = 8;
                ((StgRec *)spark)->f08 = 1;
            }
        } else {
            spark2 = Pool_take_class60_actor(); /* a second local; with one shared pointer 4 lines differ (score 20) */
            if (spark2 != NULL) {
                ((StgRec *)spark2)->f00 = 1;
                ((StgRec *)spark2)->f02 = 0x21;
            }
        }
        D_800C4C53 = 0;
        bearing = Bearing_between_svec((SVECTOR *)&((StgMove *)rec)->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos);
        rec->vel_x = (u32)(rsin(bearing) * 0x19) >> 0xB;
        rec->vel_y = -0x10;
        rec->vel_z = (u32)(rcos(bearing) * 0xF) >> 9;
        rec->f08 += 1;
    } else if (((StgMove *)rec)->pos.x > 0) {
        rec->rot_z = rec->rot_z - 0x100;
        ((StgMove *)rec)->pos.x = ((StgMove *)rec)->pos.x - 0x14;
    } else {
        ((StgMove *)rec)->pos.x = 0;
    }
    ((StgMove *)rec)->fix.x = (u32)(s32)((StgMove *)rec)->pos.x << 0x10;
    ((StgMove *)rec)->fix.z = (u32)(s32)((StgMove *)rec)->pos.z << 0x10; /* z before y (Q3); in x, y, z order 4 lines differ (score 20) */
    ((StgMove *)rec)->fix.y = (u32)(s32)((StgMove *)rec)->pos.y << 0x10;
    Stg_fx_matrix_build((StgFx *)rec, 0x200);
    St08_add_struck_object_near_entry(rec);
    Shadow_queue_actor((u8 *)rec, 0x28, 0x200, 0);
}

/* Per frame: pos2, fix2 and rot2 take the old pos, fix and rot; pos += (f44, f46, f48); f54 -=
 * 0x100; f1C, f20, f24 = pos x, y, z << 16. When pos.z >= 0x400 or the word at +0xBC has mask
 * 0x04000000 set, calls Sound_queue_command_at(0x162 if that mask is set, else 0x161, &pos), sets f44 to
 * -0x50 (if it was negative) or 0x50, f48 = 0, f46 = -0x3C and f08++; otherwise calls
 * St08_add_struck_object_near_entry(rec). Always ends with Stg_fx_matrix_build(rec, 0x200) and Shadow_queue_actor(rec, 0x28,
 * 0x200, 0). */
void St08_step_struck_object_flight(StgRec *r) {
    StgMove *m = (StgMove *)r;
    s32 id;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    r->pos.x += r->vel_x;
    r->pos.y += r->vel_y;
    r->pos.z += r->vel_z;
    r->rot_x -= 0x100;
    r->f1C = (u32)(s32)r->pos.x << 0x10;
    r->f20 = (u32)(s32)r->pos.y << 0x10;
    r->f24 = (u32)(s32)r->pos.z << 0x10; /* formlint: reread `r->pos.z` x2 cached in a new local of the field's own type would give 6 differing lines, 388 -> 384 B */
    if (r->pos.z >= 0x400 || (((St08ModelRec *)r)->hit_flags & 0x04000000)) {
        id = 0x161;
        if (((St08ModelRec *)r)->hit_flags & 0x04000000) {
            id = 0x162;
        }
        Sound_queue_command_at(id, &r->pos);
        if (r->vel_x < 0) { /* the store in each arm: a shared local holds the value in another register and hoists the f08 load */
            r->vel_x = -0x50;
        } else {
            r->vel_x = 0x50;
        }
        r->vel_z = 0;
        r->vel_y = -0x3C;
        r->f08 += 1;
    } else {
        St08_add_struck_object_near_entry(r);
    }
    Stg_fx_matrix_build((StgFx *)r, 0x200);
    Shadow_queue_actor((u8 *)r, 0x28, 0x200, 0);
}

/* Saves the previous pose and integrates the velocity set by the preceding state.
 * Releases the object below Y = -599, otherwise updates its transform and draws it.
 * Rereading pos.y preserves 276 bytes. A cached s16 changes 23 lines and emits 272. */
void Stg_step_launched_scene_object(StgRec *obj) {
    StgMove *motion = (StgMove *)obj;

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    obj->pos.x += obj->vel_x;
    obj->pos.y += obj->vel_y;
    obj->pos.z += obj->vel_z;
    motion->fix.x = (u32)(s32)obj->pos.x << 0x10;
    motion->fix.y = (u32)(s32)obj->pos.y << 0x10; /* NEEDED: caching pos.y changes 23 lines, 276 -> 272 B. */
    motion->fix.z = (u32)(s32)obj->pos.z << 0x10;
    if (obj->pos.y < -0x257) {
        Pool_defer_class60_free((u8 *)obj);
        return;
    }
    Stg_fx_matrix_build((StgFx *)obj, 0x200);
    Shadow_queue_actor((u8 *)obj, 0x28, 0x200, 0);
}

extern u32 St08_struck_object_handlers[];
void Pool_defer_class60_free(u8 *arg0);

/* Frees the record with Pool_defer_class60_free when SCENE_STATE_BYTE is 0xB; otherwise calls the handler St08_struck_object_handlers[f08](rec). */
void Stg_run_scene_object_until_phase_B_b(ObjHdr *h) {
    if (SCENE_STATE_BYTE == 0xB) {
        Pool_defer_class60_free((u8 *)h);
        return;
    }
    PS1_FN(StgFn, St08_struck_object_handlers[((StgRec *)h)->f08])((StgRec *)h);
}

/* Copies 8 bytes from +0x14 to +0xAC and builds RotMatrixYXZ from the angles at +0x54 into the matrix at +0x8C, scaled on each axis by sc[f0D] (sc = 0x300, 0x240, 0x180). */
void St08_build_thrown_object_matrix(StgRec *r) {
    s16 sc[3] = {0x300, 0x240, 0x180};
    VECTOR v;
    MATRIX *m;

    ((St08ModelRec *)r)->fAC = r->pos;
    m = &((St08ModelRec *)r)->mtx;
    RotMatrixYXZ(&((St08ModelRec *)r)->rot, m);
    v.vx = sc[r->f0D]; /* arg0->f0D is read three times: cached in a local it is 13 differing lines, 212 -> 180 B */
    v.vy = sc[r->f0D];
    v.vz = sc[r->f0D];
    ScaleMatrix(m, &v);
}

/* The two bytes the original's rodata carries after the 6-byte initialiser of sc (the word's tail): emitted here, right behind it. */
const u16 D_801001DE = 0x673A;

/* Copies 8 bytes from +0x14 to a local and calls Nearobj_append_single(&local, 0x78 - f0D * 0x1E, 0, 0x8000, f01, rec + 0xBC, 0x04880000, 0x800000, 0x80), then clears the word at +0xBC. */
void St08_add_thrown_object_near_entry(StgRec *r) {
    u8 buf[8];

    /* PS1-layout: +0x14, +0xBC */
    *(StgBytes8 *)buf = *(StgBytes8 *)((u8 *)r + 0x14);
    Nearobj_append_single(buf, 0x78 - r->f0D * 0x1E, 0, 0x8000, r->f01, (u8 *)r + 0xBC, 0x04880000, 0x800000, 0x80);
    STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
}

/* Spawns a second type-0x26 object at the source position with the updated
 * size. Launches it on the opposite side with a randomized speed. */
void Stg_spawn_trial_split_object(StgRec *source, s32 bearing) {
    StgRec *spawn;
    s32 heading;

    spawn = (StgRec *)Pool_take_class60_actor();
    if (spawn != NULL) {
        spawn->f00 = 1;
        spawn->f02 = 0x26;
        spawn->f0C = source->f0C;
        spawn->f0D = source->f0D;
        spawn->f0E = 1;
        spawn->f0F = source->f0F;
        spawn->pos = source->pos;
        if (spawn->f0C != 0) {
            spawn->fCC = (rand() & 3) * 10 + 100;
        } else {
            spawn->fCC = (rand() & 3) * 10 + 50;
        }
        heading = bearing - 0x400;
        spawn->vel_x = (u32)(rsin(heading) * spawn->fCC) >> 12;
        spawn->vel_z = (u32)(rcos(heading) * spawn->fCC) >> 12;
    }
}

void St08_build_thrown_object_matrix(StgRec *arg0);
extern u8 D_801140D0[];

/* Sets the starting orientation and fixed-point position.
 * Selects the configuration row, registers the variant's model
 * and finishes the thrown object's motion setup. */
void St08_init_trial_thrown_object(StgRec *thrown, u8 *unused_arg) { /* unused_arg is unused: the handler table St08_trial_thrown_object_handlers calls it with a second argument */
    StgMove *motion = (StgMove *)thrown;

    STG_SET_HALF_PAIR(thrown->f64, thrown->f66, 0, 0);
    STG_SET_HALF_PAIR(motion->rot.x, motion->rot.y, 0, 0);
    STG_SET_HALF_PAIR(motion->rot.z, motion->rot.w, 0, 0);
    STG_SET_HALF_PAIR(thrown->f64, thrown->f66, 0, 0); /* the repeated zero store stays for the match, removing the second one changes four lines */
    STG_SET_BYTE_QUAD(thrown->f70, thrown->f71, thrown->f72, thrown->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(thrown->f74, thrown->f75, thrown->f76, thrown->f77, 0, 0, 0, 0);
    thrown->f56 = 0x400;
    thrown->f00 |= 6;
    motion->pos2 = motion->pos;
    thrown->accel_y = 0x10;
    thrown->vel_y = 0;
    thrown->accel_x = 0;
    thrown->f50 = 0;
    thrown->fB4 = 0x808080;
    /* each copy (fix2) is stored before the current value and the components go x, z, y, as in the original: any other order changes six lines */
    motion->fix.x = motion->fix2.x = (u32)(s32)thrown->pos.x << 0x10;
    motion->fix.z = motion->fix2.z = (u32)(s32)thrown->pos.z << 0x10;
    motion->fix.y = motion->fix2.y = (u32)(s32)thrown->pos.y << 0x10;
    thrown->f78 = PS1_A(D_801140D0) + thrown->f0D * 0xC;
    St08_build_thrown_object_matrix(thrown);
    thrown->f03 = thrown->f0C * 4;
    Table_lookup_entry_stage((u8 *)thrown, &thrown->f03);
    St08_add_thrown_object_near_entry(thrown);
    thrown->f08 += 1;
}

/* Steps a thrown trial object in St08_trial_thrown_object_handlers[1]. Animates and steers toward the player or the saved point at +0xC4.
 * A split cue either spawns a second object or updates the near object and frees the throw. Otherwise the throw
 * keeps moving under gravity and bounces on collision. */
void Stg_step_trial_thrown_object(StgRec *thrown, u8 *near_obj) {
    u32 flags;
    s32 bearing;
    s32 hit;

    ((StgMove *)thrown)->pos2 = thrown->pos;
    ((StgMove *)thrown)->fix2 = ((StgMove *)thrown)->fix;
    ((StgMove *)thrown)->rot2 = ((StgMove *)thrown)->rot;
    if ((s8)thrown->f0E != 0 && (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3) == 0) {
        thrown->f03++;
        if (thrown->f03 > thrown->f0C * 4 + 3) {
            thrown->f03 = thrown->f0C * 4;
            thrown->f0E = 0;
        }
        Table_lookup_entry_stage((u8 *)thrown, &thrown->f03);
    }
    flags = ((St08ModelRec *)thrown)->hit_flags;
    if (flags & 0x20000000) {
        thrown->fCC = (rand() & 3) * 10 + 300;
        bearing = Bearing_between_svec((SVECTOR *)&thrown->pos, (SVECTOR *)Player_work_pos);
        thrown->vel_x = (u32)(rsin(bearing) * thrown->fCC) >> 12;
        thrown->vel_z = (u32)(rcos(bearing) * thrown->fCC) >> 12;
        thrown->f0E = 1;
    } else if (flags & 0x02000000) {
        bearing = Bearing_between_svec((SVECTOR *)&thrown->pos, (SVECTOR *)Player_work_pos);
        thrown->vel_x = (u32)(rsin(bearing) * thrown->fCC) >> 12;
        thrown->vel_z = (u32)(rcos(bearing) * thrown->fCC) >> 12;
        thrown->f0E = 1;
    } else if (flags & 0x08000000) {
        if (thrown->f0C != 0) {
            Sound_queue_command_at(0x16B, &thrown->pos);
        } else {
            Sound_queue_command_at(0x16C, &thrown->pos);
        }
        if (thrown->f0D == 2) {
            if (thrown->f0C != 0) {
                ((StgRec *)near_obj)->f0C += 1;
            } else {
                *(s32 *)(near_obj + 0x48) += 0x1E; /* PS1-layout */
                Moji_start_stage_message(4, 0x2C);
            }
            Pool_defer_class60_free((u8 *)thrown);
            return;
        }
        thrown->f0D++;
        thrown->f0E = 1;
        thrown->f78 = PS1_A(D_801140D0) + thrown->f0D * 0xC;
        bearing = Bearing_between_svec((SVECTOR *)&thrown->pos, (SVECTOR *)Player_work_pos);
        thrown->vel_x = (u32)(rsin(bearing + 0x400) * thrown->fCC) >> 12;
        thrown->vel_z = (u32)(rcos(bearing + 0x400) * thrown->fCC) >> 12;
        Stg_spawn_trial_split_object(thrown, bearing);
    } else if (flags & 0x04000000) {
        bearing = Bearing_between_svec((SVECTOR *)&thrown->pos, (SVECTOR *)((u8 *)thrown + 0xC4)); /* PS1-layout */
        thrown->vel_x = (u32)(rsin(bearing) * thrown->fCC) >> 12;
        thrown->vel_z = (u32)(rcos(bearing) * thrown->fCC) >> 12;
        thrown->f0E = 1;
    }
    thrown->f56 = (thrown->f56 + 8) & 0xFFF;
    thrown->vel_y += thrown->accel_y;
    ((StgMove *)thrown)->fix.x = (s32)((u32)((StgMove *)thrown)->fix.x + ((u32)(s32)thrown->vel_x << 12));
    ((StgMove *)thrown)->fix.z = (s32)((u32)((StgMove *)thrown)->fix.z + ((u32)(s32)thrown->vel_z << 12));
    ((StgMove *)thrown)->fix.y = (s32)((u32)((StgMove *)thrown)->fix.y + ((u32)(s32)thrown->vel_y << 12));
    Math_round_fixed_to_s16(((StgMotionArr *)thrown)->fix.values, ((StgMotionArr *)thrown)->pos.values);
    hit = Contact_move_actor((u8 *)thrown);
    if (hit != 0) {
        thrown->f0E = 1;
        Contact_reflect_speed((SVECTOR *)((u8 *)thrown + 0x44), hit); /* PS1-layout */
    }
    St08_build_thrown_object_matrix(thrown);
    St08_add_thrown_object_near_entry(thrown);
    Shadow_queue_actor((u8 *)thrown, 0x64 - thrown->f0D * 20, 0x200, 0);
}

extern u32 St08_trial_thrown_object_handlers[];

/* A handler of the table St08_trial_thrown_object_handlers: the record and the object of its near-object id (Nearobj_lookup_id). */
typedef void StgObjFn(StgRec *, u8 *);

/* ObjCallR handler (objhdr.h): no result. */
void St08_run_trial_thrown_object(ObjHdr *h) {
    PS1_FN(StgObjFn, St08_trial_thrown_object_handlers[((StgRec *)h)->f08])((StgRec *)h, Nearobj_lookup_id(((StgRec *)h)->f0F));
}

extern u32 St08_tile_cube_handlers[];

/* Dispatch the tile cube by f08. The state table waits on the event flag
 * and switches between the flattened and restored tile shapes. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_tile_cube_handlers[obj->f08])(obj);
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
/* Init: ORs mask 6 into f00, Table_lookup_entry_stage(rec, rec + 3), sets the five words at +0x18 (the 3x3 matrix) to 0x1000, 0, 0x1000, 0, 0x1000 and rotates it with RotMatrixY(f0C << 10), f40 = 0x808080, f08++, f44 = Model_table_entry(f14, 0x10000). Then, by f03 (0 to 3), stores eight constant words into the table entry at f44 (offsets 0x0, 0x4, 0xC, 0x10, 0x18, 0x1C, 0x24, 0x28).
 * Slot 0 of the tile cube's seven-entry handler table St08_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *r) {
    St05Cube *o = (St05Cube *)r;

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
/* When Map_cell_tile of the record's f38 position equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is non-zero: f0B = 0x18 and f08++.
 * Slot 1 of the tile cube's handler table St08_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *r) {
    s32 a = Map_cell_tile((s16 *)&r->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        r->f0B = 0x18;
        r->f08 = r->f08 + 1;
    }
}

/* The record Stg_tile_cube_flatten and Stg_tile_cube_restore fade (PS1-layout): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of four 12-byte entries. */
typedef struct {
    u8 pad00[8];
    u8 mode;
    u8 pad09[2];
    u8 height_step;
    s8 quarter;
    u8 pad0D[0x18 - 0xD];
    u32 m0;
    u32 m1;
    u32 m2;
    u32 m3;
    u32 m4;
    u8 pad2C[0x44 - 0x2C];
    u32 model_entry;
} St05Fade;
PS1_LAYOUT(St05Fade, 0x48);
/* One 16-byte table of four rows (stride 4); the original object names each column as its own symbol (the matching form: one base plus an offset compiles to other code). */
extern u8 St08_tile_vertex_0_v_offsets[16];
extern u8 St08_tile_vertex_1_v_offsets[15];
extern u8 St08_tile_vertex_2_v_offsets[14];
extern u8 St08_tile_vertex_3_v_offsets[13];
#define FADE ((St05Fade *)rec)
/* While f0B is nonzero it decrements f0B and rebuilds the matrix at +0x18 (m1, m3 = 0; m0, m2,
 * m4 = 0x1000; low halfword of m2 = (f0B << 12) / 24), calls RotMatrixY(f0C << 10, matrix), then
 * adds the column bytes St08_tile_vertex_0_v_offsets, St08_tile_vertex_1_v_offsets, St08_tile_vertex_2_v_offsets and St08_tile_vertex_3_v_offsets (stride 4) to bytes 1,
 * 3, 5, 7 of each of the four 12-byte entries that f44 points to, and returns. When f0B is 0 it
 * does f08++.
 * Slot 2 of the tile cube's handler table St08_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original keeps 16 bytes of locals here (frame 0x30) */
    s32 i;
    s32 j;
    s32 k;
    u8 *e;

    if (FADE->height_step != 0) {
        FADE->height_step--;
        /* matching form: the matrix words are stored as words (halfword stores of the same values change the code) */
        FADE->m1 = 0;
        FADE->m3 = 0;
        FADE->m0 = 0x1000;
        FADE->m2 = 0x1000;
        FADE->m4 = 0x1000;
        *(s16 *)&FADE->m2 = (s32)((u32)FADE->height_step << 12) / 24;
        RotMatrixY((s32)((u32)(s32)FADE->quarter << 10), (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
        i = 0;
        k = 0;
        j = 0;
        /* three counters (entry count, byte offset 12 * i, column offset 4 * i) kept apart: a for loop strength-reduces the table reads into one pointer */
        do {
            /* PS1-layout: e[1], e[3], e[5], e[7] are the four colour bytes of the 12-byte entry */
            e = PS1_P(u8, FADE->model_entry) + j;
            e[1] = e[1] + St08_tile_vertex_0_v_offsets[k];
            i++;
            e[3] = e[3] + St08_tile_vertex_1_v_offsets[k];
            j += 12;
            e[5] = e[5] + St08_tile_vertex_2_v_offsets[k];
            e[7] = e[7] + St08_tile_vertex_3_v_offsets[k];
            k += 4;
        } while (i < 4);
        return;
    }
    FADE->mode++;
}

/* When Map_cell_tile of the record's f38 position equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is zero: f0B = 0 and f08++.
 * Slot 3 of the tile cube's handler table St08_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *r) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&r->f38);
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        r->f0B = 0;
        r->f08 =  (r->f08 + 1);
    }
}

/* While f0B is below 0x18: f0B++, the five matrix words at +0x18 are set to 0x1000, 0, 0x1000, 0, 0x1000, the halfword at +0x20 to (f0B << 12) / 24, and RotMatrixY(f0C << 10) rotates it. Then for the four 12-byte entries of the table at f44 the bytes +1, +3, +5 and +7 each drop by the matching byte of St08_tile_vertex_0_v_offsets/9/A/B (stride 4). When f0B has reached 0x18, f08 = 1.
 * Slot 4 of the tile cube's handler table St08_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original keeps 16 bytes of locals here (frame 0x30) */
    s32 i;
    s32 j;
    s32 k;
    u8 *e;

    if (FADE->height_step < 0x18U) {
        FADE->height_step++;
        /* matching form: the matrix words are stored as words (halfword stores of the same values change the code) */
        FADE->m1 = 0;
        FADE->m3 = 0;
        FADE->m0 = 0x1000;
        FADE->m2 = 0x1000;
        FADE->m4 = 0x1000;
        *(s16 *)&FADE->m2 = (s32)((u32)FADE->height_step << 12) / 24;
        RotMatrixY((s32)((u32)(s32)FADE->quarter << 10), (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
        i = 0;
        k = 0;
        j = 0;
        /* three counters (entry count, byte offset 12 * i, column offset 4 * i) kept apart: a for loop strength-reduces the table reads into one pointer */
        do {
            /* PS1-layout: e[1], e[3], e[5], e[7] are the four colour bytes of the 12-byte entry */
            e = PS1_P(u8, FADE->model_entry) + j;
            e[1] = e[1] - St08_tile_vertex_0_v_offsets[k];
            i++;
            e[3] = e[3] - St08_tile_vertex_1_v_offsets[k];
            j += 12;
            e[5] = e[5] - St08_tile_vertex_2_v_offsets[k];
            e[7] = e[7] - St08_tile_vertex_3_v_offsets[k];
            k += 4;
        } while (i < 4);
        return;
    }
    FADE->mode = 1;
}

/* Slot 5 of the tile cube table St08_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_5(StgRec *r) {}

/* Slot 6 of the tile cube table St08_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_6(StgRec *r) {}

extern u32 St08_event_object_handlers[];

/* Calls Hit_queue_test(rec, 7, 0, 0) and the handler St08_event_object_handlers[f08](rec); copies 8 bytes from +0x38 to a local, lowers its halfword at byte 2 by 0x50, calls Nearobj_append_single(&local, 0x64, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80) and clears the word at +0x48. */
void Stg_step_and_queue_near_entry(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    u8 buf[8];

    Hit_queue_test((u8 *)rec, 7, 0, 0U);
    PS1_FN(StgFn, St08_event_object_handlers[rec->f08])(rec);
    *(StgBytes8 *)buf = *(StgBytes8 *)((u8 *)rec + 0x38);
    *(u16 *)&buf[2] -= 0x50;
    Nearobj_append_single(buf, 0x64, 0, 0x8000, rec->f01, (u8 *)rec + 0x48, 0x04000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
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
    u32 reach_box;      /* 0x10, the PS1 address of D_80137674 / D_801376B4 */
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
#define ORB ((St05Orb *)rec)
extern u8 D_80114144[];
void Pool_defer_classE0_free(u8 *arg0);
/* Init: ORs mask 6 into f00, Table_lookup_entry_stage(rec, rec + 3), the eight words at +0x18 are 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 and RotMatrixY((f03 & 3) << 10) rotates them; f40 = 0x808080, f10 = the PS1 address of D_80114144, f48 = f4C = 0, f09 = f0A = f0C = 0, f0F = 0x28, f08++. In stage 0x105, with t = f0D * 4: Sce_flag_test(t + 0x681) frees the record (Pool_defer_classE0_free); else Sce_flag_test(t + 0x682) ORs 2 into f0C, adds 4 to f03 and repeats Table_lookup_entry_stage(rec, rec + 3); else Sce_flag_test(t + 0x683) ORs 1 into f0C. */
void Stg_event_object_init(StgRec *rec) {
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
    ORB->reach_box = PS1_A(D_80114144);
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
#undef ORB

#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
u8 Stg_player_in_reach(StgRec *arg0, StgRec *pl);
s32 Stg_selected_react(StgRec *arg0);
/* When Stg_player_in_reach(rec, player) is non-zero: f08++ if Stg_selected_react(rec) is non-zero, and when the word at +0x48 has mask 0x20000000, f09 = 3, state = 0 and f08++. Independently, when the word at +0x48 is negative: f09 = 3, state = 0x1E, f0C |= 8, f08++. */
void Stg_event_object_wait_trigger(StgRec *r) {
    if (Stg_player_in_reach(r, (StgRec *)Player_work) != 0) {
        if (Stg_selected_react(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        if ((W48(r) & 0x20000000) != 0) {
            r->f09 = 3;
            r->state = 0;
            r->f08 = r->f08 + 1;
        }
    }
    if (W48(r) < 0) {
        r->f09 = 3;
        r->state = 0x1E;
        r->f0C |= 8;
        r->f08++;
    }
}

extern u32 St08_event_object_mode_handlers[];

/* Slot 2 of the event object's state table, after Stg_event_object_init and Stg_event_object_wait_trigger: runs the
 * event kind's handler from St08_event_object_mode_handlers by the record's f09 (0 and 1 Stg_message_event_step, 2 Stg_paid_heal_event_step,
 * 3 Stg_chance_event_step), with the record as its argument. */
void Stg_event_object_run(StgRec *obj) {
    PS1_FN(StgFn, St08_event_object_mode_handlers[obj->f09])(obj);
}

extern s32 Moji_script_table[];
/* The same function as st05's Stg_message_event_step (identical asm: tools/families.py). */
/* Holds the player (f09 0x10) and calls Moji_start_slot_message with Moji_script_table[f0B]; once D_80098A58 mask 0x08000000 is clear and
 * Camera_is_blending() is 0, releases the player and sets f08 1. Player f09 0xB or 0xC aborts it (Moji_work_stop_all). */
void Stg_message_event_step(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (r->state) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        r->state = r->state + 1;
        break;
    case 1:
        Moji_start_slot_message(0, Moji_script_table[r->f0B], -1);
        r->state = r->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            r->state = r->state + 1;
        }
        break;
    case 3:
        if (Camera_is_blending() == 0) {
            pl->f184 = 0;
            pl->f09 = 0;
            pl->f0A = 0;
            r->f08 = 1;
            r->f09 = 0;
            r->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0;
    }
}

s32 Moji_start_slot_message(s32, u32, s32);
void Player_change_life(s32, s32);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 D_8008CE00;
extern u32 D_8008CE04;
extern u32 D_8008CE08;
extern u32 D_8008CE3C;

/* The paid heal event: shows the message Moji_script_table[f0B]; when the low byte of D_80098A58 (the choice) is 0,
 * Game_zenny_cannot_pay(-0xA) < 0 (too few zenny) shows D_8008CE08, otherwise Game_zenny_add(-0xA, 0, 0) pays 10 zenny and
 * case 8 calls Player_change_life(pl->life_max, 0), which refills the life to life_max, and Stg_flag_681_set(f0D, 2).
 * State machine on the player (Player_work: f09 is set with byte +0xA = 0 in cases 0, 4, 8, 10 and 21). 0: f09 = 0x10. 1: Moji_start_slot_message(0, Moji_script_table[f0B], -1). 2: once D_80098A58 mask 0x08000000 is clear, state 3 if its low byte is 0, else 0x14. 3: Game_zenny_cannot_pay(-0xA) < 0 -> Moji_start_slot_message(0, D_8008CE08, -1) and state 0x14; else Game_zenny_add(-0xA, 0, 0), f0E = 0x10. 4: f09 = 0x11. 5: when player fA7 < 0, f0E = 0x10. 6: counts f0E down, then Sound_queue_command_at(0x13E, &f38) and f0E = 0x10. 7: counts f0E down, then Moji_start_slot_message(0, D_8008CE00, -1). 8: when the mask is clear: f09 = 0x14, Moji_start_slot_message(0, D_8008CE04, -1), Sound_queue_command_at(0x13F, &f38), Player_change_life(player fB0, 0), f0C |= 1, Stg_flag_681_set(f0D, 2). 9: waits for fA7 < 0. 10: when the mask is clear: Moji_start_slot_message(0, D_8008CE3C, -1), f09 = 0x13. 11: mask clear and fA7 < 0 -> state 0x14. 12 to 19 do nothing. 20: waits for the mask to clear. 21: when Camera_is_blending() is 0: player f09 = 0 and f184 = 0, f08 = 1, f09 = 0, state = 0. Any other state does nothing. After the switch, when player f09 is 0xB or 0xC: Moji_work_stop_all(), f184 = 0, f08 = 1, f09 = 0, state = 0. */
void Stg_paid_heal_event_step(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (r->state) {
    case 0:
        pl->f09 = 0x10;
        pl->f0A = 0;
        r->state++;
        break;
    case 1:
        Moji_start_slot_message(0, Moji_script_table[r->f0B], -1);
        r->state++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(D_80098A58 & 0xFF)) {
                r->state++;
            } else {
                r->state = 0x14;
            }
        }
        break;
    case 3:
        if (Game_zenny_cannot_pay(-0xA) < 0) {
            Moji_start_slot_message(0, D_8008CE08, -1);
            r->state = 0x14;
        } else {
            Game_zenny_add(-0xA, 0, 0);
            r->f0E = 0x10;
            r->state++;
        }
        break;
    case 4:
        pl->f09 = 0x11;
        pl->f0A = 0;
        r->state++;
        break;
    case 5:
        if (pl->fA7 < 0) {
            r->f0E = 0x10;
            r->state++;
        }
        break;
    case 6:
        if (*(s8 *)&r->f0E == 0) {
            Sound_queue_command_at(0x13E, &r->f38);
            r->f0E = 0x10;
            r->state++;
        } else {
            r->f0E = *(s8 *)&r->f0E - 1;
        }
        break;
    case 7:
        if (*(s8 *)&r->f0E != 0) {
            r->f0E = *(s8 *)&r->f0E - 1;
        } else {
            Moji_start_slot_message(0, D_8008CE00, -1);
            r->state++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            pl->f0A = 0;
            Moji_start_slot_message(0, D_8008CE04, -1);
            Sound_queue_command_at(0x13F, &r->f38);
            Player_change_life(pl->life_max, 0);
            r->f0C |= 1;
            Stg_flag_681_set((u8)r->f0D, 2);
            r->state++;
        }
        break;
    case 9:
        if (pl->fA7 < 0) {
            r->state++;
        }
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            pl->f0A = 0;
            r->state++;
        }
        break;
    case 11:
        if (!(D_80098A58 & 0x08000000) && pl->fA7 < 0) {
            r->state = 0x14;
        }
        break;
    case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        break;
    case 20:
        if (!(D_80098A58 & 0x08000000)) {
            r->state++;
        }
        break;
    case 21:
        if (Camera_is_blending() == 0) {
            pl->f09 = 0;
            pl->f0A = 0;
            pl->f184 = 0;
            r->f08 = 1;
            r->f09 = 0;
            r->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0;
    }
}

s32 Actor_has_weapon_action(s8 *);
extern s16 St08_chance_event_x_offsets[4][2];
extern u32 D_8008CE0C;
void Stg_flags_220_advance(void);
/* The same function as st10's Stg_chance_event_step (identical asm: tools/families.py). */
/* Event run once Actor_has_weapon_action holds the player. With f0C mask 0x02 set it spawns a record (Pool_take_small_effect) and calls
 * Scene_add_fade_step(1); otherwise rand() & 1 picks an effect burst (sound 0xA4) or a message scene (sounds 0x13E/0x13F,
 * Moji_start_slot_message) ending in Scene_add_fade_step(0). It then releases the player; f0C mask 0x04 frees the record (Pool_defer_classE0_free).
 * Player f09 0xB or 0xC aborts it (Moji_work_stop_all).
 * Slot 3 of the event object's four-entry handler table St08_event_object_mode_handlers. */
void Stg_chance_event_step(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *p;
    u32 *m;
    StgPos *q;

    switch (r->state) {
    case 0:
        pl->fBD |= 0x40;
        if (Actor_has_weapon_action((s8 *)pl) == 0) {
            pl->f09 = 0x10;
            pl->f0A = 0;
            r->state++;
        }
        break;
    case 1:
        if (r->f0C & 2) {
            r->state = 0x1E;
        } else if (rand() & 1) {
            Stg_flag_681_set(r->f0D, 1);
            r->state = 0x14;
            r->f0C |= 2;
        } else {
            r->f0E = 0x10;
            r->state = 0xA;
        }
        break;
    case 10:
        if ((s8)r->f0E == 0) {
            Sound_queue_command_at(0x13E, &r->f38);
            r->f0E = 0x10;
            r->state++;
        } else {
            r->f0E--;
        }
        break;
    case 11:
        if ((s8)r->f0E != 0) {
            r->f0E--;
        } else {
            Moji_start_slot_message(0, D_8008CE00, -1);
            r->state++;
        }
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            pl->f0A = 0;
            Moji_start_slot_message(0, D_8008CE04, -1);
            Sound_queue_command_at(0x13F, &r->f38);
            Player_change_life(pl->life_max, 0);
            r->state++;
        }
        break;
    case 13:
        if (pl->fA7 < 0) {
            r->state++;
        }
        break;
    case 14:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_add_fade_step(0);
            r->state++;
        }
        break;
    case 15:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            pl->f0A = 0;
            r->state++;
        }
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            pl->f09 = 0x10;
            pl->f0A = 0;
            r->state++;
        }
        break;
    case 17:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            r->state = 0x28;
        }
        break;
    case 20:
        r->f03 += 4;
        Table_lookup_entry_stage((u8 *)r, &r->f03);
        m = ((St05Orb *)r)->m; /* matching form: the MATRIX at 0x18 is cleared with word stores, as the original does; named component stores (with the alignment halfword and the translation words) change 67 listing lines and grow the function from 1408 to 1428 bytes */
        m[0] = 0x1000;
        m[1] = 0;
        m[2] = 0x1000;
        m[3] = 0;
        m[4] = 0x1000;
        m[5] = 0;
        m[6] = 0;
        m[7] = 0;
        RotMatrixY((u32)(r->f03 & 3) << 10, (MATRIX *)m);
        r->f0B = 0;
        r->state++;
        Sound_queue_command_at(0xA4, &r->f38);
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
            q->x = r->f38.x + St08_chance_event_x_offsets[r->f03 & 3][0];
            q->y = r->f38.y - 0xC8;
            q->z = r->f38.z;
            p->f09 = 4;
            r->f0E = 2;
            r->state++;
        }
        break;
    case 22:
        if ((s8)r->f0E != 0) {
            r->f0E--;
        } else if (r->f0B < 8) {
            r->state--;
            r->f0B++;
        } else {
            r->f0B = 0;
            r->state++;
        }
        break;
    case 23:
        Moji_start_slot_message(0, D_8008CE0C, -1);
        r->state++;
        break;
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            r->state = 0x28;
        }
        break;
    case 30:
        p = (StgRec *)Pool_take_small_effect();
        if (p != NULL) {
            p->f00 = 5;
            p->f02 = 0x80;
            p->f03 = 0x41;
            p->f38 = r->f38;
            p->f38.y = r->f38.y - 0x64;
            ((St05Orb *)r)->f44 = (s32)PS1_A(p);
            r->f00 &= 0xFD;
            if (!(r->f0C & 8)) {
                Stg_flags_220_advance();
            }
            Scene_add_fade_step(1);
            r->f0C |= 4;
            Stg_flag_681_set(r->f0D, 0);
            r->state++;
        }
        break;
    case 31:
        p = PS1_P(StgRec, ((St05Orb *)r)->f44);
        if ((s8)p->f00 == 0) {
            r->state = 0x28;
        }
        break;
    case 40:
        if (Camera_is_blending() == 0) {
            if (!(r->f0C & 8)) {
                pl->f09 = 0x10;
                pl->f0A = 2;
                pl->f184 = 0;
                pl->fBD &= 0xBF;
            }
            r->state++;
        }
        break;
    case 41:
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0;
        if (r->f0C & 4) {
            Pool_defer_classE0_free((u8 *)r);
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        pl->fBD &= 0xBF;
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0;
        if (r->f0C & 4) {
            Pool_defer_classE0_free((u8 *)r);
        }
    }
}

/* Returns Bearing_in_opposed_windows_svec(&rec + 0x38, ((f03 << 10) - 0x400) & 0xC00, 0x1FF, &pl->pos, pl->f56, 0x1FF). */
u8 Stg_player_in_reach(StgRec *r, StgRec *pl) {
    return Bearing_in_opposed_windows_svec((SVECTOR *)&r->f38, ((r->f03 << 10) - 0x400) & 0xC00, 0x1FF, (SVECTOR *)&pl->pos, pl->f56, 0x1FF);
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

void Sce_flag_select_in_group(u32 arg0);
/* Steps through the scene flags 0x220 and 0x221: both set -> clears both and calls Sce_flag_select_in_group(0x2E0); only 0x220 set -> clears 0x220 and sets 0x221; otherwise sets 0x220. */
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

/* In stage 0x105 sets scene flag group * 4 + 0x681 + idx (Sce_flag_set). */
void Stg_flag_681_set(u8 group, u8 idx) {
    s32 t;
    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1)) {
        t = group * 4 + 0x681;
        Sce_flag_set(t + idx);
    }
}

extern u32 St08_award_a_handlers[];

/* The per-frame step of the record whose state table starts Stg_award_a_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St08_award_a_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_award_a_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_award_a_handlers[obj->f08])(obj);
}

#define ORB ((St05Orb *)rec)
extern u8 D_80114184[];
/* Init: ORs mask 6 into f00; when f03 is 0, f44 = f3E and f3E = 0. Table_lookup_entry_stage(rec, rec + 3); the eight words at +0x18 are 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 and RotMatrixY(f0F << 6) rotates them; f40 = 0x808080, f10 = the PS1 address of D_80114184, f48 = f4C = 0, f08++. */
void Stg_award_a_init(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_award_b_init, St08_init_y_turned_model_object (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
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
    ORB->reach_box = PS1_A(D_80114184);
    ORB->f48 = 0;
    ORB->near_slots = 0;
    ORB->f08 = ORB->f08 + 1;
}

extern u32 St08_award_a_subtype_handlers[];

/* Calls the handler St08_award_a_subtype_handlers[f03](rec). When f03 is not 2: Hit_queue_test(rec, 7, 0, 0); copies 8 bytes from +0x38 to a local, lowers its halfword at byte 2 by 0x2D, calls Nearobj_append_single(&local, 0x28, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80) and clears the word at +0x48. */
void Stg_award_a_update(StgRec *rec) {
    StgPos query_pos;

    PS1_FN(StgFn, St08_award_a_subtype_handlers[rec->f03])(rec);
    if (rec->f03 != 2) { /* f03 read again: the handler may change it (one cached read: 22 differing lines, 208 -> 212 B) */
        Hit_queue_test((u8 *)rec, 7, 0, 0U);
        /* PS1-layout: +0x48 */
        query_pos = rec->f38;
        query_pos.y -= 0x2D;
        Nearobj_append_single((u8 *)&query_pos, 0x28, 0, 0x8000, rec->f01, (u8 *)rec + 0x48, 0x04000000, 0, 0x80);
        STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    }
}

/* Takes a record from Pool_take_small_effect; when there is one: f00 = 5, f02 = 0x80, f03 = 0x41, f38 = this record's f38 with y lowered by 0x28, and this record is freed with Pool_defer_classE0_free. */
void Stg_award_a_end(StgRec *r) {
    StgRec *p = (StgRec *)Pool_take_small_effect();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = r->f38;
        p->f38.y = r->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)r);
    }
}

extern u32 St08_award_a_mode_handlers[];

/* Kind 0 of award object A (slot 0 of the kind table Stg_award_a_update runs by +3): runs the state by f09 (Stg_award_a_wait, _give, _turn).
 * Runs the state handler of a stage record: calls the function that the table St08_award_a_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_award_a_state_run(StgRec *obj) {
    PS1_FN(StgFn, St08_award_a_mode_handlers[obj->f09])(obj);
}

#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
s32 Stg_award_a_ready(StgRec *arg0);
void Stg_award_a_part_spawn(StgRec *arg0);
/* When D_800B5334 is this record: f09 = 1, state = 0. Otherwise, with w the word at +0x48: mask 0x20000000 set -> f09 = 2 when Stg_award_a_ready(rec) is non-zero, else Stg_award_a_part_spawn(rec) and Sound_queue_command_at(0x13D, &f38); else when w is negative, f09 = 0 and f08++. */
void Stg_award_a_wait(StgRec *r) {
    s32 w;

    if (D_800B5334 == PS1_A(r)) {
        r->f09 = 1;
        r->state = 0;
        return;
    }
    w = W48(r);
    if ((w & 0x20000000) != 0) {
        if ((u8)Stg_award_a_ready(r) != 0) {
            r->f09 = 2;
            return;
        }
        Stg_award_a_part_spawn(r);
        Sound_queue_command_at(0x13D, &r->f38);
        return;
    }
    if (w < 0) {
        r->f09 = 0;
        r->f08 = r->f08 + 1;
    }
}

void Actor_work_clear(u8 *);
/* The same function as st05's Stg_award_a_give (identical asm: tools/families.py). */
/* Takes the player once Actor_end_check allows it; if Stg_award_a_ready then passes, calls Player_post_request or Moji_start_row_message by f0D
 * (mask 0x80 also calls Sce_flag_set). Once D_80098A58 mask 0x08000000 is clear, releases the player and resets. */
void Stg_award_a_give(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    u32 n;
    u32 scaled;

    switch (r->state) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            r->state = r->state + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (Stg_award_a_ready(r) & 0xFF) {
            v = r->f0D;
            if (v == 0) {
                Player_post_request(PS1_A(&r->f38), 2, 0, (s8)r->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | r->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(0, 1, scaled / 10, 0);
                    Sce_flag_set((s8)r->f0C + 0x400);
                } else if ((s8)r->f0E != -1) {
                    Moji_start_row_message(0, 0, r->f0E, 0);
                    Sce_flag_set((s8)r->f0C + 0x400);
                } else {
                    Moji_start_row_message(0, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(0, 2, 0, 0);
        }
        r->state = r->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            r->f09 = 0;
            r->state = 0;
        }
        break;
    }
}

extern u16 St08_award_a_roll_angles[];

/* State machine (cases 0 and 1 fall through into 2, state is 2 on arrival). 0: when f0D is not 1, Sound_queue_command_at(0x13C, &f38); f0F = (f0B + 0x10) & 0x3F. 2: while f0F differs from f0B, the eight words at +0x18 are set to the identity (0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0), RotMatrixZ((s16)St08_award_a_roll_angles[f0B & 7] >> 2) and RotMatrixY(f0B << 6) rotate them and f0B = (f0B + 1) & 0x3F; once equal, state = 3. 3: when f0D is 1 and (s8)f0E is not -1, Player_post_request(&f38, 2, 0, f0E); state = 4 in every case. 4: when D_80098A58 mask 0x08000000 is clear: f09 = 0, state = 0 and the word at +0x48 = 0. */
void Stg_award_a_turn(StgRec *r) {
    u8 next;

    switch (r->state) {
    case 0:
        if (r->f0D != 1) {
            Sound_queue_command_at(0x13C, &r->f38);
        }
        next = r->state + 1;
        r->f0F = (r->f0B + 0x10) & 0x3F;
        r->state = next;
        /* fallthrough */
    case 1:
        r->state = r->state + 1;
        /* fallthrough */
    case 2:
        if ((s8)r->f0F != r->f0B) {
            STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0); /* the mover matrix at 0x18 */
            ((St05Orb *)r)->m[1] = 0;
            ((St05Orb *)r)->m[2] = 0x1000;
            ((St05Orb *)r)->m[3] = 0;
            ((St05Orb *)r)->m[4] = 0x1000;
            ((St05Orb *)r)->m[5] = 0;
            ((St05Orb *)r)->m[6] = 0;
            ((St05Orb *)r)->m[7] = 0;
            RotMatrixZ((s32)((u32)St08_award_a_roll_angles[r->f0B & 7] << 0x10) >> 0x12, (MATRIX *)((St05Orb *)r)->m);
            RotMatrixY(r->f0B << 6, (MATRIX *)((St05Orb *)r)->m);
            r->f0B = (r->f0B + 1) & 0x3F;
            return;
        }
        if (r->state == 2) {
            r->state = r->state + 1;
            return;
        }
        return;
    default:
        return;
    case 3:
        if (r->f0D == 1) {
            s32 e = (s8)r->f0E; /* the u8 field read as signed (-1 = none): without the cast 1 differing line */

            if (e != -1) {
                Player_post_request((s32)PS1_A(&r->f38), 2, 0, (s32)e);
            }
        }
        r->state = r->state + 1;
        return;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            r->f09 = 0;
            r->state = 0;
            STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
        }
        break;
    }
}

/* Takes a record from Pool_take_classE0_object; when there is one it gets f03 = 2, f00 and f02 copied from this record, f38 copied with y lowered by 0x50, f09 = 0, f0B = 0 and the word at +0x44 = this record's PS1 address, then Table_lookup_entry_stage(new, new + 3). In that case this record also gets f03 = 1, Table_lookup_entry_stage(rec, rec + 3), the eight words at +0x18 set to the identity and RotMatrixY((s8)f0F * 64), f09 = 0. */
void Stg_award_a_part_spawn(StgRec *r) {
    StgRec *child;

    child = (StgRec *)Pool_take_classE0_object();
    if (child != NULL) {
        child->f00 = r->f00;
        child->f03 = 2;
        child->f02 = r->f02;
        child->f38 = r->f38;
        child->f38.y = r->f38.y - 0x50;
        child->f09 = 0;
        child->f0B = 0;
        ((St05Orb *)child)->f44 = (s32)PS1_A(r);
        Table_lookup_entry_stage((u8 *)child, &child->f03);
        r->f03 = 1;
        Table_lookup_entry_stage((u8 *)r, &r->f03);
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
        ((St05Orb *)r)->m[1] = 0;
        ((St05Orb *)r)->m[2] = 0x1000;
        ((St05Orb *)r)->m[3] = 0;
        ((St05Orb *)r)->m[4] = 0x1000;
        ((St05Orb *)r)->m[5] = 0;
        ((St05Orb *)r)->m[6] = 0;
        ((St05Orb *)r)->m[7] = 0;
        RotMatrixY(((s32)(s8)r->f0F) * 64, (MATRIX *)((St05Orb *)r)->m);
        r->f09 = 0;
    }
}

/* Sets the eight words at +0x18 to the identity (0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0), then RotMatrixZ((s16)St08_award_a_roll_angles[f0B & 7] >> 2) and RotMatrixY(f0B << 6). */
void Stg_award_a_part_pose(StgRec *r) {
    /* the identity matrix is built with word stores, as in the original: typed MATRIX component stores (with the padding halfword and translation) change 16 lines */
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0); /* the mover matrix at 0x18 */
    ((St05Orb *)r)->m[1] = 0;
    ((St05Orb *)r)->m[2] = 0x1000;
    ((St05Orb *)r)->m[3] = 0;
    ((St05Orb *)r)->m[4] = 0x1000;
    ((St05Orb *)r)->m[5] = 0;
    ((St05Orb *)r)->m[6] = 0;
    ((St05Orb *)r)->m[7] = 0;
    RotMatrixZ((s32)((u32)St08_award_a_roll_angles[r->f0B & 7] << 0x10) >> 0x12, (MATRIX *)((St05Orb *)r)->m);
    RotMatrixY((u32)r->f0B << 6, (MATRIX *)((St05Orb *)r)->m);
}

void Stg_award_a_burst_spawn(StgRec *arg0);

/* The record whose address is the word at +0x44 is the child. f09 selects: 0: word +0x4C = 0x200000, f09 = 1, word +0x48 = f38.y << 16 (falls into 1). 1: when (child word +0xC & 0xFFFF00) is 0x100100, Stg_award_a_burst_spawn(child); f09 = 2 (falls into 2). 2: lim = child f38.y - 0x50; word +0x48 -= word +0x4C; f38.y = the halfword at +0x4A; word +0x4C -= 0x40000. When lim < f38.y the child gets f03 = 0, f08 = 1, f09 = 0, the words at +0x48 and +0x4C = 0, Table_lookup_entry_stage(child, child + 3), the identity in its words at +0x18 and RotMatrixX(0), RotMatrixY(child f0B << 6), RotMatrixZ(0); this record is freed with Pool_defer_classE0_free. Otherwise this record's words at +0x18 are set to the identity, RotMatrixZ((s16)St08_award_a_roll_angles[child f0B & 7]) and RotMatrixY((s8)f0F << 6) are applied, and child f0B++. */
void Stg_award_a_part_move(StgRec *r) {
    StgRec *child;
    s32 lim;
    u32 y;

    child = PS1_P(StgRec, ((St05Orb *)r)->f44);
    switch (r->f09) {
    case 0:
        STG_SET_HALF_PAIR(r->accel_x, r->accel_y, 0, 0x20);
        r->f09 = 1;
        ((St05Orb *)r)->f48 = (u32)r->f38.y << 0x10;
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)child + 0xC) & 0xFFFF00) == 0x100100) { /* PS1-layout */
            Stg_award_a_burst_spawn(child);
        }
        r->f09 = r->f09 + 1;
        /* fallthrough */
    case 2:
        lim = (s16)(child->f38.y - 0x50); /* read before the 0x48 store: the original loads the child's height first */
        ((St05Orb *)r)->f48 = ((St05Orb *)r)->f48 - ((St05Orb *)r)->near_slots;
        y = (u16)r->f4A;
        r->f38.y = y;
        ((St05Orb *)r)->near_slots = ((St05Orb *)r)->near_slots + 0xFFFC0000U;
        if (lim < (s16)y) {
            u8 *m = (u8 *)((St05Orb *)child)->m;
            /* matching form: the child matrix is cleared with word stores (halfword stores of the same values change the code) */
            child->f03 = 0;
            child->f08 = 1;
            child->f09 = 0;
            STG_SET_HALF_PAIR(child->vel_z, child->f4A, 0, 0);
            STG_SET_HALF_PAIR(child->accel_x, child->accel_y, 0, 0);
            Table_lookup_entry_stage((u8 *)child, &child->f03);
            STG_SET_HALF_PAIR(child->pos.z, child->pos.w, 0x1000, 0);
            ((St05Orb *)child)->m[1] = 0;
            ((St05Orb *)child)->m[2] = 0x1000;
            ((St05Orb *)child)->m[3] = 0;
            ((St05Orb *)child)->m[4] = 0x1000;
            ((St05Orb *)child)->m[5] = 0;
            ((St05Orb *)child)->m[6] = 0;
            ((St05Orb *)child)->m[7] = 0;
            RotMatrixX(0, (MATRIX *)m);
            RotMatrixY((u32)child->f0B << 6, (MATRIX *)m);
            RotMatrixZ(0, (MATRIX *)m);
            Pool_defer_classE0_free((u8 *)r);
            return;
        }
        /* matching form: the parent matrix is cleared with word stores too (halfword blocks change the code) */
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
        ((St05Orb *)r)->m[1] = 0;
        ((St05Orb *)r)->m[2] = 0x1000;
        ((St05Orb *)r)->m[3] = 0;
        ((St05Orb *)r)->m[4] = 0x1000;
        ((St05Orb *)r)->m[5] = 0;
        ((St05Orb *)r)->m[6] = 0;
        ((St05Orb *)r)->m[7] = 0;
        {
            u8 *m2 = (u8 *)((St05Orb *)r)->m;

            RotMatrixZ((s16)St08_award_a_roll_angles[child->f0B & 7], (MATRIX *)m2);
            RotMatrixY((u32)(s32)(s8)r->f0F << 6, (MATRIX *)m2);
        }
        child->f0B += 1;
        return;
    }
}

/* Returns 1 when (word +0xC & 0xFFFF00) is not 0x100100, the word at +0x44 is 0 or its Sce_flag_test is non-zero, Sce_flag_test((s8)f0C + 0x400) is 0 and (s8)f0E is not -1; otherwise 0. */
s32 Stg_award_a_ready(StgRec *r) {
    u32 flag;

    flag = ((St05Orb *)r)->f44;
    if ((*(u32 *)((u8 *)r + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (flag == 0 || Sce_flag_test(flag) != 0) {
            if (Sce_flag_test((s8)r->f0C + 0x400) == 0) {
                if ((s8)r->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Three times (k = 0..2): takes a record from Pool_take_class20_actor; when there is one: f00 = 1, f02 = 0x10, f04 = 1, pos = r's f38, f56 = k * 0x600, and f1C, f20, f24 = pos.x, pos.y, pos.z << 16. */
void Stg_award_a_burst_spawn(StgRec *r) {
    s32 k;
    StgRec *child;

    k = 0;
    do {
        child = (StgRec *)Pool_take_class20_actor();
        if (child != NULL) {
            child->f00 = 1;
            child->f02 = 0x10;
            child->f04 = 1;
            child->pos = r->f38;
            child->f56 = (k & 0xFF) * 0x600;
            child->f1C = (s32)((u32)child->pos.x << 16);
            child->f20 = (s32)((u32)child->pos.y << 16);
            child->f24 = (s32)((u32)child->pos.z << 16);
        }
        k += 1;
    } while ((u32) (k & 0xFF) < 3U);
}

extern u32 St08_award_b_handlers[];

/* Hit_queue_test(rec, 7, 0, 0); calls the handler St08_award_b_handlers[f08](rec). Copies 8 bytes from +0x38 to a local, lowers its halfword at byte 2 by 0x2D, calls Nearobj_append_single(&local, 0x32, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80) and clears the word at +0x48. */
void Stg_award_b_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    u8 buf[8];

    Hit_queue_test((u8 *)rec, 7, 0, 0U);
    PS1_FN(StgFn, St08_award_b_handlers[rec->f08])(rec);
    *(StgBytes8 *)buf = *(StgBytes8 *)((u8 *)rec + 0x38);
    *(u16 *)&buf[2] -= 0x2D;
    Nearobj_append_single(buf, 0x32, 0, 0x8000, rec->f01, (u8 *)rec + 0x48, 0x04000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
}

extern u8 St08_award_b_reach_box[];
/* Starts the object: moves the halfword at 0x3E into the word at 0x44, marks f00 with 6, registers it, sets its matrix at 0x18 to an identity turned by f0F * 0x400 around Y, grey colour, the data at St08_award_b_reach_box and advances f08.
 * The same function as st04's Stg_award_b_init (identical asm: tools/families.py). */
void Stg_award_b_init(StgRec *r) {
    s32 saved;
    /* unused frame slot shared with the sibling functions Stg_award_a_init, St08_init_y_turned_model_object (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger (0x28, not 0x18) */

    r->f00 |= 6; /* written first: its byte is read before the 0x3E halfword in the original */
    saved = ((St05Orb *)r)->spawn_flag;
    ((St05Orb *)r)->spawn_flag = 0;
    ((St05Orb *)r)->f44 = saved;
    Table_lookup_entry_stage((u8 *)r, &r->f03);
    /* raw word stores for the identity matrix, as in the original (sw of 0x1000 / 0): typed halfword stores would emit sh stores */
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    ((St05Orb *)r)->m[1] = 0;
    ((St05Orb *)r)->m[2] = 0x1000;
    ((St05Orb *)r)->m[3] = 0;
    ((St05Orb *)r)->m[4] = 0x1000;
    ((St05Orb *)r)->m[5] = 0;
    ((St05Orb *)r)->m[6] = 0;
    ((St05Orb *)r)->m[7] = 0;
    RotMatrixY((u32)(s32)(s8)r->f0F << 0xA, (MATRIX *)((St05Orb *)r)->m);
    r->f40 = 0x808080;
    r->f10 = (s32)PS1_A(St08_award_b_reach_box);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    STG_SET_HALF_PAIR(r->accel_x, r->accel_y, 0, 0);
    r->f08++;
}

/* When D_800B5334 is this record, f08++. When the word at +0x48 is negative, f08 = 3. */
void Stg_award_b_wait(StgRec *r) {
    if (D_800B5334 == PS1_A(r)) {
        r->f08 = r->f08 + 1;
    }
    if (W48(r) < 0) {
        r->f08 = 3;
    }
}

s32 Stg_award_b_ready(StgRec *arg0);
/* Pickup collection step (st05's Stg_award_b_give): step 0 waits for Actor_end_check on the player, then puts the player in kind 3 (f448
 * 0x30, the word at 0xC cleared); step 1 opens the item message (Moji_start_row_message: a money amount when f0D has bit 7, else the item
 * byte f0E, else mode 2) and sets flag 0x400 + f0C, or posts f0E through Player_post_request when f0D is 0; step 2 waits for bit 27 of
 * D_80098A58 to clear, releases the player (Actor_work_clear, f184 cleared, flag 2) and restarts the record at state 1.
 * The same function as st04's Stg_award_b_give (identical asm: tools/families.py). */
void Stg_award_b_give(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    s32 n;
    s32 scaled;

    switch (r->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            r->f09 = r->f09 + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (Stg_award_b_ready(r) & 0xFF) {
            v = r->f0D;
            if (v == 0) {
                Player_post_request((s32)PS1_A(&r->f38), 2, 0, (s8)r->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | r->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(1, 1, scaled / 10, 0);
                    Sce_flag_set(r->f0C + 0x400);
                } else if ((s8)r->f0E != -1) {
                    Moji_start_row_message(1, 0, r->f0E, 0);
                    Sce_flag_set(r->f0C + 0x400);
                } else {
                    Moji_start_row_message(1, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(1, 2, 0, 0);
        }
        r->f09 = r->f09 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Actor_work_clear((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            r->f08 = 1;
            r->f09 = 0;
        }
        break;
    }
}

/* Takes a record from Pool_take_small_effect; when there is one: f00 = 5, f02 = 0x80, f03 = 0x41, f38 = this record's f38 with y lowered by 0x28, and this record is freed with Pool_defer_classE0_free. */
void Stg_award_b_end(StgRec *r) {
    StgRec *p = (StgRec *)Pool_take_small_effect();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = r->f38;
        p->f38.y = r->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)r);
    }
}

/* Can r act: its flag word f44 (if set) tests true, its scene flag 0x400 + f0C is clear and f0E is not -1.
 * The same function as st04's Stg_award_b_ready (identical asm: tools/families.py). */
s32 Stg_award_b_ready(StgRec *r) {
    u32 flag;

    flag = ((St05Orb *)r)->f44;
    if (flag == 0 || Sce_flag_test(flag) != 0) {
        if (Sce_flag_test(r->f0C + 0x400) == 0) {
            if ((s8)r->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 St08_route_group_handlers[];

/* The per-frame step of the record whose state table starts Stg_stage_slots_create: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St08_route_group_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_stage_slots_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St08_route_group_handlers[obj->f08])(obj);
}

extern StgCountEnt St08_route_group_counts[];
extern u32 St08_route_group_actors[];
extern u8 Pool_class60_records[];
/* Creates record-pool slots for the stage and entry-point selection.
 * St08_route_group_counts supplies each group count; St08_route_group_actors holds the slots.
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
    for (index = 0; index < St08_route_group_counts[rec->f03].count; index++) {
        slot = (StgRec *)Pool_take_class60_actor();
        if (slot == NULL) {
            continue;
        }
        slot->f00 = 5;
        slot->f02 = 4;
        slot->f0C = rec->f03;
        slot->f0D = index;
        *((u8 *)rec + 0x14 + index) = ((u32)PS1_A(slot) - (u32)PS1_A(Pool_class60_records)) / 0x10C; /* PS1-layout */
        St08_route_group_actors[index] = PS1_A(slot);
    }
    rec->f08++;
}

void Stg_route_group_unpack_slots(StgRec *);
void Stg_route_group_keep_distance(StgRec *);
void Stg_route_group_check_stops(StgRec *);
/* Calls Stg_route_group_unpack_slots, Stg_route_group_keep_distance and Stg_route_group_check_stops with the record. */
void Stg_route_group_step(StgRec *r) {
    Stg_route_group_unpack_slots(r);
    Stg_route_group_keep_distance(r);
    Stg_route_group_check_stops(r);
}

extern u8 St08_route_group_pool_indices[];

/* For i below St08_route_group_counts[f03].count: Pool_defer_class60_free on the record at the PS1 address St08_route_group_actors[i]. Then this record is freed with Pool_defer_classE0_free. */
void Stg_group_release_members(StgRec *r) {
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */

    for (i = 0; i < St08_route_group_counts[r->f03].count; i++) {
        Pool_defer_class60_free(PS1_P(u8, St08_route_group_actors[i]));
    }
    Pool_defer_classE0_free((u8 *)r);
}

/* Slot 3 of the route group table St08_route_group_handlers returns without updating the record. */
void Stg_idle_route_group_3(StgRec *r) {}


/* Unpacks the record's words at +0x14 into the St08_route_group_pool_indices byte buffer, lowest byte first.
 * The count comes from the record-type row of St08_route_group_counts.
 * Its caller prepares the unpacked data before the following stage helpers. */
void Stg_route_group_unpack_slots(StgRec *rec) {
    s16 byte_index; /* asm: `sll v1,a1,16; sra v1,v1,16` narrows the counter (a1/v1) that an addiu steps; NEEDED: s32 is 31 lines off, 176 -> 144 B. */
    u32 packed_word;

    packed_word = 0;
    for (byte_index = 0; byte_index < St08_route_group_counts[rec->f03].count; byte_index++) {
        if ((byte_index & 3) == 0) {
            packed_word = *(u32 *)((u8 *)rec + 0x14 + (byte_index >> 2) * 4) /* PS1-layout */;
            St08_route_group_pool_indices[byte_index] = packed_word;
        } else {
            St08_route_group_pool_indices[byte_index] = packed_word >> ((byte_index & 3) * 8);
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
void Stg_route_group_keep_distance(StgRec *rec) {
    StgRec *actor;
    StgSubCCTimer *sub;
    s16 j;   /* narrow loop index kept: widening it to s32 changes 54 lines and shrinks the function from 744 to 712 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */
    s16 hit; /* narrow result kept: s32 changes 33 lines and shrinks the function from 744 to 740 bytes */
    s16 i;   /* narrow loop index kept: s32 changes 60 lines and shrinks the function from 744 to 704 bytes; asm: `sll v0,s6,16; sra a0,v0,16` narrows the counter (s6/a0) that an addiu steps */

    hit = 0;
    for (i = 0; i < St08_route_group_counts[rec->f03].count; i++) {
        actor = (StgRec *)(Pool_class60_records + St08_route_group_pool_indices[i] * 0x10C); /* PS1-layout: 0x10C-byte slots */
        actor->fDB &= 0xF9;
        sub = (StgSubCCTimer *)((u8 *)actor + 0xCC); /* PS1-layout */
        for (j = 0; j < St08_route_group_counts[rec->f03].count; j++) {
            if (i != j) {
                Stg_route_check_separation(actor, (StgRec *)(Pool_class60_records + St08_route_group_pool_indices[j] * 0x10C)); /* PS1-layout */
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
            for (j = 0; j < St08_route_group_counts[rec->f03].count; j++) {
                if (i != j) {
                    hit = Stg_route_way_clear(actor, (StgRec *)(Pool_class60_records + St08_route_group_pool_indices[j] * 0x10C)); /* PS1-layout */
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

/* Compares two route actors on the same axis cell; a nearer one can lower the target speed (mask 0x02), one closer than 0x3C0 stops it (mask 0x04).
 * Equivalence fixture: src/pc/functest/st05_Stg_route_check_separation.c, shared with the st05 copy (func_8012A16C).
 * The copy of Stg_route_check_separation (st05, st06), called from the same slot loop. */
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

s16 Stg_route_cell_clear(StgBox *arg0, s16 arg1, s16 arg2, s16 arg3);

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
s16 Stg_route_cell_clear(StgBox *box, s16 side, s16 gap, s16 span) {
    s16 actor_x = box->w0; /* s32 here: 43 differing lines, 408 -> 384 B (the sign extensions fold away) */
    s16 actor_z = box->w1; /* s32: 44 lines, 384 B */
    s16 other_x = box->w2; /* s32: 41 lines, 376 B */
    s16 other_z = box->w3; /* s32: 40 lines, 376 B */
    s16 res = 1; /* s32: 9 lines, 404 B (the constant 1 is shared with the switch compare) */
    s16 lo; /* s32: 17 lines (lo and hi swap registers) */
    s16 hi; /* s32: 7 lines */

    switch (side) {
    case 0:
        if (other_z == actor_z - gap) {
            lo = other_x;
            hi = actor_x;
            if (lo >= hi - span && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    case 1:
        if (other_x == actor_x - gap) {
            lo = other_z;
            if (lo >= actor_z - 1 && actor_z + span >= lo) {
                res = 0;
            }
        }
        break;
    case 2:
        if (other_z == actor_z + gap) {
            lo = other_x;
            if (lo >= actor_x - 1 && actor_x + span >= lo) {
                res = 0;
            }
        }
        break;
    case 3:
        if (other_x == actor_x + gap) {
            lo = other_z;
            hi = actor_z;
            if (lo >= hi - span && hi + 1 >= lo) {
                res = 0;
            }
        }
        break;
    }
    return res;
}

void Stg_route_member_check_stop(StgRec *arg0);

/* For i below St08_route_group_counts[f03].count: Stg_route_member_check_stop on the record at Pool_class60_records + St08_route_group_pool_indices[i] * 0x10C. */
void Stg_route_group_check_stops(StgRec *r) {
    s16 i; /* asm: `sll v0,s0,16; sra v0,v0,16` narrows the counter (s0/v0) that an addiu steps */

    for (i = 0; i < St08_route_group_counts[r->f03].count; i++) {
        Stg_route_member_check_stop((StgRec *)(Pool_class60_records + St08_route_group_pool_indices[i] * 0x10C)); /* PS1-layout */
    }
}

/* a = byte 2 of the 8-byte entry at address fCC + fDA * 8; f = fDB. Mask 0x20 in f: nothing. Mask 0x10 in f: fDC = 0; when f44 is non-zero, return; when a has mask 0x80: fDB |= 0x60 and the halfword at fE8 = 0xF if (a & 0xE0) is 0x80, 0x1E if it is 0xA0, else 0xF0; otherwise fDB |= 0x20; then f4C = 0. Otherwise, when f has mask 0x02 clear: fDC = 0x140 if f has mask 1, else byte 2 of the 8-byte entry at address fD0 + f0D * 8, shifted left by 4. */
void Stg_route_member_check_stop(StgRec *r) {
    u32 a = PS1_P(u8, r->fCC + r->fDA * 8)[2]; /* PS1-layout */
    u32 f = r->fDB;
    u32 m = a & 0xE0;

    if (f & 0x20) {
        return;
    }
    if (f & 0x10) {
        r->fDC = 0;
        if (r->vel_x != 0) {
            return;
        }
        if (a & 0x80) {
            r->fDB |= 0x60;
            if ((u8) m == 0x80) {
                *(s16 *)&r->fE8 = 0xF;
            } else if ((u8) m == 0xA0) {
                *(s16 *)&r->fE8 = 0x1E;
            } else {
                *(s16 *)&r->fE8 = 0xF0;
            }
        } else {
            r->fDB |= 0x20;
        }
        r->accel_x = 0;
    } else if (!(f & 2)) {
        s32 v;

        if (f & 1) {
            v = 0x140;
        } else {
            v = PS1_P(u8, r->fD0 + r->f0D * 8)[2] << 4; /* PS1-layout */
        }
        r->fDC = v;
    }
}

/* The parent record the effect at +0x44 follows (PS1-layout): the live byte at +0, a byte at +3, its position at +0x14, its rotation at +0x54. */
typedef struct {
    s8 flag;
    u8 pad01[2];
    u8 f03;
    u8 pad04[0x10];
    StgPos pos;
    u8 pad1C[0x54 - 0x1C];
    StgPos rot;
} St08Parent;
PS1_LAYOUT(St08Parent, 0x5C);
/* Places the ground effect at the parent's X and Z and follows its yaw. Chooses its vertical
 * scale from the parent's f03 and frees it when the parent is inactive. */
void Stg_step_parent_ground_effect(StgFx *fx) {
    StgRec *rec = (StgRec *)fx;
    VECTOR scale;
    SVECTOR rot;
    St08Parent *parent;

    if (PS1_P(St08Parent, ((St05Orb *)rec)->f44)->flag == 0) {
        Pool_defer_classE0_free((u8 *)rec);
        return;
    }
    switch (rec->f08) {
    case 0:
        rec->f00 |= 6;
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
        rec->f40 = 0x808080;
        rec->f08 = rec->f08 + 1;
        /* fallthrough */
    case 1:
        parent = PS1_P(St08Parent, ((St05Orb *)rec)->f44);
        rot = *(SVECTOR *)&parent->rot;
        rot.vx = 0;
        rot.vz = 0;
        RotMatrixYXZ(&rot, (MATRIX *)((St05Orb *)rec)->m);
        scale.vx = 0x600;
        if (parent->f03 == 0) { /* the store in each arm: a default store then an override changes the register of the 0x600 constants */
            scale.vy = 0x200;
        } else {
            scale.vy = 0x400;
        }
        scale.vz = 0x600;
        ScaleMatrix((MATRIX *)((St05Orb *)rec)->m, &scale);
        rec->f38 = parent->pos;
        rec->f38.y = -1;
        return;
    }
}

void Table_lookup_entry_stage(u8 *, u8 *);

/* When SCENE_STATE_BYTE is 0xB, this record is freed with Pool_defer_classE0_free. Otherwise, only when f08 is 0: f00 |= 6, Table_lookup_entry_stage(rec, rec + 3), f40 = 0x808080, RotMatrixYXZ with a zero rotation into +0x18, ScaleMatrix by (0x200, 0x200, 0x200), f38 = (0, -1, 0x200), f08++. */
void St08_init_static_model_once(StgFx *h) {
    StgRec *obj = (StgRec *)h;
    VECTOR scale;
    SVECTOR rot;
    u8 *mat;

    if (SCENE_STATE_BYTE == 0xB) {
        Pool_defer_classE0_free((u8 *)obj);
        return;
    }
    if (obj->f08 == 0) {
        obj->f00 |= 6;
        Table_lookup_entry_stage((u8 *)obj, &obj->f03);
        mat = (u8 *)((St05Orb *)obj)->m;
        obj->f40 = 0x808080;
        rot.vx = 0;
        rot.vy = 0;
        rot.vz = 0;
        RotMatrixYXZ(&rot, (MATRIX *) mat);
        scale.vx = 0x200;
        scale.vy = 0x200;
        scale.vz = 0x200;
        ScaleMatrix((MATRIX *) mat, &scale);
        obj->f38.y = -1;
        obj->f38.x = 0;
        obj->f38.z = 0x200;
        obj->f08 = obj->f08 + 1;
    }
}

extern u32 St08_ground_effect_and_static_model_kinds[];

/* Calls the handler St08_ground_effect_and_static_model_kinds[f3](fx). */
void Stg_dispatch_subtype_b(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St08_ground_effect_and_static_model_kinds[fx->f3])(fx);
}

extern s8 Player_work_kind;
extern s8 D_800B55F8;
/* The same code as St08_place_player_at_saved_pose (text.c): the player's kind byte = 3 and f09 = 1, the point
 * x, y, z into the saved and the fixed position, the heading into D_800B55F2, Player_work_saved_rot/F4/F8 cleared and
 * mask 0x10 set in D_800B526D. Callers: Stg_step_trial_start and Stg_step_timed_trial (0, -1, 0x300, 0). */
void St08_place_player_at_saved_pose_b(s32 x, s32 y, s32 z, s32 heading) {
    Player_work_kind = 3;
    D_800B51B9 = 1;
    Player_work_saved_pos = x;
    D_800B55EA = y;
    D_800B55EC = z;
    Player_work_saved_fix = (u32)x << 0x10;
    D_800B55DC = (u32)y << 0x10;
    D_800B55E0 = (u32)z << 0x10;
    Player_work_saved_rot = 0;
    D_800B55F2 = heading;
    D_800B55F4 = 0;
    D_800B55F8 = 0;
    D_800B526D |= 0x10;
}

/* One spawn list of St08_trial_round_spawn_sets (PS1-layout): the PS1 address of its entries and their count; an entry is 6 bytes. */
typedef struct {
    u16 x;
    u16 z;
    u8 variant;
    u8 size;
} St08SpawnEnt;
PS1_LAYOUT(St08SpawnEnt, 6);
typedef struct {
    u32 list;
    u8 count;
    u8 pad5[3];
} St08SpawnSet;
PS1_LAYOUT(St08SpawnSet, 8);
extern St08SpawnSet St08_trial_round_spawn_sets[4];
extern s32 D_800C1C60[]; /* the round counter; read as a scalar here (an array subscript is +12 B in these functions) */

/* Spawns type-0x26 objects from the timed trial's round table. Copies each entry's
 * XZ position and flags, then randomizes height and horizontal velocity. */
void Stg_spawn_trial_round_objects(void *trial_arg) {
    StgRec *trial = (StgRec *)trial_arg;
    St08SpawnSet *spawn_set = &St08_trial_round_spawn_sets[(*(s32 *)D_800C1C60)];
    St08SpawnEnt *entry = PS1_P(St08SpawnEnt, spawn_set->list);
    StgRec *spawn;
    s32 entry_index;
    s32 heading;
    s32 speed;

    for (entry_index = 0; entry_index < spawn_set->count; entry_index++, entry++) {
        spawn = (StgRec *)Pool_take_class60_actor();
        if (spawn != NULL) {
            spawn->f00 = 1;
            spawn->f02 = 0x26;
            spawn->f0C = entry->variant;
            spawn->f0D = entry->size; /* f0D, then f0E */
            spawn->f0E = 0;
            spawn->f0F = trial->f01;
            spawn->pos.x = entry->x;
            spawn->pos.z = entry->z;
            if (spawn->f0C != 0) {
                spawn->pos.y = -(((rand() & 0xF) + 1) * 7 + 0x78);
                speed = (rand() & 3) * 10 + 100;
            } else {
                spawn->pos.y = -(((rand() & 0xF) + 1) * 5 + 0x78);
                speed = (rand() & 3) * 10 + 50;
            }
            spawn->fCC = speed;
            heading = rand() & 0xF00;
            spawn->vel_x = (u32)(rsin(heading) * spawn->fCC) >> 12;
            spawn->vel_z = (u32)(rcos(heading) * spawn->fCC) >> 12;
        }
    }
}

typedef struct {
    u32 key;
    u16 v[4];
    u16 pad[2];
} JudgeSlot;
PS1_LAYOUT(JudgeSlot, 0x10);

/* Called by Stg_step_timed_trial with the trial time: inserts newkey into the three-slot best-times table (a key and four
 * values per slot, ascending) before the first slot whose key is >= it, shifting the later slots down, and returns that
 * rank (0..2), or 3 when it beats none. The inserted slot's four values are left as they were. */
u8 St08_insert_trial_time_rank(u32 *slots, u32 newkey) {
    s32 i;
    s32 j;
    s32 k;
    JudgeSlot *tab;

    tab = (JudgeSlot *)slots;
    for (i = 0; i < 3; i++) {
        if (tab[i].key >= newkey) {
            for (k = 2; k > i; k--) {
                tab[k].key = tab[k - 1].key;
                for (j = 0; j < 4; j++) {
                    tab[k].v[j] = tab[k - 1].v[j];
                }
            }
            tab[i].key = newkey;
            return i;
        }
    }
    return 3;
}

extern s32 St08_trial_round_prices[]; /* 8-byte entries, extent unknown */
extern s32 St08_trial_bonus_base;
extern s32 St08_trial_bonus_time_reference;

/* The number the trial result message prints (Moji_set_price), set by Stg_step_timed_trial: in round 3 a time bonus,
 * St08_trial_bonus_base + q * q with q = (St08_trial_bonus_time_reference - (the trial time at +0x48 & ~3)) / 15 taken as an unsigned division; in the
 * other rounds the round's St08_trial_round_prices entry. */
void St08_set_trial_message_value(StgRec *r) {
    u32 q;

    if ((*(s32 *)D_800C1C60) == 3) {
        q = (u32)(St08_trial_bonus_time_reference - (*(u32 *)((u8 *)r + 0x48) & ~3)) / 15; /* PS1-layout: the word at 0x48 */
        Moji_set_price(St08_trial_bonus_base + (s32)q * (s32)q);
    } else {
        Moji_set_price(St08_trial_round_prices[(*(s32 *)D_800C1C60) * 2]);
    }
}

extern s32 St08_trial_round_time_limits[]; /* the second word of the 8-byte entries of St08_trial_round_prices */

/* Polled by Stg_step_timed_trial: the round is over (returns 1) when the trial time at +0x48 reaches the round's limit
 * St08_trial_round_time_limits, or when no live type-0x26 target is left among the 0x20 actors at Pool_class60_records (f00, f02, f0C); else 0. */
s32 St08_trial_round_over(StgRec *r) {
    s32 i;
    StgRec *it;

    if (*(u32 *)((u8 *)r + 0x48) >= (u32)St08_trial_round_time_limits[(*(s32 *)D_800C1C60) * 2]) { /* PS1-layout: the word at 0x48 */
        return 1;
    }
    it = (StgRec *)Pool_class60_records;
    /* the counter steps before the cursor */
    for (i = 0; i < 0x20; i++, it = (StgRec *)((u8 *)it + 0x10C)) { /* PS1-layout: the record stride */
        if ((s8)it->f00 != 0 && it->f02 == 0x26 && (s8)it->f0C != 0) {
            return 0;
        }
    }
    return 1;
}

void Sound_queue_command(u16, s32, s32);
void Sound_request_mix_fade(u8);
s32 Actor_end_check(u8 *);
void St08_place_player_at_saved_pose_b(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void Stg_spawn_trial_round_objects(void *);
extern u8 D_80098788;

/* Waits for the player, spawns the current round and starts the scene transition.
 * After the transition clears, plays the start cue, opens message 0xD, and
 * advances to the timed trial update. */
void Stg_step_trial_start(StgRec *trial) {
    switch (trial->f09) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Stg_spawn_trial_round_objects(trial);
            Sound_request_mix_fade(0x10);
            St08_place_player_at_saved_pose_b(0, -1, 0x300, 0);
            trial->f09 = trial->f09 + 1;
            return;
        }
        return;
    case 1:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            Sound_queue_command(0x21, 1, 0);
            Moji_start_stage_message(0, 0xD);
            trial->f09 = 0;
            trial->f08 = trial->f08 + 1;
        }
        break;
    }
}
