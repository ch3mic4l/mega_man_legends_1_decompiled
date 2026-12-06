#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "plwork.h"
#include "gte.h"
#include "psyq/libgpu.h"
s32 func_8003648C(void *, u8 *);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void St14_boss_enter_state_1(StgRec *arg0);
void func_800319F4(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031988(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
extern u8 St14_pool_20_handler_rows[];
extern u8 St14_pool_40_handler_rows[];
extern u8 St14_pool_60_handlers[];
extern u8 St14_stage_effect_kind_handlers[];
extern u8 St14_pool_C0_handlers[];
extern u8 St14_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St14_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *arg0);
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *arg0);
extern u32 St14_scene_25_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void St14_idle_scene_25_cue_01(StgHdlRec *h);
extern u32 St14_scene_1B_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void St14_idle_scene_1B_cue_01(StgHdlRec *h);
void St14_cue_02_step_linked_actor_phases_3_4(StgHdlRec *h);
extern u32 St14_watch_handlers[];
void St14_dispatch_watch(ObjHdr *arg0);
extern u32 St14_spinning_object_handlers[];
void St14_dispatch_spinning_object(ObjHdr *arg0);
extern u32 St14_entry_and_switch_subtypes[];
void Stg_dispatch_subtype(ObjHdr *arg0);
extern u32 St14_entry_object_states[];
void St14_dispatch_entry_object(StgFx *arg0);
void St14_defer_classE0_free_23C4(StgRec *arg0);
extern u32 St14_burst_object_states[];
void St14_dispatch_burst_object(StgFx *arg0);
extern u32 St14_held_burst_phases[];
void Stg_dispatch_held_burst_phase(StgRec *arg0);
void St14_defer_classE0_free_2EC4(StgRec *arg0);
void St14_dispatch_burst_object_b(StgFx *arg0);
void St14_idle_entry_and_switch_subtype_3(StgFx *arg0);
extern u32 St14_player_contact_phases[];
void Stg_player_contact_state_run(StgFx *h);
void St14_idle_player_contact_phase_2(StgRec *arg0);
void Stg_player_contact_release(StgFx *h);
void St14_idle_entry_and_switch_subtype_5(StgFx *arg0);
void St14_defer_classE0_free_37E8(u8 *arg0);
void St14_idle_hit_switch_phase_0(StgRec *arg0);
void Stg_obj_child_release(u8 *arg0);
void Stg_obj_squash_init(StgRec *arg0);
extern u32 St14_sprite_fx_handlers[];
void St14_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St14_growing_fading_effect_states[];
void St14_dispatch_growing_fading_effect(ObjHdr *arg0);
void St14_defer_record_48_free_583C(StgRec *arg0);
extern u32 St14_spark_states[];
void St14_dispatch_sparks(ObjHdr *arg0);
void St14_defer_record_48_free_5D08(StgRec *arg0);
void St14_defer_record_3C0_free_6418(u8 *arg0);
extern u32 D_80098844;
/* Entry 3 of the +0x328 actor's f09 table (st14 St14_actor_mode_handlers; Stg_bounce_update is entry 5): winds up (sound 0xB4, 0x2D frames or
 * f0D), then charges, turning toward the player (func_80031BEC) and moving 0x300 per frame on the ground. A hit (+0x33C mask
 * 0x02000000) sends it to f09 6, a ledge to f09 8; when the charge runs out it recovers for 0xA frames and sets group flag 1. */
void Stg_actor_charge_at_player(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    s32 r;
    s32 h;

    if (rec->f33C & 0x02000000) {
        rec->f330 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        rec->f64 = 0;
        *(u16 *)(s + 4) = 5; /* PS1-layout */
        *(s16 *)(s + 8) /* PS1-layout */ = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(s + 6) /* PS1-layout */ * 16 + 0xA]; /* PS1-layout: byte +0xA of the 16-byte descriptor row the halfword at s + 6 selects */
        /* fallthrough */
    case 1:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) >= 0) { /* PS1-layout */
            break;
        }
        rec->state = 2;
        *(u16 *)(s + 4) = 5; /* PS1-layout */
        /* fallthrough */
    case 2:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) > 0) { /* PS1-layout */
            break;
        }
        rec->state = 3;
        func_8001A050(0xB4, &rec->pos);
        if (*(u16 *)s & 0x20) { /* PS1-layout */
            *(u16 *)(s + 4) = rec->f0D; /* PS1-layout */
            *(u16 *)s &= 0xFFDF; /* PS1-layout */
            return;
        }
        *(u16 *)(s + 4) = 0x2D; /* PS1-layout */
        return;
    case 3:
        if (*(s16 *)(s + 4) < 4) { /* PS1-layout */
            rec->state = 4;
            rec->f64 = 0x100;
        }
        /* fallthrough */
    case 4:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            rec->state = 5;
            rec->anim_id++;
            *(u16 *)(s + 4) = 0xA; /* PS1-layout */
            *(u16 *)(s + 8) = 0; /* PS1-layout */
        } else {
            if (*(u32 *)(s + 0x14) & 0x02000000) { /* PS1-layout */
                rec->f09 = 6;
                ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout */
                return;
            }
            r = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, rec->f56, rec->f64);
            *(s16 *)(s + 0x44) = r; /* PS1-layout */
            rec->f56 = (rec->f56 + r) & 0xFFF;
            func_8002FEA4((u8 *)rec, 0x300, 0, 0);
            *(s32 *)(s + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
            h = func_80048E6C((u8 *)rec);
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix.y = (s32)((u32)h << 16);
            /* |pos.y - pos2.y| as a ternary on the difference (a stored d with d = -d gives negu, not the second subtraction) */
            if ((((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y < 0 ? -(((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) : ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) > 0x20) {
                rec->f09 = 8;
                ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout */
                rec->f03 |= 0x40;
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                *(s16 *)(s + 4) = -1; /* PS1-layout */
            }
            if (*(s32 *)(s + 0x48) & 0xF00) { /* PS1-layout */
                *(s16 *)(s + 4) = -1; /* PS1-layout */
            }
            break;
        }
    case 5:
        if (rec->f03 & 0x20) {
            func_80031824((u8 *)rec);
        }
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            *(u16 *)(s + 0x34) = 0x1E; /* PS1-layout */
            *(u16 *)s |= 1; /* PS1-layout */
        }
        break;
    }
}

void Stg_actor_spawn_shot(StgRec *arg0);

/* Entry 4 of the +0x328 actor's f09 table (st14 St14_actor_mode_handlers): steps back (sound 0xB1, func_8002FEA4 -0x70) on the ground, pauses,
 * fires a shot (Stg_actor_spawn_shot, the class 0x60 pool) while recoiling, then steps forward (0xE0) and sets group flag 1 with the
 * halfword +0x35C from the kind's descriptor row (byte 0xC). */
void Stg_actor_back_off_and_fire(StgRec *rec) {
    u8 *s = (u8 *)rec + 0x328; /* PS1-layout */
    s32 h;
    s32 t;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x15;
        *(u16 *)(s + 4) = 0xD; /* PS1-layout */
        *(u16 *)(s + 8) = 0; /* PS1-layout */
        func_8001A050(0xB1, &rec->pos);
        /* fallthrough */
    case 1:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            rec->state = 2;
            if (*(s16 *)(s + 6) != 0) { /* PS1-layout */
                *(u16 *)(s + 4) = 0; /* PS1-layout */
            } else {
                *(u16 *)(s + 4) = 0x10; /* PS1-layout */
            }
        } else {
            func_8002FEA4((u8 *)rec, -0x70, 0, 0);
            func_8004B414((u8 *)rec);
            h = func_80048E6C((u8 *)rec);
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix.y = (s32)((u32)h << 16);
            /* |pos.y - pos2.y| written as a ternary on the difference: with a stored d and d = -d cc1 emits negu, not the second subtraction */
            if ((((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y < 0 ? -(((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) : ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) > 0x20) {
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            }
            break;
        }
    case 2:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) <= 0) { /* PS1-layout */
            rec->state = 3;
            rec->anim_id++;
            *(u16 *)(s + 4) = 0xB; /* PS1-layout */
            Stg_actor_spawn_shot(rec);
        }
        break;
    case 3:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if (*(s16 *)(s + 4) < 0) { /* PS1-layout */
            rec->state = 4;
            *(u16 *)(s + 4) = 6; /* PS1-layout */
        } else {
            /* the same walk and bounce as case 1, written out (cc1 cross-jumps them) */
            func_8002FEA4((u8 *)rec, -*(s16 *)(s + 4) * 0x20, 0, 0); /* PS1-layout */
            func_8004B414((u8 *)rec);
            h = func_80048E6C((u8 *)rec);
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix.y = (s32)((u32)h << 16);
            if ((((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y < 0 ? -(((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) : ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) > 0x20) {
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            }
            break;
        }
    case 4:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            /* table byte read before the flag store, kept for the match */
            t = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(s + 6) * 16 + 0xC]; /* PS1-layout */
            *(u16 *)s |= 1; /* PS1-layout */
            *(u16 *)(s + 0x34) = t; /* PS1-layout */
            return;
        }
        func_8002FEA4((u8 *)rec, 0xE0, 0, 0);
        func_8004B414((u8 *)rec);
        h = func_80048E6C((u8 *)rec);
        ((StgMove *)rec)->pos.y = h;
        ((StgMove *)rec)->fix.y = (s32)((u32)h << 16);
        if ((((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y < 0 ? -(((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) : ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y) > 0x20) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        break;
    }
}

/* A bouncing stage object (group at +0x328): phase 0 aims the speeds +0x44 / +0x48 along the turn +0x56 and
 * arms a 0x73-frame counter; phase 1 moves it under gravity once the counter is below 0x64 and bounces the
 * speeds off func_8004B414's wall hits (0x100/0x200 x, 0x400/0x800 z, sound 0xDE); when the counter runs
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
            func_8001A050(0xB5, &rec->pos);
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
            if (y_before != func_80048E6C((u8 *)rec)) {
                rec->f20 = rec->f20 + ((u32)rec->vel_y << 16);
                rec->vel_y = (u16)rec->vel_y + rec->accel_y;
            } else {
                rec->vel_y = 0x20;
            }
            rec->f24 = rec->f24 + ((u32)rec->vel_z << 16);
            func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* the callee reads fix[0..2] and writes pos[0..2] */
        }
        hit = func_8004B414((u8 *)rec);
        grp->f48 = hit;
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            func_8001A050(0xDE, &rec->pos);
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

/* Mode 6 of the hopping +0x328 actor (entry 6 of its f09 table st14 St14_actor_mode_handlers): a straight drop. The group counter +0x32C runs
 * from 0xA down; while it is >= 0 the vertical speed f46 = 0xA - counter (1 up to 0xA), then it stays. Each frame moves the
 * record by (0, f46 << 7, 0) (func_8002FEA4; f46 > 0 is down, negative Y is up). Once the counter is negative and
 * func_8004B414 reports the floor (mask 0x1000) it sets group flag 1, the wrapper's "mode done". The charge and the take-hit handler pick it. */
void Stg_actor_drop_to_floor(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    u16 count;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 6;
        rec->f32C = 0xA;
        rec->f330 = 0;
        /* fallthrough */
    case 1:
        count = *(u16 *)(grp + 4) - 1; /* PS1-layout */
        *(u16 *)(grp + 4) = count; /* PS1-layout */
        if ((s16)count < 0) {
            rec->state = 2;
        } else {
            rec->vel_y = 0xA - count;
        }
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)rec, 0, (u32)rec->vel_y << 7, 0);
        if ((func_8004B414((u8 *)rec) & 0x1000) && (s16)*(u16 *)(grp + 4) < 0) { /* PS1-layout */
            *(u16 *)grp |= 1; /* PS1-layout */
        }
        return;
    }
}

extern u8 St14_backward_hop_steps[];

/* Mode 7 of the hopping +0x328 actor (entry 7 of its f09 table st14 St14_actor_mode_handlers): five hops backward over the byte table St14_backward_hop_steps. Each
 * frame moves by (f44 * 16, f46 * 16, 0) along the heading (func_8002FEA4) with f44 = -0x10 and f46 = (St14_backward_hop_steps[f0B + 1] - counter) * 8,
 * negative (up, negative Y is up) early in the hop and positive late. On the floor (func_8004B414 mask 0x1000, sound 0xDE) f0B steps
 * by 2 to the next hop; a wall (mask 0xF00) zeroes f44. After the fifth (f0B >= 0xA): group flag 1 when f6E <= 0, else 0x12 frames
 * turning toward the player (func_80031BEC, limit 0x80), then group flags 9. The take-hit handler picks 7 or 8 by the bearing to the point at +0x344. */
void Stg_actor_hops_back(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s32 step;
    s32 count;
    s32 result;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        rec->vel_x = -0x10;
        rec->f32C = St14_backward_hop_steps[0];
        rec->f330 = 0; /* store order kept for the match (f32C first) */
        rec->f328 &= 0xFFF7;
        if (rec->f6E <= 0) {
            rec->f328 &= 0xFFF3;
        }
        /* fallthrough */
    case 1:
        if (*(s16 *)(grp + 4) < 0) { /* PS1-layout */
            rec->state = 2;
        }
        /* fallthrough */
    case 2:
        count = *(u16 *)(grp + 4) - 1; /* PS1-layout */
        *(u16 *)(grp + 4) = count; /* PS1-layout */
        step = St14_backward_hop_steps[1 + rec->f0B] - count;
        rec->vel_y = step * 8;
        func_8002FEA4((u8 *)rec, rec->vel_x * 16, (s32)((u32)step << 19) >> 12, 0);
        result = func_8004B414((u8 *)rec);
        *(s32 *)(grp + 0x48) = result; /* PS1-layout */
        if (result != 0) {
            if (result & 0xF00) {
                rec->vel_x = 0;
            }
            if (*(s32 *)(grp + 0x48) & 0x1000) { /* PS1-layout */
                func_8001A050(0xDE, &rec->pos);
                rec->f0B += 2;
                if (rec->f0B < 0xA) {
                    rec->state = 1;
                    rec->vel_x = -0x10;
                    rec->anim_id++;
                    *(u16 *)(grp + 4) = St14_backward_hop_steps[rec->f0B]; /* PS1-layout */
                    *(u16 *)grp |= 8; /* PS1-layout */
                    return;
                }
                if (rec->f6E <= 0) {
                    *(u16 *)grp |= 1; /* PS1-layout */
                    return;
                }
                rec->state = 3;
                rec->anim_id = 0x11;
                *(u16 *)(grp + 4) = 0x12; /* PS1-layout */
                return;
            }
        }
        break;
    case 3:
        rec->f32C--;
        if ((s16)rec->f32C < 0) {
            rec->f328 |= 9;
            return;
        }
        result = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, rec->f56, 0x80);
        rec->f36C = result;
        rec->f56 = (rec->f56 + result) & 0xFFF;
        break;
    }
}

extern u8 St14_slow_forward_hop_steps[];
extern u8 St14_forward_hop_steps[];
s32 func_8004B414(u8 *);
/* Mode 8 of the hopping +0x328 actor (entry 8 of its f09 table st14 St14_actor_mode_handlers): five hops forward, as Stg_actor_hops_back but with
 * f44 = 0x10 over the byte table St14_forward_hop_steps, or f44 = 8 over St14_slow_forward_hop_steps (plus f32A = 7 and f330 from byte 0xB of the kind row) when f03 has
 * mask 0x40 (an init start 0x20 lower, pos.y += 0x20; also set by a charge on a height step). Each hop's f46 = (steps[f0B + 1] - counter) * 8 runs from up to down (negative Y
 * is up); the floor (func_8004B414 mask 0x1000, sound 0xDE) takes the next hop, a wall (mask 0xF00) zeroes f44. After the fifth:
 * group flag 1 when f6E <= 0, else 0x12 frames turning toward the player (func_80031BEC, limit 0x80), then group flags 9.
 * Tested by src/pc/functest/st14_Stg_actor_hops_forward.c. */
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
            steps = St14_slow_forward_hop_steps;
            grp->f3C = PS1_A(steps);
            rec->f32C = *steps;
            rec->f32A = 7;
            rec->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[(s16)rec->f32E * 16 + 0xB];
        } else {
            rec->vel_x = 0x10;
            grp->f3C = PS1_A(St14_forward_hop_steps);
            rec->f32C = St14_forward_hop_steps[0];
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
        func_8002FEA4((u8 *)rec, rec->vel_x * 16, rec->vel_y * 16, 0);
        hit = func_8004B414((u8 *)rec);
        grp->f48 = hit;
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            rec->vel_x = 0;
        }
        if (grp->f48 & 0x1000) {
            func_8001A050(0xDE, &rec->pos);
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
        rec->f36C = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x80);
        rec->f56 = (rec->f56 + rec->f36C) & 0xFFF;
        break;
    }
}

s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
extern s16 D_800B5206[];
s32 func_8004B414(u8 *);
s32 func_80048E6C(u8 *);
/* Mode 9 of the hopping +0x328 actor (entry 9 of its f09 table st14 St14_actor_mode_handlers): walks at the player and picks the attack. Every frame
 * f36E = the player-to-actor bearing less the player's yaw (Bearing_between_svec, D_800B5206). Mode 3 (Stg_actor_charge_at_player) when
 * f80 > 0x480000 with group flag 0x10. Else turns toward the player (limit 0x20) and walks 0x34 on the ground (sound 0xB0 when
 * fA6 == 1); a height step over 0x20 (position restored) or a wall (func_8004B414 mask 0xF00) gives mode 1 with f0E = 4. Then
 * mode 0xA when the countdown +0x35E is 0 and f80 <= 0x11FFF, or mode 4 (Stg_actor_back_off_and_fire) when the countdown +0x35C
 * is 0, f80 <= 0x11FFFF, the turn step is under 0x10 and ((f36E + 0x400) & 0xFFF) < 0x800 (f36E in the wrapped half-open
 * interval [-0x400, 0x400): -0x400 is in, +0x400 is out); else group flag 1 when flag 0x10 is clear. */
void Stg_actor_approach_pick_attack(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s32 step;
    s32 height;
    u32 flags;
    s32 y;

    STG_SET_BYTE_PAIR_HALF(rec->f36E, rec->f36F, Bearing_between_svec((SVECTOR *)D_800B51C4, (SVECTOR *)&rec->pos) - *(u16 *)D_800B5206); /* the heading halfword over f36E and f36F */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        *(s16 *)((u8 *)rec + 0x32C) = 0x5A; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
    case 1:
        if (*(u32 *)((u8 *)rec + 0x80) > 0x480000 && (*(u16 *)grp & 0x10)) { /* PS1-layout */
            rec->f09 = 3;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        step = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x20);
        *(s16 *)(grp + 0x44) = step; /* PS1-layout */
        rec->f56 = (rec->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(grp + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        if (rec->fA6 == 1) {
            func_8001A050(0xB0, &rec->pos);
        }
        height = func_80048E6C((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            goto restart;
        }
        if (*(s32 *)(grp + 0x48) & 0xF00) { /* PS1-layout */
restart:
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->f0E = 4;
            return;
        }
        if (*(s16 *)(grp + 0x36) == 0 && *(u32 *)((u8 *)rec + 0x80) <= 0x11FFF) { /* PS1-layout */
            rec->f09 = 0xA;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            *(u16 *)grp = *(u16 *)grp & 0xFFFE;
            return;
        }
        if (*(s16 *)(grp + 0x34) == 0 && *(u32 *)((u8 *)rec + 0x80) <= 0x11FFFF) { /* PS1-layout */
            s32 t = *(s16 *)(grp + 0x44); /* PS1-layout */

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((*(s16 *)(grp + 0x46) + 0x400) & 0xFFF) < 0x800) { /* PS1-layout */
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    return;
                }
            }
        }
        flags = *(u16 *)grp;
        if (!(flags & 0x10)) {
            *(u16 *)grp = flags | 1;
        }
        break;
    }
}

extern u32 D_80098844;
/* Mode 0xA of the hopping +0x328 actor (entry 10 of its f09 table st14 St14_actor_mode_handlers): a timed walk at the player, picked by
 * Stg_actor_approach_pick_attack when the halfword +0x35E is 0 and f80 <= 0x11FFF. State 0 sets the counter +0x32C = 0x2D and
 * f330 from byte 0xA of the kind row (D_80098844). Each frame: sound 0xB5 when fA6 == 1, counter - 1 (when it is <= 0: +0x35E = 0x2D
 * and group flag 1, the wrapper's "mode done"), a turn toward the player (func_80031BEC, limit 0x20) and a walk of 0x34 on the
 * ground; a height change of 0x21 or more restores the position. */
void Stg_actor_walk_at_player_timed(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    s16 step;
    s32 height;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        *(s16 *)((u8 *)rec + 0x32C) = 0x2D; /* PS1-layout */
        /* PS1-layout: s16 at rec + 0x330 and rec + 0x32E */
        *(s16 *)((u8 *)rec + 0x330) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)((u8 *)rec + 0x32E) * 16 + 0xA];
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB5, &rec->pos);
        }
        *(u16 *)(grp + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(grp + 4) <= 0) { /* PS1-layout */
            *(s16 *)(grp + 0x36) = 0x2D; /* PS1-layout */
            *(u16 *)grp |= 1;
        }
        step = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)D_800B51C4, rec->f56, 0x20);
        *(s16 *)(grp + 0x44) = step; /* PS1-layout */
        rec->f56 = (rec->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(grp + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        height = func_80048E6C((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        break;
    }
}

extern u8 St14_turn_choice_weights[];

/* Picks the next move of a stage object (returns 1): the running sum of St14_turn_choice_weights[0..3] is compared with a random nibble
 * (f32A & 0xF) to pick a move 0..3; sets f09 to 2 and f66 to 0, 0x10 or -0x10 for moves 0, 1 and 2, f09 0 for move 3, and
 * clears the state/f0B halfword. */
s32 Stg_turn_pick_weighted(StgRec *obj) {
    s16 sum; /* a halfword sum: as an s32, 9 differing lines, size 204 -> 192 B (formlint) */
    s16 move; /* a halfword index: as an s32, 19 differing lines, size 204 -> 176 B (formlint) */
    s32 roll;

    sum = 0;
    roll = obj->f32A & 0xF;
    move = 0;
    while (1) {
        sum += St14_turn_choice_weights[move];
        if (roll < sum) {
            break;
        }
        move++;
        if (move >= 4) {
            break;
        }
    }
    obj->f09 = 2;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    switch (move) {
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

u8 *func_80031518(void);
/* The shot of the hopping +0x328 actor, fired by Stg_actor_back_off_and_fire: takes an object from func_80031518 (its address in
 * the word +0x374; nothing more when it is NULL), sets its byte 0 = 1 and, by the kind field f32E: when f32E == 0 bytes 2/3 = 6/0, its
 * fix Y = f20 - 0x3C0000 (0x3C above the actor, negative Y is up), +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else 9/3 and
 * f20 - 0x500000 (0x50 above). It copies the actor's fix X/Z and heading f56 into the object, then calls func_80030150 on it and
 * Position_add_rotated_offset with its heading and 0x6E0 (the launch; what 0x6E0 measures is not read here). */
void Stg_actor_spawn_shot(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    u8 *shot = func_80031518();

    *(u32 *)((u8 *)rec + 0x374) = PS1_A(shot); /* PS1-layout */
    if (shot != 0) {
        PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[0] = 1; /* PS1-layout */
        if (*(s16 *)((u8 *)rec + 0x32E) == 0) { /* PS1-layout */
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[2] = 6; /* PS1-layout */
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[3] = 0; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFC40000; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x9C) = 0x20; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0xA0) = 0x10; /* PS1-layout */
            func_8001A050(0xB2, &rec->pos);
        } else {
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[2] = 9; /* PS1-layout */
            PS1_P(u8, *(u32 *)((u8 *)rec + 0x374))[3] = 3; /* PS1-layout */
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)rec + 0x374)) + 0x20) = *(s32 *)((u8 *)rec + 0x20) + 0xFFB00000; /* PS1-layout */
        }
        *(s32 *)(PS1_P(u8, *(u32 *)(grp + 0x4C)) + 0x1C) = *(s32 *)((u8 *)rec + 0x1C); /* PS1-layout */
        *(s32 *)(PS1_P(u8, *(u32 *)(grp + 0x4C)) + 0x24) = *(s32 *)((u8 *)rec + 0x24); /* PS1-layout */
        *(u16 *)(PS1_P(u8, *(u32 *)(grp + 0x4C)) + 0x64) = rec->f56; /* PS1-layout */
        func_80030150(((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)grp)->f4C))->fix.values, ((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)grp)->f4C))->pos.values); /* PS1-layout */
        /* PS1-layout: the object at grp + 0x4C, its +0x14, +0x1C and +0x64 */
        Position_add_rotated_offset((s16 *)(PS1_P(u8, *(u32 *)(grp + 0x4C)) + 0x14), (s32 *)(PS1_P(u8, *(u32 *)(grp + 0x4C)) + 0x1C), /* PS1-layout */
                      *(s16 *)(PS1_P(u8, *(u32 *)(grp + 0x4C)) + 0x64), 0x6E0, 0, 0); /* PS1-layout */
    }
}

extern StgPos St14_take_hit_bearing_origin;
/* The take-hit step of the hopping +0x328 actor, run by its per-frame wrapper while group flag 2 is set; returns 1. The word +0x33C
 * holds the hit: amount = its low 24 bits (nothing when 0), any of mask 0x38000000 = it hurts (else only sound 0xA3). A hurting hit
 * keeps the old HP f6E in fB2 and takes the amount off f6E; when f6E <= 0 group flag 2 clears, flags 0x48 set and the amount becomes
 * byte 9 of the kind row. With group flag 8 the amount adds up in +0x332: under that byte (and mask 0x20000000 clear) sound 0xA0
 * (f09 = 6 when f32E == 0), else unless f09 == 5 sound 0xA2 and the knock-back: f09 = 7 or 8 and f56 from the bearing to the point
 * +0x344 (Stg_actor_hops_back / _forward), +0x332 cleared. Then the flash colour f15E = 0x7FFF and f03 mask 0x40 clears. */
s32 Stg_actor_take_hit(StgRec *rec) {
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout */
    u32 hit = *(u32 *)(grp + 0x14); /* PS1-layout */
    s32 amount = hit & PSX_TAG_ADDR_MASK;
    u32 total;
    s32 sound;

    if (amount != 0) {
        if (hit & 0x38000000) {
            *(u16 *)((u8 *)rec + 0xB2) = *(u16 *)((u8 *)rec + 0x6E); /* PS1-layout */
            *(u16 *)((u8 *)rec + 0x6E) -= amount; /* PS1-layout */
            if ((s16)*(u16 *)((u8 *)rec + 0x6E) <= 0) { /* PS1-layout */
                *(u16 *)grp = (*(u16 *)grp & 0xFFFD) | 0x48;
                amount = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(grp + 6) * 16 + 9]; /* PS1-layout */
            }
            if (*(u16 *)grp & 8) {
                total = *(u16 *)(grp + 0xA) + amount; /* PS1-layout */
                *(u16 *)(grp + 0xA) = total; /* PS1-layout */
                if (!(*(u32 *)(grp + 0x14) & 0x20000000) /* PS1-layout */
                    && (s16)total < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(grp + 6) * 16 + 9]) { /* PS1-layout */
                    if (*(s16 *)(grp + 6) == 0) { /* PS1-layout */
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
                func_8001A050(0xA2, &rec->pos);
                if (*(u16 *)(grp + 0x22) & 1) { /* PS1-layout */
                    /* PS1-layout: grp + 0x1C, + 0x44 */
                    *(s16 *)(grp + 0x44) = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(grp + 0x1C)); /* PS1-layout */
                    if ((((rec->f56 - *(s16 *)(grp + 0x44)) + 0x400) & 0xFFF) < 0x800) { /* PS1-layout */
                        rec->f09 = 7;
                        rec->f56 = *(u16 *)(grp + 0x44); /* PS1-layout */
                    } else {
                        rec->f09 = 8;
                        rec->f56 = (*(u16 *)(grp + 0x44) + 0x800) & 0xFFF; /* PS1-layout */
                    }
                } else {
                    /* PS1-layout: grp + 0x1C, + 0x44 */
                    *(s16 *)(grp + 0x44) = Bearing_between_svec((SVECTOR *)&St14_take_hit_bearing_origin, (SVECTOR *)(grp + 0x1C)); /* PS1-layout */
                    if ((((*(s16 *)(grp + 0x44) - rec->f56) + 0x400) & 0xFFF) < 0x800) { /* PS1-layout */
                        rec->f09 = 8;
                        rec->f56 = *(u16 *)(grp + 0x44); /* PS1-layout */
                    } else {
                        rec->f09 = 7;
                        rec->f56 = (*(u16 *)(grp + 0x44) + 0x800) & 0xFFF; /* PS1-layout */
                    }
                }
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                *(u16 *)(grp + 0xA) = 0; /* PS1-layout */
            } else {
                if ((*(u32 *)(grp + 0x14) & 0x20000000) /* PS1-layout */
                    /* PS1-layout: grp + 6, + 0xA */
                    || (sound = 0xA0, !(*(s16 *)(grp + 0xA) < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[*(s16 *)(grp + 6) * 16 + 9]))) { /* PS1-layout */
                    sound = 0xA2;
                    if (rec->f09 == 5) {
call_a0:
                        sound = 0xA0;
                    }
                }
                func_8001A050(sound, &rec->pos);
            }
            rec->f15E = 0x7FFF;
            rec->f03 &= 0xBF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 St14_actor_slot_handlers[];

/* pos2 = pos; words 0x34, 0x38, 0x3C, 0x40 = words 0x1C, 0x20, 0x24, 0x28; rot2 = rot; calls St14_actor_slot_handlers[f03](h, word 0x28); when f00 has mask 0x02: func_8002C8CC(h, 0xC, 0x200, 0).
 * Entry of the kind table St14_pool_20_kind_35_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    u32 saved_word28;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    *(u32 *)((u8 *)h + 0x34) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x1C) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x38) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x20) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x3C) /* PS1-layout */ = *(u32 *)((u8 *)h + 0x24) /* PS1-layout */;
    saved_word28 = *(u32 *)((u8 *)h + 0x28) /* PS1-layout */;
    *(u32 *)((u8 *)h + 0x40) /* PS1-layout */ = saved_word28;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn2, St14_actor_slot_handlers[((StgRec *)h)->f03])((StgRec *)h, PS1_P(s32, saved_word28));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0xC, 0x200, 0);
    }
}

void func_8002F9C4(u8 *, u8 *);
extern u8 St14_interactive_object_ground_probe_vector[];
extern u8 St14_interactive_object_reach_box[];
void Chase_init(u8 *, u8, u32);
void *Stg_turn_offset_by_heading(void *, s32, s16, s16, s32);
/* Init of an actor slot: flag bits 1 and 2, size words 0x200, colour 0x4210, height from func_80048E6C, the animation rows, group flags 0 and word
 * 0x08880000, the box (-0x30, -0x48, 0, 0x48) and Chase_init on +0x328. The position copy at +0x310 is the box turned by the heading f56
 * plus the record's position; f6E, fB0 and fB2 = descriptor byte 8 of D_80098844 (by f02).
 * Called by the object's slot 0 state (Stg_interactive_object_state in st00) and Stg_interactive_object_talk (f09 0): sets the interactive object's flags, box and animation rows. */
void Stg_interactive_object_setup(StgRec *rec) {
    StgBox318 *box = (StgBox318 *)((u8 *)rec + 0x318); /* PS1-layout: the box halfwords from +0x318 */
    StgPos *sum = (StgPos *)((u8 *)rec + 0x310); /* PS1-layout: the position copy at +0x310 */
    StgPos turned;
    s32 height;
    s32 descriptor_value;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = func_80048E6C((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 0x10;
    rec->f78 = (s32)PS1_A(St14_interactive_object_ground_probe_vector);
    rec->f10 = (s32)PS1_A(St14_interactive_object_reach_box);
    rec->vel_x = 0xA;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f74 = 0;
    rec->f308 = 0;
    *sum = rec->pos;
    box->f0 = -0x30;
    box->f2 = -0x48;
    box->f6 = 0x48;
    rec->f31C = 0;
    STG_SET_HALF_PAIR(rec->f30C, rec->f30E, 0, 0x888);
    rec->f30A = 0;
    Chase_init((u8 *)rec + 0x328 /* PS1-layout */, 0, -0x60);
    Stg_turn_offset_by_heading(&turned, rec->f56, box->f0, box->f2, (s16)rec->f31C);
    *sum = turned;
    sum->x += rec->pos.x;
    sum->y += rec->pos.y;
    sum->z += rec->pos.z;
    descriptor_value = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8];
    rec->f09 = 0;
    rec->f6E = descriptor_value;
    rec->fB0 = descriptor_value;
    rec->fB2 = descriptor_value;
}
