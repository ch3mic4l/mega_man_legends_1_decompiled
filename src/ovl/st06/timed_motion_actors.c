#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "movecheck.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
s32 St06_talk_npc_14_wait_select(StgRec *);

/* State handler (f08) of a scripted actor, the sibling of Stg_talk_npc_step: 0 sets the record up (St06_talk_npc_14_setup), 1 waits for St06_talk_npc_14_wait_select, 2 turns the actor
 * toward the player and, when the turn is done and the window is idle, asks for window 0x14 and sets fAC to 8, 3 waits for the window to close and restores the
 * camera, 4 gives the player back (bit 0x80 of fBD cleared, flag 2 set) and returns to state 1. Every state ends with Hit_queue_test(actor, 1, -1, 0). */
void St06_step_talk_npc_message_14(StgRec *actor) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (actor->f08) {
    case 0:
        St06_talk_npc_14_setup(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (St06_talk_npc_14_wait_select(actor) != 0) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x14);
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

/* State 0 of St06_step_talk_npc_message_14 (also run by St06_talk_npc_14_init_mode); St06_talk_npc_13_setup is the same function. */
/* Initialises the record: ORs 2 into f00, Table_lookup_entry_stage(record, 0), f158 = 0x02000200, the word at +0x15C = 0x200,
 * f15E = 0x4210, f78 = 0, pos.y = Record_height_probe(record) with f20 (+0x20) = pos.y << 16, f10 (+0x10) = &St06_talk_npc_14_reach_box, f6E, fB0,
 * fB2 and fAC = 0, fAD = 0xFF. */
void St06_talk_npc_14_setup(StgRec *r) {
    s32 ypos;

    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    ypos = Record_height_probe((u8 *)r);
    r->pos.y = ypos;
    r->f20 = (s32)((u32)ypos << 0x10);
    r->f10 = (s32)PS1_A(St06_talk_npc_14_reach_box);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->anim_id = 0;
    r->prev_anim_id = 0xFF;
}

extern s32 St06_npc_14_talk_camera_target[4];
/* State 1 of St06_step_talk_npc_message_14: Stg_talk_npc_wait_select with fBD bit 0x80 (not 0x40); St06_talk_npc_13_wait_select is the same function. */
/* Returns 1 when D_800B5334 equals the record's address, else 0. On 1: f64 (+0x64) = |Bearing_step_yaw(pos, Player_work pos,
 * f56, 0x800)| / 8, the player's f184 = 0, mask 0x02 of its f00 cleared and 0x80 ORed into its byte +0xBD,
 * St06_npc_14_talk_camera_target = (f180[0].vx, f180[0].vy - 0x20, f180[0].vz) and
 * Camera_move_start_scene_hold(St06_npc_14_talk_camera_target, 0x100, Bearing_between_svec(Player_work pos, pos) + 0x800, D_800A396C). */
s32 St06_talk_npc_14_wait_select(StgRec *r) {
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
        St06_npc_14_talk_camera_target[0] = r->f180[0].vx;
        St06_npc_14_talk_camera_target[1] = r->f180[0].vy - 0x20;
        St06_npc_14_talk_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St06_npc_14_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

void Actor_pose_build_yaw(u8 *);
s32 St06_actor_append_near_object_a(StgRec *);
extern u32 St06_timed_motion_actor_handlers[];

/* Copies fAC to fAD, 8 bytes from pos to +0x2C, 16 bytes from +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C; f15E = 0x4210,
 * f32E = rand(); calls the handler St06_timed_motion_actor_handlers[f08] (f08 at +0x08). When mask 0x10 of f32C is set: calls
 * Actor_anim_select_no_yaw_pose(record, fAC, 0) if fAC differs from fAD, else Actor_anim_step_pose(record); unless f08 == 4 it moves f38 and f3A of
 * the group at +0x328 (+/- the signed byte at +0x365 * 0x28 when mask 0x100 of the group's f04 is set, else both by f44 / 2, mask
 * 0xFFF) and stores them to scratchpad 0x150 and 0x158; then Actor_pose_build_yaw(record). Otherwise Actor_anim_select_yaw_pose(record, fAC, fA4).
 * When mask 8 of the group's f04 is set calls St06_actor_append_near_object_a(record). Ends with Shadow_queue_at_ground(&f180[0], 0xC0, 0x200, 0). */
void St06_step_timed_motion_actor(ObjHdr *h) {
    StgGrp328 *grp;
    u8 anim; /* matching: narrow local; s32/u32 changes 2 lines (fAD != anim compares the byte as the original does) */

    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    *(Bytes8 *)((u8 *)h + 0x2C) = *(Bytes8 *)&((StgRec *)h)->pos; /* PS1-layout */
    *(Quad4 *)((u8 *)h + 0x34) = *(Quad4 *)((u8 *)h + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)h + 0x5C) = *(Bytes8 *)((u8 *)h + 0x54); /* PS1-layout */
    ((StgRec *)h)->f15E = 0x4210;
    ((StgRec *)h)->f32E = rand();
    PS1_FN(StgFn, St06_timed_motion_actor_handlers[((StgRec *)h)->f08])((StgRec *)h);
    grp = &((StgDamageRec *)h)->group;
    if ((((StgRec *)h)->f32C & 0x10) != 0) {
        anim = ((StgRec *)h)->anim_id;
        if (((StgRec *)h)->prev_anim_id != anim) {
            Actor_anim_select_no_yaw_pose((u8 *)h, anim, 0);
        } else {
            Actor_anim_step_pose(h);
        }
        if (((StgRec *)h)->f08 != 4) {
            if ((grp->f04 & 0x100) != 0) {
                grp->f38 = (grp->f38 + ((StgSub328 *)grp)->turn_dir * 0x28) & 0xFFF;
                grp->f3A = (grp->f3A - ((StgSub328 *)grp)->turn_dir * 0x28) & 0xFFF;
            } else {
                /* matching: f44 is reread for each sum; caching it in a local changes 26 lines and grows the function from 520 to 524 bytes */
                grp->f38 = (grp->f38 + ((s16)*(u16 *)&((StgRec *)h)->vel_x >> 1)) & 0xFFF;
                grp->f3A = (grp->f3A + ((s16)*(u16 *)&((StgRec *)h)->vel_x >> 1)) & 0xFFF;
            }
            *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x150)) = grp->f38;
            *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x158)) = *(u16 *)((u8 *)grp + 0x3A); /* PS1-layout; matching: read through a raw cast, not grp->f3A (the field read is hoisted above the scratchpad store above it) */
        }
        Actor_pose_build_yaw((u8 *)h);
    } else {
        Actor_anim_select_yaw_pose((u8 *)h, (u8)((StgRec *)h)->anim_id, ((StgRec *)h)->fA4);
    }
    if ((grp->f04 & 8) != 0) {
        St06_actor_append_near_object_a((StgRec *)h);
    }
    PC_HOOK(key_part, 0);
    Shadow_queue_at_ground(&((StgRec *)h)->f180[0], 0xC0, 0x200, 0);
}

extern u8 St06_timed_motion_actor_collision_bounds[];

/* Clears motion and sets the actor health from its descriptor.
 * Its variant selects the health scale and its flags select the
 * first movement phase. */
void St06_init_timed_motion_actor(StgRec *rec) {
    s16 type_size;
    u8 mode_flags; /* NEEDED (formlint): the field's own type; s32 or u32 here: 1 differing line */

    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f32C = 0x5E;
    STG_SET_HALF_PAIR(rec->f330, rec->f332, 0, 0);
    STG_SET_HALF_PAIR(rec->f334, rec->f336, 0, 0);
    rec->f340 = 0;
    rec->f344 = 0;
    STG_SET_HALF_PAIR(rec->f354.x, rec->f354.y, 0, 0);
    rec->f362 = 0;
    rec->f360 = 0;
    /* f02 is read in both arms: caching it in a local changes 9 lines and shrinks the function from 308 to 304 bytes (formlint) */
    if (rec->f03 == 0) {
        rec->f6E = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 4;
    } else {
        rec->f6E = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 3;
    }
    rec->f78 = PS1_A(St06_timed_motion_actor_collision_bounds);
    /* NEEDED (formlint): f6E read once for fB0 and fB2; rereading it at each store: 13 differing lines, size 308 -> 316 B. */
    type_size = rec->f6E;
    rec->fB0 = type_size;
    rec->fB2 = type_size;
    mode_flags = rec->f0C;
    /* f09 = 0 is stored in each arm: one store after the if leaves the sb after the call arguments (4 lines differ) */
    if (mode_flags & 2) {
        rec->f08 = 4;
        rec->f09 = 0;
    } else if (mode_flags & 0x10) {
        rec->f08 = 3;
        rec->f09 = 0;
    } else {
        rec->f08 = 1;
        rec->f09 = 0;
    }
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f15E = 0x4210;
}

/* When mask 2 of f32C is set calls St06_apply_hit_damage_step_2(); calls the handler St06_f32C_request_actor_mode_handlers[f09] (f09 at +0x09); when mask 1 of f32C is
 * set calls Stg_select_actor_mode(record), clears the halfword over state and f0B and clears mask 1 of f32C; then
 * Hit_queue_test(record, 1, 0, 0x01000008) and f340 = 0. */
void St06_step_actor_modes_with_f32C_requests(StgRec *r) {
    u32 flags;

    if ((r->f32C & 2) != 0) {
        St06_apply_hit_damage_step_2(r);
    }
    PS1_FN(StgFn, St06_f32C_request_actor_mode_handlers[r->f09])(r);
    if ((r->f32C & 1) != 0) {
        Stg_select_actor_mode(r);
        flags = r->f32C;
        ((StgStateHw *)r)->state_f0B = 0;
        r->f32C = flags & 0xFFFE;
    }
    Hit_queue_test((u8 *)r, 1, 0, 0x01000008);
    r->f340 = 0;
}

void Stage_pickup_drop_first(void *, void *);
void Contact_clear_carry_links(s32 object_addr);

/* Switch on the state byte (+0x0A). 0: f330 = 0xF, fAC = 0xB when f09 is non-zero, next state. 1: decrements f330; every
 * fourth value calls Stg_fx_spawn_kind5_at_point(&f180[f330 >> 2]); at 0: Contact_clear_carry_links(record), Stage_pickup_drop_first(record, &f180), ORs 1 into
 * f0C and goes to the next state. */
void St06_step_timed_actor_pickup_drop(StgRec *r) {
    s32 st = r->state; /* signed: slti, not sltiu, in the original */

    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        r->f330 = 0xF;
        if (r->f09 != 0) {
            r->anim_id = 0xB;
        }
        r->state++;
        return;
    }
    r->f330--;
    if (!(r->f330 & 3)) {
        Stg_fx_spawn_kind5_at_point((StgPos *)&r->f180[r->f330 >> 2]);
    }
    if (r->f330 == 0) {
        Contact_clear_carry_links(PS1_A(r));
        Stage_pickup_drop_first(r, &r->f180);
        r->f0C |= 1;
        r->state++;
    }
}

void St06_copy_pose_from_linked_record(StgRec *);

/* Updates the actor by variant and advances the shared frame counter.
 * One variant walks across X, turns for a timed interval and resumes walking.
 * The next uses the alternate movement routine. Frame thresholds toggle the visibility bit. */
void St06_step_timed_actor_motion(StgRec *actor) {
    StgGrp328 *motion = &((StgDamageRec *)actor)->group;
    s32 frame;

    switch (actor->f0D) {
    case 0:
        actor->anim_id = 1;
        break;
    case 1:
        actor->anim_id = 1;
        switch (actor->state) {
        case 0:
            actor->vel_x = 0x80;
            Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
            if (actor->pos.x < 0) {
                actor->f330 = 0x80;
                actor->state = actor->state + 1;
            }
            break;
        case 1:
            actor->f56 = (actor->f56 + 0x10) & 0xFFF;
            *(u8 *)((u8 *)actor + 0x365) = 1; /* PS1-layout */
            /* matching: f330 is reread for the shift test (sll); caching it in a local changes 13 lines and shrinks the function from 464 to 460 bytes */
            actor->f330 = actor->f330 - 1;
            if (((u32)actor->f330 << 16) == 0) {
                actor->state = actor->state + 1;
            }
            break;
        case 2:
            actor->vel_x = 0x80;
            Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
            break;
        }
        if ((s16)motion->f0A == 0x3E8) {
            actor->f00 &= 0xFD;
        }
        break;
    case 2:
        St06_copy_pose_from_linked_record(actor);
        frame = actor->f332;
        if (frame == 0 || frame == 0x578) {
            actor->f00 &= 0xFD;
        }
        if ((s16)motion->f0A == 0x3E8) {
            actor->f00 |= 2;
        }
        break;
    case 3:
        actor->f00 &= 0xFD;
        break;
    }
    motion->f0A = motion->f0A + 1;
}

/* When mask 2 of f32C is set calls St06_apply_hit_damage_step_2(); calls the handler St06_follow_fall_land_mode_handlers[f09] (f09 at +0x09); f340 = 0. */
void St06_run_follow_fall_land_state(StgRec *r) {
    if (r->f32C & 2) {
        St06_apply_hit_damage_step_2(r);
    }
    PS1_FN(StgFn, St06_follow_fall_land_mode_handlers[r->f09])(r);
    r->f340 = 0;
}

/* Hold animation 0 while the delay counts down. Once it expires,
 * snap Y to the floor, synchronize fixed-point Y, and set the
 * mode-selection flags. */
void St06_step_actor_ground_snap_after_wait(StgRec *actor) {
    s32 floor_height;

    actor->anim_id = 0;
    if (actor->f330 != 0) {
        actor->f330 = actor->f330 - 1;
        return;
    }
    floor_height = Record_height_probe((u8 *)actor);
    actor->pos.y = floor_height;
    actor->f20 = (s32)((u32)floor_height << 0x10);
    actor->f32C = actor->f32C | 0x81;
}

/* Step of a stage object with the flag group at +0x328 (flags f04, timer f08, direction byte f3D): counts the animation timer at f332 down (sound 0xEA
 * when it runs out), turns the object by the direction byte and moves it by 0x100 (0x200 when f03 is set); the move ends (finished) on a tile hit, when the
 * position leaves the allowed box, or when the floor heights probed 0x6C to either side differ from the one saved at pos2.y (flag 0x80). Finishing restores pos/fix
 * from pos2/fix2 and clears the state. */
/* Turn and move the actor while the movement timer is active.
 * A tile hit, a position outside the movement area, or a floor mismatch
 * ends the move and restores the saved position and fixed-point position. */
void Stg_step_bounded_turning_move(StgRec *actor) {
    u8 finished = 0; /* matching form: a byte flag; an s32 local changes 17 listing lines and shrinks the function from 1028 to 1020 bytes */
    StgSub328 *move_state = (StgSub328 *)((u8 *)actor + 0x328); /* PS1-layout */
    s32 hit_word;
    s32 tile_row;
    StgPos probe;
    s16 floor_z; /* narrow (s16) floor heights: the original extends them at each use; s32 changes the registers */
    s16 floor_x;
    s16 floor_y;

    actor->anim_id = 1;
    if (actor->f332 == 0) {
        Sound_queue_command_at(0xEA, &actor->pos);
        actor->f332 = 9;
    } else {
        actor->f332 = actor->f332 - 1;
    }
    if (move_state->timer != 0) {
        move_state->timer = move_state->timer - 1;
        actor->f56 = (actor->f56 + move_state->turn_dir * 4) & 0xFFF;
        if (actor->f03 == 0) {
            actor->vel_x = 0x100;
        } else {
            actor->vel_x = 0x200;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        hit_word = Contact_probe_actor((u8 *)actor);
        if (hit_word != 0 && (tile_row = Stage_idx_hit_mask_hp(hit_word)) > 0) {
            finished = 1;
            move_state->flags |= 0x200;
        } else if (hit_word != 0 && tile_row == -1) {
            finished = 1;
            move_state->flags |= 0x1000;
        } else if ((u16)(actor->pos.x + 0x275F) >= 0x52C0) {
            finished = 1;
            move_state->flags |= 0x1000;
        } else if ((u16)(actor->pos.x + 0x1BFF) < 0x1000 && actor->pos.z >= 0xF61) {
            finished = 1;
            move_state->flags |= 0x1000;
        } else if ((u16)(actor->pos.x + 0x275F) < 0xB60 && actor->pos.z >= 0x401 && actor->pos.z - actor->pos.x >= 0x2B61) {
            finished = 1;
            move_state->flags |= 0x1000;
        } else if (move_state->flags & 0x80) {
            probe = actor->pos;
            if ((u16)(actor->f56 - 0x400) >= 0x800) {
                probe.z = probe.z - 0x6C;
            } else {
                probe.z = probe.z + 0x6C;
            }
            floor_z = Map_probe_floor((u8 *)&probe, NULL, actor->vel_y, actor->f01);
            /* matching form: the absolute value of the height difference is spelled out as a ?: so the two sign branches stay */
            if ((floor_z - ((StgMove *)actor)->pos2.y < 0 ? -(floor_z - ((StgMove *)actor)->pos2.y) : floor_z - ((StgMove *)actor)->pos2.y) > 0) {
                finished = 1;
                move_state->flags |= 0x1000;
            } else {
                probe = actor->pos;
                if ((u16)actor->f56 < 0x800) {
                    probe.x = probe.x - 0x6C;
                } else {
                    probe.x = probe.x + 0x6C;
                }
                floor_x = Map_probe_floor((u8 *)&probe, NULL, actor->vel_y, actor->f01);
                /* matching form: absolute value spelled out as a ?: (see above) */
                if ((floor_x - ((StgMove *)actor)->pos2.y < 0 ? -(floor_x - ((StgMove *)actor)->pos2.y) : floor_x - ((StgMove *)actor)->pos2.y) > 0) {
                    finished = 1;
                    move_state->flags |= 0x1000;
                } else if (finished == 0) { /* matching form: always true here, the original tests the flag again */
                    floor_y = floor_z;
                    if (floor_y > floor_x) {
                        floor_y = floor_x;
                    }
                    actor->pos.y = floor_y;
                    actor->f20 = (u32)floor_y << 16;
                }
            }
        }
    } else {
        actor->vel_x = 0;
        move_state->flags |= 1;
    }
    if (finished != 0) {
        ((St06Hit328 *)move_state)->step_count = 0;
        ((StgMove *)actor)->pos = ((StgMove *)actor)->pos2;
        ((StgMove *)actor)->fix = ((StgMove *)actor)->fix2;
        actor->vel_x = 0;
        actor->anim_id = 0;
        move_state->flags = (move_state->flags & 0xFFBF) | 1;
    }
}

/* fAC = 0. While f330 is non-zero: decrements it, f44 = 0 and f56 (+0x56) += the signed byte at +0x365 * 0x10 (mask 0xFFF),
 * then returns; once it is zero ORs 0x41 into f32C. */
void St06_step_timed_turn(StgRec *r) {

    r->anim_id = 0;
    if (r->f330 != 0) {
        r->f330 = r->f330 - 1;
        r->vel_x = 0;
        r->f56 = (r->f56 + (((StgSub328 *)&((StgDamageRec *)r)->group)->turn_dir * 0x10)) & 0xFFF;
        return;
    }
    r->f32C |= 0x41;
}

/* Uses an animation cue to step the actor forward and probe the terrain. Reports a hit and spawns
 * a contact spark, restores the actor's position, and switches to the recovery animation after a
 * miss or timeout. */
void Stg_step_city_hall_terrain_probe(StgRec *obj) {
    /* NEEDED (formlint): local `finished`: u8 -> u32: 9 differing lines, size 644 -> 640 B. */
    /* NEEDED (formlint): local `finished`: u8 -> s32: 9 differing lines, size 644 -> 640 B. */
    u8 finished = 0;
    St06Hit328 *hit_state = (St06Hit328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 hit_word;
    s32 tile_row;
    StgPos *spark_pos;
    /* NEEDED (formlint): local `countdown`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `countdown`: u16 -> s32: 1 differing line. */
    u16 countdown;

    if (obj->f0B == 0) {
        obj->f0B = 1;
        switch (obj->state) {
        case 0:
            obj->anim_id = 4;
            obj->f330 = 0x8D;
            obj->f332 = 0;
            return;
        case 1:
            if (obj->f332 & 1) {
                obj->anim_id = 5;
                return;
            }
            obj->anim_id = 6;
            return;
        }
    } else {
        switch (obj->state) {
        case 0:
            countdown = obj->f330 - 1;
            obj->f330 = countdown;
            if ((s32)((u32)countdown << 16) != 0) { /* matching form: the countdown halfword is tested by the shift, as the original does */
                if (obj->fA6 == 1) {
                    obj->f332 = obj->f332 + 1;
                    if (obj->f03 == 0) {
                        obj->vel_x = 0x100;
                    } else {
                        obj->vel_x = 0x200;
                    }
                    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
                    hit_word = Contact_probe_actor((u8 *)obj);
                    if (hit_word != 0) {
                        tile_row = Stage_idx_hit_mask_hp(hit_word);
                        if (D_800C4C48[0] == 0) {
                            Stage_idx_damage_hit_mask(hit_word, 5);
                            if (tile_row != 0) {
                                spark_pos = (StgPos *)&obj->f180[2];
                                if (!(hit_state->step_count & 1)) {
                                    spark_pos = (StgPos *)&obj->f180[4];
                                }
                                Stg_fx_spawn_kind5_at_point(spark_pos);
                                if (tile_row >= 6) {
                                    if ((s16)hit_state->step_count == 9) {
                                        hit_state->flags |= 0x400;
                                    }
                                } else {
                                    finished = 1;
                                }
                                Sound_queue_command_at(0xEC, &((StgMove *)obj)->pos);
                            } else {
                                finished = 1;
                            }
                        }
                    } else {
                        finished = 1;
                    }
                    ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
                    ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
                    obj->vel_x = 0;
                }
            } else {
                finished = 1;
            }
            if (finished != 0) {
                obj->f0B = 0;
                obj->state = obj->state + 1;
            }
            return;
        case 1:
            if (obj->fA7 == -1) {
                ((StgStateHw *)obj)->state_f0B = 0; /* PS1-layout: state and f0B cleared together */
                obj->f332 = 0;
                obj->f330 = 0;
                obj->f32C |= 0x801;
            }
            break;
        }
    }
}
