#include "common.h"
#include "ps1ptr.h"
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
#include "ovl/st06_decls.h"

/* State 0 of the scene actor whose state table is St06_grounded_scene_actor_states (step Stg_step_scene_walk_cues): registers the record in the stage
 * bank (Table_lookup_entry_stage), sets its scale and colour, puts it on the floor (Record_height_probe, pos.y and f20), points f78 at St06_grounded_scene_actor_collision_bounds,
 * clears its motion fields and enters state 1 with anim 2 (Actor_anim_select_yaw_pose). St06_init_grounded_scene_actor_b is the same code. */
void St06_init_grounded_scene_actor(StgRec *rec) {
    s32 height;
    /* Unused frame slot shared with sibling St06_init_grounded_scene_actor_b: 0x28-byte frame, sp+16..31 unused, s0 and ra saved at sp+32/36. */
    s32 pad[4];

    rec->f64 = 0x80;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = Record_height_probe((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 16;
    rec->f78 = PS1_A(St06_grounded_scene_actor_collision_bounds);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = 0;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
}

/* Wait for the first dialogue cue, then walk for a timed interval.
 * Resume at the second scene mark and walk until the release state.
 * Play the movement sounds on animation cues. */
void Stg_step_scene_walk_cues(StgRec *actor) {
    switch (actor->f09) {
    case 0:
        if (Fade_timer == 0) {
            Moji_start_stage_message(0, 0x12);
            actor->f09 = actor->f09 + 1;
            Sound_queue_command(0x16F, 0, 0);
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            actor->vel_x = 0x200;
            actor->f0C = -0x60;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 2:
        actor->f0C = actor->f0C - 1;
        if (actor->f0C == 0) {
            Scene_advance_script_record();
            actor->f0C = 3;
            actor->vel_x = 0;
            actor->f09 = actor->f09 + 1;
        }
        if (actor->fA6 != 0) {
            Sound_queue_command_at(0x112, &actor->pos);
            if (!(rand() & 3)) {
                Sound_queue_command_at(0x171, &actor->pos);
            }
        }
        /* fallthrough */
    case 3:
        if (D_800C4C51 == 2) {
            Moji_start_stage_message(0, 0x14);
            actor->pos.x = 0x1EA;
            actor->pos.y = -1;
            actor->pos.z = -0x1371;
            actor->vel_x = 0x140;
            actor->f0C = -0x22;
            actor->f56 = 0;
            actor->f1C = (u32)(s32)actor->pos.x << 0x10;
            /* store order kept for the match: f20 before f24, f09 last (cc1 interleaves the loads and the stores) */
            actor->f20 = (u32)(s32)actor->pos.y << 0x10;
            actor->f24 = (u32)(s32)actor->pos.z << 0x10;
            actor->f09++;
        }
        break;
    case 4:
        actor->f0C = actor->f0C - 1;
        if (actor->f0C == 0) {
            actor->f08 = 2;
            actor->f09 = 0;
        }
        if (actor->fA6 != 0) {
            Sound_queue_command(0x112, 0, 0);
            if (!(rand() & 3)) {
                Sound_queue_command(0x171, 0, 0);
            }
        }
        break;
    }
    Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St06_defer_record_3C0_free_40DC(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Per-frame handler. Copies pos to pos2, fix.x/y/z/w to fix2 and rot to rot2; calls the handler St06_grounded_scene_actor_b_states[f08](record, fix.w).
 * When mask 2 of f00 is set calls Shadow_queue_actor(record, 0x30, 0x200, 0). When state is non-zero calls Actor_anim_tick_b(record),
 * else state = 1. */
void Stg_state_dispatch_frame_update_b(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 fix_w;
    u8 st; /* NEEDED: the original increments the byte state in the branch delay slot; either word type changes 1 line. */

    ((StgMove *)((StgRec *)obj))->pos2 = ((StgMove *)((StgRec *)obj))->pos;
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    fix_w = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = fix_w;
    ((StgMove *)((StgRec *)obj))->rot2 = ((StgMove *)((StgRec *)obj))->rot;
    PS1_FN(StgFn3, St06_grounded_scene_actor_b_states[((StgRec *)obj)->f08])(((StgRec *)obj), fix_w);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)obj), 0x30, 0x200, 0);
    }
    st = ((StgRec *)obj)->state;
    if (st != 0) {
        Actor_anim_tick_b((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->state = st + 1;
}

/* The second copy of St06_init_grounded_scene_actor (suffix rule): state 0 of the scene actor table St06_grounded_scene_actor_b_states (step
 * Stg_step_scene_actor_reposition). It differs only in its f78 table, St06_grounded_scene_actor_b_collision_bounds (the same three words as St06_grounded_scene_actor_collision_bounds); the second
 * parameter, passed by the dispatcher, is unused. */
void St06_init_grounded_scene_actor_b(StgRec *rec, s32 unused) {
    s32 height;
    /* Unused frame slot shared with sibling St06_init_grounded_scene_actor: 0x28-byte frame, sp+16..31 unused, s0 and ra saved at sp+32/36. */
    s32 pad[4];

    rec->f64 = 0x80;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = Record_height_probe((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 16;
    rec->f78 = PS1_A(St06_grounded_scene_actor_b_collision_bounds);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = 0;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
}
