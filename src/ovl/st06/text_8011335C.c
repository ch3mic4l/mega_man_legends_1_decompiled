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
s32 St06_talk_npc_13_wait_select(StgRec *);

/* State handler (f08) of a scripted actor, the twin of St06_step_talk_npc_message_14 and sibling of Stg_talk_npc_step: 0 sets the record up (St06_talk_npc_13_setup), 1 waits for St06_talk_npc_13_wait_select, 2 turns the actor
 * toward the player and, when the turn is done and the window is idle, asks for window 0x13 and sets fAC to 8, 3 waits for the window to close and restores the
 * camera, 4 gives the player back (bit 0x80 of fBD cleared, flag 2 set) and returns to state 1. Every state ends with Hit_queue_test(actor, 1, -1, 0). */
void St06_step_talk_npc_message_13(StgRec *actor) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (actor->f08) {
    case 0:
        St06_talk_npc_13_setup(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (St06_talk_npc_13_wait_select(actor) != 0) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x13);
                actor->anim_id = 8;
                actor->f08 = actor->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0x7F;
            pl->f00 |= 2;
            actor->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)actor, 1, -1, 0U);
}

extern s32 St06_npc_14_talk_camera_target[4];

/* State 0 of St06_step_talk_npc_message_13 (also run by St06_talk_npc_13_init_mode); St06_talk_npc_14_setup is the same function. */
/* Initialises the record: ORs 2 into f00, Table_lookup_entry_stage(record, NULL), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210,
 * f78 = 0, pos.y = Record_height_probe(record) and f20 = pos.y << 16, f10 = &St06_talk_npc_13_reach_box, f6E, fB0, fB2 and fAC = 0, fAD = 0xFF. */
void St06_talk_npc_13_setup(StgRec *r) {
    s32 py;

    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    py = Record_height_probe((u8 *)r);
    r->pos.y = py;
    r->f20 = (s32)((u32)py << 0x10);
    r->f10 = (s32)PS1_A(St06_talk_npc_13_reach_box);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->anim_id = 0;
    r->prev_anim_id = 0xFF;
}

extern s32 St06_npc_13_talk_camera_target[4];

/* State 1 of St06_step_talk_npc_message_13: Stg_talk_npc_wait_select with fBD bit 0x80 (not 0x40); St06_talk_npc_14_wait_select is the same function. */
/* Returns 1 when D_800B5334 equals this record's address, else 0. On a hit: f64 = |Bearing_step_yaw(pos, Player_work pos, f56, 0x800)| >> 3,
 * Player_work f184 = 0, Player_work f00 &= 0xFD, Player_work fBD |= 0x80, St06_npc_13_talk_camera_target = (f180[0].vx, f180[0].vy - 0x20, f180[0].vz),
 * Camera_move_start_scene_hold(St06_npc_13_talk_camera_target, 0x100, Bearing_between_svec(Player_work pos, pos) + 0x800, D_800A396C). */
s32 St06_talk_npc_13_wait_select(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(r)) {
        SVECTOR *pos = (SVECTOR *)&r->pos;
        SVECTOR *plpos = (SVECTOR *)&pl->pos;

        /* Matching form: the bearing call is repeated in each arm, as in the original; the sign test is not cached. */
        if ((s16)Bearing_step_yaw(pos, plpos, r->f56, 0x800) < 0) {
            turn = (u32)-(s16)Bearing_step_yaw(pos, plpos, r->f56, 0x800) >> 3;
        } else {
            turn = (s16)Bearing_step_yaw(pos, plpos, r->f56, 0x800) >> 3; /* matching: the (s16) casts of the turn (without them 6 differing lines, 304 -> 300 B) */
        }
        r->f64 = turn;
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        St06_npc_13_talk_camera_target[0] = r->f180[0].vx;
        St06_npc_13_talk_camera_target[1] = r->f180[0].vy - 0x20;
        St06_npc_13_talk_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St06_npc_13_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 St06_talk_npc_subtype_handlers[];

/* Per-frame handler: f15E = 0x4210; when mask 2 of f00 is set calls Shadow_queue_actor(record, 0x30, 0x200, 0); calls the handler
 * St06_talk_npc_subtype_handlers[f03](record); then Hit_queue_test(record, 3, -1, 0) when f09 is non-zero, else Hit_queue_test(record, 1, -1, 0). */
void Stg_talker_frame_update_1B78(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, St06_talk_npc_subtype_handlers[((StgRec *)h)->f03])(((StgRec *)h));
    /* Matching form: the call is repeated in each arm (a shared kind local puts the li/move in the other order). */
    if (((StgRec *)h)->f09 != 0) {
        Hit_queue_test((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        Hit_queue_test((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* Runs the state handler of a stage record: calls the function that the table St06_moving_talk_npc_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_moving_talk_npc(StgRec *obj) {
    PS1_FN(StgFn, St06_moving_talk_npc_handlers[obj->f08])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St06_facing_talk_npc_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_facing_talk_npc(StgRec *obj) {
    PS1_FN(StgFn, St06_facing_talk_npc_handlers[obj->f08])(obj);
}

/* Initialises the record: ORs 2 into f00, Table_lookup_entry_stage(record, NULL), f10 = &St06_moving_and_facing_talk_npc_reach_box, f158 = 0x01D701D7, the word at +0x15C =
 * 0x1D7, f15E = 0x4210, rot.x and rot.z = 0, fix = pos << 16 per axis, pos2, rot2 and fix2 = copies of pos, rot and fix, f78, f44,
 * f46, f48, f4C, f4E, f50 = 0, f09 = 0, f64 = 0x80, Actor_anim_select_yaw_pose(record, (s8)f0E, 0), f0D = 0, f08 += 1. */
void St06_init_moving_talk_npc(StgRec *r) {
    StgMove *m = (StgMove *)r;

    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f10 = PS1_A(St06_moving_and_facing_talk_npc_reach_box);
    r->scale_xy = 0x01D701D7;
    STG_SET_SCALEZ_COLOUR(r, 0x1D7, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    /* m->pos.x and m->pos.y are read again for pos2, not cached: a local changes 60 / 38 differing lines, 284 -> 280 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    r->f78 = 0;
    r->vel_x = 0;
    r->vel_y = 0;
    r->f15E = 0x4210;
    /* m->pos.z read again for pos2, not cached: a local changes 35 differing lines, 284 -> 280 B */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.y = m->pos.y;
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    r->vel_z = 0;
    r->accel_x = 0;
    r->accel_y = 0;
    r->f50 = 0;
    r->f09 = 0;
    r->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = r->f08 + 1;
}

/* When D_800B5334 equals this record's address: D_800B5334 = 0, Player_work f00 &= 0xFD, Player_work fBD |= 0x80, builds the vector
 * (f180[0].vx, f180[0].vy - 0x20, f180[0].vz), Camera_move_start_scene_hold(vector, 0x100, Bearing_between_svec(Player_work pos, pos) + 0x800,
 * D_800A396C), Actor_anim_select_yaw_pose(record, 1, 0), St06_talker_5418_player_bearing = Bearing_between_svec(pos, Player_work pos), f08 = 2. Else when f0D is 0:
 * Actor_anim_tick_b(record); else Actor_anim_select_yaw_pose(record, (s8)f0E, 0), f0D = 0. */
void Stg_talker_wait_select_5418(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        St06_talker_5418_player_bearing = Bearing_between_svec(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Actor_move_by_heading(record, f44, 0, 0). When f0D is 0: Actor_anim_tick_b(record). Else Actor_anim_select_yaw_pose(record, (s8)f0E, 0), f0D = 0. */
void Stg_move_forward_and_animate_d(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Same initialisation as St06_init_moving_talk_npc but without the f09 = 0 store: ORs 2 into f00, Table_lookup_entry_stage(record, NULL), f10 =
 * &St06_moving_and_facing_talk_npc_reach_box, f158 = 0x01D701D7, the word at +0x15C = 0x1D7, f15E = 0x4210, rot.x and rot.z = 0, fix = pos << 16 per axis, pos2, rot2
 * and fix2 = copies of pos, rot and fix, f78, f44, f46, f48, f4C, f4E, f50 = 0, f64 = 0x80, Actor_anim_select_yaw_pose(record, (s8)f0E, 0),
 * f0D = 0, f08 += 1. */
void St06_init_facing_talk_npc(StgRec *r) {
    StgMove *m = (StgMove *)r;

    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f10 = PS1_A(St06_moving_and_facing_talk_npc_reach_box);
    r->scale_xy = 0x01D701D7;
    STG_SET_SCALEZ_COLOUR(r, 0x1D7, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    r->f78 = 0;
    r->vel_x = 0;
    r->vel_y = 0;
    /* matching: m->pos.x/y/z are read twice (fix and pos2); caching them in locals changes 35-60 lines and shrinks 280 -> 276 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    r->f15E = 0x4210;
    /* matching: m->pos.z is read twice as well (cached in a local: 35 differing lines, 280 -> 276 B) */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    r->vel_z = 0;
    r->accel_x = 0;
    r->accel_y = 0;
    r->f50 = 0;
    r->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = r->f08 + 1;
}

/* t = Bearing_step_toward_angle(St06_talker_5418_player_bearing, f56, f64); f56 = (f56 + t) & 0xFFF. Once t is 0 and Camera_is_blending() is 0:
 * Player_post_request(record + 0x14, 1, 0, f0C), Actor_anim_select_yaw_pose(record, 8, 0), f09 = 1, f08 += 1. Else Actor_anim_tick_b(record). */
void St06_turn_to_player_then_post_request(StgRec *r) {
    s32 delta;

    delta = Bearing_step_toward_angle((s32) St06_talker_5418_player_bearing, (s32) r->f56, (s32) r->f64);
    r->f56 = ((u16) r->f56 + delta) & 0xFFF;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Player_post_request((s32)PS1_A((u8 *)r + 0x14), 1, 0, (s32) r->f0C); /* PS1-layout: the address of pos (+0x14) passed to Player_post_request as a byte pointer */
        Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
        r->f09 = 1;
        r->f08 += 1;
        return;
    }
    Actor_anim_tick_b(r);
}

/* When D_800987B0[0] is 0: Camera_move_end_scene_restore(), Actor_anim_select_yaw_pose(record, 1, 0), f08 += 1. Else Actor_anim_tick_b(record). */
void Stg_talker_wait_request_done_5424(StgRec *r) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    Actor_anim_tick_b(r);
}

/* t = Bearing_step_toward_angle(f5E, f56, f64); f56 = (f56 + t) & 0xFFF. When t is 0 and Camera_is_blending() is 0: Actor_anim_select_yaw_pose(record, 0, 0),
 * f09 = 0, D_800B526D &= 0x7F, Player_work f00 |= 2, f08 = 1. Else Actor_anim_tick_b(record). */
void Stg_talker_turn_back_release_5424(StgRec *r) {
    s32 delta;
    PL_WORK *pl;

    delta = Bearing_step_toward_angle(r->prev_rot_y, r->f56, r->f64);
    r->f56 = ((u16)r->f56 + delta) & 0xFFF;
    pl = (PL_WORK *)Player_work;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        r->f08 = 1;
        return;
    }
    Actor_anim_tick_b(r);
}

extern u32 St06_grounded_scene_actor_states[];

/* An outer handler (ObjCall): the record is viewed in place; a StgRec * local copied from the parameter gives 12 differing lines, size 252 vs 240 B. */
/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler St06_grounded_scene_actor_states[f08], calls Shadow_queue_actor
 * with 0x30 and 0x200 when f00 bit 1 is set, and after the first frame (state 0, which only sets state to 1) calls
 * Actor_anim_tick_b each frame. */
void Stg_state_dispatch_frame_update_a(ObjHdr *obj) {
    StgMove *m = (StgMove *)obj;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, St06_grounded_scene_actor_states[((StgRec *)obj)->f08])((StgRec *)obj);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->state != 0) {
        Actor_anim_tick_b((StgRec *)obj);
        return;
    }
    ((StgRec *)obj)->state = ((StgRec *)obj)->state + 1;
}
