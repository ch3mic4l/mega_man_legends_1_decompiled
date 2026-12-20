/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks, jump-case values and instruction immediates read from the asm; the 1,024-literal limit is passed here. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "ovl/stgactorinit.h"
#include "stgqueue.h"
#include "plwork.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "playerpos.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "gte.h"
#include "psyq/libgpu.h"
#include "bearing.h"
#include "gamehelpers.h"
#include "mojislot.h"
#include "stage_id.h"
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
void Actor_anim_tick_b(void *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St09_pool_20_handler_rows[];
extern u8 St09_pool_40_handler_rows[];
extern u8 St09_pool_60_handlers[];
extern u8 St09_effect_kind_handlers[];
extern u8 St09_pool_C0_handlers[];
extern u8 St09_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s32 D_800989FC;
void St09_entry_setup_set_flag_16(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St09_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0(StgRec *arg0);
extern u32 St09_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 St09_spawned_slot_mask;
extern u32 St09_spawned_slot_actors[];
void Stg_spawn_queue_run_slot(s8 arg0);
void St09_defer_record_3C0_free_3A48(u8 *arg0);
extern u8 St09_turn_choice_weights[];
s32 Stg_turn_pick_weighted(StgRec *arg0);
void St09_defer_record_3C0_free_5D20(StgRec *arg0);
void St09_hit_pause_4_frames(StgRec *arg0);
u8 *Pool_take_small_effect(void);
s32 Contact_move_actor(u8 *rec);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void St09_step_actor_impact_lunge(StgRec *arg0);
extern u8 St09_mode_pick_weights[];
s32 St09_mode_pick_weighted(StgRec *arg0);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St09_actor_with_children_modes[];
void Stg_actor_with_children_step(StgRec *arg0);
extern u32 St09_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *h);
void St09_defer_record_3C0_free_8098(StgRec *h);
void Player_post_request(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;
void Stg_step_husband_dialogue_cue(StgRec *arg0);
void St09_defer_record_3C0_free_8C70(u8 *arg0);
extern u8 St09_reaction_weights[];
s32 Stg_react_pick_weighted(StgRec *arg0);
extern u32 St09_actor_slot_handlers[];
typedef void StgFnV1(StgRec *, s32);
void Stg_actor_slot_run(ObjHdr *h);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Stg_interactive_object_setup(StgRec *);
s32 Stg_interactive_object_available(StgRec *);
s32 Stg_interactive_object_facing_test(StgRec *);

/* Per-tick state machine of a stage object (f08 0..10): sets up its animation (Stg_interactive_object_setup, Actor_anim_select_yaw_pose), waits until the player's f184 holds
 * this record and Stg_interactive_object_facing_test accepts, then (Actor_end_check true) sets the player's kind to 3 and f448 to 48; state 7 acts on f0D / f0E
 * (Player_post_request, Moji_start_row_message, Sce_flag_set(f0C + 0x400)); state 10 calls Actor_work_clear on the player, clears f184 and sets bit 1 of its f00.
 * Ends with Hit_queue_test and one Nearobj_append_single call. What the object is is not known. */
void Stg_interactive_object_state(StgRec *rec, s32 unused) {
    StgEffect308 *grp = (StgEffect308 *)((u8 *)rec + 0x308); /* PS1-layout: group flags and effect vector */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f08) {
    case 0:
        Stg_interactive_object_setup(rec);
        rec->f08 = rec->f08 + 1;
        /* fallthrough */
    case 1:
        if (Stg_interactive_object_available(rec) & 0xFF) {
            Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        } else {
            Actor_anim_select_yaw_pose((u8 *)rec, 2, 0x10);
            grp->f308 |= 2;
        }
        rec->f08 = rec->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(rec)) {
            break;
        }
        if (Stg_interactive_object_facing_test(rec) & 0xFF) { /* a byte answer (tools/formlint.py; figures at st00 Stg_interactive_object_state) */
            rec->f08 = rec->f08 + 1;
        } else {
            pl->f184 = 0;
        }
        break;
    case 3:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            PS1_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            Pool_apply_flags(0x3FE, 1);
            rec->f00 |= 1;
            rec->f06 |= 1;
            rec->f08++; /* `++`: as `rec->f08 = rec->f08 + 1`, 11 differing lines (the loads of f00 and f06 come after the stores) */
        }
        break;
    case 4:
        rec->f08 = rec->f08 + 1;
        break;
    case 5:
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
            Sound_queue_command_at(0x103, &rec->pos);
        } else {
            rec->f08 = rec->f08 + 1;
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 7:
        if (Stg_interactive_object_available(rec) & 0xFF) { /* a byte answer (tools/formlint.py; figures at st00 Stg_interactive_object_state) */
            s8 v = rec->f0D; /* a signed byte (tools/formlint.py; figures at st00 Stg_interactive_object_state) */

            if (v == 0) {
                Player_post_request(PS1_A(&rec->pos), 2, 0, (s8)rec->f0E);
            } else if (v == 1) {
                Player_post_request(PS1_A(&rec->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 amount = (((v & 0x7F) << 8) | rec->f0E) * 10; /* multiplied by 10 here and divided back at the call, as the original does (ruling FP5-Q1 (a), user 2026-12-01) */

                Moji_start_row_message(2, 1, amount / 10, 0);
                Sce_flag_set((s8)rec->f0C + 0x400);
            } else if ((s8)rec->f0E == -1) {
                Moji_start_row_message(2, 2, 0, 0);
            } else {
                s32 c = rec->f0C;

                if (c == 0x40 || c == 0x42) {
                    Player_post_request(PS1_A(&rec->pos), 2, 0, 0xC);
                } else {
                    Moji_start_row_message(2, 0, rec->f0E, 0);
                }
                Sce_flag_set((s8)rec->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            Moji_start_row_message(2, 2, 0, 0);
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
            Sound_queue_command_at(0x104, &rec->pos);
        } else {
            rec->f08 = rec->f08 + 1;
        }
        rec->f08 = rec->f08 + 1;
        break;
    case 6:
    case 9:
        if (rec->fA7 < 0) {
            rec->f08 = rec->f08 + 1;
        }
        Actor_anim_tick_b(rec);
        break;
    case 10:
        Pool_apply_flags(0x3FE, 2);
        Actor_work_clear((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        grp->f308 &= 0xFFFD;
        rec->f08 = 1;
        break;
    }
    Hit_queue_test((u8 *)rec, 1, 0, 0);
    Nearobj_append_single((u8 *)&rec->pos, 0x28, 0, 0x8000, rec->f01, (u8 *)&grp->f320, 0x04000000, 0, 0x80); /* PS1-layout */
    STG_SET_HALF_PAIR(grp->f320.vx, grp->f320.vy, 0, 0);
}

s32 Chase_step_toward_player(void *arg0, u8 *arg1);
extern u32 St09_interactive_object_handlers[];

typedef void StgU8Fn(u8 *);

/* Per-frame update: fAD = fAC, f15E = 0x4210. When f08 is nonzero, Chase_step_toward_player (+0x328, the record) sets mask 1 of f308 if it returns nonzero and clears it otherwise. Calls the handler St09_interactive_object_handlers[f08] with the record. With f08 == 0, Hit_queue_test (record, 1, -1, 0x01000000); otherwise Nearobj_append_single at +0x310 with the halfword at +0x31E, 0, 0x8000, f01. When fAC is unchanged, Actor_anim_tick_b on the record. The word at +0x320 is cleared.
 * Slot 1 of the interactive object's two-entry table St09_actor_slot_handlers (slot 0 Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *rec, s32 unused) {
    u8 *sub;
    s32 flags;

    rec->prev_anim_id = rec->anim_id;
    sub = (u8 *)rec + 0x308; /* PS1-layout */
    rec->f15E = 0x4210;
    if (rec->f08 != 0) {
        if (Chase_step_toward_player((u8 *)rec + 0x328, (u8 *)rec) != 0) { /* PS1-layout */
            /* f308 is read in each arm: cached in a local the function differs (23 differing lines, 280 -> 272 B) */
            flags = rec->f308 | 1;
        } else {
            flags = rec->f308 & 0xFFFE;
        }
        rec->f308 = flags;
    }
    PS1_FN(StgU8Fn, St09_interactive_object_handlers[rec->f08])((u8 *)rec);
    if (rec->f08 == 0) {
        Hit_queue_test((u8 *)rec, 1, -1, 0x01000000);
    } else {
        Nearobj_append_single(sub + 8 /* PS1-layout */, *(s16 *)(sub + 0x16 /* PS1-layout */), 0, 0x8000, rec->f01, sub + 0x18 /* PS1-layout */, *(s32 *)(sub + 4 /* PS1-layout */), 0, 0);
    }
    if (rec->prev_anim_id == (u8)rec->anim_id) {
        Actor_anim_tick_b(rec);
    }
    *(u32 *)(sub + 0x18) = 0; /* PS1-layout */
}

extern u32 D_8008CE74;

/* A timed step handler (state byte +9). 0 runs Stg_interactive_object_setup and animation 0; 1 waits until the player is bound to the record and Stg_interactive_object_facing_test answers nonzero (else releases him);
 * 3 starts text slot 4, animation 1 and sound 0x103, then 4 releases the player and sets the counter (byte +0xA) to 1; 5 counts it down and at 0 resets to state 1 with
 * counter 0x2D and the group word 0x048C0002. The same function as st1d Stg_interactive_object_talk (identical asm, F164).
 * Slot 0 of the interactive object's f08 table St09_interactive_object_handlers: waits to be the player's selection, then shows text slot 4. */
void Stg_interactive_object_talk(u8 *h) { /* u8 *: the handler table St09_interactive_object_handlers calls it so (tablecheck); st1d's copy is called with a StgRec * */
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgHalves308 *grp = (StgHalves308 *)((u8 *)rec + 0x308); /* PS1-layout; D7 R1 (2026-11-11): one use, the pair store in state 5; the asm forms it once at the top (addiu a0, s0, 0x308 in the delay slot of the f09 range test) */

    switch (rec->f09) {
    case 0:
        Stg_interactive_object_setup(rec);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (Stg_interactive_object_facing_test(rec) & 0xFF) { /* matching form: low-byte mask (a full-width test changes 11 lines and shrinks the function from 352 to 348 bytes) */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        Moji_start_slot_message(4, D_8008CE74, -1);
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Sound_queue_command_at(0x103, &rec->pos);
        rec->f09 += 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        rec->state = rec->state - 1; /* reread below, not cached in a local: a local changes 8 lines and shrinks the function from 352 to 348 bytes */
        if (rec->state == 0) {
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            STG_SET_HALF_PAIR(grp->f4, grp->f6, 2, 0x48C);
        }
        break;
    }
}

void Stg_interactive_object_take_damage(StgRec *);
s32 Stg_interactive_object_spawn_ahead(StgRec *);
/* Handler (table St09_interactive_object_handlers): case 0 steps f09 and falls into case 1, where the byte at +0xA counts down; at 0 f08 = 3 and f09 = 0. Then Stg_interactive_object_take_damage.
 * Slot 1 of the interactive object's f08 table St09_interactive_object_handlers: ticks its countdown and steps on when it runs out; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_countdown(u8 *obj) {
    StgRec *rec = (StgRec *)obj; /* the handler table calls it with a u8 * */
    /* u8 kept: widening `step` to s32/u32 gives 5 differing lines (112 -> 104 B) (formlint) */
    u8 step = rec->f09;
    /* u8 kept: widening `left` to s32/u32 gives 5 differing lines (112 -> 108 B) (formlint) */
    u8 left;

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = rec->state - 1; /* the countdown byte (state) */
        rec->state = left;
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

/* Handler (table St09_interactive_object_handlers): f09 0 waits for mask 1 of f308, then steps f09. Cases 1, 3 and 5 call Stg_interactive_object_spawn_ahead; when it returns nonzero (low byte), state = 4 and f09 steps. Cases 2, 4 and 6 count state down and step f09 at 0. Case 7: f08 = 1, f09 = 0, state = 0x1E. Then Stg_interactive_object_take_damage.
 * Slot 3 of the interactive object's five-entry f08 table St09_interactive_object_handlers (slot 0 Stg_interactive_object_talk, slot 1 Stg_interactive_object_countdown): once group flag 1 of +0x308 is set it tries a spawn (Stg_interactive_object_spawn_ahead) on each update until one succeeds (a failed allocation is retried on a later update); each success starts a four-update countdown in state before the next attempt, and after the third spawn's countdown it goes back to slot 1 with state 0x1E. */
void Stg_interactive_object_spawn_three(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
    u16 *pad;

    pad = &rec->f308; /* the original forms this address before the switch (addiu a0,s0,0x308); reading rec->f308 in the case compiles lhu 0x308(s0) instead */
    switch (rec->f09) {
    case 0:
        if (*pad & 1) {
            rec->f09 += 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* the & 0xFF mask is the original's (andi v0,v0,0xff after the call); without it 10 lines differ and the function shrinks from 220 to 216 bytes */
        if (Stg_interactive_object_spawn_ahead(rec) & 0xFF) {
            rec->state = 4;
            rec->f09 += 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        rec->state -= 1;
        if (rec->state == 0) {
            rec->f09 += 1;
        }
        break;
    case 7:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0x1E;
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

void Stage_pickup_drop_first(void *, void *);

/* Creates an effect record with Pool_take_small_effect; when it exists: kind = 5, f2 = 0x80, f3 = 0, f38 = the position at +0x310 of this record; Stage_pickup_drop_first (record, pos); Pool_defer_class20_free on this record.
 * Slot 4 of the interactive object's f08 table St09_interactive_object_handlers; Stg_interactive_object_take_damage selects it when f6E <= 0 after a hit. */
void Stg_interactive_object_destroy(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
    StgFx *fx = (StgFx *)Pool_take_small_effect();

    if (fx != 0) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0;
        fx->pos = *(StgPos *)((u8 *)rec + 0x310); /* PS1-layout */
        Stage_pickup_drop_first(rec, &rec->pos);
        Pool_defer_class20_free((u8 *)rec);
    }
}

/* Handler: Pool_defer_class20_free on the record. */
void St09_defer_record_3C0_free_A9B0(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. Callers test only the low byte. Written as an
 * early return: a single `return a && b` form turns into gcc's store-flag tail. */
s32 Stg_interactive_object_available(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Copies the position at +0x180 to +0xC4, and the player's pos to fC4. Calls Actor_probe_target_direction (record, the player, {2, 9, 4}, out); returns 0 when the result has mask 0x10, else 1. */
s32 Stg_interactive_object_facing_test(StgRec *r) {
    s32 out[4];
    s16 spec[3];

    *(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
    ((PL_WORK *)Player_work)->fC4 = ((PL_WORK *)Player_work)->pos;
    spec[0] = 2;
    spec[1] = 9;
    spec[2] = 4;
    if (Actor_probe_target_direction((u8 *)r, Player_work, spec, out) & 0x10) {
        return 0;
    }
    return 1;
}

/* Damage intake: the word at +0x320 has the damage in its low 24 bits; when that is nonzero and the word has mask 0x38000000, fB2 = f6E, f6E -= the damage, f30A = 0xA, f15E = 0x7FFF; when f6E is then <= 0, f08 = 4 and f09 = 0.
 * Called each frame by Stg_interactive_object_countdown and Stg_interactive_object_spawn_three; at f6E <= 0 it selects slot 4 (Stg_interactive_object_destroy). */
void Stg_interactive_object_take_damage(StgRec *r) {
    u32 dmg;
    u32 packed;

    packed = *(u32 *)&r->f320; /* vx and vy as one word */
    dmg = packed & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((dmg != 0) && (packed & 0x38000000)) {
        r->fB2 = r->f6E;
        r->f6E -= dmg;
        r->f30A = 0xA;
        if (r->f6E <= 0) {
            r->f08 = 4;
            r->f09 = 0;
        }
        r->f15E = 0x7FFF;
    }
}

/* Writes to dst the point (side, up, -fwd) turned about Y by yaw (RotMatrixY, ApplyMatrixSV); when fwd is negative, fwd and side are negated and yaw += 0x800 first. Returns dst.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
void *Stg_turn_offset_by_heading(void *dst, s32 yaw, s16 fwd, s16 up, s32 side) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 fwd2; /* s16 kept: s32 gives 13 differing lines */
    s16 side2; /* s16 kept: s32 gives 6 differing lines, 224 -> 220 B */
    s32 angle;

    angle = yaw;
    fwd2 = fwd;
    side2 = side;
    if (fwd < 0) {
        fwd2 = -fwd;
        side2 = -side;
        angle += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(angle, (MATRIX *)mtx);
    in.x = side2;
    in.y = up;
    in.z = -fwd2;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)dst = out;
    return dst;
}

/* Takes a record from Pool_take_class60_actor and, when there is one, sets it up as kind 6 (flag 3) at
 * rec's position raised by 0x3C (fix = pos << 16), with f64 = rec's f56, f9C = 0x20 and
 * fA0 = 0x10. rec's pos and fix are then restored from pos2/fix2 before
 * Sound_queue_command_at(0xB2, &rec->pos). Returns 1 when a record was taken, else 0.
 * Called by Stg_interactive_object_spawn_three (slot 3 of the interactive object's f08 table) once per spawn. */
s32 Stg_interactive_object_spawn_ahead(StgRec *rec) {
    StgRec *spawned;
    StgMove *rec_move;
    StgMove *spawned_move;

    spawned = (StgRec *)Pool_take_class60_actor();
    if (spawned != NULL) {
        spawned_move = (StgMove *)spawned;
        rec_move = (StgMove *)rec;
        spawned->f00 = 3;
        spawned->f02 = 6;
        spawned->f03 = 0;
        Actor_move_by_heading((u8 *)rec, 0x6E, 0, 0);
        rec_move->pos.y -= 0x3C;
        spawned_move->pos = rec_move->pos;
        spawned_move->fix.x = (s32)((u32)spawned_move->pos.x << 0x10);
        spawned_move->fix.y = (s32)((u32)spawned_move->pos.y << 0x10);
        spawned_move->fix.z = (s32)((u32)spawned_move->pos.z << 0x10);
        spawned->f64 = rec->f56;
        spawned->f9C = 0x20;
        spawned->fA0 = 0x10;
        rec_move->pos = rec_move->pos2;
        rec_move->fix = rec_move->fix2;
        Sound_queue_command_at(0xB2, &rec_move->pos);
    }
    return spawned != NULL;
}

extern u32 St09_variant_actor_states[];

/* Per-frame update: saves pos to +0x2C, f1C..f28 to +0x34..+0x40 and the position at +0x54 to +0x5C; f15E = 0x4210; f1DA = rand(). With f03 == 2 and f08 nonzero, f00 |= 2 before the dispatch. Calls the handler St09_variant_actor_states[f08]. With f03 == 2 and f08 nonzero afterwards: when the byte at +0x67 is nonzero and the byte at +0x64 is 0, sound 0x190 at pos and +0x67 = 0; when +0x67 is 0 and +0x64 is above 0, sound 0x191 and +0x67 = 1; when f15E is negative as a halfword and the byte at +0x66 is 0, f00 &= 0xFD. With f03 == 2, the word at +0x350 having the address mask sets f15E = 0x7FFF. The word at +0x350 is cleared. */
void Stg_actor_variant_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *p348;
    u8 *p64;

    ((StgMove *)rec)->pos2 = rec->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f1DA = rand();
    p348 = (u8 *)rec + 0x348 /* PS1-layout */;
    p64 = (u8 *)rec + 0x64 /* PS1-layout */;
    if (rec->f03 == 2) {
        if (rec->f08 != 0) { /* f08 is reread here and at the dispatch, not cached in a local: a local changes 27 lines and shrinks the function from 472 to 464 bytes */
            rec->f00 |= 2;
        }
    }
    PS1_FN(StgU8Fn, St09_variant_actor_states[rec->f08])((u8 *)rec);
    if (rec->f03 == 2) {
        if (rec->f08 != 0) {
            if (*(s8 *)(p64 + 3) != 0) { /* PS1-layout */
                if (*(s8 *)p64 == 0) {
                    Sound_queue_command_at(0x190, &rec->pos);
                    *(s8 *)(p64 + 3) = 0; /* PS1-layout */
                }
            }
            if (*(s8 *)(p64 + 3) == 0) { /* PS1-layout */
                if (*(s8 *)p64 > 0) {
                    Sound_queue_command_at(0x191, &rec->pos);
                    *(s8 *)(p64 + 3) = 1; /* PS1-layout */
                }
            }
            if ((*(s16 *)&rec->f15E & 0x8000) && (*(s8 *)(p64 + 2) == 0)) { /* signed halfword load, as the original */ /* PS1-layout */
                rec->f00 &= 0xFD;
            }
        }
        if ((rec->f03 == 2) && (*(u32 *)(p348 + 8) & PSX_TAG_ADDR_MASK)) { /* PS1-layout */
            rec->f15E = 0x7FFF;
        }
    }
    *(u32 *)(p348 + 8) = 0; /* PS1-layout */
}

extern u8 St09_actor_variant_collision_bounds[];
void Stg_actor_variant_step(u8 *);
void Actor_reset_13_joint_scales(u8 *);
/* Sets the actor type, life and variant fields from the descriptor table.
 * Initializes the motion block, starts its animation and enters its first tick. */
/* FAKEMATCH(D7, edited body): holds the hit member address across Actor_anim_select_yaw_pose for the damage store (D7, 2026-10-26). The descriptor byte 0xB store is written ahead of the f1DC..fCA stores (Carry Q1, user 2026-11-11: the asm loads it first, and that load through the descriptor table cannot move above the may-alias byte stores through actor). */
void Stg_actor_variant_init(u8 *obj) {
    StgRec *actor = (StgRec *)obj;
    StgVariantHit *hit;
    s32 type_life;

    Actor_reset_13_joint_scales((u8 *)actor);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x01000100;
    STG_SET_SCALEZ_COLOUR(actor, 0x100, 0);
    actor->f78 = (s32)PS1_A(St09_actor_variant_collision_bounds);
    STG_SET_BYTE_QUAD(((StgVariantRec *)actor)->colour_r, ((StgVariantRec *)actor)->colour_g,
                      ((StgVariantRec *)actor)->colour_b, ((StgVariantRec *)actor)->sound_latch, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f70, actor->f71, actor->f72, actor->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(actor->f74, actor->f75, actor->f76, actor->f77, 0, 0, 0, 0);
    actor->f386 = 0;
    actor->f73 = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xA];
    ((StgVariantRec *)actor)->descriptor_flags = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xB]; /* Carry Q1 (user 2026-11-11): stored ahead of the f1DC..fCA stores, as the asm loads it first */
    actor->f1DC = 0;
    actor->f1D8 = 0;
    actor->f1DD = 0x1E;
    ((StgVariantRec *)actor)->sound_latch = 0;
    actor->fCA = 0;
    Chase_init((u8 *)actor + 0x368, 5, -0x60); /* PS1-layout */
    type_life = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    hit = &((StgVariantRec *)actor)->hit;
    actor->f6E = type_life;
    actor->fB0 = type_life;
    actor->fB2 = type_life;
    actor->f08 = 1;
    if (actor->f03 == 0) {
        actor->vel_x = 0x50;
        actor->f09 = 0;
        actor->state = 0;
        actor->f0F = 0;
        actor->anim_id = 1;
        actor->f385 = 0x78;
        actor->f384 = 0;
    } else {
        actor->f08 = 3;
        actor->vel_x = 0x1E0;
        actor->anim_id = 0;
        actor->f385 = 0x78;
        actor->f384 = 0;
    }
    actor->f15E = 0x4210;
    actor->accel_y = 0x30;
    Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0); /* (u8) kept: fAC is s8, the plain form loads it with lb where the original has lbu (1 differing line) */
    hit->damage = 0;
    Stg_actor_variant_step((u8 *)actor);
}

/* The hit-mask bytes at +0xC4 of the record as these handlers hold them through one pointer (PS1-layout, offsets from the record start in the
 * comments): f6 is StgRec fCA (flag bits 0x01..0x80), f7 is fCB (the hit countdown cleared when the 0x80 flag is set), f4 is fC8
 * (the descriptor flags halfword, OR-ed into the packet mode). Readers: Stg_actor_variant_step (f4, f6, f7), Stg_actor_close_end (f6, f7) and Stg_actor_update_fade (f6; it only writes f7). Same layout as st13's St13GrpC4. */
typedef struct {
    u8 pad0[0x4];
    u16 f4;         /* 0xC8 (StgRec fC8, the descriptor flags; Stg_actor_approach_chase and Stg_actor_close_face_player set it by name) */
    u8 f6;          /* 0xCA (StgRec fCA) */
    u8 f7;          /* 0xCB (StgRec fCB) */
} St09GrpC4;
PS1_LAYOUT(St09GrpC4, 8);

void Stg_actor_ground_follow(StgRec *arg0);
extern u32 St09_variant_actor_modes[];

/* Per-tick handler of a record that takes hits (the kind is unknown; twin of st0e Stg_actor_variant_step): counts f1DD and f1D8 down, applies the damage in
 * the word at +0x350 to f6E (f09 = 7 at 0 or less, else hit sound and f09 / animation), otherwise picks f09 and the state, then runs
 * St09_variant_actor_modes[f09], plays sound 0x159 / 0x15A for fA6 mask 0x04 / 0x08 and emits the packets (Nearobj_append_single, Shadow_queue_actor).
 * Slot 1 of the actor variant's state table (St09_variant_actor_states), after Stg_actor_variant_init: the per-frame step. */
void Stg_actor_variant_step(u8 *h) {
    StgRec *actor = (StgRec *)h;
    s16 local_off[4];
    VECTOR world_off;
    u8 *tail = (u8 *)actor + 0x348; /* PS1-layout */
    St09GrpC4 *flags = (St09GrpC4 *)((u8 *)actor + 0xC4); /* PS1-layout */
    u8 *cnt = (u8 *)actor + 0x1D8; /* PS1-layout */
    StgBytes64 *bytes64 = (StgBytes64 *)((u8 *)actor + 0x64); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 dmg;
    s32 r;
    u8 st; /* narrow: widening it to s32 or u32 changes 16 lines and shrinks the function from 2324 to 2316 bytes (formlint) */

    actor->fCA &= 0xF7;
    if (Chase_step_toward_player((u8 *)actor + 0x368 /* PS1-layout */, (u8 *)actor) != 0) {
        actor->fCA |= 8;
    }
    if (actor->f1DD != 0) {
        actor->f1DD--;
    }
    if ((u16)actor->f1D8 != 0) {
        actor->f1D8--;
    }
    dmg = *(u32 *)((u8 *)actor + 0x350) /* PS1-layout: a word over f350 and f352 */ & PSX_TAG_ADDR_MASK;
    if (dmg != 0) {
        if (actor->f09 == 1) {
            actor->f1DC++;
        }
        actor->fB2 = actor->f6E;
        actor->f6E -= dmg;
        actor->f1D8 += dmg;
        if (actor->f6E <= 0) {
            actor->f09 = 7;
            actor->fCA &= 0xFD;
        } else {
            actor->f15E = 0x7FFF;
            if ((!(actor->fCA & 0x10) && (u16)actor->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[9] /* PS1-layout: descriptor byte +9 */) || (*(u32 *)((u8 *)actor + 0x350) /* PS1-layout: a word over f350 and f352 */ & 0x20000000)) {
                if (actor->f09 != 5) {
                    Sound_queue_command_at(0xA2, &actor->pos);
                    flags->f6 = (flags->f6 | 0x10) & 0xDF;
                    *(u16 *)cnt = 0;
                    cnt[4] = 0; /* PS1-layout */
                    cnt[5] = 0x1E; /* PS1-layout */
                    actor->f09 = 6;
                    r = Bearing_turn_quadrant(&actor->pos, tail + 0x10, actor->f56, 0); /* PS1-layout */
                    actor->vel_x = 0xC0;
                    actor->vel_y = -0xC0;
                    flags->f6 &= 0xFD;
                    actor->f56 = (r + 0x800) & 0xFFF;
                    if (!(r & 0xFFFF0000)) {
                        actor->state = 0;
                        actor->anim_id = 8;
                        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
                    } else {
                        actor->state = 1;
                        actor->anim_id = 0xA;
                        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
                    }
                }
            } else {
                Sound_queue_command_at(0xA0, &actor->pos);
                if (actor->f1DD != 0) {
                    if (actor->f1DC == 2 && actor->f09 != 5) {
                        actor->f09 = 5;
                        actor->state = 0;
                        actor->anim_id = 6;
                        Actor_anim_select_yaw_pose((u8 *)actor, 6, 0);
                        actor->fCA |= 0x40;
                    }
                } else {
                    actor->f1DD = 0x1E;
                    actor->f1DC = 0;
                    if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)actor)->fix, actor->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && actor->f09 != 8) {
                        actor->f09 = 6;
                        actor->state = 4;
                        Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, actor->f56, actor->f382);
                        actor->anim_id = 0xD;
                        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
                    }
                }
            }
        }
    } else {
        st = actor->f09;
        if (!(st >= 2 && st < 4) && !(st >= 4 && st < 6) && !(actor->fCA & 0x10) && st != 8) { /* Matching form: a u8 copy of f09 with range tests ((u32)(st - 2) < 2 adds a mask) */
            s8 cd = actor->f386; /* matching form: a signed byte copy, an s32 local changes 34 listing lines and shrinks the function from 2324 to 2320 bytes */
            if (cd != 0) {
                actor->f386 = cd - 1;
            }
            if (actor->fCA & 8) {
                if (actor->f09 != 1) {
                    if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)actor)->fix, actor->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                        u32 d = actor->f80;
                        if (d > 0x80000) {
                            actor->f09 = 1;
                            actor->state = 0;
                        } else {
                            if (d <= 0x1E847 && actor->f386 == 0) {
                                if (actor->f03 != 2) {
                                    actor->f09 = 3;
                                    actor->state = 0;
                                } else {
                                    actor->f09 = 3;
                                    actor->state = 5;
                                    bytes64->blue = 0;
                                    bytes64->green = 0;
                                    bytes64->red = 0;
                                }
                                ((StgTail348 *)tail)->u38.h.f382 = 0x80;
                            } else {
                                actor->f09 = 0;
                                actor->state = 6;
                                if (!(flags->f6 & 0x80)) {
                                    flags->f7 = 0;
                                    flags->f6 |= 0x80;
                                }
                                ((StgTail348 *)tail)->u38.h.f382 = 0x10;
                                if (actor->f03 != 2 && !(flags->f6 & 1)) {
                                    actor->f09 = 4;
                                    actor->anim_id = 5;
                                    flags->f6 = (flags->f6 | 3) & 0x7F;
                                    Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0); /* fAC read back after its store, as the original does: caching it in a local changes 21 lines and shrinks the function from 2324 to 2320 bytes (formlint) */
                                }
                            }
                        }
                    } else {
                        actor->f09 = 0;
                        actor->state = 6;
                        if (!(actor->fCA & 0x80)) {
                            actor->fCB = 0;
                            actor->fCA |= 0x80;
                        }
                        actor->f382 = 0x10;
                        if ((u32)actor->f80 <= 0x1E847) {
                            if (actor->f386 == 0) {
                                if (actor->f03 != 2) {
                                    actor->f09 = 3;
                                    actor->state = 0;
                                } else {
                                    actor->f09 = 3;
                                    actor->state = 5;
                                    bytes64->blue = 0;
                                    bytes64->green = 0;
                                    bytes64->red = 0;
                                }
                                flags->f6 &= 0x7F;
                                ((StgTail348 *)tail)->u38.h.f382 = 0x80;
                            }
                        }
                    }
                }
                if ((*(u32 *)((u8 *)actor + 8) /* PS1-layout: a word over f08..f0B */ & 0xFFFF00) == 0x60000 && (u8)actor->anim_id != 1) {
                    actor->anim_id = 1;
                    Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
                }
            } else if (actor->f09 == 0) {
                if (actor->state == 6) {
                    actor->vel_x = 0x50;
                    actor->state = 0;
                    actor->f0F = 0;
                    actor->f385 = 0x78;
                    actor->f384 = 0;
                    actor->fCA &= 0x7E;
                }
            }
        }
    }
    PS1_FN(StgFn, St09_variant_actor_modes[actor->f09])(actor);
    if (*(u8 *)&actor->fA6 & 4) {
        Sound_queue_command_at(0x159, &actor->pos);
    } else if (*(u8 *)&actor->fA6 & 8) {
        Sound_queue_command_at(0x15A, &actor->pos);
    }
    st = actor->f09; /* Matching form: u8 copy and range test, as above */
    if (!(st >= 5 && st < 7) && st != 7) {
        Stg_actor_ground_follow(actor);
    }
    if (actor->f03 == 2) {
        if (((s16)actor->f15E & 0x8000) && bytes64->blue == 0) {
            actor->f00 &= 0xFD;
        }
        if (!(actor->f00 & 2)) { /* Matching form: the copy and the call are written in each arm (the arms differ in the last argument only) */
            *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
            Nearobj_append_single(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, (s8)actor->f73 | 0x04080000, 0x800000, 0x80); /* PS1-layout */
        } else {
            *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
            Nearobj_append_single(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, (s8)actor->f73 | 0x04080000, 0x800000, 0); /* PS1-layout */
        }
    } else {
        *(StgPos *)tail = *(StgPos *)&actor->f180[0]; /* PS1-layout */
        Nearobj_append_single(tail, 0x50, 0, 0x8000, actor->f01, tail + 8 /* PS1-layout */, (s8)actor->f73 | 0x04080000, 0x800000, 0); /* PS1-layout */
    }
    if (flags->f6 & 2) {
        local_off[0] = 0;
        local_off[1] = 0x4D0;
        local_off[2] = -0x20;
        ApplyMatrix((MATRIX *)((u8 *)actor + 0x228) /* PS1-layout */, (SVECTOR *)local_off, &world_off);
        ((StgPos *)tail)->x = actor->f180[2].vx + world_off.vx;
        ((StgPos *)tail)->y = actor->f180[2].vy + world_off.vy;
        ((StgPos *)tail)->z = actor->f180[2].vz + world_off.vz;
        Nearobj_append_single(tail, 0x28, 0, 0x8000, actor->f01, tail + 0x18 /* PS1-layout */, flags->f4 | 0x05080000, 0, 0x80); /* PS1-layout */
        ApplyMatrix((MATRIX *)((u8 *)actor + 0x268) /* PS1-layout */, (SVECTOR *)local_off, &world_off);
        ((StgPos *)tail)->x = actor->f180[4].vx + world_off.vx;
        ((StgPos *)tail)->y = actor->f180[4].vy + world_off.vy;
        ((StgPos *)tail)->z = actor->f180[4].vz + world_off.vz;
        Nearobj_append_single(tail, 0x28, 0, 0x8000, actor->f01, tail + 0x18 /* PS1-layout */, flags->f4 | 0x05080000, 0, 0x80); /* PS1-layout */
    }
    if (actor->f03 != 2 && (actor->f00 & 2)) {
        Shadow_queue_actor((u8 *)actor, 0xA0, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_3C0_free_B998(u8 *rec) {
    Pool_defer_class20_free(rec);
}

extern s8 Game_stage[];
/* When f80 (as unsigned) <= 0x80000 or Game_stage (halfword) is 0x21D: f08 = 1, f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose (record, 6, 0), fCA |= 0x40; otherwise Actor_anim_tick_b on the record. With f03 == 2: f15E = -0x8000 and the bytes at +0x64..+0x66 = 0. */
void Stg_actor_variant_wait_player_near(u8 *h) {
    StgRec *rec = (StgRec *)h;
    StgBytes64 *p64;

    void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);

    p64 = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    if (((u32)rec->f80 <= 0x80000U) || (*(u16 *)&Game_stage == STAGE_AREA(STAGE_SUB_CITY, 2))) {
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
        p64->blue = 0;
        p64->green = 0;
        p64->red = 0;
    }
}

extern u32 St09_patrol_states[];

/* Colour-fade step of a stage object: runs the state handler St09_patrol_states[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void Stg_actor_patrol_step(StgRec *obj) {
    StgBytes64 *chan = (StgBytes64 *)((u8 *)obj + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 red, green, blue;

    PS1_FN(StgFn, St09_patrol_states[obj->state])(obj);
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

void Stg_actor_patrol_turn_back(StgRec *arg0);
/* When fC4 has mask 0xF00: f380 = (f56 + 0x800) & 0xFFF, state = 5, fAC = 0xE if f56 > f380 else 0xD, Actor_anim_select_yaw_pose (record, fAC, 0), Stg_actor_patrol_turn_back, return. Otherwise Actor_move_by_heading (record, f44, 0, 0). f385 nonzero just counts down. At 0, with fA6 == 1: when f1DA has mask 1 clear, the byte at +0x384 is incremented if f0F is 0, and when that byte is not 1, f385 = 0x78, f0F = 0 and return. Otherwise (and with f1DA mask 1 set): state = 3, f0D = -0x80, f0E = 0, f0F = 3, the position at +0x378 = pos, f385 = 0xA, +0x384 = 0, f380 = f56. */
void Stg_actor_patrol_walk(StgRec *r) {
    s8 timer;
    s32 grp;

    if (r->fC4 & 0xF00) {
        r->f380 = (r->f56 + 0x800) & 0xFFF;
        r->state = 5;
        if (r->f56 > r->f380) {
            r->anim_id = 0xE;
        } else {
            r->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)r, (u8)r->anim_id, 0);
        Stg_actor_patrol_turn_back((StgRec *)r);
        return;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    timer = r->f385;
    if (timer == 0) {
        grp = r->fA6;
        if (grp == 1) {
            if (!(r->f1DA & 1)) {
                if (*(s8 *)&r->f0F == 0) {
                    r->f384 += 1;
                }
                if (r->f384 != grp) {
                    r->f385 = 0x78;
                    r->f0F = 0;
                    return;
                }
            }
            r->state = 3;
            r->f0D = -0x80;
            r->f0E = 0;
            r->f0F = 3;
            *(StgPos *)((u8 *)r + 0x378) = r->pos; /* PS1-layout */
            r->f385 = 0xA;
            r->f384 = 0;
            r->f380 = r->f56;
        }
    } else {
        r->f385 = timer - 1;
    }
}

/* Turns f56 by 0x40 per call toward f380 - 0x400 (f0E == 0, down) or f380 + 0x400 (f0E nonzero, up), masked 0xFFF; on arriving, state = 2 and f385 = 5. f56 is masked 0xFFF. */
void Stg_actor_reaction_turn_quarter(StgRec *h) {
    u8 *raw = (u8 *)h;
    StgRec *r;
    s16 next; /* s16 kept: s32 gives 17 differing lines, 136 -> 116 B */

    r = (StgRec *)raw;
    if ((s8) r->f0E == 0) { /* (s8) kept: without it 1 differing line */
        if (r->f56 == ((r->f380 - 0x400) & 0xFFF)) { /* r->f380 read twice: one cached local gives 5 differing lines */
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

/* f385 counts down (byte); at 0: f44 = 0x50, f385 = 0x78, state = 0, fAC = 1, fCA &= 0xFE, Actor_anim_select_yaw_pose (record, 1, 0). */
void Stg_actor_patrol_resume_walk(StgRec *r) {
    s32 timer;

    timer = *(u8 *)&r->f385 - 1;
    *(u8 *)&r->f385 = timer;
    /* low-byte zero test kept: a direct byte test emits andi 0xFF instead of the original sll 24, and a full-width test would lose the wraparound */
    if (((u32)timer << 0x18) == 0) {
        r->vel_x = 0x50;
        *(u8 *)&r->f385 = 0x78;
        r->state = 0;
        r->anim_id = 1;
        r->fCA = r->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
    }
}

/* State 3 of the foe's patrol table (slot 3 of St09_patrol_states).
 * state = 1, f385 = 0xA; with f1DA mask 1 set f0E = 0 and fAC = 0xD, else f0E = 1 and fAC = 0xE; Actor_anim_select_yaw_pose (record, fAC, 0). */
void Stg_actor_patrol_look_start(StgRec *r) {
    r->state = 1;
    r->f385 = 0xA;
    if ((u16)r->f1DA & 1) {
        r->f0E = 0;
        r->anim_id = 0xD;
    } else {
        r->f0E = 1;
        r->anim_id = 0xE;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (u8)r->anim_id, 0);
}

/* Slot 4 of the patrol actor's state table St09_patrol_states (after Stg_actor_patrol_look_start, which sets f385 = 0xA):
 * f385 == 0: state = 1; otherwise f385 counts down. */
void Stg_actor_patrol_wait_timer(StgRec *r) {
    if (r->f385 == 0) {
        r->state = 1;
        return;
    }
    r->f385--;
}

/* Turns f56 by 0x80 toward f380 (up when f380 >= f56, else down); when they are equal: f44 = 0x50, state = 0, f0F = 0, the byte at +0x384 = 0, fAC = 1, fCA &= 0xFE, Actor_anim_select_yaw_pose (record, 1, 0). f56 is masked 0xFFF. */
void Stg_actor_patrol_turn_back(StgRec *h) {
    u8 *raw = (u8 *)h;
    StgRec *r = (StgRec *)raw;
    /* kept s16: widening changes the code (the function shrinks by 8 bytes) */
    s16 heading = r->f56;
    s32 target = r->f380;

    if (heading == target) {
        r->vel_x = 0x50;
        r->state = 0;
        r->f0F = 0;
        r->f384 = 0;
        r->anim_id = 1;
        r->fCA = r->fCA & 0xFE;
        Actor_anim_select_yaw_pose(raw, 1, 0);
    } else {
        if (target >= heading) { /* the store sits in each arm: a shared temporary takes another register */
            r->f56 = heading + 0x80;
        } else {
            r->f56 = heading - 0x80;
        }
    }
    r->f56 = (u16)r->f56 & 0xFFF;
}

/* With f03 == 2 and the word at +0x08 masked 0xFFFF00 equal to 0x60000: while the counter fCB is below 0xB4 it adds
 * Bearing_step_yaw(pos, Player_work_pos, f56, f382) to f56 (mask 0xFFF), moves the record by f44 (Actor_move_by_heading) and counts up; at 0xB4
 * it clears the counter, sets f09 = 1 and state 0 and clears fCA bit 7 (mask 0x80). Otherwise it turns f56 the same way with
 * the halfword at +0x382 and moves by f44. */
/* FAKEMATCH(ps1-split, edited body): the mode test reads f08..f0B as one word through PS1_GET_BYTE_QUAD_WORD (a cast word read over byte fields, refused 2026-11-03; R1, user 2026-11-19); the tail pointer is the typed D7 R1 form (one use, read before the first call of the last path; allowed 2026-11-11, no class); functest st09_Stg_chase_player_timed */
void Stg_chase_player_timed(StgRec *r) {
    StgTail348 *tail = (StgTail348 *)((u8 *)r + 0x348); /* PS1-layout; D7 R1 (2026-11-11): one use, the f382 step of the last turn; the asm forms the base once at the top (addiu a1, s0, 0x348 in the delay slot of the f03 test) and reads +0x3A through it, with no call on that path */

    if (r->f03 == 2 && (PS1_GET_BYTE_QUAD_WORD(r->f08, r->f09, r->state, r->f0B) & 0xFFFF00) == 0x60000) {
        if (r->fCB < 0xB4U) {
            r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, PLAYER_POS_SVECTOR(), r->f56, r->f382)) & 0xFFF;
            Actor_move_by_heading((u8 *)r, (s32)r->vel_x, 0, 0);
            r->fCB++;
            return;
        }
        r->fCB = 0;
        r->f09 = 1;
        r->state = 0;
        r->fCA &= 0x7F;
        return;
    }
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, PLAYER_POS_SVECTOR(), r->f56, tail->u38.h.f382)) & 0xFFF;
    Actor_move_by_heading((u8 *)r, (s32)r->vel_x, 0, 0);
}

extern u32 St09_approach_states[];
/* An object-loop step: runs the record's per-state handler St09_approach_states[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read.
 * The same function as st13's Stg_state_tint_step (identical asm: tools/families.py).
 * Slot 1 of st09's table St09_variant_actor_modes (as st14's Stg_state_tint_step in D_80115B44): the copy of Stg_state_tint_step. */
void Stg_state_tint_step(StgRec *obj) {
    StgBytes64 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, St09_approach_states[obj->state])(obj);
    /* PS1-layout: ramp is the three colour bytes at +0x64, +0x65, +0x66 of the record */
    ramp = (StgBytes64 *)((u8 *)obj + 0x64);
    if (obj->f03 == 2) {
        hold = *(s8 *)&obj->f387;
        if (hold == 0) {
            /* PS1-layout: the three 5-bit channels are read into narrow locals first (the original loads all three bytes before the masks);
             * as u32/s32: b0 12, b1 13, b2 4 differing lines; with the masks inline instead of locals: 13 to 16 lines. */
            u8 b0 = ramp->red & 0x1F;
            u8 b1 = ramp->green & 0x1F;
            u8 b2 = ramp->blue & 0x1F; /* u8: see above */
            obj->f15E = (b0 | (b1 << 5)) | ((u32)b2 << 10);
            /* PS1-layout: the +0x66 channel steps up */
            n = ramp->blue + 1;
            ramp->blue = n;
            tint = obj->f15E | (-0x8000);
            obj->f15E = tint;
            /* PS1-layout: the ramp bytes again */
            if (ramp->blue >= 0x10) {
                obj->f15E = tint & 0x7FFF;
                ramp->blue = 0x10;
                /* PS1-layout: channels +0x64, +0x65 */
                if (ramp->red != 0x10) {
                    ramp->red = ramp->red + 4;
                    ramp->green = ramp->green + 4;
                }
            }
        } else {
            obj->f387 = hold - 1;
            *(s16 *)&obj->f15E = -0x8000;
            /* PS1-layout: the three channels cleared */
            ramp->blue = 0;
            ramp->green = 0;
            ramp->red = 0;
        }
    }
}

/* State 0 of the foe's approach table (slot 0 of St09_approach_states).
 * fAC = 0, Actor_anim_select_yaw_pose (record, 0, 0), f385 = 0xA, f1DE = 0x5A, state = 1, f387 = 1. */
void Stg_actor_approach_start(StgRec *r) {
    r->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->f385 = 0xA;
    r->f1DE = 0x5A;
    r->state = 1;
    r->f387 = 1;
}

/* f387 = 1. While f385 is nonzero it counts down and f56 += Bearing_step_yaw (pos, the player's pos, f56, 0x80), masked 0xFFF and the call returns. Otherwise fAC = 2, Actor_anim_select_yaw_pose (record, 2, 0); with f03 == 2, f387 = 7 and the bytes at +0x64..+0x66 = 0; f44 = 0x1E0, state = 2, f382 = 0x10. */
void Stg_actor_approach_aim(StgRec *r) {
    s8 t;

    r->f387 = 1;
    t = r->f385;
    if (t != 0) {
        r->f385 = --t;
        r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, r->f56, 0x80)) & 0xFFF;
        return;
    }
    r->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
    if (r->f03 == 2) {
        r->f387 = 7;
        *((u8 *)r + 0x64) = 0; /* PS1-layout */
        *((u8 *)r + 0x65) = 0; /* PS1-layout */
        *((u8 *)r + 0x66) = 0; /* PS1-layout */
    }
    r->vel_x = 0x1E0;
    r->state = 2;
    r->f382 = 0x10;
}

extern u8 Player_work_fix[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
extern s16 D_800B5206[];
void Stg_actor_approach_give_up(StgRec *arg0);
void Stg_actor_update_fade(u8 *);
/* When Bearing_in_opposed_windows_vec (+0x1C, f56, 0x400, the player's fix, the player's rot.y, 0x400) is 0 or f1DE is 0: with f03 == 2 and f1DE == 0, f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose (record, 6, 0), fCA |= 0x40, return; otherwise state = 3, f385 = 0x14, the byte at +0xCB = 0, fCA |= 0x80, Stg_actor_approach_give_up. Otherwise f1DE counts down; when f80 (as unsigned) <= 0x1387F: fAC = 4, f09 = 2, fCA |= 2, Actor_anim_select_yaw_pose (record, fAC, 0), sound 0x15B at pos, the halfword at +0xC8 = byte +0xC of the record D_80098844[f02] translates to, Stg_actor_update_fade; else Stg_chase_player_timed. */
void Stg_actor_approach_chase(StgRec *r) {
    /* NEEDED: r->f1DE is read twice; cached in a local it is 26 differing lines */
    if ((Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)r)->fix, r->f56, 0x400, (VECTOR *)Player_work_fix, D_800B5206[0], 0x400) == 0) || (r->f1DE == 0)) {
        if ((r->f03 == 2) && (r->f1DE == 0)) {
            r->f09 = 5;
            r->state = 0;
            r->anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
            r->fCA |= 0x40;
            return;
        }
        r->state = 3;
        r->f385 = 0x14;
        r->fCB = 0;
        r->fCA |= 0x80;
        Stg_actor_approach_give_up(r);
        return;
    }
    r->f1DE--;
    if ((u32)r->f80 <= 0x1387F) {
        r->anim_id = 4;
        r->f09 = 2;
        r->fCA |= 2;
        Actor_anim_select_yaw_pose((u8 *)r, (u8)r->anim_id, 0);
        Sound_queue_command_at(0x15B, &r->pos);
        r->fC8 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xC]; /* PS1-layout: descriptor byte +0xC */
        Stg_actor_update_fade((u8 *)r);
        return;
    }
    Stg_chase_player_timed(r);
}

/* When fC4 has mask 0xF00: f44 = 0x50, state = 5, f09 = 0, f380 = (f56 + 0x800) & 0xFFF, fAC = 0xE if f380 < f56 else 0xD, Actor_anim_select_yaw_pose (record, fAC, 0), Stg_actor_patrol_turn_back, return. Otherwise, while f385 is nonzero: Actor_move_by_heading (f44, 0, 0) and f385 counts down; at 0, with fA6 != 1 only Actor_move_by_heading (f44, 0, 0); with fA6 == 1, f09 = 0 and f44 = 0x50. */
void Stg_actor_approach_give_up(StgRec *r) {
    if (r->fC4 & 0xF00) {
        r->vel_x = 0x50;
        r->state = 5;
        r->f09 = 0;
        r->f380 = (r->f56 + 0x800) & 0xFFF; /* NEEDED: r->f56 is read twice; cached in a local it is 11 differing lines, 244 -> 248 B */
        if (r->f380 < r->f56) {
            r->anim_id = 0xE;
        } else {
            r->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)r, (u8)r->anim_id, 0);
        Stg_actor_patrol_turn_back((void *)r); /* void *: the copies in other overlays declare this callee with a StgRec * or a u8 * parameter */
        return;
    }
    if (r->f385 != 0) {
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
        r->f385 = r->f385 - 1;
        return;
    }
    if (r->fA6 != 1) {
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
        return;
    }
    r->f09 = 0;
    r->vel_x = 0x50;
}

/* While f385 is nonzero it counts down; then f09 = 0 and f44 = 0x50. */
void Stg_actor_approach_return_after_wait(StgRec *r) {
    if (r->f385 != 0) {
        r->f385--;
        return;
    }
    r->f09 = 0;
    r->vel_x = 0x50;
}

/* Per-frame update: runs Stg_chase_player_timed while fA6 == 0 (f382 = 0x20). In f03 state 2
 * it packs the bytes +0x64..+0x66 into the 5:5:5 colour f15E and steps the
 * fade (bit 15 set until +0x66 reaches 0x10). On fA7 == -1, state 2 sets
 * f09 = 8 and state 0; others reset f09/f44, +0x382/+0x386 and fCA/fCB. */
void Stg_actor_update_fade(u8 *actor) {
    StgRec *rec = (StgRec *)actor;
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    u8 *group = (u8 *)rec + 0x348; /* PS1-layout */
    St09GrpC4 *flags = (St09GrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    u32 tint;

    if (rec->fA6 == 0) {
        rec->f382 = 0x20;
        Stg_chase_player_timed(rec);
    }
    if (rec->f03 == 2) { /* f03 reread below, not cached: a local is 5 differing lines (formlint) */
        rec->f15E = (fade->red & 0x1F) | ((fade->green & 0x1F) << 5) | ((fade->blue & 0x1F) << 10); /* f0 reread below, not cached: a local is 35 differing lines, 340 -> 348 B (formlint) */
        fade->blue++;
        tint = rec->f15E | (-0x8000);
        rec->f15E = tint;
        if (fade->blue >= 0x10) {
            rec->f15E = tint & 0x7FFF;
            fade->blue = 0x10;
            if (fade->red != 0x10) {
                fade->red += 4;
                fade->green += 4;
            }
        }
    }
    if (rec->fA7 == -1) {
        if (rec->f03 != 2) {
            flags->f6 &= 0xFD;
            rec->vel_x = 0x50;
            rec->f09 = 0;
            ((StgTail348 *)group)->u38.h.f382 = 0x10;
            group[0x3E] = 0x3C; /* PS1-layout */
            flags->f6 |= 0x80;
            flags->f7 = 0;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
    }
}

extern u32 St09_close_range_states[];

/* Runs the state handler of a stage record: calls the function that the table St09_close_range_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St09_close_range_states[obj->state])(obj);
}

/* State 0 of the foe's close-range mode (slot 0 of St09_close_range_states).
 * step = Bearing_step_yaw (pos, the player's pos, f56, f382); f56 += step, masked 0xFFF; when step (as s16) is 0: fAC = 3, fCA |= 2, Actor_anim_select_yaw_pose (record, fAC, 0), state = 1, the halfword at +0xC8 = byte +0xB of the record D_80098844[f02] translates to. */
void Stg_actor_close_face_player(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 step;
    s32 model;

    step = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f382);
    r->f56 = (r->f56 + step) & 0xFFF;
    if ((s16)step == 0) {
        r->anim_id = 3;
        r->fCA = r->fCA | 2;
        Actor_anim_select_yaw_pose((u8 *)r, (u8)r->anim_id /* unsigned reload (lbu) of the s8 field, kept for the match */, 0);
        /* the descriptor byte is read before the state store, kept for the match */
        model = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB]; /* PS1-layout: model byte at descriptor +0xB */
        r->state = 1;
        r->fC8 = model;
    }
}

/* State 1 of the foe's close-range mode: when the animation event fA6 is 2, state = 2 (the ramp-up).
 * The Stg_actor_close_wait_event family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_wait_event(StgRec *r) {
    if (r->fA6 == 2) {
        r->state = 2;
    }
}

/* State 2 of the foe's close-range mode: f395 += 8 each frame; when the animation event fA6 is 1, state = 3 (the ramp-down).
 * The Stg_actor_close_ramp_up family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_up(StgRec *r) {
    r->f395 += 8;
    if (r->fA6 == 1) {
        r->state = 3;
    }
}

/* State 3 of the foe's close-range mode: f395 -= 8 each frame; once f395 is below 0x21, state = 4 (Stg_actor_close_end) and fCA mask 2 cleared.
 * The Stg_actor_close_ramp_down family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_down(StgRec *r) {
    r->f395 -= 8;
    if (r->f395 < 0x21) {
        r->state = 4;
        r->fCA &= 0xFD;
    }
}

/* State 4 of the foe's close-range mode (slot 4 of St09_close_range_states).
 * When fA7 == -1: the byte at +0x386 = 0x3C; f03 != 2 gives f09 = 0, state = 6, else f09 = 8, state = 0; when the byte at +0xCA has mask 0x80, the byte at +0xCB = 0 (and mask 0x80 is ORed into +0xCA again); the halfword at +0x382 = 0x10, fAC = 1, Actor_anim_select_yaw_pose (record, 1, 0). */
void Stg_actor_close_end(StgRec *r) {
    StgTail348 *grp = (StgTail348 *)((u8 *)r + 0x348); /* PS1-layout */
    St09GrpC4 *flags = (St09GrpC4 *)((u8 *)r + 0xC4); /* PS1-layout */

    if (r->fA7 == -1) {
        r->f386 = 0x3C;
        if (r->f03 != 2) {
            r->f09 = 0;
            r->state = 6;
        } else {
            r->f09 = 8;
            r->state = 0;
        }
        if (flags->f6 & 0x80) {
            flags->f7 = 0;
            flags->f6 = flags->f6 | 0x80;
        }
        grp->u38.h.f382 = 0x10;
        r->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
    }
}

/* One colour-fade step of the stage actor (the Stg_actor_* family): starts animation 5 (fAC, Actor_anim_select_yaw_pose) and sets state 6,
 * packs the 5-bit channels +0x64..+0x66 into f15E with bit 15 set and counts +0x66 up; at 0x10 bit 15 is cleared and +0x64/+0x65
 * rise by 4 until +0x64 is 0x10. What f15E colours is not read. Same asm in st09/st0e/st13/st14 and twice in st1d (docs/naming.md). */
void Stg_actor_fade_step(StgRec *obj) {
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
void Stg_actor_face_player_fade(StgRec *obj) {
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

/* f56 += Bearing_step_yaw (pos, Player_work_pos, f56, f382), masked 0xFFF. fA7 == -1 sets f09 = 1, state = 0. With f03 == 2: f15E = the bytes at +0x64, +0x65 and +0x66, each masked 0x1F, packed at shifts 0, 5 and 10; then the bytes at +0x64 and +0x65 -= 4; when the byte at +0x64 goes negative (as s8) both are 0 and f15E |= 0x8000; when f15E is then negative (as s16), the byte at +0x66 -= 1, clamped to 0. */
void Stg_actor_face_player_fadeout(StgRec *r) {
    u8 *c0;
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
        c0 = (u8 *)&r->f64;
        c1 = c0 + 1;
        c2 = (u8 *)&r->f66;
        a = *c0 & 0x1F;
        b = *c1 & 0x1F;
        c = *c2 & 0x1F;
        r->f15E = a | ((u32)b << 5) | ((u32)c << 10);
        *c0 -= 4;
        *c1 -= 4;
        if ((s8)*c0 < 0) {
            *c0 = 0;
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

s32 Record_height_probe(u8 *rec);
s32 Contact_move_actor(u8 *rec);
extern u32 St09_actor_hop_handlers[];

/* Runs the handler St09_actor_hop_handlers[state]. With f03 == 2 the bytes at +0x64..+0x66 do the same packing and countdown as Stg_actor_face_player_fadeout, except that the byte at +0x66 == 0 sets f15E = -0x8000 and clears the three bytes. Then Actor_anim_tick_b; the word at +0xC4 = Contact_move_actor; ylevel = Record_height_probe. When the byte at +0xCA has no mask 0x40: if ylevel minus the halfword at +0x2E is >= 0x10, f09 != 5 sets f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose (record, 6, 0); else, when f09 == 5 and state != 2: state = 2, fAC = 7, Actor_anim_select_yaw_pose (record, 7, 0), f74 = 0; and in that else branch, whichever of those happened, pos.y = ylevel, f20 = ylevel << 0x10. */
void Stg_actor_hop_step(StgRec *r) {
    s32 ylevel;
    StgHitC4 *blk;
    s8 b66; /* kept s8: s32 changes 23 lines (484 -> 480 bytes) */
    s32 dec;

    blk = (StgHitC4 *)((u8 *)r + 0xC4); /* PS1-layout: the hit group at 0xC4 (the result word, then the flags byte at +6) */
    PS1_FN(StgFn, St09_actor_hop_handlers[r->state])(r);
    if (r->f03 == 2) {
        b66 = *(s8 *)((u8 *)r + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (b66 == 0) {
            *(s16 *)((u8 *)r + 0x15E) = -0x8000; /* PS1-layout */
            /* PS1-layout: +0x66, +0x65, +0x64 */
            *((u8 *)r + 0x66) = 0;
            *((u8 *)r + 0x65) = 0;
            *((u8 *)r + 0x64) = 0;
        } else {
            r->f15E = (*((u8 *)r + 0x64) & 0x1F) | ((*((u8 *)r + 0x65) & 0x1F) << 5) | ((b66 & 0x1F) << 0xA); /* PS1-layout */
            *((u8 *)r + 0x64) = *((u8 *)r + 0x64) - 4; /* PS1-layout */
            *((u8 *)r + 0x65) = *((u8 *)r + 0x65) - 4; /* PS1-layout */
            /* PS1-layout: +0x64 */
            if (*(s8 *)((u8 *)r + 0x64) < 0) {
                /* PS1-layout: +0x64, +0x65 */
                *((u8 *)r + 0x64) = 0;
                *((u8 *)r + 0x65) = 0;
                r->f15E = r->f15E | 0x8000;
            }
            if ((s16)r->f15E & 0x8000) { /* kept as a reread: a cached local changes 26 lines (484 -> 480 bytes) */
                dec = *((u8 *)r + 0x66) - 1; /* PS1-layout */
                /* PS1-layout: +0x66 */
                *((u8 *)r + 0x66) = dec;
                if ((s8)dec < 0) {
                    /* PS1-layout: +0x66 */
                    *((u8 *)r + 0x66) = 0;
                }
            }
        }
    }
    Actor_anim_tick_b(r);
    blk->contact_result = Contact_move_actor((u8 *)r);
    ylevel = Record_height_probe((u8 *)r);
    if (!(blk->hit_mask.b.flags & 0x40)) {
        if ((ylevel - ((StgMove *)r)->pos2.y) >= 0x10) {
            if (r->f09 != 5) {
                r->f09 = 5;
                r->state = 0;
                r->anim_id = 6;
                Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
            }
        } else {
            if (r->f09 == 5) {
                if (r->state != 2) {
                    r->state = 2;
                    r->anim_id = 7;
                    Actor_anim_select_yaw_pose((u8 *)r, 7, 0);
                    r->f74 = 0;
                }
            }
            r->pos.y = ylevel;
            r->f20 = (s32)((u32)ylevel << 0x10);
        }
    }
}

/* fA6 == 1: f46 = -0x200, state = 1, f74 = 1, sound 0x15F at pos. */
void Stg_actor_hop_start(StgRec *r) {
    if (r->fA6 == 1) {
        r->vel_y = -0x200;
        r->state = 1;
        r->f74 = 1;
        Sound_queue_command_at(0x15F, &r->pos);
    }
}

/* State 1 of the hop mode, the airborne step (table slot 1, between Stg_actor_hop_start and Stg_actor_hop_end): moves by f44 and the
 * vertical speed f46 (Actor_move_by_heading), then adds the gravity f4E to f46. Once f46 is 0 or more (past the top of the arc;
 * negative Y is up), turns f56 toward the player (Player_work_pos) with nominal step 0x10 (Bearing_step_yaw) when f1DC is 2, and clears
 * bit 0x40 of fCA. Six copies: st09, st0e, st13, st14 and st1d's two foes (tools/families.py --extent). */
void Stg_actor_hop_airborne(StgRec *r) {
    s16 vel_y; /* s16 kept: s32 gives 6 differing lines, 156 -> 148 B */

    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0); /* r->vel_y read twice: one cached local gives 26 differing lines, 156 -> 164 B */
    vel_y = r->vel_y + r->accel_y;
    r->vel_y = vel_y;
    if (vel_y >= 0) {
        if (r->f1DC == 2) {
            r->f56 = ((u16)r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x10)) & 0xFFF;
        }
        r->fCA &= 0xBF;
    }
}

/* When fA7 == -1: fAC = 1, Actor_anim_select_yaw_pose (record, 1, 0), f44 = 0x50, f09 = 0, state = 0, f0F = 0, f385 = 0x78, the byte at +0x384 = 0, fCA &= 0xFC. */
void Stg_actor_hop_end(StgRec *r) {
    if (r->fA7 == -1) {
        r->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->vel_x = 0x50;
        r->f09 = 0;
        r->state = 0;
        r->f0F = 0;
        r->f385 = 0x78;
        r->f384 = 0;
        r->fCA &= 0xFC;
    }
}

/* Per-frame step of a stage record (same code as st0e Stg_actor_knockback_step and st1d Stg_actor_knockback_step). While f03 is 2 it pulses the three
 * colour bytes at +0x64 into f15E; switch on state moves it with Position_add_rotated_offset or plays animations when fA7 is -1, state 4 turns f56 toward
 * the player; then Actor_anim_tick_b, fC4 = Contact_move_actor and, on the floor (Record_height_probe == pos.y), animation 9 or 0xB and state 2. */
void Stg_actor_knockback_step(StgRec *rec) {
    StgTail348B *p348;
    StgHitC4 *p0C4;
    u8 *chan;
    s32 col;
    u8 r, g, b; /* narrow locals: widening them changes 4 to 13 lines (r 12, g 13, b 4) of the load/shift scheduling */
    s32 v;

    p348 = (StgTail348B *)((u8 *)rec + 0x348); /* PS1-layout */
    p0C4 = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    if (rec->f03 == 2) {
        chan = (u8 *)rec + 0x64; /* PS1-layout: three colour channel bytes */
        r = chan[0] & 0x1F; /* PS1-layout */
        g = chan[1] & 0x1F; /* PS1-layout */
        b = chan[2] & 0x1F; /* PS1-layout */
        rec->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        chan[2]++; /* PS1-layout */
        col = rec->f15E | ~0x7FFF;
        rec->f15E = col;
        if ((s8)chan[2] >= 0x10) { /* PS1-layout */
            rec->f15E = col & 0x7FFF;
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
            if (rec->f03 == 2 && (p0C4->hit_mask.b.flags & 0x10)) {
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
            p348->countdown = 0x78;
            p348->patrol_count = 0;
            p0C4->hit_mask.b.flags = 0;
            rec->f395 = 0x20;
        }
        if (rec->state == 4) {
            rec->f56 = rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);
            rec->f56 &= 0xFFF;
        }
        break;
    }
    Actor_anim_tick_b((u8 *)rec);
    p0C4->contact_result = Contact_move_actor((u8 *)rec); /* fC4 through the p0C4 pointer, as the original does */
    v = Record_height_probe((u8 *)rec);
    if ((p0C4->hit_mask.w & 0x300000) == 0x100000 && v == rec->pos.y) {
        /* the animation call is written in each arm: a shared one compiles to a different register use */
        if (rec->state == 0) {
            rec->anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        } else {
            rec->anim_id = 0xB;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        }
        rec->state = 2;
        p0C4->hit_mask.b.flags |= 0x20;
    }
}

/* Defeat mode (slot 7 of the mode table): spawns a kind-0x80 effect (flag 5, f3 = 0x40) at the
 * point f180[0] and calls Stage_pickup_drop_first there; then f08 = 2 (the pool release) and f00 bit 1 is
 * cleared. */
void Stg_actor_defeat_release(StgRec *rec) {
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

extern u32 St09_actor_reaction_handlers[];

/* Runs the handler St09_actor_reaction_handlers[state]. When f387 is 0 the bytes at +0x64..+0x66 do the same packing and countdown into f15E as Stg_actor_face_player_fadeout (without its f03 test); otherwise f387 counts down and f15E = 0x4210. */
void Stg_actor_reaction_step(StgRec *rec) {
    StgBytes64 *c = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 r, g, b;
    s8 timer; /* narrow s8: an s32 local changes 10 lines and shrinks the function from 256 to 252 bytes */

    PS1_FN(StgU8Fn, St09_actor_reaction_handlers[rec->state])((u8 *)rec);
    timer = *(s8 *)&rec->f387;
    if (timer == 0) {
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
        rec->f387 = timer - 1;
        rec->f15E = 0x4210;
    }
}

/* Chooses animation D/E from the hit flag, saves the heading and enters state 1.
 * Sets the reaction flag and starts all three tint channels at 0x10. */
/* FAKEMATCH(D7): the +0x348 reaction pointer is formed before Actor_anim_select_yaw_pose and used once after it (D7, refused 2026-11-02; R2 is for real members only, 2026-11-11) */
void Stg_actor_reaction_begin(u8 *obj) {
    StgRec *actor = (StgRec *)obj; /* the table passes the record as u8 * */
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
    reaction[0x3F] = 1; /* PS1-layout */
    tint[0] = 0x10; /* PS1-layout */
    tint[1] = 0x10; /* PS1-layout */
    tint[2] = 0x10; /* PS1-layout */
}

/* Stg_actor_reaction_turn_quarter(record), then stores the bytes 1 at +0x387 and 0x10 at +0x64, +0x65 and +0x66. */
void Stg_actor_reaction_turn_hold_tint(u8 *rec) {
    Stg_actor_reaction_turn_quarter((StgRec *)rec);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    rec[0x387] = 1;
    rec[0x64] = 0x10;
    rec[0x65] = 0x10;
    rec[0x66] = 0x10;
}

/* fAC = 2, Actor_anim_select_yaw_pose (record, 2, 0), state = 3, f44 = 0x1E0, f382 = 0x10, f387 = 0xF, the bytes at +0x64..+0x66 = 0x10. */
void Stg_actor_reaction_run_start(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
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

/* The same function as st0e's Stg_actor_reaction_run (identical asm: tools/families.py). */
/* FAKEMATCH(D7, ps1-split, edited body): the +0x348 base survives animation for one store (D7, 2026-11-02). PS1_SET_HALF_VIA stores at +0x38 on PS1 and to f380 on PC (R1, 2026-11-19). */
void Stg_actor_reaction_run(u8 *hdr) {
    StgRec *rec = (StgRec *)hdr;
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

/* Same as Stg_actor_patrol_turn_back: turns f56 by 0x80 toward f380; when they are equal: f44 = 0x50, f09 = 0, state = 0, f0F = 0, the byte at +0x384 = 0, fAC = 1, fCA &= 0xFE, Actor_anim_select_yaw_pose (record, 1, 0). f56 is masked 0xFFF. */
void Stg_actor_reaction_turn_back(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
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
void Stg_actor_ground_follow(StgRec *r) {
    s32 ground_y;

    Actor_anim_tick_b(r);
    r->fC4 = Contact_move_actor((u8 *)r);
    ground_y = Record_height_probe((u8 *)r);
    if (ground_y - ((StgMove *)r)->pos2.y >= 0x10) {
        r->f09 = 5;
        r->state = 0;
        r->anim_id = 6;
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        return;
    }
    r->pos.y = ground_y;
    r->f20 = (u32)ground_y << 16;
}

extern u32 St09_chase_actor_states[];

/* The per-frame step of the record whose state table starts Stg_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St09_chase_actor_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St09_chase_actor_states[obj->f08])(obj);
}

extern u8 St09_chase_actor_collision_bounds[];

/* State 0 initializes the actor's scale, motion, model and chase state.
 * Install St09_chase_actor_collision_bounds and set both life and gauge to 16 times the type's life byte.
 * Clear the chase result, ground flags, hit and heading lanes before reading the type flags,
 * since the descriptor can overlap those stores. Start the animation and enter state 1. */
void Stg_actor_init(StgRec *actor) {
    StgActorInitView *view = (StgActorInitView *)actor;
    StgHitLanes cleared = {0, 0, 0};
    u32 type_flags;
    u8 *descriptor;
    u32 life;
    StgScale *scale = (StgScale *)((u8 *)actor + 0x158); /* PS1-layout: four scale and colour lanes */

    scale->x = 0x200;
    scale->y = 0x200;
    scale->z = 0x200;
    scale->colour = 0x4210;
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_z = 0;
    actor->vel_y = 0;
    actor->vel_x = 0;
    actor->f50 = 0;
    actor->accel_y = 0;
    actor->accel_x = 0;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    Chase_init((u8 *)actor + 0x348 /* PS1-layout */, 4, -0x60);
    actor->f78 = PS1_A(St09_chase_actor_collision_bounds);
    /* NEEDED: actor->f02 is read again for the second lookup below; one local of its type gives 18 differing lines, size 300 -> 292 B (formlint) */
    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
    life = descriptor[8]; /* PS1-layout: the type record's life byte */
    actor->f74 = 0;
    actor->fB0 = life << 4;
    actor->f6E = life << 4;
    actor->fB2 = 0;
    view->chase_result = 0;
    view->ground_flags = 0;
    view->hit = cleared;
    view->heading = cleared;
    descriptor = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02]);
    type_flags = descriptor[0xB] | 0x01000000; /* PS1-layout: the type record's flag byte */
    actor->f37C = 0x100;
    actor->f37E = 0x40;
    STG_SET_HALF_PAIR_WORD(actor->f378, actor->f37A, type_flags);
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}

extern u32 St09_chase_actor_modes[];
void Stg_take_hit_stun_threshold(StgRec *r);
void Stg_ground_check_flags(StgRec *r);
void Stg_actor_queue_near_record(StgRec *r);

/* Mode slot 1 of the actor (st09 St09_chase_actor_states; slot 0 Stg_actor_init): the per-frame update. Saves pos/fix/rot to pos2/fix2/rot2, sets
 * f15E to 0x4210 and keeps fAC and f74, runs Stg_take_hit_stun_threshold and, unless f08 is 2, stores the Chase_step_toward_player chase result
 * at +0x358 and runs the f09 state St09_chase_actor_modes[f09], then steps the animation, checks the ground (Stg_ground_check_flags) and queues
 * the shadow (Shadow_queue_actor, 0x78) when f00 bit 1 is set. */
void Stg_actor_update(StgRec *obj) {
    StgMove *mv = (StgMove *)obj;
    StgChase348 *tail = (StgChase348 *)((u8 *)obj + 0x348); /* PS1-layout; D7 ruling: a typed sub-record, two field uses (chase, hit) */

    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    obj->f15E = 0x4210;
    obj->prev_anim_id = obj->anim_id;
    obj->f75 = obj->f74;
    Stg_take_hit_stun_threshold(obj);
    if (obj->f08 != 2) {
        tail->hit = Chase_step_toward_player(tail->chase, (u8 *)obj);
        PS1_FN(StgFn, St09_chase_actor_modes[obj->f09])(obj);
        if ((u8)obj->anim_id != obj->prev_anim_id) {
            Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
        } else {
            Actor_anim_tick_b(obj);
        }
        Stg_ground_check_flags(obj);
        Stg_actor_queue_near_record(obj);
        if (obj->f00 & 2) {
            Shadow_queue_actor((u8 *)obj, 0x78, 0x200, 0);
        }
    }
}

void Stg_actor_hit_hop_start(void *arg);

/* The record seen up to its halfword counter at 0x386 (PS1-layout: the kind reads f386/f387 as one halfword). A struct member access keeps the store order
 * of the original; a plain u16 cast at +0x386 hoists the store. */
typedef struct {
    u8 pad0[0x386];
    u16 flinch_damage;       /* 0x386 */
} StgRec386;
PS1_LAYOUT(StgRec386, 0x388);

/* Hit test on the hit word at +0x368: ignored in f09 6 and 8 (sound 0xA3). Stunned (f09 7) it takes the damage from
 * f6E and is defeated at 0 (an effect, Stage_pickup_drop_first, f08 2) or recovers past a threshold (f09 8); otherwise the hits add
 * up in fB2 and past 16 * byte 9 of its hit entry (or on mask 0x20000000) it is stunned (f09 6). Also in st14, st1a. */
void Stg_take_hit_stun_threshold(StgRec *r) {
    s32 dmg;
    u32 st;
    s32 hit;
    s32 lim;
    s16 t; /* s16 kept: widening to s32 gives 15 differing lines, 560 -> 544 B (formlint) */
    StgFx *fx;

    if (r->fB2 != 0) {
        r->fB2 = r->fB2 - 1;
    }
    dmg = *(u32 *)((u8 *)r + 0x368) & 16777215; /* PS1-layout: the word over f368 and f36A */
    if (dmg == 0) {
        return;
    }
    st = r->f09;
    hit = st == 6; /* the flag form, not st == 6 || st == 8: that one compiles to two branches */
    if (st == 8) {
        hit = 1;
    }
    if (hit) {
        Sound_queue_command_at(0xA3, &r->pos);
        return;
    }
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9];
    if (st == 7) {
        r->f6E = (u16)r->f6E - dmg;
        Sound_queue_command_at(0xA0, &r->pos);
        r->f15E = 0x7FFF;
        if (r->f6E <= 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0;
                fx->pos = r->pos;
            }
            Stage_pickup_drop_first(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        t = ((StgRec386 *)r)->flinch_damage + dmg; /* PS1-layout */
        ((StgRec386 *)r)->flinch_damage = t; /* PS1-layout */
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->anim_id = 5;
            Stg_actor_hit_hop_start(r);
            r->f09 = 8;
            r->state = 0;
            return;
        }
    } else {
        t = (u16)r->fB2 + dmg;
        r->fB2 = t;
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->anim_id = 3;
            r->fB2 = 0;
            ((StgRec386 *)r)->flinch_damage = 0; /* PS1-layout */
            *(u32 *)((u8 *)r + 0x378) = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] | 0x01000000; /* PS1-layout: the word over f378 and f37A */
            Stg_actor_hit_hop_start(r);
            r->f09 = 6;
            r->state = 0;
            return;
        }
        Sound_queue_command_at(0xA3, &r->pos);
    }
}

void Stg_actor_airborne_move(StgRec *arg0);
/* Sound 0x197 at pos; temp = Bearing_turn_quadrant (pos, +0x370, f56, 0); f56 = temp, or (temp + 0x800) & 0xFFF when temp has bits in its upper halfword; f44 = 0x80, f46 = -0x280, f4E = 0x40, Stg_actor_airborne_move. */
void Stg_actor_hit_hop_start(void *arg) {
    StgRec *rec = (StgRec *)arg;
    StgPos *posp;
    s32 angle;

    posp = &rec->pos;
    Sound_queue_command_at(0x197, posp);
    angle = Bearing_turn_quadrant(posp, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
    if (angle & 0xFFFF0000) {
        rec->f56 = (angle + 0x800) & 0xFFF;
    } else {
        rec->f56 = angle;
    }
    rec->vel_x = 0x80;
    rec->vel_y = -0x280;
    rec->accel_y = 0x40;
    Stg_actor_airborne_move(rec);
}

/* Queues the actor in the near-object table, once a frame from Stg_actor_update when f08 != 2: clears the word
 * at +0x368, copies pos to the StgPos at +0x360 and raises its y by 0x50 (negative Y is up), then appends it with
 * Nearobj_append_single(+0x360, 0x50, 0, 0x8000, f01, +0x368, the word f378 | 0x04080000, 0x800000, 0), which writes
 * nothing when the table already holds 64 entries. The same function as the st14 and st1a copies (identical asm). */
void Stg_actor_queue_near_record(StgRec *actor) {
    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0); /* the word at +0x368: f368, f36A and f36B */
    *(StgPos *)((u8 *)actor + 0x360) /* PS1-layout */ = ((StgMove *)actor)->pos;
    actor->f362 = actor->f362 - 0x50;
    Nearobj_append_single((u8 *)actor + 0x360 /* PS1-layout */, 0x50, 0, 0x8000, actor->f01, (u8 *)actor + 0x368 /* PS1-layout */, *(u32 *)&actor->f378 | 0x04080000, 0x800000, 0);
}

/* Ground check: builds a flag word at +0x35C (bit 0 when Contact_move_actor returns a bit in 0xF00). If f74 is 0, compares the
 * ground height from Record_height_probe with the halfword at +0x2E: equal snaps pos.y and fix.y to it; unequal with pad75[0] == 0
 * restores pos/fix from pos2/fix2 and sets bit 2. In the f74 == 0 case it also sets bit 1 of the flag word. */
/* FAKEMATCH(ps1-split, D7, edited body): the flag word over f35C/f35E and over the tail's f14/f16 and the high half of f2C through PS1_SET_HALF_PAIR / PS1_OR_HALF_PAIR_WORD / PS1_GET_WORD_HI_S16 (R1, user 2026-11-19); the tail pointer taken before Contact_move_actor and used after it (D7, refused 2026-11-02). Functest st09_Stg_ground_check_flags. */
void Stg_ground_check_flags(StgRec *r) {
    StgSubTail *tail;
    s32 v;

    STG_SET_HALF_PAIR(r->f35C, r->f35E, 0, 0);
    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the record tail from +0x348 */
    if (Contact_move_actor((u8 *)r) & 0xF00) {
        PS1_OR_HALF_PAIR_WORD(r->f35C, r->f35E, 1);
    }
    if ((s8)r->f74 == 0) {
        v = Record_height_probe((u8 *)r);
        if (v != PS1_GET_WORD_HI_S16(r->f2C)) {
            if ((s8)r->f75 == 0) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2; /* PS1-layout */
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2; /* PS1-layout */
                PS1_OR_HALF_PAIR_WORD(r->f35C, r->f35E, 4);
            }
        } else {
            ((StgMove *)r)->pos.y = v; /* PS1-layout */
            ((StgMove *)r)->fix.y = (s32)((u32)v << 0x10); /* PS1-layout */
        }
        PS1_OR_HALF_PAIR_WORD(tail->f14, tail->f16, 2);
    }
}

/* When the word at +0x358 is nonzero: fAC = 1, f44 = 0x20, f46 = 0, f4E = 0, f09 = 3, state = 0. */
void Stg_actor_try_start_chase(StgRec *r) {
    if (*(u32 *)((u8 *)r + 0x358) /* PS1-layout */ != 0) {
        r->anim_id = 1;
        r->vel_x = 0x20;
        r->vel_y = 0;
        r->accel_y = 0;
        r->f09 = 3;
        r->state = 0;
    }
}

void Stg_actor_start_walk(StgRec *arg0);
/* f37C counts down; at 0 Stg_actor_start_walk, otherwise Stg_actor_try_start_chase. */
void Stg_actor_idle_wait(StgRec *r) {
    u16 timer;

    timer = r->f37C - 1;
    r->f37C = timer;
    if (!(timer & 0xFFFF)) {
        Stg_actor_start_walk(r);
        return;
    }
    Stg_actor_try_start_chase(r);
}

void Stg_actor_start_turn_around(StgRec *);
void Stg_actor_enter_idle(StgRec *arg0);
/* When the word at +0x35C has mask 5: Stg_actor_start_turn_around, return. Otherwise f37E counts down; at 0 Stg_actor_enter_idle, return; else Actor_move_by_heading (record, f44, f46, f48) and Stg_actor_try_start_chase. */
void Stg_actor_walk_step(StgRec *r) {
    u16 timer;

    if (((StgTail348 *)((u8 *)r + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        Stg_actor_start_turn_around(r);
        return;
    }
    timer = (u16) r->f37E - 1;
    r->f37E = timer;
    if (timer == 0) {
        Stg_actor_enter_idle(r);
        return;
    }
    Actor_move_by_heading((u8 *)r, (s32) r->vel_x, (s32) r->vel_y, (s32) r->vel_z);
    Stg_actor_try_start_chase(r);
}

/* goal = the halfword at +0x384. When f56 == goal: Stg_actor_start_walk, return. Otherwise f56 moves by 0x10 toward goal (up when goal >= f56), masked 0xFFF, then Stg_actor_try_start_chase. */
void Stg_actor_turn_to_heading(StgRec *r) {
    /* kept s16: widening changes the code (the function shrinks by 4 bytes) */
    s16 cur;
    s32 goal;

    cur = r->f56;
    goal = *(s16 *)((u8 *)r + 0x384); /* PS1-layout */
    if (cur == goal) {
        Stg_actor_start_walk(r);
        return;
    }
    if (goal >= cur) {
        r->f56 = cur + 0x10;
    } else {
        r->f56 = cur - 0x10;
    }
    r->f56 = (u16)r->f56 & 0xFFF;
    Stg_actor_try_start_chase(r);
}


/* When the word at +0x35C has mask 5: Stg_actor_start_turn_around, return. Otherwise f56 += Bearing_step_yaw (pos, the player's pos, f56, 0x40), masked 0xFFF; Actor_move_by_heading (record, f44, f46, f48); when Bearing_in_opposed_windows_vec (+0x1C, f56, 0x400, the player's fix, D_800B5206[0], 0x800) is nonzero and f80 (as unsigned) <= 0xF4240: f380 = 0x10, fAC = 2, f09 = 4, state = 0. */
void Stg_actor_chase_until_dash_range(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((StgTail348 *)((u8 *)r + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        Stg_actor_start_turn_around(r);
        return;
    }
    r->f56 = ((u16)r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x40)) & 0xFFF;
    Actor_move_by_heading((u8 *)r, (s32)r->vel_x, (s32)r->vel_y, (s32)r->vel_z);
    if ((Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)r)->fix, r->f56, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0) && ((u32)r->f80 <= 0xF4240U)) {
        r->f380 = 0x10;
        r->anim_id = 2;
        r->f09 = 4;
        r->state = 0;
    }
}

extern u32 St09_dash_states[];

/* Runs the state handler of a stage record: calls the function that the table St09_dash_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_b(StgRec *obj) {
    PS1_FN(StgFn, St09_dash_states[obj->state])(obj);
}


/* f56 += Bearing_step_yaw (pos, Player_work_pos, f56, 0x40), masked 0xFFF; when the byte at +0xA4 is 0 or 4, sound 0x196 at pos. f380 counts down; at 0: f380 = 0x3C, f44 = 0x200, f46 = 0, f4E = 0, the byte at +0xA += 1, the word at +0x378 = byte +0xA of the record D_80098844[f02] translates to | 0x01000000. */
void Stg_actor_dash_windup(StgRec *r) {
    s32 hit;
    u16 timer; /* u16 kept: u32 or s32 each give 1 differing line */
    u32 byteA4;
    u32 countA;
    u32 tblA;

    r->f56 = ((u16)r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x40)) & 0xFFF;
    byteA4 = r->fA4;
    hit = byteA4 == 0;
    if (byteA4 == 4) {
        hit = 1;
    }
    if (hit != 0) {
        Sound_queue_command_at(0x196, (StgPos *)&r->pos);
    }
    timer = r->f380 - 1;
    r->f380 = timer;
    if (!(timer & 0xFFFF)) {
        r->f380 = 0x3C;
        r->vel_x = 0x200;
        r->vel_y = 0;
        r->accel_y = 0;
        countA = r->state;
        tblA = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xA];
        r->state = countA + 1;
        STG_SET_HALF_PAIR_WORD(r->f378, r->f37A, tblA | 0x01000000);
    }
}

#include "distbyte.h"

/* Sets a local flag when mask 0x01 of the word at +0x35C is set (plus Camera_set_shake_from_distance(0x1E, 0x3E8,
 * 0x1388, record + 0x14) when mask 0x80 of f06 is set), when mask 0x04 of that word is set, or
 * when the halfword at +0x380, decremented every call, reaches 0. Calls Sound_queue_command_at(0x196, pos)
 * when the byte at +0xA4 is 0 or 4. With the flag: fAC = 0, +0x380 = 0x30, the word at +0x378 =
 * byte 0xB of entry f02 of the table at D_80098844 | 0x01000000, the byte at +0xA += 1. Without
 * it, Actor_move_by_heading(record, f44, f46, f48). */
void Stg_actor_dash_until_blocked(StgRec *r) {
    s32 hit;
    s32 go;
    u16 timer; /* u16 kept: u32 or s32 each give 1 differing line */
    u32 byteA4;
    u32 countA;
    u32 tblB;
    u8 *tail;

    go = 0;
    tail = (u8 *)r + 0x348; /* PS1-layout */
    if (((StgTail348 *)((u8 *)r + 0x348))->hit_flags & 1) { /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */
        go = 1;
        if (r->f06 & 0x80) {
            Camera_set_shake_from_distance(0x1E, 0x3E8, 0x1388, (s16 *)&r->pos);
        }
    }
    byteA4 = r->fA4;
    hit = byteA4 == 0;
    if (byteA4 == 4) {
        hit = 1;
    }
    if (hit != 0) {
        Sound_queue_command_at(0x196, (StgPos *)&r->pos);
    }
    if (((StgTail348 *)tail)->hit_flags & 4) {
        go = 1;
    }
    timer = *(s16 *)(tail + 0x38) - 1; /* PS1-layout */
    *(s16 *)(tail + 0x38) = timer; /* PS1-layout */
    if (!(timer & 0xFFFF)) {
        go = 1;
    }
    if (go != 0) {
        r->anim_id = 0;
        tblB = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB];
        *(s16 *)(tail + 0x38) = 0x30; /* PS1-layout */
        *(u32 *)(tail + 0x30) = tblB | 0x01000000; /* PS1-layout */
        countA = r->state;
        r->state = countA + 1;
        return;
    }
    Actor_move_by_heading((u8 *)r, (s32)r->vel_x, (s32)r->vel_y, (s32)r->vel_z);
}

void Stg_actor_start_back_off(StgRec *arg0);
/* f380 counts down; at 0 Stg_actor_start_back_off. */
void Stg_actor_dash_recover_wait(StgRec *r) {
    u16 temp;

    temp = r->f380 - 1;
    r->f380 = temp;
    if (!(temp & 0xFFFF)) {
        Stg_actor_start_back_off(r);
    }
}

/* When the word at +0x35C has mask 5, f44 = 0. f382 counts down; at 0 Stg_actor_start_walk, return. Otherwise f56 += Bearing_step_yaw (pos, the player's pos, f56, 0x80), masked 0xFFF, and Actor_move_by_heading (record, f44, f46, f48). */
void Stg_actor_back_off_facing_player(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u16 timer; /* u16 kept: u32 or s32 each give 8 differing lines, 160 -> 156 B */

    if (((StgTail348 *)((u8 *)r + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        r->vel_x = 0;
    }
    timer = r->f382 - 1;
    r->f382 = timer;
    if (timer == 0) {
        Stg_actor_start_walk(r);
        return;
    }
    r->f56 = ((u16)r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x80)) & 0xFFF;
    Actor_move_by_heading((u8 *)r, (s32)r->vel_x, (s32)r->vel_y, (s32)r->vel_z);
}

void Stg_actor_hit_hop_launch(StgRec *);
void Stg_actor_hit_hop_land(StgRec *arg0);

/* state == 0: Stg_actor_hit_hop_launch; otherwise Stg_actor_hit_hop_land. */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state(StgRec *rec) {
    if (rec->state == 0) {
        Stg_actor_hit_hop_launch(rec);
    } else {
        Stg_actor_hit_hop_land(rec);
    }
}

void Stg_actor_hop_wall_stop(StgRec *arg0);

/* After Stg_actor_hop_wall_stop, when the byte f74 is 0: the motion halfwords f44 = 0x40 and f46 = -0xE0 (f09 == 6) or -0xA0, f4E = 0x20, state += 1. Then Stg_actor_airborne_move.
 * Functest: src/pc/functest/st09_Stg_actor_hit_hop_launch.c. Without the block below it is 7 differing lines, 124 vs 128 B. */

/* FAKEMATCH(reload-block): two-store do/while boundary retained from the FUNCTIONAL body (reload boundary refused 2026-11-03; FAKEMATCH allowed 2026-11-16). */
void Stg_actor_hit_hop_launch(StgRec *r) {
    s32 y;

    Stg_actor_hop_wall_stop(r);
    if ((s8) r->f74 == 0) {
        if (r->f09 == 6) {
            r->vel_x = 0x40;
            y = -0xE0;
        } else {
            r->vel_x = 0x40;
            y = -0xA0;
        }
        do {
            r->vel_y = y;
            r->accel_y = 0x20;
        } while (0);
        r->state += 1;
    }
    Stg_actor_airborne_move(r);
}

/* Stg_actor_hop_wall_stop; when the byte f74 is 0: f09 == 6 gives fAC = 4, f09 = 7, state = 0, otherwise Stg_actor_start_turn_around; when f74 is nonzero, Stg_actor_airborne_move. */
void Stg_actor_hit_hop_land(StgRec *r) {
    Stg_actor_hop_wall_stop(r);
    if ((s8) r->f74 == 0) {
        if (r->f09 == 6) {
            r->anim_id = 4;
            r->f09 = 7;
            r->state = 0;
            return;
        }
        Stg_actor_start_turn_around(r);
        return;
    }
    Stg_actor_airborne_move(r);
}

/* When the word at +0x35C has mask 1: f44 = 0, f48 = 0. */
void Stg_actor_hop_wall_stop(StgRec *r) {
    if (((StgTail348 *)((u8 *)r + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 1) {
        r->vel_x = 0;
        r->vel_z = 0;
    }
}

/* f74 = 1; Actor_move_by_heading (record, f44, f46, f48); f46 += f4E. */
void Stg_actor_airborne_move(StgRec *r) {
    r->f74 = 1;
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
    r->vel_y = (u16) r->vel_y + (u16) r->accel_y;
}

/* Slot 7 of the chase actor table St09_chase_actor_modes returns without updating the record. */
void Stg_idle_chase_actor_7(StgRec *r) {}

/* f37C = 0x100, fAC = 0, f09 = 0, state = 0. */
void Stg_actor_enter_idle(StgRec *r) {
    r->f37C = 0x100;
    r->anim_id = 0;
    r->f09 = 0;
    r->state = 0;
}

/* fAC = 1, f44 = 0x18, f46 = 0, f4E = 0, f37E = 0x40, f09 = 1, state = 0. */
void Stg_actor_start_walk(StgRec *r) {
    r->anim_id = 1;
    r->vel_x = 0x18;
    r->vel_y = 0;
    r->accel_y = 0;
    r->f37E = 0x40;
    r->f09 = 1;
    r->state = 0;
}

/* fAC = 1 (when it is not 1 already), f09 = 2, state = 0; the halfword at +0x384 = (f56 + 0x800) & 0xFFF. */
void Stg_actor_start_turn_around(StgRec *r) {
    if ((u8) r->anim_id != 1) {
        r->anim_id = 1;
    }
    r->f09 = 2;
    r->state = 0;
    *(s16 *)((u8 *)r + 0x384) = ((u16) r->f56 + 0x800) & 0xFFF; /* PS1-layout */
}

/* fAC = 2, f44 = -0x80, f382 = 0xC, f46 = 0, f4E = 0, f09 = 5, state = 0. */
void Stg_actor_start_back_off(StgRec *r) {
    r->anim_id = 2;
    r->vel_x = -0x80;
    r->f382 = 0xC;
    r->vel_y = 0;
    r->accel_y = 0;
    r->f09 = 5;
    r->state = 0;
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_3C0_free_E460(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St09_ground_object_modes[];

typedef struct { u32 w0, w4; } Stg09Obj; /* the 8 bytes Nearobj_append_single reads and ORs at the object address it is handed */
PS1_LAYOUT(Stg09Obj, 8);

/* The effect group of the record from +0x348 as Stg_ground_obj_run sees it (PS1-layout, offsets from 0x348): the flags, a flag word (halfword) at +0x10 and a halfword
 * at +0x14 that the effects OR into their colour word, the 8-byte positions at +0x18 and the objects at +0x20 and +0x30 the effect Nearobj_append_single is started on. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0xE];
    u16 attr0;        /* 0x10 */
    u8 pad12[0x2];
    s16 attr1;        /* 0x14 */
    u8 pad16[0x2];
    StgPos at;     /* 0x18 */
    Stg09Obj fx0;   /* 0x20 */
    u8 pad28[0x8];
    Stg09Obj fx1;   /* 0x30 */
} Stg09Eff;
PS1_LAYOUT(Stg09Eff, 0x38);

/* Per-frame run of a ground object (the single entry of St09_pool_20_kind_43_subhandlers; identical asm to st13 Stg_ground_obj_run and st1a Stg_ground_obj_run):
 * saves pos/fix/rot to pos2/fix2/rot2, runs St09_ground_object_modes[f08] (entry 0 Stg_ground_obj_init), updates the animation, follows the ground
 * height while f74 is 0 (more than 0x100 off clears f03; below it, rises 0x28 a frame) and queues a shadow (Shadow_queue_actor); with mask
 * 1 / 2 of the effect group at +0x348 it starts the 0x6E effect at f180[0] and the 0x50 effect 100 units ahead, then clears both requests. */
void Stg_ground_obj_run(ObjHdr *obj) {
    StgRec *rec = (StgRec *)obj;
    Stg09Eff *fx;
    s32 ground_y;
    s32 dy;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f75 = rec->f74;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St09_ground_object_modes[rec->f08])(rec);
    fx = (Stg09Eff *)((u8 *)rec + 0x348); /* PS1-layout */
    ((StgMove *)rec)->fix.x = (u32)(s32)rec->pos.x << 16;
    ((StgMove *)rec)->fix.y = (u32)(s32)rec->pos.y << 16;
    ((StgMove *)rec)->fix.z = (u32)(s32)rec->pos.z << 16;
    if (Chase_step_toward_player((u8 *)rec + 0x388 /* PS1-layout */, (u8 *)rec) != 0) {
        rec->sub.flags |= 0x20; /* one store per arm: the jump pass merges them, a shared temporary takes another register */
    } else {
        rec->sub.flags &= 0xFFDF;
    }
    if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, *(u8 *)&rec->anim_id, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    Contact_move_actor((u8 *)rec);
    ground_y = Record_height_probe((u8 *)rec);
    if ((s8)rec->f74 == 0) {
        dy = rec->pos.y - (s16)ground_y;
        if (dy >= 0) {
            if (dy < 0x101) {
                /* near enough: the empty arm and the goto keep the original's two tests apart (the plain form compiles differently) */
            } else {
                goto drop_target;
            }
        } else if ((s16)ground_y - rec->pos.y >= 0x101) {
drop_target:
            rec->f03 = 0;
        }
        if ((rec->pos.y >= (s16)ground_y) || (rec->pos.y = rec->pos.y + 0x28, ((s16)ground_y < rec->pos.y) != 0)) {
            rec->pos.y = ground_y;
        }
    }
    Shadow_queue_actor((u8 *)rec, 0x80, 0x200, 0);
    if (fx->flags & 1) {
        fx->at = *(StgPos *)&rec->f180[0];
        Nearobj_append_single((u8 *)fx + 0x18 /* PS1-layout */, 0x6E, 0, 0x8000, rec->f01, (u8 *)fx + 0x20 /* PS1-layout */, fx->attr0 | 0x04880000, 0x800000, 0);
        if (fx->flags & 2) {
            fx->at.x = fx->at.x + ((rsin(rec->f56 + 0x800) * 0x64) >> 12);
            fx->at.z = (u16)fx->at.z + ((rcos(rec->f56 + 0x800) * 0x64) >> 12);
            Nearobj_append_single((u8 *)fx + 0x18 /* PS1-layout */, 0x50, 0, 0x8000, rec->f01, (u8 *)fx + 0x30 /* PS1-layout */, fx->attr1 | 0x04880000, 0x800000, 0);
        }
    }
    fx->fx0.w0 = 0;
    fx->fx1.w0 = 0;
}

extern u8 St09_ground_obj_collision_bounds[];
/* Spawn set-up of a ground object: clears f54, f58, f64, f66 and f74/f75, sets bit 1 of f00 and the heading f56 from f0C, runs
 * Table_lookup_entry_stage, and sets the halfwords f158, +0x15A, f15C to 0x200 and f15E to 0x4210. From the per-kind record D_80098844[f02] it takes
 * the byte 8 << 4 (into f6E, fB0, fB2) and the bytes 11 and 12 (into f354.z and f35C). Sets pos.y to the ground height (Record_height_probe),
 * starts animation 5 (Actor_anim_select_yaw_pose), sets the sub-record f4 = 180 and its flag bit 0, clears f350, f354.w and the words at +0x368, +0x36C,
 * +0x378 and +0x37C and saves pos at +0x398. */
void Stg_ground_obj_init(StgRec *rec) {
    s32 hit_points;
    s32 ground_y;
    u8 *kind_rec;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0;
    rec->f66 = 0;
    rec->f74 = 0;
    rec->f75 = 0;
    rec->f00 |= 2;
    rec->f56 = ((u32)(s32)rec->f0C << 9) & 0xE00;
    Table_lookup_entry_stage((u8 *)rec, 0);
    *(u16 *)&rec->scale_xy = 0x200;
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    Chase_init((u8 *)rec + 0x388 /* PS1-layout */, 3, -0xC8);
    kind_rec = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02]);
    hit_points = kind_rec[8] << 4; /* PS1-layout: a byte of an entry of the D_80098844 table: no record type */
    rec->f78 = (s32)PS1_A(St09_ground_obj_collision_bounds);
    rec->f6E = hit_points;
    rec->fB0 = hit_points;
    rec->fB2 = hit_points;
    ground_y = Record_height_probe((u8 *)rec);
    rec->pos.y = ground_y;
    rec->f20 = (u32)ground_y << 0x10;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f15E = 0x4210;
    Actor_anim_select_yaw_pose((u8 *)rec, 5, 0);
    rec->sub.f4 = 0xB4;
    rec->sub.f6 = 0;
    rec->sub.flags |= 1;
    rec->f354.z = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB];
    rec->f35C = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC];
    rec->f354.w = 0;
    rec->f35E = 0;
    STG_SET_HALF_PAIR(rec->f368, rec->f36A, 0, 0);
    *(u32 *)((u8 *)rec + 0x36C) = 0; /* PS1-layout */
    STG_SET_HALF_PAIR(rec->f378, rec->f37A, 0, 0);
    STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0, 0);
    rec->f350 = 0;
    *(StgPos *)((u8 *)rec + 0x398) = rec->pos; /* PS1-layout */
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
s32 Stg_enemy_hit_step(StgRec *);
/* State step of a record: if f03 is nonzero and Math_distance_3s16_rec(&pos, +0x398) returns 0xB or more, sets f08 = 6 and f09 = 0. Otherwise calls
 * Stg_enemy_hit_step: a negative result sets f08 = 5 and f09 = 0, a positive one f08 = 2, f09 = 0 and fAC = 0, and both return. With a result of
 * 0 and bit 5 of the sub-record's flags set, it adds the step from Bearing_step_yaw(pos, player's pos, f56, 0x34) to the heading f56 and, when
 * fA7 is negative, sets fAC = 0 and advances f08. */

/* FAKEMATCH(D7): early address retained across calls, refused 2026-10-26. */
void Stg_ground_obj_mode1_watch(StgRec *rec) {
    StgSub *sub = &rec->sub; /* D7 R2 (2026-11-11): a real member of its own type, set here and used once (flags) after the calls; the asm forms this address before Math_distance_3s16_rec (addiu s1, s0, 0x348) */
    s8 res; /* matching: res stays a signed byte, the conversion of the call result (an uncast s32 result changes six listing lines and shrinks the function by 8 bytes) */
    s32 next;

    if (rec->f03 != 0 && Math_distance_3s16_rec((u8 *)&rec->pos, (u8 *)rec + 0x398 /* PS1-layout */) >= 0xB) {
        next = 6;
        goto set_state;
    }
    res = Stg_enemy_hit_step(rec);
    if (res != 0) {
        if (res < 0) {
            next = 5;
set_state:
            rec->f08 = next;
            rec->f09 = 0;
        } else {
            rec->f08 = 2;
            rec->f09 = 0;
            rec->anim_id = 0;
        }
        return;
    }
    if (sub->flags & 0x20) {
        PL_WORK *pl = (PL_WORK *)Player_work;

        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x34)) & 0xFFF;
        if (rec->fA7 < 0) {
            rec->anim_id = 0;
            rec->f08 += 1;
        }
    }
}

extern u32 St09_ground_object_mode2_phases[];

/* Mode 2 of the ground object (f08 2: the shot sequence; its f09 steps aim at the player and spawn a shot): goes to mode 5 when
 * Stg_enemy_hit_step's byte is negative, else runs the f09 step, then counts down sub.f4 (the mode's timer) and f350 (the shot cooldown). */
void Stg_ground_obj_mode2_run(StgRec *rec) {
    /* s16 kept: widening `timer` to s32 gives 10 differing lines (148 -> 144 B) (formlint) */
    s16 timer;
    /* s16 kept: widening `cooldown` to s32 gives 10 differing lines (148 -> 144 B) (formlint) */
    s16 cooldown;

    /* (s8) kept: without it 5 differing lines (148 -> 144 B) (formlint) */
    if ((s8) Stg_enemy_hit_step(rec) < 0) {
        rec->f08 = 5;
        rec->f09 = 0;
        return;
    }
    PS1_FN(StgFn, St09_ground_object_mode2_phases[rec->f09])(rec);
    timer = rec->sub.f4;
    if (timer != 0) {
        rec->sub.f4 = timer - 1;
    }
    cooldown = rec->f350;
    if (cooldown != 0) {
        rec->f350 = cooldown - 1;
    }
}

/* When fA7 is negative: fAC = 1, f350 = 0, sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E, f09 += 1. */
void Stg_ground_obj_mode2_start(StgRec *r) {
    if (r->fA7 < 0) {
        s32 n = r->f09; /* read first and stored last, to match the load/store order */
        r->anim_id = 1;
        r->f350 = 0;
        n++;
        r->sub.f4 = (STG_GET_BYTE_PAIR_HALF(r->sub.f2, r->sub.cnt) & 0x1F) + 0x1E;
        r->f09 = n;
    }
}

/* When fA7 is negative: calls Bearing_step_yaw (pos, Player_work_pos, f56, 0x400), which does not change f56 here; a result of 0x69 or more in magnitude (as s16) sets fAC = 0x10. Then f09 += 1. */
void Stg_ground_obj_mode2_pick_turn_anim(StgRec *r) {
    s32 turn;

    if (r->fA7 < 0) {
        turn = (s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x400); /* (s16) kept: without it 3 differing lines, 144 -> 136 B */
        if (turn >= 0) {
            if (turn >= 0x69) {
                goto block_5;
            }
        } else if (-turn >= 0x69) {
block_5:
            r->anim_id = 0x10;
        }
        r->f09 = r->f09 + 1;
    }
}

/* Turns toward Player_work_pos with Bearing_step_yaw (pos, Player_work_pos, f56, 0x34) and adds the result to f56 (& 0xFFF). When the byte at +0xA4 is 5 or 0x14: Sound_queue_command_at (0x1B6, pos). When the result is under 0x34 in magnitude: fAC = 3, f09 += 1. */
void Stg_ground_obj_mode2_aim_at_player(StgRec *r) {
    s32 turn;
    s32 turn16;
    u32 byteA4;

    turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x34);
    r->f56 = ((u16) r->f56 + turn) & 0xFFF;
    byteA4 = r->fA4;
    if ((byteA4 == 5) || (byteA4 == 0x14)) {
        Sound_queue_command_at(0x1B6, &r->pos);
    }
    turn16 = (s16) turn; /* (s16) kept: without it 9 differing lines, 208 -> 196 B */
    if (turn16 >= 0) {
        if (turn16 < 0x34) {
            goto block_7;
        }
    } else if (-turn16 < 0x34) {
block_7:
        r->anim_id = 3;
        r->f09 = r->f09 + 1;
    }
}

/* When fA7 is negative and f350 is 0: Pool_take_class60_actor returns a record; when it is not NULL its bytes 0, 2 and 3 = 1, 9 and 3, its pos = the vector at +0x188 of this record, its fix = pos << 16, Position_add_rotated_offset (its pos, its fix, f56 & 0xFFF, 0x800, 0x140, 0) and its halfword at +0x64 = f56. Either way then f350 = 0xF, fAC = 4, f09 += 1. */
void Stg_ground_obj_mode2_fire_shot(StgRec *r) {
    StgRec *fx;
    StgMove *m;

    if ((r->fA7 < 0) && (r->f350 == 0)) {
        fx = (StgRec *)Pool_take_class60_actor();
        if (fx != NULL) {
            m = (StgMove *)fx;
            fx->f00 = 1;
            fx->f02 = 9;
            fx->f03 = 3;
            m->pos = *(StgPos *)&r->f180[1];
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
            Position_add_rotated_offset((s16 *)&m->pos, (s32 *)&m->fix, r->f56 & 0xFFF, 0x800, 0x140, 0); /* r->f56 read twice: one cached local gives 41 differing lines */
            fx->f64 = r->f56;
        }
        r->f350 = 0xF;
        r->anim_id = 4;
        r->f09 = r->f09 + 1;
    }
}

/* Mode 2 step 4 (after the step that spawns the shot): on the animation's end (fA7 negative) fAC = 2 and the next step. */
void Stg_ground_obj_mode2_after_shot(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = 2;
        rec->f09 = rec->f09 + 1;
    }
}

/* Last mode-2 step: on the animation's end goes back to step 1 (fAC = 1) for another shot; once the timer sub.f4 is 0 it leaves
 * for mode 3 (tethered: f03 set) or mode 6. */
void Stg_ground_obj_mode2_repeat(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = 1;
        rec->f09 = 1;
        if (rec->sub.f4 == 0) {
            if (rec->f03 != 0) {
                rec->f08 = 3;
            } else {
                rec->f08 = 6;
            }
            rec->f09 = 0;
        }
    }
}

s8 Stg_ground_obj_take_push_hit(StgRec *);
extern u32 St09_ground_object_mode3_phases[];

/* Mode 3 of the ground object (f08 3, entered from mode 2 only when tethered, f03): a negative Stg_ground_obj_take_push_hit sends it
 * to mode 4 (fAC 9, sub flag 2 cleared); with no push hit, a negative Stg_enemy_hit_step byte to mode 5; else runs its f09 step. */
void Stg_ground_obj_mode3_run(StgRec *rec) {
    s32 push;

    push = Stg_ground_obj_take_push_hit(rec);
    if (push != 0) {
        if (push < 0) {
            rec->f08 = 4;
            rec->f09 = 0;
            rec->anim_id = 9;
            rec->sub.f4 = 0;
            rec->sub.flags &= 0xFFFD;
            return;
        }
    /* (s8) kept: without it 7 differing lines (168 -> 164 B) (formlint) */
    } else if ((s8) Stg_enemy_hit_step(rec) < 0) {
        rec->f08 = 5;
        rec->f09 = 0;
        return;
    }
    PS1_FN(StgFn, St09_ground_object_mode3_phases[rec->f09])(rec);
}

/* Mode 3 step 0: fAC = 5, sub flag 2 set, the timer sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E; next step. */
void Stg_ground_obj_mode3_start(StgRec *rec) {
    u32 next_step = rec->f09;
    u32 flags;
    u32 seed;

    rec->anim_id = 5;
    flags = rec->sub.flags;
    seed = STG_GET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt);
    next_step = next_step + 1;
    rec->sub.flags = flags | 2;
    rec->sub.f4 = (seed & 0x1F) + 0x1E;
    rec->f09 = next_step;
}

/* Mode 3 step 1: on each animation end counts the timer sub.f4 down; at 0, fAC = 0 and the next step. */
void Stg_ground_obj_mode3_count_down(StgRec *rec) {
    s16 left; /* s16 kept: s32 gives 1 differing line */

    if (rec->fA7 < 0) {
        left = rec->sub.f4 - 1;
        rec->sub.f4 = left;
        if (((u32)left << 0x10) == 0) {
            rec->anim_id = 0;
            rec->f09 = rec->f09 + 1;
        }
    }
}

/* Mode 3 step 2: on the animation's end back to mode 1 (f09 0), sub flag 2 cleared. */
void Stg_ground_obj_mode3_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->f08 = 1;
        rec->f09 = 0;
        rec->sub.flags &= 0xFFFD;
    }
}

/* Mode 4 of the ground object (after Stg_ground_obj_take_push_hit returned -1): moves along the push heading f354 at a speed set by
 * the frame count sub.f4 (0, 7, 9, 6, 3, then 0); on the animation's end mode 2 (untethered) or 6 (tethered, f03). A negative
 * Stg_enemy_hit_step byte sends it to mode 5. */
void Stg_ground_obj_mode4_pushed(StgRec *rec) {
    s16 speed; /* s16: as s32 22 lines differ */
    s16 frame; /* s16: as s32 10 lines differ, 256 vs 248 B */

    if (!((s32)((u32)Stg_enemy_hit_step(rec) << 0x18) < 0)) {
        frame = rec->sub.f4 + 1;
        speed = -(frame < 0x1B) & 3;
        rec->sub.f4 = frame;
        if (frame < 0x15) {
            speed = 6;
        }
        if (frame < 0xF) {
            speed = 9;
        }
        if (frame < 9) {
            speed = 7;
        }
        if (frame < 4) {
            speed = 0;
        }
        rec->pos.x = rec->pos.x + ((rsin(*(s32 *)&rec->f354 + 0x800) * speed) >> 0xC);
        rec->pos.z = rec->pos.z + ((rcos(*(s32 *)&rec->f354 + 0x800) * speed) >> 0xC);
        if (rec->fA7 < 0) {
            if (rec->f03 == 0) {
                rec->f08 = 2;
            } else {
                rec->f08 = 6;
            }
            rec->f09 = 0;
        }
    } else {
        rec->f08 = 5;
        rec->f09 = 0;
    }
}

extern u32 St09_ground_object_mode5_phases[];

/* Slot 5 of the ground-object state table (the one Stg_ground_obj_init heads, run by f08): runs the sub-state by f09 (entry 3 is Stg_push_step).
 * Runs the state handler of a stage record: calls the function that the table St09_ground_object_mode5_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_ground_obj_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St09_ground_object_mode5_phases[obj->f09])(obj);
}

/* Mode 5 step 0 (the knock-back after a hit, Stg_enemy_hit_step negative): fAC = 0xD with sub flag 8, else 0xA; f74 = 1 (no ground
 * follow in Stg_ground_obj_run), both sub counters cleared; next step. */
void Stg_ground_obj_mode5_start(StgRec *rec) {
    StgSub *sub = &rec->sub;

    if (sub->flags & 8) {
        rec->anim_id = 0xD;
    } else {
        rec->anim_id = 0xA;
    }
    rec->f74 = 1;
    sub->f4 = 0;
    sub->f6 = 0;
    rec->f09++;
}

/* Mode 5 step 1: thrown along f354 (speed 0x38 for 5 frames, 0x18 to frame 8, then 0) with a hop: y - 0x15 a frame for 5 frames (up:
 * negative Y is up), then + 0x15 to frame 8. On the animation's end fAC = 0xB (0xE with sub flag 8), f74 = 0, next step. */
void Stg_ground_obj_mode5_hop_back(StgRec *rec) {
    s16 speed; /* s16: as s32 26 lines differ */
    s32 dy;
    s16 frame; /* s16: as s32 17 lines differ */
    s32 hop_frame;
    s32 step_z;
    u16 next_hop; /* u16: as u32 5 lines differ */

    frame = rec->sub.f4;
    dy = 0;
    speed = -(frame < 9) & 0x18;
    if (frame < 5) {
        speed = 0x38;
    }
    hop_frame = rec->sub.f6; /* read once: rereading f6 at each use is 27 lines off, 280 vs 276 B */
    if (hop_frame < 9) {
        dy = 0x15;
    }
    if (hop_frame < 5) {
        dy = -0x15;
    }
    rec->sub.f4 = frame + 1;
    next_hop = rec->sub.f6 + 1;
    rec->sub.f6 = next_hop;
    rec->pos.x = rec->pos.x + ((rsin(*(s32 *)&rec->f354 + 0x800) * speed) >> 0xC);
    step_z = rcos(*(s32 *)&rec->f354 + 0x800) * speed;
    rec->pos.y = rec->pos.y + dy;
    rec->pos.z = rec->pos.z + (step_z >> 0xC);
    if (rec->fA7 < 0) {
        if (!(rec->sub.flags & 8)) {
            rec->anim_id = 0xB;
        } else {
            rec->anim_id = 0xE;
        }
        rec->f74 = 0;
        rec->f09++;
    }
}

/* Forward drift: pos.x / pos.z move by 5 along the heading word at +0x354 (rsin / rcos). When the animation ends (fA7 < 0):
 * with f6E zero it spawns a kind-5 effect at pos (Pool_take_small_effect) and sets f08 = 7, f09 = 0; otherwise fAC = 0xC, or 0xF
 * with sub flags mask 0x08, sub.f4 = 0 and f09 advances. Twins: st13 Stg_ground_obj_mode5_slide, st1a Stg_ground_obj_mode5_slide. */
void Stg_ground_obj_mode5_slide(StgRec *r) {
    StgSub *sub = &r->sub; /* typed sub-record, two fields (flags, f4) used through it (10-26 rule) */
    StgFx *fx;

    r->pos.x = r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    r->pos.z = r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    if (r->fA7 < 0) {
        if (r->f6E == 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x41;
                fx->pos = r->pos;
            }
            r->f08 = 7;
            r->f09 = 0;
            return;
        }
        if (!(sub->flags & 8)) {
            r->anim_id = 0xC;
        } else {
            r->anim_id = 0xF;
        }
        sub->f4 = 0;
        r->f09++;
    }
}

/* Stg_push_step: per-frame step of a stage record (obj) that is pushed along its heading f354, a mode handler reached through the overlay's handler table.
 * The frame counter sub.f4 (step) gives the push distance: 0 below 5, 0x15 below 0xB, 0xA below 0xE, 0 from then on. The counter is incremented, and obj's position x and z
 * move by the push times the sine and cosine (4096 = 1.0) of the heading. When the animation ends (fA7 negative) the mode f08 becomes 2 if f03 is 0, else 6,
 * and f09 is cleared. What the mode values stand for is not known. */
void Stg_push_step(StgRec *obj) {
    s16 step;
    s16 push;

    step = obj->sub.f4;
    push = -(step < 0xE) & 0xA;
    if (step < 0xB) {
        push = 0x15;
    }
    if (step < 5) {
        push = 0;
    }
    obj->sub.f4 = step + 1;
    obj->pos.x = (u16)obj->pos.x + ((rsin(*(s32 *)&obj->f354) * push) >> 0xC);
    obj->pos.z = (u16)obj->pos.z + ((rcos(*(s32 *)&obj->f354) * push) >> 0xC);
    if (obj->fA7 < 0) {
        /* codegen: the mode is stored in each arm (step shared temporary takes another register) */
        if (obj->f03 == 0) {
            obj->f08 = 2;
        } else {
            obj->f08 = 6;
        }
        obj->f09 = 0;
    }
}

extern u32 St09_ground_object_mode6_phases[];

/* Mode 6 of the ground object (a walk, toward the home point when tethered): a tethered one (f03) only plays sound 0xA3 for each hit
 * word (+0x368, +0x378) with mask 0x38000000; an untethered one goes to mode 4 on a negative Stg_ground_obj_take_push_hit and to
 * mode 5 on a negative Stg_enemy_hit_step byte. Then runs its f09 step. */
void Stg_ground_obj_mode6_run(StgRec *rec) {
    s32 push;

    if (rec->f03 != 0) {
        if (*(u32 *)((u8 *)rec + 0x368) & 0x38000000) { /* PS1-layout: word over f368/f36A */
            Sound_queue_command_at(0xA3, &rec->pos);
        }
        if (*(u32 *)((u8 *)rec + 0x378) & 0x38000000) { /* PS1-layout: word over f378/f37A */
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    } else {
        push = Stg_ground_obj_take_push_hit(rec);
        if (push != 0) {
            if (push < 0) {
                rec->f08 = 4;
                rec->f09 = 0;
                rec->anim_id = 9;
                rec->sub.f4 = 0;
                rec->sub.flags &= 0xFFFD;
                return;
            }
        } else {
            /* tests bit 7 of the result as a sign (sll 24, bgez); "& 0x80" compiles to andi/beqz instead */
            if ((s32)((u32)Stg_enemy_hit_step(rec) << 24) < 0) {
                rec->f08 = 5;
                rec->f09 = 0;
                return;
            }
        }
    }
    PS1_FN(StgFn, St09_ground_object_mode6_phases[rec->f09])(rec);
}

/* Mode 6 step 0: a tethered one (f03) turns toward its home point (+0x398, set by Stg_ground_obj_init; up to 0x100); fAC = 6, sub
 * flag 2 set, next step. */
void Stg_ground_obj_mode6_start(StgRec *rec) {
    if (rec->f03 != 0) {
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x398) /* PS1-layout */, rec->f56, 0x100)) & 0xFFF;
    }
    rec->anim_id = 6;
    rec->sub.flags |= 2;
    rec->f09++;
}

/* The record's tail from the counters at 0x348 to the target position at 0x398/0x39C (PS1-layout: StgRec has only pad bytes there). */
typedef struct {
    StgSub counters;
    u8 pad8[0x48];
    s16 x;          /* 0x50 */
    s16 pad52;
    s16 z;          /* 0x54 */
} SeekTail;
PS1_LAYOUT(SeekTail, 0x56);

/* When f03 is nonzero: the same turn toward the vector at +0x398 as func_8010F4A4. When fA7 is negative: with f03 nonzero, vx = |pos.x - x at +0x348| / d and vz = |pos.z - z at +0x348| / d, d being |rsin (f56 + 0x800) * 6 >> 12| for vx and |rcos (...) * 6 >> 12| for vz (a zero d leaves the value 0); the larger of the two goes to the f4 field of the block at +0x348. With f03 0: sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E. Then fAC = 8, f09 += 1. */
void Stg_ground_obj_mode6_set_walk_frames(StgRec *r) {
    SeekTail *sub;
    s16 vx; /* NEEDED: s32 gives 12 differing lines, size 612 -> 596 B (formlint) */
    s16 vz; /* NEEDED: s32 gives 12 differing lines, size 612 -> 596 B (formlint) */
    s32 dx;
    s32 dz;
    s16 d; /* NEEDED: s32 gives 11 differing lines, size 612 -> 596 B (formlint) */
    s16 a; /* NEEDED: s32 gives 19 differing lines (formlint) */
    s16 b; /* NEEDED: s32 gives 19 differing lines (formlint) */

    sub = (SeekTail *)((u8 *)r + 0x348); /* PS1-layout */
    if (r->f03 != 0) {
        r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)((u8 *)r + 0x398) /* PS1-layout */, r->f56, 0x100)) & 0xFFF;
    }
    if (r->fA7 < 0) {
        vz = 0;
        if (r->f03 != 0) {
            vx = 0;
            /* The rsin call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rsin(r->f56 + 0x800) * 6) < 0) {
                d = -((rsin(r->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rsin(r->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = r->pos.x;
                b = sub->x;
                dx = a - b;
                if (dx < 0) {
                    dx = b - a;
                }
                vx = dx / d;
            }
            /* The rcos call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rcos(r->f56 + 0x800) * 6) < 0) {
                d = -((rcos(r->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rcos(r->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = r->pos.z;
                b = sub->z;
                dz = a - b;
                if (dz < 0) {
                    dz = b - a;
                }
                vz = dz / d;
            }
            if (vx < vz) {
                sub->counters.f4 = vz;
            } else {
                sub->counters.f4 = vx;
            }
        } else {
            r->sub.f4 = (STG_GET_BYTE_PAIR_HALF(r->sub.f2, r->sub.cnt) & 0x1F) + 0x1E;
        }
        r->anim_id = 8;
        r->f09 = r->f09 + 1;
    }
}

/* Moves opposite the current heading while f03 is clear or the timer is set and
 * counts down sub.f4. Animation frames cue a positional sound, and
 * animation completion plus an expired countdown advances f09. */
/* FAKEMATCH(D12, D7, edited body): identical arms form the real sub-record address before the calls for the countdown reload (D12, refused 2026-11-02, admitted 2026-11-18; D7 R2 scope 2026-11-11). */
void Stg_ground_obj_mode6_walk(StgRec *r) {
    StgSub *sub;
    /* Widening the countdown to s32 changes 10 lines and shrinks 264 B to 260 B (formlint). */
    s16 t;
    u32 k;

    /* The two arms are identical on purpose: the branch keeps the later sub->f4 reload from being folded into r->sub.f4. */
    if (r->pos.z) {
        sub = &r->sub;
    } else {
        sub = &r->sub;
    }
    if (r->f03 == 0 || (s16)r->sub.f4 != 0) {
        r->pos.x = (u16)r->pos.x + ((rsin(r->f56 + 0x800) * 6) >> 0xC);
        r->pos.z = (u16)r->pos.z + ((rcos(r->f56 + 0x800) * 6) >> 0xC);
        t = sub->f4;
        if (t != 0) {
            sub->f4 = t - 1;
        }
    }
    k = r->fA4;
    if (k == 5 || k == 0x14) {
        Sound_queue_command_at(0x1B6, &r->pos);
    }
    if (r->fA7 < 0 && sub->f4 == 0) {
        r->anim_id = 7;
        r->f09++;
    }
}

/* Mode 6 step 3: on the animation's end goes to mode 2 (the shot sequence), sub flag 2 cleared. */
void Stg_ground_obj_mode6_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->f08 = 2;
        rec->f09 = 0;
        rec->sub.flags &= 0xFFFD;
    }
}

/* Mode 7 of the ground object (after Stg_ground_obj_mode5_slide's defeat): Stage_pickup_drop_first (record, record + 0x180), then hands
 * the record back to its pool (Pool_defer_class20_free, the deferred release). */
void Stg_ground_obj_mode7_release(StgRec *rec) {
    u8 *raw = (u8 *)rec;
    Stage_pickup_drop_first(raw, raw + 0x180); /* PS1-layout */
    Pool_defer_class20_free(raw);
}

/* Hit step of a stage enemy (rec): when the word at +0x368 has a step (low 24 bits) and a bit of mask 0x38000000, it adds
 * the step to f354.w, takes it from f6E (floor 0) and stores the bearing to +0x370 (Bearing_turn_quadrant) in the f354 word. Past
 * the descriptor's limit (D_80098844 byte 9) or with f6E at 0 it plays sound 0xA2, sets sub.flags 0x10 or 8 by that word's
 * high half and returns -1; else sound 0xA0 and 1. Returns 0 without a step. */
/* FAKEMATCH(ps1-split, D7, edited body): the hit word over f368/f36A/f36B read through PS1_GET_HALF_BYTE_BYTE_WORD and the f354 x/y word through PS1_GET_HALF_PAIR_WORD and PS1_SET_HALF_PAIR_WORD (R1, user 2026-11-19); the StgSubTail view of sub (+0x348) formed before the calls and used after them (D7). The body of st1a's Stg_enemy_hit_step (identical asm). */
s32 Stg_enemy_hit_step(StgRec *rec) {
    StgSubTail *tail;
    u32 hit_word;
    u32 damage;
    s32 hit;
    s32 limit; /* int, not u8: the compare below is signed (slt) */
    s8 ret; /* the callers test the signed byte */

    ret = 0;
    tail = (StgSubTail *)&rec->sub; /* the tail of the record from +0x348 (sub) */
    hit_word = PS1_GET_HALF_BYTE_BYTE_WORD(rec->f368, rec->f36A, rec->f36B);
    damage = hit_word & 0x00FFFFFF; /* the low 24 bits of the hit word */
    limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]; /* PS1-layout: limit byte at descriptor +9 */
    if (damage != 0 && (hit_word & 0x38000000)) {
        u32 life_left;
        rec->f354.w = (u16)rec->f354.w + damage;
        rec->fB2 = rec->f6E;
        life_left = (u16)rec->f6E - damage;
        rec->f6E = life_left;
        if ((s16)life_left < 0) {
            rec->f6E = 0;
        }
        hit = Bearing_turn_quadrant(&rec->pos, (u8 *)rec + 0x370 /* PS1-layout: Bearing_turn_quadrant's target record starts at f370 (the callee may read past the 4-byte field) */, rec->f56, 0);
        PS1_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
        rec->f15E = 0x7FFF;
        if (limit < (s32)(u16)rec->f354.w || (ret = 1, rec->f6E == 0)) {
            ret = -1;
            rec->f354.w = 0;
            Sound_queue_command_at(0xA2, &rec->pos);
            if (PS1_GET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y) & 0xFFFF0000) {
                rec->sub.flags |= 0x10;
            } else {
                rec->sub.flags |= 8;
            }
        } else {
            Sound_queue_command_at(0xA0, &rec->pos);
        }
        hit = tail->fC;
        if (hit & 0xFFFF0000) {
            tail->fC = hit + 0x800;
        }
        tail->fC = (u16)tail->fC; /* the word keeps its low half: the high half is cleared */
    }
    return ret;
}

/* Push-hit test of the ground object (modes 3 and 6): a hit in the word at +0x378 with mask 0x38000000 adds its low 24 bits to f35E,
 * takes the push heading f354 from the hit (Bearing_turn_quadrant) and plays sound 0xA3. Past the kind's descriptor byte 0xA (or with mask
 * 0x20000000) it clears f35E and returns -1 (mode 4); else it moves 0x19 along f354 and returns 1. No hit: 0. */
s8 Stg_ground_obj_take_push_hit(StgRec *rec) {
    u32 hit_word;
    u32 push;
    s32 dir;
    s32 angle;
    s32 limit;
    s8 result; /* matching: result stays a signed byte (widening it replaces the return-path sll/sra with a move and shrinks the function from 336 to 332 bytes, even with an explicit return cast) */

    result = 0;
    hit_word = *(u32 *)((u8 *)rec + 0x378) /* PS1-layout */;
    push = hit_word & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    limit = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA];
    if (push != 0 && (hit_word & 0x38000000)) {
        rec->f35E = rec->f35E + push;
        dir = Bearing_turn_quadrant(&rec->pos, (u8 *)rec + 0x380 /* PS1-layout */, rec->f56, 0);
        *(u32 *)&rec->f354 = dir; /* matching: word stores over the two halfwords at f354, including the later angle-only word store (named halfword stores change eleven listing lines and grow the function from 336 to 356 bytes; replacing just the final clear/store changes five lines and grows it by 4 bytes) */
        if (dir & 0xFFFF0000) {
            *(u32 *)&rec->f354 = dir + 0x800;
        }
        /* (u16) kept: without it 1 differing line (formlint) */
        angle = (u16)rec->f354.x;
        *(u32 *)&rec->f354 = angle;
        if (limit < rec->f35E || (*(u32 *)((u8 *)rec + 0x378) /* PS1-layout */ & 0x20000000)) {
            result = -1;
            rec->f35E = 0;
        } else {
            result = 1;
            rec->pos.x = rec->pos.x + ((rsin(angle + 0x800) * 0x19) >> 12);
            rec->pos.z = rec->pos.z + ((rcos(*(u32 *)&rec->f354 + 0x800) * 0x19) >> 12);
        }
        Sound_queue_command_at(0xA3, &rec->pos);
    }
    return result;
}

void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
extern u32 St09_two_child_actor_handlers[];

/* The sub-record at 0x4E0 and the two words after it, as Stg_two_child_actor_update keeps its address in a register (PS1-layout: the StgTabRec members, then the flags/link word
 * at 0x14 (0x4F4) and the word Nearobj_append_single reads and writes after it). */
typedef struct {
    s16 flags;        /* 0x00 */
    s16 rand_value;        /* 0x02 */
    s16 timer;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 attr;        /* 0x08 */
    s16 flinch_damage;        /* 0x0A */
    u8 posblk[8];   /* 0x0C, the position pair (StgTabRec f0C and f10) */
    u32 hit_word;        /* 0x14 */
    u32 near_slot;        /* 0x18 */
} StgTabLink;
PS1_LAYOUT(StgTabLink, 0x1C);

/* Per-frame update of the two-child actor (kind table St09_pool_40_kind_02_subhandlers): copies pos, fix and rot to their second copies, sets the
 * halfword at +0x15E to 0x4210, seeds the tail halfword +0x4E2 with rand() and runs the mode St09_two_child_actor_handlers[f08]; then animates (Actor_anim_select_yaw_pose on an fAC
 * change or Actor_anim_tick_b with tail mask 0x10, else Actor_anim_unpack_pose and Actor_pose_build_yaw), calls Shadow_queue_actor on f00 mask 0x02,
 * Nearobj_append_single at +0x4EC on f00 mask 0x01 with tail mask 0x08, and clears the link word +0x4F4. */
void Stg_two_child_actor_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *move = (StgMove *)rec;
    StgTabLink *tail;
    u8 anim; /* u8: widened to s32/u32 the function differs (2 differing lines) */

    rec->prev_anim_id = rec->anim_id;
    *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
    move->fix2 = move->fix;
    *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
    rec->f15E = 0x4210;
    tail = (StgTabLink *)((u8 *)rec + 0x4E0); /* PS1-layout: the sub-record and the words after it (0x4EC position, 0x4F4 flags/link) */
    tail->rand_value = rand();
    PS1_FN(StgFn, St09_two_child_actor_handlers[rec->f08])(rec);
    if (tail->flags & 0x10) {
        anim = rec->anim_id;
        if (rec->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)rec, anim, 0);
        } else {
            Actor_anim_tick_b(rec);
        }
    } else {
        Actor_anim_unpack_pose((u8 *)rec);
        Actor_pose_build_yaw((u8 *)rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x100, 0x200, 0);
    }
    if ((rec->f00 & 1) && (tail->flags & 8)) {
        *(Bytes8 *)tail->posblk = *(Bytes8 *)&rec->f180[0]; /* the 8 bytes at 0x180 to 0x4EC */
        Nearobj_append_single((u8 *)tail + 0xC /* PS1-layout */, 0xD0, 0, 0x8000, rec->f01, (u8 *)tail + 0x14 /* PS1-layout */, (u16)tail->attr | 0x04880008, 0x800000, 0);
    }
    tail->hit_word = 0; /* the word at 0x4F4 */
}

typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[2];
    s32 f4;         /* 0x04 */
    s32 f8;         /* 0x08 */
    u8 padC[8];
    s32 hit_word;        /* 0x14 */
    s32 near_slot;        /* 0x18 */
    u8 pad1C[0x8];
    u8 chase[0x10];   /* 0x24, passed to Chase_init */
    u32 link34;     /* 0x34, address of a child object (a StgRec) */
    u32 link38;     /* 0x38, address of a child object (a StgRec) */
} Stg4E0Grp;
PS1_LAYOUT(Stg4E0Grp, 0x3C);

extern u32 Stage_class_40_kind_table;
extern u8 St09_two_child_actor_collision_bounds[];
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* Init of the two-child actor: takes two type 0x25 child records (Pool_take_class60_actor) into its +0x4E0 group (on a failed
 * take it lets the first go: Pool_defer_class40_free, Pool_defer_class60_free), sets its flags, draw words, life and ground height; f03 nonzero
 * starts it in mode 1 with a HUD row (Hud_row_take), else mode 4 with f09 0xE. Also in st00. */
void Stg_two_child_actor_init(StgRec *obj) {
    Stg4E0Grp *grp = (Stg4E0Grp *)((u8 *)obj + 0x4E0); /* PS1-layout */
    u8 *child;
    s32 life;
    s32 height;

    child = Pool_take_class60_actor();
    grp->link34 = PS1_A(child);
    if (child != 0) {
        PS1_P(StgRec, grp->link34)->f00 = 0x25;
        PS1_P(StgRec, grp->link34)->f02 = 0xA;
        PS1_P(StgRec, grp->link34)->f03 = 0;
        PS1_P(StgRec, grp->link34)->f0C = obj->f01;
        PS1_P(StgRec, grp->link34)->f0D = 2;
        PS1_P(StgRec, grp->link34)->f0E = 0x40;
        PS1_P(StgRec, grp->link34)->f0F = 1;
    } else {
        Pool_defer_class40_free((u8 *)obj);
    }
    child = Pool_take_class60_actor();
    grp->link38 = PS1_A(child);
    if (child != 0) {
        /* NEEDED: the child is reached through the group's link word (PS1_P(..., grp->link38)) at each store; a local holding the pointer is 34 lines off and 28 B shorter (656 -> 628 B). */
        PS1_P(StgRec, grp->link38)->f00 = 0x25;
        PS1_P(StgRec, grp->link38)->f02 = 0xA;
        PS1_P(StgRec, grp->link38)->f03 = 1;
        PS1_P(StgRec, grp->link38)->f0C = obj->f01;
        PS1_P(StgRec, grp->link38)->f0D = 4;
        if (obj->f03 != 0) {
            PS1_P(StgRec, grp->link38)->f0E = 1;
        } else {
            PS1_P(StgRec, grp->link38)->f0E = 0;
        }
    } else {
        Pool_defer_class40_free((u8 *)obj);
        Pool_defer_class60_free(PS1_P(u8, grp->link34));
    }
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    grp->flags = 0x1E;
    grp->f4 = 0;
    grp->f8 = 0;
    grp->hit_word = 0;
    grp->near_slot = 0;
    /* NEEDED: the table row is read again through obj->f02 / obj->f03 for the descriptor bytes +0xF and +8; caching obj->f02 in a local is 75 lines off (656 -> 648 B). */
    Chase_init(grp->chase, PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f03 * 0x10 + 0xF], -0x60); /* PS1-layout */
    life = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f03 * 0x10 + 8] << 5;
    obj->f78 = PS1_A(St09_two_child_actor_collision_bounds);
    obj->f10 = 0;
    obj->f6E = life;
    obj->fB0 = life;
    obj->fB2 = life;
    height = Record_height_probe((u8 *)obj);
    ((StgMove *)obj)->pos.y = height;
    ((StgMove *)obj)->fix.y = (u32)(s32)height << 16;
    if (obj->f03 != 0) {
        obj->f107 = -1;
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        Hud_row_take((u8 *)obj, 0, 0, 0x51, 0x203050);
    } else {
        obj->f08 = 4;
        obj->f09 = 0xE;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
    }
    obj->f15E = 0x4210;
}

void Hud_row_remove_object(void *);
s32 Stg_take_hit_mark_children(StgRec *);

void Sce_flag_set(u32 n);
extern u32 St09_two_child_actor_mode_handlers[];

/* The sub-record at 0x4E0 as Stg_two_child_actor_step steps it (PS1-layout, 0x40 bytes): a flag halfword, two countdowns (0x0A and 0x3C), the position pair at 0x0C and
 * the block at 0x14 whose first word Nearobj_append_single reads and clears. */
typedef struct {
    u16 flags;        /* 0x00 */
    u8 pad02[0x6];
    u16 attr;        /* 0x08 */
    s16 flinch_damage;        /* 0x0A */
    u8 posblk[8];   /* 0x0C */
    u8 blk14[0x28]; /* 0x14, the word Nearobj_append_single reads and clears and the 4 bytes after it (it touches 8) */
    s16 countdown_3C;        /* 0x3C */
    u8 pad3E[0x2];
} StgFlagTab;
PS1_LAYOUT(StgFlagTab, 0x40);

/* Mode 1 step of the two-child actor (the HUD-row mode its init picks when f03 is nonzero): the same contact, hit and
 * f09 handler calls as Stg_two_child_actor_step; on the done flag a dead actor goes to f09 0 (in the opening ruin once:
 * scene flag 0x606 and Hud_row_remove_object), a live one follows its own f09 order. Also in st00. */
void Stg_two_child_actor_step_hud(StgRec *r) {
    StgFlagTab *flags_tab = (StgFlagTab *)((u8 *)r + 0x4E0); /* PS1-layout */
    s32 flags;

    if (Chase_step_toward_player((u8 *)r + 0x504, (u8 *)r) != 0) { /* PS1-layout */
        flags_tab->flags |= 0x20;
    } else {
        flags_tab->flags &= 0xFFDF;
    }
    if (flags_tab->flags & 2) {
        Stg_take_hit_mark_children(r);
    }
    PS1_FN(StgFn, St09_two_child_actor_mode_handlers[r->f09])(r);
    if (flags_tab->flags & 1) {
        if (r->f6E <= 0) {
            r->f09 = 0;
            if (Game_stage[0] == STAGE_OPENING_RUIN) {
                flags = flags_tab->flags;
                if (!(flags & 0x40)) {
                    flags_tab->flags = flags | 0x40;
                    Sce_flag_set(0x606);
                    Hud_row_remove_object((u8 *)r);
                }
            }
        } else {
            s32 state = r->f09;
            switch (state) {
            case 2:
                r->f09 = 1;
                break;
            case 3:
                r->f09 = r->f0D;
                break;
            case 0:
            case 4:
                r->f09 = 3;
                r->f0D = 1;
                break;
            default:
                if (flags_tab->flags & 0x20) {
                    r->f09 = 1;
                } else {
                    r->f09 = 0;
                }
                break;
            }
        }
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        flags_tab->flags &= 0xFFFE;
    }
    if (flags_tab->flinch_damage != 0) {
        flags_tab->flinch_damage = flags_tab->flinch_damage - 1;
    }
}

/* Mode 4 step of the two-child actor (no HUD row): contact flag (Chase_step_toward_player), Stg_take_hit_mark_children on group
 * flag 2, the f09 handler, then on the done flag the next f09 (f0D after 3 and 0xA, 5 when a hit-walk ends dead, else
 * 8); counts down its timers, pushes the player (Shadow_queue_actor) and registers its hit box (Nearobj_append_single). Also in st00. */
void Stg_two_child_actor_step(StgRec *r) {
    StgFlagTab *t = (StgFlagTab *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */

    if (Chase_step_toward_player((u8 *)r + 0x504, (u8 *)r) != 0) { /* PS1-layout */
        t->flags |= 0x20;
    } else {
        t->flags &= 0xFFDF;
    }
    if (t->flags & 2) {
        Stg_take_hit_mark_children(r);
    }
    PS1_FN(StgFn, St09_two_child_actor_mode_handlers[r->f09])(r); /* f09 is reread here, not cached in a local: a local changes 36 lines */
    if (t->flags & 1) {
        switch (r->f09) {
        case 3:
        case 10:
            r->f09 = r->f0D;
            break;
        case 4:
            if (r->f6E <= 0) {
                r->f09 = 5;
            } else {
                r->f09 = 8;
            }
            break;
        default:
            r->f09 = 8;
            break;
        }
        STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
        t->flags &= 0xFFFE;
    }
    if (t->flinch_damage != 0) {
        t->flinch_damage = t->flinch_damage - 1;
    }
    if (t->countdown_3C != 0) {
        t->countdown_3C = t->countdown_3C - 1;
    }
    if (r->f00 & 2) {
        Shadow_queue_actor((u8 *)r, 0x100, 0x200, 0);
    }
    if ((r->f00 & 1) && (t->flags & 8)) {
        *(Bytes8 *)t->posblk = *(Bytes8 *)&r->f180[0]; /* the 8 bytes at 0x180 to 0x4EC */
        Nearobj_append_single(t->posblk, 0xD0, 0, 0x8000, r->f01, t->blk14, t->attr | 0x04880000, 0x800000, 0);
    }
    *(u32 *)t->blk14 = 0;
}


/* Entry 2 of the two-child actor's mode table: returns the actor (Pool_defer_class40_free) and its two linked child records
 * (Pool_defer_class60_free) to their pools. Also in st00. */
void Stg_two_child_actor_release(StgRec *r) {
    Stg4E0Grp *grp = (Stg4E0Grp *)((u8 *)r + 0x4E0); /* PS1-layout: the group that holds the two child links (Stg_two_child_actor_init sets them) */

    Pool_defer_class40_free((u8 *)r);
    Pool_defer_class60_free(PS1_P(u8, grp->link34));
    Pool_defer_class60_free(PS1_P(u8, grp->link38));
}

/* Entry 0 of the two-child actor's f09 table: idle with animation 0 until its contact flag (group mask 0x20) or a hit
 * word (+0x4F4) is set, then it sets the done flag (group mask 1). Also in st00. */
void Stg_idle_until_contact_or_hit(StgRec *r) {
    StgTabLink *t = (StgTabLink *)((u8 *)r + 0x4E0); /* PS1-layout: the sub-record and the words after it */

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0;
        t->attr = 0;
        /* fall through */
    case 1:
        if ((t->flags & 0x20) || (t->hit_word & PSX_TAG_ADDR_MASK) != 0) {
            t->flags = t->flags | 1;
        }
        break;
    }
}

typedef struct {
    u8 pad0[4];
    s16 cnt;
    s16 timer_reload;
    s16 attr;
    u8 padA[0xA];
    u32 hit_word;
    u8 pad18[0x24];
    s16 countdown_3C;
} Stg4E0;
PS1_LAYOUT(Stg4E0, 0x40);
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h */
STATIC_ASSERT(STG_OFF(Stg4E0, countdown_3C) == 0x3C, stg4e0_off_f3c);
#endif
/* Entry 1 of the two-child actor's f09 table: for up to 0x50 frames turns toward the player and walks to it on the ground
 * (footstep 0xC8); close, it picks f09 6 when the player is in its bearing window (else the turn, f09 3); on time-out f09 2
 * the same way; a height step or a wall sends it to f09 3 with f0D 1. Also in st00. */
void Stg_approach_player_step(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 hit;
    s32 y;
    s32 h;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        t->cnt = 0x50;
        t->attr = 0;
        /* fall through */
    case 1:
        if ((u32)obj->f80 <= 0xC7FFF) {
            obj->anim_id = obj->prev_anim_id;
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)obj)->fix, obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 6;
            } else {
                obj->f09 = 3;
                obj->f0D = 6;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return;
        }
        t->cnt--;
        if (t->cnt < 0) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)obj)->fix, obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 2;
            } else {
                obj->f09 = 3;
                obj->f0D = 2;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            t->timer_reload = 0x3C;
        }
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20)) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x100, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        if ((obj->fA4 & 3) == 0) {
            Sound_queue_command_at(0xC8, &obj->pos);
        }
        h = Record_height_probe((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
        }
        return;
    }
}

extern s16 St09_arena_player_trigger_box[4];
extern s16 St09_walk_area_box[4];
extern s16 St09_arena_player_bounds[4];
/* Entry 8 of the two-child actor's f09 table: walks forward on the ground (footstep 0xC8) inside its area; the player in
 * the trigger box sends it to f09 0xA (then 9), the player out of the arena to 0, a near player to 0xD and a far one to 0xC
 * (each through the turn, f09 3, when not in view); leaving its own area it steps back and goes to 0xB. Also in st00. */
void Stg_walk_in_arena(StgRec *obj) {
    Stg4E0 *tail = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 ground_y;
    u32 dist_x;
    u32 dist_z;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        tail->attr = 0;
        /* fall through */
    case 1:
        dist_x = player->pos.x - St09_arena_player_trigger_box[0];
        dist_z = player->pos.z - St09_arena_player_trigger_box[1];
        if (dist_x < (u32)St09_arena_player_trigger_box[2] && dist_z < (u32)St09_arena_player_trigger_box[3]) {
            obj->f09 = 0xA;
            obj->f0D = 9;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return;
        }
        dist_x = Player_work_pos[0] - St09_arena_player_bounds[0];
        dist_z = D_800B51C8[0] - St09_arena_player_bounds[1];
        if ((u32)St09_arena_player_bounds[2] < dist_x || (u32)St09_arena_player_bounds[3] < dist_z) {
            obj->f09 = 0;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            /* NEEDED: fAD is read again below; caching it in a local gives 688 B, 21 lines off against 692 B, 0 off */
            obj->anim_id = obj->prev_anim_id;
            return;
        }
        if ((u32)obj->f80 <= 0xC7FFF) {
            obj->anim_id = obj->prev_anim_id;
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)obj)->fix, obj->f56, 0x80, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                obj->f09 = 0xD;
            } else {
                obj->f09 = 3;
                obj->f0D = 0xD;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return;
        }
        if (tail->countdown_3C == 0 && (u32)obj->f80 > 0x200000) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)obj)->fix, obj->f56, 0x400, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                obj->f09 = 0xC;
            } else {
                obj->f09 = 3;
                obj->f0D = 0xC;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return;
        }
        Actor_move_by_heading((u8 *)obj, 0x100, 0, 0);
        Contact_move_actor((u8 *)obj);
        if ((obj->fA4 & 3) == 0) {
            Sound_queue_command_at(0xC8, &obj->pos);
        }
        ground_y = Record_height_probe((u8 *)obj);
        obj->pos.y = ground_y;
        ((StgMove *)obj)->fix.y = (u32)(s32)ground_y << 16;
        dist_x = obj->pos.x - St09_walk_area_box[0];
        dist_z = obj->pos.z - St09_walk_area_box[1];
        if ((u32)St09_walk_area_box[2] < dist_x || (u32)St09_walk_area_box[3] < dist_z) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            obj->f09 = 0xB;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        }
        return;
    }
}

s32 Bearing_in_windows_vec(VECTOR *, s32, s32, VECTOR *, s32, s32);
extern s16 St09_charge_effect_forward_offsets[3];

/* Entry 2 of the two-child actor's f09 table: with animation 2 it runs forward (0x200 a frame) on the ground until its
 * count runs out, a hit or the player is close (done flag); a height step or wall stops it (f09 3, f0D 2), the player in its
 * bearing window gives f0D 1; animation cue 1 throws three effects with sound 0xC2. Also in st00. */
void Stg_charge_forward(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgFx *fx;
    s32 hit;
    s32 y;
    s32 h;
    s32 i;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 2;
        t->attr = 0;
        t->cnt = t->timer_reload;
        /* fall through */
    case 1:
        t->cnt--;
        if (t->cnt < 0 || (t->hit_word & 0x02000000) || (u32)obj->f80 <= 0x47FFF) {
            *(u16 *)t |= 1;
            return;
        }
        Actor_move_by_heading((u8 *)obj, 0x200, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        h = Record_height_probe((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 2;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            t->timer_reload = t->cnt;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 2;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            t->timer_reload = t->cnt;
            return;
        }
        if (Bearing_in_windows_vec((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)&((StgMove *)obj)->fix, obj->f56, 0x400) != 0) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            t->timer_reload = t->cnt;
            return;
        }
        if (obj->fA6 == 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x42;
                    Actor_move_by_heading((u8 *)obj, St09_charge_effect_forward_offsets[i], 0, 0);
                    fx->pos = ((StgMove *)obj)->pos;
                    fx->pos.y = Record_height_probe((u8 *)obj);
                    ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
                    ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)obj)->pos);
            Sound_queue_command_at(0xC2, &((StgMove *)obj)->pos);
        }
        return;
    }
}

extern u8 St09_four_point_route_a[];
extern u8 St09_four_point_route_b[];
extern s16 St09_four_point_route_effect_offsets[3];

/* The sub-record at 0x4E0 as Stg_follow_four_point_route steps it (PS1-layout, 0x44 bytes): a flag halfword, a frame countdown, a spare halfword, the index of the
 * current table entry and the address of the entry table (StgSeqEnt). */
typedef struct {
    u16 flags;        /* 0x00 */
    u8 pad02[0x2];
    u16 timer;        /* 0x04 */
    u8 pad06[0x2];
    s16 attr;        /* 0x08 */
    u8 pad0A[0x34];
    s16 route_index;        /* 0x3E */
    u32 route;        /* 0x40, address of a StgSeqEnt table (PS1_P) */
} StgSeqTab;
PS1_LAYOUT(StgSeqTab, 0x44);

/* One 12-byte entry of that table: a heading step and the box (origin and extent) the record must stay in. */
typedef struct {
    u16 heading_step;        /* 0x00 */
    u8 pad02[0x2];
    s16 origin_x;        /* 0x04 */
    s16 origin_z;        /* 0x06 */
    s16 extent_x;        /* 0x08 */
    s16 extent_z;        /* 0x0A */
} StgSeqEnt;
PS1_LAYOUT(StgSeqEnt, 0xC);

/* Entry 9 of the two-child actor's f09 table: walks a four-point route (one of two tables by its heading), turning in
 * each point's rectangle for 0x20 frames and walking on the ground between them; animation cues throw kind 5 effects with
 * sound 0xC2. Sets the done flag after the last point. Also in st00. */
void Stg_follow_four_point_route(StgRec *r) {
    StgSeqTab *t;
    StgSeqEnt *e;
    StgFx *fx;
    s32 i;
    s16 y; /* narrow: the result is stored to pos.y and shifted from the same register */
    u32 dx; /* both differences are taken before the test: the second subtraction then fills the branch delay slot */
    u32 dz;

    t = (StgSeqTab *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 2;
        t->timer = 0x20;
        t->attr = 0;
        t->route_index = 0;
        t->flags &= 0xFFFB;
        if (r->f56 >= 0x801) {
            t->route = PS1_A(St09_four_point_route_a);
        } else {
            t->route = PS1_A(St09_four_point_route_b);
        }
        /* fall through */
    case 1:
        e = PS1_P(StgSeqEnt, t->route_index * 0xC + t->route); /* index scaled first, then the base, as the original adds them */
        dx = ((StgMove *)r)->pos.x - e->origin_x;
        dz = ((StgMove *)r)->pos.z - e->origin_z;
        if (dx < (u32)e->extent_x && dz < (u32)e->extent_z) {
            t->timer = t->timer - 1;
            if ((s16)t->timer < 0) {
                t->timer = 0x20;
                t->route_index = t->route_index + 1;
                if (t->route_index >= 4) {
                    r->state = 2;
                    r->anim_id = 2;
                    t->timer = 0x20;
                    goto step_fall;
                }
            } else {
                r->anim_id = 3;
                r->f56 = (r->f56 + PS1_P(StgSeqEnt, t->route_index * 0xC + t->route)->heading_step) & 0xFFF;
                return;
            }
        } else {
            r->anim_id = 2;
            Actor_move_by_heading((u8 *)r, 0x200, 0, 0);
            Contact_move_actor((u8 *)r);
            y = Record_height_probe((u8 *)r);
            ((StgMove *)r)->pos.y = y;
            r->f20 = (u32)y << 16;
        }
        if (r->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    Actor_move_by_heading((u8 *)r, St09_four_point_route_effect_offsets[i], 0, 0);
                    fx->pos = ((StgMove *)r)->pos;
                    fx->pos.y = Record_height_probe((u8 *)r);
                    ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                    ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)r)->pos);
            Sound_queue_command_at(0xC2, &((StgMove *)r)->pos);
        }
        break;
    case 2:
step_fall:
        Actor_move_by_heading((u8 *)r, 0x200, 0, 0);
        Contact_move_actor((u8 *)r);
        y = Record_height_probe((u8 *)r);
        ((StgMove *)r)->pos.y = y;
        r->f20 = (u32)y << 16;
        if (r->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    Actor_move_by_heading((u8 *)r, St09_four_point_route_effect_offsets[i], 0, 0);
                    fx->pos = ((StgMove *)r)->pos;
                    ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                    ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)r)->pos);
            Sound_queue_command_at(0xC2, &((StgMove *)r)->pos);
        }
        t->timer = t->timer - 1;
        if ((s16)t->timer < 0) {
            t->flags |= 5;
        }
        break;
    }
}

/* Turn state at the actor's +0x4E0. */
typedef struct {
    u16 flags, f02, countdown, f06, f08;
} StgPlayerTurnState;
PS1_LAYOUT(StgPlayerTurnState, 10);
/* Turns toward the player over 12 frames (a step of one twelfth of the first bearing, Bearing_step_yaw) with animation 3
 * and sound 0xC8 on frames with fA4 mask 1; sets group flag 1 when the count runs out. Also in st00. */
void Stg_timed_turn_to_player(StgRec *rec) {
    StgPlayerTurnState *turnState = (StgPlayerTurnState *)rec->f4E0;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s16 turn; /* NEEDED: s32 is 8 lines off, 296 vs 304 bytes; asm sign-extends the quotient with sll/sra. */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 3;
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) / 12;
        turnState->countdown = 12;
        turnState->f08 = 0;
        rec->f66 = turn < 0 ? -turn : turn;
        /* fall through */
    case 1:
        turnState->countdown--;
        /* NEEDED signed countdown: removing the cast changes 2 lines. */
        if ((s16)turnState->countdown <= 0)
            turnState->flags |= 1;
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f66);
        rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xFFF;
        if (rec->fA4 & 1)
            Sound_queue_command_at(0xC8, &rec->pos);
        break;
    }
}

extern u16 St09_turn_to_midpoint_near_box[4];
extern u16 St09_turn_to_midpoint_alternate_box[4];

/* State 0: state = 1, fAC = 3. A goal point (y 0, x = [0] + [2] / 2, z = [1] + [3] / 2 of a halfword box) is taken from St09_turn_to_midpoint_alternate_box when (f56 > 0x800 and Bearing_in_opposed_windows_vec (+0x1C, f56, 0x400, player fix, player rot.y, 0x800) is 0) or (f56 <= 0x800 and it is nonzero), else from St09_turn_to_midpoint_near_box. f66 = Bearing_step_yaw (pos, goal, f56, 0x800) / 12; the halfwords at +0x4E4 = 0xC and +0x4E8 = 0; then state 1. State 1: f56 = (f56 + f66) & 0xFFF; with mask 1 in fA4: Sound_queue_command_at (0xC8, pos); the halfword at +0x4E4 counts down and, at 0 or below, f56 = 0xC00 (when f56 > 0x800) or 0x400, and mask 1 is set in the flags at +0x4E0.
 */
void Stg_turn_to_box_midpoint(StgRec *rec) {
    St09TurnTab *turn_state = (St09TurnTab *)((u8 *)rec + 0x4E0); /* PS1-layout: distinct flags, countdown and reset fields within f4E0[0x14]. */
    PL_WORK *player = (PL_WORK *)Player_work; /* held in a register across the switch, as the original does */
    SVECTOR goal;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 3;
        if (rec->f56 > 0x800) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) == 0) {
                goal.vy = 0;
                goal.vx = St09_turn_to_midpoint_alternate_box[0] + ((s16)St09_turn_to_midpoint_alternate_box[2] >> 1); /* NEEDED: signed box extent; plain form differs by 17 lines, 568 -> 572 B. */
                goal.vz = St09_turn_to_midpoint_alternate_box[1] + ((s16)St09_turn_to_midpoint_alternate_box[3] >> 1); /* NEEDED: signed box extent; plain form differs by 21 lines, 568 -> 576 B. */
            } else {
                goto near_box; /* both branches reach one shared copy of the near-box code */
            }
        } else if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
            goal.vy = 0;
            goal.vx = St09_turn_to_midpoint_alternate_box[0] + ((s16)St09_turn_to_midpoint_alternate_box[2] >> 1); /* NEEDED: signed box extent; plain form differs by 14 lines, 568 -> 572 B. */
            goal.vz = St09_turn_to_midpoint_alternate_box[1] + ((s16)St09_turn_to_midpoint_alternate_box[3] >> 1); /* NEEDED: signed box extent; plain form differs by 15 lines, 568 -> 576 B. */
        } else {
near_box:
            goal.vy = 0;
            goal.vx = St09_turn_to_midpoint_near_box[0] + ((s16)St09_turn_to_midpoint_near_box[2] >> 1); /* NEEDED: signed box extent; plain form differs by 29 lines, 568 -> 580 B. */
            goal.vz = St09_turn_to_midpoint_near_box[1] + ((s16)St09_turn_to_midpoint_near_box[3] >> 1); /* NEEDED: signed box extent; plain form differs by 41 lines, 568 -> 524 B. */
        }
        rec->f66 = Bearing_step_yaw((SVECTOR *)&rec->pos, &goal, rec->f56, 0x800) / 12;
        turn_state->f04 = 0xC;
        turn_state->f08 = 0;
        /* fallthrough */
    case 1:
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        if (rec->fA4 & 1) {
            Sound_queue_command_at(0xC8, &rec->pos);
        }
        turn_state->f04--;
        if (turn_state->f04 <= 0) {
            if (rec->f56 > 0x800) {
                rec->f56 = 0xC00;
            } else {
                rec->f56 = 0x400;
            }
            turn_state->f00 |= 1;
        }
        return;
    }
}

/* Spins (f56 + 0x80 a frame) for 0x10 frames with animation 3 and sound 0xC8 on frames with fA4 mask 1; sets group
 * flag 1 at the end. Also in st00. */
void Stg_timed_spin(StgRec *r) {
    StgTabLink *t = (StgTabLink *)((u8 *)r + 0x4E0); /* PS1-layout: the sub-record and the words after it */

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 3;
        t->timer = 0x10;
        t->attr = 0;
        /* fall through */
    case 1:
        r->f56 = (r->f56 + 0x80) & 0xFFF;
        if (r->fA4 & 1) {
            Sound_queue_command_at(0xC8, &r->pos);
        }
        /* t->f04 is reread for the test: cached in a local it gives 4 differing lines, 184 -> 180 B (formlint) */
        t->timer = t->timer - 1;
        if (t->timer <= 0) {
            t->flags = t->flags | 1;
        }
        break;
    }
}

/* Walks forward (Actor_move_by_heading with f44 * 8) for 0x1C frames with animation 4, setting the ground height each frame
 * (Record_height_probe); a step of more than 0x20 up or down puts back the previous position. Sets group flags 5 at the end.
 * Also in st00. */
void Stg_timed_ground_walk(StgRec *r) {
    u16 *fl = (u16 *)((u8 *)r + 0x4E0); /* PS1-layout */
    s32 v;
    s32 d;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 4;
        r->vel_x = 0;
        fl[2] = 0x1C;
        fl[4] = 0;
        fl[0] &= 0xFFFB;
        /* fallthrough */
    case 1:
        fl[2]--;
        if ((s16)fl[2] <= 0) {
            fl[0] |= 5;
        }
        Actor_move_by_heading((u8 *)r, (s32)((u32)(s32)r->vel_x << 3), 0, 0);
        Contact_move_actor((u8 *)r);
        v = Record_height_probe((u8 *)r);
        r->pos.y = v;
        r->f20 = (u32)v << 0x10;
        d = ((StgMove *)r)->pos.y - ((StgMove *)r)->pos2.y;
        if (d >= 0) {
            if (d < 0x21) {
                return;
            }
            /* the copy is written in both arms (a shared tail or a goto does not match) */
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            return;
        }
        if (((StgMove *)r)->pos2.y - ((StgMove *)r)->pos.y >= 0x21) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        }
        return;
    }
}
