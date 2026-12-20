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
#include "plwork.h"
#include "actorhelpers.h"
#include "stage_id.h"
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
extern u8 St09_turn_choice_weights[];
s32 Stg_turn_pick_weighted(StgRec *arg0);
void St09_defer_record_3C0_free_5D20(StgRec *arg0);
void St09_hit_pause_4_frames(StgRec *arg0);
u8 *Pool_take_small_effect(void);
s32 Contact_move_actor(u8 *rec);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void St09_step_actor_impact_lunge(StgRec *arg0);
extern u8 St09_mode_pick_weights[];
s32 St09_mode_pick_weighted(StgRec *arg0);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St09_actor_with_children_modes[];
void Stg_actor_with_children_step(StgRec *arg0);
extern u32 St09_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *h);
void St09_defer_record_3C0_free_8098(StgRec *h);
void Player_post_request(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;
void Stg_step_husband_dialogue_cue(StgRec *arg0);
void St09_defer_record_3C0_free_8C70(u8 *arg0);
extern u8 St09_reaction_weights[];
s32 Stg_react_pick_weighted(StgRec *arg0);
extern u32 St09_actor_slot_handlers[];
typedef void StgFnV1(StgRec *, s32);
void Stg_actor_slot_run(ObjHdr *h);
s32 Chase_step_toward_player(void *arg0, u8 *arg1);
extern u32 St09_interactive_object_handlers[];
typedef void StgU8Fn(u8 *);
void Stg_interactive_object_run(StgRec *arg0, s32 arg1);
void St09_defer_record_3C0_free_A9B0(u8 *arg0);
void St09_defer_record_3C0_free_B998(u8 *arg0);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
extern u32 St09_close_range_states[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
s32 Record_height_probe(u8 *rec);
extern u32 St09_actor_hop_handlers[];
void Stg_actor_hop_step(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(u8 *arg0);
extern u32 St09_chase_actor_states[];
void Stg_actor_run(ObjHdr *h);
extern u32 St09_dash_states[];
void Stg_dispatch_state_b(StgRec *arg0);
void Stg_actor_hit_hop_launch(StgRec *);
void Stg_actor_hit_hop_land(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_idle_chase_actor_7(StgRec *arg0);
void St09_defer_record_3C0_free_E460(StgRec *arg0);
s32 Stg_enemy_hit_step(StgRec *);
extern u32 St09_ground_object_mode2_phases[];
void Stg_ground_obj_mode2_run(StgRec *arg0);
s8 Stg_ground_obj_take_push_hit(StgRec *);
extern u32 St09_ground_object_mode3_phases[];
void Stg_ground_obj_mode3_run(StgRec *arg0);
extern u32 St09_ground_object_mode5_phases[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
extern u32 St09_two_child_actor_handlers[];
void Stg_two_child_actor_update(ObjHdr *h);
void Hud_row_remove_object(void *);
s32 Stg_take_hit_mark_children(StgRec *);
void Sce_flag_set(u32 n);
extern u32 St09_two_child_actor_mode_handlers[];
extern s8 Game_stage[];
void Stg_two_child_actor_step_hud(StgRec *arg0);
/* The sub-record at 0x4E0 of the record Stg_ground_slam_with_children steps (PS1-layout: only the fields seen): a flag halfword, a frame countdown, a spare halfword
 * and the addresses of two linked objects (StgRec). */
typedef struct {
    u16 flags;        /* 0x00 */
    u8 pad02[0x2];
    u16 timer;        /* 0x04 */
    u8 pad06[0x2];
    s16 attr;        /* 0x08 */
    s16 flinch_damage;        /* 0x0A */
    u8 pad0C[0x8];
    u32 hit_word;        /* 0x14, the hit word (0x4F4): low 24 bits the damage, bits 27-28 hit flags */
    u8 pad18[0x1C];
    u32 child_a;        /* 0x34, address of an object (a StgRec) */
    u32 child_b;        /* 0x38, address of an object (a StgRec) */
} StgSeq4E0;
PS1_LAYOUT(StgSeq4E0, 0x3C);
extern u16 St09_defeat_burst_yaw_offsets[];
s32 Bearing_in_windows_vec(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);
void Pool_defer_class40_free(u8 *arg0);
/* Defeat state (entry 5 of its kind's f09 table) of an actor with two linked child records (+0x4E0 group, +0x34/+0x38):
 * kind 5 bursts at its f180 points every fourth frame, then it sinks while turning until the ground hit (Contact_move_actor),
 * stops the children and bursts again; once both children report done (f0E mask 1) it releases itself and them
 * (Hud_row_remove_object, Pool_defer_class40_free, Pool_defer_class60_free) and drops a pickup row (Stage_pickup_drop_row). Also in st00. */
void Stg_defeat_bursts_sink_release(StgRec *actor) {
    StgSeq4E0 *seq;
    StgFx *effect;
    StgPos saved_pos;
    StgPos32 saved_fix;
    PL_WORK *player;
    StgRec *linked;
    s16 i; /* s16 needed: s32 is 96 differing lines, 1208 -> 1188 B; asm: `sll v0,s2,16; sra v0,v0,16` narrows the counter (s2/v0) that an addiu steps */
    u32 frames;
    u16 step; /* u16 needed: u32 or s32 is 2 differing lines */

    seq = (StgSeq4E0 *)((u8 *)actor + 0x4E0); /* PS1-layout: sub-record behind the record */
    player = (PL_WORK *)Player_work;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->f0B = 0;
        seq->timer = 0x12;
    case 1:
        frames = seq->timer - 1;
        seq->timer = frames;
        if ((s16)frames < 0) { /* (s16) kept: without it 22 differing lines, 1208 -> 1164 B */
            actor->state = 2;
            actor->anim_id = 4;
            actor->prev_anim_id = 0xFF;
            seq->timer = 4;
            goto case2;
        }
        if ((frames & 3) == 0) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 5;
                effect->kind = 0x80;
                effect->f3 = 0x40;
                saved_pos = actor->pos;
                saved_fix = ((StgMove *)actor)->fix;
                actor->f56 = (actor->f56 + St09_defeat_burst_yaw_offsets[actor->f0B]) & 0xFFF;
                actor->pos = *(StgPos *)&actor->f180[actor->f0B];
                Actor_move_by_heading((u8 *)actor, 0xB40, 0, 0);
                effect->pos = actor->pos;
                actor->pos = saved_pos;
                ((StgMove *)actor)->fix = saved_fix;
                actor->f56 = (actor->f56 - St09_defeat_burst_yaw_offsets[actor->f0B]) & 0xFFF;
            }
            actor->f0B = actor->f0B + 1;
        }
        break;
    case 2:
    case2:
        seq->timer = seq->timer - 1;
        if ((s16)seq->timer >= 0) { /* (s16) kept: without it 29 differing lines, 1208 -> 1132 B */
            break;
        }
        actor->state = 3;
        actor->vel_y = 0;
        actor->accel_y = 4;
        for (i = 6; i < 12; i++) {
            *(s8 *)((u8 *)actor + ((u32)(s32)i << 2) + 0xFB) = -1; /* PS1-layout: the top byte of the word at 0xF8 + 4 * i */
        }
    case 3:
        Actor_move_by_heading((u8 *)actor, 0, actor->vel_y * 16, 0); /* f46 is read twice, not cached: a local changes 43 lines, 1208 -> 1204 B */
        step = actor->vel_y;
        step = step + actor->accel_y;
        actor->vel_y = step;
        actor->f20 = (u32)(*(u16 *)&actor->pos.y = actor->pos.y - 0x46) << 16; /* the stored halfword, shifted up: the original shifts the register it stored */
        if (Contact_move_actor((u8 *)actor) & 0x1000) {
            actor->f00 &= 0xFD;
            i = Bearing_in_windows_vec((VECTOR *)&player->fix, (s32)player->rot.y, 0x800, (VECTOR *)&((StgMove *)actor)->fix, actor->f56, 0x400);
            linked = PS1_P(StgRec, seq->child_a);
            if (!(linked->f0E & 1)) { /* linked->f0E is read four times, not cached: a local changes 6 lines, 1208 -> 1196 B */
                linked->f09 = ((linked->f0E & 0x10) || i != 0) ? 2 : 1;
            }
            linked = PS1_P(StgRec, seq->child_b);
            if (!(linked->f0E & 1)) {
                linked->f09 = ((linked->f0E & 0x10) || i != 0) ? 2 : 1;
            }
            ((StgStateHw *)PS1_P(StgRec, seq->child_a))->state_f0B = 0;
            ((StgStateHw *)PS1_P(StgRec, seq->child_b))->state_f0B = 0;
            for (i = 0; i < 6; i++) {
                effect = (StgFx *)Pool_take_small_effect();
                if (effect == NULL) {
                    break;
                }
                effect->flag = 5;
                effect->kind = 0x80;
                effect->f3 = 0x40;
                effect->pos = *(StgPos *)&actor->f180[i];
                *(s8 *)((u8 *)actor + ((u32)(s32)i << 2) + 0xFB) = -1; /* PS1-layout */
            }
            actor->state = 4;
        }
        actor->f20 = (u32)(*(u16 *)&actor->pos.y = actor->pos.y + 0x46) << 16;
        break;
    case 4:
        if ((PS1_P(StgRec, seq->child_a)->f0E & 1) && (PS1_P(StgRec, seq->child_b)->f0E & 1)) {
            Hud_row_remove_object((u8 *)actor);
            Pool_defer_class40_free((u8 *)actor);
            Pool_defer_class60_free((u8 *)PS1_P(StgRec, seq->child_a));
            Pool_defer_class60_free((u8 *)PS1_P(StgRec, seq->child_b));
            Stage_pickup_drop_row(actor, &actor->f180[0], actor->f03);
        }
        break;
    }
}

#include "distbyte.h"
extern s16 St09_ground_slam_child_effect_offsets[3];


/* Entry 6 of the two-child actor's f09 table: a wind-up (animation 0xB, sound 0xBF) that cues both children (f09 3),
 * then the slam: kind 5 effects at points ahead of it, a distance-scaled shake (Camera_set_shake_from_distance) and sound 0xC1, and a
 * timed recovery before the done flag. Also in st00. */
void Stg_ground_slam_with_children(StgRec *r) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;

    t = (StgSeq4E0 *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0xB;
        t->timer = 0xD;
        t->attr = 0;
        Sound_queue_command_at(0xBF, &r->pos);
        /* fallthrough */
    case 1:
        t->timer = t->timer - 1;
        if ((s16)t->timer >= 0) {
            break;
        }
        r->state = 2;
        t->timer = 0xA;
        PS1_P(StgRec, t->child_a)->f09 = 3;
        PS1_P(StgRec, t->child_b)->f09 = 3;
        ((StgStateHw *)PS1_P(StgRec, t->child_a))->state_f0B = 0;
        ((StgStateHw *)PS1_P(StgRec, t->child_b))->state_f0B = 0;
        /* fallthrough */
    case 2:
        t->timer = t->timer - 1;
        if ((s16)t->timer >= 0) {
            break;
        }
        r->state = 3;
        r->anim_id = r->anim_id + 1;
        t->timer = 0x14;
        Sound_queue_command_at(0xC0, &r->pos);
        /* fallthrough */
    case 3:
        t->timer = t->timer - 1;
        if ((s16)t->timer < 0) {
            r->state = 4;
            t->timer = 0xA;
            goto count_pause;
        }
        if ((s16)t->timer == 3) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x42;
                    Actor_move_by_heading((u8 *)r, St09_ground_slam_child_effect_offsets[i], 0, 0);
                    fx->pos = ((StgMove *)r)->pos;
                    ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                    ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&r->pos);
            Sound_queue_command_at(0xC1, &r->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->timer = t->timer - 1;
        if ((s16)t->timer >= 0) {
            break;
        }
        r->state = 5;
        r->anim_id = r->anim_id + 1;
        t->timer = 0xF;
        /* fallthrough */
    case 5:
        t->timer = t->timer - 1;
        if ((s16)t->timer < 0) {
            t->flags = t->flags | 1;
        }
        break;
    }
}

extern s16 St09_ground_slam_midpoint_effect_offsets[3];

/* Entry 13 of the two-child actor's f09 table: the slam of Stg_ground_slam_with_children (effects with f0D 2, its own
 * offset table); at the end a close player gets another slam (f09 3, then 0xD), otherwise it goes to
 * Stg_turn_to_box_midpoint (f09 0xA, f0D 8). Also in st00. */
void Stg_ground_slam_then_midpoint(StgRec *r) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;
    s32 prev;

    t = (StgSeq4E0 *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 0xB;
        t->timer = 0xD;
        t->attr = 0;
        Sound_queue_command_at(0xBF, &r->pos);
        /* fallthrough */
    case 1:
        t->timer = t->timer - 1;
        if ((s16)t->timer >= 0) {
            break;
        }
        r->state = 2;
        t->timer = 0xA;
        PS1_P(StgRec, t->child_a)->f09 = 3;
        PS1_P(StgRec, t->child_b)->f09 = 3;
        ((StgStateHw *)PS1_P(StgRec, t->child_a))->state_f0B = 0;
        ((StgStateHw *)PS1_P(StgRec, t->child_b))->state_f0B = 0;
        /* fallthrough */
    case 2:
        t->timer = t->timer - 1;
        if ((s16)t->timer >= 0) {
            break;
        }
        r->state = 3;
        r->anim_id = r->anim_id + 1;
        t->timer = 0x14;
        Sound_queue_command_at(0xC0, &r->pos);
        /* fallthrough */
    case 3:
        t->timer = t->timer - 1;
        if ((s16)t->timer < 0) {
            r->state = 4;
            t->timer = 0xA;
            goto count_pause;
        }
        if ((s16)t->timer == 3) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    Actor_move_by_heading((u8 *)r, St09_ground_slam_midpoint_effect_offsets[i], 0, 0);
                    fx->pos = ((StgMove *)r)->pos;
                    ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
                    ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&r->pos);
            Sound_queue_command_at(0xC1, &r->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->timer = t->timer - 1;
        if ((s16)t->timer >= 0) {
            break;
        }
        r->state = 5;
        r->anim_id = r->anim_id + 1;
        t->timer = 0xF;
        /* fallthrough */
    case 5:
        t->timer = t->timer - 1;
        if ((s16)t->timer < 0) {
            if ((u32)r->f80 <= 0xC7FFF) {
                prev = r->prev_anim_id; /* read in each arm, as the original loads it before the stores */
                r->f09 = 3;
                r->f0D = 0xD;
            } else {
                prev = r->prev_anim_id;
                r->f09 = 0xA;
                r->f0D = 8;
            }
            ((StgStateHw *)r)->state_f0B = 0;
            r->anim_id = prev;
        }
        break;
    }
}

s32 Bearing_in_opposed_windows_vec(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);

/* The sub-record at 0x4E0 of the actors Stg_cue_children_and_wait and Stg_cue_children_then_midpoint step (PS1-layout: only the fields seen): a flag halfword, a frame countdown, a halfword set
 * at the end, and the addresses of two linked objects (StgRec) and a halfword after them. */
typedef struct {
    u16 flags;        /* 0x00 */
    u8 pad02[0x2];
    u16 timer;        /* 0x04 */
    u16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    u8 pad0A[0x2A];
    u32 child_a;        /* 0x34, address of an object (a StgRec) */
    u32 child_b;        /* 0x38, address of an object (a StgRec) */
    u16 f3C;        /* 0x3C (the type is padded to 0x40) */
} StgSeqDoor;
PS1_LAYOUT(StgSeqDoor, 0x40);

/* Entry 7 of the two-child actor's f09 table: animation 6 and sound 0xC3, then a countdown that cues both children (their
 * f09 4, sound 0xC4) unless the player leaves its window; it waits for the children's flags (4, then 2) and ends in f09 2
 * or 3 by the player's bearing. Also in st00. */
void Stg_cue_children_and_wait(StgRec *r) {
    StgSeqDoor *seq;
    PL_WORK *pl;

    seq = (StgSeqDoor *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    pl = (PL_WORK *)Player_work;
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 6;
        seq->timer = 0x32;
        seq->f08 = 0;
        seq->flags &= 0xFFFB;
        Sound_queue_command_at(0xC3, &r->pos);
    case 1:
        seq->timer = seq->timer - 1;
        if ((s16)seq->timer < 0) {
            r->state = 2;
            r->anim_id = r->anim_id + 1;
            seq->timer = 0x14;
            /* falls through: state 1 ends by running state 2's code */
        } else {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C) /* PS1-layout: the 16-byte view from +0x1C of the record */, r->f56, 0x100, (VECTOR *)((u8 *)pl + 0x1C) /* PS1-layout: the same view of the player */, pl->rot.y, 0x800) == 0) {
                r->state = 4;
                r->anim_id = 9;
                seq->timer = 0xB;
                break;
            }
            if ((s16)seq->timer == 8) {
                StgRec *obj;

                obj = PS1_P(StgRec, seq->child_a);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                obj = PS1_P(StgRec, seq->child_b);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                ((StgStateHw *)PS1_P(StgRec, seq->child_a))->state_f0B = 0;
                ((StgStateHw *)PS1_P(StgRec, seq->child_b))->state_f0B = 0;
                Sound_queue_command_at(0xC4, &r->pos);
            }
            break;
        }
    case 2:
        if ((s16)seq->timer != 0) { /* (s16): the original tests the countdown with lh; without the cast it is lhu (1 differing line) */
            goto count_down; /* the countdown step is shared by states 2 and 3 */
        }
        if ((PS1_P(StgRec, seq->child_a)->f0E & 5) && (PS1_P(StgRec, seq->child_b)->f0E & 5)) {
            r->state = 3;
            r->anim_id = r->anim_id + 1;
            seq->timer = 0xA;
            *(s8 *)&PS1_P(StgRec, seq->child_a)->f0E &= ~4; /* s8 view of the byte: with u8 the mask folds into andi 0xFB, the original loads -5 into a register */
            *(s8 *)&PS1_P(StgRec, seq->child_b)->f0E &= ~4;
            /* falls through: state 2 ends by running state 3's code */
        } else {
            if ((s16)seq->timer != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
                goto count_down;
            }
            break;
        }
    case 3:
        if ((s16)seq->timer != 0) {
            goto count_down;
        }
        if ((PS1_P(StgRec, seq->child_a)->f0E & 3) && (PS1_P(StgRec, seq->child_b)->f0E & 3)) {
            r->state = 4;
            r->anim_id = r->anim_id + 1;
            seq->timer = 0xB;
            *(s8 *)&PS1_P(StgRec, seq->child_a)->f0E &= ~2; /* s8 view of the byte, as above (the original loads -3 into a register) */
            *(s8 *)&PS1_P(StgRec, seq->child_b)->f0E &= ~2;
            /* falls through: state 3 ends by running state 4's code */
        } else {
            if ((s16)seq->timer != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
count_down:
                seq->timer = seq->timer - 1;
                break;
            }
            PS1_P(StgRec, seq->child_a)->f0E |= 8;
            PS1_P(StgRec, seq->child_b)->f0E |= 8;
            break;
        }
    case 4:
        seq->timer = seq->timer - 1;
        if ((s16)seq->timer < 0) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C) /* PS1-layout: the 16-byte view from +0x1C of the record */, r->f56, 0x80, (VECTOR *)((u8 *)pl + 0x1C) /* PS1-layout: the same view of the player */, pl->rot.y, 0x800) != 0) {
                r->f09 = 2;
            } else {
                r->f09 = 3;
                r->f0D = 2;
            }
            ((StgStateHw *)r)->state_f0B = 0; /* the state byte and the byte after it cleared as one halfword */
            seq->f06 = 0x3C;
            seq->flags |= 4;
        }
        break;
    }
}

/* Entry 12 of the two-child actor's f09 table: the sequence of Stg_cue_children_and_wait (cue both children, wait for
 * their flags), ending instead in f09 0xA (Stg_turn_to_box_midpoint) with f0D 8. Also in st00. */
void Stg_cue_children_then_midpoint(StgRec *r) {
    StgSeqDoor *seq;
    PL_WORK *pl;

    seq = (StgSeqDoor *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    pl = (PL_WORK *)Player_work;
    switch (r->state) {
    case 0:
        r->state = 1;
        r->anim_id = 6;
        seq->timer = 0x32;
        seq->f08 = 0;
        seq->flags &= 0xFFFB;
        Sound_queue_command_at(0xC3, &r->pos);
    case 1:
        seq->timer = seq->timer - 1;
        if ((s16)seq->timer < 0) {
            r->state = 2;
            r->anim_id = r->anim_id + 1;
            seq->timer = 0x14;
            /* falls through: state 1 ends by running state 2's code */
        } else {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)r + 0x1C) /* PS1-layout: the 16-byte view from +0x1C of the record */, r->f56, 0x100, (VECTOR *)((u8 *)pl + 0x1C) /* PS1-layout: the same view of the player */, pl->rot.y, 0x800) == 0) {
                r->state = 4;
                r->anim_id = 9;
                seq->timer = 0xB;
                break;
            }
            if ((s16)seq->timer == 8) {
                StgRec *obj;

                obj = PS1_P(StgRec, seq->child_a);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                obj = PS1_P(StgRec, seq->child_b);
                if (!(obj->f0E & 1)) {
                    obj->f09 = 4;
                }
                ((StgStateHw *)PS1_P(StgRec, seq->child_a))->state_f0B = 0;
                ((StgStateHw *)PS1_P(StgRec, seq->child_b))->state_f0B = 0;
                Sound_queue_command_at(0xC4, &r->pos);
            }
            break;
        }
    case 2:
        if ((s16)seq->timer != 0) { /* (s16): the original tests the countdown with lh; without the cast it is lhu (1 differing line) */
            goto count_down; /* the countdown step is shared by states 2 and 3 */
        }
        if ((PS1_P(StgRec, seq->child_a)->f0E & 5) && (PS1_P(StgRec, seq->child_b)->f0E & 5)) {
            r->state = 3;
            r->anim_id = r->anim_id + 1;
            seq->timer = 0xA;
            *(s8 *)&PS1_P(StgRec, seq->child_a)->f0E &= ~4; /* s8 view of the byte: with u8 the mask folds into andi 0xFB, the original loads -5 into a register */
            *(s8 *)&PS1_P(StgRec, seq->child_b)->f0E &= ~4;
            /* falls through: state 2 ends by running state 3's code */
        } else {
            if ((s16)seq->timer != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
                goto count_down;
            }
            break;
        }
    case 3:
        if ((s16)seq->timer != 0) {
            goto count_down;
        }
        if ((PS1_P(StgRec, seq->child_a)->f0E & 3) && (PS1_P(StgRec, seq->child_b)->f0E & 3)) {
            r->state = 4;
            r->anim_id = r->anim_id + 1;
            seq->timer = 0xB;
            *(s8 *)&PS1_P(StgRec, seq->child_a)->f0E &= ~2; /* s8 view of the byte, as above (the original loads -3 into a register) */
            *(s8 *)&PS1_P(StgRec, seq->child_b)->f0E &= ~2;
            /* falls through: state 3 ends by running state 4's code */
        } else {
            if ((s16)seq->timer != 0) { /* tested again here, as the original does; (s16) for lh, the plain u16 test is 1 differing line */
count_down:
                seq->timer = seq->timer - 1;
                break;
            }
            PS1_P(StgRec, seq->child_a)->f0E |= 8;
            PS1_P(StgRec, seq->child_b)->f0E |= 8;
            break;
        }
    case 4:
        seq->timer = seq->timer - 1;
        if ((s16)seq->timer < 0) {
            r->f09 = 0xA;
            r->f0D = 8;
            ((StgStateHw *)r)->state_f0B = 0; /* the state byte and the byte after it cleared as one halfword */
            seq->f06 = 0x3C;
            seq->f3C = 0x78;
            seq->flags |= 4;
        }
        break;
    }
}

extern s16 St09_entry_box_a_x[];
extern s16 St09_entry_box_a_z;
extern s16 St09_entry_box_a_width;
extern s16 St09_entry_box_a_depth;
extern s16 St09_entry_box_b_x[];
extern s16 St09_entry_box_b_z;
extern s16 St09_entry_box_b_width;
extern s16 St09_entry_box_b_depth;
extern u8 St09_four_point_route_a[];
extern u8 St09_four_point_route_b[];

/* The sub-record at 0x4E0 of the record as Stg_wait_player_in_entry_box sees it (PS1-layout: offsets from 0x4E0 in the comments, 0x44 bytes). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x2];
    s16 timer;        /* 0x04 */
    u8 pad6[0x2];
    s16 attr;        /* 0x08, record 0x4E8 */
    u8 padA[0x34];
    s16 route_index;        /* 0x3E */
    u32 route;        /* 0x40, address of a data table */
} Stg4E0View;
PS1_LAYOUT(Stg4E0View, 0x44);

/* Waits until the player stands in one of two rectangles of the stage's data; then starts f09 9 (animation 2,
 * countdown 0x20) facing in from that side (heading 0, or 0x800 with pos.z + 0x200) with that side's path table in the
 * +0x4E0 group (+0x3E, +0x40). Also in st00. */
void Stg_wait_player_in_entry_box(StgRec *r) {
    PL_WORK *pl;
    u32 st = r->state; /* read before the player pointer is formed (matching: the plain switch (arg0->state) loads it after) */
    s16 *r1; /* the rectangle's address is formed in each test (matching: it is also the base of the table address stored below) */
    s16 *r2;
    s32 dx; /* both offsets are computed before the first test (matching order) */
    s32 dz;
    Stg4E0View *sub = (Stg4E0View *)((u8 *)r + 0x4E0); /* PS1-layout */

    pl = (PL_WORK *)Player_work;
    switch (st) {
    case 0:
        r->state = 1;
        r->anim_id = 0;
        sub->attr = 0;
        /* fall through */
    case 1:
        r1 = St09_entry_box_a_x;
        /* `pl->pos.x` is read 2 times: cached in a local it gives 65 differing lines (372 -> 388 B) (formlint) */
        dx = pl->pos.x - *r1;
        /* `pl->pos.z` is read 2 times: cached in a local it gives 69 differing lines (372 -> 388 B) (formlint) */
        dz = pl->pos.z - St09_entry_box_a_z;
        if ((u32)dx < (u32)St09_entry_box_a_width && (u32)dz < (u32)St09_entry_box_a_depth) {
            r->f09 = 9;
            r->state = 1;
            r->anim_id = 2;
            sub->timer = 0x20;
            sub->flags &= 0xFFFB;
            r->f56 = 0;
            sub->route_index = 3;
            sub->route = PS1_A(r1) - 0x70 /* PS1-layout: the table St09_four_point_route_a, 0x70 bytes before the rectangle */;
            return;
        }
        r2 = St09_entry_box_b_x;
        dx = pl->pos.x - *r2;
        dz = pl->pos.z - St09_entry_box_b_z;
        if ((u32)dx < (u32)St09_entry_box_b_width && (u32)dz < (u32)St09_entry_box_b_depth) {
            r->f09 = 9;
            r->state = 1;
            r->anim_id = 2;
            r->pos.z += 0x200;
            r->f24 = (u32)(u16)r->pos.z << 0x10;
            sub->timer = 0x20;
            sub->flags &= 0xFFFB;
            r->f56 = 0x800;
            sub->route_index = 1;
            sub->route = PS1_A(r2) - 0x4C /* PS1-layout: the table St09_four_point_route_b, 0x4C bytes before the rectangle */;
        }
        return;
    }
}


extern u32 Stage_class_40_kind_table;
s32 Player_disable_hits_if_alive(void);

#define HIT_TAB_BYTE9(rec) (PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + (rec)->f02 * 4))[(rec)->f03 * 0x10 + 9]) /* PS1-layout: byte +9 of the 16-byte entry (f03) of the table (f02) */

/* Hit test of the two-child actor (its +0x4E0 group): a hit word whose low 24 bits are the damage and with mask
 * 0x18000000 takes it from f6E (f09 4 at 0, except in the opening ruin where Player_disable_hits_if_alive keeps it alive), flashes it
 * (f15E 0x7FFF), marks both linked children (f0E mask 0x20) and plays 0xA0 or 0xA2; other hits play 0xA3. Returns 1.
 * Also in st00. */
s32 Stg_take_hit_mark_children(StgRec *r) {
    StgSeq4E0 *t = (StgSeq4E0 *)((u8 *)r + 0x4E0); /* PS1-layout: sub-record behind the record */
    u32 w;
    s32 dmg;
    s32 nhp;
    s32 lim;
    s32 id;

    w = t->hit_word;
    dmg = w & 0x00FFFFFF; /* the damage in the low 24 bits (not an OT link) */
    if (dmg != 0) {
        if (w & 0x18000000) {
            r->fB2 = r->f6E;
            r->f6E -= dmg;
            nhp = r->f6E;
            if (nhp <= 0) {
                if (Game_stage[0] != STAGE_OPENING_RUIN) {
                    r->f6E = 0;
                    t->flags = (t->flags & 0xFFFD) | 4;
                    dmg = HIT_TAB_BYTE9(r);
                    r->f09 = 4;
                    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                } else if (Player_disable_hits_if_alive() != 0) {
                    r->f6E = 0;
                    t->flags &= 0xFFFD;
                } else {
                    r->f6E = 1;
                }
            }
            if (t->flags & 4) {
                t->flinch_damage += (dmg < 10) ? 10 : dmg;
                lim = HIT_TAB_BYTE9(r) * 4;
                if ((dmg < lim) && (t->flinch_damage < lim)) {
                    Sound_queue_command_at(0xA0, &r->pos);
                } else {
                    Sound_queue_command_at(0xA2, &r->pos);
                    r->f09 = 4;
                    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
                    t->flinch_damage = 0;
                }
            } else {
                lim = HIT_TAB_BYTE9(r) * 4;
                id = 0xA2;
                if (dmg < lim) {
                    id = 0xA0;
                    if (t->flinch_damage >= lim) {
                        id = 0xA2;
                    }
                }
                Sound_queue_command_at(id, &r->pos);
            }
            r->f15E = 0x7FFF;
            PS1_P(StgRec, t->child_a)->f0E |= 0x20;
            PS1_P(StgRec, t->child_b)->f0E |= 0x20;
        } else {
            Sound_queue_command_at(0xA3, &r->pos);
        }
    }
    return 1;
}

void Hit_queue_target(u8 *);
extern u32 St09_throwable_handlers[];

/* The display block at +0x90 of the throwable and enemy-shot records (offsets from the record start; PS1-layout): the trail position x/y/z
 * halfwords at +0x90..+0x94 (Stg_throwable_run reads them, Stg_throwable_launch, Stg_throwable_break, Stg_throwable_draw_still, Stg_enemy_shot_init
 * and the Stg_enemy_shot_fly_* handlers write them), the two shape bytes at +0x96/+0x97 (written by the same handlers from their frame tables), the
 * halfword at +0x98 (set to 0x20/0x30 at set-up, read back plus 0x10 by the fly handlers), the frame counter at +0x9A (Stg_enemy_shot_init clears it,
 * the fly handlers step it by 8) and the word at +0x9C (StgRec f9C: the launch speed in Stg_throwable_launch, the hit flags the fly handlers
 * test; its address goes to Nearobj_append_single from Stg_throwable_run and the fly handlers).
 * The same block as st1d's StgTail90 (include/ovl/st1d_decls.h). */
typedef struct {
    u8 pad0[0x90];
    u16 sample_x;        /* 0x90 */
    u16 sample_y;        /* 0x92 */
    u16 sample_z;        /* 0x94 */
    u8 shape_u;         /* 0x96 */
    u8 shape_v;         /* 0x97 */
    u16 base_radius;        /* 0x98 */
    u16 frame_phase;        /* 0x9A */
    u8 pad9C[0x4];  /* 0x9C, the word below: reached only by address (Nearobj_append_single uses 8 bytes from it) */
} St09Tail90;
PS1_LAYOUT(St09Tail90, 0xA0);

/* Per-frame wrapper: calls the handler St09_throwable_handlers[f08] with the record; when f03 mask 1 is clear, f0F + 1, and in every case f0F = 0 when it is 6; copies the halfwords at +0x90/+0x92/+0x94 into an 8-byte source and, with f03 mask 1 clear, calls Nearobj_append_single (mode 0x4000 when state != 0, otherwise 0x8000, 0x20, f01, the +0x9C area) and Hit_queue_target; ends with Shadow_queue_actor(0x3C, 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row St09_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u16 src[4]; /* the 8-byte position source Nearobj_append_single reads: x, y, z and one unwritten halfword */

    PS1_FN(StgFn, St09_throwable_handlers[rec->f08])(rec);
    if (!(rec->f03 & 1)) {
        rec->f0F++;
    }
    if (*(s8 *)&rec->f0F == 6) {
        rec->f0F = 0;
    }
    src[0] = ((St09Tail90 *)rec)->sample_x;
    src[1] = ((St09Tail90 *)rec)->sample_y;
    src[2] = ((St09Tail90 *)rec)->sample_z;
    PS1_RESIDUE(src[3]);
    if (!(rec->f03 & 1)) {
        /* the call is repeated in each arm: one call with a shared mode local compiles differently */
        if (rec->state != 0) {
            Nearobj_append_single((u8 *)src, 0x20, 0, 0x4000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, 0x08000000, 0, 0x80);
        } else {
            Nearobj_append_single((u8 *)src, 0x20, 0, 0x8000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, 0x08000000, 0, 0x80);
        }
        Hit_queue_target((u8 *)rec);
    }
    Shadow_queue_actor((u8 *)rec, 0x3C, 0x200, 0);
}

void Math_round_fixed_to_s16(s32 *, s16 *);
/* Six animation frames, each with a pair of texture coordinates. */
extern u16 St09_launched_mask80_shape_u[12];
extern u16 St09_launched_mask80_shape_v[];
extern u16 St09_launched_shape_u[12];
extern u16 St09_launched_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *arg0);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St09_launched_mask80_shape_u with flag 0x80 of byte +3, else St09_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's Stg_throwable_launch (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_throwable_break, Stg_throwable_draw_still (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame_words[4]; /* unused: the original's frame has these 16 bytes */

    r->f0B = 0;
    r->state = 0;
    r->f0C = 0;
    r->f0E = 0;
    r->f0F = 0;
    r->f7C = 0;
    r->vel_x = (u32)(-rsin(r->f64) * r->f9C) >> 4;
    r->vel_y = -r->fA0 << 8;
    r->vel_z = (u32)(-rcos(r->f64) * r->f9C) >> 4;
    r->accel_x = 0;
    r->f50 = 0;
    r->f9C = 0;
    r->f88 = 0x3D48000E;
    r->accel_y = 0x200;
    r->f8C = 0x2C808080;
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout */
    r->f34 = r->f1C - ((u32)r->vel_x << 10);
    STG_SET_HALF_PAIR_WORD(r->f38.x, r->f38.y, r->f20);
    STG_SET_HALF_PAIR_WORD(r->f38.z, r->f38.w, r->f24 - ((u32)r->vel_z << 10));
    Math_round_fixed_to_s16(((StgMoveArr *)r)->fix2.values, ((StgMoveArr *)r)->pos2.values); /* PS1-layout */
    r->f78 = 0;
    if (r->f03 & 0x80) {
        /* kept as written: reread `r->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        ((St09Tail90 *)r)->shape_u = St09_launched_mask80_shape_u[*(s8 *)&r->f0F * 2];
        ((St09Tail90 *)r)->shape_v = St09_launched_mask80_shape_v[*(s8 *)&r->f0F * 2];
    } else {
        ((St09Tail90 *)r)->shape_u = St09_launched_shape_u[*(s8 *)&r->f0F * 2];
        ((St09Tail90 *)r)->shape_v = St09_launched_shape_v[*(s8 *)&r->f0F * 2];
    }
    ((St09Tail90 *)r)->base_radius = 0x20;
    r->f74 = 1;
    r->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(r)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        r->f08 = 3;
        r->f0D = 0;
    }
    ((St09Tail90 *)r)->sample_x = r->pos.x;
    ((St09Tail90 *)r)->sample_y = r->pos.y - 0x10;
    ((St09Tail90 *)r)->sample_z = r->pos.z;
    r->f0E &= 0xFB;
    r->f08++;
}

void Stg_integrate_clamped_velocity(StgRec *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
extern u16 St09_launched_shape_u[], St09_launched_shape_v[], St09_launched_mask80_shape_u[], St09_launched_mask80_shape_v[];

/* Projectile-style handler reading the hit flags in f9C. Mask 0x20000000: velocity (f44/f46/f48) from the player's rot.y with rsin/rcos, f46 = -0x1000, state = 1. A hit (when mask 0x20000000 is clear: state != 0 with mask 0x1C000000, or state 0 with mask 0x1A000000; with or without that mask: f03 mask 1 clear and f7C != 0) clears f9C, asks Pool_take_small_effect for an effect record (Stg_throwable_set_break_fx only when it gets one), and in any case f00 = 0 and frees the record with Pool_defer_class60_free. Otherwise (f7C is first set to 0 when f03 mask 1 is set; f9C is cleared in every case): pos and fix copied to pos2/fix2, f8C = 0x2C808080, bytes +0x96/+0x97 looked up by f0F (St09_launched_shape_u pair, or the St09_launched_mask80_shape_u pair when f03 mask 0x80 is set), Stg_integrate_clamped_velocity, Math_round_fixed_to_s16 on both position pairs; Stg_throwable_hit_bounce nonzero (as s16) gives f08 = 3, f0D = 0; then, separately, f0C >= 0x96 (as byte) gives the same, else f0C + 1; the position is stored to +0x90/+0x92/+0x94 (y - 0x10) and byte +0x76 cleared. */
/* FAKEMATCH(ps1-split, frame-pad, edited body): this kind's halfwords at +0x90/+0x92/+0x94 and bytes at +0x96/+0x97 go into the s32 fields f90/f94 through PS1_SET_WORD_HALF / PS1_SET_WORD_BYTE (UB-class cast stores over other fields, refused 2026-11-04; R1, user 2026-11-19); unused_frame_words are the frame slots of the same-file siblings func_801012B4 / func_801037E4 (frame-pad); the second-column reads index each 12-entry table at frame * 2 + 1 (its real extent, m7-ps1split2fix r1); functest st09_Stg_throwable_fly */
void Stg_throwable_fly(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_obj_links_step_head_track, func_801037E4 (in this unit): the same 56 B frame, registers saved at
     * sp+40/44/48, unused local area sp+16..39, sp+52..55; cc1 leaves 16 B of that area for the `table[frame * 2 + 1]` reads below
     * (measured: 0x38 with this 8 B array, 0x48 with 24 B), this array the rest */
    s32 unused_frame_words[2]; /* unused: the rest of the original's unused frame area */
    u32 flags = rec->f9C;
    StgFx *fx;
    s16 *yaw; /* the player's heading, held in a pointer: the field read twice directly changes the code */

    if (flags & 0x20000000) {
        yaw = &((PL_WORK *)Player_work)->rot.y;
        rec->vel_x = (s32)((u32)-rsin(*yaw) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(*yaw) << 5) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (!(flags & 0x1C000000)) {
            goto cont;
        }
        goto hit;
    } else if (flags & 0x1A000000) {
        goto hit;
    }
cont:
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
hit:
            rec->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                Stg_throwable_set_break_fx(rec, fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        PS1_SET_WORD_BYTE(rec->f94, 2, St09_launched_mask80_shape_u[(s8)rec->f0F * 2]);
        PS1_SET_WORD_BYTE(rec->f94, 3, St09_launched_mask80_shape_u[(s8)rec->f0F * 2 + 1]);
    } else {
        PS1_SET_WORD_BYTE(rec->f94, 2, St09_launched_shape_u[(s8)rec->f0F * 2]);
        PS1_SET_WORD_BYTE(rec->f94, 3, St09_launched_shape_u[(s8)rec->f0F * 2 + 1]);
    }
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C++;
    }
    /* kept as written: reread `rec->f90` x2 cached in a local changes 24 lines (628 -> 640 B) */
    PS1_SET_WORD_HALF(rec->f90, 0, rec->pos.x);
    PS1_SET_WORD_HALF(rec->f90, 1, rec->pos.y - 0x10);
    PS1_SET_WORD_HALF(rec->f94, 0, rec->pos.z);
    rec->f76 = 0;
}

/* Removal step: copies the halfwords at +0x1E/+0x22/+0x26 into pos and the +0x90/+0x92/+0x94 halfwords, f88 = 0x3D48000E, f8C = 0x2C808080, bytes +0x96/+0x97 looked up by f0F (St09_launched_shape_u pair, or St09_launched_mask80_shape_u pair when f03 mask 0x80 is set), halfword +0x98 = 0x20, asks Pool_take_small_effect for an effect record (Stg_throwable_set_break_fx only when it gets one), then in any case f00 = 0 and frees the record with Pool_defer_class60_free.
 * Slot 2 of the throwable's handler row St09_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_state_tint_step, Stg_ground_obj_mode2_run, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame_words[4]; /* unused: the original's frame has these 16 bytes */
    u32 x, y, z;
    u8 *fx;

    x = ((StgRecPosHalves *)r)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)r)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)r)->f24_hi; /* PS1-layout */
    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->pos.x = x;
    ((St09Tail90 *)r)->sample_x = x;
    r->pos.y = y;
    ((St09Tail90 *)r)->sample_y = y;
    r->pos.z = z;
    ((St09Tail90 *)r)->sample_z = z;
    /* f0F is read again for each lookup: caching it in a local changes 44 lines and grows the function from 268 to 276 bytes */
    if (r->f03 & 0x80) {
        ((St09Tail90 *)r)->shape_u = St09_launched_mask80_shape_u[*(s8 *)&r->f0F * 2];
        ((St09Tail90 *)r)->shape_v = St09_launched_mask80_shape_v[*(s8 *)&r->f0F * 2];
    } else {
        ((St09Tail90 *)r)->shape_u = St09_launched_shape_u[*(s8 *)&r->f0F * 2];
        ((St09Tail90 *)r)->shape_v = St09_launched_shape_v[*(s8 *)&r->f0F * 2];
    }
    ((St09Tail90 *)r)->base_radius = 0x20;
    fx = Pool_take_small_effect();
    if (fx != 0) {
        Stg_throwable_set_break_fx(r, (StgFx *)fx);
    }
    r->f00 = 0;
    Pool_defer_class60_free((u8 *)r);
}

/* Kind 6 uses the 0x10C-byte projectile slots. The motion arrays and draw position are in the first 0x98 bytes. */
typedef struct {
    STG_REC_HEAD_PREFIX
    s8 frame;
    s32 f10;
    StgPosArr pos;
    StgPos32Arr fix;
    StgPosArr pos2;
    StgPos32Arr fix2;
    s16 f44, f46, f48, f4A, f4C, f4E, f50, f52;
    s16 f54, f56, f58, f5A, f5C, f5E, f60, f62, f64, f66;
    u8 pad68[6];
    s16 f6E;
    u8 f70, f71, f72, f73, f74, f75, f76, f77;
    s32 f78;
    s16 f7C;
    u8 pad7E[2];
    s32 f80;
    u8 pad84[4];
    s32 f88, f8C;
    StgPosUV draw_pos;
} St09ProjectileRec;

PS1_LAYOUT(St09ProjectileRec, 0x98);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, frame) == 0x0F, st09_projectile_frame);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, pos) == 0x14, st09_projectile_pos);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, fix) == 0x1C, st09_projectile_fix);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, pos2) == 0x2C, st09_projectile_pos2);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, fix2) == 0x34, st09_projectile_fix2);
STATIC_ASSERT(STG_OFF(St09ProjectileRec, draw_pos) == 0x90, st09_projectile_draw_pos);

/* Responds to incoming hit flags, updates the projectile's motion and draw position, and flickers before timing out.
 * The st09 copy of st00 Stg_step_launched_object_blink_out (identical asm). */
/* FAKEMATCH(D12, edited body): identical hit arms preserve the cross-jump order (refused 2026-11-02, F2 ruling 2026-11-18). */
void Stg_step_launched_object_blink_out(StgRec *r) {
    u32 f = r->f9C;
    StgFx *fx;
    s32 c; /* projectile age from f0D */
    s16 m; /* holds a state byte and later a small signed selector as a halfword: an s32 local changes the code and the size */
    s16 *yaw; /* the player's heading, held in a pointer: the field read twice directly changes the code */

    if (f & 0x20000000) {
        yaw = &((PL_WORK *)Player_work)->rot.y;
        r->vel_x = (s32)((u32)-rsin(*yaw) << 5) >> 4;
        r->vel_y = -0x1000;
        r->vel_z = (s32)((u32)-rcos(*yaw) << 5) >> 4;
        r->state = 1;
        r->f08 = 1;
        r->accel_x = 0;
        r->accel_y = 0x200;
        r->f50 = 0;
        r->f9C = 0;
    } else {
        m = r->state;
        if (m != 0) {
            if (f & 0x1C000000) {
                r->f9C = 0;
                goto hit;
            }
        } else if (f & 0x1A000000) {
            if (r->f0B) {
                r->f9C = 0;
                goto hit;
            } else {
                r->f9C = 0;
                goto hit;
            }
        }
    }
    r->f9C = 0;
    if (r->vel_x != 0 || r->vel_y != 0 || r->vel_z != 0) {
        /* The initializer clears frame and Stg_throwable_run wraps it at six. */
        if (r->f03 & 0x80) {
            ((St09ProjectileRec *)r)->draw_pos.u = St09_launched_mask80_shape_u[((St09ProjectileRec *)r)->frame * 2];
            ((St09ProjectileRec *)r)->draw_pos.v = St09_launched_mask80_shape_u[((St09ProjectileRec *)r)->frame * 2 + 1];
        } else {
            ((St09ProjectileRec *)r)->draw_pos.u = St09_launched_shape_u[((St09ProjectileRec *)r)->frame * 2];
            ((St09ProjectileRec *)r)->draw_pos.v = St09_launched_shape_u[((St09ProjectileRec *)r)->frame * 2 + 1];
        }
    }
    ((St09ProjectileRec *)r)->fix2.point = ((St09ProjectileRec *)r)->fix.point;
    ((St09ProjectileRec *)r)->pos2.point = ((St09ProjectileRec *)r)->pos.point;
    Stg_integrate_clamped_velocity(r);
    Math_round_fixed_to_s16(((St09ProjectileRec *)r)->fix2.values, ((St09ProjectileRec *)r)->pos2.values);
    Math_round_fixed_to_s16(((St09ProjectileRec *)r)->fix.values, ((St09ProjectileRec *)r)->pos.values);
    Stg_throwable_hit_bounce(r);
    c = r->f0D;
    ((St09ProjectileRec *)r)->draw_pos.x = r->pos.x;
    ((St09ProjectileRec *)r)->draw_pos.z = r->pos.z;
    ((St09ProjectileRec *)r)->draw_pos.y = r->pos.y - 0x10;
    if (c < 0x1E) {
        m = c < 0xF ? 1 : -1;
        if (c & m) {
            if ((u8)r->f8C == 0xFF) {
                r->f8C = 0x2C808080;
            } else {
                r->f8C = 0x2CFFFFFF;
            }
        }
        r->f0D++;
        return;
    }
hit:
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != 0) {
        Stg_throwable_set_break_fx(r, fx);
    }
    r->f00 = 0;
    Pool_defer_class60_free((u8 *)r);
}

/* Setup step: f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, byte +0x76 = 0, Math_round_fixed_to_s16 on the fix/pos pair, the position stored to +0x90/+0x92/+0x94 (y - 0x10), pos and fix copied to pos2/fix2, bytes +0x96/+0x97 looked up by f0F (St09_launched_shape_u pair, or the St09_launched_mask80_shape_u pair when f03 mask 0x80 is set), halfword +0x98 = 0x20, f00 |= 2.
 * Slot 4 of the throwable's handler row St09_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_state_tint_step, Stg_ground_obj_mode2_run, Stg_throwable_launch (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 unused_frame_words[4]; /* unused: the original's frame has these 16 bytes */

    r->f88 = 0x3D48000E;
    r->f8C = 0x2C808080;
    r->f7C = 0;
    r->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    ((St09Tail90 *)r)->sample_x = r->pos.x;
    ((St09Tail90 *)r)->sample_y = r->pos.y - 0x10;
    ((St09Tail90 *)r)->sample_z = r->pos.z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    /* f0F is read again for each lookup: caching it in a local changes 31 lines and grows the function from 332 to 336 bytes */
    if (r->f03 & 0x80) {
        ((St09Tail90 *)r)->shape_u = St09_launched_mask80_shape_u[*(s8 *)&r->f0F * 2];
        ((St09Tail90 *)r)->shape_v = St09_launched_mask80_shape_v[*(s8 *)&r->f0F * 2];
    } else {
        ((St09Tail90 *)r)->shape_u = St09_launched_shape_u[*(s8 *)&r->f0F * 2];
        ((St09Tail90 *)r)->shape_v = St09_launched_shape_v[*(s8 *)&r->f0F * 2];
    }
    ((St09Tail90 *)r)->base_radius = 0x20;
    r->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* Collision response; returns 1 when the record has come to rest. Contact_move_actor gives the hit mask. With mask 0x1000: |f46| <= 0xA00 sets the return value 1 and zeroes f44/f46/f48/f4C/f4E/f50; otherwise f46 = |f46 * 0xA0| >> 8 and f44, f48 are halved. Then, when Game_stage == STAGE_LAKE_JYUN and pos.y == -1, Pool_defer_child_effect_free on the record, sound 0x102, an effect record from Pool_take_small_effect gets the block at +0x88 (when it exists) and Stg_fill_position_effect_19 is called with it in any case; else sound 0xB3 and an effect record (when it gets one: kind 1, f2 = 0x83, f3 = 0) with the same block. Without mask 0x1000 the same effect record, when it gets one (sound 0xB3 unless the stage 0xB / pos.y == -1 case). Any hit ends with Contact_reflect_speed on the vector (three halfwords) at +0x44 with the hit mask.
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

/* Fills an effect record: kind = 5, f2 = 0x80, f3 = 0x42 when the stage record's state is 0 and
 * 2 otherwise, and f38 = the stage record's pos. */
void Stg_throwable_set_break_fx(StgRec *r, StgFx *fx) {
    fx->flag = 5;
    fx->kind = 0x80;
    if (r->state == 0) {
        fx->f3 = 0x42;
    } else {
        fx->f3 = 2;
    }
    fx->pos = r->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Fills an effect record: kind = 1, f2 = 0x19, f3 = 0, f38 = the record's pos. */
void Stg_fill_position_effect_19(StgRec *r, StgFx *fx) {
    fx->flag = 1;
    fx->kind = 0x19;
    fx->f3 = 0;
    fx->pos = r->pos;
}

extern u32 St09_enemy_shot_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St09_enemy_shot_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St09_dispatch_enemy_shot(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St09_enemy_shot_handlers[obj->f08])(obj);
}

s32 Contact_probe_actor(u8 *);
/* Init step. f88 = 0x3D08000E, f8C = 0x2C808080, f10 = 0, f78 = 0, f00 |= 0x22; pos and the +0x90/+0x92/+0x94 halfwords from the upper halves of the words at +0x1C/+0x20/+0x24; pos2/fix2 copied; +0x96 = 0xE0, +0x97 = 0x20, +0x98 = 0x20, f0D = 0x14. Then switch on f03: 3 sets +0x98 = 0x30, f8C = 0x2C8080FF, f0D = 0x28 and falls into case 0: f08 = 1, f0B = 0x78, velocity f44 = -rsin(f64) * 9 >> 10, f46 = (player f3EA - pos.y) / ((Actor_position_distance distance + 0x24) / 36), f48 from rcos. Case 1: f08 = 2, f0B = 0x3C, f44 = 0x200, f56 = low half of f64. Case 2: f08 = 3, f0B = 0x3C, f44 = the byte f0C * 16 (sign-extended), f56 = low half of f64. Each case sets f09 = 0, state = 0, f0E = 0; Contact_probe_actor nonzero frees the record; f9C = 0; sound 0x1AF.
 * Slot 0 of the enemy shot's state table (by f08) St09_enemy_shot_handlers. */
void Stg_enemy_shot_init(StgRec *r) {
    u32 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)Player_work; /* held in a register across the calls (matching form) */

    r->f88 = 0x3D08000E;
    r->f8C = 0x2C808080;
    r->f10 = 0;
    r->f78 = 0;
    r->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = ((StgRecPosHalves *)r)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)r)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)r)->f24_hi; /* PS1-layout */
    r->pos.x = x;
    ((St09Tail90 *)r)->sample_x = x;
    r->pos.y = y;
    ((St09Tail90 *)r)->sample_y = y;
    r->pos.z = z;
    ((St09Tail90 *)r)->sample_z = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    mode = r->f03;
    ((St09Tail90 *)r)->shape_u = 0xE0;
    ((St09Tail90 *)r)->shape_v = 0x20;
    ((St09Tail90 *)r)->base_radius = 0x20;
    r->f0D = 0x14;
    ((St09Tail90 *)r)->frame_phase = 0;
    switch (mode) {
    case 3:
        ((St09Tail90 *)r)->base_radius = 0x30;
        r->f8C = 0x2C8080FF;
        r->f0D = 0x28;
        /* fallthrough */
    case 0:
        r->f08 = 1;
        r->f09 = 0;
        r->state = 0;
        r->f0B = 0x78;
        r->f0E = 0;
        r->vel_x = (u32)(-rsin(r->f64) * 9) >> 10;
        r->vel_y = (pl->f3EA - r->pos.y) / ((Actor_position_distance((Pos14 *)r, (Pos14 *)pl) + 0x24) / 36);
        r->vel_z = (u32)(-rcos(r->f64) * 9) >> 10;
        r->accel_x = 0;
        r->accel_y = 0;
        r->f50 = 0;
        break;
    case 1:
        r->f08 = 2;
        r->f0B = 0x3C;
        r->f09 = 0;
        r->state = 0;
        r->f0E = 0;
        r->vel_x = 0x200;
        r->vel_y = 0;
        r->vel_z = 0;
        r->accel_x = 0;
        r->accel_y = 0;
        r->f50 = 0;
        r->rot_x = 0;
        r->rot_z = 0;
        r->f56 = r->f64;
        break;
    case 2:
        r->f08 = 3;
        r->f0B = 0x3C;
        r->f09 = 0;
        r->state = 0;
        r->f0E = 0;
        r->vel_y = 0;
        r->vel_z = 0;
        r->accel_x = 0;
        r->accel_y = 0;
        r->f50 = 0;
        r->rot_x = 0;
        r->rot_z = 0;
        r->vel_x = (s32)((u32)(u8)r->f0C << 24) >> 20;
        r->f56 = r->f64;
        break;
    }
    if (Contact_probe_actor((u8 *)r) != 0) {
        Pool_defer_class60_free((u8 *)r);
    }
    r->f9C = 0;
    Sound_queue_command_at(0x1AF, &r->pos);
}

extern u8 St09_enemy_shot_shape_u[];
extern u8 St09_enemy_shot_shape_v[];

/* The step of a moving object: keeps the previous fix and pos, counts f0B down and ends the object at 0
 * (Pool_defer_class60_free); otherwise cycles the phase byte 0,2,4,6 (two lookup bytes at +0x96/+0x97, a counter at
 * +0x9A), moves by the velocity and runs Math_round_fixed_to_s16. Every second frame it drops a kind-1 effect at the
 * previous position. When Contact_probe_actor reports a hit or bit 25 of +0x9C is set it sets f08 = 4 and
 * +0x96/+0x97 = 0/0x40; otherwise, with bit 0 of f00, it adds a near-object entry (Nearobj_append_single).
 * Slot 1 of the enemy shot's state table (by f08) St09_enemy_shot_handlers. */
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
        ((St09Tail90 *)rec)->shape_u = St09_enemy_shot_shape_u[(u8)step];
        ((St09Tail90 *)rec)->shape_v = St09_enemy_shot_shape_v[rec->state];
        ((St09Tail90 *)rec)->frame_phase = (((St09Tail90 *)rec)->frame_phase + 8) & 0x3F;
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
                trail->f1C = ((St09Tail90 *)rec)->sample_x;
                trail->f1E = ((St09Tail90 *)rec)->sample_y;
                trail->f20 = ((St09Tail90 *)rec)->sample_z;
                rec->f0E = 2;
            }
        }
        ((St09Tail90 *)rec)->sample_x = rec->pos.x;
        ((St09Tail90 *)rec)->sample_y = rec->pos.y;
        ((St09Tail90 *)rec)->sample_z = rec->pos.z;
    }
    if (Contact_probe_actor((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        ((St09Tail90 *)rec)->shape_u = 0;
        ((St09Tail90 *)rec)->shape_v = 0x40;
    } else if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, ((St09Tail90 *)rec)->base_radius + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}

/* Per-frame handler: pos and fix copied to pos2/fix2, f0B - 1 (reaching 0 frees the record with Pool_defer_class60_free). Otherwise the state steps by 2 (back to 0 from 6), bytes +0x96/+0x97 come from St09_enemy_shot_shape_u/St09_enemy_shot_shape_v indexed by state, the halfword at +0x9A = (+8) & 0x3F, Actor_move_by_heading is called with f44/f46/f48; when f0E is 0, or reaches 0 after its decrement, an effect record is asked for with Pool_take_small_effect (when it gets one: kind 1, f2 = 0xF, f3 = 4, f0C = 0, f1C/f1E/f20 = the previous +0x90/+0x92/+0x94, and f0E = 2); the position is stored to +0x90/+0x92/+0x94. Then, in every case (also after the record was freed), Contact_probe_actor nonzero or f9C mask 0x02000000 gives f08 = 4, +0x96 = 0, +0x97 = 0x40; otherwise, with f00 mask 1 set, Nearobj_append_single is called (mode 0xA000). f9C = 0.
 * Slot 2 of the enemy shot's state table (by f08) St09_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind1(StgRec *r) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f0B = r->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (r->f0B == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        v = r->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        r->state = n;
        ((St09Tail90 *)r)->shape_u = St09_enemy_shot_shape_u[r->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        ((St09Tail90 *)r)->shape_v = St09_enemy_shot_shape_v[r->state];
        ((St09Tail90 *)r)->frame_phase = (((St09Tail90 *)r)->frame_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
        if (*(s8 *)&r->f0E == 0 || (r->f0E = *(s8 *)&r->f0E - 1, *(s8 *)&r->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St09Tail90 *)r)->sample_x;
                fx->f1E = ((St09Tail90 *)r)->sample_y;
                fx->f20 = ((St09Tail90 *)r)->sample_z;
                r->f0E = 2;
            }
        }
        ((St09Tail90 *)r)->sample_x = r->pos.x;
        ((St09Tail90 *)r)->sample_y = r->pos.y;
        ((St09Tail90 *)r)->sample_z = r->pos.z;
    }
    if (Contact_probe_actor((u8 *)r) != 0 || (r->f9C & 0x02000000)) {
        r->f08 = 4;
        ((St09Tail90 *)r)->shape_u = 0;
        ((St09Tail90 *)r)->shape_v = 0x40;
    } else if (r->f00 & 1) {
        Nearobj_append_single((u8 *)&r->pos, ((St09Tail90 *)r)->base_radius + 0x10, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, r->f0D | 0x08000000, 0, 0x80);
    }
    r->f9C = 0;
}

/* Identical in body to Stg_enemy_shot_fly_kind1: Per-frame handler: pos and fix copied to pos2/fix2, f0B - 1 (reaching 0 frees the record with Pool_defer_class60_free). Otherwise the state steps by 2 (back to 0 from 6), bytes +0x96/+0x97 come from St09_enemy_shot_shape_u/St09_enemy_shot_shape_v indexed by state, the halfword at +0x9A = (+8) & 0x3F, Actor_move_by_heading is called with f44/f46/f48; when f0E is 0, or reaches 0 after its decrement, an effect record is asked for with Pool_take_small_effect (when it gets one: kind 1, f2 = 0xF, f3 = 4, f0C = 0, f1C/f1E/f20 = the previous +0x90/+0x92/+0x94, and f0E = 2); the position is stored to +0x90/+0x92/+0x94. Then, in every case (also after the record was freed), Contact_probe_actor nonzero or f9C mask 0x02000000 gives f08 = 4, +0x96 = 0, +0x97 = 0x40; otherwise, with f00 mask 1 set, Nearobj_append_single is called (mode 0xA000). f9C = 0.
 * Slot 3 of the enemy shot's state table (by f08) St09_enemy_shot_handlers. */
void Stg_enemy_shot_fly_kind2(StgRec *r) {
    StgFx *fx;
    u32 v;
    s32 n;

    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f0B = r->f0B - 1; /* reread, not cached in a local: a local is 11 differing lines, 536 -> 528 B (formlint) */
    if (r->f0B == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        v = r->state;
        /* Matching form: the else arm (assigning n = v + 2 first changes the registers). */
        if (v == 6) {
            n = 0;
        } else {
            n = v + 2;
        }
        r->state = n;
        ((St09Tail90 *)r)->shape_u = St09_enemy_shot_shape_u[r->state];
        /* Matching form: the 0x97 store comes before the 0x9A update. */
        ((St09Tail90 *)r)->shape_v = St09_enemy_shot_shape_v[r->state];
        ((St09Tail90 *)r)->frame_phase = (((St09Tail90 *)r)->frame_phase + 8) & 0x3F;
        Actor_move_by_heading((u8 *)r, r->vel_x, r->vel_y, r->vel_z);
        if (*(s8 *)&r->f0E == 0 || (r->f0E = *(s8 *)&r->f0E - 1, *(s8 *)&r->f0E == 0)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((St09Tail90 *)r)->sample_x;
                fx->f1E = ((St09Tail90 *)r)->sample_y;
                fx->f20 = ((St09Tail90 *)r)->sample_z;
                r->f0E = 2;
            }
        }
        ((St09Tail90 *)r)->sample_x = r->pos.x;
        ((St09Tail90 *)r)->sample_y = r->pos.y;
        ((St09Tail90 *)r)->sample_z = r->pos.z;
    }
    if (Contact_probe_actor((u8 *)r) != 0 || (r->f9C & 0x02000000)) {
        r->f08 = 4;
        ((St09Tail90 *)r)->shape_u = 0;
        ((St09Tail90 *)r)->shape_v = 0x40;
    } else if (r->f00 & 1) {
        Nearobj_append_single((u8 *)&r->pos, ((St09Tail90 *)r)->base_radius + 0x10, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout: Nearobj_append_single uses 8 bytes from here */, r->f0D | 0x08000000, 0, 0x80);
    }
    r->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later.
 * Slot 4 of the enemy shot's state table (by f08) St09_enemy_shot_handlers. */
void Stg_enemy_shot_release(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

extern u32 St09_child_actor_handlers[];

/* ObjCallR handler (objhdr.h): no result. */
void Stg_child_actor_run(ObjHdr *h) {
    PS1_FN(StgFn, St09_child_actor_handlers[((StgRec *)h)->f08])((StgRec *)h);
    ((StgRec *)h)->fD0 = 0;
}

void Chase_reset(u8 *block);
void Stg_child_actor_step(StgRec *arg0);
extern u8 St09_child_actor_collision_bounds[];

/* The same function as st00's Stg_child_actor_init (identical asm: tools/families.py). */
/* Initializes the actor record and stores in fF0 the record Nearobj_lookup_id returns for f0C.
 * Sets the starting state, scale and colour and calls Stg_child_actor_step. */
void Stg_child_actor_init(StgRec *r) {
    r->fF0 = PS1_A(Nearobj_lookup_id(r->f0C));
    if (!(r->f0E & 1)) {
        r->f00 |= 2;
    }
    STG_SET_HALF_PAIR(r->rot_x, r->f56, 0, 0);
    STG_SET_HALF_PAIR(r->rot_z, r->f5A, 0, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->f88 = PS1_P(StgRec, r->fF0)->f88;
    r->fB2 = r->f0D;
    r->fBC = 0x10;
    r->fC0 = 0;
    r->fC4 = 0;
    r->fD0 = 0;
    Chase_reset((u8 *)r + 0xE0); /* PS1-layout */
    r->fF4 = 0x1000;
    r->fF8 = 0x1000;
    *(s32 *)((u8 *)r + 0xFC) = 0x1000; /* PS1-layout */
    r->f6E = 0x400;
    r->f78 = PS1_A(St09_child_actor_collision_bounds);
    r->f08 = 1;
    r->f09 = 0;
    STG_SET_BYTE_PAIR(r->state, r->f0B, 0, 0);
    r->fB4 = 0x808080;
    Stg_child_actor_step(r);
}


s32 Stg_child_take_hit(StgRec *arg0);
extern u32 St09_child_actor_mode_handlers[];
extern StgPos St09_child_step_svec[1];
extern s16 St09_child_step_svec_vy[1];
extern s16 St09_child_step_svec_vz[1];
extern StgPos32 St09_child_step_vec[1];
extern s32 St09_child_step_vec_vy;
extern s32 St09_child_step_vec_vz;

/* The part of the record from 0xBC on that Stg_child_actor_step works on (PS1-layout: offsets from 0xBC, with the StgRec offsets): the flag halfword, the
 * random halfword, the byte at 0xC4, the countdown at 0xC6, the 8-byte position copy at 0xC8, the near-object at 0xD0 and the parent record's address at 0xF0. */
typedef struct {
    u16 flags;        /* 0x00 (0xBC) */
    s16 rand_value;        /* 0x02 (0xBE) */
    u8 pad4[0x4];
    u8 attr;         /* 0x08 (0xC4) */
    u8 pad9;
    s16 flinch_damage;        /* 0x0A (0xC6) */
    Bytes8 pos;     /* 0x0C (0xC8) */
    u8 f14[8];      /* 0x14 (0xD0) */
    u8 pad1C[0x18];
    u32 parent;        /* 0x34 (0xF0) */
} StgTail144E8;
PS1_LAYOUT(StgTail144E8, 0x38);

/* Per-frame step of the record: copies the position to pos2/fix2/rot2, picks the colour (white once when flag 0x20 of f0E is set) and a random value,
 * follows the parent's vector and matrix when flag 0x10 of the tail halfword is set, runs the state handler St09_child_actor_mode_handlers[f09], then rebuilds the matrix
 * at 0x8C from rot (when the flag is clear), lets Actor_move_by_heading move the record (0x40) and registers the near-object (record bit 0 and flag 8).
 * The same function as st00's Stg_child_actor_step (identical asm: tools/families.py). */
void Stg_child_actor_step(StgRec *obj) {
    StgTail144E8 *tail = (StgTail144E8 *)((u8 *)obj + 0xBC); /* PS1-layout */

    *(Bytes8 *)&((StgMove *)obj)->pos2 = *(Bytes8 *)&((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    *(Bytes8 *)&((StgMove *)obj)->rot2 = *(Bytes8 *)&((StgMove *)obj)->rot;
    if (obj->f0E & 0x20) {
        obj->f0E &= 0xDF;
        obj->fB4 = 0x00FFFFFF; /* white */
    } else {
        obj->fB4 = 0x808080;
    }
    tail->rand_value = rand();
    if ((obj->f00 & 2) && (tail->flags & 0x10)) {
        ((StgMove *)obj)->pos = *(StgPos *)&PS1_P(StgRec, tail->parent)->f180[obj->f0D];
        ((StgMove *)obj)->fix.x = (s32)((u32)(s32)((StgMove *)obj)->pos.x << 16);
        ((StgMove *)obj)->fix.y = (s32)((u32)(s32)((StgMove *)obj)->pos.y << 16); /* x, y, z in this order: the other orders change the load order */
        ((StgMove *)obj)->fix.z = (s32)((u32)(s32)((StgMove *)obj)->pos.z << 16);
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&((StgMove *)obj)->pos; /* PS1-layout: the 8 bytes at 0xAC */
        *(MATRIX *)((u8 *)obj + 0x8C) = ((MATRIX *)((u8 *)PS1_P(StgRec, tail->parent) + 0x240))[obj->f0D]; /* PS1-layout */
        obj->fB2 = obj->f0D;
    }
    if (tail->flags & 2) {
        Stg_child_take_hit(obj);
    }
    PS1_FN(StgFn, St09_child_actor_mode_handlers[obj->f09])(obj);
    if (tail->flags & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        tail->flags &= 0xFFFE;
    }
    if (tail->flinch_damage != 0) {
        tail->flinch_damage--;
    }
    if (!(tail->flags & 0x10)) {
        *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)&((StgMove *)obj)->pos; /* PS1-layout: the 8 bytes at 0xAC */
        obj->fB2 = obj->f0D;
        St09_child_step_svec[0].x = ((StgMove *)obj)->rot.z;
        PS1_RAM_REF(s16, St09_child_step_svec_vy[0]) = ((StgMove *)obj)->rot.x;
        PS1_RAM_REF(s16, St09_child_step_svec_vz[0]) = ((StgMove *)obj)->rot.y;
        RotMatrix((SVECTOR *)St09_child_step_svec, (MATRIX *)((u8 *)obj + 0x8C) /* PS1-layout: the matrix, translation included, from 0x8C */);
        St09_child_step_vec[0].x = 0x200;
        PS1_RAM_REF(s32, St09_child_step_vec_vy) = 0x200;
        PS1_RAM_REF(s32, St09_child_step_vec_vz) = 0x200;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)St09_child_step_vec); /* PS1-layout */
    }
    if (tail->flags & 0x40) {
        St09_child_step_svec[0] = ((StgMove *)obj)->pos;
        St09_child_step_vec[0] = ((StgMove *)obj)->fix;
        Actor_move_by_heading((u8 *)obj, 0x1800, 0, 0);
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
        ((StgMove *)obj)->pos = St09_child_step_svec[0];
        ((StgMove *)obj)->fix = St09_child_step_vec[0];
    }
    if ((obj->f00 & 1) && (tail->flags & 8)) {
        St09_child_step_svec[0] = ((StgMove *)obj)->pos;
        St09_child_step_vec[0] = ((StgMove *)obj)->fix;
        Actor_move_by_heading((u8 *)obj, 0x1800, 0, 0);
        tail->pos = *(Bytes8 *)&((StgMove *)obj)->pos;
        ((StgMove *)obj)->pos = St09_child_step_svec[0];
        ((StgMove *)obj)->fix = St09_child_step_vec[0];
        Nearobj_append_pair((u8 *)tail + 0xC /* PS1-layout */, 0x50, (u8 *)&((StgMove *)obj)->pos, 0x40, 0x200, 0xA000, obj->f01, tail->f14, tail->attr | 0x09880000, 0x800000, 0);
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_record_10C_free_49F0(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

/* Slot 0 of the jumping child table St09_child_actor_mode_handlers returns without updating the record. */
void St09_idle_jumping_child_0(StgRec *r) {}

/* The part of the record from 0xBC on that Stg_child_rise_and_detach works on (PS1-layout: offsets from 0xBC, with the StgRec offsets): the flag halfword, the
 * countdown, the byte at 0xC4, and the hit word at 0xD0. */
typedef struct {
    u16 flags;        /* 0x00 (0xBC) */
    u8 pad02[0x2];
    u16 timer;        /* 0x04 (0xC0), the countdown */
    u8 pad06[0x2];
    u8 attr;         /* 0x08 (0xC4) */
    u8 pad09[0xB];
    u32 hit_word;        /* 0x14 (0xD0), hit word */
} StgTail114D5C;
PS1_LAYOUT(StgTail114D5C, 0x18);

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
/* State 0: saves the player's pos and fix, D_800B5206[0] = Bearing_between_svec (player pos, pos), Actor_move_by_heading (player, 0, 0,
 * 0x800, or -0x800 without f0E mask 0x40), f56 = Bearing_between_svec (pos, player pos), f44/f48 = (player - pos) x/z / 32, then
 * restores the player; sub (+0xBC) f04 = 0x15. State 1: f04 counts down, f46 = (0x10 - f04) * 2, pos += (f44, f46, f48)
 * until Contact_move_actor mask 0x3F00 or sub f14 mask 0x02000000. State 2: effect kind 7 at pos, f0E |= 1. */
/* Same function as st00's Stg_jump_toward_player_step (identical asm). The second heading, taken after the throw, is written in
 * each arm of the throw's if/else (M15; docs/hard/hard-m7-opusform3.md). */
extern StgPos St09_jump_step_saved_player_position;
extern StgPos32 St09_jump_step_saved_player_fixed_position;
extern u8 Player_work_fix[]; /* Player_work + 0x1C, see text_8010A13C.c */
extern s16 D_800B5206[];

void Stg_jump_toward_player_step(StgRec *rec) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)rec + 0xBC); /* PS1-layout */
    SVECTOR *plpos;
    SVECTOR *mypos;
    StgFx *fx;
    u16 rot; /* NEEDED (formlint): the heading's own width; u32 or s32: 1 differing line */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 t;

    switch (rec->state) {
    case 0:
        /* pl->pos is read twice: one cached local is 66 differing lines, 836 -> 876 B (formlint). */
        rec->state = 1;
        St09_jump_step_saved_player_position = pl->pos;
        St09_jump_step_saved_player_fixed_position = PS1_RAM_REF(StgPos32, *(StgPos32 *)Player_work_fix); /* PS1-layout: Player_work + 0x1C */
        plpos = (SVECTOR *)&pl->pos;
        mypos = (SVECTOR *)&rec->pos;
        rot = pl->rot.y;
        rec->rot_x = 0;
        rec->rot_z = 0xC00;
        PS1_RAM_REF(s16, D_800B5206[0]) = Bearing_between_svec(plpos, mypos);
        if (rec->f0E & 0x40) {
            Actor_move_by_heading((u8 *)pl, 0, 0, 0x800);
            rec->f56 = Bearing_between_svec(mypos, plpos);
        } else {
            Actor_move_by_heading((u8 *)pl, 0, 0, -0x800);
            rec->f56 = Bearing_between_svec(mypos, plpos);
        }
        rec->vel_x = (pl->pos.x - rec->pos.x) / 32;
        rec->vel_z = (pl->pos.z - rec->pos.z) / 32;
        pl->pos = St09_jump_step_saved_player_position;
        pl->fix = St09_jump_step_saved_player_fixed_position;
        pl->rot.y = rot;
        tail->timer = 0x15;
        tail->attr = 0;
        tail->flags = (tail->flags & 0xFFEF) | 0x40;
    case 1:
        t = tail->timer - 1;
        tail->timer = t;
        rec->vel_y = (0x10 - t) * 2;
        rec->pos.x += rec->vel_x;
        rec->pos.y += rec->vel_y;
        rec->pos.z += rec->vel_z;
        rec->f1C = (u32)(s32)rec->pos.x << 16;
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        rec->f24 = (u32)(s32)rec->pos.z << 16;
        if ((Contact_move_actor((u8 *)rec) & 0x3F00) == 0 && (tail->hit_word & 0x02000000) == 0) {
            break;
        }
        rec->state = 2;
    case 2:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 7;
            fx->kind = 0x80;
            fx->f3 = 0;
            Actor_move_by_heading((u8 *)rec, 0x1000, 0, 0);
            fx->pos = rec->pos;
        }
        rec->f00 &= 0xFD;
        rec->f0E |= 1;
        tail->flags = (tail->flags | 1) & 0xFFA1;
        break;
    }
}

/* The same function as st00's Stg_child_rise_and_detach (identical asm: tools/families.py). */
/* Updates the actor's vertical position and countdown using the linked record's
 * heading on entry. On timeout or contact, tries to spawn a kind 7 effect
 * and updates the actor and tail flags. */
void Stg_child_rise_and_detach(StgRec *r) {
    StgTail114D5C *tail = (StgTail114D5C *)((u8 *)r + 0xBC); /* PS1-layout */
    s32 t;
    StgFx *fx;

    switch (r->state) {
    case 0:
        r->state = 1;
        r->vel_z = 0;
        r->rot_x = 0;
        r->f56 = PS1_P(StgRec, r->fF0)->f56;
        r->rot_z = 0xC00;
        tail->timer = 0x20;
        tail->attr = 0;
        tail->flags = (tail->flags & 0xFFEF) | 0x40;
    case 1:
        t = tail->timer - 1;
        tail->timer = t;
        if ((s16)t >= 0) {
            r->vel_y = (0x20 - t) * 2;
            r->pos.y += r->vel_y;
            r->f20 = (u32)(s32)r->pos.y << 16;
            if ((Contact_move_actor((u8 *)r) & 0x3F00) == 0 && (tail->hit_word & 0x02000000) == 0) {
                break;
            }
        }
        r->state = 2;
    case 2:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 7;
            fx->kind = 0x80;
            fx->f3 = 0;
            fx->pos = r->pos;
        }
        r->f00 &= 0xFD;
        r->f0E |= 1;
        tail->flags = (tail->flags | 1) & 0xFFA1;
        break;
    }
}

/* The part of the record from 0xBC on that Stg_child_stretch_y works on: a flag halfword, the phase timer, the scale vector at 0xF4. */
typedef struct {
    u16 flags;      /* 0x00 (record 0xBC) */
    u8 pad2[0x2];
    u16 timer;      /* 0x04 (record 0xC0) */
    u8 pad6[0x2];
    u8 attr;         /* 0x08 (record 0xC4) */
    u8 pad9[0x2F];
    VECTOR scale;   /* 0x38 (record 0xF4) */
} Stg114Scale;
PS1_LAYOUT(Stg114Scale, 0x48);

/* The same function as st00's Stg_child_stretch_y (identical asm: tools/families.py). */
/* Applies a timed vertical scale to the actor's matrix through ScaleMatrix.
 * Restores the unit Y scale and sets mask 0x01 of the tail flags at the end. */
void Stg_child_stretch_y(StgRec *r) {
    Stg114Scale *p = (Stg114Scale *)((u8 *)r + 0xBC); /* PS1-layout */

    switch (r->state) {
    case 0:
        r->state = 1;
        p->timer = 0xA;
        p->attr = 0;
        p->scale.vx = 0x1000;
        p->scale.vy = 0x1000;
        p->scale.vz = 0x1000;
        /* fall through */
    case 1:
        if ((s16)--p->timer >= 0) {
            p->scale.vy += 0x199;
            break;
        }
        r->state = 2;
        p->timer = 0x1E;
        p->scale.vy = 0x2000;
        /* fall through */
    case 2:
        if ((s16)--p->timer >= 0) {
            break;
        }
        r->state = 3;
        p->timer = 0xF;
        /* fall through */
    case 3:
        if ((s16)--p->timer < 0) {
            p->scale.vy = 0x1000;
            p->flags |= 1;
        } else {
            p->scale.vy -= 0x111;
        }
        break;
    }
    ScaleMatrix((MATRIX *)((u8 *)r + 0x8C), &p->scale); /* PS1-layout */
}
