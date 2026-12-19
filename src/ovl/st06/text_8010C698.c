#include "common.h"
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
#include "ovl/st06_decls.h"
void Stg_npc_pick_mode_by_distance(StgRec *arg0);
void Stg_npc_turn_back_after_hits(StgRec *arg0, s32 arg1);
void Stg_npc_set_turn_rate(StgRec *arg0, s32 arg1);

/* The same body as st1b Stg_roaming_npc_step (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 add Bearing_step_yaw(player pos, own pos, f56, f64) to f56, 4 and 5 play
 * animations 4 and 3, 6 hold 0x258 above the ground, 8 turn by Bearing_step_toward_angle). `probe` is the value the probe helper fills in and its consumer reads; its meaning
 * is not read. The actor is unidentified; the name says what the handler does (slot 0 of the NPC handler table, the roaming NPC). */
void Stg_roaming_npc_step(StgRec *actor, s32 param) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 anim_frame;
    s32 actor_y;

    switch (actor->f08) {
    case 0:
        Stg_talk_npc_setup(actor);
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        Stg_set_slot01_flags(actor, 0U);
        Stg_set_slot2_flag(actor, 1U);
        actor->f08 = 1;
        break;
    case 1:
        actor->rot_x = (actor->rot_x + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        actor->rot_z = (actor->rot_z + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        /* NEEDED: Removing the byte mask changes 40 lines (1088 -> 1084 B). */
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
        /* NEEDED: Dropping the signed halfword cast changes 40 lines (1088 -> 1080 B). */
        turn = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&actor->pos, actor->f56, actor->f64);
        probe = turn;
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        /* NEEDED: Removing the byte mask changes 38 lines (1088 -> 1084 B). */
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
        anim_frame = actor->fA4;
        if (anim_frame == 0 || anim_frame == 8) {
            Sound_queue_command_at(0x109, &actor->pos);
            Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
            Stg_set_slot01_flags(actor, 1U);
            Stg_set_slot2_flag(actor, 1U);
            actor->vel_y = -0x100;
            actor->f74 = 1;
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        /* NEEDED: Removing the byte mask changes 36 lines (1088 -> 1084 B). */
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
            Stg_set_slot01_flags(actor, 1U);
            Stg_set_slot2_flag(actor, 0U);
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        /* NEEDED: Removing the byte mask changes 34 lines (1088 -> 1084 B). */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) {
            return;
        }
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 6:
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        /* NEEDED: Dropping the signed halfword cast changes 33 lines (1088 -> 1080 B). */
        probe = (s16)Record_height_probe((u8 *)actor) - 0x258;
        actor_y = actor->pos.y;
        if (probe < (u32)actor_y) {
            actor->vel_y = -0x100;
        } else if ((u32)actor_y < probe) {
            actor->vel_y = 0x40;
        } else {
            actor->vel_y = 0;
        }
        /* NEEDED: Removing the byte mask changes 30 lines (1088 -> 1084 B). */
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

/* Switch on the mode f08 (+0x08), then Hit_queue_test(record, 1, -1, 0). 0: Stg_talk_npc_setup and next mode. 1: next mode once
 * Stg_talk_npc_wait_select is non-zero. 2: turns f56 (+0x56) towards Player_work's pos by Bearing_step_yaw(..., f56, f64) and, when
 * the turn is 0 and Camera_is_blending() is 0, plays Moji_start_stage_message(0, 0x2A), Actor_anim_select_yaw_pose(record, 8, 0), clears f09 and goes to
 * the next mode. 3: once mask 0x08000000 of D_80098A58 is clear, Camera_move_end_scene_restore() and next mode. 4: when
 * Camera_is_blending() is 0 clears mask 0x40 of the player's byte +0xBD, ORs 2 into its f00 and returns to mode 1.
 * Slot 1 of the two-entry actor handler table St06_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *r, s32 param2) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (r->f08) {
    case 0:
        Stg_talk_npc_setup(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 = r->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)r, 1, -1, 0U);
}

/* Sets the sub-record at +0x348 (StgSubTail): f18 = 0, the halfword at +0x1A = a turn value and the halfword at +0x1C = 0.
 * The turn value is ((rand() * halfword at scratchpad 0x2) & 0xF) - 8, times 4, when arg1 is 0; otherwise 0x10 if mask 0x1000 of
 * arg1 is set, and negated if mask 0x2000 is set; with neither mask it keeps the halfword at +0x362.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear); the rate goes to the sub-record's +0x1A, which mode 1 adds to f56 each frame. */
void Stg_npc_set_turn_rate(StgRec *r, s32 turn_flags) {
    s32 bits;
    s32 sv;
    u32 ang;
    StgSubTail *tail;

    /* NEEDED: Dropping the unsigned halfword cast changes 1 line (136 -> 136 B). */
    ang = (u16)r->f362;
    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the sub-record at +0x348, viewed as StgSubTail */
    if (turn_flags == 0) {
        ang = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        bits = turn_flags >> 0xC;
        if (bits & 1) {
            ang = 0x10;
        }
        if (bits & 2) {
            /* NEEDED: Dropping the signed halfword cast changes 4 lines (136 -> 132 B). */
            sv = (s16)ang;
            ang = -sv;
        }
    }
    /* NEEDED: Using the three StgRec tail members directly changes 8 lines (136 -> 136 B). */
    tail->f18 = 0;
    tail->f1A = ang;
    *(s16 *)((u8 *)tail + 0x1C) = 0; /* PS1-layout: the unnamed bytes at +0x1C of StgSubTail (pad1A) */
}

/* Picks the mode f08 (+0x08) from the distance Actor_position_distance(Player_work, record). Under 0x190: mode 4. From 0x190 to
 * under 0x258: mode 3, entered once with Actor_anim_select_yaw_pose(record, 2, 0), Stg_set_slot01_flags(record, 0) and Stg_set_slot2_flag(record, 1).
 * 0x258 or more: mode 1 unless already 1 or 2, entered once with Actor_anim_select_yaw_pose(record, 1, 0) and the same two calls.
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *r) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)r);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (r->f08 != 4) {
                r->f08 = 4;
            }
        } else if (r->f08 != 3) {
            r->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
            Stg_set_slot01_flags(r, 0);
            Stg_set_slot2_flag(r, 1);
        }
    } else if ((u32)(r->f08 - 1) >= 2) {
        r->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        Stg_set_slot01_flags(r, 0);
        Stg_set_slot2_flag(r, 1);
    }
}

/* Writes the byte at +0x107 of the record: 0 when clear_flag is non-zero, else -1. */
void Stg_set_slot2_flag(StgRec *r, u8 clear_flag) {
    if (clear_flag) {
        *((s8 *)r + 0x107) = 0; /* PS1-layout: a flag byte in pad101, 0 or -1 */
    } else {
        *((s8 *)r + 0x107) = -1; /* PS1-layout */
    }
}

/* Writes the bytes at +0xFF and +0x103 of the record: both 0 when clear_flags is non-zero, else both -1. */
void Stg_set_slot01_flags(StgRec *r, u8 clear_flags) {
    if (clear_flags) {
        *((s8 *)r + 0xFF) = 0; /* PS1-layout: flag bytes in padFD and pad101, 0 or -1 */
        *((s8 *)r + 0x103) = 0; /* PS1-layout */
    } else {
        *((s8 *)r + 0xFF) = -1; /* PS1-layout */
        *((s8 *)r + 0x103) = -1; /* PS1-layout */
    }
}

/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
/* When this record is the player's target (D_800B5334), sets f64 from its turn toward the player, clears the player's f184 and
 * f00 mask 0x02, sets its fBD mask 0x40 and starts a scene-hold camera move (Camera_move_start_scene_hold) aimed just above
 * f180[0]. Returns 1, else 0.
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(r)) {
        pos = (SVECTOR *)&r->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        r->f64 = ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St06_talk_camera_target[0] = r->f180[0].vx;
        St06_talk_camera_target[1] = r->f180[0].vy - 0x20;
        St06_talk_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St06_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When flag is non-zero, increments f0C (+0x0C); once it reaches 0x3D, clears it, sets the mode f08 (+0x08) = 8 and
 * f66 (+0x66) = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit it sends the NPC to mode 8, which turns it to the new heading f66 (about half a turn away) and returns to mode 6. */
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 flag) {
    s32 r;

    if (flag != 0) {
        rec->f0C++;
        if ((s8)rec->f0C >= 0x3D) {
            rec->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            rec->f08 = 8;
            rec->f66 = (rec->f56 + r) & 0xFFF;
        }
    }
}

/* Actor_move_by_heading(record, f44, f46, 0). When Map_test_point_outside(&pos) is non-zero calls Pool_defer_class20_free(record) and returns 1;
 * otherwise stores Contact_move_actor(record) in *out_ptr and returns 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *r, u32 *out_ptr) {
    Actor_move_by_heading((u8 *)r, (s32) r->vel_x, (s32) r->vel_y, 0);
    if (Map_test_point_outside(&r->pos) != 0) {
        Pool_defer_class20_free((u8 *)r);
        return 1;
    }
    *out_ptr = Contact_move_actor((u8 *) r);
    return 0;
}

/* Adds 0x20 to f54 (+0x54), capped at 0x400, and 4 to f46 (+0x46), then Actor_anim_step_pose(record) and Actor_pose_build_yxz(record). */
void Stg_step_tilt_and_vertical_speed(StgRec *r) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = r->vel_y + 4;
    s16 ang = r->rot_x + 0x20;

    r->rot_x = ang;
    r->vel_y = step;
    if (ang > 0x400) {
        r->rot_x = 0x400;
    }
    Actor_anim_step_pose(r);
    Actor_pose_build_yxz((u8 *)r);
}

/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St06_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St06_npc_rise_away_handlers[rec->f08])(rec);
}

/* Stg_talk_npc_setup(record); Actor_anim_select_yaw_pose(record, 3, rand() & 3); Stg_set_slot01_flags(record, 1); Stg_set_slot2_flag(record, 0);
 * f46 (+0x46) = -0x10, f74 (+0x74) = 1, pos.y -= 0x50 with f20 (+0x20) = pos.y << 16, next mode f08, then
 * Sound_queue_command_at(0x109, &pos).
 * Slot 0 of the rise-away actor's two-entry state table St06_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109 of the roaming NPC's mode 4. */
void Stg_npc_rise_away_init(StgRec *r) {
    u16 new_y;
    u8 next_mode; /* u8: u32 or s32 differ in 8 lines */

    Stg_talk_npc_setup(r);
    Actor_anim_select_yaw_pose((u8 *)r, 3, rand() & 3);
    Stg_set_slot01_flags(r, 1U);
    Stg_set_slot2_flag(r, 0U);
    next_mode = r->f08 + 1;
    r->vel_y = -0x10;
    r->f74 = 1;
    new_y = r->pos.y - 0x50;
    r->pos.y = new_y;
    r->f20 = (u32) new_y << 0x10;
    r->f08 = next_mode;
    Sound_queue_command_at(0x109, &r->pos);
}

/* When pos.y is below Record_height_probe(record) - 0x7D0 (compared as unsigned) calls Pool_defer_class20_free(record). Lowers f46 (+0x46) by 0x10 and, unless
 * Stg_npc_move_or_free(record, &lim_io) returns non-zero, calls Actor_anim_tick_b(record).
 * Slot 1 of the rise-away actor's two-entry state table St06_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *r) {
    u32 lim_io;
    u32 lim;

    lim = (s16) Record_height_probe((u8 *)r) - 0x7D0;
    lim_io = lim;
    if ((u32) r->pos.y < lim) {
        Pool_defer_class20_free((u8 *)r);
    }
    r->vel_y = (s16) (r->vel_y - 0x10);
    if (!(Stg_npc_move_or_free(r, &lim_io) & 0xFF)) {
        Actor_anim_tick_b(r);
    }
}

/* Copies pos, fix, rot and f28 (+0x28, into fix2.w) to the pos2/fix2/rot2 fields, calls the handler St06_conversation_subtype_handlers[f03] (f03 at
 * +0x03) with the record and f28, and when mask 0x02 of f00 is set Shadow_queue_actor(record, 0x30, 0x200, 0). A non-zero f09
 * (+0x09) calls Actor_anim_tick_b(record); otherwise f09 becomes 1. */
void Stg_kind_dispatch_frame_update_a(ObjHdr *h) {
    s32 fix_w;
    u8 f09_val; /* u8: u32 or s32 differ in 1 line */

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    fix_w = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = fix_w;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, St06_conversation_subtype_handlers[((StgRec *)h)->f03])(((StgRec *)h), fix_w);
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    f09_val = ((StgRec *)h)->f09;
    if (f09_val != 0) {
        Actor_anim_tick_b((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = f09_val + 1;
}
