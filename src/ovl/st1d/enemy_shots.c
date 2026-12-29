#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "stgmove.h"
#include "ovl/st1d_decls.h"

/* Per frame. While f03 == 2 it fades the colour in f15E (5-bit channel bytes at +0x64..+0x66). Switch on
 * state: 0/1 move with Position_add_rotated_offset, 2 and 3/4 wait for the animation end (fA7 == -1) and reset the
 * state, 4 also turns f56. Then Record_height_probe == pos.y with mask 0x300000 of +0xC8 == 0x100000 plays
 * animation 9 or 0xB and sets state 2. Slot 6 of the alt table Subcity_alt_variant_mode_handlers, whose base table Subcity_variant_actor_modes holds Stg_actor_knockback_step
 * there: the same function with f44 0x80, not 0x50. */
void Stg_actor_knockback_step_alt(StgRec *rec) {
    StgTail348B *ext;
    StgHitC4 *ctl;
    u8 *chan;
    s32 color;
    u8 red, green, blue; /* narrow locals: widening them changes 4 to 13 lines (r 12, g 13, b 4) of the load/shift scheduling */
    s32 ground_y;

    ext = (StgTail348B *)((u8 *)rec + 0x348); /* PS1-layout */
    ctl = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    if (rec->f03 == 2) {
        chan = (u8 *)rec + 0x64; /* PS1-layout: three colour channel bytes */
        red = chan[0] & 0x1F; /* PS1-layout */
        green = chan[1] & 0x1F; /* PS1-layout */
        blue = chan[2] & 0x1F; /* PS1-layout */
        rec->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan[2]++; /* PS1-layout */
        color = rec->f15E | ~0x7FFF;
        rec->f15E = color;
        if ((s8)chan[2] >= 0x10) { /* PS1-layout */
            rec->f15E = color & 0x7FFF;
            chan[2] = 0x10; /* PS1-layout */
            if ((s8)chan[0] != 0x10) { /* PS1-layout */
                chan[0] += 4; /* PS1-layout */
                chan[1] += 4; /* PS1-layout */
            }
        }
    }
    switch (rec->state) {
    case 0:
        Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, (rec->f56 + 0x800) & 0xFFF, rec->vel_x, rec->vel_y, 0);
        rec->vel_y += rec->accel_y;
        break;
    case 1:
        Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, rec->f56 & 0xFFF, rec->vel_x, rec->vel_y, 0);
        rec->vel_y += rec->accel_y;
        break;
    case 2:
        if (rec->fA7 == -1) {
            rec->anim_id = 0xC;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
            rec->state = 3;
        }
        break;
    case 3:
    case 4:
        if (rec->fA7 == -1) {
            if (rec->f03 == 2 && (ctl->hit_mask.b.flags & 0x10)) {
                rec->f09 = 8;
                rec->state = 0; /* stored in each arm: one store after the if/else is scheduled after li 0x50/sh f44 */
            } else {
                rec->anim_id = 1;
                Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
                rec->f09 = 0;
                rec->state = 0;
            }
            rec->vel_x = 0x80;
            rec->f0F = 0;
            ext->countdown = 0x78;
            ext->patrol_count = 0;
            ctl->hit_mask.b.flags = 0;
            rec->f395 = 0x20;
        }
        if (rec->state == 4) {
            rec->f56 = rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);
            rec->f56 &= 0xFFF;
        }
        break;
    }
    Actor_anim_tick_b((u8 *)rec);
    ctl->contact_result = Contact_move_actor((u8 *)rec);
    ground_y = Record_height_probe((u8 *)rec);
    if ((ctl->hit_mask.w & 0x300000) == 0x100000 && ground_y == rec->pos.y) {
        /* the animation call is written in each arm: a shared one compiles to a different register use */
        if (rec->state == 0) {
            rec->anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        } else {
            rec->anim_id = 0xB;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        }
        rec->state = 2;
        ctl->hit_mask.b.flags |= 0x20;
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The same function as st0e's Stg_actor_defeat_release (identical asm: tools/families.py).
 * The same function as st09's Stg_actor_defeat_release (identical asm: tools/families.py). */
/* Allocates an effect of kind 0x80 at the first stored actor point
 * and calls Stage_pickup_drop_first when allocation succeeds. Then sets f08 = 2 and
 * clears mask 0x02; the actor and effect identities are unknown. */
void Stg_actor_defeat_release_alt(StgRec *rec) {
    StgFx *effect;

    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        ((ObjHdr *)effect)->flag = 5;
        ((ObjHdr *)effect)->kind = 0x80;
        effect->f3 = 0x40;
        *(Bytes8 *)&effect->pos = *(Bytes8 *)&rec->f180[0];
        Stage_pickup_drop_first(rec, &rec->f180[0]);
    }
    rec->f08 = 2;
    rec->f00 &= 0xFD;
}

extern u32 St1d_actor_reaction_alt_handlers[];

/* Colour-fade step of a stage object (as Stg_actor_patrol_step): runs St1d_actor_reaction_alt_handlers[state]; while the byte f387 is non-zero it only
 * counts f387 down and sets the colour halfword f15E to 0x4210, otherwise it runs the same fade of the three 5-bit colour
 * channels at +0x64..+0x66 into f15E. The object's kind is not shown by the code. */
void Stg_actor_reaction_step_alt(StgRec *obj) {
    u8 *rec;
    s8 hold; /* an s8 local: as an s32, 10 differing lines, size 256 -> 252 B (formlint) */
    s32 red;
    s32 green;
    s32 blue;

    PS1_FN(StgFn, St1d_actor_reaction_alt_handlers[obj->state])(obj);
    rec = (u8 *)obj; /* PS1-layout: bytes at +0x64..0x66 */
    hold = *(s8 *)&obj->f387;
    if (hold == 0) {
        red = rec[0x64] & 0x1F; /* PS1-layout */
        green = rec[0x65] & 0x1F; /* PS1-layout */
        blue = rec[0x66] & 0x1F; /* PS1-layout */
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        rec[0x64] = rec[0x64] - 4; /* PS1-layout */
        rec[0x65] = rec[0x65] - 4; /* PS1-layout */
        if ((s8)rec[0x64] < 0) { /* PS1-layout */
            rec[0x64] = 0; /* PS1-layout */
            rec[0x65] = 0; /* PS1-layout */
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            rec[0x66] = rec[0x66] - 1; /* PS1-layout */
            if ((s8)rec[0x66] < 0) { /* PS1-layout */
                rec[0x66] = 0; /* PS1-layout */
            }
        }
    } else {
        obj->f387 = hold - 1;
        obj->f15E = 0x4210;
    }
}

/* Starts reaction animation D/E from the hit flag and saves the actor heading.
 * Enters state 1 with a one-frame tint hold and all three channels at 0x10. */
/* FAKEMATCH(D7): the +0x348 reaction pointer is formed before Actor_anim_select_yaw_pose and used once after it (D7, refused 2026-11-02; R2 is for real members only, 2026-11-11) */
void Stg_actor_reaction_begin_alt(StgRec *actor) {
    u8 *tint;
    u8 *reaction;

    reaction = (u8 *)actor + 0x348; /* PS1-layout */
    tint = (u8 *)actor + 0x64; /* PS1-layout */
    if (*(u16 *)&actor->f1DA & 1) {
        actor->anim_id = 0xD;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
        actor->f0E = 0;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    } else {
        actor->anim_id = 0xE;
        Actor_anim_select_yaw_pose((u8 *)actor, 0xE, 0);
        actor->f0E = 1;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    }
    actor->state = 1;
    reaction[0x3F] = 1; /* PS1-layout: record +0x387: the byte at the start of f387; the typed field access changes the code */
    tint[0] = 0x10; /* PS1-layout: record +0x64: the byte at the start of f64 */
    tint[1] = 0x10; /* PS1-layout: record +0x65: a byte inside f64 */
    tint[2] = 0x10; /* PS1-layout: record +0x66: the byte at the start of f66 */
}

/* Calls Stg_actor_reaction_turn_quarter_alt(rec), then stores bytes: 1 at +0x387 and 0x10 at +0x64, +0x65 and +0x66. */
void Stg_actor_reaction_turn_hold_tint_alt(StgRec *h) {
    u8 *rec = (u8 *)h;
    Stg_actor_reaction_turn_quarter_alt(h);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    h->f387 = 1;
    rec[0x64] = 0x10;
    rec[0x65] = 0x10;
    rec[0x66] = 0x10;
}

/* Starts animation 2 and sets the actor's motion, colour and timing
 * for mode 3. The next state uses the speed halfword at 0x44. */
void Subcity_start_actor_anim_02(StgRec *actor) {
    u8 *actor_bytes = (u8 *)actor;
    /* PS1-layout: unsigned bytes at +0xAC and +0x64..0x66 */
    actor_bytes[0xAC] = 2;
    Actor_anim_select_yaw_pose(actor_bytes, 2, 0);
    actor->state = 3;
    actor->vel_x = 0x2D0;
    actor->f382 = 0x10;
    actor->f387 = 0xF;
    actor_bytes[0x64] = 0x10;
    actor_bytes[0x65] = 0x10;
    actor_bytes[0x66] = 0x10;
}

/* The reaction-run sequence used by st0e, with this actor's distance limit of 0x480000. */
/* Moves through Actor_move_by_heading until collision flags or f80 select a turn.
 * Then records the opposite heading, selects animation 0xD or 0xE and
 * sets state 4. The actor identity is unknown. */
/* FAKEMATCH(D7, ps1-split, edited body): the +0x348 base survives animation for one store (D7, 2026-11-02). PS1_SET_HALF_VIA stores at +0x38 on PS1 and to f380 on PC (R1, 2026-11-19). */
void Subcity_step_actor_choose_turn(StgRec *rec) {
    StgSub *sub = &rec->sub;
    if ((rec->fC4 & 0xF00) || (u32)rec->f80 > 0x480000U) {
        rec->f380 = (rec->f56 + 0x800) & 0xFFF;
        if (rec->f380 < rec->f56) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        rec->state = 4;
        PS1_SET_HALF_VIA(sub, 0x38, rec->f380, (rec->f56 + 0x800) & 0xFFF);
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
}

/* Turns the actor toward the heading stored by the previous state.
 * On arrival, resets the mode, starts animation 1 and clears mask 0x01
 * of fCA. */
void Subcity_step_actor_turn(StgRec *actor) {
    s16 heading;
    s32 target_heading;

    heading = actor->f56;
    target_heading = actor->f380;

    if (heading == target_heading) {
        actor->vel_x = 0x80;
        actor->f09 = 0;
        actor->state = 0;
        actor->f0F = 0;
        actor->f384 = 0;
        actor->anim_id = 1;
        actor->fCA &= 0xFE;
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
    } else {
        if (target_heading < heading) {
            actor->f56 = heading - 0x80;
        } else {
            actor->f56 = heading + 0x80;
        }
    }
    actor->f56 &= 0xFFF;
}

/* Update collision flags and read the ground height after the mode handler.
 * A ground surface at least 0x10 below pos2.y starts the hop (mode 5, animation 6);
 * Y increases downward. Otherwise place the actor at the ground height and
 * update its fixed-point vertical position. */
void Stg_actor_ground_follow_b(StgRec *rec) {
    s32 ground_y;

    Actor_anim_tick_b(rec);
    rec->fC4 = Contact_move_actor((u8 *)rec);
    ground_y = Record_height_probe((u8 *)rec);
    if (ground_y - ((StgMove *)rec)->pos2.y >= 0x10) {
        rec->f09 = 5;
        rec->state = 0;
        rec->anim_id = 6;
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        return;
    }
    rec->pos.y = ground_y;
    rec->f20 = (u32)ground_y << 16;
}

/* pos2 = pos; fix2 = fix; rot2 = rot; then calls St1d_sprite_drop_states[f08](rec). */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St1d_sprite_drop_states[rec->f08])(rec);
}

/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St1d_sprite_drop_flag8_clear_frame_bytes_96 (flag 8 clear) / St1d_sprite_drop_flag8_set_frame_bytes_96 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St1d_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *rec) {
    u32 flags;

    rec->f00 |= 0x22;
    ((StgTail90 *)rec)->frame_phase = 0;
    /* `rec->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = rec->f0F;
    if (!(flags & 1)) {
        ((StgTail90 *)rec)->shape_u = 0x40;
        ((StgTail90 *)rec)->shape_v = 0x80;
        if (!(rec->f0F & 0x10)) {
            rec->f8C = 0x2C808080;
        } else {
            rec->f8C = 0x2C6060C0;
        }
        rec->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((StgTail90 *)rec)->shape_u = St1d_sprite_drop_flag8_clear_frame_bytes_96[0];
            ((StgTail90 *)rec)->shape_v = St1d_sprite_drop_flag8_clear_frame_bytes_97[0];
        } else {
            ((StgTail90 *)rec)->shape_u = St1d_sprite_drop_flag8_set_frame_bytes_96[0];
            ((StgTail90 *)rec)->shape_v = St1d_sprite_drop_flag8_set_frame_bytes_97[0];
        }
        rec->f8C = 0x2C808080;
        rec->f88 = 0x3D48000E;
    }
    ((StgTail90 *)rec)->sample_x = rec->pos.x;
    ((StgTail90 *)rec)->sample_y = rec->pos.y;
    ((StgTail90 *)rec)->sample_z = rec->pos.z;
    if (!(rec->f0F & 2)) {
        ((StgTail90 *)rec)->base_radius = 0x20;
        if (!(rec->f0F & 0x10)) {
            rec->f0E = 4;
        } else {
            rec->f0E = 0x20;
        }
    } else {
        ((StgTail90 *)rec)->base_radius = 0x10;
        rec->f0E = 8;
    }
    if (!(rec->f0F & 0x20)) {
        rec->f0B = 0xF0;
    } else {
        rec->f0B = 0x4B;
    }
    rec->f10 = 0;
    rec->f78 = 0;
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    Nearobj_append_single((u8 *)&rec->pos, ((StgTail90 *)rec)->base_radius, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */,
                  *(s8 *)&rec->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)rec) != 0) {
        rec->f08 = 2;
    } else {
        rec->f08 = rec->f08 + 1;
    }
}

/* f0B -= 1. If f0F has the mask 1 clear: f9A = (f9A + 8) & 0x3F. Otherwise idx = (0xF0 - (f0B & 0xFF)) % 6; f96, f97 = St1d_sprite_drop_flag8_clear_frame_bytes_96[idx * 2], St1d_sprite_drop_flag8_clear_frame_bytes_97[idx * 2] (or St1d_sprite_drop_flag8_set_frame_bytes_96, St1d_sprite_drop_flag8_set_frame_bytes_97 if f0F has the mask 8); f8C = 0x2C808080; Shadow_queue_at_ground(&pos, 0x30, 0x200, 0). Then if f0B != 0 and pos.y < 0: f44 += f4C, f46 += f4E, f48 += f50; f1C += f44 << 8, f20 += f46 << 8, f24 += f48 << 8; Math_round_fixed_to_s16(fix, pos); f90, f92, f94 = pos.x, y, z. Otherwise f00 = 0 and Pool_defer_class60_free(rec). If the word at +0xBC has the mask 0x02000000: it is cleared, f08++, and the function returns. Otherwise Nearobj_append_single(&pos, the halfword at f98, 0, 0xA000, f01, the address rec + 0xBC, f0E | 0x08000000, 0, 0x80); the word at +0xBC = 0; hit = Contact_probe_actor(rec); if hit != 0: f08++. Then, whether or not hit was nonzero, if f0F has the mask 4 clear: Stage_idx_damage_hit_mask(hit, 0x28).
 * Slot 1 of the sprite drop's state table (by f08) St1d_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *rec) {
    u32 flags;
    s32 idx;
    s32 cnt;
    s32 hit;

    flags = rec->f0F;
    cnt = rec->f0B - 1; /* the decremented count is kept in a register for the table index below (matching form) */
    rec->f0B = cnt;
    if (!(flags & 1)) {
        ((StgTail90 *)rec)->frame_phase = (((StgTail90 *)rec)->frame_phase + 8) & 0x3F;
    } else {
        idx = (0xF0 - (cnt & 0xFF)) % 6;
        if (!(flags & 8)) {
            ((StgTail90 *)rec)->shape_u = St1d_sprite_drop_flag8_clear_frame_bytes_96[idx * 2];
            ((StgTail90 *)rec)->shape_v = St1d_sprite_drop_flag8_clear_frame_bytes_97[idx * 2];
        } else {
            ((StgTail90 *)rec)->shape_u = St1d_sprite_drop_flag8_set_frame_bytes_96[idx * 2];
            ((StgTail90 *)rec)->shape_v = St1d_sprite_drop_flag8_set_frame_bytes_97[idx * 2];
        }
        rec->f8C = 0x2C808080;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);
    }
    if (rec->f0B != 0 && rec->pos.y < 0) {
        /* Caching rec->vel_x: formlint 17 differing lines. */
        rec->vel_x = rec->vel_x + rec->accel_x;
        /* Caching rec->vel_y: formlint 16 differing lines. */
        rec->vel_y = rec->vel_y + rec->accel_y;
        /* Caching rec->vel_z: formlint 21 differing lines. */
        rec->vel_z = rec->vel_z + rec->f50;
        rec->f1C += (u32)(s32)rec->vel_x << 8;
        rec->f20 += (u32)(s32)rec->vel_y << 8;
        rec->f24 += (u32)(s32)rec->vel_z << 8;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        ((StgTail90 *)rec)->sample_x = rec->pos.x;
        ((StgTail90 *)rec)->sample_y = rec->pos.y;
        ((StgTail90 *)rec)->sample_z = rec->pos.z;
    } else {
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
    if (((StgRecWords *)rec)->wBC /* PS1-layout */ & 0x02000000) {
        STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
        rec->f08++;
        return;
    }
    Nearobj_append_single((u8 *)&rec->pos, *(u16 *)&rec->f98, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */, (s8)rec->f0E | 0x08000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    hit = Contact_probe_actor((u8 *)rec);
    if (hit != 0) {
        rec->f08++;
    }
    if (!(rec->f0F & 4)) {
        Stage_idx_damage_hit_mask(hit, 0x28);
    }
}

/* fx = Pool_take_small_effect(). If it is not NULL: Stg_sprite_drop_set_end_fx_kind7(rec, fx) when f0F has the mask 1, else Stg_sprite_drop_set_end_fx_kind3(rec, fx). f00 = 0 in every case; then Pool_defer_class60_free(rec).
 * Slot 2 of the sprite drop's state table (by f08) St1d_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (rec->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(rec, fx);
            rec->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(rec, fx);
            rec->f00 = 0;
        }
    } else {
        rec->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)rec);
}

/* fx kind = 7, f2 = 0x80, f3 = 0x42, f38 = the rec pos. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *rec, StgFx *fx) {
    fx->flag = 7;
    fx->kind = 0x80;
    fx->f3 = 0x42;
    fx->pos = rec->pos;
}

/* fx kind = 3, f2 = 0x83, f3 = 0, f1C = pos.x, f1E = -1, f20 = pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *rec, StgFx *fx) {
    fx->flag = 3;
    fx->kind = 0x83;
    fx->f3 = 0;
    fx->f1C = rec->pos.x;
    fx->f1E = -1;
    fx->f20 = rec->pos.z;
}

/* Runs the state handler of a stage record: calls the function that the table St1d_enemy_shot_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1d_dispatch_enemy_shot(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1d_enemy_shot_handlers[obj->f08])(obj);
}

/* Init: f88 = 0x3D08000E; f8C = 0x2C808080; f10 = 0; f78 = 0; f00 |= 0x22; pos.x, y, z = the upper halves of the words at f1C, f20, f24 (also copied to f90, f92, f94); fix2 = fix; pos2 = pos; f96 = 0xE0; f97 = 0x20; f98 = 0x20; f0D = 0x14; f9A = 0. Switch on f03. 3: f98 = 0x30, f8C = 0x2C8080FF, f0D = 0x28, then falls into 0. 0: f08 = 1; f09, state = 0; f0B = 0x78; f0E = 0; f44 = (-rsin(f64) * 9) >> 10 (unsigned shift); f46 = (pl f3EA - pos.y) / ((Actor_position_distance(rec, pl) + 0x24) / 36); f48 = (-rcos(f64) * 9) >> 10 (unsigned shift); f4C, f4E, f50 = 0. 1: f08 = 2; f0B = 0x3C; f09, state, f0E = 0; f44 = 0x200; f46, f48, f4C, f4E, f50, f54, f58 = 0; f56 = f64. 2: f08 = 3; f0B = 0x3C; f09, state, f0E = 0; f46, f48, f4C, f4E, f50, f54, f58 = 0; f44 = (s8)f0C * 16; f56 = f64. After the switch: if Contact_probe_actor(rec) != 0: Pool_defer_class60_free(rec). f9C = 0; Sound_queue_command_at(0x1AF, &pos).
 * Slot 0 of the enemy shot's state table (by f08) St1d_enemy_shot_handlers. */
void Stg_enemy_shot_init(StgRec *rec) {
    u32 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)Player_work; /* held in a register across the calls (matching form) */

    rec->f88 = 0x3D08000E;
    rec->f8C = 0x2C808080;
    rec->f10 = 0;
    rec->f78 = 0;
    rec->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->pos.x = x;
    ((StgTail90 *)rec)->sample_x = x;
    rec->pos.y = y;
    ((StgTail90 *)rec)->sample_y = y;
    rec->pos.z = z;
    ((StgTail90 *)rec)->sample_z = z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    mode = rec->f03;
    ((StgTail90 *)rec)->shape_u = 0xE0;
    ((StgTail90 *)rec)->shape_v = 0x20;
    ((StgTail90 *)rec)->base_radius = 0x20;
    rec->f0D = 0x14;
    ((StgTail90 *)rec)->frame_phase = 0;
    switch (mode) {
    case 3:
        ((StgTail90 *)rec)->base_radius = 0x30;
        rec->f8C = 0x2C8080FF;
        rec->f0D = 0x28;
        /* fallthrough */
    case 0:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0B = 0x78;
        rec->f0E = 0;
        rec->vel_x = (u32)(-rsin(rec->f64) * 9) >> 10;
        rec->vel_y = (pl->f3EA - rec->pos.y) / ((Actor_position_distance((Pos14 *)rec, (Pos14 *)pl) + 0x24) / 36);
        rec->vel_z = (u32)(-rcos(rec->f64) * 9) >> 10;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        break;
    case 1:
        rec->f08 = 2;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_x = 0x200;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->f56 = rec->f64;
        break;
    case 2:
        rec->f08 = 3;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->vel_x = (s32)((u32)(u8)rec->f0C << 24) >> 20;
        rec->f56 = rec->f64;
        break;
    }
    if (Contact_probe_actor((u8 *)rec) != 0) {
        Pool_defer_class60_free((u8 *)rec);
    }
    rec->f9C = 0;
    Sound_queue_command_at(0x1AF, &rec->pos);
}

/* pos2 = pos; fix2 = fix; f0B--. If f0B == 0: Pool_defer_class60_free(rec). Otherwise: state = 0 if it was 6, else state + 2; f96 = St1d_enemy_shot_frame_bytes_96[state], f97 = St1d_enemy_shot_frame_bytes_97[state]; f9A = (f9A + 8) & 0x3F; f1C += (f44 + f4C) << 16; f20 += f46 << 16; f24 += (f48 + f50) << 16; Math_round_fixed_to_s16(fix, pos); then if f0E is 0, or becomes 0 after being decremented: fx = Pool_take_small_effect(); if not NULL: fx kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = f90, f92, f94; f0E = 2. Then f90, f92, f94 = pos.x, y, z. After that, whether or not f0B was 0: if Contact_probe_actor(rec) != 0 or f9C has the mask 0x02000000: f08 = 4, f96 = 0, f97 = 0x40; else if f00 has the mask 1: Nearobj_append_single(&pos, the halfword at f98 + 0x10, 0, 0xA000, f01, the address rec + 0x9C, f0D | 0x08000000, 0, 0x80). f9C = 0 at the end.
 * Slot 1 of the enemy shot's state table (by f08) St1d_enemy_shot_handlers. */
void Stg_enemy_shot_fly_aimed(StgRec *rec) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        /* the if/else form keeps the new state in one register (matching form) */
        if (rec->state == 6) {
            nx = 0;
        } else {
            nx = rec->state + 2;
        }
        rec->state = nx;
        ((StgTail90 *)rec)->shape_u = St1d_enemy_shot_frame_bytes_96[nx & 0xFF];
        ((StgTail90 *)rec)->shape_v = St1d_enemy_shot_frame_bytes_97[rec->state];
        ((StgTail90 *)rec)->frame_phase = (((StgTail90 *)rec)->frame_phase + 8) & 0x3F; /* store order kept for the match */
        rec->f1C += (u32)(s32)(rec->vel_x + rec->accel_x) << 16;
        rec->f20 += (u32)(s32)rec->vel_y << 16;
        rec->f24 += (u32)(s32)(rec->vel_z + rec->f50) << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        if ((s8)rec->f0E == 0 || (rec->f0E = rec->f0E - 1, ((u32)(s32)(s8)rec->f0E << 24) == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)rec)->sample_x;
                fx->f1E = ((StgTail90 *)rec)->sample_y;
                fx->f20 = ((StgTail90 *)rec)->sample_z;
                rec->f0E = 2;
            }
        }
        ((StgTail90 *)rec)->sample_x = rec->pos.x;
        ((StgTail90 *)rec)->sample_y = rec->pos.y;
        ((StgTail90 *)rec)->sample_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgTail90 *)rec)->shape_u = 0;
        ((StgTail90 *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, *(u16 *)&rec->f98 + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* pos2 = pos; fix2 = fix; f0B--. If f0B == 0: Pool_defer_class60_free(rec). Otherwise: state = 0 if it was 6, else state + 2; f96 = St1d_enemy_shot_frame_bytes_96[state], f97 = St1d_enemy_shot_frame_bytes_97[state]; f9A = (f9A + 8) & 0x3F; Actor_move_by_heading(rec, f44, f46, f48); then if f0E is 0, or becomes 0 after being decremented: fx = Pool_take_small_effect(); if not NULL: fx kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = f90, f92, f94; f0E = 2. Then f90, f92, f94 = pos.x, y, z. After that, whether or not f0B was 0: if Contact_probe_actor(rec) != 0 or f9C has the mask 0x02000000: f08 = 4, f96 = 0, f97 = 0x40; else if f00 has the mask 1: Nearobj_append_single(&pos, the halfword at f98 + 0x10, 0, 0xA000, f01, the address rec + 0x9C, f0D | 0x08000000, 0, 0x80). f9C = 0 at the end.
 * Slot 2 of the enemy shot's state table (by f08) St1d_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind1(StgRec *rec) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        if (rec->state == 6) {
            nx = 0;
        } else {
            nx = rec->state + 2;
        }
        rec->state = nx;
        ((StgTail90 *)rec)->shape_u = St1d_enemy_shot_frame_bytes_96[nx & 0xFF];
        ((StgTail90 *)rec)->shape_v = St1d_enemy_shot_frame_bytes_97[rec->state];
        ((StgTail90 *)rec)->frame_phase = (((StgTail90 *)rec)->frame_phase + 8) & 0x3F; /* store order kept for the match */
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
        if ((s8)rec->f0E == 0 || (rec->f0E = (s8)rec->f0E - 1, (s8)rec->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)rec)->sample_x;
                fx->f1E = ((StgTail90 *)rec)->sample_y;
                fx->f20 = ((StgTail90 *)rec)->sample_z;
                rec->f0E = 2;
            }
        }
        ((StgTail90 *)rec)->sample_x = rec->pos.x;
        ((StgTail90 *)rec)->sample_y = rec->pos.y;
        ((StgTail90 *)rec)->sample_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgTail90 *)rec)->shape_u = 0;
        ((StgTail90 *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, *(u16 *)&rec->f98 + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* pos2 = pos; fix2 = fix; f0B--. If f0B == 0: Pool_defer_class60_free(rec). Otherwise: state = 0 if it was 6, else state + 2; f96 = St1d_enemy_shot_frame_bytes_96[state], f97 = St1d_enemy_shot_frame_bytes_97[state]; f9A = (f9A + 8) & 0x3F; Actor_move_by_heading(rec, f44, f46, f48); then if f0E is 0, or becomes 0 after being decremented: fx = Pool_take_small_effect(); if not NULL: fx kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = f90, f92, f94; f0E = 2. Then f90, f92, f94 = pos.x, y, z. After that, whether or not f0B was 0: if Contact_probe_actor(rec) != 0 or f9C has the mask 0x02000000: f08 = 4, f96 = 0, f97 = 0x40; else if f00 has the mask 1: Nearobj_append_single(&pos, the halfword at f98 + 0x10, 0, 0xA000, f01, the address rec + 0x9C, f0D | 0x08000000, 0, 0x80). f9C = 0 at the end.
 * Slot 3 of the enemy shot's state table (by f08) St1d_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind2(StgRec *rec) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        if (rec->state == 6) { /* matching: nx is computed in the selected arm (computing state + 2 first with a later override changes seven listing lines) */
            nx = 0;
        } else {
            nx = rec->state + 2;
        }
        rec->state = nx;
        ((StgTail90 *)rec)->shape_u = St1d_enemy_shot_frame_bytes_96[nx & 0xFF]; /* matching: the low-byte index mask stays (removing it changes eleven listing lines and shrinks the function by 4 bytes) */
        ((StgTail90 *)rec)->shape_v = St1d_enemy_shot_frame_bytes_97[rec->state];
        ((StgTail90 *)rec)->frame_phase = (((StgTail90 *)rec)->frame_phase + 8) & 0x3F; /* store order kept for the match */
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
        if ((s8)rec->f0E == 0 || (rec->f0E = (s8)rec->f0E - 1, (s8)rec->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)rec)->sample_x;
                fx->f1E = ((StgTail90 *)rec)->sample_y;
                fx->f20 = ((StgTail90 *)rec)->sample_z;
                rec->f0E = 2;
            }
        }
        ((StgTail90 *)rec)->sample_x = rec->pos.x;
        ((StgTail90 *)rec)->sample_y = rec->pos.y;
        ((StgTail90 *)rec)->sample_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgTail90 *)rec)->shape_u = 0;
        ((StgTail90 *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, *(u16 *)&rec->f98 + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later.
 * Slot 4 of the enemy shot's state table (by f08) St1d_enemy_shot_handlers. */
void Stg_enemy_shot_release(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St1d_watch_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St1d_dispatch_watch(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1d_watch_handlers[obj->f08])(obj);
}
