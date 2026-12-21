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
#include "sndseq.h"
#include "stage_id.h"

void Cd_enqueue_7_id(u32 id);
extern u8 St1b_route_segment_origins[];

/* Switch on the byte at +0xEC. 2: by state. 0: if D_80098A58 mask 0x08000000 is clear: Moji_start_stage_message(0, 0x17), f44 = 0, state++. 1: if the byte at +0xEE has mask 1 clear and D_80098A58 mask 0x08000000 is clear: state = 2, Cd_enqueue_7_id(0x140006). 2: Moji_start_stage_message(0, 0x16), state++. 3: if D_80098A58 mask 0x08000000 is clear: f09 = 0, Sound_queue_command_at(0x17C, pos), f44 = 0, Stg_route_aim_point(rec), state = 0. 5, 7, 10: test mask 2, 4, 8 of the byte at +0xEE. If it is clear: state++. Else: if the byte at +0xEF == 0: Sound_queue_command_at(0x17D, pos), the byte at +0xEF = 1; f44 = 0 whether or not that ran. Then if state != 0: f09 = 0; if f44 == 0: Sound_queue_command_at(0x17C, pos); then, f44 or not, the byte at +0xEF = 0; Stg_route_aim_point(rec); state = 0 (case 10 then calls Cd_enqueue_7_id(0x140009)). 12: state 0: if the byte at +0xEF == 0: Sound_queue_command_at(0x17D, pos), the byte at +0xEF = 1; if D_80098A58 mask 0x08000000 is clear: state++, Moji_start_stage_message(0, 0x18), d = Math_distance_3s16_rec(St1b_route_segment_origins + the byte at +0xEC * 8, St1b_route_segment_origins + 0x10 + the byte at +0xEC * 8), the words at +0xDC and +0xE0 = d, f44 = 0. State 1: if D_80098A58 mask 0x08000000 is clear: f09 = 4, Sound_queue_command_at(0x17B, pos), state++. Any other state: if the byte at +0xED != 0 it is decremented; else f09 = 1, f4C = 0xF, Sound_queue_command_at(0x17E, pos), state = 0. 13: if f44 > 0: Actor_move_by_heading(rec, f44, 0, 0), f44 -= f4C; else f03 = 1, f44, f08, f09, state = 0, D_800C1B89[0] = 0xC, D_800C1B8A[0] = 0. Default: f09 = 0, Stg_route_aim_point(rec).
 * Slot 3 of the route actor's mode table St1b_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *obj) {
    St1bRoute *sub = (St1bRoute *)((u8 *)obj + 0xCC); /* PS1-layout */
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */

    switch (sub->point) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                obj->vel_x = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub->link_bits & 1) && !(D_80098A58 & 0x08000000)) {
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
        if (!(sub->link_bits & 2)) {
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
        if (!(sub->link_bits & 4)) {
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
        if (!(sub->link_bits & 8)) {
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
                obj->state = obj->state + 1;
                Moji_start_stage_message(0, 0x18);
                dist = Math_distance_3s16_rec(St1b_route_segment_origins + sub->point * 8, St1b_route_segment_origins + 0x10 + sub->point * 8);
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

/* If f44 != 0x140: f44 += f4C. If f56 != 0x800: f56 -= 10, then at least 0x800. Position_add_rotated_offset(pos, the three words at +0x1C, f56 + 0x800, f44, 0, 0); Stg_route_actor_hit_on_contact(rec). v = Math_distance_3s16_rec(pos, St1b_route_segment_targets + the byte at +0xEC * 8); the word at +0xDC = v. If v < 0x25D: v = Math_distance_3s16_rec(pos, St1b_route_segment_targets + the byte at +0xEC * 8 - 8); the words at +0xDC and +0xE0 = v; f09 = 3; the byte at +0xED = 0x3C; the halfword at +0xEA = 0x400; f44 = 0.
 * Slot 4 of the route actor's mode table St1b_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    St1bRoute *sub;
    s32 v;

    sub = (St1bRoute *)((u8 *)r + 0xCC) /* PS1-layout */;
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
    v = Math_distance_3s16_rec((u8 *)&r->pos, St1b_route_segment_targets + sub->point * 8);
    *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St1b_route_segment_targets + sub->point * 8 - 8);
        *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)((u8 *)sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        ((u8 *)sub)[0x21] = 0x3C; /* PS1-layout */
        *(s16 *)((u8 *)sub + 0x1E) /* PS1-layout */ = 0x400;
        r->vel_x = 0;
    }
}

/* t = Contact_probe_actor(rec). If t != 0: Stage_idx_hit_mask_hp(rec); Stage_idx_damage_hit_mask(t, 0x8000); Sce_flag_set(0x30); Sce_flag_set(0x31C); Sound_queue_command_at(0x17F, pos). */
void Stg_route_actor_hit_on_contact(StgMove *obj) {
    s32 object_rec;

    s32 Sound_queue_command_at(s32 id, StgPos *pos);

    object_rec = Contact_probe_actor((u8 *)obj);
    if (object_rec != 0) {
        Stage_idx_hit_mask_hp(PS1_A(obj)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(object_rec, 0x8000);
        Sce_flag_set(0x30U);
        Sce_flag_set(0x31CU);
        Sound_queue_command_at(0x17F, &obj->pos);
    }
}

/* For each of the four words at +0xCC, +0xD0, +0xD4, +0xD8 (addresses): if the byte at +2 of what it points to != 0x33, clears the matching mask (0x01, 0x02, 0x04, 0x08) in the byte at +0xEE.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *obj) {
    St1bRoute *route = (St1bRoute *)((u8 *)obj + 0xCC); /* PS1-layout */

    if (PS1_P(u8, obj->fCC)[2] != 0x33) {
        route->link_bits &= 0xFE;
    }
    if (PS1_P(u8, obj->fD0)[2] != 0x33) {
        route->link_bits &= 0xFD;
    }
    if (PS1_P(u8, obj->fD4)[2] != 0x33) {
        route->link_bits &= 0xFB;
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD8))[2] != 0x33) { /* PS1-layout */
        route->link_bits &= 0xF7;
    }
}

/* Copies pos, fix and rot to pos2, fix2 and rot2; calls St1b_facing_actor_handlers[f08](rec); RotMatrixYXZ(rot, the matrix at +0x8C); ScaleMatrix(that matrix, {0x200, 0x200, 0x200}); copies pos to the vector at +0xAC. If f00 mask 1 is set: Hit_queue_test(rec, 1, -1, 0x20000008). If f00 mask 2 is set: Shadow_queue_actor(rec, 0x104, 0x200, 1).
 * Kind 1 of the two-entry kind table Flutter_route_and_facing_actor_kinds (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *fx) {
    s32 scale[3];

    ((StgMove *)fx)->pos2 = ((StgMove *)fx)->pos;
    ((StgMove *)fx)->fix2 = ((StgMove *)fx)->fix;
    ((StgMove *)fx)->rot2 = ((StgMove *)fx)->rot;
    PS1_FN(St1bStepFn, St1b_facing_actor_handlers[((StgRec *)fx)->f08])((StgRec *)fx);
    RotMatrixYXZ((SVECTOR *)((u8 *)fx + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)fx + 0x8C) /* PS1-layout */);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)fx + 0x8C), (VECTOR *)scale); /* PS1-layout */
    *(StgPos *)((u8 *)fx + 0xAC) = ((StgMove *)fx)->pos; /* PS1-layout */
    if (((StgRec *)fx)->f00 & 1) {
        Hit_queue_test((u8 *)fx, 1, -1, 0x20000008U);
    }
    if (((StgRec *)fx)->f00 & 2) {
        Shadow_queue_actor((u8 *)fx, 0x104, 0x200, 1);
    }
}

/* The same function as st05's Stg_facing_actor_init (identical asm: tools/families.py).
 * Slot 0 of the facing actor's f08 table St1b_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request; Stg_facing_actor_run dispatches it). */
void Stg_facing_actor_init(StgRec *obj) {
    /* the four clears at +0x44, +0x48, +0x64, +0x74 are word stores over the halfword/byte fields; narrower stores covering the same bytes grow the function 184 -> 200 bytes */
    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->f78 = (s32)PS1_A(St1b_route_and_facing_collision_bounds);
    obj->f10 = (s32)PS1_A(St1b_route_and_facing_reach_box);
    if (obj->f0D != 0) {
        obj->f08 = 3;
    } else {
        obj->f08 = 1;
    }
    obj->state = 0;
    obj->fB4 = 0x808080;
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

/* Switch on state. 0: the words at +0x44 and +0x48 = 0, state++, then as case 1. 1: if the word at +0x184 of the player work (Player_work) == the rec address: Player_post_request(rec pos, 0, 0, f0C), state++. 2: if D_800987B0[0] == 0: state = 1.
 * Slot 3 of the facing actor's f08 table (the second entry of St1b_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
void Stg_facing_actor_select_request(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 record = obj->state;
    /* NEEDED (formlint): the & 0xFF mask; without it 10 differing lines, size 188 -> 184 B. */
    s32 state_index = record & 0xFF;

    switch (state_index) {
    case 0:
        obj->state = record + 1;
        STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
        STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(obj)) {
            Player_post_request((s32)PS1_A(&obj->pos), 0, 0, obj->f0C);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            obj->state = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1b_defer_record_10C_free_AF7C(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The circling state at 0xCC of the record: centre, turn speed, current angle and radius (PS1-layout: StgRec's fCC..fD4 are words there). */
typedef struct {
    s16 cx;         /* 0x00 (record 0xCC) */
    s16 cy;         /* 0x02 */
    s16 cz;         /* 0x04 */
    s16 spd;        /* 0x06 */
    s16 ang;        /* 0x08 */
    u8 pad0A[0x2];
    s32 radius;     /* 0x0C (record 0xD8) */
} StgOrbit;
PS1_LAYOUT(StgOrbit, 0x10);
extern VECTOR St1b_circle_scale;
void Table_lookup_entry_alt(u8 *, u8 *);
/* Moves the record on a circle: the first call (f08 0) keeps the start position as the centre, the radius f0D * 10 and
 * the turn step f0E (negated when f0F is set) in the area at +0xCC; later calls step the angle and the heading and place
 * it on the circle; each call rebuilds the scaled matrix at +0x8C. Also in st12, st0d. */
void Stg_circle_around_start_point(ObjHdr *h) {
    StgMove *m = (StgMove *)h;
    StgOrbit *o = (StgOrbit *)((u8 *)(StgRec *)m + 0xCC); /* PS1-layout */
    VECTOR scale;
    MATRIX *matrix;

    scale = St1b_circle_scale;
    if (((StgRec *)m)->f08 == 0) {
        o->ang = 0x800;
        m->rot.x = 0;
        m->rot.z = 0;
        ((StgRec *)m)->f00 |= 6;
        o->cx = m->pos.x;
        o->cy = m->pos.y;
        o->cz = m->pos.z;
        o->radius = ((StgRec *)m)->f0D * 10;
        if (*(s8 *)&((StgRec *)m)->f0F == 0) {
            m->rot.y = 0x400;
            /* NEEDED (formlint plain variants): cast (s8) removed: 7 differing lines, size 732 ->
             * 728 B.
             */
            o->spd = (s8)((StgRec *)m)->f0E;
        } else {
            m->rot.y = 0xC00;
            o->spd = -(s8)((StgRec *)m)->f0E;
        }
        m->pos.x = o->cx + ((o->radius * rsin(0x800)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(0x800)) >> 12);
        *(StgPos *)((u8 *)(StgRec *)m + 0xAC) = m->pos; /* PS1-layout */
        if (((StgRec *)m)->f0C == 0) {
            Table_lookup_entry_stage((u8 *)(StgRec *)m, 0);
        } else {
            Table_lookup_entry_alt((u8 *)(StgRec *)m, 0);
        }
        ((StgRec *)m)->fB4 = 0x808080;
        ((StgRec *)m)->f08 = ((StgRec *)m)->f08 + 1;
    } else {
        m->pos2 = m->pos;
        m->fix2 = m->fix;
        m->rot2 = m->rot;
        /* NEEDED (formlint plain variants): reread o->spd x2 cached in a new local of the field's
         * own type: 4 differing lines, size 732 -> 728 B.
         */
        o->ang = (o->ang + o->spd) & 0xFFF;
        m->rot.y = (m->rot.y + o->spd) & 0xFFF;
        m->pos.x = o->cx + ((o->radius * rsin(o->ang)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(o->ang)) >> 12);
    }
    matrix = (MATRIX *)((u8 *)(StgRec *)m + 0x8C); /* PS1-layout */
    m->fix.x = (u32)m->pos.x << 0x10;
    m->fix.y = (u32)m->pos.y << 0x10;
    m->fix.z = (u32)m->pos.z << 0x10;
    RotMatrixYXZ((SVECTOR *)&m->rot, matrix);
    ScaleMatrix(matrix, &scale);
    *(StgPos *)((u8 *)(StgRec *)m + 0xAC) = m->pos; /* PS1-layout */
}

/* Dispatches the tile cube by its state byte f08.
 * Table St1b_tile_cube_handlers starts with Stg_tile_cube_init.
 * Each handler receives the same record. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1b_tile_cube_handlers[obj->f08])(obj);
}

#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->uv_rows + (n)) = (v))
/* Sets mask 0x06 in f00, calls Table_lookup_entry_stage(record, record + 3), writes the five words m[0..4] (0x1000, 0, 0x1000, 0, 0x1000),
 * builds RotMatrixY(f0C << 10) into m, sets f40 = 0x808080 and adds 1 to f08. Then f44 = Model_table_entry(f14, 0x10000) (as a PS1
 * address) and, by the byte f03 (0..3), writes eight words at offsets 0x0..0x28 of that table (the one for f03 == 1 ends in -0x18).
 * Slot 0 of the tile cube's seven-entry handler table St1b_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *obj) {
    St05Cube *o = (St05Cube *)obj;

    o->flag |= 6;
    Table_lookup_entry_stage((u8 *)o, (u8 *)o + 3 /* PS1-layout */);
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

/* If Map_cell_tile(&f38) == Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) != 0: f0B = 0x18, f08++.
 * Slot 1 of the tile cube's handler table St1b_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *obj) {
    s32 a = Map_cell_tile((s16 *)&obj->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        obj->f0B = 0x18;
        obj->f08 = obj->f08 + 1;
    }
}

/* Adds the v offset tables to the v bytes of the four 0xC-byte UV rows at uv_rows and spins the matrix; steps flatten_step down.
 * Slot 2 of the tile cube's handler table St1b_tile_cube_handlers: flattens the cube over 24 frames (Y scale flatten_step/24) while sliding its texture rows. */
void Stg_tile_cube_flatten(StgRec *obj) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St1bFade *)obj)->flatten_step != 0) {
        ((St1bFade *)obj)->flatten_step--;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change 14 lines) */
        ((St1bFade *)obj)->f1C = 0;
        ((St1bFade *)obj)->f24 = 0;
        ((St1bFade *)obj)->f18 = 0x1000;
        ((St1bFade *)obj)->f20 = 0x1000;
        ((St1bFade *)obj)->f28 = 0x1000;
        *(s16 *)&((St1bFade *)obj)->f20 = (s32)((u32)((St1bFade *)obj)->flatten_step << 12) / 24;
        mat = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St1bFade *)obj)->yaw_quarters << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte UV row; its v bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St1bFade *)obj)->uv_rows) + off;
            q[1] = q[1] + St1b_tile_vertex_0_v_offsets[k];
            i++;
            q[3] = q[3] + Flutter_tile_vertex_1_v_offsets[k];
            off += 0xC;
            q[5] = q[5] + Flutter_tile_vertex_2_v_offsets[k];
            q[7] = q[7] + Flutter_tile_vertex_3_v_offsets[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St1bFade *)obj)->mode++;
}

/* If Map_cell_tile(&f38) == Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) == 0: f0B = 0, f08++.
 * Slot 3 of the tile cube's handler table St1b_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *obj) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&obj->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        obj->f0B = 0;
        obj->f08 = obj->f08 + 1;
    }
}

/* Takes the v offset tables back off the v bytes of the four 0xC-byte UV rows at uv_rows and spins the matrix; done after 0x18 steps.
 * Slot 4 of the tile cube's handler table St1b_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *obj) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St1bFade *)obj)->flatten_step < 0x18U) {
        ((St1bFade *)obj)->flatten_step++;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change 14 lines) */
        ((St1bFade *)obj)->f1C = 0;
        ((St1bFade *)obj)->f24 = 0;
        ((St1bFade *)obj)->f18 = 0x1000;
        ((St1bFade *)obj)->f20 = 0x1000;
        ((St1bFade *)obj)->f28 = 0x1000;
        *(s16 *)&((St1bFade *)obj)->f20 = (s32)((u32)((St1bFade *)obj)->flatten_step << 12) / 24;
        mat = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St1bFade *)obj)->yaw_quarters << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte UV row; its v bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St1bFade *)obj)->uv_rows) + off;
            q[1] = q[1] - St1b_tile_vertex_0_v_offsets[k];
            i++;
            q[3] = q[3] - Flutter_tile_vertex_1_v_offsets[k];
            off += 0xC;
            q[5] = q[5] - Flutter_tile_vertex_2_v_offsets[k];
            q[7] = q[7] - Flutter_tile_vertex_3_v_offsets[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St1bFade *)obj)->mode = 1;
}

/* The tile cube state table selects this empty callback.
 * St1b_tile_cube_handlers word 5. */
void Stg_idle_tile_cube_5(StgRec *unused) {}

/* The tile cube state table selects this empty callback.
 * St1b_tile_cube_handlers word 6. */
void Stg_idle_tile_cube_6(StgRec *unused) {}

/* Calls (the table at the address in St1b_tile_variant_state_rows[f03])[f08](rec). */
void Stg_variant_state_dispatch(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u32 *handlers;

    handlers = PS1_P(u32, St1b_tile_variant_state_rows[obj->f03]);
    PS1_FN(StgFn, handlers[obj->f08])(obj);
}

/* f20 = Stage_hed_find_node(Flutter_tile_script_node_keys[f03]). If f20 == 0: Pool_defer_classC0_free(rec), return. f0C = 0 if f03 == 0, 3 if f03 == 2, else 1. f0D = 0; f0E = the byte at the address in St1b_tile_scripts[f0C]; f08++. */
void Stg_tile_script_init(StgRec *obj) {
    s32 result;
    u8 *p;

    result = Stage_hed_find_node(Flutter_tile_script_node_keys[obj->f03]);
    obj->f20 = result;
    if (result == 0) {
        Pool_defer_classC0_free((u8 *)obj);
        return;
    }
    if (obj->f03 == 0) {
        obj->f0C = 0;
    } else if (obj->f03 == 2) {
        obj->f0C = 3;
    } else {
        obj->f0C = 1;
    }
    obj->f0D = 0;
    p = PS1_P(u8, St1b_tile_scripts[obj->f0C]);
    obj->f0E = *p;
    obj->f08 = obj->f08 + 1;
}

/* If Sce_flag_test(0x60D) != 0: f09 = 0, f08++. */
void Stg_tile_script_wait_flag_60D(StgRec *obj) {
    if (Sce_flag_test(0x60DU) != 0) {
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
}

INCLUDE_RODATA("asm/us/ovl/st1b/nonmatchings/route_tiles_refill", St1b_circle_scale);

void Actor_work_clear(u8 *);
void Stg_tile_script_step(StgRec *rec);
void Stg_tile_event_post_request(void);

/* pl = the player work (Player_work). Switch on f09. 0: if Actor_end_check(pl) != 0: pl kind = 3, pl f09 = 0, pl f448 = 0x30, the word at +0x0C of pl = 0, f09++. 1 and 4: Stg_tile_script_step(obj); if f0D == 4: f09++. 2: Stg_tile_event_post_request(), f09++. 3: if D_80098A58 mask 0x08000000 is clear: f0C = 2, f0D = 0, f0E = the byte at the address in St1b_tile_scripts[2], f09++. 5: Actor_work_clear(pl); pl f00 |= 2; Sce_flag_clear(0x60D); f0C = 1, f0D = 0, f0E = the byte at the address in St1b_tile_scripts[1]; f08 = 1. */
void Stg_tile_script_event_run(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 += 1;
        }
        return;
    case 2:
        Stg_tile_event_post_request();
        obj->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f0C = 2;
            obj->f0D = 0;
            obj->f0E = *PS1_P(u8, St1b_tile_scripts[obj->f0C]);
            obj->f09 += 1;
        }
        return;
    case 1:
    case 4:
        Stg_tile_script_step(obj);
        if (obj->f0D == 4) {
            obj->f09 += 1;
        }
        return;
    case 5:
        Actor_work_clear((u8 *)pl);
        pl->f00 |= 2;
        Sce_flag_clear(0x60DU);
        obj->f0C = 1;
        obj->f0D = 0;
        obj->f0E = *PS1_P(u8, St1b_tile_scripts[obj->f0C]);
        obj->f08 = 1;
        return;
    default:
        return;
    }
}

/* One tick of a tile script (byte pairs at St1b_tile_scripts[f0C], pair f0D; f0E ticks left, reloaded from the script's first byte):
 * a pair whose first byte is 0 stops it, 0xFF loops it to the start. Copies the current tile's 8-byte UV row of Flutter_tile_script_uv_rows
 * into row 0 of pair Flutter_tile_script_pair_indices[f03] of node f20 (Stage_node_pair_read, Table_copy_row8, Table_set_row8). Mode 1 of St1b_tile_script_plain_states; also steps 1 and 4 of Stg_tile_script_event_run. */
void Stg_tile_script_step(StgRec *rec) {
    u8 uvs[8];
    s32 pair_info[4];
    u8 *entry;

    entry = PS1_P(u8, St1b_tile_scripts[rec->f0C]) + rec->f0D * 2;
    if (*entry != 0) {
        Stage_node_pair_read(pair_info, rec->f20, 0, Flutter_tile_script_pair_indices[rec->f03]);
        rec->f0E = rec->f0E - 1;
        if ((s8)rec->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            entry += 2;
            rec->f0D = (u8)rec->f0D + 1;
            if (*entry == 0xFF) {
                rec->f0D = 0;
                entry = PS1_P(u8, St1b_tile_scripts[rec->f0C]);
            } else if (*entry == 0) {
                return;
            }
            rec->f0E = *PS1_P(u8, St1b_tile_scripts[rec->f0C]);
        }
        Table_copy_row8(uvs, pair_info[2], 0);
        /* PS1-layout: entry walks the script's byte pairs (a go/stop/loop byte, then the tile index entry[1]) by 2; entry[1] (read as s8) is the row of Flutter_tile_script_uv_rows copied into uvs[0..7] */
        uvs[0] = Flutter_tile_script_uv_rows[(s8)entry[1]][0];
        uvs[1] = Flutter_tile_script_uv_rows[(s8)entry[1]][1];
        uvs[2] = Flutter_tile_script_uv_rows[(s8)entry[1]][2];
        uvs[3] = Flutter_tile_script_uv_rows[(s8)entry[1]][3];
        uvs[4] = Flutter_tile_script_uv_rows[(s8)entry[1]][4];
        uvs[5] = Flutter_tile_script_uv_rows[(s8)entry[1]][5];
        uvs[6] = Flutter_tile_script_uv_rows[(s8)entry[1]][6];
        uvs[7] = Flutter_tile_script_uv_rows[(s8)entry[1]][7];
        Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)pair_info[2]), 0, (s32 *)uvs);
    }
}

/* If Stg_tile_event_choices_done() & 0xFF: if Sce_flag_test(0x235) == 0: Player_post_request(0, 2, 0, 1); Sce_flag_set(0x7E5), (0x7E6), (0x7E7), (0x235), (0x212); D_800C1B88 = 0; else Player_post_request(0, 2, 0, 2). Else Player_post_request(0, 2, 0, 0x22). */
void Stg_tile_event_post_request(void) {
    /* `& 0xFF` kept: without it 4 differing lines (168 -> 164 B) (formlint) */
    if (Stg_tile_event_choices_done() & 0xFF) {
        if (Sce_flag_test(0x235U) == 0) {
            Player_post_request(0, 2, 0, 1);
            Sce_flag_set(0x7E5U);
            Sce_flag_set(0x7E6U);
            Sce_flag_set(0x7E7U);
            Sce_flag_set(0x235U);
            Sce_flag_set(0x212U);
            D_800C1B88 = 0;
            return;
        }
        Player_post_request(0, 2, 0, 2);
    } else {
        Player_post_request(0, 2, 0, 0x22);
    }
}

/* Returns 0 if Game_stage[0] == STAGE_CLOZER_RUINS, if Sce_flag_test(0x214) != 0, if Sce_flag_test(0x52) == 0, if Sce_flag_test(0x522) == 0, or if Stage_choice_get_for_stage(6, 0xFC) != 3. Otherwise returns Stage_choice_get_for_stage(6, 0x120) == 3. */
s32 Stg_tile_event_choices_done(void) {
    if (Game_stage[0] == STAGE_CLOZER_RUINS) {
        goto ret_zero;
    }
    if (Sce_flag_test(0x214U) != 0) {
        return 0;
    }
    if (Sce_flag_test(0x52U) == 0) {
        return 0;
    }
    if (Sce_flag_test(0x522U) == 0) {
        goto ret_zero;
    }
    if (Stage_choice_get_for_stage(6, 0xFC) == 3) {
        goto ret_test;
    }
ret_zero:
    return 0;
ret_test:
    return Stage_choice_get_for_stage(6, 0x120) == 3;
}

/* Runs the state handler of a stage record: calls the function that the table St1b_five_tile_animation_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1b_dispatch_five_tile_animation(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1b_five_tile_animation_handlers[obj->f08])(obj);
}

/* Mode 0 of the five-tile animation (f08 table St1b_five_tile_animation_handlers): resolves HED nodes 0x130000 (f1C) and 0x130200 (f20)
 * with Stage_hed_find_node, releasing the record (Pool_defer_classC0_free) when either is missing; else clears the five frame
 * indices +0x0C..+0x10, seeds the tick counters +0x11..+0x15 from each strip's first entry and steps to mode 1. */
void Stg_five_tile_anim_init(StgRec *rec) {
    u8 *record_bytes = (u8 *)rec; /* PS1-layout: bytes 0x10..0x15 are not StgRec fields yet */

    rec->f1C = Stage_hed_find_node(0x130000);
    if ((rec->f1C == 0) || ((rec->f20 = Stage_hed_find_node(0x130200)) == 0)) {
        Pool_defer_classC0_free((u8 *)rec);
        return;
    }
    rec->f0D = 0;
    record_bytes[0x10] = 0; /* PS1-layout */
    rec->f0F = 0;
    rec->f0E = 0;
    rec->f0C = 0;
    record_bytes[0x11] = Flutter_tile_strip_0_ticks; /* PS1-layout */
    record_bytes[0x12] = Flutter_tile_strip_1_ticks[*(u8 *)&rec->f0D * 2]; /* PS1-layout */
    record_bytes[0x13] = Flutter_tile_strip_2_ticks[rec->f0E * 2]; /* PS1-layout */
    record_bytes[0x14] = Flutter_tile_strip_3_ticks[rec->f0F * 2]; /* PS1-layout */
    record_bytes[0x15] = Flutter_tile_strip_4_ticks[record_bytes[0x10] * 2]; /* PS1-layout */
    rec->f08 = rec->f08 + 1;
}

/* Mode 1 of the five-tile animation (f08 table St1b_five_tile_animation_handlers): for each strip i of five, counts its ticks (+0x11 + i) down and
 * at 0 takes the next (frame, ticks) entry (+0x0C + i; 0xFF loops). It then rewrites the four U bytes of the strip's UV row
 * in pair 2 of node f1C or f20 as the base U + frame * 64 (Stage_node_pair_read, Table_copy_row8, Table_set_row8). */
void Stg_five_tile_anim_step(StgRec *rec) {
    u8 uvs[8];
    s32 pair_info[4];
    s16 strip_count; /* asm: `sll v0,s3,16; sra s1,v0,16` narrows the counter (s3/s1) that an addiu steps */
    s32 strip;
    u8 *strip_bytes;

    strip_count = 0; /* narrow s16 counter strip_count with a separate widened copy strip, as the original keeps both registers */
    do {
        strip = strip_count;
        strip_bytes = (u8 *)rec + strip; /* PS1-layout */
        /* PS1-layout: strip_bytes is the byte-strided animation state of the strip: strip_bytes[0xC] frame index, strip_bytes[0x11] frame countdown */
        strip_bytes[0x11] = strip_bytes[0x11] - 1;
        if (strip_bytes[0x11] == 0) {
            strip_bytes[0xC] = strip_bytes[0xC] + 1; /* PS1-layout */
            if (Flutter_tile_strip_frames[strip][strip_bytes[0xC]].frame == 0xFF) { /* PS1-layout */
                strip_bytes[0xC] = 0; /* PS1-layout */
            }
            strip_bytes[0x11] = Flutter_tile_strip_frames[strip][strip_bytes[0xC]].time; /* PS1-layout */
            Stage_node_pair_read(pair_info, *(s32 *)((u8 *)rec + Flutter_tile_strip_node_indices[strip] * 4 + 0x1C) /* PS1-layout */, 0, 2);
            Table_copy_row8(uvs, pair_info[2], Flutter_tile_strip_rows[strip]);
            uvs[0] = Flutter_tile_strip_u_bases[strip][0] + ((u32)Flutter_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            uvs[2] = Flutter_tile_strip_u_bases[strip][1] + ((u32)Flutter_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            uvs[4] = Flutter_tile_strip_u_bases[strip][2] + ((u32)Flutter_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            uvs[6] = Flutter_tile_strip_u_bases[strip][3] + ((u32)Flutter_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)pair_info[2]), Flutter_tile_strip_rows[strip], (s32 *)uvs);
        }
        strip_count++;
    } while (strip_count < 5);
}

/* Runs the state handler of a stage record: calls the function that the table St1b_life_refill_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1b_dispatch_life_refill(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1b_life_refill_handlers[obj->f08])(obj);
}

/* f08 = 1. */
/* Sets the mode byte f08 to 1. */
void Stg_set_mode_1(StgRec *obj) {
    obj->f08 = 1;
}

/* Mode 1 of the life-refill event (f08 table St1b_life_refill_handlers): waits for scene flag 0x60C, then mode 2 from step 0. */
void Stg_life_refill_wait_flag(StgRec *rec) {
    if (Sce_flag_test(0x60CU) != 0) {
        rec->f08 = 2;
        rec->f09 = 0;
    }
}

void Player_change_life(s32, s32);
s32 Moji_start_slot_message(s32, u32, s32);
extern u32 D_8008CE04;
extern u32 D_8008CE3C;

/* Mode 2 of the life-refill event (f08 table St1b_life_refill_handlers): takes the player into a scripted state (kind 3), plays its animations
 * 0x30, 0x36 and 0x35 around two messages (Moji_start_slot_message, sound 0x13F) and refills its life to life_max
 * (Player_change_life); when the text ends hands the player back, returns to mode 1 and clears scene flag 0x60C. */
void Stg_life_refill_run(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09 += 1;
        }
        return;
    case 1:
        pl->f448 = 0x30;
        rec->f09 += 1;
        return;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f448 = 0x36;
            Moji_start_slot_message(0, D_8008CE04, -1);
            Sound_queue_command(0x13F, 0, 0);
            rec->f09 += 1;
        }
        return;
    case 3:
        if (pl->fA7 < 0) {
            Player_change_life(pl->life_max, 0);
            rec->f09 += 1;
        }
        return;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f448 = 0x35;
            rec->f09 += 1;
        }
        return;
    case 5:
        if (!(D_80098A58 & 0x08000000) && pl->fA7 < 0) {
            rec->f09 += 1;
        }
        return;
    case 6:
        if (Camera_is_blending() == 0) {
            Actor_work_clear(Player_work);
            pl->f00 |= 2;
            pl->f184 = 0;
            rec->f08 = 1;
            rec->f09 = 0;
            Sce_flag_clear(0x60CU);
        }
        return;
    default:
        return;
    }
}

#include "stgreq_ids.h"
extern u32 Flutter_stage16_exit_flags[];
extern s16 Fade_timer;
extern u8 D_80098788;
extern u8 D_800B526D[];
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Switch on f08. 0: if Sce_flag_test(Flutter_stage16_exit_flags[f03]) != 0: D_800B526D[0] |= 0x40, f08++. 1: if D_80098A58 mask 0x08000000 is clear: Fade_start_task(0xA); Sound_request_mix_fade(0x10); f08++. 2: if Fade_timer == 0 and D_80098788 == 0: D_800C356C = 2; Stage_request_stage = 0x16; D_800C3560, D_800C3562, D_800C3564, D_800C356A and D_800C356D = 0; D_800C3570 and D_800C3571 = 0xFF; Stage_request_entry = 2 if f03 == 0 else 0; Pool_defer_classC0_free(rec). */
/* A stage exit (named m7-stgapply43 r1; the owning actor is still unidentified): once the scene flag is set it sets bit 0x40 of the
 * player's fBD, calls Fade_start_task(0xA) and Sound_request_mix_fade(0x10), and when Fade_timer and D_80098788 are 0 it requests stage 0x16,
 * entry 2 when f03 is 0 else entry 0 (Stage_request_stage stage, Stage_request_entry entry), then calls Pool_defer_classC0_free(rec). */
void Stg_step_exit_to_stage16_on_scene_flag(ObjHdr *header) {
    StgRec *rec = (StgRec *)header;

    switch (rec->f08) {
    case 0:
        if (Sce_flag_test(Flutter_stage16_exit_flags[rec->f03]) != 0) {
            D_800B526D[0] |= 0x40;
            rec->f08++;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Fade_start_task(0xA);
            Sound_request_mix_fade(0x10);
            rec->f08++;
        }
        break;
    case 2:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            D_800C356C = 2;
            Stage_request_stage = 0x16;
            /* Carry Q1 (user 2026-11-11): rec may alias the camera globals. The asm
             * loads f03 before the clears; a later byte load cannot move above them. */
            Stage_request_entry = (rec->f03 == 0) * 2;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 0xFF;
            Pool_defer_classC0_free((u8 *)rec);
        }
        break;
    }
}
