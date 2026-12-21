#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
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
/* State step of the record (St06_scene_flight_actor_handlers handler 1): bobs the height on the sine table, then moves it by the speed at +0x46 and settles at -0x4B0, each
 * phase advancing when the scene timer (scene +0x10) reaches its value in the scene phase (scene +0x09); counters is the counter block at +0x440. */
/* Bob the actor in place until the scene starts its ascent.
 * Use the scene phase and frame to schedule the forward motion.
 * Reduce the descent speed and settle at height -0x4B0. */
void Stg_step_scene_actor_flight(StgRec *actor, u8 *scene_p, u8 *counters) {
    StgRec *scene = (StgRec *)scene_p;
    StgTabRec *timing = (StgTabRec *)counters;
    s32 bob;

    switch (actor->f09) {
    case 0:
        actor->prev_anim_id = 0xFF;
        if (scene->f09 == 0 && scene->f10 == 0x5B) {
            actor->f09++;
        }
        break;
    case 1:
        /* the sine entry goes through a word local, narrowed again at the shift: the plain s16 expression gives lhu + sll/sra (20 differing lines, 828 B
         * instead of 824), an s16 or u16 local or a plain `bob >> 8` 19 lines */
        bob = D_800BBCF8[timing->f00 & 0x3F];
        actor->pos.y = timing->f02 + ((s16)bob >> 8);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        timing->f00++;
        if (scene->f09 == 1 && scene->f10 == 0x3C) {
            actor->vel_y = 4;
            timing->f00 = 0;
            actor->f09++;
        }
        break;
    case 2:
        actor->pos.y -= actor->vel_y;
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        if (timing->f00 < 6) {
            actor->vel_y += 2;
        } else if (timing->f00 >= 0x55) {
            actor->vel_y -= 2;
        }
        timing->f00++;
        if (scene->f10 == 0x78) {
            timing->f00 = 0;
            actor->f09++;
        }
        break;
    case 3:
        if (scene->f10 == 0x96) {
            timing->f00 = 0;
            actor->vel_x = 8;
            actor->f09++;
        }
        break;
    case 4:
        if (scene->f09 == 1 && scene->f10 > 0) {
            Actor_move_by_heading((u8 *)actor, (s16)((u32)actor->vel_x << 4), 0, 0);
            if (timing->f00 < 10) {
                actor->vel_x += 2;
            }
            timing->f00++;
        } else if (scene->f09 == 2 && scene->f10 == 1) {
            timing->f00 = 0;
            actor->f09++;
        }
        break;
    case 5:
        if (scene->f09 == 2) {
            if (scene->f10 > 0 && scene->f10 <= 20) {
                Actor_move_by_heading((u8 *)actor, 0x280, 0, 0);
                actor->pos.y -= 0x20;
            } else {
                Actor_move_by_heading((u8 *)actor, 0x380, 0, 0);
                actor->pos.y = -0x8C0;
            }
            actor->f20 = (u32)(s32)actor->pos.y << 16;
        } else if (scene->f09 == 3 && scene->f10 == 1) {
            actor->vel_y = 0x10;
            actor->f09++;
        }
        break;
    case 6:
        actor->pos.y += actor->vel_y;
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        if (actor->vel_y >= 9) {
            actor->vel_y -= 4;
        }
        if (actor->pos.y >= -0x4B0) {
            actor->pos.y = -0x4B0;
            actor->f09++;
        }
        break;
    }
}

extern u32 St06_flyer_handlers[];

typedef void StgU8Fn(u8 *); /* the St06_flyer_handlers handlers take the record as a byte pointer */

/* Calls the St06_flyer_handlers handler picked by f08 (+0x08) with the record, then zeroes the words at +0x458, +0x4A0 and +0x4B0. */
void St06_step_flyer_modes(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(StgU8Fn, St06_flyer_handlers[r->f08])((u8 *)h);
    *(u32 *)((u8 *)r + 0x458) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4A0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4B0) = 0; /* PS1-layout */
}

extern u8 St06_flyer_collision_bounds[];

void Chase_init(u8 *chase, u8 kind, u32 height_offset);
void Stg_update_flyer(u8 *);

/* Mode 0 of St06_flyer_handlers (St06_step_flyer_modes's table): sets up the flyer. Clears its motion words and the work fields at +0x440..+0x4CC,
 * sets the scale/colour words, f440 = 0x26, +0x4CC = Map_cell_tile(&St06_flyer_fixed_target), f6E/fB0/fB2 from byte +8 of its Stage_class_40_kind_table descriptor,
 * f78 = St06_flyer_collision_bounds and the modes f08 = 1 (Stg_update_flyer), f09 = 6; calls Table_lookup_entry_stage, Chase_init and Actor_anim_select_yaw_pose, then runs
 * mode 1, Stg_update_flyer, once. */
void St06_init_flyer_then_update(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    StgTail440 *tail = (StgTail440 *)((u8 *)obj + 0x440); /* PS1-layout: the flyer tail, from the record base */
    s32 desc_value;

    obj->f00 |= 2;
    Table_lookup_entry_stage(rec, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    obj->f440 = 0x26;
    *(u32 *)((u8 *)obj + 0x444) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x448) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x458) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x45C) = 0; /* PS1-layout */
    Chase_init((u8 *)obj + 0x468, 0, -0x60); /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x4A0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x4A4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x4B0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x4B4) = 0; /* PS1-layout */
    tail->hit_mask = 0;
    tail->cooldown = 0;
    tail->outside_timer = 0;
    tail->blocked_frames = 0;
    *(u16 *)((u8 *)obj + 0x4C2) = 0; /* PS1-layout */
    tail->f88 = 0;
    *(s32 *)((u8 *)obj + 0x4CC) = Map_cell_tile((s16 *)&St06_flyer_fixed_target); /* PS1-layout: the whole position, the callee reads point[0] and point[2] */
    desc_value = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[8] << 5; /* byte +8 of the descriptor */
    obj->f78 = PS1_A(St06_flyer_collision_bounds);
    obj->f08 = 1;
    obj->f10 = 0;
    obj->f09 = 6;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    obj->f6E = desc_value;
    obj->fB0 = desc_value;
    obj->fB2 = desc_value;
    Actor_anim_select_yaw_pose((u8 *)obj, 0, obj->f0C);
    Stg_update_flyer((u8 *)obj);
}
