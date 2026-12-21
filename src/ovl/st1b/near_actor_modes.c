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
#include "stgreq_ids.h"
#include "gamehelpers.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "ovl/st1b_decls.h"

/* The handlers of Flutter_group_actor_handlers (Flutter_step_group_actor_animation calls them): the record and its halfword at +0x328 (f328), which they store and read as pos.y. */
typedef void St1bGroupFn(StgRec *, u16 *);

void Cd_enqueue_2(s32, s32, s32);
void Actor_work_clear(u8 *);
void Cd_enqueue_4_id(u32);
s32 Cd_is_reading(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
extern s16 Fade_timer;
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Sequence driven by the byte f04, one step per call. 0: Fade_start_task(0xA). 1: when
 * Actor_end_check(player) is nonzero, clears mask 0x03 of pl->f00, calls Pool_apply_flags(0x56, 0x80)
 * and Cd_enqueue_4_id(0x20000020). 2: when Cd_is_reading() is nonzero, stores 0x14 in the word at
 * +0xC. 3: counts that word down and at 0 calls Fade_start_task(2). 4: Flutter_begin_ending_departure(record). 5:
 * when Fade_timer is 0 and the byte at the address held in fA4 is 0xFF, calls Fade_start_task(0xB).
 * Steps 0 to 5 each add 1 to f04 when they act; 0 and 4 always do, and 4 and 5 fall into the next
 * step. 6: Stg_run_row_handler_c(record), Camera_step_scene_script(), Scene_step_script_record(); then, when f04 is 6 and
 * Fade_timer is 0, stores to the D_800C35xx bytes and halfwords, f00 = 0, Cd_enqueue_2(0, 1, 0),
 * sets mask 0x01 of pl->f00 and calls Actor_work_clear(player).
 * Scene_step_transition passes D_800C4C48 through mode 0x49. The countdown
 * is the word D_800C4C54 cleared by Scene_start_transition at scene start. */
void Flutter_step_ending_departure(StgRec *obj) {
    switch (obj->f04) {
    case 0:
        Fade_start_task(0xA);
        obj->f04++;
        break;
    case 1: {
        PL_WORK *pl = (PL_WORK *)Player_work;

        if (Actor_end_check((u8 *)pl) != 0) {
            pl->f00 &= 0xFC;
            Pool_apply_flags(0x56, 0x80);
            Cd_enqueue_4_id(0x20000020);
            obj->f04++;
        }
        break;
    }
    case 2:
        if (Cd_is_reading() != 0) {
            ((StgStepHdl *)obj)->countdown = 0x14;
            obj->f04++;
        }
        break;
    case 3:
        if (--((StgStepHdl *)obj)->countdown == 0) {
            Fade_start_task(2);
            obj->f04++;
        }
        break;
    case 4:
        Flutter_begin_ending_departure(obj);
        obj->f04++;
        /* fall through */
    case 5:
        if ((Fade_timer == 0) && (*PS1_P(u8, ((StgHdlRec *)obj)->script_record) == 0xFF)) {
            Fade_start_task(0xB);
            obj->f04++;
        }
        /* fall through */
    case 6:
        Stg_run_row_handler_c((StgHdlRec *)obj);
        Camera_step_scene_script();
        Scene_step_script_record();
        if ((obj->f04 == 6) && (Fade_timer == 0)) {
            D_800C356C = 2;
            Stage_request_stage = 0x1E;
            Stage_request_entry = 0;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 0xFF;
            obj->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear(Player_work);
        }
        break;
    }
}

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St1b_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1b_near_actor_handlers[obj->f08])(obj);
}

/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with Table_lookup_entry_stage (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (Actor_anim_select_yaw_pose) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    } else {
        Table_lookup_entry_stage((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->scale_xy = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->scale_xy = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->scale_xy = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->scale_xy = 0x2000200;
        size_b = 0x200;
    }
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0);
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->near_range = 0x2710;
    } else {
        sub->near_range = 0x1388;
    }
    sub->pos = actor->pos;
    sub->home_heading = actor->f56;
    actor->f10 = PS1_A(St1b_near_actor_reach_box);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St1b_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row Flutter_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgMove *move;
    StgSub *sub;
    u32 *shape;

    shape = Flutter_near_actor_draw_parameters + actor->f02 * 3;
    sub = &actor->sub;
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        move = (StgMove *)actor;
        actor->prev_anim_id = ((u8 *)actor)[0xAC]; /* PS1-layout */
        *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
        move->fix2 = move->fix;
        *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St1b_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = Record_height_probe((u8 *)actor);
            actor->f20 = (u32)actor->pos.y << 16;
        }
        if (actor->prev_anim_id != ((u8 *)actor)[0xAC]) { /* PS1-layout */
            Actor_anim_select_yaw_pose((u8 *)actor, ((u8 *)actor)[0xAC] /* PS1-layout */, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            Hit_queue_test((u8 *)actor, 1, -1, 0);
        } else {
            Hit_queue_test((u8 *)actor, 3, -1, 0);
        }
    }
}

/* State 2 of the near-actor record (the table of Stg_near_actor_run): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_near_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St1b_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_idle_state_handlers[obj->state])(obj);
}

/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Takes row f0E & 3 of the table St1b_idle_wait_delays, sets fAC = Stg_near_stand_anim(f02), f350 = a random entry
 * of that row (rand() & 0xF) and adds 1 to state. */
void Stg_idle_wait_start(StgRec *obj) {
    u8 *row = St1b_idle_wait_delays[obj->f0E & 3];

    obj->anim_id = Stg_near_stand_anim(obj->f02);
    obj->f350 = row[rand() & 0xF];
    obj->state++;
}

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Counts f350 down; at 0 reloads it (0x78 when f02 is 0x49, else 1), sets fAC = Stg_near_action_anim(f02)
 * and adds 1 to state. */
void Stg_idle_wait(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        if (obj->f02 == 0x49) {
            obj->f350 = 0x78;
        } else {
            obj->f350 = 1;
        }
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * Skips when f350 is nonzero and the decrement of f350 does not reach 0 (f350 is not decremented
 * when it is already 0). Otherwise, when (s8)fA7 is negative: f02 == 0x49 sets fAC = 9 and adds 1
 * to state, any other f02 sets state to 0. */
void Stg_idle_action_end(StgRec *obj) {
    if (obj->f350 == 0 || --obj->f350 == 0) {
        if (obj->fA7 < 0) {
            if (obj->f02 == 0x49) {
                obj->anim_id = 9;
                obj->state++;
            } else {
                obj->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * When (s8)fA7 is negative, sets state to 0. */
void Stg_idle_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 0;
    }
}

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St1b_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_near_mode1_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E = f366 = f0E * 8, f44 = Stg_near_move_speed(record, 1), f46 = f48 = 0 and adds 1
 * to state. */
void Stg_near_mode1_begin(StgRec *obj) {
    obj->f35C = 0;
    obj->f35E = obj->f366 = obj->f0E * 8;
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->state++;
}

/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s = Flutter_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)]. 0: fAC = Stg_near_walk_anim(f02), f44 =
 * Stg_near_move_speed(record, 1), delay row Flutter_near_mode1_delays[0]. 1: fAC = Stg_near_stand_anim(f02), delay row
 * Flutter_near_mode1_delays[1]. Other values: when the tail halfword at +0x16 equals (s16) the one at +0x1E, s
 * becomes 0xFF and nothing else is set; otherwise fAC = Stg_near_walk_anim(f02), f64 = the tail value
 * at +0xA (plus 0x800, masked with 0xFFF, when the tail halfword at +0x14 is 0) and delay row
 * Flutter_near_mode1_turn_delays. Always sets the tail halfword at +0x8 (f350) from a random entry of the delay row;
 * unless s is 0xFF, then sets state = state + 1 + s. */
void Stg_near_mode1_pick(StgRec *obj) {
    StgSubTail *t;
    u8 *row = Flutter_near_mode1_delays[0];
    u8 *idx = Flutter_near_mode1_action_choices + ((u8)obj->f0D & 0x30);
    /* NEEDED (formlint plain variants): local s: u8 -> u32: 14 differing lines, size 356 -> 352 B.
     * local s: u8 -> s32: 14 differing lines, size 356 -> 352 B.
     */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    switch (s) {
    case 0:
        obj->anim_id = Stg_near_walk_anim(obj->f02);
        obj->vel_x = Stg_near_move_speed(obj, 1);
        break;
    case 1:
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        row = Flutter_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        obj->anim_id = Stg_near_walk_anim(obj->f02);
        /* NEEDED (formlint plain variants): reread t->fA x2 cached in a new local of the field's
         * own type: 19 differing lines, size 356 -> 340 B.
         */
        obj->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = Flutter_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = obj->state + 1;

        obj->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(record, f44, 0, 0), then counts f35E down. At 0: f64 = (f0F & 0xF when f35C
 * is nonzero, else f0F >> 4) << 8 and state = 5. Otherwise counts f350 down; at 0 sets state = 1;
 * else when Stg_player_in_front_box(record, 0x40, 0x64) is nonzero sets fAC = Stg_near_stand_anim(f02), f350 =
 * 0x3C and state = 9. */
void Stg_near_mode1_walk(StgRec *obj) {
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    if (--obj->f35E == 0) {
        /* NEEDED (formlint plain variants): reread obj->f0F x2 cached in a new local of the field's
         * own type: 12 differing lines, size 228 -> 216 B.
         */
        obj->f64 = ((obj->f35C != 0) ? ((u8)obj->f0F & 0xF) : ((u8)obj->f0F >> 4)) << 8;
        obj->state = 5;
    } else if (--obj->f350 == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64) != 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->f350 = 0x3C;
        obj->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: state = 1, f35C = 1 - f35C, f35E = f366
 * - f35E. In every case then f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *obj) {
    s16 delta;

    delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = 1;
        obj->f35C = 1 - obj->f35C;
        obj->f35E = obj->f366 - obj->f35E;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: f350 = 0x14, fAC = Stg_near_stand_anim(f02)
 * and 1 is added to state. In every case then f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *obj) {
    s16 delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);

    if (delta == 0) {
        obj->f350 = 0x14;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->state++;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Counts f350 down; at 0 sets fAC = Stg_near_action_anim(f02), f350 = 0x46 and adds 1 to state. */
void Stg_near_mode1_action_start(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->f350 = 0x46;
        obj->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When (s8)fA7 is negative and f02 is not 0x49, sets fAC = Stg_near_stand_anim(f02). Then counts the
 * tail halfword at +0x8 down; at 0: f02 == 0x49 sets fAC = 9 and state = 10, any other f02 sets
 * fAC = Stg_near_walk_anim(f02) and adds 1 to state; then f64 = the tail value at +0xA (plus 0x800,
 * masked with 0xFFF, when the tail halfword at +0x14 is 0) and the tail halfword at +0x16 = the
 * one at +0x1E. */
void Stg_near_mode1_action_wait(StgRec *obj) {
    StgSubTail *t = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */

    if (obj->fA7 < 0 && obj->f02 != 0x49) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
    if (--t->countdown == 0) {
        if (obj->f02 == 0x49) {
            obj->anim_id = 9;
            obj->state = 10;
        } else {
            obj->anim_id = Stg_near_walk_anim(obj->f02);
            obj->state++;
        }
        /* NEEDED (formlint plain variants): reread t->fA x2 cached in a new local of the field's
         * own type: 12 differing lines, size 232 -> 216 B.
         */
        obj->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); f56 = (f56 + delta) & 0xFFF. When delta is 0: state = 1;
 * when f35C is nonzero, copies the position at +0x354 into pos, sets the three words at +0x1C,
 * +0x20 and +0x24 to pos x, y and z shifted left by 16 and f56 = f352; then f35C = 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    /* NEEDED (formlint plain variants): local delta: s16 -> s32: 1 differing lines, size 188 -> 184
     * B.
     */
    s16 delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);

    obj->f56 = (obj->f56 + delta) & 0xFFF;
    if (delta == 0) {
        obj->state = 1;
        if (obj->f35C != 0) {
            obj->pos = obj->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            obj->f56 = obj->f352;
        }
        obj->f35C = 1 - obj->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * Counts f350 down; at 0: when Stg_player_in_front_box(record, 0x40, 0x64) is nonzero, either f350 = 0x3C
 * (when f35E >= f366 - 5) or fAC = Stg_near_walk_anim(f02), state = 4 and f64 = (f56 + 0x800) & 0xFFF;
 * when it is 0, state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            if (obj->f35E >= obj->f366 - 5) {
                obj->f350 = 0x3C;
            } else {
                obj->anim_id = Stg_near_walk_anim(obj->f02);
                obj->state = 4;
                obj->f64 = (obj->f56 + 0x800) & 0xFFF;
            }
        } else {
            obj->state = 1;
        }
    }
}

/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When (s8)fA7 is negative, sets state = 8 and fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 8;
        obj->anim_id = Stg_near_walk_anim(obj->f02);
    }
}

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St1b_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, f366 = f360 = f0E << 3 and adds 1 to state. */
void Stg_near_mode2_begin(StgRec *obj) {
    u32 state = obj->state;
    u32 e = obj->f0E;
    s32 v;
    obj->f35C = 0;
    obj->f35E = 0;
    obj->f362 = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    state++;
    v = e << 3;
    obj->f366 = v;
    obj->f360 = v;
    obj->state = state;
}

/* Tail fields used by the random action chooser (PS1-layout, offsets from record +0x348). */
typedef struct {
    u8 pad0[8];
    s16 countdown; /* +0x08: countdown, record +0x350 */
    u8 padA[12];
    s16 turn_phase;     /* +0x16: record +0x35E */
    u8 pad18[4];
    s16 heading;  /* +0x1C: heading, record +0x364 */
} StgChoiceTail;
PS1_LAYOUT(StgChoiceTail, 0x1E);

/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Chooses a state action from Flutter_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected Flutter_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    /* device: row address held across rand() (D7), refused */
    u8 *countdowns = Flutter_near_mode2_delays[0];
    s32 action = Flutter_near_mode2_action_choices[rand() & 0xF];

    tail = (StgChoiceTail *)((u8 *)rec + 0x348); /* PS1-layout: f16, heading and countdown are distinct fields (D7 ruling). */
    switch (action) {
    case 0:
        if (tail->turn_phase == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if (rec->f0D & 8) {
            rec->vel_x = Stg_near_move_speed(rec, 2);
            rec->anim_id = 2;
        } else {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = Stg_near_walk_anim(rec->f02);
        }
        countdowns = Flutter_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = Flutter_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = Flutter_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * When f362 is 0 and f35C is 0 and f360 equals f366: f56 = f352, pos = the position at +0x354 and
 * the words at +0x1C, +0x20 and +0x24 are set to pos x, y and z shifted left by 16. Otherwise,
 * when f362 is nonzero, the tail halfword at +0x14 is 0 and the one at +0x18 is 1: f56 = (tail
 * +0xA + 0x800) & 0xFFF and the same position copy and shift is done from the tail position at
 * +0xC. Then calls Actor_move_by_heading(record, f44, 0, 0) and counts the tail halfword at +0x18 down. At
 * zero there, f64 = (f56 + 0x800) & 0xFFF, tail halfword at +0x16 = 1 - itself, state = 1.
 * Otherwise counts the tail halfword at +0x8 down; at 0 sets state = 1, else when
 * Stg_player_in_front_box(record, 0x40, 0x64) is nonzero sets fAC = Stg_near_stand_anim(f02), that countdown =
 * 0x3C and state = 6. */
void Stg_near_mode2_walk(StgRec *obj) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0) {
        if ((obj->f35C == 0) && (obj->f360 == obj->f366)) {
            obj->f56 = obj->f352;
            obj->pos = obj->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as obj->f362, so this is always true here); obj->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            obj->f56 = (tail->home_heading + 0x800) & 0xFFF;
            obj->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
            obj->f20 = (u32)(s32)obj->pos.y << 16; /* the position's y, between x and z */
            obj->f24 = (u32)(s32)obj->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        obj->f64 = (obj->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            obj->state = 1;
        } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            obj->anim_id = Stg_near_stand_anim(obj->f02);
            tail->countdown = 0x3C;
            obj->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * Bearing_step_toward_angle returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and Actor_move_by_heading is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = Bearing_step_toward_angle(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->countdown == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        tail->countdown = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
}

/* State 4 of near-actor mode 2 (the table of Stg_near_mode2_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode2_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When delta is 0: f35C = 1 - f35C when f35E is nonzero,
 * state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. In every case then f56 = (f56 + delta) &
 * 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *obj) {
    s32 delta = Bearing_step_toward_angle(obj->f364, obj->f56, obj->f350);

    if ((s16)delta == 0) {
        if (obj->f35E != 0) {
            obj->f35C = 1 - obj->f35C;
        }
        obj->state = 1;
        obj->f362 = 1 - obj->f362;
        obj->f360 = obj->f366 - obj->f360 + 1;
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * Counts f350 down; at 0: when Stg_player_in_front_box(record, 0x40, 0x64) is nonzero, sets fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; when it is 0, sets
 * state = 1. */
void Stg_near_mode2_blocked_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            obj->anim_id = Stg_near_walk_anim(obj->f02);
            obj->f350 = 0x64;
            obj->state = 5;
            obj->f364 = (obj->f56 + 0x800) & 0xFFF;
        } else {
            obj->state = 1;
        }
    }
}

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St1b_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(record, 1), f46 = f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and
 * adds 1 to state. */
void Stg_wander_init(StgRec *obj) {
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f35C = obj->f0E * 0x10;
    obj->f35E = obj->f0F * 0x10;
    obj->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 countdown;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 box_extent_x;        /* 0x14 (StgRec f35C) */
    u16 box_extent_z;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 state_after_turn;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *obj) {
    StgSubBox *t = (StgSubBox *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (obj->f02 == 0x2A) {
        row = Flutter_wander_kind_2A_action_choices;
        away = Flutter_wander_kind_2A_fast_walk_choices;
        wait = Flutter_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = Flutter_wander_action_choices;
        away = Flutter_wander_fast_walk_choices;
        wait = Flutter_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((obj->f0D & 8) || away[rand() & 0xF] != 0) {
            obj->anim_id = 2;
            obj->vel_x = Stg_near_move_speed(obj, 2);
        } else {
            obj->anim_id = Stg_near_walk_anim(obj->f02);
            obj->vel_x = Stg_near_move_speed(obj, 1);
        }
        break;
    case 1:
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = obj->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = obj->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            obj->vel_x = Stg_near_move_speed(obj, 1);
            obj->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        obj->f64 = rand() & 0xFFF;
        obj->anim_id = Stg_near_walk_anim(obj->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = obj->state + 1;

        obj->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(record, 0x40, 0x64) returns nonzero in its low byte, returns after one of two
 * cases. With f02 == 0x2A, f360 = the old state, f362 = (u8)fAC and state = 6. For any other f02,
 * state = 1. Otherwise calls Actor_move_by_heading(record, f44, 0, 0), then clamps pos.x to f354.x +/-
 * f35C and pos.z to the halfword at +0x358 +/- f35E. A clamp sets state = 5, adds 0xA to f350 and
 * sets a heading target in f64 (0x1000 - f56 for x, (0x800 - f56) & 0xFFF for z) and f366 = 2.
 * Then stores pos x, y and z shifted left by 16 in the words at +0x1C, +0x20 and +0x24 and counts
 * f350 down; at 0 sets state = 1. */
void Stg_wander_walk(StgRec *obj) {
    StgSubTail *t = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint plain variants): local lo2: s16 -> s32: 18 differing lines, size 416 -> 412
     * B.
     */
    s16 lo2;
    /* NEEDED (formlint plain variants): local half2: s16 -> s32: 17 differing lines, size 416 ->
     * 412 B.
     */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        if (obj->f02 == 0x2A) {
            u32 old = obj->state;

            obj->state = 6;
            obj->f360 = old;
            /* NEEDED (formlint plain variants): cast (u8) removed: 10 differing lines, size 416 ->
             * 424 B.
             */
            obj->f362 = (u8)obj->anim_id;
            return;
        }
        obj->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    lo = obj->f354.x;
    half = obj->f35C;
    cur = obj->pos.x;
    if ((lo + half) < cur) {
        obj->pos.x = lo + half;
        obj->state = 5;
        obj->f366 = 2;
        /* NEEDED (formlint plain variants): reread obj->f56 x4 cached in a new local of the field's
         * own type: 11 differing lines, size 416 -> 412 B.
         */
        obj->f64 = 0x1000 - obj->f56;
        obj->f350 = obj->f350 + 0xA;
    } else if (cur < (lo - half)) {
        obj->pos.x = lo - half;
        obj->state = 5;
        obj->f366 = 2;
        obj->f64 = 0x1000 - obj->f56;
        obj->f350 = obj->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = obj->pos.z;
    if ((lo2 + half2) < cur2) {
        obj->pos.z = lo2 + half2;
        obj->state = 5;
        obj->f64 = (0x800 - obj->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        obj->pos.z = lo2 - half2;
        obj->state = 5;
        obj->f64 = (0x800 - obj->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f24 = (u32)(s32)obj->pos.z << 16;
    if (--t->countdown == 0) {
        obj->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(record, 0x40, 0x64) is nonzero: f360 = state, f362 = (u8)fAC, state = 6 and
 * fAC = Stg_near_stand_anim(f02). Otherwise counts f350 down (at 0 sets state = 1), then calls
 * Actor_move_by_heading(record, f44, 0, 0) and adds 0x80 to f56 modulo 0x1000; those last two run whether
 * or not the countdown reached 0. */
void Stg_wander_circle(StgRec *obj) {
    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->f360 = obj->state;
        /* NEEDED (formlint plain variants): cast (u8) removed: 9 differing lines, size 168 -> 176
         * B.
         */
        obj->f362 = (u8)obj->anim_id;
        obj->state = 6;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    } else {
        if (--obj->f350 == 0) {
            obj->state = 1;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        obj->f56 = (obj->f56 + 0x80) & 0xFFF;
    }
}

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0, state = f366. In every case then f56 =
 * (f56 + delta) & 0xFFF. */
void Stg_wander_turn(StgRec *obj) {
    s16 delta;

    delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = obj->f366;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state = 5. */
void Stg_wander_turn_away(StgRec *obj) {
    obj->f64 = (obj->f56 + 0x800) & 0xFFF;
    obj->anim_id = Stg_near_walk_anim(obj->f02);
    obj->f366 = 1;
    obj->state = 5;
}

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St1b_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 4 (the table of Stg_near_mode4_run): saves heading and animation, starts the turn to face the player.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode4_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 4 (also state 1 of mode 6): faces the player until the window flag, then the animation wait.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 4 copy, also state 1 of mode 6; the mode 5 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode4_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * f56 = (f56 + (s16)Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. Then when (s8)fA7 is
 * negative, fAC = Stg_near_stand_anim(f02) and sub.cnt is decremented. Independently, when D_800987B0[0]
 * is 0, sub.cnt = 3, clears mask 0x0004 of sub.flags and fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        obj->sub.cnt = 3;
        obj->sub.flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Switch on sub.f2. For 1, returns 1 when state is 4, 5 or 8 and 0 otherwise. For 3, returns 1
 * when state is 4 or 5 and 0 otherwise. For any other value returns 0. */
u8 Stg_near_face_skip_turn_back(StgRec *obj) {
    s32 s;

    switch (obj->sub.f2) {
    case 1:
        /* NEEDED (formlint plain variants): reread obj->state x2 cached in a new local of the
         * field's own type: 8 differing lines, size 132 -> 124 B.
         */
        s = obj->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = obj->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

/*
 * State 3 of near-actor mode 4 (also of mode 6): turns back to the saved heading and hands the actor back to its mode f0D & 7.
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (the mode 4 copy, also state 3 of mode 6; the mode 5 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode4_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St1b_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_near_mode5_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 5 (the table of Stg_near_mode5_run): the same code as Stg_near_mode4_face_begin.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode5_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 5: the same code as Stg_near_mode4_face_track; here sub.cnt + 1 is the turn back.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode5_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/*
 * State 2 of near-actor mode 5: the same code as Stg_near_mode4_face_end.
 * Last sub-state (sub.cnt 2 in mode 5) of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode5_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1b_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Saves f56 in sub.f4 and fAC in sub.f2, then r = Stg_player_in_front_box(record, 0xFA, 0xC8). When r is
 * nonzero, fAC = Stg_near_stand_anim(f02), sub.f6 = the absolute value of Bearing_step_yaw(pos, player pos,
 * f56, 0x800) >> 3, sub.cnt is incremented and k = (u8)f0C. When r is 0: sub.f6 = 1 when
 * Bearing_step_yaw(pos, player pos, f56, 0x20) is positive as an s16 and 0 otherwise, fAC = 3 when
 * that is 1 and 4 otherwise, sub.cnt = 4 and k = (u8)f0C + 1. Either way ends with
 * Player_post_request(pos, 0, 0, (u8)k). */
void Stg_near_mode6_begin(StgRec *obj) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 k;

    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    r = Stg_player_in_front_box(obj, 0xFA, 0xC8);
    sub = &obj->sub;
    if (r) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        /* NEEDED (formlint plain variants): cast (s16) removed: 6 differing lines, size 340 -> 336
         * B. cast (s16) removed: 7 differing lines, size 340 -> 332 B.
         */
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3)
                                                                      /* NEEDED (formlint plain variants): cast (s16) removed: 9
                                                                       * differing lines, size 340 -> 332 B.
                                                                       */
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3);
        sub->cnt++;
        /* NEEDED (formlint plain variants): cast (u8) removed: 1 differing lines.
         */
        k = (u8)obj->f0C;
    } else {
        /* NEEDED (formlint plain variants): cast (s16) removed: 5 differing lines, size 340 -> 336
         * B.
         */
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20) > 0;

        sub->f6 = g;
        obj->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)obj->f0C + 1;
    }
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)k);
}

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] is 0: clears mask 0x0004 of sub.flags, sets fAC = 5 when sub.f6 is nonzero
 * and 6 otherwise, and increments sub.cnt. */
void Stg_near_mode6_behind_wait(StgRec *obj) {
    StgSub *s = &obj->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            obj->anim_id = 5;
        } else {
            obj->anim_id = 6;
        }
        s->cnt++;
    }
}

/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When (s8)fA7 is negative: calls Stg_near_stand_anim(f02) into fAC but then overwrites fAC with sub.f2,
 * sets mask 0x0002 of sub.flags and f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
}

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1b_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Saves f56 in sub.f4 and fAC in sub.f2, sets D_800B51B9 = 0x10 and D_800B51BA = 0 and clears mask
 * 0x02 of the player byte pl->f00. Calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(copy
 * of pos, player pos), D_800A396C + 0x6C) with v = (pos.x, pos.y - 0x30, pos.z). Then fAC =
 * Stg_near_stand_anim(f02), sub.f6 = the absolute value of Bearing_step_yaw(pos, player pos, f56, 0x800) >>
 * 3 and sub.cnt is incremented. */
void Stg_near_mode7_camera_begin(StgRec *obj) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&obj->pos;
    v[0] = obj->pos.x;
    v[1] = obj->pos.y - 0x30;
    v[2] = obj->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0: calls Player_post_request(pos, 0xD, 0, (u8)f0C) and increments sub.cnt. In
 * every case then f56 = (f56 + (s16)Bearing_step_yaw(pos, player pos, f56, sub.f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&obj->pos), 0xD, 0, (u8)obj->f0C);
        obj->sub.cnt++;
    }
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->sub.f6)) & 0xFFF;
}

/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. Then when D_800987B0[0] is 0:
 * clears mask 0x0004 of sub.flags, adds 2 to sub.cnt, sets fAC = Stg_near_stand_anim(f02) and calls
 * Camera_move_end_scene_restore(). Otherwise, when Game_work is 6, increments sub.cnt. */
void Stg_near_mode7_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt += 2;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        obj->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work is 3: calls Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and decrements sub.cnt. */
void Stg_near_mode7_play_wait(StgRec *obj) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        obj->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta is 0 or mask 0x80 of f0D is set, and
 * Camera_is_blending() is 0: sets D_800B51B9 and D_800B51BA to 0, sets mask 0x02 of the player byte
 * pl->f00, fAC = sub.f2, sets mask 0x0002 of sub.flags and f09 = f0D & 7. In every case then f56 =
 * (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)obj->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            obj->anim_id = sub->f2;
            sub->flags |= 2;
            obj->f09 = (u8)obj->f0D & 7;
        }
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1b_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St1b_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves fAC in sub.f2, then sets fAC = 8, increments sub.cnt, saves f56 in sub.f4 and sets sub.f6
 * = the absolute value of Bearing_step_yaw(pos, Player_work_pos, f56, 0x800) >> 3. Ends with
 * Player_post_request(pos, 0, 0, (u8)f0C). */
void Stg_near_mode8_face_begin(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint plain variants): local old: u8 -> u32: 1 differing lines. local old: u8 ->
     * s32: 1 differing lines.
     */
    u8 old = obj->anim_id;

    obj->anim_id = 8;
    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = old;
    sub = &obj->sub;
    /* NEEDED (formlint plain variants): cast (s16) removed: 7 differing lines, size 232 -> 224 B.
     * cast (s16) removed: 3 differing lines, size 232 -> 224 B.
     */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              /* NEEDED (formlint plain variants): cast (s16) removed: 5
                                                               * differing lines, size 232 -> 224 B.
                                                               */
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. Then when D_800987B0[0] is 0:
 * fAC = 9, clears mask 0x0004 of sub.flags and increments sub.cnt. */
void Stg_near_mode8_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->anim_id = 9;
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s8)fA7 is negative and (s16)delta is 0: calls
 * Stg_near_stand_anim(f02) into fAC but then overwrites fAC with sub.f2, sets mask 0x0002 of sub.flags
 * and f09 = f0D & 7. In every case then f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *obj) {
    s32 delta = Bearing_step_toward_angle(obj->sub.f4, obj->f56, obj->sub.f6);

    if (obj->fA7 < 0 && (s16)delta == 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * Only when the address held in D_800B5334 is this record: f09 = 6 when f02 is 0x34, 7 when 0x11,
 * 8 when 0x49, else 4; then sub.cnt = 0 and sub.flags has mask 0x0004 set and mask 0x0002 cleared. */
void Stg_near_selected_mode_set(StgRec *record) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &record->sub;
    if (obj == record) {
        _fl1 = obj->f02; if (_fl1 == 0x34) {
            obj->f09 = 6;
        } else if (_fl1 == 0x11) {
            obj->f09 = 7;
        } else if (_fl1 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* The action animation of a near actor of kind f02, which the idle and other mode handlers play after a wait (stored in fAC).
 * Returns a value picked by the low byte of the argument: 0 for 0, 0x39 and 0x50; 1 for 0x11; 9
 * for 0x2A; 8 or 9 for 0x53 (8 | (rand() & 1)); 8 for anything else. */
s32 Stg_near_action_anim(s32 value) {
    switch (value & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Selects the standing animation stored in fAC.
 * Kind 0x11 in the low byte selects animation 1, all other kinds select 0. */
s32 Stg_near_stand_anim(s32 value) {
    return (value & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 when the byte argument is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 value) {
    switch (value) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)mode is 1, returns the byte St1b_near_walk_speeds[f02]. Otherwise returns 0x40 when f02 is 0x2A,
 * 0x140 when f02 is 5 and 0x180 for any other f02. */
s16 Stg_near_move_speed(StgRec *obj, s32 mode) {
    if ((u8)mode != 1) {
        /* NEEDED (formlint plain variants): reread obj->f02 x3 cached in a new local of the field's
         * own type: 5 differing lines.
         */
        if (obj->f02 == 0x2A) {
            return 0x40;
        }
        if (obj->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St1b_near_walk_speeds[obj->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (Player_work_pos, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness).
 * The same function as st05's Stg_player_in_front_box (identical asm: tools/families.py). */
u8 Stg_player_in_front_box(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - Player_work_pos[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

/* Snapshots the actor's motion before stepping its group handler.
 * Starts a new clip if the handler changes it, otherwise advances
 * the current clip, then submits the actor for drawing. */
void Flutter_step_group_actor_animation(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    PS1_FN(St1bGroupFn, Flutter_group_actor_handlers[actor->f08])(actor, &actor->f328);
    if (*(u8 *)&actor->anim_id != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, *(u8 *)&actor->anim_id, 0);
    } else {
        Actor_anim_tick_b(actor);
    }
    Hit_queue_test((u8 *)actor, 1, -1, 0);
}

/* Initializes the bobbing actor from its stage-bank entry and saves the
 * starting Y for the next step. */
void Flutter_init_bobbing_actor(StgRec *actor, u16 *base_y) {
    actor->f00 |= 0x42;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f78 = 0;
    actor->anim_id = 0;
    actor->prev_anim_id = 0xFF;
    actor->f0C = 0;
    actor->vel_z = 0;
    actor->vel_y = 0;
    actor->vel_x = 0;
    *base_y = actor->pos.y;
    actor->f09 = 0;
    actor->f08++;
}

/* Advances the sine phase and applies its offset to the saved height.
 * Converts the fixed-point position back to actor coordinates. */
void Flutter_step_bobbing_actor(StgRec *actor, u16 *base_y) {
    u8 phase; /* NEEDED: s32 or u32 changes one listing line. */

    phase = actor->f0C + 1;
    actor->f0C = phase;
    actor->f20 = (s32) ((u32)(rsin((s32)((u32)phase << 0x18) >> 0x12) * 0x140) + ((u32)(s16)*base_y << 0x10));
    Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values); /* PS1-layout: three words from 0x1C */
}

/* Calls Pool_defer_class20_free(record). */
void St1b_defer_record_3C0_free_50E8(StgRec *obj, u16 *unused_group) {
    Pool_defer_class20_free((u8 *)obj);
}

/* State-0 init, run by the object-loop handler Stg_init_and_run_object while f08 is 0: f00 |= 2, the model set-up
 * Table_lookup_entry_stage(rec, 0), scale 0x200 and colour 0x4210, animation 0 (Actor_anim_select_yaw_pose), then f08++. Same family as
 * Flutter_init_actor_model_anim_0_b (npcs_and_scene_anims.c) (relocation-masked match); Flutter_init_actor_model_a/_b are this init without the animation. */
void Flutter_init_actor_model_anim_0_a(StgRec *obj) {
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f08 = obj->f08 + 1;
}

/* When state is 0: f0C = 0, state = 1 and returns. Otherwise increments f0C (a byte) and sets f20
 * = rsin((s8)f0C << 6) * 0x140 + 0xFC180000. */
void Stg_step_sine_height(StgRec *obj) {
    u8 phase;

    if (obj->state == 0) {
        obj->f0C = 0;
        obj->state = obj->state + 1;
        return;
    }
    phase = obj->f0C + 1;
    obj->f0C = phase;
    obj->f20 = (u32)((u32)(rsin((s32)((u32)phase << 0x18) >> 0x12) * 0x140) + 0xFC180000);
}

/* Keeps the actor at its start height, moves it up by one unit
 * per tick in phase 1, then applies the kick and downward
 * acceleration in phases 2 and 3. */
void Flutter_step_group_actor_vertical_drop(StgRec *actor) {
    s16 vertical_speed;
    s32 phase;

    phase = actor->state;
    switch (phase) {
    case 0:
        actor->f20 = 0xFC180000;
        return;
    case 1:
        actor->f20 = (u32) (actor->f20 + 0xFFFF0000);
        return;
    case 2:
        actor->vel_y = -0x2000;
        actor->state = actor->state + 1;
        /* fallthrough */
    case 3:
        vertical_speed = actor->vel_y - 0x88;
        actor->vel_y = vertical_speed;
        actor->f20 = (u32) (actor->f20 + ((s32) ((u32) vertical_speed << 0x10) >> 0xC));
        return;
    }
}

/* Calls Flutter_group_actor_mode_handlers[f09](record). Then when f0D is 0: Math_round_fixed_to_s16(the three words at +0x1C, pos)
 * and Actor_anim_tick_b(record). */
void Stg_actor_run_step_and_animate_a(StgRec *obj) {
    PS1_FN(StgFn, Flutter_group_actor_mode_handlers[obj->f09])(obj);
    if (obj->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_tick_b(obj);
    }
}

/* An object-loop handler (Flutter_pool_20_handler_rows[10][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Flutter_init_actor_model_anim_0_a((StgRec *)header);
    }
    Stg_actor_run_step_and_animate_a((StgRec *)header);
}

/* Copies pos, fix and rot of the motion block to pos2, fix2 and rot2 and calls
 * St1b_npc_variant_handlers[f03](record, the fourth word of fix). Then when mask 0x02 of f00 is set, calls
 * Shadow_queue_actor(record, 0xC, 0x200, 0).
 * Entry of the kind table Flutter_pool_20_kind_10_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    u32 sub_addr;

    s32 fx;
    s32 fy;
    s32 fz;

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    fx = ((StgMove *)((StgRec *)h))->fix.x;
    fy = ((StgMove *)((StgRec *)h))->fix.y;
    fz = ((StgMove *)((StgRec *)h))->fix.z;
    sub_addr = ((StgMove *)((StgRec *)h))->fix.w;
    ((StgMove *)((StgRec *)h))->fix2.x = fx;
    ((StgMove *)((StgRec *)h))->fix2.y = fy;
    ((StgMove *)((StgRec *)h))->fix2.z = fz;
    ((StgMove *)((StgRec *)h))->fix2.w = sub_addr;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFn2, St1b_npc_variant_handlers[((StgRec *)h)->f03])(((StgRec *)h), PS1_P(s32, sub_addr));
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0xC, 0x200, 0);
    }
}

extern u8 St1b_talk_npc_collision_bounds[];
/* Init of a stage object (kind not known): mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour 0x4210, f64 = 0x40,
 * f78 = St1b_talk_npc_collision_bounds, the object put on the ground (Record_height_probe, f20 its 16.16 copy), f360 = 0xA, f44 = 0x80, f354.x = 0x80;
 * the sub-record at +0x348, f350/f352 and the work fields cleared. Same form as st0c Stg_talk_npc_setup.
 * Called by Stg_talk_npc_step (f08 0) and the overlay's other NPC states: the talking NPC's shared set-up (ground height, scale, colour, f78 row). */
void Stg_talk_npc_setup(StgRec *obj) {
    s32 height;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(St1b_talk_npc_collision_bounds);
    height = Record_height_probe((u8 *)obj);
    obj->pos.y = height;
    obj->f20 = (u32)(s32)(s16)height << 0x10;
    obj->f360 = 0xA;
    obj->vel_x = 0x80;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = 0;
    obj->f362 = 0;
    obj->f364 = 0;
    obj->f74 = 0;
    STG_SET_HALF_BYTE_BYTE(obj->sub.flags, obj->sub.f2, obj->sub.cnt, 0, 0, 0);
    STG_SET_HALF_PAIR(obj->sub.f4, obj->sub.f6, 0, 0);
    obj->vel_y = 0;
    obj->vel_z = 0;
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f354.x, obj->f354.y, 0x80, 0);
    obj->f09 = 0;
    obj->f0C = 0;
}
