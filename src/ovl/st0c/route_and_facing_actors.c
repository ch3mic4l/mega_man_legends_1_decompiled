#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "ovl/st0c_decls.h"
#include "stage_id.h"

/* The route block at 0xCC of the route actor's record (offsets from 0xCC; StgRec offsets in brackets), the same bytes as the file-local
 * St0cRoute of turning_and_leashed_actors.c. Only the bytes two functions read are named; the rest (the distance words at 0x10/0x14, the halfword at
 * 0x1E, the bytes at 0x21 and 0x23) are read by one function each and stay padding (their sites keep PS1-layout casts). */
typedef struct {
    u8 pad00[0x20];
    u8 point;      /* 0x20 [0xEC], the route point index and the event mode (lbu: Stg_route_point_event, Stg_route_curve_to_point; turning_and_leashed_actors.c Stg_route_aim_point, Stg_route_walk_to_point) */
    u8 pad21;
    u8 link_flags; /* 0x22 [0xEE], one bit per link word at 0xCC..0xD8 (lbu: Stg_route_point_event tests bits 1/2/4/8, Stg_route_actor_check_links clears them) */
    u8 pad23[0x5];
} St0cRouteBlk;
PS1_LAYOUT(St0cRouteBlk, 0x28);

/* The route actor's record as the three route handlers of this file see it: the StgRec head, then the route block at 0xCC. */
typedef struct {
    u8 head[0xCC];
    St0cRouteBlk route; /* 0xCC */
} St0cRouteView;
PS1_LAYOUT(St0cRouteView, 0xF4);

/* The behaviour step of a stage object that goes through scripted modes (no twin of it was found in another overlay; which object it is was not seen). The byte at +0xEC is the mode.
 * Mode 2 is a four-step sequence on the state byte f0A: state 0 waits for bit 27 of D_80098A58 to clear, plays sound 0x17 and stops the speed f44; state 1 waits for bit 0 of the
 * flag byte sub[0x22] (+0xEE) and the D_80098A58 bit to clear and calls Cd_enqueue_7_id (0x140006); state 2 plays sound 0x16; state 3 waits for the D_80098A58 bit, plays effect 0x17C and
 * calls the handler Stg_route_aim_point, back to state 0. Modes 5, 7 and 10 each wait for one bit (2, 4, 8) of sub[0x22] to clear (while it is set the speed is held at 0 and effect 0x17D
 * plays once, sub[0x23] marks it), then reset f09, play effect 0x17C if stopped and call Stg_route_aim_point (mode 10 also calls Cd_enqueue_7_id (0x140009)). Mode 12 is a three-state
 * sequence: state 0 plays effect 0x17D, then (D_80098A58 bit clear) sound 0x18 and stores the distance Math_distance_3s16_rec gives between two entries of the table St0c_route_segment_origins (index sub[0x20])
 * in the words at +0xDC and +0xE0; state 1 plays effect 0x17B with f09 = 4; state 2 counts the byte sub[0x21] down, then f09 = 1, f4C = 0xF, effect 0x17E. Mode 13 slows the speed f44 by f4C
 * while it is positive (moving the record, Actor_move_by_heading), then stops: f03 = 1, f08, f09 and f0A cleared and D_800C1B89/D_800C1B8A set to 0xC and 0. Any other mode resets f09 and calls
 * Stg_route_aim_point.
 * Slot 3 of the route actor's mode table St0c_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *obj) {
    St0cRouteBlk *sub = &((St0cRouteView *)obj)->route;
    u8 st; /* NEEDED: u8; u32 or s32 changes 35 lines, 1036 -> 1032 B (formlint) */

    switch (((St0cRouteView *)obj)->route.point) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                obj->vel_x = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub->link_flags & 1) && !(D_80098A58 & 0x08000000)) {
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
    case 5:
        if (!(sub->link_flags & 2)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub->link_flags & 4)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub->link_flags & 8)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
            Cd_enqueue_7_id(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                u32 point;
                obj->state = obj->state + 1;
                Moji_start_stage_message(0, 0x18);
                point = sub->point;
                dist = Math_distance_3s16_rec(St0c_route_segment_origins + point * 8, St0c_route_segment_origins + 0x10 + point * 8);
                *(s32 *)((u8 *)sub + 0x10) = dist; /* PS1-layout */
                *(s32 *)((u8 *)sub + 0x14) = dist; /* PS1-layout */
                obj->vel_x = 0;
            }
        } else if (obj->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 4;
                Sound_queue_command_at(0x17B, &obj->pos);
                obj->state = obj->state + 1;
            }
        } else {
            if (*(s8 *)((u8 *)sub + 0x21) != 0) { /* PS1-layout */
                *(s8 *)((u8 *)sub + 0x21) = *(s8 *)((u8 *)sub + 0x21) - 1; /* PS1-layout */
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

/* When f44 is not 0x140: f44 += the halfword f4C. When f56 is not 0x800: f56 -= 10, floored at 0x800.
 * Position_add_rotated_offset(&pos, the three words at 0x1C, f56 + 0x800, f44, 0, 0), Stg_route_actor_hit_on_contact(r), then the word at 0xDC = Math_distance_3s16_rec(&pos, St0c_route_segment_targets + the byte at 0xEC * 8).
 * When that result is below 0x25D: the words at 0xDC and 0xE0 = Math_distance_3s16_rec(&pos, St0c_route_segment_targets + the byte at 0xEC * 8 - 8), f09 = 3, the byte at 0xED = 0x3C, the halfword at 0xEA = 0x400, f44 = 0.
 * Slot 4 of the route actor's mode table St0c_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    St0cRouteBlk *sub;
    s32 v;

    sub = &((St0cRouteView *)r)->route;
    if (r->vel_x != 0x140) {
        r->vel_x = r->vel_x + r->accel_x;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    Position_add_rotated_offset((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact(r);
    v = Math_distance_3s16_rec((u8 *)&r->pos, St0c_route_segment_targets + sub->point * 8);
    *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St0c_route_segment_targets + sub->point * 8 - 8);
        *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)((u8 *)sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        ((u8 *)sub)[0x21] = 0x3C; /* PS1-layout */
        *(s16 *)((u8 *)sub + 0x1E) /* PS1-layout */ = 0x400;
        r->vel_x = 0;
    }
}

/* When Contact_probe_actor(rec) returns non-zero: Stage_idx_hit_mask_hp(rec), Stage_idx_damage_hit_mask(result, 0x8000), Sce_flag_set(0x30), Sce_flag_set(0x31C), Sound_queue_command_at(0x17F, &pos). */
void Stg_route_actor_hit_on_contact(StgRec *rec) {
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

/* For each of the four words at 0xCC, 0xD0, 0xD4 and 0xD8 (a pointer): when the byte at offset 2 of the target is not 0x33, clears mask 1, 2, 4 and 8 respectively in the byte at 0xEE.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *rec) {
    if (PS1_P(u8, rec->fCC)[2] != 0x33) {
        ((St0cRouteView *)rec)->route.link_flags &= 0xFE;
    }
    if (PS1_P(u8, rec->fD0)[2] != 0x33) {
        ((St0cRouteView *)rec)->route.link_flags &= 0xFD;
    }
    if (PS1_P(u8, rec->fD4)[2] != 0x33) {
        ((St0cRouteView *)rec)->route.link_flags &= 0xFB;
    }
    if (PS1_P(u8, *(u32 *)((u8 *)rec + 0xD8))[2] != 0x33) { /* PS1-layout */
        ((St0cRouteView *)rec)->route.link_flags &= 0xF7;
    }
}

/* Copies pos, fix and rot to pos2, fix2 and rot2, then calls the handler St0c_facing_actor_handlers[f08](fx). RotMatrixYXZ(the rotation at 0x54, the matrix at 0x8C), ScaleMatrix(that matrix, 0x200 on each axis),
 * the position at 0xAC = pos. When mask 1 of f00 is set: Hit_queue_test(fx, 1, -1, 0x20000008). When mask 2 is set: Shadow_queue_actor(fx, 0x104, 0x200, 1).
 * Kind 1 of the two-entry kind table St0c_route_and_facing_actor_subtypes (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *fx) {
    s32 scale[3];

    ((StgMove *)fx)->pos2 = ((StgMove *)fx)->pos;
    ((StgMove *)fx)->fix2 = ((StgMove *)fx)->fix;
    ((StgMove *)fx)->rot2 = ((StgMove *)fx)->rot;
    PS1_FN(StgFn, St0c_facing_actor_handlers[((StgRec *)fx)->f08])((StgRec *)fx);
    RotMatrixYXZ((SVECTOR *)((u8 *)fx + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)fx + 0x8C) /* PS1-layout */);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)fx + 0x8C), (VECTOR *)scale); /* PS1-layout */
    *(StgPos *)((u8 *)fx + 0xAC) = ((StgRec *)fx)->pos; /* PS1-layout */
    if (((StgRec *)fx)->f00 & 1) {
        Hit_queue_test((u8 *)fx, 1, -1, 0x20000008);
    }
    if (((StgRec *)fx)->f00 & 2) {
        Shadow_queue_actor((u8 *)fx, 0x104, 0x200, 1);
    }
}

/* The same function as st05's Stg_facing_actor_init (identical asm: tools/families.py).
 * Slot 0 of the facing actor's f08 table St0c_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request; Stg_facing_actor_run dispatches it). */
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
    rec->f78 = (s32)PS1_A(St0c_route_and_facing_collision_bounds);
    rec->f10 = (s32)PS1_A(St0c_route_and_facing_reach_box);
    if (rec->f0D != 0) {
        rec->f08 = 3;
    } else {
        rec->f08 = 1;
    }
    rec->state = 0;
    rec->fB4 = 0x808080;
}

/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, Player_post_request is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (Game_stage[0] == STAGE_CARDON_FOREST_FLUTTER) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if ((((((((u16)D_800B5206[0]) & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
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
        if (((((((u16)D_800B5206[0]) & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

/* By state. 0: state++, the words at 0x44 and 0x48 = 0, falls into 1. 1: when the player's f184 is this record's address, Player_post_request(&pos, 0, 0, f0C) and state++.
 * 2: when D_800987B0[0] is 0, state = 1.
 * Slot 3 of the facing actor's f08 table (the second entry of St0c_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
void Stg_facing_actor_select_request(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 cur = rec->state;
    /* matching form: the `& 0xFF` mask (without it: 10 differing lines, 188 -> 184 B) */
    s32 low = cur & 0xFF;

    switch (low) {
    case 0:
        rec->state = cur + 1;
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
void St0c_defer_record_10C_free_A570(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C. */
void Stg_dispatch_and_queue_contact(ObjHdr *h) {
    PS1_FN(StgFn, St0c_aimed_shot_handlers[((StgRec *)h)->f08])((StgRec *)h);
    Hit_queue_target((u8 *)(StgRec *)h);
}

extern u8 St0c_shot_collision_bounds[];

/* The shot record's 16.16 position words at 0x1C, 0x20 and 0x24 (StgRec f1C, f20, f24; StgMove fix) seen through their high halfwords, which
 * the two shot handlers copy into pos (lhu: Stg_shot_init, Stg_update_aimed_shot). A view of the record base; the low halves are not read here. */
typedef struct {
    u8 pad00[0x1E];
    u16 fix_x_hi;   /* 0x1E */
    u8 pad20[0x2];
    u16 fix_y_hi;   /* 0x22 */
    u8 pad24[0x2];
    u16 fix_z_hi;   /* 0x26 */
} St0cShotFixHi;
PS1_LAYOUT(St0cShotFixHi, 0x28);

/* The set-up of a shot (entry 0 of the table St0c_aimed_shot_handlers; the same function as st05's Stg_shot_init, identical asm: tools/families.py): points the record at its table St0c_shot_collision_bounds (+0x78), clears +0xC4 and +0xC8,
 * aims it with a pitch (the player's heading, or +0x66 for the shots with bit 6 of the byte +3) and a yaw (+0x64) each spread by a random amount (by the level D_800B56B8 unless
 * bit 6), turns the unit vector (0, 0, -0x1000) with the matrix at +0x8C and takes 15/2 (25/4 for the shots with bit 6, or while D_800B56B7 is below 3) of it as the velocity
 * (+0x44, +0x46, +0x48). The shots with bit 6 start 0x1C0 velocities ahead. The position halfwords come from the high halves of the fixed-point words, the words 0x1C..0x28 are
 * copied to 0x34..0x40, the colour word +0xB4 is set, the table is looked up, and the record is registered and its effect 0x120 started. */
void Stg_shot_init(StgRec *r) {
    SVECTOR rot;
    VECTOR vec;
    MATRIX *mtx;
    s32 x;
    s32 y;
    s32 z;

    r->fC4 = 0;
    *(s32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f78 = PS1_A(St0c_shot_collision_bounds);
    r->f00 |= 6;
    r->f06 |= 0x20;
    if (r->f03 & 0x40) {
        rot.vx = r->f66;
    } else {
        Nearobj_mask_clear(r->f0D);
        rot.vx = Camera_get_shot_pitch();
    }
    rot.vy = r->f64 & 0xFFF;
    rot.vz = 0;
    /* matching form: the f03 bit 6 test is made twice and every arm of the switch adds the spread to both angles itself, `case 2` sharing `default` */
    if (r->f03 & 0x40) {
        rot.vx += ((rand() & 7) - 4) * 2;
        rot.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (*(s8 *)((u8 *)(PL_WORK *)Player_work + 0x508)) /* PS1-layout */ {
        case 0:
            rot.vx += ((rand() & 3) - 2) * 2;
            rot.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rot.vx += ((rand() & 7) - 4) * 2;
            rot.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rot.vx += ((rand() & 0xF) - 8) * 2;
            rot.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    mtx = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout */
    RotMatrixYXZ(&rot, mtx);
    /* matching form: the scale vector is stored y, z, x */
    vec.vy = 0x1000;
    vec.vz = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mtx, &vec);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mtx, &rot, &vec);
    if (!(r->f03 & 0x40) && *(s8 *)((u8 *)(PL_WORK *)Player_work + 0x507) >= 3 /* PS1-layout */) {
        r->vel_x = (u32)(vec.vx * 0xF) >> 1; /* each vec word read in both arms: a local changes 14 lines, 1032 -> 1012 B (formlint) */
        r->vel_y = (u32)(vec.vy * 0xF) >> 1; /* a local: 24 lines, 1004 B */
        r->vel_z = (u32)(vec.vz * 0xF) >> 1; /* a local: 24 lines, 1008 B */
    } else {
        r->vel_x = (u32)(vec.vx * 0x19) >> 2;
        r->vel_y = (u32)(vec.vy * 0x19) >> 2;
        r->vel_z = (u32)(vec.vz * 0x19) >> 2;
    }
    r->accel_x = 0;
    r->accel_y = 0;
    r->f50 = 0;
    r->f7C = 0;
    if (r->f03 & 0x40) {
        r->f1C += r->vel_x * 0x1C0;
        r->f20 += r->vel_y * 0x1C0;
        r->f24 += r->vel_z * 0x1C0;
    }
    x = ((St0cShotFixHi *)r)->fix_x_hi;
    y = ((St0cShotFixHi *)r)->fix_y_hi;
    z = ((St0cShotFixHi *)r)->fix_z_hi;
    r->pos.x = x;
    *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
    r->pos.y = y;
    r->fAE = y;
    r->pos.z = z;
    r->fB0 = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix; /* the four words 0x1C..0x28 saved at 0x34..0x40 */
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->fB4 = 0x02808080;
    r->f02 = 0x82;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f02 = 0x2E;
    r->f0B = Weapon_get_slot_range(Player_work, 2);
    r->f08++;
    Stg_shot_fx_spawn(r, 0);
    Stg_near_obj_register(r);
    Sound_queue_command_at(0x120, &r->pos);
}

/* Per-frame step of an aimed shot (shl_02's Shl_update_aimed_shot is the same code).
 * When Contact_probe_and_damage(r, 0) is non-zero or f7C is non-zero: Pool_defer_class60_free(r) if mask 0x40 of f03 is set, else Pool_defer_child_effect_free(r); then Stg_shot_fx_spawn(r, 1) and return.
 * Otherwise f34 = f1C, the words at 0x38 and 0x3C = f20 and f24, f40 = f28, the position at 0x2C = pos. When f0B was non-zero (it is decremented either way): f1C += f44 << 8, f20 += f46 << 8, f24 += f48 << 8,
 * pos.x, pos.y and pos.z = the halfwords at 0x1E, 0x22 and 0x26 (the high halves of those words), copied to the halfwords at 0xAC, 0xAE and 0xB0, then Stg_near_obj_register(r).
 * When f0B was 0: Pool_defer_class60_free(r) if mask 0x40 of f03 is set, else Pool_defer_child_effect_free(r), and return without registering. */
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
    ((StgMove *)r)->fix2.y = r->f20;
    ((StgMove *)r)->fix2.z = r->f24;
    r->f40 = r->f28;
    ((StgMove *)r)->pos2 = r->pos;
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        x = ((St0cShotFixHi *)r)->fix_x_hi;
        y = ((St0cShotFixHi *)r)->fix_y_hi;
        z = ((St0cShotFixHi *)r)->fix_z_hi;
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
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

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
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

/* Calls the handler St0c_colour_pulse_source_handlers[f03](rec) when f0D is 0, else St0c_colour_pulse_fx_handlers[f08](rec). */
void StgFx_dispatch_source_or_child(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u32 handler;

    if (rec->f0D == 0) {
        handler = St0c_colour_pulse_source_handlers[rec->f03];
    } else {
        handler = St0c_colour_pulse_fx_handlers[rec->f08];
    }
    PS1_FN(StgFn, handler)(rec);
}

/* When the low four bits of f0B are 0: n = Pool_take_small_effect() (no NULL check), n->kind = 3, f2 and f0C = a->f0C, f3 = a->f3, f0D = 1, f0E, f1C, f1E and f20 copied from a,
 * f14 = 0x3D48000E if (s8)f0E is 7 else 0x3D48002E, f18 = 0x2E000000, f22 = 0xA0, f23 = 0x60, f24 = 0x10, f0B = 0x4E if f3 is 0 else 0xF0.
 * Then, whether or not that ran: when a->f0B is 0x10 or more, Pool_release_small_effect(a); and always a->f0B++. */
void Stg_colour_pulse_emit_step(StgRec *rec) {
    StgFx *a = (StgFx *)rec;
    StgFx *n;

    if (!(a->f0B & 0xF)) {
        n = (StgFx *)Pool_take_small_effect();
        n->flag = 3;
        /* matching form: `a->f0C` read twice (cached in a local: 7 differing lines, 292 -> 284 B) */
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

/* By f3. 0: when f0B is below 0x3F and below 0x21, f18 -= St0c_colour_pulse_fade_steps[(s8)f0E] * 4; when f0B is 0x3F or more, f18 += St0c_colour_pulse_fade_steps[(s8)f0E] * 8.
 * 1: when f0B is 0xE1 or more, f18 += St0c_colour_pulse_fade_steps[(s8)f0E] * 8. Then, for every f3, f0B--, and f08++ when f0B reaches 0. */
void Stg_colour_pulse_step(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;

    switch (fx->f3) {
    case 0:
        if (fx->f0B < 0x3F) {
            if (fx->f0B < 0x21) {
                /* matching form: `fx->f0E` read 3 times (cached in a local: 13 differing lines, 212 -> 200 B) */
                fx->f18 -= St0c_colour_pulse_fade_steps[(s8)fx->f0E] * 4;
            }
        } else {
            fx->f18 += St0c_colour_pulse_fade_steps[(s8)fx->f0E] * 8;
        }
        break;
    case 1:
        if (fx->f0B >= 0xE1) {
            fx->f18 += St0c_colour_pulse_fade_steps[(s8)fx->f0E] * 8;
        }
        break;
    }
    fx->f0B--;
    if (fx->f0B == 0) {
        fx->f08++;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0c_defer_record_48_free_B008(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St0c_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0c_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0c_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st0c/nonmatchings/route_and_facing_actors", St0c_sprite_fx_case3_f24_bytes);

INCLUDE_RODATA("asm/us/ovl/st0c/nonmatchings/route_and_facing_actors", St0c_sprite_fx_case3_f0C_bytes);

/* The set-up step of a short effect (the same function as st10 Stg_sprite_fx_init; the effect is not identified): the record is an
 * StgFx slot, its sub-type byte f3 picks the set-up. It always sets bit 1 of the kind byte, then fills the shape word f14, the colour word f18 (a 0x2E command with its
 * rgb), the two size bytes f22/f23, the lifetime/height f24, the colour step f26 and the state f08 (and f09 and the byte pair f0A/f0B): sub-type 0 and 1 make the plain
 * shapes (1 picks one of three colours by f0C: red, green, yellow), 2 the third shape, 3 the larger one: it reads a lifetime and a new f0C from the two byte triples
 * St0c_sprite_fx_case3_f24_bytes/St0c_sprite_fx_case3_f0C_bytes indexed by f0C and sets bit 5 of the kind byte, 4 the last, also with bit 5. Any other sub-type only sets the kind bit.
 * Slot 0 of the sprite effect's state table (by f08) St0c_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *rec) {
    StgFx *fx = (StgFx *)rec; /* the table calls this handler with the record; this view is the effect layout it fills */
    Tri3 lifetimes; /* lifetime for each f0C 0..2 */
    Tri3 next_f0C; /* f0C the set-up leaves for each f0C 0..2 */

    fx->flag |= 2;
    switch (fx->f3) { /* NEEDED: case 2 rereads fx->f3; cached in a local it is 14 differing lines (formlint) */
    case 0:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f24 = 0x30;
        fx->f08 = 1;
        fx->f18 = 0x2E808080;
        fx->f0B = 3;
        return;
    case 1:
        fx->f24 = 1;
        fx->f08 = 2;
        fx->f09 = 1;
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        switch ((s8)fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            return;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            return;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            return;
        }
        break;
    case 2:
        fx->f14 = 0x3D48000E;
        fx->f09 = fx->f3;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f26 = 0x10;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f24 = 0x28;
        return;
    case 3:
        fx->f14 = 0x3D48002E;
        fx->f22 = 0xE0;
        fx->f23 = 0x60;
        fx->f08 = 4;
        fx->f09 = 0xC;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f18 = 0x2E808080;
        fx->f26 = 0;
        lifetimes = St0c_sprite_fx_case3_f24_bytes;
        next_f0C = St0c_sprite_fx_case3_f0C_bytes;
        fx->f24 = (char)lifetimes.b[(s8)fx->f0C]; /* NEEDED: the (char) cast, without it 11 differing lines, 656 -> 664 B (formlint) */
        fx->f0C = next_f0C.b[(s8)fx->f0C];
        fx->flag |= 0x20;
        return;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f09 = 0;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->flag |= 0x20;
        return;
    }
}

/* Decrements the byte f0B; at 0 calls Pool_release_small_effect(rec) and returns; otherwise adds 0xFFDFDFE0
 * to the word at +0x18 and 8 to the halfword at +0x24.
 * Slot 1 of the sprite effect's state table (by f08) St0c_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)rec)->f24_lo += 8; /* PS1-layout: an lhu read; StgFx f24 is s16 */
}

/* When f09 is 0: f09 = 1 and, by the signed byte f0C, f18 and f26 are set (0: 0x2E000080 and 8; 1: 0x2E008000 and 0x800; 2: 0x2E008080 and 0x808).
 * Any f09 of 2 or more returns (f09 is a byte, never negative). When f09 is 0 (just set up) or 1: when f24 is 0x20 or more, f09 = 2 and f24 = 0; otherwise f24 += 6 and f18 += f26.
 * Slot 2 of the sprite effect's state table (by f08) St0c_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by twelve bytes) */
    s32 mode;

    mode = fx->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        fx->f09 = 1;
        switch (*(s8 *)&fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            break;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            break;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            break;
        }
    }
    temp = fx->f24;
    if (temp >= 0x20) {
        fx->f09 = 2;
        fx->f24 = 0;
        return;
    }
    fx->f24 = temp + 6;
    fx->f18 += fx->f26;
}

/* When f24 is 0 or negative, Pool_release_small_effect(h). Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St0c_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0, Pool_release_small_effect(rec). Otherwise the word at 0x18 += 0xFFF5F5F6, the halfword at 0x24 += f0C, f09--.
 * Slot 4 of the sprite effect's state table (by f08) St0c_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *rec) {
    if (rec->f09 == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)rec)->f24_lo += rec->f0C; /* PS1-layout: an lhu read; StgFx f24 is s16 */
    rec->f09--;
}

/* Slot 0 of the turn z offset xplus table St0c_turn_z_offset_xplus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xplus_0(StgRec *rec) {}

/* f38.x += 2 and f38.y -= 1; when f38.y is then -100, f09++. */
void Stg_turn_z_offset_slide_xplus_up(StgRec *rec) {
    u16 x = rec->f38.x + 2;
    /* matching form: s16 `y` (as s32: 6 differing lines, 68 -> 56 B) */
    s16 y = rec->f38.y - 1;

    rec->f38.y = y;
    rec->f38.x = x;
    if (y == -100) {
        rec->f09++;
    }
}

/* Slot 2 of the turn z offset xplus table St0c_turn_z_offset_xplus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xplus_2(StgRec *rec) {}

/* f38.x -= 2 and f38.y += 1; when f38.y is then 0, f09 = 0. */
void Stg_turn_z_offset_return_xminus_down(StgRec *rec) {
    u16 x = rec->f38.x;
    /* matching form: s16 `y` (as s32: 2 differing lines, same size) */
    s16 y;

    rec->f38.x = x - 2;
    y = rec->f38.y + 1;
    rec->f38.y = y;
    if (y == 0) {
        rec->f09 = 0;
    }
}

/* Runs the state handler of a stage record: calls the function that the table St0c_turn_z_offset_xplus_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_dispatch_turn_z_offset_xplus_phase(StgRec *obj) {
    PS1_FN(StgFn, St0c_turn_z_offset_xplus_phases[obj->f09])(obj);
}

/* Slot 0 of the turn z offset xminus table St0c_turn_z_offset_xminus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xminus_0(StgRec *rec) {}

/* f09 phase 1 of the turn object's variant 1 (St0c_turn_z_offset_xminus_phases[1]), the mirror of Stg_turn_z_offset_slide_xplus_up: each
 * tick slides the offset f38 left and down (x -= 2, y += 1; negative Y is up); when y reaches 100 f09++ moves on
 * to the empty hold phase 2. Stg_turn_z_offset_return_xplus_up (phase 3) slides it back. */
void Stg_turn_z_offset_slide_xminus_down(StgRec *r) {
    /* the asm's widths (formlint NEEDED): ny as s32 is 6 differing lines, size 68 -> 56 B; nx as u32 or s32
     * 10 differing lines */
    u16 nx = r->f38.x - 2;
    s16 ny = r->f38.y + 1;

    r->f38.y = ny;
    r->f38.x = nx;
    if (ny == 0x64) {
        r->f09++;
    }
}

/* Slot 2 of the turn z offset xminus table St0c_turn_z_offset_xminus_phases returns without updating the record. */
void Stg_idle_turn_z_offset_xminus_2(StgRec *rec) {}

/* f38.x += 2 and f38.y -= 1; when f38.x is then 0, f09 = 0. */
void Stg_turn_z_offset_return_xplus_up(StgRec *rec) {
    rec->f38.x += 2;
    rec->f38.y -= 1;
    if (rec->f38.x == 0) {
        rec->f09 = 0;
    }
}

/* Runs the state handler of a stage record: calls the function that the table St0c_turn_z_offset_xminus_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_dispatch_turn_z_offset_xminus_phase(StgRec *obj) {
    PS1_FN(StgFn, St0c_turn_z_offset_xminus_phases[obj->f09])(obj);
}

/* Stg_turn_z_unless_mode_0 calls this empty hook when the mode byte is zero. */
void Stg_idle_turn_z_mode_0(void) {}

/* The halfword at 0x0C += 0x11 (over the byte fields f0C/f0D: the computed-pair store of the pair read, user 2026-11-24): the Z angle
 * the kind runner Stg_turn_z_variant_update passes to RotMatrixZ. The same code as st0b Stg_turn_z_step (m7-stgapply57 r1, the m7-stgpair8 r1 proposal). */
void Stg_turn_z_step(StgRec *rec) {
    STG_SET_BYTE_PAIR_HALF(rec->f0C, rec->f0D, STG_GET_BYTE_PAIR_HALF(rec->f0C, rec->f0D) + 0x11);
}

/* Calls Stg_idle_turn_z_mode_0() when f09 is 0, else Stg_turn_z_step(r). */
void Stg_turn_z_unless_mode_0(StgRec *r) {
    if (r->f09 == 0) {
        Stg_idle_turn_z_mode_0();
    } else {
        Stg_turn_z_step(r);
    }
}

/* When f08 is 0: mask 4 of f00 set, Table_lookup_entry_stage(hdr, &f03), the halfword at 0x10 = 0, f40 = 0x808080, f08++. Then, in every case, it calls the handler St0c_turn_z_variant_handlers[f03](hdr),
 * stores the words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 at 0x18 to 0x34, scales that matrix (ScaleMatrix with 0x1000 on each axis), builds a local matrix with 0x1000 on the diagonal and 0 elsewhere,
 * RotMatrixZ(the halfword at 0x0C, &m) on it, and MulMatrix(the matrix at 0x18, &m). */
/* FAKEMATCH(frame-pad): the two unused frame locals give the original's 152 B frame (sp+28..39 and sp+72..135 unused); its frame sibling is in another overlay (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_turn_z_variant_update(ObjHdr *hdr) {
    u8 *mat;
    VECTOR sv;
    /* unused frame slot shared with the sibling functions st0b:Stg_turn_z_variant_update (in other stage overlays): the same 152 B frame, registers saved at sp+16/20/24/40/48/56/136/140/144/148, unused local area sp+28..39, sp+72..135 */
    s32 gap[2]; /* unused frame space (the frame has room the locals do not use) */
    s32 rm[8]; /* the rotation matrix as 8 words */
    /* unused frame slot shared with the sibling functions st0b:Stg_turn_z_variant_update (in other stage overlays): the same 152 B frame, registers saved at sp+16/20/24/40/48/56/136/140/144/148, unused local area sp+28..39, sp+72..135 */
    s32 pad[16]; /* unused frame space */

    if (((StgRec *)hdr)->f08 == 0) {
        ((StgRec *)hdr)->f00 |= 4;
        Table_lookup_entry_stage((u8 *)hdr, &((StgRec *)hdr)->f03);
        *(u16 *)&((StgRec *)hdr)->f10 = 0;
        ((StgRec *)hdr)->f40 = 0x808080;
        ((StgRec *)hdr)->f08++;
    }
    PS1_FN(StgFn, St0c_turn_z_variant_handlers[((StgRec *)hdr)->f03])((StgRec *)hdr);
    mat = (u8 *)hdr + 0x18; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
    *(u32 *)(mat + 0x00) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x04) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x08) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x0C) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x10) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x14) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x18) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x1C) = 0; /* PS1-layout */
    /* Matching form: the scale vector is stored z, y, x (x, y, z order swaps two stack-store offsets). */
    sv.vz = 0x1000;
    sv.vy = 0x1000;
    sv.vx = 0x1000;
    ScaleMatrix((MATRIX *)mat, &sv);
    /* Matching form: initialize the matrix with word stores; typed MATRIX halfword initialization changes 44 listing lines. */
    rm[0] = 0x1000;
    rm[2] = 0x1000;
    rm[4] = 0x1000;
    rm[1] = 0;
    rm[3] = 0;
    rm[5] = 0;
    rm[6] = 0;
    rm[7] = 0;
    RotMatrixZ(*(s16 *)((u8 *)hdr + 0xC) /* PS1-layout */, (MATRIX *)rm);
    MulMatrix((MATRIX *)mat, (MATRIX *)rm);
}

/* Calls the handler St0c_hold_marker_handlers[f08](rec), then the word at 0x48 = 0. */
void Stg_run_state_clear_f48(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    PS1_FN(StgFn, St0c_hold_marker_handlers[rec->f08])(rec);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
}

/* A row of the table at St0c_hold_marker_stage_rows (8 bytes, ended by a negative stage byte; PS1-layout). */
typedef struct {
    s8 stage;   /* 0x00 */
    u8 tpage_mode;      /* 0x01 */
    u8 tpage_abr;      /* 0x02 */
    u8 tpage_base;      /* 0x03 */
    s16 clut_x;     /* 0x04 */
    s16 clut_y;     /* 0x06 */
} StgFxRow;
PS1_LAYOUT(StgFxRow, 8);
extern StgFxRow St0c_hold_marker_stage_rows[];
extern u8 St0c_hold_marker_size_rows[][4];
extern u8 St0c_hold_marker_reach_box[];

/* Mask 2 of f00 is set. When f03 is 0: mask 6 set, Table_lookup_entry_stage(rec, &f03), the identity words (0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0) at 0x18 to 0x34, ScaleMatrix(0x300 on each axis),
 * RotMatrixX(0x400, the matrix at 0x18), f40 = 0x808080. Otherwise it searches St0c_hold_marker_stage_rows for the entry whose stage equals *Game_stage (a negative stage reached first: Pool_defer_classE0_free(rec) and return),
 * sets mask 0x28 of f00, the bytes at 0x22 and 0x23 and the halfwords at 0x24 and 0x26 from St0c_hold_marker_size_rows[f03][0..3], the word at 0x18 = 0x808080, the halfwords at 0x1C, 0x1E and 0x20 = f38.x, y and z.
 * The word at 0x14: for f03 other than 3, ((f6 << 6 | f4 / 16) << 16) | (f1 << 7 | f2 << 5 | f3) of the found entry; for f03 3, (f1 << 7 | f2 << 5 | f3) | 0x3EC00000, and the halfword at 0x1E -= the halfword at 0x24.
 * Then f10 = St0c_hold_marker_reach_box, the words at 0x48 and 0x4C = 0, f08++. */
void Stg_hold_marker_init(StgRec *rec) {
    VECTOR sc;
    u32 flags;
    u8 idx; /* narrow index: widening it changes 46 listing lines and shrinks the function from 688 to 660 bytes; asm: `andi v0,a3,0xff` narrows the counter (a3) that an addiu steps */

    flags = rec->f00;
    rec->f00 = flags | 2;
    if (rec->f03 == 0) {
        rec->f00 = flags | 6;
        Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
        STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
        *(u32 *)((u8 *)rec + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)rec + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
        sc.vz = 0x300;
        sc.vy = 0x300;
        sc.vx = 0x300;
        ScaleMatrix((MATRIX *)((u8 *)rec + 0x18), &sc); /* PS1-layout */
        RotMatrixX(0x400, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
        rec->f40 = 0x808080;
    } else {
        idx = 0;
        while (St0c_hold_marker_stage_rows[idx].stage != Game_stage[0]) {
            if (St0c_hold_marker_stage_rows[idx].stage < 0) {
                Pool_defer_classE0_free((u8 *)rec);
                return;
            }
            idx++;
        }
        rec->f00 |= 0x28;
        ((StgFx *)rec)->f22 = St0c_hold_marker_size_rows[rec->f03][0];
        ((StgFx *)rec)->f23 = St0c_hold_marker_size_rows[rec->f03][1];
        ((StgFx *)rec)->f24 = St0c_hold_marker_size_rows[rec->f03][2];
        ((StgFx *)rec)->f26 = St0c_hold_marker_size_rows[rec->f03][3];
        STG_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x8080, 0x80);
        ((StgFx *)rec)->f1C = rec->f38.x;
        ((StgFx *)rec)->f1E = rec->f38.y;
        ((StgFx *)rec)->f20 = rec->f38.z;
        if (rec->f03 != 3) {
            ((StgFx *)rec)->f14 =
                ((((u32)(s32)St0c_hold_marker_stage_rows[idx].clut_y << 6) | (u32)(St0c_hold_marker_stage_rows[idx].clut_x / 16)) << 0x10) |
                (((u32)St0c_hold_marker_stage_rows[idx].tpage_mode << 7) | ((u32)St0c_hold_marker_stage_rows[idx].tpage_abr << 5) | St0c_hold_marker_stage_rows[idx].tpage_base);
        } else {
            ((StgFx *)rec)->f14 =
                ((u32)St0c_hold_marker_stage_rows[idx].tpage_mode << 7) | ((u32)St0c_hold_marker_stage_rows[idx].tpage_abr << 5) | St0c_hold_marker_stage_rows[idx].tpage_base | 0x3EC00000;
            *(u16 *)((u8 *)rec + 0x1E) = *(u16 *)((u8 *)rec + 0x1E) - *(u16 *)((u8 *)rec + 0x24); /* PS1-layout */
        }
    }
    rec->f10 = (s32)PS1_A(St0c_hold_marker_reach_box);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->accel_x, rec->accel_y, 0, 0);
    rec->f08++;
}

/* Step 1 of the hold marker's f08 table (St0c_hold_marker_handlers[1], after Stg_hold_marker_init): f08++ once the player's current selection
 * (D_800B5334) is this record. Every frame its point is f38 when f3 is 0, else the halfwords +0x1C/+0x1E/+0x20, and for f3
 * nonzero and not 3 it first steps the sprite (Stg_hold_marker_cycle_sprite_u); then it queues the marker at that point as a near
 * object (Nearobj_append_single). Same family as the
 * st10 and st11 copies (relocation-masked match). */
void Stg_hold_marker_wait_interact(StgRec *h) {
    StgFx *fx = (StgFx *)h;
    StgPos sp;

    if (D_800B5334 == PS1_A(fx)) {
        fx->f08++;
    }
    /* NEEDED (formlint): reread fx->f3 x2 cached in a new local of the field's own type: 4 differing lines, size 236 -> 232 B. */
    if (fx->f3 == 0) {
        sp = fx->pos;
    } else {
        sp.x = fx->f1C;
        sp.y = fx->f1E;
        sp.z = fx->f20;
        sp.w = 0;
        if (fx->f3 != 3) {
            Stg_hold_marker_cycle_sprite_u(fx);
        }
    }
    Nearobj_append_single((u8 *)&sp, 0x28, 0, 0x8000, fx->pool_id, (u8 *)(StgRec *)fx + 0x48 /* PS1-layout */, 0x04000000, 0, 0x80);
}
