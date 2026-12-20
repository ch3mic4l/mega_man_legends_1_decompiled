/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (2,000+ lines of code). */
#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "gte.h"
#include "psyq/libgpu.h"
#include "bearing.h"
#include "ovl/st1d_decls.h"
#include "stage_id.h"
/* Entry 3 of the +0x328 actor's f09 table (st1d St1d_actor_mode_handlers; Stg_bounce_update is entry 5): winds up (sound 0xB4, 0x2D frames or
 * f0D), then charges, turning toward the player (Bearing_step_yaw) and moving 0x300 per frame on the ground. A hit (+0x33C mask
 * 0x02000000) sends it to f09 6, a ledge to f09 8; when the charge runs out it recovers for 0xA frames and sets group flag 1. */
void Stg_actor_charge_at_player(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 a;
    s32 b;
    s32 h;
    s32 step;
    u16 t;

    if (s->f14 & 0x02000000) {
        s->f08 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        rec->f64 = 0;
        s->f04 = 5;
        s->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[s->f06 * 16 + 0xA];
    case 1:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            rec->state = 2;
            s->f04 = 5;
        } else {
            return;
        }
    case 2:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) <= 0) {
            rec->state = 3;
            Sound_queue_command_at(0xB4, &rec->pos);
            if (s->f00 & 0x20) {
                s->f04 = rec->f0D;
                s->f00 &= 0xFFDF;
            } else {
                s->f04 = 0x2D;
            }
        }
        return;
    case 3:
        if (s->f04 < 4) {
            rec->state = 4;
            rec->f64 = 0x100;
        }
    case 4:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            rec->state = 5;
            rec->anim_id = rec->anim_id + 1;
            s->f04 = 0xA;
            s->f08 = 0;
        } else {
            if (s->f14 & 0x02000000) {
                rec->f09 = 6;
                ((StgStateHw *)rec)->state_f0B = 0;
                return;
            }
            step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, rec->f64);
            s->f44 = step;
            rec->f56 = (rec->f56 + step) & 0xFFF;
            Actor_move_by_heading((u8 *)rec, 0x300, 0, 0);
            s->f48 = Contact_move_actor((u8 *)rec);
            h = Record_height_probe((u8 *)rec);
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix.y = (u32)h << 16;
            a = ((StgMove *)rec)->pos.y;
            b = ((StgMove *)rec)->pos2.y;
            if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
                rec->f09 = 8;
                ((StgStateHw *)rec)->state_f0B = 0;
                rec->f03 |= 0x40;
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                s->f04 = -1;
            }
            if (s->f48 & 0xF00) {
                s->f04 = -1;
            }
            return;
        }
    case 5:
        if (rec->f03 & 0x20) {
            Pool_defer_class20_free((u8 *)rec);
        }
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            s->f34 = 0x1E;
            s->f00 |= 1;
        }
        return;
    }
}

/* Entry 4 of the +0x328 actor's f09 table (st1d St1d_actor_mode_handlers): steps back (sound 0xB1, Actor_move_by_heading -0x70) on the ground, pauses,
 * fires a shot (Stg_actor_spawn_shot, the class 0x60 pool) while recoiling, then steps forward (0xE0) and sets group flag 1 with the
 * halfword +0x35C from the kind's descriptor row (byte 0xC). */
void Stg_actor_back_off_and_fire(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 a;
    s32 b;
    s32 h;
    u16 t;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x15;
        s->f04 = 0xD;
        s->f08 = 0;
        Sound_queue_command_at(0xB1, &((StgMove *)rec)->pos);
    case 1:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            rec->state = 2;
            if (s->f06 != 0) {
                s->f04 = 0;
            } else {
                s->f04 = 0x10;
            }
        } else {
            /* The step is written out in each arm (cc1 cross-jumps the shared part); one shared copy or a goto changes the layout. */
            Actor_move_by_heading((u8 *)rec, -0x70, 0, 0);
            Contact_move_actor((u8 *)rec);
            h = Record_height_probe((u8 *)rec);
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix.y = (u32)h << 16;
            a = ((StgMove *)rec)->pos.y;
            b = ((StgMove *)rec)->pos2.y;
            if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            }
            return;
        }
    case 2:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) <= 0) {
            rec->state = 3;
            rec->anim_id = rec->anim_id + 1;
            s->f04 = 0xB;
            Stg_actor_spawn_shot(rec);
        }
        return;
    case 3:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s16)t < 0) {
            rec->state = 4;
            s->f04 = 6;
        } else {
            /* the step again, written out per arm (see phase 1) */
            Actor_move_by_heading((u8 *)rec, -(s16)t * 0x20, 0, 0);
            Contact_move_actor((u8 *)rec);
            h = Record_height_probe((u8 *)rec);
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix.y = (u32)h << 16;
            a = ((StgMove *)rec)->pos.y;
            b = ((StgMove *)rec)->pos2.y;
            if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            }
            return;
        }
    case 4:
        t = (u16)s->f04 - 1;
        s->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            b = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[s->f06 * 16 + 0xC]; /* PS1-layout: a byte of an entry of the D_80098844 table: no record type */
            s->f00 |= 1;
            s->f34 = b;
            return;
        }
        /* the step again, written out per arm (see phase 1) */
        Actor_move_by_heading((u8 *)rec, 0xE0, 0, 0);
        Contact_move_actor((u8 *)rec);
        h = Record_height_probe((u8 *)rec);
        ((StgMove *)rec)->pos.y = h;
        ((StgMove *)rec)->fix.y = (u32)h << 16;
        a = ((StgMove *)rec)->pos.y;
        b = ((StgMove *)rec)->pos2.y;
        if ((a - b >= 0 ? a - b : b - a) > 0x20 /* abs() spelled out: a local d with -d compiles to negu */) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        return;
    }
}

/* A bouncing stage object (group at +0x328): phase 0 aims the speeds +0x44 / +0x48 along the turn +0x56 and
 * arms a 0x73-frame counter; phase 1 moves it under gravity once the counter is below 0x64 and bounces the
 * speeds off Contact_move_actor's wall hits (0x100/0x200 x, 0x400/0x800 z, sound 0xDE); when the counter runs
 * out, or on group flag bit 25, phase 2 waits two frames and retires it (flags 0x41). Same body as st00's Stg_bounce_update
 * (tested by src/pc/functest/st00_Stg_bounce_update.c). */
void Stg_bounce_update(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 hit;
    s32 hit_x;
    s32 hit_z;
    s32 count;
    s32 y_before;

    if (grp->f14 & 0x02000000) {
        grp->f08 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        rec->vel_x = (u32)-rsin(rec->f56) >> 7;
        rec->vel_y = 0x20;
        rec->accel_y = 0x10;
        rec->vel_z = (u32)-rcos(rec->f56) >> 7;
        grp->f04 = 0x73;
        grp->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[grp->f06 * 16 + 0xA];
        grp->f00 &= 0xFFF7;
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB5, &rec->pos);
        }
        grp->f04 -= 1;
        count = grp->f04;
        if (count < 0 || (grp->f14 & 0x02000000)) {
            grp->f08 = 0;
            rec->state = 2;
            grp->f04 = 2;
            goto phase2;
        }
        if (rec->f6E <= 0) {
            grp->f00 |= 1;
            break;
        }
        if (count < 0x64) {
            y_before = rec->pos.y;
            rec->f1C = (s32)((u32)rec->f1C + ((u32)rec->vel_x << 16)); /* unsigned word arithmetic: the speeds are signed and the position may wrap */
            if (y_before != Record_height_probe((u8 *)rec)) {
                rec->f20 = rec->f20 + ((u32)rec->vel_y << 16);
                rec->vel_y = (u16)rec->vel_y + rec->accel_y;
            } else {
                rec->vel_y = 0x20;
            }
            rec->f24 = rec->f24 + ((u32)rec->vel_z << 16);
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* the callee reads fix[0..2] and writes pos[0..2] */
        }
        hit = Contact_move_actor((u8 *)rec);
        grp->f48 = hit;
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            Sound_queue_command_at(0xDE, &rec->pos);
        }
        hit_x = grp->f48; /* one lw for the 0x100/0x200 tests, reread for 0x400/0x800 */
        if (hit_x & 0x100) {
            rec->vel_x = -(rec->vel_x < 0 ? -rec->vel_x : rec->vel_x);
        } else if (hit_x & 0x200) {
            rec->vel_x = rec->vel_x < 0 ? -rec->vel_x : rec->vel_x;
        }
        hit_z = grp->f48;
        if (hit_z & 0x400) {
            rec->vel_z = -(rec->vel_z < 0 ? -rec->vel_z : rec->vel_z);
        } else if (hit_z & 0x800) {
            rec->vel_z = rec->vel_z < 0 ? -rec->vel_z : rec->vel_z;
        }
        break;
    case 2:
    phase2:
        grp->f04 -= 1;
        if (grp->f04 < 0) {
            rec->f6E = 0;
            grp->f38 = 0;
            grp->f00 |= 0x41;
        }
        break;
    }
}

/* Mode 6 of the hopping +0x328 actor (entry 6 of its f09 table st1d St1d_actor_mode_handlers): a straight drop. The group counter +0x32C runs
 * from 0xA down; while it is >= 0 the vertical speed f46 = 0xA - counter (1 up to 0xA), then it stays. Each frame moves the
 * record by (0, f46 << 7, 0) (Actor_move_by_heading; f46 > 0 is down, negative Y is up). Once the counter is negative and
 * Contact_move_actor reports the floor (mask 0x1000) it sets group flag 1, the wrapper's "mode done". The charge and the take-hit handler pick it. */
void Stg_actor_drop_to_floor(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    u16 count;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 6;
        rec->f32C = 0xA;
        rec->f330 = 0;
        /* fallthrough */
    case 1:
        count = (u16)grp->f04 - 1;
        grp->f04 = count;
        if ((s16)count < 0) {
            rec->state = 2;
        } else {
            rec->vel_y = 0xA - count;
        }
        /* fallthrough */
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, (u32)rec->vel_y << 7, 0);
        if ((Contact_move_actor((u8 *)rec) & 0x1000) && (s16)(u16)grp->f04 < 0) {
            grp->f00 |= 1;
        }
        return;
    }
}

/* Mode 7 of the hopping +0x328 actor (entry 7 of its f09 table st1d St1d_actor_mode_handlers): five hops backward over the byte table St1d_backward_hop_steps. Each
 * frame moves by (f44 * 16, f46 * 16, 0) along the heading (Actor_move_by_heading) with f44 = -0x10 and f46 = (St1d_backward_hop_steps[f0B + 1] - counter) * 8,
 * negative (up, negative Y is up) early in the hop and positive late. On the floor (Contact_move_actor mask 0x1000, sound 0xDE) f0B steps
 * by 2 to the next hop; a wall (mask 0xF00) zeroes f44. After the fifth (f0B >= 0xA): group flag 1 when f6E <= 0, else 0x12 frames
 * turning toward the player (Bearing_step_yaw, limit 0x80), then group flags 9. The take-hit handler picks 7 or 8 by the bearing to the point at +0x344. */
void Stg_actor_hops_back(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s32 step;
    s32 hit;
    s32 count;
    s32 flags;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        rec->vel_x = -0x10;
        *(s16 *)(grp + 4) = St1d_backward_hop_steps[0]; /* PS1-layout */
        flags = *(u16 *)grp;
        *(s16 *)(grp + 8) = 0; /* PS1-layout */
        *(u16 *)grp = flags & 0xFFF7;
        if (rec->f6E <= 0) {
            *(u16 *)grp = flags & 0xFFF3;
        }
    case 1:
        if (*(s16 *)(grp + 4) < 0) { /* PS1-layout */
            rec->state = 2;
        }
    case 2:
        count = *(u16 *)(grp + 4) - 1; /* PS1-layout */
        *(s16 *)(grp + 4) = count; /* PS1-layout */
        step = Subcity_back_hop_vertical_steps[rec->f0B] - count;
        rec->vel_y = step * 8;
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 16, rec->vel_y * 16, 0);
        hit = Contact_move_actor((u8 *)rec);
        *(s32 *)(grp + 0x48) = hit; /* PS1-layout */
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->vel_x = 0;
        }
        if (*(s32 *)(grp + 0x48) & 0x1000) { /* PS1-layout */
            Sound_queue_command_at(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->vel_x = -0x10;
                rec->anim_id += 1;
                *(s16 *)(grp + 4) = St1d_backward_hop_steps[rec->f0B]; /* PS1-layout */
                *(u16 *)grp |= 8;
            } else if (rec->f6E <= 0) {
                *(u16 *)grp |= 1;
            } else {
                rec->state = 3;
                rec->anim_id = 0x11;
                *(s16 *)(grp + 4) = 0x12; /* PS1-layout */
            }
        }
        break;
    case 3:
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            *(u16 *)grp |= 9;
            return;
        }
        *(s16 *)(grp + 0x44) = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80); /* PS1-layout */
        rec->f56 = (rec->f56 + *(s16 *)(grp + 0x44)) & 0xFFF; /* PS1-layout */
        break;
    }
}

/* Mode 8 of the hopping +0x328 actor (entry 8 of its f09 table st1d St1d_actor_mode_handlers): five hops forward, as Stg_actor_hops_back but with
 * f44 = 0x10 over the byte table Subcity_forward_hop_steps, or f44 = 8 over St1d_slow_forward_hop_steps (plus f32A = 7 and f330 from byte 0xB of the kind row) when f03 has
 * mask 0x40 (an init start 0x20 lower, pos.y += 0x20; also set by a charge on a height step). Each hop's f46 = (steps[f0B + 1] - counter) * 8 runs from up to down (negative Y
 * is up); the floor (Contact_move_actor mask 0x1000, sound 0xDE) takes the next hop, a wall (mask 0xF00) zeroes f44. After the fifth:
 * group flag 1 when f6E <= 0, else 0x12 frames turning toward the player (Bearing_step_yaw, limit 0x80), then group flags 9. */
void Stg_actor_hops_forward(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 step;
    s32 hit;
    s32 count;
    u8 *steps;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xC;
        rec->f330 = 0;
        grp->f00 &= 0xFFF7;
        if (rec->f03 & 0x40) {
            rec->vel_x = 8;
            steps = St1d_slow_forward_hop_steps;
            grp->f3C = PS1_A(steps);
            rec->f32C = *steps;
            rec->f32A = 7;
            rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 0xB];
        } else {
            rec->vel_x = 0x10;
            grp->f3C = PS1_A(Subcity_forward_hop_steps);
            rec->f32C = Subcity_forward_hop_steps[0];
        }
        if (rec->f6E <= 0) {
            grp->f00 &= 0xFFFB;
        }
    case 1:
        if (grp->f04 < 0) { /* NEEDED: grp->f04 read again in case 2, not cached: a local gives 33 differing lines (716 -> 720 B) */
            rec->state = 2;
        }
    case 2:
        count = (u16)grp->f04 - 1;
        grp->f04 = count;
        step = PS1_P(u8, grp->f3C)[rec->f0B + 1] - count;
        rec->vel_y = step * 8;
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 16, rec->vel_y * 16, 0);
        hit = Contact_move_actor((u8 *)rec);
        grp->f48 = hit;
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->vel_x = 0;
        }
        if (grp->f48 & 0x1000) {
            Sound_queue_command_at(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->anim_id += 1;
                if (rec->f03 & 0x40) {
                    rec->vel_x = 8;
                } else {
                    rec->vel_x = 0x10;
                }
                grp->f04 = PS1_P(u8, grp->f3C)[rec->f0B];
                grp->f00 |= 8;
            } else if (rec->f6E <= 0) {
                grp->f00 |= 1;
            } else {
                rec->state = 3;
                rec->anim_id = 0x11;
                grp->f04 = 0x12;
            }
        }
        break;
    case 3:
        rec->f32C -= 1;
        if ((s16)rec->f32C < 0) {
            grp->f00 |= 9;
            return;
        }
        rec->f36C = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);
        rec->f56 = (rec->f56 + rec->f36C) & 0xFFF;
        break;
    }
}

/* Mode 9 of the hopping +0x328 actor (entry 9 of its f09 table st1d St1d_actor_mode_handlers): walks at the player and picks the attack. Every frame
 * f36E = the player-to-actor bearing less the player's yaw (Bearing_between_svec, D_800B5206). Mode 3 (Stg_actor_charge_at_player) when
 * f80 > 0x480000 with group flag 0x10. Else turns toward the player (limit 0x20) and walks 0x34 on the ground (sound 0xB0 when
 * fA6 == 1); a height step over 0x20 (position restored) or a wall (Contact_move_actor mask 0xF00) gives mode 1 with f0E = 4. Then
 * mode 0xA when the countdown +0x35E is 0 and f80 <= 0x11FFF, or mode 4 (Stg_actor_back_off_and_fire) when the countdown +0x35C
 * is 0, f80 <= 0x11FFFF, the turn step is under 0x10 and ((f36E + 0x400) & 0xFFF) < 0x800 (f36E in the wrapped half-open
 * interval [-0x400, 0x400): -0x400 is in, +0x400 is out); else group flag 1 when flag 0x10 is clear. */
void Stg_actor_approach_pick_attack(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 step;
    s32 height;
    u32 flags;
    s32 y;

    STG_SET_BYTE_PAIR_HALF(rec->f36E, rec->f36F, Bearing_between_svec((SVECTOR *)Player_work_pos, (SVECTOR *)&rec->pos) - *(u16 *)D_800B5206); /* the heading halfword over f36E and f36F */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f32C = 0x5A;
        rec->f330 = 0;
    case 1:
        if ((u32)rec->f80 > 0x480000 && (grp->f00 & 0x10)) {
            rec->f09 = 3;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            return;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x20);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        grp->f48 = Contact_move_actor((u8 *)rec);
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB0, &rec->pos);
        }
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            goto restart;
        }
        if (grp->f48 & 0xF00) {
restart:
            rec->f09 = 1;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            rec->f0E = 4;
            return;
        }
        if (grp->f36 == 0 && (u32)rec->f80 <= 0x11FFF) {
            rec->f09 = 0xA;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            grp->f00 = grp->f00 & 0xFFFE;
            return;
        }
        if (grp->f34 == 0 && (u32)rec->f80 <= 0x11FFFF) {
            s32 t = grp->f44;

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((grp->f46 + 0x400) & 0xFFF) < 0x800) {
                    rec->f09 = 4;
                    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
                    return;
                }
            }
        }
        flags = grp->f00;
        if (!(flags & 0x10)) {
            grp->f00 = flags | 1;
        }
        break;
    }
}

/* Mode 0xA of the hopping +0x328 actor (entry 10 of its f09 table st1d St1d_actor_mode_handlers): a timed walk at the player, picked by
 * Stg_actor_approach_pick_attack when the halfword +0x35E is 0 and f80 <= 0x11FFF. State 0 sets the counter +0x32C = 0x2D and
 * f330 from byte 0xA of the kind row (D_80098844). Each frame: sound 0xB5 when fA6 == 1, counter - 1 (when it is <= 0: +0x35E = 0x2D
 * and group flag 1, the wrapper's "mode done"), a turn toward the player (Bearing_step_yaw, limit 0x20) and a walk of 0x34 on the
 * ground; a height change of 0x21 or more restores the position. */
void Stg_actor_walk_at_player_timed(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s16 step;
    s32 height;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        rec->f32C = 0x2D;
        rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 0xA];
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB5, &rec->pos);
        }
        grp->f04 -= 1;
        if ((s16)(u16)grp->f04 <= 0) {
            grp->f36 = 0x2D;
            grp->f00 |= 1;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x20);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        grp->f48 = Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        break;
    }
}

/* The turn pick of an actor slot (group at +0x328): the low nibble of the group halfword +0x32A is looked up in the running sum of the four byte limits St1d_turn_choice_weights (6, 4, 4, 2);
 * the index of the first sum it does not exceed (4 if none) sets the heading step +0x66 (0, +0x10, -0x10 for 0, 1, 2) with f09 = 2, or f09 = 0 for 3 and 4; clears +0xA. Returns 1.
 * The same function as st00's Stg_turn_pick_weighted (identical asm: tools/families.py). */
s32 Stg_turn_pick_weighted(StgRec *rec) {
    s16 sum = 0; /* a halfword: the asm sign-extends the sum after each add (shift-left / shift-right-arithmetic by 16); formlint: s32 gives 9 differing lines, 204 -> 192 B */
    s16 i = 0; /* a halfword, the same sign-extensions after each step and before each index (formlint: s32 gives 18 differing lines, 204 -> 176 B) */
    s32 nib = rec->f32A & 0xF;

    for (; i < 4; i++) {
        sum += St1d_turn_choice_weights[i];
        if (nib < sum) {
            break;
        }
    }
    rec->f09 = 2;
    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
    switch (i) {
    case 0:
        rec->f66 = 0;
        break;
    case 1:
        rec->f66 = 0x10;
        break;
    case 2:
        rec->f66 = -0x10;
        break;
    default:
        rec->f09 = 0;
        break;
    }
    return 1;
}

/* The shot of the hopping +0x328 actor, fired by Stg_actor_back_off_and_fire: takes an object from Pool_take_class60_actor (its address in
 * the word +0x374; nothing more when it is NULL), sets its byte 0 = 1 and, by the kind field f32E: when f32E == 0 bytes 2/3 = 6/0, its
 * fix Y = f20 - 0x3C0000 (0x3C above the actor, negative Y is up), +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else 9/3 and
 * f20 - 0x500000 (0x50 above). It copies the actor's fix X/Z and heading f56 into the object, then calls Math_round_fixed_to_s16 on it and
 * Position_add_rotated_offset with its heading and 0x6E0 (the launch; what 0x6E0 measures is not read here). */
void Stg_actor_spawn_shot(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-rec at +0x328, viewed as StgGrp328 */
    u8 *shot = Pool_take_class60_actor();

    ((StgRecWords *)rec)->w374 = PS1_A(shot); /* PS1-layout: f374 as u32 */
    if (shot != 0) {
        PS1_P(ObjHdr, ((StgRecWords *)rec)->w374)->flag = 1; /* PS1-layout: f374 as u32 */
        if ((s16)rec->f32E == 0) {
            PS1_P(ObjHdr, ((StgRecWords *)rec)->w374)->kind = 6; /* PS1-layout: f374 as u32 */
            PS1_P(u8, ((StgRecWords *)rec)->w374)[3] = 0; /* PS1-layout: f374 as u32 */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0x20) = (s32)rec->f20 + 0xFFC40000; /* PS1-layout: a word over f374 and f376 */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0x9C) = 0x20; /* PS1-layout: f374 as u32 */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0xA0) = 0x10; /* PS1-layout: f374 as u32 */
            Sound_queue_command_at(0xB2, &rec->pos);
        } else {
            PS1_P(ObjHdr, ((StgRecWords *)rec)->w374)->kind = 9; /* PS1-layout: f374 as u32 */
            PS1_P(u8, ((StgRecWords *)rec)->w374)[3] = 3; /* PS1-layout: f374 as u32 */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0x20) = (s32)rec->f20 + 0xFFB00000; /* PS1-layout: a word over f374 and f376 */
        }
        *(s32 *)(PS1_P(u8, (u32)grp->f4C) + 0x1C) = rec->f1C;
        *(s32 *)(PS1_P(u8, (u32)grp->f4C) + 0x24) = (s32)rec->f24;
        *(u16 *)(PS1_P(u8, (u32)grp->f4C) + 0x64) = rec->f56;
        Math_round_fixed_to_s16(((StgMotionArr *)PS1_P(u8, (u32)grp->f4C))->fix.values, ((StgMotionArr *)PS1_P(u8, (u32)grp->f4C))->pos.values);
        Position_add_rotated_offset((s16 *)(PS1_P(u8, (u32)grp->f4C) + 0x14), (s32 *)(PS1_P(u8, (u32)grp->f4C) + 0x1C),
                      *(s16 *)(PS1_P(u8, (u32)grp->f4C) + 0x64), 0x6E0, 0, 0);
    }
}

/* The take-hit step of the hopping +0x328 actor, run by its per-frame wrapper while group flag 2 is set; returns 1. The word +0x33C
 * holds the hit: amount = its low 24 bits (nothing when 0), any of mask 0x38000000 = it hurts (else only sound 0xA3). A hurting hit
 * keeps the old HP f6E in fB2 and takes the amount off f6E; when f6E <= 0 group flag 2 clears, flags 0x48 set and the amount becomes
 * byte 9 of the kind row. With group flag 8 the amount adds up in +0x332: under that byte (and mask 0x20000000 clear) sound 0xA0
 * (f09 = 6 when f32E == 0), else unless f09 == 5 sound 0xA2 and the knock-back: f09 = 7 or 8 and f56 from the bearing to the point
 * +0x344 (Stg_actor_hops_back / _forward), +0x332 cleared. Then the flash colour f15E = 0x7FFF and f03 mask 0x40 clears. */
s32 Stg_actor_take_hit(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    u32 hit = rec->f33C;
    s32 amount = hit & PSX_TAG_ADDR_MASK;
    u32 total;
    s32 sound;

    if (amount != 0) {
        if (hit & 0x38000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= amount;
            if ((s16)(u16)rec->f6E <= 0) {
                /* NEEDED (formlint): grp->f00 is read here and again in the test below; one local of its type for both reads changes 20 lines (708 -> 700 B). */
                grp->f00 = (grp->f00 & 0xFFFD) | 0x48;
                amount = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 9];
            }
            if (grp->f00 & 8) {
                total = (u16)rec->f332 + amount;
                rec->f332 = total;
                if (!(rec->f33C & 0x20000000)
                    && (s16)total < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 9]) {
                    if ((s16)rec->f32E == 0) {
                        if (rec->f09 != 6) {
                            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: amount halfword over state and f0B */
                        }
                        rec->f09 = 6;
                    }
                    goto call_a0;
                }
                if (rec->f09 == 5) {
                    goto call_a0;
                }
                Sound_queue_command_at(0xA2, &rec->pos);
                if (grp->f22 & 1) {
                    grp->f44 = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)grp + 0x1C) /* PS1-layout: the address of +0x1C of the sub-record at +0x328 passed to Bearing_between_svec as amount byte pointer */);
                    if ((((rec->f56 - grp->f44) + 0x400) & 0xFFF) < 0x800) {
                        rec->f09 = 7;
                        rec->f56 = grp->f44;
                    } else {
                        rec->f09 = 8;
                        rec->f56 = ((u16)grp->f44 + 0x800) & 0xFFF;
                    }
                } else {
                    grp->f44 = Bearing_between_svec((SVECTOR *)&St1d_take_hit_bearing_origin, (SVECTOR *)((u8 *)grp + 0x1C) /* PS1-layout: the address of +0x1C of the sub-record at +0x328 passed to Bearing_between_svec as amount byte pointer */);
                    if ((((grp->f44 - rec->f56) + 0x400) & 0xFFF) < 0x800) {
                        rec->f09 = 8;
                        rec->f56 = grp->f44;
                    } else {
                        rec->f09 = 7;
                        rec->f56 = ((u16)grp->f44 + 0x800) & 0xFFF;
                    }
                }
                ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: amount halfword over state and f0B */
                grp->f0A = 0;
            } else {
                if ((rec->f33C & 0x20000000)
                    || (sound = 0xA0, !(rec->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 9]))) {
                    sound = 0xA2;
                    if (rec->f09 == 5) {
call_a0:
                        sound = 0xA0;
                    }
                }
                Sound_queue_command_at(sound, &rec->pos);
            }
            rec->f15E = 0x7FFF;
            rec->f03 &= 0xBF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 St1d_actor_with_children_handlers[];
extern s16 Subcity_linked_child_forward_offsets[];
extern StgPos Subcity_link_step_saved_position;
extern StgPos32 Subcity_link_step_saved_fixed_position;
void Stg_obj_links_update(ObjHdr *h);

void Memory_copy_words(s32 *src, s32 *dst, s32 count);

/* The per-frame kind entry of the actor with children (kind table word st1d Subcity_pool_20_kind_0E_subhandlers): saves the motion block, runs its mode
 * handler (St1d_actor_with_children_handlers[f08]; slot 0 Stg_init_actor_with_children), steps its animation and draws it (Actor_pose_build_yaw, Shadow_queue_actor).
 * With f00 mask 0x02 it queues Nearobj_append_single on +0x188, runs Stg_obj_links_update on the linked record at +0x374 and moves the two
 * children at +0x378 and +0x37C to the points st1d Subcity_linked_child_forward_offsets turned by its heading. */
void Stg_actor_with_children_frame(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *grp;
    s16 i; /* the asm sign-extends the index (sll/sra 16) before it indexes Subcity_linked_child_forward_offsets and after the increment, before the `< 2` test */
    u16 ang;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f32A = rand();
    PS1_FN(StgFn, St1d_actor_with_children_handlers[rec->f08])(rec);
    Memory_copy_words((s32 *)((u8 *)rec + 0x35C), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 6); /* PS1-layout */
    Actor_pose_build_yaw((u8 *)rec);
    grp = (u8 *)rec + 0x328; /* PS1-layout */
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    if (rec->f00 & 1) {
        if (rec->f328 & 4) {
            *(SVECTOR *)((u8 *)rec + 0x334) = rec->f180[1]; /* PS1-layout */
            Nearobj_append_single((u8 *)rec + 0x334 /* PS1-layout */, 0x50, 0, 0x8000, rec->f01, (u8 *)rec + 0x33C /* PS1-layout */, (u16)rec->f330 | 0x4880000, 0x800000, 0);
        }
        if (rec->f00 & 1) {
            if (!(rec->f0F & 0x40)) {
                if (!(rec->f0F & 2)) {
                    Stg_obj_links_update(PS1_P(ObjHdr, ((StgRecWords *)rec)->w374 /* PS1-layout */));
                }
                if (rec->f0F & 1) {
                    if (!(rec->f0F & 4)) {
                        PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x378) /* PS1-layout */)->f09 = 0;
                        PS1_P(StgRec, *(u32 *)((u8 *)rec + 0x37C) /* PS1-layout */)->f09 = 0;
                    }
                    rec->f0F &= 0xFE;
                }
                i = 0;
                do {
                    Subcity_link_step_saved_position = ((StgMove *)rec)->pos;
                    Subcity_link_step_saved_fixed_position = ((StgMove *)rec)->fix;
                    ang = rec->f56;
                    rec->f56 = (*(u16 *)(grp + 0x46) + ang) & 0xFFF; /* PS1-layout */
                    Actor_move_by_heading((u8 *)rec, Subcity_linked_child_forward_offsets[i], -0x8A0, 0);
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x1C) = rec->pos.x; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x1E) = rec->pos.y; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x50 + i * 4)) + 0x20) = rec->pos.z; /* PS1-layout */
                    i++;
                    ((StgMove *)rec)->pos = Subcity_link_step_saved_position;
                    ((StgMove *)rec)->fix = Subcity_link_step_saved_fixed_position;
                    rec->f56 = ang;
                } while (i < 2);
            }
        }
    }
    *(u32 *)(grp + 0x14) = 0; /* PS1-layout */
}

/* Sets up an actor of this stage (`rec` is its record; the set-up half of the per-frame steps above, caller not traced; g = the group at +0x328). Unless flag
 * 0x40 of the byte +0xF is set it first takes four child records (Pool_take_small_effect) into the slots g + 0x50 (+0x378..+0x384), each marked 9 with the bytes +2 / +3
 * set to 0xF / 1 and +0xC to the high nibble of the actor's byte +3; on failure it calls Pool_defer_class20_free and leaves, releasing slot 0 only if the first take failed. It reads
 * the bytes +0xD / +0xE from the records in the slots at g + 0x58 / g + 0x5C, takes one more record (Pool_take_class20_actor) into g + 0x4C (+0x374) and fills it from
 * the table row St1d_child_spawn_rows[byte +0xC * 0x14] (byte and word copies, the position halfwords widened to words at +0x1C..+0x3C, the clears at +0x54..+0x60);
 * a failed take gives everything back here too. Then it clears the motion words and the group's words, sets the hit points f6E / fB0 / fB2 from byte +8 of
 * the per-kind record D_80098844[byte +2] shifted left 4, the height from the ground (Record_height_probe), f08 = 1, f09 = 2 with flag 0x40 else 0, and the colour
 * f15E = 0x4210. What the slots stand for is not decoded.
 * The same function as st09's Stg_init_actor_with_children (identical asm: tools/families.py). */
typedef struct St1dChildSpawnRow {
u8 kind, f01, child_byte_02, child_byte_03, child_byte_04, child_byte_05, f06, turn;
u32 child_params; StgPos pos;
} St1dChildSpawnRow;
PS1_LAYOUT(St1dChildSpawnRow, 0x14);
typedef struct StgChildrenGroup {
u16 flags; u8 pad02[2]; u32 f04, f08; u8 pad0C[8]; u32 f14, f18;
u8 pad1C[0xC]; u32 f28; u8 pad2C[8]; u32 f34, f38, f3C, f40, f44, f48;
u32 slots[5];
} StgChildrenGroup;
PS1_LAYOUT(StgChildrenGroup, 0x60);
typedef struct StgChildrenRec { STG_REC_HEAD_PREFIX u8 f0F; STG_REC_010 STG_REC_0C4_GENERIC STG_REC_0CC STG_REC_180_GENERIC STG_REC_2C8 STG_REC_308_EFFECT StgChildrenGroup children; } StgChildrenRec;
PS1_LAYOUT(StgChildrenRec, 0x388);
STATIC_ASSERT(STG_OFF(StgChildrenRec, children.slots) == 0x374, children_slot_start);

/* FAKEMATCH(ps1-split, edited body): PS1_SET_BYTE_QUAD_WORD copies the descriptor word into four child bytes (R1, 2026-11-19). */
void Stg_init_actor_with_children(StgRec *rec) {
    s32 k;
    StgChildrenGroup *g;
    St1dChildSpawnRow *row;
    s16 i; /* s16: an s32 counter makes the loops 56 B smaller (formlint); asm: `sll v0,s1,16; sra s0,v0,16` narrows the counter (s1/s0) that an addiu steps */
    u8 *o;
    StgMove *m;
    u8 *n;

    g = &((StgChildrenRec *)rec)->children; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
    if (!(rec->f0F & 0x40)) {
        i = 0;
        do {
            o = Pool_take_small_effect();
            (&g->slots[1])[i] = PS1_A(o); /* PS1-layout */
            if (o != NULL) {
                *o = 9;
                PS1_P(u8, (&g->slots[1])[i])[2] = 0xF; /* PS1-layout */
                PS1_P(u8, (&g->slots[1])[i])[3] = 1; /* PS1-layout */
                PS1_P(u8, (&g->slots[1])[i])[0xC] = rec->f03 >> 4; /* PS1-layout */
            } else {
                Pool_defer_class20_free((u8 *)rec);
                while (i == 0) {
                    i = i - 1;
                    Pool_release_small_effect(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
                }
                return;
            }
            i = i + 1;
        } while (i < 4);
        rec->f0D = PS1_P(u8, g->slots[3])[1]; /* PS1-layout */
        rec->f0E = PS1_P(u8, g->slots[4])[1]; /* PS1-layout */
        n = Pool_take_class20_actor();
        g->slots[0] = PS1_A(n); /* PS1-layout */
        if (n != NULL) {
            row = PS1_P(St1dChildSpawnRow, PS1_A(St1d_child_spawn_rows) + (u32)(s32)rec->f0C * sizeof(*row));
            *n = row->kind;
            PS1_P(u8, g->slots[0])[2] = row->child_byte_02; /* PS1-layout */
            PS1_P(u8, g->slots[0])[3] = row->child_byte_03; /* PS1-layout */
            PS1_P(u8, g->slots[0])[4] = row->child_byte_04; /* PS1-layout */
            PS1_P(u8, g->slots[0])[5] = row->child_byte_05; /* PS1-layout */
            PS1_SET_BYTE_QUAD_WORD(PS1_P(StgRec, g->slots[0])->f0C, PS1_P(StgRec, g->slots[0])->f0D, PS1_P(StgRec, g->slots[0])->f0E, PS1_P(StgRec, g->slots[0])->f0F, row->child_params); /* PS1-layout */
            m = PS1_P(StgMove, g->slots[0]); /* PS1-layout */
            m->pos2 = row->pos; /* PS1-layout */
            m->pos = m->pos2; /* PS1-layout */
            PS1_P(StgMove, g->slots[0])->fix.x = PS1_P(StgMove, g->slots[0])->fix2.x = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.x << 16;
            PS1_P(StgMove, g->slots[0])->fix.y = PS1_P(StgMove, g->slots[0])->fix2.y = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.y << 16;
            PS1_P(StgMove, g->slots[0])->fix.z = PS1_P(StgMove, g->slots[0])->fix2.z = (u32)(s32)PS1_P(StgMove, g->slots[0])->pos.z << 16;
            PS1_P(StgMove, g->slots[0])->rot.x = PS1_P(StgMove, g->slots[0])->rot2.x = 0;
            PS1_P(StgMove, g->slots[0])->rot.y = PS1_P(StgMove, g->slots[0])->rot2.y = row->turn << 4;
            PS1_P(StgMove, g->slots[0])->rot.z = PS1_P(StgMove, g->slots[0])->rot2.z = 0;
            PS1_P(u8, g->slots[0])[0xD] = rec->f01; /* PS1-layout */
        } else {
            Pool_defer_class20_free((u8 *)rec);
            i = 0;
            do {
                Pool_release_small_effect(PS1_P(u8, (&g->slots[1])[i])); /* PS1-layout */
                i = i + 1;
            } while (i < 4);
            return;
        }
    }
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0); /* PS1-layout */
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0); /* PS1-layout */
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0); /* PS1-layout */
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set below. */
    g->f34 = 0; /* PS1-layout */
    g->f38 = 0; /* PS1-layout */
    g->f3C = 0; /* PS1-layout */
    g->f40 = 0; /* PS1-layout */
    g->f44 = 0; /* PS1-layout */
    g->f48 = 0; /* PS1-layout */
    g->flags = 6;
    g->f04 = 0; /* PS1-layout */
    g->f08 = 0; /* PS1-layout */
    g->f14 = 0; /* PS1-layout */
    g->f18 = 0; /* PS1-layout */
    g->f28 = 0; /* PS1-layout */
    k = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] << 4;
    rec->f78 = PS1_A(St1d_parent_actor_ground_probe_vector);
    rec->fB2 = rec->fB0 = rec->f6E = k;
    rec->pos.y = Record_height_probe((u8 *)rec);
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f08 = 1;
    if (rec->f0F & 0x40) {
        rec->f09 = 2;
    } else {
        rec->f09 = 0;
    }
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0); /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
    rec->f15E = 0x4210;
}

/* Mode slot 1 (the per-frame update) of the actor with children (st1d St1d_actor_with_children_handlers; slot 0 Stg_init_actor_with_children): takes hits
 * through Stg_actor_damage_take on group flag 0x02, runs its f09 state (St1d_actor_with_children_modes[f09]), counts the halfword +0x332 down to 0
 * and, with group flag 0x08 clear, calls Hit_queue_test(3, -1, 0). */
void Stg_actor_with_children_step(StgRec *rec) {
    s16 remaining;

    if (rec->f328 & 2) {
        Stg_actor_damage_take(rec);
    }
    PS1_FN(StgFn, St1d_actor_with_children_modes[rec->f09])(rec);
    remaining = rec->f332;
    if (remaining != 0) {
        rec->f332 = remaining - 1;
    }
    if (!(rec->f328 & 8)) {
        Hit_queue_test((u8 *)rec, 3, -1, 0U);
    }
}

/* Mode slot 2 of the actor with children (st1d St1d_actor_with_children_handlers): hands the record back to the actor pool (Pool_defer_class20_free) and, unless
 * f0F mask 0x40, its children at +0x378 and +0x37C (Pool_release_small_effect); with f0F mask 0x02 also clear, the linked record at +0x374
 * (Pool_defer_class20_free) and the children at +0x380 and +0x384. */
void Stg_actor_with_children_release(StgRec *rec) {
    StgChildrenGroup *g = &((StgChildrenRec *)rec)->children; /* PS1-layout: the group at +0x328 and its four child addresses at +0x374..+0x387 */

    Pool_defer_class20_free((u8 *)rec);
    if (!(rec->f0F & 0x40)) {
        Pool_release_small_effect(PS1_P(u8, g->slots[1]));
        Pool_release_small_effect(PS1_P(u8, g->slots[2]));
        if (!(rec->f0F & 2)) {
            Pool_defer_class20_free(PS1_P(u8, g->slots[0]));
            Pool_release_small_effect(PS1_P(u8, g->slots[3]));
            Pool_release_small_effect(PS1_P(u8, g->slots[4]));
        }
    }
}

/* State 0 of the actor with children's f09 table (st1d St1d_actor_with_children_modes; run by Stg_actor_with_children_step): turns in place (the
 * halfword +0x36E += 0x40, 12-bit), clears f330 and keeps the record at its ground height (Record_height_probe). */
void Stg_actor_with_children_turn_in_place(StgRec *rec) {
    s32 ground_height;

    rec->f330 = 0;
    STG_SET_BYTE_PAIR_HALF(rec->f36E, rec->f36F, (*(u16 *)((u8 *)rec + 0x36E) + 0x40) & 0xFFF); /* PS1-layout: the halfword read over f36E and f36F */
    ground_height = Record_height_probe((u8 *)rec);
    rec->pos.y = ground_height;
    rec->f20 = (u32) ground_height << 0x10;
}

/* Entry 2 of the f09 table of the actor with children (st1d St1d_actor_with_children_modes; entries 0 and 1 Stg_actor_with_children_turn_in_place and
 * _defeat): turns its launch angle +0x36E by 0x40 a frame until it lines up on a quarter turn, waits 15 frames, then launches two
 * kind-9 records from its position in opposite directions (the heading + f46 and that + 0x800; Position_add_rotated_offset, 0x600 out, -0x7C0 up)
 * and starts over. Stays on the ground. */
void Stg_actor_with_children_launch_pair(StgRec *rec) {
    StgGrp328 *grp;
    s16 i; /* matching: an s16 loop index (an s32 i changes six listing lines and shrinks the function by 12 bytes); asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 ground_y;
    s32 ang;
    StgRec *fx;

    grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    rec->f330 = 0;
    switch (rec->state) {
    case 0:
        STG_SET_BYTE_PAIR_HALF(rec->f36E, rec->f36F, (*(u16 *)((u8 *)rec + 0x36E) + 0x40) & 0xFFF); /* PS1-layout: the halfword read over f36E and f36F */
        if (((rec->f56 + STG_GET_BYTE_PAIR_HALF(rec->f36E, rec->f36F)) & 0x3FF) == 0) {
            rec->state = 1;
            rec->f32C = 0xF;
        case 1:
            grp->f04 = grp->f04 - 1; /* NEEDED: `grp->f04` is read again at each of its 2 uses, as the original does: a local for it changes 5 differing lines, size 420 -> 416 B */
            if (grp->f04 < 0) {
                i = 0;
                do {
                    fx = (StgRec *)Pool_take_class60_actor();
                    if (fx != NULL) {
                        fx->f00 = 1;
                        fx->f02 = 9;
                        fx->f03 = 1;
                        ((StgMove *)fx)->pos = ((StgMove *)rec)->pos;
                        ((StgMove *)fx)->fix = ((StgMove *)rec)->fix;
                        if (i != 0) {
                            ang = (u16)rec->f56 + (u16)grp->f46 + 0x800;
                            fx->f64 = ang & 0xFFF; /* stored in each arm: one store after the join compiles with the value forwarded to the call (no lh reload) */
                        } else {
                            ang = (u16)rec->f56 + (u16)grp->f46;
                            fx->f64 = ang & 0xFFF;
                        }
                        Position_add_rotated_offset((s16 *)&((StgMove *)fx)->pos, (s32 *)&((StgMove *)fx)->fix, fx->f64, 0x600, -0x7C0, 0);
                    }
                    i = i + 1;
                } while (i < 2);
                rec->state = 0;
            }
        }
        break;
    }
    ground_y = Record_height_probe((u8 *)rec);
    rec->pos.y = ground_y;
    rec->f20 = (u32) ground_y << 0x10;
}

/* State 1 of the actor with children's f09 table (st1d St1d_actor_with_children_modes), entered when Stg_actor_damage_take empties its life: a burst
 * effect (kind 5) at +0x180, a 0xA-frame hop under gravity, then a second burst at +0x188, Stage_pickup_drop_first on +0x180 and, unless f0F
 * masks 0x42, byte +8 = 4 of the linked record at +0x374. Phase 2 frees the record and, by the f0F masks, its children. */
void Stg_actor_with_children_defeat(StgRec *rec) {
    StgGrp328 *g = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the group at +0x328 */
    StgFx *fx;
    u32 t;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->vel_y = -0x1E;
        rec->accel_y = 3;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x41;
            fx->pos = *(StgPos *)((u8 *)rec + 0x180); /* PS1-layout */
        }
        *(s8 *)((u8 *)rec + 0xFB) = -1; /* PS1-layout: the top byte of fF8 */
        rec->f330 = 0;
        rec->f32C = 0xA;
        rec->f328 = (rec->f328 & 0xFFFB) | 8;
    case 1:
        t = (u16)g->f04 - 1;
        g->f04 = t;
        if ((s16)t < 0) {
            rec->state = 2;
            rec->f00 &= 0xFD;
            rec->f0F |= 4;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->pos = *(StgPos *)((u8 *)rec + 0x188); /* PS1-layout */
            }
            Stage_pickup_drop_first(rec, (u8 *)rec + 0x180); /* PS1-layout */
            if (!(rec->f0F & 0x42)) {
                PS1_P(u8, (u32)g->f4C)[8] = 4;
            }
        } else {
            Actor_move_by_heading((u8 *)rec, 0, rec->vel_y * 16, 0);
            rec->vel_y = rec->vel_y + rec->accel_y;
            Contact_move_actor((u8 *)rec);
            return;
        }
    case 2:
        if (!(rec->f0F & 0x40)) {
            if (rec->f0F & 2) {
                Pool_defer_class20_free((u8 *)rec);
                Pool_release_small_effect(PS1_P(u8, g->child0));
                Pool_release_small_effect(PS1_P(u8, g->child1));
            }
        } else {
            Pool_defer_class20_free((u8 *)rec);
        }
        break;
    }
}

/* Takes the masked address bits of f33C as a tick; does nothing when 0. With f33C mask 0x38000000: fB2 = f6E, f6E -= tick, then when f6E <= 0 plays sound 0xA2, sets f09 = 1, clears the state/f0B halfword and mask 2 of f328; otherwise plays 0xA0; f15E = 0x7FFF either way. Without that mask plays sound 0xA3. Returns 1. */
s32 Stg_actor_damage_take(StgRec *rec) {
    u32 hit_word = rec->f33C;
    u32 damage = hit_word & PSX_TAG_ADDR_MASK;
    s32 sound;
    StgPos *at;

    if (damage != 0) {
        if (hit_word & 0x38000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= damage;
            if ((s16) rec->f6E <= 0) {
                sound = 0xA2;
                at = &rec->pos;
                rec->f09 = 1;
                ((StgStateHw *)rec)->state_f0B = 0;
                rec->f328 &= 0xFFFD;
            } else {
                sound = 0xA0;
                at = &rec->pos;
            }
            Sound_queue_command_at(sound, at);
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 Subcity_variant_actor_states[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): copies 8 bytes from +0x14 to +0x2C, the words
 * f1C..f28 to f34..f40 and 8 bytes from +0x54 to +0x5C (previous-frame copies), sets f15E to 0x4210 and a random halfword at
 * f1DA, sets f00 bit 1 when f03 is 2 and f08 is not 0, runs Subcity_variant_actor_states[f08]; for f03 2 and f08 not 0 it plays the sounds 0x190
 * and 0x191 as the signed byte at +0x64 leaves and re-enters zero (the byte at +0x67 remembers which), clears f00 bit 1 when
 * f15E has bit 0x8000 and the byte at +0x66 is 0, and sets f15E to 0x7FFF when the tail word +0x350 has an address in it;
 * clears that tail word. */
void Stg_actor_variant_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    St1dSnd64 *snd;
    u8 *tail;

    *(Bytes8U *)((u8 *)obj + 0x2C) = *(Bytes8U *)((u8 *)obj + 0x14); /* PS1-layout */
    obj->f34 = (u32)obj->f1C;
    ((StgMove *)obj)->fix2.y = obj->f20;
    ((StgMove *)obj)->fix2.z = obj->f24;
    obj->f40 = obj->f28;
    *(Bytes8U *)((u8 *)obj + 0x5C) = *(Bytes8U *)((u8 *)obj + 0x54); /* PS1-layout */
    obj->f15E = 0x4210;
    tail = (u8 *)obj + 0x348; /* PS1-layout: tail view at +0x348, word at tail +8 */
    obj->f1DA = rand();
    snd = (St1dSnd64 *)((u8 *)obj + 0x64); /* PS1-layout: byte view at +0x64 */
    if (obj->f03 == 2 && obj->f08 != 0) { /* f08 is read three times: cached in a local it gives 27 differing lines, size 472 -> 464 B */
        obj->f00 |= 2;
    }
    PS1_FN(StgFn, Subcity_variant_actor_states[obj->f08])(obj);
    if (obj->f03 == 2) {
        if (obj->f08 != 0) {
            if (snd->sound_latch != 0 && snd->red == 0) {
                Sound_queue_command_at(0x190, &((StgMove *)obj)->pos);
                snd->sound_latch = 0;
            }
            if (snd->sound_latch == 0 && snd->red > 0) {
                Sound_queue_command_at(0x191, &((StgMove *)obj)->pos);
                snd->sound_latch = 1;
            }
            if ((*(s16 *)&obj->f15E & 0x8000) && (snd->blue == 0)) { /* the signed halfword read (lh) */
                obj->f00 &= 0xFD;
            }
        }
        if (obj->f03 == 2 && (*(u32 *)(tail + 8) & PSX_TAG_ADDR_MASK)) { /* PS1-layout */
            obj->f15E = 0x7FFF;
        }
    }
    *(u32 *)(tail + 8) = 0; /* PS1-layout */
}

extern u32 D_80098844;
extern u8 St1d_variant_actor_ground_probe_vector[];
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
    actor->f78 = (s32)PS1_A(St1d_variant_actor_ground_probe_vector);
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

s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
extern u32 Subcity_variant_actor_modes[];
void Stg_actor_ground_follow(StgRec *arg0);

/* Per-frame update. Clears mask 8 of fCA and sets it when Chase_step_toward_player(+0x368, rec) is non-zero; decrements f1DD and f1D8 when non-zero. The tick is the masked address bits of the word over f350 and f352. With a tick: f1DC += 1 when f09 is 1, fB2 = f6E, f6E -= tick, f1D8 += tick. If f6E <= 0: f09 = 7, clears mask 2 of fCA. Else f15E = 0x7FFF and, when (fCA lacks mask 0x10 and f1D8 has reached descriptor byte [9] of D_80098844[f02]) or the word has mask 0x20000000: unless f09 is 5, plays sound 0xA2, f09 = 6, f56 = Bearing_turn_quadrant(pos, +0x358, f56, 0) + 0x800 (mod 0x1000), f44 = 0xC0, f46 = -0xC0, and sets state 0 / fAC 8 or state 1 / fAC 0xA by whether the upper halfword of the result is 0, each followed by Actor_anim_select_yaw_pose(rec, fAC, 0). Else plays sound 0xA0; with f1DD non-zero, f1DC == 2 and f09 not 5 it sets f09 = 5, state 0, fAC 6, Actor_anim_select_yaw_pose(rec, 6, 0) and mask 0x40 of fCA; with f1DD zero it sets f1DD = 0x1E, f1DC = 0 and, when Bearing_in_opposed_windows_vec against the player returns 0 and f09 is not 8, f09 = 6, state 4, aims with Bearing_step_yaw, fAC = 0xD and calls Actor_anim_select_yaw_pose. With no tick, when f09 is not 2, 3, 4, 5 or 8 and fCA lacks mask 0x10: decrements the byte at +0x386 when non-zero; with fCA mask 8 it chooses f09 and state (1/0, 3/0, 3/5, 0/6, 4) from f80, f03 and the Bearing_in_opposed_windows_vec test and may call Actor_anim_select_yaw_pose; without fCA mask 8, when f09 is 0 and state is 6 it sets f44 = 0x50, state 0, f0F = 0, f385 = 0x78, clears the byte at +0x384 and clears mask 0x81 of fCA. Then calls Subcity_variant_actor_modes[f09](rec); plays sound 0x159 (fA6 mask 4) or 0x15A (mask 8); calls Stg_actor_ground_follow(rec) unless f09 is 5, 6 or 7; calls Nearobj_append_single on the sub-record at +0x348 with arguments that depend on f03 (2) and f00 mask 2; with fCA mask 2 it does two more Nearobj_append_single calls at positions from ApplyMatrix of the matrices at +0x228 and +0x268; and calls Shadow_queue_actor(rec, 0xA0, 0x200, 0) when f03 is not 2 and f00 has mask 2.
 * Slot 1 of the actor variant's state table (Subcity_variant_actor_states), after Stg_actor_variant_init: the per-frame step. */
void Stg_actor_variant_step(StgRec *rec) {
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
    dmg = ((StgVariantRec *)rec)->hit.damage & PSX_TAG_ADDR_MASK;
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
            if ((!(rec->fCA & 0x10) && (u16)rec->f1D8 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) || (((StgVariantRec *)rec)->hit.damage & 0x20000000)) {
                if (rec->f09 != 5) {
                    Sound_queue_command_at(0xA2, &rec->pos);
                    c4->hit_flags = (c4->hit_flags | 0x10) & 0xDF;
                    *(s16 *)cnt = 0; /* PS1-layout */
                    cnt[4] = 0; /* PS1-layout */
                    cnt[5] = 0x1E; /* PS1-layout */
                    rec->f09 = 6;
                    r = Bearing_turn_quadrant(&rec->pos, sub + 0x10 /* PS1-layout */, rec->f56, 0);
                    rec->vel_x = 0xC0;
                    rec->vel_y = -0xC0;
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
                        if ((u32)rec->f80 > 0x80000) {
                            rec->f09 = 1;
                            rec->state = 0;
                        } else if ((u32)rec->f80 <= 0x1E847 && rec->f386 == 0) {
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
                            ((St1dTail348 *)sub)->turn_step = 0x80;
                        } else {
                            rec->f09 = 0;
                            rec->state = 6;
                            if (!(c4->hit_flags & 0x80)) {
                                c4->f7 = 0;
                                c4->hit_flags |= 0x80;
                            }
                            ((St1dTail348 *)sub)->turn_step = 0x10;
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
                        if ((u32)rec->f80 <= 0x1E847 && rec->f386 == 0) {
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
                            ((St1dTail348 *)sub)->turn_step = 0x80;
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
                        rec->vel_x = 0x50;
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
    PS1_FN(StgFn, Subcity_variant_actor_modes[rec->f09])(rec);
    a6 = rec->fA6;
    if (a6 & 4) {
        Sound_queue_command_at(0x159, &rec->pos);
    } else if (a6 & 8) {
        Sound_queue_command_at(0x15A, &rec->pos);
    }
    if (rec->f09 != 5 && rec->f09 != 6 && rec->f09 != 7) {
        Stg_actor_ground_follow(rec);
    }
    if (rec->f03 == 2) {
        if (((s16)rec->f15E & 0x8000) && p64->blue == 0) {
            rec->f00 &= 0xFD;
        }
        if (!(rec->f00 & 2)) { /* the copy and the call are written in each arm (the original has both): a shared copy with the last argument chosen by the test is another sequence */
            *(SVECTOR *)sub = rec->f180[0]; /* PS1-layout */
            Nearobj_append_single(sub, 0x50, 0, 0x8000, rec->f01, sub + 8 /* PS1-layout */, (s8)rec->f73 | 0x04080000, 0x800000, 0x80);
        } else {
            *(SVECTOR *)sub = rec->f180[0]; /* PS1-layout */
            Nearobj_append_single(sub, 0x50, 0, 0x8000, rec->f01, sub + 8 /* PS1-layout */, (s8)rec->f73 | 0x04080000, 0x800000, 0);
        }
    } else {
        *(SVECTOR *)sub = rec->f180[0]; /* PS1-layout */
        Nearobj_append_single(sub, 0x50, 0, 0x8000, rec->f01, sub + 8 /* PS1-layout */, (s8)rec->f73 | 0x04080000, 0x800000, 0);
    }
    if (c4->hit_flags & 2) {
        sv.vy = 0x4D0;
        sv.vx = 0;
        sv.vz = -0x20;
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x228) /* PS1-layout */, &sv, &out);
        ((StgPos *)sub)->x = rec->f180[2].vx + out.vx;
        ((StgPos *)sub)->y = rec->f180[2].vy + out.vy;
        ((StgPos *)sub)->z = rec->f180[2].vz + out.vz;
        Nearobj_append_single(sub, 0x28, 0, 0x8000, rec->f01, sub + 0x18 /* PS1-layout */, c4->near_attr | 0x05080000, 0, 0x80);
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x268) /* PS1-layout */, &sv, &out);
        ((StgPos *)sub)->x = rec->f180[4].vx + out.vx;
        ((StgPos *)sub)->y = rec->f180[4].vy + out.vy;
        ((StgPos *)sub)->z = rec->f180[4].vz + out.vz;
        Nearobj_append_single(sub, 0x28, 0, 0x8000, rec->f01, sub + 0x18 /* PS1-layout */, c4->near_attr | 0x05080000, 0, 0x80);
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

/* If f80 (unsigned) <= 0x80000 or the halfword Game_stage is 0x21D: f08 = 1, f09 = 5, state = 0, fAC = 6, Actor_anim_select_yaw_pose(rec, 6, 0), sets mask 0x40 of fCA; else calls Actor_anim_tick_b(rec). If f03 is 2: f15E = -0x8000 and clears the bytes at +0x64 to +0x66. */
void Stg_actor_variant_wait_player_near(StgRec *rec) {
    StgBytes64 *channels;

    void Actor_anim_select_yaw_pose(u8 *rec, s32 animation_index, s32 frame_index);

    channels = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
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
        channels->blue = 0;
        channels->green = 0;
        channels->red = 0;
    }
}

extern u32 Subcity_actor_patrol_handlers[];

/* Colour-fade step of a stage object: runs the state handler Subcity_actor_patrol_handlers[state]; while f03 is 2 it packs the three 5-bit colour
 * channels kept in the bytes at +0x64..+0x66 into the colour halfword f15E (red | green << 5 | blue << 10), lowers the first
 * two channels by 4 each frame and, once the first drops below zero, zeroes both and sets bit 0x8000 of f15E; with that bit
 * set the third channel counts down by one to zero. The object's kind is not shown by the code. */
void Stg_actor_patrol_step(StgRec *obj) {
    StgBytes64 *chan = (StgBytes64 *)((u8 *)obj + 0x64); /* PS1-layout: the three colour bytes at 0x64..0x66 */
    s32 red, green, blue;

    PS1_FN(StgFn, Subcity_actor_patrol_handlers[obj->state])(obj);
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

/* If fC4 has mask 0xF00: f380 = (f56 + 0x800) & 0xFFF, state = 5, fAC = 0xE when f56 is above f380 and 0xD otherwise, Actor_anim_select_yaw_pose(rec, fAC, 0), Stg_actor_patrol_turn_back(rec), return. Otherwise calls Actor_move_by_heading(rec, f44, 0, 0). If f385 is non-zero it only decrements it. Else, when fA6 is 1: if f1DA lacks mask 1, adds 1 to the byte at +0x384 when f0F is 0, and when that byte is not 1 sets f385 = 0x78, f0F = 0 and returns. Then state = 3, f0D = -0x80, f0E = 0, f0F = 3, copies pos to +0x378, f385 = 0xA, clears the byte at +0x384 and f380 = f56. */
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
        Stg_actor_patrol_turn_back((StgRec *)rec);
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

/* Turns f56 by 0x40 per call. When f0E is 0 it steps down (f56 - 0x40) and counts as arrived when f56 equals (f380 - 0x400) & 0xFFF; otherwise it steps up and counts as arrived at (f380 + 0x400) & 0xFFF. On arrival state = 2 and f385 = 5 with f56 left unchanged. Finally f56 &= 0xFFF. */
void Stg_actor_reaction_turn_quarter(StgRec *h) {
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

/* Decrements the byte f385; when its low byte reaches 0: f44 = 0x50, f385 = 0x78, state = 0, fAC = 1, clears mask 1 of fCA and calls Actor_anim_select_yaw_pose(rec, 1, 0). */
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

/* State 3 of the foe's patrol table (slot 3 of Subcity_actor_patrol_handlers).
 * state = 1, f385 = 0xA. If f1DA has mask 1: f0E = 0, fAC = 0xD; else f0E = 1, fAC = 0xE. Then Actor_anim_select_yaw_pose(rec, fAC, 0). */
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

/* Slot 4 of the patrol actor's state table Subcity_actor_patrol_handlers (after Stg_actor_patrol_look_start, which sets f385 = 0xA):
 * If f385 is 0, sets state = 1; otherwise decrements f385. */
void Stg_actor_patrol_wait_timer(StgRec *rec) {
    if (rec->f385 == 0) {
        rec->state = 1;
        return;
    }
    rec->f385--;
}

/* When f56 equals f380: f44 = 0x50, state = 0, f0F = 0, clears the byte at +0x384, fAC = 1, clears mask 1 of fCA and calls Actor_anim_select_yaw_pose(rec, 1, 0). Otherwise f56 moves by 0x80 towards f380 (up when f380 >= f56, else down). Finally f56 &= 0xFFF. */
void Stg_actor_patrol_turn_back(StgRec *h) {
    u8 *rec = (u8 *)h;
    StgRec *r = (StgRec *)rec;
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
        Actor_anim_select_yaw_pose(rec, 1, 0);
    } else {
        if (target >= heading) { /* the store sits in each arm: a shared temporary takes another register */
            r->f56 = heading + 0x80;
        } else {
            r->f56 = heading - 0x80;
        }
    }
    r->f56 = (u16)r->f56 & 0xFFF;
}

/* The Stg_chase_player_timed family (same asm, tools/families.py --extent; m7-extfam3 r1): also st09, st0e, st14 and st1d's own Stg_chase_player_timed. The second copy in st1d (the suffix rule, docs/naming.md). */
/* Turns f56 toward the player position Player_work_pos (Bearing_step_yaw, with f382) and moves by f44 (Actor_move_by_heading). When f03 is 2, f09 is 0 and
 * the state is 6 (the word at +0x08 masked 0xFFFF00) it does so for up to 0xB4 calls, counting in fCB, then clears the counter and the
 * state, sets f09 to 1 and clears mask 0x80 of fCA. Called by Stg_actor_update_fade. Family F301: st09 Stg_chase_player_timed, st0e Stg_chase_player_timed,
 * st14 Stg_chase_player_timed, st1d Stg_chase_player_timed_b and Stg_chase_player_timed. */
/* FAKEMATCH(ps1-split, D7, edited body): the mode test reads f08..f0B as one word through PS1_GET_BYTE_QUAD_WORD (a cast word read over byte fields, refused 2026-11-03; R1, user 2026-11-19); the tail pointer is formed at the top and read after the calls on the last path (D7, refused 2026-11-02); functest st1d_Stg_chase_player_timed_b */
void Stg_chase_player_timed_b(StgRec *rec) {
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

/* An object-loop step: runs the record's per-state handler St1d_approach_states[state], then, for a record with f03 == 2, steps its tint: while the countdown f387 is
 * zero it packs the three 5-bit channels in the bytes +0x64, +0x65, +0x66 into the halfword f15E with the top bit set, raises the +0x66 channel by one and,
 * once that reaches 0x10, clears the top bit, pins it at 0x10 and raises the other two by four (until the +0x64 one is 0x10); while f387 is non-zero it
 * counts it down and resets the tint to the bare top bit with the three channels cleared. What f15E colours is not read.
 * The same function as st13's Stg_state_tint_step (identical asm: tools/families.py). */
void Stg_state_tint_step_alt(StgRec *obj) {
    StgBytes64 *ramp;
    s8 hold; /* s32: 10 differing lines, 272 -> 268 B */
    s32 tint;
    u8 n; /* u32 or s32: 17 differing lines */

    PS1_FN(StgFn, St1d_approach_states[obj->state])(obj);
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

/* State 0 of the foe's approach table (slot 0 of St1d_approach_states).
 * fAC = 0 with Actor_anim_select_yaw_pose(rec, 0, 0), f385 = 0xA, f1DE = 0x5A, state = 1, f387 = 1. */
void Stg_actor_approach_start(StgRec *rec) {
    rec->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f385 = 0xA;
    rec->f1DE = 0x5A;
    rec->state = 1;
    rec->f387 = 1;
}

/* Sets f387 = 1. While f385 is non-zero: decrements it, f56 = (f56 + Bearing_step_yaw(pos, the player pos, f56, 0x80)) & 0xFFF, return. When it is 0: fAC = 2 with Actor_anim_select_yaw_pose(rec, 2, 0); if f03 is 2, f387 = 7 and the bytes at +0x64 to +0x66 are cleared; f44 = 0x1E0, state = 2, f382 = 0x10. */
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
        *((u8 *)rec + 0x64) = 0; /* PS1-layout */
        *((u8 *)rec + 0x65) = 0; /* PS1-layout */
        *((u8 *)rec + 0x66) = 0; /* PS1-layout */
    }
    rec->vel_x = 0x1E0;
    rec->state = 2;
    rec->f382 = 0x10;
}

/* When Bearing_in_opposed_windows_vec(the point at +0x1C, f56, 0x400, Player_work_fix, D_800B5206[0], 0x400) returns 0 or f1DE is 0: if f03 is 2 and f1DE is 0 it sets f09 = 5, state = 0, fAC = 6, calls Actor_anim_select_yaw_pose(rec, 6, 0), sets mask 0x40 of fCA and returns; otherwise state = 3, f385 = 0x14, clears the byte at +0xCB, sets mask 0x80 of fCA and calls Stg_actor_approach_give_up(rec). Otherwise decrements f1DE and, when f80 (unsigned) <= 0x1387F: fAC = 4, f09 = 2, sets mask 2 of fCA, calls Actor_anim_select_yaw_pose(rec, fAC, 0), plays sound 0x15B, sets the halfword at +0xC8 to descriptor byte [0xC] of D_80098844[f02] and calls Stg_actor_update_fade(rec); else calls Stg_chase_player_timed_b(rec). */
void Stg_actor_approach_chase(StgRec *rec) {
    /* NEEDED: rec->f1DE is read twice; cached in a local it is 26 differing lines */
    if ((Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)Player_work_fix, D_800B5206[0], 0x400) == 0) || (rec->f1DE == 0)) {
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
        *(s16 *)((u8 *)rec + 0xC8) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xC]; /* PS1-layout */
        Stg_actor_update_fade(rec);
        return;
    }
    Stg_chase_player_timed_b(rec);
}

/* If fC4 has mask 0xF00: f44 = 0x50, state = 5, f09 = 0, f380 = (f56 + 0x800) & 0xFFF, fAC = 0xE when f380 is below f56 and 0xD otherwise, Actor_anim_select_yaw_pose(rec, fAC, 0), Stg_actor_patrol_turn_back(rec), return. Else if f385 is non-zero: Actor_move_by_heading(rec, f44, 0, 0), decrements f385, return. Else if fA6 is not 1: Actor_move_by_heading(rec, f44, 0, 0), return. Else f09 = 0 and f44 = 0x50. */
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

/* If f385 is non-zero decrements it; otherwise f09 = 0 and f44 = 0x50. */
void Stg_actor_approach_return_after_wait(StgRec *rec) {
    if (rec->f385 != 0) {
        rec->f385--;
        return;
    }
    rec->f09 = 0;
    rec->vel_x = 0x50;
}

/* Per-frame update: runs Stg_chase_player_timed_b while fA6 == 0 (f382 = 0x20). In f03 state 2
 * it packs the bytes +0x64..+0x66 into the 5:5:5 colour f15E and steps the
 * fade (bit 15 set until +0x66 reaches 0x10). On fA7 == -1, state 2 sets
 * f09 = 8 and state 0; others reset f09/f44, +0x382/+0x386 and fCA/fCB. */
void Stg_actor_update_fade(StgRec *rec) {
    StgBytes64 *fade = (StgBytes64 *)((u8 *)rec + 0x64); /* PS1-layout */
    St1dTail348 *group = (St1dTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    St1dGrpC4 *flags = (St1dGrpC4 *)((u8 *)rec + 0xC4); /* PS1-layout */
    u32 tint;

    if (rec->fA6 == 0) {
        rec->f382 = 0x20;
        Stg_chase_player_timed_b(rec);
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
            flags->hit_flags &= 0xFD;
            rec->vel_x = 0x50;
            rec->f09 = 0;
            group->turn_step = 0x10;
            group->cooldown = 0x3C;
            flags->hit_flags |= 0x80;
            flags->f7 = 0;
        } else {
            rec->f09 = 8;
            rec->state = 0;
        }
    }
}

/* Runs the state handler of a stage record: calls the function that the table St1d_close_range_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, St1d_close_range_states[obj->state])(obj);
}

/* State 0 of the foe's close-range mode (slot 0 of St1d_close_range_states).
 * Steps f56 towards the player: f56 = (f56 + Bearing_step_yaw(pos, the player pos, f56, f382)) & 0xFFF. When that step is 0 (as a halfword): fAC = 3, sets mask 2 of fCA, calls Actor_anim_select_yaw_pose(rec, fAC, 0), reads descriptor byte [0xB] of D_80098844[f02], sets state = 1 and stores the byte in the halfword at +0xC8. */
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

/* State 4 of the foe's close-range mode (slot 4 of St1d_close_range_states).
 * When fA7 is -1: the byte at +0x386 = 0x3C; if f03 is not 2 then f09 = 0 and state = 6, else f09 = 8 and state = 0. If the byte at +0xCA has mask 0x80 the byte at +0xCB = 0 (and the mask is set again in +0xCA). Then the halfword at +0x382 = 0x10, fAC = 1 and Actor_anim_select_yaw_pose(rec, 1, 0). */
void Stg_actor_close_end(StgRec *rec) {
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

/* f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, f382)) & 0xFFF. When fA7 is -1: f09 = 1 and state = 0. When f03 is 2: packs the low 5 bits of the bytes at +0x64, +0x65 and +0x66 into f15E (the +0x64 byte | the +0x65 byte << 5 | the +0x66 byte << 10), then the bytes at +0x64 and +0x65 -= 4; if the +0x64 byte went negative as a signed byte, both bytes = 0 and f15E gets mask 0x8000. While f15E (as a halfword) is negative, the byte at +0x66 -= 1, clamped to 0 when it goes negative. */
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
        c1 = c0 + 1; /* PS1-layout: c1 points at the second byte of f64 */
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

/* The same function as st09's Stg_actor_hop_step (identical asm: tools/families.py). */
/* Dispatches the state, advances the three tint channels and updates
 * movement, collision and ground height. Height and collision checks select
 * animations or ground placement; the actor identity is unknown. */
void Stg_actor_hop_step(StgRec *rec) {
    s32 ground_height;
    StgHitC4 *blk;
    s8 blue; /* kept s8: s32 changes 23 lines (484 -> 480 bytes) */
    s32 next_blue;

    blk = (StgHitC4 *)((u8 *)rec + 0xC4); /* PS1-layout: the hit group at 0xC4 (the result word, then the flags byte at +6) */
    PS1_FN(StgFn, St1d_actor_hop_handlers[rec->state])(rec);
    if (rec->f03 == 2) {
        blue = *(s8 *)((u8 *)rec + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (blue == 0) {
            *(s16 *)((u8 *)rec + 0x15E) = -0x8000; /* PS1-layout */
            *((u8 *)rec + 0x66) = 0; /* PS1-layout */
            *((u8 *)rec + 0x65) = 0; /* PS1-layout */
            *((u8 *)rec + 0x64) = 0; /* PS1-layout */
        } else {
            rec->f15E = (*((u8 *)rec + 0x64) & 0x1F) | ((*((u8 *)rec + 0x65) & 0x1F) << 5) | ((blue & 0x1F) << 0xA); /* PS1-layout */
            *((u8 *)rec + 0x64) = *((u8 *)rec + 0x64) - 4; /* PS1-layout */
            *((u8 *)rec + 0x65) = *((u8 *)rec + 0x65) - 4; /* PS1-layout */
            if (*(s8 *)((u8 *)rec + 0x64) < 0) { /* PS1-layout */
                *((u8 *)rec + 0x64) = 0; /* PS1-layout */
                *((u8 *)rec + 0x65) = 0; /* PS1-layout */
                rec->f15E = rec->f15E | 0x8000;
            }
            if ((s16)rec->f15E & 0x8000) { /* kept as a reread: a cached local changes 26 lines (484 -> 480 bytes) */
                next_blue = *((u8 *)rec + 0x66) - 1; /* PS1-layout */
                *((u8 *)rec + 0x66) = next_blue; /* PS1-layout */
                if ((s8)next_blue < 0) {
                    *((u8 *)rec + 0x66) = 0; /* PS1-layout */
                }
            }
        }
    }
    Actor_anim_tick_b(rec);
    blk->contact_result = Contact_move_actor((u8 *)rec);
    ground_height = Record_height_probe((u8 *)rec);
    if (!(blk->hit_mask.b.flags & 0x40)) {
        if ((ground_height - ((StgMove *)rec)->pos2.y) >= 0x10) {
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
            rec->pos.y = ground_height;
            rec->f20 = (s32)((u32)ground_height << 0x10);
        }
    }
}

/* When fA6 is 1: f46 = -0x200, state = 1, f74 = 1 and Sound_queue_command_at(0x15F, pos). */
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

/* When fA7 is -1: fAC = 1 with Actor_anim_select_yaw_pose(rec, 1, 0), f44 = 0x50, f09 = 0, state = 0, f0F = 0, f385 = 0x78, the byte at +0x384 = 0 and fCA &= 0xFC. */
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
