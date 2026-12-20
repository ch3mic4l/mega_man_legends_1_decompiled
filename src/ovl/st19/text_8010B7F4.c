#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
#include "gamehelpers.h"
#include "mojislot.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "stage_id.h"
extern u16 Game_stage;
void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *rec);
void Stg_script_cursors_advance(void);
extern s32 D_800C4C58;
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St19_scene_lock_slot_ids;
extern StgEnt8 St19_area_lock_flag_rows[];
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *arg0);
void Stg_particle_fade_step(StgRec *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern s8 D_800B5320[];
extern u8 St19_pool_20_handler_rows[];
extern u8 St19_pool_40_handler_rows[];
extern u8 St19_pool_60_handlers[];
extern u8 St19_effect_kind_handlers[];
extern u8 St19_pool_C0_handlers[];
extern u8 St19_pool_E0_handlers[];
void Stg_install_object_tables(void);
void Stg_entry_finish_tracking_and_flags(void);
extern s8 D_800C1B61[];
extern u32 St19_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Fade_start_task(u32 a);
void Sound_request_mix_fade(u8 a);
s32 Sce_flag_test(u32 a);
extern s16 Fade_timer;
extern u8 D_800B526D;
void St19_step_flag_52_transition_42(StgRec *arg0);
void St19_step_flag_34_transition_41(StgRec *arg0);
void St19_step_area_02_idle(StgRec *arg0);
void Scene_spawn_list(void *);
extern u8 St19_spawn_list_6BC0_2[];
void St19_spawn_list_set_FF_6BC0_2(StgRec *arg0);
extern u8 St19_spawn_list_6BC0_3[];
void St19_spawn_list_set_FF_6BC0_3(StgRec *arg0);
extern u8 St19_spawn_list_6BD0_2[];
void St19_spawn_list_set_FF_6BD0_2(StgRec *arg0);
extern u8 St19_spawn_list_6BD0_3[];
void St19_spawn_list_set_FF_6BD0_3(StgRec *arg0);
extern u8 St19_spawn_list_flag_52_clear[];
void St19_spawn_list_set_FF_6BE0_2(StgRec *arg0);
void Scene_release_spawned_actor(s32 arg0);
extern u8 St19_actor_release_spawn_list[];
void St19_spawn_scene_actors_release_0A_0B(StgRec *arg0);
void Sce_flag_set(u32 arg0);
void St19_set_flag_34_transition_41(StgRec *arg0);
extern u8 St19_spawn_list_flag_52_set[];
void St19_spawn_scene_actors_by_flag_52(StgRec *arg0);
void St19_release_scene_actors_by_flag_52(StgRec *arg0);
extern u8 St19_spawn_list_6C00_2[];
void St19_spawn_list_set_FF_6C00_2(StgRec *arg0);
extern u8 St19_spawn_list_6C00_3[];
void St19_spawn_list_set_FF_6C00_3(StgRec *arg0);
extern u32 St19_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St19_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St19_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St19_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St19_near_mode1_countdowns[][16];
extern u8 St19_near_mode1_actions[];
s32 Stg_near_walk_anim(u8);
extern u8 St19_near_mode1_turn_countdowns[];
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
extern u32 St19_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St19_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St19_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St19_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St19_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St19_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St19_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St19_near_walk_speeds[];
void St19_defer_record_3C0_free_4104(u8 *arg0);
void St19_unwind_two_angles_then_mode_2(u8 *arg0);
typedef struct {
    u8 pad0[0x16];
    s16 pos_y;
    u8 pad18[0x32C];
    u16 volley_timer;
    u8 pad346[0x5];
    u8 volley_step;
    u8 pad34C[0x1];
    u8 flags;
    u8 pad34E[0x1];
    u8 volleys;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);
void St19_countdown_then_wait_player_not_below(St19Rec344 *arg0);
void St19_start_clip_01_with_sound_1B4(StgRec *arg0);
void St19_reset_speed_y_on_fA6_mask_01(StgRec *arg0);
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);
s32 Contact_move_actor(u8 *);
void St19_step_actor_fall_and_impact(StgRec *arg0);
void St19_step_paired_part_actor_state_04_idle(StgRec *);
extern u32 St19_kind_40_scene_actor_phases[];
void Stg_actor_phase_update(ObjHdr *h);
void Actor_pose_build_yxz(u8 *);
void St19_pose_kind_40_actor_at_y_minus_82(StgRec *arg0);
void St19_place_kind_40_actor_and_clear_f0D_at_count_2D(StgRec *arg0);
void St19_defer_record_3C0_free_5E10(u8 *arg0);
s32 Math_distance_3s16_rec(u8 *, u8 *);
extern u8 St19_waypoint_x[];
extern u8 St19_waypoint_z[];
void St19_walk_and_snap_to_waypoint(StgRec *arg0);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void St19_start_clip_05_or_04_on_fA6_bits(StgRec *arg0);
void St19_wrap_state_6_to_1_when_fA7_minus_1(StgRec *arg0);
void St19_back_to_choose_direction_when_fA7_minus_1(StgRec *arg0);
s32 Sound_queue_command_at(s32, StgPos *);
void St19_start_clip_06_with_sound_1B4(StgRec *arg0);
void St19_eight_point_state_01_wait_fA6_bit_0(StgRec *arg0);
void Hud_row_remove_object(void *);
void St19_step_move_reverse_heading(StgRec *arg0);
void St19_step_eight_point_actor_state_04_idle(StgRec *arg0);
extern u32 St19_kind_41_scene_actor_phases[];
void Stg_actor_phase_update_b(ObjHdr *h);
void St19_pose_kind_41_actor_at_y_minus_50(StgRec *arg0);
void St19_pose_kind_41_actor_at_y_0(StgRec *arg0);
void St19_place_actor_clear_f0D_on_scene_word_2D(StgRec *arg0);
extern u32 St19_proximity_actor_states[];
void St19_dispatch_proximity_actor(ObjHdr *arg0);
void St19_release_proximity_actor(StgRec *arg0);
void Stg_set_mode_1(StgRec *arg0);
void St19_count_down_f35E_then_step_1(StgRec *arg0);
void St19_step_sound_script(StgRec *r);
void St19_step_sound_script_after_first_tick(StgRec *arg0);
void St19_turn_to_player_then_state_1(StgRec *arg0);
extern u32 St19_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *arg0);
void Stg_idle_homing_shot_2(StgRec *arg0);
void Stg_play_sound_144_at_pos(StgRec *arg0);
void Stg_homing_shot_launch_sound_141(StgRec *arg0);
void Stg_idle_homing_shot_sound_0(StgRec *arg0);
void Stg_homing_shot_delayed_sound_142(StgRec *arg0);
void St19_spawn_kind5_effect_at_pos_9834(StgRec *arg0);
void St19_spawn_kind5_effect_at_pos_9854(StgRec *arg0);
extern u8 D_80117F17[];
extern u8 D_80117F19[];
void Stg_homing_shot_add_near_entry(StgRec *arg0);
extern u32 St19_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St19_homing_orb_handlers[];
void St19_dispatch_homing_orb(ObjHdr *arg0);
extern u32 St19_route_and_facing_actor_subtypes[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void St19_defer_record_10C_free_B320(u8 *arg0);
void Cd_enqueue_7_id(u32);
void Stg_route_aim_point(StgRec *);
extern u8 St19_route_segment_origins[];

/* The sub-record at 0xCC as this handler sees it (PS1-layout: offsets from 0xCC). */
typedef struct {
    u8 pad00[0x10];
    s32 dist;        /* 0x10 */
    s32 prev_dist;        /* 0x14 */
    u8 pad18[0x8];
    u8 point;         /* 0x20 */
    s8 wait_ticks;         /* 0x21 */
    u8 links_alive;         /* 0x22 */
    u8 stop_sound_played;         /* 0x23 */
} StgSubCC24;
PS1_LAYOUT(StgSubCC24, 0x24);

/* Switch on byte fEC; sub is the sub-record at 0xCC (its f20..f23 are the bytes at 0xEC..0xEF), W = D_80098A58 & 0x08000000.
 * 2 (by state): 0: if !W, Moji_start_stage_message(0, 0x17), f44 = 0, state++. 1: if byte 0xEE has mask 1 clear and !W,
 * state = 2, Cd_enqueue_7_id(0x140006). 2: Moji_start_stage_message(0, 0x16), state++. 3: if !W, f09 = 0,
 * Sound_queue_command_at(0x17C, &pos), f44 = 0, Stg_route_aim_point(rec), state = 0.
 * 5, 7, 10 (tested masks 2, 4, 8 of byte 0xEE): if the mask is clear, state++; else, if byte 0xEF == 0,
 * Sound_queue_command_at(0x17D, &pos) and byte 0xEF = 1; f44 = 0 either way. Then if state != 0: f09 = 0, Sound_queue_command_at(0x17C,
 * &pos) when f44 == 0, byte 0xEF = 0, Stg_route_aim_point(rec), state = 0 (case 10 also Cd_enqueue_7_id(0x140009)).
 * 12 (by state): 0: if byte 0xEF == 0, Sound_queue_command_at(0x17D, &pos) and byte 0xEF = 1; if !W: state++,
 * Moji_start_stage_message(0, 0x18), words 0xDC and 0xE0 = Math_distance_3s16_rec(St19_route_segment_origins + i, St19_route_segment_origins + 0x10 + i) with
 * i = byte 0xEC * 8, f44 = 0. 1: if !W, f09 = 4, Sound_queue_command_at(0x17B, &pos), state++. Any other state: if byte 0xED != 0 it
 * is decremented; otherwise f09 = 1, f4C = 0xF, Sound_queue_command_at(0x17E, &pos), state = 0.
 * 13: if f44 > 0, Actor_move_by_heading(rec, f44, 0, 0) and f44 -= f4C; else f03 = 1, f44 = f08 = f09 = state = 0,
 * D_800C1B89[0] = 0xC, D_800C1B8A[0] = 0.
 * Any other value: f09 = 0, Stg_route_aim_point(rec).
 * Slot 3 of the route actor's mode table St19_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *r) {
    StgSubCC24 *sub = (StgSubCC24 *)((u8 *)r + 0xCC); /* PS1-layout */
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */
    s32 idx;
    s32 v;

    switch ((u8)r->fEC) {
    case 2:
        st = r->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                r->vel_x = 0;
                r->state = r->state + 1;
            }
        } else if (st == 1) {
            if (!(sub->links_alive & 1) && !(D_80098A58 & 0x08000000)) {
                r->state = st + 1;
                Cd_enqueue_7_id(0x140006);
            }
        } else if (st == 2) {
            Moji_start_stage_message(0, 0x16);
            r->state = r->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                r->f09 = 0;
                Sound_queue_command_at(0x17C, &r->pos);
                r->vel_x = 0;
                Stg_route_aim_point(r);
                r->state = 0;
            }
        }
        break;
    case 5:
        if (!(sub->links_alive & 2)) {
            r->state = r->state + 1;
        } else {
            if (sub->stop_sound_played == 0) {
                Sound_queue_command_at(0x17D, &r->pos);
                sub->stop_sound_played = 1;
            }
            r->vel_x = 0;
        }
        if (r->state != 0) {
            r->f09 = 0;
            if (r->vel_x == 0) {
                Sound_queue_command_at(0x17C, &r->pos);
            }
            sub->stop_sound_played = 0;
            Stg_route_aim_point(r);
            r->state = 0;
        }
        break;
    case 7:
        if (!(sub->links_alive & 4)) {
            r->state = r->state + 1;
        } else {
            if (sub->stop_sound_played == 0) {
                Sound_queue_command_at(0x17D, &r->pos);
                sub->stop_sound_played = 1;
            }
            r->vel_x = 0;
        }
        if (r->state != 0) {
            r->f09 = 0;
            if (r->vel_x == 0) {
                Sound_queue_command_at(0x17C, &r->pos);
            }
            sub->stop_sound_played = 0;
            Stg_route_aim_point(r);
            r->state = 0;
        }
        break;
    case 10:
        if (!(sub->links_alive & 8)) {
            r->state = r->state + 1;
        } else {
            if (sub->stop_sound_played == 0) {
                Sound_queue_command_at(0x17D, &r->pos);
                sub->stop_sound_played = 1;
            }
            r->vel_x = 0;
        }
        if (r->state != 0) {
            r->f09 = 0;
            if (r->vel_x == 0) {
                Sound_queue_command_at(0x17C, &r->pos);
            }
            sub->stop_sound_played = 0;
            Stg_route_aim_point(r);
            r->state = 0;
            Cd_enqueue_7_id(0x140009);
        }
        break;
    case 12:
        st = r->state;
        if (st == 0) {
            if (sub->stop_sound_played == 0) {
                Sound_queue_command_at(0x17D, &r->pos);
                sub->stop_sound_played = 1;
            }
            if (!(D_80098A58 & 0x08000000)) {
                r->state = r->state + 1;
                Moji_start_stage_message(0, 0x18);
                idx = sub->point * 8;
                v = Math_distance_3s16_rec(St19_route_segment_origins + idx, St19_route_segment_origins + 0x10 + idx);
                sub->dist = v;
                sub->prev_dist = v;
                r->vel_x = 0;
            }
        } else if (st == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                r->f09 = 4;
                Sound_queue_command_at(0x17B, &r->pos);
                r->state = r->state + 1;
            }
        } else {
            if (sub->wait_ticks != 0) {
                sub->wait_ticks = sub->wait_ticks - 1;
            } else {
                r->f09 = 1;
                r->accel_x = 0xF;
                Sound_queue_command_at(0x17E, &r->pos);
                r->state = 0;
            }
        }
        break;
    case 13:
        if (r->vel_x > 0) {
            Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
            r->vel_x -= r->accel_x;
        } else {
            r->f03 = 1;
            r->vel_x = 0;
            r->f08 = 0;
            r->f09 = 0;
            r->state = 0;
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
        break;
    default:
        r->f09 = 0;
        Stg_route_aim_point(r);
        break;
    }
}

void Stg_route_actor_hit_on_contact(StgMove *arg0);
extern u8 St19_route_segment_targets[];
/* Per-tick update. If f44 != 0x140: f44 += f4C. If f56 != 0x800: f56 -= 10, floored at 0x800.
 * Calls Position_add_rotated_offset(&pos, rec+0x1C, f56 + 0x800, f44, 0, 0) and Stg_route_actor_hit_on_contact(rec), then
 * Math_distance_3s16_rec(&pos, St19_route_segment_targets + byte[0xEC] * 8) -> word at 0xDC. If that result is below 0x25D: the
 * same call with the table entry one slot (8 bytes) earlier, stored at 0xDC and 0xE0; f09 = 3,
 * byte[0xED] = 0x3C, s16 at 0xEA = 0x400, f44 = 0.
 * Slot 4 of the route actor's mode table St19_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    StgSubCC24 *sub;
    s32 v;

    sub = (StgSubCC24 *)((u8 *)r + 0xCC); /* PS1-layout */
    if (r->vel_x != 0x140) {
        r->vel_x = r->vel_x + (u16)r->accel_x;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    Position_add_rotated_offset((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)r);
    v = Math_distance_3s16_rec((u8 *)&r->pos, St19_route_segment_targets + sub->point * 8);
    sub->dist = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St19_route_segment_targets + sub->point * 8 - 8);
        sub->dist = v;
        sub->prev_dist = v;
        r->f09 = 3;
        sub->wait_ticks = 0x3C;
        *(s16 *)((u8 *)sub + 0x1E) /* PS1-layout */ = 0x400;
        r->vel_x = 0;
    }
}

void Stage_idx_damage_hit_mask(s32 a, s32 b);
/* hit = Contact_probe_actor(rec). If hit != 0: Stage_idx_hit_mask_hp(rec), Stage_idx_damage_hit_mask(hit, 0x8000),
 * Sce_flag_set(0x30), Sce_flag_set(0x31C), Sound_queue_command_at(0x17F, &pos). */
void Stg_route_actor_hit_on_contact(StgMove *rec) {
    s32 hit;

    s32 Sound_queue_command_at(s32 id, StgPos *pos);

    hit = Contact_probe_actor((u8 *)rec);
    if (hit != 0) {
        Stage_idx_hit_mask_hp(PS1_A(rec)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(hit, 0x8000);
        Sce_flag_set(0x30U);
        Sce_flag_set(0x31CU);
        Sound_queue_command_at(0x17F, &rec->pos);
    }
}

/* For each of the four words at 0xCC, 0xD0, 0xD4, 0xD8: if the byte at +2 of the record it points to
 * is not 0x33, clear mask 0x01, 0x02, 0x04, 0x08 (in that order) of the byte at 0xEE.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *rec) {
    if (PS1_P(u8, *(u32 *)((u8 *)rec + 0xCC))[2] != 0x33) { /* PS1-layout */
        *((u8 *)rec + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)rec + 0xD0))[2] != 0x33) { /* PS1-layout */
        *((u8 *)rec + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)rec + 0xD4))[2] != 0x33) { /* PS1-layout */
        *((u8 *)rec + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)rec + 0xD8))[2] != 0x33) { /* PS1-layout */
        *((u8 *)rec + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u32 St19_facing_actor_handlers[];
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
/* The per-tick step: runs the state handler St19_facing_actor_handlers[f08], keeps the record's +0x8C matrix current
 * (RotMatrixYXZ) and, by its f00 flags, calls Hit_queue_test and Shadow_queue_actor.
 * The same function as st03's Stg_facing_actor_run (identical asm: tools/families.py).
 * Kind 1 of the two-entry kind table St19_route_and_facing_actor_subtypes (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *fx_rec) {
    VECTOR scale;
    MATRIX *mtx;
    s32 saved_f28;
    s32 fx;
    s32 fy;
    s32 fz;

    ((StgMove *)fx_rec)->pos2 = ((StgMove *)fx_rec)->pos;
    fx = ((StgMove *)fx_rec)->fix.x;
    fy = ((StgMove *)fx_rec)->fix.y;
    fz = ((StgMove *)fx_rec)->fix.z;
    saved_f28 = ((StgRec *)fx_rec)->f28;
    ((StgMove *)fx_rec)->fix2.x = fx;
    ((StgMove *)fx_rec)->fix2.y = fy;
    ((StgMove *)fx_rec)->fix2.z = fz;
    ((StgRec *)fx_rec)->f40 = saved_f28;
    ((StgMove *)fx_rec)->rot2 = ((StgMove *)fx_rec)->rot;
    PS1_FN(StgFn, St19_facing_actor_handlers[((StgRec *)fx_rec)->f08])((StgRec *)fx_rec);
    mtx = (MATRIX *)((u8 *)fx_rec + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)fx_rec + 0x54), mtx); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    *(Bytes8 *)((u8 *)fx_rec + 0xAC) = *(Bytes8 *)((u8 *)fx_rec + 0x14); /* PS1-layout */
    if (((StgRec *)fx_rec)->f00 & 1) {
        Hit_queue_test((u8 *)fx_rec, 1, -1, 0x20000008U);
    }
    if (((StgRec *)fx_rec)->f00 & 2) {
        Shadow_queue_actor((u8 *)fx_rec, 0x104, 0x200, 1);
    }
}

void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 St19_route_and_facing_collision_bounds[];
extern u8 St19_route_and_facing_reach_box[];
/* Init: registers the record in the stage bank (Table_lookup_entry_stage), takes its values from St19_route_and_facing_collision_bounds and
 * St19_route_and_facing_reach_box, and starts it in step 3 (f0D nonzero) or 1.
 * The same function as st05's Stg_facing_actor_init (identical asm: tools/families.py).
 * Slot 0 of the facing actor's f08 table St19_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request). */
void Stg_facing_actor_init(StgRec *rec) {
    /* the four clears at +0x44, +0x48, +0x64, +0x74 are word stores over the halfword/byte fields; narrower stores covering the same bytes grow the function 184 -> 200 bytes */
    *(StgPos *)((u8 *)rec + 0xAC) = rec->pos; /* PS1-layout */
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->f78 = (s32)PS1_A(St19_route_and_facing_collision_bounds);
    rec->f10 = (s32)PS1_A(St19_route_and_facing_reach_box);
    if (rec->f0D != 0) {
        rec->f08 = 3;
    } else {
        rec->f08 = 1;
    }
    rec->state = 0;
    rec->fB4 = 0x808080;
}

extern s16 D_800B5206[];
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

/* Switch on state. 0: state++, f44 = 0, f48 = 0, then as 1. 1: if the player record's f184 == rec,
 * Player_post_request(&pos, 0, 0, f0C) and state++. 2: if D_800987B0[0] == 0, state = 1.
 * Slot 3 of the facing actor's f08 table (the second entry of St19_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
void Stg_facing_actor_select_request(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 st = rec->state;
    s32 sw = st & 0xFF; /* the mask stays: without it 10 differing lines, 188 -> 184 B */

    switch (sw) {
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
void St19_defer_record_10C_free_C248(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St19_tile_cube_handlers[];

/* Dispatches the tile cube by its state byte f08.
 * Table St19_tile_cube_handlers starts with Stg_tile_cube_init.
 * Each handler receives the same record. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St19_tile_cube_handlers[obj->f08])(obj);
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
/* Init: f00 |= 6, Table_lookup_entry_stage(rec, rec + 3), matrix words m[0..4] = 0x1000, 0, 0x1000, 0, 0x1000,
 * RotMatrixY(f0C << 10, m), f40 = 0x808080, f08++, f44 = Model_table_entry(f14, 0x10000). Then switch
 * on f03 (0..3): each case stores its own eight constant words with CUBE_W at offsets 0x00, 0x04,
 * 0x0C, 0x10, 0x18, 0x1C, 0x24, 0x28.
 * Slot 0 of the tile cube's seven-entry handler table St19_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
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
/* If Map_cell_tile(&f38) == Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) != 0: f0B = 0x18,
 * f08++.
 * Slot 1 of the tile cube's handler table St19_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *r) {
    s32 a = Map_cell_tile((s16 *)&r->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        r->f0B = 0x18;
        r->f08 = r->f08 + 1;
    }
}

extern u8 St19_tile_vertex_0_v_offsets[13];
extern u8 St19_tile_vertex_1_v_offsets[13];
extern u8 St19_tile_vertex_2_v_offsets[13];
extern u8 St19_tile_vertex_3_v_offsets[13];
/* A countdown on f0B that turns the record's +0x18 matrix (RotMatrixY) and offsets 4 entries by the
 * St19_tile_vertex_0_v_offsets table; at 0 it advances the state.
 * The same function as st04's Stg_tile_cube_flatten (identical asm: tools/families.py).
 * Slot 2 of the tile cube's handler table St19_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *r) {
    s32 i;
    s32 tab;
    s32 ent;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this file): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger */

    if (r->f0B != 0) {
        r->f0B--;
        /* raw word stores for the matrix, as in the original: typed halfword stores change 16 lines and grow the function */
        ((St05Cube *)r)->m[1] = 0;
        ((St05Cube *)r)->m[3] = 0;
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
        ((St05Cube *)r)->m[2] = 0x1000;
        ((St05Cube *)r)->m[4] = 0x1000;
        *(s16 *)((u8 *)r + 0x20) /* PS1-layout */ = (s32)((u32)r->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)r->f0C << 0xA), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        i = 0;
        tab = 0;
        ent = 0;
        do {
            u8 *p = PS1_P(u8, ((St05Cube *)r)->uv_rows + ent);

            p[1] = p[1] + St19_tile_vertex_0_v_offsets[tab]; /* PS1-layout */
            i++;
            p[3] = p[3] + St19_tile_vertex_1_v_offsets[tab]; /* PS1-layout */
            ent += 0xC;
            p[5] = p[5] + St19_tile_vertex_2_v_offsets[tab]; /* PS1-layout */
            p[7] = p[7] + St19_tile_vertex_3_v_offsets[tab]; /* PS1-layout */
            tab += 4;
        } while (i < 4);
    } else {
        r->f08 = r->f08 + 1;
    }
}

/* If Map_cell_tile(&f38) == Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) == 0: f0B = 0,
 * f08++.
 * Slot 3 of the tile cube's handler table St19_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *r) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&r->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        r->f0B = 0;
        r->f08 =  (r->f08 + 1);
    }
}

/* The fade-in twin of St19_step_sound_script: for 24 passes it steps f0B up, rebuilds the scaled Y rotation matrix at +0x18 and darkens the four
 * 12-byte colour entries behind +0x44 by the table's column bytes; once f0B reaches 24 it moves on to state 1.
 * The same function as st04's Stg_tile_cube_restore (identical asm: tools/families.py).
 * Slot 4 of the tile cube's handler table St19_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *r) {
    s32 i;
    s32 tab;
    s32 ent;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this file): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger */

    if (r->f0B < 0x18) {
        r->f0B++;
        /* raw word stores for the matrix, as in the original (St19_step_sound_script has the same form) */
        ((St05Cube *)r)->m[1] = 0;
        ((St05Cube *)r)->m[3] = 0;
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
        ((St05Cube *)r)->m[2] = 0x1000;
        ((St05Cube *)r)->m[4] = 0x1000;
        *(s16 *)((u8 *)r + 0x20) /* PS1-layout */ = (s32)((u32)r->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)r->f0C << 0xA), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        i = 0;
        tab = 0;
        ent = 0;
        do {
            u8 *p = PS1_P(u8, ((St05Cube *)r)->uv_rows + ent);

            p[1] = p[1] - St19_tile_vertex_0_v_offsets[tab]; /* PS1-layout */
            i++;
            p[3] = p[3] - St19_tile_vertex_1_v_offsets[tab]; /* PS1-layout */
            ent += 0xC;
            p[5] = p[5] - St19_tile_vertex_2_v_offsets[tab]; /* PS1-layout */
            p[7] = p[7] - St19_tile_vertex_3_v_offsets[tab]; /* PS1-layout */
            tab += 4;
        } while (i < 4);
    } else {
        r->f08 = 1;
    }
}

/* The tile cube state table selects this empty callback.
 * St19_tile_cube_handlers word 5. */
void Stg_idle_tile_cube_5(StgRec *unused) {}

/* The tile cube state table selects this empty callback.
 * St19_tile_cube_handlers word 6. */
void Stg_idle_tile_cube_6(StgRec *unused) {}

extern u32 St19_event_object_handlers[];

/* Hit_queue_test(rec, 7, 0, 0), calls St19_event_object_handlers[f08](rec), then copies f38 with y lowered by 0x50 and
 * calls Nearobj_append_single(&copy, 0x64, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80). f48 = 0. */
void Stg_step_and_queue_near_entry(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgPos p;

    Hit_queue_test((u8 *)r, 7, 0, 0);
    PS1_FN(StgFn, St19_event_object_handlers[r->f08])(r);
    p = r->f38;
    p.y -= 0x50;
    Nearobj_append_single((u8 *)&p, 0x64, 0, 0x8000, r->f01, (u8 *)r + 0x48, 0x04000000, 0, 0x80);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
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
extern u8 St19_event_object_reach_box[];
void Pool_defer_classE0_free(u8 *arg0);
/* Init: f00 |= 6, Table_lookup_entry_stage(rec, rec + 3), matrix words m[0..7] = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0,
 * RotMatrixY((f03 & 3) << 10, m), f40 = 0x808080, f10 = St19_event_object_reach_box, f48 = f4C = f09 = f0A = f0C = 0, f0F = 0x28,
 * f08++. If Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1), with t = f0D * 4: if Sce_flag_test(t + 0x681), Pool_defer_classE0_free(rec) and return;
 * else if Sce_flag_test(t + 0x682), f0C |= 2, f03 += 4 and Table_lookup_entry_stage(rec, rec + 3); else if
 * Sce_flag_test(t + 0x683), f0C |= 1. */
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
    ORB->reach_box = PS1_A(St19_event_object_reach_box);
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
/* If Stg_player_in_reach(rec, player) != 0: if Stg_selected_react(rec) != 0, f08++; if the word at f48 has mask
 * 0x20000000, f09 = 3, state = 0, f08++. Then if the word at f48 is negative: f09 = 3, state = 0x1E,
 * f0C |= 8, f08++. */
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

extern u32 St19_event_object_mode_handlers[];

/* Slot 2 of the event object's state table, after Stg_event_object_init and Stg_event_object_wait_trigger: runs the
 * event kind's handler from St19_event_object_mode_handlers by the record's f09 (0 and 1 Stg_message_event_step, 2 Stg_paid_heal_event_step,
 * 3 Stg_chance_event_step), with the record as its argument. */
void Stg_event_object_run(StgRec *obj) {
    PS1_FN(StgFn, St19_event_object_mode_handlers[obj->f09])(obj);
}

extern s32 Moji_script_table[];
/* Starts the selected message Moji_script_table[f0B] (Moji_start_slot_message), controls the player's state until it
 * finishes (mask 0x08000000 of D_80098A58, Camera_is_blending), and stops the messages (Moji_work_stop_all)
 * and resets the controller when the player cancels.
 * The same function as st05's Stg_message_event_step (identical asm: tools/families.py). */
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

void Stg_flag_681_set(u8 arg0, u8 arg1);
extern s32 D_8008CE00;
extern s32 D_8008CE04;
extern s32 D_8008CE08;
extern s32 D_8008CE3C;

/* The paid heal event: shows the message Moji_script_table[f0B]; when the low byte of D_80098A58 (the choice) is 0,
 * Game_zenny_cannot_pay(-0xA) < 0 (too few zenny) shows D_8008CE08, otherwise Game_zenny_add(-0xA, 0, 0) pays 10 zenny and
 * case 8 calls Player_change_life(pl->life_max, 0), which refills the life to life_max, and Stg_flag_681_set(f0D, 2).
 * Switch on state, with pl the player record and W = D_80098A58 & 0x08000000; f0E counts down as a signed byte.
 * 0: pl f09 = 0x10, pl byte 0x0A = 0, state++. 1: Moji_start_slot_message(0, Moji_script_table[f0B], -1), state++. 2: if !W: if
 * (D_80098A58 & 0xFF) == 0, state++, else state = 0x14. 3: if Game_zenny_cannot_pay(-0xA) < 0, Moji_start_slot_message(0,
 * D_8008CE08, -1), state = 0x14; else Game_zenny_add(-0xA, 0, 0), f0E = 0x10, state++. 4: pl f09 = 0x11, pl byte
 * 0x0A = 0, state++. 5: if pl fA7 < 0, f0E = 0x10, state++. 6: if f0E == 0, Sound_queue_command_at(0x13E, &f38),
 * f0E = 0x10, state++; else f0E--. 7: if f0E != 0, f0E--; else Moji_start_slot_message(0, D_8008CE00, -1), state++.
 * 8: if !W: pl f09 = 0x14, pl byte 0x0A = 0, Moji_start_slot_message(0, D_8008CE04, -1), Sound_queue_command_at(0x13F, &f38),
 * Player_change_life(pl fB0, 0), f0C |= 1, Stg_flag_681_set(f0D, 2), state++. 9: if pl fA7 < 0, state++. 10: if !W,
 * Moji_start_slot_message(0, D_8008CE3C, -1), pl f09 = 0x13, pl byte 0x0A = 0, state++. 11: if !W and pl fA7 < 0, state = 0x14.
 * 20: if !W, state++. 21: if Camera_is_blending() == 0, pl f09 = 0, pl byte 0x0A = 0, pl f184 = 0, f08 = 1, f09 = 0,
 * state = 0.
 * After the switch, if pl f09 is 0xB or 0xC: Moji_work_stop_all(), pl f184 = 0, f08 = 1, f09 = 0, state = 0. */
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
            if ((D_80098A58 & 0xFF) == 0) {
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
        /* the asm loads f0E as a signed byte (lb); the plain u8 form compiles differently */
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
            Stg_flag_681_set(*(u8 *)&r->f0D, 2); /* f0D is s8; the call takes the byte unsigned */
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
        if (!(D_80098A58 & 0x08000000)) {
            if (pl->fA7 < 0) {
                r->state = 0x14;
            }
        }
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

void Scene_add_fade_step(s32);
s32 Actor_has_weapon_action(s8 *);
void Stg_flags_220_advance(void);
extern s32 D_8008CE0C;
extern u16 St19_chance_event_x_offsets[8];

/* Switch on state, with pl the player record and W = D_80098A58 & 0x08000000; f0E counts down as a signed byte.
 * 0: pl fBD |= 0x40; if Actor_has_weapon_action(pl) == 0, pl f09 = 0x10, pl byte 0x0A = 0, state++. 1: if f0C has mask 2,
 * state = 0x1E; else if (rand() & 1), Stg_flag_681_set(f0D, 1), state = 0x14, f0C |= 2; else f0E = 0x10, state = 0xA.
 * 10, 11: as cases 6, 7 of Stg_paid_heal_event_step. 12: as its case 8 without the f0C |= 1 and Stg_flag_681_set call.
 * 13: as its case 9. 14: if !W, Scene_add_fade_step(0), state++. 15: as its case 10. 16: if !W and pl fA7 < 0, pl f09 =
 * 0x10, pl byte 0x0A = 0, state++. 17: if !W and pl fA7 < 0, state = 0x28.
 * 20: f03 += 4, Table_lookup_entry_stage(rec, &f03), matrix words m[0..7] = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0,
 * RotMatrixY((f03 & 3) << 10, m), f0B = 0, state++, Sound_queue_command_at(0xA4, &f38). 21: fx = Pool_take_small_effect(); if
 * non-null: kind = 1, f2 = 0xB, f3 = 3, f0E = 0x14, f0C = f0D = 0, f0F = 8, f1C = f38.x + St19_chance_event_x_offsets[(f03 & 3) * 2],
 * f1E = f38.y - 0xC8, f20 = f38.z, f09 = 4; then rec f0E = 2, state++. 22: if f0E != 0, f0E--; else if f0B < 8,
 * state-- and f0B++; else f0B = 0, state++. 23: Moji_start_slot_message(0, D_8008CE0C, -1), state++. 24: if !W, state = 0x28.
 * 30: fx = Pool_take_small_effect(); if non-null: kind = 5, f2 = 0x80, f3 = 0x41, fx f38 = rec f38 with y - 0x64, rec f44 =
 * fx, f00 &= 0xFD, Stg_flags_220_advance() unless f0C has mask 8, Scene_add_fade_step(1), f0C |= 4, Stg_flag_681_set(f0D, 0), state++.
 * 31: if the signed byte kind of the record at f44 is 0, state = 0x28. 40: if Camera_is_blending() == 0: unless f0C has
 * mask 8, pl f09 = 0x10, pl byte 0x0A = 2, pl f184 = 0, pl fBD &= 0xBF; state++. 41: f08 = 1, f09 = 0, state = 0,
 * and Pool_defer_classE0_free(rec) if f0C has mask 4.
 * After the switch, if pl f09 is 0xB or 0xC: Moji_work_stop_all(), pl f184 = 0, pl fBD &= 0xBF, f08 = 1, f09 = 0,
 * state = 0, and Pool_defer_classE0_free(rec) if f0C has mask 4.
 * Slot 3 of the event object's four-entry handler table St19_event_object_mode_handlers. */
void Stg_chance_event_step(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgFx *fx;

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
            Stg_flag_681_set(*(u8 *)&r->f0D, 1);
            r->state = 0x14;
            r->f0C |= 2;
        } else {
            r->f0E = 0x10;
            r->state = 0xA;
        }
        break;
    case 10:
        if (*(s8 *)&r->f0E == 0) {
            Sound_queue_command_at(0x13E, &r->f38);
            r->f0E = 0x10;
            r->state++;
        } else {
            r->f0E = *(s8 *)&r->f0E - 1;
        }
        break;
    case 11:
        if (*(s8 *)&r->f0E != 0) {
            r->f0E = *(s8 *)&r->f0E - 1;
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
        if (!(D_80098A58 & 0x08000000)) {
            if (pl->fA7 < 0) {
                pl->f09 = 0x10;
                pl->f0A = 0;
                r->state++;
            }
        }
        break;
    case 17:
        if (!(D_80098A58 & 0x08000000)) {
            if (pl->fA7 < 0) {
                r->state = 0x28;
            }
        }
        break;
    case 20: {
        St05Orb *o = (St05Orb *)r;

        r->f03 += 4;
        Table_lookup_entry_stage((u8 *)r, &r->f03);
        o->m[0] = 0x1000;
        o->m[1] = 0;
        o->m[2] = 0x1000;
        o->m[3] = 0;
        o->m[4] = 0x1000;
        o->m[5] = 0;
        o->m[6] = 0;
        o->m[7] = 0;
        RotMatrixY((u32)(r->f03 & 3) << 10, (MATRIX *)o->m);
        r->f0B = 0;
        r->state++;
        Sound_queue_command_at(0xA4, &r->f38);
        break;
    }
    case 21:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0xB;
            fx->f3 = 3;
            fx->f0E = 0x14;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f0F = 8;
            fx->f1C = r->f38.x + St19_chance_event_x_offsets[(r->f03 & 3) * 2];
            fx->f1E = r->f38.y - 0xC8;
            fx->f20 = r->f38.z;
            fx->f09 = 4;
            r->f0E = 2;
            r->state++;
        }
        break;
    case 22:
        if (*(s8 *)&r->f0E != 0) {
            r->f0E = *(s8 *)&r->f0E - 1;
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
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x41;
            fx->pos = r->f38;
            fx->pos.y = r->f38.y - 0x64;
            ((St05Orb *)r)->f44 = PS1_A(fx);
            r->f00 &= 0xFD;
            if (!(r->f0C & 8)) {
                Stg_flags_220_advance();
            }
            Scene_add_fade_step(1);
            r->f0C |= 4;
            Stg_flag_681_set(*(u8 *)&r->f0D, 0);
            r->state++;
        }
        break;
    case 31:
        fx = PS1_P(StgFx, ((St05Orb *)r)->f44);
        if (*(s8 *)&fx->flag == 0) {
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

/* Returns Bearing_in_opposed_windows_svec(&f38, ((f03 << 10) - 0x400) & 0xC00, 0x1FF, &pl->pos, pl f56, 0x1FF). */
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

void Sce_flag_clear(u32 n);
void Sce_flag_select_in_group(u32 arg0);
/* With a = Sce_flag_test(0x220), b = Sce_flag_test(0x221): if both are set, Sce_flag_clear(0x220),
 * Sce_flag_clear(0x221), Sce_flag_select_in_group(0x2E0). If a is set and b is clear, Sce_flag_clear(0x220),
 * Sce_flag_set(0x221). Otherwise Sce_flag_set(0x220). */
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

/* If Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1), Sce_flag_set(idx * 4 + 0x681 + off). */
void Stg_flag_681_set(u8 idx, u8 off) {
    s32 t;
    if (Game_stage == STAGE_AREA(STAGE_DOWNTOWN, 1)) {
        t = idx * 4 + 0x681;
        Sce_flag_set(t + off);
    }
}

extern u32 St19_award_a_handlers[];

/* The per-frame step of the record whose state table starts Stg_award_a_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St19_award_a_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_award_a_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St19_award_a_handlers[obj->f08])(obj);
}

#define ORB ((St05Orb *)rec)
extern u8 St19_award_a_reach_box[];
/* Init on ORB: f00 |= 6; if f03 == 0, f44 = f3E and f3E = 0. Table_lookup_entry_stage(ORB, ORB + 3), matrix words m[0..7] =
 * 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0, RotMatrixY(f0F << 6, m), f40 = 0x808080, f10 = St19_award_a_reach_box,
 * f48 = f4C = 0, f08++. */
void Stg_award_a_init(StgRec *rec) {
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
    ORB->reach_box = PS1_A(St19_award_a_reach_box);
    ORB->f48 = 0;
    ORB->near_slots = 0;
    ORB->f08 = ORB->f08 + 1;
}

extern u32 St19_award_b_handlers[];
extern u32 St19_award_a_subtype_handlers[];

/* Calls St19_award_a_subtype_handlers[f03](rec). If f03 != 2: Hit_queue_test(rec, 7, 0, 0); sp = copy of the 8 bytes at f38 with
 * their field b reduced by 0x2D; Nearobj_append_single(&sp, 0x28, 0, 0x8000, byte 1 of rec, rec + 0x48, 0x04000000, 0, 0x80);
 * word at f48 = 0. */
void Stg_award_a_update(StgRec *r) {
    StgPos pt;

    PS1_FN(StgFn, St19_award_a_subtype_handlers[r->f03])(r);
    if (r->f03 != 2) { /* f03 read again: the handler may change it (one cached read: 22 differing lines, 208 -> 212 B) */
        Hit_queue_test((u8 *)r, 7, 0, 0);
        pt = r->f38;
        pt.y -= 0x2D;
        Nearobj_append_single((u8 *)&pt, 0x28, 0, 0x8000, ((u8 *)r)[1], (u8 *)r + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
        STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    }
}

/* p = Pool_take_small_effect(); if non-null: p f00 = 5, f02 = 0x80, f03 = 0x41, p f38 = rec f38 with y - 0x28;
 * then Pool_defer_classE0_free(rec). */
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

extern u32 St19_award_a_mode_handlers[];

/* Kind 0 of award object A (slot 0 of the kind table Stg_award_a_update runs by +3): runs the state by f09 (Stg_award_a_wait, _give, _turn).
 * Runs the state handler of a stage record: calls the function that the table St19_award_a_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_award_a_state_run(StgRec *obj) {
    PS1_FN(StgFn, St19_award_a_mode_handlers[obj->f09])(obj);
}

#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
s32 Stg_award_a_ready(StgRec *arg0);
void Stg_award_a_part_spawn(StgRec *arg0);
/* If D_800B5334 == rec: f09 = 1, state = 0. Otherwise with w = the word at f48: if w has mask 0x20000000, then
 * if (u8)Stg_award_a_ready(rec) != 0, f09 = 2; else Stg_award_a_part_spawn(rec) and Sound_queue_command_at(0x13D, &f38). Else if
 * w < 0: f09 = 0, f08++. */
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

s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
/* Controls the player for a scene: once the player's action ends (Actor_end_check), starts the scene chosen
 * by Stg_award_a_ready (Player_post_request or Moji_start_row_message, some values also Sce_flag_set), and releases the
 * player (Actor_work_clear) and resets this object when it finishes (mask 0x08000000 of D_80098A58).
 * The same function as st05's Stg_award_a_give (identical asm: tools/families.py). */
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

extern s16 St19_award_a_roll_angles[];

/* Step handler (a state machine on the byte `state`, cases 0 to 3 fall through to the next) of a turning object, the same
 * form as st04's Stg_award_a_turn: state 0 starts the sound 0x13C at its position unless f0D is 1, and sets the target heading
 * f0F to f0B + 0x10 (one eighth of a turn, 6 bits); state 1 does nothing but step on; state 2 turns f0B a step at a time
 * (rebuilding the matrix at 0x18) until it reaches f0F, then steps on after one more pass; state 3 posts f0E through
 * Player_post_request when f0D is 1 and f0E is not -1; state 4 waits for bit 27 of D_80098A58 to clear, then resets f09, the state
 * and the word at 0x48. */
void Stg_award_a_turn(StgRec *obj) {
    MATRIX *rot;
    s32 idx;

    switch (obj->state) {
    case 0:
        if (obj->f0D != 1) {
            Sound_queue_command_at(0x13C, &obj->f38);
        }
        obj->f0F = (obj->f0B + 0x10) & 0x3F;
        obj->state++;
    case 1:
        obj->state = obj->state + 1;
    case 2:
        if ((s8)obj->f0F != obj->f0B) {
            STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
            ((St05Orb *)obj)->m[1] = 0;
            ((St05Orb *)obj)->m[2] = 0x1000;
            ((St05Orb *)obj)->m[3] = 0;
            ((St05Orb *)obj)->m[4] = 0x1000;
            ((St05Orb *)obj)->m[5] = 0;
            ((St05Orb *)obj)->m[6] = 0;
            ((St05Orb *)obj)->m[7] = 0;
            idx = obj->f0B & 7;
            rot = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
            RotMatrixZ((s32)((u32)(u16)St19_award_a_roll_angles[idx] << 16) >> 18, rot);
            RotMatrixY((u32)obj->f0B << 6, rot);
            obj->f0B = (obj->f0B + 1) & 0x3F;
        } else if (obj->state == 2) {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (obj->f0D == 1 && (s8)obj->f0E != -1) {
            Player_post_request((s32)PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
        }
        obj->state = obj->state + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f09 = 0;
            obj->state = 0;
            STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
        }
        break;
    }
}

u8 *Pool_take_classE0_object(void);
/* Spawns a child record from Pool_take_classE0_object(): it copies rec's f00/f02 and f38 (raised by 0x50),
 * links back to rec through the word at +0x44 and starts at state 2. rec then moves to state 1,
 * resets its matrix at +0x18 to the identity and turns it about Y by (s8)f0F * 64.
 * Nothing happens when no record is free. */
void Stg_award_a_part_spawn(StgRec *rec) {
    StgRec *child;

    child = (StgRec *)Pool_take_classE0_object();
    if (child != NULL) {
        /* Carry Q1: allocator-returned child may alias rec; asm reads f00 before
         * its independent child f03 store, so this direct assignment goes first. */
        child->f00 = rec->f00;
        child->f03 = 2;
        child->f02 = rec->f02;
        child->f38 = rec->f38;
        child->f38.y = rec->f38.y - 0x50;
        child->f09 = 0;
        child->f0B = 0;
        STG_SET_HALF_PAIR_WORD(child->vel_x, child->vel_y, PS1_A(rec));
        Table_lookup_entry_stage((u8 *)child, &child->f03);
        rec->f03 = 1;
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
        STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
        rec->f1C = 0;
        rec->f20 = 0x1000;
        rec->f24 = 0;
        rec->f28 = 0x1000;
        rec->f2C = 0;
        rec->f30 = 0;
        rec->f34 = 0;
        /* NEEDED (formlint): removing (s8) changes 1 line, 216 -> 216 B. */
        RotMatrixY((s8)rec->f0F * 64, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout: matrix view at +0x18 (8 words), libgte call */
        rec->f09 = 0;
    }
}

/* Object handler (table caller not visible in C): builds the object's rotation
 * matrix at +0x18 as identity, then rotates it about Z by St19_award_a_roll_angles[f0B & 7] >> 2
 * and about Y by f0B << 6. No return value. */
void Stg_award_a_part_pose(StgRec *rec) {
    s32 i = rec->f0B & 7;
    MATRIX *m = (MATRIX *)((u8 *)rec + 0x18); /* PS1-layout */

    STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    rec->f1C = 0;
    rec->f20 = 0x1000;
    rec->f24 = 0;
    rec->f28 = 0x1000;
    rec->f2C = 0;
    rec->f30 = 0;
    rec->f34 = 0;
    RotMatrixZ(St19_award_a_roll_angles[i] >> 2, m);
    RotMatrixY(rec->f0B << 6, m);
}

void Stg_award_a_burst_spawn(StgRec *arg0);
/* Step of a pickup rising out of its holder (st0d's Stg_award_a_part_move): the holder record is at 0x44. Step 0 starts the 16.16
 * height at 0x48 from f38.y with an upward speed 0x200000 at 0x4C; step 1 lets the holder know (Stg_award_a_burst_spawn) when its
 * f0C word says 0x1001xx; step 2 moves the pickup up under gravity (0x40000 per frame) while spinning it (matrix at 0x18: Z
 * tilt from St19_award_a_roll_angles by the holder's heading, Y by f0F) until it falls below the holder's top (f38.y - 0x50), when the
 * holder is reset to state 1 with a fresh matrix of its own heading and this record is freed (Pool_defer_classE0_free).
 * The same function as st04's Stg_award_a_part_move (identical asm: tools/families.py). */
void Stg_award_a_part_move(StgRec *r) {
    StgRec *holder = PS1_P(StgRec, ((StgRecWords *)r)->w44); /* PS1-layout: the holder record's address at 0x44 */
    s32 top;
    u16 y; /* the new height's halfword, kept narrow: a u32 or s32 local changes 15 lines (8 bytes shorter) */

    switch (r->f09) {
    case 0:
        STG_SET_HALF_PAIR(r->accel_x, r->accel_y, 0, 0x20); /* the 16.16 speed at 0x4C */
        r->f09 = 1;
        *(s32 *)((u8 *)r + 0x48) = (s32)((u32)r->f38.y << 0x10); /* PS1-layout: the 16.16 height at 0x48 */
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)holder + 0xC) & 0xFFFF00) == 0x100100) { /* PS1-layout: the word over f0C..f0F */
            Stg_award_a_burst_spawn(holder);
        }
        r->f09 = r->f09 + 1;
        /* fallthrough */
    case 2:
        top = (s16)(holder->f38.y - 0x50); /* the halfword wrap of the subtraction is kept: without the cast 17 lines change */
        *(s32 *)((u8 *)r + 0x48) = *(s32 *)((u8 *)r + 0x48) - *(s32 *)((u8 *)r + 0x4C); /* PS1-layout: height and speed words */
        y = r->f4A;
        r->f38.y = y;
        *(s32 *)((u8 *)r + 0x4C) = *(s32 *)((u8 *)r + 0x4C) + 0xFFFC0000; /* PS1-layout: the speed word */
        if (top < (s16)y) {
            holder->f03 = 0;
            holder->f08 = 1;
            holder->f09 = 0;
            STG_SET_HALF_PAIR(holder->vel_z, holder->f4A, 0, 0); /* the holder's words at 0x48 and 0x4C */
            STG_SET_HALF_PAIR(holder->accel_x, holder->accel_y, 0, 0);
            Table_lookup_entry_stage((u8 *)holder, (u8 *)holder + 3); /* PS1-layout: the record and its byte at 3 */
            /* identity matrix written word by word, as the original does */
            STG_SET_HALF_PAIR(holder->pos.z, holder->pos.w, 0x1000, 0); /* matrix view at +0x18 (8 words) */
            ((St05Orb *)holder)->m[1] = 0;
            ((St05Orb *)holder)->m[2] = 0x1000;
            ((St05Orb *)holder)->m[3] = 0;
            ((St05Orb *)holder)->m[4] = 0x1000;
            ((St05Orb *)holder)->m[5] = 0;
            ((St05Orb *)holder)->m[6] = 0;
            ((St05Orb *)holder)->m[7] = 0;
            RotMatrixX(0, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            RotMatrixY((u32)holder->f0B << 6, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            RotMatrixZ(0, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            Pool_defer_classE0_free((u8 *)r);
            return;
        }
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0); /* matrix view at +0x18 (8 words) */
        ((St05Orb *)r)->m[1] = 0;
        ((St05Orb *)r)->m[2] = 0x1000;
        ((St05Orb *)r)->m[3] = 0;
        ((St05Orb *)r)->m[4] = 0x1000;
        ((St05Orb *)r)->m[5] = 0;
        ((St05Orb *)r)->m[6] = 0;
        ((St05Orb *)r)->m[7] = 0;
        RotMatrixZ(St19_award_a_roll_angles[holder->f0B & 7], (MATRIX *)((u8 *)r + 0x18)); /* PS1-layout */
        RotMatrixY((s32)((u32)(s8)r->f0F << 6), (MATRIX *)((u8 *)r + 0x18)); /* PS1-layout */
        holder->f0B = holder->f0B + 1;
        return;
    }
}

/* Returns 1 if the word at f0C masked with 0xFFFF00 is not 0x100100, the word at f44 is 0 or
 * Sce_flag_test(word f44) != 0, Sce_flag_test(signed f0C + 0x400) == 0 and signed f0E != -1; otherwise 0. */
s32 Stg_award_a_ready(StgRec *r) {
    u32 flag;

    flag = ((StgRecWords *)r)->w44 /* PS1-layout */;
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

u8 *Pool_take_class20_actor(void);
/* For i = 0..2: n = Pool_take_class20_actor(); if non-null: n f00 = 1, f02 = 0x10, f04 = 1, n pos = rec f38,
 * n f56 = i * 0x600, n f1C, f20, f24 = pos x, y, z << 16. */
void Stg_award_a_burst_spawn(StgRec *r) {
    s32 i;
    StgRec *n;

    i = 0;
    do {
        n = (StgRec *)Pool_take_class20_actor();
        if (n != NULL) {
            n->f00 = 1;
            n->f02 = 0x10;
            n->f04 = 1;
            n->pos = r->f38;
            n->f56 = (i & 0xFF) * 0x600;
            n->f1C = (s32)((u32)n->pos.x << 16);
            n->f20 = (s32)((u32)n->pos.y << 16);
            n->f24 = (s32)((u32)n->pos.z << 16);
        }
        i += 1;
    } while ((u32) (i & 0xFF) < 3U);
}


/* Hit_queue_test(rec, 7, 0, 0), St19_award_b_handlers[f08](rec); sp = copy of the 8 bytes at f38 with their field b reduced by
 * 0x2D; Nearobj_append_single(&sp, 0x32, 0, 0x8000, byte 1 of rec, rec + 0x48, 0x04000000, 0, 0x80); word at f48 = 0. */
void Stg_award_b_update(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgPos pt;

    Hit_queue_test((u8 *)r, 7, 0, 0);
    PS1_FN(StgFn, St19_award_b_handlers[r->f08])(r);
    pt = r->f38;
    pt.y -= 0x2D;
    Nearobj_append_single((u8 *)&pt, 0x32, 0, 0x8000, ((u8 *)r)[1], (u8 *)r + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
}

extern u8 St19_award_b_reach_box[];
/* Starts the object: moves the halfword at 0x3E into the word at 0x44, marks f00 with 6, registers it, sets its matrix at 0x18 to an identity turned by f0F * 0x400 around Y, grey colour, the data at St19_award_b_reach_box and advances f08.
 * The same function as st04's Stg_award_b_init (identical asm: tools/families.py). */
void Stg_award_b_init(StgRec *r) {
    s32 saved;
    /* unused frame slot shared with the sibling functions Stg_award_a_init (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger (0x28, not 0x18) */

    r->f00 |= 6; /* written first: its byte is read before the 0x3E halfword in the original */
    saved = ((St05Orb *)r)->spawn_flag;
    ((St05Orb *)r)->spawn_flag = 0;
    ((St05Orb *)r)->f44 = saved;
    Table_lookup_entry_stage((u8 *)r, (u8 *)r + 3); /* PS1-layout */
    /* raw word stores for the identity matrix, as in the original (sw of 0x1000 / 0): typed halfword stores would emit sh stores */
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    ((St05Orb *)r)->m[1] = 0;
    ((St05Orb *)r)->m[2] = 0x1000;
    ((St05Orb *)r)->m[3] = 0;
    ((St05Orb *)r)->m[4] = 0x1000;
    ((St05Orb *)r)->m[5] = 0;
    ((St05Orb *)r)->m[6] = 0;
    ((St05Orb *)r)->m[7] = 0;
    RotMatrixY((u32)(s32)(s8)r->f0F << 0xA, (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
    r->f40 = 0x808080;
    r->f10 = (s32)PS1_A(St19_award_b_reach_box);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    STG_SET_HALF_PAIR(r->accel_x, r->accel_y, 0, 0);
    r->f08++;
}

/* If D_800B5334 == rec, f08++. If the word at f48 is negative, f08 = 3. */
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

/* p = Pool_take_small_effect(); if non-null: p f00 = 5, f02 = 0x80, f03 = 0x41, p f38 = rec f38 with y - 0x28;
 * then Pool_defer_classE0_free(rec). */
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

    flag = ((StgRecWords *)r)->w44 /* PS1-layout */;
    if (flag == 0 || Sce_flag_test(flag) != 0) {
        if (Sce_flag_test(r->f0C + 0x400) == 0) {
            if ((s8)r->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

/* parent = the record pointed to by f2C. f0D--; if f0D == 0 or parent f08 == 2, f0D = 0 and f08++. With c = f0D,
 * word at 0x18 = c + (c << 8) + (c << 16) + 0x2E000000; u16 at 0x24 += signed f0F; u16 at 0x1E += f28. */
void Stg_particle_fade_step(StgRec *r) {
    StgRec *parent = PS1_P(StgRec, r->f2C);
    s32 c;

    r->f0D--;
    if (r->f0D == 0 || parent->f08 == 2) {
        r->f0D = 0;
        r->f08++;
    }
    c = r->f0D;
    ((StgFx *)r)->f18 = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000;
    /* (s8) kept: without it 5 differing lines (140 -> 132 B) (formlint) */
    ((StgRecPosHalves *)r)->f24_lo += (s8)r->f0F; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x1E) += r->f28;
}

/* f00 |= 2, f08++, Stg_particle_fade_step(rec). */
void Stg_particle_start(StgRec *r) {
    r->f00 |= 2;
    r->f08++;
    Stg_particle_fade_step(r);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St19_defer_record_48_free_E798(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St19_fading_particle_states[];

/* Runs the state handler of a stage record: calls the function that the table St19_fading_particle_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_dispatch_fading_particle_state(StgRec *obj) {
    PS1_FN(StgFn, St19_fading_particle_states[obj->f08])(obj);
}

u8 *Pool_take_small_effect(void);
/* f0B++; when it reaches 8, p = Pool_take_small_effect(); if non-null: p byte 0 = 1, byte 3 = 1, byte 6 = f06, byte 0xC = 0,
 * byte 0xD = (rand() & 7) * 2 + 0x40, u16 0x1C = rec u16 0x1C + (rand() & 0xF), u16 0x1E = rec u16 0x1E,
 * u16 0x20 = rec u16 0x20 + (rand() & 0xF), word 0x14 = 0x3D48004E, byte 0x22 = (rand() & 3) * 0x20 + 0x20,
 * byte 0x23 = 0, u16 0x24 = signed f0E, byte 0xF = f0F, word 0x28 = f28, word 0x2C = a pointer to rec;
 * then Stg_dispatch_fading_particle_state(p) is called rec u16 0x26 times, rec u16 0x26 = 0 and f0B = rand() & 3. */
void Stg_particle_emitter_step(StgRec *rec) {
    u8 *p;
    s32 i;
    s32 r;

    if (++rec->f0B == 8) {
        p = Pool_take_small_effect();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            p[6] = rec->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = ((StgRecPosHalves *)rec)->f1C_lo + (rand() & 0xF); /* PS1-layout */
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)rec + 0x1E);
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = ((StgRecPosHalves *)rec)->f20_lo + r; /* PS1-layout */
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            *(u16 *)(p + 0x24) = (s8)rec->f0E;
            p[0xF] = rec->f0F;
            *(u32 *)(p + 0x28) = rec->f28;
            *(u32 *)(p + 0x2C) = PS1_A(rec);
            for (i = 0; i < *(u16 *)((u8 *)rec + 0x26); i++) {
                Stg_dispatch_fading_particle_state((StgRec *)p);
            }
            *(u16 *)((u8 *)rec + 0x26) = 0;
            rec->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (St19_effect_kind_handlers[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_particle_emitter_run(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        Stg_dispatch_fading_particle_state((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        Stg_particle_emitter_step((StgRec *)h);
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* p = Pool_take_small_effect(); if non-null: p byte 0 = 1, bytes 2, 3 = 0, byte 0xC = 0, byte 0xE = a, byte 0xF = b,
 * u16 0x1C, 0x1E, 0x20 = pos[0..2], u16 0x26 = n, byte 6 mask 0x20 set if flag != 0 else cleared, word 0x28 = w;
 * then Stg_particle_emitter_step(p) is called n times. Returns p. */
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = Pool_take_small_effect();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            Stg_particle_emitter_step((StgRec *)p);
        }
    }
    return p;
}

extern u32 St19_colour_pulse_states[];
extern u32 St19_colour_pulse_source_handlers[];

/* If f0D == 0, calls St19_colour_pulse_source_handlers[f03](rec); else calls St19_colour_pulse_states[f08](rec). */
void StgFx_dispatch_source_or_child(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, St19_colour_pulse_source_handlers[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, St19_colour_pulse_states[((StgRec *)h)->f08])((StgRec *)h);
    }
}

/* If (f0B & 0xF) == 0: n = Pool_take_small_effect() (not checked for null); n kind = 3, n f2 = f0C, n f3 = f3, n f0C = f0C,
 * n f0D = 1, n f0E = f0E, n f1C, f1E, f20 = f1C, f1E, f20, n f14 = 0x3D48000E if signed f0E == 7 else 0x3D48002E,
 * n f18 = 0x2E000000, n f22 = 0xA0, n f23 = 0x60, n f24 = 0x10, n f0B = 0x4E if n f3 == 0 else 0xF0.
 * Then if f0B >= 0x10, Pool_release_small_effect(rec). f0B++. */
void Stg_colour_pulse_emit_step(StgRec *r) {
    StgFx *a = (StgFx *)r;
    StgFx *n;

    if (!(a->f0B & 0xF)) {
        n = (StgFx *)Pool_take_small_effect();
        n->flag = 3;
        /* a->f0C re-read at each use: a local copy gives 7 differing lines (292 -> 284 B) (formlint) */
        n->kind = a->f0C;
        n->f3 = a->f3;
        n->f0C = a->f0C;
        n->f0D = 1;
        n->f0E = a->f0E;
        n->f1C = a->f1C;
        n->f1E = a->f1E;
        n->f20 = a->f20;
        if ((s8)n->f0E == 7) {
            n->f14 = 0x3D48000E;
        } else {
            n->f14 = 0x3D48002E;
        }
        n->f18 = 0x2E000000;
        n->f22 = 0xA0;
        n->f23 = 0x60;
        n->f24 = 0x10;
        if (n->f3 == 0) {
            n->f0B = 0x4E;
        } else {
            n->f0B = 0xF0;
        }
    }
    if (a->f0B >= 0x10) {
        Pool_release_small_effect((u8 *)a);
    }
    a->f0B++;
}

extern s32 D_80118308[];

/* w = the word at 0x18. Switch on f03. 0: if f0B < 0x3F, then if f0B < 0x21, w -= D_80118308[signed f0E] * 4;
 * else (f0B >= 0x3F) w += D_80118308[signed f0E] * 8. 1: if f0B >= 0xE1, w += D_80118308[signed f0E] * 8.
 * Then f0B--; if f0B == 0, f08++. */
void Stg_colour_pulse_step(StgRec *r) {
    switch (r->f03) {
    case 0:
        if (r->f0B < 0x3F) {
            if (r->f0B < 0x21) {
                /* r->f0E re-read at each use: a local copy gives 13 differing lines (212 -> 200 B) (formlint) */
                ((StgFx *)r)->f18 -= D_80118308[(s8)r->f0E] * 4;
            }
        } else {
            ((StgFx *)r)->f18 += D_80118308[(s8)r->f0E] * 8;
        }
        break;
    case 1:
        if (r->f0B >= 0xE1) {
            ((StgFx *)r)->f18 += D_80118308[(s8)r->f0E] * 8;
        }
        break;
    }
    r->f0B--;
    if (r->f0B == 0) {
        r->f08++;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St19_defer_record_48_free_ED08(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St19_puff_emitters[];
extern u32 St19_puff_particles[];

/* If f0D == 0, calls St19_puff_emitters[f03](rec); else calls St19_puff_particles[f03](rec).
 * The puff effect's step: emitter types (Stg_puff_emit_*) while f0D is 0, particle types (Stg_puff_particle_*) after. */
void Stg_puff_fx_step(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, St19_puff_emitters[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, St19_puff_particles[((StgRec *)h)->f03])((StgRec *)h);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a short-lived spark effect record (called by the pool dispatcher Effect_step_stage_pool once a frame): every 4th count of its age (f09 below 7) it takes a free record
 * (Pool_take_small_effect) and copies its position words, colour (f0C) and owner bytes into it as a kind-3 trail record living 8 frames (f0E) with the fixed colour words
 * 0x3D48004E / 0x2E404040, a start brightness of 0x20 and a size of 1 or 2; the age advances by 0 or 1 a frame, and at 7 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_emit_short (identical asm: tools/families.py). */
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

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* A third spark step with a life count (f0E, a signed byte of frames left; an odd/even count picks the drift): while it is above 0, every 3rd count the brightness f22 (below 0x80) rises by 0x20;
 * the position words f1C and f20 each drift by a random 0 or 1, f1E falls by 1 or 2 (the count's parity) plus a random 0 or 1, and on an even count the size f24 grows by 1; the word f18 steps by -0x20202
 * and the count falls by 1. At 0 or below the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_short (identical asm: tools/families.py). */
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
 * 0..3 on each axis, its size is 2 or 3, and the age advances by 0..3 a frame.
 * The same function as st05's Stg_puff_emit_long (identical asm: tools/families.py). */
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

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a kind-3 trail record: f0E is its remaining life in frames. While it is above 0, every frame the position words f1C and f20 drift by a random 0 or 1 and f1E falls by
 * 1 or 2 plus a random 0 or 1 (2 on even lives, 1 on odd); on every 6th life (life % 6 == 0) the brightness f22 first grows by 0x20 while it is below 0x80; the size f24 grows on
 * even lives, the colour word f18 goes darker by 0x20202 and the life counts down. At 0 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_long (identical asm: tools/families.py). */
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

/* If f0F == 1: if (f09 & 7) == 0, fx = Pool_take_small_effect(); if non-null: fx kind = 3, fx f2, f3, f0C = f2, f3, f0C,
 * fx f0D = 1, fx f0E = 0x40 - (rand() & 0xF), fx f0F = f0F, fx f1C = f1C - (rand() & 0x7F), fx f20 = f20 -
 * (rand() & 0x7F), fx f1E = f1E, fx f14 = 0x3D48004E, fx f18 = 0x2E404040, fx f22 = 0x20, fx f23 = 0, fx f24 =
 * (rand() & 0x3F) + 0xDC. Then, whether or not that ran, f09 += rand() & 3. */
void Stg_puff_emit_continuous(StgRec *r) {
    StgFx *src = (StgFx *)r;
    StgFx *fx;

    if (src->f0F == 1) {
        if (!(src->f09 & 7)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = src->kind;
                fx->f3 = src->f3;
                fx->f0C = src->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = 0x40 - (rand() & 0xF);
                fx->f0F = src->f0F;
                fx->f1C = src->f1C - (rand() & 0x7F);
                fx->f20 = src->f20 - (rand() & 0x7F);
                fx->f1E = src->f1E; /* f1E before f14/f18: store order kept for the match */
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        src->f09 += rand() & 3;
    }
}

/* The record func_8011408C steps (a falling debris piece: PS1-layout, 0x26 bytes seen): a life counter at 0xE, a word at 0x18 and four halfwords at 0x1C..0x24. */
typedef struct {
    u8 pad00[0x0E];
    s8 life;    /* 0x0E */
    u8 pad0F[0x09];
    s32 colour;    /* 0x18 */
    u16 x;    /* 0x1C */
    u16 y;    /* 0x1E */
    u16 z;    /* 0x20 */
    u8 pad22[2];
    u16 size;    /* 0x24 */
} Stg114Debris;
PS1_LAYOUT(Stg114Debris, 0x28);
/* If signed f0E > 0: f1C -= rand() & 7, f20 -= rand() & 7, f1E = f1E - 0xA - (rand() & 7), f0E--, f24 += 2,
 * word at f18 += 0xFFFEFEFF. Otherwise Pool_release_small_effect(rec). */
void Stg_puff_particle_fast(StgRec *h) {
    Stg114Debris *p = (Stg114Debris *)h; /* PS1-layout */

    if (p->life > 0) {
        p->x = p->x - (rand() & 7);
        p->z = p->z - (rand() & 7);
        p->y = (u16)(p->y - 0xA) - (rand() & 7); /* the narrow cast of the first step keeps cc1 from folding 0xA into the random term */
        p->life--;
        p->size += 2;
        p->colour += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* A spawner: makes kind-3 copies of this record at random offsets from pool records (Pool_take_small_effect)
 * until its count f09 reaches 7, and frees itself (Pool_release_small_effect) when done.
 * The same function as st05's Stg_puff_emit_burst (identical asm: tools/families.py). */
void Stg_puff_emit_burst(StgRec *r) {
    StgFx *fx; /* every use of r is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

    if (((StgFx *)r)->f09 < 7U) {
        if (!(((StgFx *)r)->f09 & 3)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = ((StgFx *)r)->kind;
                fx->f3 = ((StgFx *)r)->f3;
                fx->f0C = ((StgFx *)r)->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = ((StgFx *)r)->f0E - (rand() & 0xF);
                fx->f0F = ((StgFx *)r)->f0F;
                fx->f1C = ((StgFx *)r)->f1C - (rand() & 0x3F);
                fx->f20 = ((StgFx *)r)->f20 - (rand() & 0x3F);
                fx->f1E = ((StgFx *)r)->f1E;
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x1F) + 0xA0;
            }
        }
        ((StgFx *)r)->f09 += rand() & 1;
        return;
    }
    Pool_release_small_effect((u8 *)r);
}

/* If signed f0E > 0: f1C -= rand() & 3, f20 -= rand() & 3, f1E -= f0F + (rand() & 3), f0E--, f24 += 2, word at
 * f18 += 0xFFFEFEFF. Otherwise Pool_release_small_effect(rec). */
void Stg_puff_particle_burst(StgRec *r) {
    if (*(s8 *)&((StgFx *)r)->f0E > 0) {
        ((StgFx *)r)->f1C = ((StgFx *)r)->f1C - (rand() & 3);
        ((StgFx *)r)->f20 = ((StgFx *)r)->f20 - (rand() & 3);
        ((StgFx *)r)->f1E = ((StgFx *)r)->f1E - (((StgFx *)r)->f0F + (rand() & 3));
        ((StgFx *)r)->f0E--;
        ((StgFx *)r)->f24 += 2;
        ((StgFx *)r)->f18 += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)r);
}

extern u32 St19_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St19_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St19_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St19_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st19/nonmatchings/text_8010B7F4", D_80100420);

INCLUDE_RODATA("asm/us/ovl/st19/nonmatchings/text_8010B7F4", D_80100424);
