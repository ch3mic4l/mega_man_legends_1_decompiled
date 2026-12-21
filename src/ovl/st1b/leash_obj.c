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

s32 Stg_talk_npc_wait_select_b(StgRec *);

/* The talk object's step, the only f08 state (Flutter_talk_object_states[0]); same family as st03 Stg_talk_object_step. On f09: the set-up,
 * the wait for the player's pick (Stg_talk_npc_wait_select_b), message f0C posted once the camera is idle (Player_post_request), the camera
 * restored, then the player released (flag 0x1FF cleared, or back to 0). Every pass Hit_queue_test(rec, 1, -1, 0) queues a hit
 * test when f00 bit 0 or 1 is set. */
void Stg_talk_object_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->f09) {
    case 0:
        Stg_actor_init_on_floor(obj);
        obj->f09++;
        break;
    case 1:
        if (Stg_talk_npc_wait_select_b(obj) != 0) {
            obj->f09++;
        }
        break;
    case 2:
        if (Camera_is_blending() == 0) {
            Player_post_request((s32)PS1_A(&obj->pos), 5, 0, obj->f0C);
            obj->f09++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            obj->f09++;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            if ((u8)D_80098A58 == 0) {
                obj->f09++;
                *(u8 *)&D_800989FC = 0; /* byte store: the original writes one byte of the word */
                Sce_flag_clear(0x1FF);
            } else {
                pl->fBD &= 0xBF;
                obj->f09 = 0;
            }
            pl->f00 |= 2;
        }
        break;
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0);
}

/* Set-up step 0 of Stg_talk_object_step: clears the rotation (f54, f58), registers the record in the stage bank
 * (Table_lookup_entry_stage), sets scale 0x200 and colour 0x4210, puts pos.y on the floor (Record_height_probe, f20 = y << 16), points
 * f10 at St1b_floor_actor_reach_box and starts animation 3 with state 0. Same family as st03 Stg_actor_init_on_floor. */
void Stg_actor_init_on_floor(StgRec *obj) {
    s32 pos_y;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x80;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    pos_y = Record_height_probe((u8 *)obj);
    obj->pos.y = pos_y;
    obj->f20 = (s32)((u32)pos_y << 0x10);
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = (s32)PS1_A(St1b_floor_actor_reach_box);
    Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
    obj->state = 0;
}

/* The Stg_talk_npc_wait_select family (same asm, tools/families.py --extent; m7-extfam3 r1): also st03, st04, st05, st06, st08, st0a, st0c, st10, st11, st12 and st1b's own Stg_talk_npc_wait_select. The second copy in st1b (the suffix rule, docs/naming.md), with its own camera target St1b_second_talk_camera_target. */
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
s32 Stg_talk_npc_wait_select_b(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(obj)) {
        pos = (SVECTOR *)&obj->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        obj->f64 = ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St1b_second_talk_camera_target[0] = obj->f180[0].vx;
        St1b_second_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St1b_second_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St1b_second_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* Copies pos, fix and rot to pos2, fix2 and rot2; calls St1b_leash_obj_handlers[f08](rec). If f00 mask 0x02 is set: Shadow_queue_actor(rec, 0xC, 0x200, 0). If f0B != 0: Actor_anim_tick_b(rec); else f0B++.
 * The leashed object's per-frame wrapper (entry of Flutter_pool_20_kind_4E_subhandlers): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St1b_leash_obj_handlers[((StgRec *)h)->f08])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0xC, 0x200, 0);
    }
    if (((StgRec *)h)->f0B != 0) {
        Actor_anim_tick_b((StgRec *)h);
    } else {
        ((StgRec *)h)->f0B++;
    }
}

/* Starts the leash object at its ground-relative height and saves that position as home. */
void Stg_leash_obj_init(StgRec *rec) {
    s32 ground_y;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x80;
    rec->f00 |= 2;
    rec->f66 = (rand() & 0xF) - 8;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x01800180;
    STG_SET_SCALEZ_COLOUR(rec, 0x180, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ground_y = Record_height_probe((u8 *)rec) - 0x64;
    rec->pos.y = ground_y;
    rec->f20 = (u32)(s32)ground_y << 0x10;
    ((StgLeashRec *)rec)->home = rec->pos;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->vel_x = 0x10;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->sub.f4 = (rand() & 0x7F) | 1;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08 = 1;
    rec->f0B = 0;
}

/* f56 = (f56 + f66) & 0xFFF; if --sub.f4 == 0: f08 = 3, f09 = 0. Then Stg_leash_obj_hover(rec).
 * Slot 1 of the leashed object's state table St1b_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *obj) {
    obj->f56 = ((u16)obj->f56 + (u16)obj->f66) & 0xFFF;
    if (--obj->sub.f4 == 0) {
        obj->f08 = 3;
        obj->f09 = 0;
    }
    Stg_leash_obj_hover(obj);
}

/* d = Math_distance_3s16_rec(rec pos, the point at +0x364) >> 7, stored in the word at +0x350. Switch on f09.
 0: if d >= f0D (unsigned compare) and f0D != 0: f09++; otherwise reset.
 1: f56 = (f56 + Bearing_step_yaw(rec pos, the point at +0x364, f56, f64)) & 0xFFF; if d >= 2 (unsigned) stay; otherwise reset.
 Reset: Stg_leash_obj_pick_wander(rec), f08 = 1, f09 = 0. Then Stg_leash_obj_hover(rec).
 * Slot 3 of the leashed object's state table St1b_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *obj) {
    s32 distance;
    s32 threshold;
    /* NEEDED (formlint plain variants): local step: u8 -> u32: 7 differing lines, size 224 -> 220
     * B. local step: u8 -> s32: 7 differing lines, size 224 -> 220 B.
     */
    u8 step;

    distance = Math_distance_3s16_rec((u8 *)&obj->pos, (u8 *)&((StgLeashRec *)obj)->home) >> 7;
    ((StgLeashRec *)obj)->home_dist = distance;
    step = obj->f09;
    switch (step) {
    case 0:
        threshold = obj->f0D;
        if (((u32)distance >= (u32)threshold) && (threshold != 0)) {
            obj->f09 = step + 1;
            break;
        }
        goto reset_state;
    case 1:
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&((StgLeashRec *)obj)->home, obj->f56, obj->f64)) & 0xFFF;
        if ((u32)((StgLeashRec *)obj)->home_dist >= 2U) {
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(obj);
        obj->f08 = 1;
        obj->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(obj);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_leash_obj_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u16 St1b_ground_height_jitter[];

/* A stage object keeps near the ground height Record_height_probe returns for it: it moves by its own step (f44, f46), and when Map_test_point_outside says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g: more than 0x64 above it, y drops to the ground plus a jitter
 * (0..7 table entries from the scratchpad's random halfword) less 0x64 and the step f46 is -0x10; more than 0x190 below it, y rises to the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *obj) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
    if (Map_test_point_outside(&obj->pos) != 0) {
        Pool_defer_class20_free((u8 *)obj);
        return;
    }
    ground = Record_height_probe((u8 *)obj);
    g = ground;
    jit = St1b_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = obj->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        obj->pos.y = ground + (jit - lim);
        obj->vel_y = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        obj->pos.y = ground + (jit - lim);
        obj->vel_y = 0x10;
        return;
    }
    obj->pos.y = y + jit;
}

/* sub.f4 = (rand() & 0x7F) | 1; f46 = (rand() & 0xF) + 8; f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *obj) {
    obj->sub.f4 = (rand() & 0x7F) | 1;
    obj->vel_y = (rand() & 0xF) + 8;
    obj->f66 = (rand() & 0xF) - 8;
}

/* Copies pos, fix and rot to pos2, fix2 and rot2; fAD = fAC; calls St1b_walker_handlers[f08](rec). If f0B != 0: Actor_anim_tick_b(rec); else f0B++. If f00 mask 0x02 is set: Shadow_queue_actor(rec, 0x30, 0x200, 0). If f08 != 7: Hit_queue_test(rec, 2, -1, 0). If f08 == 1: pos is copied to +0x35C and the halfword at +0x35E -= 0x1E. Finally the word at +0x354 = 0.
 * The walker's per-frame wrapper (the one entry of its kind table): runs its eight-entry state table St1b_walker_handlers (slot 0 Stg_walker_init, slot 1 Stg_walker_step, slot 4 Stg_intro_step). */
void Stg_walker_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgSubTail *t;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->prev_anim_id = obj->anim_id;
    PS1_FN(StgFn, St1b_walker_handlers[obj->f08])(obj);
    t = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f0B != 0) {
        Actor_anim_tick_b(obj);
    } else {
        obj->f0B++;
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if (obj->f08 != 7) {
        Hit_queue_test((u8 *)obj, 2, -1, 0);
    }
    if (obj->f08 == 1) {
        *(StgPos *)((u8 *)t + 0x14) = ((StgMove *)obj)->pos; /* PS1-layout */
        t->f16 -= 0x1E;
    }
    t->fC = 0;
}

/* Init: f54, f56, f58 = 0; f64 = 0x40; f00 |= 2; Table_lookup_entry_stage(rec, NULL); v = St1b_scale_by_f0E[f0E]; f15E = 0x4210; f78 = St1b_walker_collision_bounds; f15C, the halfword at +0x15A and the low halfword of f158 = v; pos.y = Record_height_probe(rec), f20 = pos.y << 16; pos is copied to +0x36C; f10 = St1b_walker_reach_box; f6E, fB0, fB2, f44, f46, f48, f74, f0E, f0F, f08, f09, state, f0B, sub.flags = 0; the words at f354.x and f354.z = 0; the word at +0x350 = 0x7FFFFFFF.
 Then switch on f03. 1: Actor_anim_select_yaw_pose(rec, 3, 0), f08 = 3. 2: Actor_anim_select_yaw_pose(rec, 2, 0), f08 = 7, f00 &= 0xFD. Otherwise (0 and default): Actor_anim_select_yaw_pose(rec, 1, 0), f08 = 1.
 * Slot 0 of the walking object's two-entry handler table St1b_walker_handlers. */
void Stg_walker_init(StgRec *obj) {
    u32 packed_value;

    obj->rot_x = 0;
    obj->f56 = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    packed_value = St1b_scale_by_f0E[*(s8 *)&obj->f0E];
    /* matching form: f15E, f78, then f15C/0x15A/0x158 descending (normalizing this block changes six lines) */
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(St1b_walker_collision_bounds);
    obj->f15C = packed_value;
    *(u16 *)((u8 *)obj + 0x15A) = packed_value; /* PS1-layout */
    *(u16 *)&obj->scale_xy = packed_value;
    obj->pos.y = Record_height_probe((u8 *)obj);
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    *(StgPos *)((u8 *)obj + 0x36C) = obj->pos; /* PS1-layout */
    obj->f10 = PS1_A(St1b_walker_reach_box);
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->vel_x = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f74 = 0;
    obj->f0E = 0;
    obj->f0F = 0;
    obj->f08 = 0;
    obj->f09 = 0;
    obj->state = 0;
    obj->f0B = 0;
    obj->sub.flags = 0;
    STG_SET_HALF_PAIR(obj->f354.x, obj->f354.y, 0, 0);
    STG_SET_HALF_PAIR(obj->f354.z, obj->f354.w, 0, 0);
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0xffff, 0x7fff);
    switch (obj->f03) {
    case 0: /* its own label on the default arm (matching form: gives the extra "kind < 2" test) */
    default:
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        obj->f08 = 1;
        return;
    case 1:
        Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
        obj->f08 = 3;
        return;
    case 2:
        Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
        obj->f08 = 7;
        obj->f00 &= 0xFD;
        return;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1b_defer_record_3C0_free_79A0(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}
