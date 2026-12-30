#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "ovl/st0c_decls.h"

void Stg_npc_pick_mode_by_distance(StgRec *rec);
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 val);

/* A state machine on f08; the word at 0x348 = 0 at the end (skipped by the early returns). In the cases below, "ground" means: Stg_npc_move_or_free(rec, &val) returning non-zero (low byte) returns at once; otherwise
 * pos.y = Record_height_probe(rec), f20 = pos.y << 16, and Stg_npc_set_turn_rate(rec, val) when val is non-zero (val is set by Stg_npc_move_or_free).
 * 0: Stg_talk_npc_setup, Actor_anim_select_yaw_pose(rec, 1, 0), Stg_set_slot01_flags(rec, 0), Stg_set_slot2_flag(rec, 1), f08 = 1.
 * 1: f54, f56, f58 += the halfwords at 0x360, 0x362, 0x364 (each & 0xFFF); ground; Stg_npc_pick_mode_by_distance; Actor_anim_tick_b; f08 = 2 when f09 is 0, else f09--.
 * 2: when f09 is 0xA: Stg_npc_set_turn_rate(rec, 0), f08 = 1, f09 = rand() & 0x3F. Then Stg_npc_pick_mode_by_distance and f09++.
 * 3: f56 += (s16)Bearing_step_yaw(player pos, pos, f56, f64) (& 0xFFF); ground; Stg_npc_pick_mode_by_distance; Actor_anim_tick_b.
 * 4: when fA4 is 0 or 8: Sound_queue_command_at(0x109, &pos), Actor_anim_select_yaw_pose(rec, 4, 0), Stg_set_slot01_flags(rec, 1), Stg_set_slot2_flag(rec, 1), f46 = -0x100, f74 = 1, f08++; else Actor_anim_tick_b. Then ground.
 * 5: when fA7 is negative: Actor_anim_select_yaw_pose(rec, 3, 0), Stg_set_slot01_flags(rec, 1), Stg_set_slot2_flag(rec, 0), f08++; else Actor_anim_tick_b. Then Stg_npc_move_or_free and Stg_npc_set_turn_rate as above (no pos.y update).
 * 6: f56 += the halfword at 0x362 (& 0xFFF); f46 = -0x100, 0x40 or 0 as pos.y is above, below or equal to (s16)Record_height_probe(rec) - 0x258; Stg_npc_move_or_free; Stg_npc_set_turn_rate(rec, val) when val is non-zero or f09 & 0x3F is 0;
 *    Stg_npc_turn_back_after_hits(rec, val); f09++; Actor_anim_tick_b.
 * 8: r = Bearing_step_toward_angle(f66, f56, f64); f56 += r (& 0xFFF); f08 = 6 when r is 0; Actor_anim_tick_b. */
void Stg_roaming_npc_step(StgRec *rec) {
    u32 val;
    u8 *sub;
    s32 h;
    PL_WORK *pl;
    u32 state;
    u32 fa4;
    s32 y;

    state = rec->f08;
    sub = (u8 *)rec + 0x348; /* PS1-layout; NEEDED: f360/f362/f364 by name without this base register: 73 listing lines differ, 1088 -> 1072 B (m7-subrec9) */
    pl = (PL_WORK *)Player_work;
    switch (state) {
    case 0:
        Stg_talk_npc_setup(rec);
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Stg_set_slot01_flags((u8 *)rec, 0);
        Stg_set_slot2_flag((u8 *)rec, 1);
        rec->f08 = 1;
        break;
    default:
        break;
    case 1:
        rec->rot_x = (rec->rot_x + *(u16 *)(sub + 0x18) /* PS1-layout */) & 0xFFF;
        rec->f56 = (rec->f56 + *(u16 *)(sub + 0x1A) /* PS1-layout */) & 0xFFF;
        rec->rot_z = (rec->rot_z + *(u16 *)(sub + 0x1C) /* PS1-layout */) & 0xFFF;
        if (Stg_npc_move_or_free(rec, &val) & 0xFF) { /* the original reads the result as a byte: without the mask the function is 4 bytes shorter and 30+ lines differ */
            return;
        }
        h = Record_height_probe((u8 *)rec);
        rec->pos.y = h;
        rec->f20 = (u32)h << 0x10;
        if (val != 0) {
            Stg_npc_set_turn_rate(rec, val);
        }
        Stg_npc_pick_mode_by_distance(rec);
        Actor_anim_tick_b(rec);
        if (rec->f09 == 0) {
            rec->f08 = 2;
        } else {
            rec->f09 = rec->f09 - 1;
        }
        break;
    case 2:
        if (rec->f09 == 0xA) {
            Stg_npc_set_turn_rate(rec, 0);
            rec->f08 = 1;
            rec->f09 = rand() & 0x3F;
        }
        Stg_npc_pick_mode_by_distance(rec);
        rec->f09 += 1;
        break;
    case 3:
        /* the halfword result is sign-extended: without the (s16) the function is 8 bytes shorter and 40 lines differ */
        val = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos, rec->f56, rec->f64);
        rec->f56 = (rec->f56 + val) & 0xFFF;
        if (Stg_npc_move_or_free(rec, &val) & 0xFF) { /* byte result, as above */
            return;
        }
        h = Record_height_probe((u8 *)rec);
        rec->pos.y = h;
        rec->f20 = (u32)h << 0x10;
        if (val != 0) {
            Stg_npc_set_turn_rate(rec, val);
        }
        Stg_npc_pick_mode_by_distance(rec);
        goto step_anim;
    case 4:
        fa4 = rec->fA4;
        if (fa4 == 0 || fa4 == 8) {
            Sound_queue_command_at(0x109, &rec->pos);
            Actor_anim_select_yaw_pose((u8 *)rec, 4, 0);
            Stg_set_slot01_flags((u8 *)rec, 1);
            Stg_set_slot2_flag((u8 *)rec, 1);
            rec->vel_y = -0x100;
            rec->f74 = 1;
            rec->f08 += 1;
        } else {
            Actor_anim_tick_b(rec);
        }
        if (Stg_npc_move_or_free(rec, &val) & 0xFF) { /* byte result, as above */
            return;
        }
        h = Record_height_probe((u8 *)rec);
        rec->pos.y = h;
        rec->f20 = (u32)h << 0x10;
        if (val != 0) {
            Stg_npc_set_turn_rate(rec, val);
        }
        break;
    case 5:
        if (rec->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
            Stg_set_slot01_flags((u8 *)rec, 1);
            Stg_set_slot2_flag((u8 *)rec, 0);
            rec->f08 += 1;
        } else {
            Actor_anim_tick_b(rec);
        }
        if (Stg_npc_move_or_free(rec, &val) & 0xFF) { /* byte result, as above */
            return;
        }
        if (val != 0) {
            Stg_npc_set_turn_rate(rec, val);
        }
        break;
    case 6:
        rec->f56 = (rec->f56 + *(u16 *)(sub + 0x1A) /* PS1-layout */) & 0xFFF;
        val = (s16)Record_height_probe((u8 *)rec) - 0x258; /* the halfword is sign-extended: plain s32 changes 33 lines and shrinks the function from 1088 to 1080 bytes */
        y = rec->pos.y;
        if (val < (u32)y) {
            rec->vel_y = -0x100;
        } else if ((u32)y < val) {
            rec->vel_y = 0x40;
        } else {
            rec->vel_y = 0;
        }
        if (Stg_npc_move_or_free(rec, &val) & 0xFF) { /* byte result, as above */
            return;
        }
        if (val != 0 || !(rec->f09 & 0x3F)) {
            Stg_npc_set_turn_rate(rec, val);
        }
        Stg_npc_turn_back_after_hits(rec, val);
        rec->f09 += 1;
        goto step_anim;
    case 8: {
        s32 r = Bearing_step_toward_angle(rec->f66, rec->f56, rec->f64);
        val = r;
        rec->f56 = (rec->f56 + r) & 0xFFF;
        if (r == 0) {
            rec->f08 = 6;
        }
step_anim:
        Actor_anim_tick_b(rec);
        break;
    }
    }
    *(u32 *)sub = 0;
}

/* The step handler of a stage object that talks to the player (the same handler as st03 Stg_talk_npc_step; which object it is was not seen): state f08
 * 0 initialises the record (Stg_talk_npc_setup), 1 waits until Stg_talk_npc_wait_select reports ready, 2 turns the heading f56 (limit f64) toward the player and, once the
 * step is 0 and Camera_is_blending returns 0, calls Moji_start_stage_message(0, 0x2A) and Actor_anim_select_yaw_pose(obj, 8, 0) and goes to 3 with the sub-state f09 cleared, 3 waits
 * for bit 27 of D_80098A58 to clear, calls Camera_move_end_scene_restore and goes to 4, which waits for Camera_is_blending to return 0, clears bit 6 of the player's byte +0xBD,
 * sets bit 1 of the first byte of Player_work and returns to state 1. Every call ends with Hit_queue_test (obj, 1, -1, 0). The handler table calls it with the record alone.
 * Slot 1 of the two-entry actor handler table St0c_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (obj->f08) {
    case 0:
        Stg_talk_npc_setup(obj);
        obj->f08 = obj->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select(obj) != 0) {
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08 = obj->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0U);
}

/* Sets the halfwords at 0x360 = 0, 0x362 = v, 0x364 = 0. v: when code is 0, (((rand() * the halfword at scratchpad offset 0x2) & 0xF) - 8) * 4; else from t = code >> 12: 0x10 when mask 1 of t is set (otherwise the old f362), negated when mask 2 is set.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear); the rate goes to the sub-record's +0x1A, which mode 1 adds to f56 each frame. */
void Stg_npc_set_turn_rate(StgRec *rec, s32 code) {
    s32 t;
    s32 neg;
    u32 v;
    u8 *sub;

    /* matching form: the `(u16)` cast (without it: 1 differing line, same size) */
    v = (u16)rec->f362;
    sub = (u8 *)rec + 0x348; /* PS1-layout; NEEDED: f360/f362/f364 by name without this base register: 8 listing lines differ (m7-subrec9) */
    if (code == 0) {
        v = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        t = code >> 0xC;
        if (t & 1) {
            v = 0x10;
        }
        if (t & 2) {
            /* matching form: the `(s16)` cast (without it: 3 differing lines, 136 -> 132 B) */
            neg = (s16)v;
            v = -neg;
        }
    }
    *(s16 *)(sub + 0x18) = 0; /* PS1-layout */
    *(s16 *)(sub + 0x1A) = v; /* PS1-layout */
    *(s16 *)(sub + 0x1C) = 0; /* PS1-layout */
}

/* d = Actor_position_distance(Player_work, rec). d >= 0x258: when f08 is not 1 or 2, f08 = 1 and Actor_anim_select_yaw_pose(rec, 1, 0), Stg_set_slot01_flags(rec, 0), Stg_set_slot2_flag(rec, 1). d < 0x190: f08 = 4. Otherwise: when f08 is not 3, f08 = 3 and Actor_anim_select_yaw_pose(rec, 2, 0), Stg_set_slot01_flags(rec, 0), Stg_set_slot2_flag(rec, 1).
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *rec) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)rec);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (rec->f08 != 4) {
                rec->f08 = 4;
            }
        } else if (rec->f08 != 3) {
            rec->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
            Stg_set_slot01_flags((u8 *)rec, 0);
            Stg_set_slot2_flag((u8 *)rec, 1);
        }
    } else if ((u32)(rec->f08 - 1) >= 2) {
        rec->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Stg_set_slot01_flags((u8 *)rec, 0);
        Stg_set_slot2_flag((u8 *)rec, 1);
    }
}

/* The byte at 0x107 = 0 when flag is non-zero, else -1. */
void Stg_set_slot2_flag(u8 *rec, u8 flag) {
    /* the slot flag byte f107 of the stage record (callers pass a StgRec), 0 or -1 */
    if (flag) {
        ((StgRec *)rec)->f107 = 0;
    } else {
        ((StgRec *)rec)->f107 = -1;
    }
}

/* The bytes at 0xFF and 0x103 = 0 when flag is non-zero, else -1. */
void Stg_set_slot01_flags(u8 *rec, u8 flag) {
    /* the slot flag bytes fFF and f103 of the stage record (callers pass a StgRec), 0 or -1 */
    if (flag) {
        ((StgRec *)rec)->fFF = 0;
        ((StgRec *)rec)->f103 = 0;
    } else {
        ((StgRec *)rec)->fFF = -1;
        ((StgRec *)rec)->f103 = -1;
    }
}

/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py).
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(rec)) {
        pos = (SVECTOR *)&rec->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        rec->f64 = ((s16)Bearing_step_yaw(pos, ppos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, rec->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, rec->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St0c_talk_camera_target[0] = rec->f180[0].vx;
        St0c_talk_camera_target[1] = rec->f180[0].vy - 0x20;
        St0c_talk_camera_target[2] = rec->f180[0].vz;
        Camera_move_start_scene_hold(St0c_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When val is non-zero: f0C++; when (s8)f0C is then 0x3D or more, f0C = 0, f08 = 8, f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit it sends the NPC to mode 8, which turns it to the new heading f66 (about half a turn away) and returns to mode 6. */
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 val) {
    s32 r;

    if (val != 0) {
        rec->f0C++;
        if ((s8)rec->f0C >= 0x3D) {
            rec->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            rec->f08 = 8;
            rec->f66 = (rec->f56 + r) & 0xFFF;
        }
    }
}

/* Actor_move_by_heading(rec, f44, f46, 0). When Map_test_point_outside(&pos) is non-zero: Pool_defer_class20_free(rec), return 1. Otherwise *out = Contact_move_actor(rec), return 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *rec, u32 *out) {
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, (s32) rec->vel_y, 0);
    if (Map_test_point_outside(&rec->pos) != 0) {
        Pool_defer_class20_free((u8 *)rec);
        return 1;
    }
    *out = Contact_move_actor((u8 *) rec);
    return 0;
}

void Actor_pose_build_yxz(u8 *);

/* f46 += 4; f54 += 0x20, set to 0x400 when above 0x400; then Actor_anim_step_pose(rec) and Actor_pose_build_yxz(rec). */
void Stg_step_tilt_and_vertical_speed(StgRec *rec) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = rec->vel_y + 4;
    s16 ang = rec->rot_x + 0x20;

    rec->rot_x = ang;
    rec->vel_y = step;
    if (ang > 0x400) {
        rec->rot_x = 0x400;
    }
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
}

/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St0c_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St0c_npc_rise_away_handlers[rec->f08])(rec);
}

/* Stg_talk_npc_setup(rec), Actor_anim_select_yaw_pose(rec, 3, rand() & 3), Stg_set_slot01_flags(rec, 1), Stg_set_slot2_flag(rec, 0); f46 = -0x10, f74 = 1, pos.y -= 0x50, f20 = pos.y << 16, f08++, Sound_queue_command_at(0x109, &pos).
 * Slot 0 of the rise-away actor's two-entry state table St0c_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109 of the roaming NPC's mode 4. */
void Stg_npc_rise_away_init(StgRec *rec) {
    u16 newy;
    /* matching form: u8 `next` (as u32 or s32: 8 differing lines, same size) */
    u8 next;

    Stg_talk_npc_setup(rec);
    Actor_anim_select_yaw_pose((u8 *)rec, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *)rec, 1U);
    Stg_set_slot2_flag((u8 *)rec, 0U);
    next = rec->f08 + 1;
    rec->vel_y = -0x10;
    rec->f74 = 1;
    newy = rec->pos.y - 0x50;
    rec->pos.y = newy;
    rec->f20 = (u32) newy << 0x10;
    rec->f08 = next;
    Sound_queue_command_at(0x109, &rec->pos);
}

/* t = (s16)Record_height_probe(r) - 0x7D0; when pos.y is below t (unsigned), Pool_defer_class20_free(r). f46 -= 0x10; when Stg_npc_move_or_free(r, &t) returns 0 (low byte), Actor_anim_tick_b(r).
 * Slot 1 of the rise-away actor's two-entry state table St0c_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *r) {
    u32 val;
    u32 t;

    t = (s16) Record_height_probe((u8 *)r) - 0x7D0;
    val = t;
    if ((u32) r->pos.y < t) {
        Pool_defer_class20_free((u8 *)r);
    }
    r->vel_y = (s16) (r->vel_y - 0x10);
    if (!(Stg_npc_move_or_free(r, &val) & 0xFF)) {
        Actor_anim_tick_b(r);
    }
}

/* pos2 = pos, fix2 = fix, rot2 = rot; f15E = 0x4210; calls St0c_turning_actor_handlers[f08](rec); then the word at 0x2F0 = 0. */
void Stg_turning_actor_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    rec->f15E = 0x4210;
    PS1_FN(StgU8Fn, St0c_turning_actor_handlers[rec->f08])((u8 *)rec);
    *(u32 *)((u8 *)rec + 0x2F0) = 0; /* PS1-layout */
}

typedef struct {
    u8 pad00[8];
    u32 hit_word; /* 0x08 */
    u32 near_slots; /* 0x0C */
    u8 pad10[0x18];
    s16 probe_x_scale; /* 0x28 */
    s16 probe_y_scale; /* 0x2A */
    s16 probe_z_scale; /* 0x2C */
    u8 pad2E[0x12];
    s16 flinch_damage; /* 0x40 */
    s16 attr;     /* 0x42 */
    s16 part_angle; /* 0x44 */
    u8 pad46[2];
    u8 sound_timer; /* 0x48 */
    u8 side_sound_timer; /* 0x49 */
    u8 flags;     /* 0x4A */
    u8 pad4B;
    u8 resume_mode;  /* 0x4C, f09 saved when the attack state 3 starts (Stg_turning_actor_check_attack; StgBurstTail.resume_mode in Stg_turning_actor_fire_burst) */
    u8 resume_state; /* 0x4D, the state byte saved with it (Stg_turning_actor_check_attack; StgBurstTail.resume_state) */
    u8 attack_flags; /* 0x4E */
    u8 throws_left;  /* 0x4F, fragment throws left (set to 3 by Stg_turning_actor_check_attack; Stg_turning_actor_throw_fragments counts it down) */
    u8 throw_delay; /* 0x50 */
    u8 throw_interval; /* 0x51, frames to the next throw (cleared by Stg_turning_actor_check_attack; reloaded with 5 and counted down by Stg_turning_actor_throw_fragments) */
    u8 burst_timer;  /* 0x52, set to 3 when the burst starts (Stg_turning_actor_check_attack; StgBurstTail.timer, counted down by Stg_turning_actor_fire_burst) */
    u8 cooldown;  /* 0x53 */
    u8 throw_high; /* 0x54 */
    u8 pad55[3];
} StgTalkSub;
PS1_LAYOUT(StgTalkSub, 0x58);

void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Chase_init(u8 *, u8, u32);
void Table_lookup_entry_alt(u8 *, u8 *);
extern u8 St0c_turning_actor_collision_bounds[];

/* Init: registers the record (Table_lookup_entry_alt when Game_stage and D_800C1B61, read as one halfword, are stage 0xA entry 0;
 * else Table_lookup_entry_stage), sets scale and colour, fills the StgTalkSub at +0x2E8 (f4A = 8, f28 = 2, f2A = 9, f2C = 4, the
 * rest 0), f44 = 0xA0 for kind 1, the height fields f6E/fB0/fB2 from descriptor byte 8 * 16 and f78 = St0c_turning_actor_collision_bounds; then
 * Actor_anim_select_no_yaw_pose(rec, fAC, 0) and Actor_pose_build_yaw(rec).
 * Slot 0 of the turning actor's three-entry state table St0c_turning_actor_handlers (slot 1 Stg_turning_actor_update, which runs its seven-entry action table). */
void Stg_turning_actor_init(u8 *h) {
    u32 kind; /* the kind byte f03, read once */
    StgRec *rec = (StgRec *)h;
    StgTalkSub *sub;
    s32 height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f00 |= 2;
    sub = (StgTalkSub *)((u8 *)rec + 0x2E8); /* PS1-layout */
    if (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0xA) {
        Table_lookup_entry_alt((u8 *)rec, NULL);
    } else {
        Table_lookup_entry_stage((u8 *)rec, NULL);
    }
    rec->scale_xy = 0x03000300;
    STG_SET_SCALEZ_COLOUR(rec, 0x300, 0);
    sub->flags = 8;
    sub->probe_x_scale = 2;
    sub->probe_y_scale = 9;
    sub->part_angle = 0;
    sub->hit_word = 0;
    sub->near_slots = 0;
    sub->probe_z_scale = 4;
    sub->throw_delay = 0;
    sub->cooldown = 0;
    sub->throw_high = 0;
    sub->attack_flags = 0;
    sub->sound_timer = 0;
    sub->side_sound_timer = 0;
    sub->flinch_damage = 0;
    kind = rec->f03;
    if (kind != 0) { /* the redundant test is kept: the plain f03 == 1 compiles to different branches */
        if (kind == 1) {
            rec->vel_x = 0xA0;
        }
    }
    sub->attr = 0;
    Chase_init((u8 *)sub + 0x18, 0xB, -0x60); /* PS1-layout */
    height = PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * 4))[8]; /* PS1-layout */
    rec->anim_id = 0;
    rec->f08 = 1;
    rec->f15E = 0x4210;
    rec->prev_anim_id = 0;
    rec->f09 = 0;
    rec->f74 = 0;
    rec->f78 = (s32)PS1_A(St0c_turning_actor_collision_bounds);
    height = height * 0x10;
    rec->f6E = height;
    rec->fB0 = height;
    rec->fB2 = height;
    Actor_anim_select_no_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
    Actor_pose_build_yaw((u8 *)rec);
}

s32 Chase_step_toward_player(void *, u8 *);
extern u8 D_800C4C48[]; /* main's scene record */
extern u32 St0c_turning_actor_mode_handlers[];

/* The sub-record at 0x2E8 of the record (PS1-layout, 0x4D bytes seen, padded to 0x50): the position copied for the near-object entry, the countdown and the state flags. */
typedef struct {
    u16 hit_x;      /* 0x2E8 */
    s16 hit_y;      /* 0x2EA */
    u16 hit_z;      /* 0x2EC */
    u8 pad6[2];
    u32 hit_word;   /* 0x2F0, the low 24 bits are subtracted from the record's f6E each tick */
    u8 padC[0x34];
    u16 flinch_damage; /* 0x328 */
    u16 attr;       /* 0x32A */
    u16 part_angle; /* 0x32C */
    u16 countdown;  /* 0x32E */
    s8 sound_timer; /* 0x330 */
    s8 side_sound_timer; /* 0x331 */
    u8 flags;       /* 0x332 */
    u8 recoil_frames; /* 0x333 */
    u8 resume_mode; /* 0x334 */
} StgSub2E8;
PS1_LAYOUT(StgSub2E8, 0x50);
STATIC_ASSERT(STG_OFF(StgSub2E8, countdown) == 0x46, stgsub2e8_countdown);
STATIC_ASSERT(STG_OFF(StgSub2E8, sound_timer) == 0x48, stgsub2e8_sound_timer);
STATIC_ASSERT(STG_OFF(StgSub2E8, side_sound_timer) == 0x49, stgsub2e8_side_sound_timer);

/* Per-frame update with damage intake. The flag byte at 0x332: mask 0x10 set or cleared by Chase_step_toward_player(the record at 0x300, rec) being non-zero or zero. The sub-record at 0x2E8: f40 counts down while non-zero.
 * dmg = the low 24 bits of f8. When dmg is non-zero: fB2 = f6E, f6E -= dmg; when f6E is then 0 or below, f4A &= 0xF7 and f09 = 6. Otherwise (hit = the player's f76 is non-zero and fC0 is this record): when hit is 0,
 * f40 is stored as f40 + dmg (narrowed to a halfword) whether or not mask 4 of f4A is set; only when mask 4 of f4A is also clear and f40 has reached byte 9 of the descriptor D_80098844[f02] f4A gets mask 4, f40 = 0, f4C = f09, f09 = 5, and r = Bearing_turn_quadrant(&pos, the record at 0x2F8, f56, 1) >> 16 selects: 0 or 1: state = r, f4B = 8, f44 = 0x8C;
 * 2: state = 2, fAC = 3; 3: state = 2, fAC = 2; the sound id is then 0xA2 (otherwise, including when hit is non-zero or mask 4 was set, 0xA0), Sound_queue_command_at(id, &pos), f15E = 0x7FFF (these two run for every damage event that leaves f6E above 0).
 * Then, only when the scene byte D_800C4C48[0] is 0: St0c_turning_actor_mode_handlers[f09](rec). Regardless of that byte: Actor_anim_step_pose; the halfword at scratchpad offset 0x132 = f44 of the sub-record; Actor_pose_build_yaw. When mask 8 of f4A is set: Hit_queue_test(rec, 1, -1, 0x01000008);
 * when mask 2 of f00 is set: Shadow_queue_actor(rec, 0xA0, 0x200, 0); when mask 8 of f4A is set: the sub-record's f0, f2, f4 = f180[0] with y - 0x8C, then Nearobj_append_single(the sub-record, 0x118, 0, 0x8000, f01, ..., f42 | 0x04080000, 0x800000, 0).
 * Slot 1 of the turning actor's three-entry state table St0c_turning_actor_handlers (slot 0 Stg_turning_actor_init): contact and damage, then its seven-entry action table (0 Stg_turning_actor_wait, 2 _approach, 3 _fire_burst, 5 _recoil; 6 when the life runs out) while Scene_work byte 0 (D_800C4C48[0]) is 0. */
void Stg_turning_actor_update(u8 *h) {
    StgRec *rec = (StgRec *)h;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 dmg;
    s32 left;
    u16 total; /* matching: total stays u16: the narrowing keeps the halfword mask and the unsigned threshold comparison (an s32 local changes three listing lines, including sltu to slt) */
    s32 flags;
    s32 b;
    s32 hit;
    s32 id;
    u32 r;

    if (Chase_step_toward_player((u8 *)rec + 0x300, (u8 *)rec) == 0) { /* PS1-layout */
        /* NEEDED (formlint plain variants): reread rec->f332 x2 cached in a new local of the
         * field's own type: 29 differing lines, size 756 -> 764 B.
         */
        b = *(u8 *)&rec->f332 & 0xEF;
    } else {
        b = *(u8 *)&rec->f332 | 0x10;
    }
    *(u8 *)&rec->f332 = b;
    if (s->flinch_damage != 0) {
        s->flinch_damage = s->flinch_damage - 1;
    }
    dmg = s->hit_word & ((1u << 24) - 1); /* the low 24 bits (the otmask lint forbids the literal) */
    if (dmg != 0) {
        rec->fB2 = rec->f6E; /* matching form: the old value is stored first, from its own load */
        left = (u16)rec->f6E - dmg;
        rec->f6E = left;
        if ((s16)left <= 0) {
            s->flags = s->flags & 0xF7;
            rec->f09 = 6;
        } else {
            if (pl->carry == 0) { /* matching form: the zero in this arm keeps hit and the loaded byte in v0 */
                hit = 0;
            } else {
                hit = pl->carry_addr == (s32)PS1_A(rec);
            }
            if ((hit == 0) && (flags = s->flags, total = s->flinch_damage + dmg, s->flinch_damage = total, ((flags & 4) == 0))) {
                if (total >= PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * 4))[9] /* PS1-layout: byte 9 of the descriptor */) {
                    s->flags = flags | 4;
                    s->flinch_damage = 0;
                    s->resume_mode = rec->f09;
                    rec->f09 = 5;
                    r = (u32)Bearing_turn_quadrant(&rec->pos, (u8 *)s + 0x10, rec->f56, 1) >> 0x10; /* PS1-layout */
                    switch (r) {
                    case 0:
                    case 1:
                        rec->state = r;
                        s->recoil_frames = 8;
                        rec->vel_x = 0x8C;
                        break;
                    case 2:
                        rec->state = 2;
                        rec->anim_id = 3;
                        break;
                    case 3:
                        rec->state = 2;
                        rec->anim_id = 2;
                        break;
                    }
                    id = 0xA2;
                } else {
                    id = 0xA0;
                }
            } else {
                id = 0xA0;
            }
            Sound_queue_command_at(id, &rec->pos);
            rec->f15E = 0x7FFF;
        }
    }
    if (D_800C4C48[0] /* PS1-layout: byte 0 of the scene record */ == 0) {
        PS1_FN(StgFn, St0c_turning_actor_mode_handlers[rec->f09])(rec);
    }
    Actor_anim_step_pose(rec);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = s->part_angle;
    Actor_pose_build_yaw((u8 *)rec);
    if (s->flags & 8) {
        Hit_queue_test((u8 *)rec, 1, -1, 0x01000008);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xA0, 0x200, 0);
    }
    if (s->flags & 8) {
        s->hit_x = rec->f180[0].vx;
        s->hit_y = rec->f180[0].vy - 0x8C;
        s->hit_z = rec->f180[0].vz;
        Nearobj_append_single((u8 *)s, 0x118, 0, 0x8000, rec->f01, (u8 *)s + 8 /* PS1-layout */, s->attr | 0x04080000, 0x800000, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0c_defer_record_3C0_free_68D8(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* When the byte at 0x332 has mask 0x10: f09 = 1 if f03 & 0xF0 is 0; else f09 = 2 and f32E = f0D * 0x3C.
 * Slot 0 of the turning actor's f09 table St0c_turning_actor_mode_handlers: waits for the trigger bit (byte +0x332 mask 0x10), then slot 1 or 2. */
void Stg_turning_actor_wait(StgRec *rec) {
    if (!(rec->f03 & 0xF0)) {
        if (*(u8 *)&rec->f332 & 0x10) {
            rec->f09 = 1;
        }
    } else if (*(u8 *)&rec->f332 & 0x10) {
        rec->f09 = 2;
        rec->f32E = rec->f0D * 0x3C;
    }
}

void Stg_turning_actor_check_attack(StgRec *);
/* Mode handler of an actor with a turning part (mode = f03 & 0xF): turns the heading f56 toward the player
 * (mode 2: by the signed byte f0E) and the part angle sub->f44 after it, with sounds 0xDB / 0xDC while each
 * turns; modes 1 and 2 also move at speed 0xA0 (mode 1 follows the ground; hit mask 0xF00 sets f09 = 4), then
 * call the per-frame step Stg_turning_actor_check_attack. Runs once Stg_turning_actor_approach's byte 0x332 mask 0x10 is set; the actor is unknown.
 * Slot 1 of the turning actor's two-entry handler table St0c_turning_actor_mode_handlers. */
void Stg_turning_actor_step(StgRec *actor) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)actor + 0x2E8); /* PS1-layout */
    s32 mode = actor->f03 & 0xF;
    s16 turn; /* s16: the asm sign-extends each turn result */
    s16 side; /* s16: as turn */
    s32 ground_y;
    s32 ang;
    s32 hit;

    if (mode == 0) {
        if ((sub->flags) & 0x10) {
            turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 6);
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            actor->f56 = (actor->f56 + turn) & 0xFFF;
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (side * turn > 0) {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
            } else {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 1) {
        if ((sub->flags) & 0x10) {
            if ((*(u8 *)&actor->f336) & 8) {
                turn = 0;
            } else {
                turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 0xC);
                actor->f56 = (actor->f56 + turn) & 0xFFF;
            }
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (turn != 0) {
                if (turn * side > 0) {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
                } else {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
                }
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            actor->vel_x = 0xA0;
            if (sub->sound_timer == 0) {
                Sound_queue_command_at(0xDB, &actor->pos);
                sub->sound_timer = 0x10;
            } else {
                sub->sound_timer--;
            }
            Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
            hit = Contact_move_actor((u8 *)actor);
            if (!(hit & 0x3000)) {
                ground_y = Record_height_probe((u8 *)actor);
                actor->pos.y = ground_y;
                actor->f20 = (u32)ground_y << 16;
            }
            if (hit & 0xF00) {
                actor->f09 = 4;
                sub->countdown = 0x3C;
                return;
            }
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 2) {
        actor->f56 = (actor->f56 + (s8)actor->f0E) & 0xFFF;
        ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
        side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
        if (side != 0) {
            if (sub->side_sound_timer == 0) {
                Sound_queue_command_at(0xDC, &actor->pos);
                sub->side_sound_timer = 8;
            } else {
                sub->side_sound_timer--;
            }
        } else {
            sub->side_sound_timer = 0;
        }
        if (side * (s8)actor->f0E > 0) {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
        } else {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
        }
        sub->part_angle = (sub->part_angle + side) & 0xFFF;
        actor->vel_x = 0xA0;
        if (sub->sound_timer == 0) {
            Sound_queue_command_at(0xDB, &actor->pos);
            sub->sound_timer = 0x18;
        } else {
            sub->sound_timer--;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        Stg_turning_actor_check_attack(actor);
    }
}

void Stg_turning_actor_step(StgRec *);

/* When the halfword f32E is non-zero: Sound_queue_command_at(0xDB, &pos) when the byte at 0x333 has both masks 0x18; f56 += Bearing_step_yaw(pos, player pos, f56 & 0xFFF, 0xC) (& 0xFFF); f44 = 0xA0;
 * f32C += Bearing_step_yaw(pos, player pos, (f56 + f32C) & 0xFFF, 0xC) (& 0xFFF); Actor_move_by_heading(rec, 0xA0, 0, 0); f32E--; when the byte at 0x332 has mask 0x10: f09 = 1 and Stg_turning_actor_step(rec).
 * Otherwise: f09 = 0, the byte at 0x330 = 0, Stg_turning_actor_wait(rec).
 * Slot 2 of the turning actor's f09 table St0c_turning_actor_mode_handlers: turns toward the player and walks at 0xA0 while f32E counts down. */
void Stg_turning_actor_approach(StgRec *rec) {
    SVECTOR *pos;
    s32 turn;
    u16 ang; /* matching: ang stays u16 (widening it turns the heading load at 0x56 from lhu into lh) */
    s32 cur;

    if (*(s16 *)&rec->f32E != 0) { /* lh: the timer is tested signed */
        if ((((StgSub2E8 *)((u8 *)rec + 0x2E8))->recoil_frames /* PS1-layout */ & 0x18) == 0x18) {
            Sound_queue_command_at(0xDB, &rec->pos);
        }
        pos = (SVECTOR *)&rec->pos;
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56 & 0xFFF, 0xC);
        ang = (rec->f56 + turn) & 0xFFF;
        rec->f56 = ang;
        cur = *(s16 *)&rec->f32C; /* signed read (lh) kept in its own local: the masked sum would otherwise narrow it to lhu */
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, (ang + cur) & 0xFFF, 0xC);
        rec->vel_x = 0xA0;
        rec->f32C = (rec->f32C + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0xA0, 0, 0);
        rec->f32E = rec->f32E - 1;
        if (*(u8 *)&rec->f332 & 0x10) {
            rec->f09 = 1;
            Stg_turning_actor_step(rec);
        }
    } else {
        rec->f09 = 0;
        *(u8 *)&rec->f330 = 0;
        Stg_turning_actor_wait(rec);
    }
}

void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
/* Burst state in the actor's +0x2E8 tail. */
typedef struct {
    u8 pad0[0x44];
    s16 turn;
    s16 countdown;
    u8 mode, pad49;
    u16 flags_and_recoil;
    u8 resume_mode, resume_state, flags, pad4F;
    u16 throw_delays;
    u8 timer, cooldown;
} StgBurstTail;
PS1_LAYOUT(StgBurstTail, 0x54);
/* Burst attack step (the caller's state 3). When fAD lags fAC and the +0x53 cooldown is 0, it passes fAC to Actor_anim_select_no_yaw_pose and
 * fires: a pool object (kind 3) from the part at f180[1] with sound 0xDD, sent along heading f56 + turn, the player work's fC4 set
 * 0x2000 further on, and an effect (kind 3) on the shot. Otherwise, while the cooldown runs or once fA7 is -1, losing bit 2 of
 * Actor_probe_player_direction restores the saved mode and state (cooldown 0x1E); keeping it with timer 0 re-arms the shot (fAC 1, fAD 0).
 * Slot 3 of the turning actor's f09 table St0c_turning_actor_mode_handlers: fires a shot burst from its part along f56, then restores its saved state. */
void Stg_turning_actor_fire_burst(StgRec *actor) {
    StgBurstTail *sub = (StgBurstTail *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *fx;

    sub->mode = 0;
    if (actor->prev_anim_id != (u8)actor->anim_id) {
        if (sub->cooldown == 0) {
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
            actor->prev_anim_id = actor->anim_id;
            shot = (StgRec *)Pool_take_class60_actor();
            if (shot != NULL) {
                Sound_queue_command_at(0xDD, &actor->pos);
                shot->f00 = 3;
                shot->f02 = 1;
                shot->f04 = 0;
                shot->f0F = 3;
                shot->pos.x = actor->f180[1].vx;
                shot->pos.y = actor->f180[1].vy - 0x41;
                shot->pos.z = actor->f180[1].vz;
                shot->f1C = (u32)(s32)shot->pos.x << 16;
                shot->f20 = (u32)(s32)shot->pos.y << 16;
                shot->f24 = (u32)(s32)shot->pos.z << 16;
                Position_add_rotated_offset(((StgMotionArr *)shot)->pos.values, ((StgMotionArr *)shot)->fix.values, (actor->f56 + sub->turn) & 0xFFF, 0xC00, 0, 0); /* NEEDED: shot->pos is reread below; cached in a local it is 39 differing lines (formlint) */
                pl->fC4 = shot->pos;
                ((s32 *)((u8 *)actor + 0x318))[0] = (u32)(s32)pl->fC4.x << 16; /* PS1-layout: three fixed-point words */
                ((s32 *)((u8 *)actor + 0x318))[1] = (u32)(s32)pl->fC4.y << 16; /* PS1-layout */
                ((s32 *)((u8 *)actor + 0x318))[2] = (u32)(s32)pl->fC4.z << 16; /* PS1-layout */
                Position_add_rotated_offset(((PlWorkPosArr *)pl)->target_pos.values, (s32 *)((u8 *)actor + 0x318) /* PS1-layout */, (actor->f56 + sub->turn) & 0xFFF, 0x2000, 0, 0);
                pl->fC4.y += 0x50;
                Effect_set_velocity_toward_point((u8 *)shot, &pl->fC4, 0x30);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 3;
                    fx->kind = 0xF;
                    fx->f3 = 3;
                    fx->f0C = 1;
                    fx->f1C = shot->pos.x;
                    fx->f1E = shot->pos.y;
                    fx->f20 = shot->pos.z;
                }
            }
        } else {
            sub->cooldown--;
            if (!(Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2)) {
                actor->anim_id = 0;
                Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
                sub->cooldown = 0x1E;
                actor->prev_anim_id = actor->anim_id;
                actor->f09 = sub->resume_mode;
                actor->state = sub->resume_state;
            }
        }
    } else if (actor->fA7 == -1) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2) && sub->timer == 0) {
            actor->anim_id = 1;
            actor->prev_anim_id = 0;
            sub->flags |= 4;
            sub->timer--;
        } else {
            actor->anim_id = 0;
            Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
            actor->prev_anim_id = actor->anim_id;
            actor->f09 = sub->resume_mode;
            actor->state = sub->resume_state;
            sub->cooldown = 0x1E;
        }
    }
}


/* During the retreat countdown, moves opposite the heading and follows the ground.
 * The subrecord holds the remaining frames and the repeating sound timer.
 * At expiry, requests the next state and clears the two movement flags. */
void Stg_timed_retreat_step(StgRec *rec) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */
    s32 height;

    if ((s16)sub->countdown != 0) { /* NEEDED: unsigned test changes 1 listing line; 212 B. Countdown wraps 16 bits. */
        s8 timer = sub->sound_timer; /* NEEDED: widening changes 13 listing lines, 212 -> 204 B. */
        if (timer == 0) {
            Sound_queue_command_at(0xDB, &rec->pos);
            sub->sound_timer = 0x30;
        } else {
            sub->sound_timer = timer - 1;
        }
        Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&((StgMove *)rec)->fix, rec->f56 + 0x800, rec->vel_x, 0, 0);
        if (!(Contact_move_actor((u8 *)rec) & 0x3000)) {
            height = Record_height_probe((u8 *)rec);
            rec->pos.y = height;
            rec->f20 = (u32)(s32)height << 0x10;
        }
        sub->countdown--;
        return;
    }
    rec->f09 = 1;
    *(u8 *)&rec->f336 = 0;
    *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
}

/* Per frame: stores a zero byte at f330. Switch on state. 0 and 1: while the counter s->f4B (s =
 * the record at +0x2E8) is nonzero, it is decremented, Position_add_rotated_offset(&pos, &fix, angle, f44, 0, 0)
 * is called with angle = f56 + 0x800 in state 0 and f56 in state 1, and f44 -= 0xA; when it is 0:
 * f09 = 1, a zero byte at f336 and at +0x33B, and s->f4A &= 0xFB. 2: when fAD differs from
 * (u8)fAC, Actor_anim_select_no_yaw_pose(rec, (u8)fAC, 0) and fAD = fAC; else when fA7 == -1: f09 = 1, zero bytes
 * at f336 and +0x33B, fAC = 0, s->f4A &= 0xFB, Actor_anim_select_no_yaw_pose(rec, 0, 0), fAD = fAC. Then, whatever
 * the state: unless Contact_move_actor(rec) has mask 0x3000 set, pos.y = Record_height_probe(rec) and f20 =
 * that value << 16.
 * Slot 5 of the turning actor's f09 table St0c_turning_actor_mode_handlers: slides back (or forward) while its countdown runs, or waits out an animation, then slot 1. */
void Stg_turning_actor_recoil(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    s32 yy;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */

    *(u8 *)&rec->f330 = 0;
    switch (rec->state) {
    case 0:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&m->fix, rec->f56 + 0x800, rec->vel_x, 0, 0);
            rec->vel_x = rec->vel_x - 0xA;
        } else {
            rec->f09 = 1;
            *(u8 *)&rec->f336 = 0;
            *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
            s->flags = s->flags & 0xFB;
        }
        break;
    case 1:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&m->fix, rec->f56, rec->vel_x, 0, 0);
            rec->vel_x = rec->vel_x - 0xA;
        } else {
            rec->f09 = 1;
            *(u8 *)&rec->f336 = 0;
            *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
            s->flags = s->flags & 0xFB;
        }
        break;
    case 2:
        if (rec->prev_anim_id != (u8)rec->anim_id) {
            Actor_anim_select_no_yaw_pose((u8 *)rec, (u8)rec->anim_id, 0);
            rec->prev_anim_id = rec->anim_id;
        } else if (rec->fA7 == -1) {
            rec->f09 = 1;
            *(u8 *)&rec->f336 = 0;
            *((u8 *)rec + 0x33B) = 0; /* PS1-layout */
            rec->anim_id = 0;
            s->flags = s->flags & 0xFB;
            Actor_anim_select_no_yaw_pose((u8 *)rec, 0, 0);
            rec->prev_anim_id = rec->anim_id;
        }
        break;
    }
    if (!(Contact_move_actor((u8 *)rec) & 0x3000)) {
        yy = Record_height_probe((u8 *)rec);
        rec->pos.y = yy;
        rec->f20 = (u32)(s32)yy << 16;
    }
}

void Stage_pickup_drop_first(void *rec, void *pos);
void Contact_clear_carry_links(s32 object_addr);
/* fx = Pool_take_small_effect(); when it is non-NULL: fx->kind = 5, f2 = 0x80, f3 = 0x40, f38 = f180[1], Stage_pickup_drop_first(rec, &f180). Then Contact_clear_carry_links(rec); f00 = 1, f02 = 0, f03 = 1, f04 = 1, the words at 0x8 and 0xC = 0;
 * pos = f180[2]; f1C, f20, f24 = f180[1] x, y, z << 16; Actor_move_by_heading(rec, -0x300, -0x400, 0). */
void Stg_launch_from_second_point(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&rec->f180[1]; /* PS1-layout */
        Stage_pickup_drop_first((u8 *)rec, &rec->f180);
    }
    Contact_clear_carry_links(PS1_A(rec));
    rec->f00 = 1;
    rec->f02 = 0;
    rec->f03 = 1;
    rec->f04 = 1;
    STG_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
    rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
    rec->f1C = (u32)(s32)rec->f180[1].vx << 0x10;
    rec->f20 = (u32)(s32)rec->f180[1].vy << 0x10; /* stores in this order (f1C, f20, f24) to match */
    rec->f24 = (u32)(s32)rec->f180[1].vz << 0x10;
    Actor_move_by_heading((u8 *)rec, -0x300, -0x400, 0);
    ((StgMove *)rec)->rot = ((StgMove *)rec)->rot; /* the original copies the rotation onto itself */
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
void Stg_turning_actor_fire_burst(StgRec *);
void Stg_turning_actor_throw_fragments(StgRec *);

/* Per-frame step of an actor with state f09 (its StgTalkSub at +0x2E8 holds the saved state bytes resume_mode/resume_state, flag bits f4E, a timer f50, counters throws_left,
 * throw_delay, burst_timer and a cooldown f53). It copies the player position (pl->pos) to pl->fC4 and the actor position at +0x188 to +0xC4. When f80 is below 0x800000 and bit 7
 * of f06 is set it probes with Actor_probe_player_direction: a hit (bit 1) with the cooldown at zero saves f09 and byte +0xA, sets state 3 and flag bit 4; otherwise the cooldown counts
 * down. Outside state 3 a second probe (Actor_probe_target_direction) starts a short reaction (flag bit 1, timer 0x14, counter 3) unless flag bits 2 or 8 are set. In state 3 it sets
 * fAC = 1, +0x52 = 3, clears the cooldown and flag bits 2 and 8, and runs Stg_turning_actor_fire_burst; otherwise it runs Stg_turning_actor_throw_fragments.
 * The turning actor's per-frame step (called by Stg_turning_actor_step): probes the player and enters the attack state 3, else runs Stg_turning_actor_throw_fragments. */
void Stg_turning_actor_check_attack(StgRec *actor) {
    StgTalkSub *s = (StgTalkSub *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    pl->fC4 = pl->pos;
    ((StgProbeRec *)actor)->probe = actor->f180[1];
    if ((u32)actor->f80 <= 0x7FFFFF && (actor->f06 & 0x80)) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310 /* PS1-layout */), (VECTOR *)((u8 *)actor + 0x318 /* PS1-layout */), actor->f56 + (s16)actor->f32C) & 2) /* PS1-layout */
            && s->cooldown == 0) {
            s->resume_mode = actor->f09;
            s->resume_state = actor->state;
            actor->f09 = 3;
            s->attack_flags |= 4;
        } else if (s->cooldown != 0) {
            s->cooldown = s->cooldown - 1;
        }
    }
    if (actor->f09 != 3) {
        ((StgProbeRec *)actor)->probe = actor->f180[0];
        if ((Actor_probe_target_direction((u8 *)actor, (u8 *)pl, (s16 *)((u8 *)s + 0x28) /* PS1-layout */, (s32 *)((u8 *)s + 0x30) /* PS1-layout */) & 2) && !(s->attack_flags & 0xA)) {
            s->attack_flags |= 2;
            s->throw_delay = 0x14;
            s->throws_left = 3;
            s->throw_interval = 0;
        }
    }
    if (actor->f09 == 3) {
        actor->anim_id = 1;
        s->burst_timer = 3;
        s->cooldown = 0;
        s->attack_flags &= 0xF5;
        Stg_turning_actor_fire_burst(actor);
    } else {
        Stg_turning_actor_throw_fragments(actor);
    }
}

/* A per-frame step of an actor that throws two fragments (pool objects of kind 0x2E, sub-kind 0x42): `s->f54` (s = the StgTalkSub at +0x2E8) is set when the actor's f80 is below
 * 0x200000, `s->f4E` bits 2 and 8 (0xA) enable the step, `s->f50` and `s->throw_delay` count down two delays, and `s->throws_left` counts the throws left.
 * Each fragment starts at the actor's second saved position, 0x22 above it (0x78 when s->f54 is set), and is moved by Position_add_rotated_offset along the
 * actor's heading, to one side or the other (the loop's two passes).
 * The same function as st0a's Stg_turning_actor_throw_fragments (identical asm: tools/families.py).
 * Called by Stg_turning_actor_check_attack: throws two fragments (pool objects kind 0x2E, sub-kind 0x42) to either side while its counters allow. */
void Stg_turning_actor_throw_fragments(StgRec *rec) {
    StgTalkSub *s = (StgTalkSub *)((u8 *)rec + 0x2E8); /* PS1-layout */
    StgRec *o;
    s16 y; /* NEEDED: a halfword (5 listing lines differ as an s32) */
    s8 i; /* NEEDED: a byte counter, the loop tests `sll 24` (as an s32 528 B against 544, 23 lines differ) */

    if ((u32)rec->f80 <= 0x1FFFFF) {
        s->throw_high = 1;
    } else {
        s->throw_high = 0;
    }
    if (s->attack_flags & 0xA) {
        if (s->throw_delay == 0) {
            s->attack_flags |= 8;
            if (s->throw_interval == 0) {
                s->throw_interval = 5;
                if (s->throws_left != 0) {
                    i = 1;
                    do {
                        o = (StgRec *)Pool_take_class60_actor();
                        if (o != NULL) {
                            Sound_queue_command_at(0xEB, &rec->pos);
                            o->f00 = 1;
                            o->f02 = 0x2E;
                            o->f03 = 0x42;
                            o->f64 = rec->f56;
                            o->pos.x = rec->f180[1].vx;
                            o->pos.z = rec->f180[1].vz;
                            o->f1C = (u32)(s32)o->pos.x << 16;
                            o->f24 = (u32)(s32)o->pos.z << 16;
                            if (s->throw_high == 0) {
                                y = rec->f180[1].vy + 0x22;
                                o->f66 = 0x80;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, rec->f56 & 0xFFF, 0x800, 0, 0x8F0);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, rec->f56 & 0xFFF, 0x800, 0, 0xFF710);
                                }
                            } else {
                                y = rec->f180[1].vy + 0x78;
                                o->f66 = 0;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, rec->f56 & 0xFFF, 0x800, 0, 0x280);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, rec->f56 & 0xFFF, 0x800, 0, 0xFFD80);
                                }
                            }
                        }
                    } while (--i >= 0);
                    s->throws_left--;
                } else {
                    s->attack_flags &= 0xF5;
                }
            } else {
                s->throw_interval--;
            }
        } else {
            s->throw_delay--;
        }
    }
}

/* pos2 = pos, fix2 = fix, rot2 = the position at 0x320; f15E = 0x4210; calls St0c_shooter_handlers[f08](rec); Memory_copy_words(the record at 0x310, scratchpad offset 0x120, 8); Actor_pose_build_yaw(rec);
 * Shadow_queue_actor(rec, 0x50, 0x200, 0) when mask 2 of f00 is set. When mask 8 of the byte f36A is set: if the word at 0x5C differs from the word at f320, the byte f370 is 0 -> Sound_queue_command_at(0x147, &pos) and f370 = 0xA,
 * else f370--; if the words are equal, f370 = 0. Then the position at 0x308 = the position at 0x190 and Nearobj_append_single(the record at 0x308, 0xA0, 0, 0x8000, f01, the record at 0x330, (the halfword at 0x364) | 0x4080000, 0, 0).
 * The word at 0x330 = 0 at the end.
 * The shooter's per-frame wrapper (the one entry of its kind table St0c_pool_20_kind_3B_subhandlers): runs its three-entry state table (slot 0 Stg_shooter_init, slot 1 Stg_shooter_step). */
void Stg_shooter_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgShooter308 *sh = &((StgShooterRec *)rec)->shooter;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = *(StgPos *)((u8 *)rec + 0x320); /* PS1-layout */
    rec->f15E = 0x4210;
    PS1_FN(StgFn, St0c_shooter_handlers[rec->f08])(rec);
    Memory_copy_words((s32 *)((u8 *)rec + 0x310), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 8); /* PS1-layout */
    Actor_pose_build_yaw((u8 *)rec);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x50, 0x200, 0);
    }
    if (rec->f36A & 8) {
        if (*(s32 *)&rec->prev_rot_x != *(s32 *)&rec->f320) {
            if (*(s8 *)&rec->f370 == 0) {
                Sound_queue_command_at(0x147, &rec->pos);
                *(s8 *)&rec->f370 = 0xA;
            } else {
                *(s8 *)&rec->f370 = *(s8 *)&rec->f370 - 1;
            }
        } else {
            *(s8 *)&rec->f370 = 0;
        }
        *(StgPos *)sh = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        Nearobj_append_single((u8 *)sh, 0xA0, 0, 0x8000, rec->f01, (u8 *)sh + 0x28 /* PS1-layout */,
                     (u16)sh->f364 | 0x4080000, 0, 0);
    }
    STG_SET_HALF_PAIR(sh->f330, sh->f332, 0, 0);
}

/* Actor setup: registers the record (Table_lookup_entry_stage), sets scale and colour, flag byte f36A = 8, clears the block at
 * +0x310..+0x337 (the f320 SVECTOR with it) and the counters f36B, f36C and f370, f364 from descriptor byte 10 and the
 * height fields f6E/fB0/fB2 from byte 8 * 16. The object's kind is not known.
 * Slot 0 of the shooter's three-entry state table St0c_shooter_handlers (slot 1 Stg_shooter_step, run by Stg_shooter_run). */
void Stg_shooter_init(StgRec *r) {
    s32 height;
    r->rot_x = 0;
    r->rot_z = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    STG_SET_HALF_PAIR(r->f328, r->f32A, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f36A = 8;
    r->f366 = 0x28;
    r->sub.f4 = 2;
    r->sub.f6 = 9;
    r->f350 = 4;
    STG_SET_HALF_PAIR(r->f310, r->f312, 0, 0);
    r->f314 = 0;
    r->f318 = 0;
    STG_SET_HALF_PAIR(r->f31C, r->f31E, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vx, r->f320.vy, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vz, r->f320.pad, 0, 0);
    STG_SET_HALF_PAIR(r->f32C, r->f32E, 0, 0);
    STG_SET_HALF_PAIR(r->f330, r->f332, 0, 0);
    STG_SET_HALF_PAIR(r->f334, r->f336, 0, 0);
    *(u8 *)&r->f36C = 0;
    r->f36B = 0;
    *(u8 *)&r->f370 = 0;
    r->f368 = r->f328;
    STG_SET_HALF_BYTE_BYTE_WORD(r->sub.flags, r->sub.f2, r->sub.cnt, r->f80);
    r->f364 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[10];
    Chase_init((u8 *)r + 0x338, 12, (u32)-0x60); /* PS1-layout */
    height = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[8] * 16;
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f15E = 0x4210;
    r->f78 = 0;
    r->f6E = height;
    r->fB0 = height;
    r->fB2 = height;
}

/* Chase_step_toward_player_with_yaw(the record at 0x338, rec, f56 + f320.vy): result 0 clears mask 0x10 of the byte f36A; otherwise it sets mask 0x10 and clears mask 4. dmg = the low 24 bits of the word at 0x330; when non-zero:
 * f15E = 0x7FFF, fB2 = f6E, f6E -= dmg, mask 4 of f36A set; when f6E is then 0 or below, f09 = 3, state = 0, mask 8 of f36A cleared; else Sound_queue_command_at(0xA0, &pos). Then St0c_shooter_mode_handlers[f09](rec).
 * Slot 1 of the shooter's three-entry state table St0c_shooter_handlers (slot 0 Stg_shooter_init): the hit check and damage, then its four-entry action table (0 Stg_shooter_watch, 1 Stg_shooter_fire, 2 Stg_shooter_wait_next_shot, 3 Stg_launch_from_third_point when the life runs out). */
void Stg_shooter_step(StgRec *rec) {
    u8 *g = (u8 *)rec + 0x308; /* PS1-layout */
    u32 dmg;

    if (Chase_step_toward_player_with_yaw((u8 *)rec + 0x338 /* PS1-layout */, (u8 *)rec, rec->f56 + rec->f320.vy) == 0) {
        rec->f36A = rec->f36A & 0xEF;
    } else {
        rec->f36A = (rec->f36A | 0x10) & 0xFB;
    }
    if ((dmg = *(u32 *)(g + 0x28) & 0x00FFFFFF) != 0) { /* PS1-layout: the word over f330 and f332; through a typed StgShooter308 base this read is devicelint D22 (m7-subrec9), so the block stays a byte view here */
        rec->f15E = 0x7FFF;
        rec->fB2 = rec->f6E;
        rec->f6E = rec->f6E - dmg;
        g[0x62] |= 4; /* PS1-layout */
        if (rec->f6E <= 0) {
            rec->f09 = 3;
            rec->state = 0;
            g[0x62] &= 0xF7; /* PS1-layout */
        } else {
            Sound_queue_command_at(0xA0, &rec->pos);
        }
    }
    PS1_FN(StgFn, St0c_shooter_mode_handlers[rec->f09])(rec);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0c_defer_record_3C0_free_7E64(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

void Stg_track_player_pitch(StgRec *);

/* Per-frame step of an actor with a timer f36C, flag byte f36A and counter +0x36B (StgShooter308, the block at +0x308). The timer counts down to 0. While bit 4 of f36A is
 * clear it counts +0x36B down and sets the bit when it was non-zero; while the bit is set it reloads +0x36B with 180 and, when f80 is in range, copies the player
 * position (pl->pos) to pl->fC4 and the actor's own position at +0x190 to +0xC4, then probes with Actor_probe_player_direction: a hit (bit 1 of the result) with the timer at zero
 * puts the actor in state f09 = 1 with +0x36D = 3 and +0x36E = 0. If bits 0x14 of the block byte +0x62 are set it turns the halfword at block +0x1A toward the player by up
 * to 0x10 and calls Stg_track_player_pitch.
 * Action 0 of the shooter's four-entry action table St0c_shooter_mode_handlers (run by Stg_shooter_step): watches for the player and, when its probe toward the player (Actor_probe_player_direction) reports bit 2 with the cooldown at 0, starts a burst of 3 shots (action 1, Stg_shooter_fire). */
void Stg_shooter_watch(StgRec *actor) {
    StgShooter308 *sh = &((StgShooterRec *)actor)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (*(s8 *)&actor->f36C != 0) {
        *(s8 *)&actor->f36C = *(s8 *)&actor->f36C - 1;
    }
    if (!(actor->f36A & 0x10)) {
        if (actor->f36B == 0) {
            actor->f36A = actor->f36A & 0xEF;
        } else {
            actor->f36B = actor->f36B - 1;
            actor->f36A = actor->f36A | 0x10;
        }
    } else {
        actor->f36B = 0xB4;
        if ((u32)(actor->f80 + 0xFFFF7FFF) <= 0xA17FFE) {
            pl->fC4 = pl->pos;
            ((StgShooterRec *)actor)->probe = actor->f180[2];
            if ((Actor_probe_player_direction((u8 *)actor, Player_work, &((StgShooterRec *)actor)->shooter.probe_shift, &((StgShooterRec *)actor)->shooter.probe_offset, actor->f56 + actor->f320.vy) & 2)
                && *(s8 *)&actor->f36C == 0) {
                actor->f09 = 1;
                actor->f36E = 0;
                ((StgShooterRec *)actor)->shooter.burst = 3;
            }
        }
    }
    if (sh->f36A & 0x14) {
        s32 base = actor->f56 + sh->f320.vy;

        sh->f320.vy = (sh->f320.vy + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10)) & 0xFFF;
        Stg_track_player_pitch(actor);
    }
}

void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
/* Handles the firing step while shots remain in the burst. Turns the actor toward
 * the player and uses the muzzle position to set up a shot and effect if slots
 * are available. Decrements the burst count and starts the firing delay.
 * Action 1 of the shooter's four-entry action table St0c_shooter_mode_handlers: fires one shot of the burst from its fourth point (sound 0x148), then action 2 (Stg_shooter_wait_next_shot) with 0x46 frames to the next shot. */
void Stg_shooter_fire(StgRec *actor) {
    StgShooter308 *shooter = &((StgShooterRec *)actor)->shooter;
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *shot_fx;
    s32 cosine, sine;
    s32 heading;

    if (shooter->burst == 0) {
        return;
    }
    heading = actor->f56 + actor->f320.vy;
    actor->f320.vy = (actor->f320.vy + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, heading & 0xFFF, 0x10)) & 0xFFF;
    shot = (StgRec *)Pool_take_class60_actor();
    if (shot != NULL) {
        Sound_queue_command_at(0x148, &actor->pos);
        shot->f00 = 3;
        shot->f02 = 1;
        shot->f04 = 0;
        shot->f0F = 3;
        shot->pos.x = actor->f180[3].vx;
        shot->pos.y = actor->f180[3].vy;
        shot->pos.z = actor->f180[3].vz;
        shot->f1C = (u32)(s32)shot->pos.x << 16;
        shot->f20 = (u32)(s32)shot->pos.y << 16;
        shot->f24 = (u32)(s32)shot->pos.z << 16;
        player->fC4 = player->pos;
        ((StgShooterRec *)actor)->probe = actor->f180[2];
        if (Actor_probe_player_direction((u8 *)actor, Player_work, &((StgShooterRec *)actor)->shooter.probe_shift, &((StgShooterRec *)actor)->shooter.probe_offset, actor->f56 + actor->f320.vy) & 2) {
            player->fC4.x = player->pos.x;
            player->fC4.y = player->pos.y - 0x50;
            player->fC4.z = player->pos.z;
        } else {
            actor->f80 = SquareRoot0(actor->f80);
            cosine = rcos(actor->f56 + 0x800 + actor->f320.vy);
            sine = rsin(actor->f56 + 0x800 + actor->f320.vy);
            player->fC4.x = actor->pos.x + ((u32)(sine * actor->f80) >> 12);
            player->fC4.y = player->pos.y - 0x50;
            player->fC4.z = actor->pos.z + ((u32)(cosine * actor->f80) >> 12);
        }
        Math_aim_at_target_with_lead((u8 *)shot, player, shooter->f366, 0, 0xAC);
        Stg_track_player_pitch(actor);
        shot_fx = (StgFx *)Pool_take_small_effect();
        if (shot_fx != NULL) {
            shot_fx->flag = 3;
            shot_fx->kind = 0x83;
            shot_fx->f3 = 0;
            shot_fx->f1C = actor->f180[3].vx;
            shot_fx->f1E = actor->f180[3].vy;
            shot_fx->f20 = actor->f180[3].vz;
        }
    }
    shooter->countdown = 0x46;
    shooter->burst--;
    actor->f09 = 2;
}


/* When f36A has mask 0x14 and f36E is below 0x3C: f320.vy = (f320.vy + Bearing_step_yaw(&pos, player pos, (f56 + f320.vy) & 0xFFF, 0x10)) & 0xFFF, then Stg_track_player_pitch(rec).
 * Then, when f36E is 0: if the (signed) byte at 0x36D is non-zero, f09 = 1; else the byte at 0x36D = 3, the byte at 0x36C = 0x3C, f09 = 0. Otherwise f36E--.
 * Action 2 of the shooter's four-entry action table St0c_shooter_mode_handlers: counts the shot countdown down (turning toward the player), then fires again (action 1) or, with the burst spent, reloads 3 shots with a 0x3C cooldown and watches (action 0). */
void Stg_shooter_wait_next_shot(StgRec *rec) {
    StgShooter308 *sh = &((StgShooterRec *)rec)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if ((rec->f36A & 0x14) && (rec->f36E < 0x3C)) {
        s32 base = rec->f56 + rec->f320.vy; /* a local: the inline sum masked loads the halfwords unsigned (lhu) */
        s32 turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10);
        rec->f320.vy = (rec->f320.vy + turn) & 0xFFF;
        Stg_track_player_pitch(rec);
    }
    if (sh->countdown == 0) { /* f36E through the +0x308 base; rec->f36E here and at the decrement costs 2 lines / 20 (lbu/sb 0x36e(s0) for 0x66(s1); m7-rul28a r2) */
        if (sh->burst != 0) {
            rec->f09 = 1;
            return;
        }
        sh->burst = 3;
        sh->cooldown = 0x3C;
        rec->f09 = 0;
        return;
    }
    sh->countdown = sh->countdown - 1; /* f36E, see the test above */
}

/* Hand an effect the third stored point, then initialize or advance the stage record. */
/* 260 B. The rotation copied onto itself after the last call is a self-assignment ([M32], devicelint D2) admitted for this family alone
 * (RULES-Q1 (a), user 2026-12-13; docs/hard/hard-m7-opusform4.md). Without it the tail addresses the record through a0 instead of s0 (6 lines). Covered by functest st0c_Stg_launch_from_third_point. */
/* FAKEMATCH(self-assign): the rotation copied onto itself after the last call keeps the record in s0 (RULES-Q1 (a), user 2026-12-13) */
void Stg_launch_from_third_point(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        Stage_pickup_drop_first((u8 *)rec, &rec->f180);
    }
    if (rec->f03 == 0) {
        rec->f00 = 1;
        rec->f02 = 0;
        rec->f03 = 1;
        rec->f04 = 1;
        STG_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
        Actor_move_by_heading((u8 *)rec, -0x300, -0x400, 0);
        ((StgMove *)rec)->rot = ((StgMove *)rec)->rot; /* no code on PS1 (the same copy in Stg_launch_from_second_point does emit code) */
    } else {
        rec->f08 = 2;
    }
}

s16 Math_compute_launch_pitch(s16 *, s16 *, s16, s16, s16);
void Stg_step_angle_away(StgRec *, s16, s16);
void Stg_step_angle_toward(StgRec *, s16, s16);
void Stg_retarget_angle_away(StgRec *, s16, s16);
void Stg_retarget_angle_toward(StgRec *, s16, s16);
/* Turn the stored pitch toward its target in steps of 0x20. When the watched
 * word changes, recalculate the target from the player position and speed;
 * retain the watched word for the next update. */
/* FAKEMATCH(D7, edited body): the +0x308 shooter pointer is held from entry for the prev_f80 store after the step calls; prev_f80 has no reader outside this function (m7-pitchtail1fix1, 2026-12-05; user PITCH-Q1 2026-12-07); functest st0a_Stg_track_player_pitch */
void Stg_track_player_pitch(StgRec *r) {
    StgShooter308 *shooter = &((StgShooterRec *)r)->shooter;
    /* The two angle arguments of the step calls, in call order: target (f368) then current (f328) in the unchanged branch,
     * the old pitch then the new target in the changed one. */
    s16 first, second;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (shooter->prev_f80 == r->f80) {
        u16 target = shooter->f368; /* the field's own type. NEEDED: u32 or s32 changes 5 lines. */

        if ((s16)target != (s16)shooter->f328) {
            second = shooter->f328 & 0xfff;
            first = target & 0xfff;
            if (first >= 0 && first < 0x800) {
                if (second >= 0x800 && second < 0xfff) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
            if (first >= 0x800 && first < 0xfff) {
                if (second >= 0 && second < 0x800) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
        }
    } else {
        first = shooter->f328 & 0xfff;
        pl->fC4 = pl->pos;
        second = shooter->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->launch_pos.values, ((PlWorkPosArr *)pl)->target_pos.values, shooter->f366, 0, 0xac) & 0xfff;
        shooter->f328 = second;
        if (first >= 0 && first < 0x800) {
            if (second >= 0x800 && second < 0xfff) {
                Stg_retarget_angle_away(r, first, second);
            } else {
                Stg_retarget_angle_toward(r, first, second);
            }
        }
        if (first >= 0x800 && first < 0xfff) {
            if (second >= 0 && second < 0x800) {
                Stg_retarget_angle_away(r, first, second);
            } else {
                Stg_retarget_angle_toward(r, first, second);
            }
        }
    }
    shooter->prev_f80 = r->f80;
}

/* Move the stored angle away from the target by 0x20 when their distance exceeds 0x20. */
void Stg_step_angle_away(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current - 0x20;
        } else {
            rec->f328 = current + 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* Step the stored angle toward the target by at most 0x20. */
void Stg_step_angle_toward(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current + 0x20;
        } else {
            rec->f328 = current - 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* d = |val - ref|; when d >= 0x21, f328 = val + 0x20 if ref < val, else val - 0x20. */
void Stg_retarget_angle_away(StgRec *rec, s16 val, s16 ref) {
    s32 d = val - ref;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (ref < val) {
            rec->f328 = val + 0x20;
        } else {
            rec->f328 = val - 0x20;
        }
    }
}

/* d = |val - ref|; when d >= 0x21, f328 = val - 0x20 if val > ref, else val + 0x20. */
void Stg_retarget_angle_toward(StgRec *rec, s16 val, s16 ref) {
    s32 d;

    d = val - ref;
    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (val > ref) {
            rec->f328 = val - 0x20;
        } else {
            rec->f328 = val + 0x20;
        }
    }
}

/* pos2 = pos, fix2 = fix, rot2 = rot; calls St0c_leash_obj_handlers[f08](hdr); Shadow_queue_actor(hdr, 0xC, 0x200, 0) when mask 2 of f00 is set; then Actor_anim_tick_b(hdr) when f0B is non-zero, else f0B++.
 * The leashed object's per-frame wrapper (entry of St0c_pool_20_kind_4E_subhandlers): runs its state table at f08 (slot 0 Stg_leash_obj_init). */
void Stg_leash_obj_run(ObjHdr *hdr) {
    ((StgMove *)hdr)->pos2 = ((StgMove *)hdr)->pos;
    ((StgMove *)hdr)->fix2 = ((StgMove *)hdr)->fix;
    ((StgMove *)hdr)->rot2 = ((StgMove *)hdr)->rot;
    PS1_FN(StgFn, St0c_leash_obj_handlers[((StgRec *)hdr)->f08])((StgRec *)hdr);
    if (((StgRec *)hdr)->f00 & 2) {
        Shadow_queue_actor((u8 *)hdr, 0xC, 0x200, 0);
    }
    if (((StgRec *)hdr)->f0B != 0) {
        Actor_anim_tick_b(hdr);
    } else {
        ((StgRec *)hdr)->f0B++;
    }
}

/* Starts the leash object at its ground-relative height and saves that position as home. */
void Stg_leash_obj_init(StgRec *rec) {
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

/* f56 = (f56 + f66) & 0xFFF; when --sub.f4 reaches 0: f08 = 3, f09 = 0. Then Stg_leash_obj_hover(rec).
 * Slot 1 of the leashed object's state table St0c_leash_obj_handlers: turns by f66 for the sub.f4 countdown, then slot 3 (Stg_leash_obj_return_home). */
void Stg_leash_obj_wander(StgRec *rec) {
    rec->f56 = ((u16)rec->f56 + (u16)rec->f66) & 0xFFF;
    if (--rec->sub.f4 == 0) {
        rec->f08 = 3;
        rec->f09 = 0;
    }
    Stg_leash_obj_hover(rec);
}

/* d = Math_distance_3s16_rec(&pos, the position at 0x364) >> 7, stored in the word at 0x350. Switch on f09:
 * case 0: when d >= f0D and f0D is non-zero, f09 = 1; otherwise reset (Stg_leash_obj_pick_wander(rec), f08 = 1, f09 = 0).
 * case 1: f56 = (f56 + Bearing_step_yaw(&pos, the position at 0x364, f56, f64)) & 0xFFF; when d (the word at 0x350) is (unsigned) below 2, reset the same way. Case 0 compares d with f0D unsigned too.
 * Then Stg_leash_obj_hover(rec).
 * Slot 3 of the leashed object's state table St0c_leash_obj_handlers: once it is f0D or more from home (+0x364) it turns back until it is there, then wanders again. */
void Stg_leash_obj_return_home(StgRec *rec) {
    s32 d;
    s32 thr;
    /* matching form: u8 `state` (as u32 or s32: 7 differing lines, 224 -> 220 B) */
    u8 state;

    d = Math_distance_3s16_rec((u8 *)&rec->pos, (u8 *)rec + 0x364 /* PS1-layout */) >> 7;
    STG_SET_HALF_PAIR_WORD(rec->f350, rec->f352, d);
    state = rec->f09;
    switch (state) {
    case 0:
        thr = rec->f0D;
        if (((u32)d >= (u32)thr) && (thr != 0)) {
            rec->f09 = state + 1;
            break;
        }
        goto reset_state;
    case 1:
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364), rec->f56, rec->f64)) & 0xFFF; /* PS1-layout */
        if ((u32)*(s32 *)((u8 *)rec + 0x350) >= 2U) { /* PS1-layout */
            break;
        }
reset_state:
        Stg_leash_obj_pick_wander(rec);
        rec->f08 = 1;
        rec->f09 = 0;
        break;
    }
    Stg_leash_obj_hover(rec);
}

/* State 2 of the leashed object's table (slot 0 Stg_leash_obj_init): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_leash_obj_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u16 St0c_ground_height_jitter[];

/* A stage object keeps near the ground height Record_height_probe returns for it: it moves by its own step (f44, f46), and when Map_test_point_outside says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g (the halfword-narrowed result): when y > g - 0x64, y = the ground plus a jitter
 * (a St0c_ground_height_jitter entry indexed by the scratchpad halfword at 0x2, masked with 7) less 0x64 and the step f46 is -0x10; when y < g - 0x190, y = the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added.
 * Called by Stg_leash_obj_wander and Stg_leash_obj_return_home: moves it by f44/f46 inside a height band over the ground; frees it once it leaves the area. */
void Stg_leash_obj_hover(StgRec *rec) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
    if (Map_test_point_outside(&rec->pos) != 0) {
        Pool_defer_class20_free((u8 *)rec);
        return;
    }
    ground = Record_height_probe((u8 *)rec);
    g = ground;
    jit = St0c_ground_height_jitter[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = rec->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        rec->pos.y = ground + (jit - lim);
        rec->vel_y = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        rec->pos.y = ground + (jit - lim);
        rec->vel_y = 0x10;
        return;
    }
    rec->pos.y = y + jit;
}

/* sub.f4 = (rand() & 0x7F) | 1; f46 = (rand() & 0xF) + 8; f66 = (rand() & 0xF) - 8.
 * Called by Stg_leash_obj_return_home: picks a random wander (count, rise step, turn step). */
void Stg_leash_obj_pick_wander(StgRec *rec) {
    rec->sub.f4 = (rand() & 0x7F) | 1;
    rec->vel_y = (rand() & 0xF) + 8;
    rec->f66 = (rand() & 0xF) - 8;
}

/* Per-frame entry of the dropping sprite object (entry 1 of the kind table St0c_pool_60_handlers): copies pos, fix and rot to pos2, fix2 and
 * rot2, then runs state f08 of St0c_sprite_drop_states (Stg_sprite_drop_init, Stg_sprite_drop_step, Stg_sprite_drop_end). */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St0c_sprite_drop_states[rec->f08])(rec);
}

/* The dropping sprite's record as Stg_sprite_drop_init and Stg_sprite_drop_step see it (a StgRec view with the PS1 offsets): after the sprite packet
 * header f88 and colour f8C, the packet's position (copied from pos by both), its texture bytes (both), the size (stored and passed
 * on by the init; the step reads it as the low half of f98) and a scroll counter (cleared by the init, stepped by the step). */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 drop_flags;
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 accel_x;
    STG_REC_04E_TO_064
    s16 f64;
    s16 f66;
    STG_REC_068_TO_090
    s16 sprite_x;   /* 0x90 */
    s16 sprite_y;   /* 0x92 */
    s16 sprite_z;   /* 0x94 */
    u8 tex_u;       /* 0x96 */
    u8 tex_v;       /* 0x97 */
    u16 size;       /* 0x98 */
    u16 scroll;     /* 0x9A */
} St0cDropRec;
PS1_LAYOUT(St0cDropRec, 0x9C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St0cDropRec, sprite_x) == 0x90, st0cdrop_off_sprite_x);
STATIC_ASSERT(STG_OFF(St0cDropRec, scroll) == 0x9A, st0cdrop_off_scroll);
#endif

/* Sets up the effect record that st05's Stg_sprite_drop_run steps from its table st05's D_80131CDC (state 0): mask 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St0c_sprite_drop_frame_u (flag 8 clear) / St0c_sprite_drop_mask8_frame_u with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St0c_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *rec) {
    u32 flags;

    rec->f00 |= 0x22;
    ((St0cDropRec *)rec)->scroll = 0;
    /* `rec->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = rec->f0F;
    if (!(flags & 1)) {
        ((St0cDropRec *)rec)->tex_u = 0x40;
        ((St0cDropRec *)rec)->tex_v = 0x80;
        if (!(rec->f0F & 0x10)) {
            rec->f8C = 0x2C808080;
        } else {
            rec->f8C = 0x2C6060C0;
        }
        rec->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((St0cDropRec *)rec)->tex_u = St0c_sprite_drop_frame_u[0];
            ((St0cDropRec *)rec)->tex_v = St0c_sprite_drop_frame_v[0];
        } else {
            ((St0cDropRec *)rec)->tex_u = St0c_sprite_drop_mask8_frame_u[0];
            ((St0cDropRec *)rec)->tex_v = St0c_sprite_drop_mask8_frame_v[0];
        }
        rec->f8C = 0x2C808080;
        rec->f88 = 0x3D48000E;
    }
    ((St0cDropRec *)rec)->sprite_x = rec->pos.x;
    ((St0cDropRec *)rec)->sprite_y = rec->pos.y;
    ((St0cDropRec *)rec)->sprite_z = rec->pos.z;
    if (!(rec->f0F & 2)) {
        ((St0cDropRec *)rec)->size = 0x20;
        if (!(rec->f0F & 0x10)) {
            rec->f0E = 4;
        } else {
            rec->f0E = 0x20;
        }
    } else {
        ((St0cDropRec *)rec)->size = 0x10;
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
    Nearobj_append_single((u8 *)&rec->pos, ((St0cDropRec *)rec)->size, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */,
                  *(s8 *)&rec->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)rec) != 0) {
        rec->f08 = 2;
    } else {
        rec->f08 = rec->f08 + 1;
    }
}

/* f0B counts down. When mask 1 of f0F is clear: the halfword at 0x9A = (it + 8) & 0x3F. Otherwise idx = (0xF0 - f0B) % 6, the bytes at 0x96 and 0x97 = St0c_sprite_drop_frame_u/D9[idx * 2] (St0c_sprite_drop_mask8_frame_u/E5 when mask 8 of f0F is set),
 * f8C = 0x2C808080, Shadow_queue_at_ground(&pos, 0x30, 0x200, 0).
 * While f0B is non-zero and pos.y < 0: f44, f46, f48 += f4C, f4E, f50; f1C, f20, f24 += f44, f46, f48 << 8; Math_round_fixed_to_s16(the words at 0x1C, &pos); the halfwords at 0x90, 0x92, 0x94 = pos x, y, z.
 * Otherwise f00 = 0 and Pool_defer_class60_free(rec).
 * When mask 0x02000000 of the word at 0xBC is set: that word = 0, f08++, return. Else Nearobj_append_single(&pos, f98, 0, 0xA000, f01, the record at 0xBC, f0E | 0x08000000, 0, 0x80); the word at 0xBC = 0;
 * r = Contact_probe_actor(rec), f08++ when r != 0; when mask 4 of f0F is clear, Stage_idx_damage_hit_mask(r, 0x28).
 * Slot 1 of the sprite drop's state table (by f08) St0c_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *rec) {
    s32 r;
    s32 idx;
    s32 cnt;
    u32 flags;

    cnt = rec->f0B - 1;
    rec->f0B = cnt;
    flags = rec->f0F;
    if (!(flags & 1)) {
        ((St0cDropRec *)rec)->scroll = (((St0cDropRec *)rec)->scroll + 8) & 0x3F;
    } else {
        idx = (0xF0 - (cnt & 0xFF)) % 6;
        if (!(flags & 8)) {
            ((St0cDropRec *)rec)->tex_u = St0c_sprite_drop_frame_u[idx * 2];
            ((St0cDropRec *)rec)->tex_v = St0c_sprite_drop_frame_v[idx * 2];
        } else {
            ((St0cDropRec *)rec)->tex_u = St0c_sprite_drop_mask8_frame_u[idx * 2];
            ((St0cDropRec *)rec)->tex_v = St0c_sprite_drop_mask8_frame_v[idx * 2];
        }
        rec->f8C = 0x2C808080;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);
    }
    if ((rec->f0B != 0) && (rec->pos.y < 0)) {
        /* Caching rec->vel_x: formlint 17 differing lines. */
        rec->vel_x = rec->vel_x + rec->accel_x;
        /* Caching rec->vel_y: formlint 16 differing lines. */
        rec->vel_y = rec->vel_y + rec->accel_y;
        /* Caching rec->vel_z: formlint 21 differing lines. */
        rec->vel_z = rec->vel_z + rec->f50;
        rec->f1C = rec->f1C + (s32)((u32)rec->vel_x << 8);
        rec->f20 = rec->f20 + (s32)((u32)rec->vel_y << 8);
        rec->f24 = rec->f24 + (s32)((u32)rec->vel_z << 8);
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        ((St0cDropRec *)rec)->sprite_x = rec->pos.x;
        ((St0cDropRec *)rec)->sprite_y = rec->pos.y;
        ((St0cDropRec *)rec)->sprite_z = rec->pos.z;
    } else {
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
    if (((StgRecWords *)rec)->wBC /* PS1-layout */ & 0x02000000) {
        STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
        rec->f08 = rec->f08 + 1;
        return;
    }
    Nearobj_append_single((u8 *)&rec->pos, (u16)rec->f98, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */, (s8)rec->f0E | 0x08000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    r = Contact_probe_actor((u8 *)rec);
    if (r != 0) {
        rec->f08 = rec->f08 + 1;
    }
    if (!(rec->f0F & 4)) {
        Stage_idx_damage_hit_mask(r, 0x28);
    }
}

/* fx = Pool_take_small_effect(); when it is non-NULL: Stg_sprite_drop_set_end_fx_kind7(rec, fx) if mask 1 of f0F is set, else Stg_sprite_drop_set_end_fx_kind3(rec, fx). f00 = 0 in every case; then Pool_defer_class60_free(rec).
 * Slot 2 of the sprite drop's state table (by f08) St0c_sprite_drop_states. */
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

/* fx->kind = 7, f2 = 0x80, f3 = 0x42, f38 = rec->pos. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *rec, StgFx *fx) {
    fx->flag = 7;
    fx->kind = 0x80;
    fx->f3 = 0x42;
    fx->pos = rec->pos;
}

/* fx->kind = 3, f2 = 0x83, f3 = 0, f1C = rec->pos.x, f1E = -1, f20 = rec->pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *rec, StgFx *fx) {
    fx->flag = 3;
    fx->kind = 0x83;
    fx->f3 = 0;
    fx->f1C = rec->pos.x;
    fx->f1E = -1;
    fx->f20 = rec->pos.z;
}

/* Calls St0c_route_and_facing_actor_subtypes[f3](rec). */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *rec = (StgFx *)h;
    PS1_FN(StgFxFn, St0c_route_and_facing_actor_subtypes[rec->f3])(rec);
}

/* The route block at 0xCC of the walker record (offsets from 0xCC; StgRec offsets in brackets), as st03's St03Route. */
typedef struct {
    u8 pad0[0x10];
    s32 dist;      /* 0x10 [0xDC], distance to the current route point (Stg_route_aim_point, Stg_route_walk_to_point) */
    s32 prev_dist; /* 0x14 [0xE0], dist of the previous step (Stg_route_aim_point, Stg_route_walk_to_point) */
    s16 heading;   /* 0x18 [0xE4] */
    s16 turn_angle;       /* 0x1A [0xE6] */
    s16 half_turn_angle;       /* 0x1C [0xE8] */
    s16 top_speed; /* 0x1E [0xEA], the speed f44 accelerates to (set by Stg_route_actor_init, read by Stg_route_walk_to_point) */
    u8 point;      /* 0x20 [0xEC], index into St0c_route_points (8 B each) */
    u8 pad21[0x4];
    u8 message_latched;        /* 0x25 [0xF1], StgSubCC f25: the message flag (cleared by Stg_route_actor_init, read by Stg_route_actor_step) */
    u8 message_index;        /* 0x26 [0xF2], StgSubCC f26: the message index (cleared by Stg_route_actor_init, read by Stg_route_actor_step) */
} St0cRoute;
PS1_LAYOUT(St0cRoute, 0x28);

/* The route actor's record as its handlers see it (a StgRec view with the PS1 offsets): the matrix at 0x8C that RotMatrixYXZ and ScaleMatrix
 * build (Stg_route_actor_run, Stg_route_actor_init), the position copy at 0xAC (the same two) and the route block at 0xCC. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 accel_x;
    STG_REC_04E_TO_064
    s16 f64;
    s16 f66;
    STG_REC_068_TO_08C
    MATRIX matrix;   /* 0x8C */
    StgPos pos_copy; /* 0xAC */
    u8 padB4[0x10];
    STG_REC_0C4_GENERIC
    St0cRoute route; /* 0xCC */
} St0cRouteRec;
PS1_LAYOUT(St0cRouteRec, 0xF4);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St0cRouteRec, matrix) == 0x8C, st0croute_off_matrix);
STATIC_ASSERT(STG_OFF(St0cRouteRec, route) == 0xCC, st0croute_off_route);
STATIC_ASSERT(STG_OFF(St0cRouteRec, route.point) == 0xEC, st0croute_off_point);
#endif

/* pos2 = pos, fix2 = fix, rot2 = rot; calls St0c_route_actor_handlers[f08](fx). RotMatrixYXZ(the rotation at 0x54, the matrix at 0x8C) and ScaleMatrix by (0x200, 0x200, 0x200); the position copy at 0xAC = pos.
 * When mask 1 of f00 is set: Hit_queue_test(fx, 1, -1, 0x01000008); when mask 2 is set: Shadow_queue_actor(fx, 0x104, 0x200, 1).
 * Kind 0 of the two-entry kind table St0c_route_and_facing_actor_subtypes (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *fx) {
    s32 scale[3];

    ((StgMove *)fx)->pos2 = ((StgMove *)fx)->pos;
    ((StgMove *)fx)->fix2 = ((StgMove *)fx)->fix;
    ((StgMove *)fx)->rot2 = ((StgMove *)fx)->rot;
    PS1_FN(StgFn, St0c_route_actor_handlers[((StgRec *)fx)->f08])((StgRec *)fx);
    RotMatrixYXZ((SVECTOR *)((u8 *)fx + 0x54) /* PS1-layout */, &((St0cRouteRec *)fx)->matrix);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St0cRouteRec *)fx)->matrix, (VECTOR *)scale);
    ((St0cRouteRec *)fx)->pos_copy = ((StgRec *)fx)->pos;
    if (((StgRec *)fx)->f00 & 1) {
        Hit_queue_test((u8 *)fx, 1, -1, 0x01000008);
    }
    if (((StgRec *)fx)->f00 & 2) {
        Shadow_queue_actor((u8 *)fx, 0x104, 0x200, 1);
    }
}

/* Init: the position at 0xAC = pos; f54 = f56 = f58 = 0; the words at 0x44, 0x48, 0x64 = 0; f70 = 0; the word at 0x74 = 0; f4C = 2; Table_lookup_entry_stage(rec, 0); the byte at 0xEC = 1; the halfword at 0xEA = 0x140.
 * RotMatrixYXZ + ScaleMatrix by 0x200 as in Stg_route_actor_run; f6E = 0x400; f78 = the address of St0c_route_and_facing_collision_bounds; f10 = the address of St0c_route_and_facing_reach_box; f08 = 1, f09 = 0; fB4 = 0x808080;
 * the byte at 0xEE = 0xF, the bytes at 0xEF..0xF2 = 0; then Stg_route_actor_step(rec).
 * Slot 0 of the route actor's four-entry f08 table St0c_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(StgRec *rec) {
    s32 scale[3];

    ((St0cRouteRec *)rec)->pos_copy = rec->pos;
    rec->rot_x = 0;
    rec->f56 = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_BYTE_QUAD(rec->f70, rec->f71, rec->f72, rec->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(rec->f74, rec->f75, rec->f76, rec->f77, 0, 0, 0, 0);
    rec->accel_x = 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    ((St0cRouteRec *)rec)->route.point = 1;
    ((St0cRouteRec *)rec)->route.top_speed = 0x140;
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x54) /* PS1-layout */, &((St0cRouteRec *)rec)->matrix);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St0cRouteRec *)rec)->matrix, (VECTOR *)scale);
    rec->f6E = 0x400;
    rec->f78 = (s32)PS1_A(St0c_route_and_facing_collision_bounds);
    rec->f10 = (s32)PS1_A(St0c_route_and_facing_reach_box);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->fB4 = 0x808080;
    *(u8 *)((u8 *)rec + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0xF0) = 0; /* PS1-layout */
    ((St0cRouteRec *)rec)->route.message_latched = 0;
    ((St0cRouteRec *)rec)->route.message_index = 0;
    Stg_route_actor_step(rec);
}

/* Everything below runs only when f0C is 0: Stg_route_actor_check_links(rec); St0c_route_actor_mode_handlers[f09](rec). When the byte fF0 is 0, the player's life (PL_WORK 0x6E) is below fB0 / 2 and mask 0x08000000 of D_80098A58 is clear: Moji_start_stage_message(0, 0x15), fF0 = 1.
 * With sub = the record at 0xCC: when sub f25 is non-zero and the player's f71 >= 0, sub f25 = 0. When the player's f71 < 0, sub f25 is 0 and the mask is clear: Moji_start_stage_message(0, St0c_route_actor_message_ids[sub f26]), sub f25 = 1, sub f26++ unless it was 2.
 * When the player's f184 is this record: f184 = 0; and with the mask clear: the player's fBD |= 0x40, Actor_end_check(player), Moji_start_stage_message(0, 0x13), f08 = 3, f09 = 0.
 * Slot 1 of the route actor's f08 table St0c_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    /* matching form: u8 `cnt` (as u32 or s32: 4 differing lines, 456 -> 452 B) */
    u8 cnt;

    if (rec->f0C == 0) {
        Stg_route_actor_check_links(rec);
        PS1_FN(StgFn, St0c_route_actor_mode_handlers[rec->f09])(rec);
        if ((u8)rec->fF0 == 0 && pl->life < pl->life_max / 2 && !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x15);
            *(u8 *)&rec->fF0 = 1;
        }
        if (sub->message_latched != 0) {
            /* matching form: `pl->f71` read twice (cached in a local: 11 differing lines, 456 -> 444 B) */
            if (pl->f71 >= 0) {
                sub->message_latched = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->message_latched == 0 && !(D_80098A58 & 0x08000000)) {
                /* matching form: `sub->f26` read twice (cached in a local: 57 differing lines, 456 -> 472 B) */
                Moji_start_stage_message(0, St0c_route_actor_message_ids[sub->message_index]);
                cnt = sub->message_index;
                sub->message_latched = 1;
                if (cnt != 2) {
                    sub->message_index = cnt + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(rec)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                Actor_end_check((u8 *)pl);
                Moji_start_stage_message(0, 0x13);
                rec->f08 = 3;
                rec->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0c_defer_record_10C_free_9648(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The same function as st05's Stg_route_actor_request_stage_change (identical asm: tools/families.py). */
void Stg_route_actor_request_stage_change(StgRec *rec) {
    if (!(D_80098A58 & 0x08000000)) {
        if (rec->f09 == 0) {
            Fade_start_task(0xA);
            rec->f09 = rec->f09 + 1;
            return;
        }
        if (rec->f09 == 1) {
            D_800C356C = 1;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356D[0] = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            rec->f09 = rec->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (Fade_timer == 0)) {
            D_800C356C += 1;
            Actor_work_clear(Player_work);
        }
    }
}

/* idx = the byte at 0xEC. f56 = Bearing_between_svec(the position at 0x14, St0c_route_points + idx * 8) & 0xFFF; f09 = 1; the words at 0xDC and 0xE0 = Math_distance_3s16_rec(St0c_route_points + idx * 8 - 8, St0c_route_points + idx * 8).
 * Slot 0 of the route actor's mode table St0c_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *rec) {
    s32 off;
    s32 d;

    rec->f56 = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(St0c_route_points + ((St0cRouteRec *)rec)->route.point * 8)) & 0xFFF;
    rec->f09 = 1;
    off = ((St0cRouteRec *)rec)->route.point * 8;
    d = Math_distance_3s16_rec(St0c_route_points + off - 8, St0c_route_points + off);
    ((St0cRouteRec *)rec)->route.dist = d;
    ((St0cRouteRec *)rec)->route.prev_dist = d;
}

/* idx = the byte at 0xEC. When f44 differs from the halfword at 0xEA, f44 += f4C (once per call, not a loop). Actor_move_by_heading(rec, f44, 0, 0); Stg_route_actor_hit_on_contact(rec). The word at 0xE0 = the word at 0xDC; the word at 0xDC = Math_distance_3s16_rec(the position at 0x14, St0c_route_points + idx * 8).
 * When the new word at 0xDC is larger than the word at 0xE0: idx++; at idx == 0xD: f09 = 3, f4C = 0x200, Sound_queue_command_at(0x180, the position at 0x14), return.
 * Still only when the new word at 0xDC is larger than the word at 0xE0, and the incremented idx is not 0xD: f09 = 2; the halfword at 0xE4 = Bearing_between_svec(the position at 0x14, St0c_route_points + idx * 8) & 0xFFF; the halfword at 0xE6 = |f56 - that| & 0xFFF, replaced by 0x1000 - it when it is 0x800 or more; the halfword at 0xE8 = the halfword at 0xE6 / 2. When the new word at 0xDC is not larger, none of these (f09, idx, the halfwords at 0xE4 to 0xE8) change.
 * Slot 1 of the route actor's mode table St0c_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *rec) {
    s32 ang;
    s16 f44v; /* NEEDED: widening differs by 12 lines, 352 -> 352 B. */
    s32 diff;
    s32 d;
    s32 delta;
    u8 *p;
    u8 idx; /* NEEDED: widening differs by 6 lines, 352 -> 348 B. */

    f44v = rec->vel_x;
    if (f44v != ((St0cRouteRec *)rec)->route.top_speed) {
        rec->vel_x = f44v + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, (s32) rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact(rec);
    p = (u8 *)&rec->pos;
    ((St0cRouteRec *)rec)->route.prev_dist = ((St0cRouteRec *)rec)->route.dist;
    d = Math_distance_3s16_rec(p, St0c_route_points + ((St0cRouteRec *)rec)->route.point * 8);
    ((St0cRouteRec *)rec)->route.dist = d;
    if (((St0cRouteRec *)rec)->route.prev_dist < d) {
        idx = ((St0cRouteRec *)rec)->route.point + 1;
        ((St0cRouteRec *)rec)->route.point = idx;
        if (idx == 0xD) {
            rec->f09 = 3;
            rec->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) p);
            return;
        }
        rec->f09 = 2;
        ang = Bearing_between_svec((SVECTOR *) p, (SVECTOR *) (St0c_route_points + ((St0cRouteRec *)rec)->route.point * 8)) & 0xFFF;
        ((St0cRouteRec *)rec)->route.heading = ang;
        delta = rec->f56 - ang;
        diff = (delta < 0 ? -delta : delta) & 0xFFF;
        ((St0cRouteRec *)rec)->route.turn_angle = diff;
        if (diff >= 0x800) {
            ((St0cRouteRec *)rec)->route.turn_angle = 0x1000 - diff;
        }
        ((St0cRouteRec *)rec)->route.half_turn_angle = (((St0cRouteRec *)rec)->route.turn_angle / 2);
    }
}

/* Stg_route_turn_step (proposed): turns the route walker toward its next point, runs its arrival and contact handlers,
 * adjusts its speed, then refreshes the route heading from the current position. */
void Stg_route_point_event(StgRec *rec);

void Stg_route_turn_advance(StgRec *rec) {
    St0cRoute *route = &((St0cRouteRec *)rec)->route;
    s32 diff;

    diff = rec->f56 - route->heading;
    if (abs(diff) >= 0x800) {
        if (route->heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        }
    } else if (route->heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (rec->f56 <= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (rec->f56 >= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    /* NEEDED (formlint): caching the f4C speed step across the two branches changes 7 lines, 424 to 420 bytes. */
    if (route->turn_angle > route->half_turn_angle) {
        rec->vel_x = rec->vel_x - rec->accel_x;
    } else {
        rec->vel_x = rec->vel_x + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact(rec);
    route->heading = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(St0c_route_points + route->point * 8)) & 0xFFF;
}
