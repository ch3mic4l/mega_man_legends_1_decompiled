#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "nearobj.h"
extern u8 St17_scene_06_cue_3_spawn_record[];
extern u8 St17_scene_06_cue_2_spawn_record[];
extern u8 St17_scene_03_cue_3_spawn_record[];
void Actor_pose_build_yxz(u8 *rec);
void St17_step_cursor_effect_group(u8 *record_bytes);
void St17_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_fx_spawn_kind5_at_pos(void *motion_bytes);
void Pool_defer_classC0_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void St17_finish_entry_setup_idle(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St17_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St17_step_air_battle_area_00_idle(StgRec *unused_0);
void St17_step_air_battle_area_01_idle(StgRec *unused_0);
void St17_step_air_battle_area_02_idle(StgRec *unused_0);
extern u32 St17_axis_motion_phases[];
void St17_dispatch_axis_motion_phase(ObjHdr *hdr);
void Stg_set_f89_low6(StgRec89 *obj, s32 value);
extern u32 St17_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *h);
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
extern u16 St17_table_roll_actor_angles[104];

/* Drives the actor's roll from St17_table_roll_actor_angles, then starts clip 8.
 * At animation frame 8, reinitializes the model and restarts the clip at frame 8. */
void St17_step_table_roll_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    u8 mode;
    s8 roll_index; /* a signed byte: the compares with 0x44 and 0x67 sign-extend it */

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    switch (actor->f08) {
    case 4:
        break;
    case 0:
        actor->f03 = 1;
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* the word store, then f15E on top: both stay for the match */
        actor->f15E = 0x4210;
        actor->prev_anim_id = 0xFF;
        actor->f78 = 0;
        actor->anim_id = 0;
        actor->f0C = 0;
        actor->f0D = 1;
        actor->f0E = 0x38;
        actor->f0F = 0;
        actor->f08++;
        /* fallthrough */
    case 1:
        /* f0E runs 0..0x67 (an index into the 104-entry table); the table lookup is written before the increment, which the asm reloads separately */
        actor->rot_z = St17_table_roll_actor_angles[(s8)actor->f0E] - 0x222;
        roll_index = actor->f0E + 1;
        actor->f0E = roll_index;
        if ((s8)actor->f0F < 2) {
            if (roll_index == 0x44) {
                actor->f0E = 0;
                actor->f0F++;
            }
        } else if (roll_index == 0x67) {
            actor->f08++;
        }
        break;
    case 2:
        actor->anim_id = 8;
        actor->f0C = 0;
        actor->f0D = 0;
        actor->f08++;
        break;
    case 3:
        if (actor->fA4 == 8) {
            actor->f03 = 0;
            Table_lookup_entry_stage((u8 *)actor, &actor->f03);
            actor->scale_xy = 0x02000200;
            STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* same word-then-halfword pair as in case 0 */
            actor->f15E = 0x4210;
            actor->f78 = 0;
            actor->anim_id = 8;
            actor->prev_anim_id = 0xFF;
            actor->f0C = 8;
            actor->f08++;
        }
        break;
    }
    mode = actor->anim_id;
    if (mode != actor->prev_anim_id) {
        if (actor->f0D == 0) {
            Actor_anim_select_yaw_pose((u8 *)actor, mode, actor->f0C);
            return;
        }
        Actor_anim_select_no_yaw_pose((u8 *)actor, mode, actor->f0C);
        Actor_pose_build_yxz((u8 *)actor);
        return;
    }
    if (actor->f0D == 0) {
        Actor_anim_tick_b(actor);
        return;
    }
    Actor_anim_step_pose(actor);
    Actor_pose_build_yxz((u8 *)actor);
}

extern u32 St17_timed_model_animation_phases[];

/* Runs the state handler of a stage record: calls the function that the table St17_timed_model_animation_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St17_dispatch_timed_model_animation_phase(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St17_timed_model_animation_phases[obj->f09])(obj);
}

/* f158 = 0x02000200, the word at f15C = 0x42100200, f00 |= 2, Table_lookup_entry_stage(rec, 0), Actor_anim_select_yaw_pose(rec, 1, 0), f09 += 1. */
void St17_init_timed_model_animation(StgRec *rec) {
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f00 = rec->f00 | 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    rec->f09 = rec->f09 + 1;
}

extern s32 D_800C4C58;

/* Selects model animation 2 at scene ticks 0x14 and 0x50 and
 * animation 3 at 0x64. Advances the current animation every tick. */
void St17_step_timed_model_animation(StgRec *actor) {
    switch (D_800C4C58) {
    case 0x14:
    case 0x50:
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
        break;
    case 0x64:
        Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
        break;
    }
    Actor_anim_tick_b(actor);
}

extern u32 St17_model_actor_states[];
extern u16 St17_model_actor_roll_angles[36];

/* The sub-record at 0x308 of the stage record. The chase helper uses
 * all 16 bytes at offsets 0x30 through 0x3F. */
typedef struct {
    u8 pad00[0x4];
    u16 flags;
    u16 random_bits;
    u16 near_value;
    s16 effect_ticks;
    s16 motion_index;
    s16 flight_ticks;
    s16 f10;
    s16 f12;
    s16 f14;
    s16 f16;
    s16 f18;
    s16 f1A;
    s16 f1C;
    s16 f1E;
    s16 f20;
    s16 f22;
    s16 f24;
    u8 pad26[0x2];
    u32 near_owner[2];
    u8 chase[0x10];
} Stg17Sub308;
PS1_LAYOUT(Stg17Sub308, 0x40);
STATIC_ASSERT(STG_OFF(Stg17Sub308, chase) == 0x30, stg17_sub308_chase_off);

/* Saves the actor pose and runs its work-block phase. Uses the resulting
 * clip and motion to update the model, then registers the first transformed
 * anchor in the near-object table. */
void St17_step_model_actor_and_register_near(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    Stg17Sub308 *work;
    s32 flags;
    /* NEEDED (formlint): widening motion_index changes 11 lines and shrinks the function by 4 B. */
    s16 motion_index;
    s32 tilt;
    s32 mode;

    actor->prev_anim_id = actor->anim_id;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->f15E = 0x4210;
    actor->f30E = rand();
    work = (Stg17Sub308 *)((u8 *)actor + 0x308); /* PS1-layout */
    PS1_FN(StgFn2, St17_model_actor_states[actor->f08])(actor, (s32 *)work);
    if ((u8)actor->anim_id == 0) {
        s32 lateral_step = actor->vel_x;

        if (lateral_step == 0) {
            motion_index = work->motion_index;
            if (motion_index == -1) {
                tilt = actor->rot_z;
                if (tilt != 0) {
                    /* the arithmetic re-reads f58 (tilt only picks the arm): with tilt in the arithmetic cc1 loads f58 twice and drops the reload after the store */
                    actor->rot_z = tilt > 0 ? actor->rot_z - 8 : actor->rot_z + 8;
                    if (actor->rot_z != 0) {
                        goto anim_done;
                    }
                }
                /* NEEDED (formlint): keep the flags read in each arm. Caching
                 * work->f06 changes 16 lines and shrinks the function by 16 B. */
                if (!(actor->f0D & 1)) {
                    mode = (work->random_bits >> 4) & 3;
                } else {
                    mode = ((work->random_bits >> 6) & 3) + 0x12;
                }
                work->motion_index = mode;
            } else {
                actor->rot_z = St17_model_actor_roll_angles[motion_index % 36];
                work->motion_index = (work->motion_index + 1) & 0x7FFF;
            }
        } else {
            /* f58 is read from memory each time, no local: a local copy costs an extra move in each arm */
            if (lateral_step < 0) {
                if (actor->rot_z >= -0x5F) {
                    actor->rot_z = actor->rot_z - 8;
                }
            } else {
                if (actor->rot_z < 0x60) {
                    actor->rot_z = actor->rot_z + 8;
                }
            }
            work->motion_index = -1;
        }
anim_done:
        if (actor->prev_anim_id != (u8)actor->anim_id) {
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        } else {
            Actor_anim_step_pose(actor);
        }
        Actor_pose_build_yxz((u8 *)actor);
    } else if (actor->prev_anim_id != (u8)actor->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
    } else {
        Actor_anim_tick_b(actor);
    }
    /* flags loaded into a local first: inline, the load of the flags halfword comes after the other arguments */
    flags = work->flags;
    Nearobj_append_single((u8 *)&actor->f180[0], 0xDC, 0, 0x8000, actor->f01, (u8 *)work->near_owner,
                  work->near_value | 0x05880000, 0x800000, (flags * 8) & 0x80);
    work->near_owner[0] = 0;
}

void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St17_model_actor_collision_bounds[];

/* Initializes the actor and its work block for the f08 dispatcher.
 * Loads the model and the initial values for f6E, fB0 and fB2 from the
 * stage-bank entry, then advances to phase 1. */
void St17_init_model_actor_work(StgRec *actor, s32 *state_words) {
    Stg17Sub308 *work = (Stg17Sub308 *)state_words;
    s32 scaled_value;

    work->flags = 0;
    work->flight_ticks = 0;
    work->f10 = 0;
    work->effect_ticks = 0;
    work->motion_index = -1;
    work->near_value = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA];
    work->f18 = 0;
    work->f16 = 0;
    work->f14 = 0;
    work->f12 = 0;
    work->f1A = 0;
    work->f1C = 0;
    work->f1E = 0;
    work->f24 = 0;
    work->f22 = 0;
    work->f20 = 0;
    work->near_owner[0] = 0;
    work->near_owner[1] = 0;
    Chase_init(work->chase, 0, 0);
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->prev_anim_id = 0xFF;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->anim_id = 0;
    actor->vel_z = 0;
    actor->vel_y = 0;
    actor->vel_x = 0;
    scaled_value = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xC] << 4;
    actor->f78 = PS1_A(St17_model_actor_collision_bounds);
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
    actor->f6E = scaled_value;
    actor->fB0 = scaled_value;
    actor->fB2 = scaled_value;
}

void St17_apply_hit_damage_and_flash(StgRec *, u8 *);
extern u32 St17_model_actor_phases[];

/* Selects the actor's clip from the work flags, then runs its current
 * motion phase. Consumes flag 1 to advance the actor's phase. */
void St17_step_model_actor_flags_and_phase(StgRec *actor, s32 *work_words) {
    Stg17Sub308 *work = (Stg17Sub308 *)work_words;
    u32 flags;
    u32 idle_flags; /* a separate local for case 0: one shared local takes v1 instead of a0 in case 1 */

    if (work->flags & 2) {
        St17_apply_hit_damage_and_flash(actor, (u8 *)work);
    }
    switch ((u8)actor->anim_id) {
    case 0:
        idle_flags = work->flags;
        if (idle_flags & 0x20) {
            actor->anim_id = 2;
        } else if (idle_flags & 4) {
            actor->anim_id = 1;
        }
        break;
    case 1:
        flags = work->flags;
        if (flags & 0x10) {
            work->flags = flags & 0xFFFB;
            actor->anim_id = 0;
        } else if (flags & 0x20) {
            actor->anim_id = 2;
        } else if (actor->fA7 == -1) {
            if (flags & 4) {
                actor->anim_id = 1;
                actor->prev_anim_id = 0xFF;
            } else {
                actor->anim_id = 0;
            }
        }
        break;
    case 2:
        if (actor->fA7 == -1) {
            actor->anim_id = 3;
        }
        break;
    }
    PS1_FN(StgFn2, St17_model_actor_phases[actor->f09])(actor, (s32 *)work);
    if (work->flags & 1) {
        /* f09 is read again by the switch: a cached local changes 31 lines (formlint) */
        switch (actor->f09) {
        case 0:
            actor->f09 = 1;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            break;
        case 1:
            actor->f08 = 2;
            actor->f09 = 0;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            break;
        default:
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            break;
        }
        work->flags = work->flags & 0xFFFE;
    }
}

void Pool_defer_class20_free(u8 *rec);

/* Sets bit (1 << f0C) of f0C of the record whose address is the word *sub, then Pool_defer_class20_free(rec). */
void St17_set_link_bit_and_release(StgRec *obj, s32 *link_words) {
    StgRec *linked_obj;
    s32 bit_index;

    linked_obj = PS1_P(StgRec, (u32)*link_words);
    bit_index = obj->f0C;
    linked_obj->f0C = linked_obj->f0C | ((u32)1 << bit_index);
    Pool_defer_class20_free((u8 *) obj);
}

s32 Chase_step_toward_player(void *chase, u8 *actor);
void St17_spawn_air_battle_part_effect_pair(void *, void *);
extern u32 St17_air_battle_part_states[];

/* Steps the air-battle part through St17_air_battle_part_states. While work +0x4 has mask
 * 0x08 set, runs the paired spawn helper every fourth tick. */
void St17_step_air_battle_part(StgRec *part, s32 *work_words) {
    Chase_step_toward_player(((Stg17Sub308 *)work_words)->chase, (u8 *)part);
    PS1_FN(StgFn2, St17_air_battle_part_states[part->state])(part, work_words);
    if ((u8)part->anim_id == 1) {
        ((Stg17Sub308 *)work_words)->flags &= 0xFFF7;
    }
    if (((Stg17Sub308 *)work_words)->flags & 8) {
        if (!(((Stg17Sub308 *)work_words)->effect_ticks & 3)) {
            St17_spawn_air_battle_part_effect_pair(part, work_words);
        }
        ((Stg17Sub308 *)work_words)->effect_ticks++;
        return;
    }
    ((Stg17Sub308 *)work_words)->effect_ticks = 0;
}

void Actor_move_by_heading(u8 *, s32, s32, s32);
u8 *Pool_take_small_effect(void);

/* Steps the model actor's flight and emits a kind 5/type 0x80 effect
 * on entry and at the flight boundary. Signals completion at the Y threshold. */
void St17_step_model_actor_flight(StgRec *actor, s32 *work_words) {
    Stg17Sub308 *work = (Stg17Sub308 *)work_words;
    StgFx *effect;
    s32 distance_x; /* s32: an s16 local adds a sign extension and a larger frame */

    switch (actor->state) {
    case 0:
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x80;
            effect->f3 = 0x41;
            effect->pos = actor->pos;
        }
        work->flight_ticks = 0;
        if (actor->pos.z < 0x400) {
            actor->vel_y = 0;
            /* the store is written in each arm: a shared local keeps the value in another register and delays the store */
            if (actor->pos.x < 0) {
                actor->vel_x = -0x100;
            } else {
                actor->vel_x = 0x100;
            }
            actor->vel_z = -0x80;
            actor->vel_y = 0;
            actor->state = 1;
            return;
        }
        work->flags |= 0x20;
        actor->vel_y = 0x80;
        actor->vel_z = -0x200;
        actor->vel_x = 0;
        actor->state = 2;
        return;
    case 1:
        Actor_move_by_heading((u8 *)actor, actor->vel_z, 0, actor->vel_x);
        distance_x = actor->pos.x;
        if (distance_x < 0) {
            distance_x = -distance_x;
        }
        if (distance_x >= 0x601 || actor->pos.z >= 0x400) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x80;
                effect->f3 = 0x41;
                effect->pos = actor->pos;
            }
            /* the same tail as the end of case 0, written again (the asm shares it by a jump; cc1 merges them) */
            work->flags |= 0x20;
            actor->vel_y = 0x80;
            actor->vel_z = -0x200;
            actor->vel_x = 0;
            actor->state = 2;
        }
        return;
    case 2:
        actor->vel_y += 4;
        if (work->flight_ticks == 0x3C) {
            actor->vel_z = -0x400;
        }
        work->flight_ticks++;
        Actor_move_by_heading((u8 *)actor, actor->vel_z, actor->vel_y, 0);
        if (actor->pos.y >= -0x7F) {
            work->flags |= 1;
        }
        break;
    }
}
