#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "ovl/st1b_decls.h"

void Actor_work_clear(u8 *);
extern s16 Fade_timer;

/* Facing-dialogue mode holds the scene camera and turns the actor and
 * player toward each other. It opens message 0x35 when the turn and
 * camera are ready, then restores the camera and player after the message. */
void Flutter_step_facing_dialogue(u8 *header) {
    StgRec *obj = (StgRec *)header;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 camera_pos[4];
    SVECTOR *actor_pos;
    SVECTOR *player_pos;
    s32 pl_add;
    s32 obj_add;

    switch (obj->state) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->state++;
        }
        break;
    case 1:
        if (Fade_timer == 0) {
            pl->f448 = 0x30;
            camera_pos[0] = obj->f180[0].vx;
            camera_pos[1] = obj->f180[0].vy - 0x20;
            camera_pos[2] = obj->f180[0].vz;
            PS1_RESIDUE(camera_pos[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
            Camera_move_start_scene_hold(camera_pos, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
            pl->f00 &= 0xFD;
            obj->state++;
        }
        break;
    case 2:
        actor_pos = (SVECTOR *)&obj->pos;
        player_pos = (SVECTOR *)&pl->pos;
        obj_add = Bearing_step_yaw(actor_pos, player_pos, obj->f56, obj->f64);
        pl_add = Bearing_step_yaw(player_pos, actor_pos, pl->rot.y, obj->f64);
        obj->f56 = (obj->f56 + obj_add) & 0xFFF;
        pl->savedRot.y = ((u16)pl->savedRot.y + pl_add) & 0xFFF;
        if (((s16)obj_add + (s16)pl_add) == 0 && Camera_is_blending() == 0) {
            Moji_start_stage_message(0, 0x35);
            Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
            obj->f09 = 0;
            obj->state++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            obj->state++;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            Actor_work_clear((u8 *)pl);
            pl->f00 |= 2;
            obj->f0B = 0;
            obj->state = 0;
            obj->f09 = 0;
            obj->f08 = 0;
            obj->f0C = 0;
            obj->f0F = 0;
            obj->f0E = 0;
            obj->f0D = 0;
            obj->f04 = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St1b_defer_record_3C0_free_6A34(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* State-0 init, run by the object-loop handler St1b_step_animated_actor_model while f08 is 0: the same code as
 * Flutter_init_actor_model_a (f00 |= 2, model set-up, scale 0x200, colour 0x4210, f08++). */
void Flutter_init_actor_model_b(StgRec *obj) {
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    obj->f08 = obj->f08 + 1;
}

/* The copy of st18 Stg_start_animation_14: animation 0x14 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 0x14, 0), state++. */
void Stg_start_animation_14(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x14, 0);
        obj->state++;
    }
}

/* Handler Flutter_scene_animation_handlers[1]: while state is 0 starts animation 0x15 (Actor_anim_select_yaw_pose(rec, 0x15, 0)) and steps state, so it
 * runs once. Same family as Stg_scene_start_animation_15_a and st02 Stg_scene_start_animation_15. */
void Stg_scene_start_animation_15_b(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x15, 0);
        obj->state++;
    }
}

/* Starts animation 0x16 once: in state 0 calls Actor_anim_select_yaw_pose(rec, 0x16, 0) and advances the state. Mode table: Flutter_scene_animation_handlers slot 2. */
void Stg_scene_start_animation_16_b(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x16, 0);
        obj->state++;
    }
}

/* The Stg_start_animation_17 family (same asm, tools/families.py --extent; m7-extfam3 r1): also st02, st18. The second copy in st1b (the suffix rule, docs/naming.md). */
/* If state == 0: Actor_anim_select_yaw_pose(rec, 0x17, 0), state++. */
void Stg_start_animation_17_b(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x17, 0);
        obj->state++;
    }
}

/* Handler Flutter_scene_animation_handlers[4]: while state is 0 starts animation 0x1A (Actor_anim_select_yaw_pose(rec, 0x1A, 0)) and steps state, so it
 * runs once. Same family as Stg_start_animation_1A_a and st18 Stg_start_animation_1A. */
void Stg_start_animation_1A_b(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x1a, 0);
        obj->state++;
    }
}

/* Starts animation 0x18 and steps backward after the linked
 * cue reaches 0x31. Switches to 0x19 at 0x45 and keeps moving. */
void Flutter_step_actor_retreat(StgRec *actor) {
    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 0x18, 0);
        actor->state++;
        return;
    case 1:
        if (*PS1_P(u8, actor->f98) >= 0x31) {
            Actor_move_by_heading((u8 *)actor, -0x40, 0, 0);
        }
        if (*PS1_P(u8, actor->f98) == 0x45) {
            Actor_anim_select_yaw_pose((u8 *)actor, 0x19, 0);
            actor->state++;
        }
        return;
    case 2:
        Actor_move_by_heading((u8 *)actor, -0x40, 0, 0);
        break;
    }
}

/* The Stg_start_animation_19 family (same asm, tools/families.py --extent; m7-extfam3 r1): also st02, st18. The second copy in st1b (the suffix rule, docs/naming.md). */
/* If state == 0: Actor_anim_select_yaw_pose(rec, 0x19, 0), state++. */
void Stg_start_animation_19_b(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x19, 0);
        obj->state++;
    }
}

/* Calls Flutter_scene_animation_handlers[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec+0x1C, rec+0x14), Actor_anim_tick_b(rec). */
void Stg_actor_run_step_and_animate_c(StgRec *obj) {
    PS1_FN(StgFn, Flutter_scene_animation_handlers[obj->f09])(obj);
    if (obj->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
        Actor_anim_tick_b(obj);
    }
}

/* If f08 == 0: Flutter_init_actor_model_b(rec). Then Stg_actor_run_step_and_animate_c(rec), Shadow_queue_actor(rec, 0x32, 0x2AB, 0). */
void St1b_step_animated_actor_model(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        Flutter_init_actor_model_b((StgRec *)h);
    }
    Stg_actor_run_step_and_animate_c((StgRec *)h);
    Shadow_queue_actor((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

/* Copies pos, fix and rot to pos2, fix2 and rot2; calls Flutter_talk_object_states[f08](rec). If f00 mask 0x02 is set: Shadow_queue_actor(rec, 0x30, 0x200, 0). If state != 0: Actor_anim_tick_b(rec); else state++. */
void Stg_state_dispatch_frame_update(ObjHdr *h) {
    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2 = ((StgMove *)((StgRec *)h))->fix;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFn, Flutter_talk_object_states[((StgRec *)h)->f08])(((StgRec *)h));
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->state != 0) {
        Actor_anim_tick_b(((StgRec *)h));
        return;
    }
    ((StgRec *)h)->state = ((StgRec *)h)->state + 1;
}
