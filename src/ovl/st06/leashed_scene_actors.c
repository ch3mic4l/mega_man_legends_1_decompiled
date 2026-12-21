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
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
/* Moves the City Hall scene actor in two timed steps.
 * Pauses after the first move, waits for the scene cue, then places the actor at
 * the next starting position. The second timer hands off to the next state. */
void Stg_step_scene_actor_reposition(StgRec *actor, s32 spare) {
    u32 ticks; /* the timer minus one, tested as a byte: the plain (u8)actor->f0C == 0 compiles to an andi instead of the original's sll 24 */

    switch (actor->f09) {
    case 0:
        if (Fade_timer == 0) {
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            actor->vel_x = 0x200;
            actor->f0C = -0x60;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 2:
        ticks = *(u8 *)&actor->f0C - 1;
        actor->f0C = ticks;
        if ((ticks << 0x18) == 0) {
            actor->f0C = 3;
            actor->vel_x = 0;
            actor->f09 = actor->f09 + 1;
        }
        break;
    case 3:
        if (D_800C4C51 == 2) {
            u8 next = actor->f09 + 1; /* read before the stores, as the original does (a u32 local changes 51 lines and shrinks the function from 392 to 368 bytes) */

            actor->pos.x = 0x1EA;
            actor->pos.y = -1;
            actor->pos.z = -0x130D;
            actor->vel_x = 0x140;
            actor->f0C = -0x22;
            actor->f56 = 0;
            actor->f1C = (u32)actor->pos.x << 0x10;
            actor->f20 = (u32)actor->pos.y << 0x10;
            actor->f24 = (u32)actor->pos.z << 0x10;
            actor->f09 = next;
        }
        break;
    case 4:
        ticks = *(u8 *)&actor->f0C - 1;
        actor->f0C = ticks;
        if ((ticks << 0x18) == 0) {
            actor->f08 = 2;
            actor->f09 = 0;
        }
        break;
    }
    Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
}

/* Calls Pool_defer_class20_free(r); spare is unused. */
void St06_defer_record_3C0_free_4430(StgRec *r, s32 spare) {
    Pool_defer_class20_free((u8 *)r);
}

/* Calls the handler St06_timed_animation_actor_subtypes[f3](record); f3 is the index byte of the StgFx header. */
void Stg_dispatch_subtype_b(ObjHdr *h) {
    StgFx *fx_rec = (StgFx *)h;
    PS1_FN(StgFxFn, St06_timed_animation_actor_subtypes[fx_rec->f3])(fx_rec);
}

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C.
 * Calls the handler St06_timed_animation_actor_states[f08](record), then St06_step_actor_scene_trigger(record). */
void Stg_dispatch_and_queue_contact(StgFx *h) {
    StgRec *stg_rec = (StgRec *)h;
    PS1_FN(StgFn, St06_timed_animation_actor_states[stg_rec->f08])(stg_rec);
    St06_step_actor_scene_trigger(stg_rec);
}

/* Handler with two phases on f09.
 * f09 == 0: ORs 2 into f00, calls Table_lookup_entry_stage(r, 0), sets f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f78 = 0,
 * adds Record_height_probe(r) to pos.y (stored at +0x16, and shifted left 16 into f20), calls Actor_anim_select_yaw_pose(r, t[0], t[1]) with
 * t = St06_scene_actor_anim_rows + f08 * 4, sets f0D = 0, f0E = 1, f0F = 0 and f09 += 1.
 * Otherwise: copies the 8 bytes at +0x14 to +0x2C, the 16 bytes at f1C to +0x34 and the 8 bytes at +0x54 to +0x5C, calls
 * Actor_anim_tick_b(r); when D_800C4C51 == 1 sets f09 = 0 and f08 += 1.
 * Always ends with Shadow_queue_actor(r, 0x30, 0x200, 0). */
void St06_init_scene_actor_wait_selector_1(StgRec *r) {
    u32 new_y;
    u8 *row;

    if (r->f09 == 0) {
        r->f00 |= 2;
        Table_lookup_entry_stage((u8 *)r, 0);
        r->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
        r->f15E = 0x4210;
        r->f78 = 0;
        new_y = (u16)r->pos.y + Record_height_probe((u8 *)r);
        r->pos.y = new_y;
        r->f20 = (s32)((u32)new_y << 0x10);
        row = &St06_scene_actor_anim_rows[r->f08 * 4];
        Actor_anim_select_yaw_pose((u8 *)r, row[0] /* PS1-layout */, row[1]); /* PS1-layout */
        r->f0D = 0;
        r->f0E = 1;
        r->f0F = 0;
        r->f09 = r->f09 + 1;
    } else {
        StgMove *m = (StgMove *)r;

        m->pos2 = m->pos;
        m->fix2 = m->fix;
        m->rot2 = m->rot;
        Actor_anim_tick_b((u8 *)r);
        if (D_800C4C51 == 1) {
            r->f09 = 0;
            r->f08 = r->f08 + 1;
        }
    }
    Shadow_queue_actor((u8 *)r, 0x30, 0x200, 0);
}

/* Handler with two phases on f09.
 * f09 == 0: calls Actor_anim_select_yaw_pose(r, t[0], t[1]) with t = St06_scene_actor_anim_rows + f08 * 4, sets f0C = t[2] and f09 += 1.
 * Otherwise: copies the 8 bytes at +0x14 to +0x2C, the 16 bytes at f1C to +0x34 and the 8 bytes at +0x54 to +0x5C; when f08 == 2 and
 * fA4 == 0x17 sets f10C = 0xC; when fA7 == -1 it counts f0C down and, once f0C is 0, sets f09 = 0 and f08 += 1; then calls Actor_anim_tick_b(r).
 * Always ends with Shadow_queue_actor(r, 0x30, 0x200, 0). */
void St06_step_timed_animation_row(StgRec *r) {
    u8 *row;
    u8 count; /* formlint: local `count` as u32 would give 1 differing line, as s32 1 differing line */

    if (r->f09 == 0) {
        row = &St06_scene_actor_anim_rows[r->f08 * 4];
        Actor_anim_select_yaw_pose((u8 *)r, row[0] /* PS1-layout */, row[1]); /* PS1-layout */
        r->f0C = row[2];
        r->f09 = r->f09 + 1;
    } else {
        ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
        ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
        ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
        if (r->f08 == 2 && r->fA4 == 0x17) {
            r->f10C = 0xC;
        }
        if (r->fA7 == -1) {
            count = r->f0C;
            if (count == 0) {
                r->f09 = 0;
                r->f08 = r->f08 + 1;
            } else {
                r->f0C = count - 1;
            }
        }
        Actor_anim_tick_b((u8 *)r);
    }
    Shadow_queue_actor((u8 *)r, 0x30, 0x200, 0);
}

/* Handler with two phases on f09.
 * f09 == 0: calls Actor_anim_select_yaw_pose(r, t[0], t[1]) with t = St06_scene_actor_anim_rows + f08 * 4 and sets f09 += 1.
 * Otherwise: copies the 8 bytes at +0x14 to +0x2C, the 16 bytes at +0x1C to +0x34 and the 8 bytes at +0x54 to +0x5C, then calls Actor_anim_tick_b(r).
 * Always ends with Shadow_queue_actor(r, 0x30, 0x200, 0). */
void St06_play_scene_actor_last_anim(StgRec *r) {
    u8 *row;

    if (r->f09 == 0) {
        row = &St06_scene_actor_anim_rows[r->f08 * 4];
        Actor_anim_select_yaw_pose((u8 *)r, row[0] /* PS1-layout */, row[1]); /* PS1-layout */
        r->f09 = r->f09 + 1;
    } else {
        ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
        ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
        ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
        Actor_anim_tick_b((u8 *)r);
    }
    Shadow_queue_actor((u8 *)r, 0x30, 0x200, 0);
}

typedef struct StgTrig {
    u8 selector;  /* 0x0: D_800C4C51 value to match, 0xFF ends the table */
    u8 f1;
    s16 frame; /* 0x2: D_800C4C58 value to match */
} StgTrig;
PS1_LAYOUT(StgTrig, 4);

extern StgTrig St06_actor_scene_triggers[];

/* After each actor state step, match the scene selector and frame
 * against St06_actor_scene_triggers. A matched cue flips the four-frame alternation
 * of the actor field fFC between 1 and 0xB. */
void St06_step_actor_scene_trigger(StgRec *actor) {
    StgTrig *trigger = &St06_actor_scene_triggers[actor->f0D];
    u32 selector = trigger->selector;

    if (selector != 0xFF && D_800C4C51 == selector && D_800C4C58 == trigger->frame) {
        actor->f0D++;
        actor->f0F = 0;
        actor->f0E = (s8)actor->f0E == 0;
    }
    /* f0E is read again here, not cached: a local copy changes 19 lines (204 -> 196 B) */
    if ((s8)actor->f0E != 0) {
        if ((s8)actor->f0F == 0) {
            u8 next_value = 0xB; /* u8 local kept: widening it to u32/s32 changes 6 lines */

            if (actor->fFC == 0xB) {
                next_value = 1;
            }
            actor->fFC = next_value;
        }
        actor->f0F = (actor->f0F + 1) & 3;
        return;
    }
    actor->fFC = 0xB;
    actor->f0F = 0;
}

/* Runs the state handler of a stage record: calls the function that the table St06_contact_approach_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_contact_approach(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_contact_approach_handlers[obj->f08])(obj);
}

extern u8 D_800B5558[];

/* Initialisation: sets bits 1 and 2 (mask 0x6) of f00, calls Table_lookup_entry_stage(rec, 0), sets f158 = 0x02000200, the word at +0x15C = 0x42100200 and zeroes
 * f78, f10 and f58. It adds Bearing_step_yaw(pos, D_800B5558, f56, 0x200) to f56 and Bearing_step_pitch(pos, D_800B5558, 0xC00, 0x400) to f54 (both masked
 * with 0xFFF first), copies pos to f2C8.pos, zeroes f2C8.f08/f0C/f10/f14 and f0B, adds 1 to f08 and calls Actor_anim_select_no_yaw_pose(rec, 0, 0) and Actor_pose_build_yxz(rec).
 * Finally the vector (0, 0, -0x1000) goes through ApplyMatrix with the matrix at f160 and VectorNormalS stores the result at +0x44. */
/* FAKEMATCH(frame-pad): the unused pad[4] covers the 0x10 bytes between the SVECTOR and the VECTOR, with no same-file sibling (refused 2026-11-01 / 11-07); functest st06_func_80114988 */
void Stg_init_contact_approach(StgRec *rec) {
    SVECTOR dir;
    s32 pad[4]; /* unused: the original's VECTOR sits 0x10 bytes above the SVECTOR */
    VECTOR dir_world;
    SVECTOR *pos_ptr;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    pos_ptr = (SVECTOR *)&rec->pos;
    rec->f78 = 0;
    rec->f10 = 0;
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f78 = 0;
    rec->f10 = 0;
    rec->rot_z = 0;
    rec->f56 = rec->f56 & 0xFFF;
    rec->rot_x = rec->rot_x & 0xFFF;
    rec->f56 = rec->f56 + Bearing_step_yaw(pos_ptr, (SVECTOR *)D_800B5558, rec->f56, 0x200);
    rec->rot_x = rec->rot_x + Bearing_step_pitch(pos_ptr, (SVECTOR *)D_800B5558, 0xC00, 0x400);
    rec->f2C8.pos = rec->pos;
    rec->f2C8.live_children = 0; /* stores kept in the original's order: 0x2D8, 0x2DC, then 0x2D0, 0x2D4 */
    rec->f2C8.child_select = 0;
    rec->f2C8.hit_word = 0;
    rec->f2C8.near_slots = 0;
    rec->f0B = 0;
    rec->f08 = rec->f08 + 1;
    Actor_anim_select_no_yaw_pose((u8 *)rec, 0, 0);
    Actor_pose_build_yxz((u8 *)rec);
    dir.vx = 0;
    dir.vy = 0;
    dir.vz = -0x1000;
    ApplyMatrix(&rec->root_matrix, &dir, &dir_world);
    VectorNormalS(&dir_world, (SVECTOR *)((u8 *)rec + 0x44)); /* PS1-layout */
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family: eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state(StgRec *r) {
    r->f08++;
}

/* f08 += 1, then Sound_queue_command_at(0xFF, &pos). */
void St06_advance_mode_with_sound_FF(StgRec *r) {
    r->f08++;
    Sound_queue_command_at(0xFF, &r->pos);
}

/* Advances from the saved origin and attempts to allocate a marker at each step.
 * Selects the contact animation on a hit, or the timeout animation
 * after 20 steps. */
void Stg_step_contact_approach(StgRec *rec) {
    s32 distance;
    u32 step;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    St06_spawn_approach_marker(rec, (s32) rec->f0B);
    step = rec->f0B + 1;
    distance = (step & 0xFF) * 0x64;
    rec->f0B = step;
    rec->pos.x = (u16) rec->f2C8.pos.x + ((s32) (rec->vel_x * distance) >> 0xC);
    rec->pos.y = (u16) rec->f2C8.pos.y + ((s32) (rec->vel_y * distance) >> 0xC);
    rec->pos.z = (u16) rec->f2C8.pos.z + ((s32) (rec->vel_z * distance) >> 0xC);
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
    if (St06_test_hit_or_collision(rec) != 0) {
        Sound_key_off_voice(0x12);
        Sound_queue_command_at(0x140, &rec->pos);
        ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
        rec->f08 += 2;
        Actor_anim_select_no_yaw_pose((u8 *)rec, 2, 0);
        Actor_pose_build_yxz((u8 *)rec);
        rec->f0B *= 2;
        return;
    }
    if ((u8) rec->f0B >= 0x14U) {
        Sound_key_off_voice(0x12);
        rec->f08 += 1;
        Actor_anim_select_no_yaw_pose((u8 *)rec, 1, 0);
        Actor_pose_build_yxz((u8 *)rec);
        rec->state = 0xF;
    }
    St06_queue_joint_4_near_entry(rec);
    rec->f2C8.child_select = rec->f0B * 2;
}

/* Mode 4 of St06_contact_approach_handlers (after Stg_step_contact_approach, which sets the count; mode 5 is Stg_step_saved_path_return). When fA7 is
 * negative (an animation end) it decrements state; at 0 it calls Sound_queue_command_at(0x140, &pos), copies pos to pos2, f08 += 1 (to mode 5),
 * Actor_anim_select_no_yaw_pose(r, 2, 0) (animation 2), Actor_pose_build_yxz(r), f0B *= 2 and returns. Otherwise (or while state is nonzero) it calls
 * Actor_anim_step_pose(r), Actor_pose_build_yxz(r) and St06_queue_joint_4_near_entry(r). */
void St06_wait_anim_then_start_path_return(StgRec *r) {
    StgMove *m;

    m = (StgMove *)r;
    if (r->fA7 < 0) {
        r->state = r->state - 1; /* r->state read again below: a local changes 7 lines, 200 -> 196 B (formlint) */
        if (r->state == 0) {
            Sound_queue_command_at(0x140, &r->pos);
            m->pos2 = m->pos;
            r->f08 = r->f08 + 1;
            Actor_anim_select_no_yaw_pose((u8 *)r, 2, 0);
            Actor_pose_build_yxz((u8 *)r);
            r->f0B = r->f0B * 2;
            return;
        }
    }
    Actor_anim_step_pose(r);
    Actor_pose_build_yxz((u8 *)r);
    St06_queue_joint_4_near_entry(r);
}

/* Retraces the saved path as the countdown expires, clearing occupied slots.
 * Advances the mode at the origin and updates pose every frame. */
void Stg_step_saved_path_return(StgRec *rec) {
    StgSaved06 *saved = &rec->f2C8;
    s32 distance;
    u8 frames_left; /* NEEDED: u32/s32 gives 7 lines off, 280 vs 288 B. */

    if (rec->fA7 < 0) {
        ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
        St06_clear_approach_marker_bit(rec, rec->f0B >> 1);
        frames_left = rec->f0B - 1;
        distance = frames_left * 0x32;
        rec->f0B = frames_left;
        rec->pos.x = saved->pos.x + ((rec->vel_x * distance) >> 0xC);
        rec->pos.y = saved->pos.y + ((rec->vel_y * distance) >> 0xC);
        rec->pos.z = saved->pos.z + ((rec->vel_z * distance) >> 0xC);
        if (rec->f0B == 0) {
            rec->f08 += 1;
        }
    }
    saved->child_select = rec->f0B;
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
}

/* f0C = 1, Pool_defer_class20_free(record), Sound_key_off_voice(0x12). */
void St06_free_contact_actor_and_key_off_12(StgRec *h) {
    u8 *rec_bytes = (u8 *)h;
    h->f0C = 1;
    Pool_defer_class20_free(rec_bytes);
    Sound_key_off_voice(0x12);
}

/* Returns 1 when the top byte of f2C8.f08 is nonzero; otherwise returns Contact_probe_actor(r) != 0. */
s32 St06_test_hit_or_collision(StgRec *r) {
    if ((r->f2C8.hit_word & (0xFFu << 24)) == 0) {
        return Contact_probe_actor((u8 *)r) != 0;
    }
    return 1;
}

/* Two effect words at record +0x2D0, passed together to Nearobj_append_single. */
typedef struct {
    u32 words[2];
} Stg06EffectWords;
PS1_LAYOUT(Stg06EffectWords, 8);

/* Appends one near-object entry (Nearobj_append_single, main's near-object table) at joint 4 (f180[4]) with the two words at +0x2D0 and the
 * flags 0x64000010, then clears the first of those words (f2C8.f08, whose top byte St06_test_hit_or_collision tests). Called
 * by Stg_step_contact_approach and St06_wait_anim_then_start_path_return (modes 3 and 4 of St06_contact_approach_handlers). */
void St06_queue_joint_4_near_entry(StgRec *owner) {
    Nearobj_append_single((u8 *)&owner->f180[4], 0x20, 0, 0xA000, owner->f01,
                 (u8 *)((Stg06EffectWords *)((u8 *)owner + 0x2D0))->words /* PS1-layout */, 0x64000010, 0, 0);
    owner->f2C8.hit_word = 0;
}

/* When Pool_take_class60_actor() returns a record c: c f00 = 1, f02 = 0x16, f03 = (u8)slot, fB8 = this
 * record's address, copies 8 bytes from this record's pos (+0x14) to c + 0xAC and 8 bytes at +0x54
 * from this record to c, sets fB4 = 0x808080, and sets the mask (1 << slot) in the word f10 of
 * this record's f2C8 record. */
void St06_spawn_approach_marker(StgRec *r, s32 slot) {
    StgRec *c = (StgRec *)Pool_take_class60_actor();

    if (c != 0) {
        c->f00 = 1;
        c->f02 = 0x16;
        c->f03 = slot;
        c->fB8 = PS1_A(r);
        *(Bytes8 *)((u8 *)c + 0xAC) = *(Bytes8 *)&r->pos; /* PS1-layout */
        ((StgMove *)c)->rot = ((StgMove *)r)->rot;
        c->fB4 = 0x808080;
        r->f2C8.live_children |= 1 << slot;
    }
}

/* Clears the mask (1 << bit_idx) in f2C8.f10. */
void St06_clear_approach_marker_bit(StgRec *r, s32 bit_idx) {
    r->f2C8.live_children &= ~(1 << bit_idx);
}

extern u32 St06_bouncing_actor_handlers[];

/* An outer handler (ObjCall): the record is viewed in place; a StgRec * local copied from the parameter schedules the a0 save differently (5 differing lines). */
/* Queue the actor shadow when enabled, then run its current mode.
 * Advance fFC through 1–4 every three ticks. A StgRec pointer local
 * in place of the repeated views moves the a0 save by five lines. */
void St06_step_bouncing_actor(ObjHdr *actor) {
    if (((StgRec *)actor)->f00 & 2) {
        Shadow_queue_actor((u8 *)actor, 0x30, 0x100, 0);
    }
    PS1_FN(StgFn, St06_bouncing_actor_handlers[((StgRec *)actor)->f08])((StgRec *)actor);
    ((StgRec *)actor)->f0E++;
    if ((s8)((StgRec *)actor)->f0E >= 3) {
        ((StgRec *)actor)->f0E = 0;
        ((StgRec *)actor)->fFC++;
        if (((StgRec *)actor)->fFC >= 5) {
            ((StgRec *)actor)->fFC = 1;
        }
    }
}

/* Register the actor bank and reset scale, colour and motion.
 * Start animation 0x10, enter mode 1 or 6 from the spawn byte,
 * and clear the per-mode counters. */
void St06_init_bouncing_actor(StgRec *actor) {
    u32 mode;

    actor->f00 |= 6;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    actor->f78 = 0;
    actor->f10 = 0;
    actor->vel_x = 0;
    actor->vel_y = 0;
    actor->vel_z = 0;
    actor->accel_x = 0;
    actor->accel_y = 0;
    actor->f50 = 0;
    Actor_anim_select_yaw_pose((u8 *)actor, 0x10, 0);
    if ((u8)actor->f0C != 0xFF) {
        mode = actor->f08 + 1;
    } else {
        mode = 6;
        STG_SET_BYTE_QUAD(actor->f08, actor->f09, actor->state, actor->f0B, 0, 0, 0, 0);
    }
    actor->f08 = mode;
    STG_SET_BYTE_QUAD(actor->f0C, actor->f0D, actor->f0E, actor->f0F, 0, 0, 0, 0);
}

/* Calls Actor_anim_tick_b(r) and Actor_move_by_heading(r, 0x61, 0, 0), increments f0F and does f08 += 1 when f0F was 0x2D. */
void St06_step_timed_actor_forward_motion(StgRec *r) {
    u32 prev;

    Actor_anim_tick_b(r);
    Actor_move_by_heading((u8 *)r, 0x61, 0, 0);
    prev = r->f0F;
    r->f0F = prev + 1;
    if ((s8) prev == 0x2D) {
        r->f08 = r->f08 + 1;
    }
}

/* Calls Actor_anim_tick_b(r). */
void St06_step_actor_animation_5248(StgRec *r) {
    Actor_anim_tick_b(r);
}

/* Adds -0x400000 to f20, calls Math_round_fixed_to_s16 with the three words from +0x1C and pos, then Actor_anim_tick_b(r). */
void St06_step_bouncing_actor_rise(StgRec *r) {
    r->f20 += 0xFFC00000;
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout: three words from 0x1C */
    Actor_anim_tick_b(r);
}

/* Takes the record at Scene_slot_actors[0]: copies its pos, fix.x and fix.z, sets fix.y = its fix.y + 0x02600000, calls
 * Math_round_fixed_to_s16(&fix, &pos), then Actor_anim_tick_b(r). */
void St06_step_follow_lead_actor(StgRec *r) {
    StgMove *m = (StgMove *)r;
    StgMove *src = PS1_P(StgMove, Scene_slot_actors[0]);

    m->pos = src->pos;
    m->fix.x = src->fix.x;
    m->fix.y = src->fix.y + 0x02600000;
    m->fix.z = src->fix.z;
    Math_round_fixed_to_s16(((StgMotionArr *)m)->fix.values, ((StgMotionArr *)m)->pos.values);
    Actor_anim_tick_b((u8 *)r);
}

/* Sets a stage object to the position words f1C and f24 of the record Scene_slot_actors[0] points at, toggles its flag f0F (bit 0)
 * and moves f1C by -0x80000 when the bit is now set, +0x80000 when clear (so the object alternates on either side of that
 * position, 8 units in the 16.16 position word), then calls Math_round_fixed_to_s16 with the words at +0x1C and the halfwords at +0x14
 * and finishes with Actor_anim_tick_b(obj). Argument: obj, the stage object record. No return value. What the record at
 * Scene_slot_actors[0] is and what the two callees do is not read here, so the name stays func_. */
void St06_step_jitter_at_lead_actor(StgRec *obj) {
    StgRec *src = PS1_P(StgRec, Scene_slot_actors[0]);

    obj->f1C = src->f1C;
    obj->f24 = src->f24;
    obj->f0F = obj->f0F ^ 1; /* f0F is read again by the test below: caching it in a local is 16 differing lines, size 128 -> 132 B (formlint) */
    if (obj->f0F & 1) {
        obj->f1C = obj->f1C + 0xFFF80000;
    } else {
        obj->f1C = obj->f1C + 0x80000;
    }
    Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values); /* PS1-layout */
    Actor_anim_tick_b((u8 *)obj);
}

/* Bounces the actor three times, playing an impact cue and
 * increasing acceleration each time. Pulses scene flags 0x640
 * and 0x51 while the bounce phase is active. */
void St06_step_actor_three_bounces(StgRec *actor) {
    u8 step; /* narrow: widening it to u32/s32 changes 8 lines and shrinks the function from 308 to 300 bytes */
    u8 cnt; /* narrow: widening it to u32/s32 changes 6 lines and shrinks the function from 308 to 304 bytes */
    s32 idx;

    step = actor->f09;
    idx = step;
    if (idx != 1) {
        /* two separate tests with the same exit, kept apart: a switch or one merged test orders the compares differently */
        if (idx >= 2) {
            Actor_anim_tick_b((u8 *)actor);
            return;
        }
        if (idx != 0) {
            Actor_anim_tick_b((u8 *)actor);
            return;
        }
        actor->f09 = step + 1;
        actor->state = 0x1E;
        actor->f0B = 3;
        actor->vel_y = -0x40;
        actor->vel_x = 0;
        actor->accel_y = 2;
    }
    Actor_move_by_heading((u8 *)actor, (s16)((u16)actor->vel_x * 0x10), (s16)((u16)actor->vel_y * 0x10), 0);
    actor->vel_y = actor->vel_y + actor->accel_y;
    if (Contact_move_actor((u8 *)actor) & 0x1000) {
        Sound_queue_command_at(0x155, &actor->pos);
        cnt = actor->f0B - 1;
        actor->vel_y = -0x40;
        actor->accel_y = (u16)actor->accel_y * 2;
        actor->f0B = cnt;
        if (cnt == 0) {
            actor->f09 = actor->f09 + 1;
        }
    }
    if (actor->state == 0) {
        Sce_flag_set(0x640);
        Sce_flag_set(0x51);
        actor->state = actor->state + 1;
    } else {
        actor->state = actor->state - 1;
    }
    Actor_anim_tick_b((u8 *)actor);
}

/* Sets f15E = 0x4210, then calls the handler St06_forward_motion_actor_handlers[f08](record). */
void St06_step_forward_motion_actor(ObjHdr *h) {
    StgRec *stg_rec = (StgRec *)h;
    stg_rec->f15E = 0x4210;
    PS1_FN(StgFn, St06_forward_motion_actor_handlers[stg_rec->f08])(stg_rec);
}

/* ORs 2 into f00, calls Table_lookup_entry_stage(r, 0), sets f56 = 0xC00, the word at +0x15C = 0x200, f158 = 0x02000200, f44 = 0x1640, f46 = -0x10B0,
 * f4C = -0x40, f4E = 0x30, f48, f50, f78 and f10 to 0, calls Actor_anim_select_yaw_pose(r, 0, 0) and f08 += 1. */
void St06_init_forward_motion_launch(StgRec *r) {
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, 0);
    r->f56 = 0xC00;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->vel_x = 0x1640;
    r->vel_y = -0x10B0;
    r->accel_x = -0x40;
    r->f78 = 0;
    r->f10 = 0;
    r->scale_xy = 0x02000200;
    r->vel_z = 0;
    r->accel_y = 0x30;
    r->f50 = 0;
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->f08 += 1;
}

/* Calls Actor_anim_tick_b(rec_ptr). */
void St06_step_actor_animation_55C8(StgRec *h) {
    void *rec_ptr = (void *)h;
    Actor_anim_tick_b(rec_ptr);
}

/* Move the actor along its heading and update its height.
 * Integrate the three speed components and advance animation. */
void St06_step_actor_forward_motion(StgRec *actor) {
    s32 fixed_y;

    Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
    fixed_y = (s32)actor->f20 - ((u32)actor->vel_y << 12);
    actor->f20 = fixed_y;
    actor->pos.y = fixed_y >> 16;
    actor->vel_x = actor->vel_x + actor->accel_x;
    actor->vel_y = actor->vel_y + actor->accel_y;
    actor->vel_z = actor->vel_z + actor->f50;
    Actor_anim_tick_b(actor);
}

/* Sets f4C = -0x40 and f08 = 4, then calls Actor_anim_tick_b(r). */
void St06_set_accel_and_enter_mode_4(StgRec *h) {
    u8 *rec_bytes = (u8 *)h;
    h->accel_x = -0x40;
    h->f08 = 4;
    Actor_anim_tick_b(rec_bytes);
}

/* Adds f4C, f4E and f50 to f44, f46 and f48 (16 bit), calls Actor_move_by_heading(r, -f44, 0, 0), subtracts f46 << 12 from f20, sets
 * pos.y = f20 >> 16 and calls Actor_anim_tick_b(r). Then, in the record at D_800C4C70, sets fix.x = f1C, fix.y = f20 + 0x02600000,
 * fix.z = f24 and calls Math_round_fixed_to_s16(&fix, &pos). */
void St06_step_forward_motion_and_place_follower(StgRec *r) {
    StgMove *o;
    s32 t;

    *(u16 *)&r->vel_x = *(u16 *)&r->vel_x + *(u16 *)&r->accel_x;
    *(u16 *)&r->vel_y = *(u16 *)&r->vel_y + *(u16 *)&r->accel_y;
    *(u16 *)&r->vel_z = *(u16 *)&r->vel_z + *(u16 *)&r->f50;
    Actor_move_by_heading((u8 *)r, (s32)(s16)((s32)*(u16 *)&r->vel_x * -1), 0, 0);
    t = r->f20 - (s32)((u32)r->vel_y << 12);
    r->f20 = t;
    r->pos.y = t >> 16;
    Actor_anim_tick_b((u8 *)r);
    o = PS1_P(StgMove, D_800C4C70);
    o->fix.x = r->f1C;
    o->fix.y = (s32)(r->f20 + 0x02600000);
    o->fix.z = r->f24;
    Math_round_fixed_to_s16(((StgMotionArr *)o)->fix.values, ((StgMotionArr *)o)->pos.values);
}

/* Calls the handler St06_scene_effect_model_subtypes[f3](record); f3 is the index byte of the StgFx header. */
void Stg_dispatch_subtype_c(ObjHdr *h) {
    StgFx *fx_rec = (StgFx *)h;
    PS1_FN(StgFxFn, St06_scene_effect_model_subtypes[fx_rec->f3])(fx_rec);
}

/* Sets up the effect model on its first step, then updates fFC
 * from the shared counter, saves the pose and advances animation. */
void St06_step_scene_effect_model(StgFx *effect) {
    StgRec *actor = (StgRec *)effect;

    if (actor->f08 == 0) {
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, 0);
        actor->scale_xy = 0x04000400;
        STG_SET_SCALEZ_COLOUR(actor, 0x400, 0);
        actor->f15E = 0x4210;
        actor->f56 = 0x8C0;
        Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
        actor->f08 = actor->f08 + 1;
    }
    if ((D_800C4C58 & 7) >= 4) {
        actor->fFC = 0xB;
    } else {
        actor->fFC = 1;
    }
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    Actor_anim_tick_b((u8 *)actor);
}

extern u32 St06_shadow_and_hit_actor_states[];

/* Sets f15E = 0x4210; when f00 has the mask 0x02 set it calls Shadow_queue_actor(r, 0x30, 0x200, 0); calls the handler St06_shadow_and_hit_actor_states[f08](record);
 * then calls Hit_queue_test(r, 3, -1, 0) when f09 is nonzero and Hit_queue_test(r, 1, -1, 0) otherwise. */
void Stg_actor_step_shadow_and_hit(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, St06_shadow_and_hit_actor_states[((StgRec *)h)->f08])(((StgRec *)h));
    /* the call sits in both arms: one call with a selected a1 (s32 local) moves the a0 copy out of the branch delay slot (4 lines differ) */
    if (((StgRec *)h)->f09 != 0) {
        Hit_queue_test((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        Hit_queue_test((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* The same function as st05's Stg_actor_init_with_anim_f0E (identical asm: tools/families.py). */
/* Set-up: sets f00 mask 0x02, calls Table_lookup_entry_stage, sets f158..f15E, clears the motion fields and copies pos and rotation into
 * the StgMove pos2/rot2/fix2 copies; calls Actor_anim_select_yaw_pose(r, f0E, 0) and steps f08. */
void Stg_actor_init_with_anim_f0E(StgRec *r) {
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->rot_x = 0;
    r->rot_z = 0;
    r->f78 = 0;
    r->f10 = 0;
    r->vel_x = 0;
    r->vel_y = 0;
    r->f1C = (u32)r->pos.x << 0x10;
    /* `arg0->pos.y` is read 2 times: cached in a local it gives 37 differing lines (268 -> 264 B) (formlint) */
    r->f20 = (u32)r->pos.y << 0x10;
    ((StgMove *)r)->pos2.y = r->pos.y;
    /* `arg0->pos.z` is read 2 times: cached in a local it gives 33 differing lines (268 -> 264 B) (formlint) */
    r->f24 = (u32)r->pos.z << 0x10;
    r->f15E = 0x4210;
    ((StgMove *)r)->pos2.z = r->pos.z;
    ((StgMove *)r)->rot2.x = r->rot_x;
    ((StgMove *)r)->rot2.y = r->f56;
    ((StgMove *)r)->rot2.z = r->rot_z;
    ((StgMove *)r)->fix2.x = r->f1C;
    ((StgMove *)r)->fix2.y = r->f20;
    ((StgMove *)r)->fix2.z = r->f24;
    ((StgMove *)r)->pos2.x = r->pos.x;
    r->vel_z = 0;
    r->accel_x = 0;
    r->accel_y = 0;
    r->f50 = 0;
    r->f09 = 0;
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = r->f08 + 1;
}

/* Calls Actor_move_by_heading(r, f44, 0, 0). When f0D is 0 calls Actor_anim_tick_b(r); otherwise calls Actor_anim_select_yaw_pose(r, f0E, 0) and sets f0D = 0. */
void Stg_move_forward_and_animate_e(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Per-frame handler. Copies pos to pos2, fix.x/y/z/w to fix2 and rot to rot2; calls the handler St06_leash_obj_handlers[f08](record, fix.w);
 * when f00 has the mask 0x02 set calls Shadow_queue_actor(r, 0xC, 0x200, 0). When f0B is nonzero calls Actor_anim_tick_b(r); otherwise sets f0B = 1.
 * The leashed object's per-frame wrapper (entry of St06_pool_20_kind_4E_subhandlers): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 fw;
    u8 started; /* NEEDED: u32/s32 each changes 1 line (formlint, subrec152). */

    ((StgMove *)((StgRec *)obj))->pos2 = ((StgMove *)((StgRec *)obj))->pos;
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    fw = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = fw;
    ((StgMove *)((StgRec *)obj))->rot2 = ((StgMove *)((StgRec *)obj))->rot;
    PS1_FN(StgFn3, St06_leash_obj_handlers[((StgRec *)obj)->f08])(((StgRec *)obj), fw);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)obj), 0xC, 0x200, 0);
    }
    started = ((StgRec *)obj)->f0B;
    if (started != 0) {
        Actor_anim_tick_b((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->f0B = started + 1;
}

/* Starts the leash object at its ground-relative height and saves that position as home. */
void Stg_leash_obj_init(StgRec *rec, s32 spare) {
    s32 ground_y;

    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    rec->f64 = 0x80;
    rec->f00 |= 2;
    rec->f66 = (rand() & 0xF) - 8;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x01800180;
    STG_SET_SCALEZ_COLOUR(rec, 0x180, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    ground_y = Record_height_probe((u8 *)rec) - 0x64;
    rec->pos.y = ground_y;
    rec->f20 = (u32)(s32)ground_y << 0x10;
    ((StgLeashRec *)rec)->home = rec->pos;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->vel_x = 0x10;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->sub.f4 = (rand() & 0x7F) | 1;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08 = 1;
    rec->f0B = 0;
}

/* spare is unused. f56 = (f56 + f66) & 0xFFF; decrements sub.f4 and, at 0, sets f08 = 3 and f09 = 0; then calls Stg_leash_obj_hover(r).
 * Slot 1 of the leashed object's state table St06_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *r, s32 spare) {
    r->f56 = ((u16)r->f56 + (u16)r->f66) & 0xFFF;
    if (--r->sub.f4 == 0) {
        r->f08 = 3;
        r->f09 = 0;
    }
    Stg_leash_obj_hover(r);
}

/* spare is unused. Stores Math_distance_3s16_rec(&pos, +0x364) >> 7 in the word at +0x350, then switches on f09.
 * Case 0: when that value (unsigned) is >= f0D (a signed byte, sign-extended) and f0D is nonzero, f09 += 1; otherwise falls into the reset.
 * Case 1: f56 = (f56 + Bearing_step_yaw(&pos, +0x364, f56, f64)) & 0xFFF; stays while the value is >= 2, otherwise does the reset.
 * Reset: Stg_leash_obj_pick_wander(r), f08 = 1, f09 = 0. Ends with Stg_leash_obj_hover(r).
 * Slot 3 of the leashed object's state table St06_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *r, s32 spare) {
    s32 dist;
    s32 lim;
    u8 phase; /* NEEDED (formlint): as u32 or s32, 7 differing lines, size 224 -> 220 B */

    dist = Math_distance_3s16_rec((u8 *)&r->pos, (u8 *)r + 0x364 /* PS1-layout */) >> 7;
    STG_SET_HALF_PAIR_WORD(r->f350, r->f352, dist);
    phase = r->f09;
    switch (phase) {
    case 0:
        lim = r->f0D;
        if (((u32)dist >= (u32)lim) && (lim != 0)) {
            r->f09 = phase + 1;
            break;
        }
        goto reset_state;
    case 1:
        r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)((u8 *)r + 0x364), r->f56, r->f64)) & 0xFFF; /* PS1-layout */
        if ((u32)*(s32 *)((u8 *)r + 0x350) >= 2U) { /* PS1-layout */
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(r);
        r->f08 = 1;
        r->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(r);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * spare is unused. Calls Pool_defer_class20_free(r). */
void Stg_leash_obj_release(StgRec *r, s32 spare) {
    Pool_defer_class20_free((u8 *)r);
}

extern u16 St06_ground_height_jitter[];

/* A stage object keeps near the ground height Record_height_probe returns for it: it moves by its own step (f44, f46), and when Map_test_point_outside says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g: more than 0x64 above it, y drops to the ground plus a jitter
 * (0..7 table entries from the scratchpad's random halfword) less 0x64 and the step f46 is -0x10; more than 0x190 below it, y rises to the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *r) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, 0);
    if (Map_test_point_outside(&r->pos) != 0) {
        Pool_defer_class20_free((u8 *)r);
        return;
    }
    ground = Record_height_probe((u8 *)r);
    g = ground;
    jit = St06_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = r->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        r->pos.y = ground + (jit - lim);
        r->vel_y = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        r->pos.y = ground + (jit - lim);
        r->vel_y = 0x10;
        return;
    }
    r->pos.y = y + jit;
}

/* Sets sub.f4 = (rand() & 0x7F) | 1, f46 = (rand() & 0xF) + 8 and f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *r) {
    r->sub.f4 = (rand() & 0x7F) | 1;
    r->vel_y = (rand() & 0xF) + 8;
    r->f66 = (rand() & 0xF) - 8;
}

/* Per-frame update of the table-cue actor (state table St06_table_cue_actor_mode_handlers, entry 0 St06_init_table_cue_actor); slot 0 of St06_pool_40_kind_0B_subhandlers. */
/* An ObjCall handler: runs the state handler St06_table_cue_actor_mode_handlers[f09], calls Actor_anim_tick_b(rec) when f0D is 0, then calls Stg_step_model_row_halfword_script_pair_2A_40(rec, &f4E0). */
/* FAKEMATCH(D7, edited body): hold f4E0's address across the state handler and optional update (R2 scope 2026-11-11). */
void St06_table_cue_actor_update(ObjHdr *hdr) {
    u8 *tab_rec = ((StgRec *)hdr)->f4E0;

    PS1_FN(StgFn, St06_table_cue_actor_mode_handlers[((StgRec *)hdr)->f09])((StgRec *)hdr);
    if (((StgRec *)hdr)->f0D == 0) {
        Actor_anim_tick_b((StgRec *)hdr);
    }
    Stg_step_model_row_halfword_script_pair_2A_40((StgRec *)hdr, tab_rec);
}

/* f54 = 0, f58 = 0, the halfword at +0x18 = -0x32, mask 0x02 of f00 set, Table_lookup_entry_stage(record,
 * NULL), Actor_anim_select_yaw_pose(record, 1, 0), Stg_init_script_pair_cursor(record, record + 0x4E0, 0), the word f158 =
 * 0x02000200, the word at +0x15C = 0x42100200, f09 = 1, f0D += 1, state += 1. */
void St06_init_table_cue_actor(StgRec *r) {
    r->rot_x = 0;
    r->rot_z = 0;
    r->pos.z = -0x32;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
    Stg_init_script_pair_cursor(r, (StgTabRec *)r->f4E0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    r->f09 = 1;
    r->f0D++;
    r->state++;
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 1, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0), f10C = 0x14, state += 1. */
/* FAKEMATCH(D7): the +0x4E0 StgTabRec address is formed at the top and passed once to Stg_init_script_pair_cursor after Actor_anim_select_yaw_pose (D7 one-use pointer, refused 2026-11-02; one C call, so the 11-08 two-call rule does not cover it) */
void St06_start_anim_1_select_table_0(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        Stg_init_script_pair_cursor(r, tab_rec, 0);
        r->f10C = 0x14;
        r->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 1, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 1), state += 1. */
/* FAKEMATCH(D7): the +0x4E0 StgTabRec address is formed at the top and passed once to Stg_init_script_pair_cursor after Actor_anim_select_yaw_pose (D7 one-use pointer, refused 2026-11-02; one C call, so the 11-08 two-call rule does not cover it) */
void St06_start_anim_1_select_table_1(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        Stg_init_script_pair_cursor(r, tab_rec, 1);
        r->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 2, 0), f10C = 5, Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 2), state += 1.
 * Every call, switching on D_800C4C58: 0x78 calls Stg_init_script_pair_cursor(..., 4), 0xF0 calls it with 5, and 0x91, 0x73 and 0x172 call it with 3. */
void St06_step_anim_2_table_cues(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->f10C = 5;
        Stg_init_script_pair_cursor(r, tab_rec, 2);
        r->state++;
    }
    switch (D_800C4C58) {
    case 0x78:
        Stg_init_script_pair_cursor(r, tab_rec, 4);
        break;
    case 0xF0:
        Stg_init_script_pair_cursor(r, tab_rec, 5);
        break;
    case 0x91:
    case 0x73:
    case 0x172:
        Stg_init_script_pair_cursor(r, tab_rec, 3);
        break;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 3, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 6), state += 1. Every call: when D_800C4C58 == 0x23A, Stg_init_script_pair_cursor(..., 7). */
void St06_step_anim_3_table_cues(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 3, 0);
        Stg_init_script_pair_cursor(r, tab_rec, 6);
        r->state++;
    }
    if (D_800C4C58 == 0x23A) {
        Stg_init_script_pair_cursor(r, tab_rec, 7);
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 4, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 8), f0D += 1, state += 1. */
/* FAKEMATCH(D7): the +0x4E0 StgTabRec address is formed at the top and passed once to Stg_init_script_pair_cursor after Actor_anim_select_yaw_pose (D7 one-use pointer, refused 2026-11-02; one C call, so the 11-08 two-call rule does not cover it) */
void St06_start_anim_4_select_table_8_stop_tick(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        Stg_init_script_pair_cursor(r, tab_rec, 8);
        r->f0D++;
        r->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 5, 0), the byte at +0x118 = 0x16, Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 9), state += 1.
 * Every call: when D_800C4C58 == 0x1E, Stg_init_script_pair_cursor(..., 0xA). */
void St06_step_anim_5_table_cues(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 5, 0);
        r->f118 = 0x16;
        Stg_init_script_pair_cursor(r, tab_rec, 9);
        r->state++;
    }
    if (D_800C4C58 == 0x1E) {
        Stg_init_script_pair_cursor(r, tab_rec, 0xA);
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 6, 0), the byte at +0x118 = 0x15, Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0xB), state += 1.
 * Every call: when D_800C4C58 == 0xF2, Stg_init_script_pair_cursor(..., 0). */
void St06_step_anim_6_table_cues(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        r->f118 = 0x15;
        Stg_init_script_pair_cursor(r, tab_rec, 0xB);
        r->state++;
    }
    if (D_800C4C58 == 0xF2) {
        Stg_init_script_pair_cursor(r, tab_rec, 0);
    }
}

/* When state is 0: pos = (-0x39, 0x1D, -0x352), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0xC), state += 1. */
void St06_place_actor_and_select_table_C(StgRec *r) {
    StgTabRec *t = (StgTabRec *)r->f4E0;

    if (r->state == 0) {
        r->pos.x = -0x39;
        r->pos.y = 0x1D;
        r->pos.z = -0x352;
        Stg_init_script_pair_cursor(r, t, 0xC);
        r->state++;
    }
}

/* When state is 0: pos = (0, 0, -0x32), Actor_anim_select_yaw_pose(r, 7, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0xD), state += 1.
 * Every call: when D_800C4C58 == 0x78, Stg_init_script_pair_cursor(..., 0xE). */
void St06_place_actor_and_step_anim_7_cues(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        r->pos.x = 0;
        r->pos.y = 0;
        r->pos.z = -0x32;
        Actor_anim_select_yaw_pose((u8 *)r, 7, 0);
        Stg_init_script_pair_cursor(r, tab_rec, 0xD);
        r->state++;
    }
    if (D_800C4C58 == 0x78) {
        Stg_init_script_pair_cursor(r, tab_rec, 0xE);
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 8, 0), the byte at +0x118 = 8, state += 1. */
void St06_start_anim_8_once(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
        r->f118 = 8;
        r->state += 1;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 9, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0xF), state += 1. Then when D_800C4C58 is 0x4B, f0D += 1; when it is 0x5C, Stg_init_script_pair_cursor(r, tab, 0x11). */
void St06_step_anim_9_table_cues(StgRec *r) {
    StgTabRec *tab;

    tab = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 9, 0);
        Stg_init_script_pair_cursor(r, tab, 0xF);
        r->state++;
    }
    if (D_800C4C58 == 0x4B) {
        r->f0D++;
    }
    if (D_800C4C58 == 0x5C) {
        Stg_init_script_pair_cursor(r, tab, 0x11);
    }
}

extern s16 St06_orbit_angle;

/* Start the orbit with script 6 and switch scripts at scene ticks 0x10E and 0x15E.
 * Counter-rotate the actor as it circles the point (0x32, -0xFA). */
void St06_step_scripted_actor_orbit(StgRec *actor) {
    StgTabRec *script_table;

    script_table = (StgTabRec *)actor->f4E0;
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
        Stg_init_script_pair_cursor(actor, script_table, 6);
        St06_orbit_angle = 0x400;
        actor->f56 = 0x400;
        actor->state++;
    }
    switch (D_800C4C58) {
    case 0x10E:
        Stg_init_script_pair_cursor(actor, script_table, 0x13);
        break;
    case 0x15E:
        Stg_init_script_pair_cursor(actor, script_table, 7);
        break;
    }
    if (actor->f56 == 0) {
        actor->f56 = 0xFF0;
    } else {
        actor->f56 = actor->f56 - 0x10;
    }
    if (St06_orbit_angle == 0x1000) {
        St06_orbit_angle = 0;
    } else {
        St06_orbit_angle += 0x10;
    }
    actor->pos.x = ((s32)((u32)rcos(St06_orbit_angle) << 7) >> 12) + 0x32;
    actor->pos.z = ((s32)((u32)rsin(St06_orbit_angle) << 7) >> 12) - 0xFA;
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 0xB, 0), pos = (0x28, 0, -0x78), f56 = 0x400, Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0x15), state += 1. While D_800C4C58 < 0xA, pos.x -= 4. */
/* FAKEMATCH(D7): the +0x4E0 StgTabRec address is formed at the top and passed once to Stg_init_script_pair_cursor after Actor_anim_select_yaw_pose (D7 one-use pointer, refused 2026-11-02; one C call, so the 11-08 two-call rule does not cover it) */
void St06_init_tab_actor_and_slide_x(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0xB, 0);
        ((StgMove *)r)->pos.x = 0x28;
        ((StgMove *)r)->pos.z = -0x78;
        ((StgMove *)r)->pos.y = 0;
        r->f56 = 0x400;
        Stg_init_script_pair_cursor(r, tab_rec, 0x15);
        r->state++;
    }
    if (D_800C4C58 < 0xA) {
        ((StgMove *)r)->pos.x -= 4;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 0xC, 0), pos = (0x14, 0, -0x46), f54 = f56 = f58 = 0, Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0x17), Actor_anim_tick_b(r), state += 1. D_800C4C58 of 0x8E calls Stg_init_script_pair_cursor(r, tab, 0x1A), 0xA5 calls it with 0x17. */
void St06_place_actor_and_step_anim_C_cues(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0xC, 0);
        r->pos.x = 0x14;
        r->rot_x = 0;
        r->f56 = 0;
        r->rot_z = 0;
        r->pos.y = 0;
        r->pos.z = -0x46;
        Stg_init_script_pair_cursor(r, tab_rec, 0x17);
        Actor_anim_tick_b(r);
        r->state += 1;
    }
    if (D_800C4C58 == 0x8E) {
        Stg_init_script_pair_cursor(r, tab_rec, 0x1A);
    }
    if (D_800C4C58 == 0xA5) {
        Stg_init_script_pair_cursor(r, tab_rec, 0x17);
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 0xD, 0), state += 1. */
void St06_start_anim_0D_once(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0xd, 0);
        r->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 0x10, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0), state += 1. */
/* FAKEMATCH(D7): the +0x4E0 StgTabRec address is formed at the top and passed once to Stg_init_script_pair_cursor after Actor_anim_select_yaw_pose (D7 one-use pointer, refused 2026-11-02; one C call, so the 11-08 two-call rule does not cover it) */
void St06_start_anim_10_select_table_0(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0x10, 0);
        Stg_init_script_pair_cursor(r, tab_rec, 0);
        r->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 0x11, 0), Stg_init_script_pair_cursor(r, the StgTabRec at +0x4E0, 0x18), state += 1. Then when D_800C4C58 is 0x23A, f0D += 1; when it is 0x258, Stg_init_script_pair_cursor(r, tab, 0x19). */
void St06_step_anim_11_table_cues(StgRec *r) {
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0x11, 0);
        Stg_init_script_pair_cursor(r, tab_rec, 0x18);
        r->state++;
    }
    if (D_800C4C58 == 0x23A) {
        r->f0D++;
    }
    if (D_800C4C58 == 0x258) {
        Stg_init_script_pair_cursor(r, tab_rec, 0x19);
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(r, 0xF, 0), state += 1. */
void St06_start_anim_F_once(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0xf, 0);
        r->state++;
    }
}

/* Resets the StgTabRec tab_rec: f00 = f04 = f06 = f0A = 0, f02 = f08 = -1, then f0C = St06_first_model_row_sequences[tab_idx] and f10 = St06_second_model_row_sequences[tab_idx] (two table pointers picked by index). spare is unused. */
void Stg_init_script_pair_cursor(void *spare, StgTabRec *tab_rec, s32 tab_idx) {
    tab_rec->f04 = 0;
    tab_rec->f00 = 0;
    tab_rec->f0A = 0;
    tab_rec->f06 = 0;
    tab_rec->f08 = -1;
    tab_rec->f02 = -1;
    tab_rec->f0C = St06_first_model_row_sequences[tab_idx];
    tab_rec->f10 = St06_second_model_row_sequences[tab_idx];
}

/* Steps the two sequences of the StgTabRec arg1 (arg0 is the StgRec owning it). Each sequence is a u16 list reached through f0C (cursor f04, current value f00, last value f02) and f10 (cursor f0A, value f06, last value f08). Per list: unless the next entry is 0x3FFF, advance the cursor, wrapping it to 0 when the next entry is 0x7FFF; load the entry at the cursor; when it differs from the last value, Model_rows_copy_with_delta(arg0->f88, 0x110010 (0x130012 for the f10 list), Math_pack_divmod_scaled(value, 0x2A, 0x40, 6)); then save the value as the last one. */
void Stg_step_model_row_halfword_script_pair_2A_40(void *owner_rec, void *tab_ptr) {
    StgTabRec *t = (StgTabRec *)tab_ptr;
    u32 val;

    /* NEEDED: Caching the first sequence address changes 5 lines (332 -> 332 B). */
    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        Model_rows_copy_with_delta(((StgRec *)owner_rec)->f88, 0x110010, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = t->f00;

    /* NEEDED: Caching the second sequence address changes 10 lines (332 -> 332 B). */
    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        Model_rows_copy_with_delta(((StgRec *)owner_rec)->f88, 0x130012, Math_pack_divmod_scaled((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = t->f06;
}

/* Copies pos/fix/rot to pos2/fix2/rot2 and fAC to fAD, then calls the handler St06_scene_flight_actor_handlers[f08](r, D_800C4C48, r + 0x440). When fAC changed, Actor_anim_select_yaw_pose(r, fAC, 0), else Actor_anim_tick_b(r). When pos.y >= -0x7FF, Shadow_queue_actor(r, 0x100, 0x200, 0). */
void St06_update_scene_flight_actor(ObjHdr *h) {
    StgRec *stg_rec = (StgRec *)h;
    u8 anim_id; /* u8: u32 or s32 differ in 1 line */

    ((StgMove *)stg_rec)->pos2 = ((StgMove *)stg_rec)->pos;
    ((StgMove *)stg_rec)->fix2 = ((StgMove *)stg_rec)->fix;
    ((StgMove *)stg_rec)->rot2 = ((StgMove *)stg_rec)->rot;
    stg_rec->prev_anim_id = stg_rec->anim_id; /* fAC reread: a cached local differs in 48 lines, 264 -> 268 B */
    PS1_FN(StgFnScene, St06_scene_flight_actor_handlers[stg_rec->f08])(stg_rec, D_800C4C48, (u8 *)stg_rec + 0x440); /* PS1-layout: dispatcher arg at +0x440 */
    anim_id = stg_rec->anim_id;
    if (anim_id != stg_rec->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)stg_rec, (s32)anim_id, 0);
    } else {
        Actor_anim_tick_b((u8 *)stg_rec);
    }
    if (stg_rec->pos.y >= -0x7FF) {
        Shadow_queue_actor((u8 *)stg_rec, 0x100, 0x200, 0);
    }
}

void Table_lookup_entry_alt(u8 *, u8 *);

/* Init step of the f08 dispatch (called through St06_scene_flight_actor_handlers[f08]; tab_bytes is the St06FlightTab at +0x440): f00 |= 2, Table_lookup_entry_alt(r, 0), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f78 = fAC = f09 = 0, fAD = 0xFF, tab_bytes->f00 = 0. pos.y += Record_height_probe(r), tab_bytes->f02 = pos.y, f20 = pos.y << 16, f08 += 1. */
void St06_init_scene_actor_flight(StgRec *r, u8 *spare, u8 *tab_bytes) {
    s16 y; /* narrow: widening it to s32 changes 1 line (formlint) */

    r->f00 |= 2;
    Table_lookup_entry_alt((u8 *)r, (u8 *)0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    r->anim_id = 0;
    r->prev_anim_id = 0xFF;
    ((St06FlightTab *)tab_bytes)->f00 = 0;
    y = ((StgMove *)r)->pos.y + Record_height_probe((u8 *)r);
    ((StgMove *)r)->pos.y = y;
    ((St06FlightTab *)tab_bytes)->f02 = y;
    r->f09 = 0;
    r->f20 = (u32)(s32)((StgMove *)r)->pos.y << 0x10;
    r->f08++;
}
