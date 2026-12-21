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

void Stg_npc_pick_mode_by_distance(StgRec *obj);
void Stg_npc_turn_back_after_hits(StgRec *obj, s32 advance);

/* State handler of an actor that walks on the ground (state in f08): 0 sets the animation 1 and the two sub-animations; 1 turns by the rates at sub+0x18..0x1C, snaps
 * to the ground height (Record_height_probe) and counts f09 down, then state 2; 2 waits (f09 counts up; at 10 it draws a random delay and returns to 1);
 * 3 adds Bearing_step_yaw(player pos, own pos, f56, f64) to f56; 4 plays animation 4 once the animation word fA4 is 0 or 8 (sound 0x109, f46 = -0x100), then 5;
 * 5 plays animation 3 once fA7 is negative, then 6; 6 holds 0x258 above the ground (f46 set to rise, sink or stay) while turning by the rates; 8 turns by
 * Bearing_step_toward_angle(f66, f56, f64) and goes to 6 when that turn is 0. `probe` is what Stg_npc_move_or_free fills in and Stg_npc_set_turn_rate consumes; its meaning is
 * not read. The first word of the block at +0x348 is cleared at the end of the function, except on the early returns taken when Stg_npc_move_or_free returns nonzero. The actor is unidentified; the name says what the handler does (slot 0 of the NPC handler table, the roaming NPC). */
void Stg_roaming_npc_step(StgRec *actor, s32 *unused_sub) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u32 fa4;
    s32 pos_y;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (actor->f08) {
    case 0:
        Stg_talk_npc_setup(actor);
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        Stg_set_slot01_flags((u8 *)actor, 0U);
        Stg_set_slot2_flag((u8 *)actor, 1U);
        actor->f08 = 1;
        break;
    case 1:
        actor->rot_x = (actor->rot_x + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        actor->rot_z = (actor->rot_z + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        /* NEEDED (formlint plain variants): mask & 0xFF removed: 40 differing lines, size 1088 ->
         * 1084 B.
         */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) {
            return;
        }
        ground_y = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y;
        actor->f20 = (u32)ground_y << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        Actor_anim_tick_b(actor);
        if (actor->f09 == 0) {
            actor->f08 = 2;
        } else {
            actor->f09 = actor->f09 - 1;
        }
        break;
    case 2:
        if (actor->f09 == 0xA) {
            Stg_npc_set_turn_rate(actor, 0);
            actor->f08 = 1;
            actor->f09 = rand() & 0x3F;
        }
        Stg_npc_pick_mode_by_distance(actor);
        actor->f09 = actor->f09 + 1;
        break;
    case 3:
        /* NEEDED (formlint plain variants): cast (s16) removed: 40 differing lines, size 1088 ->
         * 1080 B.
         */
        turn = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&actor->pos, actor->f56, actor->f64);
        probe = turn;
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        /* NEEDED (formlint plain variants): mask & 0xFF removed: 38 differing lines, size 1088 ->
         * 1084 B.
         */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) {
            return;
        }
        ground_y2 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y2;
        actor->f20 = (u32)ground_y2 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        goto animate;
    case 4:
        fa4 = actor->fA4;
        if (fa4 == 0 || fa4 == 8) {
            Sound_queue_command_at(0x109, &actor->pos);
            Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 1U);
            actor->vel_y = -0x100;
            actor->f74 = 1;
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        /* NEEDED (formlint plain variants): mask & 0xFF removed: 36 differing lines, size 1088 ->
         * 1084 B.
         */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) {
            return;
        }
        ground_y3 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y3;
        actor->f20 = (u32)ground_y3 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 5:
        if (actor->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 0U);
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        /* NEEDED (formlint plain variants): mask & 0xFF removed: 34 differing lines, size 1088 ->
         * 1084 B.
         */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) {
            return;
        }
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 6:
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        /* NEEDED (formlint plain variants): cast (s16) removed: 33 differing lines, size 1088 ->
         * 1080 B.
         */
        probe = (s16)Record_height_probe((u8 *)actor) - 0x258;
        pos_y = actor->pos.y;
        if (probe < (u32)pos_y) {
            actor->vel_y = -0x100;
        } else if ((u32)pos_y < probe) {
            actor->vel_y = 0x40;
        } else {
            actor->vel_y = 0;
        }
        /* NEEDED (formlint plain variants): mask & 0xFF removed: 30 differing lines, size 1088 ->
         * 1084 B.
         */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) {
            return;
        }
        if (probe != 0 || (actor->f09 & 0x3F) == 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_turn_back_after_hits(actor, probe);
        actor->f09 = actor->f09 + 1;
        goto animate;
    case 8:
        turn_8 = Bearing_step_toward_angle(actor->f66, actor->f56, actor->f64);
        probe = turn_8;
        actor->f56 = (actor->f56 + turn_8) & 0xFFF;
        if (turn_8 == 0) {
            actor->f08 = 6;
        }
    animate:
        Actor_anim_tick_b(actor);
        break;
    }
    *(u32 *)sub = 0;
}

s32 Stg_talk_npc_wait_select(StgRec *);

/* Switch on f08. 0: Stg_talk_npc_setup(rec), f08++. 1: if Stg_talk_npc_wait_select(rec) != 0: f08++.
 2: turn = Bearing_step_yaw(rec pos, player pos, f56, f64); f56 = (f56 + turn) & 0xFFF; if turn == 0 (as an s16) and Camera_is_blending() == 0: Moji_start_stage_message(0, 0x2A), Actor_anim_select_yaw_pose(rec, 8, 0), f09 = 0, f08++.
 3: if D_80098A58 mask 0x08000000 is clear: Camera_move_end_scene_restore(), f08++.
 4: if Camera_is_blending() == 0: player fBD &= 0xBF, player f00 |= 2, f08 = 1.
 After the switch: Hit_queue_test(rec, 1, -1, 0). unused_sub is not used.
 * Slot 1 of the two-entry actor handler table St1b_npc_variant_handlers. */
void Stg_talk_npc_step(StgRec *obj, s32 *unused_sub) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (obj->f08) {
    case 0:
        Stg_talk_npc_setup(obj);
        obj->f08++;
        break;
    case 1:
        if (Stg_talk_npc_wait_select(obj) != 0) {
            obj->f08++;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + turn) & 0xFFF;
        if (((u32)turn << 16) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08++;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            obj->f08++;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0);
}

/* v = f362. If hit_flags == 0: v = (((rand() * the scratchpad halfword at +0x2) & 0xF) - 8) * 4. Otherwise t = hit_flags >> 12: if t mask 0x1 is set, v = 0x10; if t mask 0x2 is set, v = -v. Stores the halfwords at +0x360 = 0, +0x362 = v, +0x364 = 0.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear); the rate goes to the sub-record's +0x1A, which mode 1 adds to f56 each frame. */
void Stg_npc_set_turn_rate(StgRec *obj, s32 hit_flags) {
    s32 direction_flags;
    s32 signed_velocity;
    u16 velocity;
    u8 *sub_bytes;

    velocity = (u16)obj->f362;
    sub_bytes = (u8 *)obj + 0x348; /* PS1-layout */
    if (hit_flags == 0) {
        velocity = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        direction_flags = hit_flags >> 0xC;
        if (direction_flags & 1) {
            velocity = 0x10;
        }
        if (direction_flags & 2) {
            /* NEEDED (formlint plain variants): cast (s16) removed: 3 differing lines, size 136 ->
             * 132 B.
             */
            signed_velocity = (s16)velocity;
            velocity = -signed_velocity;
        }
    }
    *(s16 *)(sub_bytes + 0x18) = 0; /* PS1-layout */
    *(s16 *)(sub_bytes + 0x1A) = velocity; /* PS1-layout */
    *(s16 *)(sub_bytes + 0x1C) = 0; /* PS1-layout */
}

/* dist = Actor_position_distance(player, rec). If dist < 0x258: if dist < 0x190, f08 = 4; else if f08 != 3: f08 = 3, Actor_anim_select_yaw_pose(rec, 2, 0), Stg_set_slot01_flags(rec, 0), Stg_set_slot2_flag(rec, 1). Otherwise, if f08 is not 1 or 2: f08 = 1, Actor_anim_select_yaw_pose(rec, 1, 0), Stg_set_slot01_flags(rec, 0), Stg_set_slot2_flag(rec, 1).
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *obj) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)obj);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (obj->f08 != 4) {
                obj->f08 = 4;
            }
        } else if (obj->f08 != 3) {
            obj->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            Stg_set_slot01_flags((u8 *)obj, 0);
            Stg_set_slot2_flag((u8 *)obj, 1);
        }
    } else if ((u32)(obj->f08 - 1) >= 2) {
        obj->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        Stg_set_slot01_flags((u8 *)obj, 0);
        Stg_set_slot2_flag((u8 *)obj, 1);
    }
}

/* The byte at +0x107 = 0 if enabled is nonzero, else -1. */
void Stg_set_slot2_flag(u8 *obj_bytes, u8 enabled) {
    if (enabled) {
        ((StgRec *)obj_bytes)->f107 = 0;
    } else {
        ((StgRec *)obj_bytes)->f107 = -1;
    }
}

/* The bytes at +0xFF and +0x103 = 0 if enabled is nonzero, else -1. */
void Stg_set_slot01_flags(u8 *obj_bytes, u8 enabled) {
    if (enabled) {
        ((StgRec *)obj_bytes)->fFF = 0;
        ((StgRec *)obj_bytes)->f103 = 0;
    } else {
        ((StgRec *)obj_bytes)->fFF = -1;
        ((StgRec *)obj_bytes)->f103 = -1;
    }
}

/* The same function as st04's func_8010528C (identical asm: tools/families.py).
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(obj)) {
        pos = (SVECTOR *)&obj->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        obj->f64 = ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St1b_talk_camera_target[0] = obj->f180[0].vx;
        St1b_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St1b_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St1b_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* If advance != 0: f0C++; if (s8)f0C >= 0x3D: f0C = 0, f08 = 8, f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit it sends the NPC to mode 8, which turns it to the new heading f66 (about half a turn away) and returns to mode 6. */
void Stg_npc_turn_back_after_hits(StgRec *obj, s32 advance) {
    s32 r;

    if (advance != 0) {
        obj->f0C++;
        if ((s8)obj->f0C >= 0x3D) {
            obj->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            obj->f08 = 8;
            obj->f66 = (obj->f56 + r) & 0xFFF;
        }
    }
}

/* Actor_move_by_heading(rec, f44, f46, 0). If Map_test_point_outside(rec pos) != 0: Pool_defer_class20_free(rec), returns 1. Otherwise *result = Contact_move_actor(rec), returns 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *obj, u32 *result) {
    Actor_move_by_heading((u8 *)obj, (s32) obj->vel_x, (s32) obj->vel_y, 0);
    if (Map_test_point_outside(&obj->pos) != 0) {
        Pool_defer_class20_free((u8 *)obj);
        return 1;
    }
    *result = Contact_move_actor((u8 *) obj);
    return 0;
}

void Actor_pose_build_yxz(u8 *);
/* f46 += 4; f54 += 0x20, capped at 0x400. Then Actor_anim_step_pose(rec), Actor_pose_build_yxz(rec). */
void Stg_step_tilt_and_vertical_speed(StgRec *obj) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = obj->vel_y + 4;
    s16 ang = obj->rot_x + 0x20;

    obj->rot_x = ang;
    obj->vel_y = step;
    if (ang > 0x400) {
        obj->rot_x = 0x400;
    }
    Actor_anim_step_pose(obj);
    Actor_pose_build_yxz((u8 *)obj);
}

/* Copies pos, fix and rot to pos2, fix2 and rot2; calls St1b_npc_rise_away_handlers[f08](rec). */
void Stg_npc_rise_away_run(StgRec *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St1b_npc_rise_away_handlers[obj->f08])(obj);
}

/* Stg_talk_npc_setup(rec), Actor_anim_select_yaw_pose(rec, 3, rand() & 3), Stg_set_slot01_flags(rec, 1), Stg_set_slot2_flag(rec, 0). f46 = -0x10, f74 = 1, pos.y -= 0x50, f20 = pos.y << 16, f08++. Then Sound_queue_command_at(0x109, rec pos).
 * Slot 0 of the rise-away actor's two-entry state table St1b_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109 of the roaming NPC's mode 4. */
void Stg_npc_rise_away_init(StgRec *obj) {
    u16 pos_y;
    /* NEEDED (formlint plain variants): local next_step: u8 -> u32: 8 differing lines. local
     * next_step: u8 -> s32: 8 differing lines.
     */
    u8 next_step;

    Stg_talk_npc_setup(obj);
    Actor_anim_select_yaw_pose((u8 *)obj, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *)obj, 1U);
    Stg_set_slot2_flag((u8 *)obj, 0U);
    next_step = obj->f08 + 1;
    obj->vel_y = -0x10;
    obj->f74 = 1;
    pos_y = obj->pos.y - 0x50;
    obj->pos.y = pos_y;
    obj->f20 = (u32) pos_y << 0x10;
    obj->f08 = next_step;
    Sound_queue_command_at(0x109, &obj->pos);
}

/* limit = (s16)Record_height_probe(rec) - 0x7D0; if pos.y < limit (unsigned): Pool_defer_class20_free(rec). f46 -= 0x10. If Stg_npc_move_or_free(rec, &limit) returns 0: Actor_anim_tick_b(rec).
 * Slot 1 of the rise-away actor's two-entry state table St1b_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *r) {
    u32 result;
    u32 height_limit;

    /* NEEDED (formlint plain variants): cast (s16) removed: 2 differing lines, size 120 -> 112 B.
     */
    height_limit = (s16) Record_height_probe((u8 *)r) - 0x7D0;
    result = height_limit;
    if ((u32) r->pos.y < height_limit) {
        Pool_defer_class20_free((u8 *)r);
    }
    r->vel_y = (s16) (r->vel_y - 0x10);
    /* NEEDED (formlint plain variants): mask & 0xFF removed: 1 differing lines, size 120 -> 116 B.
     */
    if (!(Stg_npc_move_or_free(r, &result) & 0xFF)) {
        Actor_anim_tick_b(r);
    }
}

/* State-0 init, run by the object-loop handler Stg_init_and_run_object_b while f08 is 0: f00 |= 2, the model set-up
 * Table_lookup_entry_stage(rec, 0), scale 0x200 and colour 0x4210, animation 0 (Actor_anim_select_yaw_pose), then f08++. Same family as
 * Flutter_init_actor_model_anim_0_a (near_actor_modes.c) (relocation-masked match); Flutter_init_actor_model_a/_b are this init without the animation. */
void Flutter_init_actor_model_anim_0_b(StgRec *obj) {
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    obj->f08 = obj->f08 + 1;
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 1, 0), state++. */
void Stg_start_animation_1_a(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        obj->state++;
    }
}

/* Switch on state. 0: Actor_anim_select_yaw_pose(rec, 8, 0), state++. 1: if the record at the pointer f98 has f00 == 0x12: state = 0. */
void Flutter_step_linked_actor_anim_08(StgRec *obj) {
    u32 record;

    record = obj->state;
    switch (record) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
        obj->state = obj->state + 1;
        return;
    case 1:
        if (PS1_P(StgRec, obj->f98)->f00 == 0x12) {
            obj->state = 0;
        }
        return;
    }
}

/* Calls Flutter_linked_actor_animation_handlers[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec +0x1C, rec pos), Actor_anim_tick_b(rec). */
void Stg_actor_run_step_and_animate_b(StgRec *obj) {
    PS1_FN(StgFn, Flutter_linked_actor_animation_handlers[obj->f09])(obj);
    if (obj->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_tick_b(obj);
    }
}

/* An object-loop handler (Flutter_pool_20_handler_rows[17][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object_b(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Flutter_init_actor_model_anim_0_b((StgRec *)header);
    }
    Stg_actor_run_step_and_animate_b((StgRec *)header);
}

/* State-0 init, run by the object-loop handler St1b_step_scene_cue_actor while f08 is 0: f00 |= 2, the model set-up
 * Table_lookup_entry_stage(rec, 0), scale 0x200 (f158 = 0x02000200, scale z 0x200), colour 0x4210, then f08++.
 * Flutter_init_actor_model_b (facing_dialogue.c) is the same code. */
void Flutter_init_actor_model_a(StgRec *obj) {
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210);
    obj->f08 = obj->f08 + 1;
}

/* Handler Flutter_scene_actor_cue_handlers[0]: while state is 0 starts animation 0x15 (Actor_anim_select_yaw_pose(rec, 0x15, 0)) and steps state, so it
 * runs once. Same family as Stg_scene_start_animation_15_b and st02 Stg_scene_start_animation_15. */
void Stg_scene_start_animation_15_a(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x15, 0);
        obj->state++;
    }
}

/* Starts animation 0x16 once: in state 0 calls Actor_anim_select_yaw_pose(rec, 0x16, 0) and advances the state. Mode table: Flutter_scene_actor_cue_handlers slot 1. */
void Stg_scene_start_animation_16_a(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x16, 0);
        obj->state++;
    }
}

/* The Stg_start_animation_17 family (same asm, tools/families.py --extent; m7-extfam3 r1): also st02, st18. The first of the two st1b copies (the suffix rule, docs/naming.md). */
/* If state == 0: Actor_anim_select_yaw_pose(rec, 0x17, 0), state++. */
void Stg_start_animation_17(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x17, 0);
        obj->state++;
    }
}

/* The copy of st18 Stg_start_animation_18: animation 0x18 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 0x18, 0), state++. */
void Stg_start_animation_18(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x18, 0);
        obj->state++;
    }
}

/* The Stg_start_animation_19 family (same asm, tools/families.py --extent; m7-extfam3 r1): also st02, st18. The first of the two st1b copies (the suffix rule, docs/naming.md). */
/* If state == 0: Actor_anim_select_yaw_pose(rec, 0x19, 0), state++. */
void Stg_start_animation_19(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x19, 0);
        obj->state++;
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 0x1D, 0), state++. */
void Stg_start_animation_1D(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x1d, 0);
        obj->state++;
    }
}

/* Handler Flutter_scene_actor_cue_handlers[6]: while state is 0 starts animation 0x1A (Actor_anim_select_yaw_pose(rec, 0x1A, 0)) and steps state, so it
 * runs once. Same family as Stg_start_animation_1A_b and st18 Stg_start_animation_1A. */
void Stg_start_animation_1A_a(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x1a, 0);
        obj->state++;
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 0x1B, 0), state++. */
void St1b_start_animation_1B(StgRec *obj) {
    if (obj->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)obj, 0x1b, 0);
        obj->state++;
    }
}

/* Steps the scene actor's mode and chooses the next cue byte
 * from the animated or static cue table. */
void Flutter_step_scene_actor_cue(StgRec *actor) {
    PS1_FN(StgFn, Flutter_scene_actor_cue_handlers[actor->f09])(actor);
    if (actor->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values); /* PS1-layout: three words from 0x1C */
        Actor_anim_tick_b(actor);
    }
    if (actor->f0C != 0) {
        u8 *cue_table = Flutter_animated_scene_cues;

        /* Caching actor->f0F: formlint 14 differing lines, size 200 -> 204 B. */
        actor->f0F = (actor->f0F + 1) & 0x1F;
        /* Caching actor->f0E: formlint 11 differing lines, size 200 -> 196 B. */
        actor->fFC = *(cue_table + ((u32)(s32)(s8)actor->f0E << 5) + actor->f0F);
        return;
    }
    actor->fFC = Flutter_static_scene_cues[(s8)actor->f0E];
}

/* An object-loop handler (slot 0x58 of an ObjCall table): main calls it through ObjCall; the slot is viewed as a StgRec. */
void St1b_step_scene_cue_actor(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        Flutter_init_actor_model_a((StgRec *)h);
    }
    Flutter_step_scene_actor_cue((StgRec *)h);
    Shadow_queue_actor((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

/* Saves the actor's transforms, runs its current mode and
 * updates collision and animation when the mode permits. */
void Flutter_update_facing_dialogue_actor(ObjHdr *header) {
    ((StgMove *)((StgRec *)header))->pos2 = ((StgMove *)((StgRec *)header))->pos;
    ((StgMove *)((StgRec *)header))->fix2 = ((StgMove *)((StgRec *)header))->fix;
    ((StgMove *)((StgRec *)header))->rot2 = ((StgMove *)((StgRec *)header))->rot;
    PS1_FN(StgFnU8, Flutter_facing_dialogue_actor_handlers[((StgRec *)header)->f08])((u8 *)((StgRec *)header));
    if (((StgRec *)header)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)header), 0x30, 0x200, 0);
    }
    if (((StgRec *)header)->f09 != 0) {
        Actor_anim_tick_b(((StgRec *)header));
        return;
    }
    ((StgRec *)header)->f09 = ((StgRec *)header)->f09 + 1;
}

/* Sets up the actor's model and animation, snaps its height to
 * the floor and sets the turn speed from the player's bearing. */
void Flutter_init_facing_dialogue_actor(u8 *record) {
    StgRec *actor = (StgRec *)record;

    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->f00 |= 2;
    /* the call is repeated in each arm and in the condition, as the original does (a single local does not compile to this) */
    actor->f64 = ((s16)Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)Player_work_pos, actor->f56, 0x800) >> 3);
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    actor->f78 = 0;
    actor->pos.y = Record_height_probe((u8 *)actor);
    actor->f20 = (u32)actor->pos.y << 16;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->f08 = 1;
    actor->f09 = 0;
}
