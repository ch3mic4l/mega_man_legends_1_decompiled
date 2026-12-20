#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void St0a_woods_boss_release(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St0a_pool_20_handler_rows[];
extern u8 St0a_pool_40_handler_rows[];
extern u8 St0a_pool_60_handlers[];
extern u8 St0a_effect_kind_handlers[];
extern u8 St0a_pool_C0_handlers[];
extern u8 St0a_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 St0a_area_lock_ids;
extern s32 St0a_area_lock_flag_rows;
extern s8 D_800C1B62[];
void St0a_setup_area_locks(void);
extern s8 D_800C1B61[];
extern u32 St0a_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St0a_idle_area_row_0(StgRec *arg0);
void Scene_spawn_list(void *);
s32 Sce_flag_test(u32 arg0);
void Scene_update_paired_slot_flags(s32 arg0, s32 arg1, s32 arg2);
u8 *Pool_take_classC0_object(void);
extern u8 St0a_area_1_entry_0_spawn_list[];
void St0a_step_woods_entry_flags(StgRec *arg0);
void St0a_idle_area_row_2(StgRec *arg0);
void St0a_idle_area_row_3(StgRec *arg0);
void St0a_idle_area_row_4(StgRec *arg0);
void St0a_idle_area_row_5(StgRec *arg0);
extern u8 St0a_areas_6_to_7_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF4_0(StgRec *arg0);
extern u8 St0a_area_8_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF8_0(StgRec *arg0);
extern u8 St0a_area_9_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AFC_0(StgRec *arg0);
extern u8 St0a_area_10_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4B00_0(StgRec *arg0);
extern u32 St0a_cd_0A_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
extern u32 D_800BC7F0;
extern u8 St0a_cd_0A_scene_after_load_camera_commands[];
extern u8 St0a_cd_0A_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_0A(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Sound_queue_command(u16, s32, s32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Camera_reset_behind_player(void);
void Actor_work_clear(u8 *);
s32 Stg_spawn_woods_boss(void);
void Pool_defer_class40_free(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 Player_work_kind;
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B51B9;
extern s8 D_800B55F8;
extern u32 D_80098A58;
void Stg_finish_woods_entry_scene(StgRec *arg0);
void St0a_idle_placement_cue_0(StgRec *arg0);
void St0a_idle_placement_cue_1(StgRec *arg0);
void St0a_idle_placement_cue_2(StgRec *arg0);
void St0a_cue_place_actor_xz_heading_500(StgRec *arg0);
void St0a_cue_place_actor_xz_1A00_heading_500(StgRec *arg0);
void St0a_cue_place_actor_heading_900(StgRec *arg0);
void St0a_idle_placement_cue_6(StgRec *arg0);
void St0a_idle_placement_cue_7(StgRec *arg0);
extern u32 St0a_cd_09_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void Hud_rows_clear(void);
extern u8 St0a_cd_09_scene_after_load_camera_commands[];
extern u8 St0a_cd_09_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_09(StgRec *arg0);
void Pool_apply_flags(s32 a, s32 b);
void Screen_fx_stop(s32 arg0);
void Moji_stop_slot(s32);
void St0a_step_woods_scene_player_restore(StgRec *arg0);
extern s16 Fade_timer;
void St0a_clear_woods_scene_skip_hold(StgRec *arg0);
u8 *Scene_spawn_record(u8 *arg0);
void Pool_defer_classE0_free(u8 *rec);
extern u8 St0a_cd_09_scene_replacement_spawn_records[];
typedef struct {
    u8 pad0[0x6];
    u8 cue_step;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);
void St0a_cue_free_scene_actors_spawn_three(StgRec *arg0);
void St0a_step_scene_player_mode_30_cue(StgRec *arg0);
void St0a_cue_message_28_then_player_mode_81(StgRec *arg0);
typedef void StgU8Fn(u8 *);
extern u32 St0a_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *arg0);
void Stg_actor_shadow_release(u8 *arg0);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void St0a_set_woods_actor_anim_9_move_on_scene_5(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_woods_scene_actor_mode_handlers[];
/* The state handlers of St0a_woods_scene_actor_mode_handlers and St0a_woods_partner_mode_handlers take the record, a byte block (the handlers' owner_bytes[7]) and a halfword counter
 * array (the handlers' *counters and counters[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);
void St0a_step_woods_scene_actor_mode(StgRec *arg0, u8 *arg1, s16 *arg2);
void St0a_set_woods_actor_anim_10_wait_scene_4(StgRec *arg0, u8 *arg1, s16 *arg2);
/* Turns on the first approach, then climbs in two timed steps. Snaps to the two
 * landing heights and advances the actor state when the second landing ends. */
void Stg_step_woods_actor_climb(StgRec *actor, u8 *unused, s16 *counters) {
    switch (actor->f09) {
    case 0:
        actor->anim_id = 2;
        counters[0] = 0;
        actor->f09++;
        /* fallthrough */
    case 1:
        if (counters[0] < 6) {
            actor->f56 += 0x20;
            counters[0]++;
        } else {
            actor->f09++;
        }
        Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
        return;
    case 2:
        actor->anim_id = 7;
        counters[0] = 0;
        actor->f09++;
        /* fallthrough */
    case 3:
        if (counters[0] < 8) {
            Actor_move_by_heading((u8 *)actor, 0x30, 0x40, 0);
            counters[0]++;
            return;
        }
        actor->f09++;
        return;
    case 4:
        actor->anim_id = 8;
        actor->pos.y = -0x34;
        actor->f20 = 0xFFCC0000;
        if (actor->fA7 == -1) {
            actor->f09++;
        }
        return;
    case 5:
        actor->anim_id = 2;
        counters[0] = 0;
        actor->f09++;
        /* fallthrough */
    case 6:
        if (counters[0] < 0x14) {
            Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
            counters[0]++;
            return;
        }
        actor->f09++;
        return;
    case 7:
        actor->anim_id = 7;
        counters[0] = 0;
        actor->f09++;
        /* fallthrough */
    case 8:
        if (counters[0] == 5) {
            counters[1] = 1;
        }
        if (counters[0] < 0xD) {
            Actor_move_by_heading((u8 *)actor, 0x30, 0x40, 0);
            counters[0]++;
            return;
        }
        actor->f09++;
        return;
    case 9:
        actor->anim_id = 8;
        actor->pos.y = -1;
        actor->f20 = 0xFFFF0000;
        if (actor->fA7 == -1) {
            actor->f09 = 0;
            actor->f08++;
        }
        /* fallthrough */
    default:
        return;
    }
}


/* Moves straight for twelve updates, then turns while advancing for six.
 * Signals the owner and advances the actor state after the turn. */
void Stg_step_woods_actor_approach_and_turn(StgRec *actor, u8 *owner_bytes, s16 *counters) {
    switch (actor->f09) {
    case 0:
        actor->anim_id = 2;
        *counters = 0;
        actor->f09++;
        /* fallthrough */
    case 1:
        if (*counters < 0xC) {
            Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
            *counters = (u16) *counters + 1;
            return;
        }
        actor->f09++;
        return;
    case 2:
        actor->anim_id = 1;
        *counters = 0;
        actor->f09++;
        /* fallthrough */
    case 3:
        if (*counters < 6) {
            actor->f56 = actor->f56 - 0x80;
            Actor_move_by_heading((u8 *)actor, 0x40, 0, 0);
            *counters = (u16) *counters + 1;
            return;
        }
        owner_bytes[7] = 1; /* PS1-layout: owner byte block +7 */
        *counters = 0;
        actor->f09 = 0;
        actor->f08++;
        return;
    }
}

/* The byte at 0x110 of the record (PS1-layout; StgRec's padding there has no field yet). */
typedef struct {
    u8 pad0[0x110];
    u8 f110;
} StgRecF110;
STATIC_ASSERT(sizeof(StgRecF110) == 0x111, stgrecf110_size);

/* State handler, switch on f09. Phase 0: fAC = 0x12, the byte at +0x110 = 8, f09++, falling into
 * phase 1, which increments *counters while it is below 0x39 and then sets f09 = 0 and f08++. */
void St0a_step_woods_actor_timed_pause(StgRec *r, u8 *unused, s16 *counters) {
    switch (r->f09) {
    case 0:
        r->anim_id = 0x12;
        ((StgRecF110 *)r)->f110 = 8;
        r->f09++;
        /* fallthrough */
    case 1:
        if (*counters < 0x39) {
            (*counters)++;
            return;
        }
        r->f09 = 0;
        r->f08++;
        return;
    }
}


/* Turns through three backward steps and signals the owner.
 * Keeps backing away until the owner acknowledges the handoff. */
void St0a_step_woods_actor_backstep_handoff(StgRec *actor, u8 *owner_bytes, s16 *counters) {
    switch (actor->f09) {
    case 0:
        *counters = 0;
        actor->anim_id = 0x13;
        actor->f09++;
        /* fallthrough */
    case 1:
        if (*counters < 3) {
            actor->f56 += 0xC0;
            Actor_move_by_heading((u8 *)actor, -0x30, 0, 0);
            (*counters)++;
            return;
        }
        owner_bytes[7] = 2; /* PS1-layout: owner byte block +7 */
        actor->f09++;
        return;
    case 2:
        if (owner_bytes[7] == 3) { /* PS1-layout: owner byte block +7 */
            actor->f09 = 0;
            actor->f08++;
            return;
        }
        Actor_move_by_heading((u8 *)actor, -0x37, 0, 0);
        return;
    }
}

/* Backs away, turns, and steps down when the descent animation reaches its cue.
 * Clears counters[1] so the dispatcher skips its draw, then walks away into pose 0x16. */
void Stg_step_woods_actor_retreat(StgRec *actor, u8 *unused, s16 *counters) {
    switch (actor->f09) {
    case 0:
        *counters = 0;
        actor->anim_id = 1;
        actor->f09++;
        /* fallthrough */
    case 1:
        if (*counters < 0xF) {
            Actor_move_by_heading((u8 *)actor, -0x30, 0, -0x30);
            *counters += 1;
            return;
        }
        *counters = 0;
        actor->f09++;
        return;
    case 2:
        if (*counters < 0xC) {
            actor->f56 -= 0x80;
            *counters += 1;
            return;
        }
        *counters = 0;
        actor->f110 = 6;
        actor->f09++;
        return;
    case 3:
        if (*counters < 4) {
            Actor_move_by_heading((u8 *)actor, 0x40, 0, 0);
            *counters += 1;
            return;
        }
        actor->f09++;
        return;
    case 4:
        *counters = 0;
        actor->anim_id = 0x15;
        actor->f09++;
        return;
    case 5:
        if (actor->fA4 == 0x12) {
            counters[1] = 0;
        }
        if (actor->fA4 >= 0xA && actor->fA4 < 0x1B) {
            Actor_move_by_heading((u8 *)actor, 0x30, -0x30, 0);
        } else if (actor->fA4 == 0x1B) {
            actor->pos.y = -0x34;
            actor->f20 = 0xFFCC0000;
        }
        if (actor->fA7 != -1) {
            return;
        }
        actor->f09++;
        return;
    case 6:
        *counters = 0;
        actor->anim_id = 1;
        actor->f09++;
        /* fallthrough */
    case 7:
        if (*counters < 0x20) {
            actor->f56 -= 0x20;
            Actor_move_by_heading((u8 *)actor, 0x38, 0, 0);
            *counters += 1;
            return;
        }
        actor->f09++;
        return;
    case 8:
        *counters = 0;
        actor->anim_id = 1;
        actor->f09++;
        /* fallthrough */
    case 9:
        if (*counters < 4) {
            actor->f56 -= 0x100;
            *counters += 1;
            return;
        }
        actor->f09++;
        return;
    case 10:
        actor->anim_id = 0x16;
        return;
    default:
        return;
    }
}

extern u32 St0a_woods_partner_mode_handlers[];

/* Entry St0a_woods_scene_actor_subtype_handlers[3]: runs the woods partner's f08 mode from St0a_woods_partner_mode_handlers (the climb, turn-away and descent steps) with
 * the owner bytes and counters, then queues its shadow (Shadow_queue_actor(rec, 0x28, 0x200, 0)) when counters[1] is nonzero.
 * Same family as St0a_step_woods_scene_actor_mode (entry 2). */
void St0a_step_woods_partner_mode(StgRec *r, u8 *owner_bytes, s16 *counters) {
    PS1_FN(StgFn3, St0a_woods_partner_mode_handlers[r->f08])(r, owner_bytes, counters);
    if (counters[1] != 0) {
        Shadow_queue_actor((u8 *)r, 0x28, 0x200, 0);
    }
}

typedef struct {
    u8 pad0[6];
    u8 f6;          /* 0x06 */
} StgInputRec;
PS1_LAYOUT(StgInputRec, 0x7);

typedef struct {
    s16 f0;         /* 0x00 */
    s16 shadow_on;         /* 0x02 */
} StgTimerHead;
PS1_LAYOUT(StgTimerHead, 0x4);

/* State handler, switch on f09. Phase 0: f00 |= 2, Table_lookup_entry_stage(rec, NULL), f158 = 0x02000200,
 * the word at +0x15C = 0x200, f15E = 0x4210, fAC = 9, fAD = 0xFF, f78 = 0, f110 = 7, the
 * halfword counters[1] = 0, f09++. Phase 1: f56 += 0x80 and f09++ when the byte owner_bytes[6] == 3.
 * Phase 2: f56 += 0x80; when (f56 & 0xFFF) > 0xC00 sets f56 = 0xC00 and f09++. Phase 3: when
 * owner_bytes[6] == 4, f09 = 0 and f08++. */
void Stg_step_woods_actor_turn_entry(StgRec *r, u8 *owner_bytes, s16 *counters) {
    switch (r->f09) {
    case 0:
        r->f00 |= 2;
        Table_lookup_entry_stage((u8 *)r, NULL);
        r->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
        r->f15E = 0x4210;
        r->anim_id = 9;
        r->prev_anim_id = 0xFF;
        r->f78 = 0;
        r->f110 = 7;
        ((StgTimerHead *)counters)->shadow_on = 0;
        r->f09++;
        break;
    case 1:
        r->f56 += 0x80;
        /* ((StgInputRec *)owner_bytes)->f6 is read again in case 3, not cached in a local: caching it changes 12 lines and shrinks the function from 336 to 332 bytes. */
        if (((StgInputRec *)owner_bytes)->f6 == 3) {
            r->f09++;
        }
        break;
    case 2:
        r->f56 += 0x80;
        if ((r->f56 & 0xFFF) > 0xC00) {
            r->f56 = 0xC00;
            r->f09++;
        }
        break;
    case 3:
        if (((StgInputRec *)owner_bytes)->f6 == 4) {
            r->f09 = 0;
            r->f08++;
        }
        break;
    }
}

/* Moves straight on the first approach and turns on the second. Climbs to each
 * landing height and advances the actor state after the second landing. */
void Stg_step_woods_partner_climb(StgRec *actor, u8 *unused, s16 *counters) {
    switch (actor->f09) {
    case 0:
        counters[0] = 0;
        actor->anim_id = 9;
        actor->f09++;
        /* fallthrough */
    case 1:
        if (counters[0] < 0xC) {
            counters[0]++;
        } else {
            actor->f09++;
        }
        Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
        return;
    case 2:
        actor->anim_id = 7;
        counters[0] = 0;
        actor->f09++;
        /* fallthrough */
    case 3:
        if (counters[0] < 8) {
            Actor_move_by_heading((u8 *)actor, 0x30, 0x40, 0);
            counters[0]++;
            return;
        }
        actor->f09++;
        return;
    case 4:
        actor->anim_id = 8;
        actor->pos.y = -0x34;
        actor->f20 = 0xFFCC0000;
        if (actor->fA7 == -1) {
            actor->f09++;
        }
        return;
    case 5:
        actor->anim_id = 9;
        counters[0] = 0;
        actor->f09++;
        /* fallthrough */
    case 6:
        if (counters[0] < 0x18) {
            actor->f56 += 8;
            counters[0]++;
        } else {
            actor->f09++;
        }
        Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
        return;
    case 7:
        actor->anim_id = 7;
        counters[0] = 0;
        actor->f09++;
        /* fallthrough */
    case 8:
        if (counters[0] == 5) {
            counters[1] = 1;
        }
        if (counters[0] < 0xD) {
            Actor_move_by_heading((u8 *)actor, 0x30, 0x40, 0);
            counters[0]++;
            return;
        }
        actor->f09++;
        return;
    case 9:
        actor->anim_id = 8;
        actor->pos.y = -1;
        actor->f20 = 0xFFFF0000;
        if (actor->fA7 == -1) {
            actor->f09 = 0;
            actor->f08++;
        }
        /* fallthrough */
    default:
        return;
    }
}

/* Approaches, pauses for 50 frames, and waits for the pose to finish.
 * Turns and walks to the next scripted position. */
void Stg_step_woods_partner_turn_away(StgRec *actor, u8 *unused, s16 *counters) {
    s16 pause_frames;
    s16 walk_frames; /* kept s16: as s32 formlint gives 14 differing lines (460 -> 456 B) */

    switch (actor->f09) {
    case 0:
        actor->anim_id = 9;
        *counters = 0;
        actor->f09++;
        /* fallthrough */
    case 1:
        if (*counters < 4) {
            actor->f56 += 8;
            *counters = *counters + 1;
        } else {
            actor->f09++;
        }
        Actor_move_by_heading((u8 *)actor, 0x80, 0, 0);
        return;
    case 2:
        actor->anim_id = 5;
        *counters = 0;
        actor->f09++;
        return;
    case 3:
        if (actor->fA7 != -1) {
            Actor_move_by_heading((u8 *)actor, 0x40, 0, 0);
            return;
        }
        actor->f09++;
        return;
    case 4:
        pause_frames = *counters;
        if (pause_frames < 0x32) {
            *counters = pause_frames + 1;
            return;
        }
        actor->f09++;
        return;
    case 5:
        actor->anim_id = 0x23;
        actor->f110 = 8;
        *counters = 0;
        actor->f09++;
        return;
    case 6:
        if (actor->fA7 != -1) {
            return;
        }
        actor->f09++;
        return;
    case 7:
        actor->anim_id = 0x14;
        *counters = 0;
        actor->f09++;
        /* fallthrough */
    case 8:
        if (*counters < 0x10) {
            actor->f56 += 0x72;
            *counters = *counters + 1;
            return;
        }
        *counters = 0;
        actor->f09++;
        return;
    case 9:
        walk_frames = *counters;
        if (walk_frames < 0x2E) {
            *counters = walk_frames + 1;
        } else {
            actor->f09 = 0;
            actor->f08++;
        }
        Actor_move_by_heading((u8 *)actor, 0x30, 0, 0);
        return;
    default:
        return;
    }
}

/* Steps down on the animation cue and clears counters[1] so the dispatcher skips
 * its draw. Turns and walks to the final facing direction and pose. */
void Stg_step_woods_partner_descent(StgRec *actor, u8 *unused, s16 *counters) {
    switch (actor->f09) {
    case 0:
        *counters = 0;
        actor->anim_id = 0x15;
        actor->f09++;
        return;
    case 1:
        if (actor->fA4 == 0x12) {
            counters[1] = 0;
        }
        if (actor->fA4 >= 0xA && actor->fA4 < 0x1B) {
            Actor_move_by_heading((u8 *)actor, 0x30, -0x30, 0);
        } else if (actor->fA4 == 0x1B) {
            actor->pos.y = -0x34;
            actor->f20 = 0xFFCC0000;
        }
        if (actor->fA7 == -1) {
            actor->f09++;
        }
        return;
    case 2:
        actor->anim_id = 0x14;
        *counters = 0;
        actor->f09++;
        /* fallthrough */
    case 3:
        if (*counters < 0x10) {
            *counters = *counters + 1;
        } else {
            *counters = 0;
            actor->f09++;
        }
        actor->f56 -= 0x38;
        Actor_move_by_heading((u8 *)actor, 0x10, 0, 0);
        return;
    case 4:
        if (*counters < 0xA) {
            *counters = *counters + 1;
        } else {
            *counters = 0;
            actor->f09++;
        }
        Actor_move_by_heading((u8 *)actor, 0x40, 0, 0);
        return;
    case 5:
        actor->f56 = 0xC00;
        actor->anim_id = 0x17;
        return;
    default:
        return;
    }
}

extern u32 St0a_servbot_handlers[];

/* Calls the function held in St0a_servbot_handlers[f08] with the record, then sets f33C = 0. */
void St0a_servbot_obj_call(ObjHdr *header) {
    StgRec *r = (StgRec *)header;

    PS1_FN(StgU8Fn, St0a_servbot_handlers[r->f08])((u8 *)r);
    r->f33C = 0;
}

void Chase_init(u8 *, u8, u32);
u8 *Nearobj_lookup_id(s32 id);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void St0a_servbot_run(u8 *);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St0a_servbot_collision_bounds[];

/* The area at 0x35C of this object's record as St0a_servbot_init fills it (PS1-layout: the bytes of StgRec's f35C..f362, f364, f366 and f368/f36A):
 * a position copied whole, two halfwords and the address of a record found by Nearobj_lookup_id. */
typedef struct {
    StgPos pos;     /* 0x00 (StgRec 0x35C) */
    s16 bomb_lo;         /* 0x08 (StgRec f364) */
    s16 bomb_hi;         /* 0x0A (StgRec f366) */
    u32 link;       /* 0x0C (StgRec 0x368) */
} St0aTail35C;
PS1_LAYOUT(St0aTail35C, 0x10);

/* Init of a stage object (not known): mask 0x02 of f00, Table_lookup_entry_stage, the scale words, colour and f328 = 0xE, Chase_init on
 * +0x34C, pos copied to +0x35C, the record Nearobj_lookup_id(f0C) at +0x368, f6E/fB0/fB2 from byte 0x28 of its kind row, f78 = St0a_servbot_collision_bounds,
 * mode 1 with f09 = 2, the work fields cleared; then animation 0 and St0a_servbot_run. */
void St0a_servbot_init(u8 *hdr) {
    StgRec *rec = (StgRec *)hdr;
    s32 entry28;
    St0aTail35C *tail = (St0aTail35C *)((u8 *)rec + 0x35C); /* PS1-layout */

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f328 = 0xE;
    STG_SET_HALF_PAIR(rec->f32C, rec->f32E, 0, 0);
    STG_SET_HALF_PAIR(rec->f330, rec->f332, 0, 0);
    rec->f33C = 0;
    rec->f340 = 0;
    Chase_init((u8 *)&rec->sub.f4, 0, -0x60U);
    tail->pos = rec->pos;
    STG_SET_HALF_PAIR(tail->bomb_lo, tail->bomb_hi, 0, 0);
    tail->link = PS1_A(Nearobj_lookup_id(rec->f0C));
    entry28 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0x28]; /* PS1-layout */
    rec->f78 = PS1_A(St0a_servbot_collision_bounds);
    rec->f08 = 1;
    rec->f10 = 0;
    rec->f09 = 2;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    rec->f6E = entry28;
    rec->fB0 = entry28;
    rec->fB2 = entry28;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St0a_servbot_run((u8 *)rec);
}

#include "nearobj.h"
#include "actoranim.h"
s32 Chase_step_toward_player(void *, u8 *);
s32 St0a_servbot_damage_take(u8 *);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St0a_servbot_run_states[];

/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout): remembers the animation (+0xAC into +0xAD), copies the motion block
 * (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at +0x32A, follows Chase_step_toward_player on +0x34C into group flag 0x10, runs
 * St0a_servbot_damage_take with group flag 4, the state handler (row St0a_servbot_run_states), and with group flag 1 (state done) state 0 stays 0 and states 1 and 2 free the record
 * (Pool_defer_class20_free); then +0xA = 0 and the flag clears. Counts the halfword +0x332 down, restarts the animation (Actor_anim_select_yaw_pose) if it changed or else steps it
 * (Actor_anim_tick_b), runs Shadow_queue_actor with 0x30 and 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 2, copies the position to +0x334
 * and starts the effect Nearobj_append_single on it. */
void St0a_servbot_run(u8 *record_bytes) {
    u8 *s;

    ((StgRec *)record_bytes)->prev_anim_id = ((StgRec *)record_bytes)->anim_id;
    ((StgMove *)record_bytes)->pos2 = ((StgMove *)record_bytes)->pos;
    ((StgMove *)record_bytes)->fix2 = ((StgMove *)record_bytes)->fix;
    ((StgMove *)record_bytes)->rot2 = ((StgMove *)record_bytes)->rot;
    ((StgRec *)record_bytes)->f15E = 0x4210;
    s = (u8 *)record_bytes + 0x328; /* PS1-layout */
    ((StgRec *)record_bytes)->f32A = rand();
    if (Chase_step_toward_player((u8 *)record_bytes + 0x34C, (u8 *)record_bytes) != 0) { /* PS1-layout */
        *(u16 *)s = *(u16 *)s | 0x10;
    } else {
        *(u16 *)s = *(u16 *)s & 0xFFEF;
    }
    if (*(u16 *)s & 4) {
        St0a_servbot_damage_take((u8 *)record_bytes);
    }
    PS1_FN(StgFn, St0a_servbot_run_states[((StgRec *)record_bytes)->f09])((StgRec *)record_bytes);
    if (*(u16 *)s & 1) {
        switch (((StgRec *)record_bytes)->f09) {
        case 0:
            ((StgRec *)record_bytes)->f09 = 0;
            break;
        case 1:
        case 2:
            Pool_defer_class20_free((u8 *)record_bytes);
            break;
        }
        ((StgStateHw *)record_bytes)->state_f0B = 0; /* PS1-layout */
        *(u16 *)s = *(u16 *)s & 0xFFFE;
    }
    if (*(s16 *)(s + 0xA) != 0) { /* PS1-layout */
        *(u16 *)(s + 0xA) -= 1; /* PS1-layout */
    }
    if (((StgRec *)record_bytes)->prev_anim_id != *(u8 *)&((StgRec *)record_bytes)->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)record_bytes, *(u8 *)&((StgRec *)record_bytes)->anim_id, 0);
    } else {
        Actor_anim_tick_b(record_bytes);
    }
    if (((StgRec *)record_bytes)->f00 & 2) {
        Shadow_queue_actor((u8 *)record_bytes, 0x30, 0x200, 0);
    }
    if ((((StgRec *)record_bytes)->f00 & 1) && (*(u16 *)s & 2)) {
        *(P8 *)(s + 0xC) = *(P8 *)((u8 *)record_bytes + 0x14); /* PS1-layout */
        *(u16 *)(s + 0xE) -= 0x28; /* PS1-layout */
        Nearobj_append_single(s + 0xC /* PS1-layout */, 0x28, 0, 0x8000, ((StgRec *)record_bytes)->f01, s + 0x14 /* PS1-layout */, 0x04000000, 0x800000, 0); /* PS1-layout */
    }
}


/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0a_defer_record_3C0_free_43B8(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family: ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC(StgRec *r) {
    if (r->state == 0) {
        r->state++;
        r->anim_id = 0;
    }
}

#include "stgqueue.h"
#include "playerpos.h"
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the object record of Pool_take_class60_actor goes to the group's +0x3C, +0x364 of the record):
 * phase 0 sets +0xAC = 9, the group's +0x4 = 0xA and +0x6 = 0 and starts the object (byte +0 = 1, +2 = 6, +3 = 0x81, +8 = 4; group flag 0x20 when there is one) and falls
 * into phase 1, which counts +0x4 down (below 0: next phase), counts +0x6 up, moves the record (Actor_move_by_heading 0xC0) and gives the object the record's words +0x1C..+0x28
 * with the height +0x16 less 0x64 as its +0x20 (<< 16) and Math_round_fixed_to_s16 on its +0x1C / +0x14. Phase 2 turns +0x56 toward the player (limit 0x80) and, within 0x80
 * of the angle, sets +0xAC = 0x30 and the counter 0xF. Phase 3 counts down; at 0 the object gets +3 = 0x80, +8 = 0, +0x64 = the yaw, +0x9C = 0x20 and +0xA0 = 0xC
 * (group flag 0x20 clears) and the animation goes to 9. Phase 4 turns toward the group's +0x34, done: counter 0xA. Phase 5 counts +0x4 down and +0x6 down and moves the
 * record. Phase 6 sets group flag 1 and byte +0xF bit 1 of the object at the group's +0x40. Plays sound 0xD7 with byte +0xA6. */
/* Walk the Servbot out onto the hull with its bomb and turn toward the player.
 * Wait for the throw timer, release the bomb, then turn back and walk away.
 * Mark the actor and its linked object at the end of the return. */
void Stg_step_servbot_bomb_throw(StgRec *servbot) {
    PL_WORK *player;
    u8 *group;
    s32 turn_delta;
    s32 walk_timer;

    group = (u8 *)servbot + 0x328; /* PS1-layout */
    player = (PL_WORK *)Player_work;
    switch (servbot->state) {
    case 0:
        servbot->anim_id = 9;
        servbot->state++;
        ((StgGrp328 *)group)->f04 = 0xA;
        ((StgGrp328 *)group)->f06 = 0;
        ((StgGrp328 *)group)->f3C = PS1_A(Pool_take_class60_actor());
        if (((StgGrp328 *)group)->f3C != 0) {
            PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f00 = 1;
            PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f02 = 6;
            PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f03 = 0x81;
            PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f08 = 4;
            *(u16 *)group |= 0x20;
        }
        /* fall through */
    case 1:
        *(u16 *)(group + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(group + 4) < 0) { /* PS1-layout */
            servbot->state++;
        }
        *(u16 *)(group + 6) += 1; /* PS1-layout */
        Actor_move_by_heading((u8 *)servbot, 0xC0, 0, 0);
        ((StgMove *)PS1_P(u8, ((StgGrp328 *)group)->f3C))->fix = ((StgMove *)servbot)->fix;
        PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f20 = (u32)(s32)(servbot->pos.y - 0x64) << 16;
        Math_round_fixed_to_s16(((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)group)->f3C))->fix.values, ((StgMotionArr *)PS1_P(u8, ((StgGrp328 *)group)->f3C))->pos.values); /* PS1-layout */
        break;
    case 2:
        turn_delta = Bearing_step_yaw((SVECTOR *)&servbot->pos, (SVECTOR *)&player->pos, servbot->f56, 0x80);
        servbot->f56 = (servbot->f56 + turn_delta) & 0xFFF;
        if ((s16)turn_delta >= 0 ? (s16)turn_delta < 0x80 : -(s16)turn_delta < 0x80) {
            servbot->anim_id = 0x30;
            servbot->state++;
            ((StgGrp328 *)group)->f04 = 0xF;
        }
        break;
    case 3:
        *(u16 *)(group + 4) -= 1; /* PS1-layout */
        if ((s32)((u32)*(u16 *)(group + 4) << 16) == 0) { /* PS1-layout; the shifted halfword: the plain (s16) test compiles to an andi mask instead of the original sll */
            if (*(u16 *)group & 0x20) {
                PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f03 = 0x80;
                PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f08 = 0;
                PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f64 = servbot->f56;
                PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->f9C = 0x20;
                PS1_P(StgRec, ((StgGrp328 *)group)->f3C)->fA0 = 0xC;
                *(u16 *)group &= 0xFFDF;
            }
            servbot->anim_id = 9;
            servbot->state++;
        }
        break;
    case 4:
        turn_delta = Bearing_step_yaw((SVECTOR *)&servbot->pos, (SVECTOR *)(group + 0x34), servbot->f56, 0x80); /* PS1-layout */
        servbot->f56 = (servbot->f56 + turn_delta) & 0xFFF;
        if ((s16)turn_delta == 0) {
            servbot->state++;
            ((StgGrp328 *)group)->f04 = 0xA;
        }
        break;
    case 5:
        *(u16 *)(group + 6) -= 1; /* PS1-layout; first: the original loads +6 before +4 and stores it in the branch delay slot */
        walk_timer = *(u16 *)(group + 4) - 1; /* PS1-layout */
        *(u16 *)(group + 4) = walk_timer; /* PS1-layout */
        if ((s16)walk_timer < 0) {
            servbot->state++;
        }
        Actor_move_by_heading((u8 *)servbot, 0xC0, 0, 0);
        break;
    case 6:
        *(u16 *)group |= 1;
        PS1_P(StgRec, ((StgGrp328 *)group)->f40)->f0F |= 2;
        break;
    }
    if (servbot->fA6 != 0) {
        Sound_queue_command_at(0xD7, &servbot->pos);
    }
}

/* The two object addresses a Servbot record keeps at 0x364 and 0x368 (PS1-layout: a view over the whole record; StgRec has the halfwords
 * f364..f36A there, which other kinds use): the bomb it carries (Pool_take_class60_actor, a StgRec; the same word as StgGrp328 f3C in
 * Stg_step_servbot_bomb_throw) and the record Nearobj_lookup_id found for its f0C (St0aTail35C link, St0a_servbot_init), whose heading it
 * turns from and whose f0F bits it sets. Readers (lw): bomb: Stg_step_servbot_hit_reaction, Stg_step_servbot_bomb_throw (as group f3C);
 * link: Stg_step_servbot_hit_reaction, St0a_servbot_damage_take. */
typedef struct {
    u8 pad0[0x364];
    u32 bomb;       /* 0x364, address of a StgRec (PS1_P) */
    u32 link;       /* 0x368, address of a StgRec (PS1_P) */
} St0aServbotLinks;
PS1_LAYOUT(St0aServbotLinks, 0x36C);

/* Plays the Servbot's hit animations and backs away. If it is still carrying a bomb, delivers
 * it and signals the boss. Signals the end of the hit reaction after retreating. */
void Stg_step_servbot_hit_reaction(StgRec *rec) {
    switch (rec->state) {
    case 0:
        rec->state++;
        rec->anim_id = 0x25;
        rec->f56 = (PS1_P(StgRec, ((St0aServbotLinks *)rec)->link)->f56 + 0x800) & 0xFFF;
        rec->f110 = 7;
        rec->f328 &= ~8;
        rec->f32C = 4;
        Sound_queue_command_at(0xDA, &rec->pos);
        break;
    case 1:
        rec->f32C--;
        if ((s16)rec->f32C < 0) {
            rec->anim_id = 0x26;
            rec->state++;
            /* NEEDED: f328 is re-read here (a cached local: 464 B, 18 lines off) */
            if (rec->f328 & 0x20) {
                PS1_P(StgRec, ((St0aServbotLinks *)rec)->bomb)->f08 = 0;
                PS1_P(StgRec, ((St0aServbotLinks *)rec)->bomb)->f64 = PS1_P(StgRec, ((St0aServbotLinks *)rec)->link)->f56;
                PS1_P(StgRec, ((St0aServbotLinks *)rec)->bomb)->f9C = 0x20;
                PS1_P(StgRec, ((St0aServbotLinks *)rec)->bomb)->fA0 = 4;
            }
        }
        break;
    case 2:
        rec->f32E--;
        if ((s16)rec->f32E < 0) {
            rec->state++;
            if (rec->f328 & 0x20) {
                Pool_defer_class60_free(PS1_P(u8, ((St0aServbotLinks *)rec)->bomb));
                rec->f328 &= 0xFFDF;
                PS1_P(StgRec, ((St0aServbotLinks *)rec)->link)->f0F |= 4;
            }
        }
        Actor_move_by_heading((u8 *)rec, -0xB0, 0, 0);
        break;
    case 3:
        rec->f328 |= 9;
        PS1_P(StgRec, ((St0aServbotLinks *)rec)->link)->f0F |= 2;
        break;
    }
}

/* Reads the word f33C. When its low 24 bits (amt) are nonzero: if mask 0x38000000 is set and
 * f328 has mask 8, f332 += amt; then if f33C has mask 0x20000000 or f332 >= byte 0x29 of the
 * record found through D_80098844[0] at index f02, it plays Sound_queue_command_at(0xA2, &pos), sets f09
 * = 1, the halfword at +0xA = 0, f332 = 0 and f56 = (f56 of the record at the word +0x368, plus
 * 0x800) & 0xFFF; otherwise it plays Sound_queue_command_at(0xA0, &pos). With mask 0x38000000 set but
 * f328 lacking mask 8 it also plays 0xA0, and in both cases f15E = 0x7FFF. With no 0x38000000
 * bits it plays Sound_queue_command_at(0xA3, &pos). Returns 1. */
s32 St0a_servbot_damage_take(u8 *record_bytes) {
    u32 w = ((StgRec *)record_bytes)->f33C;
    u32 amt = w & 0x00FFFFFF;
    u16 face; /* narrow: u32 or s32 here changes 1 line (the 0x56 halfword is kept in a u16) */

    if (amt != 0) {
        if (w & 0x38000000) {
            if (((StgRec *)record_bytes)->f328 & 8) {
                ((StgRec *)record_bytes)->f332 = ((StgRec *)record_bytes)->f332 + amt;
                if ((((StgRec *)record_bytes)->f33C & 0x20000000) || (((StgRec *)record_bytes)->f332 >= PS1_P(u8, PS1_P(u32, D_80098844)[((StgRec *)record_bytes)->f02])[0x29] /* PS1-layout */)) {
                    Sound_queue_command_at(0xA2, &((StgRec *)record_bytes)->pos);
                    face = PS1_P(StgRec, ((St0aServbotLinks *)record_bytes)->link)->f56;
                    ((StgRec *)record_bytes)->f09 = 1;
                    *(u16 *)(record_bytes + 0xA) = 0; /* PS1-layout */
                    ((StgRec *)record_bytes)->f332 = 0;
                    ((StgRec *)record_bytes)->f56 = (face + 0x800) & 0xFFF;
                } else {
                    Sound_queue_command_at(0xA0, &((StgRec *)record_bytes)->pos);
                }
            } else {
                Sound_queue_command_at(0xA0, &((StgRec *)record_bytes)->pos);
            }
            ((StgRec *)record_bytes)->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &((StgRec *)record_bytes)->pos);
        }
    }
    return 1;
}

extern u32 St0a_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St0a_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0a_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 St0a_near_actor_reach_box[];
void Stg_near_actor_step(StgRec *);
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
    actor->f10 = PS1_A(St0a_near_actor_reach_box);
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

u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *arg0);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
s32 Record_height_probe(u8 *arg0);
typedef struct {
    u8 b[8];
} Bytes8;
PS1_LAYOUT(Bytes8, 8);
extern u32 St0a_near_actor_draw_parameters[];
extern u32 St0a_near_actor_mode_handlers[];

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St0a_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St0a_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgMove *move;
    StgSub *sub;
    u32 *shape;

    shape = St0a_near_actor_draw_parameters + actor->f02 * 3;
    sub = &actor->sub;
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        move = (StgMove *)actor;
        actor->prev_anim_id = *(u8 *)&actor->anim_id; /* fAC is a signed byte in StgRec; the original reads it with lbu */
        *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
        move->fix2 = move->fix;
        *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St0a_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = Record_height_probe((u8 *)actor);
            actor->f20 = (u32)actor->pos.y << 16;
        }
        if (actor->prev_anim_id != *(u8 *)&actor->anim_id) {
            Actor_anim_select_yaw_pose((u8 *)actor, *(u8 *)&actor->anim_id, 0);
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

extern u32 St0a_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St0a_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_idle_state_handlers[obj->state])(obj);
}

extern u8 St0a_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC = Stg_near_stand_anim(f02), f350 to a random entry (rand() & 0xF) of the row St0a_idle_wait_delays[f0E
 * & 3], and state++. */
void Stg_idle_wait_start(StgRec *r) {
    u8 *row = St0a_idle_wait_delays[r->f0E & 3];

    r->anim_id = Stg_near_stand_anim(r->f02);
    r->f350 = row[rand() & 0xF];
    r->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Counts f350 down; at 0 it reloads f350 with 0x78 when f02 == 0x49 (else 1), sets fAC =
 * Stg_near_action_anim(f02) and state++. */
void Stg_idle_wait(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        if (r->f02 == 0x49) {
            r->f350 = 0x78;
        } else {
            r->f350 = 1;
        }
        r->anim_id = Stg_near_action_anim(r->f02);
        r->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * Proceeds when f350 is already 0 or counts down to 0; then if fA7 < 0, f02 == 0x49 gives fAC =
 * 9 and state++, any other f02 gives state = 0. */
void Stg_idle_action_end(StgRec *r) {
    if (r->f350 == 0 || --r->f350 == 0) {
        if (r->fA7 < 0) {
            if (r->f02 == 0x49) {
                r->anim_id = 9;
                r->state++;
            } else {
                r->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * Sets state = 0 when fA7 < 0. */
void Stg_idle_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 0;
    }
}

extern u32 St0a_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St0a_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E and f366 to f0E * 8, f44 = Stg_near_move_speed(rec, 1), f46 = 0, f48 = 0 and
 * state++. */
void Stg_near_mode1_begin(StgRec *r) {
    r->f35C = 0;
    r->f35E = r->f366 = r->f0E * 8;
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->state++;
}

extern u8 St0a_near_mode1_delays[][16];
extern u8 St0a_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0a_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s from St0a_near_mode1_action_choices at offset (f0D & 0x30) plus rand() & 0xF. Case 0: fAC =
 * Stg_near_walk_anim(f02), f44 = Stg_near_move_speed(rec, 1). Case 1: fAC = Stg_near_stand_anim(f02) and the row
 * St0a_near_mode1_delays[1]. Other values: when f35E == (s16)f366 s becomes 0xFF, else fAC =
 * Stg_near_walk_anim(f02), f64 = f352 (f352 + 0x800 masked with 0xFFF when f35C is 0) and the row
 * St0a_near_mode1_turn_delays. Then f350 = a random entry of the row (St0a_near_mode1_delays[0] by default), and unless s is
 * 0xFF, state += s + 1. */
void Stg_near_mode1_pick(StgRec *r) {
    StgSubTail *t;
    u8 *row = St0a_near_mode1_delays[0];
    u8 *idx = St0a_near_mode1_action_choices + ((u8)r->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&r->sub;
    switch (s) {
    case 0:
        r->anim_id = Stg_near_walk_anim(r->f02);
        r->vel_x = Stg_near_move_speed(r, 1);
        break;
    case 1:
        r->anim_id = Stg_near_stand_anim(r->f02);
        row = St0a_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        r->anim_id = Stg_near_walk_anim(r->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St0a_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = r->state + 1;

        r->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(rec, f44, 0, 0), then counts f35E down: at 0 f64 = (f0F & 0xF when f35C is
 * nonzero, else f0F >> 4) << 8 and state = 5; otherwise counts f350 down and at 0 sets state =
 * 1; otherwise when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero sets fAC = Stg_near_stand_anim(f02),
 * f350 = 0x3C and state = 9. */
void Stg_near_mode1_walk(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (--r->f35E == 0) {
        /* NEEDED (formlint): reread `r->f0F` x2 cached in a new local of the field's own type: 12 differing lines, size 228 -> 216 B. */
        r->f64 = ((r->f35C != 0) ? ((u8)r->f0F & 0xF) : ((u8)r->f0F >> 4)) << 8;
        r->state = 5;
    } else if (--r->f350 == 0) {
        r->state = 1;
    } else if (Stg_player_in_front_box(r, 0x40, 0x64) != 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->f350 = 0x3C;
        r->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350 (StgRec f350 is s16; the decrement loads it with lhu) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * Turns f56 by delta = Bearing_step_toward_angle(f64, f56, 0x40), masked with 0xFFF. When delta is 0: state
 * = 1, f35C = 1 - f35C and f35E = f366 - f35E. */
void Stg_near_mode1_turn_around(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = 1;
        r->f35C = 1 - r->f35C;
        r->f35E = r->f366 - r->f35E;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * Turns f56 by delta = Bearing_step_toward_angle(f64, f56, 0x40), masked with 0xFFF. When delta is 0: f350 =
 * 0x14, fAC = Stg_near_stand_anim(f02) and state++. */
void Stg_near_mode1_leg_end_turn(StgRec *r) {
    s16 delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);

    if (delta == 0) {
        r->f350 = 0x14;
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->state++;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Counts f350 down; at 0 sets fAC = Stg_near_action_anim(f02), f350 = 0x46 and state++. */
void Stg_near_mode1_action_start(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        r->anim_id = Stg_near_action_anim(r->f02);
        r->f350 = 0x46;
        r->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * Sets fAC = Stg_near_stand_anim(f02) when fA7 < 0 and f02 != 0x49. Counts f350 down; at 0: f02 ==
 * 0x49 gives fAC = 9 and state = 10, else fAC = Stg_near_walk_anim(f02) and state++. In both cases
 * f64 = f352 (f352 + 0x800 masked with 0xFFF when f35C is 0) and f35E = f366. */
void Stg_near_mode1_action_wait(StgRec *r) {
    StgSubTail *t = (StgSubTail *)&r->sub;

    if (r->fA7 < 0 && r->f02 != 0x49) {
        r->anim_id = Stg_near_stand_anim(r->f02);
    }
    if (--t->countdown == 0) {
        if (r->f02 == 0x49) {
            r->anim_id = 9;
            r->state = 10;
        } else {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->state++;
        }
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 12 differing lines, size 232 -> 216 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * Turns f56 by delta = Bearing_step_toward_angle(f64, f56, 0x40), masked with 0xFFF. When delta is 0: state
 * = 1; if f35C is nonzero, pos = f354, fix = pos << 16 on each axis and f56 = f352; then f35C =
 * 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *r) {
    StgMove *m = (StgMove *)r;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
    s16 delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);

    r->f56 = (r->f56 + delta) & 0xFFF;
    if (delta == 0) {
        r->state = 1;
        if (r->f35C != 0) {
            r->pos = r->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            r->f56 = r->f352;
        }
        r->f35C = 1 - r->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * Counts f350 down; at 0: when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, f350 = 0x3C if f35E >=
 * f366 - 5, else fAC = Stg_near_walk_anim(f02), state = 4 and f64 = (f56 + 0x800) & 0xFFF; when it is
 * 0, state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *r) {
    if (--r->f350 == 0) {
        if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            if (r->f35E >= r->f366 - 5) {
                r->f350 = 0x3C;
            } else {
                r->anim_id = Stg_near_walk_anim(r->f02);
                r->state = 4;
                r->f64 = (r->f56 + 0x800) & 0xFFF;
            }
        } else {
            r->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When fA7 < 0: state = 8 and fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 8;
        r->anim_id = Stg_near_walk_anim(r->f02);
    }
}

extern u32 St0a_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St0a_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, stores (s16)(f0E << 3) in both f366 and f360, and
 * increments state. */
void Stg_near_mode2_begin(StgRec *r) {
    u32 state = r->state;
    u32 e = r->f0E;
    s32 v;
    r->f35C = 0;
    r->f35E = 0;
    r->f362 = 0;
    r->vel_y = 0;
    r->vel_z = 0;
    state++;
    v = e << 3;
    r->f366 = v;
    r->f360 = v;
    r->state = state;
}

extern u8 St0a_near_mode2_delays[][16];
extern u8 St0a_near_mode2_action_choices[];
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
 * Chooses a state action from St0a_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected St0a_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = St0a_near_mode2_delays[0];
    s32 action = St0a_near_mode2_action_choices[rand() & 0xF];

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
        countdowns = St0a_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St0a_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St0a_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * Two-part handler over the sub tail at +0x348. Part 1: when f362 == 0 and f35C == 0 and f360 ==
 * f366, f56 = f352, pos = f354 and f1C, f20, f24 = pos x, y, z << 16; when f362 != 0 and tail
 * f14 == 0 and tail f18 == 1, f56 = (fA + 0x800) & 0xFFF, pos = the 6 bytes at tail + 0xC and
 * f1C, f20, f24 are set the same way. Part 2 (always): Actor_move_by_heading(rec, f44, 0, 0), then
 * f18--; at 0: f64 = (f56 + 0x800) & 0xFFF, f16 = 1 - f16, state = 1; otherwise f8--; at 0:
 * state = 1; otherwise when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: fAC = Stg_near_stand_anim(f02),
 * f8 = 0x3C, state = 6. */
void Stg_near_mode2_walk(StgRec *r) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (r->f362 == 0) {
        if ((r->f35C == 0) && (r->f360 == r->f366)) {
            r->f56 = r->f352;
            r->pos = r->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (StgSubTail f1A, the same halfword as r->f362, so this is always true here);
         * r->f362 compiles differently */
        if (tail->f1A == 0) {
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            r->f56 = (tail->home_heading + 0x800) & 0xFFF;
            r->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            r->f1C = (s32)((u32)(s32)r->pos.x << 16);
            r->f20 = (u32)(s32)r->pos.y << 16; /* the position's y, between x and z */
            r->f24 = (u32)(s32)r->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        r->f64 = (r->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        r->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            r->state = 1;
        } else if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            r->anim_id = Stg_near_stand_anim(r->f02);
            tail->countdown = 0x3C;
            r->state = 6;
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
    /* PS1-layout: halfword countdown at +0x350 (StgRec f350 is s16; the decrement loads it with lhu) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When (s16)delta == 0: f35C = 1 - f35C (only if f35E !=
 * 0), state = 1, f362 = 1 - f362 and f360 = f366 - f360 + 1. Always f56 = (f56 + (s16)delta) &
 * 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *r) {
    s32 delta = Bearing_step_toward_angle(r->f364, r->f56, r->f350);

    if ((s16)delta == 0) {
        if (r->f35E != 0) {
            r->f35C = 1 - r->f35C;
        }
        r->state = 1;
        r->f362 = 1 - r->f362;
        r->f360 = r->f366 - r->f360 + 1;
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * Decrements f350; at 0: when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise state =
 * 1. */
void Stg_near_mode2_blocked_wait(StgRec *r) {
    if (--r->f350 == 0) {
        if (Stg_player_in_front_box(r, 0x40, 0x64)) {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->f350 = 0x64;
            r->state = 5;
            r->f364 = (r->f56 + 0x800) & 0xFFF;
        } else {
            r->state = 1;
        }
    }
}

extern u32 St0a_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St0a_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(rec, 1), f46 = 0, f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and
 * increments state. */
void Stg_wander_init(StgRec *r) {
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->f35C = r->f0E * 0x10;
    r->f35E = r->f0F * 0x10;
    r->state++;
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
extern u8 St0a_wander_kind_2A_action_choices[];
extern u8 St0a_wander_kind_2A_fast_walk_choices[];
extern u8 St0a_wander_action_choices[];
extern u8 St0a_wander_fast_walk_choices[];
extern u8 St0a_wander_delays[];
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *r) {
    StgSubBox *t = (StgSubBox *)((u8 *)r + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (r->f02 == 0x2A) {
        row = St0a_wander_kind_2A_action_choices;
        away = St0a_wander_kind_2A_fast_walk_choices;
        wait = St0a_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St0a_wander_action_choices;
        away = St0a_wander_fast_walk_choices;
        wait = St0a_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((r->f0D & 8) || away[rand() & 0xF] != 0) {
            r->anim_id = 2;
            r->vel_x = Stg_near_move_speed(r, 2);
        } else {
            r->anim_id = Stg_near_walk_anim(r->f02);
            r->vel_x = Stg_near_move_speed(r, 1);
        }
        break;
    case 1:
        r->anim_id = Stg_near_stand_anim(r->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = r->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = r->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            r->vel_x = Stg_near_move_speed(r, 1);
            r->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        r->f64 = rand() & 0xFFF;
        r->anim_id = Stg_near_walk_anim(r->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = r->state + 1;

        r->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When (Stg_player_in_front_box(rec, 0x40, 0x64) & 0xFF) is nonzero: if f02 == 0x2A, f360 = state, state =
 * 6 and f362 = (u8)fAC, else state = 1; either way it returns. Otherwise: Actor_move_by_heading(rec,
 * f44, 0, 0); pos.x is clamped to f354.x +/- f35C and, if it was out of range, state = 5, f366 =
 * 2, f64 = 0x1000 - f56 and f350 += 0xA; pos.z is clamped to the halfword at +0x358 +/- f35E
 * and, if it was out of range, state = 5, f64 = (0x800 - f56) & 0xFFF, tail f1E = 2 and tail f8
 * += 0xA; then f1C, f20, f24 = pos << 16, and decrementing f350 to 0 sets state = 1. */
void Stg_wander_walk(StgRec *r) {
    StgSubTail *t = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(r, 0x40, 0x64)) {
        if (r->f02 == 0x2A) {
            u32 old = r->state;

            r->state = 6;
            r->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            r->f362 = (u8)r->anim_id;
            return;
        }
        r->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    lo = r->f354.x;
    half = r->f35C;
    cur = r->pos.x;
    if ((lo + half) < cur) {
        r->pos.x = lo + half;
        r->state = 5;
        r->f366 = 2;
        /* NEEDED (formlint): reread `r->f56` x4 cached in a new local of the field's own type: 11 differing lines, size 416 -> 412 B. */
        r->f64 = 0x1000 - r->f56;
        r->f350 = r->f350 + 0xA;
    } else if (cur < (lo - half)) {
        r->pos.x = lo - half;
        r->state = 5;
        r->f366 = 2;
        r->f64 = 0x1000 - r->f56;
        r->f350 = r->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = r->pos.z;
    if ((lo2 + half2) < cur2) {
        r->pos.z = lo2 + half2;
        r->state = 5;
        r->f64 = (0x800 - r->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        r->pos.z = lo2 - half2;
        r->state = 5;
        r->f64 = (0x800 - r->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    r->f1C = (s32)((u32)(s32)r->pos.x << 16);
    r->f20 = (u32)(s32)r->pos.y << 16;
    r->f24 = (u32)(s32)r->pos.z << 16;
    if (--t->countdown == 0) {
        r->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350 (StgRec f350 is s16; the decrement loads it with lhu) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: f360 = state, f362 = (u8)fAC, state = 6 and
 * fAC = Stg_near_stand_anim(f02), and it does not move that frame; otherwise it decrements f350 (state = 1 when it reaches 0), then moves
 * by Actor_move_by_heading(rec, f44, 0, 0) and turns f56 = (f56 + 0x80) & 0xFFF (both only in this else branch). */
void Stg_wander_circle(StgRec *r) {
    if (Stg_player_in_front_box(r, 0x40, 0x64)) {
        r->f360 = r->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        r->f362 = (u8)r->anim_id;
        r->state = 6;
        r->anim_id = Stg_near_stand_anim(r->f02);
    } else {
        if (--r->f350 == 0) {
            r->state = 1;
        }
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
        r->f56 = (r->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = (s16)Bearing_step_toward_angle(f64, f56, 0x40). When delta == 0, state = f366. Always f56 = (f56 +
 * delta) & 0xFFF. */
void Stg_wander_turn(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = r->f366;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state = 5. */
void Stg_wander_turn_away(StgRec *r) {
    r->f64 = (r->f56 + 0x800) & 0xFFF;
    r->anim_id = Stg_near_walk_anim(r->f02);
    r->f366 = 1;
    r->state = 5;
}

extern u32 St0a_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0a_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

void Player_post_request(s32, s32, s32, s32);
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

extern u32 D_80098A58;
extern s8 D_800987B0[];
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

extern s8 D_800987B0[];
/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * f56 = (f56 + (s16)Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When fA7 < 0: fAC =
 * Stg_near_stand_anim(f02) and sub.cnt--. When the s8 D_800987B0[0] == 0: sub.cnt = 3, sub.flags &=
 * 0xFFFB and fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        r->sub.cnt = 3;
        r->sub.flags &= 0xFFFB;
        r->anim_id = Stg_near_stand_anim(r->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Switch on sub.f2. Case 1 returns 1 when state is 4, 5 or 8, else 0; case 3 returns 1 when
 * state is 4 or 5, else 0; any other value returns 0. */
u8 Stg_near_face_skip_turn_back(StgRec *r) {
    s32 s;

    switch (r->sub.f2) {
    case 1:
        s = r->state;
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
        s = r->state;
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

u8 Stg_near_face_skip_turn_back(StgRec *arg0);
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

extern u32 St0a_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0a_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_near_mode5_step_handlers[obj->sub.cnt])(obj);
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

extern u32 St0a_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0a_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Saves sub.f4 = f56 and sub.f2 = fAC, then r = Stg_player_in_front_box(rec, 0xFA, 0xC8). When r is
 * nonzero, fAC = Stg_near_stand_anim(f02), sub.f6 = an eighth of the absolute value of the bearing
 * Bearing_step_yaw(&pos, player pos, f56, 0x800), sub.cnt++ and the last argument k = f0C.
 * Otherwise g = (s16)Bearing_step_yaw(&pos, player pos, f56, 0x20) > 0, sub.f6 = g, fAC = 3 if g
 * else 4, sub.cnt = 4 and k = f0C + 1. Finally Player_post_request(&pos, 0, 0, (u8)k). */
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

extern s8 D_800987B0[];

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When the s8 D_800987B0[0] == 0: sub.flags &= 0xFFFB, fAC = 5 if sub.f6 != 0 else 6, and
 * sub.cnt++. */
void Stg_near_mode6_behind_wait(StgRec *r) {
    StgSub *s = &r->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            r->anim_id = 5;
        } else {
            r->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When fA7 < 0: fAC = Stg_near_stand_anim(f02), then fAC = sub.f2 (overwriting it), sub.flags |= 2 and
 * f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *r) {
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
}

extern u32 St0a_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0a_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Saves sub.f4 = f56 and sub.f2 = fAC; sets D_800B51B9 = 0x10, D_800B51BA = 0 and clears mask
 * 0x02 of the player record's f00. Calls Camera_move_start_scene_hold with a vector (pos.x,
 * pos.y - 0x30, pos.z), 0x100, Bearing_between_svec of the object's pos and the player's pos, and
 * D_800A396C + 0x6C. Then fAC = Stg_near_stand_anim(f02), sub.f6 = an eighth of the absolute value of
 * Bearing_step_yaw(&pos, player pos, f56, 0x800), and sub.cnt++. */
void Stg_near_mode7_camera_begin(StgRec *r) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    r->sub.f4 = r->f56;
    r->sub.f2 = r->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&r->pos;
    v[0] = r->pos.x;
    v[1] = r->pos.y - 0x30;
    v[2] = r->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    r->anim_id = Stg_near_stand_anim(r->f02);
    sub = &r->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() == 0: Player_post_request(&pos, 0xD, 0, (u8)f0C) and sub.cnt++. Always f56 =
 * (f56 + (s16)Bearing_step_yaw(&pos, player pos, f56, sub.f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&r->pos), 0xD, 0, (u8)r->f0C);
        r->sub.cnt++;
    }
    r->f56 = (r->f56 +  Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. If D_800987B0[0] == 0:
 * sub.flags &= 0xFFFB, sub.cnt += 2, fAC = Stg_near_stand_anim(f02) and
 * Camera_move_end_scene_restore(); otherwise when Game_work == 6, sub.cnt++. */
void Stg_near_mode7_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->sub.flags &= 0xFFFB;
        r->sub.cnt += 2;
        r->anim_id = Stg_near_stand_anim(r->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        r->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work == 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and sub.cnt--. */
void Stg_near_mode7_play_wait(StgRec *r) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        r->sub.cnt--;
    }
}

extern u8 D_800B51B9;
/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta == 0 or mask 0x80 of f0D is set,
 * and Camera_is_blending() == 0: D_800B51B9 = 0, D_800B51BA = 0, sets mask 0x02 of the player
 * record's f00, fAC = sub.f2, sub.flags |= 2 and f09 = f0D & 7. Always f56 = (f56 + (s16)delta)
 * & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *r) {
    StgSub *sub = &r->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, r->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)r->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            r->anim_id = sub->f2;
            sub->flags |= 2;
            r->f09 = (u8)r->f0D & 7;
        }
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

extern u32 St0a_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0a_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St0a_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves old = fAC, then fAC = 8, sub.cnt++, sub.f4 = f56 and sub.f2 = old; sub.f6 = an eighth of
 * the absolute value of Bearing_step_yaw(&pos, Player_work_pos, f56, 0x800); then Player_post_request(&pos, 0,
 * 0, (u8)f0C). */
void Stg_near_mode8_face_begin(StgRec *r) {
    StgSub *sub;
    u8 old = r->anim_id;

    r->anim_id = 8;
    r->sub.cnt++;
    r->sub.f4 = r->f56;
    r->sub.f2 = old;
    sub = &r->sub;
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&r->pos), 0, 0, (u8)r->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0] == 0:
 * fAC = 9, sub.flags &= 0xFFFB and sub.cnt++. */
void Stg_near_mode8_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->anim_id = 9;
        r->sub.flags &= 0xFFFB;
        r->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When fA7 < 0 and (s16)delta == 0: fAC =
 * Stg_near_stand_anim(f02), then fAC = sub.f2, sub.flags |= 2 and f09 = f0D & 7. Always f56 = (f56 +
 * (s16)delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *r) {
    s32 delta = Bearing_step_toward_angle(r->sub.f4, r->f56, r->sub.f6);

    if (r->fA7 < 0 && (s16)delta == 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
    r->f56 = (r->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * obj = the record whose address is the word D_800B5334. When obj == rec: obj->f09 = 6 if f02 ==
 * 0x34, 7 if 0x11, 8 if 0x49, else 4; then sub.cnt = 0 and sub.flags = (flags | 4) & 0xFFFD. */
void Stg_near_selected_mode_set(StgRec *r) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &r->sub;
    if (obj == r) {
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
 * Switch on kind & 0xFF: 0, 0x39 and 0x50 return 0; 0x11 returns 1; 0x2A returns 9; 0x53 returns
 * (rand() & 1) | 8; any other value returns 8. */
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

/* Returns 1 when the low byte of kind is 0x11, else 0. */
s32 Stg_near_stand_anim(s32 kind) {
    return (kind & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 when the byte is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St0a_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * Returns a halfword: when (u8)sel != 1, 0x40 if f02 == 0x2A, 0x140 if f02 == 5, else 0x180;
 * when sel == 1, the byte St0a_near_walk_speeds[f02]. */
s16 Stg_near_move_speed(StgRec *r, s32 sel) {
    if ((u8)sel != 1) {
        if (r->f02 == 0x2A) { /* f02 reread, not cached: a local gives 5 differing lines */
            return 0x40;
        }
        if (r->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St0a_near_walk_speeds[r->f02];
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

void Table_lookup_entry_alt(u8 *rec, u8 *key);
void Actor_anim_tick_b(void *);
extern u8 D_800C4C51;
extern s32 D_800C4C58;

/* Initializes the actor and waits for scene phase 4 to start its movement.
 * Increases forward and upward motion after scene frame 150. */
void Stg_step_woods_rising_actor(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    s16 forward_speed; /* NEEDED (formlint): local forward_speed: s16 -> s32: 15 differing lines, size 524 -> 520 B. */
    s32 step;
    u32 saved_step;
    u8 animation; /* NEEDED (formlint): local animation: u8 -> u32 or s32: 1 differing line each. */

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    saved_step = actor->f08;
    step = saved_step & 0xFF; /* NEEDED (formlint): mask removed: 9 differing lines. */
    actor->prev_anim_id = actor->anim_id;
    switch (step) {
    case 0:
        actor->f00 |= 2;
        Table_lookup_entry_alt((u8 *)actor, 0);
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
        actor->f15E = 0x4210;
        actor->anim_id = 0;
        actor->prev_anim_id = 0xFF;
        actor->vel_x = 0;
        actor->vel_y = 0;
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (D_800C4C51 == 4) {
            actor->vel_x = 6;
            actor->vel_y = 0xC;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        if (D_800C4C58 == 0x96) {
            actor->f08 = saved_step + 1;
        }
        break;
    case 3:
        forward_speed = actor->vel_x;
        if (forward_speed < 0xC) {
            actor->vel_x = forward_speed + 2;
        }
        if (actor->vel_x < 0x18) {
            actor->vel_y = actor->vel_y + 3;
        }
        break;
    }
    Actor_move_by_heading((u8 *)actor, (s32)(s16)((u16)actor->vel_x * 0x10), (s32)(s16)(-(s32)(u16)actor->vel_y * 0x10), 0);
    animation = actor->anim_id;
    if (animation != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, animation, 0);
        return;
    }
    Actor_anim_tick_b(actor);
}

extern u32 St0a_actor_slot_handlers[];

/* Copies pos, fix and rot to pos2, fix2 and rot2, calls the function St0a_actor_slot_handlers[f03] holds with
 * the record, then, when mask 0x02 of f00 is set, Shadow_queue_actor(rec, 0xC, 0x200, 0).
 * Entry of the kind table St0a_pool_20_kind_10_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;


    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St0a_actor_slot_handlers[rec->f03])(rec);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xC, 0x200, 0);
    }
}

extern u8 St0a_talk_npc_collision_bounds[];
/* Init of a stage object (not known): f54/f58 = 0, f64 = 0x40, mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour 0x4210,
 * f78 = St0a_talk_npc_collision_bounds; pos.y and the 16.16 f20 take the height Record_height_probe gives; f360 = 0xA, f44 = 0x80, f354.x = 0x80; the work fields (sub,
 * f350/f352, f362/f364, f6E, fB0, fB2, f10, f74, f46, f48, f09, f0C) are cleared. Same asm in st03, st0a, st0c and st10 (family F92).
 * Called by Stg_talk_npc_step (f08 0) and the overlay's other NPC states: the talking NPC's shared set-up (ground height, scale, colour, f78 row). */
void Stg_talk_npc_setup(StgRec *r) {
    s32 height;

    r->rot_x = 0;
    r->rot_z = 0;
    r->f64 = 0x40;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f15E = 0x4210;
    r->f78 = PS1_A(St0a_talk_npc_collision_bounds);
    height = Record_height_probe((u8 *)r);
    r->pos.y = height;
    r->f20 = (u32)(s32)(s16)height << 0x10;
    r->f360 = 0xA;
    r->vel_x = 0x80;
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = 0;
    r->f362 = 0;
    r->f364 = 0;
    r->f74 = 0;
    STG_SET_HALF_BYTE_BYTE(r->sub.flags, r->sub.f2, r->sub.cnt, 0, 0, 0);
    STG_SET_HALF_PAIR(r->sub.f4, r->sub.f6, 0, 0);
    r->vel_y = 0;
    r->vel_z = 0;
    STG_SET_HALF_PAIR(r->f350, r->f352, 0, 0);
    STG_SET_HALF_PAIR(r->f354.x, r->f354.y, 0x80, 0);
    r->f09 = 0;
    r->f0C = 0;
}
