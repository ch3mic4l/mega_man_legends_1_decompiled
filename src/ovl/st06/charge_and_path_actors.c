#include "common.h"
#include "nearobj.h"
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
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
/* Step machine on state (f0B marks a started step); each step sets fAC and f330, and the group timer at +0x328 ends it. Steps 0,
 * 2 and 3 move the actor with Actor_move_by_heading. Any hit (Contact_probe_actor) in step 2 restores pos, plays sound 0xEE and goes to step 3;
 * only when *D_800C4C48 is 0 does the hit also get Stage_idx_damage_hit_mask, plus the Stg_fx_spawn_kind5_at_point effect near f180 when Stage_idx_hit_mask_hp is
 * not 0. The last step sets mask 0x801 in the group's f04. */
/* Wind up and charge until the group timer expires or the actor hits a target.
 * Apply damage and feedback on contact, roll back the move and recoil before signalling completion. */
void Stg_step_charge_attack(StgRec *actor) {
    StgGrp328 *group;
    StgPos effect_pos;
    s32 show_hit_effect;
    s32 hit_target;
    u8 *sound_pos;

    group = &((StgDamageRec *)actor)->group;
    if (actor->f0B == 0) {
        actor->f0B = 1;
        switch (actor->state) {
        case 0:
            actor->anim_id = 7;
            actor->f330 = 0x44;
            return;
        case 1:
            actor->anim_id = 8;
            actor->f330 = 0xE;
            Sound_queue_command_at(0xED, &actor->pos);
            return;
        case 3:
            actor->anim_id = 9;
            actor->f330 = 0x1E;
            return;
        case 4:
            actor->anim_id = 0xA;
            actor->f330 = 0x14;
            return;
        }
    } else {
        actor->f330 = actor->f330 - 1;
        switch (actor->state) {
        case 0:
            if (group->f08 == 0) {
                actor->vel_x = 0;
                actor->f0B = 0;
                actor->state = actor->state + 1;
                return;
            }
            actor->vel_x = -0x90;
            Actor_move_by_heading((u8 *)actor, -0x90, 0, 0);
            if (Contact_probe_actor((u8 *)actor) != 0) {
                ((StgMove *)actor)->pos = ((StgMove *)actor)->pos2;
                ((StgMove *)actor)->fix = ((StgMove *)actor)->fix2;
            }
            break;
        case 1:
            if (group->f08 == 0) {
                actor->state = actor->state + 1;
                group->f08 = 0xF;
            }
            break;
        case 2:
            if (group->f08 == 0) {
                actor->f0B = 0;
                actor->vel_x = 0;
                actor->state = actor->state + 2;
                return;
            }
            actor->vel_x = 0x400;
            Actor_move_by_heading((u8 *)actor, 0x400, 0, 0);
            hit_target = Contact_probe_actor((u8 *)actor);
            if (hit_target != 0) {
                show_hit_effect = Stage_idx_hit_mask_hp(hit_target);
                if (*D_800C4C48 == 0) {
                    Stage_idx_damage_hit_mask(hit_target, 0xF);
                    if (show_hit_effect != 0) {
                        effect_pos = *(StgPos *)&actor->f180[0];
                        effect_pos.x = effect_pos.x - (rsin(actor->f56) >> 5);
                        effect_pos.z = effect_pos.z - (rcos(actor->f56) >> 5);
                        Stg_fx_spawn_kind5_at_point(&effect_pos);
                    }
                }
                ((StgMove *)actor)->pos = ((StgMove *)actor)->pos2;
                ((StgMove *)actor)->fix = ((StgMove *)actor)->fix2;
                sound_pos = (u8 *)&actor->pos;
                actor->vel_x = -0x80;
                actor->f0B = 0;
                actor->state = actor->state + 1;
                Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)sound_pos);
                Sound_queue_command_at(0xEE, (StgPos *)sound_pos);
                return;
            }
            break;
        case 3:
            if (group->f08 == 0) {
                actor->f0B = 0;
                actor->state = actor->state + 1;
            }
            if (actor->vel_x < 0) {
                actor->vel_x = actor->vel_x + 0x10;
            } else {
                ((StgMove *)actor)->pos = ((StgMove *)actor)->pos2;
                ((StgMove *)actor)->fix = ((StgMove *)actor)->fix2;
                actor->vel_x = 0;
            }
            Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
            return;
        case 4:
            if (group->f08 == 0) {
                STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
                group->f04 |= 0x801;
            }
            break;
        }
    }
}

/* fAC = 0. While f330 is non-zero: decrements it and f56 (+0x56) += the signed byte at +0x365 * 0x10 (no mask; raw: the compiler folds it to r+0x365, so the group's f3D has no reader here); once it is 0
 * ORs 0x801 into f04 of the group at +0x328. */
void St06_step_timed_turn_then_flag_linked(StgRec *r) {
    s32 done;
    StgSub328 *sub;

    done = 0;
    sub = (StgSub328 *)((u8 *)r + 0x328); /* PS1-layout */
    r->anim_id = 0;
    if (r->f330 != 0) {
        r->f330 = r->f330 - 1;
        r->f56 = (u16)r->f56 + (*(s8 *)((u8 *)r + 0x365) * 0x10); /* PS1-layout */
    } else {
        done = 1;
    }
    if (done & 0xFF) { /* matching: the mask on the flag; testing done directly changes two lines and shrinks the function by 4 bytes */
        sub->flags |= 0x801;
    }
}

/* State 0: state = 1, fAC = 1, f366 = 0x200, the halfword at +0x368 = -0x301, f36A = 0x1400. Later calls: turn f56 (+0x56)
 * towards the target at +0x366 by Bearing_step_yaw(pos, +0x366, f56, 0x10) (mask 0xFFF) and, once that returns 0, OR 1 into f32C. */
void St06_step_turn_toward_fixed_point(StgRec *r) {
    s32 delta;

    if (r->state == 0) {
        r->state = 1;
        r->anim_id = 1;
        r->f366 = 0x200;
        *(s16 *)&r->f368 = -0x301; /* PS1-layout */
        STG_SET_BYTE_PAIR(r->f36A, r->f36B, 0, 0x14);
        return;
    }
    delta = Bearing_step_yaw((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)((u8 *)r + 0x366), /* PS1-layout */ r->f56, 0x10);
    r->f56 = (r->f56 + delta) & 0xFFF;
    if (((u32)delta << 16) == 0) {
        r->f32C |= 1;
    }
}

/* Copies pos, f1C, f20, f24, f56 and f44 from the record whose address is the word at +0x328 (read through PS1_P); then
 * f46 = 0, fAC = 0, clears mask 8 of f32C. */
void St06_copy_pose_from_linked_record(StgRec *r) {
    StgRec *src;
    s16 f44; /* formlint: local `f44`: s16 -> s32 would give 1 differing line */

    src = PS1_P(StgRec, *(u32 *)((u8 *)r + 0x328)); /* PS1-layout */
    r->pos.x = src->pos.x;
    r->pos.y = src->pos.y;
    r->pos.z = src->pos.z;
    r->f1C = src->f1C;
    r->f20 = src->f20;
    r->f24 = src->f24;
    r->f56 = src->f56;
    f44 = src->vel_x; /* read early, stored last, as the original orders it */
    r->vel_y = 0;
    r->anim_id = 0;
    r->f32C &= 0xFFF7;
    r->vel_x = f44;
}

/* Holds the falling pose briefly, then accelerates toward the floor.
 * Clamps to the height from Record_height_probe and plays the landing sound and effect.
 * On animation completion, selects the next actor mode from the bit in f0C. */
void St06_step_actor_landing(StgRec *rec) {
    s16 floor; /* narrow: widening it to s32 changes 10 lines and shrinks the function from 400 to 392 bytes */
    u8 *pos;

    switch (rec->f0B) {
    case 0:
        rec->anim_id = 2;
        rec->f330 = 5;
        rec->vel_y = 0;
        rec->f32C |= 8;
        rec->f0B++;
        return;
    case 1:
        rec->anim_id = 2;
        if (rec->f330 != 0) {
            rec->f330 = rec->f330 - 1;
        } else {
            rec->vel_y = rec->vel_y + 0x30;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
        floor = Record_height_probe((u8 *)rec);
        if (floor < rec->pos.y) {
            pos = (u8 *)&rec->pos;
            rec->f20 = (u32)floor << 16;
            rec->pos.y = floor;
            rec->anim_id = 3;
            rec->vel_y = 0;
            rec->vel_x = 0;
            rec->f0B = rec->f0B + 1;
            Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)pos);
            Sound_queue_command_at(0xEF, (StgPos *)pos);
        }
        return;
    case 2:
        rec->anim_id = 3;
        if (rec->fA7 == -1) {
            if (rec->f0C & 0x10) {
                rec->f08 = 3;
                rec->f09 = 0;
            } else {
                rec->f08 = 1;
                rec->f09 = 0;
                rec->f330 = 0xF;
            }
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        break;
    }
}

/* fAC = 0xC, f46 += 0x30, Actor_move_by_heading(record, f44, f46, 0); when Record_height_probe(record) is below pos.y: f46 = f44 = 0, f08 = 2,
 * f09 = 0, state and f0B = 0, Camera_set_shake_from_distance(0x10, 0x400, 0x2000, &pos). */
void St06_step_fall_and_land_with_shake(StgRec *r) {
    s16 f46; /* narrow: the original sign-extends the sum (sll/sra 16) for the call; an s32 local changes 5 lines and shrinks the function from 144 to 136 B */

    r->anim_id = 0xC;
    f46 = r->vel_y + 0x30;
    r->vel_y = f46;
    Actor_move_by_heading((u8 *)r, r->vel_x, f46, 0);
    if (Record_height_probe((u8 *)r) < r->pos.y) {
        r->vel_y = 0;
        r->vel_x = 0;
        r->f08 = 2;
        r->f09 = 0;
        ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: state and f0B cleared by one halfword store */
        Camera_set_shake_from_distance(0x10, 0x400, 0x2000, (s16 *)&r->pos);
    }
}

/* Takes a free effect record (Pool_take_small_effect); when there is one, kind = 5, f2 = 0x80, f3 = 0x42 and
 * f38 = the x, y, z of the point it is given (Stg_fx_spawn_kind5_at_pos takes a record's pos instead).
 * Callers: St06_step_timed_actor_pickup_drop, Stg_step_city_hall_terrain_probe, Stg_step_charge_attack.
 * Copies: Stg_fx_spawn_kind5_at_point_b (St06_step_actor_effect_burst's), st14 Stg_fx_spawn_kind5_at_point. */
void Stg_fx_spawn_kind5_at_point(StgPos *point) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = point->x;
        fx->pos.y = point->y;
        fx->pos.z = point->z;
    }
}

/* Selects the actor's next mode after its current handler requests a transition.
 * Consumes pending flags at +0x32C before falling back to timed movement modes.
 * Seeds the new mode's timer and turn direction from the actor's random sample. */
void Stg_select_actor_mode(void *actor) {
    StgRec *stg = (StgRec *)actor;
    StgSub328 *sub;

    sub = (StgSub328 *)((u8 *)stg + 0x328); /* PS1-layout */
    stg->f330 = 0;
    switch (stg->f09) {
    case 3:
        if (sub->flags & 0x400) {
            sub->flags &= 0xFBFF;
            stg->f09 = 4;
            ((StgStateHw *)stg)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
            return;
        }
        goto flag_tests;
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    flag_tests:
        if (sub->flags & 0x200) {
            sub->flags &= 0xFDFF;
            stg->f09 = 3;
            ((StgStateHw *)stg)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
            return;
        }
        if (sub->flags & 0x1000) {
            sub->flags = (sub->flags & 0xEFFF) | 0x100;
            sub->turn_dir = -1;
            stg->f09 = 5;
            stg->f03 = 0;
            sub->timer = (u32)sub->rand_sample % 0x70 + 0x10; /* f06 reread: a cached local differs in 28 lines, 692 -> 712 B */
            return;
        }
        if (stg->f03 == 0) {
            if (sub->flags & 0x800) {
                sub->flags &= 0xF6FF;
                stg->f09 = 1;
                sub->timer = 0x78;
                sub->turn_dir = 0;
                return;
            }
            stg->state = *(u8 *)&sub->rand_sample & 7;
            if (stg->state < 6U && (sub->flags & 0x40)) {
                sub->flags &= 0xFEFF;
                stg->f09 = 1;
                sub->timer = 0x78;
                if (stg->state & 2) {
                    sub->turn_dir = 1;
                } else if (stg->state & 4) {
                    sub->turn_dir = -1;
                } else {
                    sub->turn_dir = 0;
                }
                return;
            }
            sub->flags |= 0x100;
            stg->f09 = 2;
            sub->timer = (u32)sub->rand_sample % 0x3F + 0x10;
            if (stg->state & 1) {
                sub->turn_dir = 1;
            } else {
                sub->turn_dir = -1;
            }
            return;
        }
        if (stg->f09 == 0) {
            stg->f09 = 6;
            ((StgStateHw *)stg)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
            sub->turn_dir = 1;
            sub->flags |= 0x100;
            return;
        }
        stg->f09 = 1;
        ((StgStateHw *)stg)->state_f0B = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
        sub->timer = 0x4000;
        sub->turn_dir = 0;
        sub->flags &= 0xFEFF;
        return;
    case 2:
        stg->state = *(u8 *)&sub->rand_sample % 6;
        sub->flags &= 0xFEFF;
        stg->f09 = 1;
        sub->timer = 0x78;
        if (stg->state & 2) {
            sub->turn_dir = 1;
        } else if (stg->state & 4) {
            sub->turn_dir = -1;
        } else {
            sub->turn_dir = 0;
        }
        return;
    }
}

/* Returns 1. f334 = byte +0x0A of the entry D_80098844[f02] (read through PS1_P); copies 8 bytes of f180[0] to +0x338;
 * Nearobj_append_single(+0x338, 0x80, 0, 0x8000, f01, +0x340, f334 | 0x4880000, 0x800000, 0). */
s32 St06_actor_append_near_object_a(StgRec *r) {
    Bytes8 *d = (Bytes8 *)((u8 *)r + 0x338); /* PS1-layout */

    r->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xA];
    *d = *(Bytes8 *)&r->f180[0];
    Nearobj_append_single((u8 *)d, 0x80, 0, 0x8000, r->f01, (u8 *)r + 0x340 /* PS1-layout */, (u16)r->f334 | 0x4880000, 0x800000, 0);
    return 1;
}

/* Applies the hit word at f340 (low 24 bits: the amount, bits 0x18000000: the kinds that count) to the value at f6E, keeping the old value in fB2.
 * A hit that lands sets f15E to 0x7FFF and plays sound 0xA0 at the record's position; once f6E is no longer positive the record clears the 0x2 flag and sets
 * the 0x4 flag of the halfword at f32C, sets f08 to 2 and f09 to 1 and clears the halfword over state and f0B. Always returns 1. */
s32 St06_apply_hit_damage_step_2(StgRec *r) {
    StgGrp328 *group = &((StgDamageRec *)r)->group;
    u32 hit = group->f18;
    u32 damage = hit & ((1u << 24) - 1); /* the low 24 bits (the otmask lint forbids the literal) */

    r->fB2 = r->f6E;
    if (damage != 0 && (hit & 0x18000000)) {
        r->f15E = 0x7FFF;
        r->f6E -= damage;
        Sound_queue_command_at(0xA0, &r->pos);
    }
    if (r->f6E <= 0) {
        group->f04 = (group->f04 & 0xFFFD) | 4;
        r->f08 = 2;
        r->f09 = 1;
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
    }
    return 1;
}

/* Per-frame handler. Copies fAC to fAD, 8 bytes from pos to +0x2C, 16 bytes from +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C;
 * f15E = 0x4210, f32E = rand(), the word at +0x360 = SquareRoot0(f80); calls the handler St06_variant_actor_handlers[f08] (f08 at +0x08). When fAC
 * differs from fAD calls Actor_anim_select_yaw_pose(record, fAC, 0); else Actor_anim_tick_b(record) when mask 0x10 of f32C is set, else
 * Actor_anim_select_yaw_pose(record, fAD, fA4). When mask 8 of f04 of the group at +0x328 is set calls St06_actor_append_near_object_b(record). Ends with
 * Shadow_queue_at_ground(record + 0x14, 0x100, 0x200, 0). */
/* FAKEMATCH(D7, edited body): &h->group formed at 0x80110C70 in s1 and read once (f04) after the reaction call of whichever arm runs, three C calls between; D7 R2 covers exactly one call (D7, refused 2026-11-02; R2 scope 2026-11-11 11:25) */
void St06_step_actor_with_variant_dispatch(ObjHdr *header) {
    StgDamageRec *h = (StgDamageRec *)header;
    u32 prev;
    u8 cur; /* NEEDED (formlint): widening to u32 or s32 changes 1 line. */

    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->f15E = 0x4210;
    ((StgRec *)h)->f32E = rand();
    PS1_SET_HALF_PAIR_WORD(((StgRec *)h)->f360, ((StgRec *)h)->f362, SquareRoot0(((StgRec *)h)->f80));
    PS1_FN(StgFn, St06_variant_actor_handlers[((StgRec *)h)->f08])((StgRec *)h);
    prev = ((StgRec *)h)->prev_anim_id;
    cur = ((StgRec *)h)->anim_id;
    {
        StgGrp328 *grp = &h->group;
        if (prev != cur) {
            Actor_anim_select_yaw_pose((u8 *)h, cur, 0);
        } else if (((StgRec *)h)->f32C & 0x10) {
            Actor_anim_tick_b(h);
        } else {
            Actor_anim_select_yaw_pose((u8 *)h, prev, ((StgRec *)h)->fA4);
        }
        if (grp->f04 & 8) {
            St06_actor_append_near_object_b((StgRec *)h);
        }
    }
    PC_HOOK(key_part, 0);
    Shadow_queue_at_ground((u8 *)h + 0x14, 0x100, 0x200, 0); /* PS1-layout */
}

extern u8 St06_scene_path_actor_collision_bounds[];
extern u8 St06_scene_path_points[];

/* Register the actor, initialize scale and hit points, and select its
 * path data by bank slot. Choose the initial mode from the spawn
 * flags and start animation 4. */
void St06_init_scene_path_actor(StgRec *actor) {
    s32 hit_points;

    actor->rot_x = 0;
    actor->rot_z = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f32C = 0x5E;
    STG_SET_HALF_PAIR(actor->f330, actor->f332, 0, 0);
    STG_SET_HALF_PAIR(actor->f334, actor->f336, 0, 0);
    actor->f340 = 0;
    actor->f344 = 0;
    STG_SET_HALF_PAIR(actor->f354.x, actor->f354.y, 0, 0);
    *(u8 *)&actor->f36C = 0;
    actor->f36B = 0;
    STG_SET_HALF_PAIR_WORD(actor->f364, actor->f366, PS1_A(St06_scene_path_points) + actor->f03 * 0x50);
    actor->f36A = actor->f32E & 1;
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] * 0x10;
    actor->f78 = PS1_A(St06_scene_path_actor_collision_bounds);
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    if (actor->f0C & 0x10) {
        actor->f08 = 3;
    } else {
        actor->f08 = 1;
    }
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
    Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
    actor->f15E = 0x4210;
}

/* Mode 1 of the scene path actor (St06_variant_actor_handlers[1], after St06_init_scene_path_actor). When mask 2 of f32C is set calls St06_apply_hit_damage_mode_3(record);
 * calls the handler St06_scene_path_actor_mode_handlers[f09] (slot 2 Stg_path_mover_step). Unless mask 0x200 of f32C
 * is set or f09 is 3: calls St06_step_actor_height_toward_player(record) when mask 0x80 of f32C is set and the word at +0x360 is below 0x800, else
 * St06_step_actor_height_in_band(record). When mask 1 of f04 of the group at +0x328 is set: St06_select_mode_from_event_flags(record), f0B = 0, clears that mask.
 * Always sets the group's f18 = 0. */
void St06_step_scene_path_actor(StgRec *r) {
    u32 flags;
    StgGrp328 *grp;

    grp = &((StgDamageRec *)r)->group;
    if (r->f32C & 2) {
        St06_apply_hit_damage_mode_3(r);
    }
    PS1_FN(StgFn, St06_scene_path_actor_mode_handlers[r->f09])(r); /* formlint: reread `r->f09` x2 cached in a new local of the field's own type would give 21 differing lines */
    flags = r->f32C;
    if (!(flags & 0x200) && (r->f09 != 3)) {
        if ((flags & 0x80) && (*(u32 *)((u8 *)r + 0x360) < 0x800U)) { /* PS1-layout: a word over f360 and f362 */
            St06_step_actor_height_toward_player(r);
        } else {
            St06_step_actor_height_in_band(r);
        }
    }
    if ((u16)grp->f04 & 1) {
        St06_select_mode_from_event_flags(r);
        r->f0B = 0;
        grp->f04 &= 0xFFFE;
    }
    grp->f18 = 0;
}

void Stage_pickup_drop_first(void *, void *);
void Stg_fx_spawn_kind5_at_point_b(StgPos *);

/* Switch on f09. 0: f330 = 3, Stg_fx_spawn_kind5_at_point_b(&f180[0]), next f09. 1: f330 -= 1, Stg_fx_spawn_kind5_at_point_b on f180[3 - f330] and on f180[6 - f330]; at
 * f330 == 0 next f09. 2: when Pool_take_class20_actor() returns a record d: f00 = 1, f02 = 0, f03 = 1, f04 = 1, f08..f0F = 0, pos = f180[0] with
 * y - 0xC0, f1C/f20/f24 = f180[0] << 16, rot copied from this record; regardless of the result: Stage_pickup_drop_first(record, f180[0] with y - 0x80) and ORs 1
 * into f0C. */
void St06_step_actor_effect_burst(StgRec *r) {
    StgPos aim;
    StgRec *d;
    u16 n; /* narrow: widening it to u32 or s32 changes 1 line (the register of the decremented value) */

    switch (r->f09) {
    case 0:
        r->f330 = 3;
        Stg_fx_spawn_kind5_at_point_b((StgPos *)&r->f180[0]);
        r->f09 = r->f09 + 1;
        return;
    case 1:
        n = r->f330 - 1;
        r->f330 = n;
        Stg_fx_spawn_kind5_at_point_b((StgPos *)&r->f180[3 - (s16)n]);
        Stg_fx_spawn_kind5_at_point_b((StgPos *)&r->f180[6 - r->f330]);
        if (r->f330 == 0) {
            r->f09 = r->f09 + 1;
        }
        return;
    case 2:
        d = (StgRec *)Pool_take_class20_actor();
        if (d != NULL) {
            d->f00 = 1;
            d->f02 = 0;
            d->f03 = 1;
            d->f04 = 1;
            STG_SET_BYTE_QUAD(d->f08, d->f09, d->state, d->f0B, 0, 0, 0, 0);
            STG_SET_BYTE_QUAD(d->f0C, d->f0D, d->f0E, d->f0F, 0, 0, 0, 0);
            d->pos.x = r->f180[0].vx;
            d->pos.y = r->f180[0].vy - 0xC0;
            d->pos.z = r->f180[0].vz;
            d->f1C = (u32)(s32)r->f180[0].vx << 16;
            d->f20 = (u32)(s32)r->f180[0].vy << 16;
            d->f24 = (u32)(s32)r->f180[0].vz << 16;
            ((StgMove *)d)->rot = ((StgMove *)r)->rot;
        }
        aim.x = r->f180[0].vx;
        aim.y = r->f180[0].vy - 0x80;
        aim.z = r->f180[0].vz;
        PS1_RESIDUE(aim.w); /* Stage_pickup_drop_first reads the whole 8-byte vector; the fourth halfword is stack residue on the PS1 */
        Stage_pickup_drop_first(r, &aim);
        r->f0C = r->f0C | 1;
        break;
    }
}

/* Switch on f0D (+0x0D); h = the halfword f0A of the group at +0x328. 0: when state is 0: state = 1, fAC = 0xA; else f44 = 0x100,
 * Actor_move_by_heading(record, 0x100, 0, 0), f56 += 1; clears mask 2 of f00 when h == 0x258. 1: fAC = 0, f44 = 0xC0, Actor_move_by_heading(record,
 * 0xC0, 0, 0); clears mask 2 of f00 when f332 is 0 or 0x578; ORs 2 into f00 when h == 0x3E8. 2: fAC = 0xA, f44 = 0xC0,
 * Actor_move_by_heading(record, 0xC0, 0, 0); clears mask 2 of f00 when f332 == 0x44C. Always increments h. */
void St06_step_actor_timed_visibility(StgRec *r) {
    StgGrp328 *grp;

    grp = &((StgDamageRec *)r)->group;
    switch (r->f0D) {
    case 0:
        if (r->state == 0) {
            r->state++;
            r->anim_id = 0xA;
        } else {
            r->vel_x = 0x100;
            Actor_move_by_heading((u8 *)r, 0x100, 0, 0);
            r->f56++;
        }
        if ((s16)grp->f0A == 0x258) {
            r->f00 &= 0xFD;
        }
        break;
    case 1:
        r->anim_id = 0;
        r->vel_x = 0xC0;
        Actor_move_by_heading((u8 *)r, 0xC0, 0, 0);
        if ((r->f332 == 0) || (r->f332 == 0x578)) {
            r->f00 &= 0xFD;
        }
        if ((s16)grp->f0A == 0x3E8) {
            r->f00 |= 2;
        }
        break;
    case 2:
        r->anim_id = 0xA;
        r->vel_x = 0xC0;
        Actor_move_by_heading((u8 *)r, 0xC0, 0, 0);
        if (r->f332 == 0x44C) {
            r->f00 &= 0xFD;
        }
        break;
    }
    grp->f0A = grp->f0A + 1;
}

/* ORs 1 into f32C. */
void St06_set_f32C_flag_1(StgRec *r) {
    r->f32C |= 1;
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);

/* Switch on f0B. 0: when fAC (read unsigned) is not 5: fAC = 5, Sound_queue_command_at(0xE9, &pos), return; when fA7 is -1: fAC = 0xA, f0B = 1.
 * 1: copies 8 bytes from +0x180 to +0xC4 and Player_work pos to its fC4, then Actor_probe_target_direction(record, Player_work, {2, 9, 4}, out);
 * when mask 0x01 of the result is set f56 -= 0x10 + 4 * (signed byte f0D), else when mask 0x02 is clear f56 += 0x10 + 4 * (signed byte f0D);
 * f44 = 0x200, f56 &= 0xFFF, Actor_move_by_heading(record, 0x200, 0, 0). Group at +0x328: counts f08 down, else f08 = (f06 & 0xF) + 0x18 and
 * St06_spawn_kind_6_at_point_0(record) when the word at group +0x38 is below 0x400, state is 0 and *D_800C4C48 is 0. When mask 0x100 of the group's
 * f04 is set ORs 1 into it. */
void St06_steer_by_player_side_and_spawn_kind_6(StgRec *r) {
    StgGrp328 *grp;
    s32 rotated_offset[4];
    s16 vals[3];
    s32 hit;
    s16 yaw; /* narrow, and the -0x10 / +0x10 is applied in its own step: widening it changes 2 lines; one expression folds the constant after the f0D term */

    grp = &((StgDamageRec *)r)->group;
    switch (r->f0B) {
    case 0:
        if ((u8)r->anim_id != 5) { /* lbu: the asm reads the byte unsigned */
            r->anim_id = 5;
            Sound_queue_command_at(0xE9, &r->pos);
            return;
        }
        if (r->fA7 == -1) {
            r->anim_id = 0xA;
            r->f0B = 1;
        }
        return;
    case 1:
        *(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
        ((PL_WORK *)Player_work)->fC4 = ((PL_WORK *)Player_work)->pos;
        vals[0] = 2;
        vals[1] = 9;
        vals[2] = 4;
        hit = Actor_probe_target_direction((u8 *)r, Player_work, vals, rotated_offset);
        if (hit & 1) {
            yaw = r->f56 - 0x10;
            yaw = yaw - ((s32)((u32)(u8)r->f0D << 24) >> 22); /* f0D read here and in the other arm: caching it in a local changes 19 lines and shrinks the function from 520 to 512 bytes */
            r->f56 = yaw;
        } else if (!(hit & 2)) {
            yaw = r->f56 + 0x10;
            yaw = yaw + ((s32)((u32)(u8)r->f0D << 24) >> 22); /* f0D read again, as in the other arm (see there) */
            r->f56 = yaw;
        }
        r->vel_x = 0x200;
        r->f56 = r->f56 & 0xFFF;
        Actor_move_by_heading((u8 *)r, 0x200, 0, 0);
        if (grp->f08 != 0) {
            grp->f08 = grp->f08 - 1;
        } else {
            grp->f08 = (grp->f06 & 0xF) + 0x18;
            if (*(u32 *)((u8 *)grp + 0x38) /* PS1-layout: a word over f38 and f3A of the group */ < 0x400 && r->state == 0 && *D_800C4C48 == 0) {
                St06_spawn_kind_6_at_point_0(r);
            }
        }
        if (grp->f04 & 0x100) {
            grp->f04 = grp->f04 | 1;
        }
        break;
    }
}
