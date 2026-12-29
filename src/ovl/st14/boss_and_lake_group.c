/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "entryalias.h"
#include "psyq/libgpu.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
#include "stgturn.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "stgmove.h"
#include "bearing.h"
#include "stage_id.h"
s32 Chase_step_toward_player(void *, u8 *);
void Stg_actor_reaction_turn_quarter(StgRec *h);
void St14_boss_enter_state_1(StgRec *rec);
void Pool_defer_classC0_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_classE0_free(u8 *rec);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_init_script_pair_cursor(s32 unused, StgTabRec *r, s32 table_index);
void Table_lookup_entry_stage(u8 *, u8 *);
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
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *rec);
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *rec);
extern u32 St14_scene_25_phases[];
void Stg_dispatch_f04(StgRec *obj);
void St14_idle_scene_25_cue_01(StgHdlRec *h);
extern u32 St14_scene_1B_phases[];
void Stg_dispatch_f04_b(StgRec *obj);
void St14_idle_scene_1B_cue_01(StgHdlRec *h);
void St14_cue_02_step_linked_actor_phases_3_4(StgHdlRec *h);
extern u32 St14_watch_handlers[];
void St14_dispatch_watch(ObjHdr *hdr);
extern u32 St14_spinning_object_handlers[];
void St14_dispatch_spinning_object(ObjHdr *hdr);
extern u32 St14_entry_and_switch_subtypes[];
void Stg_dispatch_subtype(ObjHdr *h);
extern u32 St14_entry_object_states[];
void St14_dispatch_entry_object(StgFx *hdr);
void St14_defer_classE0_free_23C4(StgRec *rec);
extern u32 St14_burst_object_states[];
void St14_dispatch_burst_object(StgFx *hdr);
extern u32 St14_held_burst_phases[];
void Stg_dispatch_held_burst_phase(StgRec *obj);
void St14_defer_classE0_free_2EC4(StgRec *rec);
void St14_dispatch_burst_object_b(StgFx *hdr);
void St14_idle_entry_and_switch_subtype_3(StgFx *unused);
extern u32 St14_player_contact_phases[];
void Stg_player_contact_state_run(StgFx *h);
void St14_idle_player_contact_phase_2(StgRec *unused);
void Stg_player_contact_release(StgFx *h);
void St14_idle_entry_and_switch_subtype_5(StgFx *unused);
void St14_defer_classE0_free_37E8(u8 *rec);
void St14_idle_hit_switch_phase_0(StgRec *unused);
void Stg_obj_child_release(u8 *rec);
void Stg_obj_squash_init(StgRec *rec);
extern u32 St14_sprite_fx_handlers[];
void St14_dispatch_sprite_fx(ObjHdr *hdr);
void Stg_sprite_fx_fade_shrink(StgRec *h);
extern u32 St14_growing_fading_effect_states[];
void St14_dispatch_growing_fading_effect(ObjHdr *hdr);
void St14_defer_record_48_free_583C(StgRec *rec);
extern u32 St14_spark_states[];
void St14_dispatch_sparks(ObjHdr *hdr);
void St14_defer_record_48_free_5D08(StgRec *rec);
void St14_defer_record_3C0_free_6418(u8 *record_bytes);
void St14_defer_record_3C0_free_8B04(StgRec *h);
void St14_defer_record_3C0_free_9AEC(u8 *rec);
void Stg_actor_patrol_wait_timer(StgRec *rec);
void Stg_actor_approach_return_after_wait(StgRec *rec);
extern u32 St14_close_range_states[];
void Stg_dispatch_state(StgRec *obj);
void Stg_actor_close_wait_event(StgRec *rec);
void Stg_actor_close_ramp_up(StgRec *rec);
void Stg_actor_close_ramp_down(StgRec *rec);
void Stg_actor_hop_start(StgRec *rec);
void Stg_actor_reaction_turn_hold_tint(StgRec *h);
extern u32 St14_chase_actor_states[];
void Stg_actor_run(ObjHdr *hdr);
extern u32 St14_dash_states[];
void Stg_dispatch_state_b(StgRec *obj);
void Stg_actor_hit_hop_launch(StgRec *);
void Stg_actor_hit_hop_land(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *rec);
void Stg_idle_chase_actor_7(StgRec *unused);
void Stg_actor_release(StgRec *rec);
typedef struct {
    u8 pad0[4];
    u16 flags;
    u16 random;
    u16 countdown;
    s16 turn_duration;
    u8 padC[0x2C];
    s16 start_yaw;
    s16 target_yaw;
    s16 turn_step;
    u16 counter;
} StgGrp14;
PS1_LAYOUT(StgGrp14, 0x40);
STATIC_ASSERT(STG_OFF(StgGrp14, turn_duration) == 0xA, stggrp14_off_fA);
STATIC_ASSERT(STG_OFF(StgGrp14, start_yaw) == 0x38, stggrp14_off_f38);
STATIC_ASSERT(STG_OFF(StgGrp14, target_yaw) == 0x3A, stggrp14_off_f3A);
STATIC_ASSERT(STG_OFF(StgGrp14, turn_step) == 0x3C, stggrp14_off_f3C);
STATIC_ASSERT(STG_OFF(StgGrp14, counter) == 0x3E, stggrp14_off_f3E);

s32 St14_group_path_is_blocked(StgRec *rec);

void Actor_move_by_heading(u8 *, s32, s32, s32);
/* Wander state machine, run each frame: state 0/1 count a timer (g->f8) down, then pick a turn rate (g->f3C: 0 or
 * +-0x20 by g->f6 & 0xF) or, for 0xF, stop and play animation 2 (states 2-4); turns f56, moves via Actor_move_by_heading,
 * and on a collision (St14_group_path_is_blocked) snaps back to the previous position and stops. Pins y and sets g->f4 bit 0. */
void St14_step_wander(StgRec *rec) {
    StgGrp14 *g = (StgGrp14 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328 */
    StgMove *m;

    switch (rec->f0B) {
    case 0:
        rec->f0B = 1;
        /* f6 is read again below (not cached): a local holding it changes the load order and the frame (536 -> 532 B) */
        g->countdown = g->random % 60 + 0x1E;
        break;
    case 1:
        g->countdown--;
        /* (s16): the asm tests the decremented halfword sign-extended (sll 16), not masked (andi 0xFFFF) */
        if ((s16)g->countdown == 0) {
            s32 turn_sel;

            turn_sel = g->random & 0xF;
            rec->vel_x = 0x180;
            if (turn_sel < 7) {
                g->turn_step = 0;
                rec->f0B = 0;
            } else if (turn_sel < 0xB) {
                g->turn_step = 0x20;
                rec->f0B = 0;
            } else if (turn_sel < 0xF) {
                g->turn_step = -0x20;
                rec->f0B = 0;
            } else {
                g->turn_step = 0;
                rec->vel_x = 0;
                rec->f0B = 2;
            }
        }
        break;
    case 2:
        rec->f0B = 3;
        rec->anim_id = 2;
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f0B = 4;
        }
        break;
    case 4:
        rec->f56 -= 0x800;
        rec->f0B = 1;
        rec->vel_x = 0x180;
        rec->anim_id = 1;
        g->countdown = 2;
        break;
    }
    rec->f56 = (rec->f56 + g->turn_step) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    /* (s16): the asm tests the callee's result as a halfword (sll 16) */
    if ((s16)St14_group_path_is_blocked(rec)) {
        m = (StgMove *)rec; /* PS1-layout */
        m->pos = m->pos2;
        m->fix = m->fix2;
        g->turn_step = 0;
        rec->vel_x = 0;
        rec->f0B = 2;
    }
    rec->pos.y = -0x200;
    rec->f20 = 0xFE000000;
    if (g->flags & 0x20) {
        g->flags |= 1;
    }
}

/* Per-frame group sequence: uses the actor position and group countdowns to select
 * and interpolate its heading; requests animation/state changes and updates
 * the group record. The actor kind and group flag meanings remain unknown. */
#ifdef NON_MATCHING
void St14_step_walk_and_turn(StgRec *rec) {
    StgGrp14 *group = (StgGrp14 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328 */
    s32 direction;

    switch (rec->f0B) {
    case 0:
        rec->anim_id = 1;
        if (rec->pos.x < -0x200) {
            if (rec->pos.x < -0x800) {
                rec->f0B = 5;
                direction = 0xC00;
            } else {
                direction = 0x400;
                rec->f0B = 1;
            }
        } else if (rec->pos.x > 0x400) {
            rec->f0B = 5;
            direction = 0x400;
        } else {
            direction = 0xC00;
            rec->f0B = 1;
        }
        group->target_yaw = direction;
        group->start_yaw = rec->f56;
        group->turn_duration = 0x1E;
        group->countdown = 0x1E;
        if (group->target_yaw - group->start_yaw >= 0x800) {
            group->start_yaw = group->start_yaw + 0x1000;
        } else if (group->start_yaw - group->target_yaw >= 0x800) {
            group->target_yaw = group->target_yaw + 0x1000;
        }
        break;
    case 1:
        group->countdown--;
        rec->f56 = ((s16)group->countdown * group->start_yaw + (group->turn_duration - (s16)group->countdown) * group->target_yaw) / group->turn_duration;
        if ((s16)group->countdown == 0) {
            rec->f56 = (u16)group->target_yaw & 0xFFF;
            rec->vel_x = 0x200;
            rec->f0B = 2;
        }
        break;
    case 2:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->pos.x < -0x200) {
            if (rec->pos.x < -0xA00) {
                rec->anim_id = 2;
                rec->f0B = 3;
            }
        } else if (rec->pos.x > 0x600) {
            rec->anim_id = 2;
            rec->f0B = 3;
        }
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f0B = 4;
        }
        break;
    case 4:
        rec->anim_id = 1;
        rec->f0B = 6;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        break;
    case 5:
        group->countdown--;
        rec->f56 = ((s16)group->countdown * group->start_yaw + (group->turn_duration - (s16)group->countdown) * group->target_yaw) / group->turn_duration;
        if ((s16)group->countdown == 0) {
            rec->f56 = (u16)group->target_yaw & 0xFFF;
            rec->vel_x = 0x200;
            rec->f0B = 6;
        }
        break;
    case 6:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->pos.x < -0x200) {
            if (rec->pos.x >= -0x7FF) {
                rec->anim_id = 8;
                rec->f0B = 7;
            }
        } else if (rec->pos.x < 0x400) {
            rec->anim_id = 8;
            rec->f0B = 7;
        }
        break;
    case 7:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->fA7 == -1) {
            rec->anim_id = 9;
            rec->f0B = 8;
        }
        break;
    case 8:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->fA7 == -1) {
            rec->anim_id = 0xA;
            rec->f0B = 9;
            rec->vel_y = 0;
        }
        break;
    case 9:
        rec->vel_y = rec->vel_y + 0x40;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
        if (rec->pos.y >= -1) {
            rec->pos.x = -0x200;
            rec->pos.y = -1;
            rec->anim_id = 0xB;
            rec->f0B = 0xA;
            rec->vel_y = 0;
            *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
            rec->f1C = rec->pos.x * 0x10000;
            rec->f20 = rec->pos.y * 0x10000;
        }
        break;
    case 10:
        rec->vel_x = rec->vel_x - 0x20;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->vel_x == 0) {
            rec->anim_id = 0;
            group->flags |= 1;
        }
        break;
    }
}
#else
/* PS1EXACT(M11/P5): Declare the void movement call as returning int and discard the result. */
void St14_step_walk_and_turn(StgRec *rec) {
    extern int move_result(u8 *, s32, s32, s32) __asm__("Actor_move_by_heading");
    StgGrp14 *group = (StgGrp14 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328 */
    s32 direction;

    switch (rec->f0B) {
    case 0:
        rec->anim_id = 1;
        if (rec->pos.x < -0x200) {
            if (rec->pos.x < -0x800) {
                rec->f0B = 5;
                direction = 0xC00;
            } else {
                direction = 0x400;
                rec->f0B = 1;
            }
        } else if (rec->pos.x > 0x400) {
            rec->f0B = 5;
            direction = 0x400;
        } else {
            direction = 0xC00;
            rec->f0B = 1;
        }
        group->target_yaw = direction;
        group->start_yaw = rec->f56;
        group->turn_duration = 0x1E;
        group->countdown = 0x1E;
        if (group->target_yaw - group->start_yaw >= 0x800) {
            group->start_yaw = group->start_yaw + 0x1000;
        } else if (group->start_yaw - group->target_yaw >= 0x800) {
            group->target_yaw = group->target_yaw + 0x1000;
        }
        break;
    case 1:
        group->countdown--;
        rec->f56 = ((s16)group->countdown * group->start_yaw + (group->turn_duration - (s16)group->countdown) * group->target_yaw) / group->turn_duration;
        if ((s16)group->countdown == 0) {
            rec->f56 = (u16)group->target_yaw & 0xFFF;
            rec->vel_x = 0x200;
            rec->f0B = 2;
        }
        break;
    case 2:
        move_result((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->pos.x < -0x200) {
            if (rec->pos.x < -0xA00) {
                rec->anim_id = 2;
                rec->f0B = 3;
            }
        } else if (rec->pos.x > 0x600) {
            rec->anim_id = 2;
            rec->f0B = 3;
        }
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f0B = 4;
        }
        break;
    case 4:
        rec->anim_id = 1;
        rec->f0B = 6;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        break;
    case 5:
        group->countdown--;
        rec->f56 = ((s16)group->countdown * group->start_yaw + (group->turn_duration - (s16)group->countdown) * group->target_yaw) / group->turn_duration;
        if ((s16)group->countdown == 0) {
            rec->f56 = (u16)group->target_yaw & 0xFFF;
            rec->vel_x = 0x200;
            rec->f0B = 6;
        }
        break;
    case 6:
        move_result((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->pos.x < -0x200) {
            if (rec->pos.x >= -0x7FF) {
                rec->anim_id = 8;
                rec->f0B = 7;
            }
        } else if (rec->pos.x < 0x400) {
            rec->anim_id = 8;
            rec->f0B = 7;
        }
        break;
    case 7:
        move_result((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->fA7 == -1) {
            rec->anim_id = 9;
            rec->f0B = 8;
        }
        break;
    case 8:
        move_result((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->fA7 == -1) {
            rec->anim_id = 0xA;
            rec->f0B = 9;
            rec->vel_y = 0;
        }
        break;
    case 9:
        rec->vel_y = rec->vel_y + 0x40;
        move_result((u8 *)rec, rec->vel_x, rec->vel_y, 0);
        if (rec->pos.y >= -1) {
            rec->pos.x = -0x200;
            rec->pos.y = -1;
            rec->anim_id = 0xB;
            rec->f0B = 0xA;
            rec->vel_y = 0;
            *(u32 *)((u8 *)rec + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
            rec->f1C = rec->pos.x * 0x10000;
            rec->f20 = rec->pos.y * 0x10000;
        }
        break;
    case 10:
        rec->vel_x = rec->vel_x - 0x20;
        move_result((u8 *)rec, rec->vel_x, 0, 0);
        if (rec->vel_x == 0) {
            rec->anim_id = 0;
            group->flags |= 1;
        }
        break;
    }
}
#endif


/* Starts a sixteen-tick forward leap after clip 0xC completes.
 * Applies gravity each tick, then plays the landing and recovery
 * clips before resetting the chase state and setting group flag 1. */
void St14_step_forward_leap(StgRec *actor) {
    StgGrp14 *group = (StgGrp14 *)((u8 *)actor + 0x328); /* PS1-layout: group at 0x328 */

    switch (actor->f0B) {
    case 0:
        actor->anim_id = 0xC;
        actor->f0B = 1;
        return;
    case 1:
        if (actor->fA7 == -1) {
            actor->vel_x = 0x200;
            actor->vel_y = -0x400;
            group->countdown = 0x10;
            actor->anim_id = 0xD;
            actor->f0B = 2;
            Sound_queue_command_at(0x194, &actor->pos);
            return;
        }
    default:
        return;
    case 2:
        group->countdown = group->countdown - 1;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, 0);
        actor->vel_y = actor->vel_y + 0x40;
        /* NEEDED: the signed test gives lh; omitting the cast changes one instruction to lhu. */
        if ((s16)group->countdown == 0) {
            actor->anim_id = 0xE;
            actor->f0B = 3;
            return;
        }
        break;
    case 3:
        actor->vel_y = 0;
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        if (actor->fA7 == -1) {
            actor->vel_x = 0x180;
            actor->anim_id = 0xF;
            actor->vel_y = 0;
            actor->f0B = 4;
            return;
        }
        break;
    case 4:
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        if (actor->fA7 == -1) {
            Chase_reset((u8 *)group + 0x28); /* PS1-layout: chase state begins at actor +0x350 */
            actor->anim_id = 1;
            group->flags = group->flags | 1;
        }
        break;
    }
}

s32 Bearing_between_svec(SVECTOR *, SVECTOR *);

/* Switch on f0B, with the player work (Player_work). Case 0: pos is copied to +0x370 and from there
 * to +0x368; f360 = f56 (as u16); when mask 0x80 of f32C is set and f366 < 3, f362 =
 * Bearing_between_svec(the copy at +0x370, &player pos); else f362 = 0xC00 (0x400 when mask 0x0001 of the
 * halfword at +0x32E is set) and the halfword at +0x370 = -0x200. Then if f362 - f360 >= 0x800,
 * f360 += 0x1000, else if f360 - f362 >= 0x800, f362 += 0x1000. Then f330 = f332 = 0x1E, fAC =
 * 0x10, f0B = 1. Case 1: when fA7 == -1: fAC = 0x11, f46 = -0x400, f0B = 2, Sound_queue_command_at(0x194,
 * &pos). Case 2: when f46 >= 0 (s16), fAC = 0x12; always f330 -= 1, f46 += 0x40,
 * Actor_move_by_heading(rec, 0, f46, 0), then pos.x and f56 are interpolated with weights f330 and f332 -
 * f330 (pos.x between (s16)f368 and (s16)f370, f56 between f360 and f362, divided by f332); when
 * f330 == 0: pos = the copy at +0x370, fAC = 0x13, f0B = 3, f1C, f20 and f24 = pos x, y, z << 16,
 * f56 = (u16)f362 & 0xFFF. Case 3: when fA7 == -1: mask 0x0001 set in f32C. */
/* Switch on f0B, with the player work (Player_work). Case 0: pos is copied to +0x370 and from there
 * to +0x368; f360 = f56 (as u16); when mask 0x80 of f32C is set and f366 < 3, f362 =
 * Bearing_between_svec(the copy at +0x370, &player pos); else f362 = 0xC00 (0x400 when mask 0x0001 of the
 * halfword at +0x32E is set) and the halfword at +0x370 = -0x200. Then if f362 - f360 >= 0x800,
 * f360 += 0x1000, else if f360 - f362 >= 0x800, f362 += 0x1000. Then f330 = f332 = 0x1E, fAC =
 * 0x10, f0B = 1. Case 1: when fA7 == -1: fAC = 0x11, f46 = -0x400, f0B = 2, Sound_queue_command_at(0x194,
 * &pos). Case 2: when f46 >= 0 (s16), fAC = 0x12; always f330 -= 1, f46 += 0x40,
 * Actor_move_by_heading(rec, 0, f46, 0), then pos.x and f56 are interpolated with weights f330 and f332 -
 * f330 (pos.x between (s16)f368 and (s16)f370, f56 between f360 and f362, divided by f332); when
 * f330 == 0: pos = the copy at +0x370, fAC = 0x13, f0B = 3, f1C, f20 and f24 = pos x, y, z << 16,
 * f56 = (u16)f362 & 0xFFF. Case 3: when fA7 == -1: mask 0x0001 set in f32C. */
void St14_step_interpolated_leap_and_turn(StgRec *rec) {
    u8 *g = (u8 *)rec + 0x328; /* PS1-layout: the group at 0x328 */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f0B) {
    case 0:
        *(StgPos *)((u8 *)rec + 0x370) = rec->pos; /* PS1-layout */
        *(StgPos *)((u8 *)rec + 0x368) = *(StgPos *)((u8 *)rec + 0x370); /* PS1-layout */
        rec->f360 = *(u16 *)&rec->f56; /* the angle copied unsigned (lhu) */
        if ((rec->f32C & 0x80) && rec->f366 < 3) {
            rec->f362 = Bearing_between_svec((SVECTOR *)((u8 *)rec + 0x370) /* PS1-layout */, (SVECTOR *)&pl->pos);
        } else {
            s32 v = 0xC00;

            if (((StgGrp14 *)g)->random & 1) {
                v = 0x400;
            }
            ((StgGrp14 *)g)->target_yaw = v;
            *(s16 *)(g + 0x48) = -0x200; /* PS1-layout */
        }
        {
            /* a and b stay s16: as s32 they are 16 and 15 lines off */
            s16 a = ((StgGrp14 *)g)->target_yaw;
            s16 b = ((StgGrp14 *)g)->start_yaw;

            if (a - b >= 0x800) {
                ((StgGrp14 *)g)->start_yaw = b + 0x1000;
            } else if (b - a >= 0x800) {
                ((StgGrp14 *)g)->target_yaw = a + 0x1000;
            }
        }
        ((StgGrp14 *)g)->turn_duration = 0x1E;
        *(s16 *)(g + 8) = 0x1E; /* PS1-layout */
        rec->anim_id = 0x10;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->anim_id = 0x11;
            rec->vel_y = -0x400;
            rec->f0B = 2;
            Sound_queue_command_at(0x194, &rec->pos);
        }
        return;
    case 2:
        if (rec->vel_y >= 0) {
            rec->anim_id = 0x12;
        }
        rec->f330 = rec->f330 - 1;
        rec->vel_y = rec->vel_y + 0x40;
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y, 0);
        /* f332 and f362 are read again, not cached: a local is 19 lines off (840 B) and 32 lines off (848 B) against 844 B */
        rec->pos.x = (rec->f330 * (s16)rec->f368 + (rec->f332 - rec->f330) * (s16)rec->f370) / rec->f332;
        rec->f56 = (rec->f330 * rec->f360 + (rec->f332 - rec->f330) * rec->f362) / rec->f332;
        if (rec->f330 == 0) {
            rec->pos = *(StgPos *)((u8 *)rec + 0x370); /* PS1-layout */
            rec->anim_id = 0x13;
            rec->f0B = 3;
            rec->f1C = (u32)(s32)rec->pos.x << 16;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            rec->f24 = (u32)(s32)rec->pos.z << 16;
            rec->f56 = rec->f362 & 0xFFF;
        }
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->f32C |= 1;
        }
        break;
    }
}

s32 St14_probe_player_and_turn_heading(StgRec *, s32, s32);
void St14_spawn_effect_5_and_play_sound_193(StgRec *rec);

/* Starts clips 5, 6 and 7 in order. During clip 6, runs the motion
 * step and periodically spawns an effect with sound 0x193. Marks
 * the state complete when clip 7 ends. */
void St14_step_timed_clip_05_to_07(StgRec *actor) {
    switch (actor->f0B) {
    case 0:
        actor->anim_id = 5;
        actor->f0B = 1;
        return;
    case 1:
        if (actor->fA7 == -1) {
            actor->f330 = 0x3C;
            actor->anim_id = 6;
            actor->f0B = 2;
            return;
        }
        return;
    case 2:
        St14_probe_player_and_turn_heading(actor, 2, 0x10);
        if (!((u16)actor->f330 & 0xF)) {
            St14_spawn_effect_5_and_play_sound_193(actor);
        }
        actor->f330 = (u16)actor->f330 - 1;
        if (actor->f330 == 0) {
            actor->anim_id = 7;
            actor->f0B = 3;
            return;
        }
        break;
    case 3:
        if (actor->fA7 == -1) {
            actor->f32C |= 1;
        }
        break;
    }
}

/* Switch on f0B: case 0 sets fAC = 3 and f0B = 1; case 1 sets mask 0x0001 in f32C when fA7 == -1.
 * Other values do nothing. */
void St14_step_clip_03_then_flag(StgRec *rec) {
    switch (rec->f0B) {
    case 0:
        rec->anim_id = 3;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->f32C |= 1;
        }
        return;
    }
}

/* Switch on f0B: case 0 sets fAC = 4 and f0B = 1; case 1 sets mask 0x0001 in f32C when fA7 == -1.
 * Other values do nothing. */
void St14_step_clip_04_then_flag(StgRec *rec) {
    switch (rec->f0B) {
    case 0:
        rec->anim_id = 4;
        rec->f0B = 1;
        return;
    case 1:
        if (rec->fA7 == -1) {
            rec->f32C |= 1;
        }
        return;
    }
}

/* Takes a free effect record (Pool_take_small_effect); when there is one, kind = 5, f2 = 0x80, f3 = 0x42 and
 * f38 = the x, y, z of the point it is given. Callers: St14_lake_group_apply_hit_damage (the record's
 * pos) and Stg_step_lake_group_actor_fall (four f180 points). Copies: st06 Stg_fx_spawn_kind5_at_point / _b. */
void Stg_fx_spawn_kind5_at_point(StgPos *point) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = point->x;
        fx->pos.y = point->y;
        fx->pos.z = point->z;
    }
}

u8 *Pool_take_class60_actor(void);

/* p = Pool_take_class60_actor(); when it is not NULL: byte 0 = 5, byte 2 = 0x28, byte 3 = 0, the StgPos at
 * +0x14 = the StgPos at record +0x188, the halfwords at +0x64 and +0x66 = (u16) rot.x and rot.y.
 * Always, after that: Sound_queue_command_at(0x193, &pos). */
void St14_spawn_effect_5_and_play_sound_193(StgRec *rec) {
    StgRec *slot;

    /* the new pool record (st00 holds Pool_take_class60_actor's result as a StgRec too) */
    slot = (StgRec *)Pool_take_class60_actor();
    if (slot != NULL) {
        slot->f00 = 5;
        slot->f02 = 0x28;
        slot->f03 = 0;
        slot->pos = *(StgPos *)&rec->f180[1];
        slot->f64 = ((StgMove *)rec)->rot.x;
        slot->f66 = ((StgMove *)rec)->rot.y;
    }
    Sound_queue_command_at(0x193, &((StgMove *)rec)->pos);
}

/* Spawns the crossing effect: fx = Pool_take_small_effect(); when it is not NULL: kind = 5, f2 = 0x17, f3 = 0, f0C = the low byte of `arg`,
 * f38.x = 0 when bit 1 of arg is set (else -0x400), f38.y = pos.y - 0x80, f38.z = pos.z. Always, after that: Sound_queue_command_at(0x195 when
 * bit 0 of arg is set, else 0x192, &pos). Its last 56 bytes are also the stale-tail entry St14_stop_at_crossing_fx_tail (the
 * PS1_ENTRY_ALIAS line below). */
void St14_spawn_crossing_fx(StgRec *rec, s32 arg) {
    StgFx *fx;
    u8 kind = arg; /* the byte stored at f0C and tested for the sound; the original keeps it in its own register ($s2) */

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x17;
        fx->f3 = 0;
        fx->f0C = kind;
        if (arg & 2) {
            fx->pos.x = 0;
        } else {
            fx->pos.x = -0x400;
        }
        fx->pos.y = (u16)rec->pos.y - 0x80;
        fx->pos.z = rec->pos.z;
    }
    Sound_queue_command_at(!(kind & 1) ? 0x192 : 0x195, &rec->pos);
}

/* Not a function: the tail of St14_spawn_crossing_fx from its f38.z store on, run on that function's s0/s2 and frame. Its only callers
 * are the 16 calls St14_stop_at_crossing_fx_tail(0, k, 1, &p) in St14_call_stale_tail_at_square_offsets (stage_objects.c), a stale copy
 * of st0e code meant for st0e's spark ring at the same address. [M42] form (i): on PC it stops with the missing-function report
 * (include/entryalias.h STOP, pc_hook_stale_tail_entry). */
void St14_stop_at_crossing_fx_tail(s32 zero, s32 kind, s32 count, void *pos);
PS1_ENTRY_ALIAS(St14_stop_at_crossing_fx_tail, St14_spawn_crossing_fx, 116, 56, STOP);

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);

/* Returns r. pl->fC4 = the StgPos at player +0x3A8 and the StgPos at record +0xC4 = f180[0];
 * sp20 = {probe_range, 9, 4} (s16); r = Actor_probe_target_direction(rec, player work, sp20, sp10). When mask 0x2 of r
 * is clear: f56 = f56 - turn_step if mask 0x1 of r is set, else f56 + turn_step, then & 0xFFF. When mask
 * 0x2 is set, f56 is left alone. */
s32 St14_probe_player_and_turn_heading(StgRec *rec, s32 probe_range, s32 turn_step) {
    s32 probe_result[4];
    s16 probe_args[3];
    s32 r;
    PL_WORK *pl = (PL_WORK *)Player_work;

    pl->fC4 = *(StgPos *)((u8 *)pl + 0x3A8); /* PS1-layout: no named PL_WORK member at +0x3A8 */
    *(StgPos *)((u8 *)rec + 0xC4) = *(StgPos *)&rec->f180[0]; /* PS1-layout */
    probe_args[1] = 9;
    probe_args[0] = probe_range;
    probe_args[2] = 4;
    r = Actor_probe_target_direction((u8 *)rec, Player_work, probe_args, probe_result);
    if (!(r & 2)) {
        if (r & 1) {
            rec->f56 = rec->f56 - turn_step;
        } else {
            rec->f56 = rec->f56 + turn_step;
        }
        rec->f56 = rec->f56 & 0xFFF;
    }
    return r;
}

/* Select the next group motion on completion of the current one.
 * Use the group flags and retry count to choose a turn, retry or reset. */
void St14_select_group_motion_state(StgRec *rec) {
    StgGrp14 *g = (StgGrp14 *)((u8 *)rec + 0x328); /* PS1-layout: the group at 0x328; +4 flags, +6 halfword, +0x3E counter */
    u32 flags;
    u32 temp;

    flags = rec->f32C;
    if (flags & 0x200) {
        rec->f32C = flags & 0xFDFF;
        rec->f09 = 7;
        return;
    }
    switch (rec->f09) {
    case 0:
        temp = g->flags;
        flags = temp & 0xFFFB;
        g->flags = flags;
        if ((temp & 0x100) && (s16)g->counter < 3) {
            g->flags = flags | 4;
            if ((u32)rec->f80 > 0x40000) { /* f80 is read here and again in case 4 on purpose: caching it in one local changes 13 lines (formlint) */
                rec->f09 = 5;
            } else if ((g->random & 0xF) < 0xD) {
                rec->f09 = 6;
            } else {
                rec->f09 = 5;
            }
        } else {
            rec->f09 = 4;
        }
        g->flags = g->flags & 0xFEFF;
        return;
    case 1:
        rec->f09 = 2;
        return;
    case 2:
        g->flags = g->flags | 0x80;
        rec->f09 = 4;
        return;
    case 3:
        rec->f09 = 1;
        return;
    case 4:
        flags = g->flags;
        if (flags & 0x80) {
            if ((s16)g->counter < 3) {
                g->flags = flags | 4;
                if ((u32)rec->f80 > 0x40000) {
                    rec->f09 = 5;
                } else if ((g->random & 0xF) < 0xD) {
                    rec->f09 = 6;
                } else {
                    rec->f09 = 5;
                }
            } else {
                goto clear_counter; /* the counter is cleared with or without the flag: a shared tail */
            }
        } else {
clear_counter:
            g->counter = 0;
            rec->f09 = 3;
        }
        g->flags = g->flags & 0xFF7F;
        return;
    case 5:
    case 6:
        g->counter = g->counter + 1;
        /* fallthrough */
    case 7:
        rec->f09 = 0;
        /* fallthrough */
    default:
        return;
    }
}

s32 Map_probe_floor(u8 *, s32 *, s32, u32);

/* Probes the floor 0x100 units along Z in the direction of the heading.
 * Reports a block if the height changes or X lies outside the corridor. */
s32 St14_group_path_is_blocked(StgRec *rec) {
    StgPos probe_pos = rec->pos;
    s32 blocked = 0;
    /* narrow u16 local: a u32/s32 local changes 17 differing lines and shrinks the function from 260 to 252 bytes */
    u16 corridor_offset;
    /* narrow s16 local: s32 changes 15 lines and shrinks the function from 260 to 256 bytes */
    s16 pos_x;
    /* narrow s16 local: s32 changes 4 lines and shrinks the function from 260 to 252 bytes */
    s16 probe_height;

    if ((u16)(rec->f56 - 0x400) >= 0x800) {
        probe_pos.z = probe_pos.z - 0x100;
    } else {
        probe_pos.z = probe_pos.z + 0x100;
    }
    probe_height = Map_probe_floor((u8 *)&probe_pos, NULL, 0, rec->f01);
    /* (s16) kept: without it 6 lines change and the function shrinks from 260 to 248 bytes (the original truncates both heights) */
    if (probe_height != (s16)Map_probe_floor((u8 *)&rec->pos, NULL, 0, rec->f01)) {
        blocked = 1;
    }
    pos_x = rec->pos.x;
    if (pos_x < -0x200) {
        corridor_offset = pos_x + 0x1100;
    } else {
        corridor_offset = pos_x - 0x100;
    }
    if (corridor_offset > 0xC00) {
        blocked = 1;
    }
    return blocked;
}

extern u32 D_80098844;

/* The call is written in each arm: one shared call (flags in a local) takes the argument registers differently. */
s32 St14_queue_near_object_joint(StgRec *r) {
    if ((*(u32 *)((u8 *)r + 8) /* PS1-layout */ & 0xFF00FF00) == 0x01000600) {
        r->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB]; /* PS1-layout: model record byte */
        *(StgPos *)((u8 *)r + 0x338) /* PS1-layout */ = *(StgPos *)&r->f180[8];
        Nearobj_append_single((u8 *)r + 0x338 /* PS1-layout */, 0x80, 0, 0x8000, r->f01, (u8 *)r + 0x340 /* PS1-layout */, (u16)r->f334 | 0x05880000, 0x800000, 0);
    } else {
        r->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xA]; /* PS1-layout: model record byte */
        *(StgPos *)((u8 *)r + 0x338) /* PS1-layout */ = *(StgPos *)&r->f180[0];
        Nearobj_append_single((u8 *)r + 0x338 /* PS1-layout */, 0x80, 0, 0x8000, r->f01, (u8 *)r + 0x340 /* PS1-layout */, (u16)r->f334 | 0x04880000, 0x800000, 0);
    }
    return 1;
}

/* Always returns 1. step = the low 24 bits (mask 0x00FFFFFF) of the word f340; fB2 = f6E. When
 * step != 0 and mask 0x18000000 of f340 is set: f15E = 0x7FFF, f6E -= step, Sound_queue_command_at(0xA0,
 * &pos). Then step = fB2 - f6E; when it is nonzero: if f6E <= 0 (s16): when (u16)(pos.x + 0x400) <
 * 0x401, Stg_fx_spawn_kind5_at_point(&pos), f08 = 2, f09 = 0, the halfword at +0xA = 0 and return 1; otherwise
 * f6E = 1. Then, when mask 0x0004 of f32C is set: the halfword at +0x336 += step and, when it is
 * >= (as s16) 4 * byte 9 of the record at D_80098844[f02], it is reset to 0 and mask 0x0201 is set
 * in f32C. */
s32 St14_lake_group_apply_hit_damage(StgRec *rec) {
    u32 flags = rec->f340; /* a flag word here (the field is an object address elsewhere) */
    s32 step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    u8 *grp = (u8 *)rec + 0x328; /* PS1-layout: the group at 0x328, which the compiler reaches through a register */
    u32 n;

    rec->fB2 = rec->f6E;
    if (step != 0 && (flags & 0x18000000)) {
        rec->f15E = 0x7FFF;
        rec->f6E = rec->f6E - step;
        Sound_queue_command_at(0xA0, &rec->pos);
    }
    step = rec->fB2 - rec->f6E; /* the same register serves as the step count and then the change */
    if (step != 0) {
        if (rec->f6E <= 0) {
            if ((u16)(rec->pos.x + 0x400) < 0x401) {
                Stg_fx_spawn_kind5_at_point(&rec->pos);
                rec->f08 = 2;
                rec->f09 = 0;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                return 1;
            }
            rec->f6E = 1;
        }
        if (((StgGrp14 *)grp)->flags & 4) {
            n = *(u16 *)(grp + 0xE) + step; /* PS1-layout */
            *(u16 *)(grp + 0xE) = n; /* PS1-layout */
            if ((s16)n >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9] * 4) { /* PS1-layout: model record byte */
                *(u16 *)(grp + 0xE) = 0; /* PS1-layout */
                ((StgGrp14 *)grp)->flags |= 0x201;
            }
        }
    }
    return 1;
}

void Actor_anim_tick_b(void *);
void Stg_step_model_row_sequence_pair(void *, void *);
extern u32 St14_title_controller_phases[];

/* Per-frame step of a stage object: runs the handler St14_title_controller_phases[f09], calls Actor_anim_tick_b when the signed
 * byte f0D is 0, then calls Stg_step_model_row_sequence_pair with the record and the block at +0x500. */
/* Equivalence test (kept): src/pc/functest/st14_Stg_title_controller_run.c (handler dispatch, the signed flag, callback mutations, all calls). */
/* FAKEMATCH(D7): the raw +0x500 sub-record pointer is formed at the top and passed once after the handler call and Actor_anim_tick_b (D7, refused 2026-11-02 / 11-11) */
void Stg_title_controller_run(ObjHdr *object) {
    u8 *update_block = (u8 *)object + 0x500; /* PS1-layout */

    PS1_FN(StgFn, St14_title_controller_phases[((u8 *)object)[9]])((StgRec *)object); /* PS1-layout */
    if (*(s8 *)&((u8 *)object)[0xD] == 0) { /* PS1-layout */
        Actor_anim_tick_b(object);
    }
    Stg_step_model_row_sequence_pair(object, update_block);
}

/* Class-0x40 kind 5, subkind 6: St14_pool_40_handler_rows[5] -> St14_pool_40_kind_05_subhandlers[6].
 * Actor_step_pool_40 supplies a 0x5A4-byte slot; this kind uses 24 entries
 * at +0x180 and the script at +0x500 within that slot. */
typedef struct StgTitleRec {
STG_REC_HEAD_PREFIX u8 f0F; STG_REC_010 STG_REC_0C4_GENERIC STG_REC_0CC SVECTOR entries[24]; u8 pad240[0x88]; STG_REC_2C8 STG_REC_308
STG_REC_350_GENERIC STG_REC_354 STG_REC_364_GENERIC STG_REC_36C_PREFIX
u8 f4E0[0x14]; u32 f4F4; u8 pad4F8[8]; StgTabRec script;
} StgTitleRec;
PS1_LAYOUT(StgTitleRec, 0x514);
STATIC_ASSERT(STG_OFF(StgTitleRec, entries[23].pad) == 0x23E, title_last_entry);
STATIC_ASSERT(STG_OFF(StgTitleRec, script) == 0x500, title_script);

/* Title-controller init: sets the flag bits and the facing (f56: 0xC00 or 0x800 by f03), loads the words at +0x158/+0x15C, writes the 0x4210 brightness halfword into each of the 0x18 entries from +0x186
 * (stride 8), sets bit 15 of the halfword at +0x22E, clears the bytes at +0x10B and +0x117, sets the four slot bytes to -1 (+0x143, +0x147, +0x14B, +0x14F) and steps to the next state.
 * The same function as st0e's Stg_title_controller_init (identical asm: tools/families.py). */
/* FAKEMATCH(D7, edited body): the script address is held across two calls for one use (2026-11-11 D7 R2 scope); direct member-at-use is 236 vs 252 B. Equivalence test kept: st14_Stg_title_controller_init. */
void Stg_title_controller_init(StgRec *rec) {
    StgTabRec *sub = &((StgTitleRec *)rec)->script; /* PS1-layout */
    u32 i;

    rec->f00 |= 2;
    rec->rot_x = 0;
    if (rec->f03 == 0) {
        rec->f56 = 0xC00;
    } else {
        rec->f56 = 0x800;
    }
    rec->scale_xy = 0x02000200;
    rec->rot_z = 0;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* PS1-layout: one word over f15C and f15E */
    rec->f15E = 0;
    for (i = 0; i < 0x18; i++) {
        ((StgTitleRec *)rec)->entries[i].pad = 0x4210; /* PS1-layout */
    }
    ((StgTitleRec *)rec)->entries[21].pad |= 0x8000; /* PS1-layout */
    Table_lookup_entry_stage((u8 *)rec, NULL);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    Stg_init_script_pair_cursor((s32)PS1_A(rec), (void *)sub, 0);
    rec->f10B = 0;
    rec->f117 = 0;
    rec->f143 = -1;
    rec->f147 = -1;
    rec->f14B = -1;
    rec->f14F = -1;
    rec->state = 0;
    rec->f0D++;
}


/* When state == 0: Actor_anim_select_yaw_pose(rec, 2, 0), f0D = 0, state += 1. Every call: pos.x += 3 if f03 ==
 * 0, else pos.z += 3; then pos2, fix2 and rot2 are copied from pos, fix and rot. */
void Stg_title_controller_phase_1_walk(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->f0D = 0;
        rec->state++;
    }
    if (rec->f03 == 0) {
        m->pos.x += 3;
    } else {
        m->pos.z += 3;
    }
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
}

extern s32 D_800C4C58;

/* When state == 0: Actor_anim_select_yaw_pose(rec, 0x10, 0), state += 1. Every call, when D_800C4C58 == 0x4B:
 * Stg_init_script_pair_cursor(rec, the sub-record at +0x500, 1). */
/* FAKEMATCH(D7, edited body): the typed owning-member address is held across the animation call; its kind cast is outside the 2026-11-11 R2 no-view exception. */
void Stg_title_controller_phase_2_cue_row_1(StgRec *rec) {
    StgTabRec *subrecord = &((StgTitleRec *)rec)->script;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x10, 0);
        rec->state++;
    }
    if (D_800C4C58 == 0x4B) {
        Stg_init_script_pair_cursor((s32)PS1_A(rec), (void *)subrecord, 1);
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(rec, 0x11, 0), the bytes at +0x10B and +0x117 = -1, the bytes at
 * +0x143 and +0x147 = 0, state += 1. Then switch on D_800C4C58, with sub = the record at +0x500.
 * Case 0xBF: Stg_init_script_pair_cursor(rec, sub, 2). Case 0xC9: Stg_init_script_pair_cursor(rec, sub, 3). Case 0xCD:
 * Stg_init_script_pair_cursor(rec, sub, 4), then the bytes at +0x14B and +0x14F = 0. Other values do nothing. */
/* FAKEMATCH(D7, edited body): the owning script member address is held across the animation call; the kind cast is outside R2, as in phases 2 and 4 (D7 refused 2026-11-02, allowed 2026-11-18). */
void Stg_title_controller_phase_3_cue_rows_2_to_4(StgRec *r) {
    StgTabRec *sub;

    sub = &((StgTitleRec *)r)->script;
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0x11, 0);
        r->f10B = -1;
        r->f117 = -1;
        r->f143 = 0;
        r->f147 = 0;
        r->state += 1;
    }
    switch (D_800C4C58) {
    case 0xBF:
        Stg_init_script_pair_cursor((s32)PS1_A(r), sub, 2);
        return;
    case 0xC9:
        Stg_init_script_pair_cursor((s32)PS1_A(r), sub, 3);
        return;
    case 0xCD:
        Stg_init_script_pair_cursor((s32)PS1_A(r), sub, 4);
        r->f14B = 0;
        r->f14F = 0;
        return;
    }
}

/* When state == 0: Actor_anim_select_yaw_pose(rec, 0x12, 0), Stg_init_script_pair_cursor(rec, the sub-record at +0x500, 5),
 * state += 1. */
/* FAKEMATCH(D7, edited body): the typed owning-member address is held across the animation call; its kind cast is outside the 2026-11-11 R2 no-view exception. */
void Stg_title_controller_phase_4_start_row_5(StgRec *rec) {
    StgTabRec *r = &((StgTitleRec *)rec)->script;
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0x12, 0);
        Stg_init_script_pair_cursor((s32)PS1_A(rec), r, 5);
        rec->state += 1;
    }
}

extern u8 D_800C4C48[]; /* main's scene record */

/* Initializes the record's heading f56, animation 0x14 (Actor_anim_select_yaw_pose) and six status bytes on its
 * first pass, and resets its +0x500 sub-record through Stg_init_script_pair_cursor with table index 8. On every
 * pass the scene word at +0x10 may re-reset the sub-record with index 6, 7 or 8. */
void Stg_title_controller_phase_5_sequences(StgRec *r) {
    StgTabRec *sub;
    SceneRec *scene = (SceneRec *)D_800C4C48; /* the scene address is held in a register from the start, as the original does; reading D_800C4C48 + 0x10 directly folds to a lone lw */

    sub = &((StgTitleRec *)r)->script;
    if (r->state == 0) {
        if (r->f03 == 0) {
            r->f56 = 0x100;
        } else {
            r->f56 = 0x400;
        }
        Actor_anim_select_yaw_pose((u8 *)r, 0x14, 0);
        r->f117 = 0;
        r->f10B = 0;
        r->f14B = -1;
        r->f147 = -1;
        r->f143 = -1;
        r->f14F = -1;
        Stg_init_script_pair_cursor((s32)PS1_A(r), (void *)sub, 8);
        r->state += 1;
    }
    switch (scene->record_frames) {
    case 0xA0:
    case 0x1E:
        Stg_init_script_pair_cursor((s32)PS1_A(r), (void *)sub, 6);
        return;
    case 0x7C:
    case 0x46:
        Stg_init_script_pair_cursor((s32)PS1_A(r), (void *)sub, 7);
        return;
    case 0x5A:
    case 0x8C:
        Stg_init_script_pair_cursor((s32)PS1_A(r), (void *)sub, 8);
        return;
    }
}

extern s32 St14_model_row_scripts_10_11[9]; /* ends at St14_model_row_scripts_12_13, +0x24; indices 0..8 */
extern s32 St14_model_row_scripts_12_13[9]; /* ends at St14_phase_actor_modes, +0x24; indices 0..8 */

/* Resets the sub-record r: the halfwords at +0, +4, +6 and +0xA = 0, the halfwords at +2 and +8 =
 * -1, the word at +0xC = St14_model_row_scripts_10_11[table_index], the word at +0x10 = St14_model_row_scripts_12_13[table_index]. the first parameter is unused. */
void Stg_init_script_pair_cursor(s32 unused, StgTabRec *r, s32 table_index) {
    r->f04 = 0;
    r->f00 = 0;
    r->f0A = 0;
    r->f06 = 0;
    r->f08 = -1;
    r->f02 = -1;
    r->f0C = St14_model_row_scripts_10_11[table_index];
    r->f10 = St14_model_row_scripts_12_13[table_index];
}

void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);

typedef struct {
    s16 first_value;
    s16 first_previous;
    s16 first_index;
    s16 second_value;
    s16 second_previous;
    s16 second_index;
    u32 first_script;
    u32 second_script;
} StgSelPair;
PS1_LAYOUT(StgSelPair, 0x14);

/* Steps two (s16) tables of the record r (a StgSelPair), table words at +0xC and +0x10. For each:
 * when the entry after the current index is not 0x3FFF, the index (+4 / +0xA) is reset to 0 if
 * that entry is 0x7FFF, else incremented; the current entry (+0 / +6) is then loaded; when it
 * differs from the previous one (+2 / +8), Model_rows_copy_with_delta(the word at obj + 0x88, 0x110010 /
 * 0x130012, Math_pack_divmod_scaled(entry, 0x2A, 0x33, 6)) is called; the previous entry is then set to the
 * current one. */
void Stg_step_model_row_sequence_pair(void *obj, void *sel) {
    StgSelPair *r = sel;

    /* r->fC is read again for each use, as the asm loads it: one cached local of its own type changes 5 lines (formlint NEEDED) */
    if (PS1_P(s16, r->first_script)[r->first_index + 1] != 0x3FFF) {
        if (PS1_P(s16, r->first_script)[r->first_index + 1] == 0x7FFF) {
            r->first_index = 0;
        } else {
            r->first_index = r->first_index + 1;
        }
    }
    r->first_value = PS1_P(s16, r->first_script)[r->first_index];
    if (r->first_value != r->first_previous) {
        Model_rows_copy_with_delta(((StgRec *)obj)->f88, 0x110010, Math_pack_divmod_scaled(r->first_value, 0x2A, 0x33, 6));
    }
    r->first_previous = r->first_value;
    /* r->f10 likewise: one cached local changes 10 lines (formlint NEEDED) */
    if (PS1_P(s16, r->second_script)[r->second_index + 1] != 0x3FFF) {
        if (PS1_P(s16, r->second_script)[r->second_index + 1] == 0x7FFF) {
            r->second_index = 0;
        } else {
            r->second_index = r->second_index + 1;
        }
    }
    r->second_value = PS1_P(s16, r->second_script)[r->second_index];
    if (r->second_value != r->second_previous) {
        Model_rows_copy_with_delta(((StgRec *)obj)->f88, 0x130012, Math_pack_divmod_scaled(r->second_value, 0x2A, 0x33, 6));
    }
    r->second_previous = r->second_value;
}

void Actor_pose_build_yaw(u8 *);
void Actor_anim_unpack_pose(u8 *);
extern u32 St14_phase_actor_modes[];

/* The step entry of the actor table St14_pool_40_kind_15_subhandlers (its only slot). Runs the phase handler St14_phase_actor_modes[f09],
 * then saves pos, fix and rot into pos2, fix2 and rot2. When f0D == 0 it ticks the animation
 * (Actor_anim_tick_b), else Actor_anim_unpack_pose and Actor_pose_build_yaw. Same asm as st19 Stg_actor_phase_update
 * and Stg_actor_phase_update_b (other phase tables). */
void Stg_actor_phase_update(ObjHdr *h) {
    PS1_FN(StgFn, St14_phase_actor_modes[((StgRec *)h)->f09])((StgRec *)h);
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    if (((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b(h);
    } else {
        Actor_anim_unpack_pose((u8 *)h);
        Actor_pose_build_yaw((u8 *)h);
    }
}

/* Slot 0 of the phase table St14_phase_actor_modes (run by Stg_actor_phase_update), once, when state == 0: f00
 * mask 0x02, Table_lookup_entry_stage(rec, &f03), scale 0x200 on all three axes, colour 0x4210, f56 = 0x800, clip 0
 * started (Actor_anim_select_yaw_pose(rec, 0, 0)), then f0D, f0E and state each advance by 1. */
void St14_init_phase_actor_play_clip_0(StgRec *rec) {
    if (rec->state == 0) {
        rec->f00 |= 2;
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
        rec->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(rec, 0x200, 0); /* f15E is set again below */
        rec->f15E = 0x4210;
        rec->f56 = 0x800;
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->f0D++;
        rec->f0E++;
        rec->state++;
    }
}

/* When (s8)f0E == 0: pos.y -= 6. */
void St14_move_up_6_while_f0E_zero(StgRec *r) {
    if ((s8)r->f0E == 0) {
        r->pos.y -= 6;
    }
}


/* When state == 0: Actor_anim_select_yaw_pose(rec, 1, 0), f0D = 0, state += 1. Every call, when the byte at
 * +0xA4 == 0x56: f0D += 1. */
void St14_play_clip_1_and_count_frame_56(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->f0D = 0;
        rec->state = rec->state + 1;
    }
    if (rec->fA4 == 0x56) {
        rec->f0D = rec->f0D + 1;
    }
}

/* When (s8)f0E == 0: pos.y += 3. */
void St14_move_down_3_while_f0E_zero(StgRec *r) {
    if ((s8)r->f0E == 0) {
        r->pos.y += 3;
    }
}

/* With t = the byte at +0xA4: pos.y += 5 if t < 0x5E, else pos.y -= 1 if t < 0x6F. Then with
 * t reread: pos.z += 0xB if t < 0x67, else pos.z -= 0x10 if t < 0x6F. */
void St14_move_yz_by_clip_frame(StgRec *rec) {
    u32 t;

    /* rec->fA4 is read again below, not cached: a local is 7 differing lines (formlint NEEDED) */
    t = rec->fA4;
    if (t < 0x5E) {
        rec->pos.y += 5;
    } else if (t < 0x6F) {
        rec->pos.y -= 1;
    }
    t = rec->fA4;
    if (t < 0x67) {
        rec->pos.z += 0xB;
    } else if (t < 0x6F) {
        rec->pos.z -= 0x10;
    }
}

extern u32 St14_boss_combat_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_boss_combat_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_boss_combat(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_boss_combat_states[obj->f08])(obj);
}

void Hud_life_gauge_blink_hold(void);
s32 Record_height_probe(u8 *);
extern u32 Stage_class_40_kind_table;
extern u8 St14_boss_ground_probe_vector[];

/* The boss work area begins at StgRec +0x4E0. Each near-object slot
 * occupies two words, and the draw parameters form a separate word table. */
typedef struct {
    u32 status;
    u32 auxiliary;
} St14NearSlot;
PS1_LAYOUT(St14NearSlot, 8);

typedef struct {
    u32 flags;
    SVECTOR target_pos;
    SVECTOR positions[6];
    St14NearSlot near[6];
    u32 draw[6];
    s32 distance;
    u16 timer;
    u16 count;
    u16 threshold_hits;
    s16 hit_result;
    s16 hit_locked;
    s16 warning_played;
    u32 gate;
} St14Area4E0;
PS1_LAYOUT(St14Area4E0, 0x98);
STATIC_ASSERT(STG_OFF(St14NearSlot, auxiliary) == 4, near_slot_auxiliary);
STATIC_ASSERT(STG_OFF(St14Area4E0, flags) == 0x00, area4e0_flags);
STATIC_ASSERT(STG_OFF(St14Area4E0, target_pos) == 0x04, area4e0_target_pos);
STATIC_ASSERT(STG_OFF(St14Area4E0, positions) == 0x0C, area4e0_positions);
STATIC_ASSERT(STG_OFF(St14Area4E0, near) == 0x3C, area4e0_near);
STATIC_ASSERT(STG_OFF(St14Area4E0, draw) == 0x6C, area4e0_draw);
STATIC_ASSERT(STG_OFF(St14Area4E0, distance) == 0x84, area4e0_distance);
STATIC_ASSERT(STG_OFF(St14Area4E0, timer) == 0x88, area4e0_timer);
STATIC_ASSERT(STG_OFF(St14Area4E0, count) == 0x8A, area4e0_count);
STATIC_ASSERT(STG_OFF(St14Area4E0, threshold_hits) == 0x8C, area4e0_threshold_hits);
STATIC_ASSERT(STG_OFF(St14Area4E0, hit_result) == 0x8E, area4e0_hit_result);
STATIC_ASSERT(STG_OFF(St14Area4E0, hit_locked) == 0x90, area4e0_hit_locked);
STATIC_ASSERT(STG_OFF(St14Area4E0, warning_played) == 0x92, area4e0_warning_played);
STATIC_ASSERT(STG_OFF(St14Area4E0, gate) == 0x94, area4e0_gate);

/* Kind 0x17 on the 0x5A4-byte pool (Actor_step_pool_40, scratchpad +0x5C).
 * St14_pool_40_handler_rows[0x17] selects St14_pool_40_kind_17_subhandlers, whose handler dispatches through St14_boss_combat_states.
 * The work area begins at +0x4E0 and includes the gate word at +0x574. */
typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_PREFIX
    St14Area4E0 work;
} St14BossRec;
PS1_LAYOUT(St14BossRec, 0x578);
STATIC_ASSERT(STG_OFF(St14BossRec, work) == 0x4E0, st14_boss_work_offset);

/* Initialize the boss transform and six work slots, load the encounter's health
 * and start animation 0 before entering the combat step. */
void St14_boss_init_combat(StgRec *rec) {
    St14Area4E0 *t;
    StgScale *scale = (StgScale *)((u8 *)rec + STG_OFF(StgRec, scale_xy)); /* PS1-layout: +0x158..+0x15F */
    s32 h;
    s32 v;
    u32 i;

    scale->x = 0x200;
    scale->y = 0x200;
    scale->z = 0x200;
    scale->colour = 0x4210;
    rec->rot_x = 0;
    rec->f56 = 0x800;
    rec->rot_z = 0;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    rec->f00 |= 2;
    h = Record_height_probe((u8 *)rec);
    rec->f20 = h;
    rec->pos.y = h >> 0x10;
    Table_lookup_entry_stage((u8 *)rec, 0);
    t = &((St14BossRec *)rec)->work;
    Hud_life_gauge_blink_hold();
    i = 0; /* set before the f78 store: the original's counter register is loaded here */
    rec->f78 = (s32)PS1_A(St14_boss_ground_probe_vector);
    v = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[8]; /* PS1-layout: entry of the table, byte +8 */
    rec->fB2 = 0;
    rec->f74 = 0;
    t->flags = 0;
    t->hit_locked = 0;
    t->warning_played = 0;
    rec->fB0 = (u32)v << 4;
    rec->f6E = (u32)v << 4;
    do {
        t->near[i].status = 0;
        t->near[i].auxiliary = 0;
        t->draw[i] = 0;
        i += 1;
    } while (i < 6);
    t->timer = 0x72;
    t->target_pos.vx = -0x100;
    t->target_pos.vz = -0x1700;
    t->count = 0;
    t->target_pos.vy = -1;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}

s32 Math_distance_3s16_rec(u8 *, u8 *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void St14_boss_apply_hits(StgRec *);
void St14_boss_update_near_slots(StgRec *);
void St14_boss_update_contact_flags(StgRec *);
extern u32 St14_boss_combat_modes[];
extern u32 St14_boss_combat_thresholds[];

/* Updates hit reactions and the distance to the boss's target before stepping its combat state.
 * When the state still permits it, advances the animation and refreshes the near-object slots. */
void St14_boss_step_combat(StgRec *boss) {
    St14Area4E0 *work = &((St14BossRec *)boss)->work;
    u32 threshold;
    u8 clip; /* NEEDED (formlint): the field is an unsigned byte (lbu); s32 or u32 gives 1 differing line. */

    ((StgMove *)boss)->pos2 = ((StgMove *)boss)->pos;
    ((StgMove *)boss)->fix2 = ((StgMove *)boss)->fix;
    ((StgMove *)boss)->rot2 = ((StgMove *)boss)->rot;
    boss->f15E = 0x4210;
    boss->prev_anim_id = boss->anim_id;
    boss->f75 = boss->f74;
    St14_boss_apply_hits(boss);
    work->threshold_hits = 0;
    for (threshold = 0; threshold < 6; threshold++) {
        if ((u32)boss->f80 >= St14_boss_combat_thresholds[threshold]) {
            work->threshold_hits = work->threshold_hits + 1;
        }
    }
    work->distance = Math_distance_3s16_rec((u8 *)&boss->pos, (u8 *)&work->target_pos);
    PS1_FN(StgFn, St14_boss_combat_modes[boss->f09])(boss);
    if (boss->f08 != 2) {
        clip = boss->anim_id;
        if (clip != boss->prev_anim_id) {
            Actor_anim_select_yaw_pose((u8 *)boss, clip, 0);
        } else {
            Actor_anim_tick_b(boss);
        }
        St14_boss_update_contact_flags(boss);
        St14_boss_update_near_slots(boss);
        if (boss->f00 & 2) {
            Shadow_queue_actor((u8 *)boss, 0x138, 0x200, 0);
        }
    }
}

s32 Moji_start_stage_message(s32, s32);

/* sub = rec + 0x4E0. The halfword at +0x56E = 0. When the halfword at scratchpad +2 has its low
 * two bits clear and fB2 != 0: fB2 -= 1. a = the OR of (word at sub + 0x3C + i * 8) & 0xFFFFFF for
 * i = 1..5. When a != 0: Sound_queue_command_at(0xA3, &pos). Else a = (word at sub + 0x3C) & 0xFFFFFF, and
 * when a != 0: if hit_locked != 0, Sound_queue_command_at(0xA3, &pos); else f6E -= a, fB2 =
 * (u16)fB2 + a, Sound_queue_command_at(0xA0, &pos), f15E = 0x7FFF, and then: when f6E <= 0, f6E = 0 and
 * hit_result = -1; otherwise, when the halfword at sub + 0x92 == 0 and fB0 / 4 * 3 >=
 * f6E, Moji_start_stage_message(0, 0xF) and that halfword = 1, and when fB2 >= 0x10 * byte +9 of the record
 * whose address is the word at Stage_class_40_kind_table + f02 * 4, hit_result = 1 */
void St14_boss_apply_hits(StgRec *boss) {
    St14Area4E0 *work = &((St14BossRec *)boss)->work;
    s32 damage;
    s32 slot;
    s16 recent_damage; /* Widening removes the move at 0x8010ED44 (13 differing lines, 396 -> 392 B). */
    u32 decay_phase;

    decay_phase = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3; /* read into a local first so the store below fills the branch delay slot, as in the original */
    work->hit_result = 0;
    if (!decay_phase) {
        recent_damage = boss->fB2;
        if (recent_damage != 0) {
            boss->fB2 = recent_damage - 1;
        }
    }
    damage = 0;
    for (slot = 1; slot < 6; slot++) {
        damage |= work->near[slot].status & ((1u << 24) - 1);
    }
    if (damage != 0) {
        Sound_queue_command_at(0xA3, &boss->pos);
    } else {
        damage = work->near[0].status & ((1u << 24) - 1);
        if (damage != 0) {
            if (work->hit_locked != 0) {
                Sound_queue_command_at(0xA3, &boss->pos);
            } else {
                boss->f6E = boss->f6E - damage;
                boss->fB2 = boss->fB2 + damage;
                Sound_queue_command_at(0xA0, &boss->pos);
                boss->f15E = 0x7FFF;
                if (boss->f6E <= 0) {
                    boss->f6E = 0;
                    work->hit_result = -1;
                } else {
                    if (work->warning_played == 0 && boss->fB0 / 4 * 3 >= boss->f6E) {
                        Moji_start_stage_message(0, 0xF);
                        work->warning_played = 1;
                    }
                    if (boss->fB2 >= PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + boss->f02 * 4))[9] /* PS1-layout */ * 0x10) {
                        work->hit_result = 1;
                    }
                }
            }
        }
    }
}

extern s8 St14_boss_near_joint_indices[6];
extern s16 St14_boss_near_radii[6];

/* Updates the boss's six near-object slots from the current joint positions.
 * The last slot's radius is 0x48 when its draw parameter is zero, otherwise 0xC0. */
void St14_boss_update_near_slots(StgRec *boss) {
    St14Area4E0 *work = &((St14BossRec *)boss)->work;
    u32 i;
    s32 joint_index;

    if (work->draw[5] == 0) {
        St14_boss_near_radii[5] = 0x48;
    } else {
        St14_boss_near_radii[5] = 0xC0;
    }
    i = 0;
    do {
        work->near[i].status = 0;
        joint_index = St14_boss_near_joint_indices[i];
        /* The boss joint table includes indices 12 and 13 beyond the common f180 array.
         * Copy the vector bytes from the enclosing boss's joint region. */
        memcpy(&work->positions[i], (u8 *)boss + STG_OFF(StgRec, f180) + joint_index * sizeof(SVECTOR), sizeof(work->positions[i])); /* PS1-layout */
        if (i == 0) { /* entry 0 is its own arm (offsets folded, last argument 0), kept for the match */
            Nearobj_append_single((u8 *)&work->positions[0], St14_boss_near_radii[0], 0, 0x8000, boss->f01, (u8 *)&work->near[0], work->draw[0] | 0x04080000, 0, 0);
        } else {
            Nearobj_append_single((u8 *)&work->positions[i], St14_boss_near_radii[i], 0, 0x8000, boss->f01, (u8 *)&work->near[i], work->draw[i] | 0x04080000, 0, 0x80);
        }
        i += 1;
    } while (i < 6U);
}

/* Called by St14_boss_step_combat each frame: rebuilds the boss's contact flags in work.flags. Mask 0x01: a wall contact
 * (Contact_move_actor, x/z mask 0xF00). Unless f74 is set, the ground check (Record_height_probe) sets mask 0x02 and either takes the
 * height when it equals pos2.y, or, unless f75 is set, restores pos/fix from pos2/fix2 and sets mask 0x04. */
/* FAKEMATCH(D7, edited body): the boss flags address is held across calls (2026-11-18 F3 ruling). */
void St14_boss_update_contact_flags(StgRec *rec) {
    u32 *flags = &((St14BossRec *)rec)->work.flags;
    s32 h;

    *flags = 0;
    if (Contact_move_actor((u8 *)rec) & 0xF00) {
        *flags |= 1;
    }
    if (*(s8 *)&rec->f74 == 0) {
        h = Record_height_probe((u8 *)rec);
        if (h != ((StgMove *)rec)->pos2.y) {
            if (*(s8 *)&rec->f75 == 0) {
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                *flags |= 4;
            }
        } else {
            ((StgMove *)rec)->pos.y = h;
            ((StgMove *)rec)->fix2.y = (u32)h << 16;
        }
        *flags |= 2;
    }
}

/* Calls St14_boss_enter_state_1(rec). */
void St14_boss_enter_state_1_F0F0(StgRec *rec) {
    St14_boss_enter_state_1(rec);
}

#include "distbyte.h"
s32 St14_boss_test_hit_and_enter_state_4_or_5(StgRec *rec);
void St14_boss_enter_charge_state(StgRec *rec);
void St14_boss_enter_turn_cue_state(StgRec *rec);
void St14_boss_enter_state_6(StgRec *rec);

/* Turns the boss toward the player after the hit check.
 * Distance and cooldowns select another action. Two animation frames cue the effect and sound. */
/* FAKEMATCH(D7, edited body): the player address is formed before the hit check for the later turn (2026-11-18 F3 ruling). */
void St14_boss_step_close_turn(StgRec *rec) {
    St14Area4E0 *sub = &((St14BossRec *)rec)->work;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u16 n; /* Widening changes the zero-extended counter load at 0x8010F180 (1 differing line). */
    u32 m;
    u32 k;
    s32 hit;

    if (St14_boss_test_hit_and_enter_state_4_or_5(rec) == 0) {
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x10)) & 0xFFF;
        if ((u32)sub->distance >= 0x600) {
            St14_boss_enter_state_6(rec);
            return;
        }
        n = rec->f56A;
        if (n == 0) {
            if (rec->f80 <= 0x15F90U) {
                St14_boss_enter_turn_cue_state(rec);
                return;
            }
        } else {
            rec->f56A = n - 1;
        }
        m = sub->timer;
        if (m == 0) {
            if (rec->f6E != 0) {
                St14_boss_enter_charge_state(rec);
                return;
            }
            sub->timer = 0x72;
        } else {
            sub->timer = m - 1;
        }
        k = rec->fA4; /* the two-value test as a flag: the original computes (k == 0xC), then overrides it for 0x2A */
        hit = k == 0xC;
        if (k == 0x2A) {
            hit = 1;
        }
        if (hit) {
            Camera_set_shake_from_distance(0x1E, 0x64, 0xFA0, (s16 *)&rec->pos);
            Sound_queue_command_at(0x198, &rec->pos);
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    }
}

/* Stages the charge on animation cues, then turns the advancing boss toward the player.
 * Stops on frame 0x28 or a marked near-object slot. */
/* FAKEMATCH(D7, edited body): the player address is held across earlier calls for the later turn (2026-11-18 F3 ruling). */
void St14_boss_step_charge(StgRec *rec) {
    PL_WORK *pl;
    St14Area4E0 *sub = &((St14BossRec *)rec)->work;
    s32 i;
    s32 hit;

    pl = (PL_WORK *)Player_work;
    if (rec->fA7 != 0) {
        St14_boss_enter_state_1(rec);
        return;
    }
    if (rec->fA4 == 0x12) {
        rec->vel_x = 0x400;
    }
    if (rec->fA4 == 0x15) {
        Sound_queue_command_at(0x19C, &rec->pos);
        rec->vel_x = (rec->f56C + 1) * 0x140;
        /* NEEDED (formlint): rec->f02 is read twice below; one cached local of its own type: 13 differing lines, size 444 -> 440 B */
        sub->draw[0] = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xA] /* PS1-layout */ | 0x01000000;
        sub->draw[1] = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + rec->f02 * 4))[0xA] /* PS1-layout */ | 0x01000000;
    }
    if (rec->fA4 == 0x20) {
        Sound_queue_command_at(0x19D, &rec->pos);
        Camera_set_shake_from_distance(0x1E, 0x64, 0x1388, (s16 *)&rec->pos);
    }
    hit = 0;
    for (i = 0; i < 6; i++) {
        hit |= sub->near[i].status & 0x02000000;
    }
    if (rec->fA4 == 0x28 || hit != 0) {
        rec->vel_x = 0;
        sub->draw[0] = 0;
        sub->draw[1] = 0;
    }
    if (rec->vel_x != 0) {
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x30)) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
    }
}

/* Turns the boss while the phase allows it. On animation frame 0xD, plays sound 0x199 and fills draw entry 5.
 * Clears the entry and advances the phase on animation completion. */
void Stg_step_boss_turn_and_sound_cue(StgRec *boss) {
    if (St14_boss_test_hit_and_enter_state_4_or_5(boss) == 0) {
        boss->f56 = (boss->f56 + 8) & 0xFFF;
        if (boss->fA4 == 0xD) {
            Sound_queue_command_at(0x199, &boss->pos);
            ((St14BossRec *)boss)->work.draw[5] = PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + boss->f02 * 4))[0xB] /* PS1-layout */ | 0x01000000;
        }
        if (boss->fA7 != 0) {
            ((St14BossRec *)boss)->work.draw[5] = 0;
            St14_boss_enter_state_1(boss);
        }
    }
}

/* When fA7 != 0: St14_boss_enter_state_1(rec). */
void St14_boss_state_4_return_on_fA7(StgRec *rec) {
    if (rec->fA7 != 0) {
        St14_boss_enter_state_1(rec);
    }
}

void Stage_pickup_drop_first(void *, void *);
void Hud_life_gauge_blink_clear(void);
void Hud_row_remove_object(void *);

/* On completion of the defeat clip, create the effect if a slot is available.
 * Remove the boss from the HUD and switch to the exit callback. */
void St14_boss_finish_defeat_clip(StgRec *boss) {
    StgFx *fx;

    if (boss->fA7 != 0) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0;
            fx->pos = boss->pos;
            fx->f0D = 2;
        }
        Stage_pickup_drop_first(boss, &boss->pos);
        Hud_life_gauge_blink_clear();
        Hud_row_remove_object(boss);
        boss->f08 = 2;
        boss->f09 = 0;
        boss->state = 0;
        boss->f00 = boss->f00 & 0xFD;
    }
}

extern u32 St14_boss_jump_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_boss_jump_states holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_c(StgRec *obj) {
    PS1_FN(StgFn, St14_boss_jump_states[obj->state])(obj);
}

void St14_boss_turn_to_target_pos(StgRec *r);

/* Faces the target and waits for the current clip to finish.
 * Selects clip 7, starts the jump, and advances the phase. */
void St14_boss_start_jump(StgRec *boss) {
    St14_boss_turn_to_target_pos(boss);
    if (boss->fA7 != 0) {
        boss->anim_id = 7;
        boss->vel_x = 0x300;
        boss->vel_y = -0x480;
        boss->accel_y = 0x48;
        boss->f74 = 1;
        Sound_queue_command_at(0x19A, &boss->pos);
        boss->state += 1;
    }
}

/* Turns and advances the jump motion each tick.
 * Selects clip 8 and advances when the current clip finishes. */
void St14_boss_step_jump_to_clip_08(StgRec *boss) {
    St14_boss_turn_to_target_pos(boss);
    Actor_move_by_heading((u8 *)boss, boss->vel_x, boss->vel_y, boss->vel_z);
    boss->vel_y = (u16) boss->vel_y + (u16) boss->accel_y;
    if (boss->fA7 != 0) {
        boss->anim_id = 8;
        boss->state += 1;
    }
}

/* Steps the jump until the boss leaves the airborne state.
 * On landing, selects clip 9, plays the landing sound,
 * and saves the spawned gate effect for the following phase. */
void St14_boss_step_landing_and_spawn_gate(StgRec *boss) {
    StgFx *gate;

    St14_boss_turn_to_target_pos(boss);
    if (*(s8 *)&boss->f74 == 0) {
        boss->anim_id = 9;
        ((St14BossRec *)boss)->work.gate = 0;
        boss->f568 = 0;
        boss->f56A = 3;
        Sound_queue_command_at(0x19B, &boss->pos);
        gate = (StgFx *)Pool_take_small_effect();
        if (gate != NULL) {
            gate->flag = 5;
            gate->kind = 0x80;
            gate->f3 = 6;
            gate->pos = boss->pos;
            gate->f0C = 0;
            gate->f0D = 0;
            gate->f0E = 0;
            gate->f0F = 1;
            ((St14BossRec *)boss)->work.gate = PS1_A(gate);
        }
        boss->state += 1;
        return;
    }
    Actor_move_by_heading((u8 *)boss, boss->vel_x, boss->vel_y, boss->vel_z);
    boss->vel_y = (u16) boss->vel_y + (u16) boss->accel_y;
}

extern s16 St14_countdown_gate_shake_far_distances[];
extern u16 St14_countdown_gate_timers[];

/* Steps a table-driven effect countdown, then enters the next state when the
 * external gate is clear and fA7 is set. St14_countdown_gate_shake_far_distances supplies the signed effect
 * argument; St14_countdown_gate_timers supplies unsigned timer reloads. Their wider role is unknown. */
void Stg_countdown_gate_step(StgRec *rec) {
    St14Area4E0 *countdown = &((St14BossRec *)rec)->work;

    if (countdown->timer == 0) {
        u16 count = countdown->count; /* Truncate before indexing: u32/s32 differs 5 lines, 200 vs 204 B. */
        if (count != 0) {
            count = count - 1;
            countdown->count = count;
            Camera_set_shake_from_distance(0x1E, 0x64, St14_countdown_gate_shake_far_distances[count], (s16 *)&rec->pos);
        }
        countdown->timer = St14_countdown_gate_timers[countdown->count];
    } else {
        countdown->timer = countdown->timer - 1;
    }
    if (*PS1_P(s8, countdown->gate) /* PS1-layout */ == 0 && rec->fA7 != 0) {
        St14_boss_enter_state_1(rec);
    }
}

/* Sets fAC = 1, f44 = 0x68, f46 = 0, f4E = 0, f568 = 0x72, f570 = 0, f09 = 1, state = 0. */
void St14_boss_enter_state_1(StgRec *rec) {
    rec->anim_id = 1;
    rec->vel_x = 0x68;
    rec->vel_y = 0;
    rec->accel_y = 0;
    rec->f568 = 0x72;
    rec->f570 = 0;
    rec->f09 = 1;
    rec->state = 0;
}

/* Sets fAC = 2, f48, f46, f44, f50, f4E and f4C = 0, f09 = 2, state = 0. */
void St14_boss_enter_charge_state(StgRec *rec) {
    rec->anim_id = 2;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    rec->f09 = 2;
    rec->state = 0;
}

/* Sets fAC = 3, f56A = 0x39, f09 = 3, state = 0. */
void St14_boss_enter_turn_cue_state(StgRec *rec) {
    rec->anim_id = 3;
    rec->f56A = 0x39;
    rec->f09 = 3;
    rec->state = 0;
}

/* Sets fAC = 6, f570 = 1, f48, f46, f44, f50, f4E and f4C = 0, f09 = 6, state = 0. */
void St14_boss_enter_state_6(StgRec *rec) {
    rec->anim_id = 6;
    rec->f570 = 1;
    rec->vel_z = 0;
    rec->vel_y = 0;
    rec->vel_x = 0;
    rec->f50 = 0;
    rec->accel_y = 0;
    rec->accel_x = 0;
    rec->f09 = 6;
    rec->state = 0;
}

/* Returns 0 when the halfword at +0x56E is 0. Otherwise, with sub = rec + 0x4E0: fB2 = 0, the 6
 * words at sub + 0x6C + i * 4 = 0, hit_locked = 1; when hit_result
 * is > 0 (s16): fAC = 5, f09 = 4; else fAC = 4, f09 = 5; state = 0; returns 1. */
s32 St14_boss_test_hit_and_enter_state_4_or_5(StgRec *rec) {
    St14Area4E0 *sub = &((St14BossRec *)rec)->work;
    u32 i;

    if (sub->hit_result == 0) {
        return 0;
    }
    rec->fB2 = 0;
    for (i = 0; i < 6; i++) {
        sub->draw[i] = 0;
    }
    sub->hit_locked = 1;
    /* Re-read the field here to match. Caching it changes 11 lines and grows 120 to 128 B. */
    if (sub->hit_result > 0) {
        rec->anim_id = 5;
        rec->f09 = 4;
    } else {
        rec->anim_id = 4;
        rec->f09 = 5;
    }
    rec->state = 0;
    return 1;
}

s32 Bearing_step_yaw(SVECTOR *a, SVECTOR *b, s16 base, s32 lim);

/* turn = Bearing_step_yaw(&pos, the position at +0x4E4, f56, 0x80); f56 = (f56 + turn) & 0xFFF. */
void St14_boss_turn_to_target_pos(StgRec *r) {
    s32 turn;

    turn = Bearing_step_yaw((SVECTOR *)&r->pos, &((St14BossRec *)r)->work.target_pos, r->f56, 0x80);
    r->f56 = (r->f56 + turn) & 0xFFF;
}

/* The upper halves of the fixed-point position words f1C, f20 and f24 as the throwable, enemy-shot and expanding-effect handlers read
 * them: each a halfword read unsigned (lhu). A view of StgRec (PS1-layout); readers: Stg_throwable_break, Stg_enemy_shot_init and
 * St14_step_expanding_fading_effect (each reads all three). */
typedef struct {
    u8 pad0[0x1E];
    u16 x_hi;       /* 0x1E, the upper half of f1C */
    u8 pad20[0x2];
    u16 y_hi;       /* 0x22, the upper half of f20 */
    u8 pad24[0x2];
    u16 z_hi;       /* 0x26, the upper half of f24 */
} St14FixHalves;
PS1_LAYOUT(St14FixHalves, 0x28);

/* The throwable's and the enemy shots' sprite block from 0x90 (in place of StgRec f90..f9B), a view of StgRec (PS1-layout). The
 * stores of the sprite x, y, z and the two shape bytes go through the shared StgEffectMotionRec (effect_x..shape_v, the kind 6
 * sprite view); its effect_x/y/z are s16, while these handlers read the three halfwords unsigned (lhu), hence spr_x/y/z here. The
 * block from 0x9C is handed to Nearobj_append_single as an owner extent. */
typedef struct {
    u8 pad0[0x90];
    u16 spr_x;      /* 0x90, the sprite x (lhu): Stg_throwable_run, Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2 */
    u16 spr_y;      /* 0x92, the sprite y (lhu): Stg_throwable_run, Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2 */
    u16 spr_z;      /* 0x94, the sprite z (lhu): Stg_throwable_run, Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2 */
    u8 pad96[0x2];  /* 0x96/0x97: StgEffectMotionRec shape_u/shape_v (written only) */
    u16 spr_size;   /* 0x98, the sprite size (0x20 or 0x30; lhu, + 0x10 as the hit radius): Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2 */
    u16 spr_frame;  /* 0x9A, the animation phase (+ 8, & 0x3F; lhu): Stg_enemy_shot_fly_aimed, Stg_enemy_shot_fly_kind1, Stg_enemy_shot_fly_kind2 */
} St14ShotRec;
PS1_LAYOUT(St14ShotRec, 0x9C);

void Sound_request_mix_fade(u8);
void Pool_defer_class40_free(u8 *);
extern u8 D_80098788;

/* Boss exit callback. Starts request 0x10 when the request byte is clear.
 * After it clears again, sets scene flag 0x50, plays cue 0x27 and releases the boss. */
void St14_boss_finish_and_set_flag_50(StgRec *boss) {
    if (boss->f09 == 0) {
        if (D_80098788 == 0) {
            Sound_request_mix_fade(0x10);
            boss->f09 = boss->f09 + 1;
        }
    } else if (D_80098788 == 0) {
        Sce_flag_set(0x50);
        Sound_queue_command(0x27, 0, 0);
        Pool_defer_class40_free((u8 *)boss);
    }
}

void Hit_queue_target(u8 *rec);
extern u32 St14_throwable_handlers[];

/* Calls St14_throwable_handlers[f08](rec). When f03 has mask 0x01 clear: f0F += 1. When (s8)f0F == 6: f0F = 0.
 * A local pos is built from the halfwords at +0x90, +0x92 and +0x94 (its w is never written). When
 * f03 has mask 0x01 clear: Nearobj_append_single(&pos, 0x20, 0, 0x4000 if state != 0 else 0x8000, f01, rec
 * + 0x9C, 0x08000000, 0, 0x80), then Hit_queue_target(rec). Always last: Shadow_queue_actor(rec, 0x3C,
 * 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row St14_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgPos pos; /* w is never written: the source is read as 8 bytes (stack residue on the PS1, PS1_RESIDUE below) */

    PS1_FN(StgFn, St14_throwable_handlers[r->f08])(r);
    if (!(r->f03 & 1)) {
        /* NEEDED (formlint): reread `r->f0F` x2 cached in a new local of the field's own type: 13 differing lines. */
        r->f0F = r->f0F + 1;
    }
    if (*(s8 *)&r->f0F == 6) {
        r->f0F = 0;
    }
    pos.x = ((St14ShotRec *)r)->spr_x;
    pos.y = ((St14ShotRec *)r)->spr_y;
    pos.z = ((St14ShotRec *)r)->spr_z;
    PS1_RESIDUE(pos.w);
    if (!(r->f03 & 1)) {
        /* Matching form: the call is duplicated per arm, differing in the 0x4000 / 0x8000 argument; one call with a conditional argument changes codegen. */
        if (r->state != 0) {
            Nearobj_append_single((u8 *)&pos, 0x20, 0, 0x4000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        } else {
            Nearobj_append_single((u8 *)&pos, 0x20, 0, 0x8000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        }
        Hit_queue_target((u8 *)r);
    }
    Shadow_queue_actor((u8 *)r, 0x3C, 0x200, 0);
}

extern u16 St14_launched_mask80_shape_u[];
extern u16 St14_launched_mask80_shape_v[];
extern u16 St14_launched_shape_u[];
extern u16 St14_launched_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *rec);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St14_launched_mask80_shape_u with flag 0x80 of byte +3, else St14_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's Stg_throwable_launch (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_break, Stg_throwable_draw_still (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->vel_x = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->vel_y = -rec->fA0 << 8;
    rec->vel_z = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->accel_x = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->accel_y = 0x200;
    rec->f8C = 0x2C808080;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    ((StgMove *)rec)->fix2.x = rec->f1C - ((u32)rec->vel_x << 10);
    ((StgMove *)rec)->fix2.y = rec->f20;
    ((StgMove *)rec)->fix2.z = rec->f24 - ((u32)rec->vel_z << 10);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St14ShotRec *)rec)->spr_size = 0x20;
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    rec->f0E &= 0xFB;
    rec->f08++;
}

void Stg_integrate_clamped_velocity(StgRec *rec);
void Stg_throwable_set_break_fx(StgRec *rec, StgFx *effect);

/* Launches the object along the player's heading or releases it in
 * response to contact flags. While active, saves the position, steps
 * clamped velocity and updates the effect position until a hit or timeout.
 * Slot 1 of the throwable's handler row St14_throwable_handlers: its flight after a launch: integrates the velocity until a bounce or the f0C timeout moves it to slot 3; a 0x20000000 hit kicks it again, other hits end it. */
/* FAKEMATCH(frame-pad, D7, edited body): unused local sizes the original frame (2026-11-07), and the player yaw address is held across rsin for rcos (2026-10-26). */
void Stg_throwable_fly(StgRec *rec) {
    s16 *yaw;
    s32 unused_frame[6]; /* unused: the original frame is 0x18 bytes larger */

    if (rec->f9C & 0x20000000) {
        yaw = &((PL_WORK *)Player_work)->rot.y; /* a pointer to the yaw: the original holds its address in s0 across the rsin/rcos calls, direct pl->rot.y expressions reload it */
        rec->vel_x = (-rsin(*yaw) * 0x20) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (-rcos(*yaw) * 0x20) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            /* the kill sequence is written out in each arm; cc1 cross-jumps the copies */
            rec->f9C = 0;
            {
                u8 *fx = Pool_take_small_effect();
                if (fx != NULL) {
                    Stg_throwable_set_break_fx(rec, (StgFx *)fx);
                }
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        {
            u8 *fx = Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(rec, (StgFx *)fx);
            }
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
            rec->f9C = 0;
            {
                u8 *fx = Pool_take_small_effect();
                if (fx != NULL) {
                    Stg_throwable_set_break_fx(rec, (StgFx *)fx);
                }
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 23 lines (628 -> 604 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_shape_v[(s8)rec->f0F * 2];
    }
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((Stg_throwable_hit_bounce(rec) << 0x10) != 0) {
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C = rec->f0C + 1;
    }
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    rec->f76 = 0;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
}

/* x, y, z = the halfwords at +0x1E, +0x22, +0x26 (zero-extended). f88 = 0x3D48000E, f8C =
 * 0x2C808080, pos = (x, y, z) and the halfwords at +0x90, +0x92, +0x94 = x, y, z. The bytes at
 * +0x96 and +0x97 = St14_launched_mask80_shape_u and St14_launched_mask80_shape_v when f03 has mask 0x80, else St14_launched_shape_u and
 * St14_launched_shape_v, indexed by (s8)f0F * 2. The halfword at +0x98 = 0x20. fx = Pool_take_small_effect(), and when
 * it is not NULL Stg_throwable_set_break_fx(rec, fx). Then f00 = 0 and Pool_defer_class60_free(rec).
 * Slot 2 of the throwable's handler row St14_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *rec) {
    s32 x;
    s32 y;
    s32 z;
    u8 *fx;
    /* unused frame slot shared with the sibling functions Stg_state_tint_step, Stg_throwable_launch, Stg_throwable_draw_still (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original frame is 0x10 bytes larger (matching form) */

    x = ((St14FixHalves *)rec)->x_hi;
    y = ((St14FixHalves *)rec)->y_hi;
    z = ((St14FixHalves *)rec)->z_hi;
    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->pos.x = x;
    ((StgEffectMotionRec *)rec)->effect_x = x;
    rec->pos.y = y;
    ((StgEffectMotionRec *)rec)->effect_y = y;
    rec->pos.z = z;
    ((StgEffectMotionRec *)rec)->effect_z = z;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 20 lines (268 -> 248 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_shape_v[(s8)rec->f0F * 2];
    }
    ((St14ShotRec *)rec)->spr_size = 0x20;
    fx = Pool_take_small_effect();
    if (fx != NULL) {
        Stg_throwable_set_break_fx(rec, (StgFx *)fx);
    }
    rec->f00 = 0;
    Pool_defer_class60_free((u8 *)rec);
}

extern s16 D_800B5206[];
/* Updates an object that a hit can launch along the player's heading.
 * Steps clamped velocity and flashes the colour while active. On a hit
 * or expiry, starts the effect and releases the record.
 * Same body as st00's Stg_step_launched_object_blink_out (tools/families.py).
 * Slot 3 of the throwable's handler row St14_throwable_handlers (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *rec) {
    s32 unused_frame[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (rec->f9C & 0x20000000) {
        rec->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->accel_x = 0;
        rec->accel_y = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(rec, fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (rec->vel_x != 0 || rec->vel_y != 0 || rec->vel_z != 0) {
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)rec)->shape_u = St14_launched_mask80_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St14_launched_mask80_shape_v[(s8)rec->f0F * 2];
        } else {
            ((StgEffectMotionRec *)rec)->shape_u = St14_launched_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St14_launched_shape_v[(s8)rec->f0F * 2];
        }
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(rec);
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (rec->f0D & m) {
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
}

/* f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, the byte at +0x76 = 0. Math_round_fixed_to_s16 on (+0x1C,
 * +0x14). The halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y - 0x10, pos.z. The fix words at
 * +0x1C are copied to +0x34 and pos to +0x2C. The bytes at +0x96 and +0x97 = St14_launched_mask80_shape_u and
 * St14_launched_mask80_shape_v when f03 has mask 0x80, else St14_launched_shape_u and St14_launched_shape_v, indexed by (s8)f0F * 2. The
 * halfword at +0x98 = 0x20, f00 |= 2.
 * Slot 4 of the throwable's handler row St14_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_state_tint_step, Stg_throwable_launch, Stg_throwable_break (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame[4]; /* unused: the original frame is 0x10 bytes larger (matching form) */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    rec->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 19 lines (332 -> 300 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St14_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St14_launched_shape_v[(s8)rec->f0F * 2];
    }
    ((St14ShotRec *)rec)->spr_size = 0x20;
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 Contact_move_actor(u8 *);
extern s8 Game_stage[];
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* ret = 0; hit = Contact_move_actor(rec). When hit != 0: when hit has mask 0x1000: if |f46| <= 0xA00,
 * ret = 1 and f44, f46, f48, f4C, f4E, f50 = 0; else f46 = |f46 * 0xA0| >> 8 (unsigned shift)
 * and f44, f48 are halved (>> 1). Then, when Game_stage[0] == STAGE_LAKE_JYUN and pos.y == -1:
 * Pool_defer_child_effect_free(rec), Sound_queue_command_at(0x102, &pos), fx = Pool_take_small_effect(), and when fx is not NULL
 * the 0x34 bytes at +0x88 are copied to fx + 0x14; Stg_fill_position_effect_19(rec, fx) is called whether or
 * not fx is NULL. Otherwise: Sound_queue_command_at(0xB3, &pos), fx = Pool_take_small_effect(), and when fx is
 * not NULL: kind = 1, f2 = 0x83, f3 = 0 and the same 0x34-byte copy. When hit has no mask 0x1000:
 * Sound_queue_command_at(0xB3, &pos) unless Game_stage[0] == STAGE_LAKE_JYUN and pos.y == -1; then fx =
 * Pool_take_small_effect() and, when fx is not NULL, the same kind / f2 / f3 and copy. For every nonzero
 * hit, last: Contact_reflect_speed(rec + 0x44, hit). Returns ret.
 * The bounce hit test of a throwable object (called from Stg_throwable_launch and the flight states). */
s32 Stg_throwable_hit_bounce(StgRec *rec) {
    s32 ret = 0;
    s32 hit = Contact_move_actor((u8 *)rec);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (rec->vel_y >= 0 ? rec->vel_y <= 0xA00 : -rec->vel_y <= 0xA00) {
                ret = 1;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->accel_x = 0;
                rec->accel_y = 0;
                rec->f50 = 0;
            } else {
                s32 t = rec->vel_y * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                rec->vel_y = r;
                rec->vel_x = rec->vel_x >> 1;
                rec->vel_z = rec->vel_z >> 1;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                Pool_defer_child_effect_free((u8 *)rec);
                Sound_queue_command_at(0x102, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(rec, fx);
            } else {
                Sound_queue_command_at(0xB3, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
                Sound_queue_command_at(0xB3, &rec->pos);
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->vel_x += rec->accel_x;
    rec->vel_y += rec->accel_y;
    rec->vel_z += rec->f50;
    if (rec->vel_x < -0x6000) {
        rec->vel_x = -0x6000;
    } else if (rec->vel_x > 0x6000) {
        rec->vel_x = 0x6000;
    }
    if (rec->vel_y < -0x6000) {
        rec->vel_y = -0x6000;
    } else if (rec->vel_y > 0x6000) {
        rec->vel_y = 0x6000;
    }
    if (rec->vel_z < -0x6000) {
        rec->vel_z = -0x6000;
    } else if (rec->vel_z > 0x6000) {
        rec->vel_z = 0x6000;
    }
    rec->f1C += (u32)rec->vel_x << 8;
    rec->f20 += (u32)rec->vel_y << 8;
    rec->f24 += (u32)rec->vel_z << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* fx: kind = 5, f2 = 0x80, f3 = 0x42 when rec state == 0, else 2, f38 = rec pos. */
void Stg_throwable_set_break_fx(StgRec *rec, StgFx *effect) {
    effect->flag = 5;
    effect->kind = 0x80;
    if (rec->state == 0) {
        effect->f3 = 0x42;
    } else {
        effect->f3 = 2;
    }
    effect->pos = rec->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * fx: kind = 1, f2 = 0x19, f3 = 0, f38 = rec pos. */
void Stg_fill_position_effect_19(StgRec *rec, StgFx *effect) {
    effect->flag = 1;
    effect->kind = 0x19;
    effect->f3 = 0;
    effect->pos = rec->pos;
}

extern u32 St14_enemy_shot_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St14_enemy_shot_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_enemy_shot(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_enemy_shot_handlers[obj->f08])(obj);
}

s32 Contact_probe_actor(u8 *);
/* f88 = 0x3D08000E, f8C = 0x2C808080, f10 = 0, f78 = 0, f00 |= 0x22. x, y, z = the halfwords at
 * +0x1E, +0x22, +0x26: pos = (x, y, z) and the halfwords at +0x90, +0x92, +0x94 = x, y, z; fix2 =
 * fix, pos2 = pos. The byte at +0x96 = 0xE0, +0x97 = 0x20, the halfword at +0x98 = 0x20, f0D =
 * 0x14, the halfword at +0x9A = 0. Then a switch on f03. Case 3: the halfword at +0x98 = 0x30, f8C
 * = 0x2C8080FF, f0D = 0x28; falls into case 0. Case 0: f08 = 1, f09 = 0, state = 0, f0B = 0x78,
 * f0E = 0, f44 = (u32)(-rsin(f64) * 9) >> 10, f46 = (player f3EA - pos.y) / ((Actor_position_distance(rec,
 * player) + 0x24) / 36), f48 = (u32)(-rcos(f64) * 9) >> 10, f4C, f4E, f50 = 0. Case 1: f08 = 2,
 * f0B = 0x3C, f09, state, f0E = 0, f44 = 0x200, f46, f48, f4C, f4E, f50, f54, f58 = 0, f56 =
 * (u16)f64. Case 2: f08 = 3, f0B = 0x3C, f09, state, f0E = 0, f46, f48, f4C, f4E, f50, f54, f58 =
 * 0, f44 = (s32)((u32)(u8)f0C << 24) >> 20, f56 = (u16)f64. After the switch: when
 * Contact_probe_actor(rec) != 0, Pool_defer_class60_free(rec); then f9C = 0 and Sound_queue_command_at(0x1AF, &pos).
 * Slot 0 of the enemy shot's state table (by f08) St14_enemy_shot_handlers. */
void Stg_enemy_shot_init(StgRec *rec) {
    u32 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)Player_work; /* held in a register across the calls (matching form) */

    rec->f88 = 0x3D08000E;
    rec->f8C = 0x2C808080;
    rec->f10 = 0;
    rec->f78 = 0;
    rec->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = ((St14FixHalves *)rec)->x_hi;
    y = ((St14FixHalves *)rec)->y_hi;
    z = ((St14FixHalves *)rec)->z_hi;
    rec->pos.x = x;
    ((StgEffectMotionRec *)rec)->effect_x = x;
    rec->pos.y = y;
    ((StgEffectMotionRec *)rec)->effect_y = y;
    rec->pos.z = z;
    ((StgEffectMotionRec *)rec)->effect_z = z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    mode = rec->f03;
    ((StgEffectMotionRec *)rec)->shape_u = 0xE0;
    ((StgEffectMotionRec *)rec)->shape_v = 0x20;
    ((St14ShotRec *)rec)->spr_size = 0x20;
    rec->f0D = 0x14;
    ((St14ShotRec *)rec)->spr_frame = 0;
    switch (mode) {
    case 3:
        ((St14ShotRec *)rec)->spr_size = 0x30;
        rec->f8C = 0x2C8080FF;
        rec->f0D = 0x28;
        /* fallthrough */
    case 0:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0B = 0x78;
        rec->f0E = 0;
        rec->vel_x = (u32)(-rsin(rec->f64) * 9) >> 10;
        rec->vel_y = (pl->f3EA - rec->pos.y) / ((Actor_position_distance((Pos14 *)rec, (Pos14 *)pl) + 0x24) / 36);
        rec->vel_z = (u32)(-rcos(rec->f64) * 9) >> 10;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        break;
    case 1:
        rec->f08 = 2;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_x = 0x200;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->f56 = rec->f64;
        break;
    case 2:
        rec->f08 = 3;
        rec->f0B = 0x3C;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0E = 0;
        rec->vel_y = 0;
        rec->vel_z = 0;
        rec->accel_x = 0;
        rec->accel_y = 0;
        rec->f50 = 0;
        rec->rot_x = 0;
        rec->rot_z = 0;
        rec->vel_x = (s32)((u32)(u8)rec->f0C << 24) >> 20;
        rec->f56 = rec->f64;
        break;
    }
    if (Contact_probe_actor((u8 *)rec) != 0) {
        Pool_defer_class60_free((u8 *)rec);
    }
    rec->f9C = 0;
    Sound_queue_command_at(0x1AF, &rec->pos);
}

extern u8 St14_enemy_shot_frame_bytes_96[];
extern u8 St14_enemy_shot_frame_bytes_97[];
/* The step of a moving object: keeps the previous fix and pos, counts f0B down and ends the object at 0
 * (Pool_defer_class60_free); otherwise cycles the phase byte 0,2,4,6 (two lookup bytes at +0x96/+0x97, a counter at
 * +0x9A), moves by the velocity and runs Math_round_fixed_to_s16. Every second frame it drops a kind-1 effect at the
 * previous position. When Contact_probe_actor reports a hit or bit 25 of +0x9C is set it sets f08 = 4 and
 * +0x96/+0x97 = 0/0x40; otherwise, with bit 0 of f00, it adds a near-object entry (Nearobj_append_single).
 * The same function as st09's Stg_enemy_shot_fly_aimed (identical asm: tools/families.py).
 * Slot 1 of the enemy shot's state table (by f08) St14_enemy_shot_handlers. */
void Stg_enemy_shot_fly_aimed(StgRec *rec) {
    StgFx *trail; /* the trail effect (kind 1) dropped every second frame */
    s32 step; /* the next phase of the 0,2,4,6 cycle */

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        if (rec->state == 6) {
            step = 0;
        } else {
            step = rec->state + 2;
        }
        rec->state = step;
        ((StgEffectMotionRec *)rec)->shape_u = St14_enemy_shot_frame_bytes_96[(u8)step];
        ((StgEffectMotionRec *)rec)->shape_v = St14_enemy_shot_frame_bytes_97[rec->state];
        ((St14ShotRec *)rec)->spr_frame = (((St14ShotRec *)rec)->spr_frame + 8) & 0x3F;
        ((StgMove *)rec)->fix.x += (u32)(rec->vel_x + rec->accel_x) << 16;
        ((StgMove *)rec)->fix.y += (u32)(s32)rec->vel_y << 16;
        ((StgMove *)rec)->fix.z += (u32)(rec->vel_z + rec->f50) << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        if (*(s8 *)&rec->f0E == 0 || (--*(s8 *)&rec->f0E, *(s8 *)&rec->f0E == 0)) { /* NEEDED: `rec->f0E` is read again at each of its 3 uses, as the original does: a local for it changes 4 differing lines */
            trail = (StgFx *)Pool_take_small_effect();
            if (trail != 0) {
                trail->flag = 1;
                trail->kind = 0xF;
                trail->f3 = 4;
                trail->f0C = 0;
                trail->f1C = ((St14ShotRec *)rec)->spr_x;
                trail->f1E = ((St14ShotRec *)rec)->spr_y;
                trail->f20 = ((St14ShotRec *)rec)->spr_z;
                rec->f0E = 2;
            }
        }
        ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
        ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y;
        ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgEffectMotionRec *)rec)->shape_u = 0;
        ((StgEffectMotionRec *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, ((St14ShotRec *)rec)->spr_size + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}


/* fix2 = fix, pos2 = pos, f0B -= 1. When f0B == 0: Pool_defer_class60_free(rec). Else: state = 0 when it
 * was 6, else state + 2; the bytes at +0x96 and +0x97 = St14_enemy_shot_frame_bytes_96[state] and St14_enemy_shot_frame_bytes_97[state];
 * the halfword at +0x9A = (itself + 8) & 0x3F; Actor_move_by_heading(rec, f44, f46, f48); when (s8)f0E
 * == 0, or when f0E - 1 (stored back) is then 0: fx = Pool_take_small_effect(), and when it is not NULL:
 * kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = the halfwords at +0x90, +0x92, +0x94, and
 * f0E = 2. Still in that else: the halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y, pos.z. Then,
 * in both cases: when Contact_probe_actor(rec) != 0 or f9C has mask 0x02000000: f08 = 4, the byte at
 * +0x96 = 0, +0x97 = 0x40; else when f00 has mask 0x01: Nearobj_append_single(&pos, halfword at +0x98 +
 * 0x10, 0, 0xA000, f01, rec + 0x9C, f0D | 0x08000000, 0, 0x80). Last, f9C = 0.
 * Slot 2 of the enemy shot's state table (by f08) St14_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind1(StgRec *rec) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B = rec->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        v = rec->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        rec->state = n;
        ((StgEffectMotionRec *)rec)->shape_u = St14_enemy_shot_frame_bytes_96[rec->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        ((StgEffectMotionRec *)rec)->shape_v = St14_enemy_shot_frame_bytes_97[rec->state];
        ((St14ShotRec *)rec)->spr_frame = (((St14ShotRec *)rec)->spr_frame + 8) & 0x3F;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E = *(s8 *)&rec->f0E - 1, *(s8 *)&rec->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St14ShotRec *)rec)->spr_x;
                fx->f1E = ((St14ShotRec *)rec)->spr_y;
                fx->f20 = ((St14ShotRec *)rec)->spr_z;
                rec->f0E = 2;
            }
        }
        ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
        ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y;
        ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgEffectMotionRec *)rec)->shape_u = 0;
        ((StgEffectMotionRec *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, ((St14ShotRec *)rec)->spr_size + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* fix2 = fix, pos2 = pos, f0B -= 1. When f0B == 0: Pool_defer_class60_free(rec). Else: state = 0 when it
 * was 6, else state + 2; the bytes at +0x96 and +0x97 = St14_enemy_shot_frame_bytes_96[state] and St14_enemy_shot_frame_bytes_97[state];
 * the halfword at +0x9A = (itself + 8) & 0x3F; Actor_move_by_heading(rec, f44, f46, f48); when (s8)f0E
 * == 0, or when f0E - 1 (stored back) is then 0: fx = Pool_take_small_effect(), and when it is not NULL:
 * kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = the halfwords at +0x90, +0x92, +0x94, and
 * f0E = 2. Still in that else: the halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y, pos.z. Then,
 * in both cases: when Contact_probe_actor(rec) != 0 or f9C has mask 0x02000000: f08 = 4, the byte at
 * +0x96 = 0, +0x97 = 0x40; else when f00 has mask 0x01: Nearobj_append_single(&pos, halfword at +0x98 +
 * 0x10, 0, 0xA000, f01, rec + 0x9C, f0D | 0x08000000, 0, 0x80). Last, f9C = 0.
 * Slot 3 of the enemy shot's state table (by f08) St14_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind2(StgRec *rec) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B = rec->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        v = rec->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        rec->state = n;
        ((StgEffectMotionRec *)rec)->shape_u = St14_enemy_shot_frame_bytes_96[rec->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        ((StgEffectMotionRec *)rec)->shape_v = St14_enemy_shot_frame_bytes_97[rec->state];
        ((St14ShotRec *)rec)->spr_frame = (((St14ShotRec *)rec)->spr_frame + 8) & 0x3F;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, rec->vel_z);
        if (*(s8 *)&rec->f0E == 0 || (rec->f0E = *(s8 *)&rec->f0E - 1, *(s8 *)&rec->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St14ShotRec *)rec)->spr_x;
                fx->f1E = ((St14ShotRec *)rec)->spr_y;
                fx->f20 = ((St14ShotRec *)rec)->spr_z;
                rec->f0E = 2;
            }
        }
        ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
        ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y;
        ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((StgEffectMotionRec *)rec)->shape_u = 0;
        ((StgEffectMotionRec *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, ((St14ShotRec *)rec)->spr_size + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later.
 * Slot 4 of the enemy shot's state table (by f08) St14_enemy_shot_handlers. */
void Stg_enemy_shot_release(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Returns Chase_step_toward_player(record_bytes + 0xCC, record_bytes) != 0. */
s32 Stg_hoverer_chase_step_nonzero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) != 0;
}

/* Returns Chase_step_toward_player(record_bytes + 0xCC, record_bytes) == 0. */
s32 Stg_hoverer_chase_step_zero(u8 *record_bytes) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return Chase_step_toward_player(record_bytes + 0xCC, record_bytes) == 0;
}

extern u8 St14_hoverer_ground_probe_vector[];
void Chase_init(u8 *, u8, u32);
/* Initialise the object's animation and motion, then clamp its height against Record_height_probe.
 * Seed the two phases, set the vertical offset and limit, and advance f08.
 * The same function as st03 Stg_hoverer_init (identical asm, F303). */
void Stg_hoverer_init(StgRec *rec) {
    s32 ground_height;
    StgSubCC *sub;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->f78 = PS1_A(St14_hoverer_ground_probe_vector);
    rec->f74 = 1;
    rec->f0C = 0;
    rec->vel_x = 0;
    rec->f56 = rand() & 0xFFF;
    sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout; small Q5 (2026-11-11): one pass plus the f16 store. */
    rec->fB4 = 0x808080;
    rec->fE4 = 0x02000000;
    Chase_init((u8 *)sub, 1, -0x60);
    rec->fEC = 0;
    rec->fE8 = 0;
    rec->fDC = rand() & 0xFFF;
    ground_height = Record_height_probe((u8 *)rec);
    rec->fDE = ground_height;
    if ((s16)ground_height - 0x82 < rec->pos.y) { /* NEEDED: signed return halfword (sll/sra 16); removing (s16): 13 lines, 256 -> 244 B. */
        rec->pos.y = ground_height - 0x82;
        rec->fE0 = 0x82;
    } else {
        rec->fE0 = rec->pos.y - ground_height;
    }
    sub->f16 = -0x82;
    rec->f08++;
}

s32 Stg_hoverer_chase_step_nonzero(u8 *record_bytes);
/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; Position_add_rotated_offset moves the object and, while Contact_move_actor reports no hit, the height Record_height_probe returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and Math_round_fixed_to_s16 rounds the position.
 * The same function as st0e's Stg_hoverer_idle (identical asm: tools/families.py). */
void Stg_hoverer_idle(StgRec *r) {
    StgSubCC *sub = (StgSubCC *)((u8 *)r + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (Stg_hoverer_chase_step_nonzero((u8 *)r) != 0) {
        r->f09 = 1;
        r->vel_y = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->vel_x -= 5;
    if (r->vel_x < 0) {
        r->vel_x = 0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->vel_x, 0, 0);
    if (Contact_move_actor((u8 *)r) == 0) {
        h = Record_height_probe((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                sub->f12 += 0xA;
            } else {
                sub->f12 -= 0xA;
            }
        } else {
            sub->f12 = h;
        }
        r->f20 = ((u32)(sub->f12 + sub->f14) << 16) + (u32)(rsin(sub->f10) * 0x190);
        Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    }
}

s32 Map_reflect_collision_heading(u16 *angle, s32 flags);
/* Updates vertical oscillation and speed, turns toward the player and
 * advances position. Ground-height checks adjust the base height; collisions
 * adjust heading through Map_reflect_collision_heading. The object identity is unknown. */
/* The Stg_hoverer_chase_player family (same asm, tools/families.py --extent; m7-extfam1 r1): also st03, st05, st0e, st1a, each in another file (refused as a frame sibling 2026-11-07). */
/* FAKEMATCH(frame-pad): an unused s32 pad[4] gives the original 0x10 bytes at sp+0x20..0x2F (unused pad locals, refused 2026-11-03; no same-file frame sibling covers the gap, refused 2026-11-07) */
void Stg_hoverer_chase_player(StgRec *rec) {
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout: the sub-record starts at +0xCC */
    u16 ground_height; /* the floor height as a halfword: the asm compares and stores its low 16 bits */
    s16 height_delta; /* the height difference narrowed to 16 bits, as the asm tests it */
    s32 hit;
    s32 vertical_step;
    s16 limit;
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR here; /* written, never read: the original stores the position words' high halves at sp+0x18 */
    s32 pad[4]; /* never read or written: the frame bytes sp+0x20..0x2F */

    if (Stg_hoverer_chase_step_zero((u8 *)rec) != 0) {
        rec->f09 = 0;
    }
    rec->fDC += 0x22;
    rec->f20 = (u32)(rec->fDE + rec->fE0) << 16;
    vertical_step = 5;
    if ((s32)((u32)pl->fix.y - rec->f20) < 0) {
        vertical_step = -5;
    }
    rec->vel_y = rec->vel_y + vertical_step;
    if (rec->vel_y >= 0 ? rec->vel_y > 0xA0 : -rec->vel_y > 0xA0) {
        if (rec->vel_y > 0) {
            rec->vel_y = 0xA0;
        } else {
            rec->vel_y = -0xA0;
        }
    }
    sub->f14 += rec->vel_y >> 4;
    limit = sub->f16;
    if (sub->f14 > limit) {
        sub->f14 = limit;
        rec->vel_y = 0;
    }
    rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
    rec->f20 += (u32)(rsin(sub->f10) * 0x190);
    rec->f56 = (rec->f56 + 0x14) & 0xFFF;
    here.vx = ((StgMove *)rec)->fix.x >> 16;
    here.vy = ((StgMove *)rec)->fix.y >> 16;
    here.vz = ((StgMove *)rec)->fix.z >> 16;
    rec->f66 = (rec->f66 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f66, 0x20)) & 0xFFF;
    rec->vel_x += 5;
    if (rec->vel_x > 0xA0) {
        rec->vel_x = 0xA0;
    }
    Position_add_rotated_offset((s16 *)&((StgMove *)rec)->pos, (s32 *)&((StgMove *)rec)->fix, rec->f66, rec->vel_x, 0, 0);
    hit = Contact_move_actor((u8 *)rec);
    if (hit == 0) {
        ground_height = Record_height_probe((u8 *)rec);
        if ((s16)ground_height != sub->f12) {
            height_delta = ground_height - sub->f12;
            if (height_delta >= 0 ? height_delta >= 0xB : -height_delta >= 0xB) {
                if (height_delta >= 0) {
                    sub->f12 += 0xA;
                } else {
                    sub->f12 -= 0xA;
                }
            } else {
                sub->f12 = ground_height;
            }
            rec->f20 = ((u32)(sub->f12 + sub->f14) << 16);
            rec->f20 += (u32)(rsin(sub->f10) * 0x190);
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        }
    } else {
        Map_reflect_collision_heading((u16 *)&rec->f66, hit);
    }
}

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (Position_add_rotated_offset). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and Stage_pickup_drop_first is told of r and its position. Contact_move_actor runs on r every frame.
 * The same function as st03's Stg_hoverer_spin_then_release (identical asm: tools/families.py). */
void Stg_hoverer_spin_then_release(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->rot_x = r->rot_x + 0x190;
        Position_add_rotated_offset((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x42;
            fx->pos = r->pos;
        }
        r->f08 = 2;
        Stage_pickup_drop_first(r, &r->pos);
    }
    Contact_move_actor((u8 *)r);
}

s32 Math_heading_xz(s32 x0, s32 z0, s32 x1, s32 z1);
extern u32 St14_hoverer_mode_handlers[];

/* When fE8 != 0: with mask 0x20000000 in fE8: f0C = 1, f09 = 2, f66 = Math_heading_xz(0, 0,
 * (s16)fF0, (s16)fF4); when fE8 has mask 0x02000000: f09 = 2; when fE8 has mask 0x08000000 and any
 * of mask 0x00FFFFFF: f09 = 2. Then, always: St14_hoverer_mode_handlers[f09](rec), Nearobj_append_single(rec + 0x14, 0x20,
 * 0, 0x8000, f01, rec + 0xCC + 0x1C, 0x04080000, 0x800000, 0), and the word at rec + 0xCC + 0x1C =
 * 0. */
void Stg_hoverer_step(StgRec *rec) {
    u32 flags;
    StgSubCC *sub = (StgSubCC *)((u8 *)rec + 0xCC); /* PS1-layout */

    flags = rec->fE8;
    if (flags != 0) {
        if (flags & 0x20000000) {
            rec->f0C = 1;
            rec->f09 = 2;
            rec->f66 = Math_heading_xz(0, 0, *(s16 *)&rec->fF0, *(s16 *)&rec->fF4);
        }
        if (rec->fE8 & 0x02000000) {
            rec->f09 = 2;
        }
        flags = rec->fE8;
        if ((flags & 0x08000000) && (flags & 0x00FFFFFF)) {
            rec->f09 = 2;
        }
    }
    PS1_FN(StgFn, St14_hoverer_mode_handlers[rec->f09])(rec);
    Nearobj_append_single((u8 *)&rec->pos, 0x20, 0, 0x8000, rec->f01, (u8 *)sub + 0x1C /* PS1-layout */, 0x04080000, 0x800000, 0);
    sub->f1C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_record_10C_free_1AE0(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* The records that keep a rotation MATRIX at 0x8C in place of StgRec f8C..fA8 (the hoverer, actor 0x23 and the expanding effect), as
 * shl_09's Shl09MatrixRec does; a view of StgRec (PS1-layout). The matrix is built there (RotMatrix / RotMatrixYXZ) and read back by
 * ScaleMatrix and MulMatrix: Stg_hoverer_run, St14_actor_23_init_scaled_matrix, St14_init_expanding_effect, St14_step_expanding_fading_effect. */
typedef struct {
    u8 pad0[0x8C];
    MATRIX matrix;  /* 0x8C */
} St14MatrixRec;
PS1_LAYOUT(St14MatrixRec, 0xAC);

void Shadow_queue_at_ground(void *, s32, s32, s32);
extern u32 St14_hoverer_handlers[];

/* pos2 = pos, fix2 = fix, rot2 = rot; calls St14_hoverer_handlers[f08](rec); the StgPos at +0xAC = pos. v =
 * the s16 at +0xE6. The matrix at +0x8C is set to the words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0,
 * 0; the words at +0x100, +0xFC, +0xF8 = v; ScaleMatrix(matrix, VECTOR at +0xF8). A local matrix
 * is set the same way, RotMatrix(rot at +0x54, &local), MulMatrix(matrix, &local). When f00 has
 * mask 0x02: Shadow_queue_at_ground(rec + 0xAC, 0x30, 0x200, (s16)f56). */
void Stg_hoverer_run(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgMove *m = (StgMove *)h;
    MATRIX *mat;
    MATRIX ident;
    s32 v;

    /* m->pos is read here and again after the handler call: caching it in a local is formlint 28 differing lines (380 -> 412 B). */
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, St14_hoverer_handlers[r->f08])(r);
    *(StgPos *)((u8 *)r + 0xAC) /* PS1-layout */ = m->pos;
    mat = &((St14MatrixRec *)r)->matrix;
    v = ((StgRecPosHalves *)r)->fE4_hi /* PS1-layout */;
    /* matching form: the matrix is initialized word by word (ordinary typed halfword stores change the codegen) */
    *(s32 *)((u8 *)r + 0x8C) /* PS1-layout */ = 0x1000;
    *(s32 *)((u8 *)r + 0x90) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0x94) /* PS1-layout */ = 0x1000;
    *(s32 *)((u8 *)r + 0x98) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0x9C) /* PS1-layout */ = 0x1000;
    *(s32 *)((u8 *)r + 0xA0) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0xA4) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)r + 0xA8) /* PS1-layout */ = 0;
    /* matching form: the scale is stored z, y, x (forward order changes two lines) */
    *(s32 *)((u8 *)r + 0x100) /* PS1-layout */ = v;
    *(s32 *)((u8 *)r + 0xFC) /* PS1-layout */ = v;
    *(s32 *)((u8 *)r + 0xF8) /* PS1-layout */ = v;
    ScaleMatrix(mat, (VECTOR *)((u8 *)r + 0xF8) /* PS1-layout */);
    /* matching form: the identity matrix is initialized word by word (ordinary typed halfword stores change the codegen) */
    *(s32 *)((u8 *)&ident + 0x00) = 0x1000;
    *(s32 *)((u8 *)&ident + 0x04) = 0;
    *(s32 *)((u8 *)&ident + 0x08) = 0x1000;
    *(s32 *)((u8 *)&ident + 0x0C) = 0;
    *(s32 *)((u8 *)&ident + 0x10) = 0x1000;
    *(s32 *)((u8 *)&ident + 0x14) = 0;
    *(s32 *)((u8 *)&ident + 0x18) = 0;
    *(s32 *)((u8 *)&ident + 0x1C) = 0;
    RotMatrix((SVECTOR *)&m->rot, &ident);
    MulMatrix(mat, &ident);
    if (r->f00 & 2) {
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground((u8 *)r + 0xAC /* PS1-layout */, 0x30, 0x200, (s16)r->f56);
    }
}

extern u32 St14_actor_23_states[];

/* pos2 = pos, fix2 = fix, rot2 = rot; calls St14_actor_23_states[f08](rec). When f00 has mask 0x02:
 * Shadow_queue_actor(rec, 0x30, 0x200, 0). */
void St14_actor_23_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, St14_actor_23_states[rec->f08])(rec);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
}

extern u8 St14_actor_23_reach_box[];

/* f54 = 0, f56 = 0x800, f58 = 0, f00 |= 0x06; the StgPos at +0xAC = pos. RotMatrix(rot at +0x54,
 * matrix at +0x8C), then ScaleMatrix with scale (0x200, 0x200, 0x200). fB4 = 0x808080;
 * Table_lookup_entry_stage(rec, &f03); f78 = 0, f10 = the address of St14_actor_23_reach_box, f08 += 1. */
void St14_actor_23_init_scaled_matrix(StgRec *r) {
    VECTOR scale;
    MATRIX *mat;

    mat = &((St14MatrixRec *)r)->matrix;
    r->rot_x = 0;
    r->f56 = 0x800;
    r->rot_z = 0;
    r->f00 |= 6;
    *(StgPos *)((u8 *)r + 0xAC) /* PS1-layout */ = r->pos;
    RotMatrix((SVECTOR *)&((StgMove *)r)->rot, mat);
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(mat, &scale);
    r->fB4 = 0x808080;
    Table_lookup_entry_stage((u8 *)r, &r->f03);
    r->f78 = 0;
    r->f10 = PS1_A(St14_actor_23_reach_box);
    r->f08 = r->f08 + 1;
}

void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 D_800B5334;

/* When D_800B5334 equals the address of rec and Sce_flag_test(0x635) is 0: Sce_flag_set(0x635),
 * the byte at +9 = 0, the byte at +8 += 1. Always, last: Hit_queue_test(rec, 1, -1, 0). */
void St14_actor_23_wait_select_then_set_flag_635(StgRec *rec) {
    u8 *record_bytes = (u8 *)rec;

    if (D_800B5334 == PS1_A(record_bytes)) {
        if (Sce_flag_test(0x635) == 0) {
            Sce_flag_set(0x635);
            rec->f09 = 0;
            rec->f08 = (rec->f08 + 1);
        }
    }
    Hit_queue_test(record_bytes, 1, -1, 0);
}

s32 Camera_move_end_scene_restore(void);
u32 Camera_is_blending(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Player_post_request(s32, s32, s32, s32);
extern s8 D_800987B0[];

/* Starts the player scene when the player is ready, then waits for the
 * scene and camera restore to finish before returning player control. */
void St14_step_player_scene_and_restore_control(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (actor->f09) {
    case 0:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            STG_SET_BYTE_QUAD(player->f0C, player->f0D, player->f0E, player->f0F, 0, 0, 0, 0);
            Player_post_request((s32)PS1_A(&actor->pos), 2, 0, 0xA);
            D_800B5334 = 0;
            actor->f09 = actor->f09 + 1;
            return;
        }
        return;
    case 1:
        player->f448 = 0x30;
        actor->f09 = actor->f09 + 1;
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            actor->f09 = actor->f09 + 1;
            return;
        }
        break;
    case 3:
        if (Camera_is_blending() == 0) {
            Actor_work_clear((u8 *)player);
            player->f00 |= 2;
            actor->f08 = 1;
            actor->f09 = 0;
        }
        break;
    }
}

extern u32 St14_expanding_effect_states[];

/* Runs the state handler of a stage record: calls the function that the table St14_expanding_effect_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_expanding_fading_effect(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_expanding_effect_states[obj->f08])(obj);
}

extern u8 St14_expanding_effect_ground_probe_vector[];
void St14_append_near_object_and_clear_slots(StgRec *rec);

/*
 * Start-up step of an st14 effect record: points the record's table pointer (f78) at St14_expanding_effect_ground_probe_vector, clears the words at +0xBC..+0xCC, sets bits 1 and 2 (mask 0x6) of f00,
 * builds the record's rotation matrix (at +0x8C) from its heading (f64 turned by 0x400, f66) and scales it (0x100, 0x200, 0x100). The record is moved 25 units
 * along its heading (f66) by the velocity f44/f46/f48, the new position is saved in fAC/fAE/fB0 and in the fixed-point copy (f1C..f24), the position
 * is copied to the second slot (StgMove fix2/pos2), then Table_lookup_entry_stage and St14_append_near_object_and_clear_slots are called and the step advances (f08 + 1, f0F cleared).
 * Argument: the record. No return value. The effect's owner is not known, so the name stays.
 */
void St14_init_expanding_effect(StgRec *rec) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *matrix;

    rec->f78 = PS1_A(St14_expanding_effect_ground_probe_vector);
    matrix = &((St14MatrixRec *)rec)->matrix;
    *(s32 *)((u8 *)rec + 0xBC) /* PS1-layout */ = 0;
    rec->fC0 = 0;
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) /* PS1-layout */ = 0;
    rec->f00 |= 6;
    rot.vx = (rec->f64 + 0x400) & 0xFFF;
    rot.vy = rec->f66 & 0xFFF;
    rot.vz = 0;
    RotMatrixYXZ(&rot, matrix);
    scale.vz = 0x100;
    scale.vx = 0x100;
    scale.vy = 0x200;
    ScaleMatrix(matrix, &scale);
    rec->vel_x = (u32)(-rsin(rec->f66) * 25) >> 11;
    rec->vel_y = 0;
    rec->vel_z = (u32)(-rcos(rec->f66) * 25) >> 11;
    rec->pos.x += rec->vel_x;
    rec->pos.y += rec->vel_y;
    rec->pos.z += rec->vel_z;
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    *(s16 *)((u8 *)rec + 0xAC) = rec->pos.x; /* PS1-layout */
    /* kept as written: reread `rec->pos.x/y/z` x2 cached in a local changes 23-31 lines (476 -> 472 B) */
    rec->fAE = rec->pos.y;
    rec->fB0 = rec->pos.z;
    rec->f1C = (u32)rec->pos.x << 16;
    rec->f20 = (u32)rec->pos.y << 16;
    rec->f24 = (u32)rec->pos.z << 16;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->fB4 = 0x2808080;
    Table_lookup_entry_stage((u8 *)rec, 0);
    St14_append_near_object_and_clear_slots(rec);
    rec->f08 = rec->f08 + 1;
    rec->f0F = 0;
}

/* Per frame: when Contact_probe_and_damage(rec, 0) != 0, or f0F + 1 (stored back into f0F; compared as s8) ==
 * 0x40, Pool_defer_class60_free(rec) and return. Otherwise n = (s8)f0F: fB4 = 0x02808080 when n < 0x30, else
 * with c = (-0x80 - (n - 0x30) * 8) & 0xFF, fB4 = 0x02000000 + (c << 16) + (c << 8) + c. rot =
 * ((f64 + 0x400) & 0xFFF, f66 & 0xFFF, 0) goes through RotMatrixYXZ into the matrix at +0x8C;
 * ScaleMatrix with scale (s, 0x200, s), s = (n << 5) + 0x200. fix2 = fix, pos2 = pos; f1C, f20,
 * f24 += (s32)f44, f46, f48 << 16. pos = the halfwords at +0x1E, +0x22, +0x26 (zero-extended),
 * also stored to the halfwords at +0xAC, +0xAE, +0xB0. When (s8)f0F < 0x3C: St14_append_near_object_and_clear_slots(rec). */
void St14_step_expanding_fading_effect(StgRec *r) {
    SVECTOR rot;
    VECTOR scale;
    s32 s;
    u32 c;
    MATRIX *m;
    u8 *q = (u8 *)r + 0x88; /* PS1-layout; the sub-record the position is also copied into (the original keeps its address in a register) */
    u32 n;

    if (Contact_probe_and_damage((u8 *)r, 0) != 0 || (n = r->f0F + 1, r->f0F = n, (s8)n == 0x40)) {
        Pool_defer_class60_free((u8 *)r);
        return;
    }
    if ((s8)n < 0x30) {
        r->fB4 = 0x02808080;
    } else {
        c = (-0x80 - (((s8)n - 0x30) * 8)) & 0xFF;
        r->fB4 = 0x02000000 + (c << 16) + (c << 8) + c; /* the sum in this order keeps the original's register use */
    }
    m = &((St14MatrixRec *)r)->matrix;
    rot.vx = (r->f64 + 0x400) & 0xFFF;
    rot.vy = r->f66 & 0xFFF;
    rot.vz = 0; /* stores in this order match */
    RotMatrixYXZ(&rot, m);
    s = ((u32)(s32)(s8)r->f0F << 5) + 0x200;
    scale.vy = 0x200;
    scale.vz = s;
    scale.vx = s;
    ScaleMatrix(m, &scale);
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f1C += (u32)(s32)r->vel_x << 16;
    r->f20 += (u32)(s32)r->vel_y << 16;
    r->f24 += (u32)(s32)r->vel_z << 16;
    r->pos.x = ((St14FixHalves *)r)->x_hi;
    *(u16 *)(q + 0x24) = r->pos.x; /* PS1-layout */
    r->pos.y = ((St14FixHalves *)r)->y_hi;
    *(u16 *)(q + 0x26) = r->pos.y; /* PS1-layout */
    r->pos.z = ((St14FixHalves *)r)->z_hi;
    *(u16 *)(q + 0x28) = r->pos.z; /* PS1-layout */
    if ((s8)r->f0F < 0x3C) {
        St14_append_near_object_and_clear_slots(r);
    }
}


/* Nearobj_append_single(&pos, (s8)f0F * 3 + 0x40, 0, 0xA000, f01, rec + 0xBC, 0x08000020, 0, 0x80); then
 * the words at +0xBC, +0xC0, +0xC4, +0xC8 = 0. */
void St14_append_near_object_and_clear_slots(StgRec *rec) {
    Nearobj_append_single((u8 *)&rec->pos, (*(s8 *)&rec->f0F * 3) + 0x40, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */, 0x08000020, 0, 0x80);
    *(s32 *)&rec->fBC = 0;
    rec->fC0 = 0;
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) /* PS1-layout */ = 0;
}

extern u32 St14_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St14_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_anim_handlers[obj->f08])(obj);
}

extern u32 St14_anim_scripts[]; /* the animation scripts' addresses, indexed by the script number */
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);

/* script = St14_anim_scripts[script number at +3]; entry = script = that address. entry_ticks = the
 * duration byte of that first entry, ticks_shown = 0, cur_image = D_800AD168 + (first entry's
 * little-endian frame index) * 2. When Stg_anim_advance(rec) != 0: Pool_defer_classC0_free(rec). f08 = 1 either
 * way. */
void Stg_anim_start(StgRec *rec) {
    StgAnimCmd *c;
    u32 script = St14_anim_scripts[((StgAnim *)rec)->script_id];

    ((StgAnim *)rec)->entry = script;
    ((StgAnim *)rec)->script = script;
    /* entry_ticks before ticks_shown and the reads of entry/script after the stores: the order that matches (the stores are re-read, not forwarded) */
    ((StgAnim *)rec)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)rec)->entry)->dur;
    ((StgAnim *)rec)->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, ((StgAnim *)rec)->script);
    ((StgAnim *)rec)->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)rec) != 0) {
        Pool_defer_classC0_free((u8 *)rec);
    }
    ((StgAnim *)rec)->mode = 1;
}

void Stg_anim_palette_step(StgRec *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * f0D += 1; when f0C < (s8)f0D and Stg_anim_advance(rec) != 0: Pool_defer_classC0_free(rec). Then, always,
 * Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step(rec);
}

extern u16 St14_anim_palette_bases[]; /* the table of 3 halfwords per entry (start, count, mode): the data is still split in three symbols here, one per column */
extern u16 St14_anim_palette_counts[];
extern u16 St14_anim_palette_fades[];
void Memory_copy_blocks32(void *src, void *dst, s32 blocks);

/* kind = f03 indexes the table of 3 halfwords (start, count, mode: St14_anim_palette_bases, St14_anim_palette_counts,
 * St14_anim_palette_fades). When the mode is nonzero: for i < count, the 5-bit R, G, B channels of the u16 a =
 * src[i] (src = the address in the word at +0x14) and b = other[i] (the address in the word at
 * +0x18) are blended as ca + ((cb - ca) * f0D) / f0C, and the halfword at D_800AD168 + (start + i)
 * * 2 is stored with the result, ORed with ~0x7FFF (so mask 0x8000 is set in the stored halfword).
 * When the mode is 0: only when f0D == 0, Memory_copy_blocks32(the address in the word at +0x14,
 * D_800AD168 + start * 2, count / 16). */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 unused_frame[6]; /* unused: the original frame is 0x18 larger (kept for the match) */
    s32 i;
    s32 idx;
    s32 start;
    s32 count;
    s32 t;
    s32 d;
    s32 a;
    s32 b;
    s32 ra;
    s32 ga;
    s32 ba;
    s32 r;
    s32 g;
    s32 bl;
    s32 kind;

    kind = rec->f03;
    start = St14_anim_palette_bases[kind * 3];
    count = St14_anim_palette_counts[kind * 3];
    if (St14_anim_palette_fades[kind * 3] != 0) {
        i = 0;
        if (count != 0) {
            do {
                t = rec->f0D; /* kept as written: reread `rec->f0D` x2 cached in a local changes 43 lines (500 -> 496 B) */
                a = PS1_P(u16, *(u32 *)&rec->pos.x)[i]; /* PS1-layout */
                b = PS1_P(u16, *(u32 *)&rec->pos.z)[i]; /* PS1-layout */
                ra = a & 0x1F;
                d = rec->f0C;
                ga = (a & 0x3E0) >> 5;
                ba = (a & 0x7C00) >> 10;
                r = ra + ((((b & 0x1F) - ra) * t) / d);
                g = ga + ((((b & 0x3E0) >> 5) - ga) * t) / d;
                bl = ba + ((((b & 0x7C00) >> 10) - ba) * t) / d;
                idx = start + i;
                i++;
                *(u16 *)((idx * 2) + D_800AD168) = r | (((s32)((u32)g << 5)) /* unsigned operand for the shift; the outer s32 keeps the signed OR's code, a bare (u32)g << 5 changes it */ | ~0x7FFF) | ((u32)bl << 10);
            } while (i < count);
        }
    } else {
        if (rec->f0D == 0) {
            Memory_copy_blocks32(PS1_P(u8, *(u32 *)&rec->pos.x), D_800AD168 + start * 2, count / 16); /* PS1-layout */
        }
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Steps the animation script (StgAnim view): c = the entry; prev_image = cur_image. When the
 * entry's ctl byte is >= 0: entry += 4. When ctl < 0 and != -1: entry = script + (ctl & 0x7F) * 4.
 * When ctl == -1 and entry_ticks == ticks_shown: return -1 with nothing else changed; when ctl ==
 * -1 otherwise the same entry is reloaded. Then entry_ticks = the new entry's duration byte,
 * ticks_shown = 0, cur_image = D_800AD168 + (frame index lo + (hi << 8)) * 2; returns 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

extern u32 St14_vram_strip_scroll_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St14_vram_strip_scroll_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St14_dispatch_vram_strip_scroll(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St14_vram_strip_scroll_handlers[obj->f08])(obj);
}

/* Slot 0 of the VRAM strip scroller's state table St14_vram_strip_scroll_handlers (slot 1 Stg_vram_strip_scroll): f09 = 0, state = 0, f0B = 0, f08 += 1. */
void Stg_vram_strip_scroll_init(StgRec *rec) {
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f08++;
}

/* One 12-byte scroll configuration row. */
typedef struct {
    s16 x0, y0, x1, y1;
    u8 step, pad;
    u16 flag;
} St14ScrollRow;
PS1_LAYOUT(St14ScrollRow, 12);
typedef struct { u8 pad[0x88]; u32 ot; } St14ScrollDB;
PS1_LAYOUT(St14ScrollDB, 0x8c);
extern St14ScrollRow St14_vram_strip_scroll_rows[];
extern u32 D_80098934[];

/* Texture scroll step: copy of st09 Stg_vram_strip_scroll (see there); functest st14_Stg_vram_strip_scroll runs all four.
 * Slot 1 of the scroll record's two-entry table St14_vram_strip_scroll_handlers: scrolls two VRAM texture strips by its phase while the row's scene flag is set. */
void Stg_vram_strip_scroll(StgRec *rec) {
    s32 row_index = rec->f03;
    s32 phase = rec->state;
    u32 *ot;
    DR_MOVE *move;
    RECT rect;
    if (!Sce_flag_test(St14_vram_strip_scroll_rows[row_index].flag)) return;
    if ((s8)rec->f0C != 2) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = St14_vram_strip_scroll_rows[row_index].x0; rect.y = St14_vram_strip_scroll_rows[row_index].y0 + phase; rect.w = 16; rect.h = 64 - phase;
        SetDrawMove(move, &rect, St14_vram_strip_scroll_rows[row_index].x0, St14_vram_strip_scroll_rows[row_index].y0 - 64);
        ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = St14_vram_strip_scroll_rows[row_index].y0; rect.h = phase;
            SetDrawMove(move, &rect, St14_vram_strip_scroll_rows[row_index].x0, St14_vram_strip_scroll_rows[row_index].y0 - phase);
            ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    phase >>= 1;
    if ((s8)rec->f0C != 1) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = St14_vram_strip_scroll_rows[row_index].x1; rect.y = St14_vram_strip_scroll_rows[row_index].y1 + phase; rect.w = 8; rect.h = 32 - phase;
        SetDrawMove(move, &rect, St14_vram_strip_scroll_rows[row_index].x1, St14_vram_strip_scroll_rows[row_index].y1 - 32);
        ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = St14_vram_strip_scroll_rows[row_index].y1; rect.h = phase;
            SetDrawMove(move, &rect, St14_vram_strip_scroll_rows[row_index].x1, St14_vram_strip_scroll_rows[row_index].y1 - phase);
            ot = &PS1_P(St14ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    if (rec->f0B) rec->state = (rec->state + St14_vram_strip_scroll_rows[row_index].step) & 0x3f;
    else rec->state = (rec->state - St14_vram_strip_scroll_rows[row_index].step) & 0x3f;
}

extern u32 St14_lake_message_states[];

/* Calls St14_lake_message_states[f08](rec). */
void St14_dispatch_lake_message(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St14_lake_message_states[rec->f08])(rec);
}

/* The halfword at Game_work +0x174: the zone mask St14_init_zone_mask_from_flags builds and the lake message handlers test and set bit by bit (0x6F when all set); every access here is a halfword (lhu/sh). */
extern u16 D_800C1C84[];
/* When Sce_flag_test(0x5E) == 0: the halfword at D_800C1C84 |= 0x03 when any of flags 0x531,
 * 0x532, 0x533 is set, |= 0x18 when flag 0x5D is set, |= 0x04 when 0x6E is set, |= 0x40 when 0x41
 * is set. Otherwise that halfword = 0x6F. Then when it equals 0x6F: f08 = 2 and return; else f0D =
 * 0, f08 = 1, f09 = 0, state = 0, f0B = 0. */
void St14_init_zone_mask_from_flags(StgRec *r) {
    if (Sce_flag_test(0x5E) == 0) {
        if ((Sce_flag_test(0x531) != 0) || (Sce_flag_test(0x532) != 0) || (Sce_flag_test(0x533) != 0)) {
            D_800C1C84[0] |= 3;
        }
        if (Sce_flag_test(0x5D) != 0) {
            D_800C1C84[0] |= 0x18;
        }
        if (Sce_flag_test(0x6E) != 0) {
            D_800C1C84[0] |= 4;
        }
        if (Sce_flag_test(0x41) != 0) {
            D_800C1C84[0] |= 0x40;
        }
    } else {
        D_800C1C84[0] = 0x6F;
    }
    if (D_800C1C84[0] == 0x6F) {
        r->f08 = 2;
        return;
    }
    r->f0D = 0;
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f0B = 0;
}

extern u32 St14_lake_message_phases[];

/* Runs the state handler of a stage record: calls the function that the table St14_lake_message_phases holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St14_dispatch_lake_message_phase(StgRec *obj) {
    PS1_FN(StgFn, St14_lake_message_phases[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x24-byte actor pool at Pool_classC0_records: one call of Pool_defer_classC0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St14_defer_record_24_free_2DAC(StgRec *rec) {
    Pool_defer_classC0_free((u8 *)rec);
}

extern u32 St14_lake_message_tests[];
typedef s32 Stg14CheckFn(StgRec *);

/* When the halfword at D_800C1C84 == 0x6F: f08 = 2 and return. Otherwise f0C = -1, pos.x =
 * Player_work_pos[0] >> 9 and pos.z = D_800B51C8[0] >> 9 (signed shifts of the s16 values). Then for
 * i = 0..6: f0C = i; when St14_lake_message_tests[i](rec) != 0 and mask (1 << f0C) is clear in that halfword
 * at D_800C1C84: f09 = 1, state = 0 and return. */
void Stg_select_lake_area_message(StgRec *rec) {
    s8 i = 0; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */

    if (D_800C1C84[0] == 0x6F) {
        rec->f08 = 2;
        return;
    }
    rec->f0C = -1;
    ((StgMove *)rec)->pos.x = (s32)((u32)(u16)Player_work_pos[0] << 16) >> 25;
    ((StgMove *)rec)->pos.z = (s32)((u32)(u16)D_800B51C8[0] << 16) >> 25;
    for (; i < 7; i++) {
        rec->f0C = i;
        if (PS1_FN(Stg14CheckFn, St14_lake_message_tests[i])(rec) != 0 && ((D_800C1C84[0] >> rec->f0C) & 1) == 0) {
            rec->f09 = 1;
            rec->state = 0;
            return;
        }
    }
}

extern u32 D_80098A58;
extern u8 St14_message_cell_message_ids[];
extern u8 St14_message_cell_boxes[];
s32 St14_test_message_cell_box(void *, u8 *);

/* Switch on state, with pl = Player_work. Case 0: when D_80098A58 has no mask 0x08000000: pos.x =
 * pl->pos.x >> 9 and pos.z = pl->pos.z >> 9 (signed shifts of the s16 values); then when f0D == 1,
 * f0D = 0 and state += 1; else when St14_test_message_cell_box(rec, &St14_message_cell_boxes[(s8)f0C * 5]) != 0, state += 1;
 * else f09 = 0, state = 0. Case 1: Moji_start_stage_message(4, St14_message_cell_message_ids[f0C]); when (0x48 >> f0C) & 1,
 * pl->fBD |= 0x40; the halfword at D_800C1C84 |= 1 << f0C; state += 1. Case 2: when D_80098A58 has
 * no mask 0x800000: when (0x48 >> f0C) & 1, pl->fBD &= 0xBF; then f09 = 0, state = 0. */
void St14_step_cell_message(StgRec *rec) {
    s32 st = rec->state;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (st) {
    case 0:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgMove *)rec)->pos.x = (s32)((u32)(u16)pl->pos.x << 16) >> 25;
            ((StgMove *)rec)->pos.z = (s32)((u32)(u16)pl->pos.z << 16) >> 25;
            if (rec->f0D == 1) {
                rec->f0D = 0;
                rec->state = rec->state + 1;
            } else if (St14_test_message_cell_box(rec, &St14_message_cell_boxes[rec->f0C * 5]) != 0) {
                rec->state = rec->state + 1;
            } else {
                rec->f09 = 0;
                rec->state = 0;
            }
        }
        break;
    case 1:
        Moji_start_stage_message(4, St14_message_cell_message_ids[rec->f0C]);
        if ((0x48 >> rec->f0C) & 1) {
            pl->fBD |= 0x40;
        }
        D_800C1C84[0] |= (u32)st << rec->f0C;
        rec->state = rec->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            if ((0x48 >> rec->f0C) & 1) {
                pl->fBD &= 0xBF;
            }
            rec->f09 = 0;
            rec->state = 0;
        }
        break;
    }
}

/* The record's cell as the test reads it (PS1-layout): the position halfwords as unsigned values. */
typedef struct {
    u8 pad00[0x14];
    u16 x;      /* 0x14 */
    u8 pad16[2];
    u16 z;      /* 0x18 */
} StgCellObj;
PS1_LAYOUT(StgCellObj, 0x1A);

/* A 5-byte row of the table St14_message_cell_boxes: the box in cells and the entry point it is for (-1: any). */
typedef struct {
    u8 x0, z0, w, h;
    s8 entry;
} StgCellBox;
PS1_LAYOUT(StgCellBox, 5);

/* Tests the message row against the actor's X/Z cell and the current
 * entry. A row with entry -1 applies to any entry. */
s32 St14_test_message_cell_box(void *record, u8 *row) {
    StgCellObj *cell = (StgCellObj *)record;
    StgCellBox *box = (StgCellBox *)row;

    if ((u16)((s8)cell->x - (s8)box->x0) < box->w) { /* the (s8) byte differences and the (u16) wrap are the original's: without the (u16) 15 differing lines, 140 -> 124 B; without either (s8) 16 or 7 lines, 140 -> 132 B */
        if ((u16)((s8)cell->z - (s8)box->z0) < box->h) { /* as above: without the (u16) 12 lines, 140 -> 120 B; without either (s8) 13 or 4 lines, 140 -> 132 B */
            s32 entry = box->entry;

            if (entry == D_800C1B61[0] || entry == -1) {
                return 1;
            }
        }
    }
    return 0;
}

/* Tests the cell box for the message row selected by the actor. */
s32 St14_test_message_cell(StgRec *actor) {
    s32 row_index = actor->f0C;
    return St14_test_message_cell_box(actor, &St14_message_cell_boxes[row_index * 5]) != 0;
}

/* Sets scene flag 0x5E on a cell-box hit when flag 0x41 is set.
 * The return value records whether the flag was set. */
s32 St14_test_message_cell_set_flag_5E(StgRec *actor) {
    if (St14_test_message_cell_box(actor, &St14_message_cell_boxes[actor->f0C * 5]) != 0) {
        if (Sce_flag_test(0x41) != 0) {
            Sce_flag_set(0x5E);
            return 1;
        }
    }
    return 0;
}

/* Sets scene flag 0x5D and returns 1 on a cell-box hit. */
s32 St14_test_message_cell_set_flag_5D(StgRec *actor) {
    s32 matched;
    s32 row_index = actor->f0C;

    if (St14_test_message_cell_box(actor, &St14_message_cell_boxes[row_index * 5]) != 0) {
        Sce_flag_set(0x5DU);
        matched = 1;
    } else {
        matched = 0;
    }
    return matched;
}

/* Sets scene flag 0x6E and returns 1 on a cell-box hit. */
s32 St14_test_message_cell_set_flag_6E(StgRec *actor) {
    s32 matched;
    s32 row_index = actor->f0C;

    if (St14_test_message_cell_box(actor, &St14_message_cell_boxes[row_index * 5]) != 0) {
        Sce_flag_set(0x6EU);
        matched = 1;
    } else {
        matched = 0;
    }
    return matched;
}

/* Returns 1 when St14_test_message_cell_box(rec, &St14_message_cell_boxes[f0C * 5]) != 0 and Sce_flag_test(0x521) == 0;
 * otherwise 0. */
s32 St14_test_message_cell_flag_521_clear(StgRec *rec) {
    if (St14_test_message_cell_box(rec, &St14_message_cell_boxes[rec->f0C * 5]) != 0) {
        if (Sce_flag_test(0x521) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Sets the message bypass byte when any of scene flags 0x531 through 0x533 is set. */
s32 Stg_check_lake_message_bypass(StgRec *actor) {
    if ((Sce_flag_test(0x531U) != 0) || (Sce_flag_test(0x532U) != 0) || (Sce_flag_test(0x533U) != 0)) {
        actor->f0D = 1;
        return 1;
    }
    return 0;
}

/* Returns 1 when scene flag 0x529 is set and the scene record's first byte is zero.
 * Used as a record callback; it reads no fields from the supplied record. */
s32 Stg_test_flag529_scene_zero(StgRec *rec) {
    s32 flag = Sce_flag_test(0x529);

    if (flag != 0) {
        if (D_800C4C48[0] == 0) {
            return 1;
        }
    }
    return 0;
}

/* Returns 1. */
s32 func_80113330(void) {
    return 1;
}

u8 *Pool_take_classE0_object_at(s32 slot_index);
/* For i = 0x1F down to 0: p = Pool_take_classE0_object_at(i); at the first p != NULL, the byte p[0] = 1, p[2] =
 * 0 and the loop stops. Always, last: Pool_defer_classC0_free(hdr). */
void Stg_take_top_classE0_slot_and_free(ObjHdr *hdr) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = Pool_take_classE0_object_at(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    Pool_defer_classC0_free((u8 *)hdr);
}
