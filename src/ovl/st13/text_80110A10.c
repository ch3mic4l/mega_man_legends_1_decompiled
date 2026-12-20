#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgnear.h"
#include "objhdr.h"
#include "ovl/stgsteer.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "stage_id.h"
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_actor_enter_phase1_clip_0F(void *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
extern u8 St13_pool_20_handler_rows[];
extern u8 St13_pool_40_handler_rows[];
extern u8 St13_pool_60_handlers[];
extern u8 St13_stage_effect_kind_handlers[];
extern u8 St13_pool_C0_handlers[];
extern u8 St13_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Stg_area_start_transition_0_on_flag_7B0(TitleCtl *);
void St13_idle_area_0A_and_0D(TitleCtl *);
void Scene_spawn_list(void *);
extern u8 St13_area_11_spawn_list[];
void St13_spawn_list_set_FF_72A4_11(TitleCtl *);
void St13_clear_scene_flags_621_to_63A(void);
extern s32 St13_area_12_spawn_list;
void St13_start_entry_script_and_clear_scene_flags(TitleCtl *);
s32 Stg_flag_1FF_set(TitleCtl *);
void Sce_flag_clear(u32 arg0);
extern u32 St13_actor_chaser_handlers[];
void St13_dispatch_actor_chaser(ObjHdr *arg0);
void Stg_actor_idle_until_hit(StgRec *);
void Stg_actor_anim_then_return_to_chase(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_actor_chase_lead_in(StgRec *);
void Stg_actor_chase_player(StgRec *);
void Stg_dispatch_zero_or_other_state_b(StgRec *arg0);
void Stg_step_actor_chaser_mode_03_idle(StgRec *);
void Stg_actor_charge_until_anim_end(StgRec *);
void Stg_actor_turn_until_anim_end(StgRec *);
void Stg_dispatch_zero_or_other_state_c(StgRec *arg0);
extern u32 St13_actor_chaser_knockdown_handlers[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_return_to_chase(u8 *arg0);
void St13_defer_class40_free_1D1C(StgRec *arg0);
extern u32 St13_spark_emitter_handlers[];
void St13_dispatch_spark_emitter(ObjHdr *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St13_enemy_shot_handlers[];
void St13_dispatch_enemy_shot(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
extern u32 St13_leaper_handlers[];
void St13_dispatch_leaper(ObjHdr *arg0);
void Stg_leaper_tilt_forward(StgRec *);
void Stg_leaper_walk_step(StgRec *);
void Stg_dispatch_zero_or_other_state_d(StgRec *arg0);
void Stg_leaper_turn_to_player(StgRec *);
void Stg_leaper_approach_step(StgRec *);
void Stg_dispatch_zero_or_other_state_e(StgRec *arg0);
void Stg_leaper_leap_air(StgRec *);
void Stg_leaper_leap_rebound_fall(StgRec *);
void Stg_dispatch_zero_or_other_state_f(StgRec *arg0);
void St13_defer_record_10C_free_45F8(StgRec *arg0);
extern u32 St13_sprite_fx_handlers[];
void St13_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St13_fx_subtype_handlers[];
void Stg_dispatch_subtype(ObjHdr *arg0);
extern u32 St13_wandering_spark_handlers[];
void St13_dispatch_wandering_spark(StgFx *arg0);
extern u32 St13_watch_handlers[];
void St13_dispatch_watch(ObjHdr *arg0);
extern u32 St13_object_subtype_handlers[];
void Stg_dispatch_subtype_b(ObjHdr *arg0);
extern u32 St13_entry_object_handlers[];
void St13_dispatch_entry_object(StgFx *arg0);
void St13_defer_classE0_free_5EF4(StgRec *arg0);
extern u32 St13_burst_object_handlers[];
void St13_dispatch_burst_object(StgFx *arg0);
extern u32 St13_burst_object_phase_handlers[];
void Stg_dispatch_held_burst_phase(StgRec *arg0);
void St13_defer_classE0_free_69F4(StgRec *arg0);
void St13_dispatch_burst_object_b(StgFx *arg0);
void Stg_step_subtype_3_idle(StgFx *arg0);
extern u32 St13_player_contact_state_handlers[];
void Stg_player_contact_state_run(StgRec *arg0);
void Stg_player_contact_idle_after_tip_over(StgRec *arg0);
void Stg_player_contact_release(StgRec *arg0);
void Stg_step_subtype_5_idle(StgFx *arg0);
void St13_defer_classE0_free_7318(StgRec *);
void Stg_hit_switch_idle_unpressed(StgRec *);
void Stg_obj_child_release(u8 *arg0);
extern u32 St13_player_area_trigger_handlers[];
void St13_dispatch_player_area_trigger_states(ObjHdr *arg0);
void Stg_obj_squash_init(StgRec *arg0);
extern u32 St13_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St13_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St13_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St13_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St13_near_mode1_delays[][16];
extern u8 St13_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St13_near_mode1_turn_delays[];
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
extern u32 St13_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St13_near_mode2_delays[][16];
extern u8 St13_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St13_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St13_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St13_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St13_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St13_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St13_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St13_near_walk_speeds[];
void St13_defer_record_3C0_free_C400(StgRec *arg0);
void Stg_actor_variant_release(StgRec *arg0);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
extern u32 St13_close_range_states[];
void Stg_dispatch_state_b(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(StgRec *arg0);
extern u32 St13_ground_obj_mode5_handlers[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void St13_defer_record_3C0_free_09F0(StgRec *arg0);
void Scene_add_fade_step(s32);
s32 Math_distance_3s16_rec(u8 *, u8 *);
s32 Contact_move_actor(u8 *);
void Stg_walker_pick_turn_rate(StgRec *arg0, u32 arg1);
s32 Stg_walker_wait_select(StgRec *arg0);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_walker_fall_to_ground(StgRec *arg0, u32 arg1);
void Stg_walker_turn_back_after_hits(StgRec *arg0, s32 arg1);
s32 Stg_walker_check_player_behind(StgRec *r);

/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1.
 * Slot 1 of the walking object's two-entry handler table St13_walker_handlers. */
void Stg_walker_step(StgRec *obj) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 turn;
    u32 hit;
    s32 limit;
    /* NEEDED (formlint plain variants): local n: s16 -> s32: 27 differing lines, size 860 -> 856 B. */
    s16 n;

    if (sub->state_flags & 0x20000000) {
        Scene_add_fade_step(2);
        obj->f08 = 6;
        obj->f09 = 0;
        return;
    }
    if (Stg_walker_wait_select(obj) != 0) {
        obj->f08 = 4;
        obj->f09 = 0;
        return;
    }
    sub->dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)obj);
    switch (obj->f09) {
    case 0:
        sub->countdown = rand() & 0xFF;
        obj->f09 += 1;
        /* fallthrough */
    case 1:
        if (!(Stg_walker_check_player_behind(obj) & 0xFF)) {
            return;
        }
        if (sub->dist < 0x12C) {
            obj->vel_x = 0x80;
            if ((u8)obj->anim_id != 2) {
                Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            }
        } else {
            obj->vel_x = 0x40;
            if ((u8)obj->anim_id != 1) {
                Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
            }
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        Stg_walker_fall_to_ground(obj, hit);
        limit = obj->f0D;
        if (limit != 0 && limit < (Math_distance_3s16_rec((u8 *)&obj->pos, (u8 *)&sub->target) >> 7)) {
            obj->vel_x = 0x80;
            if ((u8)obj->anim_id != 2) {
                Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            }
            sub->countdown = (s32)((u32)(u8)obj->f0D << 0x18) >> 0x16; /* the signed byte times 4 as shifts; the plain (s8)obj->f0D * 4 changes the code (36 listing lines, the function size) */
            obj->f09 = 0xA;
        } else {
            Stg_walker_pick_turn_rate(obj, hit);
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
            Stg_walker_turn_back_after_hits(obj, hit);
            if (obj->vel_y == 0) {
                if (sub->countdown == 0) {
                    obj->f09 += 1;
                    sub->countdown = (rand() & 0x1F) + 1;
                    return;
                }
                sub->countdown = sub->countdown - 1;
            }
        }
        break;
    case 2:
        if (obj->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
            obj->vel_x = 0;
            obj->vel_y = 0;
            obj->f09 += 1;
        }
    case 3:
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 10:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&sub->target, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 11:
        /* NEEDED (formlint plain variants): mask & 0xFF removed: 31 differing lines, size 860 -> 856 B. */
        if (!(Stg_walker_check_player_behind(obj) & 0xFF)) {
            break;
        }
    case 15:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        Stg_walker_fall_to_ground(obj, Contact_move_actor((u8 *)obj));
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 20:
        n = Bearing_step_toward_angle(sub->heading, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + n) & 0xFFF;
        if (n == 0) {
            obj->f09 = 1;
        }
        break;
    }
}

/* Stores d = Actor_position_distance(Player_work, record) in the word at +0x350. With f09 0: when d < 0x12C,
 * Actor_anim_select_yaw_pose(record, 4, 0), f0B = 0, f09 += 1. With f09 1: when (s8)fA7 < 0,
 * Actor_anim_select_yaw_pose(record, 0, 0), f08 = 1, f09 = 0, f0B = 0. */
void Stg_walker_wake_when_near(StgRec *rec) {
    u32 d;
    u32 v;

    d = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)rec);
    v = rec->f09;
    ((StgSteerSub *)((u8 *)rec + 0x348))->dist = d; /* PS1-layout */
    switch (v) {
    case 0:
        if (d < 0x12C) {
            Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
            rec->f0B = 0;
            rec->f09 = rec->f09 + 1;
        }
        return;
    case 1:
        if (rec->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
            rec->f08 = 1;
            rec->f09 = 0;
            rec->f0B = 0;
        }
        break;
    }
}

extern s8 Game_stage[];

/* Advance the stage-intro state, coordinate the scene camera and update player control.
 * The PC form is checked against the family asm model in st12_Stg_intro_step.
 * Slot 2 of st13's intro table (as st10's Stg_intro_step): the copy of Stg_intro_step. */
/* FAKEMATCH(parked-const): the zero turn is parked in an s16 local that the switch adds to f56 and tests (a constant parked in a local, refused 2026-11-01) */
void Stg_intro_step(StgRec *rec) {
    PL_WORK *pl;
    s16 turn = 0; /* the original keeps this zero in a saved register (cc1 does not fold it across the switch): the turn added to f56 and the test before the wait; plain constants change the code */
    s32 mode = rec->f09;

    pl = (PL_WORK *)Player_work;
    switch (mode) {
    case 0:
        if ((u8)rec->anim_id != 3) { /* unsigned byte load (lbu) */
            Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
            rec->f0B = 0;
            rec->f09 = rec->f09 + 1;
        }
        /* fallthrough */
    case 1:
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        if (turn == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, rec->f0C);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* rec->f0C is read twice, as the original does: a cached local changes 53 lines */
            if (Game_stage[0] == STAGE_OLD_CITY_SOUTH_GATE && rec->f0C == 0 && !(D_80098A58 & 0xFF)) {
                rec->f09 = 0x14;
                break;
            }
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            if ((u8)rec->anim_id != 3) {
                rec->f08 = 1;
                rec->f09 = 0;
            }
        }
        break;
    case 20:
        rec->f00 &= 0xFD;
        rec->f09++; /* the increment form: `rec->f09 = rec->f09 + 1` here changes 4 lines */
        break;
    case 3:
    case 21:
        Camera_move_end_scene_restore();
        rec->f09 = rec->f09 + 1;
        break;
    case 22:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            Sce_flag_set(0x238U);
            pl->f00 |= 2;
            Pool_defer_class20_free((u8 *)rec);
        }
        break;
    }
}

/* f08 = 1, f09 = 0. */
/* Selects walker step mode: f08 = 1 and f09 = 0. */
void Stg_walker_enter_step(StgRec *rec) {
    rec->f08 = 1;
    rec->f09 = 0;
}

extern s16 D_800B5206[];
/* Actor state machine (state 0: init, then 1): while the sub-record flag 0x2000000 is set it snaps the position back and stops;
 * else it moves by f44, slows f44 by the decay at sub+0x1C, snaps the position back when it is over 0x1000 from the target,
 * and resets to state 0 when fA7 < 0. Calls Actor_move_by_heading, Contact_move_actor, Contact_reflect_speed, Math_distance_3s16_rec, Stg_walker_fall_to_ground.
 * The same function as st10's Stg_walker_slide_on_player_heading (identical asm: tools/families.py).
 * Slot 6 of the walker's state table (Stg_walker_run dispatches it); Stg_walker_step selects it when bit 0x20000000 of the word at +0x354 is set. Case 0 takes the player's heading (D_800B5206 = Player_work f56) and speed 0x200, slowed by 0x18 a frame; at fA7 < 0 it returns to slot 1. */
void Stg_walker_slide_on_player_heading(StgRec *rec) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 contact;
    /* NEEDED s16: the fields are s16 (lh); as s32 speed/decel cost 16 and 19 differing lines (556 -> 552 B) */
    s16 speed;
    s16 decel;

    switch (rec->f09) {
    case 0:
        rec->f56 = D_800B5206[0];
        rec->vel_x = rec->vel_y = 0x200;
        sub->decel = 0x18;
        rec->f368 = 0;
        rec->f366 = 0;
        Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
        rec->f0B = 0;
        rec->f09 += 1;
        /* fallthrough */
    case 1:
        if (sub->state_flags & 0x2000000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            if ((u8)rec->anim_id != 0) {
                Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
                rec->f0B = 0;
            }
            break;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        contact = Contact_move_actor((u8 *)rec);
        if (contact != 0) {
            Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44) /* PS1-layout */, contact);
        }
        speed = rec->vel_x;
        decel = sub->decel;
        if ((speed >= 0 ? speed : -speed) <= (decel >= 0 ? decel : -decel)) {
            sub->decel = 0;
            rec->vel_x = 0;
        } else {
            rec->vel_x = speed >= 0 ? speed - decel : speed + decel;
        }
        if (Math_distance_3s16_rec((u8 *)&rec->pos, (u8 *)&sub->target) > 0x1000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        Stg_walker_fall_to_ground(rec, contact);
        if (rec->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
            rec->vel_x = rec->vel_y = rec->vel_z = 0;
            rec->f08 = 1;
            rec->f09 = 0;
            rec->f0B = 0;
        }
        break;
    }
}

s32 Actor_end_check(u8 *);
extern s16 Fade_timer;
void Actor_work_clear(u8 *);
/* The same function as st08's Stg_walker_appear_at_player (identical asm: tools/families.py). */
/* Runs a timed sequence that changes the player state and copies the
 * player's position into the actor. Steps the actor's movement, then calls
 * Actor_work_clear for the player and sets event flag 0x239.
 * Slot 7 of the walker's state table (Stg_walker_run dispatches it); the walker's init selects it when f03 == 2. It holds the player (kind 3) while it starts at the player's position 0x32 higher, waits until the steering countdown (+0x34C) == 0 (from 0xB4), then walks; when D_800987B0[0] == 0 it frees the player and returns to slot 1. */
void Stg_walker_appear_at_player(StgRec *rec) {
    PL_WORK *pl;
    StgSteerSub *sub;
    s32 mode = rec->f09; /* read before pl and sub are set: the original loads the mode first (identical code needs this order) */
    s32 timer;
    u8 next; /* narrow local kept: widening it changes 4 lines (the state and the position are loaded in the other order) */

    sub = (StgSteerSub *)((u8 *)rec + 0x348); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (mode) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 2:
        if (Fade_timer == 0) {
            Player_post_request((s32)PS1_A((u8 *)rec + 0x14) /* PS1-layout */, 2, 0, 5);
            rec->vel_x = 0x200;
            rec->f56 = 0xA8C;
            rec->f00 |= 2;
            sub->countdown = 0xB4;
            ((StgMove *)rec)->pos = pl->pos;
            ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
            sub->target = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = pl->fix;
            ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
            next = rec->f09 + 1;
            rec->pos.y = rec->pos.y - 0x32;
            rec->f09 = next;
        }
        break;
    case 3:
        timer = (u16)sub->countdown - 1;
        sub->countdown = timer;
        if (((u32)timer << 16) == 0) { /* the halfword test the original does (sll 16), not a plain compare */
            rec->f09 = rec->f09 + 1;
        }
        /* fallthrough */
    case 4:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        Stg_walker_fall_to_ground(rec, Contact_move_actor((u8 *)rec));
        if (D_800987B0[0] == 0) {
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            Sce_flag_set(0x239U);
            rec->f08 = 1;
            rec->f09 = 0;
        }
        break;
    }
}
/* Pick f66 from collision flags and the current rate. Zero flags choose a random
 * multiple of four using the scratchpad halfword; mask 0x500 selects +16.
 * Mask 0xA00 then negates the signed 16-bit rate. Only f66 is stored. */
void Stg_walker_pick_turn_rate(StgRec *record, u32 hit_flags) {
    s32 signed_rate;
    s32 rate;

    /* matching form: the `(u16)` cast (without it: 1 differing line, same size) */
    rate = (u16)record->f66;
    if (hit_flags == 0) {
        rate = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        if (hit_flags & 0x500) {
            rate = 0x10;
        }
        if (hit_flags & 0xA00) {
            /* matching form: the `(s16)` cast (without it: 4 differing lines, 124 -> 120 B) */
            signed_rate = (s16)rate;
            rate = -signed_rate;
        }
    }
    record->f66 = rate;
}

extern s32 St13_walker_select_camera_target[4];
/* When the player's f184 equals this record's address: clears mask 0x02 of pl->f00, sets mask 0x40
 * of pl->fBD, clears pl->f184, loads St13_walker_select_camera_target with (f180 vx, f180 vy - 0x20, f180 vz) of that
 * record, calls Camera_move_start_scene_hold(St13_walker_select_camera_target, 0x100, Bearing_between_svec(player pos, record
 * pos) + 0x800, D_800A396C) and returns 1. Otherwise returns 0. */
s32 Stg_walker_wait_select(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *sel;

    sel = PS1_P(StgRec, ((PL_WORK *)Player_work)->f184);
    if (((PL_WORK *)Player_work)->f184 == PS1_A(rec)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        ((PL_WORK *)Player_work)->f184 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to the player's f184 as in the original */
        St13_walker_select_camera_target[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        St13_walker_select_camera_target[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        St13_walker_select_camera_target[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(St13_walker_select_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

s32 Record_height_probe(u8 *rec);
/* h = Record_height_probe(record). When mask 0x1000 of flags is clear: f46 += 4 and pos.y += f46, and if
 * the new pos.y is above (s16)h it is reset as below. When the mask is set (or on that reset):
 * pos.y = h, f46 = 0. Then f20 = pos.y * 0x10000. */
void Stg_walker_fall_to_ground(StgRec *rec, u32 flags) {
    s32 h = Record_height_probe((u8 *)rec);
    /* matching form: u16 `d` (as u32 or s32: 1 differing line, same size); s16 `y` (as s32: 16 differing lines, 140 -> 132 B) */
    u16 d;
    s16 y;

    if (!(flags & 0x1000)) {
        d = rec->vel_y + 4;
        y = rec->pos.y + d;
        rec->pos.y = y;
        rec->vel_y = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        rec->pos.y = h;
        rec->vel_y = 0;
    }
    rec->f20 = rec->pos.y * 0x10000;
}

/* When on is nonzero: sub.flags += 1; once it is >= 0x3D, sub.flags = 0, f09 = 0x14 and the
 * halfword at +0x34A = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
void Stg_walker_turn_back_after_hits(StgRec *rec, s32 on) {
    u16 n;
    s32 r;

    if (on != 0) {
        n = rec->sub.flags + 1;
        rec->sub.flags = n;
        if ((u32)n >= 0x3D) {
            rec->sub.flags = 0;
            r = (rand() & 0x3F) + 0x7D0;
            rec->f09 = 0x14;
            ((StgSteerSub *)((u8 *)rec + 0x348))->heading = (rec->f56 + r) & 0xFFF; /* PS1-layout */
        }
    }
}

extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Returns 1 when the word at +0x350 is >= 0x64. Otherwise copies the StgPos at +0x180 to +0xC4,
 * D_800B5274 = the player position at Player_work_pos, calls Actor_probe_target_direction(record, Player_work, {2, 9,
 * 4}, out); when mask 0x10 of its result is set returns 1. Else: pos = pos2, copies the 16 bytes
 * at +0x34 to +0x1C; with the byte at +0xAC nonzero Actor_anim_select_yaw_pose(record, 0, 0) and f0B = 0; else
 * f0B += 1 and, at f0B >= 0x3D, Actor_anim_select_yaw_pose(record, 1, 0), f09 = 0x14, the halfword at +0x34A =
 * (f56 + 0x800) & 0xFFF. Returns 0. */
s32 Stg_walker_check_player_behind(StgRec *r) {
    s32 out[4];
    s16 params[3];
    /* NEEDED (formlint plain variants): local n: u8 -> u32: 3 differing lines, size 368 -> 364 B.
     * local n: u8 -> s32: 4 differing lines, size 368 -> 364 B.
     */
    u8 n;

    if (((StgSteerSub *)((u8 *)r + 0x348))->dist /* PS1-layout */ < 0x64) {
        ((StgProbeRec *)r)->probe = r->f180[0];
        D_800B5274 = *(StgPos *)Player_work_pos;
        params[0] = 2;
        params[1] = 9;
        params[2] = 4;
        if (!(Actor_probe_target_direction((u8 *)r, Player_work, params, out) & 0x10)) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            if (*(u8 *)((u8 *)r + 0xAC) != 0) { /* PS1-layout */
                Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
                r->f0B = 0;
            } else {
                n = r->f0B + 1;
                r->f0B = n;
                if (n >= 0x3D) {
                    Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
                    r->f09 = 0x14;
                    ((StgSteerSub *)((u8 *)r + 0x348))->heading = (r->f56 + 0x800) & 0xFFF; /* PS1-layout */
                }
            }
            return 0;
        }
        return 1;
    }
    return 1;
}

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_anim_step_pose(void *);
void Actor_pose_build_yaw(u8 *);
s32 Nearobj_append_single(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
extern u32 St13_actor4e0_frame_handlers[];

/* Per-frame step of the +0x4E0 actor (the one-slot ObjCall table D_80116070): saves fAC into fAD, snapshots pos/fix/rot, sets
 * colour 0x4210 and a rand() halfword at +0x4E2, runs the state handler St13_actor4e0_frame_handlers[f08] (0 Stg_actor4e0_init, 1
 * Stg_actor4e0_step), restarts or steps the animation, then the common tail (Actor_pose_build_yaw, Shadow_queue_actor); with f00 mask 0x01 and
 * group flag 8 it queues a near object from +0x180, and it clears the word +0x4F4. Same family as st00's copy (relocation-masked
 * match). The +0x4E0 area is the typed StgNear4E0 (D7 typed sub-record ruling, 2026-10-26). */
void Stg_actor4e0_frame_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgNear4E0 *near;
    StgMove *mv = (StgMove *)obj;

    obj->prev_anim_id = obj->anim_id;
    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    obj->f15E = 0x4210;
    ((StgNear4E0 *)((u8 *)obj + 0x4E0))->rand_value = rand(); /* PS1-layout */
    PS1_FN(StgFn, St13_actor4e0_frame_handlers[obj->f08])(obj);
    near = (StgNear4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    if (obj->prev_anim_id != (u8)obj->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
    } else {
        Actor_anim_step_pose(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x13C)) = near->look_angle;
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x80, 0x200, 0);
    }
    if ((obj->f00 & 1) && (near->flags & 8)) {
        near->pos = obj->f180[0];
        Nearobj_append_single((u8 *)&near->pos, 0x50, 0, 0x8000, obj->f01, (u8 *)near + 0x14 /* PS1-layout */, near->attr | 0x05880000, 0x800000, 0);
    }
    near->hit_word = 0;
}

void Table_lookup_entry_stage(u8 *, u8 *);
extern u32 Stage_class_40_kind_table;
void Chase_init(u8 *, u8, u32);
extern u8 St13_actor4e0_ground_probe_vector[];
s32 Map_probe_record_ceiling(u8 *);
/* The actor slot's group at +0x4E0 as this setup writes it (PS1-layout). The halfwords are those the slot's handlers use
 * (text_80111B50.c: the countdown f04 and its reload f06, f08, the countdowns f0A, f34 and f36, f38 and its step f3A, the flag id f3C). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 timer;        /* 0x04, a countdown */
    s16 timer_reload;        /* 0x06, its reload */
    s16 attr;        /* 0x08 */
    s16 flinch_damage;        /* 0x0A, a countdown */
    u8 pad0C[0x8];
    u32 hit_word;        /* 0x14, the hit word */
    u32 near_slot;        /* 0x18 */
    u8 pad1C[0x8];
    u8 chase[0x10];   /* 0x24, set up by Chase_init */
    s16 shot_cooldown;        /* 0x34, a countdown */
    s16 drop_cooldown;        /* 0x36, a countdown */
    s16 look_angle;        /* 0x38 */
    s16 look_step;        /* 0x3A, the step of f38 */
    u16 scene_flag;        /* 0x3C, the flag id (set from the record's pos.w) */
    s16 ground;        /* 0x3E, the height */
} StgSlot4E0;
PS1_LAYOUT(StgSlot4E0, 0x40);
/* Mode 0 (init) of the +0x4E0 actor: scale, colour, the group at +0x4E0 (flags 0x2E), life from the
 * descriptor row into f6E/fB0/fB2 and the f09 handler row; starts in the air (f09 1) or on the ground (f09 0).
 * Also in st00. */
void Stg_actor4e0_init(StgRec *obj) {
    StgSlot4E0 *grp;
    s32 life;
    s16 height; /* codegen: s16 (s32: 21 differing lines) */

    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* f15E is set again at the end */
    grp = (StgSlot4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout: the group runs past f4E0 to +0x51F */
    grp->flags = 0x2E;
    STG_SET_HALF_PAIR(grp->timer, grp->timer_reload, 0, 0);
    STG_SET_HALF_PAIR(grp->attr, grp->flinch_damage, 0, 0);
    grp->hit_word = 0;
    grp->near_slot = 0;
    /* codegen: obj->f02 and obj->f0D are read at each use (f02 cached in a local: 67 differing lines; f0D: 69, 388 -> 392 B) */
    Chase_init(grp->chase, PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 0xF], -0x60);
    STG_SET_HALF_PAIR(grp->shot_cooldown, grp->drop_cooldown, 0, 0);
    STG_SET_HALF_PAIR(grp->look_angle, grp->look_step, 0, 0);
    grp->scene_flag = obj->pos.w;
    life = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 8] << 4;
    obj->f78 = PS1_A(St13_actor4e0_ground_probe_vector);
    obj->f10 = 0;
    obj->f6E = life;
    obj->fB0 = life;
    obj->fB2 = life;
    if ((obj->f03 & 0x7F) == 0) {
        height = Map_probe_record_ceiling((u8 *)obj);
        grp->ground = height;
        obj->pos.y = height;
        obj->f20 = (u32)(s32)height << 16;
        obj->f08 = 1;
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
    } else {
        height = grp->ground = Record_height_probe((u8 *)obj);
        obj->f20 = (u32)(s32)height << 16;
        obj->pos.y = height;
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    }
    obj->f15E = 0x4210;
}
