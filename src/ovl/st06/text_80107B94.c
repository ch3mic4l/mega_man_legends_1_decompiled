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
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
#include "playerpos.h"
/* Switch on the byte f04, read first. Case 0: St06_init_scene_selection_cues(r), f04++. Case 1: when
 * Actor_end_check on the player is nonzero, sets the player's kind to 3, its f09 to 0 and its f448 to
 * 0x30, f04++ and calls Fade_start_task(1). Case 2: f04++ when Fade_timer is 0. Case 3: when f08 is
 * 0xFF, f04++; otherwise, if Scene_check_skip_request() is nonzero and state is 1 and Fade_timer is 0, calls
 * Moji_stop_slot(0) and Fade_start_task(9) and does f04++; else calls Stg_run_row_handler_d(r),
 * Camera_step_scene_script() only when f07 is nonzero, and Scene_step_script_record(), without advancing. Case 4: when
 * Fade_timer is 0, calls Sce_flag_clear with 0x243, 0x244 and 0x245, Fade_start_task(1), sets
 * D_800A395C to 1, calls Camera_reset_to_player(), f04++, Pool_defer_class20_free on the address held at f24 + f06 *
 * 4, Pool_apply_flags(0x56, 0xA), St06_apply_scene_palette_fade_steps(r) and Camera_reset_to_player() again. Case 5: when
 * Fade_timer is 0, calls Actor_work_clear on the player and sets f00 to 0. */
void St06_step_scene_selection_script(StgRec *r) {
    PL_WORK *pl;
    u32 st;
    u8 *kind;
    u8 *step;

    st = r->f04; /* read before pl is formed: the original loads the state byte first */
    pl = (PL_WORK *)Player_work;
    switch (st) {
    case 0:
        St06_init_scene_selection_cues(r);
        r->f04 += 1;
        return;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            /* the two bytes are reached through field pointers formed here: stores through pl->kind / pl->f09 directly change the code */
            kind = &((PL_WORK *)Player_work)->kind;
            step = &((PL_WORK *)Player_work)->f09;
            *kind = 3;
            *step = 0;
            pl->f448 = 0x30;
            r->f04 += 1;
            Fade_start_task(1);
        }
        return;
    case 2:
        if (Fade_timer == 0) {
            r->f04 += 1;
        }
        return;
    case 3:
        if (r->f08 != 0xFF) {
            if (Scene_check_skip_request() != 0 && r->state == 1 && Fade_timer == 0) {
                Moji_stop_slot(0);
                Fade_start_task(9);
            advance_state:
                r->f04 += 1;
                return;
            }
            Stg_run_row_handler_d((StgHdlRec *)r);
            if (r->f07 != 0) {
                Camera_step_scene_script();
            }
            Scene_step_script_record();
            return;
        }
        goto advance_state;
    case 4:
        if (Fade_timer == 0) {
            Sce_flag_clear(0x243);
            Sce_flag_clear(0x244);
            Sce_flag_clear(0x245);
            Fade_start_task(1);
            D_800A395C = 1;
            Camera_reset_to_player();
            r->f04 += 1;
            Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)r + 0x24 + r->f06 * 4))); /* PS1-layout: the address table f24.. of the record, indexed by f06 */
            Pool_apply_flags(0x56, 0xA);
            St06_apply_scene_palette_fade_steps(r);
            Camera_reset_to_player();
        }
        return;
    case 5:
        if (Fade_timer == 0) {
            Actor_work_clear(Player_work);
            r->f00 = 0;
        }
        return;
    }
}

/* Returns 0, 1 or 2 for the first of Sce_flag_test(0x243), Sce_flag_test(0x244),
 * Sce_flag_test(0x245) that is nonzero, else -1. */
s32 St06_find_set_flag_243_to_245(void) {
    if (Sce_flag_test(0x243) != 0) {
        return 0;
    }
    if (Sce_flag_test(0x244) != 0) {
        return 1;
    }
    if (Sce_flag_test(0x245) != 0) {
        return 2;
    }
    return -1;
}

/* ORs the byte f05 with 1, 2 and 4 when Sce_flag_test(0x243), Sce_flag_test(0x244) and
 * Sce_flag_test(0x245) respectively are nonzero. */
void St06_collect_flags_243_to_245_mask(StgRec *r) {
    if (Sce_flag_test(0x243U) != 0) {
        r->f05 =  (r->f05 | 1);
    }
    if (Sce_flag_test(0x244U) != 0) {
        r->f05 =  (r->f05 | 2);
    }
    if (Sce_flag_test(0x245U) != 0) {
        r->f05 =  (r->f05 | 4);
    }
}

/* For each of the masks 1, 2 and 4 set in the byte f05, calls Scene_add_fade_step with St06_palette_fade_step_1,
 * St06_palette_fade_step_2 and St06_palette_fade_step_4 respectively. */
void St06_apply_scene_palette_fade_steps(StgRec *r) {
    if (r->f05 & 1) {
        Scene_add_fade_step(St06_palette_fade_step_1);
    }
    if (r->f05 & 2) {
        Scene_add_fade_step(St06_palette_fade_step_2);
    }
    if (r->f05 & 4) {
        Scene_add_fade_step(St06_palette_fade_step_4);
    }
}

/* The scene actor setup cue table selects this empty callback.
 * St06_scene_actors_scene_cues word 1, St06_scene_actors_scene_cues word 3, St06_scene_actors_scene_cues word 5. */
void St06_step_scene_actor_setup_cue_idle(StgHdlRec *unused) {}

/* Stage the player at (0x206, -0x301, 0x90F) and wait for scene byte 9.
 * Open message 0x13, then request CD item 0x70003 after dismissal and advance the scene script after 10 ticks. */
#define PL(r) ((PL_WORK *)(r))
void St06_step_player_message_13_cue(StgRec *player) {
    u8 *scene = D_800C4C48;

    switch (player->f0D) {
    case 0:
        PL(player)->savedPos.x = 0x206;
        PL(player)->savedPos.y = -0x301;
        PL(player)->savedPos.z = 0x90F;
        PL(player)->f448 = 0x30;
        PL(player)->savedRot.x = 0;
        PL(player)->savedRot.y = 0;
        PL(player)->savedRot.z = 0;
        PL(player)->f184 = 0;
        PL(player)->savedFix.x = (u32)PL(player)->savedPos.x << 16;
        PL(player)->savedFix.y = (u32)PL(player)->savedPos.y << 16;
        PL(player)->savedFix.z = (u32)PL(player)->savedPos.z << 16;
        PL(player)->f0D++;
        break;
    case 1:
        if (scene[9] == 1) {
            PL(player)->f0D++;
        }
        break;
    case 2:
        Moji_start_stage_message(0, 0x13);
        PL(player)->f448 = 0x32;
        PL(player)->f0D++;
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Cd_enqueue_7_id(0x70003);
            player->f0E = 10;
            PL(player)->f0D++;
        }
        break;
    case 4:
        /* the timer is tested as a signed byte (sll 24 / bnez in the original) */
        if (--*(s8 *)&player->f0E == 0) {
            Scene_advance_script_record();
            PL(player)->f0D++;
        }
        break;
    }
}
#undef PL

extern u32 St06_scene_player_handlers[];

/* Calls the handler St06_scene_player_handlers[f0C] with player, then Math_round_fixed_to_s16 on (player + 0x428, player + 0x438), then
 * Math_round_fixed_to_s16 on (&fix, &pos). */
void Stg_cue_player_run_b(u8 *player) {
    PS1_FN(StgFn, St06_scene_player_handlers[((StgRec *)player)->f0C])((StgRec *)player);
    Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
    Math_round_fixed_to_s16(((StgMotionArr *)player)->fix.values, ((StgMotionArr *)player)->pos.values);
}

/* Calls Camera_init_scene_motion(0, 0, 0), sets D_800BC7F0 to the address of St06_scene_actors_camera_commands and fA4 to the address
 * of St06_scene_actors_scene_cues, calls Scene_spawn_record on St06_scene_actors_spawn_records + 0, + 0x14, + 0x28 and + 0x3C, then sets
 * Player_work_kind to 3 and D_800B51B9 and D_800B51BC to 0. */
void St06_setup_scene_actors(StgHdlRec *h) {
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St06_scene_actors_camera_commands);
    h->script_record = PS1_A(St06_scene_actors_scene_cues);
    Scene_spawn_record(St06_scene_actors_spawn_records);
    Scene_spawn_record(St06_scene_actors_spawn_records + 0x14);
    Scene_spawn_record(St06_scene_actors_spawn_records + 0x28);
    Scene_spawn_record(St06_scene_actors_spawn_records + 0x3C);
    Player_work_kind = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

/* When f08 is not 0xFF, calls the function held at word [1] of the table that fA4 addresses, with
 * h. */
void Stg_run_row_handler_e(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}

/* Switch on f04. Case 0: when Actor_end_check on Player_work is nonzero, calls St06_setup_scene_actors,
 * Camera_step_scene_script(), f04++ and returns. Case 1: f04++ when the byte at fA4 is 0xFF; then f04 = 0xA
 * when Scene_check_skip_request() is nonzero; falls into case 2. Case 2: Stg_run_row_handler_e,
 * Stg_cue_player_run_b(Player_work), Camera_step_scene_script(), Scene_step_script_record(); when f04 is still 2, sets it to 0xB
 * and returns. Case 10: Moji_stop_slot(0), Cd_enqueue_2(0, 1, 0), Fog_first_setup, f04++,
 * Pool_defer_class20_free on f24 then on f28, returns. Case 11: Pool_defer_class20_free on f2C and f30,
 * Actor_work_clear(Player_work), D_800A395C = 1, Camera_reset_to_player(), f00 = 0, the byte D_800989FC = 0. */
void St06_step_scene_actors_script(StgHdlRec *h) {
    switch (((StgRec *)h)->f04) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            St06_setup_scene_actors(h);
            Camera_step_scene_script();
            ((StgRec *)h)->f04 += 1;
            return;
        }
        break;
    case 1:
        if (*PS1_P(u8, h->script_record) == 0xFF) {
            ((StgRec *)h)->f04 += 1;
        }
        if (Scene_check_skip_request() != 0) {
            ((StgRec *)h)->f04 = 0xA;
        }
        /* fallthrough */
    case 2:
        Stg_run_row_handler_e(h);
        Stg_cue_player_run_b(Player_work);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (((StgRec *)h)->f04 == 2) {
            ((StgRec *)h)->f04 = 0xB;
            return;
        }
        break;
    case 10:
        Moji_stop_slot(0);
        Cd_enqueue_2(0, 1, 0);
        Fog_first_setup();
        ((StgRec *)h)->f04 += 1;
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f24));
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f28));
        return;
    case 11:
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f2C));
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)h)->f30));
        Actor_work_clear(Player_work);
        D_800A395C = 1;
        Camera_reset_to_player();
        ((StgRec *)h)->f00 = 0;
        *(s8 *)&D_800989FC = 0;
        break;
    }
}

/* Calls St06_hopper_handlers[f08] with stg, then clears the word at +0x35C. */
void Stg_run_state_clear_f35C(ObjHdr *h) {
    StgRec *stg = (StgRec *)h;
    PS1_FN(StgFn, St06_hopper_handlers[stg->f08])(stg);
    STG_SET_HALF_PAIR(stg->f35C, stg->f35E, 0, 0);
}

/* Mode 0 of St06_hopper_handlers (Stg_run_state_clear_f35C runs it): sets up the object st05's throw spawns. Flag bit 1, scale 0x200 and colour 0x4210, the
 * motion and +0x348 group pairs cleared, group flags 0x10E, Chase_init on +0x36C, f37E = 0x12C, f6E/fB0/fB2 from byte 0x18 of the
 * type's D_80098844 entry, f78 = St06_hopper_collision_bounds. f03 (0..2) picks f09 and starts animation 0; then Stg_actor_shadow_step. Same asm as st05
 * func_8010A860.
 * Slot 0 of the hopping actor's three-entry state table St06_hopper_handlers (slot 1 its shadow step, which runs the five-entry mode table). */
void Stg_hopper_init(StgRec *obj) {
    StgTail348 *sub;

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    sub->flags = 0x10E;
    STG_SET_HALF_PAIR(sub->timer, sub->f6, 0, 0);
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
    STG_SET_HALF_PAIR(obj->f360, obj->f362, 0, 0);
    obj->f37C = 0;
    Chase_init((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    obj->f37E = 0x12C;
    {
        s32 entry18 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x18];
        obj->f78 = PS1_A(St06_hopper_collision_bounds);
        obj->f6E = entry18;
        obj->fB0 = entry18;
        obj->fB2 = entry18;
    }
    obj->f10 = 0;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 2;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        sub->flags = sub->flags & 0xFEFF;
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 3;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    }
    Stg_actor_shadow_step(obj);
}

void Actor_anim_tick_b(void *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
s32 Stg_actor_shadow_take_hit(StgRec *arg0);
extern u32 St06_shadow_actor_mode_handlers[];
/* Saves the actor transform before its state handler runs each frame.
 * Advances animation, timers and collision, then draws the enabled effect
 * from a shadow position lowered by 0x28. The two effect words are callee state. */
/* FAKEMATCH(D12, edited body): duplicate shadow-position updates selected by f01 (F2, 2026-11-18 ruling). */
void Stg_actor_shadow_step(StgRec *object) {
    StgRec *actor = (StgRec *)object;
    StgEffectStepTail *tail = (StgEffectStepTail *)((u8 *)actor + 0x348); /* PS1-layout */
    actor->prev_anim_id = actor->anim_id;
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->f15E = 0x4210;
    tail->control.random = rand();
    if ((tail->control.flags & 0x104) == 0x104)
        Stg_actor_shadow_take_hit(actor);
    PS1_FN(StgFn, St06_shadow_actor_mode_handlers[actor->f09])(actor);
    if (tail->control.flags & 1) {
        /* Read f09 after the state handler, which can change it. Caching: 17 differing lines. */
        switch (actor->f09) {
        case 0: case 1: case 2: case 4:
            actor->f09 = 4;
        }
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        tail->control.flags &= 0xfffe;
    }
    if ((u16)tail->timer == 0 && (u32)actor->f80 > 0x800000 && !(actor->f06 & 0x80))
        Pool_defer_class20_free((u8 *)actor);
    if ((s16)tail->countdown != 0)
        tail->countdown--;
    if ((u16)tail->timer != 0)
        tail->timer = (u16)tail->timer - 1;
    if (actor->prev_anim_id != (u8)actor->anim_id)
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
    else
        Actor_anim_tick_b(actor);
    if (actor->f00 & 2)
        Shadow_queue_actor((u8 *)actor, 0x30, 0x200, 0);
    if ((actor->f00 & 1) && (tail->control.flags & 2)) {
        /* Keep the position read in each F2 arm. Hoisting it changes 21 lines and grows 644 B to 676 B. */
        if (actor->f01) {
            tail->shadow = actor->pos;
            tail->shadow.y = (u16)tail->shadow.y - 0x28;
        } else {
            tail->shadow = actor->pos;
            tail->shadow.y = (u16)tail->shadow.y - 0x28;
        }
        Nearobj_append_single((u8 *)&tail->shadow, 0x28, 0, 0x8000, actor->f01, (u8 *)tail->effect_words, 0x04000000, 0x800000, 0x80);
    }
}

/* State 2 of the shadow actor's table (slot 1 Stg_actor_shadow_step): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_shadow_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Switch on state. Case 0: state = 1, fAC = 0, falls into case 1. Case 1: sets the sub flags mask
 * 0x01 when (flags & 0x10) is set or the word at sub + 0x14 has any of the mask 0x00FFFFFF set.
 * Mode 0 of the hopping actor's mode table St06_shadow_actor_mode_handlers: waits for a hit (or damage taken this frame), then sets the flag that sends it to mode 4. */
void Stg_hopper_wait_hit(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 state = obj->state;

    switch (state) {
    case 0:
        obj->state = state + 1;
        obj->anim_id = 0;
        /* fallthrough */
    case 1:
        if ((sub->flags & 0x10) || (sub->hit_flags & 0x00FFFFFF) != 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Switch on state. Case 0: state++, fAC = 0x21, f44 = 0xD, f46 = -0x18, f110 = 7, sub f4 = 4, sub
 * f8 = 0, clears the flags mask 0x0008; falls into case 1. Case 1: decrements sub f4; while it is
 * >= 0 (s16) it calls Actor_move_by_heading(obj, f44, f46, 0) and Contact_move_actor only when it is below 2,
 * then returns; once negative sets sub f4 = 7, fAC = 0x22, state++ and falls into case 2. Case 2:
 * decrements sub f4, sets f46 to (4 - f4) * 8, calls Actor_move_by_heading(obj, f44 * 0x10, ((4 - f4) <<
 * 19) >> 12, 0) and hit = Contact_move_actor(obj); when hit is nonzero, hit & 0xF00 sets f44 to 0, and
 * hit & 0x1000 with sub f4 <= 0 sets sub f4 = 0x12, fAC = 0x23 and state++. Case 3: decrements sub
 * f4; when it is below 0 (s16) sets f110 = 6 and ORs the flags with 0x109.
 * Mode 1 of the hopping actor's five-entry mode table St06_shadow_actor_mode_handlers: a short, flat hop forward, landing on a hit (mask 0x1000). */
void Stg_hopper_hop_short(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown; /* matching: countdown stays u16 (widening it turns the two countdown loads from lhu into lh) */
    s32 next_countdown;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        obj->state = obj->state + 1;
        obj->anim_id = 0x21;
        obj->vel_x = 0xD;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        sub->timer = 4;
        sub->f8 = 0;
        sub->flags = sub->flags & 0xFFF7;
    case 1:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            return;
        }
        sub->timer = 7;
        obj->anim_id = 0x22;
        obj->state = obj->state + 1;
    case 2:
        next_countdown = *(u16 *)&sub->timer - 1;
        rise = 4 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 19) >> 12, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x12;
                obj->anim_id = 0x23;
                obj->state = obj->state + 1;
            }
        }
        break;
    case 3:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            obj->f110 = 6;
            sub->flags = sub->flags | 0x109;
        }
        break;
    }
}

/* Switch on state. Case 0: fAC = 0x25, f44 = -0xB, f46 = -0x18, f110 = 7, state++, sub f4 = 4, sub
 * f8 = 0, clears the flags mask 0x0008; falls into case 1. Case 1: decrements sub f4; while it is
 * >= 0 (s16) it returns, first calling Actor_move_by_heading(obj, f44, f46, 0) and Contact_move_actor only when it is
 * below 2; once negative sets sub f4 = 0xB, fAC = 0x26, state++ and runs the case 2 code. Case 2:
 * decrements sub f4, sets f46 to (8 - f4) * 8, calls Actor_move_by_heading(obj, f44 * 0x10, ((8 - f4) <<
 * 0x13) >> 0xC, 0) and hit = Contact_move_actor(obj); returns if hit is 0; otherwise hit & 0xF00 sets
 * f44 to 0, and hit & 0x1000 with sub f4 <= 0 (s16) sets sub f4 = 0x26, fAC = 0x27, state++ and
 * returns. Case 3: decrements sub f4; when it is below 0 (s16) sets sub f4 = 0x11, fAC = 0x28,
 * state++ and runs the case 4 code. Case 4: decrements sub f4; when it is below 0 (s16) ORs the
 * flags with 0x109 and sets f110 = 6. Other states return. */
void Stg_hopper_hop_back(StgRec *obj) {
    StgTail348 *sub;
    s32 hit;
    s32 rise;
    s32 next_countdown;
    /* NEEDED (formlint plain variants): local countdown: u16 -> u32: 3 differing lines; u16 ->
     * s32: 3 differing lines.
     */
    u16 countdown;

    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    switch (obj->state) {
    case 0:
        obj->anim_id = 0x25;
        obj->vel_x = -0xB;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        obj->state++;
        sub->timer = 4;
        sub->f8 = 0;
        sub->flags &= 0xFFF7;
        /* fall through */
    case 1:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            return;
        }
        sub->timer = 0xB;
        obj->anim_id = 0x26;
        obj->state++;
        /* fall through */
    case 2:
        next_countdown = (u16)sub->timer - 1; /* unsigned load into an int: the plain u16 local masks the subtract */
        rise = 8 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 0x13) >> 0xC, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x26;
                obj->anim_id = 0x27;
                obj->state++;
            }
        }
        return;
    case 3:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            return;
        }
        sub->timer = 0x11;
        obj->anim_id = 0x28;
        obj->state++;
        /* fall through */
    case 4:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            sub->flags |= 0x109;
            obj->f110 = 6;
        }
        return;
    }
}

/* Switch on state, then always sets f15E = 0x190C. Case 4: when the word at sub + 0x14 has the mask
 * 0x20000000 clear, spawns up to 4 StgFx (kind 3, via Pool_take_small_effect) only if sub f4 equals
 * St06_hopper_puff_frames[f0B] and the halfword at sub + 0x34 is below 3 (then f0B = (f0B + 1) & 3), and always
 * sets sub f4 = (sub f4 + 1) & 0x3F; when the mask is set, sets f56 from Bearing_turn_quadrant, clears
 * state and f0B and falls into case 0. Case 0: fAC = 4, f44 = 0x100, f46 = -0x300, f4E = 0x80, f0B
 * = 0, f110 = 7, state++, sub f4 = sub f8 = 0, calls Sound_queue_command_at(0xA2, pos), then falls into
 * cases 1 and 2: Actor_move_by_heading step, f46 += f4E, hit = Contact_move_actor; hit & 0xF00 adds 0x800 to
 * f56; hit & 0x1000 sets the sub flags masks 0x40 and 0x80 only when 0x40 was clear (first, if 0x80 was set and the
 * halfword at sub + 0x34 is below 3, adds 1 to that halfword and calls Stage_pickup_drop_row(rec, pos, 1)), then
 * always calls Sound_queue_command_at(0xDA, pos) and sets f44 = 0x60, f46 = -0x200, state++ (all only when
 * hit & 0x1000 is nonzero). Case 3: when fA4 is 0, f0B = 0, fAC = 5, state++.
 * Mode 3 of the hopping actor's mode table St06_shadow_actor_mode_handlers: bounces high (f46 -0x300), dropping a pickup (Stage_pickup_drop_row) on landings, up to three. */
void Stg_hopper_bounce_drop(StgRec *rec) {
    StgTail348 *sub;
    StgFx *fx;
    s32 r;
    s32 i;
    s32 off;
    u32 f;
    u32 g;
    u8 *tab;

    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the StgSub and the tail from the record base */
    switch (rec->state) {
    case 4:
        if (!(sub->hit_flags & 0x20000000)) {
            if (sub->timer == St06_hopper_puff_frames[rec->f0B]) {
                i = 0; /* set before the test: the original zeroes the counter in the branch's delay slot */
                if (*(s16 *)((u8 *)sub + 0x34) < 3) { /* PS1-layout: halfword at +0x34 of the tail (record 0x37C) */ /* PS1-layout */
                    tab = St06_hopper_puff_points; /* a pointer local keeps the base register added after f0B * 4 (a plain St06_hopper_puff_points + f0B * 4 + i is reassociated) */
                    off = 0;
                    do {
                        fx = (StgFx *)Pool_take_small_effect();
                        if (fx == NULL) {
                            break;
                        }
                        fx->flag = 3;
                        fx->kind = 0x83;
                        fx->f3 = 0;
                        fx->f1C = rec->f180[*(rec->f0B * 4 + tab + i)].vx;
                        fx->f1E = rec->f180[*(rec->f0B * 4 + tab + i)].vy - off;
                        fx->f20 = rec->f180[*(rec->f0B * 4 + tab + i)].vz;
                        i++;
                        off += 0xC;
                    } while (i < 4);
                    rec->f0B = (rec->f0B + 1) & 3;
                }
            }
            sub->timer = (sub->timer + 1) & 0x3F;
            break;
        }
        r = Bearing_turn_quadrant(&rec->pos, (u8 *)sub + 0x1C, rec->f56, 0); /* PS1-layout */
        if (r & 0xFFFF0000) {
            rec->f56 = (r + 0x800) & 0xFFF;
        } else {
            rec->f56 = r;
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: state and f0B together; separate byte stores change eight lines and the size */
        /* fallthrough */
    case 0:
        rec->anim_id = 4;
        /* the two speed stores are overwritten below before any use; removing them changes nine lines and the size */
        rec->vel_x = -0x100;
        rec->vel_y = 0x300;
        rec->f0B = 0;
        rec->f110 = 7;
        rec->state += 1;
        sub->f8 = 0;
        sub->timer = 0;
        sub->flags = (sub->flags | 0x20) & 0xFFB3;
        rec->vel_x = 0x100;
        rec->vel_y = -0x300;
        rec->accel_y = 0x80;
        Sound_queue_command_at(0xA2, &rec->pos);
        /* fallthrough */
    case 1:
    case 2:
        Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
        rec->vel_y = rec->vel_y + rec->accel_y;
        r = Contact_move_actor((u8 *)rec);
        if (r != 0) {
            if (r & 0xF00) {
                rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            }
            if (r & 0x1000) {
                f = sub->flags;
                if (!(f & 0x40)) {
                    g = f | 0x40; /* separate temporary: the original keeps the old flags word and the ORed one in two registers */
                    sub->flags = g;
                    if (g & 0x80) {
                        if (*(s16 *)((u8 *)sub + 0x34) < 3) { /* PS1-layout: halfword at +0x34 of the tail (record 0x37C) */
                            *(s16 *)((u8 *)sub + 0x34) += 1; /* PS1-layout */
                            Stage_pickup_drop_row(rec, &rec->pos, 1);
                        }
                    }
                    sub->flags |= 0x80;
                }
                Sound_queue_command_at(0xDA, &rec->pos);
                rec->vel_x = 0x60;
                rec->vel_y = -0x200;
                rec->state += 1;
            }
        }
        break;
    case 3:
        if (rec->fA4 == 0) {
            rec->f0B = 0;
            rec->anim_id = 5;
            rec->state += 1;
        }
        break;
    }
    rec->f15E = 0x190C;
}

/* The steering actor's live and saved motion in kind 0's 0x3C0-byte slots.
 * Scratchpad +0x58 selects St06_pool_20_handler_rows[0][1], then St06_hopper_handlers[1] and St06_shadow_actor_mode_handlers[4]. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 f10;
    StgPos pos;
    StgPos32 fix;
    StgPos pos2;
    StgPos32 fix2;
} St06ShadowActorRec;
PS1_LAYOUT(St06ShadowActorRec, 0x44);
STATIC_ASSERT(STG_OFF(St06ShadowActorRec, pos) == 0x14, st06_shadow_actor_pos);
STATIC_ASSERT(STG_OFF(St06ShadowActorRec, fix) == 0x1C, st06_shadow_actor_fix);
STATIC_ASSERT(STG_OFF(St06ShadowActorRec, pos2) == 0x2C, st06_shadow_actor_pos2);
STATIC_ASSERT(STG_OFF(St06ShadowActorRec, fix2) == 0x34, st06_shadow_actor_fix2);

/* Steers toward the player and updates the ground height. On wall
 * contact or a height step, restores the saved position and reverses
 * heading. The sub-record timer controls when the steering step ends.
 * Mode 4 of the hopping actor's mode table St06_shadow_actor_mode_handlers: chases the player on the ground (speed 0xC0), turning back off walls and ledges, until mode 1. */
/* FAKEMATCH(D7, edited body): hold the sub-record pointer across the steering and collision calls (R2 scope 2026-11-11). */
void Stg_hopper_chase_player(StgRec *rec) {
    StgSub *s2 = &rec->sub;
    s32 hit;
    s32 d;
    u32 st;
    PL_WORK *pl;
    StgPos *v;

    st = rec->state;
    pl = (PL_WORK *)Player_work; /* read after st: matching order */
    if (st != 0) {
        if (st == 1) {
            goto steer;
        }
        return;
    }
    rec->state = 1;
    rec->vel_x = 0xC0;
    rec->f66 = 0x18;
    rec->anim_id = 9;
steer: /* shared tail of the first-call setup and state 1 */
    v = &pl->pos;
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)v, (SVECTOR *)&rec->pos, rec->f56, 0x18)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    hit = Contact_move_actor((u8 *)rec);
    d = Record_height_probe((u8 *)rec);
    rec->pos.y = d;
    rec->f20 = (u32)(s32)d << 16;
    if ((hit & 0xF00) == 0) {
        s32 height = rec->pos.y;
        if ((s32)(height - ((St06ShadowActorRec *)rec)->pos2.y) >= 0) {
            if ((s32)(height - ((St06ShadowActorRec *)rec)->pos2.y) >= 0x11) {
                goto turn;
            }
        } else if ((s32)(((St06ShadowActorRec *)rec)->pos2.y - height) >= 0x11) {
            goto turn;
        }
    } else {
turn: /* shared: snap back to the saved position and half-turn */
        ((St06ShadowActorRec *)rec)->pos = ((St06ShadowActorRec *)rec)->pos2;
        ((St06ShadowActorRec *)rec)->fix = ((St06ShadowActorRec *)rec)->fix2;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
    }
    if ((STG_GET_BYTE_PAIR_HALF(s2->f2, s2->cnt) & 0x1FF) == 0) {
        rec->f09 = 1;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    }
}

extern u8 St06_hopper_burst_points[];

/* Damage handler of the shadow actor, called by its per-frame step when the sub flags have both bits of mask 0x104;
 * always returns 1. The damage is the low 24 bits of the word at +0x35C. With word mask 0x38000000 it moves f6E to fB2,
 * subtracts the damage and, when (s16)f6E <= 0, sets f6E = fB2 = -1, spawns up to four kind-1 effects, sets f09 = 3 and
 * takes byte 0x19 of the kind's record (the fA limit) as the amount. With sub flags mask 8 it adds the amount to fA and,
 * on word mask 0x20000000 or fA >= that limit, plays 0xA2 and turns f56 away (f09 = 1 or 2). Else sound 0xA0 (no mask 8)
 * or 0xA3 (no mask 0x38000000). */
s32 Stg_actor_shadow_take_hit(StgRec *rec) {
    StgTail348 *sub;
    u32 hit_word;
    u32 amount;
    s16 i; /* narrow loop index: s32 changes 65 lines and shrinks the function from 600 to 588 bytes; asm: `sll a0,s0,16; sra a0,a0,16` narrows the counter (s0/a0) that an addiu steps */
    StgFx *fx;
    s32 turn;

    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    hit_word = sub->hit_flags;
    amount = hit_word & 0x00FFFFFF; /* amount in the low 24 bits (written with the zero byte so the PC lint does not take it for an OT-link mask) */
    if (amount != 0) {
        if (hit_word & 0x38000000) {
            rec->fB2 = rec->f6E;
            rec->f6E = rec->f6E - amount;
            if ((s16)rec->f6E <= 0) {
                rec->fB2 = -1;
                rec->f6E = -1;
                rec->sub.flags &= 0xFFF3;
                i = 0;
                amount = /* the same register now holds the step length of the descriptor */ PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0x19];
                do {
                    fx = (StgFx *)Pool_take_small_effect();
                    if (fx == NULL) {
                        break;
                    }
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 3;
                    fx->f1C = rec->f180[St06_hopper_burst_points[i]].vx;
                    fx->f1E = rec->f180[St06_hopper_burst_points[i]].vy - i * 0xC;
                    fx->f20 = rec->f180[St06_hopper_burst_points[i]].vz;
                    i++;
                } while (i < 4);
                rec->f09 = 3;
                ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword at 0xA */
            }
            if (sub->flags & 8) {
                sub->fA += amount;
                if ((sub->hit_flags & 0x20000000) ||
                    (s16)sub->fA >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0x19]) {
                    Sound_queue_command_at(0xA2, &rec->pos);
                    turn = Bearing_turn_quadrant(&rec->pos, (u8 *)sub + 0x1C, rec->f56, 0); /* PS1-layout */
                    rec->f56 = turn + 0x800;
                    if (turn & 0xFFFF0000) {
                        rec->f09 = 1;
                    } else {
                        rec->f09 = 2;
                    }
                    sub->fA = 0;
                }
                ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword at 0xA */
            } else {
                Sound_queue_command_at(0xA0, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St06_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St06_near_actor_handlers[obj->f08])(obj);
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
    actor->f10 = PS1_A(St06_near_actor_reach_box);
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

extern s32 St06_near_actor_draw_parameters[];
extern u32 St06_near_actor_mode_handlers[];

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Hit_queue_test when the sub-record's flag 2 is set, runs the
 * mode handler St06_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St06_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    s32 *shape;
    s32 ground_y;
    StgMove *move = (StgMove *)actor;
    StgSub *sub = &actor->sub; /* kept in a register: the final flags test goes through this pointer, the first one through actor */

    shape = St06_near_actor_draw_parameters + actor->f02 * 3;
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        move->pos2 = move->pos;
        move->fix2 = move->fix;
        move->rot2 = move->rot;
        actor->f15E = 0x4210;
        if (actor->sub.flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St06_near_actor_mode_handlers[actor->f09])(actor);
        if (!((u8)actor->f0D & 0x20)) {
            ground_y = Record_height_probe((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)(s32)(s16)ground_y << 16;
        }
        if (actor->prev_anim_id != (u8)actor->anim_id) {
            Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            Hit_queue_test((u8 *)actor, 1, -1, 0);
        } else { /* one call per arm: a shared call with a computed mode argument compiles differently */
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
 * Runs the state handler of a stage record: calls the function that the table St06_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St06_idle_state_handlers[obj->state])(obj);
}

/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC to Stg_near_stand_anim(f02), f350 to the byte at index (rand() & 0xF) of the row
 * St06_idle_wait_delays[f0E & 3], and increments state. */
void Stg_idle_wait_start(StgRec *r) {
    u8 *row = St06_idle_wait_delays[r->f0E & 3];

    r->anim_id = Stg_near_stand_anim(r->f02);
    r->f350 = row[rand() & 0xF];
    r->state++;
}

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Decrements f350; when it reaches 0: f350 = 0x78 if f02 is 0x49, else 1; fAC = Stg_near_action_anim(f02);
 * state++. */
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
 * When f350 is 0, or is nonzero and reaches 0 after being decremented, and fA7 < 0 (signed): if f02
 * is 0x49 sets fAC to 9 and increments state, otherwise sets state to 0. */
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
 * When fA7 < 0 (signed): sets state to 0. */
void Stg_idle_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 0;
    }
}

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St06_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St06_near_mode1_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C to 0, f35E and f366 to f0E * 8, f44 to Stg_near_move_speed(r, 1), f46 and f48 to 0, and
 * increments state. */
void Stg_near_mode1_begin(StgRec *r) {
    r->f35C = 0;
    r->f35E = r->f366 = r->f0E * 8;
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->state++;
}

/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * With s = St06_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)] (a byte), row = St06_near_mode1_delays[0], switches on s.
 * Case 0: fAC = Stg_near_walk_anim(f02), f44 = Stg_near_move_speed(r, 1). Case 1: fAC = Stg_near_stand_anim(f02),
 * row = St06_near_mode1_delays[1]. Default: if tail f16 equals (s16) tail f1E, s = 0xFF; else fAC =
 * Stg_near_walk_anim(f02), f64 = tail fA when tail f14 is nonzero, else (tail fA + 0x800) & 0xFFF, row =
 * St06_near_mode1_turn_delays. Then sets tail f8 to row[rand() & 0xF] and, unless s is 0xFF, adds s + 1 to state. */
void Stg_near_mode1_pick(StgRec *r) {
    StgSubTail *t;
    u8 *row = St06_near_mode1_delays[0];
    u8 *idx = St06_near_mode1_action_choices + ((u8)r->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    switch (s) {
    case 0:
        r->anim_id = Stg_near_walk_anim(r->f02);
        r->vel_x = Stg_near_move_speed(r, 1);
        break;
    case 1:
        r->anim_id = Stg_near_stand_anim(r->f02);
        row = St06_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        r->anim_id = Stg_near_walk_anim(r->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St06_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = r->state + 1;

        r->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(r, f44, 0, 0) and decrements f35E. When f35E reaches 0: f64 = ((f35C != 0)
 * ? (f0F & 0xF) : (f0F >> 4)) << 8 and state = 5. Otherwise decrements f350; when that reaches 0,
 * state = 1; otherwise when Stg_player_in_front_box(r, 0x40, 0x64) is nonzero, fAC = Stg_near_stand_anim(f02),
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
void Stg_near_mode1_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        obj->state = 1;
    }
}

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40) (s16). When delta is 0: state = 1, f35C = 1 - f35C, f35E =
 * f366 - f35E. In every case f56 = (f56 + delta) & 0xFFF. */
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
 * delta = Bearing_step_toward_angle(f64, f56, 0x40) (s16). When delta is 0: f350 = 0x14, fAC =
 * Stg_near_stand_anim(f02), state++. In every case f56 = (f56 + delta) & 0xFFF. */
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
 * Decrements f350; when it reaches 0: fAC = Stg_near_action_anim(f02), f350 = 0x46, state++. */
void Stg_near_mode1_action_start(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        r->anim_id = Stg_near_action_anim(r->f02);
        r->f350 = 0x46;
        r->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 < 0 (signed) and f02 is not 0x49, fAC = Stg_near_stand_anim(f02). Then decrements tail f8;
 * when it reaches 0: if f02 is 0x49, fAC = 9 and state = 10, else fAC = Stg_near_walk_anim(f02) and
 * state++; then, in both cases, f64 = tail fA when tail f14 is nonzero, else (tail fA + 0x800) &
 * 0xFFF, and tail f16 = tail f1E. */
void Stg_near_mode1_action_wait(StgRec *r) {
    StgSubTail *t = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */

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
 * delta = Bearing_step_toward_angle(f64, f56, 0x40) (s16); f56 = (f56 + delta) & 0xFFF. When delta is 0: state
 * = 1; when f35C is nonzero, pos = f354, fix = pos << 16 per axis and f56 = f352; then f35C = 1 -
 * f35C. */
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
 * Decrements f350; when it reaches 0: if Stg_player_in_front_box(r, 0x40, 0x64) is nonzero, then when f35E
 * >= f366 - 5 sets f350 = 0x3C, else fAC = Stg_near_walk_anim(f02), state = 4 and f64 = (f56 + 0x800) &
 * 0xFFF; if it is zero, state = 1. */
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
 * When fA7 < 0 (signed): state = 8 and fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 8;
        r->anim_id = Stg_near_walk_anim(r->f02);
    }
}

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St06_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St06_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, f366 and f360 to (s16)(f0E << 3), and increments state. */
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

/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Picks sel = St06_near_mode2_action_choices[rand() & 0xF] and row = St06_near_mode2_delays[0]. Case 0: state += 1 when f35E is 0,
 * else 2; when the mask 0x08 of f0D is set, f44 = Stg_near_move_speed(r, 2) and fAC = 2, else f44 =
 * Stg_near_move_speed(r, 1) and fAC = Stg_near_walk_anim(f02). Case 1: fAC = Stg_near_stand_anim(f02), row =
 * St06_near_mode2_delays[1], state += 3. Case 2: fAC = Stg_near_walk_anim(f02), row = St06_near_mode2_delays[2], f364 = (f56 +
 * 0x800) & 0xFFF, state += 4. Other values of sel change nothing. Then tail f8 = row[rand() & 0xF]. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *r) {
    StgSubTail *t;
    u8 *row = St06_near_mode2_delays[0];
    s32 sel = St06_near_mode2_action_choices[rand() & 0xF];

    t = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    switch (sel) {
    case 0:
        if (r->f35E == 0) {
            r->state++;
        } else {
            r->state += 2;
        }
        if ((u8)r->f0D & 8) {
            r->vel_x = Stg_near_move_speed(r, 2);
            r->anim_id = 2;
        } else {
            r->vel_x = Stg_near_move_speed(r, 1);
            r->anim_id = Stg_near_walk_anim(r->f02);
        }
        row = St06_near_mode2_delays[0];
        break;
    case 1:
        r->anim_id = Stg_near_stand_anim(r->f02);
        row = St06_near_mode2_delays[1];
        r->state += 3;
        break;
    case 2:
        r->anim_id = Stg_near_walk_anim(r->f02);
        row = St06_near_mode2_delays[2];
        r->f364 = (r->f56 + 0x800) & 0xFFF;
        r->state += 4;
        break;
    }
    t->countdown = row[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * When f362 is 0: if f35C is 0 and f360 equals f366, sets f56 = f352 and pos = f354 and f1C, f20,
 * f24 to pos x, y, z << 16; else nothing. When f362 is nonzero: if tail f14 is 0 and tail f18 is 1,
 * sets f56 = (tail fA + 0x800) & 0xFFF, copies the StgPos at tail + 0xC into pos and sets f1C, f20,
 * f24 as above. Then in every case calls Actor_move_by_heading(r, f44, 0, 0) and decrements tail f18: at
 * 0, f64 = (f56 + 0x800) & 0xFFF, tail f16 = 1 - tail f16, state = 1; else decrements tail f8: at
 * 0, state = 1; else when Stg_player_in_front_box(r, 0x40, 0x64) is nonzero, fAC = Stg_near_stand_anim(f02),
 * tail f8 = 0x3C, state = 6. */
void Stg_near_mode2_walk(StgRec *r) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (r->f362 == 0) {
        if ((r->f35C == 0) && (r->f360 == r->f366)) {
            r->f56 = r->f352;
            r->pos = r->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as arg0->f362, so this is always true here); arg0->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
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
void Stg_near_mode2_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        obj->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When (s16)delta is 0: f35C = 1 - f35C only when f35E is
 * nonzero, then state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. In every case f56 = (f56 +
 * (s16)delta) & 0xFFF. */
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
 * Decrements f350; when it reaches 0: if Stg_player_in_front_box(r, 0x40, 0x64) is nonzero, fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise state = 1. */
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

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St06_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St06_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(r, 1), f46 and f48 to 0, f35C = f0E * 0x10, f35E = f0F * 0x10, and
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
 * box width / depth at +0x14 / +0x16 (f35C / f35E; inside means |pos - home| < size / 2), the countdown at +8 (f350) and the flag at +0x1E (f366). */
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
void Stg_wander_pick(StgRec *enemy) {
    StgSubBox *box = (StgSubBox *)((u8 *)enemy + 0x348); /* PS1-layout */
    u8 *row; /* the action table for this kind of enemy */
    u8 *away; /* the table that decides whether a walk goes away from the player */
    u8 *pause_row; /* the table the next pause (box f8) is drawn from */
    s32 box_w;
    s32 box_d;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 action; /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (enemy->f02 == 0x2A) {
        row = St06_wander_kind_2A_action_choices;
        away = St06_wander_kind_2A_fast_walk_choices;
        pause_row = St06_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St06_wander_action_choices;
        away = St06_wander_fast_walk_choices;
        pause_row = St06_wander_delays;
    }
    action = row[rand() & 0xF];
    switch (action) {
    case 0:
        if ((enemy->f0D & 8) || away[rand() & 0xF] != 0) {
            enemy->anim_id = 2;
            enemy->vel_x = Stg_near_move_speed(enemy, 2);
        } else {
            enemy->anim_id = Stg_near_walk_anim(enemy->f02);
            enemy->vel_x = Stg_near_move_speed(enemy, 1);
        }
        break;
    case 1:
        enemy->anim_id = Stg_near_stand_anim(enemy->f02);
        break;
    case 2:
        box_w = box->box_extent_x;
        box_d = box->box_extent_z;
        dx = enemy->pos.x - box->pos.x + ((s16)box_w >> 1);
        dz = enemy->pos.z - box->pos.z + ((s16)box_d >> 1);
        if (dx < (s16)box_w && dz < (s16)box_d) {
            enemy->vel_x = Stg_near_move_speed(enemy, 1);
            enemy->anim_id = 2;
        } else {
            action = 0xFF;
        }
        break;
    default:
        enemy->f64 = rand() & 0xFFF;
        enemy->anim_id = Stg_near_walk_anim(enemy->f02);
        box->state_after_turn = 1;
        break;
    }
    box->countdown = pause_row[rand() & 0xF];
    if (action != 0xFF) {
        s32 next = enemy->state + 1;

        enemy->state = action + next;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(r, 0x40, 0x64) & 0xFF is nonzero it returns after either (f02 is 0x2A) f360
 * = the old state, f362 = (u8)fAC and state = 6, or (otherwise) state = 1. Else calls
 * Actor_move_by_heading(r, f44, 0, 0) and clamps pos.x to f354.x +/- f35C and pos.z to the halfword at
 * 0x358 +/- f35E; each clamp that fires sets state = 5, f366 = 2 and f350 += 0xA (the x clamp also
 * f64 = 0x1000 - f56, the z clamp f64 = (0x800 - f56) & 0xFFF). Then sets f1C, f20, f24 to pos x,
 * y, z << 16 and decrements f350; at 0, state = 1. */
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
void Stg_wander_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        obj->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: f360 = state, f362 = fAC (as a byte), state = 6,
 * fAC = Stg_near_stand_anim(f02). Otherwise: decrements f350 and sets state to 1 when it reaches 0, calls
 * Actor_move_by_heading(r, f44, 0, 0) and sets f56 to (f56 + 0x80) & 0xFFF. */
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

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = Bearing_step_toward_angle(f64, f56, 0x40), as an s16. When delta is 0, state = f366. In either case
 * f56 = (f56 + delta) & 0xFFF. */
void Stg_wander_turn(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = r->f366;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 to (f56 + 0x800) & 0xFFF, fAC to Stg_near_walk_anim(f02), f366 to 1 and state to 5. */
void Stg_wander_turn_away(StgRec *r) {
    r->f64 = (r->f56 + 0x800) & 0xFFF;
    r->anim_id = Stg_near_walk_anim(r->f02);
    r->f366 = 1;
    r->state = 5;
}

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St06_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St06_near_mode4_step_handlers[obj->sub.cnt])(obj);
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
 * Sets f56 to (f56 + (s16)Bearing_step_yaw(&pos, Player_work_pos, f56, sub f6)) & 0xFFF. When fA7 < 0 (signed),
 * sets fAC = Stg_near_stand_anim(f02) and decrements sub cnt. Then, independently, when D_800987B0[0] is 0,
 * sets sub cnt = 3, clears the sub flags mask 0x0004 and sets fAC = Stg_near_stand_anim(f02). */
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
 * Switch on sub f2. Case 1: returns 1 when state is 4, 5 or 8, else 0. Case 3: returns 1 when state
 * is 4 or 5, else 0. Any other value returns 0. */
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
 * Runs the state handler of a stage record: calls the function that the table St06_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St06_near_mode5_step_handlers[obj->sub.cnt])(obj);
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
 * Runs the state handler of a stage record: calls the function that the table St06_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St06_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Sets sub f4 = f56 and sub f2 = fAC, then r = Stg_player_in_front_box(rec, 0xFA, 0xC8). When r is nonzero:
 * fAC = Stg_near_stand_anim(f02), sub f6 = an eighth of the absolute value of (s16)Bearing_step_yaw(&pos,
 * player pos, f56, 0x800), sub cnt++, k = f0C. Otherwise: g = ((s16)Bearing_step_yaw(&pos, player pos,
 * f56, 0x20) > 0), sub f6 = g, fAC = 3 when g else 4, sub cnt = 4, k = f0C + 1. Both paths end with
 * Player_post_request(&pos, 0, 0, k). */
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
 * When D_800987B0[0] is 0: clears the sub flags mask 0x0004, sets fAC to 5 when sub f6 is nonzero
 * else 6, and increments sub cnt. */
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
 * When fA7 < 0 (signed): sets fAC to Stg_near_stand_anim(f02) and then to sub f2 (the second store
 * replaces the first), ORs the sub flags with 2 and sets f09 to f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *r) {
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
}

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St06_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St06_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Sets sub f4 = f56 and sub f2 = fAC, D_800B51B9 = 0x10, D_800B51BA = 0, clears the mask 0x02 of
 * the player's f00, and calls Camera_move_start_scene_hold with the vector (pos.x, pos.y - 0x30,
 * pos.z), 0x100, Bearing_between_svec(copy of pos, player pos) and D_800A396C + 0x6C. Then fAC =
 * Stg_near_stand_anim(f02), sub f6 = an eighth of the absolute value of (s16)Bearing_step_yaw(&pos, player
 * pos, f56, 0x800), and sub cnt++. */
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

/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() is 0: calls Player_post_request(&pos, 0xD, 0, f0C) and increments sub cnt. In
 * either case f56 = (f56 + (s16)Bearing_step_yaw(&pos, player pos, f56, sub f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&r->pos), 0xD, 0, (u8)r->f0C);
        r->sub.cnt++;
    }
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->sub.f6)) & 0xFFF;
}

/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Sets f56 to (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub f6)) & 0xFFF. When D_800987B0[0] is 0,
 * clears the sub flags mask 0x0004, adds 2 to sub cnt, sets fAC = Stg_near_stand_anim(f02) and calls
 * Camera_move_end_scene_restore(). Otherwise, when Game_work is 6, increments sub cnt. */
void Stg_near_mode7_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->sub.flags &= 0xFFFB;
        r->sub.cnt += 2;
        r->anim_id = Stg_near_stand_anim(r->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work[0] == 6) {
        r->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work is 3: calls Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and decrements sub cnt. */
void Stg_near_mode7_play_wait(StgRec *r) {
    if (Game_work[0] == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        r->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub f4, f56, sub f6). When (s16)delta is 0 or the mask 0x80 of f0D is set,
 * and Camera_is_blending() is 0: D_800B51B9 = 0, D_800B51BA = 0, ORs the player's f00 with 2, fAC = sub
 * f2, ORs the sub flags with 2 and f09 = f0D & 7. In every case f56 = (f56 + (s16)delta) & 0xFFF. */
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

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St06_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St06_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves fAC in sub f2, sets fAC = 8, increments sub cnt, sets sub f4 = f56 and sub f6 to an eighth
 * of the absolute value of (s16)Bearing_step_yaw(&pos, Player_work_pos, f56, 0x800), then calls
 * Player_post_request(&pos, 0, 0, f0C). */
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
 * Sets f56 to (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub f6)) & 0xFFF. When D_800987B0[0] is 0,
 * sets fAC = 9, clears the sub flags mask 0x0004 and increments sub cnt. */
void Stg_near_mode8_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->anim_id = 9;
        r->sub.flags &= 0xFFFB;
        r->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub f4, f56, sub f6). When fA7 < 0 (signed) and (s16)delta is 0: fAC =
 * Stg_near_stand_anim(f02), then fAC = sub f2 (the second store replaces the first), ORs the sub flags
 * with 2 and sets f09 = f0D & 7. In every case f56 = (f56 + (s16)delta) & 0xFFF. */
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

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * Only when the record at D_800B5334 is r itself: sets its f09 to 6 when f02 is 0x34, 7 when
 * 0x11, 8 when 0x49, else 4; sets sub cnt = 0 and the sub flags to (flags | 4) & 0xFFFD. */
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
 * Switch on code & 0xFF: 0, 0x39 and 0x50 return 0; 0x11 returns 1; 0x2A returns 9; 0x53 returns
 * (rand() & 1) | 8; anything else returns 8. */
s32 Stg_near_action_anim(s32 code) {
    switch (code & 0xFF) {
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

/* Returns 1 when code & 0xFF is 0x11, else 0. */
s32 Stg_near_stand_anim(s32 code) {
    return (code & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 when code is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 code) {
    switch (code) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)value is not 1: returns 0x40 when f02 is 0x2A, 0x140 when f02 is 5, else 0x180. When it
 * is 1, returns the byte St06_near_walk_speeds[f02]. */
s16 Stg_near_move_speed(StgRec *r, s32 value) {
    if ((u8)value != 1) {
        if (r->f02 == 0x2A) { /* f02 reread: a cached local differs in 5 lines */
            return 0x40;
        }
        if (r->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St06_near_walk_speeds[r->f02];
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

extern u32 St06_talker_subtype_handlers_a[];

/* Sets f15E = 0x4210. When the mask 0x02 of f00 is set, calls Shadow_queue_actor(h, 0x30, 0x200, 0).
 * Calls the handler St06_talker_subtype_handlers_a[f03] with h, then Hit_queue_test(h, 3, -1, 0) when f09 is nonzero,
 * else Hit_queue_test(h, 1, -1, 0). */
void Stg_talker_frame_update_1AD8(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, St06_talker_subtype_handlers_a[((StgRec *)h)->f03])(((StgRec *)h));
    if (((StgRec *)h)->f09 != 0) {
        Hit_queue_test((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        Hit_queue_test((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* Runs the state handler of a stage record: calls the function that the table St06_moving_interaction_actor_handlers_a holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_moving_interaction_actor_5130(StgRec *obj) {
    PS1_FN(StgFn, St06_moving_interaction_actor_handlers_a[obj->f08])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St06_facing_talker_handlers_a holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St06_dispatch_facing_talker_513C(StgRec *obj) {
    PS1_FN(StgFn, St06_facing_talker_handlers_a[obj->f08])(obj);
}

/* Initializes the interaction actor model, pose and starting clip.
 * Retains the actor heading and enters the player-link step. */
void St06_init_interaction_actor_pose(StgRec *actor) {
    StgMove *motion = (StgMove *)actor;

    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, 0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    motion->rot.x = 0;
    motion->rot.z = 0;
    /* pos.x, pos.y and pos.z are re-read for the copies below, as the original does (lh here, lhu there): a cached local changes 35-40 lines and shrinks the
     * function from 276 to 272 or 268 bytes */
    motion->fix.x = (u32)(s32)motion->pos.x << 16;
    motion->fix.y = (u32)(s32)motion->pos.y << 16;
    motion->fix.z = (u32)(s32)motion->pos.z << 16;
    motion->fix2.x = motion->fix.x;
    motion->fix2.y = motion->fix.y;
    /* the original writes pos2.z here and again below (two stores in the asm) and never fix2.z: most likely a slip for fix2.z = fix.z */
    motion->pos2.z = motion->pos.z;
    motion->pos2.x = motion->pos.x;
    motion->pos2.y = motion->pos.y;
    motion->pos2.z = motion->pos.z;
    motion->rot2.x = motion->rot.x;
    motion->rot2.y = motion->rot.y;
    motion->rot2.z = motion->rot.z;
    actor->f78 = 0;
    actor->f10 = 0;
    actor->vel_x = 0;
    actor->vel_y = 0;
    actor->vel_z = 0;
    actor->accel_x = 0;
    actor->accel_y = 0;
    actor->f50 = 0;
    actor->f09 = 0;
    actor->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)actor, (s8)actor->f0E, 0);
    actor->f0D = 0;
    actor->f08++;
}

/* When D_800B5334 equals this record: clears D_800B5334, clears the mask 0x02 of the player's f00,
 * ORs the player's fBD with 0x80, calls Camera_move_start_scene_hold with the vector (f180[0] vx,
 * vy - 0x20, vz), 0x100, Bearing_between_svec(player pos, &pos) + 0x800 and D_800A396C, then
 * Actor_anim_select_yaw_pose(rec, 1, 0), sets St06_talker_5130_player_bearing = Bearing_between_svec(&pos, player pos), f08 = 2 and returns.
 * In the other case, when f0D is 0 it calls Actor_anim_tick_b(r) and returns, else it calls
 * Actor_anim_select_yaw_pose(r, f0E, 0) and clears f0D. */
void Stg_talker_wait_select_5130(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        St06_talker_5130_player_bearing = Bearing_between_svec(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Calls Actor_move_by_heading(r, f44, 0, 0). When f0D is 0, calls Actor_anim_tick_b(r); otherwise calls
 * Actor_anim_select_yaw_pose(r, f0E, 0) and clears f0D. */
void Stg_move_forward_and_animate_a(StgRec *r) {
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    if (r->f0D == 0) {
        Actor_anim_tick_b(r);
        return;
    }
    Actor_anim_select_yaw_pose((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

extern u8 St06_talker_513C_reach_box[];

/* Initialisation: sets bit 1 (mask 0x2) of f00, calls Table_lookup_entry_stage(rec, 0), sets f10 to the address of St06_talker_513C_reach_box, f158 = 0x02000200, the word
 * at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E and f50. fix is pos shifted left 16 and the saved
 * copies pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls Actor_anim_select_yaw_pose(rec, f0E, 0), clears f0D and adds 1 to f08. */
void Stg_talker_init_keep_f09_513C(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->f10 = PS1_A(St06_talker_513C_reach_box);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->vel_x = 0;
    rec->vel_y = 0;
    /* m->pos.x and m->pos.y are read again for pos2, not cached: a local changes 60 / 38 differing lines, 280 -> 276 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    rec->f15E = 0x4210;
    /* m->pos.z read again for pos2, not cached: a local changes 35 differing lines, 280 -> 276 B */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    rec->vel_z = 0;
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->f64 = 0x80;
    Actor_anim_select_yaw_pose((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = rec->f08 + 1;
}

/* Slot 2 of the talker step table St06_facing_talker_handlers_a (after Stg_talker_wait_select_5130, which stored the bearing to the player
 * in St06_talker_5130_player_bearing). Turns f56 toward it by Bearing_step_toward_angle(St06_talker_5130_player_bearing, f56, f64), masked 0xFFF; once the turn's
 * low halfword is 0 and Camera_is_blending() is 0, posts the request Player_post_request(&pos, 3, 0, f0C), starts
 * clip 8, f09 = 1 and f08++ (to Stg_talker_wait_request_done_513C); otherwise ticks the animation. Copies: _51A4, _53DC. */
void Stg_talker_turn_to_player_request_513C(StgRec *rec) {
    s32 delta;

    delta = Bearing_step_toward_angle((s32)St06_talker_5130_player_bearing, (s32)rec->f56, (s32)rec->f64);
    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Player_post_request((s32)PS1_A(&rec->pos), 3, 0, (s32)rec->f0C);
        Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
        rec->f09 = 1;
        rec->f08 = rec->f08 + 1;
        return;
    }
    Actor_anim_tick_b(rec);
}

/* When D_800987B0[0] is 0: calls Camera_move_end_scene_restore() and Actor_anim_select_yaw_pose(r, 1, 0),
 * increments f08 and returns. Otherwise calls Actor_anim_tick_b(r). */
void Stg_talker_wait_request_done_513C(StgRec *r) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    Actor_anim_tick_b(r);
}

/* Sets f56 to (f56 + delta) & 0xFFF with delta = Bearing_step_toward_angle(f5E, f56, f64) as an s16. When delta
 * is 0 and Camera_is_blending() is 0: calls Actor_anim_select_yaw_pose(r, 0, 0), sets f09 = 0, clears the mask
 * 0x80 of D_800B526D, ORs the player's f00 with 2, sets f08 = 1 and returns. Otherwise calls
 * Actor_anim_tick_b(r). */
void Stg_talker_turn_back_release_513C(StgRec *r) {
    s32 delta;
    PL_WORK *pl;

    delta = Bearing_step_toward_angle(r->prev_rot_y, r->f56, r->f64);
    r->f56 = ((u16)r->f56 + delta) & 0xFFF;
    pl = (PL_WORK *)Player_work;
    if ((((u32)delta << 0x10) == 0) && (Camera_is_blending() == 0)) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        r->f08 = 1;
        return;
    }
    Actor_anim_tick_b(r);
}

/* Calls the handler St06_actor_motion_snapshot_handlers[f3] with the record. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx_rec = (StgFx *)h;
    PS1_FN(StgFxFn, St06_actor_motion_snapshot_handlers[fx_rec->f3])(fx_rec);
}

void Table_lookup_entry_alt(u8 *, u8 *);

/* When f08 is 0: ORs f00 with 2, calls Table_lookup_entry_alt(h, 0), sets f158 = 0x02000200, the word at
 * +0x15C = 0x200 and f15E = 0x4210, calls Actor_anim_select_yaw_pose(h, 0, 0), increments f08 and returns.
 * Otherwise copies pos to pos2, fix to fix2 and rot to rot2, then calls Actor_anim_tick_b(h). */
void Stg_step_actor_motion_snapshot(StgFx *h) {
    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 |= 2;
        Table_lookup_entry_alt((u8 *)h, (u8 *)0);
        ((StgRec *)h)->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR((StgRec *)h, 0x200, 0);
        ((StgRec *)h)->f15E = 0x4210;
        Actor_anim_select_yaw_pose((u8 *)h, 0, 0);
        ((StgRec *)h)->f08 = ((StgRec *)h)->f08 + 1;
        return;
    }
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    Actor_anim_tick_b(h);
}

/* Copies pos to pos2 (8 bytes), fix x, y and z to fix2 and the word f28 to fix2.w, and rot to rot2
 * (8 bytes). Calls the handler St06_actor_slot_handlers[f03] with (r, f28), then, when the mask 0x02 of f00 is
 * set, Shadow_queue_actor(r, 0xC, 0x200, 0).
 * Entry of the kind table St06_pool_20_kind_10_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgMove *m;
    s32 t;

    m = (StgMove *)r;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos; /* PS1-layout */
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    t = r->f28;
    m->fix2.w = t;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot; /* PS1-layout */
    PS1_FN(StgFn3, St06_actor_slot_handlers[r->f03])(r, t);
    if (r->f00 & 2) {
        Shadow_queue_actor((u8 *)r, 0xC, 0x200, 0);
    }
}

/* Init of a stage object (kind not known): mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour 0x4210, f64 = 0x40,
 * f78 = St06_talk_npc_collision_bounds, the object put on the ground (Record_height_probe, f20 its 16.16 copy), f360 = 0xA, f44 = 0x80, f354.x = 0x80;
 * the sub-record at +0x348, f350/f352 and the work fields cleared. Same form as st0c Stg_talk_npc_setup and st08 Stg_talk_npc_setup.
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
    r->f78 = PS1_A(St06_talk_npc_collision_bounds);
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
