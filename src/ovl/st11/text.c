/* st11 (ST11.BIN): STAGE_CLOZER_WOODS, the game's save label "Clozer Woods" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrect.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "ovl/titlectl.h"

void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St11_scene_lock_slot_ids;
extern StgEnt8 St11_area_lock_flag_rows[];

extern u8 St11_scene_spawn_list_e[];

extern u8 St11_scene_spawn_list_d[];

extern u8 St11_scene_spawn_list_c[];

extern u8 St11_clozer_pair_release_spawn_list[];

void Scene_spawn_list(void *);
extern u8 St11_scene_spawn_list_a[];

void Pool_release_small_effect(u8 *arg0);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;

void Pool_defer_class20_free(u8 *arg0);

extern u8 St11_pool_20_handler_rows[];
extern u8 St11_pool_40_handler_rows[];
extern u8 St11_pool_60_handlers[];
extern u8 St11_effect_kind_handlers[];
extern u8 St11_pool_C0_handlers[];
extern u8 St11_pool_E0_handlers[];
/* Stores the PS1 addresses of St11_pool_20_handler_rows, St11_pool_40_handler_rows, St11_pool_60_handlers, St11_effect_kind_handlers, St11_pool_C0_handlers and
 * St11_pool_E0_handlers into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St11_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St11_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St11_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St11_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St11_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St11_pool_E0_handlers);
}

extern u32 St11_entry_backdrop_lists[];
extern s8 D_800C356D[];
extern s8 D_800B55FE[];
extern u32 St11_entry_spawn_lists[];
extern u32 St11_entry_scratchpad50_words[];
extern u8 St11_entry_environment_records[];
extern u32 St11_entry_environment_indices[];
extern u8 St11_environment_blocks[];
void Stg_entry_finish_tracking_and_flags(void);
/* Copies the selected entry's rectangle and table words to scratchpad 0x40..0x53,
 * enables player entry, then starts its spawn list, block, record and controller.
 * The copy of Stg_entry_setup (st0a, st17, st1d). */
/* FAKEMATCH(F354, edited body): the table word's address is taken before the 0x48 store and read at the 0x50 store (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, St11_entry_backdrop_lists[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off);
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &St11_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St11_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St11_environment_blocks[St11_entry_environment_indices[entry] * 8], &St11_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_entry_finish_tracking_and_flags();
}

/* Calls Scene_clear_spawned_actor_tracking(), then Scene_apply_area_lock_rows(&St11_scene_lock_slot_ids, &St11_area_lock_flag_rows[D_800C1B62[0]]), and sets the
 * word D_800989FC to 0. */
void Stg_entry_finish_tracking_and_flags(void) {
    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St11_scene_lock_slot_ids), (u8 *)&St11_area_lock_flag_rows[D_800C1B62[0]]);
    D_800989FC = 0;
}

extern TitleCtl D_800989F8[];
extern u32 St11_area_handler_rows[], St11_entry_scene_handlers[];

/* Calls the handler of the title controller D_800989F8 for the current screen: when Sce_flag_test(0x1FF) is zero the handler
 * St11_entry_scene_handlers[D_800C1B61[0]], otherwise the one in the table St11_area_handler_rows[D_800C1B62] at the index D_800C1B61[0]. What the flag
 * test checks is not read yet. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FFU) == 0) {
        PS1_FN(StgFn, St11_entry_scene_handlers[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (Sce_flag_test(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, St11_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

/* When obj->f04 is 0, calls Scene_spawn_list(St11_scene_spawn_list_a) and does f04 += 1, so the call is made
 * once. */
void St11_spawn_list_9B8C_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St11_scene_spawn_list_a);
        obj->f04++;
    }
}

void Scene_release_spawned_actor(s32);

/* Spawns the selected entry's actor list on the first step.
 * Releases tracked actor slots 0 and 1, then advances the controller. */
void Stg_setup_clozer_entry_and_release_pair(StgRec *controller) {
    if (controller->f04 == 0) {
        Scene_spawn_list(St11_clozer_pair_release_spawn_list);
        Scene_release_spawned_actor(0);
        Scene_release_spawned_actor(1);
        controller->f04++;
    }
}

/* When obj->f04 is 0, calls Scene_spawn_list(St11_clozer_pair_release_spawn_list) and does f04 += 1. */
void St11_spawn_list_9B94_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St11_clozer_pair_release_spawn_list);
        obj->f04++;
    }
}

/* When obj->f04 is 0, calls Scene_spawn_list(St11_scene_spawn_list_c) and does f04 += 1. */
void St11_spawn_list_9B9C_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St11_scene_spawn_list_c);
        obj->f04++;
    }
}

/* When obj->f04 is 0, calls Scene_spawn_list(St11_scene_spawn_list_d) and does f04 += 1. */
void St11_spawn_list_9BA4_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St11_scene_spawn_list_d);
        obj->f04++;
    }
}

/* When obj->f04 is 0, calls Scene_spawn_list(St11_scene_spawn_list_e) and does f04 += 1. */
void St11_spawn_list_9BAC_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St11_scene_spawn_list_e);
        obj->f04++;
    }
}

u8 *Scene_spawn_preserving_slot(u8 *);
extern u8 St11_entry_spawn_21b_without_22b[];
extern u8 St11_entry_spawn_without_23c[];

/* During the initial Clozer Woods entry, checks scene flags to select
 * up to two spawn records. Always records the entry with flag 0x1FF. */
s32 Stg_spawn_clozer_entry_flag_records(StgRec *unused) {
    if (*(u8 *)&D_800989FC == 0) {
        if ((Sce_flag_test(0x21BU) != 0) && (Sce_flag_test(0x22BU) == 0)) {
            Scene_spawn_preserving_slot(St11_entry_spawn_21b_without_22b);
        }
        if (Sce_flag_test(0x23CU) == 0) {
            Scene_spawn_preserving_slot(St11_entry_spawn_without_23c);
        }
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

extern u32 St11_hopper_handlers[];
typedef void U8Fn(u8 *);

/* Calls the handler St11_hopper_handlers[f08] with the record, then clears the word at +0x35C. */
void Stg_run_state_clear_f35C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(U8Fn, St11_hopper_handlers[obj->f08])((u8 *)obj);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
}

void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St11_hopper_f78_data[]; /* data whose address goes to +0x78 */
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_actor_shadow_step(u8 *obj);
/* Entry 0 of the mode table St11_hopper_handlers: set-up of the stage object the throw makes (st05 Stg_step_companion_throw). Sets mask 0x02 of f00, the draw
 * words and colour 0x4210, clears the work pairs, sets the sub-record flags to 0x10E and f37E to 0x12C, calls Chase_init on +0x36C and
 * copies byte +0x18 of the type's D_80098844 entry to f6E/fB0/fB2. Kind f03 0..2 picks f09 and animation 0 (kind 1 also clears flags
 * mask 0x100); then Stg_actor_shadow_step. The same function as st05 Stg_hopper_init (tools/families.py).
 * Slot 0 of the hopping actor's three-entry state table St11_hopper_handlers (slot 1 its shadow step, which runs the five-entry mode table). */
void Stg_hopper_init(u8 *h) {
    StgRec *obj = (StgRec *)h;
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
        obj->f78 = PS1_A(St11_hopper_f78_data);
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
    Stg_actor_shadow_step((u8 *)obj);
}

void Actor_anim_tick_b(void *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
s32 Stg_actor_shadow_take_hit(StgRec *arg0);
extern u32 St11_shadow_actor_mode_handlers[];
/* Saves the actor transform before its state handler runs each frame.
 * Advances animation, timers and collision, then draws the enabled effect
 * from a shadow position lowered by 0x28. The two effect words are callee state.
 * The same function as st0a's Stg_actor_shadow_step (identical asm: tools/families.py). */
/* FAKEMATCH(D12, edited body): duplicate shadow-position updates selected by f01 (F2, 2026-11-18 ruling). */
void Stg_actor_shadow_step(u8 *object) {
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
    PS1_FN(StgFn, St11_shadow_actor_mode_handlers[actor->f09])(actor);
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

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St11_defer_record_3C0_free_0A50(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* Switch on the state byte. Case 0 does state += 1 and sets fAC = 0, then falls into case 1. Case
 * 1 sets mask 0x0001 in the halfword flags of the group at +0x348 when mask 0x0010 of those flags
 * is set or when the word at +0x35C & 0x00FFFFFF is non-zero.
 * Mode 0 of the hopping actor's mode table St11_shadow_actor_mode_handlers: waits for a hit (or damage taken this frame), then sets the flag that sends it to mode 4. */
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

/* Switch on state, with the group at +0x348 holding the halfwords flags, f4 (+4) and f8 (+8). Case
 * 0 does state += 1, sets fAC = 0x21, f44 = 0xD, f46 = -0x18 and f110 = 7, sets f4 = 4 and f8 = 0,
 * clears mask 0x0008 of flags and falls into case 1. Case 1 decrements f4; while it stays >= 0 it
 * returns, after calling Actor_move_by_heading(rec, f44, f46, 0) and Contact_move_actor(rec) when it is below
 * 2. When it goes negative it sets f4 = 7 and fAC = 0x22, does state += 1 and falls into case 2.
 * Case 2 decrements f4, sets rise = 4 - f4, f46 = rise * 8, calls Actor_move_by_heading(rec, f44 * 0x10,
 * (rise << 19) >> 12 (arithmetic), 0) and Contact_move_actor(rec); for a non-zero hit it sets f44 = 0
 * when mask 0xF00 is set and, when mask 0x1000 is set and f4 <= 0, sets f4 = 0x12 and fAC = 0x23
 * and does state += 1. Case 3 decrements f4 and, once it is negative, sets f110 = 6 and sets mask
 * 0x0109 in flags.
 * Mode 1 of the hopping actor's five-entry mode table St11_shadow_actor_mode_handlers: a short, flat hop forward, landing on a hit (mask 0x1000). */
void Stg_hopper_hop_short(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown; /* matching: countdown stays an unsigned halfword (an s32 or u32 local turns two loads from lhu into lh) */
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

/* The group at 0x348 of the record up to its halfword at +8 (StgRec's sub and f350), for the state handler that clears +8 through the group pointer. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[2];
    s16 phase_timer;         /* 0x04 */
    s16 f6;         /* 0x06 */
    s16 f8;         /* 0x08 (StgRec f350) */
} StgSubF8;
PS1_LAYOUT(StgSubF8, 0xA);

/* Switch on state, with the group at +0x348 holding the halfwords flags, f4 (+4) and f8 (+8). Case
 * 0 sets fAC = 0x25, f44 = -0xB, f46 = -0x18 and f110 = 7, does state += 1, sets f4 = 4 and f8 =
 * 0, clears mask 0x0008 of flags and falls into case 1. Case 1 decrements f4; when it is negative
 * it sets f4 = 0xB and fAC = 0x26, does state += 1 and continues into the case 2 step, otherwise
 * when f4 < 2 it calls Actor_move_by_heading(rec, f44, f46, 0) and Contact_move_actor(rec). Case 2 sets t = 8 -
 * (f4 - 1), f4 = f4 - 1 and f46 = t * 8, calls Actor_move_by_heading(rec, f44 << 4, (t << 19) >> 12
 * (arithmetic), 0) and Contact_move_actor(rec); for a non-zero hit it sets f44 = 0 when mask 0xF00 is
 * set and, when mask 0x1000 is set and f4 <= 0, sets f4 = 0x26 and fAC = 0x27 and does state += 1.
 * Case 3 decrements f4 and, once it is negative, sets f4 = 0x11 and fAC = 0x28, does state += 1
 * and continues into the case 4 step. Case 4 decrements f4 and, once it is negative, sets mask
 * 0x0109 in flags and f110 = 6. */
void Stg_hopper_hop_back(StgRec *obj) {
    StgSubF8 *sub = (StgSubF8 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 n;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        obj->anim_id = 0x25;
        obj->vel_x = -0xB;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        obj->state++;
        sub->phase_timer = 4;
        sub->f8 = 0;
        sub->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        sub->phase_timer = sub->phase_timer - 1;
        if (sub->phase_timer < 0) {
            sub->phase_timer = 0xB;
            obj->anim_id = 0x26;
            obj->state++;
            goto step;
        }
        if (sub->phase_timer < 2) {
            Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
            Contact_move_actor((u8 *)obj);
        }
        break;
    case 2:
    step:
        n = (u16)sub->phase_timer - 1;
        rise = 8 - n;
        sub->phase_timer = n;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, (u32)(s32)obj->vel_x << 4, (s32)((u32)rise << 19) >> 12, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->phase_timer <= 0) {
                sub->phase_timer = 0x26;
                obj->anim_id = 0x27;
                obj->state++;
            }
        }
        break;
    case 3:
        sub->phase_timer = sub->phase_timer - 1;
        if (sub->phase_timer < 0) {
            sub->phase_timer = 0x11;
            obj->anim_id = 0x28;
            obj->state++;
            goto last;
        }
        break;
    case 4:
    last:
        sub->phase_timer = sub->phase_timer - 1;
        if (sub->phase_timer < 0) {
            sub->flags |= 0x109;
            obj->f110 = 6;
        }
        break;
    }
}

s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
extern u8 St11_hopper_drop_triggers[4];
extern u8 St11_hopper_drop_point_indices[][4];

/* The group at 0x348 as this handler sees it (PS1-layout: offsets from 0x348 in the comments; the same bytes as StgRec's sub, f34C and f35C). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[2];
    s16 puff_frame;         /* 0x04 */
    u8 pad6[2];
    s16 f8;         /* 0x08 */
    u8 padA[0xA];
    u32 hit_word;        /* 0x14 */
    u8 pad18[0x1C];
    s16 drops;        /* 0x34 */
} StgSubHit;
PS1_LAYOUT(StgSubHit, 0x38);

/* State handler (switch on the state byte, PS1-layout group at 0x348): state 4 spawns four effects at the vectors the table St11_hopper_drop_point_indices row names whenever
 * the counter reaches St11_hopper_drop_triggers[f0B], or, when the group's word 0x14 has bit 0x20000000, turns toward the bearing from Bearing_turn_quadrant and falls into state 0
 * (launch: animation 4, speed words, sound 0xA2); states 1 and 2 move, test the hit (Contact_move_actor) and on bit 0x1000 start the next state; state 3 waits for
 * the byte 0xA4 to clear. Sets the colour 0x190C.
 * Mode 3 of the hopping actor's mode table St11_shadow_actor_mode_handlers: bounces high (f46 -0x300), dropping a pickup (Stage_pickup_drop_row) on landings, up to three. */
void Stg_hopper_bounce_drop(StgRec *obj) {
    StgSubHit *s = (StgSubHit *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 i;
    s32 hit;
    s32 r;
    StgFx *fx;

    switch (obj->state) {
    case 4:
        if (!(s->hit_word & 0x20000000)) {
            if (s->puff_frame == St11_hopper_drop_triggers[obj->f0B]) {
                if (s->drops < 3) {
                    i = 0;
                    do {
                        fx = (StgFx *)Pool_take_small_effect();
                        if (fx == NULL) {
                            break;
                        }
                        fx->flag = 3;
                        fx->kind = 0x83;
                        fx->f3 = 0;
                        fx->f1C = obj->f180[St11_hopper_drop_point_indices[obj->f0B][i]].vx;
                        fx->f1E = (u16)obj->f180[St11_hopper_drop_point_indices[obj->f0B][i]].vy - i * 0xC;
                        fx->f20 = obj->f180[St11_hopper_drop_point_indices[obj->f0B][i]].vz;
                        i++;
                    } while (i < 4);
                    obj->f0B = (obj->f0B + 1) & 3;
                }
            }
            s->puff_frame = ((u16)s->puff_frame + 1) & 0x3F;
            break;
        }
        r = Bearing_turn_quadrant(&obj->pos, (u8 *)s + 0x1C /* PS1-layout */, obj->f56, 0);
        if (r & 0xFFFF0000) {
            obj->f56 = (r + 0x800) & 0xFFF;
        } else {
            obj->f56 = r;
        }
        /* Matching form: one halfword clear over state and f0B (the two byte stores change eight listing lines and the size). */
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* fall through */
    case 0:
        obj->anim_id = 4;
        /* Matching form: f44 and f46 are stored again below before they are read; the first pair is kept because removing it changes nine lines and the size. */
        obj->vel_x = -0x100;
        obj->vel_y = 0x300;
        obj->f0B = 0;
        obj->f110 = 7;
        obj->state++;
        s->f8 = 0;
        s->puff_frame = 0;
        s->flags = (s->flags | 0x20) & 0xFFB3;
        obj->vel_x = 0x100;
        obj->vel_y = -0x300;
        obj->accel_y = 0x80;
        Sound_queue_command_at(0xA2, &obj->pos);
        /* fall through */
    case 1:
    case 2:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
        obj->vel_y = (u16)obj->vel_y + (u16)obj->accel_y;
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->f56 = ((u16)obj->f56 + 0x800) & 0xFFF;
            }
            if (hit & 0x1000) {
                if (!(s->flags & 0x40)) {
                    s->flags |= 0x40;
                    if (s->flags & 0x80) {
                        if (s->drops < 3) {
                            s->drops++;
                            Stage_pickup_drop_row((u8 *)obj, &obj->pos, 1);
                        }
                    }
                    s->flags |= 0x80;
                }
                Sound_queue_command_at(0xDA, &obj->pos);
                obj->vel_x = 0x60;
                obj->vel_y = -0x200;
                obj->state++;
            }
        }
        break;
    case 3:
        if (obj->fA4 == 0) {
            obj->f0B = 0;
            obj->anim_id = 5;
            obj->state++;
        }
        break;
    }
    obj->f15E = 0x190C;
}

/* Step of an st11 stage object: state 0 sets f44 = 0xC0, f66 = 0x18 and fAC = 9, then (as state 1) turns f56 by
 * Bearing_step_yaw(player pos, pos, f56, 0x18), moves by f44 (Actor_move_by_heading) and puts the height Record_height_probe gives into pos.y and f20.
 * A Contact_move_actor hit (mask 0xF00) or a height change over 0x10 restores pos/fix from pos2/fix2 and adds 0x800 to f56. When the low
 * nine bits of sub.f2/sub.cnt are 0 it sets f09 = 1 and clears state and f0B. The same asm as st06 Stg_hopper_chase_player.
 * Mode 4 of the hopping actor's mode table St11_shadow_actor_mode_handlers: chases the player on the ground (speed 0xC0), turning back off walls and ledges, until mode 1. */
/* FAKEMATCH(D7): the real member &rec->sub is formed at entry and read once (the f2/cnt halfword) after four calls; D7 R2 covers exactly one call (D7, refused 2026-11-02; R2 scope 2026-11-11 11:25) */
void Stg_hopper_chase_player(StgRec *rec) {
    StgSub *sub = &rec->sub; /* D7 R2 (2026-11-11): a real member of its own type, set here and used once (the f2/cnt halfword) after the calls; the asm forms this address at the top (addiu s2, s1, 0x348) */
    s32 hit;
    s32 ground;
    u32 state;
    PL_WORK *pl;
    StgPos *target;
    s32 y;

    state = rec->state;
    pl = (PL_WORK *)Player_work;
    if (state != 0) {
        if (state == 1) {
            goto steer;
        }
        return;
    }
    rec->state = 1;
    rec->vel_x = 0xC0;
    rec->f66 = 0x18;
    rec->anim_id = 9;
steer: /* shared tail of the first-call setup and state 1 */
    target = &pl->pos;
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)target, (SVECTOR *)&rec->pos, rec->f56, 0x18)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    hit = Contact_move_actor((u8 *)rec);
    ground = Record_height_probe((u8 *)rec);
    rec->pos.y = ground;
    rec->f20 = (u32)(s32)ground << 16;
    if ((hit & 0xF00) == 0) {
        y = rec->pos.y;
        if ((s32)(y - ((StgMove *)rec)->pos2.y) >= 0) {
            if ((s32)(y - ((StgMove *)rec)->pos2.y) >= 0x11) {
                goto turn;
            }
        } else if ((s32)(((StgMove *)rec)->pos2.y - y) >= 0x11) {
            goto turn;
        }
    } else {
turn: /* shared: snap back to the saved position and half-turn */
        ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
        ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
    }
    if ((STG_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0x1FF) == 0) {
        rec->f09 = 1;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    }
}

extern u8 St11_hit_effect_point_indices[4];

/* Damage handler of the shadow actor, called by its per-frame step when the sub flags have both bits of mask 0x104;
 * always returns 1. The damage is the low 24 bits of the word at +0x35C. With word mask 0x38000000 it moves f6E to fB2,
 * subtracts the damage and, when (s16)f6E <= 0, sets f6E = fB2 = -1, spawns up to four kind-1 effects, sets f09 = 3 and
 * takes byte 0x19 of the kind's record (the fA limit) as the amount. With sub flags mask 8 it adds the amount to fA and,
 * on word mask 0x20000000 or fA >= that limit, plays 0xA2 and turns f56 away (f09 = 1 or 2). Else sound 0xA0 (no mask 8)
 * or 0xA3 (no mask 0x38000000). */
s32 Stg_actor_shadow_take_hit(StgRec *obj) {
    StgDamageTail *tail = (StgDamageTail *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 amount;
    s16 i; /* matching form: a narrow loop index (an s32 index changes 59 lines: sign extension and register allocation) */
    u16 new_life;
    StgFx *fx;
    s32 turn;

    amount = ((StgTail348 *)((u8 *)obj + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & ((1u << 24) - 1);
    if (amount != 0) {
        if (((StgTail348 *)((u8 *)obj + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 0x38000000) {
            /* NEEDED (formlint plain variants): reread obj->f6E x2 cached in a new local of the
             * field's own type: 13 differing lines, size 600 -> 604 B.
             */
            obj->fB2 = obj->f6E;
            new_life = obj->f6E - amount;
            obj->f6E = new_life;
            if ((s16)new_life <= 0) {
                obj->fB2 = -1;
                obj->f6E = -1;
                obj->sub.flags = obj->sub.flags & 0xFFF3;
                i = 0;
                amount = PS1_P(u8, *PS1_P(u32, D_80098844 + obj->f02 * 4))[0x19]; /* PS1-layout */
                do {
                    fx = (StgFx *)Pool_take_small_effect();
                    if (fx == NULL) {
                        break;
                    }
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 3;
                    fx->f1C = obj->f180[St11_hit_effect_point_indices[i]].vx;
                    fx->f1E = (u16)obj->f180[St11_hit_effect_point_indices[i]].vy - i * 0xC;
                    fx->f20 = obj->f180[St11_hit_effect_point_indices[i]].vz;
                    i++;
                } while (i < 4);
                obj->f09 = 3;
                /* Matching form: the combined state/f0B halfword clear (two byte stores change eight lines and the size). */
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            }
            if (((StgSub *)tail)->flags & 8) {
                /* NEEDED (formlint plain variants): reread tail->fA x2 cached in a new local of the
                 * field's own type: 7 differing lines, size 600 -> 604 B.
                 */
                tail->flinch_damage = tail->flinch_damage + amount;
                if ((*(u32 *)((u8 *)tail + 0x14) /* PS1-layout */ & 0x20000000) || ((s16)tail->flinch_damage >= PS1_P(u8, *PS1_P(u32, D_80098844 + obj->f02 * 4))[0x19] /* PS1-layout */)) {
                    Sound_queue_command_at(0xA2, &obj->pos);
                    turn = Bearing_turn_quadrant(&obj->pos, (u8 *)tail + 0x1C /* PS1-layout */, obj->f56, 0);
                    obj->f56 = turn + 0x800;
                    if (turn & 0xFFFF0000) {
                        obj->f09 = 1;
                    } else {
                        obj->f09 = 2;
                    }
                    tail->flinch_damage = 0;
                }
                /* Matching form: the combined state/f0B halfword clear, as above. */
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            } else {
                Sound_queue_command_at(0xA0, &obj->pos);
            }
            obj->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &obj->pos);
        }
    }
    return 1;
}

extern u32 St11_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St11_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St11_near_actor_handlers[obj->f08])(obj);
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
extern u8 St11_near_actor_reach_box[];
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
    actor->f10 = PS1_A(St11_near_actor_reach_box);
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

void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *arg0);
typedef struct { s32 w0, w1, w2; } Row12;
PS1_LAYOUT(Row12, 0xC);
extern Row12 St11_near_actor_draw_parameters[];
extern u32 St11_near_actor_mode_handlers[];

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St11_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St11_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    Row12 *shape = &St11_near_actor_draw_parameters[actor->f02];
    StgSub *sub = &actor->sub; /* kept for the final flag test only: the original holds the group address in a register across the calls (the first test reads actor->sub directly) */

    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (actor->sub.flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St11_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            s32 ground_y = Record_height_probe((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)(s32)ground_y << 16;
        }
        if (actor->prev_anim_id != *(u8 *)&actor->anim_id) {
            Actor_anim_select_yaw_pose((u8 *)actor, *(u8 *)&actor->anim_id, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape->w0, shape->w1, shape->w2);
        }
        /* Matching form: two calls in separate arms (one call with a conditional mode changes five lines and the size). */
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

extern u32 St11_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St11_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St11_idle_state_handlers[obj->state])(obj);
}

extern u8 St11_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC to Stg_near_stand_anim(f02), sets the halfword f350 to a byte picked at random (rand() & 0xF)
 * from row (f0E & 3) of the 16-byte-wide table St11_idle_wait_delays, then increments the state byte. */
void Stg_idle_wait_start(StgRec *obj) {
    u8 *row = St11_idle_wait_delays[obj->f0E & 3];

    obj->anim_id = Stg_near_stand_anim(obj->f02);
    obj->f350 = row[rand() & 0xF];
    obj->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Decrements the halfword f350. When it reaches 0, sets f350 to 0x78 if f02 is 0x49 and to 1
 * otherwise, sets fAC to Stg_near_action_anim(f02) and increments the state byte. */
void Stg_idle_wait(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        if (obj->f02 == 0x49) {
            obj->f350 = 0x78;
        } else {
            obj->f350 = 1;
        }
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * Runs only when f350 is 0 or its decrement (done only when f350 was nonzero) reaches 0, and then
 * only when the signed byte fA7 is negative. In that case, if f02 is 0x49 sets fAC to 9 and
 * increments the state byte, otherwise sets the state byte to 0. */
void Stg_idle_action_end(StgRec *obj) {
    if (obj->f350 == 0 || --obj->f350 == 0) {
        if (obj->fA7 < 0) {
            if (obj->f02 == 0x49) {
                obj->anim_id = 9;
                obj->state++;
            } else {
                obj->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * Sets the state byte to 0 when the signed byte fA7 is negative. */
void Stg_idle_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 0;
    }
}

extern u32 St11_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St11_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St11_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C to 0, sets f35E and f366 to f0E * 8, sets f44 to Stg_near_move_speed(rec, 1), clears f46 and
 * f48 and increments the state byte. */
void Stg_near_mode1_begin(StgRec *obj) {
    obj->f35C = 0;
    obj->f35E = obj->f366 = obj->f0E * 8;
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->state++;
}

extern u8 St11_near_mode1_delays[][16];
extern u8 St11_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St11_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s from the byte table St11_near_mode1_action_choices at index (f0D & 0x30) + (rand() & 0xF). Case 0 sets fAC
 * to Stg_near_walk_anim(f02) and f44 to Stg_near_move_speed(rec, 1). Case 1 sets fAC to Stg_near_stand_anim(f02)
 * and selects row 1 of St11_near_mode1_delays (row 0 otherwise). Any other value sets s to 0xFF when the
 * sub-record halfword f16 equals its f1E, else it sets fAC to Stg_near_walk_anim(f02), f64 to the
 * sub-record halfword fA (plus 0x800, masked with 0xFFF, when its f14 is 0) and selects St11_near_mode1_turn_delays. After the switch it always stores a random byte (rand() & 0xF)
 * of the selected row into the sub-record halfword f8. Unless s is 0xFF it then sets the state
 * byte to state + 1 + s. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St11_near_mode1_delays[0];
    u8 *idx = St11_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&rec->sub;
    switch (s) {
    case 0:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        rec->vel_x = Stg_near_move_speed(rec, 1);
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St11_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St11_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(rec, f44, 0, 0). If --f35E is 0, sets f64 to the nibble of f0F (low nibble
 * when f35C is nonzero, high nibble otherwise) shifted left by 8 and sets the state byte to 5.
 * Else if --f350 is 0, sets the state byte to 1. Else, if Stg_player_in_front_box(rec, 0x40, 0x64) is
 * nonzero, sets fAC to Stg_near_stand_anim(f02), f350 to 0x3C and the state byte to 9. */
void Stg_near_mode1_walk(StgRec *obj) {
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    if (--obj->f35E == 0) {
        /* NEEDED (formlint plain variants): reread obj->f0F x2 cached in a new local of the field's
         * own type: 12 differing lines, size 228 -> 216 B.
         */
        obj->f64 = ((obj->f35C != 0) ? ((u8)obj->f0F & 0xF) : ((u8)obj->f0F >> 4)) << 8;
        obj->state = 5;
    } else if (--obj->f350 == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64) != 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->f350 = 0x3C;
        obj->state = 9;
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

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta is Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0, sets the state byte to 1, f35C to 1 -
 * f35C and f35E to f366 - f35E. In every case then sets f56 to (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *obj) {
    s16 delta;

    delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = 1;
        obj->f35C = 1 - obj->f35C;
        obj->f35E = obj->f366 - obj->f35E;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta is Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0, sets f350 to 0x14, fAC to
 * Stg_near_stand_anim(f02) and increments the state byte. In every case then sets f56 to (f56 + delta) &
 * 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *obj) {
    s16 delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);

    if (delta == 0) {
        obj->f350 = 0x14;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->state++;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Decrements f350. When it reaches 0, sets fAC to Stg_near_action_anim(f02), f350 to 0x46 and increments
 * the state byte. */
void Stg_near_mode1_action_start(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->f350 = 0x46;
        obj->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When the signed byte fA7 is negative and f02 is not 0x49, sets fAC to Stg_near_stand_anim(f02). Then
 * decrements the sub-record halfword f8; when it reaches 0, if f02 is 0x49 sets fAC to 9 and the
 * state byte to 10, otherwise sets fAC to Stg_near_walk_anim(f02) and increments the state byte. Still
 * inside that test it sets f64 to the sub-record halfword fA (plus 0x800, masked with 0xFFF, when
 * its f14 is 0) and copies the sub-record f1E into its f16. */
void Stg_near_mode1_action_wait(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)&rec->sub;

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
 * delta is Bearing_step_toward_angle(f64, f56, 0x40); sets f56 to (f56 + delta) & 0xFFF. When delta is 0, sets
 * the state byte to 1; when f35C is nonzero it also copies the position f354 into pos, sets the
 * fixed-point x, y, z to the position shifted left by 16 and f56 to f352. Then (still when delta
 * is 0) sets f35C to 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    /* NEEDED (formlint plain variants): local delta: s16 -> s32: 1 differing lines, size 188 -> 184
     * B.
     */
    s16 delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);

    obj->f56 = (obj->f56 + delta) & 0xFFF;
    if (delta == 0) {
        obj->state = 1;
        if (obj->f35C != 0) {
            obj->pos = obj->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            obj->f56 = obj->f352;
        }
        obj->f35C = 1 - obj->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * Decrements f350; when it reaches 0 calls Stg_player_in_front_box(rec, 0x40, 0x64). If that is nonzero and
 * f35E is at least f366 - 5, sets f350 to 0x3C; if nonzero and f35E is smaller, sets fAC to
 * Stg_near_walk_anim(f02), the state byte to 4 and f64 to (f56 + 0x800) & 0xFFF. If it returns 0, sets
 * the state byte to 1. */
void Stg_near_mode1_blocked_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            if (obj->f35E >= obj->f366 - 5) {
                obj->f350 = 0x3C;
            } else {
                obj->anim_id = Stg_near_walk_anim(obj->f02);
                obj->state = 4;
                obj->f64 = (obj->f56 + 0x800) & 0xFFF;
            }
        } else {
            obj->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When the signed byte fA7 is negative, sets the state byte to 8 and fAC to Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 8;
        obj->anim_id = Stg_near_walk_anim(obj->f02);
    }
}

extern u32 St11_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St11_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St11_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Clears f35C, f35E, f362, f46 and f48, increments the state byte, and sets f366 and f360 to f0E *
 * 8 (narrowed to a halfword). */
void Stg_near_mode2_begin(StgRec *obj) {
    u32 state = obj->state;
    u32 e = obj->f0E;
    s32 v;
    obj->f35C = 0;
    obj->f35E = 0;
    obj->f362 = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    state++;
    v = e << 3;
    obj->f366 = v;
    obj->f360 = v;
    obj->state = state;
}

extern u8 St11_near_mode2_delays[][16];
extern u8 St11_near_mode2_action_choices[];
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
 * Chooses a state action from St11_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected St11_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = St11_near_mode2_delays[0];
    s32 action = St11_near_mode2_action_choices[rand() & 0xF];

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
        countdowns = St11_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St11_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St11_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * Works on the +0x348 tail. When f362 is 0 and f35C is 0 and f360 equals f366, it sets f56 to f352
 * and pos to f354 and rewrites f1C, f20 and f24 as pos x, y, z shifted left by 16; when f362 is 0
 * and that test fails it goes straight to the step below. When f362 is nonzero, if the tail
 * halfword f14 is 0 and its f18 is 1, it sets f56 to (tail fA + 0x800) & 0xFFF, copies the
 * position stored at tail +0xC into pos and rewrites f1C, f20 and f24 the same way. Step part, run
 * in all paths, calls Actor_move_by_heading(rec, f44, 0, 0) and decrements tail f18. At 0 it sets f64 to
 * (f56 + 0x800) & 0xFFF, tail f16 to 1 - f16 and the state byte to 1. Otherwise it decrements tail
 * f8; at 0 it sets the state byte to 1, else when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero it
 * sets fAC to Stg_near_stand_anim(f02), tail f8 to 0x3C and the state byte to 6. */
void Stg_near_mode2_walk(StgRec *obj) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0) {
        if ((obj->f35C == 0) && (obj->f360 == obj->f366)) {
            obj->f56 = obj->f352;
            obj->pos = obj->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as obj->f362, so this is always true here); obj->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            obj->f56 = (tail->home_heading + 0x800) & 0xFFF;
            obj->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
            obj->f20 = (u32)(s32)obj->pos.y << 16; /* the position's y, between x and z */
            obj->f24 = (u32)(s32)obj->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        obj->f64 = (obj->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            obj->state = 1;
        } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            obj->anim_id = Stg_near_stand_anim(obj->f02);
            tail->countdown = 0x3C;
            obj->state = 6;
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
 * delta is Bearing_step_toward_angle(f364, f56, f350). When (s16)delta is 0, flips f35C to 1 - f35C only if
 * f35E is nonzero, sets the state byte to 1, f362 to 1 - f362 and f360 to f366 - f360 + 1. In
 * every case then sets f56 to (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *obj) {
    s32 delta = Bearing_step_toward_angle(obj->f364, obj->f56, obj->f350);

    if ((s16)delta == 0) {
        if (obj->f35E != 0) {
            obj->f35C = 1 - obj->f35C;
        }
        obj->state = 1;
        obj->f362 = 1 - obj->f362;
        obj->f360 = obj->f366 - obj->f360 + 1;
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * Decrements f350. When it reaches 0, if Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero sets fAC to
 * Stg_near_walk_anim(f02), f350 to 0x64, the state byte to 5 and f364 to (f56 + 0x800) & 0xFFF; if it
 * returns 0 sets the state byte to 1. */
void Stg_near_mode2_blocked_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            obj->anim_id = Stg_near_walk_anim(obj->f02);
            obj->f350 = 0x64;
            obj->state = 5;
            obj->f364 = (obj->f56 + 0x800) & 0xFFF;
        } else {
            obj->state = 1;
        }
    }
}

extern u32 St11_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St11_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St11_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 to Stg_near_move_speed(rec, 1), clears f46 and f48, sets f35C to f0E * 0x10 and f35E to f0F *
 * 0x10 and increments the state byte. */
void Stg_wander_init(StgRec *obj) {
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f35C = obj->f0E * 0x10;
    obj->f35E = obj->f0F * 0x10;
    obj->state++;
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
extern u8 St11_wander_kind_2A_action_choices[];
extern u8 St11_wander_kind_2A_fast_walk_choices[];
extern u8 St11_wander_action_choices[];
extern u8 St11_wander_fast_walk_choices[];
extern u8 St11_wander_delays[];
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *obj) {
    StgSubBox *t = (StgSubBox *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (obj->f02 == 0x2A) {
        row = St11_wander_kind_2A_action_choices;
        away = St11_wander_kind_2A_fast_walk_choices;
        wait = St11_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St11_wander_action_choices;
        away = St11_wander_fast_walk_choices;
        wait = St11_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((obj->f0D & 8) || away[rand() & 0xF] != 0) {
            obj->anim_id = 2;
            obj->vel_x = Stg_near_move_speed(obj, 2);
        } else {
            obj->anim_id = Stg_near_walk_anim(obj->f02);
            obj->vel_x = Stg_near_move_speed(obj, 1);
        }
        break;
    case 1:
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = obj->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = obj->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            obj->vel_x = Stg_near_move_speed(obj, 1);
            obj->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        obj->f64 = rand() & 0xFFF;
        obj->anim_id = Stg_near_walk_anim(obj->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = obj->state + 1;

        obj->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, returns after either (f02 is 0x2A) saving the
 * old state byte in f360 and (u8)fAC in f362 and setting the state byte to 6, or (any other f02)
 * setting the state byte to 1. Otherwise calls Actor_move_by_heading(rec, f44, 0, 0) and clamps pos.x into
 * the range f354.x +/- f35C and pos.z into f354.z +/- f35E. On leaving the x range it sets pos.x
 * to the limit, the state byte to 5, f366 to 2, f64 to 0x1000 - f56 and adds 0xA to f350. On
 * leaving the z range it sets pos.z to the limit, the state byte to 5, f64 to (0x800 - f56) &
 * 0xFFF, f366 to 2 and adds 0xA to f350. Then rewrites f1C, f20 and f24 as pos x, y, z shifted
 * left by 16, and decrements f350, setting the state byte to 1 when it reaches 0. */
void Stg_wander_walk(StgRec *obj) {
    StgSubTail *t = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    /* NEEDED (formlint plain variants): local lo2: s16 -> s32: 18 differing lines, size 416 -> 412
     * B.
     */
    s16 lo2;
    /* NEEDED (formlint plain variants): local half2: s16 -> s32: 17 differing lines, size 416 ->
     * 412 B.
     */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        if (obj->f02 == 0x2A) {
            u32 old = obj->state;

            obj->state = 6;
            obj->f360 = old;
            /* NEEDED (formlint plain variants): cast (u8) removed: 10 differing lines, size 416 ->
             * 424 B.
             */
            obj->f362 = (u8)obj->anim_id;
            return;
        }
        obj->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    lo = obj->f354.x;
    half = obj->f35C;
    cur = obj->pos.x;
    if ((lo + half) < cur) {
        obj->pos.x = lo + half;
        obj->state = 5;
        obj->f366 = 2;
        /* NEEDED (formlint plain variants): reread obj->f56 x4 cached in a new local of the field's
         * own type: 11 differing lines, size 416 -> 412 B.
         */
        obj->f64 = 0x1000 - obj->f56;
        obj->f350 = obj->f350 + 0xA;
    } else if (cur < (lo - half)) {
        obj->pos.x = lo - half;
        obj->state = 5;
        obj->f366 = 2;
        obj->f64 = 0x1000 - obj->f56;
        obj->f350 = obj->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = obj->pos.z;
    if ((lo2 + half2) < cur2) {
        obj->pos.z = lo2 + half2;
        obj->state = 5;
        obj->f64 = (0x800 - obj->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        obj->pos.z = lo2 - half2;
        obj->state = 5;
        obj->f64 = (0x800 - obj->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f24 = (u32)(s32)obj->pos.z << 16;
    if (--t->countdown == 0) {
        obj->state = 1;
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
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero, copies the state byte to f360 and (u8)fAC to
 * f362, sets the state byte to 6 and fAC to Stg_near_stand_anim(f02). Otherwise decrements f350 (state
 * byte 1 when it reaches 0), calls Actor_move_by_heading(rec, f44, 0, 0) and sets f56 to (f56 + 0x80) &
 * 0xFFF. */
void Stg_wander_circle(StgRec *obj) {
    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->f360 = obj->state;
        /* NEEDED (formlint plain variants): cast (u8) removed: 9 differing lines, size 168 -> 176
         * B.
         */
        obj->f362 = (u8)obj->anim_id;
        obj->state = 6;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    } else {
        if (--obj->f350 == 0) {
            obj->state = 1;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        obj->f56 = (obj->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta is Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0, sets the state byte to f366. In every
 * case then sets f56 to (f56 + delta) & 0xFFF. */
void Stg_wander_turn(StgRec *obj) {
    s16 delta;

    delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = obj->f366;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 to (f56 + 0x800) & 0xFFF, fAC to Stg_near_walk_anim(f02), f366 to 1 and the state byte to 5. */
void Stg_wander_turn_away(StgRec *obj) {
    obj->f64 = (obj->f56 + 0x800) & 0xFFF;
    obj->anim_id = Stg_near_walk_anim(obj->f02);
    obj->f366 = 1;
    obj->state = 5;
}

extern u32 St11_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St11_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St11_near_mode4_step_handlers[obj->sub.cnt])(obj);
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
 * Sets f56 to (f56 plus the halfword result of Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) &
 * 0xFFF. Then, when the signed byte fA7 is negative, it sets fAC to Stg_near_stand_anim(f02) and
 * decrements sub.cnt. Separately, when D_800987B0[0] is 0, it sets sub.cnt to 3, clears mask 0x04
 * of sub.flags and sets fAC to Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        obj->sub.cnt = 3;
        obj->sub.flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns a byte chosen by the sub-record byte f2. Value 1 gives 1 when the state byte is at least
 * 4 and is below 6 or equal to 8, else 0. Value 3 gives 1 when the state byte is 4 or 5, else 0.
 * Any other value gives 0. The code after the switch is not reached. */
u8 Stg_near_face_skip_turn_back(StgRec *obj) {
    s32 s;

    switch (obj->sub.f2) {
    case 1:
        /* NEEDED (formlint plain variants): reread obj->state x2 cached in a new local of the
         * field's own type: 8 differing lines, size 132 -> 124 B.
         */
        s = obj->state;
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
        s = obj->state;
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

extern u32 St11_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St11_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St11_near_mode5_step_handlers[obj->sub.cnt])(obj);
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

extern u32 St11_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St11_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St11_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Stores f56 in sub.f4 and fAC in sub.f2, then calls Stg_player_in_front_box(rec, 0xFA, 0xC8). When that
 * returns nonzero, it sets fAC to Stg_near_stand_anim(f02), sets sub.f6 to the magnitude of the halfword
 * result of Bearing_step_yaw(pos, player position, f56, 0x800) shifted right by 3, and increments
 * sub.cnt. When it returns 0, it sets sub.f6 to 1 if Bearing_step_yaw(pos, player position, f56,
 * 0x20) is positive (else 0), sets fAC to 3 for 1 and 4 for 0, and sets sub.cnt to 4. Either way
 * it then calls Player_post_request(pos, 0, 0, k), with k = f0C in the first case and f0C plus 1 in the
 * second (as a byte). */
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
 * When D_800987B0[0] is 0, it clears mask 0x04 of sub.flags, sets fAC to 5 if sub.f6 is nonzero
 * (else 6) and increments sub.cnt. */
void Stg_near_mode6_behind_wait(StgRec *obj) {
    StgSub *s = &obj->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            obj->anim_id = 5;
        } else {
            obj->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When the signed byte fA7 is negative, it sets fAC to Stg_near_stand_anim(f02) and then overwrites fAC
 * with sub.f2, sets mask 0x02 in sub.flags and sets f09 to f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
}

extern u32 St11_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St11_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St11_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Stores f56 in sub.f4 and fAC in sub.f2, sets D_800B51B9 to 0x10 and D_800B51BA to 0, and clears
 * mask 0x02 of the player record's first byte. It then calls Camera_move_start_scene_hold with a
 * vector made of the record position (y lowered by 0x30), 0x100, Bearing_between_svec(record position,
 * player position) and D_800A396C plus 0x6C. After that it sets fAC to Stg_near_stand_anim(f02), sets
 * sub.f6 to the magnitude of the halfword result of Bearing_step_yaw(pos, player position, f56,
 * 0x800) shifted right by 3 and increments sub.cnt. */
void Stg_near_mode7_camera_begin(StgRec *obj) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&obj->pos;
    v[0] = obj->pos.x;
    v[1] = obj->pos.y - 0x30;
    v[2] = obj->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() returns 0, it calls Player_post_request(pos, 0xD, 0, f0C) and increments sub.cnt.
 * In every case it then sets f56 to (f56 plus the halfword result of Bearing_step_yaw(pos, player
 * record +0x14, f56, sub.f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&rec->pos), 0xD, 0, (u8)rec->f0C);
        rec->sub.cnt++;
    }
    rec->f56 = (rec->f56 +  Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Sets f56 to (f56 plus Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. Then, when
 * D_800987B0[0] is 0, it clears mask 0x04 of sub.flags, adds 2 to sub.cnt, sets fAC to
 * Stg_near_stand_anim(f02) and calls Camera_move_end_scene_restore. Otherwise, when Game_work is 6, it
 * increments sub.cnt. */
void Stg_near_mode7_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt += 2;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        obj->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work is 3, it calls Moji_work_stop_all, calls Moji_start_stage_message(0, 0xDC) and decrements
 * sub.cnt. */
void Stg_near_mode7_play_wait(StgRec *obj) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        obj->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * Takes delta from Bearing_step_toward_angle(sub.f4, f56, sub.f6). When its halfword is 0 or mask 0x80 of f0D
 * is set, and Camera_is_blending() returns 0, it sets D_800B51B9 and D_800B51BA to 0, sets mask 0x02 of
 * the player record's first byte, sets fAC to sub.f2, sets mask 0x02 in sub.flags and sets f09 to
 * f0D & 7. In every case it then sets f56 to (f56 plus the halfword of delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)obj->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            obj->anim_id = sub->f2;
            sub->flags |= 2;
            obj->f09 = (u8)obj->f0D & 7;
        }
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

extern u32 St11_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St11_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St11_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves fAC, sets fAC to 8, increments sub.cnt, stores f56 in sub.f4 and the saved fAC in sub.f2,
 * and sets sub.f6 to the magnitude of the halfword result of Bearing_step_yaw(pos, Player_work_pos, f56,
 * 0x800) shifted right by 3. It then calls Player_post_request(pos, 0, 0, f0C). */
void Stg_near_mode8_face_begin(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint plain variants): local old: u8 -> u32: 1 differing lines. local old: u8 ->
     * s32: 1 differing lines.
     */
    u8 old = obj->anim_id;

    obj->anim_id = 8;
    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = old;
    sub = &obj->sub;
    /* NEEDED (formlint plain variants): cast (s16) removed: 7 differing lines, size 232 -> 224 B.
     * cast (s16) removed: 3 differing lines, size 232 -> 224 B.
     */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              /* NEEDED (formlint plain variants): cast (s16) removed: 5
                                                               * differing lines, size 232 -> 224 B.
                                                               */
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Sets f56 to (f56 plus Bearing_step_yaw(pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0]
 * is 0, it sets fAC to 9, clears mask 0x04 of sub.flags and increments sub.cnt. */
void Stg_near_mode8_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->anim_id = 9;
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * Takes delta from Bearing_step_toward_angle(sub.f4, f56, sub.f6). When the signed byte fA7 is negative and
 * the halfword of delta is 0, it sets fAC to Stg_near_stand_anim(f02) and then overwrites fAC with
 * sub.f2, sets mask 0x02 in sub.flags and sets f09 to f0D & 7. In every case it then sets f56 to
 * (f56 plus the halfword of delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *obj) {
    s32 delta = Bearing_step_toward_angle(obj->sub.f4, obj->f56, obj->sub.f6);

    if (obj->fA7 < 0 && (s16)delta == 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * Reads the record at D_800B5334. When that is this record, it sets f09 to 6 if f02 is 0x34, 7 if
 * f02 is 0x11, 8 if f02 is 0x49, else 4, then sets sub.cnt to 0, sets mask 0x04 and clears mask
 * 0x02 in sub.flags. */
void Stg_near_selected_mode_set(StgRec *record) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &record->sub;
    if (obj == record) {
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
 * Maps the low byte of the argument to a value. 0, 0x39 and 0x50 give 0, 0x11 gives 1, 0x2A gives
 * 9, 0x53 gives 8 or 9 from the low bit of rand(), and any other value gives 8. */
s32 Stg_near_action_anim(s32 value) {
    switch (value & 0xFF) {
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
 * Returns 0 when the byte argument is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 value) {
    switch (value) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St11_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When the low byte of mode is not 1, returns 0x40 if f02 is 0x2A, 0x140 if f02 is 5, else 0x180.
 * When it is 1, returns the byte of St11_near_walk_speeds indexed by f02. */
s16 Stg_near_move_speed(StgRec *obj, s32 mode) {
    if ((u8)mode != 1) {
        /* NEEDED (formlint plain variants): reread obj->f02 x3 cached in a new local of the field's
         * own type: 5 differing lines.
         */
        if (obj->f02 == 0x2A) {
            return 0x40;
        }
        if (obj->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St11_near_walk_speeds[obj->f02];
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

extern u32 St11_actor_slot_handlers[];
typedef void StgFnV1(StgRec *, s32);

/* Copies pos, the four fix words and rot into the pos2, fix2 and rot2 copies, then calls the
 * function that St11_actor_slot_handlers holds at index f03 with the record and fix.w. When mask 0x02 of f00 is
 * set, it then calls Shadow_queue_actor(record, 0xC, 0x200, 0).
 * Entry of the kind table D_8010944C: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *m = (StgMove *)obj;
    s32 fixed_w;

    m->pos2 = m->pos;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    fixed_w = m->fix.w;
    m->fix2.w = fixed_w;
    m->rot2 = m->rot;
    PS1_FN(StgFnV1, St11_actor_slot_handlers[obj->f03])(obj, fixed_w);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
}

extern u8 St11_talk_npc_collision_bounds[];
/* Init of a stage object (kind not known): mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour 0x4210, f64 = 0x40,
 * f78 = St11_talk_npc_collision_bounds, the object put on the ground (Record_height_probe, f20 its 16.16 copy), f360 = 0xA, f44 = 0x80, f354.x = 0x80;
 * the sub-record at +0x348, f350/f352 and the work fields cleared. Same form as st0c Stg_talk_npc_setup.
 * Called by Stg_talk_npc_step (f08 0) and the overlay's other NPC states: the talking NPC's shared set-up (ground height, scale, colour, f78 row). */
void Stg_talk_npc_setup(StgRec *obj) {
    s32 height;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(St11_talk_npc_collision_bounds);
    height = Record_height_probe((u8 *)obj);
    obj->pos.y = height;
    obj->f20 = (u32)(s32)(s16)height << 0x10;
    obj->f360 = 0xA;
    obj->vel_x = 0x80;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = 0;
    obj->f362 = 0;
    obj->f364 = 0;
    obj->f74 = 0;
    STG_SET_HALF_BYTE_BYTE(obj->sub.flags, obj->sub.f2, obj->sub.cnt, 0, 0, 0);
    STG_SET_HALF_PAIR(obj->sub.f4, obj->sub.f6, 0, 0);
    obj->vel_y = 0;
    obj->vel_z = 0;
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f354.x, obj->f354.y, 0x80, 0);
    obj->f09 = 0;
    obj->f0C = 0;
}
