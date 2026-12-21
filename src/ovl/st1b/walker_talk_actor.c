#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "ovl/stgsteer.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "ovl/st1b_decls.h"
#include "stage_id.h"

/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1.
 * Slot 1 of the walking object's two-entry handler table St1b_walker_handlers. */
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

/* d = Actor_position_distance(player, rec); the word at +0x350 = d. Switch on f09.
 0: if d < 0x12C: Actor_anim_select_yaw_pose(rec, 4, 0), f0B = 0, f09++.
 1: if fA7 < 0: Actor_anim_select_yaw_pose(rec, 0, 0), f08 = 1, f09 = 0, f0B = 0. */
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

/* A stage-intro step on the record's state byte f09: state 0 (unless fAC is 3) calls Actor_anim_select_yaw_pose on the record, clears f0B and steps the state; states 0 and 1 then mask f56 to 12 bits and, once Camera_is_blending is 0, call Moji_start_stage_message(0, f0C) and step; 2 waits for the
 * flag 0x08000000 and, in stage 0x12 with f0C and the low byte of D_80098A58 clear, jumps to state 20, else steps; 4 and 22 wait for Camera_is_blending and give the player back (fBD bit 0x40 cleared, f00 bit 2 set; 22
 * also plays sound 0x238 and frees the record); 20 clears f00 bit 2; 3 and 21 run Camera_move_end_scene_restore; the other states do nothing. */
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

void Actor_work_clear(u8 *);
extern s16 Fade_timer;

/* Switch on f09; the player is Player_work.
 0: if Actor_end_check(player) != 0: player kind = 3, player f09 = 0, the player word at +0xC = 0, f09++.
 1: player f448 = 0x30, f09++, then continues into 2.
 2: if Fade_timer == 0: Player_post_request(rec pos, 2, 0, 5); f44 = 0x200; f56 = 0xA8C; f00 |= 2; the halfword at +0x34C = 0xB4; pos = player pos; pos2 = pos; the 6 bytes at +0x36C = pos2; fix = player fix; fix2 = fix; pos.y -= 0x32; f09++.
 3: the halfword at +0x34C -= 1; if it is 0: f09++; continues into 4.
 4: Actor_move_by_heading(rec, f44, 0, 0); Stg_walker_fall_to_ground(rec, Contact_move_actor(rec)); if D_800987B0[0] == 0: Actor_work_clear(player), player f00 |= 2, Sce_flag_set(0x239), f08 = 1, f09 = 0.
 Slot 7 of the walker's state table (Stg_walker_run dispatches it); the walker's init selects it when f03 == 2. It holds the player (kind 3) while it starts at the player's position 0x32 higher, waits until the StgSub halfword f4 == 0 (from 0xB4), then walks; when D_800987B0[0] == 0 it frees the player and returns to slot 1. */
void Stg_walker_appear_at_player(StgRec *obj) {
    PL_WORK *pl;
    StgTail348 *sub;
    u32 step;
    /* NEEDED (formlint plain variants): local n: u8 -> u32: 4 differing lines. local n: u8 -> s32:
     * 4 differing lines.
     */
    u8 n;
    /* NEEDED (formlint plain variants): local y: u16 -> u32: 1 differing lines. local y: u16 ->
     * s32: 1 differing lines.
     */
    u16 y;

    step = obj->f09;
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (step) {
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
            sub->timer = 0xB4; /* PS1-layout */
            obj->pos = pl->pos;
            ((StgMove *)obj)->pos2 = obj->pos;
            *(StgPos *)((u8 *)sub + 0x24) = ((StgMove *)obj)->pos2; /* PS1-layout */
            ((StgMove *)obj)->fix = pl->fix;
            ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
            /* codegen: the step counter is read and bumped before the height is read, and both stores come after, as in the original */
            n = obj->f09 + 1;
            y = obj->pos.y;
            obj->pos.y = y - 0x32;
            obj->f09 = n;
        }
        break;
    case 3:
        /* NEEDED (formlint plain variants): reread sub->f4 x2 cached in a new local of the field's
         * own type: 12 differing lines, size 580 -> 572 B.
         */
        sub->timer = sub->timer - 1;
        if (sub->timer == 0) {
            obj->f09 = obj->f09 + 1;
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

extern s32 St1b_selection_camera_hold_point[4];

/* If D_800B5334 == rec address (sel = the record it points to): player f00 &= 0xFD, player fBD |= 0x40, D_800B5334 = 0; St1b_selection_camera_hold_point = { halfword at sel +0x180, halfword at sel +0x182 - 0x20, halfword at sel +0x184 }; Camera_move_start_scene_hold(St1b_selection_camera_hold_point, 0x100, Bearing_between_svec(player pos, sel pos) + 0x800, D_800A396C); returns 1. Otherwise returns 0. */
s32 Stg_walker_wait_select(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *sel;

    sel = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == PS1_A(obj)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_800B5334 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to D_800B5334 as in the original */
        St1b_selection_camera_hold_point[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        St1b_selection_camera_hold_point[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        St1b_selection_camera_hold_point[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(St1b_selection_camera_hold_point, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* h = Record_height_probe(rec). If hit_flags mask 0x1000 is clear: f46 += 4, pos.y += f46; if pos.y > h, goes to the reset. Otherwise (mask set, or pos.y > h): pos.y = h, f46 = 0. Then f20 = pos.y << 16. */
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

/* If advance != 0: the halfword at +0x348 += 1; if it is >= 0x3D: it = 0, f09 = 0x14, the halfword at +0x34A = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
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

/* If the word at +0x350 < 0x64: the 6 bytes at +0xC4 = the 6 bytes at +0x180; D_800B5274 = the 6 bytes at Player_work_pos; hit_params = {2, 9, 4}. If Actor_probe_target_direction(rec, player, hit_params, hit_result) mask 0x10 is clear: pos = pos2; the 16 bytes at +0x1C = the 16 bytes at +0x34; if the byte at +0xAC != 0: Actor_anim_select_yaw_pose(rec, 0, 0), f0B = 0; else f0B++ and, if f0B >= 0x3D: Actor_anim_select_yaw_pose(rec, 1, 0), f09 = 0x14, the halfword at +0x34A = (f56 + 0x800) & 0xFFF. Returns 0 in that case, otherwise 1 (also when the word at +0x350 >= 0x64). */
s32 Stg_walker_check_player_behind(StgRec *r) {
    s32 hit_result[4];
    s16 hit_params[3];
    /* NEEDED (formlint plain variants): local n: u8 -> u32: 3 differing lines, size 368 -> 364 B.
     * local n: u8 -> s32: 4 differing lines, size 368 -> 364 B.
     */
    u8 n;

    if (((StgSteerSub *)((u8 *)r + 0x348))->dist /* PS1-layout */ < 0x64) {
        ((StgProbeRec *)r)->probe = ((StgProbeRec *)r)->f180[0];
        D_800B5274 = *(StgPos *)Player_work_pos;
        hit_params[0] = 2;
        hit_params[1] = 9;
        hit_params[2] = 4;
        if (!(Actor_probe_target_direction((u8 *)r, Player_work, hit_params, hit_result) & 0x10)) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            *(StgWords4 *)((u8 *)r + 0x1C) = *(StgWords4 *)((u8 *)r + 0x34); /* PS1-layout: a 16-byte block move, four words */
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

/* The copy of st18 Stg_apply_slot5_vertex_pair_10.
 * Flutter_slot5_pair_10_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(the byte at the address in Flutter_slot5_pair_10_script_cursor, 0x2A, 0x33, 6)). */
void Stg_apply_slot5_vertex_pair_10(StgRec *obj) {
    Flutter_slot5_pair_10_elapsed_ticks = 0;
    Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, Flutter_slot5_pair_10_script_cursor), 0x2A, 0x33, 6));
}

/* The copy of st18 Stg_apply_slot5_vertex_pair_12.
 * Flutter_slot5_pair_12_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(the byte at the address in Flutter_slot5_pair_12_script_cursor, 0x2A, 0x33, 6)). */
void Stg_apply_slot5_vertex_pair_12(StgRec *obj) {
    Flutter_slot5_pair_12_elapsed_ticks = 0;
    Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, Flutter_slot5_pair_12_script_cursor), 0x2A, 0x33, 6));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void Stg_step_slot5_vertex_scripts(void *header) {
    StgRec *record = (StgRec *)header;
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines (296 -> 288 B) (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, Flutter_slot5_pair_10_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Flutter_slot5_pair_10_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Flutter_slot5_pair_10_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot5_vertex_pair_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Flutter_slot5_pair_10_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Flutter_slot5_pair_10_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Flutter_slot5_pair_10_script_cursor += 4;
                Stg_apply_slot5_vertex_pair_10(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, Flutter_slot5_pair_12_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Flutter_slot5_pair_12_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Flutter_slot5_pair_12_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot5_vertex_pair_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Flutter_slot5_pair_12_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Flutter_slot5_pair_12_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Flutter_slot5_pair_12_script_cursor += 4;
                Stg_apply_slot5_vertex_pair_12(record);
            }
        }
    }
}

/* Two 6-byte entry lists, read through the addresses in Flutter_slot5_pair_10_cue_cursor and Flutter_slot5_pair_12_cue_cursor; scene = D_800C4C48. For the entry e at Flutter_slot5_pair_10_cue_cursor: if its first byte != 0xFF, its halfword f0 == the scene halfword at +8 and its f2 == Scene_script_second_selector_frames: Flutter_slot5_pair_10_script_cursor = Flutter_slot5_pair_10_scripts[e f4], Stg_apply_slot5_vertex_pair_10(rec), Flutter_slot5_pair_10_cue_cursor += 6. For the entry at Flutter_slot5_pair_12_cue_cursor: the same test against the scene halfword at +8 and the scene word at +0x1C: Flutter_slot5_pair_12_script_cursor = Flutter_slot5_pair_12_scripts[e f4], Stg_apply_slot5_vertex_pair_12(rec), Flutter_slot5_pair_12_cue_cursor += 6. Then Stg_step_slot5_vertex_scripts(obj_bytes). */
void Stg_trigger_slot5_vertex_scripts(void *obj_bytes) {
    SceneEnt *e;
    SceneRec *scene;

    scene = (SceneRec *)D_800C4C48;
    e = PS1_P(SceneEnt, Flutter_slot5_pair_10_cue_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == STG_GET_BYTE_PAIR_HALF(scene->first_selector, scene->second_selector)) && ((s32)e->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout: byte sentinel */
        Flutter_slot5_pair_10_script_cursor = Flutter_slot5_pair_10_scripts[e->script_index];
        Stg_apply_slot5_vertex_pair_10((StgRec *)obj_bytes);
        Flutter_slot5_pair_10_cue_cursor += 6;
    }
    e = PS1_P(SceneEnt, Flutter_slot5_pair_12_cue_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == STG_GET_BYTE_PAIR_HALF(scene->first_selector, scene->second_selector)) && ((s32)e->scene_word_key == scene->script_second_selector_frames)) { /* PS1-layout: byte sentinel */
        Flutter_slot5_pair_12_script_cursor = Flutter_slot5_pair_12_scripts[e->script_index];
        Stg_apply_slot5_vertex_pair_12((StgRec *)obj_bytes);
        Flutter_slot5_pair_12_cue_cursor += 6;
    }
    Stg_step_slot5_vertex_scripts(obj_bytes);
}

extern u8 Scene_mode;
extern u8 Flutter_slot5_pair_10_scene_48_cues[];
extern u8 Flutter_slot5_pair_12_scene_48_cues[];
extern u8 Flutter_slot5_pair_10_default_cues[];
extern u8 Flutter_slot5_pair_12_default_cues[];

/* Initializes the actor model and selects the two vertex cue lists.
 * Scene 0x48 uses its own list pair. Other scenes use the default pair. */
void Flutter_init_actor_vertex_cues(StgRec *actor) {
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    if (Scene_mode == 0x48) {
        Flutter_slot5_pair_10_cue_cursor = PS1_A(Flutter_slot5_pair_10_scene_48_cues);
        Flutter_slot5_pair_12_cue_cursor = PS1_A(Flutter_slot5_pair_12_scene_48_cues);
    } else {
        Flutter_slot5_pair_10_cue_cursor = PS1_A(Flutter_slot5_pair_10_default_cues);
        Flutter_slot5_pair_12_cue_cursor = PS1_A(Flutter_slot5_pair_12_default_cues);
    }
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f08 += 1;
}

/* The copy of st18 Stg_start_animation_10: animation 0x10 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 0x10, 0), state++. */
void Stg_start_animation_10(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x10, 0);
        obj->state++;
    }
}

/* The copy of st18 Stg_start_animation_11: animation 0x11 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 0x11, 0), state++. */
void Stg_start_animation_11(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x11, 0);
        obj->state++;
    }
}

/* The copy of st18 Stg_start_animation_12: animation 0x12 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 0x12, 0), state++. */
void Stg_start_animation_12(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x12, 0);
        obj->state++;
    }
}

/* The copy of st18 Stg_start_animation_13: animation 0x13 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 0x13, 0), state++. */
void Stg_start_animation_13(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x13, 0);
        obj->state++;
    }
}

/* The Stg_step_scheduled_animation family (same asm, tools/families.py --extent; m7-extfam3 r1): also st18. The first of the two st1b copies (the suffix rule, docs/naming.md). */
/* Calls Flutter_scheduled_animation_handlers[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec +0x1C, rec pos), Actor_anim_tick_b(rec). Then Stg_trigger_slot5_vertex_scripts(rec). */
void Stg_step_scheduled_animation(StgRec *obj) {
    PS1_FN(StgFn, Flutter_scheduled_animation_handlers[obj->f09])(obj);
    if (obj->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_tick_b(obj);
    }
    Stg_trigger_slot5_vertex_scripts(obj);
}

/* If f08 == 0: Flutter_init_actor_vertex_cues(rec). Then Stg_step_scheduled_animation(rec), Shadow_queue_actor(rec, 0x32, 0x2AB, 0). */
void St1b_step_vertex_cue_actor(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        Flutter_init_actor_vertex_cues((StgRec *)h);
    }
    Stg_step_scheduled_animation((StgRec *)h);
    Shadow_queue_actor((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

/* Runs the talk actor's lifecycle handler and copies vertex
 * coordinates between the two model-record pairs. */
void Flutter_update_talk_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    PS1_FN(StgFn, Flutter_talk_actor_handlers[actor->f08])(actor);
    Model_rows_copy_with_delta(actor->f88, 0x110010, Math_pack_divmod_scaled(0, 0x33, 0x37, 5));
    Model_rows_copy_with_delta(actor->f88, 0x130012, Math_pack_divmod_scaled(0, 0x33, 0x37, 5));
}

/* Initializes the talk flags, actor motion and model state,
 * then starts animation 0 and advances the actor mode. */
void Flutter_init_talk_actor(StgRec *actor) {
    ((St1bFlutterTab *)actor->f4E0)->f00 = 2;
    actor->f10 = PS1_A(St1b_flutter_talk_actor_reach_box);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f09 = 0;
    actor->f00 |= 2;
    ((St1bFlutterTab *)actor->f4E0)->f0A = actor->f56;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->f08 = actor->f08 + 1;
}

/* Samples the interaction latch, runs the current talk mode and
 * refreshes animation. Updates collision and queues a hit test
 * when the actor flags allow them. */
/* FAKEMATCH(ps1-split, D7, edited body): the 8-byte pos/rot copies through PS1_COPY_BYTES8 (an incompatible Bytes8 view, R1) and the f4E0 flag halfword through PS1_GET_BYTES_HALF (a cast read over the byte area, R1; user 2026-11-19); tab, the f4E0 address, is formed before the calls and read after them (D7, refused 2026-11-02); functest st1b_Flutter_step_talk_actor */
void Flutter_step_talk_actor(StgRec *obj) {
    StgMove *move;
    /* NEEDED (formlint plain variants): local animation: u8 -> u32: 2 differing lines. local
     * animation: u8 -> s32: 2 differing lines.
     */
    u8 animation;
    u8 *tab; /* the flag halfword at f4E0, read again after the calls */

    obj->prev_anim_id = obj->anim_id;
    move = (StgMove *)obj;
    PS1_COPY_BYTES8(move->pos2, move->pos);
    move->fix2 = move->fix;
    PS1_COPY_BYTES8(move->rot2, move->rot);
    tab = obj->f4E0;
    if (PS1_GET_BYTES_HALF(tab) & 2) {
        Flutter_begin_target_actor_talk((s32)PS1_A(obj));
    }
    PS1_FN(StgFn, Flutter_talk_actor_mode_handlers[obj->f09])(obj);
    animation = obj->anim_id;
    if (obj->prev_anim_id != animation) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)animation, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x32, 0x2AB, 0);
    }
    if (!(PS1_GET_BYTES_HALF(tab) & 4)) {
        Hit_queue_test((u8 *)obj, 1, -1, 0);
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1b_defer_class40_free_9028(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table Flutter_idle_timer_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, Flutter_idle_timer_handlers[obj->state])(obj);
}

/* Talk work at actor offset 0x4E0. Flutter_talk_actor_state_handlers dispatches through
 * the byte at 0x4E3, and Flutter_idle_timer_handlers uses the idle timer at 0x4E8. */
typedef struct {
    u16 flags;
    u8 saved_animation;
    u8 step;
    s16 saved_heading;
    s16 turn_rate;
    u16 idle_timer;
} FlutterTalkWork;
PS1_LAYOUT(FlutterTalkWork, 0xA);
STATIC_ASSERT(STG_OFF(FlutterTalkWork, idle_timer) == 8, flutter_talk_timer_off);

/* Selects animation 0, picks an idle delay from the Flutter table and
 * advances the talk actor to its countdown state. */
void Flutter_set_actor_idle_timer(StgRec *actor) {
    u32 delay_index;
    /* NEEDED (formlint plain variants): local next_state: u8 -> u32: 8 differing lines, size 76 -> 80 B.
     * local next_state: u8 -> s32: 8 differing lines, size 76 -> 80 B.
     */
    u8 next_state;
    u32 delay;

    actor->anim_id = 0;
    delay_index = rand() & 0xF;
    next_state = actor->state + 1;
    delay = Flutter_talk_actor_idle_delays[delay_index];
    ((FlutterTalkWork *)actor->f4E0)->idle_timer = delay;
    actor->state = next_state;
}

/* Counts down the talk actor's idle delay. At zero it selects animation 9
 * and advances to the next idle state. */
void Flutter_count_actor_idle_timer(StgRec *actor) {
    FlutterTalkWork *talk = (FlutterTalkWork *)actor->f4E0;
    u32 timer;

    timer = talk->idle_timer - 1;
    talk->idle_timer = timer;
    if ((timer << 0x10) == 0) {
        actor->anim_id = 9;
        actor->state = actor->state + 1;
    }
}

/* The Stg_idle_anim_wait family (same asm, tools/families.py --extent; m7-extfam3 r1): also st03, st04, st05, st06, st08, st0a, st0b, st0c, st0d, st0f, st10, st11, st12, st13, st19, st1a, st1c and st1b's own Stg_idle_anim_wait. The second copy in st1b (the suffix rule, docs/naming.md). */
/* If fA7 < 0: state = 0. */
void Stg_idle_anim_wait_b(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 0;
    }
}

/* Runs the current interaction step from the talk state byte. */
void Flutter_run_talk_actor_state(StgRec *actor) {
    PS1_FN(StgFn, Flutter_talk_actor_state_handlers[actor->f4E0[3]])(actor);
}

/* Saves the current heading and animation, calculates the turn rate
 * toward the player and starts the talk interaction. */
void Flutter_begin_actor_talk_turn(StgRec *actor) {
    FlutterTalkWork *talk = (FlutterTalkWork *)actor->f4E0;
    s32 turn_magnitude;
    /* NEEDED (formlint plain variants): local saved_animation: u8 -> u32: 1 differing lines. local
     * saved_animation: u8 -> s32: 1 differing lines.
     */
    u8 saved_animation;

    saved_animation = actor->anim_id;
    actor->anim_id = 0U;
    talk->step = (talk->step + 1);
    talk->saved_heading = actor->f56;
    talk->saved_animation = saved_animation;
    if (Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56, 0x800) < 0) {
        turn_magnitude = -Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56, 0x800);
    } else {
        turn_magnitude = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56, 0x800);
    }
    turn_magnitude = (s32)((u32)turn_magnitude >> 3);
    talk->turn_rate = turn_magnitude;
    Player_post_request((s32)PS1_A(&actor->pos), 0, 0, (u8)actor->f0C);
}

/* Turns toward the player at the saved rate and waits for the
 * flag that starts animation 9. A finished interaction selects step 3. */
void Flutter_step_talk_actor_turn(StgRec *actor) {
    FlutterTalkWork *talk = (FlutterTalkWork *)actor->f4E0;
    actor->f56 = (((u16)actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56,
                                                     talk->turn_rate)) & 0xFFF);
    if (D_80098A58 & 0x200000) {
        actor->anim_id = 9;
        talk->step = (talk->step + 1);
    }
    if (D_800987B0[0] == 0) {
        talk->step = 3U;
        actor->anim_id = 0;
        talk->flags = (talk->flags & 0xFFFB);
    }
}

/* Keeps turning toward the player during animation 9. Returns to
 * the wait step when the clip ends, or to step 3 when talk ends. */
void Flutter_step_talk_actor_anim_09(StgRec *actor) {
    FlutterTalkWork *talk = (FlutterTalkWork *)actor->f4E0;
    actor->f56 = (((u16)actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56, talk->turn_rate)) & 0xFFF);
    if (actor->fA7 < 0) {
        actor->anim_id = 0;
        talk->step = (talk->step - 1);
    }
    if (D_800987B0[0] == 0) {
        talk->step = 3;
        actor->anim_id = 0;
        talk->flags = (talk->flags & 0xFFFB);
    }
}

/* Turns toward the saved heading after talk ends. At a zero turn
 * step or with story flag 0x4E set, restores the saved animation
 * and sets the talk-complete flag. */
void Flutter_restore_talk_actor_heading(StgRec *actor) {
    FlutterTalkWork *talk = (FlutterTalkWork *)actor->f4E0;
    s32 heading_step;
    /* u16 kept: widening `heading` to u32/s32 gives 1 differing line (formlint) */
    u16 heading;

    heading_step = Bearing_step_toward_angle(talk->saved_heading, actor->f56, talk->turn_rate);
    if ((((u32)heading_step << 0x10) == 0) || (Sce_flag_test(0x4EU) != 0)) {
        actor->f09 = 1;
        actor->anim_id = talk->saved_animation;
        talk->flags |= 2;
        return;
    }
    heading = actor->f56;
    actor->f56 = ((heading + heading_step) & 0xFFF);
}

/* If D_800B5334 == object_addr: obj = the record at D_800B5334; obj f09 = 1, the byte at +0x4E3 = 0, the halfword at +0x4E0 = (it | 4) & 0xFFFD. */
void Flutter_begin_target_actor_talk(s32 object_addr) {
    StgRec *obj;

    obj = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == object_addr) {
        FlutterTalkWork *talk = (FlutterTalkWork *)((u8 *)obj + 0x4E0); /* PS1-layout: talk flags and step */

        obj->f09 = 1;
        talk->step = 0;
        talk->flags = (talk->flags | 4) & 0xFFFD;
    }
}

/* The copy of st18 Stg_apply_slot6_vertex_pair_10.
 * Flutter_slot6_pair_10_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(the byte at the address in Flutter_slot6_pair_10_script_cursor, 0x33, 0x37, 5)). */
void Stg_apply_slot6_vertex_pair_10(StgRec *obj) {
    Flutter_slot6_pair_10_elapsed_ticks = 0;
    Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, Flutter_slot6_pair_10_script_cursor), 0x33, 0x37, 5));
}

/* The copy of st18 Stg_apply_slot6_vertex_pair_12.
 * Flutter_slot6_pair_12_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(the byte at the address in Flutter_slot6_pair_12_script_cursor, 0x33, 0x37, 5)). */
void Stg_apply_slot6_vertex_pair_12(StgRec *obj) {
    Flutter_slot6_pair_12_elapsed_ticks = 0;
    Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, Flutter_slot6_pair_12_script_cursor), 0x33, 0x37, 5));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void Stg_step_slot6_vertex_scripts(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines (296 -> 288 B) (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, Flutter_slot6_pair_10_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Flutter_slot6_pair_10_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Flutter_slot6_pair_10_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot6_vertex_pair_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Flutter_slot6_pair_10_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Flutter_slot6_pair_10_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Flutter_slot6_pair_10_script_cursor += 4;
                Stg_apply_slot6_vertex_pair_10(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, Flutter_slot6_pair_12_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &Flutter_slot6_pair_12_script_cursor; /* read-modify-write through the global's address, as the original does (plain `Flutter_slot6_pair_12_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_apply_slot6_vertex_pair_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &Flutter_slot6_pair_12_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, Flutter_slot6_pair_12_script_cursor)[1]) { /* PS1-layout: duration halfword */
                Flutter_slot6_pair_12_script_cursor += 4;
                Stg_apply_slot6_vertex_pair_12(record);
            }
        }
    }
}

/* Two 6-byte entry lists, read through the addresses in Flutter_slot6_pair_10_cue_cursor and Flutter_slot6_pair_12_cue_cursor. For each: if the entry byte at +0 != 0xFF, its halfword at +0 == the halfword at +8 of D_800C4C48 and its halfword at +2 == Scene_script_second_selector_frames (the word at +0x1C): Flutter_slot6_pair_10_script_cursor (list 1) or Flutter_slot6_pair_12_script_cursor (list 2) = Flutter_slot6_pair_10_scripts[f4] or Flutter_slot6_pair_12_scripts[f4]; calls Stg_apply_slot6_vertex_pair_10(rec) (list 1) or Stg_apply_slot6_vertex_pair_12(rec) (list 2); the list address += 6. Then Stg_step_slot6_vertex_scripts(rec). */
void Stg_trigger_slot6_vertex_scripts(StgRec *obj) {
    SceneEnt *e;
    SceneRec *scene;

    scene = (SceneRec *)D_800C4C48;
    e = PS1_P(SceneEnt, Flutter_slot6_pair_10_cue_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == STG_GET_BYTE_PAIR_HALF(scene->first_selector, scene->second_selector)) && ((s32)e->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout: byte sentinel */
        Flutter_slot6_pair_10_script_cursor = Flutter_slot6_pair_10_scripts[e->script_index];
        Stg_apply_slot6_vertex_pair_10(obj);
        Flutter_slot6_pair_10_cue_cursor += 6;
    }
    e = PS1_P(SceneEnt, Flutter_slot6_pair_12_cue_cursor);
    if ((*(u8 *)&e->scene_key != 0xFF) && (e->scene_key == STG_GET_BYTE_PAIR_HALF(scene->first_selector, scene->second_selector)) && ((s32)e->scene_word_key == scene->script_second_selector_frames)) { /* PS1-layout: byte sentinel */
        Flutter_slot6_pair_12_script_cursor = Flutter_slot6_pair_12_scripts[e->script_index];
        Stg_apply_slot6_vertex_pair_12(obj);
        Flutter_slot6_pair_12_cue_cursor += 6;
    }
    Stg_step_slot6_vertex_scripts(obj);
}

extern u8 Flutter_slot6_pair_10_scene_48_cues[];
extern u8 Flutter_slot6_pair_12_scene_48_cues[];
extern u8 Flutter_slot6_pair_10_default_cues[];
extern u8 Flutter_slot6_pair_12_default_cues[];
/* Selects the two animation tracks for entry 0x48 or the alternate
 * entry and initializes the actor's draw flags, scale and colour. */
void Flutter_init_scene_animation_tracks(StgRec *actor) {
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    if (Scene_mode == 0x48) {
        Flutter_slot6_pair_10_cue_cursor = PS1_A(Flutter_slot6_pair_10_scene_48_cues);
        Flutter_slot6_pair_12_cue_cursor = PS1_A(Flutter_slot6_pair_12_scene_48_cues);
    } else {
        Flutter_slot6_pair_10_cue_cursor = PS1_A(Flutter_slot6_pair_10_default_cues);
        Flutter_slot6_pair_12_cue_cursor = PS1_A(Flutter_slot6_pair_12_default_cues);
    }
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f08 += 1;
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 1, 0), state++. */
void Stg_start_animation_1_b(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        obj->state++;
    }
}

/* Starts animation 2 once and steps the actor forward each frame. */
void Flutter_step_actor_walk_anim_02(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
        actor->state++;
    }
    Actor_move_by_heading((u8 *)actor, 0x3D, 0, 0);
}

/* The copy of st18 Stg_start_animation_3: animation 0x3 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 3, 0), state++. */
void Stg_start_animation_3(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
        obj->state++;
    }
}

/* The copy of st18 Stg_start_animation_4: animation 0x4 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 4, 0), state++. */
void Stg_start_animation_4(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 4, 0);
        obj->state++;
    }
}

/* The copy of st18 Stg_start_animation_5: animation 0x5 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 5, 0), state++. */
void Stg_start_animation_5(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 5, 0);
        obj->state++;
    }
}
