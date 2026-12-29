/* DATA-OK: code, not game data. The hex literals are field offsets, masks and constants of the functions (hygiene counts more than 1024 per file). */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "mojislot.h"
#include "bearing.h"
#include "ovl/st0e_decls.h"
#include "stage_id.h"
#include "stgmodel.h"
/* Views of StgRec regions that a handler reaches through a pointer it forms once (m7-subrec2). Each uses StgRec's own
 * field names and offsets (its region macros where one starts there), so a field of a view is the StgRec field of the same name. */
/* StgRec 0x064..0x066 as three unsigned colour bytes: Stg_actor_patrol_step and Stg_actor_reaction_step mask each with 0x1F into
 * f15E (r, g and b), lower r and g by 4 and count b down; a byte load (lbu) each. */
typedef struct {
    u8 r; /* 0x0 (StgRec 0x64) */
    u8 g; /* 0x1 (0x65) */
    u8 b; /* 0x2 (0x66) */
} St0eColour64;
PS1_LAYOUT(St0eColour64, 3);
/* The record seen through its colour bytes (m7-subrec19), for the handlers that store them through the record base: St0eColour64 at 0x64.
 * Stg_actor_variant_wait_player_near, Stg_actor_approach_aim, Stg_actor_hop_step, Stg_actor_knockback_step, Stg_actor_reaction_run_start
 * and Stg_actor_reaction_turn_hold_tint store r, g and b; Stg_actor_hop_step and Stg_actor_knockback_step read them (lbu);
 * Stg_actor_reaction_step takes its St0eColour64 pointer from colour (m7-subrec231). */
typedef struct {
    u8 pad00[0x64];
    St0eColour64 colour; /* 0x64 */
} St0eColourRec;
PS1_LAYOUT(St0eColourRec, 0x67);
STATIC_ASSERT(STG_OFF(St0eColourRec, colour) == 0x64, st0e_colour_rec_colour);
/* StgRec 0x0C4..0x0CB (STG_REC_0C4_GENERIC): Stg_actor_variant_step, Stg_actor_update_fade and Stg_actor_close_end set and clear
 * flag bits of fCA through it and clear fCB. */
typedef struct {
    STG_REC_0C4_GENERIC
} St0eRecC4;
PS1_LAYOUT(St0eRecC4, 8);
STATIC_ASSERT(STG_OFF(St0eRecC4, fCA) == 6, st0e_rec_c4_fca);
/* StgRec 0x1D8..0x1DF: Stg_actor_variant_step clears f1D8 and f1DC and sets f1DD to 0x1E; other handlers of this file read and
 * count f1D8 as rec->f1D8. */
typedef struct {
    s16 stagger_damage; /* 0x0 (StgRec 0x1D8) */
    s16 rand_sample; /* 0x2 (0x1DA) */
    u8 hit_count;  /* 0x4 (0x1DC) */
    u8 hit_window;  /* 0x5 (0x1DD) */
    u8 f1DE;  /* 0x6 (0x1DE) */
    u8 f1DF;  /* 0x7 (0x1DF) */
} St0eRec1D8;
PS1_LAYOUT(St0eRec1D8, 8);
/* StgRec 0x348..0x573 (the regions from sub on): Stg_actor_update_fade sets f382 to 0x10 and f386 to 0x3C through it,
 * Stg_actor_close_end f382. */
typedef struct {
    StgSub sub;
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C
} St0eRec348;
PS1_LAYOUT(St0eRec348, 0x574 - 0x348);
STATIC_ASSERT(STG_OFF(St0eRec348, f382) == 0x382 - 0x348, st0e_rec_348_f382);
STATIC_ASSERT(STG_OFF(St0eRec348, f386) == 0x386 - 0x348, st0e_rec_348_f386);

typedef struct {
    u8 pad00[8];
    u32 hit; /* St0e_init_hurtable_marker_object clears the marker hit word after spawning. */
    u8 pad0C[0x23];
    u8 enabled; /* St0e_init_hurtable_marker_object sets the marker byte before spawning; Stg_step_cardon_hit_reaction_and_markers tests it (lbu). */
} St0eMarkerBlock;
PS1_LAYOUT(St0eMarkerBlock, 0x30);
STATIC_ASSERT(STG_OFF(St0eMarkerBlock, hit) == 8, marker_hit_offset);
STATIC_ASSERT(STG_OFF(St0eMarkerBlock, enabled) == 0x2F, marker_enabled_offset);

typedef struct {
    u8 pad00[0x10];
    s32 active; /* St0e_start_child_move_substate_3 gates initialization on this word. */
    u8 pad14[0x14];
    s32 kind; /* St0e_start_child_move_substate_3 copies the selected descriptor byte here. */
    u8 pad2C[4];
    s16 timer; /* St0e_start_child_move_substate_3 starts the 0x3C countdown. */
} St0eMotionBlock;
PS1_LAYOUT(St0eMotionBlock, 0x34);
STATIC_ASSERT(STG_OFF(St0eMotionBlock, active) == 0x10, motion_active_offset);
STATIC_ASSERT(STG_OFF(St0eMotionBlock, kind) == 0x28, motion_kind_offset);
STATIC_ASSERT(STG_OFF(St0eMotionBlock, timer) == 0x30, motion_timer_offset);

/* The model block at 0x88 of the model-drawn records of this file (m7-subrec19): a StgModelRec (stgmodel.h) whose rot is the record's
 * matrix at 0x8C and whose pos is the record's draw position at 0xAC. model.rot: RotMatrixYXZ/RotMatrix build it and ScaleMatrix scales it in
 * Stg_eighth_scale_actor_frame_update, Stg_eighth_scale_actor_init, Stg_leaper_frame_update, Stg_hoverer_run, St0e_init_stacked_billboards,
 * Stg_draw_cardon_stacked_billboards, St0e_init_hurtable_marker_object, the marker frame step, the tilting object step and the Cardon
 * proximity step. model.pos: the same handlers copy the 8 bytes of pos there (Stg_floater_mode_step, St0e_init_tilting_object too). */
typedef struct {
    u8 pad00[0x88];
    StgModelRec model; /* 0x88 */
} St0eModelActor;
PS1_LAYOUT(St0eModelActor, 0xBC);
STATIC_ASSERT(STG_OFF(St0eModelActor, model.rot) == 0x8C, st0e_model_actor_rot);
STATIC_ASSERT(STG_OFF(St0eModelActor, model.pos) == 0xAC, st0e_model_actor_pos);

/* The Cardon interaction prompt's sprite point at 0x90 (m7-subrec19): a StgPosUV (stgpos.h). x, y and z are stored from pos by
 * St0e_init_cardon_interaction_prompt and by the prompt's frame step Stg_step_cardon_interaction_prompt; u = 0xA0 and v = 0xC0 by the init. */
typedef struct {
    u8 pad00[0x90];
    StgPosUV sprite; /* 0x90 */
} St0ePromptRec;
PS1_LAYOUT(St0ePromptRec, 0x98);
STATIC_ASSERT(STG_OFF(St0ePromptRec, sprite) == 0x90, st0e_prompt_rec_sprite);

/* DATA-OK: code, not data. The hex literals are field offsets, masks, matrix and GTE constants and the state-handler arithmetic of the stage objects; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

/* The Stg_interactive_object_state family (same asm, tools/families.py --extent; m7-extfam4 r1): also st00, st09, st13, st14, st1a and st1d.
 * st0e's copy, with its own callees and the state table St0e_actor_slot_handlers.
 * The state handler of an interactive stage object.
 * State byte +8: 0 runs the set-up Stg_interactive_object_setup and goes on; 1 starts animation 0 when Stg_interactive_object_available answers nonzero, else animation 2 (speed 0x10) and sets group
 * flag 2; 2 waits until the player is bound to the record (PL_WORK f184) and lets Stg_interactive_object_facing_test end the wait (nonzero: next state; zero: the player is released);
 * 3 waits for Actor_end_check on the player, then puts the player in state 3 with the animation 0x30, clears his word +0xC, calls Pool_apply_flags(0x3FE, 1) and marks the
 * record (flag bits 1); 4 goes on; 5 starts animation 1 and sound 0x103 until group flag 2 comes up; 7 (nonzero Stg_interactive_object_available) acts by the signed bytes +0xD, +0xE and
 * +0xC: kind 0 / 1 Player_post_request, bit 0x80 Moji_start_row_message and scene flag 0x400 + byte +0xC, else Moji_start_row_message / Player_post_request (+0xC = 0x40 or 0x42) and scene flag
 * 0x400 + byte +0xC and the player's animation 0x35, zero: Moji_start_row_message(2, 2, 0, 0); 8 (unless D_80098A58 has bit 0x08000000) animation 2 and sound 0x104 until
 * group flag 2; 6 and 9 step the animation, moving on when the signed byte +0xA7 goes negative; 10 releases the player (Pool_apply_flags(0x3FE, 2), Actor_work_clear,
 * f184 = 0, his flag 2) and clears group flag 2, back to state 1. Every call ends with Hit_queue_test and the effect Nearobj_append_single (0x28) with the group's word at
 * +0x320, cleared afterwards. Ported from st00's MATCHING C (the same locals: the group pointer first, the next state in a byte local, the kind an s8). */
void Stg_interactive_object_state(StgRec *obj, s32 unused) /* the state table St0e_actor_slot_handlers passes a second argument */ {
    StgEffect308 *grp = (StgEffect308 *)((u8 *)obj + 0x308); /* PS1-layout: group flags and effect vector (st00's form) */
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 nextState; /* a byte (or s16): as an s32, 11 differing lines */

    switch (obj->f08) {
    case 0:
        Stg_interactive_object_setup(obj);
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 1:
        if (Stg_interactive_object_available(obj) & 0xFF) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        } else {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0x10);
            grp->f308 |= 2;
        }
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 2:
        if (player->f184 != PS1_A(obj)) {
            break;
        }
        if (Stg_interactive_object_facing_test(obj) & 0xFF) { /* a byte answer: without the mask, 28 differing lines, 1076 B (tools/formlint.py) */
            obj->f08 = obj->f08 + 1;
        } else {
            player->f184 = 0;
        }
        break;
    case 3:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            player->f448 = 0x30;
            STG_SET_BYTE_QUAD(player->f0C, player->f0D, player->f0E, player->f0F, 0, 0, 0, 0);
            Pool_apply_flags(0x3FE, 1);
            nextState = obj->f08 + 1;
            obj->f00 = obj->f00 | 1;
            obj->f06 = obj->f06 | 1;
            obj->f08 = nextState;
        }
        break;
    case 4:
        obj->f08 = obj->f08 + 1;
        break;
    case 5:
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
            Sound_queue_command_at(0x103, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 7:
        if (Stg_interactive_object_available(obj) & 0xFF) { /* a byte answer: without the mask, 23 differing lines, 1076 B (tools/formlint.py) */
            s8 kind = obj->f0D; /* s8: as an s32, 36 differing lines, 1072 B (tools/formlint.py) */

            if (kind == 0) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, (s8)obj->f0E);
            } else if (kind == 1) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, 0);
            } else if (kind & 0x80) {
                s32 amount = ((kind & 0x7F) << 8) | obj->f0E;

                amount = amount * 10;
                Moji_start_row_message(2, 1, amount / 10, 0);
                Sce_flag_set(obj->f0C + 0x400);
            } else if ((s8)obj->f0E == -1) {
                Moji_start_row_message(2, 2, 0, 0);
            } else {
                s32 flagIdx = obj->f0C;

                if (flagIdx == 0x40 || flagIdx == 0x42) {
                    Player_post_request(PS1_A(&obj->pos), 2, 0, 0xC);
                } else {
                    Moji_start_row_message(2, 0, obj->f0E, 0);
                }
                Sce_flag_set(obj->f0C + 0x400);
                player->f448 = 0x35;
            }
        } else {
            Moji_start_row_message(2, 2, 0, 0);
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            Sound_queue_command_at(0x104, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 6:
    case 9:
        if (obj->fA7 < 0) {
            obj->f08 = obj->f08 + 1;
        }
        Actor_anim_tick_b(obj);
        break;
    case 10:
        Pool_apply_flags(0x3FE, 2);
        Actor_work_clear((u8 *)player);
        player->f184 = 0;
        player->f00 = player->f00 | 2;
        grp->f308 &= 0xFFFD;
        obj->f08 = 1;
        break;
    }
    Hit_queue_test((u8 *)obj, 1, 0, 0);
    Nearobj_append_single((u8 *)&obj->pos, 0x28, 0, 0x8000, obj->f01, (u8 *)&grp->f320, 0x04000000, 0, 0x80);
    *(u32 *)&grp->f320 = 0; /* PS1-layout: one word over f320.vx and f320.vy */
}

/* Per-frame handler: fAD = fAC; f15E = 0x4210. When f08 is non-zero, the u16 at 0x308 gets mask 1 set or cleared by Chase_step_toward_player(rec + 0x328, rec).
 * Calls St0e_interactive_object_handlers[f08](rec). Then when f08 is 0: Hit_queue_test(rec, 1, -1, 0x01000000); otherwise Nearobj_append_single(rec + 0x310, the s16 at 0x31E, 0, 0x8000, f01, rec + 0x320, the word at 0x30C, 0, 0).
 * When fAD still equals fAC: Actor_anim_tick_b(rec). Finally the word at 0x320 = 0.
 * Slot 1 of the interactive object's two-entry table St0e_actor_slot_handlers (its slot 0 is this overlay's own handler, not st00's Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *rec, s32 unused) {
    u8 *blk;
    u32 bits;

    rec->prev_anim_id = rec->anim_id;
    blk = (u8 *)rec + 0x308; /* PS1-layout */
    rec->f15E = 0x4210;
    if (rec->f08 != 0) {
        if (Chase_step_toward_player((u8 *)rec + 0x328, (u8 *)rec) != 0) { /* PS1-layout */
            /* matching form: `rec->f308` read twice (cached in a local: 23 differing lines, 280 -> 272 B) */
            bits = rec->f308 | 1;
        } else {
            bits = rec->f308 & 0xFFFE;
        }
        rec->f308 = bits;
    }
    PS1_FN(StgFn, St0e_interactive_object_handlers[rec->f08])(rec);
    if (rec->f08 == 0) {
        Hit_queue_test((u8 *)rec, 1, -1, 0x01000000);
    } else {
        Nearobj_append_single(blk + 8 /* PS1-layout */, *(s16 *)(blk + 0x16 /* PS1-layout */), 0, 0x8000, rec->f01, blk + 0x18 /* PS1-layout */, *(s32 *)(blk + 4 /* PS1-layout */), 0, 0);
    }
    if (rec->prev_anim_id == (u8)rec->anim_id) {
        Actor_anim_tick_b(rec);
    }
    *(u32 *)(blk + 0x18) = 0; /* PS1-layout */
}

/* A timed step handler on f09, the state byte its countdown: 0 calls Stg_interactive_object_setup and animation 0; 1 waits until Player_work f184 holds this
 * record and Stg_interactive_object_facing_test answers nonzero in its low byte (else clears f184); 3 starts text slot 4, animation 1 and sound 0x103, then 4 clears
 * f184 and sets the countdown to 1; 5 counts it down and at 0 sets f08 = 1, f09 = 0, the countdown 0x2D and f30C/f30E = 2/0x48C. Family
 * F164: st00 Stg_interactive_object_talk, st09 Stg_interactive_object_talk, st0e Stg_interactive_object_talk, st13 Stg_interactive_object_talk, st14 Stg_interactive_object_talk, st1a Stg_interactive_object_talk, st1d Stg_interactive_object_talk.
 * Slot 0 of the interactive object's f08 table St0e_interactive_object_handlers: waits to be the player's selection, then shows text slot 4. */
void Stg_interactive_object_talk(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgArea308 *group = (StgArea308 *)((u8 *)rec + 0x308); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a0,s0,0x308 in the delay slot before the switch) and stores the f30C/f30E pair through it in case 5, with no call between */

    switch (rec->f09) {
    case 0:
        Stg_interactive_object_setup(rec);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (Stg_interactive_object_facing_test(rec) & 0xFF) { /* the mask is the original's (andi 0xFF on the s32 answer): without it 11 lines differ, 348 B vs 352 B */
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
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        rec->state = rec->state - 1;
        if (rec->state == 0) { /* reread of the stored state: caching it in a u8 local gives 8 differing lines, 352 -> 348 B (formlint) */
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            PS1_SET_HALF_PAIR(group->f30C, group->f30E, 2, 0x48C);
        }
        break;
    }
}

void Stg_interactive_object_take_damage(StgRec *);
/* Step f09 0: f09++, then falls into step 1: the byte at 0x0A counts down; at 0, f08 = 3 and f09 = 0. Ends with Stg_interactive_object_take_damage(rec).
 * Slot 1 of the interactive object's f08 table St0e_interactive_object_handlers: ticks its countdown and steps on when it runs out; damage through func_80107488. */
void Stg_interactive_object_countdown(StgRec *rec) {
    u8 step = rec->f09;
    /* matching form: u8 `left` (as u32 or s32: 5 differing lines, 112 -> 108 B) */
    u8 left;

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = rec->state - 1;
        rec->state = left;
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

/* Steps on f09, with the u16 at 0x308 as flags:
 * 0: f09++ when the flags have mask 1.
 * 1, 3, 5: when Stg_interactive_object_spawn_ahead(arg0) is non-zero: state = 4, f09++.
 * 2, 4, 6: state counts down; at 0, f09++.
 * 7: f08 = 1, f09 = 0, state = 0x1E.
 * Ends with Stg_interactive_object_take_damage(arg0).
 * Slot 3 of the interactive object's f08 table St0e_interactive_object_handlers: once group flag 1 of +0x308 is set it tries a spawn (Stg_interactive_object_spawn_ahead) on each update; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_spawn_three(StgRec *r) {
    /* Widening the state temporary gives 9 differing lines (220 to 212 B). */
    u8 remaining;
    u16 *flags = &r->f308;

    switch (r->f09) {
    case 0:
        if (*flags & 1) {
            r->f09++;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* Removing the return-value mask gives 10 differing lines (220 to 216 B). */
        if (Stg_interactive_object_spawn_ahead(r) & 0xFF) {
            r->state = 4;
            r->f09++;
        }
        break;
    case 2:
    case 4:
    case 6:
        remaining = r->state - 1;
        r->state = remaining;
        if (remaining == 0) {
            r->f09++;
        }
        break;
    case 7:
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0x1E;
        break;
    }
    Stg_interactive_object_take_damage(r);
}

/* When Pool_take_small_effect() returns a record: its kind = 5, f2 = 0x80, f3 = 0, the position at its f38 = the position at rec + 0x310; then Stage_pickup_drop_first(rec, &rec->pos) and Pool_defer_class20_free(rec).
 * Slot 4 of the interactive object's f08 table St0e_interactive_object_handlers; Stg_interactive_object_take_damage selects it when f6E <= 0 after a hit. */
void Stg_interactive_object_destroy(StgRec *rec) {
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

/* Calls Pool_defer_class20_free(rec). */
void St0e_defer_record_3C0_free_1D00(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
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
/* Copies the position at rec + 0x180 to rec + 0xC4 and the player's pos to the player's fC4, then calls Actor_probe_target_direction(rec, player, {2, 9, 4}, out). Returns 0 when the result has mask 0x10, else 1. */
s32 Stg_interactive_object_facing_test(StgRec *rec) {
    s32 out[4];
    s16 req[3];

    ((StgProbeRec *)rec)->probe = rec->f180[0];
    ((PL_WORK *)Player_work)->fC4 = ((PL_WORK *)Player_work)->pos;
    req[0] = 2;
    req[1] = 9;
    req[2] = 4;
    if (Actor_probe_target_direction((u8 *)rec, Player_work, req, out) & 0x10) {
        return 0;
    }
    return 1;
}

/* The word of f320 (vx and vy): its low 24 bits are the amount. When the amount is non-zero and the word has mask 0x38000000: fB2 = f6E; f6E -= amount; f30A = 0xA;
 * when f6E is then 0 or below: f08 = 4, f09 = 0. f15E = 0x7FFF.
 * Called each frame by Stg_interactive_object_countdown and by slot 3 of the interactive object's f08 table St0e_interactive_object_handlers; at f6E <= 0 it selects slot 4. */
void Stg_interactive_object_take_damage(StgRec *rec) {
    u32 amount;
    u32 word;

    word = *(u32 *)&rec->f320; /* vx and vy as one word */
    amount = word & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((amount != 0) && (word & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= amount;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* Writes to dst the vector (px, py, -pz) rotated about Y by angle with RotMatrixY and ApplyMatrixSV; when pz is negative, pz and px are negated and 0x800 is added to the angle first. Returns dst.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
void *Stg_turn_offset_by_heading(void *dst, s32 angle, s16 pz, s16 py, s32 px) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 vz;
    s16 vx;
    s32 rot;

    rot = angle;
    vz = pz;
    vx = px;
    if (pz < 0) {
        vz = -pz;
        vx = -px;
        rot += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(rot, (MATRIX *)mtx);
    in.x = vx;
    in.y = py;
    in.z = -vz;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)dst = out;
    return dst;
}

/* Takes a record from Pool_take_class60_actor and, when there is one, sets it up as kind 6 (flag 3) at
 * rec's position raised by 0x3C (fix = pos << 16), with f64 = rec's f56, f9C = 0x20 and
 * fA0 = 0x10. rec's pos and fix are then restored from pos2/fix2 before
 * Sound_queue_command_at(0xB2, &rec->pos). Returns 1 when a record was taken, else 0.
 * Called by slot 3 of the interactive object's f08 table once per spawn; returns whether a record was taken. */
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

/* Copies pos to pos2, f1C to f34, f20 to fix2.y, f24 to fix2.z, f28 to f40 and rot to rot2; f15E = 0x4200; calls St0e_cardon_scene_actor_handlers[f08](rec, f24, f28). */
void St0e_run_cardon_scene_actor(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    s32 saved_x;
    s32 saved_y_or_colour;
    s32 saved_z;
    s32 saved_word;
    u32 idx;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    saved_x = rec->f1C;
    saved_y_or_colour = (s32)rec->f20;
    saved_z = (s32)rec->f24;
    saved_word = (s32)rec->f28;
    rec->f34 = saved_x;
    ((StgMove *)rec)->fix2.y = saved_y_or_colour;
    ((StgMove *)rec)->fix2.z = saved_z;
    rec->f40 = saved_word;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    idx = rec->f08;
    saved_y_or_colour = 0x4200;
    rec->f15E = saved_y_or_colour;
    PS1_FN(StgFn3, St0e_cardon_scene_actor_handlers[idx])(rec, saved_z, saved_word);
}

/* Declared without a prototype: St0e_init_scene_actor passes only the record, as the asm does (a1/a2 are left as they are), and St0e_step_cardon_scene_actor
 * never reads arg1 or arg2 (user ruling 2026-11-01). */
void St0e_step_cardon_scene_actor();
/* Slot 0 of St0e_cardon_scene_actor_handlers sets up the Cardon scene actor. Clear motion, seed hit points from the actor's kind record,
 * set the initial tint and trigger pointers, start animation 0, and run the first scene step. */
void St0e_init_scene_actor(StgRec *actor, s32 unused1, s32 unused2) {
    s32 hit_points;

    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* f15E is set again below */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f08 = 1;
    actor->f15E = 0x4210;
    actor->f74 = 1;
    actor->f78 = PS1_A(St0e_scene_actor_ground_probe_vector);
    actor->f10 = PS1_A(St0e_scene_actor_ground_probe_vector);
    actor->anim_id = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->vel_y = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->accel_y = 0x30;
    St0e_step_cardon_scene_actor(actor);
}

/* Per-frame handler. When pos.x is above 0: a record from Pool_take_small_effect() gets flag = 5, kind = 0x80, f3 = 0x40 and the 8 bytes at f180[1]; Stg_fx_spawn_radial_burst(0, 1, 2, f180 + 1), (0, 2, 2, ...) and (0, 3, 4, ...);
 * a record from Pool_take_class60_actor() gets flag = 1, kind = 0x2A, byte 3 = 1, the 8 bytes at 0x14 and byte 0x0C = 3; Contact_clear_carry_links(arg0); f08 = 2; returns.
 * Otherwise, when the scene flag 0x60C is set: if f09 is 0, Actor_move_by_heading(arg0, f44, f46, 0), f46 += f4E, Contact_move_actor(arg0); when Record_height_probe(arg0) minus the s16 at 0x2E is below 0x10: pos.y = that height, f20 = it << 16, f74 = 0, f09 = 1, Sound_queue_command_at(0x187, &pos);
 * if f09 is not 0, Actor_move_by_heading(arg0, f44, f46, 0) and Contact_move_actor(arg0).
 * Then Actor_anim_tick_b(arg0); f78 = the address of St0e_scene_actor_trigger_probe_vector; Stage_trigger_test(arg0); f78 = the address of St0e_scene_actor_ground_probe_vector; Hit_queue_test(arg0, 1, 0, 0).
 * When f09 is not 0: when Record_height_probe(arg0) differs from the s16 at 0x2E, f46 += 0xC (once per call, not a loop); else, if f46 is non-zero, Sound_queue_command_at(0x187, &pos) and f46 = 0.
 * Switch on state, with pl = the player (Player_work):
 * 0: when pl f184 is rec: pl f184 = 0, state = 2.
 * 1: when Actor_end_check(pl) is non-zero: pl kind = 3, pl f09 = 0, state++.
 * 2: when D_80098A58 does not have mask 0x08000000: Moji_start_stage_message(0, 0x1A), state = 3.
 * 3: when D_80098A58 does not have mask 0x08000000: pl f184 = 0, state = 0. */
void St0e_step_cardon_scene_actor(StgRec *rec, s32 unused1, s32 unused2) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 ground;
    StgFx *fx;
    u8 *obj;
    void *at;

    if (rec->pos.x > 0) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            ((ObjHdr *)fx)->flag = 5;
            ((ObjHdr *)fx)->kind = 0x80;
            fx->f3 = 0x40;
            *(Bytes8 *)&fx->pos = *(Bytes8 *)&rec->f180[1];
        }
        at = (u8 *)&rec->f180[1];
        Stg_fx_spawn_radial_burst(0, 1, 2, at);
        Stg_fx_spawn_radial_burst(0, 2, 2, at);
        Stg_fx_spawn_radial_burst(0, 3, 4, at);
        obj = Pool_take_class60_actor();
        if (obj != NULL) {
            ((ObjHdr *)obj)->flag = 1;
            ((ObjHdr *)obj)->kind = 0x2A;
            obj[3] = 1; /* PS1-layout */
            *(Bytes8 *)(obj + 0x14) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
            obj[0xC] = 3; /* PS1-layout */
        }
        Contact_clear_carry_links((s32)PS1_A(rec));
        rec->f08 = 2;
        return;
    }
    if (Sce_flag_test(0x60C) != 0) {
        if (rec->f09 == 0) {
            Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
            rec->vel_y = rec->vel_y + rec->accel_y;
            Contact_move_actor((u8 *)rec);
            ground = Record_height_probe((u8 *)rec);
            if ((ground - ((StgMove *)rec)->pos2.y) < 0x10) {
                rec->pos.y = ground;
                rec->f20 = (u32)ground << 0x10;
                rec->f74 = 0;
                rec->f09 = 1;
                Sound_queue_command_at(0x187, &rec->pos);
            }
        } else {
            Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
            Contact_move_actor((u8 *)rec);
        }
    }
    Actor_anim_tick_b(rec);
    rec->f78 = PS1_A(St0e_scene_actor_trigger_probe_vector);
    Stage_trigger_test((u8 *)rec);
    rec->f78 = PS1_A(St0e_scene_actor_ground_probe_vector);
    Hit_queue_test((u8 *)rec, 1, 0, 0);
    if (rec->f09 != 0) {
        if (Record_height_probe((u8 *)rec) != ((StgMove *)rec)->pos2.y) {
            rec->vel_y = rec->vel_y + 0xC;
        } else if (rec->vel_y != 0) {
            Sound_queue_command_at(0x187, &rec->pos);
            rec->vel_y = 0;
        }
    }
    switch (rec->state) {
    case 0:
        if (pl->f184 == PS1_A(rec)) {
            pl->f184 = 0;
            rec->state = 2;
        }
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            rec->state = rec->state + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x1A);
            rec->state = 3;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f184 = 0;
            rec->state = 0;
        }
        break;
    }
}

/* When D_800B5334 is the address of arg0, D_800B5334 = 0. Then Pool_defer_class20_free(arg0). */
void St0e_free_actor_drop_selection(StgRec *h, s32 unused1, s32 unused2) {
    if (D_800B5334 == PS1_A((u8 *)h)) {
        D_800B5334 = 0;
    }
    Pool_defer_class20_free((u8 *)h);
}

/* Per-frame handler: the position at 0x2C = pos; fix2 = fix; rot2 = rot; f15E = 0x4210; f1DA = rand(). When f03 is 2 and f08 is non-zero: f00 |= 2.
 * Calls St0e_variant_actor_state_handlers[f08](rec). When f03 is 2: for non-zero f08, the byte at 0x67 selects Sound_queue_command_at(0x190, &pos) (when it is non-zero and the byte at 0x64 is 0, then it is set to 0) or Sound_queue_command_at(0x191, &pos) (when it is 0 and the byte at 0x64 is above 0, then it is set to 1);
 * and when f15E has mask 0x8000 and the byte at 0x66 is 0: f00 &= 0xFD. Then, when the word at 0x350 has any bit of PSX_TAG_ADDR_MASK: f15E = 0x7FFF. The word at 0x350 = 0 at the end. */
void Stg_actor_variant_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    s8 *colour_bytes;
    StgTail348 *actor_tail;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    actor_tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: tail view at +0x348, word at tail +8 */
    rec->f1DA = rand();
    colour_bytes = (s8 *)rec + 0x64; /* PS1-layout: byte view at +0x64 */
    /* Caching all three f08 reads gives 27 differing lines (472 to 464 B). Reload after dispatch. */
    if (rec->f03 == 2 && rec->f08 != 0) {
        rec->f00 |= 2;
    }
    PS1_FN(StgFn, St0e_variant_actor_state_handlers[rec->f08])(rec);
    if (rec->f03 == 2) {
        if (rec->f08 != 0) {
            if (colour_bytes[3] != 0 && colour_bytes[0] == 0) { /* PS1-layout: record +0x67: a byte inside f66; record +0x64: the byte at the start of f64 */
                Sound_queue_command_at(0x190, &((StgMove *)rec)->pos);
                colour_bytes[3] = 0; /* PS1-layout: record +0x67: a byte inside f66 */
            }
            if (colour_bytes[3] == 0 && colour_bytes[0] > 0) { /* PS1-layout: record +0x67: a byte inside f66; record +0x64: the byte at the start of f64 */
                Sound_queue_command_at(0x191, &((StgMove *)rec)->pos);
                colour_bytes[3] = 1; /* PS1-layout: record +0x67: a byte inside f66 */
            }
            if (((s16)rec->f15E & 0x8000) && (colour_bytes[2] == 0)) { /* PS1-layout: record +0x66: the byte at the start of f66 */
                rec->f00 &= 0xFD;
            }
        }
        if (rec->f03 == 2 && (*(u32 *)((u8 *)actor_tail + 8) & PSX_TAG_ADDR_MASK)) { /* PS1-layout: record +0x350: a word over f350 and f352 */
            rec->f15E = 0x7FFF;
        }
    }
    STG_SET_HALF_PAIR(actor_tail->f8, actor_tail->fA, 0, 0);
}

extern u32 D_80098844;
extern u8 St0e_variant_actor_ground_probe_vector[];
void Stg_actor_variant_step(StgRec *);
void Actor_reset_13_joint_scales(u8 *);
/* Initializes actor motion and reads hit flags and life from its descriptor.
 * Selects the variant speed and animation, clears pending damage and starts its tick. */
/* FAKEMATCH(D7, edited body): holds the hit member address across Actor_anim_select_yaw_pose for the damage store (D7, 2026-10-26). The descriptor byte 0xB store is written ahead of the f1DC..fCA stores (Carry Q1, user 2026-11-11: the asm loads it first, and that load through the descriptor table cannot move above the may-alias byte stores through actor). */
void Stg_actor_variant_init(StgRec *actor) {
    StgVariantHit *hit;
    s32 type_life;

    Actor_reset_13_joint_scales((u8 *)actor);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x01000100;
    STG_SET_SCALEZ_COLOUR(actor, 0x100, 0);
    actor->f78 = (s32)PS1_A(St0e_variant_actor_ground_probe_vector);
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
    Stg_actor_variant_step(actor);
}

extern u32 St0e_variant_actor_modes[];
void Stg_actor_ground_follow(StgRec *rec);

/* Per-tick update of a record that takes hits (the kind is unknown): counts f1DD and f1D8 down, applies the damage in the word at +0x350 to f6E
 * (f09 = 7 at 0 or less, else hit sound and f09 / animation by f1D8), otherwise picks f09 and the state from f80 and Bearing_in_opposed_windows_vec, then runs
 * St0e_variant_actor_modes[f09], plays sound 0x159 / 0x15A for fA6 mask 0x04 / 0x08 and emits the packets (Nearobj_append_single, Shadow_queue_actor).
 * Slot 1 of the actor variant's state table (St0e_variant_actor_state_handlers), after Stg_actor_variant_init: the per-frame step. */
void Stg_actor_variant_step(StgRec *rec) {
    u8 *tail = (u8 *)rec + 0x348; /* PS1-layout */
    St0eRecC4 *flags = (St0eRecC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the region at 0xC4 */
    St0eRec1D8 *cnt = (St0eRec1D8 *)((u8 *)rec + 0x1D8); /* PS1-layout: the region at 0x1D8 */
    StgBytes64 *bytes64 = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s16 offset[4];
    VECTOR rotated;
    u32 dmg;
    s32 ang;
    u8 st; /* narrow: widening it to s32 or u32 changes 16 lines and shrinks the function from 2324 to 2316 bytes (formlint) */

    rec->fCA &= 0xF7;
    if (Chase_step_toward_player((u8 *)rec + 0x368, (u8 *)rec) != 0) { /* PS1-layout */
        rec->fCA |= 8;
    }
    if (rec->f1DD != 0) {
        rec->f1DD = rec->f1DD - 1;
    }
    if ((u16)rec->f1D8 != 0) { /* unsigned halfword (lhu) */
        rec->f1D8 = (u16)rec->f1D8 - 1;
    }
    dmg = *(u32 *)((u8 *)rec + 0x350) & PSX_TAG_ADDR_MASK; /* PS1-layout: a word over f350 and f352 */
    if (dmg != 0) {
        if (rec->f09 == 1) {
            rec->f1DC = rec->f1DC + 1;
        }
        rec->fB2 = rec->f6E;
        rec->f6E = rec->f6E - dmg;
        rec->f1D8 = (u16)rec->f1D8 + dmg;
        if (rec->f6E <= 0) {
            rec->f09 = 7;
            rec->fCA &= 0xFD;
        } else {
            rec->f15E = 0x7FFF;
            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (*(u32 *)((u8 *)rec + 0x350) /* PS1-layout: a word over f350 and f352 */ & 0x20000000)) {
                if (rec->f09 != 5) {
                    Sound_queue_command_at(0xA2, &rec->pos);
                    flags->fCA = (flags->fCA | 0x10) & 0xDF;
                    cnt->stagger_damage = 0;
                    cnt->hit_count = 0;
                    cnt->hit_window = 0x1E;
                    rec->f09 = 6;
                    ang = Bearing_turn_quadrant(&rec->pos, tail + 0x10 /* PS1-layout */, rec->f56, 0);
                    rec->vel_x = 0xC0;
                    rec->vel_y = -0xC0;
                    flags->fCA &= 0xFD;
                    rec->f56 = (ang + 0x800) & 0xFFF;
                    if (!(ang & 0xFFFF0000)) {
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
                    if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) == 0 && rec->f09 != 8) {
                        rec->f09 = 6;
                        rec->state = 4;
                        Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f382);
                        rec->anim_id = 0xD;
                        Actor_anim_select_yaw_pose((u8 *)rec, 0xD, 0);
                    }
                }
            }
        }
    } else if (st = rec->f09, !(st >= 2 && st < 4) && !(st >= 4 && st < 6) && !(rec->fCA & 0x10) && st != 8) { /* Matching form: a u8 copy of f09 with range tests ((u32)(st - 2) < 2 adds a mask) */
        if (rec->f386 != 0) {
            rec->f386 = rec->f386 - 1;
        }
        if (rec->fCA & 8) {
            if (rec->f09 != 1) {
                if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                    if ((u32)rec->f80 > 0x80000U) {
                        rec->f09 = 1;
                        rec->state = 0;
                    } else {
                        if ((u32)rec->f80 <= 0x1E847U && rec->f386 == 0) {
                            if (rec->f03 != 2) {
                                rec->f09 = 3;
                                rec->state = 0;
                            } else {
                                rec->f09 = 3;
                                rec->state = 5;
                                bytes64->blue = 0;
                                bytes64->green = 0;
                                bytes64->red = 0;
                            }
                            *(s16 *)(tail + 0x3A) = 0x80; /* PS1-layout */
                        } else {
                            rec->f09 = 0;
                            rec->state = 6;
                            if (!(flags->fCA & 0x80)) {
                                flags->fCB = 0;
                                flags->fCA = flags->fCA | 0x80;
                            }
                            *(s16 *)(tail + 0x3A) = 0x10; /* PS1-layout */
                            if (rec->f03 != 2 && !(flags->fCA & 1)) {
                                rec->f09 = 4;
                                rec->anim_id = 5;
                                flags->fCA = (flags->fCA | 3) & 0x7F;
                                Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0); /* fAC read back after its store, as the original does: caching it in a local changes 21 lines and shrinks the function from 2324 to 2320 bytes (formlint) */
                            }
                        }
                    }
                } else {
                    rec->f09 = 0;
                    rec->state = 6;
                    if (!(rec->fCA & 0x80)) {
                        rec->fCB = 0;
                        rec->fCA = rec->fCA | 0x80;
                    }
                    rec->f382 = 0x10;
                    if ((u32)rec->f80 <= 0x1E847U) {
                        if (rec->f386 == 0) {
                            if (rec->f03 != 2) {
                                rec->f09 = 3;
                                rec->state = 0;
                            } else {
                                rec->f09 = 3;
                                rec->state = 5;
                                bytes64->blue = 0;
                                bytes64->green = 0;
                                bytes64->red = 0;
                            }
                            flags->fCA = flags->fCA & 0x7F;
                            *(s16 *)(tail + 0x3A) = 0x80; /* PS1-layout */
                        }
                    }
                }
            }
            if ((*(u32 *)((u8 *)rec + 8) & 0xFFFF00) == 0x60000 && (u8)rec->anim_id != 1) { /* PS1-layout: a word over f08..f0B */
                rec->anim_id = 1;
                Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
            }
        } else if (rec->f09 == 0) {
            if (rec->state == 6) {
                rec->vel_x = 0x50;
                rec->state = 0;
                rec->f0F = 0;
                rec->f385 = 0x78;
                rec->f384 = 0;
                rec->fCA = rec->fCA & 0x7E;
            }
        }
    }
    PS1_FN(StgFn, St0e_variant_actor_modes[rec->f09])(rec);
    if (*(u8 *)&rec->fA6 & 4) {
        Sound_queue_command_at(0x159, &rec->pos);
    } else if (*(u8 *)&rec->fA6 & 8) {
        Sound_queue_command_at(0x15A, &rec->pos);
    }
    st = rec->f09; /* Matching form: u8 copy and range test, as above */
    if (!(st >= 5 && st < 7) && st != 7) {
        Stg_actor_ground_follow(rec);
    }
    if (rec->f03 == 2) {
        if (((s16)rec->f15E & 0x8000) && bytes64->blue == 0) { /* PS1-layout */
            rec->f00 &= 0xFD;
        }
        if (!(rec->f00 & 2)) { /* Matching form: the copy and the call are written in each arm (the arms differ in the last argument only) */
            *(StgPos *)tail = *(StgPos *)&rec->f180[0]; /* PS1-layout */
            Nearobj_append_single(tail, 0x50, 0, 0x8000, rec->f01, tail + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) | 0x04080000, 0x800000, 0x80); /* PS1-layout */
        } else {
            *(StgPos *)tail = *(StgPos *)&rec->f180[0]; /* PS1-layout */
            Nearobj_append_single(tail, 0x50, 0, 0x8000, rec->f01, tail + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) | 0x04080000, 0x800000, 0); /* PS1-layout */
        }
    } else {
        *(StgPos *)tail = *(StgPos *)&rec->f180[0]; /* PS1-layout */
        Nearobj_append_single(tail, 0x50, 0, 0x8000, rec->f01, tail + 8 /* PS1-layout */, *(s8 *)((u8 *)rec + 0x73) | 0x04080000, 0x800000, 0); /* PS1-layout */
    }
    if (flags->fCA & 2) {
        offset[0] = 0;
        offset[1] = 0x4D0;
        offset[2] = -0x20;
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x228), (SVECTOR *)offset, &rotated); /* PS1-layout */
        *(s16 *)tail = rec->f180[2].vx + rotated.vx; /* PS1-layout */
        *(s16 *)(tail + 2) = rec->f180[2].vy + rotated.vy; /* PS1-layout */
        *(s16 *)(tail + 4) = rec->f180[2].vz + rotated.vz; /* PS1-layout */
        Nearobj_append_single(tail, 0x28, 0, 0x8000, rec->f01, tail + 0x18 /* PS1-layout */, flags->fC8 | 0x05080000, 0, 0x80); /* PS1-layout */
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x268), (SVECTOR *)offset, &rotated); /* PS1-layout */
        *(s16 *)tail = rec->f180[4].vx + rotated.vx; /* PS1-layout */
        *(s16 *)(tail + 2) = rec->f180[4].vy + rotated.vy; /* PS1-layout */
        *(s16 *)(tail + 4) = rec->f180[4].vz + rotated.vz; /* PS1-layout */
        Nearobj_append_single(tail, 0x28, 0, 0x8000, rec->f01, tail + 0x18 /* PS1-layout */, flags->fC8 | 0x05080000, 0, 0x80); /* PS1-layout */
    }
    if (rec->f03 != 2 && (rec->f00 & 2)) {
        Shadow_queue_actor((u8 *)rec, 0xA0, 0x200, 0);
    }
}

/* State 2 of the actor variant's table (slot 0 Stg_actor_variant_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_variant_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When f80 is at most 0x80000 or the u16 Game_stage is 0x21D: f08 = 1, f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose(rec, 6, 0), fCA |= 0x40; otherwise Actor_anim_tick_b(rec).
 * When f03 is 2: f15E = -0x8000 and the bytes at 0x64, 0x65 and 0x66 = 0. */
void Stg_actor_variant_wait_player_near(StgRec *rec) {
    St0eColour64 *colour_bytes;

    colour_bytes = &((St0eColourRec *)rec)->colour;
    if (((u32)rec->f80 <= 0x80000U) || (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) /* one lhu over the stage and the area */ == STAGE_AREA(STAGE_SUB_CITY, 2))) {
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
        colour_bytes->b = 0;
        colour_bytes->g = 0;
        colour_bytes->r = 0;
    }
}

/* Calls St0e_patrol_states[state](rec). When f03 is 2: f15E is built from the three bytes at 0x64..0x66 (each masked with 0x1F; the first shifted left by 0, the second by 5, the third by 10);
 * the first two bytes then drop by 4 each, and when the first goes negative both are set to 0 and f15E gets mask 0x8000. When f15E has mask 0x8000 the third byte decrements, stopping at 0. */
void Stg_actor_patrol_step(StgRec *rec) {
    St0eColour64 *c = (St0eColour64 *)((u8 *)rec + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 r, g, b;

    PS1_FN(StgFn, St0e_patrol_states[rec->state])(rec);
    if (rec->f03 == 2) {
        r = c->r & 0x1F;
        g = c->g & 0x1F;
        b = c->b & 0x1F;
        rec->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        c->r -= 4;
        c->g -= 4;
        if ((s8)c->r < 0) {
            c->r = 0;
            c->g = 0;
            rec->f15E |= 0x8000;
        }
        if ((s16)rec->f15E & 0x8000) {
            c->b--;
            if ((s8)c->b < 0) {
                c->b = 0;
            }
        }
    }
}

/* When fC4 has any of mask 0xF00: f380 = (f56 + 0x800) & 0xFFF; state = 5; fAC = 0xE when f56 is above f380, else 0xD; Actor_anim_select_yaw_pose(rec, fAC, 0); Stg_actor_patrol_turn_back(rec); returns.
 * Otherwise Actor_move_by_heading(rec, f44, 0, 0), then the byte f385 is a timer: when non-zero it decrements. When it is 0 and fA6 is 1: when f1DA mask 0x01 is clear, the byte at 0x384 is incremented if f0F is 0, and when it is not 1, f385 = 0x78, f0F = 0 and the function returns.
 * Then, when fA6 is 1 and the function did not return: state = 3; f0D = -0x80; f0E = 0; f0F = 3; the position at 0x378 = pos; f385 = 0xA; the byte at 0x384 = 0; f380 = f56. */
void Stg_actor_patrol_walk(StgRec *rec) {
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
        Stg_actor_patrol_turn_back(rec);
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

/* Turns f56 by 0x40 per call, then masks it with 0xFFF: when f0E is 0, f56 decreases until it equals (f380 - 0x400) & 0xFFF; otherwise it increases until it equals (f380 + 0x400) & 0xFFF.
 * On reaching that value: state = 2 and f385 = 5. */
void Stg_actor_reaction_turn_quarter(StgRec *rec) {
    s16 next;

    if ((s8) rec->f0E == 0) {
        /* matching form: `rec->f380` read twice (cached in a local: 5 differing lines, same size) */
        if (rec->f56 == ((rec->f380 - 0x400) & 0xFFF)) {
            goto arrived;
        }
        next = rec->f56 - 0x40;
        goto store;
    }
    if (rec->f56 != ((rec->f380 + 0x400) & 0xFFF)) {
        goto store_up;
    }
arrived:
    rec->state = 2;
    rec->f385 = 5;
    goto masked;
store_up:
    next = rec->f56 + 0x40;
store:
    rec->f56 = next;
masked:
    rec->f56 &= 0xFFF;
}

/* The byte f385 counts down. At 0: f44 = 0x50, f385 = 0x78, state = 0, fAC = 1, fCA &= 0xFE, Actor_anim_select_yaw_pose(rec, 1, 0). */
void Stg_actor_patrol_resume_walk(StgRec *rec) {
    s32 timer;

    timer = *(u8 *)&rec->f385 - 1;
    *(u8 *)&rec->f385 = timer;
    /* low-byte zero test kept: a direct byte test emits andi 0xFF instead of the original sll 24, and a full-width test would lose the wraparound */
    if (((u32)timer << 0x18) == 0) {
        rec->vel_x = 0x50;
        *(u8 *)&rec->f385 = 0x78;
        rec->state = 0;
        rec->anim_id = 1;
        rec->fCA = rec->fCA & 0xFE;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    }
}

/* State 3 of the foe's patrol table (slot 3 of St0e_patrol_states).
 * state = 1; f385 = 0xA. When f1DA has mask 1: f0E = 0, fAC = 0xD; otherwise f0E = 1, fAC = 0xE. Actor_anim_select_yaw_pose(rec, fAC, 0). */
void Stg_actor_patrol_look_start(StgRec *rec) {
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

/* Slot 4 of the patrol actor's state table St0e_patrol_states (after Stg_actor_patrol_look_start, which sets f385 = 0xA):
 * When f385 is 0: state = 1. Otherwise f385 decrements. */
void Stg_actor_patrol_wait_timer(StgRec *rec) {
    if (rec->f385 == 0) {
        rec->state = 1;
        return;
    }
    rec->f385--;
}

/* The same function as st09's Stg_actor_patrol_turn_back (identical asm: tools/families.py). */
void Stg_actor_patrol_turn_back(StgRec *r) {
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
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
    } else {
        if (target >= heading) { /* the store sits in each arm: a shared temporary takes another register */
            r->f56 = heading + 0x80;
        } else {
            r->f56 = heading - 0x80;
        }
    }
    r->f56 = (u16)r->f56 & 0xFFF;
}

/* Turns f56 toward the player position Player_work_pos (Bearing_step_yaw, with f382) and moves by f44 (Actor_move_by_heading). When f03 is 2, f09 is 0 and
 * the state is 6 (the word at +0x08 masked 0xFFFF00) it does so for up to 0xB4 calls, counting in fCB, then clears the counter and the
 * state, sets f09 to 1 and clears mask 0x80 of fCA. Called by Stg_actor_update_fade. Family F301: st09 Stg_chase_player_timed, st0e Stg_chase_player_timed,
 * st14 Stg_chase_player_timed, st1d Stg_chase_player_timed_b and func_8010E278. */
/* FAKEMATCH(ps1-split, edited body): the mode test reads f08..f0B as one word through PS1_GET_BYTE_QUAD_WORD (a cast word read over byte fields, refused 2026-11-03; R1, user 2026-11-19); the tail pointer is the typed D7 R1 form (one use, read before the first call of the last path; allowed 2026-11-11, no class); functest st0e_Stg_chase_player_timed */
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

/* An object-loop step: runs the record's per-state handler St0e_approach_states[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read.
 * The same function as st13's Stg_state_tint_step (identical asm: tools/families.py). */
void Stg_state_tint_step(StgRec *obj) {
    u8 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, St0e_approach_states[obj->state])(obj);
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
            if ((s8)ramp[2] >= 0x10) {
                obj->f15E = tint & 0x7FFF;
                ramp[2] = 0x10; /* PS1-layout */
                /* PS1-layout: channels +0x64, +0x65 */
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

/* State 0 of the foe's approach table (slot 0 of St0e_approach_states).
 * fAC = 0; Actor_anim_select_yaw_pose(rec, 0, 0); f385 = 0xA; f1DE = 0x5A; state = 1; f387 = 1. */
void Stg_actor_approach_start(StgRec *rec) {
    rec->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f385 = 0xA;
    rec->f1DE = 0x5A;
    rec->state = 1;
    rec->f387 = 1;
}

/* f387 = 1. While f385 is non-zero it decrements and f56 = (f56 + Bearing_step_yaw(&pos, &player pos, f56, 0x80)) & 0xFFF; returns.
 * At 0: fAC = 2; Actor_anim_select_yaw_pose(rec, 2, 0); when f03 is 2: f387 = 7 and the bytes at 0x64, 0x65 and 0x66 = 0. Then f44 = 0x1E0; state = 2; f382 = 0x10. */
void Stg_actor_approach_aim(StgRec *rec) {
    s8 t;

    rec->f387 = 1;
    t = rec->f385;
    if (t != 0) {
        rec->f385 = --t;
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, 0x80)) & 0xFFF;
        return;
    }
    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    if (rec->f03 == 2) {
        rec->f387 = 7;
        ((St0eColourRec *)rec)->colour.r = 0;
        ((St0eColourRec *)rec)->colour.g = 0;
        ((St0eColourRec *)rec)->colour.b = 0;
    }
    rec->vel_x = 0x1E0;
    rec->state = 2;
    rec->f382 = 0x10;
}

/* Here, not in st0e_decls.h: st14 includes that header and its own copy takes StgRec *. */
void Stg_actor_update_fade(u8 *);

/* When Bearing_in_opposed_windows_vec(the position at 0x1C, f56, 0x400, Player_work_fix, D_800B5206[0], 0x400) is 0 or f1DE is 0:
 * if f03 is 2 and f1DE is 0: f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose(rec, 6, 0), fCA |= 0x40; returns.
 * Otherwise state = 3, f385 = 0x14, the byte at 0xCB = 0, fCA |= 0x80, Stg_actor_approach_give_up(rec); returns.
 * Else f1DE decrements; when f80, compared unsigned, is at most 0x1387F: fAC = 4, f09 = 2, fCA |= 2, Actor_anim_select_yaw_pose(rec, 4, 0), Sound_queue_command_at(0x15B, &pos), the s16 at 0xC8 = byte 0xC of the record D_80098844[f02] points to, Stg_actor_update_fade(rec).
 * Otherwise Stg_chase_player_timed(rec). */
void Stg_actor_approach_chase(StgRec *rec) {
    /* NEEDED: rec->f1DE is read twice; cached in a local it is 26 differing lines */
    if ((Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)Player_work_fix, D_800B5206[0], 0x400) == 0) || (rec->f1DE == 0)) {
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
        Stg_actor_approach_give_up(rec);
        return;
    }
    rec->f1DE--;
    if ((u32)rec->f80 <= 0x1387F) {
        rec->anim_id = 4;
        rec->f09 = 2;
        rec->fCA |= 2;
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Sound_queue_command_at(0x15B, &rec->pos);
        rec->fC8 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC];
        Stg_actor_update_fade((u8 *)rec);
        return;
    }
    Stg_chase_player_timed(rec);
}

/* When fC4 has any of mask 0xF00: f44 = 0x50, state = 5, f09 = 0, f380 = (f56 + 0x800) & 0xFFF, fAC = 0xE when f380 is below f56 else 0xD, Actor_anim_select_yaw_pose(rec, fAC, 0), Stg_actor_patrol_turn_back(rec); returns.
 * Otherwise, while f385 is non-zero: Actor_move_by_heading(rec, f44, 0, 0) and f385 decrements. When f385 is 0 and fA6 is not 1: Actor_move_by_heading(rec, f44, 0, 0). When fA6 is 1: f09 = 0, f44 = 0x50. */
void Stg_actor_approach_give_up(StgRec *rec) {
    if (rec->fC4 & 0xF00) {
        rec->vel_x = 0x50;
        rec->state = 5;
        rec->f09 = 0;
        rec->f380 = (rec->f56 + 0x800) & 0xFFF; /* NEEDED: rec->f56 is read twice; cached in a local it is 11 differing lines, 244 -> 248 B */
        if (rec->f380 < rec->f56) {
            rec->anim_id = 0xE;
        } else {
            rec->anim_id = 0xD;
        }
        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        Stg_actor_patrol_turn_back((void *)rec); /* void *: the copies in other overlays declare this callee with a StgRec * or a u8 * parameter */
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
    rec->vel_x = 0x50;
}

/* While f385 is non-zero it decrements. At 0: f09 = 0; f44 = 0x50. */
void Stg_actor_approach_return_after_wait(StgRec *rec) {
    if (rec->f385 != 0) {
        rec->f385--;
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x50;
}

/* Per-frame update: runs Stg_chase_player_timed while fA6 == 0 (f382 = 0x20). In f03 state 2
 * it packs the bytes +0x64..+0x66 into the 5:5:5 colour f15E and steps the
 * fade (bit 15 set until +0x66 reaches 0x10). On fA7 == -1, state 2 sets
 * f09 = 8 and state 0; others reset f09/f44, +0x382/+0x386 and fCA/fCB. */
void Stg_actor_update_fade(u8 *actor) {
    StgRec *rec = (StgRec *)actor;
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    St0eRec348 *group = (St0eRec348 *)((u8 *)rec + 0x348); /* PS1-layout: the regions from 0x348 */
    St0eRecC4 *flags = (St0eRecC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the region at 0xC4 */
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
            flags->fCA &= 0xFD;
            rec->vel_x = 0x50;
            rec->f09 = 0;
            group->f382 = 0x10;
            group->f386 = 0x3C;
            flags->fCA |= 0x80;
            flags->fCB = 0;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
    }
}

/* Runs the state handler of a stage record: calls the function that the table St0e_close_range_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St0e_close_range_states[obj->state])(obj);
}

/* State 0 of the foe's close-range mode (slot 0 of St0e_close_range_states).
 * step = Bearing_step_yaw(&pos, &player pos, f56, f382); f56 = (f56 + step) & 0xFFF. When the s16 step is 0: fAC = 3, fCA |= 2, Actor_anim_select_yaw_pose(rec, 3, 0), state = 1, the s16 at 0xC8 = byte 0xB of the record D_80098844[f02] points to. */
void Stg_actor_close_face_player(StgRec *rec) {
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
 * The Stg_actor_close_wait_event family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_wait_event(StgRec *rec) {
    if (rec->fA6 == 2) {
        rec->state = 2;
    }
}

/* State 2 of the foe's close-range mode: f395 += 8 each frame; when the animation event fA6 is 1, state = 3 (the ramp-down).
 * The Stg_actor_close_ramp_up family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_up(StgRec *rec) {
    rec->f395 += 8;
    if (rec->fA6 == 1) {
        rec->state = 3;
    }
}

/* State 3 of the foe's close-range mode: f395 -= 8 each frame; once f395 is below 0x21, state = 4 (Stg_actor_close_end) and fCA mask 2 cleared.
 * The Stg_actor_close_ramp_down family: six copies in st09, st0e, st13, st14 and st1d (two foes) (tools/families.py --extent). */
void Stg_actor_close_ramp_down(StgRec *rec) {
    rec->f395 -= 8;
    if (rec->f395 < 0x21) {
        rec->state = 4;
        rec->fCA &= 0xFD;
    }
}

/* State 4 of the foe's close-range mode (slot 4 of St0e_close_range_states).
 * When fA7 is -1: the byte at 0x386 = 0x3C; if f03 is not 2: f09 = 0, state = 6; else f09 = 8, state = 0.
 * When the byte at 0xCA has mask 0x80: the byte at 0xCB = 0 and the byte at 0xCA |= 0x80. Then, whether or not that mask was set (still when fA7 is -1): the s16 at 0x382 = 0x10; fAC = 1; Actor_anim_select_yaw_pose(rec, 1, 0). */
void Stg_actor_close_end(StgRec *rec) {
    St0eRec348 *grp = (St0eRec348 *)((u8 *)rec + 0x348); /* PS1-layout: the regions from 0x348 */
    St0eRecC4 *flags = (St0eRecC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the region at 0xC4 */

    if (rec->fA7 == -1) {
        rec->f386 = 0x3C;
        if (rec->f03 != 2) {
            rec->f09 = 0;
            rec->state = 6;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
        if (flags->fCA & 0x80) {
            flags->fCB = 0;
            flags->fCA = flags->fCA | 0x80;
        }
        grp->f382 = 0x10;
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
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

/* f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, f382)) & 0xFFF. When fA7 is -1: f09 = 1, state = 0.
 * When f03 is 2: f15E is built from the bytes at 0x64, 0x65 and 0x66 (each masked with 0x1F, shifted left by 0, 5 and 10); the first two drop by 4 each, and when the first goes negative both = 0 and f15E |= 0x8000;
 * when f15E has mask 0x8000 the byte at 0x66 decrements, stopping at 0. */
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
        c1 = &((St0eColourRec *)r)->colour.g;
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

/* Calls St0e_actor_hop_handlers[state](rec). When f03 is 2: if the byte at 0x66 is 0, f15E = -0x8000 and the bytes at 0x66, 0x65 and 0x64 = 0;
 * otherwise f15E is built from the bytes at 0x64..0x66 (shifted left by 0, 5 and 10), the first two drop by 4 (both = 0 and f15E |= 0x8000 when the first goes negative), and the byte at 0x66 decrements, stopping at 0, while f15E has mask 0x8000.
 * Then Actor_anim_tick_b(rec); the word at 0xC4 = Contact_move_actor(rec); h = Record_height_probe(rec). When the byte at 0xCA lacks mask 0x40:
 * if h minus the s16 at 0x2E is at least 0x10 and f09 is not 5: f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose(rec, 6, 0);
 * otherwise (below 0x10): when f09 is 5 and state is not 2: state = 2, fAC = 7, Actor_anim_select_yaw_pose(rec, 7, 0), f74 = 0; then pos.y = h and f20 = h << 16. */
void Stg_actor_hop_step(StgRec *rec) {
    s32 h;
    StgHitC4 *blk;
    /* matching form: s8 `b66` (as s32: 23 differing lines, 484 -> 480 B) */
    s8 b66;
    u32 dec;

    blk = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the hit group at 0xC4 (the floor-hit word f0, then the flag byte f4.b.flags at +6), formed once before the handler call */
    PS1_FN(StgFn, St0e_actor_hop_handlers[rec->state])(rec);
    if (rec->f03 == 2) {
        b66 = *(s8 *)((u8 *)rec + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (b66 == 0) {
            *(s16 *)((u8 *)rec + 0x15E) = -0x8000; /* PS1-layout */
            /* matching form: the +0x66, +0x65, +0x64 bytes are cleared in this order (forward order changes six lines) */
            ((St0eColourRec *)rec)->colour.b = 0;
            ((St0eColourRec *)rec)->colour.g = 0;
            ((St0eColourRec *)rec)->colour.r = 0;
        } else {
            rec->f15E = (((St0eColourRec *)rec)->colour.r & 0x1F) | (((u32)((St0eColourRec *)rec)->colour.g & 0x1F) << 5) | (((u32)b66 & 0x1F) << 0xA);
            ((St0eColourRec *)rec)->colour.r -= 4;
            ((St0eColourRec *)rec)->colour.g -= 4;
            if (*(s8 *)((u8 *)rec + 0x64) < 0) { /* PS1-layout */
                ((St0eColourRec *)rec)->colour.r = 0;
                ((St0eColourRec *)rec)->colour.g = 0;
                /* matching form: `rec->f15E` read twice (cached in a local: 26 differing lines, 484 -> 480 B) */
                rec->f15E |= 0x8000;
            }
            if ((s16)rec->f15E & 0x8000) {
                dec = ((St0eColourRec *)rec)->colour.b - 1;
                ((St0eColourRec *)rec)->colour.b = dec;
                if ((s8)dec < 0) {
                    ((St0eColourRec *)rec)->colour.b = 0;
                }
            }
        }
    }
    Actor_anim_tick_b(rec);
    blk->contact_result = Contact_move_actor((u8 *)rec);
    h = Record_height_probe((u8 *)rec);
    if (!(blk->hit_mask.b.flags & 0x40)) {
        if ((h - ((StgMove *)rec)->pos2.y) >= 0x10) {
            if (rec->f09 != 5) {
                rec->f09 = 5;
                rec->state = 0;
                rec->anim_id = 6;
                Actor_anim_select_yaw_pose((u8 *)rec, 6, 0);
            }
        } else {
            if (rec->f09 == 5) {
                if (rec->state != 2) {
                    rec->state = 2;
                    rec->anim_id = 7;
                    Actor_anim_select_yaw_pose((u8 *)rec, 7, 0);
                    rec->f74 = 0;
                }
            }
            rec->pos.y = h;
            rec->f20 = (s32)((u32)h << 0x10);
        }
    }
}

/* When fA6 is 1: f46 = -0x200, state = 1, f74 = 1, Sound_queue_command_at(0x15F, &pos). */
void Stg_actor_hop_start(StgRec *rec) {
    if (rec->fA6 == 1) {
        rec->vel_y = -0x200;
        rec->state = 1;
        rec->f74 = 1;
        Sound_queue_command_at(0x15F, &rec->pos);
    }
}

/* State 1 of the hop mode, the airborne step (table slot 1, between Stg_actor_hop_start and Stg_actor_hop_end): moves by f44 and the
 * vertical speed f46 (Actor_move_by_heading), then adds the gravity f4E to f46. Once f46 is 0 or more (past the top of the arc;
 * negative Y is up), turns f56 toward the player (Player_work_pos) with nominal step 0x10 (Bearing_step_yaw) when f1DC is 2, and clears
 * bit 0x40 of fCA. Six copies: st09, st0e, st13, st14 and st1d's two foes (tools/families.py --extent). */
void Stg_actor_hop_airborne(StgRec *rec) {
    s16 vertical_speed;

    /* matching form: `rec->vel_y` read twice (cached in a local: 27 differing lines, 156 -> 164 B) */
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
    vertical_speed = rec->vel_y + rec->accel_y;
    rec->vel_y = vertical_speed;
    if (vertical_speed >= 0) {
        if (rec->f1DC == 2) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x10)) & 0xFFF;
        }
        rec->fCA &= 0xBF;
    }
}

/* When fA7 is -1: fAC = 1; Actor_anim_select_yaw_pose(rec, 1, 0); f44 = 0x50; f09 = 0; state = 0; f0F = 0; f385 = 0x78; the byte at 0x384 = 0; fCA &= 0xFC. */
void Stg_actor_hop_end(StgRec *rec) {
    if (rec->fA7 == -1) {
        rec->anim_id = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->vel_x = 0x50;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        rec->f385 = 0x78;
        rec->f384 = 0;
        rec->fCA &= 0xFC;
    }
}

/* The Stg_actor_knockback_step family (same asm, tools/families.py --extent; m7-extfam1 r1): also st09, st13, st1d. */
/* Per-frame step of a drifting object with a tint ramp: ramps the colour bytes at +0x64..+0x66 into f15E (f03 == 2),
 * moves along f56 in states 0/1, waits for the animation in states 2..4 (4 also turns toward the player), then
 * bounces (fC4) and, on a floor hit with mask 0x300000 == 0x100000, plays animation 9 or 0xB and enters state 2. */
void Stg_actor_knockback_step(StgRec *rec) {
    StgTail348B *blk;
    StgHitC4 *hit;
    St0eColour64 *ch;
    s32 tint;
    u8 r, g, b; /* narrow locals: widening them changes 4 to 13 lines (r 12, g 13, b 4) of the load/shift scheduling */
    s32 floor_y;

    blk = (StgTail348B *)((u8 *)rec + 0x348); /* PS1-layout */
    hit = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    if (rec->f03 == 2) {
        ch = &((St0eColourRec *)rec)->colour;
        r = ch->r & 0x1F;
        g = ch->g & 0x1F;
        b = ch->b & 0x1F;
        rec->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        ch->b++;
        tint = rec->f15E | ~0x7FFF;
        rec->f15E = tint;
        if ((s8)ch->b >= 0x10) {
            rec->f15E = tint & 0x7FFF;
            ch->b = 0x10;
            if ((s8)ch->r != 0x10) {
                ch->r += 4;
                ch->g += 4;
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
            if (rec->f03 == 2 && (hit->hit_mask.b.flags & 0x10)) {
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
            blk->countdown = 0x78;
            blk->patrol_count = 0;
            hit->hit_mask.b.flags = 0;
            rec->f395 = 0x20;
        }
        if (rec->state == 4) {
            rec->f56 = rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);
            rec->f56 &= 0xFFF;
        }
        break;
    }
    Actor_anim_tick_b((u8 *)rec);
    hit->contact_result = Contact_move_actor((u8 *)rec); /* fC4 through the hit pointer, as the original does */
    floor_y = Record_height_probe((u8 *)rec);
    if ((hit->hit_mask.w & 0x300000) == 0x100000 && floor_y == rec->pos.y) {
        /* the animation call is written in each arm: a shared one compiles to a different register use */
        if (rec->state == 0) {
            rec->anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, 9, 0);
        } else {
            rec->anim_id = 0xB;
            Actor_anim_select_yaw_pose((u8 *)rec, 0xB, 0);
        }
        rec->state = 2;
        hit->hit_mask.b.flags |= 0x20;
    }
}

/* When Pool_take_small_effect() returns a record, it gets flag = 5, kind = 0x80, f3 = 0x40 and the 8 bytes at f38 = the 8 bytes at f180[0], and Stage_pickup_drop_first(rec, &f180[0]) is called (inside that test). Then, always, f08 = 2 and f00 &= 0xFD. */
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

/* Calls St0e_actor_reaction_handlers[state](rec). When the byte f387 is 0: f15E is built from the bytes at 0x64..0x66 (shifted left by 0, 5 and 10), the first two drop by 4 (both = 0 and f15E |= 0x8000 when the first goes negative), and the byte at 0x66 decrements, stopping at 0, while f15E has mask 0x8000.
 * Otherwise f387 decrements and f15E = 0x4210. */
void Stg_actor_reaction_step(StgRec *rec) {
    St0eColour64 *c = &((St0eColourRec *)rec)->colour; /* the three colour bytes at 0x64..0x66 */
    s32 r, g, b;

    PS1_FN(StgFn, St0e_actor_reaction_handlers[rec->state])(rec);
    /* matching form: `rec->f387` read twice (cached in a local: 4 differing lines, same size) */
    if (*(s8 *)&rec->f387 == 0) {
        r = c->r & 0x1F;
        g = c->g & 0x1F;
        b = c->b & 0x1F;
        rec->f15E = r | ((u32)g << 5) | ((u32)b << 10);
        c->r -= 4;
        c->g -= 4;
        if ((s8)c->r < 0) {
            c->r = 0;
            c->g = 0;
            rec->f15E |= 0x8000;
        }
        if ((s16)rec->f15E & 0x8000) {
            c->b--;
            if ((s8)c->b < 0) {
                c->b = 0;
            }
        }
    } else {
        (*(s8 *)&rec->f387)--;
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

/* Stg_actor_reaction_turn_quarter(rec), then the bytes at +0x387 = 1 and +0x64, +0x65, +0x66 = 0x10. */
void Stg_actor_reaction_turn_hold_tint(StgRec *rec) {
    Stg_actor_reaction_turn_quarter(rec);
    rec->f387 = 1;
    ((St0eColourRec *)rec)->colour.r = 0x10;
    ((St0eColourRec *)rec)->colour.g = 0x10;
    ((St0eColourRec *)rec)->colour.b = 0x10;
}

/* fAC = 2; Actor_anim_select_yaw_pose(rec, 2, 0); state = 3; f44 = 0x1E0; f382 = 0x10; f387 = 0xF; the bytes at 0x64, 0x65 and 0x66 = 0x10. */
void Stg_actor_reaction_run_start(StgRec *rec) {
    rec->anim_id = 2;
    Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
    rec->state = 3;
    rec->vel_x = 0x1E0;
    rec->f382 = 0x10;
    rec->f387 = 0xF;
    ((St0eColourRec *)rec)->colour.r = 0x10;
    ((St0eColourRec *)rec)->colour.g = 0x10;
    ((St0eColourRec *)rec)->colour.b = 0x10;
}

/* When fC4 has any of mask 0xF00 or f80, compared unsigned, is above 0x200000: f380 = (f56 + 0x800) & 0xFFF; fAC = 0xE when f380 is below f56, else 0xD; Actor_anim_select_yaw_pose(rec, fAC, 0); state = 4; the s16 at 0x380 = (f56 + 0x800) & 0xFFF again.
 * Otherwise Actor_move_by_heading(rec, f44, 0, 0). */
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

/* When f56 equals f380: f44 = 0x50, f09 = 0, state = 0, f0F = 0, the byte at 0x384 = 0, fAC = 1, fCA &= 0xFE, Actor_anim_select_yaw_pose(rec, 1, 0).
 * Otherwise f56 moves by 0x80 towards f380 (down when f380 is below f56, else up). Then f56 &= 0xFFF. */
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

/* Dispatch the spawned child actor's init, frame step or release by state byte f08. */
void St0e_dispatch_spawned_child_actor_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_spawned_child_actor_states[obj->f08])(obj);
}

/* The spawned child actor's words after the generic record's sub (m7-subrec2; form 2 of docs/record-kinds.md, its handlers keep
 * StgRec *rec and cast at each access). contact: St0e_init_spawned_child_actor and St0e_update_move_contact_flags clear it, the
 * latter sets bit 1 (Contact_move_actor mask 0xF00) and bit 2 (f74 zero); St0e_step_timed_substate, St0e_test_child_move_end and
 * St0e_step_child_death_fall test it. fx_pos and fx_word: St0e_add_actor_near_entry copies pos to fx_pos, clears fx_word and
 * calls Nearobj_append_single with &fx_pos and the eight-byte owner block at (u8 *)rec + 0x368 (fx_word plus the 0x36C slot word, with
 * f370 | 0x04000000); St0e_init_spawned_child_actor clears fx_word and 0x36C, and St0e_apply_child_hit_damage and
 * St0e_test_child_move_end read fx_word. The words at 0x358 and 0x36C stay pads in this view. */
typedef struct St0eChildRec {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    u8 pad354[0x8];
    u32 contact;    /* 0x35C */
    StgPos fx_pos;  /* 0x360 */
    u32 fx_word;    /* 0x368 */
    u8 pad36C[0x4];
    u32 f370;       /* 0x370 */
} St0eChildRec;
PS1_LAYOUT(St0eChildRec, 0x374);
STATIC_ASSERT(STG_OFF(St0eChildRec, contact) == 0x35C, st0e_child_rec_contact);
STATIC_ASSERT(STG_OFF(St0eChildRec, fx_word) == 0x368, st0e_child_rec_fx_word);

/* Init: the s16 fields f158, the one at 0x15A and f15C = 0x200; f15E = 0x4210; f54 = 0; f00 |= 2; f56 = (rand() & 0x1F) << 7; f58, f48, f46, f44, f50, f4E and f4C = 0; Table_lookup_entry_stage(rec, 0); Chase_init(the block at 0x348, 9, -0x60);
 * f78 = the address of St0e_spawned_child_actor_ground_probe_vector; the s16 at 0x16 = -0x200; f74 = 1; the words at 0x358, 0x35C, 0x368, 0x36C and 0x370 = 0; f20 = 0xFE000000;
 * fB0 and f6E = byte 8 of the record D_80098844[f02] points to, shifted left by 4; Actor_anim_select_yaw_pose(rec, 3, 0); f08 = 1; St0e_reset_move_state(rec). */
void St0e_init_spawned_child_actor(StgRec *rec) {
    s32 m;

    *(u16 *)&rec->scale_xy = 0x200;
    *(u16 *)((u8 *)rec + 0x15A) = 0x200; /* PS1-layout */
    rec->f15C = 0x200;
    rec->f15E = 0x4210;
    rec->rot_x = 0;
    rec->f00 |= 2;
    rec->f56 = (u32)(rand() & 0x1F) << 7;
    rec->rot_z = 0;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    Table_lookup_entry_stage((u8 *)rec, 0);
    Chase_init((u8 *)rec + 0x348 /* PS1-layout */, 9, -0x60);
    rec->f78 = PS1_A(St0e_spawned_child_actor_ground_probe_vector);
    m = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 4; /* PS1-layout: model record byte */
    rec->pos.y = -0x200;
    rec->f74 = 1;
    *(u32 *)((u8 *)rec + 0x358) = 0; /* PS1-layout */
    ((St0eChildRec *)rec)->contact = 0;
    ((St0eChildRec *)rec)->fx_word = 0;
    *(u32 *)((u8 *)rec + 0x36C) = 0; /* PS1-layout */
    rec->f370 = 0;
    rec->f20 = 0xFE000000;
    rec->fB0 = m;
    rec->f6E = m;
    Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
    rec->f08 = 1;
    St0e_reset_move_state(rec);
}

/* Frame step for the spawned child actor (St0e_spawned_child_actor_states[1]).
 * Saves motion and retires the actor when f80 exceeds 0x5F5E0F unless f06 has mask 0x80.
 * Otherwise applies hits, updates chase at +0x348 and dispatches St0e_spawned_child_actor_mode_handlers[f09].
 * A live actor updates animation, contact, near objects and effects. */
void St0e_step_spawned_child_actor(StgRec *obj) {
    u8 anim; /* u8, not u32/s32: an int-wide local costs 1 differing line */
    StgChase348 *chase; /* the chase record and its result word (D7: a typed sub-record, two field uses) */

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    chase = (StgChase348 *)((u8 *)obj + 0x348); /* PS1-layout */
    obj->prev_anim_id = obj->anim_id;
    obj->f15E = 0x4210;
    if (((u32)obj->f80 > 0x5F5E0FU) && !(obj->f06 & 0x80)) {
        obj->f08 = 2;
        obj->f09 = 0;
        return;
    }
    St0e_apply_child_hit_damage(obj);
    chase->hit = Chase_step_toward_player(chase->chase, (u8 *)obj);
    PS1_FN(StgFn, St0e_spawned_child_actor_mode_handlers[obj->f09])(obj);
    if (obj->f08 != 2) {
        anim = obj->anim_id;
        if (anim != obj->prev_anim_id) {
            Actor_anim_select_yaw_pose((u8 *)obj, anim, 0);
        } else {
            Actor_anim_tick_b(obj);
        }
        St0e_update_move_contact_flags(obj);
        if (obj->f6E != 0) {
            St0e_add_actor_near_entry(obj);
        }
        if (obj->f00 & 2) {
            Shadow_queue_actor((u8 *)obj, 0x40, 0x200, 0);
        }
    }
}

/* When f6E is non-zero and the word at 0x368 has any of mask 0x38000000 and its low 24 bits d are non-zero: f6E -= d; Sound_queue_command_at(0xA0, &pos); f15E = 0x7FFF.
 * When f6E is then 0 or below: f46 = -0x280, f4E = 0x40, fAC = 4, f6E = 0, f44 = 0, f74 = 1, f09 = 4, state = 0. */
void St0e_apply_child_hit_damage(StgRec *rec) {
    s16 hp;
    s32 d;
    s32 word;

    hp = rec->f6E;
    if (hp != 0) {
        word = ((St0eChildRec *)rec)->fx_word;
        if (word & 0x38000000) {
            d = word & (0x1000000 - 1);
            if (d != 0) {
                rec->f6E = hp - d;
                Sound_queue_command_at(0xA0, &rec->pos);
                rec->f15E = 0x7FFF;
                if (rec->f6E <= 0) {
                    word = 4;
                    rec->vel_y = -0x280;
                    rec->accel_y = 0x40;
                    rec->anim_id = word;
                    rec->f6E = 0;
                    rec->vel_x = 0;
                    rec->f74 = 1;
                    rec->f09 = word;
                    rec->state = 0;
                }
            }
        }
    }
}

/* The word at 0x35C = 0; when Contact_move_actor(rec) has any of mask 0xF00: that word |= 1; when f74 is 0: that word |= 2. */
void St0e_update_move_contact_flags(StgRec *rec) {
    ((St0eChildRec *)rec)->contact = 0;
    if (Contact_move_actor((u8 *)rec) & 0xF00) {
        ((St0eChildRec *)rec)->contact |= 1;
    }
    if ((s8)rec->f74 == 0) {
        ((St0eChildRec *)rec)->contact |= 2;
    }
}

/* The word at 0x368 = 0; the position at 0x360 = pos; Nearobj_append_single(rec + 0x360, 0x40, 0, 0x8000, f01, rec + 0x368, (the word at 0x370) | 0x04000000, 0, 0). */
void St0e_add_actor_near_entry(StgRec *rec) {
    ((St0eChildRec *)rec)->fx_word = 0;
    ((St0eChildRec *)rec)->fx_pos = ((StgMove *)rec)->pos;
    Nearobj_append_single((u8 *)&((St0eChildRec *)rec)->fx_pos, 0x40, 0, 0x8000, rec->f01, (u8 *)rec + 0x368 /* PS1-layout */,
                  rec->f370 | 0x04000000, 0, 0);
}

/* From St0e_step_child_turn_countdown and St0e_step_timed_substate: starts the spawned child's move (sub-state 3).
 * When the motion block at +0x348 is active: with f09 == 1, sets fAC = 1, f44/f46 = 0x180/-0xF0,
 * plays sound 0x158 at pos and enters state 0; otherwise f44 = 0x180, f46 = 0, the motion kind
 * comes from byte 0xA of the D_80098844 descriptor for f02, and state 1. Both paths then start
 * the 0x3C motion timer and set f09 = 3. */
void St0e_start_child_move_substate_3(StgRec *object) {
    u32 *descriptors;
    u8 *descriptor;
    St0eMotionBlock *motion;
    u32 index;

    motion = (St0eMotionBlock *)((u8 *)object + 0x348); /* PS1-layout: the sub-record at +0x348 */
    if (motion->active != 0) {
        if (object->f09 == 1) {
            object->anim_id = 1;
            object->vel_x = 0x180;
            object->vel_y = -0xF0;
            object->accel_y = 0;
            Sound_queue_command_at(0x158, &object->pos);
            object->state = 0;
        } else {
            object->vel_x = 0x180;
            index = object->f02;
            descriptors = PS1_P(u32, D_80098844);
            object->vel_y = 0;
            object->accel_y = 0;
            descriptor = PS1_P(u8, descriptors[index]);
            motion->kind = descriptor[0xA]; /* PS1-layout: a byte of an entry of the D_80098844 table: no record type */
            object->state = 1;
        }
        motion->timer = 0x3C; /* subrecord timer */
        object->f09 = 3;
    }
}

/* Actor_move_by_heading(rec, f44, f46, f48) and St0e_clamp_actor_below_ceiling(rec); St0e_start_child_turn_countdown(rec) when fA7 is nonzero. */
void St0e_step_child_rise_to_ceiling(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    St0e_clamp_actor_below_ceiling(rec);
    if (rec->fA7 != 0) {
        St0e_start_child_turn_countdown(rec);
    }
}

/* f376 decrements; at 0: St0e_enter_rising_mode(rec). Otherwise f56 = (f56 + 0x20) & 0xFFF, and when f376 is below 0x41: St0e_start_child_move_substate_3(rec). */
void St0e_step_child_turn_countdown(StgRec *rec) {
    u32 remaining;

    remaining = rec->f376 - 1;
    rec->f376 = remaining;
    if (!(remaining & 0xFFFF)) {
        St0e_enter_rising_mode(rec);
        return;
    }
    rec->f56 = (rec->f56 + 0x20) & 0xFFF;
    if (rec->f376 < 0x41U) {
        St0e_start_child_move_substate_3(rec);
    }
}

/* Actor_move_by_heading(rec, f44, f46, f48); St0e_clamp_actor_to_floor(rec); then St0e_step_child_until_contact(rec) when state is 0, else St0e_step_timed_substate(rec). */
void St0e_step_velocity_actor(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    St0e_clamp_actor_to_floor(rec);
    if (rec->state == 0) {
        St0e_step_child_until_contact((u8 *)rec);
        return;
    }
    St0e_step_timed_substate(rec);
}

/* Handles local state zero during the actor's movement update. It checks fA7 to
 * select animation 2 and advance the state, reads a per-kind descriptor byte
 * in mode 3, and updates the vertical-motion field. */
void St0e_step_child_until_contact(u8 *record_bytes) { /* declared u8 * in st0e_decls.h: the record is viewed as StgRec */
    if (((StgRec *)record_bytes)->fA7 != 0) {
        ((StgRec *)record_bytes)->anim_id = 2;
        if (((StgRec *)record_bytes)->f09 == 3) {
            ((StgRec *)record_bytes)->f370 = PS1_P(u8, PS1_P(u32, D_80098844)[((StgRec *)record_bytes)->f02])[0xA]; /* PS1-layout: model record byte */
        }
        ((StgRec *)record_bytes)->vel_y = 0;
        ((StgRec *)record_bytes)->state += 1;
        return;
    }
    if (((StgRec *)record_bytes)->fA4 == 9) {
        ((StgRec *)record_bytes)->vel_y = 0xF0;
    }
}

/* When the word at 0x35C has mask 1: St0e_reset_move_state(rec). Otherwise f378 decrements; at 0: St0e_reset_move_state(rec), else St0e_start_child_move_substate_3(rec). */
void St0e_step_timed_substate(StgRec *rec) {
    u16 n;

    if (((St0eChildRec *)rec)->contact & 1) {
        St0e_reset_move_state(rec);
        return;
    }
    n = rec->f378 - 1;
    rec->f378 = n;
    if (n == 0) {
        St0e_reset_move_state(rec);
        return;
    }
    St0e_start_child_move_substate_3(rec);
}

/* f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, 0x60)) & 0xFFF; Actor_move_by_heading(rec, f44, f46, f48); St0e_clamp_actor_to_floor(rec); then St0e_step_child_until_contact(rec) when state is 0, else St0e_test_child_move_end(rec). */
void St0e_step_turn_to_player_and_move(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x60)) & 0xFFF;
    Actor_move_by_heading((u8 *) rec, rec->vel_x, rec->vel_y, rec->vel_z);
    St0e_clamp_actor_to_floor(rec);
    if (rec->state == 0) {
        St0e_step_child_until_contact((u8 *) rec);
        return;
    }
    St0e_test_child_move_end(rec);
}

/* Sets a done flag when the word at 0x35C has mask 1, when the word at 0x368 has any of mask 0x06000000, or when f378 (decremented here) reaches 0.
 * When the flag is set: the word at 0x370 = 0 and St0e_reset_move_state(rec). */
void St0e_test_child_move_end(StgRec *rec) {
    s32 word;
    s32 done;
    u32 left;

    word = ((St0eChildRec *)rec)->fx_word;
    done = ((St0eChildRec *)rec)->contact & 1;
    if (word & 0x02000000) {
        done = 1;
    }
    if (word & 0x04000000) {
        done = 1;
    }
    left = rec->f378 - 1;
    rec->f378 = left;
    if (!(left & 0xFFFF)) {
        done = 1;
    }
    if (done != 0) {
        rec->f370 = 0;
        St0e_reset_move_state(rec);
    }
}

/* When the word at 0x35C is non-zero: a record from Pool_take_small_effect() (if any) gets flag = 5, kind = 0x80, f3 = 0 and the 8 bytes at f38 = the 8 bytes at pos; then, record or not, Stage_pickup_drop_first(rec, &pos); f08 = 2; f09 = 0; state = 0.
 * Otherwise Actor_move_by_heading(rec, f44, f46, f48) and f46 += f4E. */
void St0e_step_child_death_fall(StgRec *rec) {
    StgFx *effect;

    if (((St0eChildRec *)rec)->contact != 0) {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            ((ObjHdr *)effect)->flag = 5;
            ((ObjHdr *)effect)->kind = 0x80;
            effect->f3 = 0;
            *(Bytes8 *)&effect->pos = *(Bytes8 *)&rec->pos;
        }
        Stage_pickup_drop_first(rec, (u8 *)rec + 0x14); /* PS1-layout: the address of pos passed to Stage_pickup_drop_first as a byte pointer */
        rec->f08 = 2;
        rec->f09 = 0;
        rec->state = 0;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    rec->vel_y += rec->accel_y;
}

/* fAC = 3; f44 = 0x100; f46 = -0xF0; f4E = 0; f374 = St0e_child_rise_x_velocities[rand() & 3]; f09 = 0; state = 0. */
void St0e_reset_move_state(StgRec *rec) {
    u32 temp;

    rec->anim_id = 3;
    rec->vel_x = 0x100;
    rec->vel_y = -0xF0;
    rec->accel_y = 0;
    temp = St0e_child_rise_x_velocities[rand() & 3];
    rec->f09 = 0;
    rec->state = 0;
    rec->f374 = temp;
}

/* Called by St0e_step_child_rise_to_ceiling once fA7 is set: loads the countdown f376 = 0x80, fAC = 0 and switches to mode 1
 * of St0e_spawned_child_actor_mode_handlers (f09 = 1, state = 0), St0e_step_child_turn_countdown. */
void St0e_start_child_turn_countdown(StgRec *rec) {
    rec->f376 = 0x80;
    rec->anim_id = 0;
    rec->f09 = 1;
    rec->state = 0;
}

/* f44 = f374; fAC = 1; f46 = -0xF0; f378 = 0x3C; f4E = 0; f09 = 2; state = 0. */
void St0e_enter_rising_mode(StgRec *rec) {
    u32 t = rec->f374;
    rec->anim_id = 1;
    rec->vel_y = -0xF0;
    rec->f378 = 0x3C;
    rec->accel_y = 0;
    rec->f09 = 2;
    rec->state = 0;
    rec->vel_x = t;
}

/* When pos.y is below -0x32C: pos.y = -0x32C, f20 = 0xFCD40000 and f46 = 0. */
void St0e_clamp_actor_below_ceiling(StgRec *rec) {
    if (rec->pos.y < -0x32C) {
        rec->pos.y = -0x32C;
        rec->f20 = 0xFCD40000;
        rec->vel_y = 0;
    }
}

/* When pos.y is at least -0x1FF: pos.y = -0x200, f20 = 0xFE000000 and f46 = 0. */
void St0e_clamp_actor_to_floor(StgRec *rec) {
    if (rec->pos.y >= -0x1FF) {
        rec->pos.y = -0x200;
        rec->f20 = 0xFE000000;
        rec->vel_y = 0;
    }
}

/* St0e_child_spawn_count decrements; Pool_defer_class20_free(record_bytes). */
void St0e_free_spawned_child_actor(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    St0e_child_spawn_count--;
    Pool_defer_class20_free(record_bytes);
}

/* Per-frame handler: pos2 = pos; fix2 = fix; f40 = f28; the 8 bytes at 0x5C = the 8 bytes at 0x54; fBE = rand(); calls St0e_eighth_scale_actor_frame_handlers[f08](h).
 * RotMatrixYXZ(the rotation at 0x54, the matrix at 0x8C); ScaleMatrix(matrix, (0x200, 0x200, 0x200)).
 * When f00 has mask 2: v = f58 << 16; Shadow_queue_actor(h, 0x32 - (v >> 22), 0x2C0 - (v >> 20) * 3, 0).
 * When f00 has mask 1 and fBC has mask 2: pos.y -= 0x20 (f20 = pos.y << 16); Nearobj_append_single(&pos, 0x20, 0, 0x8000, f01, h + 0xC4, 0x04880000, 0, 0x80); pos.y += 0x20 (f20 = pos.y << 16). */
void Stg_eighth_scale_actor_frame_update(ObjHdr *h) {
    VECTOR scale;
    MATRIX *mtx;
    s32 v;
    u16 y; /* NEEDED: u16 as the asm's halfword; u32 or s32 gives 2 differing lines (formlint) */
    u32 val;

    *(Bytes8 *)&((StgMove *)h)->pos2 = *(Bytes8 *)&((StgMove *)h)->pos;
    ((StgMove *)h)->fix2.x = ((StgMove *)h)->fix.x;
    ((StgMove *)h)->fix2.y = ((StgMove *)h)->fix.y;
    ((StgMove *)h)->fix2.z = ((StgMove *)h)->fix.z;
    val = ((StgRec *)h)->f28;
    ((StgRec *)h)->f40 = val;
    *(Bytes8 *)&((StgMove *)h)->rot2 = *(Bytes8 *)&((StgMove *)h)->rot;
    mtx = &((St0eModelActor *)h)->model.rot;
    ((StgRec *)h)->fBE = rand();
    PS1_FN(StgFn, St0e_eighth_scale_actor_frame_handlers[((StgRec *)h)->f08])((StgRec *)h);
    RotMatrixYXZ((SVECTOR *)&((StgMove *)h)->rot, mtx);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mtx, &scale);
    if (((StgRec *)h)->f00 & 2) {
        v = (u32)(u16)((StgRec *)h)->rot_z << 0x10;
        Shadow_queue_actor((u8 *)h, 0x32 - (v >> 0x16), 0x2C0 - (v >> 0x14) * 3, 0);
    }
    if ((((StgRec *)h)->f00 & 1) && (((StgRec *)h)->fBC & 2)) {
        y = ((StgMove *)h)->pos.y - 0x20;
        ((StgMove *)h)->pos.y = y;
        ((StgRec *)h)->f20 = (u32)y << 0x10;
        Nearobj_append_single((u8 *)h + 0x14 /* PS1-layout */, 0x20, 0, 0x8000, ((StgRec *)h)->f01, (u8 *)h + 0xC4 /* PS1-layout */, 0x04880000, 0, 0x80);
        y = ((StgMove *)h)->pos.y + 0x20;
        ((StgMove *)h)->pos.y = y;
        ((StgRec *)h)->f20 = (u32)y << 0x10;
    }
}

extern u8 St0e_eighth_scale_actor_ground_probe_vector[];
/* Init: the position at 0xAC = pos; the words at 0x54, 0x58, 0x44, 0x48, 0x64 and 0x74 and f70 = 0; f54 = 0x400; f58 = 0; f00 |= 6; f56 = (f0C << 9) & 0xE00; Table_lookup_entry_stage(rec, 0);
 * fBC = 0; fC0 = 0; RotMatrixYXZ(the rotation at 0x54, the matrix at 0x8C); ScaleMatrix(matrix, (0x200, 0x200, 0x200)); f78 = the address of St0e_eighth_scale_actor_ground_probe_vector; f6E = 0x400; f10 = 0; f08 = 1; f09 = 1; state and f0B = 0; fB4 = 0x808080. */
void Stg_eighth_scale_actor_init(StgRec *rec) {
    s32 matrix_scale[3];
    MATRIX *mtx;

    *(StgPos *)&((St0eModelActor *)rec)->model.pos = rec->pos;
    STG_SET_HALF_PAIR(rec->rot_x, rec->f56, 0, 0);
    STG_SET_HALF_PAIR(rec->rot_z, rec->f5A, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->rot_x = 0x400;
    rec->rot_z = 0;
    rec->f00 |= 6;
    rec->f56 = ((u32)(u8)rec->f0C << 9) & 0xE00;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    mtx = &((St0eModelActor *)rec)->model.rot;
    rec->fBC = 0;
    rec->fC0 = 0;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, mtx);
    matrix_scale[0] = 0x200;
    matrix_scale[1] = 0x200;
    matrix_scale[2] = 0x200;
    ScaleMatrix(mtx, (VECTOR *)matrix_scale);
    rec->f78 = (s32)PS1_A(St0e_eighth_scale_actor_ground_probe_vector);
    rec->f6E = 0x400;
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 1;
    ((StgStateHw *)rec)->state_f0B = 0; /* matching: the combined state/f0B halfword clear (two named byte clears change two listing lines and add 4 bytes) */
    rec->fB4 = 0x808080;
}

/* Entry 1 of the floater's state table St0e_eighth_scale_actor_frame_handlers (same asm as the st03 and st05 copies). Calls the mode handler St0e_floater_mode_handlers[f09](rec);
 * the 8 bytes at 0xAC = the 8 bytes at pos. When fBC has mask 1: f09 = 0; state and f0B = 0; fBC &= 0xFFFE. */
void Stg_floater_mode_step(StgRec *rec) {
    PS1_FN(StgFn, St0e_floater_mode_handlers[rec->f09])(rec);
    *(Bytes8 *)&((St0eModelActor *)rec)->model.pos = *(Bytes8 *)&rec->pos;
    if ((u16)rec->fBC & 1) {
        rec->f09 = 0;
        ((StgStateHw *)rec)->state_f0B = 0; /* state and f0B cleared as one halfword, as in Stg_eighth_scale_actor_init */
        rec->fBC &= 0xFFFE;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_record_10C_free_5B40(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Mode 0 of a floating object (f09 table St0e_floater_mode_handlers, run by Stg_floater_mode_step): state 0 sets the timer +0xC0 to 0x3C, state 1
 * moves it up 2 a frame (pos.y - 2; negative Y is up) until the timer runs out, state 2 bobs it about that height
 * (f46 = 0x10 times D_800BBCF8) and spins f54/f56/f58. A player within 0x80 vertically and 0x20 across: sound 5, mode 4.
 * Matching form (m7-swfix16): the three differences in a row, |dy| as a ternary. Test: st05_Stg_floater_rise_and_bob.c. */
void Stg_floater_rise_and_bob(StgRec *rec) {
    StgSub *sub = (StgSub *)((u8 *)rec + 0xBC); /* PS1-layout: the flag/counter group at +0xBC */
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 dx;
    s32 dz;
    s32 dy;
    s16 next_state; /* s16: as an s32, 4 differing lines (tools/diff.py Stg_floater_rise_and_bob --unit st0e/ruins_actors, measured on this copy) */

    switch (rec->state) {
    case 0:
        *(s16 *)&rec->fC0 = 0x3C;
        next_state = rec->state + 1;
        rec->f00 |= 2;
        rec->state = next_state;
        /* fallthrough */
    case 1:
        *(u16 *)&sub->f4 = *(u16 *)&sub->f4 - 1;
        if ((s16)*(u16 *)&sub->f4 < 0) {
            rec->vel_y = 0x10;
            rec->state = rec->state + 1;
            rec->accel_y = rec->pos.y;
            *(u16 *)&sub->f4 = 0;
        } else {
            rec->pos.y = rec->pos.y - 2;
            rec->f20 = (s32)((u32)rec->vel_y << 12);
            goto done;
        }
        /* fallthrough */
    case 2:
        if ((s16)*(u16 *)&sub->f4 == 0x40) {
            *(u16 *)&sub->f4 = 0;
        }
        if (rec->rot_x != 0) {
            rec->rot_x = (rec->rot_x - 0x10) & 0xFFF;
        }
        rec->f56 = (rec->f56 + 0x20) & 0xFFF;
        if (rec->rot_z != 0x400) {
            rec->rot_z = (rec->rot_z + 0x10) & 0xFFF;
        }
        rec->pos.y = rec->accel_y + ((rec->vel_y * D_800BBCF8[(s16)*(u16 *)&sub->f4]) >> 12);
        rec->f20 = (s32)((u32)rec->vel_y << 12);
        *(u16 *)&sub->f4 = (*(u16 *)&sub->f4 + 1) & 0x3F;
    }
done:
    dx = rec->pos.x - player->pos.x;
    dy = rec->pos.y - player->pos.y;
    dz = rec->pos.z - player->pos.z;
    if ((dy < 0 ? -dy : dy) < 0x80 && dx * dx + dz * dz < 0x400) {
        Sound_queue_command(5, 0, 0);
        rec->f09 = 4;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    }
}

/* Floater mode 1 (St0e_floater_mode_handlers slot 1): clears mask 0x02 of f00 only; slot 5, Stg_floater_set_flag_02, sets it. */
void Stg_floater_clear_flag_02(StgRec *rec) {
    rec->f00 &= 0xFD;
}

/* f00 |= 2. */
void Stg_floater_set_flag_02(StgRec *rec) {
    rec->f00 |= 2;
}

/* Stg_move_hit_step: per-frame movement step of a stage record (obj), a mode handler reached through the overlay's handler table. In state 0 it first sets state 1,
 * f66 = 0x400 and bit 1 of the flags byte f00. Each frame adds the three accelerations f4C/f4E/f50 to the three speeds f44/f46/f48, adds each speed shifted left by
 * 8 to the matching fixed-point position word (+0x1C..+0x24), rounds the 16-bit position with Math_round_fixed_to_s16 and asks Contact_move_actor for the hit mask; when its
 * bit 0x1000 is set: bit 0 of fBC is set if f66 is 0, the accelerations f4C and f50 are cleared, the speeds f44 and f48 are halved, the heading f56 advances by f66
 * (modulo 0x1000), f66 drops by 0x20 and bit 1 of fBC is set. What f66 and fBC stand for is not known. */
void Stg_move_hit_step(StgRec *obj) {
    s32 state;

    state = obj->state;
    if (state != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (mode 1 first, then the range, then mode 0) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        obj->state = 1;
        obj->f66 = 0x400;
        obj->f00 |= 2;
    }
    obj->vel_x = obj->vel_x + obj->accel_x;
    /* Caching obj->vel_y: formlint 19 differing lines. */
    obj->vel_y = obj->vel_y + obj->accel_y;
    obj->vel_z = obj->vel_z + obj->f50;
    ((StgMove *)obj)->fix.x = ((StgMove *)obj)->fix.x + (s32)((u32)obj->vel_x << 8);
    ((StgMove *)obj)->fix.y = ((StgMove *)obj)->fix.y + (s32)((u32)obj->vel_y << 8);
    ((StgMove *)obj)->fix.z = ((StgMove *)obj)->fix.z + (s32)((u32)obj->vel_z << 8);
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
    if (Contact_move_actor((u8 *)obj) & 0x1000) {
        if (obj->f66 == 0) {
            obj->fBC = obj->fBC | 1;
        }
        obj->accel_x = 0;
        obj->f50 = 0;
        obj->vel_x = obj->vel_x >> 1;
        obj->vel_z = obj->vel_z >> 1;
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        obj->f66 = obj->f66 - 0x20;
        obj->fBC = obj->fBC | 2;
    }
}

/* Slot 3 of the floater's f09 table St0e_floater_mode_handlers (run by Stg_floater_mode_step, after Stg_move_hit_step): a hop
 * that ends on the floor. State 0: state 1, f46 = -0x32, f00 |= 2, f4E = 4, then the state 1 step. State 1:
 * pos.y += f46 (negative Y is up: it rises first; f20 = pos.y << 16), f46 += f4E; when Contact_move_actor reports
 * the floor (mask 0x1000), state 2 and fBC |= 1. State 2 and above: nothing. Copy: st05's. */
void Stg_floater_hop_to_floor(StgRec *obj) {
    s32 state;
    u16 y; /* matching: y stays an unsigned halfword (an s32 y turns the position/velocity loads from lhu into lh) */

    state = obj->state;
    if (state != 1) { /* the two-case switch written as the compare chain the original dispatch produces (see Stg_move_hit_step) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        obj->state = 1;
        obj->vel_y = -0x32;
        obj->f00 |= 2;
        obj->accel_y = 4;
    }
    y = ((StgMove *)obj)->pos.y + obj->vel_y;
    ((StgMove *)obj)->pos.y = y;
    obj->f20 = (u32)y << 16;
    obj->vel_y = obj->vel_y + obj->accel_y;
    if (Contact_move_actor((u8 *)obj) & 0x1000) {
        obj->state = 2;
        obj->fBC = obj->fBC | 1;
    }
}

/* f09 mode 4 of the floater's mode table St0e_floater_mode_handlers (the st05 copy's twin), selected when the player touches it:
 * in state 0 only, returns its own pool slot (Pool_defer_class60_free), sets scene flag 0x611 (Sce_flag_set) and does
 * state++; after that it does nothing. */
void Stg_floater_collect(StgRec *rec) {
    if (rec->state == 0) {
        Pool_defer_class60_free((u8 *)rec);
        Sce_flag_set(0x611U);
        rec->state++;
    }
}

/* Runs the state handler of a stage record: calls the function that the table St0e_leaper_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_leaper(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_leaper_handlers[obj->f08])(obj);
}

/* Init: the halfwords f54, f58, f48, f46, f44, f50, f4E and f4C = 0; f00 |= 6; Table_lookup_entry_stage(rec, 0); Chase_init(rec + 0xD8, 9, -0x60); f78 = the address of St0e_leaper_ground_probe_vector; f74 = 0;
 * the byte at 0xCC, fE8, fEC, fF8, the word at 0xFC and the halfword at 0x108 = 0; f08 = 1; f09 = 0; state = 0; f0B = 0; then Stg_leaper_pick_action(rec). */
void Stg_leaper_init(StgRec *rec) {
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Chase_init((u8 *)rec + 0xD8, 9, -0x60); /* PS1-layout: the address of the bytes at +0xD8 passed to Chase_init as a byte pointer */
    rec->f78 = (s32)PS1_A(&St0e_leaper_ground_probe_vector);
    rec->f74 = 0;
    *(u8 *)((u8 *)rec + 0xCC) = 0; /* PS1-layout */
    rec->fE8 = 0;
    rec->fEC = 0;
    rec->fF8 = 0;
    *(u32 *)((u8 *)rec + 0xFC) = 0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x108) = 0; /* PS1-layout */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    Stg_leaper_pick_action(rec);
}

void Stg_leaper_frame_update(StgRec *obj);
/* Per-frame step of a stage object (kind not shown): saves the previous position, fixed-point position and rotation, sets fB4
 * to 0x808080, copies f74 to the byte after it, runs Stg_start_hit_knockback and stores Chase_step_toward_player's result at fE8, runs the state
 * handler St0e_leaper_mode_handlers[f09]. Unless f08 is 2 it copies the position to +0xAC, steps a 32-entry phase byte at +0xCC through
 * St0e_leaper_bob_steps into fAE, builds the matrix at +0x8C from the rotation (RotMatrixYXZ) scaled by 0x200, calls Stg_leaper_check_wall_and_ground,
 * Stg_leaper_queue_hit_test (not in state 6) and Shadow_queue_actor with 0x28 when f00 bit 1 is set.
 * The same function as st09's Stg_leaper_frame_update (identical asm: tools/families.py). */
void Stg_leaper_frame_update(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    MATRIX *mat;
    s32 scale[3];
    u32 phase;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    ((StgRec *)obj)->fB4 = 0x808080;
    obj->f75 = ((StgRec *)obj)->f74;
    Stg_start_hit_knockback((StgRec *)obj);
    ((StgRec *)obj)->fE8 = Chase_step_toward_player((u8 *)obj + 0xD8, (u8 *)obj); /* PS1-layout */
    PS1_FN(StgFn, St0e_leaper_mode_handlers[((StgRec *)obj)->f09])((StgRec *)obj);
    if (((StgRec *)obj)->f08 != 2) {
        *(Bytes8 *)&((St0eModelActor *)obj)->model.pos = *(Bytes8 *)&m->pos;
        mat = &((St0eModelActor *)obj)->model.rot;
        phase = *(u8 *)((u8 *)obj + 0xCC); /* PS1-layout */
        *(u8 *)((u8 *)obj + 0xCC) = phase + 1; /* PS1-layout */
        ((StgRec *)obj)->fAE += St0e_leaper_bob_steps[phase];
        *(u8 *)((u8 *)obj + 0xCC) &= 0x1F; /* PS1-layout */
        RotMatrixYXZ((SVECTOR *)&m->rot, mat);
        scale[0] = 0x200;
        scale[1] = 0x200;
        scale[2] = 0x200;
        ScaleMatrix(mat, (VECTOR *)scale);
        Stg_leaper_check_wall_and_ground((StgRec *)obj);
        if (((StgRec *)obj)->f09 != 6) {
            Stg_leaper_queue_hit_test((StgRec *)obj);
        }
        if (((StgRec *)obj)->f00 & 2) {
            Shadow_queue_actor((u8 *)obj, 0x28, 0x200, 0);
        }
    }
}

/* Picks the next action: 14 times in 16 (rand() & 0xF below 0xE) walk (mode 0, f44 = 0x64, f46 = f4E = 0, a random
 * turn side at +0xCD, a duration from St0e_leaper_action_durations at +0xCE); otherwise wait (mode 2, a duration from the same table at
 * fD0). Then state 0 and one Stg_leaper_frame_update. Called by the init and at the end of every mode.
 * Copies: st09, st0e, st13 (family 531). */
void Stg_leaper_pick_action(StgRec *rec) {
    u32 ce_val;
    u32 d0_val;

    if ((rand() & 0xF) < 0xE) {
        *((u8 *)rec + 0xCD) = rand() & 1; /* PS1-layout: a byte inside fCC */
        rec->vel_x = 0x64;
        rec->vel_y = 0;
        rec->accel_y = 0;
        ce_val = St0e_leaper_action_durations[rand() & 7];
        rec->f09 = 0;
        *(u16 *)((u8 *)rec + 0xCE) = ce_val; /* PS1-layout: a halfword inside fCC */
    } else {
        d0_val = St0e_leaper_action_durations[rand() & 7];
        rec->f09 = 2;
        *(u16 *)((u8 *)rec + 0xD0) = d0_val; /* PS1-layout: fD0 as u16 */
    }
    rec->state = 0;
    Stg_leaper_frame_update(rec);
}

/* Start an approach (mode 4) when the probe word fE8 is set: tilt f54 = 0x40, forward speed f44 = 0xC8, the rock step
 * +0x10A = 0x20, the approach count +0xD2 = 0x5A, f46 = f4E = 0, mode 4, state 0. Called from the walk step and the
 * mode-2 wait. Copies: st09, st0e, st13 (family 604). */
void Stg_leaper_start_approach(StgRec *rec) {
    if (rec->fE8 != 0) {
        rec->rot_x = 0x40;
        rec->vel_x = 0xC8;
        *(s16 *)((u8 *)rec + 0x10A) = 0x20; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0xD2) = 0x5A; /* PS1-layout */
        rec->vel_y = 0;
        rec->accel_y = 0;
        rec->f09 = 4;
        rec->state = 0;
    }
}

/* The Stg_start_hit_knockback family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* Responds to a hit by choosing a heading with Bearing_turn_quadrant and
 * starting motion and advancing the hit state. Shares its body with st09's
 * Stg_start_hit_knockback (tools/families.py). */
/* FAKEMATCH(D7, edited body): the motion member address is held across Bearing_turn_quadrant for the hit countdown store (2026-11-08). */
void Stg_start_hit_knockback(StgRec *rec) {
    s32 facing;
    StgTurnMotionCC *motion = &((StgTurnMotionRec *)rec)->motion;

    if ((rec->f09 != 6) && (rec->fF8 & 0x38000000)) {
        ((StgTurnMotionRec *)rec)->motion.proximity_flags = 0;
        facing = Bearing_turn_quadrant(&rec->pos, (u8 *)&((StgTurnMotionRec *)rec)->motion.hit_bearing, rec->f56, 0);
        if (facing & 0xFFFF0000) {
            rec->f56 = (facing + 0x800) & 0xFFF;
        } else {
            rec->f56 = facing;
        }
        rec->vel_x = 0x80; /* store order kept for the match: f44 first loads the 0x80 register before the -0x300 one */
        rec->vel_y = -0x300;
        rec->accel_y = 0x80;
        motion->hit_countdown = 8;
        rec->f74 = 1;
        Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, (s32) rec->vel_z);
        rec->f09 = 6;
        rec->state = 0;
        rec->vel_y = (u16) rec->vel_y + (u16) rec->accel_y;
    }
}

/* Checks ground contact and records the result in fEC. When ground
 * checking is enabled, copies the measured height or restores the
 * saved position if the height differs and restoration is enabled. Restores f54 before returning. */
/* FAKEMATCH(D7): the raw +0xCC block pointer (assigned before the Contact_move_actor call in C; the original calls Contact_move_actor at 0x8010647C and forms +0xCC at 0x8010648C) is held across Record_height_probe to its one use, the read-modify-write of the word at +0xEC (D7, refused 2026-10-26 / 11-02; R1/R2 cover typed real members only) */
void Stg_leaper_check_wall_and_ground(StgRec *rec) {
    StgMove *m;
    u32 saved_f54;
    u8 *blkCC;
    s32 ground_y;

    saved_f54 = (u16)rec->rot_x; /* NEEDED: without the (u16): 1 differing line (formlint) */
    rec->rot_x = 0;
    rec->fEC = 0;
    blkCC = (u8 *)rec + 0xCC; /* PS1-layout: the sub-record at +0xCC */
    if (Contact_move_actor((u8 *)rec) & 0xF00) {
        rec->fEC |= 1;
    }
    if ((s8)rec->f74 == 0) {
        ground_y = Record_height_probe((u8 *)rec);
        if (ground_y != ((StgMove *)rec)->pos2.y) {
            if (*(s8 *)((u8 *)rec + 0x75) /* PS1-layout */ == 0) {
                m = (StgMove *)rec;
                m->pos = m->pos2;
                m->fix = m->fix2;
                rec->fEC |= 4;
            }
        } else {
            rec->pos.y = ground_y;
            ((StgMove *)rec)->fix2.y = (u32)ground_y << 0x10;
        }
        *(u32 *)(blkCC + 0x20) /* PS1-layout */ |= 2;
    }
    rec->rot_x = saved_f54;
}

/* fF8 = 0; copies pos to +0xF0 and takes 0x28 off the halfword at +0xF2; Nearobj_append_single(rec + 0xF0, 0x28, 0, 0x8000,
 * f01, rec + 0xF8, (halfword at +0x108) | 0x04080000, 0x800000, 0). */
void Stg_leaper_queue_hit_test(StgRec *rec) {
    rec->fF8 = 0;
    *(StgPos *)((u8 *)rec + 0xF0) = ((StgMove *)rec)->pos; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0xF2) -= 0x28; /* PS1-layout */
    Nearobj_append_single((u8 *)rec + 0xF0 /* PS1-layout: the address of record +0xF0 (fF0) passed to Nearobj_append_single as a byte pointer */, 0x28, 0, 0x8000, rec->f01, (u8 *)rec + 0xF8 /* PS1-layout: the address of record +0xF8 (fF8) passed to Nearobj_append_single as a byte pointer */, *(u16 *)((u8 *)rec + 0x108) /* PS1-layout: a halfword over f108 and pad109 */ | 0x04080000, 0x800000, 0);
}

/* State 0: Stg_leaper_tilt_forward(rec); otherwise Stg_leaper_walk_step(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_tilt_forward(rec);
    } else {
        Stg_leaper_walk_step(rec);
    }
}

/* When f54 is 0xC0: state += 1; otherwise f54 += 0x20. */
void Stg_leaper_tilt_forward(StgRec *rec) {
    s16 current_f54;

    current_f54 = rec->rot_x;
    if (current_f54 == 0xC0) {
        rec->state += 1;
        return;
    }
    rec->rot_x = current_f54 + 0x20;
}

/* When Stg_leaper_check_blocked(rec) returns 0: the halfword at 0xCE decrements; when it reaches 0, Stg_leaper_pick_action(rec) and return.
 * Otherwise, when (rand() & 0xF) >= 0xA: f56 += 0x40 if the byte at 0xCD is non-zero, else f56 -= 0x40; f56 &= 0xFFF.
 * Then Actor_move_by_heading(rec, f44, f46, f48); Stg_leaper_start_approach(rec). */
void Stg_leaper_walk_step(StgRec *rec) {
    u16 cnt;

    if (Stg_leaper_check_blocked(rec) == 0) {
        cnt = *(u16 *)((u8 *)rec + 0xCE) /* PS1-layout */;
        cnt--;
        *(u16 *)((u8 *)rec + 0xCE) /* PS1-layout */ = cnt;
        if (cnt == 0) {
            Stg_leaper_pick_action(rec);
            return;
        }
        if ((rand() & 0xF) >= 0xA) {
            if (*(s8 *)((u8 *)rec + 0xCD) /* PS1-layout */ != 0) {
                rec->f56 += 0x40;
            } else {
                rec->f56 -= 0x40;
            }
            rec->f56 &= 0xFFF;
        }
        Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
        Stg_leaper_start_approach(rec);
    }
}

/* When fEC has mask 1: Stg_leaper_turn_back_start(rec), returns 1. When fEC has mask 4: Stg_leaper_leap_start(rec), returns -1. Otherwise returns 0. */
s32 Stg_leaper_check_blocked(StgRec *rec) {
    if (rec->fEC & 1) {
        Stg_leaper_turn_back_start(rec);
        return 1;
    }
    if (rec->fEC & 4) {
        Stg_leaper_leap_start(rec);
        return -1;
    }
    return 0;
}

/* Turn back at a wall (Stg_leaper_check_blocked, fEC bit 0): restores the position (8 bytes at +0x14) and the 16 bytes
 * after it from the previous frame's copies at +0x2C / +0x34, aims the target heading +0xD6 half a turn from f56,
 * then mode 1 (the turn-back step), state 0. Copies: st09, st0e, st13 (family 575). */
void Stg_leaper_turn_back_start(StgRec *rec) {
    rec->pos = ((StgMove *)rec)->pos2;
    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
    rec->f09 = 1;
    rec->state = 0;
    *(s16 *)((u8 *)rec + 0xD6) = (rec->f56 + 0x800) & 0xFFF; /* PS1-layout */
}

/* Leap off an edge (Stg_leaper_check_blocked, fEC bit 2) or at the end of an approach: forward speed f44 = 0x180,
 * upward speed f46 = -0x200 (negative Y is up), gravity f4E = 0x50, nose up f54 = 0xE80, sound 0x15C at the position,
 * airborne f74 = 1, one move (Actor_move_by_heading) and f46 += f4E. +0x108 keeps the state byte of the record at entry f02 of
 * the table Stage_class_60_kind_table holds; then mode 5 (the leap), state 0. Copies: st09, st0e, st13 (family 532). */
void Stg_leaper_leap_start(StgRec *rec) {
    u32 st;

    rec->vel_x = 0x180;
    rec->vel_y = -0x200;
    rec->accel_y = 0x50;
    rec->rot_x = 0xE80;
    Sound_queue_command_at(0x15C, &rec->pos);
    rec->f74 = 1;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
    rec->vel_y += rec->accel_y;
    st = PS1_P(StgRec, PS1_P(u32, Stage_class_60_kind_table)[rec->f02])->state;
    rec->f09 = 5;
    rec->state = 0;
    *(u16 *)((u8 *)rec + 0x108) = st; /* PS1-layout */
}

/* When the heading f56 has reached the target f0A of the sub-record at +0xCC (record +0xD6), calls Stg_leaper_pick_action; otherwise steps a nonzero
 * f54 by 0x20 (up from 0x800, down below it) and f56 by 0x40 toward the target, both masked 0xFFF. Family F537: st09 Stg_leaper_turn_back_step,
 * st0e Stg_leaper_turn_back_step, st13 Stg_leaper_turn_back_step. */
void Stg_leaper_turn_back_step(StgRec *actor) {
    StgSubCC *sub = (StgSubCC *)((u8 *)actor + 0xCC); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a1,a0,0xCC in the
                                                       * first branch's delay slot) and reads the target f0A (record +0xD6) through it (lh v0,0xA(a1)), with no call between */
    s16 turn;

    if (actor->f56 == sub->heading_target) {
        Stg_leaper_pick_action(actor);
        return;
    }
    turn = actor->rot_x;
    if (turn != 0) {
        if (turn >= 0x800) {
            actor->rot_x = turn + 0x20;
        } else {
            actor->rot_x = turn - 0x20;
        }
        actor->rot_x &= 0xFFF;
    }
    if (sub->heading_target < actor->f56) {
        actor->f56 -= 0x40;
    } else {
        actor->f56 += 0x40;
    }
    actor->f56 &= 0xFFF;
}

/* Modes 2 (wait) and 3 (rest after a landing): levels the tilt f54 by 0x20 toward 0 / 0x1000. When the counter (low
 * halfword at +0xD0) is already 0, picks the next action (Stg_leaper_pick_action) and returns; otherwise counts it down and, in
 * mode 2, tries to start an approach (Stg_leaper_start_approach; acts only when the probe word fE8 is set).
 * Copies: st09, st0e, st13 (family 555). */
void Stg_leaper_wait_step(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record at +0xCC, viewed as StgSubCC */
    s32 angle;

    angle = rec->rot_x;
    if (angle != 0) {
        if (angle >= 0x800) {
            rec->rot_x += 0x20;
        } else {
            rec->rot_x -= 0x20;
        }
        rec->rot_x &= 0xFFF;
    }
    if (*(u16 *)&sub->f04 == 0) { /* PS1-layout: the low halfword of the word at +0xD0 is the counter */
        Stg_leaper_pick_action(rec);
        return;
    }
    *(u16 *)&sub->f04 = *(u16 *)&sub->f04 - 1;
    if (rec->f09 == 2) {
        Stg_leaper_start_approach(rec);
    }
}

/* State 0: Stg_leaper_turn_to_player(rec); otherwise Stg_leaper_approach_step(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_b(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_turn_to_player(rec);
    } else {
        Stg_leaper_approach_step(rec);
    }
}

/* v = Bearing_step_yaw(&pos, Player_work_pos, f56, 0x80). When the low halfword of v is non-zero: f56 = (f56 + v) & 0xFFF. Otherwise state += 1. */
void Stg_leaper_turn_to_player(StgRec *rec) {
    s32 turn_step;

    turn_step = Bearing_step_yaw((SVECTOR *) &rec->pos, (SVECTOR *) Player_work_pos, rec->f56, 0x80);
    if (((u32)turn_step << 0x10) != 0) {
        rec->f56 = ((u16) rec->f56 + turn_step) & 0xFFF;
        return;
    }
    rec->state += 1;
}

/* When Stg_leaper_check_blocked(rec) returns 0: f54 += the halfword at 0x10A; that halfword becomes 0x20 when f54 is 0x40 and -0x20 when f54 is 0x180.
 * When the halfword at 0xD2 is non-zero: it decrements, Actor_move_by_heading(rec, f44, f46, f48), and Bearing_in_opposed_windows_vec(the vector at 0x1C, f56, 0x400, &Player_work.fix, D_800B5206[0], 0x800) is tested:
 * non-zero with f80 <= 0x9C40 calls Stg_leaper_leap_start(rec); zero with f80 > 0x3D08F falls to the exit below.
 * When the halfword at 0xD2 is 0 (or on that exit): the halfword at 0xD0 = 0x1E; f09 = 3; state = 0. */
void Stg_leaper_approach_step(StgRec *rec) {
    s16 turn;
    u32 left;
    u8 *pl = Player_work; /* PS1-layout: Player_work base, kept across the calls */

    if (Stg_leaper_check_blocked(rec) == 0) {
        turn = rec->rot_x + *(u16 *)((u8 *)rec + 0x10A); /* PS1-layout */
        rec->rot_x = turn;
        if (turn == 0x40) {
            *(u16 *)((u8 *)rec + 0x10A) = 0x20; /* PS1-layout */
        }
        if (rec->rot_x == 0x180) {
            *(s16 *)((u8 *)rec + 0x10A) = -0x20; /* PS1-layout */
        }
        left = *(u16 *)((u8 *)rec + 0xD2); /* PS1-layout */
        if (left != 0) {
            left--;
            *(u16 *)((u8 *)rec + 0xD2) = left; /* PS1-layout */
            Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&((PL_WORK *)pl)->fix, (s32) D_800B5206[0], 0x800) != 0) {
                if ((u32) rec->f80 <= 0x9C40U) {
                    Stg_leaper_leap_start(rec);
                }
            } else if ((u32) rec->f80 > 0x3D08FU) {
                goto block_10;
            }
        } else {
block_10:
            *(u16 *)((u8 *)rec + 0xD0) = 0x1E; /* PS1-layout */
            rec->f09 = 3;
            rec->state = 0;
        }
    }
}

/* State 0: Stg_leaper_leap_air(rec); otherwise Stg_leaper_leap_rebound_fall(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state_c(StgRec *rec) {
    if (rec->state == 0) {
        Stg_leaper_leap_air(rec);
    } else {
        Stg_leaper_leap_rebound_fall(rec);
    }
}

/* Sub-state 0 of the leap (mode 5): a wall (fEC bit 0) stops the forward speed f44. Landed (f74 is 0): +0x108 = 0,
 * then mode 3 (the rest) for 0x1E frames (+0xD0). A contact (fF8 mask 0x02000000): +0x108 = 0, half a turn of f56 and
 * the next sub-state. Otherwise one move (Actor_move_by_heading) and the gravity f4E added to the vertical speed f46.
 * Copies: st09, st0e, st13 (family 524). */
void Stg_leaper_leap_air(StgRec *rec) {
    if (rec->fEC & 1) {
        rec->vel_x = 0;
    }
    if ((s8) rec->f74 == 0) {
        *(s16 *)((u8 *)rec + 0xD0) = 0x1E; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x108) = 0; /* PS1-layout */
        rec->f09 = 3;
        rec->state = 0;
        return;
    }
    if (rec->fF8 & 0x02000000) {
        /* matching form: u8 `st` (as u32 or s32: 6 differing lines, same size) */
        u8 st = rec->state + 1;
        *(u16 *)((u8 *)rec + 0x108) = 0; /* PS1-layout */
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        rec->state = st;
        return;
    }
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, (s32) rec->vel_z);
    rec->vel_y += rec->accel_y;
}

/* When fEC has mask 1: f44 = 0. When the byte f74 is 0: the halfword at 0xD0 = 0x1E; f09 = 3; state = 0; return.
 * Otherwise Actor_move_by_heading(rec, f44, f46, f48) and f46 += f4E. */
void Stg_leaper_leap_rebound_fall(StgRec *rec) {
    if (rec->fEC & 1) {
        rec->vel_x = 0;
    }
    if ((s8) rec->f74 == 0) {
        *(s16 *)((u8 *)rec + 0xD0) = 0x1E; /* PS1-layout */
        rec->f09 = 3;
        rec->state = 0;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    rec->vel_y = (u16) rec->vel_y + (u16) rec->accel_y;
}

/* The halfword at 0xD4 decrements; f54 = (f54 + 0x200) & 0xFFF. Done when that halfword reaches 0, when fEC has mask 1, or when the byte f74 is 0.
 * When done: a record from Pool_take_small_effect() (if any) gets kind = 5, f2 = 0x80, f3 = 0 and the 8 bytes at f38 = pos; Stage_pickup_drop_first(arg0, &pos); f08 = 2; f09 = 0; state = 0.
 * Otherwise Actor_move_by_heading(arg0, f44, f46, f48) and f46 += f4E. */
void Stg_leaper_hit_spin_and_explode(StgRec *r) {
    u16 cnt;
    s32 done;
    StgFx *fx;

    cnt = *(u16 *)&r->fD4 - 1;
    done = cnt == 0;
    r->rot_x = (r->rot_x + 0x200) & 0xFFF;
    *(u16 *)&r->fD4 = cnt;
    if (r->fEC & 1) {
        done = 1;
    }
    if ((s8)r->f74 == 0) {
        done = 1;
    }
    if (done) {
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
    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
    r->vel_y = (u16)r->vel_y + r->accel_y;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_record_10C_free_6E34(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Returns whether Chase_step_toward_player(record_bytes + 0xCC, record_bytes) is non-zero. */
s32 Stg_hoverer_chase_step_nonzero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) != 0;
}

/* Returns whether Chase_step_toward_player(record_bytes + 0xCC, record_bytes) is zero. */
s32 Stg_hoverer_chase_step_zero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) == 0;
}

/* Init of a stage object: sets mask 0x06 of f00, f78 = St0e_hoverer_ground_probe_vector, a random heading f56 and phase fDC (rand() & 0xFFF), fB4 and fE4, calls
 * Chase_init on the sub-record at +0xCC, and keeps the height Record_height_probe returns in fDE; pos.y is clamped to at most height - 0x82
 * (fE0 = 0x82), else fE0 = pos.y - height; then the sub-record's f16 = -0x82 and f08 += 1. The second parameter is unused. Family F303: st03 Stg_hoverer_init,
 * st05 Stg_hoverer_init, st0e Stg_hoverer_init, st14 Stg_hoverer_init, st1a Stg_hoverer_init. */
void Stg_hoverer_init(StgRec *r, s32 unused) {
    StgSubCC *sub;
    s32 height;

    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, 0);
    r->f78 = PS1_A(St0e_hoverer_ground_probe_vector);
    r->f74 = 1;
    r->f0C = 0;
    r->vel_x = 0;
    r->f56 = rand() & 0xFFF;
    sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout; small Q5 (user 2026-11-11): one pass plus the f16 store, held in s1 across Record_height_probe as
                                         * in the asm. Chase_init takes u8 * for every record offset its callers pass, hence the cast at the pass */
    r->fB4 = 0x808080;
    r->fE4 = 0x02000000;
    Chase_init((u8 *)sub, 1, -0x60);
    r->fEC = 0;
    r->fE8 = 0;
    r->fDC = rand() & 0xFFF;
    height = Record_height_probe((u8 *)r);
    r->fDE = height;
    if ((s16)height - 0x82 < r->pos.y) {
        r->pos.y = height - 0x82;
        r->fE0 = 0x82;
    } else {
        r->fE0 = r->pos.y - height;
    }
    sub->f16 = -0x82;
    r->f08++;
}

/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; Position_add_rotated_offset moves the object and, while Contact_move_actor reports no hit, the height Record_height_probe returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and Math_round_fixed_to_s16 rounds the position.
 */
void Stg_hoverer_idle(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (Stg_hoverer_chase_step_nonzero((u8 *)r) != 0) {
        r->f09 = 1;
        r->vel_y = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->vel_x -= 5;
    if (r->vel_x < 0) {
        r->vel_x = 0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->vel_x, 0, 0);
    if (Contact_move_actor((u8 *)r) == 0) {
        h = Record_height_probe((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                sub->f12 += 0xA;
            } else {
                sub->f12 -= 0xA;
            }
        } else {
            sub->f12 = h;
        }
        r->f20 = ((u32)(sub->f12 + sub->f14) << 16) + (u32)(rsin(sub->f10) * 0x190);
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    }
}

s32 Map_reflect_collision_heading(u16 *angle, s32 flags);
/* Per-frame flight step of a stage record (r) with its sub-record at +0xCC: the vertical speed f46 steps toward the player's height (PL_WORK fix.y)
 * (clamped to 0xA0) and moves the sub-record's offset up to its cap; f20 = base + offset plus a sine bob. Both headings advance
 * and wrap to 12 bits (f56 spins, f66 turns toward the player via Bearing_step_yaw); f44 speeds up to 0xA0 and Position_add_rotated_offset moves r.
 * With no hit (Contact_move_actor) the base follows the ground height (Record_height_probe), else Map_reflect_collision_heading reacts to the hit on f66. */
/* The Stg_hoverer_chase_player family (same asm, tools/families.py --extent; m7-extfam1 r1): also st03, st05, st14, st1a, each in another file (refused as a frame sibling 2026-11-07). */
/* FAKEMATCH(frame-pad): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x20..0x2F (unused pad locals, refused 2026-11-03; no same-file frame sibling covers the gap, refused 2026-11-07) */
void Stg_hoverer_chase_player(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* the floor height as a halfword: the asm compares and stores its low 16 bits */
    s16 d; /* the height difference narrowed to 16 bits, as the asm tests it */
    s32 hit;
    s32 step;
    s16 limit;
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR here; /* written, never read: the original stores the position words' high halves at sp+0x18 */
    s32 pad[4]; /* never read or written: the frame bytes sp+0x20..0x2F */

    if (Stg_hoverer_chase_step_zero((u8 *)r) != 0) {
        r->f09 = 0;
    }
    r->fDC += 0x22;
    r->f20 = (u32)(r->fDE + r->fE0) << 16;
    step = 5;
    if ((s32)((u32)pl->fix.y - r->f20) < 0) {
        step = -5;
    }
    r->vel_y = r->vel_y + step;
    if (r->vel_y >= 0 ? r->vel_y > 0xA0 : -r->vel_y > 0xA0) {
        if (r->vel_y > 0) {
            r->vel_y = 0xA0;
        } else {
            r->vel_y = -0xA0;
        }
    }
    sub->f14 += r->vel_y >> 4;
    limit = sub->f16;
    if (sub->f14 > limit) {
        sub->f14 = limit;
        r->vel_y = 0;
    }
    r->f20 = ((u32)(sub->f12 + sub->f14) << 16);
    r->f20 += (u32)(rsin(sub->f10) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    here.vx = ((StgMove *)r)->fix.x >> 16;
    here.vy = ((StgMove *)r)->fix.y >> 16;
    here.vz = ((StgMove *)r)->fix.z >> 16;
    r->f66 = (r->f66 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f66, 0x20)) & 0xFFF;
    r->vel_x += 5;
    if (r->vel_x > 0xA0) {
        r->vel_x = 0xA0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->vel_x, 0, 0);
    hit = Contact_move_actor((u8 *)r);
    if (hit == 0) {
        h = Record_height_probe((u8 *)r);
        if ((s16)h != sub->f12) {
            d = h - sub->f12;
            if (d >= 0 ? d >= 0xB : -d >= 0xB) {
                if (d >= 0) {
                    sub->f12 += 0xA;
                } else {
                    sub->f12 -= 0xA;
                }
            } else {
                sub->f12 = h;
            }
            r->f20 = ((u32)(sub->f12 + sub->f14) << 16);
            r->f20 += (u32)(rsin(sub->f10) * 0x190);
            Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
        }
    } else {
        Map_reflect_collision_heading((u16 *)&r->f66, hit);
    }
}

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (Position_add_rotated_offset). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and Stage_pickup_drop_first is told of r and its position. Contact_move_actor runs on r every frame.
 * The same function as st03's Stg_hoverer_spin_then_release (identical asm: tools/families.py). */
void Stg_hoverer_spin_then_release(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->rot_x = r->rot_x + 0x190;
        Position_add_rotated_offset((s16 *)&r->pos, (s32 *)&((StgMove *)r)->fix, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x42;
            fx->pos = r->pos;
        }
        r->f08 = 2;
        Stage_pickup_drop_first(r, &r->pos);
    }
    Contact_move_actor((u8 *)r);
}

/* When fE8 is non-zero: mask 0x20000000 sets f0C = 1, f09 = 2 and f66 = Math_heading_xz(0, 0, the halfword at fF0, the halfword at fF4); mask 0x02000000 sets f09 = 2;
 * mask 0x08000000 together with any of 0x00FFFFFF sets f09 = 2.
 * Calls St0e_hoverer_mode_handlers[f09](rec); Nearobj_append_single(&pos, 0x20, 0, 0x8000, f01, rec + 0xE8, 0x04080000, 0x800000, 0); fE8 = 0. */
void Stg_hoverer_step(StgRec *rec, s32 unused) {
    u32 flags = rec->fE8;
    StgSubCC *s = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record at +0xCC, viewed as StgSubCC */

    if (flags != 0) {
        if (flags & 0x20000000) {
            rec->f0C = 1;
            rec->f09 = 2;
            rec->f66 = Math_heading_xz(0, 0, *(s16 *)&rec->fF0, *(s16 *)&rec->fF4);
        }
        if (rec->fE8 & 0x02000000) {
            rec->f09 = 2;
        }
        flags = rec->fE8;
        if ((flags & 0x08000000) && (flags & 0x00FFFFFF)) {
            rec->f09 = 2;
        }
    }
    PS1_FN(StgFn, St0e_hoverer_mode_handlers[rec->f09])(rec);
    Nearobj_append_single((u8 *)rec + 0x14 /* PS1-layout: the address of pos (+0x14) passed to Nearobj_append_single as a byte pointer */, 0x20, 0, 0x8000, rec->f01, (u8 *)s + 0x1C, 0x04080000, 0x800000, 0); /* PS1-layout: the address of +0x1C of the sub-record at +0xCC (fE8) passed to Nearobj_append_single as a byte pointer */
    s->f1C = 0;
}

/* Pool_defer_class60_free(rec). */
void St0e_defer_record_10C_free_764C(StgRec *rec, s32 unused) {
    Pool_defer_class60_free((u8 *)rec);
}

/* ObjCallR handler (objhdr.h): no result. */
void Stg_hoverer_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    s32 rmtx[8];
    MATRIX *mtx;
    s32 v1C;
    s32 v20;
    s32 v24;
    s32 v28;
    s32 scale;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    v1C = rec->f1C;
    v20 = (s32)rec->f20;
    v24 = (s32)rec->f24;
    v28 = (s32)rec->f28;
    rec->f34 = v1C;
    ((StgMove *)rec)->fix2.y = v20;
    ((StgMove *)rec)->fix2.z = v24;
    rec->f40 = v28;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFnV1, St0e_hoverer_handlers[rec->f08])(rec, v28);
    *(Bytes8 *)&((St0eModelActor *)rec)->model.pos = *(Bytes8 *)&rec->pos;
    mtx = &((St0eModelActor *)rec)->model.rot;
    scale = ((StgRecPosHalves *)rec)->fE4_hi; /* PS1-layout: a halfword inside fE4 */
    rec->f8C = 0x1000;
    rec->f90 = 0;
    rec->f94 = 0x1000;
    rec->f98 = 0;
    rec->f9C = 0x1000;
    rec->fA0 = 0;
    *(s32 *)((u8 *)rec + 0xA4) = 0; /* PS1-layout: fA4 as s32 */
    rec->fA8 = 0;
    *(s32 *)((u8 *)rec + 0x100) = scale; /* PS1-layout: f100 as s32 */
    *(s32 *)((u8 *)rec + 0xFC) = scale; /* PS1-layout: fFC as s32 */
    rec->fF8 = scale;
    ScaleMatrix(mtx, (VECTOR *)((u8 *)rec + 0xF8)); /* PS1-layout: a VECTOR over fF8, fFC, padFD, f100 and pad101 */
    rmtx[0] = 0x1000;
    rmtx[1] = 0;
    rmtx[2] = 0x1000;
    rmtx[3] = 0;
    rmtx[4] = 0x1000;
    rmtx[5] = 0;
    rmtx[6] = 0;
    rmtx[7] = 0;
    RotMatrix((SVECTOR *)&((StgMove *)rec)->rot, (MATRIX *)rmtx);
    MulMatrix(mtx, (MATRIX *)rmtx);
    if (*(u8 *)rec & 2) {
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground((u8 *)rec + 0xAC, 0x30, 0x200, rec->f56); /* PS1-layout: the address of fAC passed to Shadow_queue_at_ground as a byte pointer */
    }
}

extern u32 St0e_stacked_billboard_states[];

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position and rotation and
 * the words f1C..f28 (to f34, fix2.y, fix2.z and f40), copies f0C to f0D and sets f0C to 1 when f54 differs from f5C, then
 * runs the state handler St0e_stacked_billboard_states[f08]. */
void St0e_step_object_save_prev_state(ObjHdr *obj) {
    s32 w1C;
    s32 w20;
    s32 w24;
    s32 w28;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    w1C = ((StgRec *)obj)->f1C;
    w20 = (s32)((StgRec *)obj)->f20;
    w24 = (s32)((StgRec *)obj)->f24;
    w28 = (s32)((StgRec *)obj)->f28;
    ((StgRec *)obj)->f34 = w1C;
    ((StgMove *)obj)->fix2.y = w20;
    ((StgMove *)obj)->fix2.z = w24;
    ((StgRec *)obj)->f40 = w28;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->f0D = ((StgRec *)obj)->f0C;
    if (((StgRec *)obj)->rot_x != ((StgRec *)obj)->prev_rot_x) {
        ((StgRec *)obj)->f0C = 1;
    }
    PS1_FN(StgFn, St0e_stacked_billboard_states[((StgRec *)obj)->f08])((StgRec *)obj);
}

/* Sets the starting pose and draw matrix for the stacked billboards.
 * Copies the model state and mode before enabling the draw callback. */
void St0e_init_stacked_billboards(StgRec *rec) {
    s32 matrix_scale[4];
    MATRIX *matrix;
    u32 model_mode;

    *(StgPos *)&((St0eModelActor *)rec)->model.pos = rec->pos;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    matrix = &((St0eModelActor *)rec)->model.rot;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, matrix);
    matrix_scale[0] = 0x1000;
    matrix_scale[1] = 0x1000;
    matrix_scale[2] = 0x1000;
    ScaleMatrix(matrix, (VECTOR *)matrix_scale);
    rec->f08 = 1;
    rec->fB4 = 0x808080;
    rec->f78 = 0;
    rec->f73 = PS1_P(StgRec, PS1_P(u32, Stage_class_60_kind_table)[rec->f02])->state;
    model_mode = PS1_P(StgRec, PS1_P(u32, Stage_class_60_kind_table)[rec->f02])->f08; /* read before the fD4 store: kept for the match */
    rec->fD4 = 0;
    rec->f6E = model_mode;
}

/* Submits three Cardon billboards at the object's height and at offsets of 0xB4. Scene flag 0x60F
 * makes the object pitch forward each frame. */
void Stg_draw_cardon_stacked_billboards(StgRec *rec) {
    s32 scale[3];
    MATRIX *matrix;
    u8 *draw_pos;
    u8 *render_state;

    draw_pos = (u8 *)rec + 0xCC; /* PS1-layout: the sub-record at +0xCC */
    if (Sce_flag_test(0x60F) != 0) {
        *(u16 *)&rec->rot_x = ((*(u16 *)&rec->rot_x + 0x1E) & 0xFFF);
    }
    matrix = &((St0eModelActor *)rec)->model.rot;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, matrix);
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix(matrix, (VECTOR *)scale);
    *(Bytes8 *)&((St0eModelActor *)rec)->model.pos = *(Bytes8 *)&rec->pos;
    *(Bytes8 *)((u8 *)rec + 0xCC) = *(Bytes8 *)&rec->pos; /* PS1-layout: an 8-byte copy over fCC and fD0 */
    render_state = (u8 *)rec + 0xD4; /* PS1-layout: the sub-record at +0xD4 */
    Nearobj_append_single(draw_pos, 0x78, 0, 0x8000, rec->f01, render_state, *(s8 *)((u8 *)rec + 0x73) | 0x05000000, 0, 0x80); /* PS1-layout: a byte inside f70 */
    *(Bytes8 *)((u8 *)rec + 0xCC) = *(Bytes8 *)&rec->pos; /* PS1-layout: an 8-byte copy over fCC and fD0 */
    *(u16 *)&rec->fD0 = (*(u16 *)&rec->fD0 + 0xB4);
    Nearobj_append_single(draw_pos, 0x78, 0, 0x8000, rec->f01, render_state, *(s8 *)((u8 *)rec + 0x73) | 0x05000000, 0, 0x80); /* PS1-layout: a byte inside f70 */
    *(Bytes8 *)((u8 *)rec + 0xCC) = *(Bytes8 *)&rec->pos; /* PS1-layout: an 8-byte copy over fCC and fD0 */
    *(u16 *)&rec->fD0 = (*(u16 *)&rec->fD0 - 0xB4);
    Nearobj_append_single(draw_pos, 0x78, 0, 0x8000, rec->f01, render_state, *(s8 *)((u8 *)rec + 0x73) | 0x05000000, 0, 0x80); /* PS1-layout: a byte inside f70 */
    rec->fD4 = 0;
}

/* Pool_defer_class20_free(record_bytes). */
void St0e_defer_record_3C0_free_7B94(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    Pool_defer_class20_free(record_bytes);
}

extern u32 St0e_pool_60_kind_1C_subhandlers[];

/* An outer handler of the object table St0e_pool_60_handlers (entry 0x1C; the sibling of St0e_step_object_save_prev_state, entry 0x1B), per frame: saves the position
 * (8 bytes, unaligned) and the four words +0x1C..+0x28 of the last frame (one StgQuad) to +0x2C..+0x40 (PS1-layout: the second copy of the motion block),
 * runs the kind handler St0e_pool_60_kind_1C_subhandlers[f03] (kind 3 St0e_dispatch_cardon_hit_reaction_markers, the hurtable marker object; kind 4 St0e_step_and_build_rotation; the others empty) and
 * clears the hit word +0xD4. The plain form matches. */
void St0e_step_object_kind_save_prev_pos(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;

    ((StgMove *)obj)->pos2 = obj->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    PS1_FN(StgFn, St0e_pool_60_kind_1C_subhandlers[obj->f03])(obj);
    obj->fD4 = 0;
}

/* Slot 0 of the object kind table St0e_pool_60_kind_1C_subhandlers returns without updating the record. */
void St0e_idle_object_kind_0(StgRec *unused) {}

/* Slot 1 of the object kind table St0e_pool_60_kind_1C_subhandlers returns without updating the record. */
void St0e_idle_object_kind_1(StgRec *unused) {}

/* Slot 2 of the object kind table St0e_pool_60_kind_1C_subhandlers returns without updating the record. */
void St0e_idle_object_kind_2(StgRec *unused) {}

/* Runs the state handler of a stage record: calls the function that the table St0e_hit_reaction_marker_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_cardon_hit_reaction_markers(StgRec *obj) {
    PS1_FN(StgFn, St0e_hit_reaction_marker_states[obj->f08])(obj);
}

/* The init (St0e_hit_reaction_marker_states[0], state 0) of the hurtable object that Stg_step_cardon_hit_reaction_and_markers steps (state 1): saves its position to +0xAC,
 * clears its angles, speeds and +0x64/+0x70 words, registers it (Table_lookup_entry_stage), builds a unit-scale matrix at +0x8C, sets
 * light 0x808080, state 1 and hit points 1, enables the marker block at +0xCC and calls Stage_idx_swap_node(tile, 0x31802) or
 * (tile, 0x31702) on one of two fixed points' tiles, picked by the heading +0x56. What the object is in the game is not known. */
void St0e_init_hurtable_marker_object(StgRec *object) {
    s32 scale[3];
    s16 spawn_position[3];
    MATRIX *matrix;
    St0eMarkerBlock *marker;

    *(Bytes8 *)&((St0eModelActor *)object)->model.pos = *(Bytes8 *)&object->pos;
    *(u16 *)&object->rot_x = 0;
    *(u16 *)&object->rot_z = 0;
    STG_SET_HALF_PAIR(object->vel_x, object->vel_y, 0, 0);
    STG_SET_HALF_PAIR(object->vel_z, object->f4A, 0, 0);
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    STG_SET_BYTE_QUAD(object->f70, object->f71, object->f72, object->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(object->f74, object->f75, object->f76, object->f77, 0, 0, 0, 0);
    object->f00 |= 6;
    Table_lookup_entry_stage((u8 *)object, (u8 *)object + 3); /* PS1-layout */
    matrix = &((St0eModelActor *)object)->model.rot;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)object)->rot, matrix);
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix(matrix, (VECTOR *)scale);
    object->fB4 = 0x808080;
    object->f08 = 1;
    object->f6E = 1;
    object->f78 = 0;
    marker = (St0eMarkerBlock *)((u8 *)object + 0xCC); /* PS1-layout */
    marker->enabled = 1;
    if (object->f56 == 0) {
        spawn_position[0] = -0xB00;
        spawn_position[1] = -0x181;
        spawn_position[2] = -0xD00;
        Stage_idx_swap_node(Map_tile_in_stage_rect(1, spawn_position), 0x31802);
    } else {
        spawn_position[0] = -0x1B00;
        spawn_position[1] = -0x181;
        spawn_position[2] = -0x1100;
        Stage_idx_swap_node(Map_tile_in_stage_rect(1, spawn_position), 0x31702);
    }
    marker->hit = 0;
}

/* The per-frame step of a stage object that can be hurt (st0e; a handler of the overlay's object table). The word at +0xD4 is the hit word: the low 24 bits are the
 * damage taken this frame and bit 0x20000000 marks a hit that only changes the state. With damage the hit sound 0xA0 plays at the object's position and, when the
 * bearing test Bearing_turn_quadrant passes, the hit points (+0x6E) drop by the damage: at zero or below the state (+9) becomes 1 and the turn speed (+0x4C) is cleared;
 * otherwise state 2 is entered; if it already was state 2 and the previous angle (+0x5C) is at least 0x1000 and below the current one (+0x54, the first angle of
 * the matrix) the turn goes on (+0x4C grows by 5), anything else restarts the motion (+0x4C = 5, both angles and the sub-state cleared). The handler of the state, St0e_hit_reaction_marker_modes[state], then runs; the rest builds the object's matrix (angles at
 * +0x54, unit scale at +0x8C), copies the position to +0xAC and, while the marker block at +0xCC has its flag byte (+0x2F) set, draws the pair of 0x78-wide
 * markers at the object's position, 0x78 and 0x168 above it. The kind of object is unknown. */
void Stg_step_cardon_hit_reaction_and_markers(StgRec *obj) {
    u8 *marker = (u8 *)obj + 0xCC; /* PS1-layout: the marker block (position halfwords, +0x28 and +0x2E counters, +0x2F flag) */
    u32 hit = obj->fD4;
    u32 damage;
    s32 scale[3];
    MATRIX *mat;

    if (!(hit & 0x20000000)) {
        damage = hit & 0x00FFFFFF; /* the low 24 bits, not an OT link */
        if (damage != 0) {
            Sound_queue_command_at(0xA0, &obj->pos);
            if (((u32)Bearing_turn_quadrant(&obj->pos, (u8 *)obj + 0xDC /* PS1-layout: the bearing record the callee reads */, obj->f56, 0) >> 16) == 0) {
                obj->f6E = obj->f6E - damage;
                if (obj->f6E <= 0) {
                    obj->f09 = 1;
                    obj->accel_x = 0;
                } else {
                    if (obj->f09 == 2) {
                        /* f54 > f5C is the written operand order of the match */
                        if (obj->rot_x > obj->prev_rot_x && obj->prev_rot_x >= 0x1000) {
                            *(s16 *)&obj->fF4 = 0;
                            obj->state = 1;
                            obj->accel_x = obj->accel_x + 5;
                        } else {
                            *(u8 *)(marker + 0x2E) = 0; /* PS1-layout */
                            obj->accel_x = 5;
                            *(u16 *)(marker + 0x28) = 0; /* PS1-layout */
                            obj->rot_x = 0;
                            obj->prev_rot_x = 0;
                            obj->state = 0;
                        }
                    } else {
                        *((u8 *)obj + 0xFA) = 0; /* PS1-layout: the byte the marker block calls +0x2E */
                        obj->accel_x = 5;
                        *(s16 *)&obj->fF4 = 0;
                        obj->rot_x = 0;
                        obj->prev_rot_x = 0;
                        obj->state = 0;
                    }
                    obj->f09 = 2;
                }
            }
        }
    } else if (((u32)Bearing_turn_quadrant(&obj->pos, (u8 *)obj + 0xDC /* PS1-layout: the bearing record the callee reads */, obj->f56, 0) >> 16) == 0) {
        obj->f09 = 1;
    }
    PS1_FN(StgFn, St0e_hit_reaction_marker_modes[obj->f09])(obj);
    mat = &((St0eModelActor *)obj)->model.rot;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)obj)->rot, mat);
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix(mat, (VECTOR *)scale);
    *(Bytes8 *)&((St0eModelActor *)obj)->model.pos = *(Bytes8 *)&obj->pos;
    Hit_queue_test((u8 *)obj, 1, -1, 0);
    if (((St0eMarkerBlock *)marker)->enabled != 0) {
        *(u16 *)marker = obj->pos.x;
        *(u16 *)(marker + 2) = obj->pos.y - 0x78; /* PS1-layout */
        *(u16 *)(marker + 4) = obj->pos.z; /* PS1-layout */
        Nearobj_append_single(marker, 0x78, 0, 0x8000, obj->f01, marker + 8, 0x04080000, 0x800000, 0x80); /* PS1-layout */
        *(u16 *)marker = obj->pos.x;
        *(u16 *)(marker + 2) = obj->pos.y - 0x168; /* PS1-layout */
        *(u16 *)(marker + 4) = obj->pos.z; /* PS1-layout */
        Nearobj_append_single(marker, 0x78, 0, 0x8000, obj->f01, marker + 8, 0x04080000, 0x800000, 0x80); /* PS1-layout */
    }
    *(s32 *)(marker + 8) = 0; /* PS1-layout */
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_record_3C0_free_8084(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Slot 0 of the spinning object table St0e_hit_reaction_marker_modes returns without updating the record. */
void St0e_idle_spinning_object_0(StgRec *unused) {}

/* Slows the object's pitch and resets its animation and marker at the end.
 * The heading chooses the location and tile effect used for the reset. */
void Stg_reset_cardon_spinning_object(StgRec *object) {
    s16 spawn_pos[3];
    u32 pitch_step;

    if (object->rot_x != 0xC00) {
        pitch_step = (u16) object->accel_x - 0xA; /* NEEDED: removing the u16 cast gives 1 line off, 256 / 256 B. */
        object->accel_x = pitch_step;
        object->rot_x = ((object->rot_x + pitch_step) & 0xFFF);
    }
    if (object->rot_x < 0xC00) {
        object->rot_x = 0;
        object->f03 = 8;
        Table_lookup_entry_stage((u8 *) object, &object->f03);
        object->f09 = 0;
        ((St0eMarkerBlock *)((u8 *)object + 0xCC))->enabled = 0; /* PS1-layout */
        Sound_queue_command_at(0x107, &((StgMove *) object)->pos);
        if (object->f56 == 0) {
            spawn_pos[0] = -0xB00;
            spawn_pos[1] = -0x181;
            spawn_pos[2] = -0xD00;
            Stage_idx_swap_node(Map_tile_in_stage_rect(1, spawn_pos), 0x30802);
        } else {
            spawn_pos[0] = -0x1B00;
            spawn_pos[1] = -0x181;
            spawn_pos[2] = -0x1100;
            Stage_idx_swap_node(Map_tile_in_stage_rect(1, spawn_pos), 0x30702);
        }
    }
}

/* The swinging hit actor's state block at +0xCC (per-kind record cast, form 2; fields match StgRec +0xCC..+0xF3). */
typedef struct {
    s32 f00;        /* 0x00 (StgRec +0xCC) */
    s32 f04;        /* 0x04 (+0xD0) */
    s16 f08;        /* 0x08 (+0xD4) */
    s16 f0A;        /* 0x0A (+0xD6) */
    u8 f0C;         /* 0x0C (+0xD8) */
    u8 f0D;         /* 0x0D (+0xD9) */
    u8 f0E;         /* 0x0E (+0xDA) */
    u8 f0F;         /* 0x0F (+0xDB) */
    s16 f10;        /* 0x10 (+0xDC) */
    s16 f12;        /* 0x12 (+0xDE) */
    s16 f14;        /* 0x14 (+0xE0) */
    s16 f16;        /* 0x16 (+0xE2) */
    u32 f18;        /* 0x18 (+0xE4) */
    u32 f1C;        /* 0x1C (+0xE8) */
    u32 f20;        /* 0x20 (+0xEC) */
    u32 f24;        /* 0x24 (+0xF0) */
    s16 last_step;  /* 0x28 (+0xF4) */
    s16 f2A;        /* 0x2A (+0xF6) */
    s16 f2C;        /* 0x2C (+0xF8) */
    u8 swing_dir;   /* 0x2E (+0xFA) */
    u8 enabled;         /* 0x2F (+0xFB) */
} St0eSwingCC;
PS1_LAYOUT(St0eSwingCC, 0x30);

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    St0eSwingCC swing; /* 0xCC..0xFB */
} St0eSwingRec;
PS1_LAYOUT(St0eSwingRec, 0xFC);

/* Swing step of the hit actor: in state 0 at rest (f54 == 0), or in a later state once f5C and f54 are 0x801 or more apart, flips
 * swing_dir and ends the swing (f54 = 0, f09 = 0) when the step f4C is within 2 of last_step, else stores it; then f4C -= or += 1
 * by swing_dir, f5C = f54 and f54 -= f4C (mask 0xFFF). */
void St0e_step_hit_swing_decay(StgRec *rec) {
    St0eSwingCC *swing = &((St0eSwingRec *)rec)->swing;

    if (rec->state == 0) {
        if (rec->rot_x == 0) {
            swing->swing_dir ^= 1;
            if (abs(rec->accel_x - swing->last_step) < 3) {
                rec->rot_x = 0;
                rec->f09 = 0;
                return;
            }
            swing->last_step = rec->accel_x;
        }
    } else if (abs(rec->prev_rot_x - rec->rot_x) >= 0x801) {
        swing->swing_dir ^= 1;
        if (abs(rec->accel_x - swing->last_step) < 3) {
            rec->rot_x = 0;
            rec->f09 = 0;
            return;
        }
        swing->last_step = rec->accel_x;
    }
    if (swing->swing_dir) {
        rec->accel_x = rec->accel_x - 1;
    } else {
        rec->accel_x = rec->accel_x + 1;
    }
    rec->prev_rot_x = rec->rot_x;
    rec->rot_x = (rec->rot_x - rec->accel_x) & 0xFFF;
}

/* Calls St0e_tilting_object_handlers[f08](rec); RotMatrixYXZ(the rotation at 0x54, the matrix at 0x8C); ScaleMatrix(matrix, (0x1000, 0x1000, 0x1000)). */
void St0e_step_and_build_rotation(StgRec *rec) {
    s32 scale[3];
    MATRIX *m;

    PS1_FN(StgFn, St0e_tilting_object_handlers[rec->f08])(rec);
    m = &((St0eModelActor *)rec)->model.rot;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)rec)->rot, m);
    scale[0] = 0x1000;
    scale[1] = 0x1000;
    scale[2] = 0x1000;
    ScaleMatrix(m, (VECTOR *)scale);
}

/* Init: the position at 0xAC = pos; f54, f58, the words at 0x44, 0x48, 0x64 and 0x74 and f70 = 0; f00 |= 6; Table_lookup_entry_stage(rec, &f03); f08 = 1; f0D = 0x28; f09 = 0; fB4 = 0x2C808080; f0E = 0x78. */
void St0e_init_tilting_object(StgRec *rec) {
    *(Bytes8 *)&((St0eModelActor *)rec)->model.pos = *(Bytes8 *)&rec->pos;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    *(u8 *)rec |= 6;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: the address of f03 passed to Table_lookup_entry_stage as a byte pointer */
    rec->f08 = 1;
    rec->f0D = 0x28;
    rec->f09 = 0;
    rec->fB4 = 0x2C808080;
    rec->f0E = 0x78;
}

/* rot2 = rot; calls St0e_tilting_object_mode_handlers[f09](rec). */
void St0e_dispatch_mode_saving_rotation(StgRec *rec) {
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St0e_tilting_object_mode_handlers[rec->f09])(rec);
}

/* When Actor_position_distance(&Player_work, rec) is below 0x384 and Bearing_in_opposed_windows_vec(the vector at 0x1C, f56 + 0x400, 0x100, &Player_work.fix, D_800B5206[0], 0x800) is non-zero: f09 = 1,
 * then Stage_idx_swap_node(Map_tile_in_stage_rect(2, v), mask) with v = (-0x900, -0x12B, -0x2300) and mask = 0x60302 when f0C is 0, or v = (-0x1700, -0x2AB, -0x2300) and mask = 0x60402 otherwise. */
void St0e_wait_player_ahead_and_set_tile(StgRec *rec) {
    s16 probe_pos[3];

    if ((Actor_position_distance((Pos14 *)Player_work, (Pos14 *)rec) < 0x384) && (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56 + 0x400, 0x100, (VECTOR *)&((PL_WORK *)Player_work)->fix, (s32) D_800B5206[0], 0x800) != 0)) {
        rec->f09 = 1;
        if (rec->f0C == 0) {
            probe_pos[0] = -0x900;
            probe_pos[1] = -0x12B;
            probe_pos[2] = -0x2300;
            Stage_idx_swap_node(Map_tile_in_stage_rect(2, probe_pos), 0x60302);
        } else {
            probe_pos[0] = -0x1700;
            probe_pos[1] = -0x2AB;
            probe_pos[2] = -0x2300;
            Stage_idx_swap_node(Map_tile_in_stage_rect(2, probe_pos), 0x60402);
        }
    }
}

/* f58 = (f58 - 0x50) & 0xFFF; when (s16)f58 is below 0xC01: f58 = 0xC00 and f09 = 2. */
void St0e_step_tilt_z_to_C00(StgRec *rec) {
    u32 next_angle;

    next_angle = ((u16) rec->rot_z - 0x50) & 0xFFF;
    rec->rot_z = next_angle;
    if ((s16) next_angle < 0xC01) {
        rec->rot_z = 0xC00;
        rec->f09 = 2;
    }
}

/* Slot 2 of the tile tilt table St0e_tilting_object_mode_handlers returns without updating the record. */
void St0e_idle_tile_tilt_2(StgRec *unused) {}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_classE0_free_857C(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Slot 5 of the object kind table St0e_pool_60_kind_1C_subhandlers returns without updating the record. */
void St0e_idle_object_kind_5(StgRec *unused) {}

/* Slot 6 of the object kind table St0e_pool_60_kind_1C_subhandlers returns without updating the record. */
void St0e_idle_object_kind_6(StgRec *unused) {}

/* Slot 7 of the object kind table St0e_pool_60_kind_1C_subhandlers returns without updating the record. */
void St0e_idle_object_kind_7(StgRec *unused) {}

/* St0e_dispatch_cardon_hit_reaction_markers(rec). */
void St0e_run_cardon_hit_reaction_markers(StgRec *rec) {
    St0e_dispatch_cardon_hit_reaction_markers(rec);
}

/* Runs the state handler of a stage record: calls the function that the table St0e_cardon_burst_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_cardon_burst_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_cardon_burst_actor_handlers[obj->f08])(obj);
}

/* Init: f54, f58, f48, f46, f44, f50, f4E and f4C = 0; f00 |= 6; Table_lookup_entry_stage(arg0, 0); f78, f6E, f74, fE8 and fEC = 0; the low halfword of fF0 = 0; f08 = 1; f09 = 0; state = 0; f0B = 0. */
void St0e_init_cardon_burst_actor(StgRec *r) {
    r->rot_x = 0;
    r->rot_z = 0;
    r->vel_z = 0;
    r->vel_y = 0;
    r->vel_x = 0;
    r->f50 = 0;
    r->accel_y = 0;
    r->accel_x = 0;
    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f78 = 0;
    r->f6E = 0;
    r->f74 = 0;
    r->fE8 = 0;
    r->fEC = 0;
    *(u16 *)&r->fF0 = 0; /* the low halfword of fF0 only */
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f0B = 0;
}

/* Saves the Cardon actor transform and processes damage from its last hit.
 * While active, steps the repeated bursts, submits the collision volume and
 * prepares the rotated draw matrix at scale 0x200. */
void Stg_step_cardon_burst_actor(StgRec *rec) {
    VECTOR matrix_scale;
    MATRIX *matrix;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->fB4 = 0x808080;
    St0e_apply_burst_actor_damage(rec);
    if (rec->f08 != 2) {
        St0e_step_cardon_proximity_bursts(rec);
        rec->fE8 = 0;
        *(StgPos *)((u8 *)rec + 0xE0) = ((StgMove *)rec)->pos; /* PS1-layout */
        rec->fE2 = rec->fE2 - 0x80;
        Nearobj_append_single((u8 *)rec + 0xE0 /* PS1-layout */, 0x80, 0, 0x8000, rec->f01, (u8 *)rec + 0xE8 /* PS1-layout */, 0x04080000, 0, 0);
        *(StgPos *)&((St0eModelActor *)rec)->model.pos = ((StgMove *)rec)->pos;
        matrix = &((St0eModelActor *)rec)->model.rot;
        RotMatrix((SVECTOR *)&((StgMove *)rec)->rot, matrix);
        matrix_scale.vx = 0x200;
        matrix_scale.vy = 0x200;
        matrix_scale.vz = 0x200;
        ScaleMatrix(matrix, &matrix_scale);
        if (rec->f00 & 2) {
            Shadow_queue_actor((u8 *)rec, 0x80, 0x200, 0);
        }
    }
}

/* Accumulates damage and flashes the Cardon actor when hit. It
 * completes the remaining bursts and advances to removal when the
 * accumulated damage reaches the actor’s limit. */
void St0e_apply_burst_actor_damage(StgRec *rec) {
    u32 damage;
    StgFx *fx;

    damage = rec->fE8 & PSX_TAG_ADDR_MASK; /* the low 24 bits of the word at 0xE8 */
    if (damage != 0) {
        rec->f6E += damage;
        Sound_queue_command_at(0xA0, &rec->pos);
        rec->fB4 = 0x00FFFFFF; /* white */
        if (rec->f6E >= PS1_P(StgRec, PS1_P(u32, Stage_class_60_kind_table)[rec->f02])->f08 * 0x10) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0;
                fx->pos = rec->pos;
            }
            Stage_pickup_drop_first(rec, &rec->pos);
            if (St0e_child_spawn_count < 8) {
                do {
                    St0e_spawn_child_at_pos(rec);
                    St0e_child_spawn_count = St0e_child_spawn_count + 1;
                } while (St0e_child_spawn_count < 8);
            }
            Stg_spawn_cardon_scattered_bursts(rec);
            Stg_spawn_cardon_scattered_bursts(rec);
            Sound_queue_command_at(0x157, &rec->pos);
            rec->f08 = 2;
            rec->f09 = 0;
            rec->state = 0;
        }
    }
}

/* Emits repeated Cardon bursts while the actor is close enough.
 * Each burst plays a cue, picks the next delay and counts toward the
 * eight-burst limit. */
void St0e_step_cardon_proximity_bursts(StgRec *rec) {
    u32 delay;

    if (((u32)rec->f80 <= 0x22550FU) && (St0e_child_spawn_count < 8U)) {
        delay = *(u16 *)&rec->fF0;
        if (delay == 0) {
            *(u16 *)&rec->fF0 = St0e_proximity_burst_delays[rand() & 7];
            Sound_queue_command_at(0x157, &((StgMove *)rec)->pos);
            St0e_spawn_child_at_pos(rec);
            Stg_spawn_cardon_scattered_bursts(rec);
            St0e_child_spawn_count += 1;
            return;
        }
        *(u16 *)&rec->fF0 = delay - 1;
    }
}

/* A record from Pool_take_class20_actor() (if any) gets f00 = 1, f02 = 0x3E, f03 = 0, f08 = 0, f09 = 0, state = 0, f0B = 0, pos and fix copied from the argument, and f54, f56 and f58 = 0. */
void St0e_spawn_child_at_pos(StgRec *src) {
    StgRec *n = (StgRec *)Pool_take_class20_actor();

    if (n != NULL) {
        n->f00 = 1;
        n->f02 = 0x3E;
        n->f03 = 0;
        n->f08 = 0;
        n->f09 = 0;
        n->state = 0;
        n->f0B = 0;
        ((StgMove *)n)->pos = ((StgMove *)src)->pos;
        ((StgMove *)n)->fix = ((StgMove *)src)->fix;
        n->rot_x = 0;
        n->f56 = 0;
        n->rot_z = 0;
    }
}

/* Spawns two radial bursts for each effect ID 7 through 9, jittering their positions
 * independently around the Cardon object. */
void Stg_spawn_cardon_scattered_bursts(StgRec *rec) {
    Bytes8 burst_pos;
    s32 burst_id;
    u32 pass;

    pass = 0;
    do {
        burst_pos = *(Bytes8 *)&rec->pos;
        burst_id = pass + 7;
        /* matching form: the two `(s8)` casts (without one: 14 to 16 differing lines, 432 -> 428 B) */
        ((u16 *)&burst_pos)[0] += (s8)St0e_scattered_burst_position_offsets[rand() & 7];
        ((u16 *)&burst_pos)[1] += (s8)St0e_scattered_burst_position_offsets[rand() & 7];
        /* matching form: the `(s8)` cast (without it: 8 differing lines, 432 -> 424 B) */
        ((u16 *)&burst_pos)[2] += (s8)St0e_scattered_burst_position_offsets[rand() & 7];
        Stg_fx_spawn_radial_burst(0, burst_id, 1, &burst_pos);
        burst_pos = *(Bytes8 *)&rec->pos;
        pass += 1;
        /* matching form: the two `(s8)` casts (without one: 4 to 10 differing lines, 432 -> 428 B) */
        ((u16 *)&burst_pos)[0] += (s8)St0e_scattered_burst_position_offsets[rand() & 7];
        ((u16 *)&burst_pos)[1] += (s8)St0e_scattered_burst_position_offsets[rand() & 7];
        /* matching form: the `(s8)` cast (without it: 5 differing lines, 432 -> 424 B) */
        ((u16 *)&burst_pos)[2] += (s8)St0e_scattered_burst_position_offsets[rand() & 7];
        Stg_fx_spawn_radial_burst(0, burst_id, 1, &burst_pos);
    } while (pass < 3U);
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0e_defer_record_10C_free_8C94(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St0e_interaction_prompt_states[];

/* pos2 = pos; fix2 = fix; calls St0e_interaction_prompt_states[f08](rec). */
void St0e_run_cardon_interaction_prompt(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    PS1_FN(StgFn, St0e_interaction_prompt_states[rec->f08])(rec);
}

/* Initializes the Cardon interaction prompt’s sprite and spawn
 * position. The record variant selects the first movement phase
 * before the prompt begins its interaction checks. */
void St0e_init_cardon_interaction_prompt(StgRec *rec) {
    /* PS1-layout: the words from 0xCC (the third is the one cleared last), the words over f44/f46, f48/f4A, f64/f66 and f74, and the bytes and halfwords from 0x90 to 0x98 */
    s32 *tail = (s32 *)((u8 *)rec + 0xCC); /* PS1-layout */

    rec->f88 = 0x3DC8000B;
    ((St0ePromptRec *)rec)->sprite.u = 0xA0;
    ((St0ePromptRec *)rec)->sprite.v = 0xC0;
    *(s16 *)((u8 *)rec + 0x98) = 0x18; /* PS1-layout */
    rec->f8C = 0x2C808080;
    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->f00 |= 2;
    rec->f08++;
    if (rec->f03 != 0) {
        rec->f09 = 0;
    } else {
        rec->f09 = 1;
    }
    rec->vel_x = -0x28;
    rec->vel_y = -0x50;
    rec->vel_z = -0x28;
    rec->accel_y = 0xC;
    rec->f6E = 1;
    rec->f78 = 0;
    ((St0ePromptRec *)rec)->sprite.x = rec->pos.x;
    ((St0ePromptRec *)rec)->sprite.y = rec->pos.y;
    ((St0ePromptRec *)rec)->sprite.z = rec->pos.z;
    tail[2] = 0;
}

/* Updates and draws the Cardon prompt until its interaction latch is set. The interaction sets
 * the selected key flag and starts the first unused Moji scene from 0xB–0xD. */
void Stg_step_cardon_interaction_prompt(StgRec *rec) {
    u8 *prompt_block;

    prompt_block = (u8 *)rec + 0xCC; /* PS1-layout: the block at 0xCC (position copy, then +8 and +0x10) */
    if (rec->fD4 == 0) {
        if (rec->f09 == 0) {
            rec->pos.x = rec->pos.x + rec->vel_x; /* NEEDED: `rec->pos.x` is read again at each of its 3 uses, as the original does: a local for it changes 42 differing lines, size 568 -> 556 B */
            rec->pos.y = rec->pos.y + rec->vel_y;
            rec->pos.z = rec->pos.z + rec->vel_z; /* NEEDED: `rec->pos.z` is read again at each of its 3 uses, as the original does: a local for it changes 42 differing lines, size 568 -> 556 B */
            rec->vel_y = rec->vel_y + rec->accel_y;
            rec->f1C = (u32)rec->pos.x << 0x10;
            rec->f20 = (u32)rec->pos.y << 0x10;
            rec->f24 = (u32)rec->pos.z << 0x10;
            if (rec->pos.y >= 0) {
                rec->pos.y = -0x10;
                rec->f09 = rec->f09 + 1;
            }
        }
        ((St0ePromptRec *)rec)->sprite.x = rec->pos.x;
        ((St0ePromptRec *)rec)->sprite.y = rec->pos.y;
        ((St0ePromptRec *)rec)->sprite.z = rec->pos.z;
        *(Bytes8 *)prompt_block = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
        *(u16 *)(prompt_block + 2) = *(u16 *)(prompt_block + 2) - 0x20; /* PS1-layout */
        Nearobj_append_single((u8 *)prompt_block, 0x20, 0, 0xA000, rec->f01, prompt_block + 8, 0x04080000, 0, 0x80); /* PS1-layout */
        *(s32 *)(prompt_block + 8) = 0; /* PS1-layout */
        return;
    }
    if (rec->f0C == 1) {
        Sce_flag_set(0x52F);
    } else if (rec->f0C == 2) {
        Sce_flag_set(0x52E);
    } else if (rec->f0C == 3) {
        Sce_flag_set(0x530);
    }
    switch (rec->state) {
    case 0:
        if (Sce_flag_test(0x609) == 0) {
            Sce_flag_set(0x609);
            prompt_block[0x10] = 0xB; /* PS1-layout */
            rec->state = 1;
        } else if (Sce_flag_test(0x60A) == 0) {
            Sce_flag_set(0x60A);
            prompt_block[0x10] = 0xC; /* PS1-layout */
            rec->state = 1;
        } else if (Sce_flag_test(0x60B) == 0) {
            Sce_flag_set(0x60B);
            prompt_block[0x10] = 0xD; /* PS1-layout */
            rec->state = 1;
        }
        break;
    case 1:
        Moji_work_stop_all();
        Moji_start_stage_message(4, prompt_block[0x10]); /* PS1-layout */
        rec->f08 = rec->f08 + 1;
        break;
    }
}

/* Pool_defer_class60_free(rec). */
void St0e_defer_record_10C_free_9038(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table St0e_watch_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0e_dispatch_watch(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0e_watch_handlers[obj->f08])(obj);
}
