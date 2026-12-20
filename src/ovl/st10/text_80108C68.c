#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "ovl/stgsteer.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "movecheck.h"
#include "mojislot.h"
#include "stage_id.h"
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern s8 Game_stage[];
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
extern u8 St10_spawn_list_0054[];
extern u8 St10_spawn_list_0084[];
void Scene_spawn_list(void *);
extern u8 St10_spawn_list_005C[];
void Pool_release_small_effect(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St10_pool_20_handler_rows[];
extern u8 St10_pool_40_handler_rows[];
extern u8 St10_pool_60_handlers[];
extern u8 St10_effect_kind_handlers[];
extern u8 St10_pool_C0_handlers[];
extern u8 St10_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void St10_idle_yass_area_entry(TitleCtl *h);
void St10_spawn_list_005C_once(TitleCtl *h);
void St10_spawn_list_0084_once(TitleCtl *h);
void St10_spawn_list_0054_once(TitleCtl *h);
void St10_idle_yass_area_entry_b(TitleCtl *h);
extern u8 St10_spawn_list_F98C_0[];
void St10_spawn_list_set_FF_F98C_0(TitleCtl *h);
extern u8 St10_spawn_list_F98C_4[];
void St10_spawn_list_set_FF_F98C_4(TitleCtl *h);
extern u8 St10_spawn_list_F9A4_0[];
void St10_spawn_list_set_FF_F9A4_0(TitleCtl *h);
void Stg_area_step_mark_done(TitleCtl *h);
extern u8 St10_spawn_list_F9BC_0[];
void St10_spawn_list_set_FF_F9BC_0(TitleCtl *h);
extern u8 St10_spawn_list_F9D4_0[];
void St10_spawn_list_set_FF_F9D4_0(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_2_3(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_4_5(TitleCtl *h);
extern u32 St10_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(StgHdlRec *arg0);
void St10_idle_yass_scene_cue(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void Stg_actor_shadow_release(u8 *arg0);
extern u32 St10_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St10_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St10_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St10_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St10_near_mode1_delays[][16];
extern u8 St10_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St10_near_mode1_turn_delays[];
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
extern u32 St10_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St10_near_mode2_delays[][16];
extern u8 St10_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St10_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St10_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St10_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St10_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St10_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St10_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St10_near_walk_speeds[];
extern u32 St10_watcher_handlers[];
void St10_dispatch_watcher(ObjHdr *arg0);
void St10_defer_record_3C0_free_5068(StgRec *arg0);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St10_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(ObjHdr *arg0);
void St10_defer_record_3C0_free_65FC(u8 *arg0);
void St10_defer_record_3C0_free_7B88(u8 *arg0);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void St10_defer_record_3C0_free_8C48(StgRec *arg0);
s32 Stg_walker_wait_select(StgRec *arg0);
void Stg_walker_pick_turn_rate(StgRec *arg0, u32 arg1);
void Stg_walker_fall_to_ground(StgRec *arg0, u32 arg1);
void Stg_walker_turn_back_after_hits(StgRec *arg0, s32 arg1);
s32 Stg_walker_check_player_behind(StgRec *r);
void Scene_add_fade_step(s32);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
s32 Math_distance_3s16_rec(u8 *, u8 *);
s32 Contact_move_actor(u8 *);

/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1.
 * Slot 1 of the walking object's two-entry handler table St10_walker_handlers. */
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

/* d = Actor_position_distance(Player_work, obj), stored in the word at 0x350. Switch on f09: case 0, when d (unsigned) < 0x12C: Actor_anim_select_yaw_pose(obj, 4, 0), f0B = 0, f09++. Case 1, when the signed byte fA7 is negative: Actor_anim_select_yaw_pose(obj, 0, 0), f08 = 1, f09 = 0, f0B = 0. */
void Stg_walker_wake_when_near(StgRec *obj) {
    u32 distance;
    u32 step;

    distance = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)obj);
    step = obj->f09;
    STG_SET_HALF_PAIR_WORD(obj->f350, obj->f352, distance);
    switch (step) {
    case 0:
        if (distance < 0x12C) {
            Actor_anim_select_yaw_pose((u8 *)obj, 4, 0);
            obj->f0B = 0;
            obj->f09 = obj->f09 + 1;
        }
        return;
    case 1:
        if (obj->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
            obj->f08 = 1;
            obj->f09 = 0;
            obj->f0B = 0;
        }
        break;
    }
}

/* Switch on f09. 0 (falls into 1): when the byte fAC is not 3, calls Actor_anim_select_yaw_pose(rec, 0, 0), clears f0B and does f09++. 0 and 1: once
 * Camera_is_blending() returns 0, calls Moji_start_stage_message(0, f0C) and does f09++. 2: when bit 0x08000000 of D_80098A58 is clear, sets f09 = 0x14 if the
 * stage is 0x12, f0C is 0 and the low byte of D_80098A58 is 0, else does f09++. 3 and 0x15: calls Camera_move_end_scene_restore and does f09++.
 * 4: once Camera_is_blending() returns 0, clears bit 6 of Player_work fBD, sets bit 1 of its f00 and, when fAC is not 3, sets f08 = 1 and f09 = 0.
 * 0x14: clears bit 1 of f00 and does f09++. 0x16: once Camera_is_blending() returns 0, clears bit 6 of fBD, calls Sce_flag_set(0x238), sets bit 1
 * of the player's f00 and calls Pool_defer_class20_free(rec). Other values do nothing. */
/* FAKEMATCH(parked-const, edited body): the zero turn is parked in an s16 local that is added to f56 and tested (2026-11-18 ruling). */
void Stg_intro_step(StgRec *rec) {
    PL_WORK *pl;
    s16 turn = 0; /* Widening to s32 changes 35 lines and shrinks 472 B to 460 B. */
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
            /* Read f0C at its use in each state. Caching it changes 56 lines. */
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
        rec->f09++;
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
void Stg_walker_enter_step(StgRec *obj) {
    obj->f08 = 1;
    obj->f09 = 0;
}

extern s16 D_800B5206[];

/* Actor state machine (state 0: init, then 1): while the sub-record flag 0x2000000 is set it snaps the position back and stops;
 * else it moves by f44, slows f44 by the decay at sub+0x1C, snaps the position back when it is over 0x1000 from the target,
 * and resets to state 0 when fA7 < 0. Calls Actor_move_by_heading, Contact_move_actor, Contact_reflect_speed, Math_distance_3s16_rec, Stg_walker_fall_to_ground.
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
void Actor_work_clear(u8 *);
extern s16 Fade_timer;

/* The block at 0x348 of the record as this handler keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub.f4 and
 * the position pair at 0x36C). */
typedef struct {
    u8 pad0[0x4];
    s16 countdown;         /* 0x04 (StgRec sub.f4) */
    u8 pad6[0x1E];
    StgPos pos;     /* 0x24 (StgRec f36C) */
} St10Tail348;
PS1_LAYOUT(St10Tail348, 0x2C);

/* pl is Player_work, t is the record at 0x348. Switch on f09.
 * Case 0: when Actor_end_check(pl) is nonzero: pl->kind = 3, pl->f09 = 0, the word at pl+0xC = 0, f09++.
 * Case 1: pl->f448 = 0x30, f09++, then continues into case 2.
 * Case 2: when Fade_timer is 0: Player_post_request(&pos, 2, 0, 5); f44 = 0x200; f56 = 0xA8C; f00 |= 2; t->f4 = 0xB4; pos, pos2 and t->pos = pl->pos; fix, fix2 = pl->fix; pos.y -= 0x32; f09++.
 * Case 3: t->f4--, and when it reaches 0 f09++; continues into case 4.
 * Case 4: Actor_move_by_heading(obj, f44, 0, 0); Stg_walker_fall_to_ground(obj, Contact_move_actor(obj)); when D_800987B0[0] is 0: Actor_work_clear(pl), pl->f00 |= 2, Sce_flag_set(0x239), f08 = 1, f09 = 0.
 * Slot 7 of the walker's state table (Stg_walker_run dispatches it); the walker's init selects it when f03 == 2. It holds the player (kind 3) while it starts at the player's position 0x32 higher, waits until the StgSub halfword f4 == 0 (from 0xB4), then walks; when D_800987B0[0] == 0 it frees the player and returns to slot 1. */
void Stg_walker_appear_at_player(StgRec *obj) {
    St10Tail348 *t = (St10Tail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09++;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        obj->f09++;
        /* fallthrough */
    case 2:
        if (Fade_timer == 0) {
            Player_post_request((s32)PS1_A(&((StgMove *)obj)->pos), 2, 0, 5);
            obj->vel_x = 0x200;
            obj->f56 = 0xA8C;
            obj->f00 |= 2;
            t->countdown = 0xB4;
            ((StgMove *)obj)->pos = pl->pos;
            ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
            t->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = pl->fix;
            ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
            ((StgMove *)obj)->pos.y -= 0x32;
            obj->f09++;
        }
        break;
    case 3:
        t->countdown--;
        if (t->countdown == 0) {
            obj->f09++;
        }
        /* fallthrough */
    case 4:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        Stg_walker_fall_to_ground(obj, Contact_move_actor((u8 *)obj));
        if (D_800987B0[0] == 0) {
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            Sce_flag_set(0x239);
            obj->f08 = 1;
            obj->f09 = 0;
        }
        break;
    }
}
/* Pick f66 from collision flags and the current rate. Zero flags choose a random
 * multiple of four using the scratchpad halfword; mask 0x500 selects +16.
 * Mask 0xA00 then negates the signed 16-bit rate. Only f66 is stored. */
void Stg_walker_pick_turn_rate(StgRec *obj, u32 hit_flags) {
    s32 signed_velocity;
    u32 velocity;

    /* NEEDED (formlint after widening): removing (u16) changes 1 assembly line (124 B unchanged). */
    velocity = (u16)obj->f66;
    if (hit_flags == 0) {
        velocity = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        if (hit_flags & 0x500) {
            velocity = 0x10;
        }
        if (hit_flags & 0xA00) {
            /* NEEDED (formlint plain variants): cast (s16) removed: 4 differing lines, size 124 ->
             * 120 B.
             */
            signed_velocity = (s16)velocity;
            velocity = -signed_velocity;
        }
    }
    obj->f66 = velocity;
}

extern s32 St10_walker_selection_camera_target[4];
/* pl is Player_work. When pl->f184 equals obj: pl->f00 &= 0xFD, pl->fBD |= 0x40, pl->f184 = 0; St10_walker_selection_camera_target = (obj's halfwords at 0x180, 0x182 - 0x20, 0x184); Camera_move_start_scene_hold(St10_walker_selection_camera_target, 0x100, Bearing_between_svec(&pl->pos, &obj->pos) + 0x800, D_800A396C); returns 1. Otherwise returns 0. */
s32 Stg_walker_wait_select(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *sel;

    sel = PS1_P(StgRec, ((PL_WORK *)Player_work)->f184);
    if (((PL_WORK *)Player_work)->f184 == PS1_A(obj)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        ((PL_WORK *)Player_work)->f184 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to the player's f184 as in the original */
        St10_walker_selection_camera_target[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        St10_walker_selection_camera_target[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        St10_walker_selection_camera_target[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(St10_walker_selection_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* h = Record_height_probe(obj). When hit_flags does not have mask 0x1000: f46 += 4, pos.y += f46 and, when pos.y (halfword) is still not above h, that is all; when it is above h, or when hit_flags has mask 0x1000, pos.y = h and f46 = 0. Finally f20 = pos.y << 16. */
void Stg_walker_fall_to_ground(StgRec *obj, u32 hit_flags) {
    s32 h = Record_height_probe((u8 *)obj);
    /* NEEDED (formlint plain variants): local d: u16 -> u32: 1 differing lines. local d: u16 ->
     * s32: 1 differing lines.
     */
    u16 d;
    /* NEEDED (formlint plain variants): local y: s16 -> s32: 16 differing lines, size 140 -> 132 B.
     */
    s16 y;

    if (!(hit_flags & 0x1000)) {
        d = obj->vel_y + 4;
        y = obj->pos.y + d;
        obj->pos.y = y;
        obj->vel_y = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        obj->pos.y = h;
        obj->vel_y = 0;
    }
    obj->f20 = obj->pos.y * 0x10000;
}

/* When advance is nonzero: sub.flags++, and when it reaches 0x3D: sub.flags = 0; f09 = 0x14; the halfword at 0x34A = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
void Stg_walker_turn_back_after_hits(StgRec *obj, s32 advance) {
    u16 n;
    s32 r;

    if (advance != 0) {
        n = obj->sub.flags + 1;
        obj->sub.flags = n;
        if ((u32)n >= 0x3D) {
            obj->sub.flags = 0;
            r = (rand() & 0x3F) + 0x7D0;
            obj->f09 = 0x14;
            STG_SET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt, (s16)(((u16)obj->f56 + r) & 0xFFF));
        }
    }
}

extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* When the word at 0x350 is (unsigned) below 0x64: the position at 0xC4 = the position at 0x180; D_800B5274 = *Player_work_pos; builds hit_params = {2, 9, 4}; calls Actor_probe_target_direction(r, Player_work, hit_params, hit_result). When its result has mask 0x10 the function returns 1; otherwise pos = pos2, the 16 bytes at 0x1C = the 16 bytes at 0x34, and then: when the byte at 0xAC is nonzero, Actor_anim_select_yaw_pose(r, 0, 0) and f0B = 0; otherwise f0B++ and, when it reaches 0x3D, Actor_anim_select_yaw_pose(r, 1, 0), f09 = 0x14, the halfword at 0x34A = (f56 + 0x800) & 0xFFF. Returns 0 on that path. Returns 1 when the word at 0x350 is (unsigned) 0x64 or more. */
s32 Stg_walker_check_player_behind(StgRec *r) {
    s32 hit_result[4];
    s16 hit_params[3];
    /* NEEDED (formlint plain variants): local n: u8 -> u32: 3 differing lines, size 368 -> 364 B.
     * local n: u8 -> s32: 4 differing lines, size 368 -> 364 B.
     */
    u8 n;

    if (*(u32 *)((u8 *)r + 0x350) /* PS1-layout */ < 0x64) {
        ((StgProbeRec *)r)->probe = ((StgProbeRec *)r)->f180[0];
        D_800B5274 = *(StgPos *)Player_work_pos;
        hit_params[0] = 2;
        hit_params[1] = 9;
        hit_params[2] = 4;
        if (!(Actor_probe_target_direction((u8 *)r, Player_work, hit_params, hit_result) & 0x10)) {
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
                    STG_SET_BYTE_PAIR_HALF(r->sub.f2, r->sub.cnt, (r->f56 + 0x800) & 0xFFF);
                }
            }
            return 0;
        }
        return 1;
    }
    return 1;
}

extern u32 St10_homing_shot_states[];

/* Dispatch by f08 through St10_homing_shot_states.
 * The table starts and steps the homing shot. */
void Stg_dispatch_homing_shot_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St10_homing_shot_states[obj->f08])(obj);
}

extern u8 St10_homing_shot_collision_bounds[];
extern u8 St10_homing_shot_speeds[];
extern u8 St10_homing_shot_accelerations[];
extern u8 St10_homing_shot_kinds[];
void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 St10_homing_shot_homing_frames[];
void Stg_homing_shot_add_near_entry(StgRec *arg0);
extern u8 St10_homing_shot_cue_indices[];
extern u32 St10_homing_shot_launch_cues[];
/* Init: initializes the record's motion from its descriptor row (St10_homing_shot_kinds) and the transformed direction
 * of its +0x8C matrix, registers it in the stage bank (Table_lookup_entry_stage), seeds its trail, and runs
 * Stg_homing_shot_add_near_entry and the row's handler (St10_homing_shot_launch_cues).
 * The same function as st06's Stg_homing_shot_init (identical asm: tools/families.py).
 * Slot 0 of the homing projectile's state table (by f08) St10_homing_shot_states. */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 104 B frame (sp+56..87 unused); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_homing_shot_init(StgRec *obj) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    s32 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    /* unused frame slot shared with the sibling functions st0b:Stg_homing_shot_init, st10:Stg_homing_shot_init, st17:Stg_homing_shot_init (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
    obj->fC0 = 0;
    obj->fC4 = 0;
    *(u32 *)((u8 *)obj + 0xC8) = 0; /* PS1-layout */
    obj->f00 |= 6;
    obj->f78 = PS1_A(St10_homing_shot_collision_bounds) + obj->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix((MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout */, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    PS1_RESIDUE(sv.pad); /* the copy below takes all eight bytes: the original leaves the fourth halfword as stack residue */
    *(SVECTOR *)((u8 *)obj + 0xCC) = sv; /* PS1-layout */
    tv = *(u16 *)(St10_homing_shot_speeds + obj->f03 * 0x2C);
    obj->f6E = tv;
    m = (s16)tv; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    obj->vel_x = (sv.vx * m) >> 4; /* kept as written: reread `sv.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    obj->vel_y = (sv.vy * m) >> 4; /* kept as written: reread `sv.vy` x2 cached in a local: 26 differing lines */
    obj->vel_z = (sv.vz * m) >> 4; /* kept as written: reread `sv.vz` x2 cached in a local: 29 differing lines */
    m = *(s16 *)(St10_homing_shot_accelerations + obj->f03 * 0x2C);
    obj->accel_x = (sv.vx * m) >> 4;
    obj->accel_y = (sv.vy * m) >> 4;
    obj->f50 = (sv.vz * m) >> 4;
    obj->f02 = St10_homing_shot_kinds[obj->f03 * 0x2C];
    Table_lookup_entry_stage((u8 *)obj, PS1_P(u8, PS1_A(St10_homing_shot_collision_bounds) - 0xF + obj->f03 * 0x2C)); /* PS1-layout: St10_homing_shot_collision_bounds - 0xF is St10_homing_shot_kinds + 1, byte +1 of the 0x2C-byte descriptor rows that start at St10_homing_shot_kinds */
    STG_SET_BYTE_PAIR_HALF(obj->anim_id, obj->prev_anim_id, obj->pos.x);
    obj->fAE = obj->pos.y;
    obj->fB0 = obj->pos.z;
    obj->f1C = (u32)(s32)obj->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    obj->f02 = 0;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    /* each slot is copied from the one before it, not all from obj->pos: that changes 12 lines */
    *(StgPos *)((u8 *)obj + 0xD4) = obj->pos; /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xDC) = *(StgPos *)((u8 *)obj + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xE4) = *(StgPos *)((u8 *)obj + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)obj + 0xEC) = *(StgPos *)((u8 *)obj + 0xE4); /* PS1-layout */
    obj->fB4 = 0x808080;
    obj->f08 = obj->f08 + 1;
    obj->f0B = St10_homing_shot_homing_frames[obj->f03 * 0x2C];
    Stg_homing_shot_add_near_entry(obj);
    PS1_FN(StgFn, St10_homing_shot_launch_cues[St10_homing_shot_cue_indices[obj->f03 * 0x2C]])(obj);
}

void Pool_defer_class60_free(u8 *arg0);
void Stg_homing_shot_draw_quads(u8 *);
void Stg_homing_shot_face_velocity(StgRec *);
extern u8 St10_homing_shot_max_speeds[];
extern u8 St10_homing_shot_steer_a[];
extern u8 St10_homing_shot_steer_b[];
extern u8 St10_homing_shot_damage[];
extern u8 St10_homing_shot_end_masks[];
extern u32 St10_homing_shot_flight_cues[];
extern u32 St10_homing_effect_spawners[];

/* The homing shot's trail as Stg_homing_shot_init and Stg_homing_shot_step see it (m7-subrec29; PS1-layout, offsets in the comments): the last three
 * positions, each copied one slot down every step (lwl/lwr 8-byte copies). Readers of each slot: Stg_homing_shot_init and Stg_homing_shot_step;
 * the fourth slot at 0xEC is only written and stays padding (its store keeps its cast). */
typedef struct {
    u8 pad0[0xD4];
    StgPos trail[3]; /* 0xD4, 0xDC, 0xE4 */
} St10HomingShot;
PS1_LAYOUT(St10HomingShot, 0xEC);

/* The same body as st19 Stg_homing_shot_step (a homing projectile's per-frame step; see there).
 * Slot 1 of the homing projectile's state table (by f08) St10_homing_shot_states, after Stg_homing_shot_init. */
void Stg_homing_shot_step(StgRec *proj) {
    SVECTOR heading;
    SVECTOR dir;
    s32 to_target[3];
    s32 hit;
    s32 speed;
    s32 speed_max;
    s32 turn_a;
    s32 turn_b;
    u32 hx;
    u32 hy;
    u32 hz;

    hit = Contact_probe_and_damage((u8 *)proj, St10_homing_shot_damage[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(St10_homing_shot_end_masks + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, St10_homing_effect_spawners[St10_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
            Pool_defer_class60_free((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    *(StgPos *)((u8 *)proj + 0xEC) = ((St10HomingShot *)proj)->trail[2]; /* PS1-layout: the fourth slot has no reader */
    ((St10HomingShot *)proj)->trail[2] = ((St10HomingShot *)proj)->trail[1];
    ((St10HomingShot *)proj)->trail[1] = ((St10HomingShot *)proj)->trail[0];
    ((St10HomingShot *)proj)->trail[0] = proj->pos;
    if (proj->f0B-- != 0) {
        to_target[0] = PS1_P(StgPos, proj->fB8)->x - proj->pos.x; /* fB8 read 3 times: one cached local gives 31 differing lines, 1144 -> 1128 B (formlint) */
        to_target[1] = PS1_P(StgPos, proj->fB8)->y - proj->pos.y;
        to_target[2] = PS1_P(StgPos, proj->fB8)->z - proj->pos.z;
        if ((u32)(to_target[0] + 0x687E) > 0xD0FC || (u32)(to_target[1] + 0x687E) > 0xD0FC || (u32)(to_target[2] + 0x687E) > 0xD0FC) {
            to_target[0] >>= 2;
            to_target[1] >>= 2;
            to_target[2] >>= 2;
        }
        PS1_RESIDUE(dir.pad); /* VectorNormalS writes vx/vy/vz only; Math_steer_direction may copy the whole vector */
        VectorNormalS((VECTOR *)to_target, &dir);
        turn_a = *(s32 *)(St10_homing_shot_steer_a + proj->f03 * 0x2C);
        turn_b = *(s32 *)(St10_homing_shot_steer_b + proj->f03 * 0x2C);
        Math_steer_direction(&heading, &dir, (SVECTOR *)((u8 *)proj + 0xCC), turn_a, turn_b); /* PS1-layout */
        *(SVECTOR *)((u8 *)proj + 0xCC) = heading; /* PS1-layout */
        speed = proj->f6E; /* f6E read again below: one cached local gives 18 differing lines, 1144 -> 1140 B (formlint) */
        proj->vel_x = (heading.vx * speed) >> 4;
        proj->vel_y = (heading.vy * speed) >> 4;
        proj->vel_z = (heading.vz * speed) >> 4;
        speed = proj->f6E + *(s16 *)(St10_homing_shot_accelerations + proj->f03 * 0x2C);
        speed_max = *(u16 *)(St10_homing_shot_max_speeds + proj->f03 * 0x2C);
        if (speed >= speed_max) {
            proj->f6E = speed_max;
        } else {
            proj->f6E = speed;
        }
        Stg_homing_shot_face_velocity(proj);
        proj->f1C += (u32)(s32)proj->vel_x << 8;
        proj->f20 += (u32)(s32)proj->vel_y << 8;
        proj->f24 += (u32)(s32)proj->vel_z << 8;
        hx = ((StgRecPosHalves *)proj)->f1C_hi; /* PS1-layout: the high halfword of the word at +0x1C */
        hy = ((StgRecPosHalves *)proj)->f20_hi; /* PS1-layout */
        hz = ((StgRecPosHalves *)proj)->f24_hi; /* PS1-layout */
        proj->pos.x = hx;
        STG_SET_BYTE_PAIR_HALF(proj->anim_id, proj->prev_anim_id, hx);
        proj->pos.y = hy;
        proj->fAE = hy;
        proj->pos.z = hz;
        proj->fB0 = hz;
    } else {
done:
        PS1_FN(StgFn, St10_homing_effect_spawners[St10_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
        Pool_defer_class60_free((u8 *)proj);
        return;
    }
    Stg_homing_shot_add_near_entry(proj);
    Stg_homing_shot_draw_quads((u8 *)proj);
    PS1_FN(StgFn, St10_homing_shot_flight_cues[St10_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
}

/* Slot 2 of the homing shot table St10_homing_shot_states returns without updating the record. */
void Stg_idle_homing_shot_2(StgRec *unused) {}

/* Calls Sound_queue_command_at(0x144, &pos). */
void Stg_play_sound_144_at_pos(StgRec *obj) {
    Sound_queue_command_at(0x144, &obj->pos);
}

/* f0C = 0xA; Sound_queue_command_at(0x141, &pos). */
void Stg_homing_shot_launch_sound_141(StgRec *obj) {
    obj->f0C = 0xA;
    Sound_queue_command_at(0x141, &obj->pos);
}

/* Slot 0 of the homing shot sound table St10_homing_shot_flight_cues returns without updating the record. */
void Stg_idle_homing_shot_sound_0(StgRec *unused) {}

/* When f0C is nonzero: Sound_queue_command_at(0x142, &pos) if f0C is 1; then f0C--. */
void Stg_homing_shot_delayed_sound_142(StgRec *obj) {
    s32 delay = obj->f0C;

    if (delay != 0) {
        if (delay == 1) {
            Sound_queue_command_at(0x142, &obj->pos);
        }
        obj->f0C--;
    }
}

/* Calls Stg_fx_spawn_kind5_at_pos(obj). */
void St10_spawn_kind5_effect_at_pos_A380(StgRec *obj) {
    Stg_fx_spawn_kind5_at_pos(obj);
}

/* Calls Stg_fx_spawn_kind5_at_pos(obj). */
void St10_spawn_kind5_effect_at_pos_A3A0(StgRec *obj) {
    Stg_fx_spawn_kind5_at_pos(obj);
}

extern u8 St10_homing_shot_near_arg2[];
extern u8 St10_homing_shot_near_arg7_low[];

/* Nearobj_append_single(obj + 0x14, St10_homing_shot_near_arg2[f03 * 0x2C], 0, 0x8000, f01, obj + 0xC4, St10_homing_shot_near_arg7_low[f03 * 0x2C] | 0x040A0000, 0, 0x80); then the word at 0xC4 = 0. */
void Stg_homing_shot_add_near_entry(StgRec *obj) {
    Nearobj_append_single((u8 *)obj + 0x14 /* PS1-layout: position */, St10_homing_shot_near_arg2[obj->f03 * 0x2C], 0, 0x8000, obj->f01, (u8 *)obj + 0xC4, St10_homing_shot_near_arg7_low[obj->f03 * 0x2C] | 0x040A0000, 0, 0x80); /* PS1-layout */
    obj->fC4 = 0;
}

/* Builds an SVECTOR: vx = ratan2(f46, SquareRoot0(f44 * f44 + f48 * f48)), vy = ratan2(f44, f48) + 0x800, vz = 0; RotMatrixYXZ of it into the matrix at 0x8C, then ScaleMatrix(matrix, {0x200, 0x200, 0x200}). */
void Stg_homing_shot_face_velocity(StgRec *obj) {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX *matrix;
    s32 velocity_z;
    s32 velocity_x;

    velocity_x = obj->vel_x;
    velocity_z = obj->vel_z;
    rotation.vx = ratan2(obj->vel_y, SquareRoot0((velocity_x * velocity_x) + (velocity_z * velocity_z)));
    matrix = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    rotation.vy = ratan2(velocity_x, velocity_z) + 0x800;
    rotation.vz = 0;
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    RotMatrixYXZ(&rotation, matrix);
    ScaleMatrix(matrix, &scale);
}

u8 *Pool_take_small_effect(void);
/* fx = Pool_take_small_effect(); when it is non-null: fx->kind = 5, f2 = 0x80, f3 = 0x42, fx->f38 = pos (x, y, z). */
void Stg_fx_spawn_kind5_at_pos(void *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = ((StgMove *)obj)->pos.x;
        fx->pos.y = ((StgMove *)obj)->pos.y;
        fx->pos.z = ((StgMove *)obj)->pos.z;
    }
}

typedef struct { u8 u, v; } St10TexUV;
PS1_LAYOUT(St10TexUV, 2);
extern St10TexUV St10_homing_shot_quad_uvs[];
u32 *Effect_take_sprite_primitive(void);
typedef struct { u8 pad[0xD4]; struct { u32 xy0, xy1; } quad[4]; } St10QuadRec; /* PS1-layout, partial */
PS1_LAYOUT(St10QuadRec, 0xF4);

/* Fills four textured-quad packets: the screen words come from the record's four quads at 0xD4,
 * the texture corners from the overlay's u/v table (a 0x1F-texel square per quad). Same as st19 Stg_homing_shot_draw_quads. */
void Stg_homing_shot_draw_quads(u8 *rec) {
    u32 *packet;
    St10QuadRec *obj = (St10QuadRec *)rec;
    s32 count;
    u32 u;
    u32 v;

    for (count = 0; count < 4; count++) {
        u = St10_homing_shot_quad_uvs[count].u;
        v = St10_homing_shot_quad_uvs[count].v;
        packet = Effect_take_sprite_primitive();
        packet[1] = 0x2E808080;
        packet[2] = obj->quad[count].xy0;
        packet[4] = obj->quad[count].xy1;
        packet[3] = 0x3D480000 | (v << 8) | u;
        packet[5] = 0x2E0000 | (v << 8) | (u + 0x1F);
        packet[7] = ((v + 0x1F) << 8) | u;
        packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
        packet[6] = 0x14;
    }
}

extern u32 St10_sprite_drop_states[];
/* Copies pos, fix, rot into pos2, fix2, rot2; calls St10_sprite_drop_states[f08](obj).
 * The same function as st0c's Stg_sprite_drop_run (identical asm: tools/families.py): copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its table. */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St10_sprite_drop_states[obj->f08])(obj);
}

/* The sprite drop's size halfword at 0x98 (m7-subrec29; PS1-layout): 0x20 or 0x10, Nearobj_append_single's second argument. Readers (lhu): Stg_sprite_drop_init
 * and Stg_sprite_drop_step. The packet bytes around it (0x90..0x97, 0x9A) have one reader or none in this file and stay raw. */
typedef struct {
    u8 pad0[0x98];
    u16 size;       /* 0x98 */
} St10SpriteRec;
PS1_LAYOUT(St10SpriteRec, 0x9A);

extern u8 St10_sprite_drop_frame_u[12];
extern u8 St10_sprite_drop_frame_v[11];
extern u8 St10_sprite_drop_mask8_frame_u[12];
extern u8 St10_sprite_drop_mask8_frame_v[11];
/* Sets up the effect record that st05's Stg_sprite_drop_run steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St10_sprite_drop_frame_u (flag 8 clear) / St10_sprite_drop_mask8_frame_u with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St10_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *obj) {
    u32 flags;

    obj->f00 |= 0x22;
    *(u16 *)((u8 *)obj + 0x9A) = 0; /* PS1-layout */
    /* `obj->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = obj->f0F;
    if (!(flags & 1)) {
        *((u8 *)obj + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)obj + 0x97) = 0x80; /* PS1-layout */
        if (!(obj->f0F & 0x10)) {
            obj->f8C = 0x2C808080;
        } else {
            obj->f8C = 0x2C6060C0;
        }
        obj->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)obj + 0x96) = St10_sprite_drop_frame_u[0]; /* PS1-layout */
            *((u8 *)obj + 0x97) = St10_sprite_drop_frame_v[0]; /* PS1-layout */
        } else {
            *((u8 *)obj + 0x96) = St10_sprite_drop_mask8_frame_u[0]; /* PS1-layout */
            *((u8 *)obj + 0x97) = St10_sprite_drop_mask8_frame_v[0]; /* PS1-layout */
        }
        obj->f8C = 0x2C808080;
        obj->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)obj + 0x90) = obj->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x92) = obj->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x94) = obj->pos.z; /* PS1-layout */
    if (!(obj->f0F & 2)) {
        ((St10SpriteRec *)obj)->size = 0x20;
        if (!(obj->f0F & 0x10)) {
            obj->f0E = 4;
        } else {
            obj->f0E = 0x20;
        }
    } else {
        ((St10SpriteRec *)obj)->size = 0x10;
        obj->f0E = 8;
    }
    if (!(obj->f0F & 0x20)) {
        obj->f0B = 0xF0;
    } else {
        obj->f0B = 0x4B;
    }
    obj->f10 = 0;
    obj->f78 = 0;
    ((StgRecWords *)obj)->wBC /* PS1-layout */ = 0;
    Nearobj_append_single((u8 *)&obj->pos, ((St10SpriteRec *)obj)->size, 0, 0xA000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */,
                  *(s8 *)&obj->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)obj) != 0) {
        obj->f08 = 2;
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

void Shadow_queue_at_ground(void *, s32, s32, s32);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
s32 Contact_probe_actor(u8 *);
extern u8 St10_sprite_drop_frame_v[11]; /* element 1 of St10_sprite_drop_frame_u: k is even and at most 10, so every index stays inside the table (PS1-layout: the asm names both addresses) */
extern u8 St10_sprite_drop_mask8_frame_v[11]; /* element 1 of St10_sprite_drop_mask8_frame_u, same bound */

/* Updates a short-lived record counted down by f0B. f0F mask 1 picks the look: bytes 0x96/0x97 from the
 * St10_sprite_drop_frame_u / St10_sprite_drop_mask8_frame_u tables plus Shadow_queue_at_ground, or a step of the u16 at 0x9A. While f0B runs and pos.y < 0
 * it moves (velocity f44..f48, accelerated by f4C..f50, Math_round_fixed_to_s16); otherwise it frees itself (f00 = 0, Pool_defer_class60_free).
 * f08 advances when word 0xBC has mask 0x02000000 (cleared, return); else after Nearobj_append_single when
 * Contact_probe_actor is non-zero, whose result goes to Stage_idx_damage_hit_mask unless f0F has mask 4.
 * Slot 1 of the sprite drop's state table (by f08) St10_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *rec) {
    u32 flags = rec->f0F;
    s32 k;
    s32 ret;

    rec->f0B--;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)rec + 0x9A) = (*(u16 *)((u8 *)rec + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        k = (0xF0 - rec->f0B) % 6;
        if (!(flags & 8)) {
            *((u8 *)rec + 0x96) = St10_sprite_drop_frame_u[k * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = St10_sprite_drop_frame_v[k * 2]; /* PS1-layout */
        } else {
            *((u8 *)rec + 0x96) = St10_sprite_drop_mask8_frame_u[k * 2]; /* PS1-layout */
            *((u8 *)rec + 0x97) = St10_sprite_drop_mask8_frame_v[k * 2]; /* PS1-layout */
        }
        rec->f8C = 0x2C808080;
        Shadow_queue_at_ground(&((StgMove *)rec)->pos, 0x30, 0x200, 0);
    }
    if (rec->f0B != 0 && ((StgMove *)rec)->pos.y < 0) {
        rec->vel_x += rec->accel_x;
        rec->vel_y += rec->accel_y;
        rec->vel_z += rec->f50;
        ((StgMove *)rec)->fix.x += (u32)(s32)rec->vel_x << 8;
        ((StgMove *)rec)->fix.y += (u32)(s32)rec->vel_y << 8;
        ((StgMove *)rec)->fix.z += (u32)(s32)rec->vel_z << 8;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        *(u16 *)&rec->f90 = ((StgMove *)rec)->pos.x;
        *(u16 *)((u8 *)rec + 0x92) = ((StgMove *)rec)->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x94) = ((StgMove *)rec)->pos.z; /* PS1-layout */
    } else {
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
    if (((StgRecWords *)rec)->wBC /* PS1-layout */ & 0x02000000) {
        ((StgRecWords *)rec)->wBC /* PS1-layout */ = 0;
        rec->f08++;
        return;
    }
    Nearobj_append_single((u8 *)rec + 0x14 /* PS1-layout */, ((St10SpriteRec *)rec)->size, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */, *(s8 *)&rec->f0E | 0x08000000, 0, 0x80);
    ((StgRecWords *)rec)->wBC /* PS1-layout */ = 0;
    ret = Contact_probe_actor((u8 *)rec);
    if (ret != 0) {
        rec->f08++;
    }
    if (!(rec->f0F & 4)) {
        Stage_idx_damage_hit_mask(ret, 0x28);
    }
}

void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
/* fx = Pool_take_small_effect(). When it is non-null: Stg_sprite_drop_set_end_fx_kind7(obj, fx) if f0F has mask 1, otherwise Stg_sprite_drop_set_end_fx_kind3(obj, fx). f00 = 0 in every case; then Pool_defer_class60_free(obj).
 * Slot 2 of the sprite drop's state table (by f08) St10_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (obj->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(obj, fx);
            obj->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(obj, fx);
            obj->f00 = 0;
        }
    } else {
        obj->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)obj);
}

/* fx->kind = 7, f2 = 0x80, f3 = 0x42, f38 = obj->pos. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx) {
    fx->flag = 7;
    fx->kind = 0x80;
    fx->f3 = 0x42;
    fx->pos = obj->pos;
}

/* fx->kind = 3, f2 = 0x83, f3 = 0, f1C = obj->pos.x, f1E = -1, f20 = obj->pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx) {
    fx->flag = 3;
    fx->kind = 0x83;
    fx->f3 = 0;
    fx->f1C = obj->pos.x;
    fx->f1E = -1;
    fx->f20 = obj->pos.z;
}

typedef void StgFnArgs3(StgRec *, u32, u32);
extern u32 St10_yass_scaled_actor_handlers[];

/* Copies the current fixed position, position and rotation to the actor's saved fields.
 * Dispatches through the actor state table with the saved Z and f28 word. */
void Stg_snapshot_yass_actor_motion(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    s32 fixed_x;
    u32 fixed_y;
    u32 fixed_z;
    u32 saved_f28;

    fixed_x = actor->f1C;
    fixed_y = actor->f20;
    fixed_z = actor->f24;
    saved_f28 = actor->f28;
    actor->f34 = fixed_x;
    STG_SET_HALF_PAIR_WORD(actor->f38.x, actor->f38.y, fixed_y);
    STG_SET_HALF_PAIR_WORD(actor->f38.z, actor->f38.w, fixed_z);
    actor->f40 = saved_f28;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    PS1_FN(StgFnArgs3, St10_yass_scaled_actor_handlers[actor->f08])(actor, fixed_z, saved_f28);
}


/* The scaled Yass actor keeps a matrix, a copy of its position and a near-object owner. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 pad0F[5];
    StgPos pos;
    u8 pad1C[0x28];
    s16 vel_x, vel_y, vel_z;
    u8 pad4A[0xA];
    SVECTOR initial_rotation;
    u8 pad5C[8];
    s16 f64;
    u8 pad66[0x12];
    s32 f78;
    u8 pad7C[0x10];
    MATRIX matrix;
    StgPos model_pos;
    s32 fB4;
    u32 fB8;
    u32 near_owner;
    u32 near_owner_slots;
} St10ScaledActor;
PS1_LAYOUT(St10ScaledActor, 0xC4);
STATIC_ASSERT(STG_OFF(St10ScaledActor, pos) == 0x14, st10_scaled_actor_pos);
STATIC_ASSERT(STG_OFF(St10ScaledActor, initial_rotation) == 0x54, st10_scaled_actor_rotation);
STATIC_ASSERT(STG_OFF(St10ScaledActor, matrix) == 0x8C, st10_scaled_actor_matrix);
STATIC_ASSERT(STG_OFF(St10ScaledActor, model_pos) == 0xAC, st10_scaled_actor_model_pos);
STATIC_ASSERT(STG_OFF(St10ScaledActor, near_owner) == 0xBC, st10_scaled_actor_near_owner);

/* Sets up the Yass actor's model position, rotation, scale and colour.
 * Advances to the active effect and model update after starting the model. */
void Stg_init_yass_scaled_actor(StgRec *record, u32 unused_z, u32 unused_f28) {
    St10ScaledActor *actor = (St10ScaledActor *)record;
    VECTOR scale;

    actor->initial_rotation.vx = 0;
    actor->initial_rotation.vz = 0;
    actor->vel_z = 0;
    actor->vel_y = 0;
    actor->vel_x = 0;
    actor->f64 = 0x40;
    actor->f78 = 0;
    actor->f00 |= 6;
    actor->model_pos = actor->pos;
    RotMatrix(&actor->initial_rotation, &actor->matrix);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(&actor->matrix, &scale);
    actor->fB4 = 0x808080;
    Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}

void Hit_queue_test(u8 *, s32, s32, u32);
void Stg_emit_yass_timed_effect(StgRec *);

/* Stg_emit_yass_timed_effect(obj); the position at 0xAC = pos; RotMatrixYXZ(rot, matrix at 0x8C); ScaleMatrix(matrix, {0x200, 0x200, 0x200}); Hit_queue_test(obj, 1, -1, 0); p = pos with y - 0x50; rsin(rot.y) and rcos(rot.y) are called and their results unused; Nearobj_append_single(&p, 0x80, 0, 0x8000, f01, obj + 0xBC, 0x08880000, 0, 0x80); then the word at 0xBC = 0. */
void Stg_step_yass_scaled_actor_and_effect(StgRec *obj, u32 unused_z, u32 unused_f28) {
    s16 effect_pos[4];
    VECTOR sc;
    /* NEEDED (formlint plain variants): local ang: s16 -> s32: 4 differing lines, size 292 -> 284
     * B.
     */
    s16 ang;

    Stg_emit_yass_timed_effect(obj);
    ((St10ScaledActor *)obj)->model_pos = obj->pos;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)obj)->rot, &((St10ScaledActor *)obj)->matrix);
    sc.vx = 0x200;
    sc.vy = 0x200;
    sc.vz = 0x200;
    ScaleMatrix(&((St10ScaledActor *)obj)->matrix, &sc);
    Hit_queue_test((u8 *)obj, 1, -1, 0);
    ang = ((StgMove *)obj)->rot.y;
    *(StgPos *)effect_pos = obj->pos;
    effect_pos[1] -= 0x50;
    rsin(ang);
    /* x and z are written back to themselves, the "+ 0" keeps the sign-extending halfword reload (a plain copy compiles to lhu) */
    effect_pos[0] = (s16)(effect_pos[0] + 0);
    rcos(ang);
    /* NEEDED (formlint plain variants): cast (s16) removed: 1 differing lines.
     */
    effect_pos[2] = (s16)(effect_pos[2] + 0);
    Nearobj_append_single((u8 *)effect_pos, 0x80, 0, 0x8000, obj->f01, (u8 *)obj + 0xBC, 0x08880000, 0, 0x80); /* PS1-layout */
    ((St10ScaledActor *)obj)->near_owner = 0;
}

/* Emits a kind 1 effect at an offset from the actor and starts an
 * eight-update countdown. Retries on the next update if the pool is full. */
void Stg_emit_yass_timed_effect(StgRec *actor) {
    s8 cooldown;
    StgFx *effect;

    cooldown = actor->f0C;
    if (cooldown == 0) {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 0xB;
            effect->f3 = 3;
            effect->f0C = 0;
            effect->f0D = 0;
            effect->f0E = 0x14;
            effect->f0F = 8;
            effect->f1C = actor->pos.x;
            effect->f1E = actor->pos.y - 0x50;
            effect->f20 = actor->pos.z - 0x28;
            effect->f09 = 4;
            actor->f0C = 8;
        }
    } else {
        actor->f0C = cooldown - 1;
    }
}

extern u32 St10_aimed_shot_handlers[];

void Hit_queue_target(u8 *rec);

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C.
 * Calls St10_aimed_shot_handlers[f08](r), then Hit_queue_target(r). */
void Stg_dispatch_and_queue_contact(ObjHdr *obj) {
    StgRec *r = (StgRec *)obj;

    PS1_FN(StgFn, St10_aimed_shot_handlers[r->f08])(r);
    Hit_queue_target((u8 *)r);
}

extern u8 St10_shot_collision_bounds[];
extern s8 D_800B56B8[];
extern s8 D_800B56B7[];
void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);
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
    shot->f78 = PS1_A(St10_shot_collision_bounds);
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
    matrix = (MATRIX *)((u8 *)shot + 0x8C); /* PS1-layout */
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
    position_x = ((StgRecPosHalves *)shot)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
    position_y = ((StgRecPosHalves *)shot)->f20_hi; /* PS1-layout */
    position_z = ((StgRecPosHalves *)shot)->f24_hi; /* PS1-layout */
    shot->pos.x = position_x;
    STG_SET_BYTE_PAIR_HALF(shot->anim_id, shot->prev_anim_id, position_x); /* fAC/fAD as one halfword */
    shot->pos.y = position_y;
    shot->fAE = position_y;
    shot->pos.z = position_z;
    shot->fB0 = position_z;
    ((StgMove *)shot)->fix2 = ((StgMove *)shot)->fix;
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
 * When Contact_probe_and_damage(r, 0) is nonzero or f7C is nonzero: calls Pool_defer_class60_free(r) if f03 has mask 0x40, otherwise Pool_defer_child_effect_free(r); then Stg_shot_fx_spawn(r, 1) and returns. Otherwise f34, 0x38, 0x3C, f40 = f1C, f20, f24, f28 and the position at 0x2C = pos. Then f0B--: when it was nonzero, f1C += f44 << 8, f20 += f46 << 8, f24 += f48 << 8; pos.x, y, z and the halfwords at 0xAC, fAE, fB0 = the high halfwords of f1C, f20, f24; Stg_near_obj_register(r). When f0B was 0: Pool_defer_class60_free(r) if f03 has mask 0x40, otherwise Pool_defer_child_effect_free(r). */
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
    STG_SET_HALF_PAIR_WORD(r->f38.x, r->f38.y, r->f20); /* the words at +0x38 and +0x3C */
    STG_SET_HALF_PAIR_WORD(r->f38.z, r->f38.w, r->f24);
    r->f40 = r->f28;
    ((StgMove *)r)->pos2 = r->pos;
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        x = ((StgRecPosHalves *)r)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
        y = ((StgRecPosHalves *)r)->f20_hi; /* PS1-layout */
        z = ((StgRecPosHalves *)r)->f24_hi; /* PS1-layout */
        r->pos.x = x;
        STG_SET_BYTE_PAIR_HALF(r->anim_id, r->prev_anim_id, x); /* fAC/fAD as one halfword */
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

extern s8 D_800B5321;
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
    if (D_800B5321 == 0) {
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

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up st05's Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42.
 * The same function as st05's Stg_shot_fx_spawn (identical asm: tools/families.py). */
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

extern u32 St10_tile_cube_handlers[];

/* Dispatch the tile cube by f08. The state table waits on the event flag
 * and switches between the flattened and restored tile shapes. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St10_tile_cube_handlers[obj->f08])(obj);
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
/* Init: f00 |= 6; Table_lookup_entry_stage(o, o + 3); the matrix words m[0..4] = 0x1000, 0, 0x1000, 0, 0x1000; RotMatrixY(f0C << 10, m); f40 = 0x808080; f08++; f44 = the address of Model_table_entry(f14, 0x10000). Then on f03 (cases 0 to 3) eight words at offsets 0x0, 0x4, 0xC, 0x10, 0x18, 0x1C, 0x24, 0x28 are written with one constant set per case.
 * Slot 0 of the tile cube's seven-entry handler table St10_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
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
s32 Sce_flag_test(u32 arg0);
/* When Map_cell_tile(&f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is nonzero: f0B = 0x18, f08++.
 * Slot 1 of the tile cube's handler table St10_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *obj) {
    s32 a = Map_cell_tile((s16 *)&obj->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        obj->f0B = 0x18;
        obj->f08 = obj->f08 + 1;
    }
}

extern u8 St10_tile_vertex_0_v_offsets[16];
extern u8 St10_tile_vertex_1_v_offsets[16];
extern u8 St10_tile_vertex_2_v_offsets[16];
extern u8 St10_tile_vertex_3_v_offsets[16];

/* A 12-byte entry of the model table behind St05Cube's f44 as the flatten and restore handlers see it (m7-subrec29; as st04's St04TileUv): the v bytes
 * at 1, 3, 5 and 7 (lbu/sb), read by Stg_tile_cube_flatten and Stg_tile_cube_restore; the u bytes have no reader and stay padding. */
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
} St10TileUv;
PS1_LAYOUT(St10TileUv, 0xC);

/* When f0B is nonzero: f0B--; the words at 0x1C, 0x24 = 0 and at 0x18, 0x20, 0x28 = 0x1000; the halfword at 0x20 = ((f0B << 12) / 24); RotMatrixY(f0C << 10, the matrix at 0x18). Then for four records (12 bytes apart) starting at the pointer in the word at 0x44: bytes 1, 3, 5, 7 += St10_tile_vertex_0_v_offsets[ix], St10_tile_vertex_1_v_offsets[ix], St10_tile_vertex_2_v_offsets[ix], St10_tile_vertex_3_v_offsets[ix] (ix steps by 4). When f0B is 0: f08++.
 * Slot 2 of the tile cube's handler table St10_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *obj) {
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame has these 16 bytes */
    St10TileUv *e;
    s32 cnt;
    s32 ix;
    s32 off;

    if (obj->f0B != 0) {
        obj->f0B--;
        /* matrix start written as five words, as the original: halfword stores (with the padding halfword) change 16 lines and the size */
        *(s32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x20) = (s32)((u32)obj->f0B << 0xC) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)obj->f0C << 10), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        /* three separate counters (count, table column offset, record offset) as in the original loop */
        cnt = 0;
        ix = 0;
        off = 0;
        do {
            e = PS1_P(St10TileUv, ((St05Cube *)obj)->uv_rows + off);
            e->v0 += St10_tile_vertex_0_v_offsets[ix];
            cnt++;
            e->v1 += St10_tile_vertex_1_v_offsets[ix];
            off += 12;
            e->v2 += St10_tile_vertex_2_v_offsets[ix];
            e->v3 += St10_tile_vertex_3_v_offsets[ix];
            ix += 4;
        } while (cnt < 4);
        return;
    }
    obj->f08++;
}

/* When Map_cell_tile(&f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is 0: f0B = 0, f08++.
 * Slot 3 of the tile cube's handler table St10_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *obj) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&obj->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        obj->f0B = 0;
        obj->f08 = obj->f08 + 1;
    }
}

/* Four byte columns of one 4-byte-stride table, each declared at its own address (the original addresses each separately).
 * Slot 4 of the tile cube's handler table St10_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *obj) {
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame has these 16 bytes */
    St10TileUv *e;
    s32 cnt;
    s32 ix;
    s32 off;

    if (obj->f0B < 0x18) {
        obj->f0B++;
        /* matrix start written as five words, as the original: halfword stores (with the padding halfword) change 16 lines and the size */
        *(s32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(s32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x20) = (s32)((u32)obj->f0B << 0xC) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)obj->f0C << 10), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        /* three separate counters (count, table column offset, record offset) as in the original loop */
        cnt = 0;
        ix = 0;
        off = 0;
        do {
            e = PS1_P(St10TileUv, ((St05Cube *)obj)->uv_rows + off);
            e->v0 -= St10_tile_vertex_0_v_offsets[ix];
            cnt++;
            e->v1 -= St10_tile_vertex_1_v_offsets[ix];
            off += 12;
            e->v2 -= St10_tile_vertex_2_v_offsets[ix];
            e->v3 -= St10_tile_vertex_3_v_offsets[ix];
            ix += 4;
        } while (cnt < 4);
        return;
    }
    obj->f08 = 1;
}

/* Slot 5 of the tile cube table St10_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_5(StgRec *unused) {}

/* Slot 6 of the tile cube table St10_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_6(StgRec *unused) {}

extern u32 St10_event_object_handlers[];

/* Hit_queue_test(obj, 7, 0, 0); calls St10_event_object_handlers[f08](obj); p = f38 with y - 0x50; Nearobj_append_single(&p, 0x64, 0, 0x8000, f01, obj + 0x48, 0x04000000, 0, 0x80); then the word at 0x48 = 0. */
void Stg_step_and_queue_near_entry(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgPos p;

    Hit_queue_test((u8 *)obj, 7, 0, 0);
    PS1_FN(StgFn, St10_event_object_handlers[obj->f08])(obj);
    p = obj->f38;
    p.y -= 0x50;
    Nearobj_append_single((u8 *)&p, 0x64, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
    *(u32 *)&obj->vel_z = 0;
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
extern u8 St10_event_object_f10_data[];
void Pool_defer_classE0_free(u8 *arg0);
/* Init: f00 |= 6; Table_lookup_entry_stage(o, o + 3); the matrix words m[0..7] = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixY((f03 & 3) << 10, m); f40 = 0x808080; f10 = the address of St10_event_object_f10_data; f48, f4C = 0; f09, f0A, f0C = 0; f0F = 0x28; f08++.
 * When Game_stage and D_800C1B61, read as one halfword, are 0x105 (stage 5, entry 1), with t = f0D << 2: if Sce_flag_test(t + 0x681) is nonzero, Pool_defer_classE0_free(o) and return; if Sce_flag_test(t + 0x682) is nonzero, f0C |= 2, f03 += 4, Table_lookup_entry_stage(o, o + 3) and return; if Sce_flag_test(t + 0x683) is nonzero, f0C |= 1. */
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
    ORB->reach_box = PS1_A(St10_event_object_f10_data);
    ORB->f48 = 0;
    ORB->near_slots = 0;
    ORB->f09 = 0;
    ORB->state = 0;
    ORB->f0C = 0;
    ORB->f0F = 0x28;
    ORB->f08 = ORB->f08 + 1;
    if (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0x105) { /* one lhu: stage 5, entry 1 */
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
s32 Stg_selected_react(StgRec *);
/* When Stg_player_in_reach(obj, Player_work) is nonzero: f08++ if Stg_selected_react(obj) is nonzero; and when the word at 0x48 has mask 0x20000000: f09 = 3, state = 0, f08++. Then in every case, when the word at 0x48 is negative: f09 = 3, state = 0x1E, f0C |= 8, f08++. */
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

extern u32 St10_event_object_mode_handlers[];

/* Slot 2 of the event object's state table, after Stg_event_object_init and Stg_event_object_wait_trigger: runs the
 * event kind's handler from St10_event_object_mode_handlers by the record's f09 (0 and 1 Stg_message_event_step, 2 Stg_paid_heal_event_step,
 * 3 Stg_chance_event_step), with the record as its argument. */
void Stg_event_object_run(StgRec *obj) {
    PS1_FN(StgFn, St10_event_object_mode_handlers[obj->f09])(obj);
}

extern s32 Moji_script_table[];
/* Starts the selected message Moji_script_table[f0B] (Moji_start_slot_message), controls the player's state until it
 * finishes (mask 0x08000000 of D_80098A58, Camera_is_blending), and stops the messages (Moji_work_stop_all)
 * and resets the controller when the player cancels.
 * The same function as st05's Stg_message_event_step (identical asm: tools/families.py). */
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
