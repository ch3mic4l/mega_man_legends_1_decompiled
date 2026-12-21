#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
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
#include "ovl/st1b_route.h"
#include "stgreq_ids.h"

/* Moves the actor during animation 7, then turns and starts
 * animation 8. The linked actor gates the final Z movement. */
void Flutter_step_actor_anim_7_to_8(StgRec *actor) {
    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 7, 0);
        actor->f0C = 0x50;
        actor->state++;
        break;
    case 2:
        actor->f1C += 0x3AEE;
        actor->f20 += 0x39DCC; /* store order kept for the match: with f0C-- first, cc1 reloads f0C (lb) for the test */
        actor->f0C--;
        if (actor->f0C == 0) {
            actor->state++;
        }
        break;
    case 3:
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->f56 -= 0x400;
        actor->state++;
        break;
    case 4:
        if (PS1_P(StgRec, actor->f98)->f00 == 0x11) {
            actor->f0C = 0x16;
            actor->state++;
        }
        break;
    case 5:
        actor->f0C--;
        if (actor->f0C == 0) {
            actor->state++;
        }
        actor->f24 += 0xFFFCE000;
        break;
    case 6:
        break;
    }
}

/* The copy of st18 Stg_start_animation_6: animation 0x6 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 6, 0), state++. */
void Stg_start_animation_6(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 6, 0);
        obj->state++;
    }
}

/* The Stg_step_scheduled_animation family (same asm, tools/families.py --extent; m7-extfam3 r1): also st18. The second copy in st1b (the suffix rule, docs/naming.md). */
/* Calls Flutter_walk_animation_mode_handlers[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec+0x1C, rec+0x14), Actor_anim_tick_b(rec). Then Stg_trigger_slot6_vertex_scripts(rec). */
void Stg_step_scheduled_animation_b(StgRec *obj) {
    PS1_FN(StgFn, Flutter_walk_animation_mode_handlers[obj->f09])(obj);
    if (obj->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
        Actor_anim_tick_b(obj);
    }
    Stg_trigger_slot6_vertex_scripts(obj);
}

void Flutter_init_scene_animation_tracks(StgRec *actor);

/* Frame update of the track actor, variant 0 of its f03 table (Flutter_pool_40_kind_06_subhandlers[0]): the first frame (f08 0) runs the init
 * Flutter_init_scene_animation_tracks, then every frame the step Stg_step_scheduled_animation_b (f09 phase, fix to pos, the tracks); in any
 * phase but 0 and 5 it queues the shadow Shadow_queue_actor(rec, 0x32, 0x2AB, 0). Same family as st1e Stg_track_actor_frame_update. */
void Stg_track_actor_frame_update(ObjHdr *h) {
    u32 phase;

    if (((StgRec *)h)->f08 == 0) {
        Flutter_init_scene_animation_tracks((StgRec *)h);
    }
    Stg_step_scheduled_animation_b((StgRec *)h);
    phase = ((StgRec *)h)->f09;
    if ((phase != 0) && (phase != 5)) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
    }
}

/* Calls Flutter_route_and_facing_actor_kinds[f3](rec). */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *obj = (StgFx *)h;
    PS1_FN(StgFxFn, Flutter_route_and_facing_actor_kinds[obj->f3])(obj);
}

/* Copies pos, fix and rot to pos2, fix2 and rot2; calls St1b_route_actor_handlers[f08](rec). RotMatrixYXZ(the angles at +0x54, the matrix at +0x8C); ScaleMatrix(that matrix, (0x200, 0x200, 0x200)); pos is copied to +0xAC. If f00 mask 0x01 is set: Hit_queue_test(rec, 1, -1, 0x01000008). If f00 mask 0x02 is set: Shadow_queue_actor(rec, 0x104, 0x200, 1).
 * Kind 0 of the two-entry kind table Flutter_route_and_facing_actor_kinds (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *fx) {
    s32 scale[3];

    ((StgMove *)fx)->pos2 = ((StgMove *)fx)->pos;
    ((StgMove *)fx)->fix2 = ((StgMove *)fx)->fix;
    ((StgMove *)fx)->rot2 = ((StgMove *)fx)->rot;
    PS1_FN(St1bStepFn, St1b_route_actor_handlers[((StgRec *)fx)->f08])((StgRec *)fx);
    RotMatrixYXZ((SVECTOR *)((u8 *)fx + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)fx + 0x8C) /* PS1-layout */);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)fx + 0x8C), (VECTOR *)scale); /* PS1-layout */
    *(StgPos *)((u8 *)fx + 0xAC) = ((StgMove *)fx)->pos; /* PS1-layout */
    if (((StgRec *)fx)->f00 & 1) {
        Hit_queue_test((u8 *)fx, 1, -1, 0x01000008U);
    }
    if (((StgRec *)fx)->f00 & 2) {
        Shadow_queue_actor((u8 *)fx, 0x104, 0x200, 1);
    }
}

/* Init: pos is copied to +0xAC; f54, f56, f58 = 0; the words at +0x44, +0x48, +0x64 = 0; f70 = 0; the word at +0x74 = 0; f4C = 2; Table_lookup_entry_stage(rec, NULL); the byte at +0xEC = 1; the halfword at +0xEA = 0x140; RotMatrixYXZ(the angles at +0x54, the matrix at +0x8C), then ScaleMatrix(that matrix, (0x200, 0x200, 0x200)); f6E = 0x400; f78 = St1b_route_and_facing_collision_bounds; f10 = St1b_route_and_facing_reach_box; f08 = 1; f09 = 0; fB4 = 0x808080; the byte at +0xEE = 0xF; the bytes at +0xEF..+0xF2 = 0; Stg_route_actor_step(rec).
 * Slot 0 of the route actor's four-entry f08 table St1b_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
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
    ((St1bRoute *)((u8 *)obj + 0xCC))->point = 1; /* PS1-layout */
    *(s16 *)((u8 *)obj + 0xEA) = 0x140; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout */);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)scale); /* PS1-layout */
    obj->f6E = 0x400;
    obj->f78 = (s32)PS1_A(St1b_route_and_facing_collision_bounds);
    obj->f10 = (s32)PS1_A(St1b_route_and_facing_reach_box);
    obj->f08 = 1;
    obj->f09 = 0;
    obj->fB4 = 0x808080;
    ((St1bRoute *)((u8 *)obj + 0xCC))->link_bits = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)obj + 0xF2) = 0; /* PS1-layout */
    Stg_route_actor_step(obj);
}

/* If f0C == 0: Stg_route_actor_check_links(rec); St1b_route_actor_mode_handlers[f09](rec).
 If the byte at +0xF0 == 0, the player halfword at +0x6E < (s16)player fB0 / 2 and D_80098A58 mask 0x08000000 is clear: Moji_start_stage_message(0, 0x15), byte +0xF0 = 1.
 With sub = the record at +0xCC: if sub.f25 != 0 and player f71 >= 0: sub.f25 = 0. If player f71 < 0, sub.f25 == 0 and the mask is clear: Moji_start_stage_message(0, St1b_route_actor_message_ids[sub.f26]), sub.f25 = 1, and if sub.f26 != 2: sub.f26++.
 If player f184 == rec: player f184 = 0; if the mask is clear: player fBD |= 0x40, Actor_end_check(player), Moji_start_stage_message(0, 0x13), f08 = 3, f09 = 0.
 * Slot 1 of the route actor's f08 table St1b_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(StgRec *obj) {
    StgSubCC *sub = (StgSubCC *)((u8 *)obj + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (obj->f0C == 0) {
        Stg_route_actor_check_links(obj);
        PS1_FN(StgFn, St1b_route_actor_mode_handlers[obj->f09])(obj);
        /* fB0 is read as u16 then cast to s16 (lhu + sll 16 in the original); the plain s16 field loads with lh */
        if (*((u8 *)obj + 0xF0) == 0 /* PS1-layout */ && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ < (s16)*(u16 *)&pl->life_max / 2 &&
            !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x15);
            *((u8 *)obj + 0xF0) = 1; /* PS1-layout */
        }
        if (sub->message_latched != 0) {
            /* NEEDED (formlint plain variants): reread pl->f71 x2 cached in a new local of the
             * field's own type: 11 differing lines, size 456 -> 444 B.
             */
            if (pl->f71 >= 0) {
                sub->message_latched = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->message_latched == 0 && !(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, St1b_route_actor_message_ids[sub->message_index]);
                sub->message_latched = 1;
                if (sub->message_index != 2) {
                    sub->message_index = sub->message_index + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(obj)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                Actor_end_check((u8 *)pl);
                Moji_start_stage_message(0, 0x13);
                obj->f08 = 3;
                obj->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1b_defer_record_10C_free_A054(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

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
            D_800C356D = 0;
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

/* f56 = Bearing_between_svec(rec+0x14, St1b_route_points + route->point * 8) & 0xFFF; f09 = 1; the words at +0xDC and +0xE0 = Math_distance_3s16_rec(St1b_route_points + i * 8 - 8, St1b_route_points + i * 8), with i = route->point (St1bRoute at +0xCC).
 * Slot 0 of the route actor's mode table St1b_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *obj) {
    St1bRoute *route = (St1bRoute *)((u8 *)obj + 0xCC); /* PS1-layout */
    s32 point_offset;
    s32 distance;

    obj->f56 = Bearing_between_svec((SVECTOR *)((u8 *)obj + 0x14) /* PS1-layout */, (SVECTOR *)(St1b_route_points + route->point * 8) /* PS1-layout */) & 0xFFF;
    obj->f09 = 1;
    point_offset = route->point * 8;
    distance = Math_distance_3s16_rec(St1b_route_points + point_offset - 8, St1b_route_points + point_offset);
    STG_SET_HALF_PAIR_WORD(obj->fDC, obj->fDE, distance);
    *(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ = distance;
}

/* If f44 != the halfword at +0xEA: f44 += f4C. Actor_move_by_heading(rec, f44, 0, 0); Stg_route_actor_hit_on_contact(rec). The word at +0xE0 = the word at +0xDC; the word at +0xDC = d = Math_distance_3s16_rec(rec+0x14, St1b_route_points + route->point * 8) (St1bRoute at +0xCC).
 If the old +0xE0 < d: i = ++route->point. If i == 0xD: f09 = 3, f4C = 0x200, Sound_queue_command_at(0x180, rec+0x14), return.
 Otherwise f09 = 2; a = Bearing_between_svec(rec+0x14, St1b_route_points + i * 8) & 0xFFF, stored in route->heading; h = |f56 - a| & 0xFFF, stored in route->f1A, and if h >= 0x800 it becomes 0x1000 - h; route->f1C = route->f1A / 2.
 * Slot 1 of the route actor's mode table St1b_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *obj) {
    St1bRoute *route = (St1bRoute *)((u8 *)obj + 0xCC); /* PS1-layout */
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
    pos_bytes = (u8 *)obj + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)obj + 0xDC) /* PS1-layout */;
    distance = Math_distance_3s16_rec(pos_bytes, St1b_route_points + route->point * 8 /* PS1-layout */);
    STG_SET_HALF_PAIR_WORD(obj->fDC, obj->fDE, distance);
    if (*(s32 *)((u8 *)obj + 0xE0) /* PS1-layout */ < distance) {
        next_point = route->point + 1;
        route->point = next_point;
        if (next_point == 0xD) {
            obj->f09 = 3;
            obj->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) pos_bytes);
            return;
        }
        obj->f09 = 2;
        heading = Bearing_between_svec((SVECTOR *) pos_bytes, (SVECTOR *) (St1b_route_points + route->point * 8 /* PS1-layout */)) & 0xFFF;
        route->heading = heading;
        turn = obj->f56 - heading;
        wrapped_turn = (turn < 0 ? -turn : turn) & 0xFFF;
        route->turn_angle = wrapped_turn;
        if (wrapped_turn >= 0x800) {
            route->turn_angle = 0x1000 - wrapped_turn;
        }
        route->half_turn_angle = (s16) (u16) route->turn_angle / 2;
    }
}

void Stg_route_point_event(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls Stg_route_point_event. Then f44 -= f4C or += f4C (by f1A vs f1C),
 * Actor_move_by_heading, Stg_route_actor_hit_on_contact and the new heading from Bearing_between_svec against route point St1b_route_points[point]. */
void Stg_route_turn_advance(StgRec *rec) {
    St1bRoute *route = (St1bRoute *)((u8 *)rec + 0xCC); /* PS1-layout */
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
    route->heading = Bearing_between_svec((SVECTOR *)((u8 *)rec + 0x14) /* PS1-layout */, (SVECTOR *)(St1b_route_points + route->point * 8)) & 0xFFF;
}
