#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "psyq/libgpu.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St09_pool_20_handler_rows[];
extern u8 St09_pool_40_handler_rows[];
extern u8 St09_pool_60_handlers[];
extern u8 St09_effect_kind_handlers[];
extern u8 St09_pool_C0_handlers[];
extern u8 St09_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s32 D_800989FC;
void St09_entry_setup_set_flag_16(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St09_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0(StgRec *arg0);
extern u32 St09_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 St09_spawned_slot_mask;
extern u32 St09_spawned_slot_actors[];
void Stg_spawn_queue_run_slot(s8 arg0);
void St09_defer_record_3C0_free_3A48(u8 *arg0);

extern u32 D_80098844;

/* The group at 0x328 of the record as this file's boss-like actors see it (PS1-layout, offsets from 0x328): flags, a countdown at +4, the table row index at +6,
 * a halfword at +8, a flags word at +0x14, a halfword at +0x34, the turn step at +0x44 and the probe result at +0x48. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[2];
    s16 timer;      /* 0x04 */
    s16 desc_row;        /* 0x06 */
    s16 attack;        /* 0x08 */
    u8 pad0A[0xA];
    u32 hit;        /* 0x14 */
    u8 pad18[0x1C];
    s16 fire_cooldown;        /* 0x34 */
    u8 pad36[0xE];
    s16 turn_step;        /* 0x44 */
    u8 pad46[2];
    s32 move_hits;        /* 0x48 */
} Stg09Grp48;
PS1_LAYOUT(Stg09Grp48, 0x4C);

void Stg_actor_spawn_shot(StgRec *arg0);

/* Entry 3 of the +0x328 actor's f09 table (st09 St09_actor_mode_handlers; Stg_bounce_update is entry 5): winds up (sound 0xB4, 0x2D frames or
 * f0D), then charges, turning toward the player (Bearing_step_yaw) and moving 0x300 per frame on the ground. A hit (+0x33C mask
 * 0x02000000) sends it to f09 6, a ledge to f09 8; when the charge runs out it recovers for 0xA frames and sets group flag 1. */
void Stg_actor_charge_at_player(StgRec *r) {
    Stg09Grp48 *g = (Stg09Grp48 *)((u8 *)r + 0x328); /* PS1-layout */
    PL_WORK *pl;
    s32 step;
    s32 y;
    s32 y2;
    s32 d;

    if (r->f33C & 0x02000000) {
        r->f330 = 0;
    }
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 2;
        r->f64 = 0;
        g->timer = 5;
        g->attack = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[g->desc_row * 16 + 0xA]; /* PS1-layout: descriptor row (16 bytes), byte +0xA */
        /* fallthrough */
    case 1:
        g->timer--;
        if (g->timer >= 0) {
            return;
        }
        r->state = 2;
        g->timer = 5;
        /* fallthrough */
    case 2:
        g->timer--;
        if (g->timer > 0) {
            return;
        }
        r->state = 3;
        Sound_queue_command_at(0xB4, &r->pos);
        if (g->flags & 0x20) {
            g->timer = r->f0D;
            g->flags &= 0xFFDF;
            return;
        }
        g->timer = 0x2D;
        return;
    case 3:
        if (g->timer < 4) {
            r->state = 4;
            r->f64 = 0x100;
        }
        /* fallthrough */
    case 4:
        g->timer--;
        if (g->timer < 0) {
            r->state = 5;
            r->anim_id++;
            g->timer = 0xA;
            g->attack = 0;
        } else {
            if (g->hit & 0x02000000) {
                r->f09 = 6;
                STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                return;
            }
            pl = (PL_WORK *)Player_work;
            step = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
            g->turn_step = step;
            r->f56 = (r->f56 + step) & 0xFFF;
            Actor_move_by_heading((u8 *)r, 0x300, 0, 0);
            g->move_hits = Contact_move_actor((u8 *)r);
            r->pos.y = Record_height_probe((u8 *)r);
            /* NEEDED (formlint): pos.y read again for f20 and y; cached, 17 differing lines. */
            r->f20 = (u32)(s32)r->pos.y << 16;
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                r->f09 = 8;
                STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                r->f03 |= 0x40;
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                g->timer = -1;
            }
            if (g->move_hits & 0xF00) {
                g->timer = -1;
            }
            return;
        }
        /* fallthrough */
    case 5:
        if (r->f03 & 0x20) {
            Pool_defer_class20_free((u8 *)r);
        }
        g->timer--;
        if (g->timer < 0) {
            g->fire_cooldown = 0x1E;
            g->flags |= 1;
        }
        break;
    }
}

/* Entry 4 of the +0x328 actor's f09 table (st09 St09_actor_mode_handlers): steps back (sound 0xB1, Actor_move_by_heading -0x70) on the ground, pauses,
 * fires a shot (Stg_actor_spawn_shot, the class 0x60 pool) while recoiling, then steps forward (0xE0) and sets group flag 1 with the
 * halfword +0x35C from the kind's descriptor row (byte 0xC). */
void Stg_actor_back_off_and_fire(StgRec *r) {
    Stg09Grp48 *g = (Stg09Grp48 *)((u8 *)r + 0x328); /* PS1-layout */
    u8 b;
    s16 y;
    s16 y2;
    s32 d;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0x15;
        g->timer = 0xD;
        g->attack = 0;
        Sound_queue_command_at(0xB1, &r->pos);
        /* fallthrough */
    case 1:
        g->timer--;
        if (g->timer < 0) {
            r->state = 2;
            if (g->desc_row != 0) {
                g->timer = 0;
            } else {
                g->timer = 0x10;
            }
        } else {
            Actor_move_by_heading((u8 *)r, -0x70, 0, 0);
            Contact_move_actor((u8 *)r);
            r->pos.y = Record_height_probe((u8 *)r);
            r->f20 = (u32)(s32)r->pos.y << 16;
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g->timer--;
        if (g->timer > 0) {
            return;
        }
        r->state = 3;
        r->anim_id++;
        g->timer = 0xB;
        Stg_actor_spawn_shot(r);
        return;
    case 3:
        g->timer--;
        if (g->timer < 0) {
            r->state = 4;
            g->timer = 6;
        } else {
            Actor_move_by_heading((u8 *)r, -g->timer * 0x20, 0, 0);
            Contact_move_actor((u8 *)r);
            r->pos.y = Record_height_probe((u8 *)r);
            r->f20 = (u32)(s32)r->pos.y << 16;
            y = r->pos.y;
            y2 = ((StgMove *)r)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
            }
            return;
        }
        /* fallthrough */
    case 4:
        g->timer--;
        if (g->timer < 0) {
            b = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[g->desc_row * 16 + 0xC]; /* PS1-layout: descriptor row (16 bytes), byte +0xC */
            g->flags |= 1;
            g->fire_cooldown = b;
            return;
        }
        Actor_move_by_heading((u8 *)r, 0xE0, 0, 0);
        Contact_move_actor((u8 *)r);
        r->pos.y = Record_height_probe((u8 *)r);
        r->f20 = (u32)(s32)r->pos.y << 16;
        y = r->pos.y;
        y2 = ((StgMove *)r)->pos2.y;
        d = y - y2;
        if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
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

/* Mode 6 of the hopping +0x328 actor (entry 6 of its f09 table st09 St09_actor_mode_handlers): a straight drop. The group counter +0x32C runs
 * from 0xA down; while it is >= 0 the vertical speed f46 = 0xA - counter (1 up to 0xA), then it stays. Each frame moves the
 * record by (0, f46 << 7, 0) (Actor_move_by_heading; f46 > 0 is down, negative Y is up). Once the counter is negative and
 * Contact_move_actor reports the floor (mask 0x1000) it sets group flag 1, the wrapper's "mode done". The charge and the take-hit handler pick it. */
void Stg_actor_drop_to_floor(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the group at +0x328 */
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

extern u8 St09_back_hop_steps[];

/* Mode 7 of the hopping +0x328 actor (entry 7 of its f09 table st09 St09_actor_mode_handlers): five hops backward over the byte table St09_back_hop_steps. Each
 * frame moves by (f44 * 16, f46 * 16, 0) along the heading (Actor_move_by_heading) with f44 = -0x10 and f46 = (St09_back_hop_steps[f0B + 1] - counter) * 8,
 * negative (up, negative Y is up) early in the hop and positive late. On the floor (Contact_move_actor mask 0x1000, sound 0xDE) f0B steps
 * by 2 to the next hop; a wall (mask 0xF00) zeroes f44. After the fifth (f0B >= 0xA): group flag 1 when f6E <= 0, else 0x12 frames
 * turning toward the player (Bearing_step_yaw, limit 0x80), then group flags 9. The take-hit handler picks 7 or 8 by the bearing to the point at +0x344. */
void Stg_actor_hops_back(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 step;
    s32 count;
    s32 hit;
    s32 turn;
    u32 flags;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        rec->vel_x = -0x10;
        flags = rec->f328; /* read once and masked twice (the two stores use the same loaded word) */
        rec->f32C = St09_back_hop_steps[0]; /* stored before f330: the other order moves the f330 store above the loads (3 differing lines) */
        rec->f330 = 0;
        rec->f328 = flags & 0xFFF7;
        if (rec->f6E <= 0) {
            rec->f328 = flags & 0xFFF3;
        }
    case 1:
        if (grp->f04 < 0) {
            rec->state = 2;
        }
    case 2:
        count = *(u16 *)&grp->f04 - 1; /* a local: re-reading grp->f04 below instead changes 21 lines and grows the function from 568 to 576 B (tools/formlint.py) */
        grp->f04 = count;
        step = St09_back_hop_steps[rec->f0B + 1] - count;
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
                rec->vel_x = -0x10;
                rec->anim_id += 1;
                grp->f04 = St09_back_hop_steps[rec->f0B];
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
            rec->f328 |= 9;
            return;
        }
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, rec->f56, 0x80);
        rec->f36C = turn;
        rec->f56 = (rec->f56 + turn) & 0xFFF;
        break;
    }
}

extern u8 St09_slow_forward_hop_steps[];
extern u8 St09_forward_hop_steps[];
s32 Contact_move_actor(u8 *);
/* Mode 8 of the hopping +0x328 actor (entry 8 of its f09 table st09 St09_actor_mode_handlers): five hops forward, as Stg_actor_hops_back but with
 * f44 = 0x10 over the byte table St09_forward_hop_steps, or f44 = 8 over St09_slow_forward_hop_steps (plus f32A = 7 and f330 from byte 0xB of the kind row) when f03 has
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
            steps = St09_slow_forward_hop_steps;
            grp->f3C = PS1_A(steps);
            rec->f32C = *steps;
            rec->f32A = 7;
            rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 0xB];
        } else {
            rec->vel_x = 0x10;
            grp->f3C = PS1_A(St09_forward_hop_steps);
            rec->f32C = St09_forward_hop_steps[0];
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

s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
extern s16 D_800B5206[];
s32 Contact_move_actor(u8 *);
s32 Record_height_probe(u8 *);
/* Mode 9 of the hopping +0x328 actor (entry 9 of its f09 table st09 St09_actor_mode_handlers): walks at the player and picks the attack. Every frame
 * f36E = the player-to-actor bearing less the player's yaw (Bearing_between_svec, D_800B5206). Mode 3 (Stg_actor_charge_at_player) when
 * f80 > 0x480000 with group flag 0x10. Else turns toward the player (limit 0x20) and walks 0x34 on the ground (sound 0xB0 when
 * fA6 == 1); a height step over 0x20 (position restored) or a wall (Contact_move_actor mask 0xF00) gives mode 1 with f0E = 4. Then
 * mode 0xA when the countdown +0x35E is 0 and f80 <= 0x11FFF, or mode 4 (Stg_actor_back_off_and_fire) when the countdown +0x35C
 * is 0, f80 <= 0x11FFFF, the turn step is under 0x10 and ((f36E + 0x400) & 0xFFF) < 0x800 (f36E in the wrapped half-open
 * interval [-0x400, 0x400): -0x400 is in, +0x400 is out); else group flag 1 when flag 0x10 is clear. */
void Stg_actor_approach_pick_attack(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the group at +0x328 */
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
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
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
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->f0E = 4;
            return;
        }
        /* PS1-layout: +0x80 */
        if (grp->f36 == 0 && (u32)rec->f80 <= 0x11FFF) {
            rec->f09 = 0xA;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            grp->f00 = grp->f00 & 0xFFFE;
            return;
        }
        /* PS1-layout: +0x80 */
        if (grp->f34 == 0 && (u32)rec->f80 <= 0x11FFFF) {
            s32 t = grp->f44;

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((grp->f46 + 0x400) & 0xFFF) < 0x800) {
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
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

/* Mode 0xA of the hopping +0x328 actor (entry 10 of its f09 table st09 St09_actor_mode_handlers): a timed walk at the player, picked by
 * Stg_actor_approach_pick_attack when the halfword +0x35E is 0 and f80 <= 0x11FFF. State 0 sets the counter +0x32C = 0x2D and
 * f330 from byte 0xA of the kind row (D_80098844). Each frame: sound 0xB5 when fA6 == 1, counter - 1 (when it is <= 0: +0x35E = 0x2D
 * and group flag 1, the wrapper's "mode done"), a turn toward the player (Bearing_step_yaw, limit 0x20) and a walk of 0x34 on the
 * ground; a height change of 0x21 or more restores the position. */
void Stg_actor_walk_at_player_timed(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the group at +0x328 */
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

extern u8 St09_turn_choice_weights[];

/*
 * Picks one of four outcomes from a weighted table and puts the object into phase 2 with a turn step.
 * obj: the stage object; the low nibble of its byte +0x32A is the roll. St09_turn_choice_weights holds four weights: the pick is the first
 * index whose running total is above the roll (4 when the roll is not below the total of all four).
 * Picks 0, 1 and 2 set the step at +0x66 to 0, 0x10 and -0x10 and leave +9 at 2; any other pick sets +9 back to 0.
 * Clears the halfword at +0xA. Always returns 1. Called by Stg_actor_mode_update when a phase is done and flag 0x10 is clear.
 * The object kind and the meaning of +0x32A are not read here; the name says what the pick does.
 */
s32 Stg_turn_pick_weighted(StgRec *obj) {
    s16 total;
    s16 pick; /* asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */

    total = 0;
    for (pick = 0; pick < 4; pick++) {
        total += St09_turn_choice_weights[pick];
        if ((obj->f32A & 0xF) < total) {
            break;
        }
    }
    obj->f09 = 2;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    switch (pick) {
    case 0:
        obj->f66 = 0;
        break;
    case 1:
        obj->f66 = 0x10;
        break;
    case 2:
        obj->f66 = -0x10;
        break;
    default:
        obj->f09 = 0;
        break;
    }
    return 1;
}

u8 *Pool_take_class60_actor(void);
/* The shot of the hopping +0x328 actor, fired by Stg_actor_back_off_and_fire: takes an object from Pool_take_class60_actor (its address in
 * the word +0x374; nothing more when it is NULL), sets its byte 0 = 1 and, by the kind field f32E: when f32E == 0 bytes 2/3 = 6/0, its
 * fix Y = f20 - 0x3C0000 (0x3C above the actor, negative Y is up), +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else 9/3 and
 * f20 - 0x500000 (0x50 above). It copies the actor's fix X/Z and heading f56 into the object, then calls Math_round_fixed_to_s16 on it and
 * Position_add_rotated_offset with its heading and 0x6E0 (the launch; what 0x6E0 measures is not read here). */
void Stg_actor_spawn_shot(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the group at +0x328 */
    u8 *shot = Pool_take_class60_actor();

    ((StgRecWords *)rec)->w374 = PS1_A(shot); /* PS1-layout */
    if (shot != 0) {
        PS1_P(u8, ((StgRecWords *)rec)->w374)[0] = 1; /* PS1-layout */
        if ((s16)rec->f32E == 0) {
            PS1_P(u8, ((StgRecWords *)rec)->w374)[2] = 6; /* PS1-layout */
            PS1_P(u8, ((StgRecWords *)rec)->w374)[3] = 0; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFC40000; /* PS1-layout */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0x9C) = 0x20; /* PS1-layout */
            *(s32 *)(PS1_P(u8, ((StgRecWords *)rec)->w374) + 0xA0) = 0x10; /* PS1-layout */
            Sound_queue_command_at(0xB2, &rec->pos);
        } else {
            PS1_P(u8, ((StgRecWords *)rec)->w374)[2] = 9; /* PS1-layout */
            PS1_P(u8, ((StgRecWords *)rec)->w374)[3] = 3; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFB00000; /* PS1-layout */
        }
        *(s32 *)(PS1_P(u8, (u32)grp->f4C) + 0x1C) = rec->f1C; /* PS1-layout: +0x1C of the made object */
        *(s32 *)(PS1_P(u8, (u32)grp->f4C) + 0x24) = (s32)rec->f24; /* PS1-layout: +0x24 of the made object */
        *(u16 *)(PS1_P(u8, (u32)grp->f4C) + 0x64) = rec->f56; /* PS1-layout */
        Math_round_fixed_to_s16(PS1_P(StgMotionArr, (u32)grp->f4C)->fix.values, PS1_P(StgMotionArr, (u32)grp->f4C)->pos.values);
        Position_add_rotated_offset((s16 *)(PS1_P(u8, (u32)grp->f4C) + 0x14), (s32 *)(PS1_P(u8, (u32)grp->f4C) + 0x1C), /* PS1-layout */
                      *(s16 *)(PS1_P(u8, (u32)grp->f4C) + 0x64), 0x6E0, 0, 0); /* PS1-layout */
    }
}

extern StgPos St09_hopping_actor_hit_origin;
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
                /* NEEDED (formlint): grp->f00 is read here and again in the test below; one local of its type for both reads changes 20 lines (708 -> 700 B; measured on the st1a twin, identical asm) */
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
                            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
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
                    grp->f44 = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)grp + 0x1C) /* PS1-layout: the vector at +0x1C of the group */);
                    if ((((rec->f56 - grp->f44) + 0x400) & 0xFFF) < 0x800) {
                        rec->f09 = 7;
                        rec->f56 = grp->f44;
                    } else {
                        rec->f09 = 8;
                        rec->f56 = ((u16)grp->f44 + 0x800) & 0xFFF;
                    }
                } else {
                    grp->f44 = Bearing_between_svec((SVECTOR *)&St09_hopping_actor_hit_origin, (SVECTOR *)((u8 *)grp + 0x1C) /* PS1-layout: the vector at +0x1C of the group */);
                    if ((((grp->f44 - rec->f56) + 0x400) & 0xFFF) < 0x800) {
                        rec->f09 = 8;
                        rec->f56 = grp->f44;
                    } else {
                        rec->f09 = 7;
                        rec->f56 = ((u16)grp->f44 + 0x800) & 0xFFF;
                    }
                }
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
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

extern u32 St09_ground_offset_actor_handlers[];

/* The tail of the record from +0x348 as St09_step_ground_offset_actor sees it (PS1-layout): StgTail348, the pad up to +0x44 and the height offset halfword at +0x44 (record +0x38C). */
typedef struct {
    StgTail348 base;
    u8 pad3C[0x8];
    u16 height_offset;
} Stg09Tail;
PS1_LAYOUT(Stg09Tail, 0x48);

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
/* Per-frame step of the ground-offset actor (an outer ObjCall handler, the word at 0x8011CC94; its state table St09_ground_offset_actor_handlers
 * starts with St09_init_ground_offset_actor, which sets the tail's f44 to -0x32, so the actor is drawn 0x32 above its
 * logical y, negative Y being up): saves the previous position, fixed-point
 * position and rotation, copies fAC to fAD, sets the colour halfword f15E to 0x4210 and a random halfword at +0x34A, runs the
 * state handler St09_ground_offset_actor_handlers[f08], restarts the animation when fAC changed or steps it. With tail flag 0x20 it rescales the
 * three matrices at +0x208, +0x228 and +0x248 by the vector at tail+0x34; with f00 bit 1 it draws Shadow_queue_actor (0x30, 0x200)
 * with y raised by the tail's f44; with f00 bit 0 and tail flag 4 it fires Nearobj_append_single (0x30) from the tail position. The
 * tail word +0x14 is cleared every frame. */
void St09_step_ground_offset_actor(ObjHdr *obj) {
    Stg09Tail *tail;

    ((StgRec *)obj)->prev_anim_id = ((StgRec *)obj)->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(((StgRec *)obj)->sub.f2, ((StgRec *)obj)->sub.cnt, rand());
    PS1_FN(StgFn, St09_ground_offset_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    tail = (Stg09Tail *)((u8 *)obj + 0x348); /* PS1-layout */
    if (((StgRec *)obj)->prev_anim_id != *(u8 *)&((StgRec *)obj)->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, *(u8 *)&((StgRec *)obj)->anim_id, 0);
    } else {
        Actor_anim_tick_b((StgRec *)obj);
    }
    if (tail->base.flags & 0x20) {
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x208) /* PS1-layout */, (VECTOR *)((u8 *)tail + 0x34) /* PS1-layout */);
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x228) /* PS1-layout */, (VECTOR *)((u8 *)tail + 0x34) /* PS1-layout */);
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x248) /* PS1-layout */, (VECTOR *)((u8 *)tail + 0x34) /* PS1-layout */);
    }
    if (((StgRec *)obj)->f00 & 2) {
        ((StgRec *)obj)->pos.y += tail->height_offset;
        ((StgRec *)obj)->f20 = (u32)((StgRec *)obj)->pos.y << 16;
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
        ((StgRec *)obj)->pos.y -= tail->height_offset;
        ((StgRec *)obj)->f20 = (u32)((StgRec *)obj)->pos.y << 16;
    }
    if ((((StgRec *)obj)->f00 & 1) && (tail->base.flags & 4)) {
        *(Bytes8 *)((u8 *)tail + 0xC) = *(Bytes8 *)((u8 *)obj + 0x180); /* PS1-layout */
        Nearobj_append_single((u8 *)tail + 0xC /* PS1-layout */, 0x30, 0, 0x8000, ((StgRec *)obj)->f01, (u8 *)tail + 0x14 /* PS1-layout */, *(u16 *)((u8 *)tail + 8) /* PS1-layout */ | 0x4880000, 0x800000, 0);
    }
    *(u32 *)((u8 *)tail + 0x14) = 0; /* PS1-layout */
}

void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Chase_init(u8 *, u8, u32);
extern u8 St09_ground_offset_group_last_ticks[];
extern u8 St09_ground_offset_group_timers[];
extern u8 St09_ground_offset_actor_collision_bounds[];


/* Initializes the actor's flags, collision tail and hit points from its kind
 * record, then places it 0x32 above the ground and starts animation 0x0C.
 * It also records the scratchpad byte in the per-slot stage table. */
#ifdef NON_MATCHING
/* The PC uses signed indices through split table symbols for the scratchpad-driven slot writes. */
void St09_init_ground_offset_actor(StgRec *actor) {
    s32 hit_points;

    actor->rot_x = 0;
    actor->rot_z = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->f00 |= 2;
    St09_ground_offset_group_last_ticks[(s8)actor->f0D * 2] = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
    St09_ground_offset_group_timers[(s8)actor->f0D * 2] = 0; /* f0D read again: cached in a local, 13 differing lines (356 -> 344 B) */
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    STG_SET_HALF_PAIR(actor->f37C, actor->f37E, 0x1000, 0);
    STG_SET_HALF_PAIR(actor->f380, actor->f382, 1, 0);
    STG_SET_BYTE_QUAD(actor->f384, actor->f385, actor->f386, actor->f387, 0, 0x10, 0, 0);
    STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
    STG_SET_HALF_PAIR(actor->f35C, actor->f35E, 0, 0);
    STG_SET_HALF_PAIR(actor->f360, actor->f362, 0, 0);
    actor->sub.flags = 0xEE;
    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
    /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f78 = PS1_A(St09_ground_offset_actor_collision_bounds);
    actor->f10 = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    actor->pos.y = Record_height_probe((u8 *)actor) + 0x32; /* PS1-layout: the callee takes the record as bytes; the 0x32 is added to its result */
    actor->f38C = -0x32;
    actor->f08 = 1;
    actor->f09 = 1;
    STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    actor->f20 = (u32)(s32)actor->pos.y << 16;
    Actor_anim_select_yaw_pose((u8 *)actor, 0xC, 0);
    actor->f15E = 0x4210;
}
#else
/* PS1EXACT(P5/M34): Signed slots can precede the tables. Clear the hit tail through two overlapping word aliases. */
void St09_init_ground_offset_actor(StgRec *actor) {
    struct EffectOwner { u8 prefix[0x35C]; StgWords35C effect; };
    struct EffectOwner *owner = (struct EffectOwner *)actor;
    s32 hit_points;

    actor->rot_x = 0;
    actor->rot_z = 0;
    STG_SET_HALF_PAIR(actor->f64, actor->f66, 0, 0);
    actor->f00 |= 2;
    St09_ground_offset_group_last_ticks[(s8)actor->f0D * 2] = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
    St09_ground_offset_group_timers[(s8)actor->f0D * 2] = 0; /* f0D read again: cached in a local, 13 differing lines (356 -> 344 B) */
    Table_lookup_entry_stage((u8 *)actor, NULL);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    STG_SET_HALF_PAIR(actor->f37C, actor->f37E, 0x1000, 0);
    STG_SET_HALF_PAIR(actor->f380, actor->f382, 1, 0);
    STG_SET_BYTE_QUAD(actor->f384, actor->f385, actor->f386, actor->f387, 0, 0x10, 0, 0);
    STG_SET_HALF_PAIR(actor->sub.f4, actor->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(actor->f350, actor->f352, 0, 0);
    owner->effect.w0 = 0;
    owner->effect.w4 = 0;
    actor->sub.flags = 0xEE;
    Chase_init((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
    /* the type pointer is read again through f02: cached in a local, 28 differing lines (356 -> 360 B) */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f78 = PS1_A(St09_ground_offset_actor_collision_bounds);
    actor->f10 = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    actor->pos.y = Record_height_probe((u8 *)actor) + 0x32; /* PS1-layout: the callee takes the record as bytes; the 0x32 is added to its result */
    actor->f38C = -0x32;
    actor->f08 = 1;
    actor->f09 = 1;
    STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    actor->f20 = (u32)(s32)actor->pos.y << 16;
    Actor_anim_select_yaw_pose((u8 *)actor, 0xC, 0);
    actor->f15E = 0x4210;
}
#endif
