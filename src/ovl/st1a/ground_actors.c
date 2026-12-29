/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgactorinit.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "mojislot.h"
#include "stgqueue.h"
#include "gte.h"
#include "bearing.h"
#include "ovl/st1a_decls.h"
#include "ovl/stgacttail.h"
#include "gamehelpers.h"

/* Runs actor entry 2 through the scene's timed cues. At cue 0x10
 * it sets the animation, clears the sub-record state and starts the movement step. */
void MainGate_step_actor_kind_02(StgRec *actor, StgRec *scene, s16 *state_out) {
    switch (actor->f08) {
    case 0:
        MainGate_init_kind_table_actor(actor, state_out);
        actor->fFC = 0xC;
        actor->f0D = 0;
        actor->f0E = 0x1E;
        actor->f0F = 0;
        break;
    case 1:
        actor->prev_anim_id = 0xFF;
        if (scene->f09 == 5 && scene->f10 == 1) {
            actor->f08 += 1;
        }
        break;
    case 2:
        actor->prev_anim_id = 0xFF;
        if (scene->f09 == 5 && scene->f10 == 0xA) {
            actor->f08 += 1;
        }
        break;
    case 3:
        if (scene->f09 == 6 && scene->f10 == 1) {
            actor->f08 += 1;
        }
        break;
    case 4:
        if (scene->f09 == 0x10 && scene->f10 == 1) {
            actor->anim_id = 0x19;
            *state_out = 0;
            actor->f08 += 1;
        }
        break;
    case 5:
        actor->prev_anim_id = 0xFF;
        MainGate_step_actor_idle_toggle(actor);
        if (scene->f09 == 0x10 && scene->f10 == 0x1E) {
            actor->f08 += 1;
        }
        break;
    case 6:
        MainGate_step_actor_idle_toggle(actor);
        if (scene->f09 == 0x11 && scene->f10 == 1) {
            actor->f08 += 1;
        }
        break;
    }
}

/* Drives actor kind 3 from scene cues 6, 7 and 0x13. Selects
 * animation 0x14 at cue 7 and changes fFC at the last transition. */
void MainGate_step_actor_kind_03(StgRec *actor, StgRec *scene, s16 *sub) {
    switch (actor->f08) {
    case 0:
        MainGate_init_kind_table_actor(actor, sub);
        break;
    case 1:
        actor->prev_anim_id = 0xFF;
        /* Caching f09 changes five lines. Caching f10 changes 19 lines (252 to 232 B). */
        if (scene->f09 == 6 && scene->f10 == 5) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        if (scene->f09 == 7 && scene->f10 == 1) {
            actor->anim_id = 0x14;
            actor->prev_anim_id = 0xFF;
            *sub = 0;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 3:
        actor->prev_anim_id = 0xFF;
        if (scene->f09 == 0x13 && scene->f10 == 5) {
            actor->fFC = 0xF;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 4:
        break;
    }
}

/* Drives actor kind 4 through the late scene cues. Changes animation
 * on cues 0x1B and 0x1D, then waits for the animation to end. */
void MainGate_step_actor_kind_04(StgRec *actor, StgRec *scene, s16 *sub) {
    switch (actor->f08) {
    case 0:
        MainGate_init_kind_table_actor(actor, sub);
        break;
    case 1:
        /* Caching f09 changes five lines. Caching f10 changes 25 lines (284 to 264 B). */
        if (scene->f09 == 0x1B && scene->f10 == 0x96) {
            actor->anim_id = 8;
            actor->f08 += 1;
        }
        break;
    case 2:
        if (scene->f09 == 0x1B) {
            if (scene->f10 == 0xE6) {
                actor->anim_id = 0x13;
            }
        }
        if (scene->f09 == 0x1D && scene->f10 == 1) {
            actor->anim_id = 0;
            actor->f08 += 1;
        }
        break;
    case 3:
        if (scene->f09 == 0x1D && scene->f10 == 0xCD) {
            actor->anim_id = 8;
            actor->f08 += 1;
        }
        break;
    case 4:
        if (actor->fA7 == -1) {
            actor->prev_anim_id = 0xFF;
            actor->f08 += 1;
        }
        break;
    case 5:
        break;
    }
}

/* Alternates fFC between 1 and 0xB every fourth tick during the
 * active window, with random lengths for the active and pause windows. */
void MainGate_step_actor_idle_toggle(StgRec *actor) {
    /* Widening the first counter gives 10 differing lines (204 to 200 B). */
    s8 pause_left;
    /* Widening the decremented counter gives 13 differing lines (204 to 192 B). */
    s8 pause_next;
    /* Widening the toggle value gives 6 differing lines (204 B either way). */
    u8 next_mode;

    pause_left = actor->f0D;
    if (pause_left > 0) {
        pause_next = pause_left - 1;
        actor->f0D = pause_next;
        if (pause_next == 0) {
            actor->f0E = ((rand() & 0x1F) + 0x1E);
        }
    } else {
        if ((s8)actor->f0E > 0) {
            if (!(actor->f0F & 3)) {
                next_mode = 0xB;
                if (actor->fFC == 0xB) {
                    next_mode = 1;
                }
                actor->fFC = next_mode;
            }
            actor->f0E = (actor->f0E - 1);
            actor->f0F = (actor->f0F + 1);
            return;
        }
        actor->f0D = ((rand() & 0xF) + 0xF);
    }
}

/* Per-frame step: copies pos, fix and rot to pos2, fix2 and rot2, calls the handler
 * St1a_actor_slot_handlers[f03](rec), then with mask 0x2 of f00 set calls Shadow_queue_actor(rec, 0xC, 0x200, 0).
 * Entry of the kind table D_8012D624: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St1a_actor_slot_handlers[obj->f03])(obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
}

/* The interactive object's record through its position copy at +0x310 (a kind type, docs/record-kinds.md form 2: the handlers keep the
 * table's StgRec * and cast at the access; PS1_LAYOUT below). `near_pos` is the box corner turned by the heading plus the position:
 * Stg_interactive_object_setup builds and reads it, Stg_interactive_object_destroy drops its effect there (Stg_interactive_object_run hands its
 * address to Nearobj_append_single). The generic StgRec has the halfwords f310, f312 and the word f314 there. As st13's St13InteractRec. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    u16 f308;       /* 0x308, the group flags */
    u16 f30A;       /* 0x30A */
    s16 f30C;       /* 0x30C */
    s16 f30E;       /* 0x30E */
    StgPos near_pos; /* 0x310 */
} St1aInteractRec;
PS1_LAYOUT(St1aInteractRec, 0x318);
STATIC_ASSERT(STG_OFF(St1aInteractRec, f308) == 0x308, st1a_interact_off_308);
STATIC_ASSERT(STG_OFF(St1aInteractRec, near_pos) == 0x310, st1a_interact_off_310);

/* Init of an actor slot: flag bits 1 and 2, size words 0x200, colour 0x4210, height from Record_height_probe, the animation rows, group flags 0 and word
 * 0x08880000, the box (-0x30, -0x48, 0, 0x48) and Chase_init on +0x328. The position copy at +0x310 is the box turned by the heading f56
 * plus the record's position; f6E, fB0 and fB2 = descriptor byte 8 of D_80098844 (by f02).
 * Called by the object's slot 0 state (Stg_interactive_object_state in st00) and Stg_interactive_object_talk (f09 0): sets the interactive object's flags, box and animation rows. */
void Stg_interactive_object_setup(StgRec *obj) {
    StgBox318 *box = (StgBox318 *)((u8 *)obj + 0x318); /* PS1-layout: the box halfwords from +0x318 */
    StgPos *sum = &((St1aInteractRec *)obj)->near_pos; /* the position copy at +0x310 */
    StgPos turned;
    s32 height;
    s32 descriptor_value;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    height = Record_height_probe((u8 *)obj);
    obj->pos.y = height;
    obj->f20 = (u32)height << 0x10;
    obj->f78 = (s32)PS1_A(St1a_interactive_object_ground_probe_vector);
    obj->f10 = (s32)PS1_A(St1a_interactive_object_reach_box);
    obj->vel_x = 0xA;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f74 = 0;
    obj->f308 = 0;
    *sum = obj->pos;
    box->x = -0x30;
    box->y = -0x48;
    box->f6 = 0x48;
    obj->f31C = 0;
    STG_SET_HALF_PAIR(obj->f30C, obj->f30E, 0, 0x888);
    obj->f30A = 0;
    Chase_init((u8 *)obj + 0x328, 0, -0x60); /* PS1-layout: the address of f328 passed to Chase_init as a byte pointer */
    Stg_turn_offset_by_heading(&turned, obj->f56, box->x, box->y, (s16)obj->f31C);
    *sum = turned;
    sum->x += obj->pos.x;
    sum->y += obj->pos.y;
    sum->z += obj->pos.z;
    descriptor_value = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8];
    obj->f09 = 0;
    obj->f6E = descriptor_value;
    obj->fB0 = descriptor_value;
    obj->fB2 = descriptor_value;
}

/* A state handler of a stage object (f08 is the state, 0..10; every arm steps it): 0 and 1 run the set-up (Stg_interactive_object_setup, the first animation, flag 2 of the
 * flag halfword f308 when the pose is not ready), 2 waits until the player is bound to this object (the player's f184 holds its address) and
 * Stg_interactive_object_facing_test says so, 3 waits for the player's record, puts it in pose 3 (f448 0x30) and holds it, 5 and 8 start the second and third animations and wait
 * for the scene flag, 6 and 9 run an animation to its end (fA7 negative), 7 leaves through the door selected by f0D (0: a map jump with the byte f0E,
 * 1: a jump with 0, bit 0x80: a timed leave of ((f0D & 0x7F) << 8 | f0E) frames, else a leave to the place f0E unless it is -1, after the sound 0x400 + f0C), and 10
 * frees the player (Actor_work_clear) and goes back to state 1. After the switch the object's draw record is queued (Nearobj_append_single) and the word at +0x320 cleared. */
void Stg_interactive_object_state(StgRec *rec) {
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

/* Per frame: fAD = fAC and f15E = 0x4210. When f08 is nonzero mask 0x1 of the halfword f308 is
 * set if Chase_step_toward_player(rec + 0x328, rec) is nonzero, else cleared. Calls St1a_interactive_object_handlers[f08](rec),
 * then Hit_queue_test(rec, 1, -1, 0x01000000) when f08 is 0, else Nearobj_append_single on the group at
 * +0x308 with f01. When fAD equals (u8)fAC it calls Actor_anim_tick_b(rec); it ends by clearing the
 * word at +0x320.
 * Slot 1 of the interactive object's two-entry table St1a_actor_slot_handlers (slot 0 Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *obj) {
    u8 *group;

    obj->prev_anim_id = obj->anim_id;
    group = (u8 *)obj + 0x308; /* PS1-layout */
    obj->f15E = 0x4210;
    if (obj->f08 != 0) {
        if (Chase_step_toward_player((u8 *)obj + 0x328, (u8 *)obj) != 0) { /* PS1-layout */
            *(u16 *)group = *(u16 *)group | 1;
        } else {
            *(u16 *)group = *(u16 *)group & 0xFFFE;
        }
    }
    PS1_FN(StgFn, St1a_interactive_object_handlers[obj->f08])(obj);
    if (obj->f08 == 0) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x01000000);
    } else {
        Nearobj_append_single(group + 8 /* PS1-layout */, *(s16 *)(group + 0x16 /* PS1-layout */), 0, 0x8000, obj->f01, group + 0x18 /* PS1-layout */, *(s32 *)(group + 4 /* PS1-layout */), 0, 0);
    }
    if (obj->prev_anim_id == (u8)obj->anim_id) {
        Actor_anim_tick_b(obj);
    }
    *(s32 *)(group + 0x18) = 0; /* PS1-layout */
}

/* A timed step handler on f09, the state byte its countdown: 0 calls Stg_interactive_object_setup and animation 0; 1 waits until Player_work f184 holds this
 * record and Stg_interactive_object_facing_test answers nonzero in its low byte (else clears f184); 3 starts text slot 4, animation 1 and sound 0x103, then 4 clears
 * f184 and sets the countdown to 1; 5 counts it down and at 0 sets f08 = 1, f09 = 0, the countdown 0x2D and f30C/f30E = 2/0x48C. Family
 * F164: st00 Stg_interactive_object_talk, st09 Stg_interactive_object_talk, st0e Stg_interactive_object_talk, st13 Stg_interactive_object_talk, st14 Stg_interactive_object_talk, st1a Stg_interactive_object_talk, st1d Stg_interactive_object_talk.
 * Slot 0 of the interactive object's f08 table St1a_interactive_object_handlers: waits to be the player's selection, then shows text slot 4. */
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

/* Switch on f09: case 0 steps f09 and falls into case 1, which decrements the byte at +0x0A and,
 * when it reaches 0, sets f08 = 3 and f09 = 0. Always ends with Stg_interactive_object_take_damage(rec).
 * Slot 1 of the interactive object's f08 table St1a_interactive_object_handlers: ticks its countdown and steps on when it runs out; damage through func_80107488. */
void Stg_interactive_object_countdown(StgRec *rec) {
    u8 step = rec->f09;
    u8 left; /* NEEDED (formlint): as u32 or s32, 5 differing lines, 112 -> 108 B */

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = rec->state - 1; /* the countdown byte past f09 */
        rec->state = left;
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

/* Switch on f09. Case 0 steps f09 when mask 0x1 of f308 is set. Cases 1, 3 and 5 call
 * Stg_interactive_object_spawn_ahead(rec) and, when its low byte is nonzero, set the state byte to 4 and step f09.
 * Cases 2, 4 and 6 decrement the state byte and step f09 when it reaches 0. Case 7 sets f08 = 1,
 * f09 = 0 and the state byte to 0x1E. Always ends with Stg_interactive_object_take_damage(rec).
 * Slot 3 of the interactive object's f08 table St1a_interactive_object_handlers: once group flag 1 of +0x308 is set it tries a spawn (Stg_interactive_object_spawn_ahead) on each update; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_spawn_three(StgRec *rec) {
    u16 *flags = &rec->f308;

    switch (rec->f09) {
    case 0:
        if (*flags & 1) {
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        if (Stg_interactive_object_spawn_ahead(rec) & 0xFF) {
            rec->state = 4;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        rec->state = rec->state - 1;
        if (!(rec->state & 0xFF)) {
            rec->f09 = rec->f09 + 1;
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

/* Takes a record from Pool_take_small_effect(); when it is non-NULL it sets its kind = 5, f2 = 0x80, f3 =
 * 0 and f38 = the position at +0x310 of rec, then calls Stage_pickup_drop_first(rec, &pos) and
 * Pool_defer_class20_free(rec).
 * Slot 4 of the interactive object's f08 table St1a_interactive_object_handlers; Stg_interactive_object_take_damage selects it when f6E <= 0 after a hit. */
void Stg_interactive_object_destroy(StgRec *obj) {
    StgFx *fx = (StgFx *)Pool_take_small_effect();

    if (fx != 0) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0;
        fx->pos = ((St1aInteractRec *)obj)->near_pos;
        Stage_pickup_drop_first(obj, &obj->pos);
        Pool_defer_class20_free((u8 *)obj);
    }
}

/* Calls Pool_defer_class20_free(rec). */
void St1a_defer_record_3C0_free_D448(StgRec *obj) {
    Pool_defer_class20_free((u8 *)obj);
}

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. States 1 and 7 of Stg_interactive_object_state wait on it; they
 * test only the low byte. Written as an early return: a single `return a && b` form turns
 * into gcc's store-flag tail. */
s32 Stg_interactive_object_available(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Copies the position at +0x180 of rec to +0xC4 and the player's pos to the player's fC4, builds
 * the three halfwords {2, 9, 4} and calls Actor_probe_target_direction(rec, player, those, buffer); returns 0
 * when its result has mask 0x10 set, else 1. */
s32 Stg_interactive_object_facing_test(StgRec *obj) {
    s32 result_words[4];
    s16 test_params[3];

    ((StgProbeRec *)obj)->probe = obj->f180[0];
    ((PL_WORK *)Player_work)->fC4 = ((PL_WORK *)Player_work)->pos;
    test_params[0] = 2;
    test_params[1] = 9;
    test_params[2] = 4;
    if (Actor_probe_target_direction((u8 *)obj, Player_work, test_params, result_words) & 0x10) {
        return 0;
    }
    return 1;
}

/* The same function as st09's Stg_interactive_object_take_damage (identical asm: tools/families.py).
 * The same function as st00's Stg_interactive_object_take_damage (identical asm: tools/families.py). */
/* Applies the low 24-bit damage value when the packed flags allow it.
 * Saves prior life, sets the damage countdown and brightness, and selects
 * f08 = 4 on nonpositive life. The actor identity is unknown.
 * Called each frame by Stg_interactive_object_countdown and by slot 3 of the interactive object's f08 table St1a_interactive_object_handlers; at f6E <= 0 it selects slot 4. */
void Stg_interactive_object_take_damage(StgRec *rec) {
    u32 damage_amount;
    u32 damage_flags;

    damage_flags = *(u32 *)&rec->f320; /* vx and vy as one word */
    damage_amount = damage_flags & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((damage_amount != 0) && (damage_flags & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= damage_amount;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* Rotates an offset about Y and writes it to the vector at dst (also returned). When pz is
 * negative, pz and px are negated and 0x800 is added to the heading angle. The vector (px,
 * py, -pz) goes through a matrix built by RotMatrixY(heading) and ApplyMatrixSV.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
void *Stg_turn_offset_by_heading(void *dst, s32 angle, s16 pz, s16 py, s32 px) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    /* Widening the z component gives 13 differing lines (224 B either way). */
    s16 vz;
    /* Widening the x component gives 6 differing lines (224 to 220 B). */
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

/* The per-frame step of the record whose state table starts Stg_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St1a_chase_actor_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_chase_actor_states[obj->f08])(obj);
}

extern u8 St1a_actor_ground_probe_vector[];

/* Sets shield and motion fields from the actor type descriptor, including life and flags.
 * Runs bank/model setup and the animation helper, then enters state 1.
 * The life (byte +8 of the type record, times 16) fills both the life 0x6E and the gauge 0xB0; the chase result 0x358, the ground flags 0x35C,
 * the hit lanes 0x368 and the heading lanes 0x36C start cleared; the word 0x378 = byte +0xB of the type record | 0x01000000.
 * Same asm as st09's and st14's Stg_actor_init (they differ in the address stored at +0x78); functest src/pc/functest/st1a_Stg_actor_init.c. */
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
    actor->f78 = PS1_A(St1a_actor_ground_probe_vector);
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

/* Mode slot 1 of the actor (st1a St1a_chase_actor_states; slot 0 Stg_actor_init): the per-frame update. Saves pos/fix/rot to pos2/fix2/rot2, sets
 * f15E to 0x4210 and keeps fAC and f74, runs Stg_take_hit_stun_threshold and, unless f08 is 2, stores the Chase_step_toward_player chase result
 * at +0x358 and runs the f09 state St1a_chase_actor_modes[f09], then steps the animation, checks the ground (Stg_ground_check_flags) and queues
 * the shadow (Shadow_queue_actor, 0x78) when f00 bit 1 is set. */
void Stg_actor_update(StgRec *rec) {
    StgMove *mv = (StgMove *)rec;
    StgChase348 *tail = (StgChase348 *)((u8 *)rec + 0x348); /* PS1-layout; D7 ruling: a typed sub-record, two field uses (chase, hit) */

    mv->pos2 = mv->pos;
    mv->fix2 = mv->fix;
    mv->rot2 = mv->rot;
    rec->f15E = 0x4210;
    rec->prev_anim_id = rec->anim_id;
    rec->f75 = rec->f74;
    Stg_take_hit_stun_threshold(rec);
    if (rec->f08 != 2) {
        tail->hit = Chase_step_toward_player(tail->chase, (u8 *)rec);
        PS1_FN(StgFn, St1a_chase_actor_modes[rec->f09])(rec);
        if ((u8)rec->anim_id != rec->prev_anim_id) {
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        } else {
            Actor_anim_tick_b(rec);
        }
        Stg_ground_check_flags(rec);
        Stg_actor_queue_near_record(rec);
        if (rec->f00 & 2) {
            Shadow_queue_actor((u8 *)rec, 0x78, 0x200, 0);
        }
    }
}

/* Hit test on the hit word at +0x368: ignored in f09 6 and 8 (sound 0xA3). Stunned (f09 7) it takes the damage from
 * f6E and is defeated at 0 (an effect, Stage_pickup_drop_first, f08 2) or recovers past a threshold (f09 8); otherwise the hits add
 * up in fB2 and past 16 * byte 9 of its hit entry (or on mask 0x20000000) it is stunned (f09 6). Also in st14, st09. */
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
        ((StgRec386 *)r)->flinch_damage = t;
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
            ((StgRec386 *)r)->flinch_damage = 0;
            STG_SET_HALF_PAIR_WORD(r->f378, r->f37A, PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] | 0x01000000); /* the word over f378 and f37A */
            Stg_actor_hit_hop_start(r);
            r->f09 = 6;
            r->state = 0;
            return;
        }
        Sound_queue_command_at(0xA3, &r->pos);
    }
}

/* Calls Sound_queue_command_at(0x197, &pos), then Bearing_turn_quadrant(&pos, rec + 0x370, f56, 0); when its
 * result has any of mask 0xFFFF0000, f56 = (result + 0x800) & 0xFFF, else f56 = the result. Sets
 * f44 = 0x80, f46 = -0x280, f4E = 0x40 and calls Stg_actor_airborne_move(rec). */
void Stg_actor_hit_hop_start(void *arg) {
    StgRec *rec = (StgRec *)arg;
    StgPos *actor_pos;
    s32 heading_result;

    actor_pos = &rec->pos;
    Sound_queue_command_at(0x197, actor_pos);
    heading_result = Bearing_turn_quadrant(actor_pos, (u8 *)rec + 0x370 /* PS1-layout */, rec->f56, 0);
    if (heading_result & 0xFFFF0000) {
        rec->f56 = ((heading_result + 0x800) & 0xFFF);
    } else {
        rec->f56 = heading_result;
    }
    rec->vel_x = 0x80;
    rec->vel_y = -0x280;
    rec->accel_y = 0x40;
    Stg_actor_airborne_move(rec);
}

/* Queues the actor in the near-object table, once a frame from Stg_actor_update when f08 != 2: clears the word
 * at +0x368, copies pos to the StgPos at +0x360 and raises its y by 0x50 (negative Y is up), then appends it with
 * Nearobj_append_single(+0x360, 0x50, 0, 0x8000, f01, +0x368, the word f378 | 0x04080000, 0x800000, 0), which writes
 * nothing when the table already holds 64 entries. The same function as the st09 and st14 copies (identical asm). */
void Stg_actor_queue_near_record(StgRec *actor) {
    STG_SET_HALF_BYTE_BYTE(actor->f368, actor->f36A, actor->f36B, 0, 0, 0); /* the word at +0x368: f368, f36A and f36B */
    *(StgPos *)((u8 *)actor + 0x360) /* PS1-layout */ = ((StgMove *)actor)->pos;
    actor->f362 = actor->f362 - 0x50;
    Nearobj_append_single((u8 *)actor + 0x360 /* PS1-layout: the address of record +0x360 passed to Nearobj_append_single as a byte pointer */, 0x50, 0, 0x8000, actor->f01, (u8 *)actor + 0x368 /* PS1-layout: the address of record +0x368 (f368) passed to Nearobj_append_single as a byte pointer */, *(u32 *)((u8 *)actor + 0x378) /* PS1-layout: a word over f378 and f37A */ | 0x04080000, 0x800000, 0);
}

/* Ground check: builds a flag word at +0x35C (bit 0 when Contact_move_actor returns a bit in 0xF00). If f74 is 0, compares the
 * ground height from Record_height_probe with the halfword at +0x2E: equal snaps pos.y and fix.y to it; unequal with pad75[0] == 0
 * restores pos/fix from pos2/fix2 and sets bit 2 of the flag word. Then (still only when f74 is 0) sets bit 1 of the flag word. */
/* FAKEMATCH(ps1-split, D7, edited body): the flag word over f35C/f35E and over the tail's f14/f16 and the high half of f2C through PS1_SET_HALF_PAIR / PS1_OR_HALF_PAIR_WORD / PS1_GET_WORD_HI_S16 (R1, user 2026-11-19); the tail pointer taken before Contact_move_actor and used after it (D7, refused 2026-11-02). Functest st1a_Stg_ground_check_flags. */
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
void Stg_actor_try_start_chase(StgRec *obj) {
    if (*(u32 *)((u8 *)obj + 0x358) /* PS1-layout */ != 0) {
        obj->anim_id = 1;
        obj->vel_x = 0x20;
        obj->vel_y = 0;
        obj->accel_y = 0;
        obj->f09 = 3;
        obj->state = 0;
    }
}

/* Decrements the halfword f37C; at 0 it calls Stg_actor_start_walk(rec), else Stg_actor_try_start_chase(rec). */
void Stg_actor_idle_wait(StgRec *obj) {
    u16 countdown;

    countdown = obj->f37C - 1;
    obj->f37C = countdown;
    if (!(countdown & 0xFFFF)) {
        Stg_actor_start_walk(obj);
        return;
    }
    Stg_actor_try_start_chase(obj);
}

void Stg_actor_enter_idle(StgRec *obj);

/* When the word at +0x35C has mask 0x5 set it calls Stg_actor_start_turn_around(rec) and returns. Otherwise it
 * decrements f37E; at 0 it calls Stg_actor_enter_idle(rec) and returns; else Actor_move_by_heading(rec, f44,
 * f46, f48) and Stg_actor_try_start_chase(rec). */
void Stg_actor_walk_step(StgRec *obj) {
    u16 countdown;

    if (((StgTail348 *)((u8 *)obj + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        Stg_actor_start_turn_around(obj);
        return;
    }
    countdown = (u16) obj->f37E - 1;
    obj->f37E = countdown;
    if (countdown == 0) {
        Stg_actor_enter_idle(obj);
        return;
    }
    Actor_move_by_heading((u8 *)obj, (s32) obj->vel_x, (s32) obj->vel_y, (s32) obj->vel_z);
    Stg_actor_try_start_chase(obj);
}

/* Compares f56 with the halfword at +0x384: when equal it calls Stg_actor_start_walk(rec); otherwise
 * f56 moves by +0x10 when that halfword is >= f56, else by -0x10, then f56 &= 0xFFF and
 * Stg_actor_try_start_chase(rec) is called. */
void Stg_actor_turn_to_heading(StgRec *obj) {
    /* kept s16: widening changes the code (the function shrinks by 4 bytes) */
    s16 cur;
    s32 goal;

    cur = obj->f56;
    goal = *(s16 *)((u8 *)obj + 0x384); /* PS1-layout */
    if (cur == goal) {
        Stg_actor_start_walk(obj);
        return;
    }
    if (goal >= cur) {
        obj->f56 = cur + 0x10;
    } else {
        obj->f56 = cur - 0x10;
    }
    obj->f56 = (u16)obj->f56 & 0xFFF;
    Stg_actor_try_start_chase(obj);
}

/* When the word at +0x35C has mask 0x5 set it calls Stg_actor_start_turn_around(rec) and returns. Otherwise
 * f56 = (f56 + Bearing_step_yaw(&pos, &player pos, f56, 0x40)) & 0xFFF and Actor_move_by_heading(rec, f44,
 * f46, f48); then when Bearing_in_opposed_windows_vec(rec + 0x1C, f56, 0x400, &player fix, D_800B5206[0], 0x800)
 * is nonzero and (u32)f80 <= 0xF4240: f380 = 0x10, fAC = 2, f09 = 4, state = 0. */
void Stg_actor_chase_until_dash_range(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((StgTail348 *)((u8 *)obj + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        Stg_actor_start_turn_around(obj);
        return;
    }
    obj->f56 = ((u16)obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x40)) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, (s32)obj->vel_x, (s32)obj->vel_y, (s32)obj->vel_z);
    if ((Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400, (VECTOR *)&pl->fix, D_800B5206[0], 0x800) != 0) && ((u32)obj->f80 <= 0xF4240U)) {
        obj->f380 = 0x10;
        obj->anim_id = 2;
        obj->f09 = 4;
        obj->state = 0;
    }
}

/* Runs the state handler of a stage record: calls the function that the table St1a_dash_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St1a_dash_states[obj->state])(obj);
}

/* f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, 0x40)) & 0xFFF; calls Sound_queue_command_at(0x196,
 * &pos) when fA4 is 0 or 4. Decrements f380; at 0 it sets f380 = 0x3C, f44 = 0x200, f46 = 0, f4E
 * = 0, the word at +0x378 = byte 0xA of the type record | 0x01000000, and steps the state byte. */
void Stg_actor_dash_windup(StgRec *rec) {
    s32 play_sound;
    /* Widening the countdown gives 1 differing line (224 B either way). */
    u16 remaining;
    u32 anim_frame;
    u32 previous_state;
    u32 kind_byte;

    rec->f56 = (((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x40)) & 0xFFF);
    anim_frame = rec->fA4;
    play_sound = anim_frame == 0;
    if (anim_frame == 4) {
        play_sound = 1;
    }
    if (play_sound != 0) {
        Sound_queue_command_at(0x196, (StgPos *)&rec->pos);
    }
    remaining = rec->f380 - 1;
    rec->f380 = remaining;
    if (!(remaining & 0xFFFF)) {
        rec->f380 = 0x3C;
        rec->vel_x = 0x200;
        rec->vel_y = 0;
        rec->accel_y = 0;
        previous_state = rec->state;
        kind_byte = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA];
        rec->state = (previous_state + 1);
        STG_SET_HALF_PAIR_WORD(rec->f378, rec->f37A, kind_byte | 0x01000000);
    }
}

/* The fields of the +0x348 tail used by the hit handler. */
typedef struct {
    u8 pad0[0x30];
    u16 f378;
    u16 f37A;
    u8 pad34[4];
    s16 dash_timer;
    s16 f382;
} StgHitTail;
PS1_LAYOUT(StgHitTail, 0x3C);
STATIC_ASSERT(STG_OFF(StgHitTail, f378) == 0x30, st1a_hit_tail_f378);
STATIC_ASSERT(STG_OFF(StgHitTail, f37A) == 0x32, st1a_hit_tail_f37a);
STATIC_ASSERT(STG_OFF(StgHitTail, dash_timer) == 0x38, st1a_hit_tail_f380);

/* Hit test: the end flag is set when the word at +0x35C has mask 0x1 (with mask 0x80 of f06 it
 * also calls Camera_set_shake_from_distance(0x1E, 0x3E8, 0x1388, &pos)), when the same word has mask 0x4, or when
 * f380 decremented reaches 0; Sound_queue_command_at(0x196, &pos) is called when fA4 is 0 or 4. With the
 * flag set: fAC = 0, f380 = 0x30, the word at +0x378 = byte 0xB of the type record | 0x01000000,
 * state byte stepped and return; otherwise Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_dash_until_blocked(StgRec *rec) {
    s32 play_sound;
    s32 advance_state;
    /* Widening the countdown gives 1 differing line (312 B either way). */
    u16 remaining;
    u32 anim_frame;
    u32 previous_state;
    u32 kind_byte;
    StgHitTail *tail;

    advance_state = 0;
    tail = (StgHitTail *)((u8 *)rec + 0x348); /* PS1-layout: the sub-record at +0x348, viewed as StgHitTail */
    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags & 1) { /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */
        advance_state = 1;
        if (rec->f06 & 0x80) {
            Camera_set_shake_from_distance(0x1E, 0x3E8, 0x1388, (s16 *)&rec->pos); /* the position at +0x14 */
        }
    }
    anim_frame = rec->fA4;
    play_sound = anim_frame == 0;
    if (anim_frame == 4) {
        play_sound = 1;
    }
    if (play_sound != 0) {
        Sound_queue_command_at(0x196, (StgPos *)&rec->pos);
    }
    if (*(u32 *)((u8 *)tail + 0x14) & 4) { /* PS1-layout: a word over 0x35C and 0x35E */
        advance_state = 1;
    }
    remaining = tail->dash_timer - 1;
    tail->dash_timer = remaining;
    if (!(remaining & 0xFFFF)) {
        advance_state = 1;
    }
    if (advance_state != 0) {
        rec->anim_id = 0;
        kind_byte = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB];
        tail->dash_timer = 0x30;
        STG_SET_HALF_PAIR_WORD(tail->f378, tail->f37A, kind_byte | 0x01000000);
        previous_state = rec->state;
        rec->state = (previous_state + 1);
        return;
    }
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
}

/* Decrements the halfword f380; at 0 it calls Stg_actor_start_back_off(rec). */
void Stg_actor_dash_recover_wait(StgRec *obj) {
    u16 countdown;

    countdown = obj->f380 - 1;
    obj->f380 = countdown;
    if (!(countdown & 0xFFFF)) {
        Stg_actor_start_back_off((StgRec *)obj);
    }
}

/* Sets f44 = 0 when the word at +0x35C has mask 0x5 set. Decrements f382; at 0 it calls
 * Stg_actor_start_walk(rec) and returns; else f56 = (f56 + Bearing_step_yaw(&pos, &player pos, f56, 0x80))
 * & 0xFFF and Actor_move_by_heading(rec, f44, f46, f48). */
void Stg_actor_back_off_facing_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    /* Widening the countdown gives 8 differing lines (160 to 156 B). */
    u16 remaining;

    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 5) {
        rec->vel_x = 0;
    }
    remaining = rec->f382 - 1;
    rec->f382 = remaining;
    if (remaining == 0) {
        Stg_actor_start_walk(rec);
        return;
    }
    rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x80)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, (s32)rec->vel_x, (s32)rec->vel_y, (s32)rec->vel_z);
}

/* Calls Stg_actor_hit_hop_launch(rec) when the state byte is 0, else Stg_actor_hit_hop_land(rec). */
/* Calls the zero-state handler when state is zero; otherwise calls the other-state handler. */
void Stg_dispatch_zero_or_other_state(StgRec *obj) {
    if (obj->state == 0) {
        Stg_actor_hit_hop_launch(obj);
    } else {
        Stg_actor_hit_hop_land(obj);
    }
}

/* Applies the hop launch impulse (upward f46), then advances the actor. */

/* FAKEMATCH(F1, edited body): one-statement do/while boundary; ruling 2026-11-18. */
void Stg_actor_hit_hop_launch(StgRec *obj) {
    Stg_actor_hop_wall_stop(obj);
    if ((s8)obj->f74 == 0) {
            if (obj->f09 == 6) {
                obj->vel_x = 0x40;
                obj->vel_y = -0xe0;
            } else {
                obj->vel_x = 0x40;
                obj->vel_y = -0xa0;
            }
            obj->accel_y = 0x20;
        do { obj->state++; } while (0); /* F1: one-statement boundary. */
    }
    Stg_actor_airborne_move(obj);
}

/* Calls Stg_actor_hop_wall_stop(rec). When the signed byte f74 is 0: with f09 == 6 it sets fAC = 4, f09 =
 * 7, state = 0, otherwise it calls Stg_actor_start_turn_around(rec). When f74 is nonzero it calls
 * Stg_actor_airborne_move(rec). */
void Stg_actor_hit_hop_land(StgRec *obj) {
    Stg_actor_hop_wall_stop(obj);
    if ((s8) obj->f74 == 0) {
        if (obj->f09 == 6) {
            obj->anim_id = 4;
            obj->f09 = 7;
            obj->state = 0;
            return;
        }
        Stg_actor_start_turn_around(obj);
        return;
    }
    Stg_actor_airborne_move(obj);
}

/* When the word at +0x35C has mask 0x1 set, clears f44 and f48. */
void Stg_actor_hop_wall_stop(StgRec *obj) {
    if (((StgTail348 *)((u8 *)obj + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 1) {
        obj->vel_x = 0;
        obj->vel_z = 0;
    }
}

/* Sets f74 = 1, calls Actor_move_by_heading(rec, f44, f46, f48) and adds f4E to f46. */
void Stg_actor_airborne_move(StgRec *obj) {
    obj->f74 = 1;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, obj->vel_z);
    obj->vel_y = (u16) obj->vel_y + (u16) obj->accel_y;
}

/* The chase actor state table selects this empty callback.
 * St1a_chase_actor_modes word 7. */
void Stg_idle_chase_actor_7(StgRec *unused) {}

/* Sets f37C = 0x100, fAC = 0, f09 = 0, state = 0. */
void Stg_actor_enter_idle(StgRec *obj) {
    obj->f37C = 0x100;
    obj->anim_id = 0;
    obj->f09 = 0;
    obj->state = 0;
}

/* Sets fAC = 1, f44 = 0x18, f46 = 0, f4E = 0, f37E = 0x40, f09 = 1, state = 0. */
void Stg_actor_start_walk(StgRec *obj) {
    obj->anim_id = 1;
    obj->vel_x = 0x18;
    obj->vel_y = 0;
    obj->accel_y = 0;
    obj->f37E = 0x40;
    obj->f09 = 1;
    obj->state = 0;
}

/* Sets fAC = 1 (when it was not), f09 = 2, state = 0, and the halfword at +0x384 = (f56 + 0x800)
 * & 0xFFF. */
void Stg_actor_start_turn_around(StgRec *rec) {
    if ((u8) rec->anim_id != 1) {
        rec->anim_id = 1;
    }
    rec->f09 = 2;
    rec->state = 0;
    *(s16 *)((u8 *)rec + 0x384) = ((u16) rec->f56 + 0x800) & 0xFFF; /* PS1-layout */
}

/* Sets fAC = 2, f44 = -0x80, f382 = 0xC, f46 = 0, f4E = 0, f09 = 5, state = 0. */
void Stg_actor_start_back_off(StgRec *obj) {
    obj->anim_id = 2;
    obj->vel_x = -0x80;
    obj->f382 = 0xC;
    obj->vel_y = 0;
    obj->accel_y = 0;
    obj->f09 = 5;
    obj->state = 0;
}

/* State 2 of the actor's table (slot 0 Stg_actor_init, slot 1 its step): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* The group at +0x348 of the record (PS1-layout, partial): the flags (bit 0: fire the effect, bit 1: a second effect, bit 5: the touch test of the group at +0x388),
 * the colour halfwords and the vector the effects are fired from (a copy of f180[0], moved by the heading), then the two request words that are cleared every frame. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0xE];
    u16 attr0;        /* 0x10 */
    u8 pad12[2];
    s16 attr1;        /* 0x14 */
    u8 pad16[2];
    u16 vx;         /* 0x18 */
    u16 vy;         /* 0x1A */
    u16 vz;         /* 0x1C */
    u16 vw;         /* 0x1E */
    u32 fx0;        /* 0x20 */
    u8 pad24[0xC];
    u32 fx1;        /* 0x30 */
    u32 f34;        /* 0x34: the effect request at f30 is two words (Nearobj_append_single writes the second) */
} StgGrp348;
PS1_LAYOUT(StgGrp348, 0x38);

/* Per-frame run of a ground object (the single entry of D_8012D62C; identical asm to st09 and st13 Stg_ground_obj_run): saves the
 * motion block, runs St1a_ground_object_modes[f08] (entry 0 Stg_ground_obj_init), updates the animation, follows the ground height while f74 is 0
 * (more than 0x100 off clears f03; below it, rises 0x28 a frame) and queues a shadow (Shadow_queue_actor); with flag 1 / 2 of the group at
 * +0x348 it starts the 0x6E effect at f180[0] and the 0x50 effect 100 units ahead, then clears both request words. */
void Stg_ground_obj_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr; /* the table D_8012D62C calls it with the object header */
    StgGrp348 *grp;
    s32 ground;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f75 = obj->f74;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt, rand());
    PS1_FN(StgFn, St1a_ground_object_modes[obj->f08])(obj);
    grp = (StgGrp348 *)((u8 *)obj + 0x348); /* PS1-layout: the group at +0x348, viewed as StgGrp348 */
    ((StgMove *)obj)->fix.x = (u32)obj->pos.x << 16;
    ((StgMove *)obj)->fix.y = (u32)obj->pos.y << 16;
    ((StgMove *)obj)->fix.z = (u32)obj->pos.z << 16;
    if (Chase_step_toward_player((u8 *)obj + 0x388 /* PS1-layout: the 0x10-byte chase record at +0x388..+0x397, wider than f388 */, (u8 *)obj) != 0) {
        grp->flags |= 0x20;
    } else {
        grp->flags &= 0xFFDF;
    }
    if (obj->prev_anim_id != (u8)obj->anim_id) { /* (u8) kept on fAC (fAD is an u8 already): without it 22 differing lines, 828 -> 836 B */
        Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0); /* (u8) kept: without it 6 differing lines, 828 -> 836 B */
    } else {
        Actor_anim_tick_b(obj);
    }
    Contact_move_actor((u8 *)obj);
    ground = Record_height_probe((u8 *)obj);
    if (*(s8 *)&obj->f74 == 0) {
        if ((obj->pos.y - (s16)ground < 0 ? -(obj->pos.y - (s16)ground) : (obj->pos.y - (s16)ground)) > 0x100) { /* (s16)ground kept: the original narrows the height to a halfword; without it 13 to 18 differing lines, 828 -> 832 or 840 B */
            obj->f03 = 0;
        }
        if (obj->pos.y < (s16)ground) { /* (s16) kept: without it 16 differing lines, 828 -> 832 B */
            obj->pos.y += 0x28;
            if ((s16)ground < obj->pos.y) { /* (s16) kept: without it 6 differing lines */
                obj->pos.y = ground;
            }
        } else {
            obj->pos.y = ground;
        }
    }
    Shadow_queue_actor((u8 *)obj, 0x80, 0x200, 0);
    if (grp->flags & 1) {
        *(SVECTOR *)((u8 *)grp + 0x18) = obj->f180[0]; /* PS1-layout: the vector vx..vw */
        Nearobj_append_single((u8 *)grp + 0x18 /* PS1-layout: the vector vx..vw */, 0x6E, 0, 0x8000, obj->f01, (u8 *)grp + 0x20 /* PS1-layout: f20 and the word after it */, grp->attr0 | 0x04880000, 0x800000, 0);
        if (grp->flags & 2) {
            grp->vx += (rsin(obj->f56 + 0x800) * 100) >> 12;
            grp->vz += (rcos(obj->f56 + 0x800) * 100) >> 12;
            Nearobj_append_single((u8 *)grp + 0x18 /* PS1-layout: the vector vx..vw */, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x30 /* PS1-layout: f30 and the word after it */, grp->attr1 | 0x04880000, 0x800000, 0);
        }
    }
    grp->fx0 = 0;
    grp->fx1 = 0;
}

/* Initialiser: clears f54, f58, f64, f66 and f74/f75, sets bit 1 of f00 and f56 from f0C, calls Table_lookup_entry_stage, sets f158, f15A and f15C to
 * 0x200 and f15E to 0x4210, and calls Chase_init on +0x388. From the per-kind record D_80098844[f02] it takes byte 8 times 16 (stored in
 * f6E, fB0 and fB2) and the bytes 0xB and 0xC (f354.z and f35C). Sets pos.y to the ground height (Record_height_probe), f08 to 1, f09 and the
 * state to 0, calls Actor_anim_select_yaw_pose(rec, 5, 0), sets the sub-record f4 = 0xB4, f6 = 0 and flag bit 0, clears f350, f354.w, f35E and the words
 * at +0x368, +0x36C, +0x378 and +0x37C, and saves pos at +0x398. */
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
    rec->f78 = (s32)PS1_A(St1a_ground_object_ground_probe_vector);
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
    STG_SET_HALF_BYTE_BYTE(rec->f36C, rec->f36E, rec->f36F, 0, 0, 0);
    STG_SET_HALF_PAIR(rec->f378, rec->f37A, 0, 0);
    STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0, 0);
    rec->f350 = 0;
    *(StgPos *)((u8 *)rec + 0x398) = rec->pos; /* PS1-layout */
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
/* When f03 is nonzero and Math_distance_3s16_rec between pos and the point saved at +0x398 is 0xB or more: f08 = 6, f09 = 0. Otherwise Stg_enemy_hit_step
 * decides: a negative result gives f08 = 5, a positive one f08 = 2 and fAC = 0, both with f09 = 0. With a zero result and sub-record flag
 * 0x20 set, it adds Bearing_step_yaw(own pos, player pos, f56, 0x34) to f56 (mod 0x1000) and, when fA7 is negative, clears fAC and increments
 * f08. */
/* FAKEMATCH(D7): early address retained across calls, refused 2026-10-26. */
void Stg_ground_obj_mode1_watch(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s8 verdict; /* matching: verdict stays a signed byte (widening it removes the original sign extension of the call result, changes six listing lines and shrinks the function from 232 to 224 bytes) */

    if (rec->f03 != 0 && Math_distance_3s16_rec((u8 *)&rec->pos, (u8 *)rec + 0x398 /* PS1-layout */) >= 0xB) {
        rec->f08 = 6;
        rec->f09 = 0;
        return;
    }
    verdict = Stg_enemy_hit_step(rec);
    if (verdict != 0) {
        if (verdict < 0) {
            rec->f08 = 5;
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

/* Mode 2 of the ground object (f08 2: the shot sequence; its f09 steps aim at the player and spawn a shot): goes to mode 5 when
 * Stg_enemy_hit_step's byte is negative, else runs the f09 step, then counts down sub.f4 (the mode's timer) and f350 (the shot cooldown). */
void Stg_ground_obj_mode2_run(StgRec *rec) {
    if ((s8)Stg_enemy_hit_step(rec) < 0) {
        rec->f08 = 5;
        rec->f09 = 0;
        return;
    }
    PS1_FN(StgFn, St1a_ground_object_mode2_phases[rec->f09])(rec);
    if (rec->sub.f4 != 0) {
        rec->sub.f4 -= 1;
    }
    if (rec->f350 != 0) {
        rec->f350 -= 1;
    }
}

/* When fA7 is negative: sets fAC = 1, f350 = 0, sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E,
 * and increments f09. */
void Stg_ground_obj_mode2_start(StgRec *obj) {
    if (obj->fA7 < 0) {
        s32 n = obj->f09; /* read first and stored last, to match the load/store order */
        obj->anim_id = 1;
        obj->f350 = 0;
        n++;
        obj->sub.f4 = (STG_GET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt) /* the rand() halfword Stg_ground_obj_run stores */ & 0x1F) + 0x1E;
        obj->f09 = n;
    }
}

/* When fA7 is negative: takes Bearing_step_yaw(pos, Player_work_pos, f56, 0x400) as an s16 and, when its
 * absolute value is 0x69 or more, sets fAC = 0x10; then increments f09 either way. */
void Stg_ground_obj_mode2_pick_turn_anim(StgRec *rec) {
    s32 turn_step;

    if (rec->fA7 < 0) {
        /* Removing the signed-halfword conversion gives 3 differing lines (144 to 136 B). */
        turn_step = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x400);
        if (turn_step >= 0) {
            if (turn_step >= 0x69) {
                goto block_5;
            }
        } else if (-turn_step >= 0x69) {
block_5:
            rec->anim_id = 0x10;
        }
        rec->f09 = (rec->f09 + 1);
    }
}

/* Adds Bearing_step_yaw(pos, Player_work_pos, f56, 0x34) to f56 (mod 0x1000). When fA4 is 5 or 0x14,
 * calls Sound_queue_command_at(0x1B6, &pos). When the s16 result has an absolute value below 0x34, sets
 * fAC = 3 and increments f09. */
void Stg_ground_obj_mode2_aim_at_player(StgRec *rec) {
    s32 turn_step;
    s32 signed_step;
    u32 anim_frame;

    turn_step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x34);
    rec->f56 = (((u16) rec->f56 + turn_step) & 0xFFF);
    anim_frame = rec->fA4;
    if ((anim_frame == 5) || (anim_frame == 0x14)) {
        Sound_queue_command_at(0x1B6, &rec->pos);
    }
    /* Removing the signed-halfword conversion gives 9 differing lines (208 to 196 B). */
    signed_step = (s16) turn_step;
    if (signed_step >= 0) {
        if (signed_step < 0x34) {
            goto block_7;
        }
    } else if (-signed_step < 0x34) {
block_7:
        rec->anim_id = 3;
        rec->f09 = (rec->f09 + 1);
    }
}

/* When fA7 is negative and f350 is 0: takes a pool slot with Pool_take_class60_actor and, if it is non-
 * NULL, sets its flag = 1, kind = 9, byte 3 = 3, copies f180[1] to its pos, sets its fix to pos
 * << 16, calls Position_add_rotated_offset with f56 & 0xFFF, 0x800, 0x140, 0, and stores f56 in the halfword
 * at +0x64. Then, null or not, sets f350 = 0xF, fAC = 4 and increments f09. */
void Stg_ground_obj_mode2_fire_shot(StgRec *rec) {
    u8 *spawned;
    StgMove *m;

    if ((rec->fA7 < 0) && (rec->f350 == 0)) {
        spawned = Pool_take_class60_actor();
        if (spawned != NULL) {
            m = (StgMove *)spawned;
            ((ObjHdr *)spawned)->flag = 1;
            ((ObjHdr *)spawned)->kind = 9;
            ((ObjHdr *)spawned)->pad3 = 3;
            m->pos = *(StgPos *)&rec->f180[1];
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
            /* Caching both f56 reads gives 41 differing lines (260 B either way). */
            Position_add_rotated_offset((s16 *)&m->pos, (s32 *)&m->fix, rec->f56 & 0xFFF, 0x800, 0x140, 0);
            *(u16 *)(spawned + 0x64) = rec->f56; /* PS1-layout: a u16 store; StgRec f64 is s16 (subreclint cast-sign, m7-subrec68) */
        }
        rec->f350 = 0xF;
        rec->anim_id = 4;
        rec->f09 = (rec->f09 + 1);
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
            rec->sub.flags = rec->sub.flags & 0xFFFD;
            return;
        }
    } else if ((s8)Stg_enemy_hit_step(rec) < 0) { /* Removing the signed-byte conversion gives 7 differing lines (168 to 164 B). */
        rec->f08 = 5;
        rec->f09 = 0;
        return;
    }
    PS1_FN(StgFn, St1a_ground_object_mode3_phases[rec->f09])(rec);
}

/* Mode 3 step 0: fAC = 5, sub flag 2 set, the timer sub.f4 = (the halfword at +0x34A & 0x1F) + 0x1E; next step. */
void Stg_ground_obj_mode3_start(StgRec *rec) {
    u32 next_step = rec->f09;
    u32 flags;
    u32 seed;

    rec->anim_id = 5;
    flags = rec->sub.flags;
    seed = STG_GET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt); /* the rand() halfword Stg_ground_obj_run stores */
    next_step = next_step + 1;
    rec->sub.flags = flags | 2;
    rec->sub.f4 = (seed & 0x1F) + 0x1E;
    rec->f09 = next_step;
}

/* Mode 3 step 1: on each animation end counts the timer sub.f4 down; at 0, fAC = 0 and the next step. */
void Stg_ground_obj_mode3_count_down(StgRec *rec) {
    /* Widening the countdown gives 1 differing line (68 B either way). */
    s16 remaining;

    if (rec->fA7 < 0) {
        remaining = rec->sub.f4 - 1;
        rec->sub.f4 = remaining;
        if (((u32)remaining << 0x10) == 0) {
            rec->anim_id = 0;
            rec->f09 = (rec->f09 + 1);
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

/* Slot 5 of the ground-object state table (the one Stg_ground_obj_init heads, run by f08): runs the sub-state by f09 (entry 3 is Stg_push_step).
 * Runs the state handler of a stage record: calls the function that the table St1a_ground_object_mode5_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_ground_obj_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_ground_object_mode5_phases[obj->f09])(obj);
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
 * with sub flags mask 0x08, sub.f4 = 0 and f09 advances. Twins: st09 Stg_ground_obj_mode5_slide, st13 Stg_ground_obj_mode5_slide. */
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

/* Mode 6 of the ground object (a walk, toward the home point when tethered): a tethered one (f03) only plays sound 0xA3 for each hit
 * word (+0x368, +0x378) with mask 0x38000000; an untethered one goes to mode 4 on a negative Stg_ground_obj_take_push_hit and to
 * mode 5 on a negative Stg_enemy_hit_step byte. Then runs its f09 step. */
void Stg_ground_obj_mode6_run(StgRec *rec) {
    s32 push;

    if (rec->f03 != 0) {
        if (*(u32 *)((u8 *)rec + 0x368) /* PS1-layout */ & 0x38000000) {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
        if (*(u32 *)((u8 *)rec + 0x378) /* PS1-layout */ & 0x38000000) {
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
                rec->sub.flags = rec->sub.flags & 0xFFFD;
                return;
            }
        } else if ((s8)Stg_enemy_hit_step(rec) < 0) { /* Removing the signed-byte conversion gives 8 differing lines (260 to 256 B). */
            rec->f08 = 5;
            rec->f09 = 0;
            return;
        }
    }
    PS1_FN(StgFn, St1a_ground_object_mode6_phases[rec->f09])(rec);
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

/* When f03 is nonzero, turns f56 toward the point at +0x398 as func_8010F6CC does. When fA7 is
 * negative and f03 is nonzero, it sets sub.f4 to the larger of two quotients (each 0 when its
 * divisor is 0), the distance from pos.x to the halfword at +0x398 over 6 times the magnitude of
 * rsin(f56 + 0x800) shifted right by 12, and the same for pos.z, the halfword at +0x39C and
 * rcos. When fA7 is negative and f03 is 0, it sets sub.f4 = (the halfword at +0x34A & 0x1F) +
 * 0x1E. In both cases it then sets fAC = 8 and increments f09. */
void Stg_ground_obj_mode6_set_walk_frames(StgRec *rec) {
    SeekTail *sub;
    s16 vx; /* NEEDED: s32 gives 12 differing lines, size 612 -> 596 B (formlint) */
    s16 vz; /* NEEDED: s32 gives 12 differing lines, size 612 -> 596 B (formlint) */
    s32 dx;
    s32 dz;
    s16 d; /* NEEDED: s32 gives 11 differing lines, size 612 -> 596 B (formlint) */
    s16 a; /* NEEDED: s32 gives 19 differing lines (formlint) */
    s16 b; /* NEEDED: s32 gives 19 differing lines (formlint) */

    sub = (SeekTail *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->f03 != 0) {
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x398) /* PS1-layout */, rec->f56, 0x100)) & 0xFFF;
    }
    if (rec->fA7 < 0) {
        vz = 0;
        if (rec->f03 != 0) {
            vx = 0;
            /* The rsin call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rsin(rec->f56 + 0x800) * 6) < 0) {
                d = -((rsin(rec->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rsin(rec->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = rec->pos.x;
                b = sub->x;
                dx = a - b;
                if (dx < 0) {
                    dx = b - a;
                }
                vx = dx / d;
            }
            /* The rcos call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rcos(rec->f56 + 0x800) * 6) < 0) {
                d = -((rcos(rec->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rcos(rec->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = rec->pos.z;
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
            rec->sub.f4 = (STG_GET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt) & 0x1F) + 0x1E; /* the rand() halfword Stg_ground_obj_run stores */
        }
        rec->anim_id = 8;
        rec->f09 = rec->f09 + 1;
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
void Stg_ground_obj_mode7_release(StgRec *obj) {
    Stage_pickup_drop_first(obj, &obj->f180[0]);
    Pool_defer_class20_free((u8 *)obj);
}

extern u32 D_80098844;
/* The hit step of a stage enemy, the same function as st09's and st13's Stg_enemy_hit_step (identical asm: tools/families.py). With
 * damage (low 24 bits of the word +0x368) and a hit mode (mask 0x38000000) it takes the damage off f6E, adds it to the counter f354 and
 * stores Bearing_turn_quadrant's result for +0x370 in the f354 word; it returns -1 (sound 0xA2) when the counter passes the limit byte +9 of the
 * kind descriptor or f6E reaches 0, else 1 (sound 0xA0), 0 without a hit. The callers test the signed byte. */
/* FAKEMATCH(ps1-split, D7, edited body): the hit word over f368/f36A/f36B read through PS1_GET_HALF_BYTE_BYTE_WORD and the f354 x/y word through PS1_GET_HALF_PAIR_WORD (R1, user 2026-11-19); the StgSubTail view of +0x348 formed before the calls and used after them (D7). */
s32 Stg_enemy_hit_step(StgRec *rec) {
    StgSubTail *tail;
    u32 hit_word;
    u32 damage;
    s32 hit;
    s32 limit; /* int, not u8: the compare below is signed (slt) */
    s8 ret; /* the callers test the signed byte */

    ret = 0;
    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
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
        hit = Bearing_turn_quadrant(&rec->pos, (u8 *)&rec->f370, rec->f56, 0);
        STG_SET_HALF_PAIR_WORD(rec->f354.x, rec->f354.y, hit);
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

/* The step of a stage object placed from a three-byte row of St1a_table_object_kinds (row f0C), by state f08: state 0 takes its kind (f02, f03)
 * from the row, sets the scale, the angles and the fixed-point position, and goes to state 1 (row 4: state 2 with the countdown
 * f0D = 0x40); state 1 refreshes the fixed-point position from pos; state 2 counts f0D down (Actor_move_by_heading each frame) back to
 * state 1. States 1 and 2 end with Actor_anim_tick_b and Shadow_queue_actor(rec, the row's third byte, 0x200, 0). */
void St1a_step_table_object(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    StgMove *move = (StgMove *)obj;

    switch (obj->f08) {
    case 0:
        obj->f00 |= 2;
        obj->f03 = St1a_table_object_variants[obj->f0C * 3];
        obj->f02 = St1a_table_object_kinds[obj->f0C * 3];
        Table_lookup_entry_stage((u8 *)obj, &obj->f03);
        obj->f02 = 0x49;
        move->rot.x = 0;
        STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
        move->ang.x = 0;
        move->ang.y = 0;
        STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0); /* stored a second time, as the original does */
        STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
        obj->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
        move->fix.x = move->fix2.x = (s32)((u32)move->pos.x << 16);
        move->fix.z = move->fix2.z = (s32)((u32)move->pos.z << 16);
        move->fix.y = move->fix2.y = (s32)((u32)move->pos.y << 16);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        if (obj->f0C == 4) {
            obj->f0D = 0x40;
            obj->f08 = 2;
            return;
        }
        obj->f08 = obj->f08 + 1;
        return;
    case 1:
        move->fix.x = move->fix2.x = (s32)((u32)move->pos.x << 16);
        /* z before y: the order the original loads and stores them in */
        move->fix.z = move->fix2.z = (s32)((u32)move->pos.z << 16);
        move->fix.y = move->fix2.y = (s32)((u32)move->pos.y << 16);
        Actor_anim_tick_b(obj);
        Shadow_queue_actor((u8 *)obj, St1a_table_object_draw_parameters[obj->f0C * 3], 0x200, 0);
        return;
    case 2:
        obj->f0D = obj->f0D - 1;
        Actor_move_by_heading((u8 *)obj, 0x20, 0, 0);
        if (obj->f0D == 0) {
            obj->f08 = 1;
        }
        /* the tail of case 1 written out again (the original jumps into it); cc1 merges the two */
        Actor_anim_tick_b(obj);
        Shadow_queue_actor((u8 *)obj, St1a_table_object_draw_parameters[obj->f0C * 3], 0x200, 0);
        return;
    }
}

/* Copies pos, fix and rot to pos2, fix2 and rot2, sets f15E = 0x4210 and f3B2 = rand(), calls
 * St1a_gunner_handlers[f08] with the record as a byte pointer, then clears the word at +0x350. */
void Stg_gunner_run(ObjHdr *hdr) {
    StgRec *r = (StgRec *)hdr;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->f15E = 0x4210;
    r->f3B2 = rand();
    PS1_FN(StgFnU8, St1a_gunner_handlers[r->f08])((u8 *)r);
    STG_SET_HALF_PAIR(r->f350, r->f352, 0, 0);
}

extern u8 St1a_actor_record_ground_probe_vector[];

typedef struct StgTmr {
    s16 state_timer; /* the state timer (record +0x1D8) */
    s16 step_count; /* countdown of the current step */
    s8 fx_wait; /* frames until the next effect */
    u8 burst_count;
    u8 volley_index; /* effect counter, wraps at 0x10 */
    u8 f7;
} StgTmr;
PS1_LAYOUT(StgTmr, 8);

/* The same function as st1d's Stg_init_actor_record (identical asm under masking of the relocations): the set-up of an actor record: clears the
 * counters at +0x54 / +0x58 and the motion words +0x350 / +0x354, sets flag 2, registers the record (Table_lookup_entry_stage) and starts the animation. */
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

/* FAKEMATCH(D7, edited body): owning timer member address survives initialization calls (D7, refused 2026-11-02; allowed 2026-11-18). */
void Stg_init_actor_record(u8 *p) {
    StgRec *actor = (StgRec *)p;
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
    actor->f78 = PS1_A(St1a_actor_record_ground_probe_vector);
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


/* Slot 1 (the per-frame update) of the gunner's mode table (st1a St1a_gunner_handlers; slot 0 Stg_init_actor_record). Takes the hit damage
 * at +0x350 from f6E: at 0 or below it goes to Stg_gunner_defeat_bursts (f09 5); else a build-up past 0x10 x descriptor byte 9
 * sends it to Stg_gunner_recover_to_attack (f09 4, sound 0xA2), a lighter hit to Stg_gunner_face_player (f09 3, sound 0xA0). Then
 * runs its f09 state (St1a_gunner_mode_handlers), steps its animation and ground height, and calls Shadow_queue_actor (f00 mask 0x02) and the near-
 * object append Nearobj_append_single (+0x3B4 mask 0x08). */
void Stg_gunner_update(u8 *h) {
    StgRec *rec = (StgRec *)h;
    StgActTail *s1;
    StgTmr *s2;
    s32 dmg;
    u16 tm; /* NEEDED: `tm` stays u16: as u32 or s32 it changes 3 differing lines */
    u32 fl;
    u32 st;
    s32 ht;

    s1 = (StgActTail *)((u8 *)rec + 0x348); /* PS1-layout: the gunner's group at +0x348 (StgActTail, as st1d's copy) */
    s2 = &((StgGunnerRec *)rec)->timer;
    if (Chase_step_toward_player((u8 *)rec + 0x360, (u8 *)rec) == 0) { /* PS1-layout */
        rec->f3B4 = rec->f3B4 & 0xEF;
    } else {
        rec->f3B4 = rec->f3B4 | 0x10;
    }
    if (s1->damage_total != 0) {
        s1->damage_total = s1->damage_total - 1;
    }
    dmg = s1->hit_damage & 16777215; /* the damage word's low 24 bits */
    if (dmg != 0) {
        /* Matching form: f6E is read twice (the old value to fB2, then the subtraction); one temporary compiles to a single load. */
        rec->fB2 = rec->f6E;
        rec->f6E = (u16)rec->f6E - dmg;
        if (rec->f6E <= 0) {
            s1->flags = s1->flags & 0xF7;
            rec->anim_id = 9;
            rec->f09 = 5;
            rec->prev_anim_id = 9;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
            s2->state_timer = 0;
            s2->burst_count = 0;
        } else {
            fl = s1->flags;
            tm = s1->damage_total + dmg;
            s1->damage_total = tm;
            if (!(fl & 4) && tm >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9] * 0x10) { /* PS1-layout: byte +9 of the translated per-kind record */
                s1->flags = fl | 4;
                s1->damage_total = 0;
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
    if (s1->flags & 8) {
        st = rec->f09;
        if (st != 2 && ((s1->contact & 0xF00) || st == 1)) {
            rec->f09 = 1;
        }
    }
    PS1_FN(StgFn, St1a_gunner_mode_handlers[rec->f09])(rec);
    Actor_anim_tick_b(rec);
    if (rec->fA6 & 0x40) {
        Sound_queue_command_at(0x1BD, &rec->pos);
    }
    s1->contact = Contact_move_actor((u8 *)rec);
    ht = Record_height_probe((u8 *)rec);
    rec->pos.y = ht;
    rec->f20 = (s32)((u32)(s32)ht << 0x10);
    if ((s1->flags & 8) && rec->f09 != 1 && (s1->contact & 0xF00)) {
        /* NEEDED: f56 is read here and again below, as the asm does: cached in a local of its own type it changes 7 differing lines */
        s1->heading = (rec->f56 + 0x800) & 0xFFF;
        if (rec->f56 - rec->prev_rot_y > 0) {
            rec->f0C = 0;
        } else {
            rec->f0C = 1;
        }
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xA0, 0x200, 0);
    }
    if (s1->flags & 8) {
        s1->near_x = *(u16 *)&rec->f180[0].vx;
        s1->near_y = *(u16 *)&rec->f180[0].vy - 0x2E;
        s1->near_z = *(u16 *)&rec->f180[0].vz;
        Nearobj_append_single((u8 *)s1, 0xE0, 0, 0x8000, rec->f01, (u8 *)s1 + 8 /* PS1-layout */, *((s8 *)rec + 0x73) | 0x04080000, 0, 0); /* PS1-layout */
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1a_defer_record_3C0_free_057C(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* The gunner's idle state (entry 0 of its f09 table): while mask 0x20 of f3B4 is set, every 0x78 frames it picks from
 * f3B2 to stand, turn left or right, or walk, and steps that (Actor_move_by_heading); mask 0x10 of f3B4 (the player noticed)
 * sets mask 0x20 and sends it to the attack state (f09 2). Also in st1d. */
void Stg_gunner_wander(StgRec *rec) {
    StgActTail *s2 = (StgActTail *)((u8 *)rec + 0x348); /* PS1-layout: the gunner's group at +0x348 (StgActTail), kept in its own register */
    s16 t; /* NEEDED: `t` stays s16: as s32 it changes 17 differing lines, size 400 -> 396 B */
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
    flags = s2->flags; /* f3B4 (+0x3B4) through s2, the record + 0x348 the asm keeps in its own register */
    if (flags & 0x10) {
        s2->flags = flags | 0x20;
        rec->f09 = 2;
        rec->f0B = 0;
        *tmr = 0;
    }
}

/* Entry 1 of the gunner's f09 table: turns f56 by 0x20 a frame (direction by f0C) until it equals the home heading at
 * +0x3AC, then goes idle (f09 0, f1D8 0). Also in st1d. */
void Stg_gunner_turn_home(StgRec *obj) {
    s16 heading; /* NEEDED: `heading` stays s16: as s32 it changes 6 differing lines, size 76 -> 68 B */

    heading = obj->f56;
    if (heading == ((StgGunnerRec *)obj)->gunner.heading) {
        obj->f09 = 0;
        obj->f1D8 = 0;
        return;
    }
    /* the store is written in each arm: a shared one puts the sum in v0 and drops the a1 copy */
    if (obj->f0C == 0) {
        obj->f56 = (heading + 0x20) & 0xFFF;
    } else {
        obj->f56 = (heading - 0x20) & 0xFFF;
    }
}

extern u32 St1a_gunner_attack_pickers[];
void Stg_gunner_fire_shot(StgRec *obj, s32 value);

/* The attack state below reaches the timer words at record +0x1D8 (f1D8, f1DA, f1DC, f1DE) through the gunner's StgTmr member, a pointer the
 * original keeps in s1 (f1D8 itself is stored both ways: through it and through the record). */

/* The gunner's attack state (entry 2 of its f09 table): turns to the player and walks (f0B 0), runs the pattern pick
 * (Stg_gunner_pick_attack by f03), then fires by f0B: 1 single shots while the animation runs, 2 a timed burst,
 * 3 volleys of four (sounds 0x1BF..0x1C2), each through Stg_gunner_fire_shot; when the animation ends it returns to
 * f0B 0 with a 0x2D-frame wait. Without mask 0x10 of f3B4 and with f0B 0 it clears f09, state and f1D8. Also in st1d. */
void Stg_gunner_attack_step(StgRec *rec) {
    StgTmr *t = &((StgGunnerRec *)rec)->timer;

    if ((rec->f3B4 & 0x10) || (rec->f0B != 0)) {
        if (rec->f0B < 2U) {
            rec->f56 = (((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56 & 0xFFF, 0x20)) & 0xFFF);
        }
        if (rec->f0B == 0) {
            Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        }
        if (rec->f1D8 == 0) {
            PS1_FN(StgFn, St1a_gunner_attack_pickers[rec->f03 & 0xF])(rec);
            if (rec->f0B == 1) {
                if (rec->fA6 & 1) {
                    rec->f0E = 1;
                }
                if ((s8)rec->f0E == 1) {
                    if (rec->fA6 != 4) {
                        if (t->fx_wait == 0) {
                            Stg_gunner_fire_shot(rec, 0);
                            t->fx_wait = 4 - (rec->f03 & 0xF);
                        } else {
                            t->fx_wait = t->fx_wait - 1;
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
                if ((s8)rec->f0E == 0) {
                    if (rec->fA7 == -1) {
                        rec->anim_id = 4;
                        rec->prev_anim_id = 4;
                        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                        rec->f0E = 1;
                        t->step_count = 0x18;
                    }
                } else if ((s8)rec->f0E == 1) {
                    if (t->step_count != 0) {
                        if (t->fx_wait == 0) {
                            Stg_gunner_fire_shot(rec, 1);
                            t->fx_wait = 3;
                        } else {
                            t->fx_wait = t->fx_wait - 1;
                        }
                        t->step_count = (u16)t->step_count - 1;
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
                    t->state_timer = 0x2D;
                    rec->f0B = 0;
                }
            }
            if (rec->f0B == 3) {
                u8 flags = rec->fA6; /* matching form: an unsigned byte copy of the signed fA6 (lbu, not lb); a word local changes one instruction byte */
                s32 id = 0x1BF;
                s32 n;

                /* the sound id is chosen inside the condition so one call serves the three flag tests (separate arms compile to three calls) */
                if ((flags & 8) || (id = 0x1C0, (flags & 0x10) != 0) || (id = 0x1C1, (flags & 0x20) != 0)) {
                    Sound_queue_command_at(id, &rec->pos);
                }
                if ((s8)rec->f0E == 0) {
                    if (rec->fA7 == -1) {
                        rec->anim_id = 7;
                        rec->prev_anim_id = 7;
                        Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
                        n = rec->f03; /* read before the f0E and f1DE stores: the original loads it first, a plain use in the sum comes after them */
                        rec->f0E = 1;
                        t->volley_index = 0;
                        t->step_count = ((n & 0xF) + 4) * 4 + 1;
                    }
                } else if ((s8)rec->f0E == 1) {
                    s16 cnt = t->step_count; /* matching form: a halfword; an s32 local changes scheduling and register allocation and shrinks the function from 1260 to 1252 bytes */

                    if (cnt != 0) {
                        if (cnt != 1) {
                            if (t->fx_wait == 0) {
                                Sound_queue_command_at(0x1C2, &rec->pos);
                                Stg_gunner_fire_shot(rec, 2);
                                t->step_count = (u16)t->step_count - 1;
                                t->volley_index = t->volley_index + 1;
                                Stg_gunner_fire_shot(rec, 2);
                                t->step_count = (u16)t->step_count - 1;
                                t->volley_index = t->volley_index + 1;
                                Stg_gunner_fire_shot(rec, 2);
                                t->step_count = (u16)t->step_count - 1;
                                t->volley_index = t->volley_index + 1;
                                Stg_gunner_fire_shot(rec, 2);
                                t->fx_wait = 0x1E;
                                t->volley_index = t->volley_index + 1;
                                t->step_count = (u16)t->step_count - 1;
                                if (t->volley_index >= 0x10U) {
                                    t->volley_index = 0;
                                }
                            } else {
                                t->fx_wait = t->fx_wait - 1;
                            }
                        } else {
                            if (t->fx_wait == 0) {
                                t->step_count = cnt - 1;
                            } else {
                                t->fx_wait = t->fx_wait - 1;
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
                    t->state_timer = 0x2D;
                    rec->f0B = 0;
                }
            }
        } else {
            rec->f1D8 = rec->f1D8 - 1;
        }
    } else {
        rec->f09 = 0;
        rec->state = 0;
        rec->f1D8 = 0;
    }
}

/* Entry 0 of the gunner's attack-pattern table (by f03, called by Stg_gunner_attack_step): with f0B 0, picks from
 * f3B2 & 7 the single (f0B 1), burst (f0B 2) or volley (f0B 3) pattern with its animation (Actor_anim_select_yaw_pose).
 * Also in st1d. */
void Stg_gunner_pick_attack(StgRec *obj) {
    u32 choice;

    if (obj->f0B == 0) {
        obj->f1DC = 0;
        choice = obj->f3B2 & 7;
        obj->f0E = 0;
        /* the mode byte and the call are written in each arm; one shared call compiles differently */
        if (choice == 0) {
            obj->anim_id = 2;
            obj->f0B = 1;
            obj->prev_anim_id = 2;
            Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
        } else if (choice < 5U) {
            obj->anim_id = 3;
            obj->f0B = 2;
            obj->prev_anim_id = 3;
            Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
        } else {
            obj->anim_id = 6;
            obj->f0B = 3;
            obj->prev_anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
        }
    }
}

/* Entry 1 of the gunner's attack-pattern table (by f03; st1a St1a_gunner_attack_pickers, called by Stg_gunner_attack_step): with f0B 0, picks the
 * single (f0B 1, animation 2) or burst (f0B 2, animation 3) pattern from f3B2's low nibble (below 5: single). Its volley arm is
 * unreachable (a (f3B2 & 7) < 0xA test). */
void Stg_gunner_pick_attack_no_volley(StgRec *rec) {
    u32 choice_bits;

    if (rec->f0B == 0) {
        choice_bits = rec->f3B2;
        rec->f1DC = 0;
        rec->f0E = 0;
        /* the stores and the call are written in each arm: a shared tail takes the mode from a constant, the original reloads fAC */
        if ((choice_bits & 0xF) < 5) {
            rec->anim_id = 2;
            rec->f0B = 1;
            rec->prev_anim_id = 2;
            Actor_anim_select_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
        } else if ((choice_bits & 7) < 0xA) { /* always true ((choice_bits & 7) < 8), so the last arm is unreachable; kept as the original code: the expected asm has the andi 7 / sltiu 0xA test and an else changes 14 lines and the size */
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

/* Entry 2 of the gunner's attack-pattern table (by f03; st1a St1a_gunner_attack_pickers, called by Stg_gunner_attack_step): with f0B 0, picks from
 * f3B2 & 7 the single (0-3: f0B 1, animation 2), burst (4-5: f0B 2, animation 3) or volley (6-7: f0B 3, animation 6) pattern. */
void Stg_gunner_pick_attack_mostly_single(StgRec *obj) {
    u32 k;

    if (obj->f0B == 0) {
        obj->f1DC = 0;
        k = obj->f3B2 & 7;
        obj->f0E = 0;
        if (k < 4) {
            obj->anim_id = 2;
            obj->f0B = 1;
            obj->prev_anim_id = 2;
            Actor_anim_select_yaw_pose((u8 *)obj, (u8) obj->anim_id, 0);
        } else if (k < 6) {
            obj->anim_id = 3;
            obj->f0B = 2;
            obj->prev_anim_id = 3;
            Actor_anim_select_yaw_pose((u8 *)obj, (u8) obj->anim_id, 0);
        } else {
            obj->anim_id = 6;
            obj->f0B = 3;
            obj->prev_anim_id = 6;
            Actor_anim_select_yaw_pose((u8 *)obj, (u8) obj->anim_id, 0);
        }
    }
}

/* Entry 3 of the gunner's f09 table: turns f56 toward the player (Bearing_step_yaw, step 0x20); mask 0x10 of f3B4 sends
 * it to the attack state (f09 2), otherwise it goes idle (f09 0) once it faces the player. Also in st1d. */
void Stg_gunner_face_player(StgRec *r) {
    s32 turn_step;
    u8 *flags;

    flags = &r->f3B4;
    turn_step = Bearing_step_yaw((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)Player_work_pos, r->f56 & 0xFFF, 0x20);
    r->f56 = ((r->f56 + turn_step) & 0xFFF);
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
 * (Actor_anim_select_yaw_pose), clears mask 0x04 of f3B4, sets mask 0x20 and goes to the attack state (f09 2). Also in st1d. */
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
 * a small point table by the count f1DD); the eighth calls Stage_pickup_drop_first at f180[0] and sets f08 2. Also in st1d. */
void Stg_gunner_defeat_bursts(StgRec *rec) {
    StgFx *fx;
    u32 idx;
    StgTmr *sub = &((StgGunnerRec *)rec)->timer; /* the timer sub-record at 0x1D8 (halfword timer, byte at +5 is f1DD) */

    if (rec->f1D8 == 0) {
        if (rec->f1DD == 8) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->f0D = 3;
                fx->pos.x = rec->f180[0].vx;
                fx->pos.y = rec->f180[0].vy;
                fx->pos.z = rec->f180[0].vz;
            }
            Stage_pickup_drop_first(rec, &rec->f180[0]);
            rec->f08 = 2;
        } else {
            idx = St1a_gunner_burst_point_indices[rec->f1DD * 2];
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->f0D = St1a_gunner_burst_effect_parameters[rec->f1DD * 2];
                fx->pos.x = rec->f180[idx].vx;
                fx->pos.y = rec->f180[idx].vy;
                fx->pos.z = rec->f180[idx].vz;
            }
        }
        sub->state_timer = 4;
        sub->burst_count++;
        return;
    }
    rec->f1D8--;
}

/* Fires one gunner shot: takes a kind 3 record from Pool_take_class60_actor, aims it from the gun point f180[0] or f180[1] on f56
 * plus an angle chosen by `pattern` (0 single, 1 burst, 2 volley), with sound 0x1BE unless mask 2 of `pattern`, and
 * starts it toward the player. Called by Stg_gunner_attack_step. Also in st1d. */
void Stg_gunner_fire_shot(StgRec *obj, s32 value) {
    PL_WORK *pl;
    StgBurst *o;
    StgBurst *tmp;
    s32 len;
    s32 ang;
    s32 sinv;
    s32 v;
    StgTmr *e;
    StgBurstSub *sub;
    s32 flags;

    sinv = 0; /* one variable for the angle offset and then the sine (separate ones take other registers) */
    len = SquareRoot0(obj->f80);
    tmp = (StgBurst *)Pool_take_class60_actor(); /* o = tmp comes after the locals below: assigning o here schedules its register copy before them */
    flags = value;
    sub = (StgBurstSub *)((u8 *)obj + 0x348); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    o = tmp;
    e = &((StgGunnerRec *)obj)->timer;
    if (o != 0) {
        o->kind = 3;
        o->f2 = 1;
        o->f4 = 0;
        if (!(value & 2)) {
            Sound_queue_command_at(0x1BE, &obj->pos);
            v = 0x10;
        } else {
            v = 9;
        }
        o->shot_kind = v;
        /* the cosine is stored back into value (its register is free after flags = value): a separate local takes another register */
        if ((flags & 0xFF) == 0) {
            switch (obj->f03 & 0xF) {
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
            value = rcos(obj->f56 + ang);
            sinv = rsin(obj->f56 + ang);
        } else if ((flags & 0xFF) == 1) {
            value = rcos(obj->f56 + 0x800);
            sinv = rsin(obj->f56 + 0x800);
        } else {
            value = rcos(obj->f56 + St1a_burst_heading_offsets[e->volley_index]); /* f1DE, the volley counter */
            sinv = rsin(obj->f56 + St1a_burst_heading_offsets[e->volley_index]);
        }
        if (o->shot_kind == 0x10) {
            o->pos.x = obj->f180[0].vx;
            o->pos.y = obj->f180[0].vy;
            o->pos.z = obj->f180[0].vz;
            o->fix.x = (u32)o->pos.x << 16;
            o->fix.y = (u32)o->pos.y << 16;
            o->fix.z = (u32)o->pos.z << 16;
            Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&o->fix, (u16)obj->f56 & 0xFFF, 0x550, 0, 0);
            pl->fC4.x = (u16)o->pos.x + ((sinv * len) >> 12);
            if ((flags & 0xFF) == 0) {
                pl->fC4.y = pl->f3AA + ((sub->spread_seed & 0x3F) + 0xFFE0);
            } else {
                pl->fC4.y = (u16)pl->f3EA + 0x30;
            }
            pl->fC4.z = (u16)o->pos.z + ((value * len) >> 12);
            Effect_set_velocity_toward_point((u8 *)o, &pl->fC4, 0x30);
            return;
        }
        o->pos.x = obj->f180[1].vx;
        o->pos.y = obj->f180[1].vy;
        o->pos.z = obj->f180[1].vz;
        o->fix.x = (u32)o->pos.x << 16;
        o->fix.y = (u32)o->pos.y << 16;
        o->fix.z = (u32)o->pos.z << 16;
        Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&o->fix, (u16)obj->f56 & 0xFFF, 0x550, 0, 0);
        pl->fC4.x = (u16)o->pos.x + ((sinv * ((sub->spread_seed & 0x3FF) + 0x80)) >> 12);
        pl->fC4.y = o->pos.y;
        pl->fC4.z = (u16)o->pos.z + ((value * ((sub->spread_seed & 0x3FF) + 0x80)) >> 12);
        Math_aim_at_target_with_lead((u8 *)o, pl, 0x14, 0, 0xFF);
    }
}

/* Steps the scene actor and advances both character cursors.
 * Applies the clip selected by the active handler and queues the actor while its draw gate is set. */
void MainGate_step_two_cursor_scene_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgInit *cursors;
    StgMove *motion = (StgMove *)actor;

    motion->pos2 = motion->pos;
    motion->fix2 = motion->fix;
    motion->rot2 = motion->rot;
    actor->prev_anim_id = actor->anim_id;
    cursors = (StgInit *)&actor->sub;
    PS1_FN(StgFnArgs, St1a_two_cursor_scene_actor_states[actor->f08])(actor, D_800C4C48, cursors);
    St1a_step_model_row_script_pair_rows_04_06(actor, (u8 *)cursors);
    if ((u8)actor->anim_id != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, ((StgInit *)&actor->sub)->anim_entry);
    } else {
        Actor_anim_tick_b(actor);
    }
    if ((cursors->shadow_on != 0) && (actor->f00 & 2)) {
        Shadow_queue_actor((u8 *)actor, 0x26, 0x200, 0);
    }
}

/* Starts the scene actor and initializes both character cursors from entry 1. */
void MainGate_init_two_cursor_scene_actor(StgRec *actor, void *unused_scene, void *cursors) {
    StgInit *work = cursors;

    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f78 = 0;
    actor->anim_id = 0;
    actor->prev_anim_id = 0xFF;
    /* Matching form: offset 2 is cleared before offset 0 (the reverse order changes two listing lines). */
    work->anim_entry = 0;
    work->frame = 0;
    work->shadow_on = 1;
    Stg_start_first_script_cursor(actor, cursors, 1);
    Stg_start_second_script_cursor(actor, (StgInitB *)cursors, 1);
    actor->f0C = 0;
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}

void MainGate_spawn_kind_5_effect_at_offset(StgRec *rec);

/* State 1 of St1a_two_cursor_scene_actor_states (state 0 is MainGate_init_two_cursor_scene_actor), run each frame by
 * MainGate_step_two_cursor_scene_actor with Scene_work: steps f09 0..6 on the scene's phase (f09) and tick (f10), setting
 * the clip fAC (cursor halfword +2 cleared) and the cursors' scripts (Stg_start_second_script_cursor) at the cued ticks. The last step
 * spawns MainGate_spawn_kind_5_effect_at_offset effects and at tick 40 clears mask 0x02 of f00 (hidden). */
void MainGate_cue_two_cursor_scene_actor(StgRec *obj, void *scene, void *cursors) {
    switch (obj->f09) {
    case 0:
        if ((((StgRec *)scene)->f09 == 2) && (((StgRec *)scene)->f10 == 0x14)) {
            obj->anim_id = 1;
            ((StgInit *)cursors)->anim_entry = 0;
            obj->f09 += 1;
        }
        break;
    case 1:
        if (((StgRec *)scene)->f09 == 2) {
            switch (((StgRec *)scene)->f10) {
            case 0x10E:
                obj->anim_id = 2;
                ((StgInit *)cursors)->anim_entry = 0;
                break;
            case 0xF0:
            case 0x140:
            case 0x7A:
            case 0x22:
                Stg_start_second_script_cursor(obj, cursors, 6);
                break;
            case 0x127:
            case 0x6E:
            case 0x181:
            case 0xC8:
                Stg_start_second_script_cursor(obj, cursors, 1);
                break;
            }
        } else if (((StgRec *)scene)->f09 == 7) {
            if (((StgRec *)scene)->f10 == 1) {
                Stg_start_second_script_cursor(obj, cursors, 7);
                obj->f09 += 1;
            }
        }
        break;
    case 2:
        if (((StgRec *)scene)->f09 == 7) {
            switch (((StgRec *)scene)->f10) {
            case 0xD5:
            case 0x125:
            case 0x67:
                Stg_start_second_script_cursor(obj, cursors, 7);
                break;
            case 0x193:
            case 0x111:
            case 0xC3:
            case 0x4A:
                Stg_start_second_script_cursor(obj, cursors, 5);
                break;
            }
        } else if (((StgRec *)scene)->f09 == 9) {
            if (((StgRec *)scene)->f10 == 1) {
                obj->anim_id = 3;
                ((StgInit *)cursors)->anim_entry = 0;
                Stg_start_second_script_cursor(obj, cursors, 2);
                obj->f09 += 1;
            }
        }
        break;
    case 3:
        obj->prev_anim_id = 0xFF;
        if (((StgRec *)scene)->f09 == 9) {
            switch (((StgRec *)scene)->f10) {
            case 0x41:
            case 0x78:
            case 0xA:
                Stg_start_second_script_cursor(obj, cursors, 8);
                break;
            case 0xD2:
            case 0xFA:
                Stg_start_second_script_cursor(obj, cursors, 9);
                break;
            case 0x13E:
            case 0x186:
                Stg_start_second_script_cursor(obj, cursors, 0xA);
                break;
            case 0x1AE:
            case 0x172:
            case 0x131:
            case 0xE1:
            case 0xBE:
            case 0x5A:
            case 0x30:
                Stg_start_second_script_cursor(obj, cursors, 2);
                break;
            }
        } else if (((StgRec *)scene)->f09 == 10) {
            if (((StgRec *)scene)->f10 == 1) {
                Stg_start_second_script_cursor(obj, cursors, 2);
                obj->f09 += 1;
            }
        }
        break;
    case 4:
        obj->prev_anim_id = 0xFF;
        switch (((StgRec *)scene)->f10) {
        case 0xAA:
            Stg_start_second_script_cursor(obj, cursors, 0xB);
            obj->f09 += 1;
            break;
        case 0x3C:
        case 0x11:
            Stg_start_second_script_cursor(obj, cursors, 0xB);
            break;
        case 0x96:
        case 0x2D:
            Stg_start_second_script_cursor(obj, cursors, 2);
            break;
        }
        break;
    case 5:
        switch (((StgRec *)scene)->f10) {
        case 0xF8:
            Stg_start_second_script_cursor(obj, cursors, 2);
            break;
        case 0x118:
            Stg_start_second_script_cursor(obj, cursors, 0xB);
            break;
        case 0x121:
            Stg_start_first_script_cursor(obj, cursors, 2);
            Stg_start_second_script_cursor(obj, cursors, 4);
            obj->f09 += 1;
            break;
        }
        break;
    case 6:
        if (((StgRec *)scene)->f09 == 0xB) {
            switch (((StgRec *)scene)->f10) {
            /* identical bodies kept apart: one shared case label gives the jump table one entry for all three */
            case 25:
                MainGate_spawn_kind_5_effect_at_offset(obj);
                obj->f0C += 1;
                break;
            case 30:
                MainGate_spawn_kind_5_effect_at_offset(obj);
                obj->f0C += 1;
                break;
            case 35:
                MainGate_spawn_kind_5_effect_at_offset(obj);
                obj->f0C += 1;
                break;
            case 40:
                obj->f00 &= 0xFD;
                ((StgInit *)cursors)->shadow_on = 0;
                MainGate_spawn_kind_5_effect_at_offset(obj);
                obj->f0C += 1;
                break;
            case 45:
                MainGate_spawn_kind_5_effect_at_offset(obj);
                obj->f0C += 1;
                obj->f09 += 1;
                break;
            }
        }
        break;
    }
}

/* Clears cursor fE and fC, sets fD = -1 and f04 = St1a_first_script_cursor_scripts[index]. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor(void *unused, StgInitA *cursor, s32 index) {
    cursor->first_index = 0;
    cursor->first_value = 0;
    cursor->first_previous = -1;
    cursor->first_script = St1a_first_script_cursor_scripts[index];
}

/* Clears cursor f11 and fF, sets f10 = -1 and f08 = St1a_second_script_cursor_scripts[index]. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor(void *unused, StgInitB *cursor, s32 index) {
    cursor->second_index = 0;
    cursor->second_value = 0;
    cursor->second_previous = -1;
    cursor->second_script = St1a_second_script_cursor_scripts[index];
}

/* Two scrolling-text cursors in one block (PS1-layout): the address of a byte string at +4 and +8, the byte last read at +0xC and +0xF,
 * the byte last used at +0xD and +0x10, the index into each string at +0xE and +0x11. */
typedef struct {
    u8 pad0[0x4];
    u32 str1;       /* 0x04 */
    u32 str2;       /* 0x08 */
    u8 cur1;        /* 0x0C */
    s8 prev1;       /* 0x0D */
    s8 idx1;        /* 0x0E */
    u8 cur2;        /* 0x0F */
    s8 prev2;       /* 0x10 */
    s8 idx2;        /* 0x11 */
} StgTextCur2;
PS1_LAYOUT(StgTextCur2, 0x14);

/* Advances two string cursors (strings at +4 and +8). For each it reads the byte after the
 * current index and, unless that is 0x7E, sets the index to 0 if the byte is 0x7F, else to index
 * + 1. It stores the byte at the index as cur and, when cur (as s8) differs from prev, calls
 * Model_rows_copy_with_delta(actor f88, 0x50004 or 0x70006, Math_pack_divmod_scaled(cur, 0x3E, 0x3A, 4)). It then stores
 * prev = cur. */
void St1a_step_model_row_script_pair_rows_04_06(StgRec *actor, u8 *cursors) {
    StgTextCur2 *sequence_pair = (StgTextCur2 *)cursors;
    s8 first_cursor = sequence_pair->idx1; /* matching: the index locals stay signed bytes (an s32 first_cursor changes twelve listing lines and frame offsets; an s32 second_cursor changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s32 first_next_byte = PS1_P(s8, sequence_pair->str1)[first_cursor + 1];
    s8 second_cursor; /* a second pair of locals: reusing first_cursor and first_next_byte for the second cursor changes the scheduling; matching: the index locals stay signed bytes (an s32 first_cursor changes twelve listing lines and frame offsets; an s32 second_cursor changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s32 second_next_byte;

    if (first_next_byte != 0x7E) {
        if (first_next_byte == 0x7F) {
            sequence_pair->idx1 = 0;
        } else {
            sequence_pair->idx1 = first_cursor + 1;
        }
    }
    sequence_pair->cur1 = PS1_P(u8, sequence_pair->str1)[sequence_pair->idx1];
    if ((s8)sequence_pair->cur1 != sequence_pair->prev1) {
        Model_rows_copy_with_delta(actor->f88, 0x50004, Math_pack_divmod_scaled((s8)sequence_pair->cur1, 0x3E, 0x3A, 4));
    }
    sequence_pair->prev1 = sequence_pair->cur1;
    second_cursor = sequence_pair->idx2;
    /* `sequence_pair->str2` is read 2 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    second_next_byte = PS1_P(s8, sequence_pair->str2)[second_cursor + 1];
    if (second_next_byte != 0x7E) {
        if (second_next_byte == 0x7F) {
            sequence_pair->idx2 = 0;
        } else {
            sequence_pair->idx2 = second_cursor + 1;
        }
    }
    sequence_pair->cur2 = PS1_P(u8, sequence_pair->str2)[sequence_pair->idx2];
    if ((s8)sequence_pair->cur2 != sequence_pair->prev2) {
        Model_rows_copy_with_delta(actor->f88, 0x70006, Math_pack_divmod_scaled((s8)sequence_pair->cur2, 0x3E, 0x3A, 4));
    }
    sequence_pair->prev2 = sequence_pair->cur2;
}

/* Takes a record from Pool_take_small_effect and, if one is returned, sets kind 5, f2 0x80, f3 0x41, f0D
 * 3 and f38 x, y, z to the pos plus the St1a_kind_5_effect_offset_x, St1a_kind_5_effect_offset_y and St1a_kind_5_effect_offset_z entries indexed
 * f0C * 4. */
void MainGate_spawn_kind_5_effect_at_offset(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x41;
        fx->f0D = 3;
        fx->pos.x = (u16)((StgMove *)rec)->pos.x + St1a_kind_5_effect_offset_x[rec->f0C * 4]; /* kept as written (formlint: reread `rec->f0C` x3 cached in a new local of the field's own type gives 27 differing lines, size 188 -> 172 B) */
        fx->pos.y = (u16)((StgMove *)rec)->pos.y + St1a_kind_5_effect_offset_y[rec->f0C * 4];
        fx->pos.z = (u16)((StgMove *)rec)->pos.z + St1a_kind_5_effect_offset_z[rec->f0C * 4];
    }
}

/* The kind-0x5A handler dispatched through St1a_pool_20_handler_rows initializes both fixed-point positions. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 f10;
    StgPos pos;
    StgPos32 fix;
    StgPos pos2;
    StgPos32 fix2;
} St1aKind5AMotion;

PS1_LAYOUT(St1aKind5AMotion, 0x44);
STATIC_ASSERT(STG_OFF(St1aKind5AMotion, fix) == 0x1C, st1a_kind5a_fix_off);
STATIC_ASSERT(STG_OFF(St1aKind5AMotion, fix2) == 0x34, st1a_kind5a_fix2_off);

/* Initializes motion from the spawn position on entry. Each tick
 * updates the object and places its f58 angle in scratchpad. */
void MainGate_step_object_kind_5a(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;

    switch (actor->f08) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, NULL);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
        actor->rot_x = 0;
        STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
        STG_SET_HALF_PAIR(actor->vel_x, actor->vel_y, 0, 0);
        STG_SET_HALF_PAIR(actor->vel_z, actor->f4A, 0, 0);
        STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0); /* matching: the original stores f64/f66 twice */
        STG_SET_BYTE_QUAD(actor->f70, actor->f71, actor->f72, actor->f73, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(actor->f74, actor->f75, actor->f76, actor->f77, 0, 0, 0, 0);
        ((St1aKind5AMotion *)header)->fix.x = ((St1aKind5AMotion *)header)->fix2.x = (u32)actor->pos.x << 16;
        /* matching: z is written before y (in source order y-before-z loads pos.z first and swaps the registers, 6 lines); each value is stored to fix2 then fix */
        ((St1aKind5AMotion *)header)->fix.z = ((St1aKind5AMotion *)header)->fix2.z = (u32)actor->pos.z << 16;
        ((St1aKind5AMotion *)header)->fix.y = ((St1aKind5AMotion *)header)->fix2.y = (u32)actor->pos.y << 16;
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->f08++;
        /* fallthrough */
    case 1:
        Actor_anim_unpack_pose((u8 *)actor);
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = actor->rot_z;
        Actor_pose_build_yaw((u8 *)actor);
        return;
    }
}

/* Two message-script tracks of one record (PS1-layout): script pointer, position, frames left. */
typedef struct {
    u32 tab0;       /* 0x00 */
    u32 tab1;       /* 0x04 */
    s8 pos0;        /* 0x08 */
    s8 wait0;       /* 0x09 */
    s8 pos1;        /* 0x0A */
    s8 wait1;       /* 0x0B */
} StgScriptPair;
PS1_LAYOUT(StgScriptPair, 0xC);

/* Starts script track 0 of the owner's track pair: position and wait 0, script = St1a_script_track_0_scripts_a[script]. The copy of
 * St1a_start_script_track_0_b (actor_chaser.c) with its own table. */
void St1a_start_script_track_0_a(StgRec *owner, s32 script) {
    StgScriptPair *tracks = (StgScriptPair *)owner;

    tracks->pos0 = 0;
    tracks->tab0 = St1a_script_track_0_scripts_a[script];
    tracks->wait0 = 0;
}

/* Starts script track 1 of the owner's track pair, as St1a_start_script_track_0_a does track 0: position and wait 0, script =
 * St1a_script_track_1_scripts_a[script]. The copy of St1a_start_script_track_1_b (actor_chaser.c) with its own table. */
void St1a_start_script_track_1_a(StgRec *owner, s32 script) {
    StgScriptPair *tracks = (StgScriptPair *)owner;

    tracks->pos1 = 0;
    tracks->tab1 = St1a_script_track_1_scripts_a[script];
    tracks->wait1 = 0;
}

/* Advances two actor script tracks and applies their values.
 * Token 0x7E stops a track and 0x7F restarts it. */
void MainGate_step_actor_script_pair(void *record, void *script_pair) {
    StgRec *actor = (StgRec *)record;
    StgScriptPair *tracks = (StgScriptPair *)script_pair;

    if (tracks->wait0 == 0) {
        if (PS1_P(s8, tracks->tab0)[tracks->pos0] != 0x7E) {
            if (PS1_P(s8, tracks->tab0)[tracks->pos0] == 0x7F) {
                tracks->pos0 = 0;
            }
            Model_rows_copy_with_delta(actor->f88, 0x50004, Math_pack_divmod_scaled(PS1_P(s8, tracks->tab0)[tracks->pos0], 0x3E, 0x3A, 4));
            tracks->wait0 = PS1_P(u8, tracks->tab0)[tracks->pos0 + 1];
            tracks->pos0 = tracks->pos0 + 2;
        }
    } else {
        tracks->wait0 = tracks->wait0 - 1;
    }
    if (tracks->wait1 == 0) {
        if (PS1_P(s8, tracks->tab1)[tracks->pos1] != 0x7E) {
            if (PS1_P(s8, tracks->tab1)[tracks->pos1] == 0x7F) {
                tracks->pos1 = 0;
            }
            Model_rows_copy_with_delta(actor->f88, 0x70006, Math_pack_divmod_scaled(PS1_P(s8, tracks->tab1)[tracks->pos1], 0x3E, 0x3A, 4));
            tracks->wait1 = PS1_P(u8, tracks->tab1)[tracks->pos1 + 1];
            tracks->pos1 = tracks->pos1 + 2;
        }
    } else {
        tracks->wait1 = tracks->wait1 - 1;
    }
}

/* Bobs the track actor around its base height using the frame phase.
 * Stores both the fixed-point height and its integer position. */
void MainGate_bob_track_actor_height(StgRec *actor) {
    s32 fixed_y;

    fixed_y = 0xFED50000 - (s32)((u32)rsin((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x7C) << 6) << 6);
    actor->f20 = fixed_y;
    actor->pos.y = (fixed_y >> 0x10);
}

void MainGate_dispatch_actor_track_cue(StgRec *actor, StgRec *tracks);

/* Initializes the track actor, advances its state, then processes
 * the current scene cue on the same tick. */
void MainGate_init_actor_track_dispatch(StgRec *actor, StgRec *tracks) {
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f78 = 0;
    actor->f08 = actor->f08 + 1;
    MainGate_dispatch_actor_track_cue(actor, tracks);
}

/* Starts both actor tracks at frame 1. Switches the second track
 * to 4 at frame 0x3C and back to 0 at frame 0xAA. */
void MainGate_cue_03_select_actor_tracks(StgRec *actor, StgRec *tracks) {
    MainGate_bob_track_actor_height(actor);
    if (D_800C4C58 == 1) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    } else {
        Actor_anim_tick_b(actor);
    }
    switch (D_800C4C58) {
    case 0x1:
        St1a_start_script_track_1_a(tracks, 0);
        St1a_start_script_track_0_a(tracks, 0);
        return;
    case 0x3C:
        St1a_start_script_track_1_a(tracks, 4);
        return;
    case 0xAA:
        St1a_start_script_track_1_a(tracks, 0);
        return;
    }
}

/* Updates the track actor's height and animation. At scheduled
 * frames, alternates the first track between scripts 0 and 4,
 * and resets the second track on entry. */
void MainGate_cue_04_switch_track_actor_pose(StgRec *actor, StgRec *tracks) {
    MainGate_bob_track_actor_height(actor);
    Actor_anim_tick_b(actor);
    switch (D_800C4C58) {
    case 1:
        St1a_start_script_track_1_a(tracks, 4);
        St1a_start_script_track_0_a(tracks, 0);
        break;
    case 0x32:
        St1a_start_script_track_1_a(tracks, 0);
        break;
    case 0x8C:
        St1a_start_script_track_1_a(tracks, 0);
        break;
    case 0xD2:
        St1a_start_script_track_1_a(tracks, 0);
        break;
    case 0x122:
        St1a_start_script_track_1_a(tracks, 0);
        break;
    case 0x3C:
    case 0x96:
    case 0xDC:
    case 0x140:
        St1a_start_script_track_1_a(tracks, 4);
        break;
    }
}

/* During scene 1, selects track 5 and resets the second track to 1.
 * Applies vertical motion and ticks the animation on every update. */
void MainGate_cue_05_step_track_actor_height(StgRec *actor, StgRec *tracks) {
    if (D_800C4C58 == 1) {
        St1a_start_script_track_1_a(tracks, 5);
        St1a_start_script_track_0_a(tracks, 1);
    }
    Actor_move_by_heading((u8 *) actor, 0, actor->vel_y, 0);
    Actor_anim_tick_b(actor);
}

/* During scene 1, selects track 1 on both tracks. Applies relative
 * forward and vertical motion and ticks the animation every update. */
void MainGate_cue_07_step_track_actor_motion(StgRec *actor, StgRec *tracks) {
    if (D_800C4C58 == 1) {
        St1a_start_script_track_1_a(tracks, 1);
        St1a_start_script_track_0_a(tracks, 1);
    }
    Actor_move_by_heading((u8 *) actor, actor->vel_x, actor->vel_y, 0);
    Actor_anim_tick_b(actor);
}

/* Applies the actor's relative forward and vertical motion
 * and ticks its animation on each frame of cue 8. */
void MainGate_cue_08_step_track_actor_motion(StgRec *actor, StgRec *unused_tracks) {
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, 0);
    Actor_anim_tick_b(actor);
}

/* Saves the previous motion and runs the table entry for the
 * current scene cue, when the table has a callback. */
void MainGate_dispatch_actor_track_cue(StgRec *actor, StgRec *tracks) {
    u8 *scene_cue = &D_800C4C48[9]; /* D_800C4C51, the scene record's byte +9 */
    u32 *cue_table = St1a_actor_track_cue_handlers;

    if (cue_table[*scene_cue] != 0) {
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        PS1_FN(StgFnRec2, cue_table[*scene_cue])(actor, tracks);
    }
}

/* The D_8012D640 callback dispatches the actor's current mode with its
 * track state, then advances the actor's paired scripts. */
void MainGate_step_actor_tracks(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    void *tracks;

    tracks = (u8 *)actor + 0x348; /* PS1-layout: the sub-record at +0x348 */
    PS1_FN(StgFnRec2, St1a_actor_track_states[actor->f08])(actor, (StgRec *)tracks);
    MainGate_step_actor_script_pair(actor, tracks);
}

/* Dispatch the Main Gate text actor's mode and advance its text cursor.
 * Restart a changed animation at the cursor's clip entry. The cursor draw mode
 * selects the actor position or its position shifted back by 0x70 on Z. */
void MainGate_step_scripted_text_actor(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *mover = (StgMove *)obj;
    StgTextCur *text;
    StgPos draw_pos;

    mover->pos2 = mover->pos;
    mover->fix2 = mover->fix;
    mover->rot2 = mover->rot;
    obj->prev_anim_id = obj->anim_id;
    text = (StgTextCur *)((u8 *)obj + 0x348); /* PS1-layout */
    PS1_FN(StgFnRec3, St1a_scripted_text_actor_states[obj->f08])(obj, (StgRec *)D_800C4C48, (StgRec *)text);
    Stg_text_advance_cursor(obj, text);
    if ((u8)obj->anim_id != obj->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, (u8)obj->anim_id, text->clip_entry);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        if (text->draw_mode == 1) {
            Shadow_queue_actor((u8 *)obj, 0x24, 0x200, 0);
        } else if (text->draw_mode == 2) {
            draw_pos = ((StgMove *)obj)->pos;
            draw_pos.z -= 0x70;
            PC_HOOK(key_part, 0);
            Shadow_queue_at_ground(&draw_pos, 0x24, 0x200, 0);
        }
    }
}

/* Starts animation 1 and cursor script 1, then moves the actor into
 * the cue-dispatch state. */
void MainGate_init_scripted_text_actor(StgRec *actor, StgRec *unused_scene, StgRec *cursor) {
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x2000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f78 = 0;
    actor->anim_id = 1;
    actor->prev_anim_id = 0xFF;
    STG_SET_BYTE_PAIR(cursor->f02, cursor->f03, 0, 0);
    STG_SET_BYTE_PAIR(cursor->f00, cursor->f01, 0, 0);
    cursor->f0B = 1;
    MainGate_start_cursor_script(actor, cursor, 1);
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}

/* Slot 1 of St1a_scripted_text_actor_states (after MainGate_init_scripted_text_actor): runs the actor's cue step by f09 (MainGate_step_actor_cue_00 ... _06).
 * Calls St1a_actor_cue_phases[f09](obj, scene, cursor). */
void MainGate_step_actor_cue_run(StgRec *obj, StgRec *scene, StgRec *cursor) {
    PS1_FN(StgFnRec3, St1a_actor_cue_phases[obj->f09])(obj, scene, cursor);
}

/* Starts cursor scripts on timed frames in scene 0x15, then
 * advances to entry 1 on the first frame of scene 0x17. */
void MainGate_step_actor_cue_00(StgRec *actor, StgRec *scene, StgRec *cursor) {
    actor->prev_anim_id = 0xFF;
    if (scene->f09 == 0x15) {
        switch (scene->f10) {
        case 0x6E:
            MainGate_start_cursor_script(actor, cursor, 1);
            break;
        case 0xA0:
        case 0x3C:
            MainGate_start_cursor_script(actor, cursor, 8);
            break;
        case 0xA:
        case 0xE6:
            MainGate_start_cursor_script(actor, cursor, 9);
            break;
        }
    } else if (scene->f09 == 0x17) {
        if (scene->f10 == 1) {
            MainGate_start_cursor_script(actor, cursor, 2);
            actor->f09 = 1;
            actor->state = 0;
        }
    }
}

/* Selects the cursor script from the scene 0x17 frame number.
 * Starts script 1 and advances to entry 2 when scene 0x18 begins. */
void MainGate_step_actor_cue_01(StgRec *actor, StgRec *scene, StgRec *cursor) {
    actor->prev_anim_id = 0xFF;
    if (scene->f09 == 0x17) {
        switch (scene->f10) {
        case 0x32:
        case 0x46:
        case 0x8C:
        case 0xDC:
            MainGate_start_cursor_script(actor, cursor, 0xA);
            break;
        case 0x3C:
        case 0x73:
        case 0xD2:
        case 0x102:
            MainGate_start_cursor_script(actor, cursor, 2);
            break;
        case 0x14:
        case 0x113:
            MainGate_start_cursor_script(actor, cursor, 0xB);
            break;
        }
    } else if (scene->f09 == 0x18) {
        if (scene->f10 == 1) {
            MainGate_start_cursor_script(actor, cursor, 1);
            actor->f09 = 2;
            actor->state = 0;
        }
    }
}

/* Switches cursor scripts at the cue's scheduled frames and
 * selects animation 2 at frame 0x262. Advances to cue 3 on
 * the first frame of scene 0x1A. */
void MainGate_step_actor_cue_02(StgRec *actor, StgRec *scene, StgRec *cursor) {
    switch (actor->state) {
    case 0:
        actor->prev_anim_id = 0xFF;
        switch (scene->f10) {
        case 0x19F:
        case 0x172:
        case 0x122:
        case 0xE6:
        case 0xA0:
        case 0x7D:
        case 0x32:
            MainGate_start_cursor_script(actor, cursor, 8);
            return;
        case 0x110:
        case 0x186:
        case 0x1D1:
        case 0x154:
        case 0x82:
        case 0xCA:
        case 0x6E:
            MainGate_start_cursor_script(actor, cursor, 1);
            return;
        case 0x262:
            actor->anim_id = 2;
            MainGate_start_cursor_script(actor, cursor, 0xC);
            actor->state++;
            return;
        }
        break;
    case 1:
        if ((scene->f09 == 0x1A) && (scene->f10 == 1)) {
            actor->anim_id = 3;
            MainGate_start_cursor_script(actor, cursor, 3);
            actor->f09 = 3;
            actor->state = 0;
        }
        return;
    }
}

/* Starts cursor script 4 when the animation ends, then handles
 * the timed cues from scenes 0x1A and 0x1F. */
void MainGate_step_actor_cue_03(StgRec *actor, StgRec *scene, StgRec *cursor) {
    switch (actor->state) {
    case 0:
        if (actor->fA7 == -1) {
            MainGate_start_cursor_script(actor, cursor, 4);
            actor->state++;
        }
        break;
    case 1:
        if (scene->f09 == 0x1A && scene->f10 == 0x1E) {
            MainGate_start_cursor_script(actor, cursor, 0xD);
        } else if (scene->f09 == 0x1F && scene->f10 == 1) {
            MainGate_start_cursor_script(actor, cursor, 2);
            actor->f09 = 4;
            actor->state = 0;
        }
        break;
    }
}

/* At frame 1 of cue 0x20, changes the animation, resets the
 * cursor and selects script 2 before moving to the next cue. */
void MainGate_step_actor_cue_04(StgRec *actor, StgRec *scene, StgRec *cursor) {
    if (scene->f09 == 0x20 && scene->f10 == 1) {
        actor->anim_id = 6;
        STG_SET_BYTE_PAIR(cursor->f02, cursor->f03, 0, 0);
        MainGate_start_cursor_script(actor, cursor, 2);
        cursor->f0B = 2;
        actor->f09 = 5;
        actor->state = 0;
    }
}

/* Changes the cursor script on frames 10 and 30. On scene cue
 * 0x21 it changes the scale and animation, then advances to entry 6. */
void MainGate_step_actor_cue_05(StgRec *actor, StgRec *scene, StgRec *cursor) {
    switch (actor->state) {
    case 0:
        actor->prev_anim_id = 0xFF;
        switch (scene->f10) {
        case 0xA:
            MainGate_start_cursor_script(actor, cursor, 0x10);
            break;
        case 0x1E:
            MainGate_start_cursor_script(actor, cursor, 2);
            break;
        case 0x3C:
            actor->state++;
            break;
        }
        break;
    case 1:
        /* NEEDED (formlint plain variants): reread scene->f09 x2 cached in a new local of the field's own type: 6 differing lines. */
        if (scene->f09 == 0x20 && scene->f10 == 0x47) {
            cursor->f0B = 0;
        } else if (scene->f09 == 0x21 && scene->f10 == 1) {
            actor->scale_xy = 0x01990199;
            STG_SET_SCALEZ_COLOUR(actor, 0x199, 0x4210);
            actor->anim_id = 6;
            actor->prev_anim_id = 0xFF;
            STG_SET_BYTE_PAIR(cursor->f02, cursor->f03, 0, 0);
            MainGate_start_cursor_script(actor, cursor, 5);
            actor->f09 = 6;
            actor->state = 0;
        }
        break;
    }
}

/* Restarts animation 7 in two phases, then selects cursor scripts
 * on the timed frames. Advances to cue entry 7 at scene 0x22. */
void MainGate_step_actor_cue_06(StgRec *actor, StgRec *scene, StgRec *cursor) {
    switch (actor->state) {
    case 0:
        if (scene->f10 == 0x3F) {
            actor->anim_id = 7;
            STG_SET_BYTE_PAIR(cursor->f02, cursor->f03, 0, 0);
            actor->state++;
        }
        break;
    case 1:
        if (actor->fA4 == 0xD) {
            actor->anim_id = 7;
            STG_SET_BYTE_PAIR(cursor->f02, cursor->f03, 0xd, 0);
            actor->state++;
        }
        break;
    case 2:
        actor->prev_anim_id = 0xFF;
        switch (scene->f10) {
        case 0x50:
            MainGate_start_cursor_script(actor, cursor, 0xE);
            break;
        case 0x7D:
            MainGate_start_cursor_script(actor, cursor, 5);
            break;
        case 0x8C:
            MainGate_start_cursor_script(actor, cursor, 0xF);
            break;
        case 0xA4:
            actor->state++;
            break;
        }
        break;
    case 3:
        if (scene->f09 == 0x22 && scene->f10 == 1) {
            actor->f09 = 7;
            actor->state = 0;
        }
        break;
    }
}

/* The actor cue table selects this empty callback.
 * St1a_actor_cue_phases word 7. */
void MainGate_step_actor_cue_07_idle(StgRec *unused, StgRec *unused1, StgRec *unused2) {}

/* Clears cursor state and f08, stores -1 in its byte f09 and stores the word St1a_start_cursor_scripts[index] at
 * +4. */
/* FAKEMATCH(ps1-split, edited body): the script word St1a_start_cursor_scripts[index] stored over the byte fields f04..f07 through PS1_SET_BYTE_QUAD_WORD (wide-store, user 2026-11-19 R1; the D16 cast-wide store refused 2026-11-08); functest st1a_MainGate_start_cursor_script */
void MainGate_start_cursor_script(void *unused, StgRec *cursor, s32 index) {
    cursor->state = 0;
    cursor->f08 = 0;
    *(s8 *)&cursor->f09 = -1;
    PS1_SET_BYTE_QUAD_WORD(cursor->f04, cursor->f05, cursor->f06, cursor->f07, St1a_start_cursor_scripts[index]);
}

/* A scrolling-text cursor: the address of a byte string at +4, the byte last read at +8 and last used at +9, the index into the string at +0xA. */
void Stg_text_advance_cursor(StgRec *rec, StgTextCur *cursor) {
    /* Widening the signed cursor index gives 12 differing lines (188 B either way). */
    s8 idx = cursor->idx;
    s32 c = PS1_P(s8, cursor->str)[idx + 1];

    if (c != 0x7E) {
        if (c == 0x7F) {
            cursor->idx = 0;
        } else {
            cursor->idx = idx + 1;
        }
    }
    cursor->cur = PS1_P(u8, cursor->str)[cursor->idx];
    if ((s8)cursor->cur != cursor->prev) {
        Model_rows_copy_with_delta(rec->f88, 0x80007, Math_pack_divmod_scaled((s8)cursor->cur, 0x2D, 0x3C, 5));
    }
    cursor->prev = cursor->cur;
}

/* Calls the entry [f08] of the table St1a_script_actor_variant_cue_tables[f03] with (rec, D_800C4C48, pointer to the group
 * at +0x4E0). */
void MainGate_dispatch_script_actor_variant(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFnArgs, PS1_P(u32, St1a_script_actor_variant_cue_tables[obj->f03])[obj->f08])(obj, D_800C4C48, (u8 *)obj + 0x4E0 /* PS1-layout */);
}

/* Sets the actor's movement and animation scripts. Changes animation
 * on the scene's timed cues, then initializes collision and model
 * state in phase 8 before advancing the actor's mode. */
void MainGate_step_actor_intro_cues(StgRec *actor, void *scene_record, void *cursors) {
    StgRec *scene = (StgRec *)scene_record;
    s32 scene_event;

    switch (actor->f09) {
    case 0:
        ((StgInit *)cursors)->shadow_on = 0;
        Stg_start_first_script_cursor_b(actor, cursors, 0);
        Stg_start_second_script_cursor_b(actor, cursors, 0);
        MainGate_step_player_script_cursors((u8 *)actor, cursors);
        actor->f09 += 1;
        return;
    case 1:
        if (scene->f09 == 1) {
            scene_event = scene->f10;
            if (scene_event == 1) {
                Stg_start_second_script_cursor_b(actor, cursors, 0x11);
            } else if (scene_event == 0x23) {
                Stg_start_second_script_cursor_b(actor, cursors, 0);
            }
        } else if (scene->f09 == 2) {
            switch (scene->f10) {
            case 0xE6:
            case 0x87:
            case 0x41:
                Stg_start_second_script_cursor_b(actor, cursors, 0);
                break;
            case 0xFF:
            case 0xD2:
            case 0x50:
            case 0x14:
                Stg_start_second_script_cursor_b(actor, cursors, 0x11);
                break;
            case 0x12C:
                Stg_start_second_script_cursor_b(actor, cursors, 0);
                actor->f09 += 1;
                break;
            }
        }
        MainGate_step_player_script_cursors((u8 *)actor, cursors);
        return;
    case 2:
        if (scene->f09 == 8) {
            actor->f00 |= 2;
            Table_lookup_entry_stage((u8 *)actor, NULL);
            actor->scale_xy = 0x02000200;
            STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
            actor->f15E = 0x4210;
            actor->anim_id = 0x10;
            actor->f78 = 0;
            actor->prev_anim_id = 0xFF;
            ((StgInit *)cursors)->anim_entry = 0;
            Stg_start_first_script_cursor_b(actor, cursors, 1);
            Stg_start_second_script_cursor_b(actor, cursors, 0);
            Stg_step_model_row_script_pair_7E((u8 *)actor, cursors);
            ((StgInit *)cursors)->shadow_on = 1;
            actor->f09 = 0;
            actor->state = 0;
            actor->f0B = 0;
            actor->f08 += 1;
            /* lbu at 80113420: removing the u8 value cast changes 1 line. */
            Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, ((StgInit *)cursors)->anim_entry);
        }
        return;
    }
}
