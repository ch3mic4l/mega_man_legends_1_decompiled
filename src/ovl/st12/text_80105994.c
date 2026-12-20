#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgsteer.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "scene.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "stgreq_ids.h"
#include "objhdr.h"
#include "stage_id.h"
#include "ovl/st12_route.h"
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
void Stg_leash_obj_hover(StgRec *);
extern u8 St12_transition_33_spawn_list[];
void Scene_spawn_list(void *);
extern u8 St12_scene_spawn_list_a[];
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
extern u8 St12_pool_20_handler_rows[];
extern u8 St12_pool_40_handler_rows[];
extern u8 St12_pool_60_handlers[];
extern u8 St12_stage_effect_kind_handlers[];
extern u8 St12_pool_C0_handlers[];
extern u8 St12_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern u32 D_800989FC;
void Stg_clear_entry_word(void);
void St12_spawn_list_8798_once(StgRec *arg0);
void St12_spawn_list_87A0_once(StgRec *arg0);
void St12_idle_linked_group_cue_0(StgHdlRec *arg0);
void St12_idle_linked_group_cue_3(StgHdlRec *arg0);
void St12_idle_linked_group_cue_4(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void St12_defer_record_48_free_1298(u8 *arg0);
extern u32 St12_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
void St12_idle_model_axes_0(StgRec *arg0);
void St12_idle_model_axes_2(StgRec *arg0);
extern u32 St12_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St12_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St12_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St12_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St12_near_mode1_delays[][16];
extern u8 St12_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St12_near_mode1_turn_delays[];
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
extern u32 St12_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St12_near_mode2_delays[][16];
extern u8 St12_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St12_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St12_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St12_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St12_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St12_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
void Stg_near_mode7_request_post(StgRec *arg0);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St12_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St12_near_walk_speeds[];
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St12_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void St12_defer_record_3C0_free_5974(StgRec *arg0);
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
 * Slot 1 of the walking object's two-entry handler table St12_walker_handlers. */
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

/* Stores d = Actor_position_distance(Player_work, obj) into the word at +0x350, then switches on f09. Case 0:
 * when d < 0x12C (unsigned), calls Actor_anim_select_yaw_pose(obj, 4, 0), sets f0B to 0 and increments f09.
 * Case 1: when fA7 < 0, calls Actor_anim_select_yaw_pose(obj, 0, 0) and sets f08 to 1, f09 to 0 and f0B to 0. */
void Stg_walker_wake_when_near(StgRec *obj) {
    u32 distance;
    u32 step;

    distance = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)obj);
    step = obj->f09;
    ((StgSteerSub *)((u8 *)obj + 0x348))->dist = distance; /* PS1-layout */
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

extern s8 Game_stage[];
u32 Camera_is_blending(void);
s32 Camera_move_end_scene_restore(void); /* Matches the main definition. This caller discards the result. */

/* A stage-intro step on the record's state byte f09: state 0 (unless fAC is 3) calls Actor_anim_select_yaw_pose on the record, clears f0B and steps the state; states 0 and 1 then mask f56 to 12 bits and, once Camera_is_blending is 0, call Moji_start_stage_message(0, f0C) and step; 2 waits for the
 * flag 0x08000000 and, in stage 0x12 with f0C and the low byte of D_80098A58 clear, jumps to state 20, else steps; 4 and 22 wait for Camera_is_blending and give the player back (fBD bit 0x40 cleared, f00 bit 2 set; 22
 * also plays sound 0x238 and frees the record); 20 clears f00 bit 2; 3 and 21 run Camera_move_end_scene_restore; the other states do nothing.
 * Slot 2 of st12's intro table (as st10's Stg_intro_step): the copy of Stg_intro_step. */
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

/* Sets f08 to 1 and f09 to 0. */
/* Selects walker step mode: f08 = 1 and f09 = 0. */
void Stg_walker_enter_step(StgRec *obj) {
    obj->f08 = 1;
    obj->f09 = 0;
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
/* The same function as st08's Stg_walker_appear_at_player (identical asm: tools/families.py).
 * Slot 7 of the walker's state table (Stg_walker_run dispatches it); the walker's init selects it when f03 == 2. It holds the player (kind 3) while it starts at the player's position 0x32 higher, waits until the steering countdown (+0x34C) == 0 (from 0xB4), then walks; when D_800987B0[0] == 0 it frees the player and returns to slot 1. */
void Stg_walker_appear_at_player(StgRec *obj) {
    PL_WORK *pl;
    StgSteerSub *sub;
    s32 mode = obj->f09; /* read before pl and sub are set: the original loads the mode first (identical code needs this order) */
    s32 timer;
    u8 next; /* narrow local kept: widening it changes 4 lines (the state and the position are loaded in the other order) */

    sub = (StgSteerSub *)((u8 *)obj + 0x348); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (mode) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        obj->f09 = obj->f09 + 1;
        /* fallthrough */
    case 2:
        if (Fade_timer == 0) {
            Player_post_request((s32)PS1_A(&obj->pos), 2, 0, 5);
            obj->vel_x = 0x200;
            obj->f56 = 0xA8C;
            obj->f00 |= 2;
            sub->countdown = 0xB4;
            ((StgMove *)obj)->pos = pl->pos;
            ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
            sub->target = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = pl->fix;
            ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
            next = obj->f09 + 1;
            obj->pos.y = obj->pos.y - 0x32;
            obj->f09 = next;
        }
        break;
    case 3:
        timer = (u16)sub->countdown - 1;
        sub->countdown = timer;
        if (((u32)timer << 16) == 0) { /* the halfword test the original does (sll 16), not a plain compare */
            obj->f09 = obj->f09 + 1;
        }
        /* fallthrough */
    case 4:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        Stg_walker_fall_to_ground(obj, Contact_move_actor((u8 *)obj));
        if (D_800987B0[0] == 0) {
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            Sce_flag_set(0x239U);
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
    s32 velocity;

    /* NEEDED (formlint plain variants): cast (u16) removed: 1 differing lines.
     */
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

extern s32 St12_scene_hold_target[4];
/* When the player's f184 equals the address of obj: clears mask 0x02 of the player's f00, sets
 * mask 0x40 of its fBD, zeroes f184, copies the halfwords at +0x180, +0x182 (minus 0x20) and +0x184
 * of the object it held into St12_scene_hold_target[0..2], calls Camera_move_start_scene_hold(St12_scene_hold_target,
 * 0x100, Bearing_between_svec(player pos, that object's pos) + 0x800, D_800A396C) and returns 1. Otherwise
 * returns 0. */
s32 Stg_walker_wait_select(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *sel;

    sel = PS1_P(StgRec, ((PL_WORK *)Player_work)->f184);
    if (((PL_WORK *)Player_work)->f184 == PS1_A(obj)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        ((PL_WORK *)Player_work)->f184 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to the player's f184 as in the original */
        St12_scene_hold_target[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        St12_scene_hold_target[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        St12_scene_hold_target[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(St12_scene_hold_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

s32 Record_height_probe(u8 *rec);
/* With h = Record_height_probe(obj): when mask 0x1000 of hit_flags is clear, f46 gains 4, pos.y gains the new
 * f46, and if the new pos.y is greater than (s16)h the reset below runs; when mask 0x1000 is set
 * the reset runs at once. Reset: pos.y = h, f46 = 0. Finally, whichever path, f20 = pos.y *
 * 0x10000. */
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

/* When advance is nonzero: increments sub.flags; once it is >= 0x3D (unsigned) sets it to 0, sets f09
 * to 0x14 and stores into the halfword at +0x34A (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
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
            ((StgSteerSub *)((u8 *)obj + 0x348))->heading = ((u16)obj->f56 + r) & 0xFFF; /* PS1-layout */
        }
    }
}

extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Returns 1 when the word at +0x350 is >= 0x64. Otherwise copies the StgPos at +0x180 to +0xC4, the
 * StgPos at Player_work_pos into D_800B5274, and calls Actor_probe_target_direction(r, Player_work, {2, 9, 4}, hit_result);
 * when mask 0x10 of its result is set returns 1. Otherwise: pos = pos2, fix = fix2;
 * if anim_id is nonzero it calls Actor_anim_select_yaw_pose(r, 0, 0) and sets f0B to
 * 0; else it increments f0B and, once f0B >= 0x3D, calls Actor_anim_select_yaw_pose(r, 1, 0), sets f09 to 0x14
 * and the halfword at +0x34A to (f56 + 0x800) & 0xFFF. Returns 0. */
s32 Stg_walker_check_player_behind(StgRec *r) {
    s32 hit_result[4];
    s16 hit_params[3];
    /* NEEDED (formlint plain variants): local n: u8 -> u32: 3 differing lines, size 368 -> 364 B.
     * local n: u8 -> s32: 4 differing lines, size 368 -> 364 B.
     */
    u8 n;

    if (((StgSteerSub *)((u8 *)r + 0x348))->dist /* PS1-layout */ < 0x64) {
        ((StgProbeRec *)r)->probe = r->f180[0];
        D_800B5274 = *(StgPos *)Player_work_pos;
        hit_params[0] = 2;
        hit_params[1] = 9;
        hit_params[2] = 4;
        if (!(Actor_probe_target_direction((u8 *)r, Player_work, hit_params, hit_result) & 0x10)) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            if ((u8)r->anim_id != 0) {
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

extern u32 St12_actor_subtype_handlers[];

/* Calls the function St12_actor_subtype_handlers[f3] with obj. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *obj = (StgFx *)h;
    PS1_FN(StgFxFn, St12_actor_subtype_handlers[obj->f3])(obj);
}

extern u32 St12_route_actor_handlers[];
void Hit_queue_test(u8 *, s32, s32, u32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
/* Per-frame step of a stage effect (kind unknown): saves the previous position, rotation and fixed-point position, runs the mode handler St12_route_actor_handlers[f08], rebuilds the
 * matrix at +0x8C from the angles at +0x54 scaled to 0x200 in all three axes, copies the position to +0xAC, and queues the hit test (bit 0 of the flags) and the draw (bit 1).
 * The same function as st05's Stg_route_actor_run (identical asm: tools/families.py).
 * Kind 0 of the two-entry kind table St12_actor_subtype_handlers (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *h) {
    MATRIX *orient;
    s32 scale_xyz[3];

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St12_route_actor_handlers[((StgRec *)h)->f08])((StgRec *)h);
    orient = (MATRIX *)((u8 *)h + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&((StgMove *)h)->rot, orient);
    scale_xyz[0] = 0x200;
    scale_xyz[1] = 0x200;
    scale_xyz[2] = 0x200;
    ScaleMatrix(orient, (VECTOR *)scale_xyz);
    *(StgPos *)((u8 *)h + 0xAC) /* PS1-layout */ = ((StgMove *)h)->pos;
    if (((StgRec *)h)->f00 & 1) {
        Hit_queue_test((u8 *)h, 1, -1, 0x01000008);
    }
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0x104, 0x200, 1);
    }
}

void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 St12_route_and_facing_f78_data[];
extern u8 St12_route_and_facing_f10_data[];
void Stg_route_actor_step(StgRec *);
/* Initialises the record: copies pos to +0xAC; zeroes f54, f56, f58, the words at +0x44, +0x48,
 * +0x64, f70 and +0x74; sets f4C to 2, calls Table_lookup_entry_stage(obj, NULL), sets the byte +0xEC to 1
 * and the halfword +0xEA to 0x140. Builds the matrix at +0x8C with RotMatrixYXZ from the vector at
 * +0x54 and scales it by (0x200, 0x200, 0x200). Sets f6E to 0x400, f78 to the address of
 * St12_route_and_facing_f78_data, f10 to the address of St12_route_and_facing_f10_data, f08 to 1, f09 to 0, fB4 to 0x808080, the byte +0xEE
 * to 0xF and the bytes +0xEF to +0xF2 to 0, then calls Stg_route_actor_step(obj).
 * Slot 0 of the route actor's four-entry f08 table St12_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(StgRec *obj) {
    s32 scale[3];

    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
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
    ((St12Route *)((u8 *)obj + 0xCC))->point = 1; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0xEA) = 0x140; /* PS1-layout */
    /* PS1-layout: views of the enclosing records at 0x54 / 0x8C */
    RotMatrixYXZ((SVECTOR *)&((StgMove *)obj)->rot, (MATRIX *)((u8 *)obj + 0x8C)); /* PS1-layout: matrix at +0x8C */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)scale); /* PS1-layout */
    obj->f6E = 0x400;
    obj->f78 = (s32)PS1_A(St12_route_and_facing_f78_data);
    obj->f10 = (s32)PS1_A(St12_route_and_facing_f10_data);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->fB4 = 0x808080;
    ((St12Route *)((u8 *)obj + 0xCC))->link_bits = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF2) = 0; /* PS1-layout */
    Stg_route_actor_step(obj);
}

void Stg_route_actor_check_links(StgRec *arg0);
extern u32 St12_route_actor_mode_handlers[];
extern u8 St12_route_actor_message_ids[];
/* The same function as st05's Stg_route_actor_step (identical asm: tools/families.py).
 * Slot 1 of the route actor's f08 table St12_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(StgRec *obj) {
    StgSubCC *sub = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (obj->f0C != 0) {
        return;
    }
    Stg_route_actor_check_links(obj);
    PS1_FN(StgFn, St12_route_actor_mode_handlers[obj->f09])(obj);
    if (*(u8 *)&obj->fF0 == 0 && pl->life < pl->life_max / 2 && !(D_80098A58 & 0x08000000)) {
        Moji_start_stage_message(0, 0x15);
        *(u8 *)&obj->fF0 = 1;
    }
    if (sub->message_latched != 0) {
        /* NEEDED: caching `pl->f71` in a local gives 11 differing lines, size 456 -> 444 B (formlint). */
        if (pl->f71 >= 0) {
            sub->message_latched = 0;
        }
    }
    if (pl->f71 < 0) { /* kept as a reread: a cached local changes 11 lines (456 -> 444 bytes) */
        if (sub->message_latched == 0 && !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, St12_route_actor_message_ids[sub->message_index]);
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
void St12_defer_record_10C_free_6BFC(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

void Fade_start_task(u32);
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern u8 D_800C3571[];
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern s8 D_800C3570[];
/* The same function as st05's Stg_route_actor_request_stage_change (identical asm: tools/families.py). */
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
            D_800C3560[0] = -0xCA0;
            D_800C3562[0] = -1;
            D_800C3564[0] = 0x600;
            D_800C356A[0] = 0xC00;
            D_800C3571[0] = 0xFF;
            D_800C3570[0] = 2;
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
extern u8 St12_route_points[];
/* Sets f56 to Bearing_between_svec(pos at +0x14, St12_route_points + 8 * k) & 0xFFF, where k is the byte at
 * +0xEC; sets f09 to 1; stores Math_distance_3s16_rec(St12_route_points + 8 * k - 8, St12_route_points + 8 * k) into both
 * words at +0xDC and +0xE0.
 * Slot 0 of the route actor's mode table St12_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *obj) {
    s32 point_offset;
    s32 distance;

    obj->f56 = Bearing_between_svec((SVECTOR *)&obj->pos, (SVECTOR *)(St12_route_points + ((St12Route *)((u8 *)obj + 0xCC))->point * 8) /* PS1-layout */) & 0xFFF;
    obj->f09 = 1;
    point_offset = ((St12Route *)((u8 *)obj + 0xCC))->point * 8; /* PS1-layout */
    distance = Math_distance_3s16_rec(St12_route_points + point_offset - 8, St12_route_points + point_offset);
    *(s32 *)((u8 *)obj + 0xDC) /* PS1-layout */ = distance;
    *(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ = distance;
}

void Stg_route_actor_hit_on_contact(StgMove *arg0);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
/* If f44 differs from the halfword at +0xEA, adds f4C to it. Calls Actor_move_by_heading(obj, f44, 0, 0)
 * and Stg_route_actor_hit_on_contact(obj), copies the word +0xDC to +0xE0, and sets +0xDC to Math_distance_3s16_rec(pos at
 * +0x14, St12_route_points + 8 * k) (k = the byte at +0xEC). When the old +0xE0 is less than the new
 * +0xDC (signed): k is incremented; if it reaches 0xD, sets f09 to 3 and f4C to 0x200, calls
 * Sound_queue_command_at(0x180, pos) and returns. Otherwise sets f09 to 2, stores a = Bearing_between_svec(pos,
 * St12_route_points + 8 * k) & 0xFFF into the halfword +0xE4, stores |f56 - a| & 0xFFF into the halfword
 * +0xE6 (replaced by 0x1000 minus it when it is >= 0x800), and stores half of the halfword +0xE6
 * into +0xE8.
 * Slot 1 of the route actor's mode table St12_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *obj) {
    s32 heading;
    /* NEEDED (formlint plain variants): local speed: s16 -> s32: 12 differing lines.
     */
    s16 speed;
    s32 wrapped_turn;
    s32 distance;
    s32 turn;
    u8 *pos_bytes;
    /* NEEDED (formlint plain variants): local next_point: u8 -> u32: 6 differing lines, size 352 ->
     * 348 B. local next_point: u8 -> s32: 6 differing lines, size 352 -> 348 B.
     */
    u8 next_point;

    speed = obj->vel_x;
    if (speed != *(s16 *)((u8 *)obj + 0xEA) /* PS1-layout */) {
        obj->vel_x = speed + (u16) obj->accel_x;
    }
    Actor_move_by_heading((u8 *)obj, (s32) obj->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *) obj);
    pos_bytes = (u8 *)&obj->pos;
    *(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)obj + 0xDC) /* PS1-layout */;
    distance = Math_distance_3s16_rec(pos_bytes, St12_route_points + ((St12Route *)((u8 *)obj + 0xCC))->point * 8 /* PS1-layout */);
    *(s32 *)((u8 *)obj + 0xDC) /* PS1-layout */ = distance;
    if (*(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ < distance) {
        next_point = ((St12Route *)((u8 *)obj + 0xCC))->point /* PS1-layout */ + 1;
        ((St12Route *)((u8 *)obj + 0xCC))->point /* PS1-layout */ = next_point;
        if (next_point == 0xD) {
            obj->f09 = 3;
            obj->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) pos_bytes);
            return;
        }
        obj->f09 = 2;
        heading = Bearing_between_svec((SVECTOR *) pos_bytes, (SVECTOR *) (St12_route_points + ((St12Route *)((u8 *)obj + 0xCC))->point * 8 /* PS1-layout */)) & 0xFFF;
        ((St12Route *)((u8 *)obj + 0xCC))->heading /* PS1-layout */ = heading;
        turn = obj->f56 - heading;
        wrapped_turn = (turn < 0 ? -turn : turn) & 0xFFF;
        ((St12Route *)((u8 *)obj + 0xCC))->turn_angle /* PS1-layout */ = wrapped_turn;
        if (wrapped_turn >= 0x800) {
            ((St12Route *)((u8 *)obj + 0xCC))->turn_angle /* PS1-layout */ = 0x1000 - wrapped_turn;
        }
        ((St12Route *)((u8 *)obj + 0xCC))->half_turn_angle /* PS1-layout */ = (s16) (u16) ((St12Route *)((u8 *)obj + 0xCC))->turn_angle /* PS1-layout */ / 2;
    }
}

void Stg_route_point_event(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls Stg_route_point_event. Then f44 -= f4C or += f4C (by f1A vs f1C),
 * Actor_move_by_heading, Stg_route_actor_hit_on_contact and the new heading from Bearing_between_svec against route point St12_route_points[point]. */
void Stg_route_turn_advance(StgRec *rec) {
    St12Route *route = (St12Route *)((u8 *)rec + 0xCC); /* PS1-layout */
    s32 diff;

    diff = rec->f56 - route->heading;
    if (abs(diff) >= 0x800) {
        if (route->heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        }
    } else if (route->heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (rec->f56 <= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (rec->f56 >= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    /* NEEDED (formlint): caching the f4C speed step across the two branches changes 7 lines, 424 to 420 bytes. */
    if (route->turn_angle > route->half_turn_angle) {
        rec->vel_x = rec->vel_x - rec->accel_x;
    } else {
        rec->vel_x = rec->vel_x + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)rec);
    route->heading = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(St12_route_points + route->point * 8)) & 0xFFF;
}
