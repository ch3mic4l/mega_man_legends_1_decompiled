#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
#include "stage_id.h"
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_actor_enter_phase1_clip_0F(void *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
extern u8 St13_pool_20_handler_rows[];
extern u8 St13_pool_40_handler_rows[];
extern u8 St13_pool_60_handlers[];
extern u8 St13_stage_effect_kind_handlers[];
extern u8 St13_pool_C0_handlers[];
extern u8 St13_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Stg_area_start_transition_0_on_flag_7B0(TitleCtl *);
void St13_idle_area_0A_and_0D(TitleCtl *);
void Scene_spawn_list(void *);
extern u8 St13_area_11_spawn_list[];
void St13_spawn_list_set_FF_72A4_11(TitleCtl *);
void St13_clear_scene_flags_621_to_63A(void);
extern s32 St13_area_12_spawn_list;
void St13_start_entry_script_and_clear_scene_flags(TitleCtl *);
s32 Stg_flag_1FF_set(TitleCtl *);
void Sce_flag_clear(u32 arg0);
extern u32 St13_actor_chaser_handlers[];
void St13_dispatch_actor_chaser(ObjHdr *arg0);
void Stg_actor_idle_until_hit(StgRec *);
void Stg_actor_anim_then_return_to_chase(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_actor_chase_lead_in(StgRec *);
void Stg_actor_chase_player(StgRec *);
void Stg_dispatch_zero_or_other_state_b(StgRec *arg0);
void Stg_step_actor_chaser_mode_03_idle(StgRec *);
void Stg_actor_charge_until_anim_end(StgRec *);
void Stg_actor_turn_until_anim_end(StgRec *);
void Stg_dispatch_zero_or_other_state_c(StgRec *arg0);
extern u32 St13_actor_chaser_knockdown_handlers[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_return_to_chase(u8 *arg0);
void St13_defer_class40_free_1D1C(StgRec *arg0);
extern u32 St13_spark_emitter_handlers[];
void St13_dispatch_spark_emitter(ObjHdr *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St13_enemy_shot_handlers[];
void St13_dispatch_enemy_shot(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
extern u32 St13_leaper_handlers[];
void St13_dispatch_leaper(ObjHdr *arg0);
void Stg_leaper_tilt_forward(StgRec *);
void Stg_leaper_walk_step(StgRec *);
void Stg_dispatch_zero_or_other_state_d(StgRec *arg0);
void Stg_leaper_turn_to_player(StgRec *);
void Stg_leaper_approach_step(StgRec *);
void Stg_dispatch_zero_or_other_state_e(StgRec *arg0);
void Stg_leaper_leap_air(StgRec *);
void Stg_leaper_leap_rebound_fall(StgRec *);
void Stg_dispatch_zero_or_other_state_f(StgRec *arg0);
void St13_defer_record_10C_free_45F8(StgRec *arg0);
extern u32 St13_sprite_fx_handlers[];
void St13_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St13_fx_subtype_handlers[];
void Stg_dispatch_subtype(ObjHdr *arg0);
extern u32 St13_wandering_spark_handlers[];
void St13_dispatch_wandering_spark(StgFx *arg0);
extern u32 St13_watch_handlers[];
void St13_dispatch_watch(ObjHdr *arg0);
extern u32 St13_object_subtype_handlers[];
void Stg_dispatch_subtype_b(ObjHdr *arg0);
extern u32 St13_entry_object_handlers[];
void St13_dispatch_entry_object(StgFx *arg0);
void St13_defer_classE0_free_5EF4(StgRec *arg0);
extern u32 St13_burst_object_handlers[];
void St13_dispatch_burst_object(StgFx *arg0);
extern u32 St13_burst_object_phase_handlers[];
void Stg_dispatch_held_burst_phase(StgRec *arg0);
void St13_defer_classE0_free_69F4(StgRec *arg0);
void St13_dispatch_burst_object_b(StgFx *arg0);
void Stg_step_subtype_3_idle(StgFx *arg0);
extern u32 St13_player_contact_state_handlers[];
void Stg_player_contact_state_run(StgRec *arg0);
void Stg_player_contact_idle_after_tip_over(StgRec *arg0);
void Stg_player_contact_release(StgRec *arg0);
void Stg_step_subtype_5_idle(StgFx *arg0);
void St13_defer_classE0_free_7318(StgRec *);
void Stg_hit_switch_idle_unpressed(StgRec *);
void Stg_obj_child_release(u8 *arg0);
extern u32 St13_player_area_trigger_handlers[];
void St13_dispatch_player_area_trigger_states(ObjHdr *arg0);
void Stg_obj_squash_init(StgRec *arg0);
extern u32 St13_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St13_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St13_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St13_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St13_near_mode1_delays[][16];
extern u8 St13_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St13_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 St13_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St13_near_mode2_delays[][16];
extern u8 St13_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St13_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St13_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St13_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St13_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St13_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St13_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St13_near_walk_speeds[];
void St13_defer_record_3C0_free_C400(StgRec *arg0);
void Stg_actor_variant_release(StgRec *arg0);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
extern u32 St13_close_range_states[];
void Stg_dispatch_state_b(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(StgRec *arg0);
extern u32 St13_ground_obj_mode5_handlers[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void St13_defer_record_3C0_free_09F0(StgRec *arg0);
void Stg_walker_enter_step(StgRec *arg0);
s32 Chase_step_toward_player(void *, u8 *);
u8 *Pool_take_small_effect(void);
s32 Stg_actor4e0_pick_wander(StgRec *);
s32 Stg_take_hit_stagger_or_defeat(StgRec *);
s32 Sce_flag_test(u32 arg0);
extern u32 St13_actor4e0_state_handlers[];
extern s16 St13_actor4e0_leash_x;
extern s16 St13_actor4e0_leash_z;
extern s16 St13_actor4e0_leash_width;
extern s16 St13_actor4e0_leash_depth;
extern s8 Game_stage[];

/* The sub-record at 0x4E0 as this handler uses it (PS1-layout: flags at 0, countdowns at 0x0A, 0x34 and 0x36, a flag id at 0x3C). */
typedef struct {
    u16 flags;      /* 0x00 */
    u16 rand_value;        /* 0x02, a yaw (Stg_actor4e0_chase_player hands it to the actor it starts) */
    u16 timer;        /* 0x04, a countdown (tested as s16) */
    u8 pad06[2];
    u16 attr;        /* 0x08 */
    s16 flinch_damage;        /* 0x0A */
    u8 pad0C[0x28];
    s16 shot_cooldown;        /* 0x34 */
    s16 drop_cooldown;        /* 0x36 */
    u8 pad38[4];
    u16 scene_flag;        /* 0x3C */
    s16 ground;        /* 0x3E, the ground height */
} StgSub4E0;
PS1_LAYOUT(StgSub4E0, 0x40);

/* Mode 1 step of the +0x4E0 actor (init Stg_actor4e0_init): contact test, hit handling (Stg_take_hit_stagger_or_defeat), a stage 0 leash
 * (f09 0xB outside the home box), the f09 handler St13_actor4e0_state_handlers, then on the done flag the next f09 (hit states 6-8 go to 5
 * while alive, else a defeat effect with sound 0xA1); counts the group timers down. Also in st00. */
void Stg_actor4e0_step(StgRec *rec) {
    StgSub4E0 *sub = (StgSub4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    StgFx *fx;

    if ((sub->flags & 0x20) && (Chase_step_toward_player((u8 *)rec + 0x504, (u8 *)rec) != 0)) { /* PS1-layout */
        sub->flags |= 0x10;
    } else {
        sub->flags &= 0xFFEF;
    }
    if ((sub->flags & 2) && ((rec->f03 & 0x80) || (Sce_flag_test(sub->scene_flag) != 0))) {
        Stg_take_hit_stagger_or_defeat(rec);
    }
    if (Game_stage[0] == STAGE_OPENING_RUIN) {
        /* both distances are computed before the flag test: the plain form in the condition loads them later (kept for the match) */
        u32 dx = rec->pos.x - St13_actor4e0_leash_x;
        u32 dy = rec->pos.z - St13_actor4e0_leash_z;

        /* `rec->f6E` is read 2 times: cached in a local it gives 29 differing lines (800 -> 792 B) (formlint) */
        if (!(sub->flags & 0x40) && (rec->f6E > 0) && ((dx >= (u32)St13_actor4e0_leash_width) || (dy >= (u32)St13_actor4e0_leash_depth))) {
            rec->f09 = 0xB;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B; separate byte stores change 27 lines and the size */
            sub->flags |= 0x40;
        }
    }
    /* `rec->f09` is read 2 times: cached in a local it gives 46 differing lines (800 -> 796 B) (formlint) */
    PS1_FN(StgFn, St13_actor4e0_state_handlers[rec->f09])(rec);
    if (sub->flags & 1) {
        switch (rec->f09) {
        case 4:
            if (!(sub->flags & 0x10)) {
                rec->f09 = 0xA;
            } else {
                goto set_state5;
            }
            goto clear_state;
        case 11:
            rec->f09 = 1;
            goto clear_state;
        case 0:
        case 10:
            if (!(sub->flags & 0x10)) {
                rec->f09 = 0;
            } else {
                goto set_state5;
            }
            goto clear_state;
        case 6:
        case 7:
        case 8:
            if (rec->f6E > 0) {
            set_state5:
                rec->f09 = 5;
                goto clear_state;
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->pos = rec->pos;
            }
            Pool_defer_class40_free((u8 *)rec);
            Stage_pickup_drop_row(rec, &rec->pos, rec->f0D);
            Sound_queue_command_at(0xA1, &rec->pos);
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B; separate byte stores change 27 lines and the size */
            break;
        default:
            if (sub->flags & 0x10) {
        case 5:
                rec->f09 = 3;
            } else {
                Stg_actor4e0_pick_wander(rec);
            }
        clear_state:
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B; separate byte stores change 27 lines and the size */
            break;
        }
        sub->flags &= 0xFFFE;
    }
    if (sub->flinch_damage != 0) {
        sub->flinch_damage--;
    }
    if (sub->shot_cooldown != 0) {
        sub->shot_cooldown--;
    }
    if (sub->drop_cooldown != 0) {
        sub->drop_cooldown--;
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at Pool_class40_records: one call of Pool_defer_class40_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_class40_free_1E70(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
}

/* The sub-record at 0x4E0 as these handlers use it (PS1-layout: flags at 0, a frame countdown at 4, a word at 8, the ground height at 0x3E). */
typedef struct {
    u16 flags;      /* 0x00 */
    u16 rand_value;        /* 0x02 */
    s16 timer;      /* 0x04 */
    u16 timer_reload;        /* 0x06 */
    s16 attr;        /* 0x08 */
    u8 pad0A[0xA];
    u32 hit_word;        /* 0x14 */
    u8 pad18[0x20];
    u16 look_angle;        /* 0x38 */
    u16 look_step;        /* 0x3A */
    u16 scene_flag;        /* 0x3C */
    s16 ground;     /* 0x3E */
} StgLiftSub;
PS1_LAYOUT(StgLiftSub, 0x40);

/* Entry 0 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): waits until its scene flag is set, then a hit or the player close
 * by sends it to f09 0xA; the group's contact flag ends the wait. Also in st00. */
void Stg_actor4e0_wait_for_flag(StgRec *obj) {
    StgLiftSub *sub = (StgLiftSub *)((u8 *)obj + 0x4E0); /* PS1-layout */
    s16 countdown; /* needed narrow: s32 changes 13 lines of the asm and shrinks the function from 248 to 244 B (formlint) */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 0;
        sub->attr = 0;
        sub->timer = 0xF;
    case 1:
        if ((obj->f03 & 0x80) || Sce_flag_test(sub->scene_flag) != 0) {
            if (sub->hit_word & 0xFFFFFF) {
                goto leave;
            }
            countdown = sub->timer;
            if (countdown < 0) {
                if ((u32)obj->f80 <= 0x3BD07) {
                leave:
                    obj->f09 = 0xA;
                    ((StgStateHw *)obj)->state_f0B = 0; /* PS1-layout */
                    break;
                }
            } else {
                sub->timer = countdown - 1;
            }
            if (sub->flags & 0x10) {
                sub->flags |= 1;
            }
        }
        break;
    }
}

/* Entry 1 of the f09 table of the +0x4E0 actor (st13 St13_actor4e0_state_handlers; entry 0 Stg_actor4e0_wait_for_flag): looks around on the spot. It
 * turns its angle +0x518 by 0x200 a frame either way (twice that, and shorter runs, when bit 0 of the random +0x4E2 is set) for 10 or
 * 5 frames, pauses 8 and repeats; after four turns it is done (group flag 1) when f03 mask 0x80 or the scene flag is set. With
 * either set, a close player (f80 <= 0x1FFFF) or a hit sends it to f09 4 (Stg_actor4e0_drop_and_land). */
void Stg_actor4e0_look_around(StgRec *rec) {
    StgLiftSub *sub;
    s32 shift;
    s32 reload;
    s32 state;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        shift = *(u16 *)((u8 *)rec + 0x4E2) & 1; /* PS1-layout */
        reload = (8 >> shift) + (2 >> shift);
        *(u16 *)((u8 *)rec + 0x4E6) = reload; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x4E4) = reload; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0x51A) = ((*(u16 *)((u8 *)rec + 0x4E2) & 2) ? 0x200U : (u32)-0x200) << shift; /* PS1-layout */
        sub->attr = 0;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer <= 0) {
            rec->state = 2;
            rec->f0B++;
            sub->timer = 8;
        }
        sub->look_angle = (sub->look_angle + sub->look_step) & 0xFFF;
        break;
    case 2:
        (*(s16 *)((u8 *)rec + 0x4E4))--; /* PS1-layout */
        if (*(s16 *)((u8 *)rec + 0x4E4) < 0) { /* PS1-layout */
            if (rec->f0B >= 4 && ((rec->f03 & 0x80) || Sce_flag_test(sub->scene_flag) != 0)) {
                sub->flags |= 1;
            }
            rec->state = 1;
            sub->timer = sub->timer_reload;
        }
        break;
    }
    if (((rec->f03 & 0x80) || Sce_flag_test(sub->scene_flag) != 0) && ((u32)rec->f80 <= 0x1FFFF || (sub->hit_word & PSX_TAG_ADDR_MASK) /* the low 24 bits of the word at 0x4F4 */)) {
        rec->f09 = 4;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->anim_id = rec->prev_anim_id;
        sub->flags &= 0xFFFE;
    }
}

/* Entry 2 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): walks forward (0x70 a frame) for 0x5A frames while turning by f66,
 * turning back from walls and height steps; a close player or a hit sends it to f09 4. Also in st00. */
void Stg_actor4e0_wander(StgRec *rec) {
    StgLiftSub *sub;
    u32 state;
    s32 y;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 3;
        sub->timer = 0x5A;
        sub->attr = 0;
        /* fall through */
    case 1:
        if ((u32)rec->f80 <= 0x1FFFF || (sub->hit_word & PSX_TAG_ADDR_MASK)) { /* the low 24 bits of the word at 0x4F4 */
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->anim_id = rec->prev_anim_id;
            return;
        }
        sub->timer--;
        if (sub->timer <= 0) {
            sub->flags |= 1;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x70, 0, 0);
        if (Contact_move_actor((u8 *)rec) & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        }
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        }
        if (rec->fA6 != 0) {
            Sound_queue_command_at(0xD5, &rec->pos);
        }
        return;
    }
}

extern u32 Stage_class_40_kind_table; /* the descriptor table: a stored address per type byte */
/* Entry 3 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): walks toward the player while the group's contact flag is set,
 * firing an effect actor (sound 0xB2) on the f34 timer; f09 4 when f36 runs out, 9 on a wall. Also in st00. */
void Stg_actor4e0_chase_player(StgRec *obj) {
    StgSub4E0 *grp = (StgSub4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *spawned;
    s32 turn;
    s32 hit;
    s32 dy;
    s32 height;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->f0B = 0;
        obj->anim_id = 4;
        grp->attr = 0;
    case 1:
        if (!(grp->flags & 0x10)) {
            obj->anim_id = obj->prev_anim_id;
            grp->flags |= 1;
            break;
        }
        if (grp->shot_cooldown == 0 && (u32)obj->f80 <= 0x1FFFFF) {
            spawned = (StgRec *)Pool_take_class60_actor();
            if (spawned != 0) {
                spawned->f00 = 1;
                spawned->f02 = 6;
                spawned->pos = *(StgPos *)&obj->f180[0];
                spawned->pos.y += 0x60;
                spawned->f1C = (u32)spawned->pos.x << 16;
                spawned->f24 = (u32)spawned->pos.z << 16;
                spawned->f20 = (u32)spawned->pos.y << 16;
                spawned->f64 = grp->rand_value & 0xFFF;
                spawned->f9C = 0;
                spawned->fA0 = 0;
                Sound_queue_command_at(0xB2, &obj->pos);
            }
            if (obj->f0B < PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 0xB]) {
                obj->f0B = obj->f0B + 1;
                grp->shot_cooldown = 0x1E;
            } else {
                obj->f0B = 0;
                grp->shot_cooldown = 0x78;
            }
        } else if (grp->drop_cooldown == 0 && (u32)obj->f80 <= 0x1FFFF) {
            obj->f09 = 4;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            break;
        }
        turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20);
        obj->f66 = turn;
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x100, 0, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (obj->fA6 != 0) {
            Sound_queue_command_at(0xD5, &obj->pos);
        }
        if (hit & 0xF00) {
            obj->f09 = 9;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            break;
        }
        height = obj->pos.y;
        dy = height - ((StgMove *)obj)->pos2.y;
        if (dy >= 0 ? dy >= 0x21 : ((StgMove *)obj)->pos2.y - height >= 0x21) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
        }
        break;
    }
}

/* Entry 4 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): lifts 0xC8, falls with growing speed to the ground, lands (sound
 * 0xD3), then after two waits sets f36 = 0x78 and the done flag. Also in st00. */
void Stg_actor4e0_drop_and_land(StgRec *obj) {
    StgSub4E0 *grp = (StgSub4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    s32 y;
    s32 hit;
    s32 count;
    u16 top; /* NEEDED u16: the asm reads the height with lhu here (s32: lh, 1 differing line) */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 6;
        obj->vel_y = 0x100;
        obj->accel_y = 0x100;
        grp->timer = 0x14;
        grp->attr = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 0xA];
        grp->ground = Record_height_probe((u8 *)obj);
    case 1:
        count = grp->timer - 1;
        grp->timer = count;
        if ((s16)count < 0) {
            obj->state = 2;
            obj->anim_id = 7;
            obj->pos.y += 0xC8;
            obj->f180[0].vy += 0xC8;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
        }
        break;
    case 2:
        Actor_move_by_heading((u8 *)obj, 0, obj->vel_y, 0);
        y = obj->pos.y;
        /* f46 is read again, not cached: Actor_move_by_heading got the record and may change it (a cached local makes 83 differing lines, 536 -> 544 B) */
        obj->pos.y = obj->f180[0].vy + (obj->vel_y >> 4);
        obj->f20 = (u32)(u16)obj->pos.y << 16;
        hit = Contact_move_actor((u8 *)obj) & 0x1000;
        obj->vel_y += obj->accel_y;
        /* grp->f3E is read twice, as s16 here and as the u16 top below (one cached local: 10 differing lines) */
        if (hit || y >= grp->ground) {
            top = grp->ground;
            obj->state = 3;
            obj->anim_id = 8;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            grp->timer = 3;
            Sound_queue_command_at(0xD3, &obj->pos);
        } else {
            obj->pos.y = y;
            obj->f20 = (u32)(u16)y << 16;
            break;
        }
    case 3:
        count = grp->timer - 1;
        grp->timer = count;
        if ((s16)count < 0) {
            obj->state = 4;
            grp->timer = 0x19;
    case 4:
            count = grp->timer - 1;
            grp->timer = count;
            if ((s16)count < 0) {
                grp->drop_cooldown = 0x78;
                grp->flags |= 1;
            }
        }
        break;
    }
}

s32 Map_probe_record_ceiling(u8 *);

/* Entry 5 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): after 0xA frames jumps 0x15E up (sound 0xD1), drops back to the
 * ground height (sound 0xD2), waits 0x2D frames, then sets the done flag. Also in st00. */
void Stg_actor4e0_jump_up_and_land(StgRec *rec) {
    StgLiftSub *tab = (StgLiftSub *)((u8 *)rec + 0x4E0) /* PS1-layout */;
    s32 oldY;
    s32 hit;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xA;
        rec->vel_y = -0x100;
        rec->accel_y = -0x100;
        tab->timer = 0xA;
        tab->attr = 0;
        tab->ground = Map_probe_record_ceiling((u8 *)rec);
        /* fallthrough */
    case 1:
        tab->timer--;
        if (tab->timer <= 0) {
            rec->state = 2;
            rec->anim_id = 0xB;
            rec->pos.y -= 0x15E;
            rec->f180[0].vy -= 0x15E;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            Sound_queue_command_at(0xD1, &rec->pos);
        }
        return;
    case 2:
        /* matching form: `rec->vel_y` read twice (cached in a local: 73 differing lines, 516 -> 524 B) */
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y, 0);
        oldY = rec->pos.y;
        rec->pos.y = rec->f180[0].vy - (rec->vel_y >> 4);
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        hit = Contact_move_actor((u8 *)rec);
        rec->vel_y += rec->accel_y;
        if ((hit & 0x2000) || tab->ground >= oldY) {
            rec->state = 3;
            rec->anim_id = 0xC;
            tab->timer = 0x2D;
            rec->pos.y = *(u16 *)((u8 *)rec + 0x51E) /* PS1-layout */;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            Sound_queue_command_at(0xD2, &rec->pos);
        } else {
            rec->pos.y = oldY;
            rec->f20 = (u32)oldY << 16;
            return;
        }
        /* fallthrough */
    case 3:
        if (rec->fA6 != 0) {
            Sound_queue_command_at(0xD4, &rec->pos);
        }
        tab->timer--;
        if (tab->timer < 0) {
            tab->flags |= 1;
        }
        break;
    }
}

/* Entry 6 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (a hit state): three timed animations (0xE, 0x10, then 0x13 while
 * alive), then flags 5. Also in st00. */
void Stg_actor4e0_hit_stagger(StgRec *rec) {
    StgLiftSub *sub;

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xE;
        sub->timer = 3;
        sub->attr = 0;
        sub->flags &= 0xFFFB;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer < 0) {
            rec->state = 2;
            rec->anim_id = 0x10;
            sub->timer = 0x11;
    case 2:
            sub->timer--;
            if (sub->timer < 0) {
                if (rec->f6E > 0) {
                    rec->state = 3;
                    rec->anim_id = 0x13;
                    sub->timer = 0x13;
                }
    case 3:
                sub->timer--;
                if (sub->timer < 0) {
                    sub->flags |= 5;
                }
            }
        }
        return;
    }
}

s32 Record_height_probe(u8 *);
s32 Contact_move_actor(u8 *);


/* Entry 7 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (a hit state): knocked 0xC8 up, falls back to the ground; when its
 * life is out it ends there (sound 0xD3), else two timed animations; then flags 5. Also in st00. */
void Stg_actor4e0_hit_knock_up(StgRec *rec) {
    StgLiftSub *sub;
    s32 y; /* a word local: with s16 the compare reloads the halfword zero-extended and sign-extends it again */
    s32 hit;
    u16 ground;

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xF;
        rec->vel_y = 0x100;
        rec->accel_y = 0x100;
        sub->timer = 3;
        sub->attr = 0;
        sub->flags = sub->flags & 0xFFFB;
        sub->ground = Record_height_probe((u8 *)rec);
        /* fallthrough */
    case 1:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 2;
        rec->anim_id = 0x11;
        rec->pos.y += 0xC8;
        rec->f180[0].vy += 0xC8;
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        /* fallthrough */
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y, 0);
        y = rec->pos.y;
        rec->pos.y = rec->f180[0].vy + (rec->vel_y >> 4);
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        hit = Contact_move_actor((u8 *)rec);
        rec->vel_y += rec->accel_y;
        /* NEEDED: caching `sub->ground` in a local gives 9 differing lines (formlint). */
        if ((hit & 0x1000) || y >= sub->ground) {
            ground = sub->ground; /* kept as a reread: a cached local changes 9 lines */
            rec->pos.y = ground;
            rec->f20 = (u32)ground << 0x10;
            if (rec->f6E <= 0) {
                sub->flags |= 5;
                Sound_queue_command_at(0xD3, (StgPos *)&rec->pos);
                return;
            }
            rec->state = 3;
            rec->anim_id = 0x10;
            sub->timer = 0x11;
        } else {
            rec->pos.y = y;
            rec->f20 = (u32)y << 0x10;
            return;
        }
        /* fallthrough */
    case 3:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 4;
        rec->anim_id = 0x13;
        sub->timer = 0x13;
        /* fallthrough */
    case 4:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        sub->flags |= 5;
        break;
    }
}

/* Entry 8 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (a hit state): a 9-frame push up, a fall to the ground; when its
 * life is out it ends there (sound 0xD3), else two timed animations; then flags 5. Also in st00. */
void Stg_actor4e0_hit_bounce(StgRec *rec) {
    StgLiftSub *sub;
    s32 hit;
    u16 ground; /* a halfword copy: widening it to u32 or s32 changes 1 line (the load reads the halfword the other way) */

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0x12;
        sub->timer = 9;
        sub->attr = 0;
        sub->flags = sub->flags & 0xFFFB;
        sub->ground = Record_height_probe((u8 *)rec);
        /* fallthrough */
    case 1:
        sub->timer--;
        if (sub->timer >= 0) {
            rec->vel_y = 4 - sub->timer;
            Actor_move_by_heading((u8 *)rec, 0, (u32)(s32)rec->vel_y << 7, 0);
            if (!(Contact_move_actor((u8 *)rec) & 0x2000)) {
                return;
            }
        }
        rec->state = 2;
        rec->anim_id = 0x11;
        rec->vel_y = 0x100;
        rec->accel_y = 0x100;
        /* fallthrough */
    case 2:
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y, 0);
        hit = Contact_move_actor((u8 *)rec);
        rec->vel_y += rec->accel_y;
        if (!(hit & 0x1000) && rec->pos.y < sub->ground) {
            return;
        }
        /* sub->ground is read twice: caching it in a local first changes 12 lines */
        ground = sub->ground;
        rec->pos.y = ground;
        rec->f20 = (u32)ground << 0x10;
        if (rec->f6E <= 0) {
            rec->f180[0].vy = rec->pos.y;
            sub->flags |= 5;
            Sound_queue_command_at(0xD3, &rec->pos);
            return;
        }
        rec->state = 3;
        rec->anim_id = 0x10;
        sub->timer = 0x11;
        /* fallthrough */
    case 3:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 4;
        rec->anim_id = 0x13;
        sub->timer = 0x13;
        /* fallthrough */
    case 4:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        sub->flags |= 5;
        break;
    }
}

/* Entry 9 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (after a wall in Stg_actor4e0_chase_player): turns toward the
 * player by a sixteenth of the bearing a frame for 0x10 frames, then the done flag. Also in st00. */
void Stg_actor4e0_turn_to_player(StgRec *rec) {
    StgLiftSub *sub;
    PL_WORK *pl;
    u32 state;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        rec->f66 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 4;
        sub->timer = 0x10;
        sub->attr = 0;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer <= 0) {
            sub->flags |= 1;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        if (rec->fA6 != 0) {
            Sound_queue_command_at(0xD5, &rec->pos);
        }
        return;
    }
}

/* Entry 10 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init): a hop (sound 0xD1) turning toward the player, a landing (sound
 * 0xD3) on the ground height, a 0xD-frame wait, then the done flag. Also in st00. */
void Stg_actor4e0_hop_to_player(StgRec *rec) {
    StgLiftSub *sub;
    PL_WORK *pl;
    /* matching form: u16 `ground` (as u32 or s32: 1 differing line, same size) */
    u16 ground;
    s32 state;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        rec->f66 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 4;
        rec->vel_y = -0x200;
        rec->accel_y = 0x40;
        sub->timer = 0x10;
        sub->attr = 0;
        Sound_queue_command_at(0xD1, &rec->pos);
        *(s16 *)((u8 *)rec + 0x51E) = Record_height_probe((u8 *)rec); /* PS1-layout */
        /* fall through */
    case 1:
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0, rec->vel_y, 0);
        rec->vel_y += rec->accel_y;
        if ((Contact_move_actor((u8 *)rec) & 0x1000) || rec->pos.y >= sub->ground) {
            ground = sub->ground; /* read before the state stores: the original loads it ahead of them */
            rec->state = 2;
            rec->anim_id = 8;
            rec->pos.y = ground;
            rec->f20 = (u32)ground << 0x10;
            sub->timer = 0xD;
            Sound_queue_command_at(0xD3, &rec->pos);
        } else {
            return;
        }
        /* fall through */
    case 2:
        sub->timer--;
        if (sub->timer < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

extern s16 St13_actor4e0_home_box_origin[];
extern s16 St13_actor4e0_home_box_size[];
extern SVECTOR St13_actor4e0_home_target[];

/* Entry 11 of the f09 table of the +0x4E0 actor (init Stg_actor4e0_init) (the stage 0 leash in Stg_actor4e0_step): turns toward the centre
 * of the home box and walks there (0x70 a frame) until inside or 0x12C frames pass; then flags 5. Also in st00. */
void Stg_actor4e0_return_to_area(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)((u8 *)rec + 0x4E0) /* PS1-layout */;
    s32 dx;
    s32 dy;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        St13_actor4e0_home_target[0].vy = 0;
        St13_actor4e0_home_target[0].vx = St13_actor4e0_home_box_origin[0] + (St13_actor4e0_home_box_size[0] >> 1);
        St13_actor4e0_home_target[0].vz = St13_actor4e0_home_box_origin[1] + (St13_actor4e0_home_box_size[1] >> 1);
        tab->f04 = 0x10;
        tab->f08 = 0;
        tab->f00 &= ~4;
        /* fallthrough */
    case 1:
        tab->f04--;
        if (tab->f04 >= 0) {
            rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, St13_actor4e0_home_target, rec->f56, 0x80)) & 0xFFF;
            return;
        }
        rec->state = 2;
        rec->anim_id = 3;
        tab->f08 = 0;
        tab->f04 = 0x12C;
        /* fallthrough */
    case 2:
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, St13_actor4e0_home_target, rec->f56, 0x20)) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x70, 0, 0);
        Contact_move_actor((u8 *)rec);
        if (rec->fA6 != 0) {
            Sound_queue_command_at(0xD5, &rec->pos);
        }
        dx = rec->pos.x - St13_actor4e0_home_box_origin[0];
        dy = rec->pos.z - St13_actor4e0_home_box_origin[1];
        tab->f04--;
        if (tab->f04 < 0 || ((u32)dx < (u32)St13_actor4e0_home_box_size[0] && (u32)dy < (u32)St13_actor4e0_home_box_size[1])) {
            tab->f00 = (tab->f00 | 5) & 0xFFBF;
        }
        break;
    }
}

extern u8 St13_actor4e0_wander_weights[4];

/* Sums the bytes of St13_actor4e0_wander_weights (up to 4) until the running sum exceeds the low nibble of the
 * halfword at +0x4E2; i is the index where it stopped. Sets f09 = 2, then with i == 0 f66 = 0, i
 * == 1 f66 = 6, i == 2 f66 = -6, and for i == 3 or 4 (no break) f09 = 1 instead. Returns 1. */
s32 Stg_actor4e0_pick_wander(StgRec *rec) {
    u8 *p;
    s16 sum; /* matching: s16 sum and s16 i (widening either changes 19 listing lines and shrinks the function) */
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 lim;

    p = St13_actor4e0_wander_weights;
    sum = 0;
    lim = ((StgLiftSub *)((u8 *)rec + 0x4E0))->rand_value & 0xF; /* PS1-layout */
    for (i = 0; i < 4; i++, p++) {
        sum = sum + *p;
        if (lim < sum) {
            break;
        }
    }
    rec->f09 = 2;
    switch (i) {
    case 0:
        rec->f66 = 0;
        break;
    case 1:
        rec->f66 = 6;
        break;
    case 2:
        rec->f66 = -6;
        break;
    default:
        rec->f09 = 1;
        break;
    }
    return 1;
}

/* Hit test on the hit word at +0x4F4 (low 24 bits the damage, mask 0x38000000 a real hit): takes it from f6E; once f6E
 * is gone the hits add up in f0A, and at the kind's threshold the actor staggers (f09 6 or 7) or, in the air, bursts,
 * is released and drops a pickup row (Pool_defer_class40_free, Stage_pickup_drop_row); sounds 0xA0..0xA3, flash f15E 0x7FFF. Returns 1.
 * Also in st00. */
s32 Stg_take_hit_stagger_or_defeat(StgRec *rec) {
    StgSub4E0 *sub = (StgSub4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    u32 hitword = *(u32 *)((u8 *)rec + 0x4F4); /* PS1-layout */
    s32 dmg = hitword & 0x00FFFFFF; /* the low 24 bits of the word are the damage (not an OT link) */
    StgFx *fx;
    s32 id;

    if (dmg != 0) {
        if (hitword & 0x38000000) {
            s16 left; /* a halfword: widening it to s32 changes 23 lines and shrinks the function from 628 to 624 B */

            /* f6E is read twice, the copy to fB2 first: one cached read changes 30 lines and grows the function to 632 B */
            rec->fB2 = rec->f6E;
            left = rec->f6E - dmg;
            rec->f6E = left;
            if (left <= 0) {
                sub->flags = (sub->flags & 0xFFFD) | 4;
                dmg = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[rec->f02])[rec->f0D * 16 + 9] * 16; /* PS1-layout */
            }
            /* sub->flags is read again here: caching it from the update above changes 32 lines and shrinks the function to 616 B */
            if (sub->flags & 4) {
                sub->flinch_damage += dmg;
                if (sub->flinch_damage >= PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    Sound_queue_command_at(0xA2, &rec->pos);
                    switch (rec->f09) {
                    case 0:
                        rec->f09 = 6;
                        break;
                    case 1:
                    case 2:
                    case 3:
                    case 9:
                    case 11:
                        rec->f09 = 7;
                        break;
                    case 4:
                    case 5:
                    case 10:
                        if (rec->pos.y == Record_height_probe((u8 *)rec)) {
                            rec->f09 = 6;
                        } else if (rec->pos.y == Map_probe_record_ceiling((u8 *)rec)) {
                            rec->f09 = 7;
                        } else {
                            fx = (StgFx *)Pool_take_small_effect();
                            if (fx != NULL) {
                                fx->flag = 5;
                                fx->kind = 0x80;
                                fx->f3 = 0x40;
                                fx->pos = rec->pos;
                            }
                            Pool_defer_class40_free((u8 *)rec);
                            Stage_pickup_drop_row(rec, &rec->pos, rec->f0D);
                            Sound_queue_command_at(0xA1, &rec->pos);
                        }
                        break;
                    }
                    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B */
                    sub->flinch_damage = 0;
                } else {
                    Sound_queue_command_at(0xA0, &rec->pos);
                }
            } else {
                id = 0xA0;
                if (sub->flinch_damage >= PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    id = 0xA2;
                }
                Sound_queue_command_at(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u8 St13_script_cursor1_position;
extern u8 St13_script_cursor1_byte;
extern s8 St13_script_cursor1_byte_copy;
extern u32 St13_script_cursor1_scripts[];
extern u32 St13_script_cursor1_script;
/* Selects script idx for cursor 1 of the stage's two byte-string script cursors (the record St13_script_cursor_pair):
 * f4 = St13_script_cursor1_scripts[idx] (St13_script_cursor1_script), position fE = 0, bytes fC = 0 and fD = -1. Stg_script_cursors_advance
 * then steps it each frame; a cue handler calls this when its scene starts. */
void Stg_script_cursor1_select(s32 idx) {
    u32 *p = &St13_script_cursor1_scripts[idx];

    St13_script_cursor1_position = 0;
    St13_script_cursor1_byte = 0;
    St13_script_cursor1_byte_copy = -1;
    St13_script_cursor1_script = *p;
}

extern u8 St13_script_cursor2_position;
extern u8 St13_script_cursor2_byte;
extern s8 St13_script_cursor2_byte_copy;
extern u32 St13_script_cursor2_scripts[];
extern u32 St13_script_cursor2_script;
/* Selects script idx for cursor 2 of the record St13_script_cursor_pair (see Stg_script_cursor1_select): f8 =
 * St13_script_cursor2_scripts[idx] (St13_script_cursor2_script), position f11 = 0, bytes fF = 0 and f10 = -1. */
void Stg_script_cursor2_select(s32 idx) {
    u32 *p = &St13_script_cursor2_scripts[idx];

    St13_script_cursor2_position = 0;
    St13_script_cursor2_byte = 0;
    St13_script_cursor2_byte_copy = -1;
    St13_script_cursor2_script = *p;
}

/* A script cursor pair of the stage (PS1-layout): the byte strings at f4 and f8 (PS1 addresses), a position byte in each (fE, f11), the byte last read from each (fC/fD, fF/f10). */
typedef struct StgByteCur {
    u32 f0;
    u32 first_script;
    u32 second_script;
    u8 first_value;
    u8 fD;
    s8 first_index;
    u8 second_value;
    u8 f10;
    s8 f11;
} StgByteCur;
PS1_LAYOUT(StgByteCur, 0x14);
extern StgByteCur St13_script_cursor_pair[];
/* Advances two byte-string cursors. The first reads the s8 at St13_script_cursor1_script[St13_script_cursor1_position + 1]: 0x7E
 * leaves St13_script_cursor1_position alone, 0x7F resets it to 0, anything else increments it. For the cursor
 * record St13_script_cursor_pair: fC = fD = the byte at f4[fE]; then the s8 at f8[f11 + 1] moves f11 the same
 * way (0x7E stays, 0x7F resets to 0, else +1); fF = f10 = the byte at f8[f11]. Finally pl->f168
 * = fC and pl->f169 = fF. The cursors f4/f8 are 0 until the setters load them (Stg_script_cursor1_select / Stg_script_cursor2_select; the area-2 console's message
 * runs this first, m7-pcplay37): the PS1 then reads low RAM (KUSEG 0), hence PS1_P_LOW (as m7-lowcur1's steppers). */
void Stg_script_cursors_advance(void) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgByteCur *cur = St13_script_cursor_pair;
    s8 c; /* matching: c stays a signed byte (an s32 c changes 20 listing lines and shrinks the function from 232 to 224 bytes) */
    s32 b;

    c = PS1_P_LOW(s8, St13_script_cursor1_script)[*(s8 *)&PS1_RAM_REF(u8, St13_script_cursor1_position) + 1];
    if (c != 0x7E) {
        if (c == 0x7F) {
            PS1_RAM_REF(u8, St13_script_cursor1_position) = 0;
        } else {
            PS1_RAM_REF(u8, St13_script_cursor1_position) = *(s8 *)&PS1_RAM_REF(u8, St13_script_cursor1_position) + 1;
        }
    }
    cur->fD = cur->first_value = PS1_P_LOW(u8, cur->first_script)[cur->first_index];
    c = PS1_P_LOW(s8, cur->second_script)[cur->f11 + 1]; /* NEEDED: `cur->f8` is read again at each of its 2 uses, as the original does: a local for it changes 9 differing lines, size 232 -> 228 B */
    if (c != 0x7E) {
        if (c == 0x7F) {
            cur->f11 = 0;
        } else {
            cur->f11 = cur->f11 + 1;
        }
    }
    b = PS1_P_LOW(u8, cur->second_script)[cur->f11];
    cur->second_value = b;
    pl->f168 = cur->first_value;
    cur->f10 = b;
    pl->f169 = cur->second_value;
}

/* Does nothing (empty body). */
void func_801138B8(void) {}

extern u8 St13_saved_player_byte_170;
extern u8 St13_saved_player_byte_171;

/* On tick one sets player cue 0x81 and saves the two player state
 * bytes before clearing them for the scene. */
void St13_cue_save_player_state_bytes(StgHdlRec *cue) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* matching form: u8 `saved170` (as u32 or s32: 1 differing line, same size); u8 `saved171` (as u32 or s32: 1 differing line, same size) */
    u8 saved170;
    u8 saved171;

    if (((StgRec *)cue)->f10 == 1) {
        saved170 = player->f170;
        saved171 = player->f171;
        player->f448 = 0x81;
        player->f171 = 0;
        player->f170 = 0;
        St13_saved_player_byte_170 = saved170;
        St13_saved_player_byte_171 = saved171;
    }
}

void Stg_script_cursors_advance(void);

/* On tick one sets player cue 0x82 and initializes the two cue tracks.
 * Advances both script cursors on every update. */
void St13_cue_82_advance_script_cursors(StgHdlRec *header) {
    StgRec *cue = (StgRec *)header;

    if (cue->f10 == 1) {
        ((PL_WORK *)Player_work)->f448 = 0x82;
        Stg_script_cursor1_select(0);
        Stg_script_cursor2_select(0);
    }
    Stg_script_cursors_advance();
}

void Camera_init_scene_motion(s32, s32, s32);
extern u32 D_800BC7F0;
extern u8 St13_scene_38_camera_commands[];
extern u8 St13_scene_38_scene_cues[];

/* Zeroes the camera eye offsets and installs the scene's data and cue tables.
 * The scene controller calls this before its script step begins. */
void St13_install_scene_38_script(StgHdlRec *controller) {
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St13_scene_38_camera_commands);
    controller->script_record = PS1_A(St13_scene_38_scene_cues);
}

/* When f08 != 0xFF, calls the function whose address is the second word (index 1) of the table
 * at fA4, with the record. */
void Stg_run_row_handler(StgHdlRec *rec) {
    if (rec->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, rec->script_record)[1])(rec);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32);
void Fade_start_task(u32);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
extern s16 Fade_timer;
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern s8 D_800C356C;
extern s8 D_800C356D[], D_800C3570[], D_800C3571[];

/* The record St13_step_scene_38_exit steps (PS1-layout: a phase byte at 0, the step at 4, a frame countdown at 0xC, the handler-table address at 0xA4). */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad01[0x3];
    u8 step;        /* 0x04 */
    u8 pad05[0x7];
    s32 wait;       /* 0x0C */
    u8 pad10[0x94];
    u32 exit_marker_addr;        /* 0xA4, address of a table (PS1_P) */
} StgGateRec;
PS1_LAYOUT(StgGateRec, 0xA8);

/* Places the player and starts the CD sequence for scene 0x38.
 * After the script reaches step 5, sets flag 0x21 and schedules stage 0x12, area 0. */
void St13_step_scene_38_exit(StgGateRec *gate) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (gate->step) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->savedFix.x = 0x01040000;
            player->savedFix.y = 0xFF9F0000;
            player->savedFix.z = 0xF00000;
            player->fBD |= 0x10;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout: the whole vectors (three words, three halfwords) */
            /* the stores go x, z, y: the order y, z of the plain form changes two lines */
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->savedRot.y = -0x800;
            gate->step++;
        }
        break;
    case 1:
        gate->step++;
        Cd_enqueue_4_id(0x20010020);
        break;
    case 2:
        if (Cd_is_reading() != 0) {
            gate->wait = 5;
            gate->step++;
        }
        break;
    case 3:
        gate->wait--;
        if (gate->wait == 0) {
            gate->step++;
        }
        break;
    case 4:
        Fade_start_task(3);
        St13_install_scene_38_script((StgHdlRec *)gate);
        gate->step++;
        /* fallthrough */
    case 5:
        if (Fade_timer == 0 && (*PS1_P(u8, gate->exit_marker_addr) == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(0xA);
            Sce_flag_set(0x21);
            gate->step = 0xA;
        }
        /* fallthrough */
    case 10:
        Stg_run_row_handler((StgHdlRec *)gate);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (gate->step == 0xA && Fade_timer == 0) {
            D_800C356C = 2;
            Stage_request_stage = 0x12;
            Stage_request_entry = 0;
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            gate->f00 = 0;
            *(u8 *)D_800C3571 = 0xFF; /* u8 store: an s8 store of 0xFF would load -1 */
            *(u8 *)D_800C3570 = 0xFF;
            player->f170 = St13_saved_player_byte_170;
            player->f171 = St13_saved_player_byte_171;
            Cd_enqueue_2(0, 1, 0);
            Actor_work_clear(Player_work);
            gate->step = 0;
        }
        break;
    }
}

extern u32 St13_anim_handlers[];

/* The animation-record dispatcher (the stage's Stg_anim_run copy): runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St13_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_anim_handlers[obj->f08])(obj);
}

extern u32 St13_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *a);

/* Slot 0 of the animation-record table (Stg_anim_run): loads the script and enters state 1.
 * Starts the animation script of an st13 object: script and entry are loaded from St13_anim_scripts[script_id], the tick counters are reset, the current image address
 * comes from the first command and the image table D_800AD168; if Stg_anim_advance says the script is already over, the object is freed (Pool_defer_classC0_free). Sets f08 to 1.
 * Argument: the object record. No return value. */
void Stg_anim_start(StgRec *obj) {
    StgAnimCmd *cur, *first;
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = St13_anim_scripts[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)obj)) {
        Pool_defer_classC0_free((u8 *)obj);
    }
    ((StgAnim *)obj)->mode = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* Slot 1 of the animation-record table (Stg_anim_run): steps the commands and the palette.
 * Increments f0D; when f0C < (s8)f0D, calls Stg_anim_advance(rec) and, if it is nonzero,
 * Pool_defer_classC0_free(rec). Always then calls Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 St13_anim_palette_bases[];
extern u16 St13_anim_palette_fades[];
extern u16 St13_anim_palette_counts[];
/* The palette step of the animation record (called by Stg_anim_update).
 * The variable-count sibling of the 16-colour palette step, on the D_8011D10C scripts: the table entry is {u16 palette slot, u16 colour count, u16 fade flag}; with the flag
 * it fades that many colours from the previous frame's palette to the current one by ticks_shown of entry_ticks, else it copies the previous
 * colours once (count / 16 words).
 * The same function as st00's Stg_anim_palette_step (identical asm: tools/families.py). */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions in st08, st0b (text_8010A110.c), st0d, st14, st15, st16, st17, st1a and st1d:
     * the same 48 B frame in the built objects, ra saved at sp+40 and nothing else live in it (no register saves, no spills), so the original frame
     * is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St13_anim_palette_bases[a->script_id * 3];
    s32 fade = St13_anim_palette_fades[a->script_id * 3];
    s32 n = St13_anim_palette_counts[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop: one local for this read and the one after the loop gives 39 differing lines (500 -> 496 B) */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed: all-u32 changes the constant's hoist (26 differing lines, 496 B), the cast on both terms 20 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* The command step of the animation record (called by Stg_anim_update).
 * Anim step. prev_image = cur_image. With the current command's ctl byte (s8) negative: -1
 * returns -1 when entry_ticks == ticks_shown (else the entry is kept); any other negative value
 * sets entry = script + (ctl & 0x7F) * 4. Non-negative ctl advances entry by 4. Then, unless it
 * returned, reloads from the entry: entry_ticks = dur, ticks_shown = 0, cur_image = D_800AD168 +
 * (lo + (hi << 8)) * 2, and returns 0. */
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

extern u32 St13_tile_variant_state_rows[];

/* Calls the function whose address is word f08 of the table St13_tile_variant_state_rows[f03] (a PS1 address),
 * with the record. */
void Stg_variant_state_dispatch(ObjHdr *o) {
    StgRec *r = (StgRec *)o;

    PS1_FN(StgFn, PS1_P(u32, St13_tile_variant_state_rows[r->f03])[r->f08])(r);
}

extern s32 St13_tile_script_node_keys[];
extern u32 St13_tile_scripts[];

/* Initial phase of an st13 object (reached through the table St13_tile_variant_state_rows[f03][f08]): looks up a node with Stage_hed_find_node for St13_tile_script_node_keys[f03] and stores it in f20; with none the object
 * is freed (Pool_defer_classC0_free). Otherwise sets f0C by kind f03 (0 -> 0, 2 -> 3, else 1), clears f0D, takes f0E from the first byte of St13_tile_scripts[f0C] and moves to the next phase (f08++).
 * Argument: the object record. No return value. */
void Stg_tile_script_init(StgRec *obj) {
    s32 node;

    node = Stage_hed_find_node(St13_tile_script_node_keys[obj->f03]);
    obj->f20 = node;
    if (node == 0) {
        Pool_defer_classC0_free((u8 *)obj);
        return;
    }
    if (obj->f03 == 0) {
        obj->f0C = 0;
    } else if (obj->f03 == 2) {
        obj->f0C = 3;
    } else {
        obj->f0C = 1;
    }
    obj->f0D = 0;
    obj->f0E = *PS1_P(u8, St13_tile_scripts[obj->f0C]);
    obj->f08++;
}

/* When Sce_flag_test(0x60D) is nonzero: sets f09 = 0 and increments f08. */
void Stg_tile_script_wait_flag_60D(StgRec *rec) {
    if (Sce_flag_test(0x60DU) != 0) {
        rec->f09 = 0;
        rec->f08 =  (rec->f08 + 1);
    }
}
