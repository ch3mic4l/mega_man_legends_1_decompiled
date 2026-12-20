/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "nearobj.h"
#include "bearing.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "ovl/st1d_decls.h"
#include "stage_id.h"
/* The three colour bytes at +0x64..+0x66 of the record (StgRec f64 and the low half of f66) as the handlers that load them unsigned (lbu) see them
 * through one pointer (PS1-layout; m7-subrec3): StgBytes64 is the signed (lb) view. Readers: Stg_actor_knockback_step and
 * Stg_actor_update_fade_alt (f0, f1, f2). */
typedef struct {
    u8 red;         /* 0x00 (StgRec 0x64) */
    u8 green;       /* 0x01 (StgRec 0x65) */
    u8 blue;        /* 0x02 (StgRec 0x66) */
} St1dChan64;
PS1_LAYOUT(St1dChan64, 3);
/* Per frame. When f03 == 2, builds f15E from the 5-bit fields of the bytes at +0x64..+0x66; the
 * third byte counts up to 0x10, then the first two rise by 4 until the first is 0x10. Switch on
 * state. Cases 0 and 1 call Position_add_rotated_offset (then f46 += f4E); case 2 and cases 3/4 act when fA7 ==
 * -1 (animation and state changes); case 4 also turns f56 with Bearing_step_yaw. Then Actor_anim_tick_b,
 * fC4 = Contact_move_actor, and when Record_height_probe equals pos.y and mask 0x300000 of the word at +0xC8
 * is 0x100000, plays animation 9 (state 0) or 0xB and sets state = 2. */
void Stg_actor_knockback_step(StgRec *rec) {
    StgTail348B *s2;
    StgHitC4 *s1;
    St1dChan64 *c;
    s32 col;
    u8 r, g, b; /* narrow locals: widening them changes 4 to 13 lines (r 12, g 13, b 4) of the load/shift scheduling */
    s32 v;

    s2 = (StgTail348B *)((u8 *)rec + 0x348); /* PS1-layout */
    s1 = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    if (rec->f03 == 2) {
        c = (St1dChan64 *)((u8 *)rec + 0x64); /* PS1-layout: three colour channel bytes */
        r = c->red & 0x1F; /* c->f0 is read again below: caching it changes 46 lines (724 -> 732 B) */
        g = c->green & 0x1F;
        b = c->blue & 0x1F;
        rec->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        c->blue++;
        col = rec->f15E | ~0x7FFF;
        rec->f15E = col;
        if ((s8)c->blue >= 0x10) {
            rec->f15E = col & 0x7FFF;
            c->blue = 0x10;
            if ((s8)c->red != 0x10) {
                c->red += 4;
                c->green += 4;
            }
        }
    }
    switch (rec->state) {
    case 0:
        Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, (rec->f56 + 0x800) & 0xFFF, rec->vel_x, rec->vel_y, 0);
        rec->vel_y += rec->accel_y;
        break;
    case 1:
        Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, (u16)rec->f56 & 0xFFF, rec->vel_x, rec->vel_y, 0);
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
            if (rec->f03 == 2 && (s1->hit_mask.b.flags & 0x10)) {
                rec->f09 = 8;
                rec->state = 0; /* stored in each arm: one store after the if/else is scheduled after li 0x50/sh f44 */
            } else {
                rec->anim_id = 1;
                Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
                rec->f09 = 0;
                rec->state = 0;
            }
            rec->vel_x = 0x50;
            rec->f0F = 0;
            s2->countdown = 0x78;
            s2->patrol_count = 0;
            s1->hit_mask.b.flags = 0;
            rec->f395 = 0x20;
        }
        if (rec->state == 4) {
            rec->f56 = (u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);
            rec->f56 &= 0xFFF;
        }
        break;
    }
    Actor_anim_tick_b((u8 *)rec);
    s1->contact_result = Contact_move_actor((u8 *)rec); /* fC4 through the s1 pointer, as the original does */
    v = Record_height_probe((u8 *)rec);
    if ((s1->hit_mask.w & 0x300000) == 0x100000 && v == rec->pos.y) {
        /* the animation call is written in each arm: a shared one compiles to a different register use */
        if (rec->state == 0) {
            rec->anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        } else {
            rec->anim_id = 0xB;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        }
        rec->state = 2;
        s1->hit_mask.b.flags |= 0x20;
    }
}

/* Allocates an effect with Pool_take_small_effect; when it is non-NULL sets kind 5, f2 0x80, f3 0x40, f38 =
 * the StgPos at +0x180 and calls Stage_pickup_drop_first(rec, +0x180). Always f08 = 2 and f00 &= 0xFD. */
void Stg_actor_defeat_release(StgRec *rec) {
    StgFx *effect;

    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        effect->flag = 5;
        effect->kind = 0x80;
        effect->f3 = 0x40;
        effect->pos = *(StgPos *)((u8 *)rec + 0x180); /* PS1-layout */
        Stage_pickup_drop_first(rec, (u8 *)rec + 0x180); /* PS1-layout */
    }
    rec->f08 = 2;
    rec->f00 &= 0xFD;
}

/* Calls St1d_actor_reaction_handlers[state](rec). When f387 == 0, rebuilds f15E from the 5-bit fields of the bytes
 * at +0x64..+0x66 and subtracts 4 from the first two (both zeroed and mask 0x8000 set in f15E when
 * the first goes negative); while f15E (as s16) has mask 0x8000 the third byte is decremented,
 * floored at 0. Otherwise f387 -= 1 and f15E = 0x4210. */
void Stg_actor_reaction_step(StgRec *rec) {
    StgBytes64 *c = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s8 v; /* kept s8: s32 gives 10 differing lines (256 -> 252 B) */
    s32 r, g, b;

    PS1_FN(StgFn, St1d_actor_reaction_handlers[rec->state])(rec);
    v = *(s8 *)&rec->f387;
    if (v == 0) {
        r = c->red & 0x1F;
        g = c->green & 0x1F;
        b = c->blue & 0x1F;
        rec->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        c->red -= 4;
        c->green -= 4;
        if (c->red < 0) {
            c->red = 0;
            c->green = 0;
            rec->f15E |= 0x8000;
        }
        if ((s16)rec->f15E & 0x8000) {
            c->blue--;
            if (c->blue < 0) {
                c->blue = 0;
            }
        }
    } else {
        rec->f387 = v - 1;
        rec->f15E = 0x4210;
    }
}

/* Starts reaction animation D/E from the hit flag and saves the actor heading.
 * Enters state 1 with a one-frame tint hold and all three channels at 0x10. */
/* FAKEMATCH(D7): the +0x348 reaction pointer is formed before Actor_anim_select_yaw_pose and used once after it (D7, refused 2026-11-02; R2 is for real members only, 2026-11-11) */
void Stg_actor_reaction_begin(StgRec *actor) {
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

/* Calls Stg_actor_reaction_turn_quarter(rec), sets f387 = 1 and the three bytes at +0x64..+0x66 to 0x10. */
void Stg_actor_reaction_turn_hold_tint(StgRec *rec) {
    StgBytes64 *c = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout: three colour channel bytes */

    Stg_actor_reaction_turn_quarter((StgRec *)rec);
    rec->f387 = 1;
    c->red = 0x10;
    c->green = 0x10;
    c->blue = 0x10;
}

/* Sets fAC = 2, calls Actor_anim_select_yaw_pose(rec, 2, 0), then state = 3, f44 = 0x1E0, f382 = 0x10, f387 =
 * 0xF and the bytes at +0x64..+0x66 = 0x10. */
void Stg_actor_reaction_run_start(StgRec *rec) {
    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    rec->state = 3;
    rec->vel_x = 0x1E0;
    rec->f382 = 0x10;
    rec->f387 = 0xF;
    *(u8 *)((u8 *)rec + 0x64) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0x65) = 0x10; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0x66) = 0x10; /* PS1-layout */
}

/* When mask 0xF00 of fC4 is set or f80 > 0x200000 (unsigned), sets f380 = (f56 + 0x800) & 0xFFF,
 * fAC = 0xE if f380 < f56 else 0xD, calls Actor_anim_select_yaw_pose(rec, fAC, 0), sets state = 4, reloads the heading and stores it through the real heading member and returns. Otherwise calls
 * Actor_move_by_heading(rec, f44, 0, 0). */
/* FAKEMATCH(D7, ps1-split, edited body): the +0x348 base survives animation for one store (D7, 2026-11-02). PS1_SET_HALF_VIA stores at +0x38 on PS1 and to f380 on PC (R1, 2026-11-19). */
void Stg_actor_reaction_run(StgRec *rec) {
    StgSub *sub = &rec->sub;
    if ((rec->fC4 & 0xF00) || (u32)rec->f80 > 0x200000U) {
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

/* When f56 equals f380, sets f44 = 0x50, f09 = 0, state = 0, f0F = 0, the byte at +0x384 = 0, fAC
 * = 1, fCA &= 0xFE and calls Actor_anim_select_yaw_pose(rec, 1, 0). Otherwise f56 is lowered by 0x80 if f380 <
 * f56, else raised by 0x80. Either way f56 is then masked with 0xFFF. */
void Stg_actor_reaction_turn_back(StgRec *rec) {
    /* kept s16: an s32 local changes twelve instructions and shrinks the function by 8 bytes */
    s16 cur;

    cur = rec->f56;

    if (cur == rec->f380) {
        rec->vel_x = 0x50;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->f384 = 0;
        rec->anim_id = 1;
        rec->fCA = rec->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    } else {
        rec->f56 = (rec->f380 < cur) ? cur - 0x80 : cur + 0x80;
    }
    rec->f56 = (u16)rec->f56 & 0xFFF;
}

/* Update collision flags and read the ground height after the mode handler.
 * A ground surface at least 0x10 below pos2.y starts the hop (mode 5, animation 6);
 * Y increases downward. Otherwise place the actor at the ground height and
 * update its fixed-point vertical position. */
void Stg_actor_ground_follow(StgRec *rec) {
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

/* Copies pos to pos2 and fix to fix2, sets f15E = 0x4210 and sub.f6 = rand(), and f56 =
 * (Bearing_between_svec(position at +0x14 of Nearobj_lookup_id(f0C), pos) + 0x800) & 0xFFF. Calls
 * Subcity_linked_part_handlers[f08](h), then zeroes the words f320, +0x328, +0x330 and f338. */
void Stg_linked_part_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    rec->f15E = 0x4210;
    rec->sub.f6 = rand();
    rec->f56 = (Bearing_between_svec((SVECTOR *)(Nearobj_lookup_id(rec->f0C) + 0x14), (SVECTOR *)&rec->pos) + 0x800) & 0xFFF;  /* PS1-layout: the target object's position at +0x14 */
    PS1_FN(StgFnU8, Subcity_linked_part_handlers[rec->f08])((u8 *)rec);
    *(u32 *)&rec->f320 = 0;
    STG_SET_HALF_PAIR(rec->f328, rec->f32A, 0, 0);
    STG_SET_HALF_PAIR(rec->f330, rec->f332, 0, 0);
    rec->f338 = 0;
}

/* Subcity_linked_part_handlers[0], the set-up step of the part Stg_linked_part_run steps (step 1 is Stg_step_linked_part_damage): the bank (Table_lookup_entry_stage), the draw scale,
 * animation 0 (Actor_anim_select_no_yaw_pose), its matrix f160 copied from row f03 of the record Nearobj_lookup_id(f0D) returns (also passed to
 * Actor_joint_pose_build), the hit points f6E / fB0 / fB2 and byte +0x73 from its D_80098844 descriptor, mode f08 = 1, mask 0x02 of f0E. */
void Stg_linked_part_init(u8 *h) {
    StgRec *rec = (StgRec *)h;
    u8 *joint_src;
    u8 *row;
    s32 hp;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x10001000;
    STG_SET_SCALEZ_COLOUR(rec, 0x1000, 0); /* f15E is set again below */
    rec->f08 = 1;
    rec->prev_anim_id = 0;
    rec->anim_id = 0;
    Actor_anim_select_no_yaw_pose((u8 *)rec, 0, 0);
    joint_src = Nearobj_lookup_id(rec->f0D);
    row = joint_src + ((u32)rec->f03 << 5); /* PS1-layout: joint_src is the record at the pointer Nearobj_lookup_id returns; its 0x20-byte rows start at +0x208 */
    rec->root_matrix = *(MATRIX *)(row + 0x208); /* PS1-layout */
    Actor_joint_pose_build((u8 *)rec, (MATRIX *)(joint_src + (((u32)rec->f03 << 5) + 0x208))); /* PS1-layout */
    rec->f15E = 0x4210;
    rec->f78 = 0;
    hp = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 6; /* PS1-layout: byte +8 of the translated per-kind record */
    rec->f6E = hp;
    rec->fB0 = hp;
    rec->fB2 = hp;
    *((u8 *)rec + 0x73) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA]; /* PS1-layout: a byte inside f70 */
    rec->f0E |= 2; /* after the f73 store in the source: earlier, cc1 reloads D_80098844 */
}

extern u32 Subcity_linked_part_mode_handlers[];

/* PS1-layout: the effect block at +0x308 of the record: three fixed-point words and the 16-bit position they round to (Position_add_rotated_offset's arguments), four
 * 8-byte effect records (Nearobj_append_single's last record argument), a halfword at +0x42 and a byte at +0x48. */
typedef struct {
    s32 fix[3];     /* 0x00 (0x308) */
    u8 pad0C[0x4];
    s16 pos[4];     /* 0x10 (0x318), the fourth halfword is the pad */
    u8 eff18[8];    /* 0x18 (0x320) */
    u8 eff20[8];    /* 0x20 (0x328) */
    u8 eff28[8];    /* 0x28 (0x330) */
    u8 eff30[8];    /* 0x30 (0x338) */
    u8 pad38[0xA];
    u16 flinch_damage; /* 0x42 (0x34A) */
    u8 pad44[0x4];
    s8 f48;         /* 0x48 (0x350) */
    u8 pad49[0x3];
} St1dFx308;
PS1_LAYOUT(St1dFx308, 0x4C);

/* Per frame. o1 = Nearobj_lookup_id(f0C), o2 = Nearobj_lookup_id(f0D). When f09 != 2, decrements the
 * halfword at +0x34A if nonzero. With mask 0x02 of f0E clear and the low halfword of the word at
 * +0x328 nonzero, subtracts that word from f6E on this record and on o1, sets o1.f0F to 1 (f03 ==
 * 0) or 2, then on f6E < 0 sets f09 = 2 (and f0D or f0E = -1 on o1 and o2), else adds the halfword
 * to the tail counter f42 and plays sound 0xA2 (counter reset, o1.f0C |= 0x40) or 0xA0; f15E =
 * 0x7FFF. With that halfword zero, the words at f320, +0x330 and f338 (mask 0x00FFFFFF) each play
 * sound 0xA3; with mask 0x02 set the same applies once o1.f0F is 0 (otherwise f15E = 0x7FFF and
 * o1.f0F -= 1), including +0x328. Then, unless f09 is 2, f09 = 0 or 1 by mask 0x40 of f0E. Always
 * Subcity_linked_part_mode_handlers[f09](h), Actor_anim_step_pose and Actor_joint_pose_build; when f09 != 2 the pose build
 * follows an f160 matrix copy from o2 (done twice when mask 0x80 of o1.f0C is set) and four
 * Position_add_rotated_offset and Nearobj_append_single effect spawns (0xC8 from f180[0], 0x46 three times from f180[7])
 * follow it, then it returns; when f09 == 2 the pose is built from f160 as it is. */
/* Apply hits to the attached part and its owner, or detach it below zero HP.
 * While attached, rebuild its pose from the joint and place the hit effects. */
void Stg_step_linked_part_damage(u8 *part_bytes) {
    StgRec *part = (StgRec *)part_bytes;
    St1dFx308 *effect_work = (St1dFx308 *)((u8 *)part + 0x308); /* PS1-layout */
    StgRec *owner;
    u8 *joint_source;
    s32 hit_word;
    s16 hit_damage; /* a halfword (as s32: 15 differing lines, 1,692 B against 1,700) */
    s32 sound_id;
    StgPos *impact_pos;

    owner = (StgRec *)Nearobj_lookup_id(part->f0C);
    joint_source = Nearobj_lookup_id(part->f0D);
    if (part->f09 != 2) {
        if (effect_work->flinch_damage != 0) {
            effect_work->flinch_damage--;
        }
        if (!(part->f0E & 2)) {
            hit_word = *(s32 *)((u8 *)part + 0x328); /* PS1-layout: a word over f328 and f32A */
            hit_damage = hit_word; /* a narrow copy of the hit word: the original keeps it in a second register for the counter update below */
            if (hit_damage != 0) {
                part->fB2 = part->f6E;
                part->f6E = (u16)part->f6E - hit_word;
                owner->fB2 = owner->f6E;
                owner->f6E = (u16)owner->f6E - hit_word;
                if (part->f03 == 0) {
                    owner->f0F = 1;
                } else {
                    owner->f0F = 2;
                }
                if (part->f6E < 0) {
                    owner = (StgRec *)Nearobj_lookup_id(part->f0C);
                    part->f09 = 2;
                    effect_work->f48 = 0x3C;
                    part->root_matrix = *(MATRIX *)(joint_source + ((u32)part->f03 << 5) + 0x208); /* PS1-layout */
                    if (part->f03 == 0) {
                        owner->f0D = -1;
                        ((StgRec *)joint_source)->f0D = -1;
                    } else {
                        *(s8 *)&owner->f0E = -1; /* a signed byte store: the u8 field would store 0xFF */
                        *(s8 *)&((StgRec *)joint_source)->f0E = -1;
                    }
                } else {
                    effect_work->flinch_damage += hit_damage;
                    /* the sound id and the position pointer are set in each arm (a shared pointer or a preset id compiles differently) */
                    if ((u32)effect_work->flinch_damage >= PS1_P(u8, PS1_P(u32, D_80098844)[part->f02])[9]) {
                        sound_id = 0xA2;
                        effect_work->flinch_damage = 0;
                        impact_pos = &part->pos;
                        owner->f0C |= 0x40;
                    } else {
                        sound_id = 0xA0;
                        impact_pos = &part->pos;
                    }
                    Sound_queue_command_at(sound_id, impact_pos);
                }
                part->f15E = 0x7FFF;
            } else {
                /* the three hit tests are written out here and again below: cc1 merges their tails */
                if (*(u32 *)&part->f320 & 0x00FFFFFF) {
                    Sound_queue_command_at(0xA3, &part->pos);
                }
                if (*(u32 *)((u8 *)part + 0x330) & 0x00FFFFFF) { /* PS1-layout: a word over f330 and f332 */
                    Sound_queue_command_at(0xA3, &part->pos);
                }
                if (part->f338 & 0x00FFFFFF) {
                    Sound_queue_command_at(0xA3, &part->pos);
                }
            }
        } else if ((s8)owner->f0F != 0) {
            part->f15E = 0x7FFF;
            owner->f0F--;
        } else {
            if (*(u32 *)((u8 *)part + 0x328) & 0x00FFFFFF) { /* PS1-layout: a word over f328 and f32A */
                Sound_queue_command_at(0xA3, &part->pos);
            }
            if (*(u32 *)&part->f320 & 0x00FFFFFF) {
                Sound_queue_command_at(0xA3, &part->pos);
            }
            if (*(u32 *)((u8 *)part + 0x330) & 0x00FFFFFF) { /* PS1-layout: a word over f330 and f332 */
                Sound_queue_command_at(0xA3, &part->pos);
            }
            if (part->f338 & 0x00FFFFFF) {
                Sound_queue_command_at(0xA3, &part->pos);
            }
        }
        if (part->f09 != 2) {
            if (!(part->f0E & 0x40)) {
                part->f09 = 0;
            } else {
                part->f09 = 1;
            }
        }
    }
    PS1_FN(StgFn, Subcity_linked_part_mode_handlers[part->f09])(part);
    if (part->f09 != 2) {
        Actor_anim_step_pose(part);
        part->root_matrix = *(MATRIX *)(joint_source + ((u32)part->f03 << 5) + 0x208); /* PS1-layout */
        Actor_joint_pose_build((u8 *)part, (MATRIX *)(joint_source + (((u32)part->f03 << 5) + 0x208))); /* PS1-layout */
        if ((s8)owner->f0C & 0x80) {
            Actor_anim_step_pose(part);
            part->root_matrix = *(MATRIX *)(joint_source + ((u32)part->f03 << 5) + 0x208); /* PS1-layout */
            Actor_joint_pose_build((u8 *)part, (MATRIX *)(joint_source + (((u32)part->f03 << 5) + 0x208))); /* PS1-layout */
        }
        /* the three halfword stores come before the three fixed-point words, in each of the four blocks */
        effect_work->pos[0] = part->f180[0].vx;
        effect_work->pos[1] = part->f180[0].vy + 0x28;
        effect_work->pos[2] = part->f180[0].vz;
        effect_work->fix[0] = (u32)(s32)effect_work->pos[0] << 16;
        effect_work->fix[1] = (u32)(s32)effect_work->pos[1] << 16;
        effect_work->fix[2] = (u32)(s32)effect_work->pos[2] << 16;
        Position_add_rotated_offset(effect_work->pos, effect_work->fix, part->f56 & 0xFFF, -0x320, 0, 0);
        Nearobj_append_single((u8 *)effect_work->pos, 0xC8, 0, 0x8000, part->f01, effect_work->eff18, (s8)part->f73 | 0x04080000, 0, 0x80);
        effect_work->pos[0] = part->f180[7].vx;
        effect_work->pos[1] = part->f180[7].vy + 0x78;
        effect_work->pos[2] = part->f180[7].vz;
        effect_work->fix[0] = (u32)(s32)effect_work->pos[0] << 16;
        effect_work->fix[1] = (u32)(s32)effect_work->pos[1] << 16;
        effect_work->fix[2] = (u32)(s32)effect_work->pos[2] << 16;
        Position_add_rotated_offset(effect_work->pos, effect_work->fix, part->f56 & 0xFFF, -0xF00, 0, 0x820);
        Nearobj_append_single((u8 *)effect_work->pos, 0x46, 0, 0x8000, part->f01, effect_work->eff28, (s8)part->f73 | 0x04080000, 0, 0x80);
        effect_work->pos[0] = part->f180[7].vx;
        effect_work->pos[1] = part->f180[7].vy + 0x78;
        effect_work->pos[2] = part->f180[7].vz;
        effect_work->fix[0] = (u32)(s32)effect_work->pos[0] << 16;
        effect_work->fix[1] = (u32)(s32)effect_work->pos[1] << 16;
        effect_work->fix[2] = (u32)(s32)effect_work->pos[2] << 16;
        Position_add_rotated_offset(effect_work->pos, effect_work->fix, part->f56 & 0xFFF, -0xF00, 0, -0x820);
        Nearobj_append_single((u8 *)effect_work->pos, 0x46, 0, 0x8000, part->f01, effect_work->eff30, (s8)part->f73 | 0x04080000, 0, 0x80);
        effect_work->pos[0] = part->f180[7].vx;
        effect_work->pos[1] = part->f180[7].vy + 0x78;
        effect_work->pos[2] = part->f180[7].vz;
        effect_work->fix[0] = (u32)(s32)effect_work->pos[0] << 16;
        effect_work->fix[1] = (u32)(s32)effect_work->pos[1] << 16;
        effect_work->fix[2] = (u32)(s32)effect_work->pos[2] << 16;
        Position_add_rotated_offset(effect_work->pos, effect_work->fix, part->f56 & 0xFFF, -0xF00, 0, 0);
        Nearobj_append_single((u8 *)effect_work->pos, 0x46, 0, 0x8000, part->f01, effect_work->eff20, (s8)part->f73 | 0x04080000, 0, 0);
        return;
    }
    Actor_anim_step_pose(part);
    Actor_joint_pose_build((u8 *)part, &part->root_matrix);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1d_defer_record_3C0_free_B5B4(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* Selects a clip from the linked record's low flag bit and f0E.
 * Restarts playback only when the selected clip differs from fAD.
 * CC1 cross-jumps the repeated store-and-compare tail. */
void Subcity_select_actor_clip_from_flags(StgRec *actor) {
    if (!(Nearobj_lookup_id(actor->f0C)[0xC] /* PS1-layout */ & 1)) {
        actor->anim_id = 1;
        if (actor->prev_anim_id != 1) {
            actor->prev_anim_id = 1;
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        }
    } else if (actor->f0E & 4) {
        actor->anim_id = 0;
        if (actor->prev_anim_id != 0) {
            actor->prev_anim_id = 0;
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        }
    } else if (actor->f0E & 8) {
        actor->anim_id = 3;
        if (actor->prev_anim_id != 3) {
            actor->prev_anim_id = 3;
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        }
    } else if (actor->f0E & 0x10) {
        actor->anim_id = 4;
        if (actor->prev_anim_id != 4) {
            actor->prev_anim_id = 4;
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        }
    } else if (actor->f0E & 0x20) {
        actor->anim_id = 5;
        if (actor->prev_anim_id != 5) {
            actor->prev_anim_id = 5;
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        }
    }
}

/* Runs the state handler of a stage record: calls the function that the table Subcity_linked_part_clip_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *obj) {
    PS1_FN(StgFn, Subcity_linked_part_clip_handlers[obj->state])(obj);
}

/* When mask 0x04 of f0E is clear, sets fAC = fAD = 5, calls Actor_anim_select_no_yaw_pose(rec, fAC, 0),
 * increments state and returns. Otherwise f09 = 0. */
void Subcity_start_actor_clip_5_unless_f0E_bit_2(StgRec *rec) {
    if (!(rec->f0E & 4)) {
        rec->anim_id = 5;
        rec->prev_anim_id = 5;
        Actor_anim_select_no_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        rec->state = rec->state + 1;
        return;
    }
    rec->f09 = 0;
}

/* When fA7 == -1, sets state = 0 and f09 = 0. */
void Subcity_wait_actor_fa7_then_mode_0(StgRec *rec) {
    if (rec->fA7 == -1) {
        rec->state = 0;
        rec->f09 = 0;
    }
}

typedef struct {
    u8 idx;     /* 0x00 */
    u8 pad1;
    StgPos pos; /* 0x02 */
} StgOfsEnt;

extern StgOfsEnt Subcity_timed_effect_point_offsets[8];

typedef struct {
    u8 pad00[0x38];
    StgPos offset;
    u8 pad40[6];
    u8 selector;
    u8 pad47;
    s8 countdown;
} St1dPointWork;
PS1_LAYOUT(St1dPointWork, 0x4A);
STATIC_ASSERT(STG_OFF(St1dPointWork, selector) == 0x46, st1d_point_selector);
STATIC_ASSERT(STG_OFF(St1dPointWork, countdown) == 0x48, st1d_point_countdown);

/* While the countdown at +0x350 runs, periodically spawns an effect
 * at a table-selected actor point plus its stored offset. Zero countdown
 * selects f08 = 2; the actor identity is unknown. */
/* FAKEMATCH(ps1-split, narrow-latch, edited body): registered unaligned eight-byte copy and a bounded register-only selector copy (P-Q1, 2026-11-29). Fixture st1d_St1d_step_countdown_point_fx retained. */
void St1d_step_countdown_point_fx(StgRec *rec) {
    St1dPointWork *work = (St1dPointWork *)((u8 *)rec + 0x308); /* PS1-layout: owned work area, offset vector and two control bytes. */
    /* P-Q1 (2026-11-29): register-only copy fits 0..7; widening merges the two table strides. */
    u8 position_row;
    u8 *fx;
    u32 slot, point_index;

    if (work->countdown != 0) {
        if ((work->countdown & 3) == 0) {
            slot = Subcity_timed_effect_point_offsets[work->selector & 7].idx;
            position_row = work->selector & 7;
            PS1_COPY_BYTES8(work->offset, Subcity_timed_effect_point_offsets[position_row].pos); /* PS1-layout: an unaligned 8-byte copy from the table entry's +2 to +0x340 */
            fx = Pool_take_small_effect();
            if (fx != NULL) {
                fx[0] = 5; /* PS1-layout */
                fx[2] = 0x80; /* PS1-layout */
                fx[3] = 0x40; /* PS1-layout */
                fx[0xD] = work->selector & 3; /* PS1-layout */
                point_index = slot;
                ((StgFx *)fx)->pos.x = rec->f180[point_index].vx + (u16)work->offset.x; /* PS1-layout */
                ((StgFx *)fx)->pos.y = rec->f180[point_index].vy + (u16)work->offset.y; /* PS1-layout */
                ((StgFx *)fx)->pos.z = rec->f180[point_index].vz + (u16)work->offset.z; /* PS1-layout */
            }
        }
    } else {
        rec->f08 = 2;
    }
    work->countdown = work->countdown - 1;
}

/* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
 * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at St1d_gunner_handlers[byte +8] runs on the record, and
 * the word at +0x350 is cleared. */
void Stg_gunner_run(ObjHdr *h) {
    u8 *raw = (u8 *)h;
    *(Bytes8U *)&raw[0x2C] = *(Bytes8U *)&raw[0x14]; /* PS1-layout: an unaligned 8-byte copy from +0x14 to +0x2C (see the comment above the function) */
    ((StgRec *)raw)->f34 = (u32)((StgRec *)raw)->f1C;
    ((StgMove *)raw)->fix2.y = ((StgRec *)raw)->f20;
    ((StgMove *)raw)->fix2.z = ((StgRec *)raw)->f24;
    ((StgRec *)raw)->f40 = ((StgRec *)raw)->f28;
    *(Bytes8U *)&raw[0x5C] = *(Bytes8U *)&raw[0x54]; /* PS1-layout: an unaligned 8-byte copy from +0x54 to +0x5C (see the comment above the function) */
    ((StgRec *)raw)->f15E = 0x4210;
    ((StgRec *)raw)->f3B2 = rand();
    PS1_FN(StgFn, St1d_gunner_handlers[((StgRec *)raw)->f08])((StgRec *)raw);
    *(u32 *)&raw[0x350] = 0; /* PS1-layout: a word over f350 and f352 */
}

extern u8 St1d_actor_record_ground_probe_vector[];

typedef struct StgTmr {
    s16 state_timer; /* the state timer (record +0x1D8) */
    s16 step_count; /* countdown of the current step */
    s8 fx_wait; /* frames until the next effect */
    u8 burst_count;
    u8 volley_index; /* effect counter, wraps at 0x10 */
    u8 f7;
} StgTmr;
PS1_LAYOUT(StgTmr, 8);

/* Sets up an actor of stage 29 (`actor` is its record; the set-up half of a per-frame step, caller not traced): clears the counters at +0x54 / +0x58 and
 * the motion words +0x350 / +0x354, sets flag 2, copies the low nibble of byte +3 to byte +0xF and registers the record (Table_lookup_entry_stage, with the address of byte
 * +0xF). The byte +0x3B4 gets 0x28 when the high nibble of byte +3 is clear, else 8; the group at +0x348 gets its halfword +0x66 cleared, the word +0x60
 * the ground result of Contact_move_actor and the halfword +0x64 the actor's heading (+0x56) turned by half a circle (+0x800, 12 bits). Byte +0x73 comes from byte +0xA of the
 * per-kind record D_80098844[byte +2], the hit points +0x6E / +0xB0 / +0xB2 from its byte +8 shifted left 5; the animation number +0xAC and the state bytes
 * +9 / +0x74 / +0xAD are cleared, f08 = 1, the handler table pointer +0x78 is St1d_actor_record_ground_probe_vector and the colour f15E = 0x4210; Chase_init sets up the group's
 * +0x360 record (7, -0x60) and Actor_anim_select_yaw_pose starts the animation. What the actor is is not decoded. */

/* Kind 0x57 in the class-0x20 dispatcher: 0x3C0-byte pool slots.
 * This owns the timer and gunner regions; no generic prefix view is used. */
typedef struct StgGunner348 {
u16 flags; s16 f02, f04, f06; u32 f08, f0C;
u8 pad10[8]; u8 chase[0x10]; u8 pad28[0x38]; u32 ground; s16 heading, countdown;
} StgGunner348;
PS1_LAYOUT(StgGunner348, 0x68);
typedef struct StgGunnerRec {
STG_REC_HEAD_PREFIX u8 f0F; STG_REC_010 STG_REC_0C4_GENERIC STG_REC_0CC SVECTOR f180[11]; StgTmr timer; u8 pad1E0[0xE8]; STG_REC_2C8 STG_REC_308_HEAD
StgGunner348 gunner; u8 pad3B0[4]; u8 f3B4;
} StgGunnerRec;
PS1_LAYOUT(StgGunnerRec, 0x3B8);
STATIC_ASSERT(STG_OFF(StgGunnerRec, timer) == 0x1D8, gunner_timer);
STATIC_ASSERT(STG_OFF(StgGunnerRec, gunner) == 0x348, gunner_region);

/* FAKEMATCH(D7, edited body): the timer address is held across a call; its assignment is below the header stores (2026-11-11 D7 R2 requires declaration initialisation). Initialising it at declaration misses 7 lines; a direct member store misses 21. Fixture st1d_Stg_init_actor_record kept. */
void Stg_init_actor_record(StgRec *actor) {
    StgTmr *tmr;
    StgGunner348 *group;
    s32 hit_points;

    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    actor->f0F = actor->f03 & 0xF;
    group = &((StgGunnerRec *)actor)->gunner; /* PS1-layout: the group at +0x348 */
    tmr = &((StgGunnerRec *)actor)->timer; /* PS1-layout: the state timer record at +0x1D8, taken up front like the group, as the sibling steps do (Stg_gunner_update, Stg_gunner_attack_step) */
    Table_lookup_entry_stage((u8 *)actor, &actor->f0F); /* PS1-layout: the address of f0F as a byte pointer */
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* f15E is set again below */
    ((StgGunnerRec *)actor)->gunner.f08 = 0; /* PS1-layout */
    ((StgGunnerRec *)actor)->gunner.f0C = 0; /* PS1-layout */
    if (!(actor->f03 & 0xF0)) {
        actor->f3B4 = 0x28;
    } else {
        actor->f3B4 = 8;
    }
    group->countdown = 0; /* PS1-layout */
    tmr->state_timer = 0;
    actor->f73 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA]; /* PS1-layout */
    Chase_init(group->chase, 7, -0x60); /* PS1-layout */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 5;
    actor->anim_id = 0;
    actor->f08 = 1;
    actor->f15E = 0x4210;
    actor->f78 = PS1_A(St1d_actor_record_ground_probe_vector);
    actor->f09 = 0;
    actor->f74 = 0;
    actor->vel_x = 0x140;
    actor->prev_anim_id = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0); /* the (u8) cast makes the reload an lbu, as the original (formlint: without it 1 differing line) */
    group->ground = Contact_move_actor((u8 *)actor); /* PS1-layout */
    group->heading = (actor->f56 + 0x800) & 0xFFF; /* PS1-layout */
}


/* Slot 1 (the per-frame update) of the gunner's mode table (st1d St1d_gunner_handlers; slot 0 Stg_init_actor_record). Takes the hit damage
 * at +0x350 from f6E: at 0 or below it goes to Stg_gunner_defeat_bursts (f09 5); else a build-up past 0x10 x descriptor byte 9
 * sends it to Stg_gunner_recover_to_attack (f09 4, sound 0xA2), a lighter hit to Stg_gunner_face_player (f09 3, sound 0xA0). Then
 * runs its f09 state (St1d_gunner_mode_handlers), steps its animation and ground height, and calls Shadow_queue_actor (f00 mask 0x02) and the near-
 * object append Nearobj_append_single (+0x3B4 mask 0x08). */
void Stg_gunner_update(StgRec *rec) {
    StgActTail *s;
    u32 step;
    u16 t;
    u16 t2;
    u16 cnt;
    StgTmr *e;
    s16 y;
    u8 st;

    s = (StgActTail *)((u8 *)rec + 0x348); /* PS1-layout */
    e = (StgTmr *)((u8 *)rec + 0x1D8); /* PS1-layout; set before the call: the original keeps this address in s2 from the start */
    if (Chase_step_toward_player((u8 *)rec + 0x360 /* PS1-layout */, (u8 *)rec) == 0) {
        s->flags &= 0xEF;
    } else {
        s->flags |= 0x10;
    }
    t = s->damage_total;
    if (t != 0) {
        s->damage_total = t - 1;
    }
    step = s->hit_damage & 0x00FFFFFF; /* a 24-bit damage step, not an OT address: written 0x00FFFFFF for the pc-check otmask lint */
    if (step != 0) {
        rec->fB2 = rec->f6E;
        rec->f6E -= step;
        t2 = rec->f6E; /* narrow copy: testing rec->f6E again reloads it with lh */
        if ((s16)t2 <= 0) {
            s->flags &= 0xF7;
            rec->anim_id = 9;
            rec->f09 = 5;
            rec->prev_anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
            e->state_timer = 0;
            e->burst_count = 0;
        } else {
            st = s->flags;
            cnt = s->damage_total + step;
            s->damage_total = cnt;
            if (!(st & 4)
                && cnt >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9] * 0x10 /* PS1-layout: byte +9 of the per-kind record */) {
                s->flags = st | 4;
                s->damage_total = 0;
                rec->anim_id = 9;
                rec->f09 = 4;
                rec->state = 0;
                rec->prev_anim_id = 9;
                Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                Sound_queue_command_at(0xA2, &rec->pos);
            } else {
                Sound_queue_command_at(0xA0, &rec->pos);
                st = rec->f09;
                if (st != 2 && st != 4) {
                    rec->f09 = 3;
                    if ((u8)rec->anim_id == 0) {
                        rec->anim_id = 1;
                        rec->prev_anim_id = 1;
                        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                    }
                }
            }
            rec->f15E = 0x7FFF;
        }
    }
    if (s->flags & 8) {
        st = rec->f09;
        if (st != 2 && ((s->contact & 0xF00) || st == 1)) {
            rec->f09 = 1;
        }
    }
    PS1_FN(StgFn, St1d_gunner_mode_handlers[rec->f09])(rec);
    Actor_anim_tick_b(rec);
    if (rec->fA6 & 0x40) {
        Sound_queue_command_at(0x1BD, &rec->pos);
    }
    s->contact = Contact_move_actor((u8 *)rec);
    y = Record_height_probe((u8 *)rec);
    rec->pos.y = y;
    rec->f20 = (u32)y << 16;
    if ((s->flags & 8) && rec->f09 != 1 && (s->contact & 0xF00)) {
        s->heading = (rec->f56 + 0x800) & 0xFFF;
        if (rec->f56 - rec->prev_rot_y > 0) {
            rec->f0C = 0;
        } else {
            rec->f0C = 1;
        }
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xA0, 0x200, 0);
    }
    if (s->flags & 8) {
        s->near_x = rec->f180[0].vx;
        s->near_y = rec->f180[0].vy - 0x2E;
        s->near_z = rec->f180[0].vz;
        Nearobj_append_single((u8 *)s, 0xE0, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, *((s8 *)rec + 0x73) /* PS1-layout: a byte inside f70 */ | 0x04080000, 0, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1d_defer_record_3C0_free_BE74(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* The gunner's idle state (entry 0 of its f09 table): while mask 0x20 of f3B4 is set, every 0x78 frames it picks from
 * f3B2 to stand, turn left or right, or walk, and steps that (Actor_move_by_heading); mask 0x10 of f3B4 (the player noticed)
 * sets mask 0x20 and sends it to the attack state (f09 2). Also in st1a. */
void Stg_gunner_wander(StgRec *rec) {
    u8 *s2 = (u8 *)rec + 0x348; /* PS1-layout */
    s16 t; /* NEEDED: s16: as s32, 17 differing lines, size 400 -> 396 B */
    u32 k;
    u32 st;
    u32 flags;
    s16 *tmr = &rec->f1D8; /* the stores of 0x78 and 0 go through this pointer, the other accesses name the field: matching form */

    if (rec->f3B4 & 0x20) {
        t = rec->f1D8;
        if (t == 0) {
            k = rec->f3B2 & 0xF;
            if (k < 4U) {
                rec->state = 1;
            } else if (k < 7U) {
                rec->state = 2;
            } else if (k < 0xAU) {
                rec->state = 3;
            } else {
                rec->state = 0;
                rec->anim_id = 0;
                Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
            }
            *tmr = 0x78;
        } else {
            rec->f1D8 = t - 1;
        }
        if (rec->state != 0) {
            if ((u8)rec->anim_id != 1) {
                rec->anim_id = 1;
                Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
                rec->prev_anim_id = rec->anim_id;
            }
            st = rec->state;
            if (st == 1) {
                rec->f56 = (rec->f56 + 0x20) & 0xFFF;
            } else if (st == 2) {
                rec->f56 = (rec->f56 - 0x20) & 0xFFF;
            }
            Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        }
    }
    flags = s2[0x6C]; /* PS1-layout: f3B4 (+0x3B4) through s2, the record + 0x348 the asm keeps in its own register */
    if (flags & 0x10) {
        s2[0x6C] = flags | 0x20; /* PS1-layout: f3B4 (+0x3B4) through s2, the record + 0x348 the asm keeps in its own register */
        rec->f09 = 2;
        rec->f0B = 0;
        *tmr = 0;
    }
}

/* Entry 1 of the gunner's f09 table: turns f56 by 0x20 a frame (direction by f0C) until it equals the home heading at
 * +0x3AC, then goes idle (f09 0, f1D8 0). Also in st1a. */
void Stg_gunner_turn_home(StgRec *rec) {
    s16 heading; /* NEEDED: `heading` stays s16: as s32 it changes 6 differing lines, size 76 -> 68 B */

    heading = rec->f56;
    if (heading == *(s16 *)((u8 *)rec + 0x3AC) /* PS1-layout */) {
        rec->f09 = 0;
        rec->f1D8 = 0;
        return;
    }
    /* the store is written in each arm: a shared one puts the sum in v0 and drops the a1 copy */
    if (rec->f0C == 0) {
        rec->f56 = (heading + 0x20) & 0xFFF;
    } else {
        rec->f56 = (heading - 0x20) & 0xFFF;
    }
}

extern u32 St1d_gunner_attack_pickers[];
void Stg_gunner_fire_shot(StgRec *rec, s32 mode);

/* The gunner's attack state (entry 2 of its f09 table): turns to the player and walks (f0B 0), runs the pattern pick
 * (Stg_gunner_pick_attack by f03), then fires by f0B: 1 single shots while the animation runs, 2 a timed burst,
 * 3 volleys of four (sounds 0x1BF..0x1C2), each through Stg_gunner_fire_shot; when the animation ends it returns to
 * f0B 0 with a 0x2D-frame wait. Without mask 0x10 of f3B4 and with f0B 0 it clears f09, state and f1D8. Also in st1a. */
void Stg_gunner_attack_step(StgRec *rec) {
    StgTmr *e = (StgTmr *)((u8 *)rec + 0x1D8); /* PS1-layout */
    /* one local per use: cc1 gives a reused local one register and the original uses others */
    /* matching forms, the widths too: word locals for tm and k1 give 1256 bytes, for nx and t3 1252 (the original is 1260); k2 and k3 keep the signed byte loads, f keeps the unsigned load of the signed fA6 (a word local changes the byte-load instruction) */
    s16 tm;
    s8 k1;
    s8 k2; /* kept s8: s32 gives 1 differing line */
    s8 k3; /* kept s8: s32 gives 1 differing line */
    s8 nx; /* kept s8: s32 gives 30 differing lines (1260 -> 1252 B) */
    s16 t3; /* kept s16: s32 gives 28 differing lines (1260 -> 1252 B) */
    u8 f; /* kept u8: u32 or s32 gives 1 differing line */
    s32 id;

    if ((rec->f3B4 & 0x10) || rec->f0B != 0) {
        if (rec->f0B < 2U) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56 & 0xFFF, 0x20)) & 0xFFF;
        }
        if (rec->f0B == 0) {
            Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        }
        tm = rec->f1D8;
        if (tm == 0) {
            PS1_FN(StgFn, St1d_gunner_attack_pickers[rec->f03 & 0xF])(rec);
            if (rec->f0B == 1) {
                if (rec->fA6 & 1) {
                    rec->f0E = 1;
                }
                if (*(s8 *)&rec->f0E == 1) {
                    if (rec->fA6 != 4) {
                        k1 = *(s8 *)&rec->f1DC;
                        if (k1 == 0) {
                            Stg_gunner_fire_shot(rec, 0);
                            rec->f1DC = 4 - (rec->f03 & 0xF);
                        } else {
                            rec->f1DC = k1 - 1;
                        }
                    } else {
                        rec->f0E = 2;
                    }
                } else if (rec->fA7 == -1) {
                    rec->anim_id = 1;
                    rec->prev_anim_id = 1;
                    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                    rec->f1D8 = 0x2D;
                    rec->f0B = 0;
                }
            }
            if (rec->f0B == 2) {
                k2 = rec->f0E;
                if (k2 == 0) {
                    if (rec->fA7 == -1) {
                        rec->anim_id = 4;
                        rec->prev_anim_id = 4;
                        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                        rec->f0E = 1;
                        e->step_count = 0x18;
                    }
                } else if (k2 == 1) {
                    if (e->step_count != 0) {
                        nx = e->fx_wait;
                        if (nx == 0) {
                            Stg_gunner_fire_shot(rec, 1);
                            e->fx_wait = 3;
                        } else {
                            e->fx_wait = nx - 1;
                        }
                        /* the countdown follows the if/else: written in each arm it keeps its load ahead of the store */
                        e->step_count--;
                    } else {
                        rec->anim_id = 5;
                        rec->prev_anim_id = 5;
                        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                        rec->f0E = 2;
                    }
                } else if (rec->fA7 == -1) {
                    rec->anim_id = 1;
                    rec->prev_anim_id = 1;
                    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                    e->state_timer = 0x2D;
                    rec->f0B = 0;
                }
            }
            if (rec->f0B == 3) {
                f = rec->fA6;
                id = 0x1BF;
                /* the sound id is chosen inside the condition so one call serves the three flag tests (separate arms compile to three calls) */
                if ((f & 8) || (id = 0x1C0, (f & 0x10)) || (id = 0x1C1, (f & 0x20))) {
                    Sound_queue_command_at(id, &rec->pos);
                }
                k3 = rec->f0E;
                if (k3 == 0) {
                    if (rec->fA7 == -1) {
                        rec->anim_id = 7;
                        rec->prev_anim_id = 7;
                        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                        rec->f0E = 1;
                        e->step_count = ((rec->f03 & 0xF) + 4) * 4 + 1;
                        e->volley_index = 0;
                    }
                } else if (k3 == 1) {
                    t3 = e->step_count;
                    if (t3 != 0) {
                        if (t3 != 1) {
                            if (e->fx_wait == 0) {
                                Sound_queue_command_at(0x1C2, &rec->pos);
                                Stg_gunner_fire_shot(rec, 2);
                                e->step_count--;
                                e->volley_index = e->volley_index + 1;
                                Stg_gunner_fire_shot(rec, 2);
                                e->step_count--;
                                e->volley_index = e->volley_index + 1;
                                Stg_gunner_fire_shot(rec, 2);
                                e->step_count--;
                                e->volley_index = e->volley_index + 1;
                                Stg_gunner_fire_shot(rec, 2);
                                e->fx_wait = 0x1E;
                                e->volley_index = e->volley_index + 1;
                                e->step_count--;
                                if (e->volley_index >= 0x10U) {
                                    e->volley_index = 0;
                                }
                            } else {
                                e->fx_wait = e->fx_wait - 1;
                            }
                        } else {
                            if (e->fx_wait == 0) {
                                e->step_count = t3 - 1;
                            } else {
                                e->fx_wait = e->fx_wait - 1;
                            }
                        }
                    } else {
                        rec->anim_id = 8;
                        rec->prev_anim_id = 8;
                        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                        rec->f0E = 2;
                    }
                } else if (rec->fA7 == -1) {
                    rec->anim_id = 1;
                    rec->prev_anim_id = 1;
                    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                    e->state_timer = 0x2D;
                    rec->f0B = 0;
                }
            }
        } else {
            rec->f1D8 = tm - 1;
        }
    } else {
        rec->f09 = 0;
        rec->state = 0;
        rec->f1D8 = 0;
    }
}

/* Entry 0 of the gunner's attack-pattern table (by f03, called by Stg_gunner_attack_step): with f0B 0, picks from
 * f3B2 & 7 the single (f0B 1), burst (f0B 2) or volley (f0B 3) pattern with its animation (Actor_anim_select_yaw_pose).
 * Also in st1a. */
void Stg_gunner_pick_attack(StgRec *rec) {
    u32 random_choice;

    if (rec->f0B == 0) {
        rec->f1DC = 0;
        random_choice = rec->f3B2 & 7;
        rec->f0E = 0;
        /* the mode byte and the call are written in each arm; one shared call compiles differently */
        if (random_choice == 0) {
            rec->anim_id = 2;
            rec->f0B = 1;
            rec->prev_anim_id = 2;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        } else if (random_choice < 5U) {
            rec->anim_id = 3;
            rec->f0B = 2;
            rec->prev_anim_id = 3;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        } else {
            rec->anim_id = 6;
            rec->f0B = 3;
            rec->prev_anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        }
    }
}

/* Entry 1 of the gunner's attack-pattern table (by f03; st1d St1d_gunner_attack_pickers, called by Stg_gunner_attack_step): with f0B 0, picks the
 * single (f0B 1, animation 2) or burst (f0B 2, animation 3) pattern from f3B2's low nibble (below 5: single). Its volley arm is
 * unreachable (a (f3B2 & 7) < 0xA test). */
void Stg_gunner_pick_attack_no_volley(StgRec *rec) {
    u32 random_value;

    if (rec->f0B == 0) {
        random_value = rec->f3B2;
        rec->f1DC = 0;
        rec->f0E = 0;
        /* the stores and the call are written in each arm: a shared tail takes the mode from a constant, the original reloads fAC */
        if ((random_value & 0xF) < 5) {
            rec->anim_id = 2;
            rec->f0B = 1;
            rec->prev_anim_id = 2;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        } else if ((random_value & 7) < 0xA) { /* always true ((random_value & 7) < 8), so the last arm is unreachable; kept as the original code: the expected asm has the andi 7 / sltiu 0xA test and an else changes 14 lines and the size */
            rec->anim_id = 3;
            rec->f0B = 2;
            rec->prev_anim_id = 3;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        } else {
            rec->anim_id = 6;
            rec->f0B = 3;
            rec->prev_anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        }
    }
}

/* Entry 2 of the gunner's attack-pattern table (by f03; st1d St1d_gunner_attack_pickers, called by Stg_gunner_attack_step): with f0B 0, picks from
 * f3B2 & 7 the single (0-3: f0B 1, animation 2), burst (4-5: f0B 2, animation 3) or volley (6-7: f0B 3, animation 6) pattern. */
void Stg_gunner_pick_attack_mostly_single(StgRec *rec) {
    u32 k;

    if (rec->f0B == 0) {
        rec->f1DC = 0;
        k = rec->f3B2 & 7;
        rec->f0E = 0;
        if (k < 4) {
            rec->anim_id = 2;
            rec->f0B = 1;
            rec->prev_anim_id = 2;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8) rec->anim_id, 0);
        } else if (k < 6) {
            rec->anim_id = 3;
            rec->f0B = 2;
            rec->prev_anim_id = 3;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8) rec->anim_id, 0);
        } else {
            rec->anim_id = 6;
            rec->f0B = 3;
            rec->prev_anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8) rec->anim_id, 0);
        }
    }
}

/* Entry 3 of the gunner's f09 table: turns f56 toward the player (Bearing_step_yaw, step 0x20); mask 0x10 of f3B4 sends
 * it to the attack state (f09 2), otherwise it goes idle (f09 0) once it faces the player. Also in st1a. */
void Stg_gunner_face_player(StgRec *r) {
    s32 turn_step;
    u8 *flags;

    flags = &r->f3B4;
    turn_step = Bearing_step_yaw((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)Player_work_pos, r->f56 & 0xFFF, 0x20);
    r->f56 = (r->f56 + turn_step) & 0xFFF;
    if (*flags & 0x10) {
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = *flags | 0x20;
        return;
    }
    if (((u32)turn_step << 0x10) == 0) {
        r->f09 = 0;
        r->state = 0;
        r->f1D8 = 0;
    }
}

/* Entry 4 of the gunner's f09 table: once its animation has ended (fA7 -1) or state is 1, it sets animation 1
 * (Actor_anim_select_yaw_pose), clears mask 0x04 of f3B4, sets mask 0x20 and goes to the attack state (f09 2). Also in st1a. */
void Stg_gunner_recover_to_attack(StgRec *r) {
    u8 *flags;

    flags = &r->f3B4;
    if ((r->fA7 == -1) || (r->state == 1)) {
        r->state = 1;
        *flags = *flags & 0xFB;
        if (r->prev_anim_id != 1) {
            r->anim_id = 1;
            r->prev_anim_id = 1;
            Actor_anim_select_yaw_pose((u8 *)r, (s32) (u8) r->anim_id, 0);
        }
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = *flags | 0x20;
    }
}

/* The gunner's defeat state (entry 5 of its f09 table): every 4 frames a kind 5 effect at one of its f180 points (from
 * a small point table by the count f1DD); the eighth calls Stage_pickup_drop_first at f180[0] and sets f08 2. Also in st1a. */
void Stg_gunner_defeat_bursts(StgRec *r) {
    StgFx *fx;
    u32 point_index;
    u32 animation_marker;
    u8 *animation_bytes;

    animation_bytes = (u8 *)r + 0x1D8; /* PS1-layout */
    if (r->f1D8 == 0) {
        animation_marker = r->f1DD;
        if (animation_marker == 8) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->f0D = 3;
                fx->pos.x = r->f180[0].vx;
                fx->pos.y = r->f180[0].vy;
                fx->pos.z = r->f180[0].vz;
            }
            Stage_pickup_drop_first(r, r->f180);
            r->f08 = 2;
        } else {
            point_index = St1d_gunner_burst_point_indices[animation_marker * 2];
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->f0D = Subcity_gunner_burst_effect_parameters[r->f1DD * 2];
                fx->pos.x = r->f180[point_index].vx;
                fx->pos.y = r->f180[point_index].vy;
                fx->pos.z = r->f180[point_index].vz;
            }
        }
        *(s16 *)animation_bytes = 4;
        animation_bytes[5] = animation_bytes[5] + 1; /* PS1-layout: record +0x1DD: the byte at the start of f1DD; the typed field access changes the code */
        return;
    }
    r->f1D8 = r->f1D8 - 1;
}

/* Fires one gunner shot: takes a kind 3 record from Pool_take_class60_actor, aims it from the gun point f180[0] or f180[1] on f56
 * plus an angle chosen by `pattern` (0 single, 1 burst, 2 volley), with sound 0x1BE unless mask 2 of `pattern`, and
 * starts it toward the player. Called by Stg_gunner_attack_step. Also in st1a. */
void Stg_gunner_fire_shot(StgRec *rec, s32 mode) {
    PL_WORK *pl;
    StgBurst *o;
    StgBurst *tmp;
    s32 len;
    s32 ang;
    s32 sinv;
    s32 v;
    u8 *e;
    StgBurstSub *sub;
    s32 flags;

    sinv = 0; /* one variable for the angle offset and then the sine (separate ones take other registers) */
    len = SquareRoot0(rec->f80);
    tmp = (StgBurst *)Pool_take_class60_actor(); /* o = tmp comes after the locals below: assigning o here schedules its register copy before them */
    flags = mode;
    sub = (StgBurstSub *)((u8 *)rec + 0x348); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    o = tmp;
    e = (u8 *)rec + 0x1D8; /* PS1-layout */
    if (o != 0) {
        o->kind = 3;
        o->f2 = 1;
        o->f4 = 0;
        if (!(mode & 2)) {
            Sound_queue_command_at(0x1BE, &rec->pos);
            v = 0x10;
        } else {
            v = 9;
        }
        o->shot_kind = v;
        /* the cosine is stored back into mode (its register is free after flags = mode): a separate local takes another register */
        if ((flags & 0xFF) == 0) {
            switch (rec->f03 & 0xF) {
            case 0:
                sinv = (sub->spread_seed & 0x3F) - 0x20;
                break;
            case 1:
                sinv = (sub->spread_seed & 0x7F) - 0x40;
                break;
            case 2:
                sinv = (sub->spread_seed & 0x3FF) - 0x200;
                break;
            }
            ang = (s16)sinv + 0x800;
            mode = rcos(rec->f56 + ang);
            sinv = rsin(rec->f56 + ang);
        } else if ((flags & 0xFF) == 1) {
            mode = rcos(rec->f56 + 0x800);
            sinv = rsin(rec->f56 + 0x800);
        } else {
            mode = rcos(rec->f56 + St1d_burst_heading_offsets[e[6]] /* PS1-layout */);
            sinv = rsin(rec->f56 + St1d_burst_heading_offsets[e[6]] /* PS1-layout */);
        }
        if (o->shot_kind == 0x10) {
            o->pos.x = rec->f180[0].vx;
            o->pos.y = rec->f180[0].vy;
            o->pos.z = rec->f180[0].vz;
            o->fix.x = (u32)o->pos.x << 16;
            o->fix.y = (u32)o->pos.y << 16;
            o->fix.z = (u32)o->pos.z << 16;
            Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&o->fix, (u16)rec->f56 & 0xFFF, 0x550, 0, 0);
            pl->fC4.x = (u16)o->pos.x + ((sinv * len) >> 12);
            if ((flags & 0xFF) == 0) {
                pl->fC4.y = pl->f3AA + ((sub->spread_seed & 0x3F) + 0xFFE0);
            } else {
                pl->fC4.y = (u16)pl->f3EA + 0x30;
            }
            pl->fC4.z = (u16)o->pos.z + ((mode * len) >> 12);
            Effect_set_velocity_toward_point((u8 *)o, &pl->fC4, 0x30);
            return;
        }
        o->pos.x = rec->f180[1].vx;
        o->pos.y = rec->f180[1].vy;
        o->pos.z = rec->f180[1].vz;
        o->fix.x = (u32)o->pos.x << 16;
        o->fix.y = (u32)o->pos.y << 16;
        o->fix.z = (u32)o->pos.z << 16;
        Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&o->fix, (u16)rec->f56 & 0xFFF, 0x550, 0, 0);
        pl->fC4.x = (u16)o->pos.x + ((sinv * ((sub->spread_seed & 0x3FF) + 0x80)) >> 12);
        pl->fC4.y = o->pos.y;
        pl->fC4.z = (u16)o->pos.z + ((mode * ((sub->spread_seed & 0x3FF) + 0x80)) >> 12);
        Math_aim_at_target_with_lead((u8 *)o, pl, 0x14, 0, 0xFF);
    }
}

/* Copies pos to pos2 and fix to fix2, sets f15E = 0x4210, then calls Subcity_object_with_children_handlers[f08](h). */
void Stg_object_with_children_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    rec->f15E = 0x4210;
    PS1_FN(StgFnU8, Subcity_object_with_children_handlers[rec->f08])((u8 *)rec);
}

/* Table handler of the stage objects' step table Subcity_object_with_children_handlers (state 0 of the table, run through PS1_FN): sets a stage object up
 * with two child objects. Marks the record live (bit 2 of f00), clears f54, f58, f78 and fAC, sets the word at f158 to 0x02000200,
 * the pair at f15C/f15E to 0x200 / 0x4210, calls Table_lookup_entry_stage and Actor_anim_select_yaw_pose on it, then makes two children with
 * Pool_take_class20_actor (a free object slot, 0 if none): each is initialised as object kind 0x48 numbered 0 or 1 (f03), takes the
 * record's f56, f0C and f01 (as f0D), copies the position pair i (8 bytes at 0x188 + 8 * i) into its own position and scales
 * x, y and z to 16.16 fixed point in f1C, f20 and f24. The parent remembers the child's slot in f0D (first) or f0E (second).
 * Last it looks up the object the record's f0C names (Nearobj_lookup_id), gives it the two child slots as its f0D and f0E, and
 * moves the record on to state 1 (f08 = 1). The child uses kind 0x48. */
/* PS1EXACT(RB3/M4): The child position pair comes from a raw byte displacement to preserve the order of the add operands. */
void Stg_init_object_with_children(u8 *header) {
    StgRec *parent = (StgRec *)header;
    StgRec *child;
    StgRec *owner;
    s8 child_index; /* the child being made: 0 or 1; stays a signed byte: the asm truncates the incremented counter with sll 24 / sra 24 (0x8010CF20-24), and widening it to s32 changes 48 differing lines and the size, 404 -> 388 B (formlint) */

    parent->f00 |= 2;
    parent->rot_x = 0;
    parent->rot_z = 0;
    Table_lookup_entry_stage((u8 *)parent, 0);
    parent->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(parent, 0x200, 0); /* f15E is set again below */
    parent->f15E = 0x4210;
    parent->f78 = 0;
    parent->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)parent, 0, 0);
    for (child_index = 0; child_index < 2; child_index++) {
        child = (StgRec *)Pool_take_class20_actor();
        if (child != 0) {
            /* child->f01 is read in each branch: a local holding it is 8 bytes shorter (404 -> 396 B) */
            if (child_index == 0) {
                parent->f0D = child->f01;
            } else {
                parent->f0E = child->f01;
            }
            child->f00 = 1;
            child->f02 = 0x48;
            child->f03 = child_index;
            child->f04 = 0;
            child->f05 = 0;
            child->f56 = parent->f56;
            child->f0C = parent->f0C;
            child->f0D = parent->f01;
            child->f0E = 0;
            child->f0F = 0;
            /* Copy the owned SVECTOR's bytes, including its fourth halfword. */
            memcpy(&child->pos, (const u8 *)parent + ((u32)(s32)child_index << 3) +
                   STG_OFF(StgRec, f180[1]), sizeof(child->pos)); /* PS1-layout */
            child->f1C = (u32)(s32)child->pos.x << 16;
            child->f20 = (u32)(s32)child->pos.y << 16;
            child->f24 = (u32)(s32)child->pos.z << 16;
        }
    }
    owner = (StgRec *)Nearobj_lookup_id(parent->f0C);
    owner->f0D = parent->f0D;
    owner->f0E = parent->f0E;
    parent->f08 = 1;
}

/* Keeps the objects a record names in step with it. Looks up the owner (id f0C, Nearobj_lookup_id); when it is live (f6E >= 0) it steps the
 * record's animation (Actor_anim_tick_b) unless the owner's f0C has mask 0x01, then moves the live objects with ids f0D and f0E to the
 * record's points f180[1] and f180[2]. A dead owner sets f08 = 2 (the release state). State 1 of the step table Subcity_object_with_children_handlers.
 * The two point copies move all four halfwords of the SVECTOR (pad too) into the linked record's StgPos with memcpy (same 8-byte size;
 * the asm's lwl/lwr copy), not through a StgPos lvalue over the SVECTOR. */
void Stg_object_with_children_step(u8 *rec_bytes) {
    StgRec *owner = (StgRec *)Nearobj_lookup_id(((StgRec *)rec_bytes)->f0C);
    StgRec *links[2]; /* frame R2 (user 2026-11-11): the asm stores both Nearobj_lookup_id results to sp+0x10 and sp+0x14 (`sw v0,0x10(sp)`,
                       * `sw v0,0x14(sp)`) and nothing reads them back, so the original kept the two links in a memory array (0x20 frame) */

    if (owner->f6E >= 0) {
        if (!(owner->f0C & 1)) {
            Actor_anim_tick_b(rec_bytes);
        }
        if (((StgRec *)rec_bytes)->f0D > 0) {
            links[0] = (StgRec *)Nearobj_lookup_id(((StgRec *)rec_bytes)->f0D);
            if (links[0]->f6E >= 0) {
                memcpy(&links[0]->pos, &((StgRec *)rec_bytes)->f180[1], sizeof(links[0]->pos));
            }
        }
        if ((s8)((StgRec *)rec_bytes)->f0E > 0) {
            links[1] = (StgRec *)Nearobj_lookup_id((s8)((StgRec *)rec_bytes)->f0E);
            if (links[1]->f6E >= 0) {
                memcpy(&links[1]->pos, &((StgRec *)rec_bytes)->f180[2], sizeof(links[1]->pos));
            }
        }
    } else {
        ((StgRec *)rec_bytes)->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1d_defer_record_3C0_free_D084(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* Copies a group of fields (8 bytes +0x14 to +0x2C, f1C to f34, f20 and f24 to fix2.y and fix2.z,
 * f28 to f40, 8 bytes +0x54 to +0x5C), sets f15E = 0x4210 and f1DA = rand(), sets mask 0x02 of f00
 * when f03 == 2 and f08 != 0, and calls Subcity_alt_variant_handlers[f08](rec). Then for f03 == 2 with f08 != 0,
 * plays sound 0x190 or 0x191 on changes of the byte at +0x67 against the (s8) byte at +0x64, and
 * clears mask 0x02 of f00 when f15E (as s16) has mask 0x8000 and the byte at +0x66 is 0. For f03
 * == 2 a nonzero word at +0x350 & 0x00FFFFFF sets f15E = 0x7FFF. Finally the word at +0x350 = 0. */
void Stg_actor_variant_run_alt(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    St1dSnd64 *channels;
    u8 *tail_bytes;

    *(Bytes8U *)((u8 *)rec + 0x2C) = *(Bytes8U *)((u8 *)rec + 0x14); /* PS1-layout */
    rec->f34 = (u32)rec->f1C;
    ((StgMove *)rec)->fix2.y = rec->f20;
    ((StgMove *)rec)->fix2.z = rec->f24;
    rec->f40 = rec->f28;
    *(Bytes8U *)((u8 *)rec + 0x5C) = *(Bytes8U *)((u8 *)rec + 0x54); /* PS1-layout */
    rec->f15E = 0x4210;
    tail_bytes = (u8 *)rec + 0x348; /* PS1-layout: tail view at +0x348, word at tail +8 */
    rec->f1DA = rand();
    channels = (St1dSnd64 *)((u8 *)rec + 0x64); /* PS1-layout: byte view at +0x64 */
    if (rec->f03 == 2 && rec->f08 != 0) { /* NEEDED (formlint): reread rec->f08 x3 cached in a new local of the field's own type: 27 differing lines, size 472 -> 464 B. */
        rec->f00 |= 2;
    }
    PS1_FN(StgFnU8, Subcity_alt_variant_handlers[rec->f08])((u8 *)rec);
    if (rec->f03 == 2) {
        if (rec->f08 != 0) {
            if (channels->sound_latch != 0 && channels->red == 0) {
                Sound_queue_command_at(0x190, &((StgMove *)rec)->pos);
                channels->sound_latch = 0;
            }
            if (channels->sound_latch == 0 && channels->red > 0) {
                Sound_queue_command_at(0x191, &((StgMove *)rec)->pos);
                channels->sound_latch = 1;
            }
            if ((*(s16 *)&rec->f15E & 0x8000) && (channels->blue == 0)) { /* the signed halfword read (lh) */
                rec->f00 &= 0xFD;
            }
        }
        if (rec->f03 == 2 && (*(u32 *)(tail_bytes + 8) & PSX_TAG_ADDR_MASK)) { /* PS1-layout */
            rec->f15E = 0x7FFF;
        }
    }
    *(u32 *)(tail_bytes + 8) = 0; /* PS1-layout */
}

/* Entry 0 of the mode table Subcity_alt_variant_handlers: the same set-up as st1d's Stg_actor_variant_init (bank 0x37, draw words 0x180, f78 =
 * St1d_alt_variant_actor_ground_probe_vector, hit bytes and hit points from the D_80098844 descriptor, byte 8 << 4); f03 0 gives mode 1, speed 0x80, animation 1,
 * else mode 3, speed 0x2D0, animation 0. Clears the damage word +0x350 and runs the mode 1 step Stg_actor_variant_step_alt once. */
/* FAKEMATCH(D7, edited body): holds the hit member address across Actor_anim_select_yaw_pose for the damage store (2026-10-26). */
void Stg_actor_variant_init_alt(u8 *actor_bytes) {
    StgRec *rec = (StgRec *)actor_bytes; /* PS1-layout: the table is called with u8 * */
    StgVariantHit *hit;
    s32 type_life;

    Actor_reset_13_joint_scales((u8 *)rec);
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f02 = 0x37;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->f02 = 0x67;
    STG_SET_SCALEZ_COLOUR(rec, 0x180, 0); /* f15E is stored again below: the original stores the word, then the colour */
    rec->f78 = PS1_A(St1d_alt_variant_actor_ground_probe_vector);
    rec->scale_xy = 0x01800180;
    STG_SET_BYTE_QUAD(((StgVariantRec *)rec)->colour_r, ((StgVariantRec *)rec)->colour_g,
                      ((StgVariantRec *)rec)->colour_b, ((StgVariantRec *)rec)->sound_latch, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->f386 = 0;
    rec->f73 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA];
    ((StgVariantRec *)rec)->descriptor_flags = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB];
    rec->f1DC = 0;
    rec->f1D8 = 0;
    rec->f1DD = 0x1E;
    ((StgVariantRec *)rec)->sound_latch = 0;
    rec->fCA = 0;
    Chase_init((u8 *)rec + 0x368, 5, -0x60U); /* PS1-layout */
    type_life = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 4;
    hit = &((StgVariantRec *)rec)->hit;
    rec->f6E = type_life;
    rec->fB0 = type_life;
    rec->fB2 = type_life;
    rec->f08 = 1;
    /* The f385/f384 stores are written in each arm: a store after the join loads 0x78 after the call setup and moves the f384 store, and the original has the byte loaded in each arm. */
    if (rec->f03 == 0) {
        rec->vel_x = 0x80;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->anim_id = 1;
        rec->f385 = 0x78;
        rec->f384 = 0;
    } else {
        rec->f08 = 3;
        rec->vel_x = 0x2D0;
        rec->anim_id = 0;
        rec->f385 = 0x78;
        rec->f384 = 0;
    }
    rec->f15E = 0x4210;
    rec->accel_y = 0x60;
    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0); /* (u8) kept: fAC is s8, the plain form loads it with lb where the original has lbu (1 differing line) */
    hit->damage = 0;
    Stg_actor_variant_step_alt((u8 *)rec);
}

s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
extern u32 Subcity_alt_variant_mode_handlers[];
void Stg_actor_ground_follow_b(StgRec *arg0);

/* Per frame, driven by f09. Sets mask 0x08 of fCA from Chase_step_toward_player(+0x368), counts down f1DD and
 * f1D8, and handles a damage word (the word at +0x350 & 0x00FFFFFF). With damage, f6E -= it; f6E
 * <= 0 sets f09 = 7, otherwise f15E = 0x7FFF with sound 0xA2 and f09 = 6 (when f09 != 5; f1D8
 * reaches byte [9] of the D_80098844 record with mask 0x10 of fCA clear, or mask 0x20000000 of the
 * word is set) or sound 0xA0 with f09 = 5 or 6. With no damage and f09 not in 2, 3, 4, 5, 8 and
 * mask 0x10 of fCA clear, picks f09 and state from f80 and Bearing_in_opposed_windows_vec. Then
 * Subcity_alt_variant_mode_handlers[f09](rec), sounds 0x159/0x15A from masks 0x04/0x08 of fA6, Stg_actor_ground_follow_b unless f09
 * is 5, 6 or 7, Nearobj_append_single spawns at f180[0] (two more through ApplyMatrix when mask 0x02 of
 * fCA is set), and Shadow_queue_actor when f03 != 2 and mask 0x02 of f00 is set. */
void Stg_actor_variant_step_alt(u8 *h) {
    StgRec *rec = (StgRec *)h;
    SVECTOR sv;
    VECTOR out;
    u8 *sub = (u8 *)rec + 0x348; /* PS1-layout */
    St1dGrpC4 *c4 = (St1dGrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout: c4->f6 is fCA and sub + 0x3A is f382; the original reaches them through these pointers in some arms and by name in others (same bytes), and the register choice follows */
    u8 *cnt = (u8 *)rec + 0x1D8; /* PS1-layout: f1D8, f1DC, f1DD in the hit arm */
    StgBytes64 *p64 = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout: three bytes cleared as p64->f0..f2 and the byte at +0x66 read through it */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 dmg;
    s32 r;
    u8 a6; /* matching form: an unsigned byte copy of the signed fA6 (lbu, not lb); a word local changes one instruction byte */

    rec->fCA &= 0xF7;
    if (Chase_step_toward_player((u8 *)rec + 0x368, (u8 *)rec) != 0) { /* PS1-layout */
        rec->fCA |= 8;
    }
    if (rec->f1DD != 0) {
        rec->f1DD--;
    }
    if ((u16)rec->f1D8 != 0) {
        rec->f1D8--;
    }
    dmg = *(u32 *)((u8 *)rec + 0x350) /* PS1-layout: a word over f350 and f352 */ & PSX_TAG_ADDR_MASK;
    if (dmg != 0) {
        if (rec->f09 == 1) {
            rec->f1DC++;
        }
        rec->fB2 = rec->f6E;
        rec->f6E = (u16)rec->f6E - dmg;
        rec->f1D8 = (u16)rec->f1D8 + dmg;
        if (rec->f6E <= 0) {
            rec->f09 = 7;
            rec->fCA &= 0xFD;
        } else {
            rec->f15E = 0x7FFF;
            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (*(u32 *)((u8 *)rec + 0x350) /* PS1-layout: a word over f350 and f352 */ & 0x20000000)) {
                if (rec->f09 != 5) {
                    Sound_queue_command_at(0xA2, &rec->pos);
                    c4->hit_flags = (c4->hit_flags | 0x10) & 0xDF;
                    *(s16 *)cnt = 0; /* PS1-layout */
                    cnt[4] = 0; /* PS1-layout */
                    cnt[5] = 0x1E; /* PS1-layout */
                    rec->f09 = 6;
                    r = Bearing_turn_quadrant(&rec->pos, sub + 0x10 /* PS1-layout */, rec->f56, 0);
                    rec->vel_x = 0x120;
                    rec->vel_y = -0x120;
                    c4->hit_flags &= 0xFD;
                    rec->f56 = (r + 0x800) & 0xFFF;
                    if ((r & 0xFFFF0000) == 0) {
                        rec->state = 0;
                        rec->anim_id = 8;
                        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
                    } else {
                        rec->state = 1;
                        rec->anim_id = 0xA;
                        Actor_anim_select_yaw_pose((u8 *)rec, 0xA, 0);
                    }
                }
            } else {
                Sound_queue_command_at(0xA0, &rec->pos);
                if (rec->f1DD != 0) {
                    if (rec->f1DC == 2 && rec->f09 != 5) {
                        rec->f09 = 5;
                        rec->state = 0;
                        rec->anim_id = 6;
                        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
                        rec->fCA |= 0x40;
                    }
                } else {
                    rec->f1DD = 0x1E;
                    rec->f1DC = 0;
                    if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C) /* PS1-layout */, rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
                        rec->f09 = 6;
                        rec->state = 4;
                        Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f382);
                        rec->anim_id = 0xD;
                        Actor_anim_select_yaw_pose((u8 *)rec, 0xD, 0);
                    }
                }
            }
        }
    } else {
        if (rec->f09 != 2 && rec->f09 != 3 && rec->f09 != 4 && rec->f09 != 5 && !(rec->fCA & 0x10) && rec->f09 != 8) {
            if (rec->f386 != 0) {
                rec->f386--;
            }
            if (rec->fCA & 8) {
                if (rec->f09 != 1) {
                    if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C) /* PS1-layout */, rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                        if ((u32)rec->f80 > 0x120000) {
                            rec->f09 = 1;
                            rec->state = 0;
                        } else if ((u32)rec->f80 <= 0x44AA1 && rec->f386 == 0) {
                            if (rec->f03 != 2) {
                                rec->f09 = 3;
                                rec->state = 0;
                            } else {
                                rec->f09 = 3;
                                rec->state = 5;
                                p64->blue = 0;
                                p64->green = 0;
                                p64->red = 0;
                            }
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        } else {
                            rec->f09 = 0;
                            rec->state = 6;
                            if (!(c4->hit_flags & 0x80)) {
                                c4->f7 = 0;
                                c4->hit_flags |= 0x80;
                            }
                            *(s16 *)(sub + 0x3A) = 0x10; /* PS1-layout */
                            if (rec->f03 != 2 && !(c4->hit_flags & 1)) {
                                rec->f09 = 4;
                                rec->anim_id = 5;
                                c4->hit_flags = (c4->hit_flags | 3) & 0x7F;
                                Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0); /* fAC reread, not cached: a local gives 20 differing lines (2324 -> 2320 B) */
                            }
                        }
                    } else {
                        rec->f09 = 0;
                        rec->state = 6;
                        if (!(rec->fCA & 0x80)) {
                            rec->fCB = 0;
                            rec->fCA |= 0x80;
                        }
                        rec->f382 = 0x10;
                        if ((u32)rec->f80 <= 0x44AA1 && rec->f386 == 0) {
                            if (rec->f03 != 2) {
                                rec->f09 = 3;
                                rec->state = 0;
                            } else {
                                rec->f09 = 3;
                                rec->state = 5;
                                p64->blue = 0;
                                p64->green = 0;
                                p64->red = 0;
                            }
                            c4->hit_flags &= 0x7F;
                            *(s16 *)(sub + 0x3A) = 0x80; /* PS1-layout */
                        }
                    }
                }
                if ((*(u32 *)((u8 *)rec + 8) /* PS1-layout: a word over the bytes f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)rec->anim_id != 1) {
                    rec->anim_id = 1;
                    Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
                }
            } else {
                if (rec->f09 == 0) {
                    if (rec->state == 6) {
                        rec->vel_x = 0x80;
                        rec->state = 0;
                        rec->f0F = 0;
                        rec->f385 = 0x78;
                        rec->f384 = 0;
                        rec->fCA &= 0x7E;
                    }
                }
            }
        }
    }
    PS1_FN(StgFn, Subcity_alt_variant_mode_handlers[rec->f09])(rec);
    a6 = rec->fA6;
    if (a6 & 4) {
        Sound_queue_command_at(0x159, &rec->pos);
    } else if (a6 & 8) {
        Sound_queue_command_at(0x15A, &rec->pos);
    }
    if (rec->f09 != 5 && rec->f09 != 6 && rec->f09 != 7) {
        Stg_actor_ground_follow_b(rec);
    }
    if (rec->f03 == 2) {
        if (((s16)rec->f15E & 0x8000) && p64->blue == 0) {
            rec->f00 &= 0xFD;
        }
        if (!(rec->f00 & 2)) { /* the copy and the call are written in each arm (the original has both): a shared copy with the last argument chosen by the test is another sequence */
            *(SVECTOR *)sub = rec->f180[0]; /* PS1-layout */
            Nearobj_append_single(sub, 0x78, 0, 0x8000, rec->f01, sub + 8 /* PS1-layout */, (s8)rec->f73 | 0x04080000, 0x800000, 0x80);
        } else {
            *(SVECTOR *)sub = rec->f180[0]; /* PS1-layout */
            Nearobj_append_single(sub, 0x78, 0, 0x8000, rec->f01, sub + 8 /* PS1-layout */, (s8)rec->f73 | 0x04080000, 0x800000, 0);
        }
    } else {
        *(SVECTOR *)sub = rec->f180[0]; /* PS1-layout */
        Nearobj_append_single(sub, 0x78, 0, 0x8000, rec->f01, sub + 8 /* PS1-layout */, (s8)rec->f73 | 0x04080000, 0x800000, 0);
    }
    if (c4->hit_flags & 2) {
        sv.vy = 0x738;
        sv.vx = 0;
        sv.vz = -0x30;
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x228) /* PS1-layout */, &sv, &out);
        ((StgPos *)sub)->x = rec->f180[2].vx + out.vx;
        ((StgPos *)sub)->y = rec->f180[2].vy + out.vy;
        ((StgPos *)sub)->z = rec->f180[2].vz + out.vz;
        Nearobj_append_single(sub, 0x3C, 0, 0x8000, rec->f01, sub + 0x18 /* PS1-layout */, c4->near_attr | 0x05080000, 0, 0x80);
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x268) /* PS1-layout */, &sv, &out);
        ((StgPos *)sub)->x = rec->f180[4].vx + out.vx;
        ((StgPos *)sub)->y = rec->f180[4].vy + out.vy;
        ((StgPos *)sub)->z = rec->f180[4].vz + out.vz;
        Nearobj_append_single(sub, 0x3C, 0, 0x8000, rec->f01, sub + 0x18 /* PS1-layout */, c4->near_attr | 0x05080000, 0, 0x80);
    }
    if (rec->f03 != 2 && (rec->f00 & 2)) {
        Shadow_queue_actor((u8 *)rec, 0xA0, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1d_defer_record_3C0_free_DD38(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* When f80 <= 0x120000 (unsigned) or the halfword Game_stage is 0x21D, sets f08 = 1, f09 = 5,
 * state = 0, fAC = 6, calls Actor_anim_select_yaw_pose(rec, 6, 0) and sets mask 0x40 of fCA; otherwise calls
 * Actor_anim_tick_b. Then, when f03 == 2, f15E = -0x8000 and the bytes at +0x64..+0x66 = 0. */
void St1d_wait_actor_f80_or_area_2(u8 *h) {
    StgRec *rec = (StgRec *)h;
    StgBytes64 *channels;

    void Actor_anim_select_yaw_pose(u8 *rec, s32 animation_index, s32 frame_index);

    channels = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    if (((u32)rec->f80 <= 0x120000U) || (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_SUB_CITY, 2))) {
        rec->f08 = 1;
        rec->f09 = 5;
        rec->state = 0;
        rec->anim_id = 6;
        Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
        rec->fCA |= 0x40;
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f03 == 2) {
        *(s16 *)&rec->f15E = -0x8000;
        channels->blue = 0;
        channels->green = 0;
        channels->red = 0;
    }
}

extern u32 Subcity_alt_patrol_states[];

/* Colour-fade step of a stage object: runs the state handler Subcity_alt_patrol_states[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void Stg_actor_patrol_step_alt(StgRec *obj) {
    StgBytes64 *chan = (StgBytes64 *)((u8 *)obj + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 red, green, blue;

    PS1_FN(StgFn, Subcity_alt_patrol_states[obj->state])(obj);
    if (obj->f03 == 2) {
        red = chan->red & 0x1F;
        green = chan->green & 0x1F;
        blue = chan->blue & 0x1F;
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan->red -= 4;
        chan->green -= 4;
        if (chan->red < 0) {
            chan->red = 0;
            chan->green = 0;
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            chan->blue--;
            if (chan->blue < 0) {
                chan->blue = 0;
            }
        }
    }
}

/* When mask 0xF00 of fC4 is set, sets f380 = (f56 + 0x800) & 0xFFF, state = 5, fAC = 0xE if f56 >
 * f380 else 0xD, calls Actor_anim_select_yaw_pose, St1d_actor_turn_to_f380_then_patrol_walk(rec) and returns. Otherwise calls
 * Actor_move_by_heading(rec, f44, 0, 0); a nonzero f385 is decremented. At 0, when fA6 == 1 and (mask
 * 0x01 of f1DA is set, or the byte at +0x384 incremented from f0F == 0 now equals 1), sets state =
 * 3, f0D = -0x80, f0E = 0, f0F = 3, copies pos to +0x378, f385 = 0xA, the byte at +0x384 = 0 and
 * f380 = f56; otherwise (mask clear, byte != 1) f385 = 0x78, f0F = 0 and returns. */
void Stg_actor_patrol_walk_alt(StgRec *rec) {
    s8 timer;
    s32 grp;

    if (rec->fC4 & 0xF00) {
        rec->f380 = (rec->f56 + 0x800) & 0xFFF;
        rec->state = 5;
        if (rec->f56 > rec->f380) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        St1d_actor_turn_to_f380_then_patrol_walk((StgRec *)rec);
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    timer = rec->f385;
    if (timer == 0) {
        grp = rec->fA6;
        if (grp == 1) {
            if (!(rec->f1DA & 1)) {
                if (*(s8 *)&rec->f0F == 0) {
                    rec->f384 += 1;
                }
                if (rec->f384 != grp) {
                    rec->f385 = 0x78;
                    rec->f0F = 0;
                    return;
                }
            }
            rec->state = 3;
            rec->f0D = -0x80;
            rec->f0E = 0;
            rec->f0F = 3;
            *(StgPos *)((u8 *)rec + 0x378) = rec->pos; /* PS1-layout */
            rec->f385 = 0xA;
            rec->f384 = 0;
            rec->f380 = rec->f56;
        }
    } else {
        rec->f385 = timer - 1;
    }
}

/* Steps f56 by 0x40 per call; with f0E (s8) == 0 it steps down until f56 equals (f380 - 0x400) &
 * 0xFFF, otherwise it steps up until f56 equals (f380 + 0x400) & 0xFFF. On arrival sets state = 2
 * and f385 = 5 without stepping. f56 is masked with 0xFFF in every case. */
void Stg_actor_reaction_turn_quarter_alt(StgRec *h) {
    u8 *raw = (u8 *)h;
    StgRec *r;
    s16 next; /* s16 kept: an s32 gives 17 differing lines, 136 -> 116 B (formlint) */

    r = (StgRec *)raw;
    if ((s8) r->f0E == 0) {
        if (r->f56 == ((r->f380 - 0x400) & 0xFFF)) { /* r->f380 read twice: one cached local gives 5 differing lines (formlint) */
            goto arrived;
        }
        next = r->f56 - 0x40;
        goto store;
    }
    if (r->f56 != ((r->f380 + 0x400) & 0xFFF)) {
        goto store_up;
    }
arrived:
    r->state = 2;
    r->f385 = 5;
    goto masked;
store_up:
    next = r->f56 + 0x40;
store:
    r->f56 = next;
masked:
    r->f56 = (u16) r->f56 & 0xFFF;
}

/* Slot 2 of the second foe's patrol table Subcity_alt_patrol_states: the alt twin of Stg_actor_patrol_resume_walk (slot 2 of Subcity_actor_patrol_handlers),
 * with walk speed f44 = 0x80 instead of 0x50. Counts the byte f385 down; at 0 sets f44 = 0x80, reloads f385 = 0x78,
 * state = 0, fAC = 1, clears mask 0x01 of fCA and starts animation 1 (Actor_anim_select_yaw_pose(rec, 1, 0)). */
void Stg_actor_patrol_resume_walk_alt(StgRec *rec) {
    u8 remaining;

    remaining = rec->f385 - 1;
    rec->f385 = remaining;
    if (((u32)remaining << 0x18) == 0) {
        rec->vel_x = 0x80;
        rec->f385 = 0x78;
        rec->state = 0;
        rec->anim_id = 1;
        rec->fCA = rec->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *) rec, 1, 0);
    }
}

/* State 3 of the second foe's patrol table (slot 3 of Subcity_alt_patrol_states).
 * Sets state = 1 and f385 = 0xA. If mask 0x01 of f1DA is set, f0E = 0 and fAC = 0xD, else f0E = 1
 * and fAC = 0xE; then calls Actor_anim_select_yaw_pose(rec, fAC, 0). */
void Stg_actor_patrol_look_start_alt(StgRec *rec) {
    rec->state = 1;
    rec->f385 = 0xA;
    if ((u16)rec->f1DA & 1) {
        rec->f0E = 0;
        rec->anim_id = 0xD;
    } else {
        rec->f0E = 1;
        rec->anim_id = 0xE;
    }
    Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
}

/* Slot 4 of the second patrol actor's state table Subcity_alt_patrol_states (after Stg_actor_patrol_look_start_alt):
 * If f385 == 0 sets state = 1, otherwise decrements f385. */
void Stg_actor_patrol_wait_timer_b(StgRec *rec) {
    if (rec->f385 == 0) {
        rec->state = 1;
        return;
    }
    rec->f385--;
}

/* The heading f56 steps 0x80 toward f380 (then it is masked to 12 bits); when they meet, vel_x is set to 0x80, state, f0F and f384 to 0,
 * anim_id to 1 and bit 0 of fCA is cleared. */
void St1d_actor_turn_to_f380_then_patrol_walk(StgRec *h) {
    s16 pos; /* kept as written (formlint: local `pos`: s16 -> s32 gives 12 differing lines, size 156 -> 148 B) */
    s32 target;
    s16 next; /* kept as written (formlint: local `next`: s16 -> s32 gives 13 differing lines, size 156 -> 148 B) */

    pos = h->f56;
    target = h->f380;
    if (pos == target) {
        h->vel_x = 0x80;
        h->state = 0;
        h->f0F = 0;
        h->f384 = 0;
        h->anim_id = 1;
        h->fCA = h->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)h, 1, 0);
    } else {
        next = (target < pos) ? (pos - 0x80) : (pos + 0x80);
        h->f56 = next;
    }
    h->f56 = (u16)h->f56 & 0xFFF;
}

/* Turns f56 toward the player position Player_work_pos (Bearing_step_yaw) and moves with Actor_move_by_heading. When f03 is 2, f09 is 0 and the state is 6 it
 * does so for up to 0xB4 calls (counter in fCB); after that it clears the counter and the state, sets f09 to 1 and clears bit 7 of fCA.
 * In every other case it does one turn and move per call. */
/* FAKEMATCH(ps1-split, edited body): the mode test reads f08..f0B as one word through PS1_GET_BYTE_QUAD_WORD (a cast word read over byte fields, refused 2026-11-03; R1, user 2026-11-19); the tail pointer is the typed D7 R1 form (one use, read before the first call of the last path; allowed 2026-11-11, no class); functest st1d_Stg_chase_player_timed */
void Stg_chase_player_timed(StgRec *rec) {
    StgTail348 *tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a1,s0,0x348)
                                                           * and reads f382 through it (lh a3,0x3A(a1)) on the last path, with no call between */

    if (rec->f03 == 2 && (PS1_GET_BYTE_QUAD_WORD(rec->f08, rec->f09, rec->state, rec->f0B) & 0xFFFF00) == 0x60000) {
        if (rec->fCB < 0xB4U) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, PLAYER_POS_SVECTOR(), rec->f56, rec->f382)) & 0xFFF;
            Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, 0, 0);
            rec->fCB++;
            return;
        }
        rec->fCB = 0;
        rec->f09 = 1;
        rec->state = 0;
        rec->fCA &= 0x7F;
        return;
    }
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, PLAYER_POS_SVECTOR(), rec->f56, tail->u38.h.f382)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, 0, 0);
}

extern u32 Subcity_alt_approach_states[];

/* Run the state handler, then advance the tint when f03 is 2.
 * A nonzero hold counter clears the channels; otherwise ramp the blue channel,
 * then red and green, and pack their five-bit values into f15E. */
void Stg_state_tint_step(StgRec *obj) {
    u8 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, Subcity_alt_approach_states[obj->state])(obj);
    /* PS1-layout: ramp is the three colour bytes at +0x64, +0x65, +0x66 of the record */
    ramp = (u8 *)obj + 0x64;
    if (obj->f03 == 2) {
        hold = *(s8 *)&obj->f387;
        if (hold == 0) {
            /* PS1-layout: the three 5-bit channels are read into narrow locals first (the original loads all three bytes before the masks);
             * as u32/s32: b0 12, b1 13, b2 4 differing lines; with the masks inline instead of locals: 13 to 16 lines. */
            u8 b0 = ramp[0] & 0x1F;
            u8 b1 = ramp[1] & 0x1F;
            u8 b2 = ramp[2] & 0x1F; /* u8: see above */
            obj->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
            /* PS1-layout: the +0x66 channel steps up */
            n = ramp[2] + 1;
            ramp[2] = n;
            tint = obj->f15E | (-0x8000);
            obj->f15E = tint;
            /* PS1-layout: the ramp bytes again */
            /* NEEDED: signed byte comparison; removing the cast differs by 2 lines (272 B). */
            if ((s8)ramp[2] >= 0x10) {
                obj->f15E = tint & 0x7FFF;
                ramp[2] = 0x10; /* PS1-layout */
                /* PS1-layout: channels +0x64, +0x65 */
                /* NEEDED: signed channel read; removing the cast differs by 11 lines (272 B). */
                if ((s8)ramp[0] != 0x10) {
                    ramp[0] = ramp[0] + 4; /* PS1-layout */
                    ramp[1] = ramp[1] + 4; /* PS1-layout */
                }
            }
        } else {
            obj->f387 = hold - 1;
            *(s16 *)&obj->f15E = -0x8000;
            /* PS1-layout: the three channels cleared */
            ramp[2] = 0;
            ramp[1] = 0;
            ramp[0] = 0;
        }
    }
}

/* State 0 of the second foe's approach table (slot 0 of Subcity_alt_approach_states).
 * Sets fAC = 0 and calls Actor_anim_select_yaw_pose(rec, 0, 0), then f385 = 0xA, f1DE = 0x5A, state = 1 and
 * f387 = 1. */
void Stg_actor_approach_start_alt(StgRec *rec) {
    rec->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f385 = 0xA;
    rec->f1DE = 0x5A;
    rec->state = 1;
    rec->f387 = 1;
}

/* Sets f387 = 1. If f385 != 0, decrements it, adds Bearing_step_yaw(pos, player pos, f56, 0x80) to
 * f56 (masked 0xFFF) and returns. Otherwise fAC = 2, calls Actor_anim_select_yaw_pose(rec, 2, 0), for f03 == 2
 * sets f387 = 7 and the bytes at +0x64..+0x66 = 0, then f44 = 0x2D0, state = 2 and f382 = 0x10. */
void St1d_actor_turn_to_player_then_run(StgRec *rec) {
    rec->f387 = 1;
    if (rec->f385 != 0) {
        rec->f385--;
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, 0x80)) & 0xFFF;
        return;
    }
    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    if (rec->f03 == 2) {
        rec->f387 = 7;
        *((u8 *)rec + 0x64) = 0; /* PS1-layout */
        *((u8 *)rec + 0x65) = 0; /* PS1-layout */
        *((u8 *)rec + 0x66) = 0; /* PS1-layout */
    }
    rec->vel_x = 0x2D0;
    rec->state = 2;
    rec->f382 = 0x10;
}

/* If Bearing_in_opposed_windows_vec(+0x1C, f56, 0x400, player fix, player rot.y, 0x400) is 0 or f1DE == 0, then
 * with f03 == 2 and f1DE == 0 sets f09 = 5, state = 0, fAC = 6, calls Actor_anim_select_yaw_pose and sets mask
 * 0x40 of fCA; otherwise sets state = 3, f385 = 0x14, fCB = 0, mask 0x80 of fCA and calls
 * St1d_actor_move_on_or_turn_at_wall; either way returns. Else decrements f1DE; when f80 <= 0x2BF1F (unsigned) sets fAC
 * = 4, f09 = 2, mask 0x02 of fCA, calls Actor_anim_select_yaw_pose, stores byte [0xC] of the D_80098844[f02]
 * record in the halfword at +0xC8 and calls Stg_actor_update_fade_alt; otherwise calls Stg_chase_player_timed. */
/* If Bearing_in_opposed_windows_vec(+0x1C, f56, 0x400, player fix, player rot.y, 0x400) is 0 or f1DE == 0, then
 * with f03 == 2 and f1DE == 0 sets f09 = 5, state = 0, fAC = 6, calls Actor_anim_select_yaw_pose and sets mask
 * 0x40 of fCA; otherwise sets state = 3, f385 = 0x14, fCB = 0, mask 0x80 of fCA and calls
 * St1d_actor_move_on_or_turn_at_wall; either way returns. Else decrements f1DE; when f80 <= 0x2BF1F (unsigned) sets fAC
 * = 4, f09 = 2, mask 0x02 of fCA, calls Actor_anim_select_yaw_pose, stores byte [0xC] of the D_80098844[f02]
 * record in the halfword at +0xC8 and calls Stg_actor_update_fade_alt; otherwise calls Stg_chase_player_timed. */
void Stg_actor_approach_chase_alt(StgRec *rec) {
    /* f1DE is read twice below: cached in a local it gives 26 differing lines */
    if ((Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&((PL_WORK *)Player_work)->fix, ((PL_WORK *)Player_work)->rot.y, 0x400) == 0) || (rec->f1DE == 0)) {
        if ((rec->f03 == 2) && (rec->f1DE == 0)) {
            rec->f09 = 5;
            rec->state = 0;
            rec->anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
            rec->fCA |= 0x40;
            return;
        }
        rec->state = 3;
        rec->f385 = 0x14;
        rec->fCB = 0;
        rec->fCA |= 0x80;
        St1d_actor_move_on_or_turn_at_wall(rec);
        return;
    }
    rec->f1DE--;
    if ((u32)rec->f80 <= 0x2BF1F) {
        rec->anim_id = 4;
        rec->f09 = 2;
        rec->fCA |= 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        *(s16 *)((u8 *)rec + 0xC8) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC]; /* PS1-layout */
        Stg_actor_update_fade_alt(rec);
        return;
    }
    Stg_chase_player_timed(rec);
}

/* When mask 0xF00 of fC4 is set, sets f44 = 0x80, state = 5, f09 = 0, f380 = (f56 + 0x800) &
 * 0xFFF, fAC = 0xD if f380 >= f56 else 0xE, calls Actor_anim_select_yaw_pose and St1d_actor_turn_to_f380_then_patrol_walk and returns.
 * Otherwise, if f385 != 0 calls Actor_move_by_heading(rec, f44, 0, 0) and decrements f385; else if fA6 !=
 * 1 calls Actor_move_by_heading; else sets f09 = 0 and f44 = 0x80. */
void St1d_actor_move_on_or_turn_at_wall(StgRec *rec) {
    s16 turned; /* narrow so the first angle compare loads the unsigned halfword like the original: an s32 turned changes one instruction */

    if (rec->fC4 & 0xF00) {
        rec->vel_x = 0x80;
        rec->state = 5;
        rec->f09 = 0;
        turned = (rec->f56 + 0x800) & 0xFFF; /* f56 reread, not cached: a local gives 11 differing lines (244 -> 248 B) */
        rec->f380 = turned;
        if (turned >= rec->f56) {
            rec->anim_id = 0xD;
        } else {
            rec->anim_id = 0xE;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        St1d_actor_turn_to_f380_then_patrol_walk((StgRec *)rec);
        return;
    }
    if (rec->f385 != 0) {
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f385 = rec->f385 - 1;
        return;
    }
    if (rec->fA6 != 1) {
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x80;
}

/* If f385 != 0 decrements it; otherwise sets f09 = 0 and f44 = 0x80. */
void St1d_actor_count_f385_then_patrol(StgRec *rec) {
    if (rec->f385 != 0) {
        rec->f385--;
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x80;
}

/* Fade-in step of a stage object (kind not shown): when fA6 is 0 it sets f382 to 0x20 and calls Stg_chase_player_timed. While f03 is 2
 * it packs the three 5-bit colour channels at +0x64..+0x66 into f15E, raises the third by one per frame with the top bit of
 * f15E set, and at 0x10 clears that bit, fixes the third at 0x10 and raises the first two by 4 until the first reaches 0x10.
 * When fA7 is -1 it ends the fade: for f03 other than 2 it clears bit 1 and sets bit 0x80 of the flag byte at +0xCA, sets f44
 * to 0x80, f09 to 0, writes 0x10 (halfword +0x382) and 0x3C (byte +0x386) and returns; for f03 2 it sets f09 to 8. */
/* Fade-in step of a stage object (kind not shown): when fA6 is 0 it sets f382 to 0x20 and calls Stg_chase_player_timed. While f03 is 2
 * it packs the three 5-bit colour channels at +0x64..+0x66 into f15E, raises the third by one per frame with the top bit of
 * f15E set, and at 0x10 clears that bit, fixes the third at 0x10 and raises the first two by 4 until the first reaches 0x10.
 * When fA7 is -1 it ends the fade: for f03 other than 2 it clears bit 1 and sets bit 0x80 of the flag byte at +0xCA, sets f44
 * to 0x80, f09 to 0, writes 0x10 (halfword +0x382) and 0x3C (byte +0x386) and returns; for f03 2 it sets f09 to 8. */
void Stg_actor_update_fade_alt(StgRec *obj) {
    St1dChan64 *chan = (St1dChan64 *)((u8 *)obj + 0x64); /* PS1-layout: three colour channel bytes */
    St1dTail348 *tail = (St1dTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    St1dGrpC4 *flags = (St1dGrpC4 *)((u8 *)obj + 0xC4); /* PS1-layout */
    u32 color;

    if (obj->fA6 == 0) {
        obj->f382 = 0x20;
        Stg_chase_player_timed(obj);
    }
    if (obj->f03 == 2) {
        /* the three channels are read into u8 locals first (the original loads all three bytes before the masks); with s32 locals the loads are scheduled differently */
        u8 b0 = chan->red & 0x1F;
        u8 b1 = chan->green & 0x1F;
        u8 b2 = chan->blue & 0x1F;
        u8 n; /* a u8 local: as an s32, 17 differing lines (formlint) */

        obj->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
        n = chan->blue + 1;
        chan->blue = n;
        color = obj->f15E | (-0x8000);
        obj->f15E = color;
        if ((s8)chan->blue >= 0x10) {
            obj->f15E = color & 0x7FFF;
            chan->blue = 0x10;
            if ((s8)chan->red != 0x10) {
                chan->red = chan->red + 4;
                chan->green = chan->green + 4;
            }
        }
    }
    if (obj->fA7 == -1) {
        if (obj->f03 != 2) {
            flags->hit_flags &= 0xFD;
            obj->vel_x = 0x80;
            obj->f09 = 0;
            tail->turn_step = 0x10;
            tail->cooldown = 0x3C;
            flags->f7 = 0;
            flags->hit_flags |= 0x80;
            return;
        }
        obj->f09 = 8;
        obj->state = 0;
    }
}

/* Runs the state handler of a stage record: calls the function that the table Subcity_alt_close_range_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_c(StgRec *obj) {
    PS1_FN(StgFn, Subcity_alt_close_range_states[obj->state])(obj);
}

extern u32 D_80098844;
/* State 0 of the second foe's close-range mode (slot 0 of Subcity_alt_close_range_states).
 * Turns f56 toward the player pos with Bearing_step_yaw (limit f382), masked 0xFFF. When the low
 * halfword of the step is 0, sets fAC = 3, mask 0x02 of fCA, calls Actor_anim_select_yaw_pose(rec, fAC, 0),
 * state = 1 and the halfword at +0xC8 = byte [0xB] of the D_80098844[f02] record. */
void Stg_actor_close_face_player_alt(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 step;
    s32 model;

    step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f382);
    rec->f56 = (rec->f56 + step) & 0xFFF;
    if ((s16)step == 0) {
        rec->anim_id = 3;
        rec->fCA = rec->fCA | 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id /* unsigned reload (lbu) of the s8 field, kept for the match */, 0);
        /* the descriptor byte is read before the state store, kept for the match */
        model = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB]; /* PS1-layout: model byte at descriptor +0xB */
        rec->state = 1;
        rec->fC8 = model;
    }
}

/* State 1 of the foe's close-range mode: when the animation event fA6 is 2, state = 2 (the ramp-up).
 * The Stg_actor_close_wait_event family (its b copy in st1d by the suffix rule): six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_wait_event_b(StgRec *rec) {
    if (rec->fA6 == 2) {
        rec->state = 2;
    }
}

/* State 2 of the foe's close-range mode: f395 += 8 each frame; when the animation event fA6 is 1, state = 3 (the ramp-down).
 * The Stg_actor_close_ramp_up family (its b copy in st1d by the suffix rule): six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_up_b(StgRec *rec) {
    rec->f395 += 8;
    if (rec->fA6 == 1) {
        rec->state = 3;
    }
}

/* State 3 of the foe's close-range mode: f395 -= 8 each frame; once f395 is below 0x21, state = 4 (Stg_actor_close_end) and fCA mask 2 cleared.
 * The Stg_actor_close_ramp_down family (its b copy in st1d by the suffix rule): six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_down_b(StgRec *rec) {
    rec->f395 -= 8;
    if (rec->f395 < 0x21) {
        rec->state = 4;
        rec->fCA &= 0xFD;
    }
}

/* State 4 of the second foe's close-range mode (slot 4 of Subcity_alt_close_range_states).
 * When fA7 == -1, sets the byte at +0x386 = 0x3C. For f03 != 2 sets f09 = 0 and state = 6, else
 * f09 = 8 and state = 0. If mask 0x80 of fCA is set, the byte at +0xCB = 0 and fCA keeps mask
 * 0x80. Then the halfword at +0x382 = 0x10, fAC = 1 and Actor_anim_select_yaw_pose(rec, 1, 0). */
void Stg_actor_close_end_alt(StgRec *rec) {
    StgTail348 *grp = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    St1dGrpC4 *flags = (St1dGrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */

    if (rec->fA7 == -1) {
        *((u8 *)rec + 0x386) = 0x3C; /* PS1-layout */
        if (rec->f03 != 2) {
            rec->f09 = 0;
            rec->state = 6;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
        if (flags->hit_flags & 0x80) {
            flags->f7 = 0;
            flags->hit_flags = flags->hit_flags | 0x80;
        }
        grp->u38.h.f382 = 0x10;
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    }
}

/* One colour-fade step of the stage actor (the Stg_actor_* family): starts animation 5 (fAC, Actor_anim_select_yaw_pose) and sets state 6,
 * packs the 5-bit channels +0x64..+0x66 into f15E with bit 15 set and counts +0x66 up; at 0x10 bit 15 is cleared and +0x64/+0x65
 * rise by 4 until +0x64 is 0x10. What f15E colours is not read. Same asm in st09/st0e/st13/st14 and twice in st1d (docs/naming.md). */
void Stg_actor_fade_step_alt(StgRec *obj) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)obj + 0x64); /* PS1-layout */
    u32 tint;

    obj->anim_id = 5;
    Actor_anim_select_yaw_pose((u8 *)obj, 5, 0);
    obj->state = 6;
    obj->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 33 differing lines, 200 -> 208 B (formlint) */
    fade->blue++;
    tint = obj->f15E | (-0x8000);
    obj->f15E = tint;
    if (fade->blue >= 0x10) {
        obj->f15E = tint & 0x7FFF;
        fade->blue = 0x10;
        if (fade->red != 0x10) {
            fade->red += 4;
            fade->green += 4;
        }
    }
}

/* Stg_actor_face_player_fade: turns the heading f56 toward the player
 * (Bearing_step_yaw, limit f382), resets state to 0 once fA7 == -1, then
 * runs the Stg_actor_fade_step fade on the bytes +0x64..+0x66 into f15E.
 * The actor identity is unknown. */
void Stg_actor_face_player_fade_alt(StgRec *obj) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)obj + 0x64); /* PS1-layout */
    s32 turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->f382);
    u32 tint;

    obj->f56 = (obj->f56 + turn) & 0xFFF; /* f56 is read after the call */
    if (obj->fA7 == -1) {
        obj->state = 0;
    }
    obj->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 30 differing lines, 236 -> 244 B (formlint) */
    fade->blue++;
    tint = obj->f15E | (-0x8000);
    obj->f15E = tint;
    if (fade->blue >= 0x10) {
        obj->f15E = tint & 0x7FFF;
        fade->blue = 0x10;
        if (fade->red != 0x10) {
            fade->red += 4;
            fade->green += 4;
        }
    }
}

/* Turns f56 toward Player_work_pos with Bearing_step_yaw (limit f382), masked 0xFFF; when fA7 == -1 sets
 * f09 = 1 and state = 0. When f03 == 2, rebuilds f15E from the 5-bit fields of the bytes at
 * +0x64..+0x66 and subtracts 4 from the first two (both zeroed and mask 0x8000 set in f15E when
 * the first goes negative); while f15E (as s16) has mask 0x8000 the third byte is decremented,
 * floored at 0. */
void Stg_actor_face_player_fadeout_alt(StgRec *r) {
    u8 *c1;
    u8 *c2;
    u32 v;
    s32 a, b, c;

    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->f382)) & 0xFFF;
    if (r->fA7 == -1) {
        r->f09 = 1;
        r->state = 0;
    }
    if (r->f03 == 2) {
        St1dChan64 *c0 = (St1dChan64 *)((u8 *)r + 0x64); /* PS1-layout: three colour channel bytes */
        c1 = &c0->green;
        c2 = &c0->blue;
        a = c0->red & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | ((u32)b << 5) | ((u32)c << 10);
        c0->red -= 4;
        *c1 -= 4;
        if (*(s8 *)((u8 *)r + 0x64) < 0) { /* PS1-layout: signed reload differs from the unsigned channel view */
            c0->red = 0;
            *c1 = 0;
            r->f15E |= 0x8000;
        }
        if ((s16)r->f15E & 0x8000) {
            v = *c2 - 1;
            *c2 = v;
            if ((s8)v < 0) {
                *c2 = 0;
            }
        }
    }
}

/* Per-frame step of a stage object of this overlay (an entry of the object table, handler table Subcity_alt_hop_states indexed by the state byte +0xA): runs the state
 * handler, then for a record of type 2 (byte +3) fades its colour halfword f15E: three bytes at +0x64..+0x66 hold the 5-bit red, green and blue levels, the colour is
 * built from them and red and green drop by 4 per frame; when red goes negative both are cleared and bit 15 of the colour is set, which counts blue down by one per frame.
 * With blue at zero the colour is the bare bit 15 and the three bytes are cleared. Then the animation is ticked (Actor_anim_tick_b), the word at +0xC4 receives the
 * result of Contact_move_actor and `ground_y` the height probe (Record_height_probe). Unless bit 6 of the byte +0xCA is set: `ground_y` exceeding the previous y (pos2.y) by 0x10 or more
 * switches the record to byte +9 = 5, state 0, animation 6 (once); otherwise the record is put on the ground (pos.y and the fixed-point y f20), and if it was in byte +9 = 5 and not
 * yet in state 2 it moves to state 2 with animation 7 and clears f74. `hit` is the group at +0xC4. The object is not known, so the function keeps its address name. */
void Stg_actor_hop_step_alt(StgRec *obj) {
    StgHitC4 *hit;
    u8 *green;
    u8 *blue;
    s8 blue_level; /* s8: an s32 changes 28 lines (484 -> 472 B) */
    s32 ground_y;

    hit = (StgHitC4 *)((u8 *)obj + 0xC4); /* PS1-layout */
    PS1_FN(StgFn, Subcity_alt_hop_states[obj->state])(obj);
    if (obj->f03 == 2) {
        St1dChan64 *red = (St1dChan64 *)((u8 *)obj + 0x64); /* PS1-layout: three colour channel bytes */
        green = &red->green;
        blue = (u8 *)&obj->f66;
        blue_level = *blue;
        if (blue_level == 0) {
            *(s16 *)&obj->f15E = -0x8000;
            *blue = 0;
            *green = 0;
            red->red = 0;
        } else {
            obj->f15E = (red->red & 0x1F) | ((*green & 0x1F) << 5) | ((blue_level & 0x1F) << 10);
            red->red -= 4;
            *green -= 4;
            if (*(s8 *)((u8 *)obj + 0x64) < 0) { /* PS1-layout: signed reload differs from the unsigned channel view */
                red->red = 0;
                *green = 0;
                obj->f15E |= 0x8000;
            }
            if ((s16)obj->f15E & 0x8000) {
                blue_level = *blue - 1;
                *blue = blue_level;
                if (blue_level < 0) {
                    *blue = 0;
                }
            }
        }
    }
    Actor_anim_tick_b(obj);
    hit->contact_result = Contact_move_actor((u8 *)obj);
    ground_y = Record_height_probe((u8 *)obj);
    if (!(hit->hit_mask.b.flags & 0x40)) {
        if (ground_y - ((StgMove *)obj)->pos2.y >= 0x10) {
            if (obj->f09 != 5) {
                obj->f09 = 5;
                obj->state = 0;
                obj->anim_id = 6;
                Actor_anim_select_yaw_pose((u8 *)obj, 6, 0);
            }
        } else {
            if (obj->f09 == 5) {
                if (obj->state != 2) {
                    obj->state = 2;
                    obj->anim_id = 7;
                    Actor_anim_select_yaw_pose((u8 *)obj, 7, 0);
                    obj->f74 = 0;
                }
                }
            ((StgMove *)obj)->pos.y = ground_y;
            obj->f20 = (u32)ground_y << 16;
        }
    }
}

/* When fA6 == 1, sets f46 = -0x300, state = 1, f74 = 1 and plays sound 0x15F at pos with
 * Sound_queue_command_at. */
void St1d_actor_hop_launch_on_fa6(StgRec *rec) {
    if (rec->fA6 == 1) {
        rec->vel_y = -0x300;
        rec->state = 1;
        rec->f74 = 1;
        Sound_queue_command_at(0x15F, &rec->pos);
    }
}

/* State 1 of the hop mode, the airborne step (table slot 1, between St1d_actor_hop_launch_on_fa6 and St1d_actor_hop_end_then_patrol in the second foe's table; the _b copy by the
 * suffix rule, its body the same as the others): moves by f44 and the
 * vertical speed f46 (Actor_move_by_heading), then adds the gravity f4E to f46. Once f46 is 0 or more (past the top of the arc;
 * negative Y is up), turns f56 toward the player (Player_work_pos) with nominal step 0x10 (Bearing_step_yaw) when f1DC is 2, and clears
 * bit 0x40 of fCA. Six copies: st09, st0e, st13, st14 and st1d's two foes (tools/families.py --extent). */
void Stg_actor_hop_airborne_b(StgRec *rec) {
    s16 vertical_velocity;

    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0); /* NEEDED (formlint): reread rec->vel_y x2 cached in a new local of the field's own type: 27 differing lines, size 156 -> 164 B. */
    vertical_velocity = rec->vel_y + rec->accel_y;
    rec->vel_y = vertical_velocity;
    if (vertical_velocity >= 0) {
        if (rec->f1DC == 2) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x10)) & 0xFFF;
        }
        rec->fCA &= 0xBF;
    }
}

/* When fA7 (as s8) is -1, sets fAC = 1, calls Actor_anim_select_yaw_pose(rec, 1, 0), then f44 = 0x80, f09 = 0,
 * state = 0, f0F = 0, f385 = 0x78, the byte at +0x384 = 0 and fCA &= 0xFC. */
void St1d_actor_hop_end_then_patrol(StgRec *rec) {
    if (rec->fA7 == -1) {
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->vel_x = 0x80;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->f385 = 0x78;
        rec->f384 = 0;
        rec->fCA &= 0xFC;
    }
}
