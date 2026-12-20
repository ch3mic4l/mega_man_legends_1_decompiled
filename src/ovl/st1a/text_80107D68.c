#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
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
#include "stgqueue.h"
#include "gte.h"
#include "ovl/st1a_decls.h"
/* The Stg_actor_charge_at_player family (same asm, tools/families.py --extent): also st00, st09, st14, st1d. */
/* Switch on state, after clearing f330 when f33C has mask 0x02000000. Case 0 sets state = 1, fAC =
 * 2, f64 = 0, s->f04 = 5 and s->f08 from the table byte +0xA, then falls through. Cases 1 and 2
 * count s->f04 down (case 2 plays Sound_queue_command_at(0xB4, &pos) and sets state = 3 on expiry). Case 3
 * sets state = 4 and f64 = 0x100 when s->f04 < 4, then runs case 4 either way. Case 4 counts down;
 * once it is below 0 it enters case 5. Otherwise, when s->f14 has mask 0x02000000 it sets f09 = 6
 * and clears state and f0B; else it walks the record (Bearing_step_yaw toward the player,
 * Actor_move_by_heading, ground height from Record_height_probe) and sets f09 = 8, clears state and f0B when
 * pos.y differs from pos2.y by more than 0x20. Case 5 calls Pool_defer_class20_free when f03 has mask 0x20
 * and, when s->f04 goes below 0, sets s->f34 = 0x1E and s->f00 |= 1. */
void Stg_actor_charge_at_player(StgRec *rec) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 t;
    s32 d;
    s32 y;

    if (rec->f33C & 0x02000000) {
        rec->f330 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        rec->f64 = 0;
        s->f04 = 5;
        s->f08 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[s->f06 * 16 + 0xA];
    case 1:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 >= 0) {
            break;
        }
        rec->state = 2;
        s->f04 = 5;
    case 2:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 > 0) {
            break;
        }
        rec->state = 3;
        Sound_queue_command_at(0xB4, &rec->pos);
        if (*(u16 *)(u8 *)s & 0x20) {
            s->f04 = rec->f0D;
            *(u16 *)(u8 *)s &= 0xFFDF;
        } else {
            s->f04 = 0x2D;
        }
        break;
    case 3:
        if (s->f04 < 4) {
            rec->state = 4;
            rec->f64 = 0x100;
        }
    case 4:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            rec->state = 5;
            rec->anim_id += 1;
            s->f04 = 0xA;
            s->f08 = 0;
            /* the original jumps to case 5 here; the body is repeated so that cc1 cross-jumps it */
            if (rec->f03 & 0x20) {
                Pool_defer_class20_free((u8 *)rec);
            }
            s->f04 -= 1;
            if ((s16)(u16)s->f04 < 0) {
                s->f34 = 0x1E;
                *(u16 *)(u8 *)s |= 1;
            }
        } else {
            if (s->f14 & 0x02000000) {
                rec->f09 = 6;
                ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: clears state and f0B */
                break;
            }
            s->f44 = Bearing_step_yaw((SVECTOR *)((u8 *)rec + 0x14), (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, rec->f64); /* PS1-layout: an SVECTOR at the start of pos */
            rec->f56 = (rec->f56 + s->f44) & 0xFFF;
            Actor_move_by_heading((u8 *)rec, 0x300, 0, 0);
            s->f48 = Contact_move_actor((u8 *)rec);
            t = Record_height_probe((u8 *)rec);
            rec->pos.y = t;
            rec->f20 = (u32)t << 16;
            y = rec->pos.y;
            d = y - ((StgMove *)rec)->pos2.y;
            if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
                rec->f09 = 8;
                ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: clears state and f0B */
                rec->f03 |= 0x40;
                rec->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                s->f04 = -1;
            }
            if (s->f48 & 0xF00) {
                s->f04 = -1;
            }
        }
        break;
    case 5:
        if (rec->f03 & 0x20) {
            Pool_defer_class20_free((u8 *)rec);
        }
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            s->f34 = 0x1E;
            *(u16 *)(u8 *)s |= 1;
        }
        break;
    }
}

/* The Stg_actor_back_off_and_fire family (same asm, tools/families.py --extent; m7-extfam1 r1): also st09, st14, st1d. */
/* A five-step handler of the stage record (state 0 starts, 1 and 3 slide the record by an offset that follows the countdown at +0x32C and snap it back to the saved position when the ground drops by more than 0x20, 2 waits, 4 slides by 0xE0 and then sets bit 0 and the table byte). State 2 ends by calling Stg_actor_spawn_shot. */
void Stg_actor_back_off_and_fire(StgRec *record) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)record + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 ground_y;
    s32 dy;

    switch (record->state) {
    case 0:
        record->state = 1;
        record->anim_id = 0x15;
        s->f04 = 0xD;
        s->f08 = 0;
        Sound_queue_command_at(0xB1, &record->pos);
    case 1:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            record->state = 2;
            if (s->f06 != 0) {
                s->f04 = 0;
            } else {
                s->f04 = 0x10;
            }
        } else {
            Actor_move_by_heading((u8 *)record, -0x70, 0, 0);
            Contact_move_actor((u8 *)record);
            ground_y = Record_height_probe((u8 *)record);
            record->pos.y = ground_y;
            record->f20 = (u32)ground_y << 16;
            dy = record->pos.y - ((StgMove *)record)->pos2.y;
            if (dy >= 0 ? dy >= 0x21 : ((StgMove *)record)->pos2.y - record->pos.y >= 0x21) {
                record->pos = ((StgMove *)record)->pos2;
                ((StgMove *)record)->fix = ((StgMove *)record)->fix2;
            }
            break;
        }
    case 2:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 <= 0) {
            record->state = 3;
            record->anim_id += 1;
            s->f04 = 0xB;
            Stg_actor_spawn_shot(record);
        }
        break;
    case 3:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            record->state = 4;
            s->f04 = 6;
        } else {
            Actor_move_by_heading((u8 *)record, -(s16)s->f04 * 0x20, 0, 0);
            Contact_move_actor((u8 *)record);
            ground_y = Record_height_probe((u8 *)record);
            record->pos.y = ground_y;
            record->f20 = (u32)ground_y << 16;
            dy = record->pos.y - ((StgMove *)record)->pos2.y;
            if (dy >= 0 ? dy >= 0x21 : ((StgMove *)record)->pos2.y - record->pos.y >= 0x21) {
                record->pos = ((StgMove *)record)->pos2;
                ((StgMove *)record)->fix = ((StgMove *)record)->fix2;
            }
            break;
        }
    case 4:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            s->f34 = PS1_P(u8, PS1_P(u32, D_80098844)[record->f02])[s->f06 * 16 + 0xC];
            *(u16 *)(u8 *)s |= 1;
            break;
        }
        Actor_move_by_heading((u8 *)record, 0xE0, 0, 0);
        Contact_move_actor((u8 *)record);
        ground_y = Record_height_probe((u8 *)record);
        record->pos.y = ground_y;
        record->f20 = (u32)ground_y << 16;
        dy = record->pos.y - ((StgMove *)record)->pos2.y;
        if (dy >= 0 ? dy >= 0x21 : ((StgMove *)record)->pos2.y - record->pos.y >= 0x21) {
            record->pos = ((StgMove *)record)->pos2;
            ((StgMove *)record)->fix = ((StgMove *)record)->fix2;
        }
        break;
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

/* Mode 6 of the hopping +0x328 actor (entry 6 of its f09 table st1a St1a_actor_mode_handlers): a straight drop. The group counter +0x32C runs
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

/* Mode 7 of the hopping +0x328 actor (entry 7 of its f09 table st1a St1a_actor_mode_handlers): five hops backward over the byte table St1a_backward_hop_steps. Each
 * frame moves by (f44 * 16, f46 * 16, 0) along the heading (Actor_move_by_heading) with f44 = -0x10 and f46 = (St1a_backward_hop_steps[f0B + 1] - counter) * 8,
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
        ((StgGrp328 *)grp)->f04 = St1a_backward_hop_steps[0];
        flags = *(u16 *)grp;
        *(s16 *)(grp + 8) = 0; /* PS1-layout */
        *(u16 *)grp = flags & 0xFFF7;
        if (rec->f6E <= 0) {
            *(u16 *)grp = flags & 0xFFF3;
        }
    case 1:
        if (((StgGrp328 *)grp)->f04 < 0) {
            rec->state = 2;
        }
    case 2:
        count = *(u16 *)(grp + 4) - 1; /* PS1-layout */
        ((StgGrp328 *)grp)->f04 = count;
        step = St1a_back_hop_vertical_steps[rec->f0B] - count;
        rec->vel_y = step * 8;
        Actor_move_by_heading((u8 *)rec, rec->vel_x * 16, rec->vel_y * 16, 0);
        hit = Contact_move_actor((u8 *)rec);
        ((StgGrp328 *)grp)->f48 = hit;
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->vel_x = 0;
        }
        if (((StgGrp328 *)grp)->f48 & 0x1000) {
            Sound_queue_command_at(0xDE, &rec->pos);
            rec->f0B += 2;
            if (rec->f0B < 0xA) {
                rec->state = 1;
                rec->vel_x = -0x10;
                rec->anim_id += 1;
                ((StgGrp328 *)grp)->f04 = St1a_backward_hop_steps[rec->f0B];
                *(u16 *)grp |= 8;
            } else if (rec->f6E <= 0) {
                *(u16 *)grp |= 1;
            } else {
                rec->state = 3;
                rec->anim_id = 0x11;
                ((StgGrp328 *)grp)->f04 = 0x12;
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
        rec->f56 = (rec->f56 + ((StgGrp328 *)grp)->f44) & 0xFFF;
        break;
    }
}

/* Mode 8 of the hopping +0x328 actor (entry 8 of its f09 table st1a St1a_actor_mode_handlers): five hops forward, as Stg_actor_hops_back but with
 * f44 = 0x10 over the byte table St1a_forward_hop_steps, or f44 = 8 over St1a_slow_forward_hop_steps (plus f32A = 7 and f330 from byte 0xB of the kind row) when f03 has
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
            steps = St1a_slow_forward_hop_steps;
            grp->f3C = PS1_A(steps);
            rec->f32C = *steps;
            rec->f32A = 7;
            rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 0xB];
        } else {
            rec->vel_x = 0x10;
            grp->f3C = PS1_A(St1a_forward_hop_steps);
            rec->f32C = St1a_forward_hop_steps[0];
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

/* Mode 9 of the hopping +0x328 actor (entry 9 of its f09 table st1a St1a_actor_mode_handlers): walks at the player and picks the attack. Every frame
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
    s32 y;
    u32 flags;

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

/* Mode 0xA of the hopping +0x328 actor (entry 10 of its f09 table st1a St1a_actor_mode_handlers): a timed walk at the player, picked by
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

/* The turn pick of an actor slot (group at +0x328): the low nibble of the group halfword +0x32A is looked up in the running sum of the four byte limits St1a_turn_choice_weights (6, 4, 4, 2);
 * the index of the first sum it does not exceed (4 if none) sets the heading step +0x66 (0, +0x10, -0x10 for 0, 1, 2) with f09 = 2, or f09 = 0 for 3 and 4; clears +0xA. Returns 1.
 * The same function as st00's Stg_turn_pick_weighted (identical asm: tools/families.py). */
s32 Stg_turn_pick_weighted(StgRec *rec) {
    s16 sum = 0; /* a halfword: the asm sign-extends the sum after each add (shift-left / shift-right-arithmetic by 16); formlint: s32 gives 9 differing lines, 204 -> 192 B */
    s16 i = 0; /* a halfword, the same sign-extensions after each step and before each index (formlint: s32 gives 18 differing lines, 204 -> 176 B) */
    s32 nib = rec->f32A & 0xF;

    for (; i < 4; i++) {
        sum += St1a_turn_choice_weights[i];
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
                    grp->f44 = Bearing_between_svec((SVECTOR *)&St1a_take_hit_bearing_origin, (SVECTOR *)((u8 *)grp + 0x1C) /* PS1-layout: the address of +0x1C of the sub-record at +0x328 passed to Bearing_between_svec as amount byte pointer */);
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

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St1a_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St1a_near_actor_handlers[obj->f08])(obj);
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
    actor->f10 = PS1_A(D_80131B84);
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

/* An actor's per-frame step while the player is near (state 1 of St1a_near_actor_handlers, also called by Stg_near_actor_init at the end of setup): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St1a_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St1a_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. Two calls with the two kinds, not a
 * conditional kind: the single call with a ternary or a variable for the kind is 5 differing lines, 440 B vs 444 B.
 * The same function as st04's Stg_near_actor_step (identical asm: tools/families.py). */
void Stg_near_actor_step(StgRec *actor) {
    u32 *shape;
    StgSub *sub = &actor->sub;
    u8 anim; /* u32 or s32: 2 differing lines */
    s32 ground_y;

    shape = St1a_near_actor_draw_parameters[actor->f02];
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St1a_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            ground_y = Record_height_probe((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)ground_y << 0x10;
        }
        anim = actor->anim_id;
        if (actor->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)actor, anim, 0);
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
 * Runs the state handler of a stage record: calls the function that the table St1a_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_idle_state_handlers[obj->state])(obj);
}

/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC = Stg_near_stand_anim(f02), f350 = St1a_idle_wait_delays[f0E & 3][rand() & 0xF] and state++. */
void Stg_idle_wait_start(StgRec *record) {
    u8 *row = St1a_idle_wait_delays[record->f0E & 3];

    record->anim_id = Stg_near_stand_anim(record->f02);
    record->f350 = row[rand() & 0xF];
    record->state++;
}

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Decrements f350. When it reaches 0: f350 = 0x78 if f02 == 0x49, else 1; fAC =
 * Stg_near_action_anim(f02); state++. */
void Stg_idle_wait(StgRec *record) {
    record->f350--;
    if (record->f350 == 0) {
        if (record->f02 == 0x49) {
            record->f350 = 0x78;
        } else {
            record->f350 = 1;
        }
        record->anim_id = Stg_near_action_anim(record->f02);
        record->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * When f350 == 0 or the decremented f350 reaches 0, and fA7 < 0: if f02 == 0x49, fAC = 9 and
 * state++; otherwise state = 0. */
void Stg_idle_action_end(StgRec *record) {
    if (record->f350 == 0 || --record->f350 == 0) {
        if (record->fA7 < 0) {
            if (record->f02 == 0x49) {
                record->anim_id = 9;
                record->state++;
            } else {
                record->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * When fA7 < 0, sets state = 0. */
void Stg_idle_anim_wait(StgRec *record) {
    if (record->fA7 < 0) {
        record->state = 0;
    }
}

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St1a_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_near_mode1_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E and f366 = f0E * 8, f44 = Stg_near_move_speed(rec, 1), f46 = f48 = 0, state++. */
void Stg_near_mode1_begin(StgRec *record) {
    record->f35C = 0;
    record->f35E = record->f366 = record->f0E * 8;
    record->vel_x = Stg_near_move_speed(record, 1);
    record->vel_y = 0;
    record->vel_z = 0;
    record->state++;
}

/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s = St1a_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)]. Case 0 sets fAC = Stg_near_walk_anim(f02) and
 * f44 = Stg_near_move_speed(rec, 1). Case 1 sets fAC = Stg_near_stand_anim(f02) and uses row St1a_near_mode1_delays[1].
 * Any other value: when tail f16 equals (s16)tail f1E, s = 0xFF and nothing else changes;
 * otherwise fAC = Stg_near_walk_anim(f02), f64 = tail heading (fA when f14 != 0, else (fA + 0x800) &
 * 0xFFF) and the row is St1a_near_mode1_turn_delays. Then the tail f8 = row[rand() & 0xF] (also for s = 0xFF), and
 * unless s is 0xFF, state += s + 1. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St1a_near_mode1_delays[0];
    u8 *idx = St1a_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    switch (s) {
    case 0:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        rec->vel_x = Stg_near_move_speed(rec, 1);
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St1a_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St1a_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(rec, f44, 0, 0). When --f35E reaches 0, f64 = (low nibble of f0F if f35C !=
 * 0, else high nibble) << 8 and state = 5. Otherwise, when --f350 reaches 0, state = 1. Otherwise,
 * when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, fAC = Stg_near_stand_anim(f02), f350 = 0x3C and state
 * = 9. */
void Stg_near_mode1_walk(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (--rec->f35E == 0) {
        /* NEEDED (formlint): reread `rec->f0F` x2 cached in a new local of the field's own type: 12 differing lines, size 228 -> 216 B. */
        rec->f64 = ((rec->f35C != 0) ? ((u8)rec->f0F & 0xF) : ((u8)rec->f0F >> 4)) << 8;
        rec->state = 5;
    } else if (--rec->f350 == 0) {
        rec->state = 1;
    } else if (Stg_player_in_front_box(rec, 0x40, 0x64) != 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->f350 = 0x3C;
        rec->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: state = 1, f35C = 1 - f35C, f35E = f366
 * - f35E. Regardless, f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *record) {
    s16 delta;

    delta = Bearing_step_toward_angle(record->f64, record->f56, 0x40);
    if (delta == 0) {
        record->state = 1;
        record->f35C = 1 - record->f35C;
        record->f35E = record->f366 - record->f35E;
    }
    record->f56 = (record->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: f350 = 0x14, fAC = Stg_near_stand_anim(f02),
 * state++. Regardless, f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *record) {
    s16 delta = Bearing_step_toward_angle(record->f64, record->f56, 0x40);

    if (delta == 0) {
        record->f350 = 0x14;
        record->anim_id = Stg_near_stand_anim(record->f02);
        record->state++;
    }
    record->f56 = (record->f56 + delta) & 0xFFF;
}

/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Decrements f350. When it reaches 0: fAC = Stg_near_action_anim(f02), f350 = 0x46, state++. */
void Stg_near_mode1_action_start(StgRec *record) {
    record->f350--;
    if (record->f350 == 0) {
        record->anim_id = Stg_near_action_anim(record->f02);
        record->f350 = 0x46;
        record->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * Two separate tests. When fA7 < 0 and f02 != 0x49, fAC = Stg_near_stand_anim(f02). When the tail f8
 * decremented reaches 0: for f02 == 0x49, fAC = 9 and state = 10, otherwise fAC =
 * Stg_near_walk_anim(f02) and state++; then f64 = tail heading (fA when f14 != 0, else (fA + 0x800) &
 * 0xFFF) and tail f16 = tail f1E. */
void Stg_near_mode1_action_wait(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */

    if (rec->fA7 < 0 && rec->f02 != 0x49) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
    if (--t->countdown == 0) {
        if (rec->f02 == 0x49) {
            rec->anim_id = 9;
            rec->state = 10;
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->state++;
        }
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 12 differing lines, size 232 -> 216 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * Turns f56 toward f64 by delta = Bearing_step_toward_angle(f64, f56, 0x40) (always applied, mod 0x1000). When
 * delta is 0: state = 1; and only when f35C != 0, pos = f354, fix is recomputed from pos (<< 16)
 * and f56 = f352; then f35C = 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if (delta == 0) {
        rec->state = 1;
        if (rec->f35C != 0) {
            rec->pos = rec->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            rec->f56 = rec->f352;
        }
        rec->f35C = 1 - rec->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * When --f350 reaches 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, then f350 = 0x3C when f35E
 * >= f366 - 5, else fAC = Stg_near_walk_anim(f02), state = 4 and f64 = (f56 + 0x800) & 0xFFF; if it is
 * zero, state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *record) {
    if (--record->f350 == 0) {
        if (Stg_player_in_front_box(record, 0x40, 0x64)) {
            if (record->f35E >= record->f366 - 5) {
                record->f350 = 0x3C;
            } else {
                record->anim_id = Stg_near_walk_anim(record->f02);
                record->state = 4;
                record->f64 = (record->f56 + 0x800) & 0xFFF;
            }
        } else {
            record->state = 1;
        }
    }
}

/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When fA7 < 0, sets state = 8 and fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *record) {
    if (record->fA7 < 0) {
        record->state = 8;
        record->anim_id = Stg_near_walk_anim(record->f02);
    }
}

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St1a_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Clears f35C, f35E, f362, f46 and f48, increments state, and sets f366 and f360 to f0E << 3. */
void Stg_near_mode2_begin(StgRec *rec) {
    u32 state = rec->state;
    u32 e = rec->f0E;
    s32 v;
    rec->f35C = 0;
    rec->f35E = 0;
    rec->f362 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    state++;
    v = e << 3;
    rec->f366 = v;
    rec->f360 = v;
    rec->state = state;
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
 * Chooses a state action from St1a_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected St1a_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    /* device: row address held across rand() (D7), refused */
    u8 *countdowns = St1a_near_mode2_delays[0];
    s32 action = St1a_near_mode2_action_choices[rand() & 0xF];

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
        countdowns = St1a_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St1a_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St1a_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * When f362 == 0 and f35C == 0 and f360 == f366: f56 = f352, pos = f354 and fix is recomputed from
 * pos (<< 16). When f362 != 0 and f35C == 0 and f360 == 1: f56 = (f352 + 0x800) & 0xFFF, pos is
 * taken from the tail position at +0xC and fix recomputed. Regardless, it then calls
 * Actor_move_by_heading(rec, f44, 0, 0) and decrements f360. At 0: f64 = (f56 + 0x800) & 0xFFF, f35E = 1 -
 * f35E, state = 1. Otherwise --f350 reaching 0 sets state = 1, and a nonzero Stg_player_in_front_box(rec,
 * 0x40, 0x64) sets fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 6. */
void Stg_near_mode2_walk(StgRec *record) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)record + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (record->f362 == 0) {
        if ((record->f35C == 0) && (record->f360 == record->f366)) {
            record->f56 = record->f352;
            record->pos = record->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as record->f362, so this is always true here); record->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            record->f56 = (tail->home_heading + 0x800) & 0xFFF;
            record->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            record->f1C = (s32)((u32)(s32)record->pos.x << 16);
            record->f20 = (u32)(s32)record->pos.y << 16; /* the position's y, between x and z */
            record->f24 = (u32)(s32)record->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)record, record->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        record->f64 = (record->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        record->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            record->state = 1;
        } else if (Stg_player_in_front_box(record, 0x40, 0x64)) {
            record->anim_id = Stg_near_stand_anim(record->f02);
            tail->countdown = 0x3C;
            record->state = 6;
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
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When delta is 0: f35C = 1 - f35C only if f35E != 0;
 * state = 1; f362 = 1 - f362; f360 = f366 - f360 + 1. Regardless, f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *record) {
    s32 delta = Bearing_step_toward_angle(record->f364, record->f56, record->f350);

    if ((s16)delta == 0) {
        if (record->f35E != 0) {
            record->f35C = 1 - record->f35C;
        }
        record->state = 1;
        record->f362 = 1 - record->f362;
        record->f360 = record->f366 - record->f360 + 1;
    }
    record->f56 = (record->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * When --f350 reaches 0: if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, fAC = Stg_near_walk_anim(f02),
 * f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise state = 1. */
void Stg_near_mode2_blocked_wait(StgRec *record) {
    if (--record->f350 == 0) {
        if (Stg_player_in_front_box(record, 0x40, 0x64)) {
            record->anim_id = Stg_near_walk_anim(record->f02);
            record->f350 = 0x64;
            record->state = 5;
            record->f364 = (record->f56 + 0x800) & 0xFFF;
        } else {
            record->state = 1;
        }
    }
}

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St1a_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(rec, 1), f46 = f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and
 * state++. */
void Stg_wander_init(StgRec *record) {
    record->vel_x = Stg_near_move_speed(record, 1);
    record->vel_y = 0;
    record->vel_z = 0;
    record->f35C = record->f0E * 0x10;
    record->f35E = record->f0F * 0x10;
    record->state++;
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
void Stg_wander_pick(StgRec *record) {
    StgSubBox *t = (StgSubBox *)((u8 *)record + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (record->f02 == 0x2A) {
        row = St1a_wander_kind_2A_action_choices;
        away = St1a_wander_kind_2A_fast_walk_choices;
        wait = St1a_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St1a_wander_action_choices;
        away = St1a_wander_fast_walk_choices;
        wait = St1a_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((record->f0D & 8) || away[rand() & 0xF] != 0) {
            record->anim_id = 2;
            record->vel_x = Stg_near_move_speed(record, 2);
        } else {
            record->anim_id = Stg_near_walk_anim(record->f02);
            record->vel_x = Stg_near_move_speed(record, 1);
        }
        break;
    case 1:
        record->anim_id = Stg_near_stand_anim(record->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = record->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = record->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            record->vel_x = Stg_near_move_speed(record, 1);
            record->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        record->f64 = rand() & 0xFFF;
        record->anim_id = Stg_near_walk_anim(record->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = record->state + 1;

        record->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: for f02 == 0x2A, f360 = state, f362 = fAC and
 * state = 6, otherwise state = 1; then it returns. Otherwise it moves with Actor_move_by_heading and
 * clamps pos.x to f354.x +/- f35C (on a clamp: state = 5, f366 = 2, f64 = 0x1000 - f56, f350 +=
 * 0xA) and pos.z likewise with the tail halfword f16 (state = 5, f64 = (0x800 - f56) & 0xFFF, tail
 * f1E = 2, tail f8 += 0xA). Then fix is recomputed from pos and --tail f8 reaching 0 sets state =
 * 1. */
void Stg_wander_walk(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        if (rec->f02 == 0x2A) {
            u32 old = rec->state;

            rec->state = 6;
            rec->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            rec->f362 = (u8)rec->anim_id;
            return;
        }
        rec->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    lo = rec->f354.x;
    half = rec->f35C;
    cur = rec->pos.x;
    if ((lo + half) < cur) {
        rec->pos.x = lo + half;
        rec->state = 5;
        rec->f366 = 2;
        /* NEEDED (formlint): reread `rec->f56` x4 cached in a new local of the field's own type: 11 differing lines, size 416 -> 412 B. */
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    } else if (cur < (lo - half)) {
        rec->pos.x = lo - half;
        rec->state = 5;
        rec->f366 = 2;
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = rec->pos.z;
    if ((lo2 + half2) < cur2) {
        rec->pos.z = lo2 + half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        rec->pos.z = lo2 - half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    if (--t->countdown == 0) {
        rec->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box is nonzero, f360 = state, f362 = fAC, state = 6 and fAC = Stg_near_stand_anim(f02).
 * When it is zero, --f350 reaching 0 sets state = 1, then Actor_move_by_heading moves the record and f56 =
 * (f56 + 0x80) & 0xFFF. */
void Stg_wander_circle(StgRec *rec) {
    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        rec->f360 = rec->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        rec->f362 = (u8)rec->anim_id;
        rec->state = 6;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    } else {
        if (--rec->f350 == 0) {
            rec->state = 1;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f56 = (rec->f56 + 0x80) & 0xFFF;
    }
}

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = Bearing_step_toward_angle(f64, f56, 0x40) (s16). When delta is 0, state = f366. Regardless, f56 =
 * (f56 + delta) & 0xFFF. */
void Stg_wander_turn(StgRec *record) {
    s16 delta;

    delta = Bearing_step_toward_angle(record->f64, record->f56, 0x40);
    if (delta == 0) {
        record->state = record->f366;
    }
    record->f56 = (record->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state = 5. */
void Stg_wander_turn_away(StgRec *record) {
    record->f64 = (record->f56 + 0x800) & 0xFFF;
    record->anim_id = Stg_near_walk_anim(record->f02);
    record->f366 = 1;
    record->state = 5;
}

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St1a_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_near_mode4_step_handlers[obj->sub.cnt])(obj);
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
 * Turns f56 toward the player (Player_work_pos) by at most sub.f6; when fA7 < 0 it also sets fAC =
 * Stg_near_stand_anim(f02) and decrements sub.cnt. Separately, when D_800987B0[0] is 0: sub.cnt = 3,
 * mask 0x0004 of sub.flags is cleared and fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        rec->sub.cnt = 3;
        rec->sub.flags &= 0xFFFB;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns u8. Switch on sub.f2. Case 1 returns 1 when state is 4, 5 or 8, else 0. Case 3 returns 1
 * when state is 4 or 5, else 0. Any other value returns 0. */
u8 Stg_near_face_skip_turn_back(StgRec *rec) {
    s32 s;

    switch (rec->sub.f2) {
    case 1:
        s = rec->state;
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
        s = rec->state;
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
 * Runs the state handler of a stage record: calls the function that the table St1a_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_near_mode5_step_handlers[obj->sub.cnt])(obj);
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
 * Runs the state handler of a stage record: calls the function that the table St1a_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Saves sub.f4 = f56 and sub.f2 = fAC, then r = Stg_player_in_front_box(rec, 0xFA, 0xC8). When r is nonzero:
 * fAC = Stg_near_stand_anim(f02), sub.f6 = |Bearing_step_yaw(pos, player, f56, 0x800)| >> 3, sub.cnt++ and
 * k = f0C. When r is 0: sub.f6 = (Bearing_step_yaw(..., 0x20) > 0), fAC = 3 if that is set, else 4,
 * sub.cnt = 4 and k = f0C + 1. Always ends with Player_post_request(&pos, 0, 0, k). */
void Stg_near_mode6_begin(StgRec *rec) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 k;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    r = Stg_player_in_front_box(rec, 0xFA, 0xC8);
    sub = &rec->sub;
    if (r) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 340 -> 332 B; cast `(s16)` removed: 6 differing lines, size 340 -> 336 B. */
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                                                                      /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 340 -> 332 B. */
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3);
        sub->cnt++;
        /* NEEDED (formlint): cast `(u8)` removed: 1 differing line. */
        k = (u8)rec->f0C;
    } else {
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 340 -> 336 B. */
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x20) > 0;

        sub->f6 = g;
        rec->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)rec->f0C + 1;
    }
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)k);
}

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] is 0: clears mask 0x0004 of sub.flags, sets fAC = 5 if sub.f6 != 0 else 6,
 * and sub.cnt++. */
void Stg_near_mode6_behind_wait(StgRec *record) {
    StgSub *s = &record->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            record->anim_id = 5;
        } else {
            record->anim_id = 6;
        }
        s->cnt++;
    }
}

/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When fA7 < 0: fAC is set from Stg_near_stand_anim(f02) and then overwritten with sub.f2; sub.flags |=
 * 2; f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *record) {
    if (record->fA7 < 0) {
        record->anim_id = Stg_near_stand_anim(record->f02);
        record->anim_id = record->sub.f2;
        record->sub.flags |= 2;
        record->f09 = record->f0D & 7;
    }
}

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1a_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Saves sub.f4 = f56 and sub.f2 = fAC, sets D_800B51B9 = 0x10 and D_800B51BA = 0 and clears mask
 * 0x02 of the player's f00. Then builds a point at pos with y lowered by 0x30 and calls
 * Camera_move_start_scene_hold(point, 0x100, heading to the player from Bearing_between_svec, D_800A396C
 * + 0x6C). Sets fAC = Stg_near_stand_anim(f02), sub.f6 = |turn| >> 3 and sub.cnt++. */
void Stg_near_mode7_camera_begin(StgRec *record) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    record->sub.f4 = record->f56;
    record->sub.f2 = record->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&record->pos;
    v[0] = record->pos.x;
    v[1] = record->pos.y - 0x30;
    v[2] = record->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    record->anim_id = Stg_near_stand_anim(record->f02);
    sub = &record->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&pl->pos, record->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&pl->pos, record->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)&pl->pos, record->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0: Player_post_request(&pos, 0xD, 0, f0C) and sub.cnt++. Regardless, f56 turns
 * toward the player by at most sub.f6. */
void Stg_near_mode7_request_post(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&rec->pos), 0xD, 0, (u8)rec->f0C);
        rec->sub.cnt++;
    }
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->sub.f6)) & 0xFFF;
}

/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Turns f56 toward Player_work_pos by at most sub.f6. Then, when D_800987B0[0] is 0: clears mask 0x0004
 * of sub.flags, sub.cnt += 2, fAC = Stg_near_stand_anim(f02) and Camera_move_end_scene_restore().
 * Otherwise, when Game_work == 6, sub.cnt++. */
void Stg_near_mode7_face_track(StgRec *record) {
    record->f56 = (record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)Player_work_pos, record->f56, record->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        record->sub.flags &= 0xFFFB;
        record->sub.cnt += 2;
        record->anim_id = Stg_near_stand_anim(record->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        record->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work == 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and sub.cnt--. */
void Stg_near_mode7_play_wait(StgRec *record) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        record->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (delta is 0 or f0D has mask 0x80) and
 * Camera_is_blending() is 0: D_800B51B9 = D_800B51BA = 0, the player's f00 |= 2, fAC = sub.f2,
 * sub.flags |= 2 and f09 = f0D & 7. Regardless, f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *record) {
    StgSub *sub = &record->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, record->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)record->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            record->anim_id = sub->f2;
            sub->flags |= 2;
            record->f09 = (u8)record->f0D & 7;
        }
    }
    record->f56 = (record->f56 + (s16)delta) & 0xFFF;
}

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St1a_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St1a_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Sets fAC = 8, sub.cnt++, sub.f4 = f56, sub.f2 = the previous fAC and sub.f6 = |turn toward
 * Player_work_pos| >> 3, then calls Player_post_request(&pos, 0, 0, f0C). */
void Stg_near_mode8_face_begin(StgRec *rec) {
    StgSub *sub;
    u8 old = rec->anim_id;

    rec->anim_id = 8;
    rec->sub.cnt++;
    rec->sub.f4 = rec->f56;
    rec->sub.f2 = old;
    sub = &rec->sub;
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)rec->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Turns f56 toward Player_work_pos by sub.f6. When D_800987B0[0] is 0: fAC = 9, clears mask 0x0004 of
 * sub.flags and sub.cnt++. */
void Stg_near_mode8_face_track(StgRec *record) {
    record->f56 = (record->f56 + Bearing_step_yaw((SVECTOR *)&record->pos, (SVECTOR *)Player_work_pos, record->f56, record->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        record->anim_id = 9;
        record->sub.flags &= 0xFFFB;
        record->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When fA7 < 0 and delta is 0: fAC is set from
 * Stg_near_stand_anim(f02) and then overwritten with sub.f2; sub.flags |= 2; f09 = f0D & 7. Regardless,
 * f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *record) {
    s32 delta = Bearing_step_toward_angle(record->sub.f4, record->f56, record->sub.f6);

    if (record->fA7 < 0 && (s16)delta == 0) {
        record->anim_id = Stg_near_stand_anim(record->f02);
        record->anim_id = record->sub.f2;
        record->sub.flags |= 2;
        record->f09 = record->f0D & 7;
    }
    record->f56 = (record->f56 + (s16)delta) & 0xFFF;
}

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * Only when the record whose address is the word D_800B5334 equals the argument: f09 = 6 (f02 ==
 * 0x34), 7 (0x11), 8 (0x49) or 4 (otherwise), sub.cnt = 0 and sub.flags = (sub.flags | 4) &
 * 0xFFFD. */
void Stg_near_selected_mode_set(StgRec *rec) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &rec->sub;
    if (obj == rec) {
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
 * Switch on the low byte of the argument. 0, 0x39 and 0x50 return 0; 0x11 returns 1; 0x2A returns
 * 9; 0x53 returns (rand() & 1) | 8; anything else returns 8. */
s32 Stg_near_action_anim(s32 kind) {
    switch (kind & 0xFF) {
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
s32 Stg_near_stand_anim(s32 kind) {
    return (kind & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 when the low byte of the argument is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)mode is not 1: returns 0x40 for f02 == 0x2A, 0x140 for f02 == 5, else 0x180. When mode
 * is 1: returns St1a_near_walk_speeds[f02] (s16). */
s16 Stg_near_move_speed(StgRec *rec, s32 mode) {
    /* Caching all three f02 reads gives 5 differing lines (80 B either way). */
    if ((u8)mode != 1) {
        if (rec->f02 == 0x2A) {
            return 0x40;
        }
        if (rec->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St1a_near_walk_speeds[rec->f02];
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

/* Steps the actor, enables its animation alternation on the scene 14 cues and advances its phase in scene 15.
 * Updates the animation and queues visible work. */
void MainGate_step_scene_14_actor(ObjHdr *header) {
    MainGateScene14Work *work;

    ((StgMove *)header)->pos2 = ((StgMove *)header)->pos;
    ((StgMove *)header)->fix2 = ((StgMove *)header)->fix;
    ((StgMove *)header)->rot2 = ((StgMove *)header)->rot;
    work = (MainGateScene14Work *)&((StgRec *)header)->sub;
    ((StgRec *)header)->prev_anim_id = ((StgRec *)header)->anim_id;
    switch (((StgRec *)header)->f08) {
    case 0:
        MainGate_init_scene_14_actor((StgRec *)header, work);
        break;
    case 1:
        if (D_800C4C51 == 14) {
            switch (D_800C4C58) {
            case 0xB9:
            case 0x2B2:
            case 0x334:
            case 0x186:
            case 0x50:
            case 0x7D:
            case 0x3C:
                ((MainGateScene14Work *)&((StgRec *)header)->sub)->active = 1; /* original store uses the actor base */
                break;
            case 0x382:
            case 0x320:
            case 0x288:
            case 0x163:
            case 0xA8:
            case 0x6E:
            case 0x46:
            case 0x1E:
                work->active = 0;
                break;
            }
        } else if (D_800C4C51 == 15) {
            ((StgRec *)header)->f08++;
        }
        break;
    }
    MainGate_step_scene_14_actor_clips((StgRec *)header, work);
    if ((u8)((StgRec *)header)->anim_id != ((StgRec *)header)->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)header, (u8)((StgRec *)header)->anim_id, work->clip_flags);
    } else {
        Actor_anim_tick_b((StgRec *)header);
    }
    if (((StgRec *)header)->f00 & 2) {
        Shadow_queue_actor((u8 *)header, 0x24, 0x200, 0);
    }
}

/* Starts the scene actor at scale 0x200 with clip 1 and animation alternation enabled. */
void MainGate_init_scene_14_actor(StgRec *actor, MainGateScene14Work *work) {
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f78 = 0;
    actor->anim_id = 1;
    actor->prev_anim_id = 0xFF;
    work->clip_flags = 0;
    work->active = 1;
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}

/* Alternates clip selectors 7 and 8 every four updates while enabled. Uses selector 7 when inactive. */
void MainGate_step_scene_14_actor_clips(StgRec *actor, MainGateScene14Work *work) {
    /* Widening the selector gives 6 differing lines (92 B either way). */
    u8 next_value;

    if (work->active == 0) {
        actor->f114 = 7U;
        return;
    }
    if (!(actor->f0E & 3)) {
        next_value = 7;
        if (actor->f114 == 7) {
            next_value = 8;
        }
        actor->f114 = next_value;
    }
    actor->f0E = (actor->f0E + 1);
}

extern u32 St1a_scene_actor_kinds[];
extern u32 St1a_scene_actor_draw_parameters[];

typedef void StgFnSceneSub(StgRec *, StgRec *, s16 *);

/* Saves the previous motion and runs the handler for the actor kind.
 * Starts a changed animation or advances the current one, then queues
 * a visible actor using the draw entry for its kind. */
void MainGate_step_scene_actor_kind_table(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    u8 animation; /* unsigned copy of fAC (the field is s8, the original loads it with lbu): widening it to u32/s32 changes 1 line */

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    PS1_FN(StgFnSceneSub, St1a_scene_actor_kinds[actor->f03])(actor, (StgRec *)D_800C4C48 /* PS1-layout: the scene actor, taken as a StgRec pointer by these handlers */, (s16 *)&actor->sub);
    animation = actor->anim_id; /* read again after the call: caching fAC in the local before it changes 46 lines and grows the function from 284 to 288 bytes */
    if (animation != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, (s32)animation, (s32)(s16)actor->sub.flags);
    } else {
        Actor_anim_tick_b(actor);
    }
    if (actor->f00 & 2) {
        Shadow_queue_actor((u8 *)actor, (s32)St1a_scene_actor_draw_parameters[actor->f03], 0x200, 0);
    }
}

extern u32 St1a_scene_actor_model_kinds[5];
extern u16 St1a_scene_actor_start_anims[];

/* Loads the actor model and starting animation from the kind tables.
 * Sets the scale and colour and clears the cue and animation-entry fields. */
void MainGate_init_kind_table_actor(StgRec *actor, s16 *sub) {
    actor->f00 |= 2;
    actor->f02 = St1a_scene_actor_model_kinds[actor->f03];
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->f02 = 0x30;
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
    actor->f78 = 0; /* store order f78, fAC, fAD kept for the match */
    actor->anim_id = St1a_scene_actor_start_anims[actor->f03];
    actor->prev_anim_id = 0xFF;
    *sub = 0;
    actor->f08 = 1;
    actor->f09 = 0;
    actor->state = 0;
    actor->f0B = 0;
}

/* Initializes the actor and waits for frame 1 of cue 0x11.
 * Kind 0 turns and moves along X. Kind 1 only turns. */
void MainGate_step_actor_kinds_00_01(StgRec *actor, StgRec *scene, s16 *sub) {
    switch (actor->f08) {
    case 0:
        MainGate_init_kind_table_actor(actor, sub);
        break;
    case 1:
        if (scene->f09 == 0x11 && scene->f10 == 1) {
            if (actor->f03 == 0) {
                actor->f56 = 0x400;
                actor->pos.x = (u16)actor->pos.x - 0x28; /* NEEDED: pos.x is re-read at each use (a local copy changes the codegen) */
                actor->f1C = (u32)(s32)actor->pos.x << 16;
            } else {
                actor->f56 = 0x800;
            }
            actor->f09++;
        }
        break;
    case 2: /* empty: with only cases 0 and 1 cc1 compiles a compare chain in case order, not the original's tree (the same stacked arm as st00's MainGate_step_kind_16_joint_bursts) */
        break;
    }
}
