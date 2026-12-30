#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
#include "stage_id.h"
void Cd_enqueue_7_id(u32);
void Stg_route_aim_point(StgRec *);
extern u8 St06_route_segment_origins[];

/* Route-event state block at +0xCC (0x24 bytes; offsets from +0xCC in comments).
 * Only fields with two distinct reading functions in this file are typed ([M33]):
 *   point (+0x20 / StgRec +0xEC, u8): lbu in Stg_route_point_event and Stg_route_curve_to_point;
 *   link_mask (+0x22 / StgRec +0xEE, u8): lbu in Stg_route_point_event and Stg_route_actor_check_links.
 * Remaining lanes (+0x10/+0x14/+0x1E write-only here; +0x21/+0x23 read only in Stg_route_point_event) stay padding and raw. */
typedef struct {
    u8 pad00[0x20];
    u8 point;       /* 0x20 (StgRec +0xEC) */
    u8 pad21;
    u8 link_mask;   /* 0x22 (StgRec +0xEE) */
    u8 pad23;
} St06RouteEventCC;
PS1_LAYOUT(St06RouteEventCC, 0x24);

typedef struct {
    u8 pad0[0xCC];
    St06RouteEventCC route; /* 0xCC..0xEF */
} St06RouteEventRec;
PS1_LAYOUT(St06RouteEventRec, 0xF0);

/* Switch on the byte at record +0xEC (fEC; sub = record +0xCC, so sub+0x20 is fEC, sub+0x22 and +0x23 are bytes at +0xEE and +0xEF); the state byte is the step counter. Case 2: step 0 waits for D_80098A58 to have no 0x08000000, then Moji_start_stage_message(0, 0x17), f44 = 0; step 1 waits for +0xEE mask 1 clear and the same flag clear, then Cd_enqueue_7_id(0x140006); step 2 Moji_start_stage_message(0, 0x16); step 3 waits for the flag clear, then f09 = 0, Sound_queue_command_at(0x17C, pos), f44 = 0, Stg_route_aim_point(r), state = 0. Cases 5, 7 and 10: when the +0xEE mask (2, 4 or 8) is clear the state advances, otherwise Sound_queue_command_at(0x17D, pos) once (guarded by the byte at +0xEF) and f44 = 0; when the state is nonzero afterwards: f09 = 0, Sound_queue_command_at(0x17C, pos) when f44 is 0, +0xEF = 0, Stg_route_aim_point(r), state = 0 (case 10 then calls Cd_enqueue_7_id(0x140009)). Case 12: step 0 plays 0x17D once, then waits for the flag clear, Moji_start_stage_message(0, 0x18) and sets the words at +0xDC and +0xE0 from Math_distance_3s16_rec on two rows of St06_route_segment_origins; step 1 f09 = 4, Sound_queue_command_at(0x17B, pos); later steps count the byte at +0xED down, then f09 = 1, f4C = 0xF, Sound_queue_command_at(0x17E, pos), state = 0. Case 13: while f44 > 0, Actor_move_by_heading(r, f44, 0, 0) and f44 -= f4C; then f03 = 1, f44/f08/f09/state = 0, D_800C1B89 = 0xC, D_800C1B8A = 0. Default: f09 = 0, Stg_route_aim_point(r).
 * Slot 3 of the route actor's mode table St06_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *r) {
    St06RouteEventCC *route;
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */

    route = &((St06RouteEventRec *)r)->route;
    switch (((St06RouteEventRec *)r)->route.point) {
    case 2:
        st = r->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                r->vel_x = 0;
                r->state = r->state + 1;
            }
        } else if (st == 1) {
            if (!(route->link_mask & 1) && !(D_80098A58 & 0x08000000)) {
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
        /* cases 5 and 7 share their body (the original jumps from case 5 into it); the gotos keep that layout, an inline copy per case does not match */
        if (!(route->link_mask & 2)) {
            goto advance_state;
        }
        goto latch_wait;
    case 7:
        if (route->link_mask & 4) {
            goto latch_wait;
        }
advance_state:
        r->state = r->state + 1;
        goto settle;
latch_wait:
        if (((u8 *)route)[0x23] == 0) /* PS1-layout */ {
            Sound_queue_command_at(0x17D, &r->pos);
            ((u8 *)route)[0x23] = 1; /* PS1-layout */
        }
        r->vel_x = 0;
settle:
        if (r->state != 0) {
            r->f09 = 0;
            if (r->vel_x == 0) {
                Sound_queue_command_at(0x17C, &r->pos);
            }
            ((u8 *)route)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(r);
            r->state = 0;
        }
        break;
    case 10:
        /* the body of case 7 again, but ending in a call: kept as its own copy (the tail differs) */
        if (!(route->link_mask & 8)) {
            r->state = r->state + 1;
        } else {
            if (((u8 *)route)[0x23] == 0) /* PS1-layout */ {
                Sound_queue_command_at(0x17D, &r->pos);
                ((u8 *)route)[0x23] = 1; /* PS1-layout */
            }
            r->vel_x = 0;
        }
        if (r->state != 0) {
            r->f09 = 0;
            if (r->vel_x == 0) {
                Sound_queue_command_at(0x17C, &r->pos);
            }
            ((u8 *)route)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(r);
            r->state = 0; /* stored before the call: it fills the call's delay slot, the argument setup stays ahead of it */
            Cd_enqueue_7_id(0x140009);
        }
        break;
    case 12:
        if (r->state == 0) {
            if (((u8 *)route)[0x23] == 0) /* PS1-layout */ {
                Sound_queue_command_at(0x17D, &r->pos);
                ((u8 *)route)[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                r->state = r->state + 1;
                Moji_start_stage_message(0, 0x18);
                {
                    s32 v = Math_distance_3s16_rec(St06_route_segment_origins + route->point * 8, St06_route_segment_origins + route->point * 8 + 0x10);
                    *(s32 *)((u8 *)route + 0x10) /* PS1-layout */ = v;
                    *(s32 *)((u8 *)route + 0x14) /* PS1-layout */ = v;
                }
                r->vel_x = 0;
            }
        } else if (r->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                r->f09 = 4;
                Sound_queue_command_at(0x17B, &r->pos);
                r->state = r->state + 1;
            }
        } else {
            if (*(s8 *)((u8 *)route + 0x21) /* PS1-layout */ != 0) {
                *(s8 *)((u8 *)route + 0x21) /* PS1-layout */ = *(s8 *)((u8 *)route + 0x21) /* PS1-layout */ - 1;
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
            r->vel_x = (u16)r->vel_x - (u16)r->accel_x;
        } else {
            r->f03 = 1;
            r->vel_x = 0;
            r->f08 = 0;
            r->f09 = 0;
            r->state = 0;
            *D_800C1B89 = 0xC;
            *D_800C1B8A = 0;
        }
        break;
    default:
        r->f09 = 0;
        Stg_route_aim_point(r);
        break;
    }
}

/* f44 rises by f4C until it reaches 0x140; f56 falls by 10 toward 0x800 (clamped there); Position_add_rotated_offset(pos, the three words at +0x1C, f56 + 0x800, f44, 0, 0), Stg_route_actor_hit_on_contact(r). Then the word at +0xDC = Math_distance_3s16_rec(pos, St06_route_segment_targets + fEC * 8); when it is below 0x25D, the words at +0xDC and +0xE0 = Math_distance_3s16_rec on the previous row (-8), f09 = 3, +0xED = 0x3C, the halfword at +0xEA = 0x400, f44 = 0.
 * Slot 4 of the route actor's mode table St06_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    u8 *sub;
    s32 v;

    sub = (u8 *)r + 0xCC /* PS1-layout */;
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
    v = Math_distance_3s16_rec((u8 *)&r->pos, St06_route_segment_targets + ((St06RouteEventCC *)sub)->point * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St06_route_segment_targets + ((St06RouteEventCC *)sub)->point * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C; /* PS1-layout: record +0xED: a byte inside fEC */
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->vel_x = 0;
    }
}

/* When Contact_probe_actor(mv) returns nonzero (v): Stage_idx_hit_mask_hp(mv), Stage_idx_damage_hit_mask(v, 0x8000), Sce_flag_set(0x30), Sce_flag_set(0x31C), Sound_queue_command_at(0x17F, pos). */
void Stg_route_actor_hit_on_contact(StgMove *mv) {
    s32 hit_val;

    s32 Sound_queue_command_at(s32 id, StgPos *pos);

    hit_val = Contact_probe_actor((u8 *)mv);
    if (hit_val != 0) {
        Stage_idx_hit_mask_hp(PS1_A(mv)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(hit_val, 0x8000);
        Sce_flag_set(0x30U);
        Sce_flag_set(0x31CU);
        Sound_queue_command_at(0x17F, &mv->pos);
    }
}

/* For each of the four object pointers at +0xCC, +0xD0, +0xD4 and +0xD8: when the object's kind is not 0x33, clears the matching mask (1, 2, 4, 8) in the byte at +0xEE.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *rec) {
    if (PS1_P(ObjHdr, (u32)rec->fCC)->kind != 0x33) {
        ((St06RouteEventRec *)rec)->route.link_mask &= 0xFE;
    }
    if (PS1_P(ObjHdr, (u32)rec->fD0)->kind != 0x33) {
        ((St06RouteEventRec *)rec)->route.link_mask &= 0xFD;
    }
    if (PS1_P(ObjHdr, (u32)rec->fD4)->kind != 0x33) {
        ((St06RouteEventRec *)rec)->route.link_mask &= 0xFB;
    }
    if (PS1_P(ObjHdr, *(u32 *)((u8 *)rec + 0xD8))->kind != 0x33) { /* PS1-layout: the word at 0xD8 (fD8) as u32 */
        ((St06RouteEventRec *)rec)->route.link_mask &= 0xF7;
    }
}

extern u32 St06_facing_actor_handlers[];

/* Rotation SVECTOR (+0x54) and model MATRIX (+0x8C) of a stage/effect record (PS1-layout, 0xAC bytes).
 * Passed by address to RotMatrixYXZ(SVECTOR *, MATRIX *), ScaleMatrix(MATRIX *, VECTOR *) and MulMatrix2(MATRIX *, MATRIX *)
 * in Stg_facing_actor_run, St06_init_child_scale_matrix, Stg_child_refresh_or_release and Stg_fx_matrix_build.
 * The drawn position copy at +0xAC is write-only in this file (0 readers) and stays raw. */
typedef struct {
    u8 pad0[0x54];
    SVECTOR rot;    /* 0x54 */
    u8 pad5C[0x30];
    MATRIX mtx;     /* 0x8C */
} St06PoseRec;
PS1_LAYOUT(St06PoseRec, 0xAC);

/* Copies pos (+0x14) to pos2 (+0x2C), fix to fix2 (the three words) and f28 to f40, rot (+0x54) to rot2 (+0x5C); calls the handler St06_facing_actor_handlers[f08](r); then RotMatrixYXZ(rot, matrix at +0x8C), ScaleMatrix with 0x200 on each axis, the pair at +0xAC = the pair at +0x14; when f00 has mask 1, Hit_queue_test(r, 1, -1, 0x20000008); when mask 2, Shadow_queue_actor(r, 0x104, 0x200, 1).
 * Kind 1 of the two-entry kind table St06_route_and_facing_actor_subtypes (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgRec *r) {
    VECTOR scale;
    MATRIX *mtx;
    u32 saved_f28;
    s32 fx;
    s32 fy;
    s32 fz;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    /* matching form: the four words of fix (and f28) are loaded into locals before any of the four stores, as the original does; a direct copy interleaves the loads and stores */
    fx = ((StgMove *)r)->fix.x;
    fy = ((StgMove *)r)->fix.y;
    fz = ((StgMove *)r)->fix.z;
    saved_f28 = r->f28;
    ((StgMove *)r)->fix2.x = fx;
    ((StgMove *)r)->fix2.y = fy;
    ((StgMove *)r)->fix2.z = fz;
    r->f40 = saved_f28;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    PS1_FN(StgFn, St06_facing_actor_handlers[r->f08])(r);
    mtx = &((St06PoseRec *)r)->mtx;
    RotMatrixYXZ(&((St06PoseRec *)r)->rot, mtx);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    *(Bytes8 *)((u8 *)r + 0xAC) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
    if (r->f00 & 1) {
        Hit_queue_test((u8 *)r, 1, -1, 0x20000008U);
    }
    if (r->f00 & 2) {
        Shadow_queue_actor((u8 *)r, 0x104, 0x200, 1);
    }
}

/* The same function as st05's Stg_facing_actor_init (identical asm: tools/families.py). */
/* Set-up: keeps pos at +0xAC, clears the rotation and motion words, sets f00 mask 0x06, calls Table_lookup_entry_stage, points f78/f10 at
 * St06_route_and_facing_collision_bounds/St06_route_and_facing_reach_box and starts at f08 3 when f0D is set, else 1.
 * Slot 0 of the facing actor's f08 table St06_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request). */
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
    rec->f78 = (s32)PS1_A(St06_route_and_facing_collision_bounds);
    rec->f10 = (s32)PS1_A(St06_route_and_facing_reach_box);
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

/* Switch on the state byte (pl = Player_work). Case 0: state += 1, the words at +0x44 and +0x48 = 0, then falls into case 1. Case 1: when pl->f184 is this record, Player_post_request(pos, 0, 0, f0C) and state += 1. Case 2: when D_800987B0[0] is 0, state = 1.
 * Slot 3 of the facing actor's f08 table (the second entry of St06_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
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
void St06_defer_record_10C_free_0890(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St06_child_scale_matrix_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_child_scale_matrix(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_child_scale_matrix_handlers[obj->f08])(obj);
}

/* f00 |= 6, Table_lookup_entry_stage(r, NULL); f8C, f94 = 0x200; f9C = 0x200; f90, f98 = 0; then f9C's low halfword = 0x400; f08 += 1; RotMatrixYXZ(rot at +0x54, local matrix), MulMatrix2(local matrix, matrix at +0x8C). */
void St06_init_child_scale_matrix(StgRec *r) {
    MATRIX rot;

    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f8C = 0x200;
    r->f94 = 0x200;
    r->f9C = 0x200; /* matching: the full word is stored first, then its low half is overwritten with 0x400 below; one final-value store changes nine lines and the size */
    r->f90 = 0;
    r->f98 = 0;
    *(s16 *)&r->f9C = 0x400; /* PS1-layout: a halfword over the low half of f9C */
    r->f08 = r->f08 + 1;
    RotMatrixYXZ(&((St06PoseRec *)r)->rot, &rot);
    MulMatrix2(&rot, &((St06PoseRec *)r)->mtx);
}

/* st06 table handler for a child object. Reads its owner (fB8) and the owner's saved record: f14 holds the
 * selected child index (<< 1) with flag mask 0x01, f10 the live-child mask. When this child is selected and
 * flagged it resets its scale words (f8C..f9C) and rebuilds its matrix (RotMatrixYXZ, MulMatrix2); when its bit
 * is clear in the live mask it ends itself (Pool_defer_class60_free). */
void Stg_child_refresh_or_release(StgRec *child) {
    MATRIX rot;
    StgRec *owner;
    StgSaved06 *owner_state;
    u32 owner_flags;

    owner = PS1_P(StgRec, child->fB8);
    owner_state = &owner->f2C8;
    owner_flags = owner_state->child_select;
    if ((owner_flags >> 1) == child->f03) {
        if (owner_flags & 1) {
            child->f8C = 0x200;
            child->f90 = 0;
            child->f94 = 0x200;
            child->f98 = 0;
            child->f9C = 0x200;
            RotMatrixYXZ(&((St06PoseRec *)child)->rot, &rot);
            MulMatrix2(&rot, &((St06PoseRec *)child)->mtx);
        }
    }
    if (!(owner_state->live_children & PS1_SLLV(1u, child->f03))) {
        Pool_defer_class60_free((u8 *)child);
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_record_10C_free_0A0C(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The pair at +0xAC = the pair at +0x14; RotMatrixYXZ(rot at +0x54, matrix at +0x8C); ScaleMatrix(matrix, scale_val on each axis). */
void Stg_fx_matrix_build(StgFx *fx_rec, s16 scale_val) {
    VECTOR scale;
    MATRIX *mtx;

    *(Bytes8 *)((u8 *)fx_rec + 0xAC) = *(Bytes8 *)((u8 *)fx_rec + 0x14); /* PS1-layout */
    mtx = &((St06PoseRec *)fx_rec)->mtx;
    RotMatrixYXZ(&((St06PoseRec *)fx_rec)->rot, mtx);
    scale.vx = scale_val;
    scale.vy = scale_val;
    scale.vz = scale_val;
    ScaleMatrix(mtx, &scale);
}

extern s16 St06_kind_29_path_limits[];
extern s16 St06_kind_29_path_turns[];

/* Initializes the City Hall kind 0x29 actor, then follows its waypoint table. Each nonzero
 * waypoint turn runs for eight ticks. The terminal waypoint releases the actor. */
void Stg_step_city_hall_kind29_path(ObjHdr *header) {
    StgRec *obj = (StgRec *)header;

    switch (obj->f08) {
    case 0:
        obj->f0C = 0;
        obj->f0D = 0;
        STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
        obj->rot_x = 0;
        obj->rot_z = 0;
        STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0); /* stored twice as the original does */
        STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
        obj->fB4 = 0x808080;
        obj->f00 |= 6;
        Stg_fx_matrix_build((StgFx *)obj, 0x200);
        obj->f02 = 4;
        obj->f03 = 8;
        Table_lookup_entry_stage((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: the byte pair at 0x03 */
        obj->f02 = 0x29;
        obj->f08 = obj->f08 + 1;
        return;
    case 1:
        if (obj->f0D == 0) {
            s32 heading = obj->f56;
            if (heading == 0x800) {
                if (obj->pos.z >= St06_kind_29_path_limits[obj->f0C * 2]) {
                    obj->f0D = 8;
                }
            } else if (heading == 0x400) {
                if (St06_kind_29_path_limits[obj->f0C * 2] >= obj->pos.x) {
                    obj->f0D = 8;
                }
            }
            if (obj->f0D == 8) {
                if (St06_kind_29_path_turns[obj->f0C * 2] == 0) {
                    Pool_defer_class60_free((u8 *)obj);
                    return;
                }
                obj->f0C = obj->f0C + 1;
            }
        } else {
            s32 waypoint = obj->f0C - 1;
            obj->f56 += St06_kind_29_path_turns[waypoint * 2];
            obj->f0D--;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        obj->pos.y = Record_height_probe((u8 *)obj);
        obj->f20 = (u32)obj->pos.y << 16;
        Stg_fx_matrix_build((StgFx *)obj, 0x200);
        return;
    }
}

/* Calls St06_puff_emitters[f03](r) when f0D is 0, else St06_puff_particles[f03](r).
 * The puff effect's step: emitter types (Stg_puff_emit_*) while f0D is 0, particle types (Stg_puff_particle_*) after. */
void Stg_puff_fx_step(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, St06_puff_emitters[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, St06_puff_particles[((StgRec *)h)->f03])((StgRec *)h);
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

/* The same function as st08's Stg_puff_emit_continuous (identical asm: tools/families.py). */
/* While f0F is 1, spawns a kind-3 StgFx (Pool_take_small_effect) copied from this record with rand offsets whenever f09 & 7 is 0, and
 * adds rand() & 3 to f09. */
void Stg_puff_emit_continuous(StgRec *r) {
    StgFx *src_fx = (StgFx *)r;
    StgFx *fx;

    if (src_fx->f0F == 1) {
        if (!(src_fx->f09 & 7)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = src_fx->kind;
                fx->f3 = src_fx->f3;
                fx->f0C = src_fx->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = 0x40 - (rand() & 0xF);
                fx->f0F = src_fx->f0F;
                fx->f1C = src_fx->f1C - (rand() & 0x7F);
                fx->f20 = src_fx->f20 - (rand() & 0x7F);
                fx->f1E = src_fx->f1E; /* f1E before f14/f18: store order kept for the match */
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        src_fx->f09 += rand() & 3;
    }
}

/* Step of a rising kind-3 trail record (called through st05's tables St05_puff_emitters and St05_puff_particles as a StgFn): f0E is its remaining life in frames. While it is above 0, every frame the
 * position values f1C and f20 (X, Z) each drop by a random 0..7, f1E (Y) drops by 10 plus a random 0..7, so the puff rises (negative Y is up,
 * `docs/naming.md`, "Vertical direction"), the size f24 grows by 2, the colour word f18 goes darker by 0x10101 and the
 * life counts down. At 0 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_fast (identical asm: tools/families.py). */
void Stg_puff_particle_fast(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s8 life = fx->f0E; /* signed byte local: the original tests the life with a signed byte load (lb); an s32 local changes 1 line (lbu) */

    if (life > 0) {
        fx->f1C -= rand() & 7;
        fx->f20 -= rand() & 7;
        fx->f1E -= 10 + (rand() & 7);
        fx->f0E--;
        fx->f24 += 2;
        fx->f18 += -0x10101;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The same function as st05's Stg_puff_emit_burst (identical asm: tools/families.py). */
/* While f09 < 7, spawns a kind-3 StgFx (Pool_take_small_effect) copied from this record with rand offsets whenever f09 & 3 is 0, and
 * adds rand() & 1 to f09; after that frees the record (Pool_release_small_effect). */
void Stg_puff_emit_burst(StgRec *r) {
    StgFx *fx; /* every use of arg0 is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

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

/* The same function as st08's Stg_puff_particle_burst (identical asm: tools/families.py). */
/* While f0E is above 0, moves f1C/f20/f1E by small rand amounts (f1E also by f0F), counts f0E down, adds 2 to f24 and steps
 * the colour word f18; at 0 frees the record (Pool_release_small_effect). */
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

/* Calls St06_jittered_quad_init_handlers[f03](r) when f0D is 0, else St06_jittered_quad_step_handlers[f03](r). The jittered-quad effect's step: the puff step's code
 * (Stg_puff_fx_step) on one-entry tables, Stg_init_jittered_quad_effect then Stg_step_jittered_quad_effect. */
void Stg_jittered_quad_fx_step(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgFn, St06_jittered_quad_init_handlers[((StgRec *)h)->f03])((StgRec *)h);
    } else {
        PS1_FN(StgFn, St06_jittered_quad_step_handlers[((StgRec *)h)->f03])((StgRec *)h);
    }
}

u32 *Effect_take_sprite_primitive(void);
extern StgPos St06_jittered_quad_base_points[6];
extern s16 St06_jittered_quad_wrap_y[6];
extern StgPos St06_jittered_quad_points[6][16];

/* Seed the 16 vertically spaced points with x/z jitter when the effect is enabled.
 * Advance to the handler that draws the textured quads from these points. */
void Stg_init_jittered_quad_effect(StgRec *record) {
    StgFx *effect = (StgFx *)record;
    u8 point; /* stays u8: the asm zero-extends the counter (andi 0xFF at 0x801215FC and 0x8012169C) and u32 or s32 gives 32 differing lines (268 -> 264 B) */

    if (effect->f0F == 1) {
        for (point = 0; point < 16; point++) {
            St06_jittered_quad_points[*(s8 *)&effect->f0E][point].x = St06_jittered_quad_base_points[*(s8 *)&effect->f0E].x - (rand() & 0x7F);
            St06_jittered_quad_points[*(s8 *)&effect->f0E][point].y = St06_jittered_quad_base_points[*(s8 *)&effect->f0E].y - point * 0x28;
            St06_jittered_quad_points[*(s8 *)&effect->f0E][point].z = St06_jittered_quad_base_points[*(s8 *)&effect->f0E].z - (rand() & 0x7F);
        }
        effect->f0D = 1;
    }
}

/* Effect handler (St06_jittered_quad_step_handlers): while f0F is 1, draws 16 textured quads from the per-effect point table St06_jittered_quad_points[f0E] (8-byte points),
 * jittering the points by rand() on the way; f09 is the frame counter (its top 3 bits pick how many points shift colour, the low 5 the
 * fade), and every 32nd frame the point that wraps is reset from the base point St06_jittered_quad_base_points[f0E] (y from St06_jittered_quad_wrap_y when f26 is 1).
 * When f09 wraps, f0A toggles. */
/* Draw and jitter 16 textured quads when enabled, fading through the frame phases.
 * Restore one point at each phase wrap and alternate the two point groups on frame wrap. */
void Stg_step_jittered_quad_effect(StgRec *record) {
    StgFx *effect = (StgFx *)record;
    u32 *packet;
    u8 phase;  /* stays u8: u32 or s32 gives 51 differing lines (1016 -> 1020 B) */
    s8 wrap_point; /* stays s8: s32 gives 77 differing lines (1016 -> 1000 B) */
    s8 phase_frame; /* stays s8: s32 gives 86 differing lines (1016 -> 1000 B) */
    s8 point;   /* stays s8: the original's loop increment (0x80121A48 addiu s3,v0,1) is followed by sll/sra 24 before the bound test (0x80121A50..0x80121A58, slti 16), a signed-byte narrowing; as a plain s32 it gives 84 differing lines (1016 -> 988 B) */
    u8 shade_index; /* stays u8: u32 or s32 gives 111 differing lines (1016 -> 996 B) */
    s32 third_vertex_x;  /* the x offset of the third vertex on its own: folded into the packet[6] expression, cc1 adds 0x100 to shade_index * 16 instead (6 differing lines) */

    if (effect->f0F == 1) {
        phase = effect->f09 >> 5;
        wrap_point = 16 - phase;
        if (effect->f0A != 0) {
            wrap_point -= 8;
        } else if (wrap_point == 16) {
            wrap_point = 0;
        }
        phase_frame = effect->f09 - ((u32)phase << 5);
        for (point = 0; point < 16; point++) {
            if (point >= wrap_point) {
                shade_index = point - wrap_point;
            } else {
                shade_index = point + phase + effect->f0A * 8;
            }
            /* a point put back at the bottom is a new element: its shade goes from 15 to 0 there */
            PC_HOOK(key_part, point + (shade_index & 8) * 2);
            packet = Effect_take_sprite_primitive();
            if (!(effect->f09 & 1)) {
                St06_jittered_quad_points[*(s8 *)&effect->f0E][point].x -= rand() & 7;
                St06_jittered_quad_points[*(s8 *)&effect->f0E][point].z -= rand() & 3;
            }
            St06_jittered_quad_points[*(s8 *)&effect->f0E][point].y -= rand() & 7;
            packet[1] = 0x2E404040 - shade_index * 0x40404 - (phase_frame / 8) * 0x10101;
            packet[2] = (u16)St06_jittered_quad_points[*(s8 *)&effect->f0E][point].x | ((u32)(s32)St06_jittered_quad_points[*(s8 *)&effect->f0E][point].y << 16);
            /* store order packet[1], packet[2], packet[4], packet[6], packet[7], packet[9], packet[3], packet[5], packet[8] kept for the match: in index order 59 lines differ */
            packet[4] = St06_jittered_quad_points[*(s8 *)&effect->f0E][point].z;
            third_vertex_x = phase_frame / 2 + 0x100;
            packet[6] = shade_index * 16 + third_vertex_x;
            packet[7] = 0x201F;
            packet[9] = 0x203F;
            packet[3] = 0x3D48001F;
            packet[5] = 0x4E003F;
            packet[8] = 0;
            if (phase_frame == 0x1F) {
                if (point == wrap_point - 1 || (wrap_point == 0 && point == 15)) {
                    St06_jittered_quad_points[*(s8 *)&effect->f0E][point].x = St06_jittered_quad_base_points[*(s8 *)&effect->f0E].x - (rand() & 0x7F);
                    St06_jittered_quad_points[*(s8 *)&effect->f0E][point].y = St06_jittered_quad_base_points[*(s8 *)&effect->f0E].y;
                    St06_jittered_quad_points[*(s8 *)&effect->f0E][point].z = St06_jittered_quad_base_points[*(s8 *)&effect->f0E].z - (rand() & 0x7F);
                    if (effect->f26 == 1) {
                        St06_jittered_quad_points[*(s8 *)&effect->f0E][point].y = St06_jittered_quad_wrap_y[*(s8 *)&effect->f0E];
                    }
                }
            }
        }
        if (++effect->f09 == 0) {
            if (effect->f0A != 0) {
                effect->f0A = 0;
            } else {
                effect->f0A = 1;
            }
        }
    }
}
