/* st19 (ST19.BIN): STAGE_OLD_CITY, the game's save label "Old City" (docs/stages.md). */
/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm. */
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "playerpos.h"

extern u16 Game_stage;

void Actor_pose_build_yaw(u8 *rec);
void Actor_pose_build_yxz(u8 *);
void Actor_anim_unpack_pose(u8 *actor);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Stg_script_cursors_advance(void);

extern s32 D_800C4C58;

void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St19_scene_lock_slot_ids;
extern StgEnt8 St19_area_lock_flag_rows[];

void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);

void Stg_particle_fade_step(StgRec *);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;

void Stg_fx_spawn_kind5_at_pos(void *self);

void Pool_release_small_effect(u8 *rec);

void Pool_defer_class60_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

extern s8 D_800B5320[];
extern u8 St19_pool_20_handler_rows[];
extern u8 St19_pool_40_handler_rows[];
extern u8 St19_pool_60_handlers[];
extern u8 St19_effect_kind_handlers[];
extern u8 St19_pool_C0_handlers[];
extern u8 St19_pool_E0_handlers[];

/* Stores the addresses of St19_pool_20_handler_rows, St19_pool_40_handler_rows, St19_pool_60_handlers, St19_effect_kind_handlers, St19_pool_C0_handlers and
 * St19_pool_E0_handlers into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C, then
 * D_800B5320[0] = 0. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(&St19_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(&St19_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(&St19_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(&St19_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(&St19_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(&St19_pool_E0_handlers);
    D_800B5320[0] = 0;
}

void Stg_entry_finish_tracking_and_flags(void);
extern u32 St19_entry_backdrop_lists[], St19_entry_spawn_lists[], St19_entry_scratchpad50_words[], St19_entry_environment_indices[];
extern u8 St19_entry_environment_records[], St19_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C356D[];

/* Draw set-up of the title entry D_800C1B61 selects (st19's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup): the entry's rectangle (include/ovl/stgrect.h)
 * goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list. Entry 0 sets D_800B55FE to 1;
 * the others clear the player's byte f44E (entry 3 first requests flag 0x31D with Sce_flag_set); then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0)
 * and the controller's next step Stg_entry_finish_tracking_and_flags follow. */
void Stg_entry_setup(void) {
    s32 w;
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, h;
    s32 entry;
    u32 *extra;
    u8 *rect;
    PL_WORK *pl;
    rect_off = D_800C1B61[0] * 8;
    rect = (u8 *)MEMMAP_PTR(STAGE_RECT_TABLE) + rect_off;
    Backdrop_load_layers(PS1_P(u32, St19_entry_backdrop_lists[D_800C1B61[0]]));
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = *rect;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    pl = (PL_WORK *)Player_work;
    switch (D_800C1B61[0]) {
    case 0:
        PS1_RAM_REF(s8, D_800B55FE[0]) = 1;
        break;
    case 3:
        Sce_flag_set(0x31D);
        /* falls through: entry 3 requests the flag, then clears the byte like the other entries */
    default:
        pl->f44E = 0;
        break;
    }
    extra = &St19_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St19_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St19_environment_blocks[St19_entry_environment_indices[entry] * 8], &St19_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_entry_finish_tracking_and_flags();
}

/* Calls Scene_clear_spawned_actor_tracking(), then Scene_apply_area_lock_rows(&St19_scene_lock_slot_ids, &St19_area_lock_flag_rows[D_800C1B62[0]]), then
 * D_800989FC = 0. */
void Stg_entry_finish_tracking_and_flags(void) {
    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St19_scene_lock_slot_ids), (u8 *)&St19_area_lock_flag_rows[D_800C1B62[0]]);
    D_800989FC = 0;
}

extern s8 D_800C1B61[];
extern u32 St19_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls the handler at index (signed byte D_800C1B61) of the table whose address is
 * St19_area_handler_rows[D_800C1B62[0]], with D_800989F8 as the record.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St19_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void Fade_start_task(u32 a);
void Sound_request_mix_fade(u8 a);
s32 Sce_flag_test(u32 a);
extern s16 Fade_timer;
extern u8 D_800B526D;

/* Waits for flag 0x52, sets the transition flag and starts the wait state.
 * Requests transition mode 0x42 when the audio countdown clears. */
void St19_step_flag_52_transition_42(StgRec *scene) {
    switch (scene->f04) {
    case 0:
        if (Sce_flag_test(0x52) != 0) {
            u8 *flags = &D_800B526D;

            *flags |= 0x40;
            scene->f04++;
        }
        break;
    case 1:
        Sound_request_mix_fade(0x10);
        Fade_start_task(0xD);
        scene->f04++;
        break;
    case 2:
        if (Fade_timer == 0) {
            Scene_start_transition(0x42);
            scene->f04++;
        }
        break;
    }
}


/* When f04 is 0 and Sce_flag_test(0x34) is nonzero: Scene_start_transition(0x41), f04 += 1. */
void St19_step_flag_34_transition_41(StgRec *r) {
    if (r->f04 == 0 && Sce_flag_test(0x34) != 0) {
        Scene_start_transition(0x41);
        r->f04++;
    }
}

/* The area table selects this empty callback.
 * D_80116BA0 word 2. */
void St19_step_area_02_idle(StgRec *unused) {}

void Scene_spawn_list(void *);
extern u8 St19_spawn_list_6BC0_2[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St19_spawn_list_6BC0_2 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St19_spawn_list_set_FF_6BC0_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St19_spawn_list_6BC0_2);
        obj->f04 = 0xFF;
    }
}

extern u8 St19_spawn_list_6BC0_3[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St19_spawn_list_6BC0_3 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St19_spawn_list_set_FF_6BC0_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St19_spawn_list_6BC0_3);
        obj->f04 = 0xFF;
    }
}

extern u8 St19_spawn_list_6BD0_2[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St19_spawn_list_6BD0_2 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St19_spawn_list_set_FF_6BD0_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St19_spawn_list_6BD0_2);
        obj->f04 = 0xFF;
    }
}

extern u8 St19_spawn_list_6BD0_3[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St19_spawn_list_6BD0_3 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St19_spawn_list_set_FF_6BD0_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St19_spawn_list_6BD0_3);
        obj->f04 = 0xFF;
    }
}

extern u8 St19_spawn_list_flag_52_clear[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St19_spawn_list_flag_52_clear with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St19_spawn_list_set_FF_6BE0_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St19_spawn_list_flag_52_clear);
        obj->f04 = 0xFF;
    }
}

void Scene_release_spawned_actor(s32 slot_index);
extern u8 St19_actor_release_spawn_list[];

/* When f04 is 0: Scene_spawn_list(&St19_actor_release_spawn_list), Scene_release_spawned_actor(0xA), Scene_release_spawned_actor(0xB), f04 = 0xFF. */
void St19_spawn_scene_actors_release_0A_0B(StgRec *r) {
    if (r->f04 == 0) {
        Scene_spawn_list(&St19_actor_release_spawn_list);
        Scene_release_spawned_actor(0xA);
        Scene_release_spawned_actor(0xB);
        r->f04 = 0xFF;
    }
}

void Scene_release_spawned_actors(void);
void Scene_update_paired_slot_flags(s32 slot, s32 enable_primary, s32 enable_secondary);
extern u8 D_80098788[];

/* Starts the scene setup on flag 0x34 and waits for flag 0x52.
 * Stops text and waits for the audio and scene state before requesting mode 0x42. */
void St19_step_flag_34_transition_42(StgRec *scene) {
    switch (scene->f04) {
    case 0:
        if (Sce_flag_test(0x52) != 0) {
            scene->f04 = 0xFF;
        } else if (Sce_flag_test(0x34) != 0) {
            Scene_release_spawned_actors();
            Scene_update_paired_slot_flags(0, 1, 0);
            scene->f04++;
        }
        break;
    case 1:
        if (Sce_flag_test(0x52) != 0) {
            u8 *flags = &((PL_WORK *)Player_work)->fBD;

            *flags |= 0x40;
            scene->f04++;
        }
        break;
    case 2:
        Sound_request_mix_fade(0x10);
        Fade_start_task(0xD);
        Moji_work_stop_all();
        scene->f04++;
        break;
    case 3:
        if (Fade_timer == 0 && D_80098788[0] == 0) {
            Scene_start_transition(0x42);
            Scene_update_paired_slot_flags(0, 0, 0);
            scene->f04++;
        }
        break;
    case 4:
        scene->f04 = 0xFF;
        break;
    }
}

void Sce_flag_set(u32 n);

/* When f04 is 0 and Sce_flag_test(0x34) is 0: Sce_flag_set(0x34), Scene_start_transition(0x41), f04 += 1. */
void St19_set_flag_34_transition_41(StgRec *r) {
    if (r->f04 == 0 && Sce_flag_test(0x34) == 0) {
        Sce_flag_set(0x34);
        Scene_start_transition(0x41);
        r->f04++;
    }
}

extern u8 St19_spawn_list_flag_52_set[];

/* When f04 is 0: calls Scene_spawn_list with St19_spawn_list_flag_52_set when Sce_flag_test(0x52) is nonzero, else
 * with St19_spawn_list_flag_52_clear; then f04 = 0xFF. */
void St19_spawn_scene_actors_by_flag_52(StgRec *r) {
    if (r->f04 == 0) {
        Scene_spawn_list(Sce_flag_test(0x52) != 0 ? St19_spawn_list_flag_52_set : St19_spawn_list_flag_52_clear);
        r->f04 = 0xFF;
    }
}


/* Sets up St19_actor_release_spawn_list and releases the tracked actor slots selected by scene flag 0x52.
 * Sets f04 to 0xFF after the one-shot release. */
void St19_release_scene_actors_by_flag_52(StgRec *scene) {
    s32 lastSlot;

    if (scene->f04 == 0) {
        Scene_spawn_list(St19_actor_release_spawn_list);
        if (Sce_flag_test(0x52) != 0) {
            Scene_release_spawned_actor(0);
            Scene_release_spawned_actor(1);
            Scene_release_spawned_actor(6);
            Scene_release_spawned_actor(7);
            Scene_release_spawned_actor(8);
            lastSlot = 9;
        } else {
            Scene_release_spawned_actor(0xA);
            Scene_release_spawned_actor(0xB);
            lastSlot = 6;
        }
        Scene_release_spawned_actor(lastSlot);
        scene->f04 = 0xFF;
    }
}

extern u8 St19_spawn_list_6C00_2[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St19_spawn_list_6C00_2 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St19_spawn_list_set_FF_6C00_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St19_spawn_list_6C00_2);
        obj->f04 = 0xFF;
    }
}

extern u8 St19_spawn_list_6C00_3[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St19_spawn_list_6C00_3 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St19_spawn_list_set_FF_6C00_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St19_spawn_list_6C00_3);
        obj->f04 = 0xFF;
    }
}

extern u32 St19_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St19_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St19_near_actor_handlers[obj->f08])(obj);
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
void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 St19_near_actor_reach_box[];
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
    actor->f10 = PS1_A(St19_near_actor_reach_box);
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

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *r);
extern u32 St19_near_actor_draw_parameters[];
extern u32 St19_near_actor_mode_handlers[];

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St19_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St19_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    u32 *shape;
    StgSub *sub = &actor->sub;

    shape = St19_near_actor_draw_parameters + actor->f02 * 3;
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (actor->sub.flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St19_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = Record_height_probe((u8 *)actor);
            actor->f20 = (u32)(s32)actor->pos.y << 0x10;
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

extern u32 St19_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St19_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St19_idle_state_handlers[obj->state])(obj);
}

extern u8 St19_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * row = St19_idle_wait_delays[f0E & 3]; fAC = Stg_near_stand_anim(f02); f350 = row[rand() & 0xF]; state += 1. */
void Stg_idle_wait_start(StgRec *r) {
    u8 *row = St19_idle_wait_delays[r->f0E & 3];

    r->anim_id = Stg_near_stand_anim(r->f02);
    r->f350 = row[rand() & 0xF];
    r->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * f350 -= 1; when it reaches 0: f350 = 0x78 if f02 is 0x49, else 1; fAC = Stg_near_action_anim(f02);
 * state += 1. */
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
 * When f350 is 0, or is decremented to 0 (a nonzero f350 is decremented, a 0 one is left alone):
 * when fA7 < 0 (signed byte), f02 == 0x49 gives fAC = 9 and state += 1, any other f02 gives state
 * = 0. */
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
 * When fA7 < 0 (signed byte): state = 0. */
void Stg_idle_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 0;
    }
}

extern u32 St19_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St19_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St19_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * f35C = 0; f35E and f366 = f0E * 8; f44 = Stg_near_move_speed(r, 1); f46 = 0; f48 = 0; state += 1. */
void Stg_near_mode1_begin(StgRec *r) {
    r->f35C = 0;
    r->f35E = r->f366 = r->f0E * 8;
    r->vel_x = Stg_near_move_speed(r, 1);
    r->vel_y = 0;
    r->vel_z = 0;
    r->state++;
}

extern u8 St19_near_mode1_countdowns[][16];
extern u8 St19_near_mode1_actions[];
s32 Stg_near_walk_anim(u8);
extern u8 St19_near_mode1_turn_countdowns[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * s = St19_near_mode1_actions[(f0D & 0x30) + (rand() & 0xF)]; switch s. Case 0: fAC = Stg_near_walk_anim(f02), f44 =
 * Stg_near_move_speed(r, 1), row table St19_near_mode1_countdowns[0]. Case 1: fAC = Stg_near_stand_anim(f02), row table
 * St19_near_mode1_countdowns[1]. Any other s: when f35E == (s16)f366 s = 0xFF; otherwise fAC = Stg_near_walk_anim(f02),
 * f64 = f352 when f35C is nonzero else (f352 + 0x800) & 0xFFF, row table St19_near_mode1_turn_countdowns. Then always
 * f350 = row[rand() & 0xF]; when s is not 0xFF state = state + 1 + s. */
void Stg_near_mode1_pick(StgRec *r) {
    StgSubTail *t;
    u8 *row = St19_near_mode1_countdowns[0];
    u8 *idx = St19_near_mode1_actions + ((u8)r->f0D & 0x30);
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
        row = St19_near_mode1_countdowns[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        r->anim_id = Stg_near_walk_anim(r->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        r->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St19_near_mode1_turn_countdowns;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = r->state + 1;

        r->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Actor_move_by_heading(r, f44, 0, 0); f35E -= 1; when it reaches 0: f64 = (f0F & 0xF when f35C is
 * nonzero, else f0F >> 4) << 8 and state = 5. Else when f350 -= 1 reaches 0: state = 1. Else when
 * Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 9. */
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
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: state = 1, f35C = 1 - f35C, f35E = f366
 * - f35E. Always f56 = (f56 + delta) & 0xFFF. */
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
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta is 0: f350 = 0x14, fAC = Stg_near_stand_anim(f02),
 * state += 1. Always f56 = (f56 + delta) & 0xFFF. */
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
 * f350 -= 1; when it reaches 0: fAC = Stg_near_action_anim(f02), f350 = 0x46, state += 1. */
void Stg_near_mode1_action_start(StgRec *r) {
    r->f350--;
    if (r->f350 == 0) {
        r->anim_id = Stg_near_action_anim(r->f02);
        r->f350 = 0x46;
        r->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 < 0 (signed byte) and f02 != 0x49: fAC = Stg_near_stand_anim(f02). Then f350 -= 1; when it
 * reaches 0: with f02 == 0x49 fAC = 9 and state = 10, else fAC = Stg_near_walk_anim(f02) and state +=
 * 1; then f64 = f352 when f35C is nonzero else (f352 + 0x800) & 0xFFF, and f35E = f366. */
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
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); f56 = (f56 + delta) & 0xFFF. When delta is 0: state = 1;
 * when f35C is nonzero: pos = f354, fix.x, fix.y, fix.z = pos.x, pos.y, pos.z << 16, f56 = f352;
 * then f35C = 1 - f35C. */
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
 * When f350 -= 1 reaches 0: when Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: f350 = 0x3C if f35E
 * >= f366 - 5, else fAC = Stg_near_walk_anim(f02), state = 4, f64 = (f56 + 0x800) & 0xFFF; when it is
 * zero, state = 1. */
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
 * When fA7 < 0 (signed byte): state = 8, fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *r) {
    if (r->fA7 < 0) {
        r->state = 8;
        r->anim_id = Stg_near_walk_anim(r->f02);
    }
}

extern u32 St19_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St19_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St19_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * f35C = 0; f35E = 0; f362 = 0; f46 = 0; f48 = 0; f360 and f366 = f0E << 3; state += 1. */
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

extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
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
 * Chooses a state action from D_801178CC, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected D_801178DC row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = D_801178DC[0];
    s32 action = D_801178CC[rand() & 0xF];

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
        countdowns = D_801178DC[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = D_801178DC[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = D_801178DC[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * When f362 is 0, f35C is 0 and f360 == f366: f56 = f352, pos = f354 and f1C, f20, f24 =
 * pos.x, pos.y, pos.z << 16. When f362 is nonzero, f35C is 0 and f360 is 1: f56 = (f352 + 0x800) &
 * 0xFFF, pos = the StgPos at +0x354, and the same f1C/f20/f24 update. (With f362 0 and the first
 * test failing it goes straight on.) Then always Actor_move_by_heading(r, f44, 0, 0); f360 -= 1; at 0:
 * f64 = (f56 + 0x800) & 0xFFF, f35E = 1 - f35E, state = 1. Otherwise f350 -= 1; at 0: state = 1;
 * else when Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: fAC = Stg_near_stand_anim(f02), f350 = 0x3C,
 * state = 6. */
void Stg_near_mode2_walk(StgRec *r) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)r + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (r->f362 == 0) {
        if ((r->f35C == 0) && (r->f360 == r->f366)) {
            r->f56 = r->f352;
            r->pos = r->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as r->f362, so this is always true here); r->f362 compiles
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
void Stg_near_mode2_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When (s16)delta is 0: f35C = 1 - f35C only if f35E is
 * nonzero; state = 1; f362 = 1 - f362; f360 = f366 - f360 + 1. Always f56 = (f56 + (s16)delta) &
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
 * When f350 -= 1 reaches 0: when Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5, f364 = (f56 + 0x800) & 0xFFF; otherwise state = 1. */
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

extern u32 St19_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St19_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St19_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * f44 = Stg_near_move_speed(r, 1); f46 = 0; f48 = 0; f35C = f0E * 0x10; f35E = f0F * 0x10; state += 1. */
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
extern u8 St19_wander_kind_2A_action_choices[];
extern u8 St19_wander_kind_2A_fast_walk_choices[];
extern u8 St19_wander_action_choices[];
extern u8 St19_wander_fast_walk_choices[];
extern u8 St19_wander_delays[];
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
        row = St19_wander_kind_2A_action_choices;
        away = St19_wander_kind_2A_fast_walk_choices;
        wait = St19_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St19_wander_action_choices;
        away = St19_wander_fast_walk_choices;
        wait = St19_wander_delays;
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
 * When Stg_player_in_front_box(r, 0x40, 0x64), its low byte, is nonzero: f02 == 0x2A gives f360 = state,
 * f362 = (u8)fAC, state = 6; any other f02 gives state = 1; either way it returns. Otherwise
 * Actor_move_by_heading(r, f44, 0, 0), then each axis is clamped: pos.x to within f35C of the x of
 * f354, pos.z to within f35E of the z of f354. A clamp sets state = 5 and f64 (0x1000 - f56 for x,
 * (0x800 - f56) & 0xFFF for z), sets f366 = 2 and adds 0xA to f350. Then f1C, f20 and f24 = pos x,
 * y, z << 16; f350 -= 1 and state = 1 when it reaches 0. */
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
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(r, 0x40, 0x64) is nonzero: f360 = state, f362 = (u8)fAC, state = 6, fAC =
 * Stg_near_stand_anim(f02). Otherwise f350 -= 1 (state = 1 at 0), Actor_move_by_heading(r, f44, 0, 0) and f56
 * = (f56 + 0x80) & 0xFFF. */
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
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); when delta is 0 state = f366; always f56 = (f56 + delta)
 * & 0xFFF. */
void Stg_wander_turn(StgRec *r) {
    s16 delta;

    delta = Bearing_step_toward_angle(r->f64, r->f56, 0x40);
    if (delta == 0) {
        r->state = r->f366;
    }
    r->f56 = (r->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * f64 = (f56 + 0x800) & 0xFFF; fAC = Stg_near_walk_anim(f02); f366 = 1; state = 5. */
void Stg_wander_turn_away(StgRec *r) {
    r->f64 = (r->f56 + 0x800) & 0xFFF;
    r->anim_id = Stg_near_walk_anim(r->f02);
    r->f366 = 1;
    r->state = 5;
}

extern u32 St19_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St19_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St19_near_mode4_step_handlers[obj->sub.cnt])(obj);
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
 * f56 = (f56 + (s16)Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When fA7 < 0 (signed
 * byte): fAC = Stg_near_stand_anim(f02) and sub.cnt -= 1. When D_800987B0[0] is 0: sub.cnt = 3, clears
 * mask 0x04 of sub.flags, fAC = Stg_near_stand_anim(f02). */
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
 * Returns a flag chosen by sub.f2. For 1: 1 when state is 4, 5 or 8, else 0. For 3: 1 when state
 * is 4 or 5, else 0. Any other sub.f2 returns 0. */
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

u8 Stg_near_face_skip_turn_back(StgRec *r);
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

extern u32 St19_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St19_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St19_near_mode5_step_handlers[obj->sub.cnt])(obj);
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

extern u32 St19_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St19_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St19_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * sub.f4 = f56; sub.f2 = fAC; r = Stg_player_in_front_box(rec, 0xFA, 0xC8). When r is nonzero: fAC =
 * Stg_near_stand_anim(f02), sub.f6 = the magnitude of the bearing Bearing_step_yaw(&pos, player pos, f56,
 * 0x800) >> 3, sub.cnt += 1, k = f0C. Otherwise g = (the bearing with limit 0x20 > 0): sub.f6 = g,
 * fAC = 3 if g else 4, sub.cnt = 4, k = f0C + 1. Always Player_post_request(&pos, 0, 0, (u8)k). */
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
 * When D_800987B0[0] is 0: clears mask 0x04 of sub.flags; fAC = 5 when sub.f6 is nonzero, else 6;
 * sub.cnt += 1. */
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
 * When fA7 < 0 (signed byte): fAC = Stg_near_stand_anim(f02), then fAC = sub.f2 (overwriting it); sets
 * mask 0x02 of sub.flags; f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *r) {
    if (r->fA7 < 0) {
        r->anim_id = Stg_near_stand_anim(r->f02);
        r->anim_id = r->sub.f2;
        r->sub.flags |= 2;
        r->f09 = r->f0D & 7;
    }
}

extern u32 St19_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St19_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St19_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * sub.f4 = f56; sub.f2 = fAC; D_800B51B9 = 0x10; D_800B51BA = 0; clears mask 0x02 of the PL_WORK
 * byte f00. Builds a 4-word vector from pos.x, pos.y - 0x30, pos.z and calls
 * Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&pos copy, player pos), D_800A396C + 0x6C).
 * Then fAC = Stg_near_stand_anim(f02); sub.f6 = the magnitude of the bearing Bearing_step_yaw(&pos, player
 * pos, f56, 0x800) >> 3; sub.cnt += 1. */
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
 * When Camera_is_blending() is 0: Player_post_request(&pos, 0xD, 0, (u8)f0C) and sub.cnt += 1. Always f56 =
 * (f56 + (s16)Bearing_step_yaw(&pos, Player_work + 0x14, f56, sub.f6)) & 0xFFF. */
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
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0] is 0:
 * clears mask 0x04 of sub.flags, sub.cnt += 2, fAC = Stg_near_stand_anim(f02),
 * Camera_move_end_scene_restore(). Else when Game_work is 6: sub.cnt += 1. */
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
 * When Game_work is 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC), sub.cnt -= 1. */
void Stg_near_mode7_play_wait(StgRec *r) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        r->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta is 0 or mask 0x80 of f0D is set, and
 * Camera_is_blending() is 0: D_800B51B9 = 0, D_800B51BA = 0, sets mask 0x02 of the PL_WORK byte f00,
 * fAC = sub.f2, sets mask 0x02 of sub.flags, f09 = f0D & 7. Always f56 = (f56 + (s16)delta) &
 * 0xFFF. */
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

extern u32 St19_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St19_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St19_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves fAC, then fAC = 8; sub.cnt += 1; sub.f4 = f56; sub.f2 = the saved fAC; sub.f6 = the
 * magnitude of the bearing Bearing_step_yaw(&pos, Player_work_pos, f56, 0x800) >> 3; Player_post_request(&pos,
 * 0, 0, (u8)f0C). */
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
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0] is 0: fAC
 * = 9, clears mask 0x04 of sub.flags, sub.cnt += 1. */
void Stg_near_mode8_face_track(StgRec *r) {
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        r->anim_id = 9;
        r->sub.flags &= 0xFFFB;
        r->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When fA7 < 0 (signed byte) and (s16)delta is 0: fAC
 * = Stg_near_stand_anim(f02), then fAC = sub.f2 (overwriting it), sets mask 0x02 of sub.flags, f09 = f0D
 * & 7. Always f56 = (f56 + (s16)delta) & 0xFFF. */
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
 * obj = the record at address D_800B5334. When obj is this record: obj f09 = 6 when f02 is 0x34, 7
 * when 0x11, 8 when 0x49, else 4; then sub.cnt = 0 and sub.flags = (sub.flags | 0x04) & 0xFFFD. */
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
 * Switch on id & 0xFF: 0, 0x39 and 0x50 return 0; 0x11 returns 1; 0x2A returns 9; 0x53 returns
 * (rand() & 1) | 8; anything else returns 8. */
s32 Stg_near_action_anim(s32 id) {
    switch (id & 0xFF) {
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
s32 Stg_near_stand_anim(s32 id) {
    return (id & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 for 0x39, 0x4C and 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 id) {
    switch (id) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St19_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)mode is not 1: returns 0x40 for f02 == 0x2A, 0x140 for f02 == 5, else 0x180. When it is
 * 1 returns St19_near_walk_speeds[f02]. */
s16 Stg_near_move_speed(StgRec *r, s32 mode) {
    if ((u8)mode != 1) {
        /* NEEDED (formlint): reread `r->f02` x3 cached in a new local of the field's own type: 5 differing lines. */
        if (r->f02 == 0x2A) {
            return 0x40;
        }
        if (r->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St19_near_walk_speeds[r->f02];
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

extern u32 St19_attachment_flash_actor_states[];

/* The handlers of St19_attachment_flash_actor_states take the record as a byte pointer. */
typedef void StgRawFn(u8 *);

/* pos2 = pos, fix2 = fix, rot2 = rot; f15E = 0; the halfword at +0x346 = rand(); sets the pad
 * halfword of f180[0..4] to 0x4210 when the byte f0E is 0, else 0x7FFF; calls the handler
 * St19_attachment_flash_actor_states[f08] with the record; f0E = 0. */
void St19_step_actor_with_attachment_flash(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    s8 i; /* narrow like the original's byte counter: an s32 index changes 29 listing lines; asm: `sll v0,v1,24; sra v0,v0,24` narrows the counter (v1/v0) that an addiu steps */

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->f15E = 0;
    *(u16 *)((u8 *)r + 0x346) = rand(); /* PS1-layout */
    /* two separate brightness loops, not one loop with a conditional value: that changes 28 lines */
    if (*(s8 *)&r->f0E == 0) {
        for (i = 0; i < 5; i++) {
            r->f180[i].pad = 0x4210;
        }
    } else {
        for (i = 0; i < 5; i++) {
            r->f180[i].pad = 0x7FFF;
        }
    }
    PS1_FN(StgRawFn, St19_attachment_flash_actor_states[r->f08])((u8 *)r);
    r->f0E = 0;
}

void Chase_init(u8 *, u8, u32);
extern u32 D_80098844; /* the stored address of a table (a scalar: a store through a record field does not invalidate its load) */
extern u8 D_801179CC[];

typedef struct {
    StgPos saved;
    u8 pad08[8];
    StgPos part_pos[2]; /* 0x10 (0x2D8, 0x2E0); readers: St19_update_linked_part, St19_step_part_damage, St19_step_paired_actor_parts */
    StgEnt8 e[3];
    u8 chase[0x10];
    u8 pad48[4];
    StgPos32 fix;       /* 0x4C (0x314..0x323); readers: St19_update_linked_part, St19_track_target_and_turn, St19_step_linked_actor_turn, St19_step_paired_actor_parts */
    StgPos target_pos;  /* 0x5C (0x324..0x32B); readers: St19_update_linked_part, St19_track_target_and_turn, St19_step_linked_actor_turn, St19_emit_point_fx_until_flag_52 */
    u16 part_hp0, part_hp1;
    s16 point2_pitch, point4_pitch;
    u16 timer, f6E, f70, f72;
    u8 pad74[8];
    u16 volley_timer;
    u8 pad7E[3];
    u8 aim_phase, f82, volley_step, f84, flags;
    u8 pad86[2];
} St19PartWork;
PS1_LAYOUT(St19PartWork, 0x88);
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    St19PartWork part;
} St19PartRec;
PS1_LAYOUT(St19PartRec, 0x350);
STATIC_ASSERT(STG_OFF(St19PartRec, part.e) == 0x2E8, part_entries);
STATIC_ASSERT(STG_OFF(St19PartRec, part.f84) == 0x34C, part_byte34c);

/* Initializes the part record dispatched by St19_attachment_flash_actor_states[0]: clears its state,
 * initializes chase work and animation 0, and prepares five model points and
 * three contact entries. Descriptor bytes from D_80098844 set its flags and
 * dimensions; D_801179CC supplies its model data. Returns no value. */
void St19_init_part_record(u8 *record_bytes) {
    StgRec *record = (StgRec *)record_bytes;
    u8 entry; /* unsigned byte counter (D9): the asm zero-extends it (`andi v0,a0,0xFF` for the entry offset and before `sltiu v0,v0,5`); an int counter drops the andi and is 36 B short (352 vs 388 B, 24 differing lines) */
    St19PartWork *part;

    record->rot_x = 0;
    record->rot_z = 0;
    record->f00 |= 0x42;
    Table_lookup_entry_stage((u8 *)record, NULL);
    record->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(record, 0x200, 0);
    STG_SET_HALF_PAIR(record->f64, record->f66, 0, 0);
    STG_SET_BYTE_QUAD(record->f70, record->f71, record->f72, record->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(record->f74, record->f75, record->f76, record->f77, 0, 0, 0, 0);
    Chase_init(((St19PartRec *)record)->part.chase, 0, -0x60);
    record->f330 = 0;
    record->f332 = 0;
    record->f78 = PS1_A(D_801179CC);
    record->f73 = PS1_P(u8, PS1_P(u32, D_80098844)[0x41])[0xA]; /* PS1-layout: descriptor byte 0xA */
    part = &((St19PartRec *)record)->part;
    record->f32C = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[0x41])[0xC] << 4; /* PS1-layout */
    record->f32E = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[0x41])[0xC] << 4; /* PS1-layout */
    ((St19PartRec *)record)->part.volley_step = 0;
    ((St19PartRec *)record)->part.f84 = 0; /* Byte +0x34C, separate from +0x34D. */
    STG_SET_HALF_PAIR(record->f2C8.pos.x, record->f2C8.pos.y, 0, 0);
    STG_SET_HALF_PAIR(record->f2C8.pos.z, record->f2C8.pos.w, 0, 0);
    record->f08 = 1;
    record->f15E = 0;
    for (entry = 0; entry < 5; entry++) {
        record->f180[entry].pad = 0x4210;
    }
    record->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)record, 0, 0);
    part->timer = 0x960;
    part->volley_timer = 0xB4;
    part->aim_phase = 0;
    part->f82 = 0;
    part->f6E = 0;
    part->f70 = 0;
    part->f72 = 0;
    part->flags = 0;
    for (entry = 0; entry < 3; entry++) {
        part->e[entry].f0 = 0;
    }
}


s32 Chase_step_toward_player(void *, u8 *);
void St19_step_part_damage(StgRec *rec);
extern u32 St19_linked_part_aim_handlers[];
extern u32 St19_linked_part_volley_steps[];
extern u32 St19_linked_part_turn_phases[];

/* The record's bytes 0x16 and 0x344..0x34F the handler reads and writes (PS1-layout; the fields are not understood yet). */
typedef struct {
    u8 pad0[0x16];
    s16 pos_y;
    u8 pad18[0x32C];
    u16 volley_timer;
    u8 pad346[3];
    u8 aim_phase;
    u8 pad34A[1];
    u8 volley_step;
    u8 pad34C[0x1];
    u8 flags;
    u8 pad34E[0x1];
    u8 volleys;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);
STATIC_ASSERT(STG_OFF(St19Rec344, aim_phase) == 0x349, st19rec344_off_f349);
STATIC_ASSERT(STG_OFF(St19Rec344, flags) == 0x34D, st19rec344_off_f34D);
typedef void St19Rec344Fn(St19Rec344 *);

/* st19's sub-record at 0x2C8 (PS1-layout: offsets from 0x2C8 in the comments): three 8-byte entries from 0x2E8 whose first word is cleared */
typedef struct {
    u8 pad0[0x20];
    struct {
        u32 f0;
        u32 f4;
    } ent[3];       /* 0x20 (0x2E8) */
} St19Sub2C8;
PS1_LAYOUT(St19Sub2C8, 0x38);

/* Slot 1 of the part table St19_attachment_flash_actor_states (after St19_init_part_record): runs part damage, the record at 0x300 and the state
 * handlers St19_linked_part_aim_handlers / St19_linked_part_turn_phases / St19_linked_part_volley_steps, copies model point 0 of the linked actor (Nearobj_lookup_id(f0C)) into pos,
 * then rebuilds the part's contacts (Nearobj_append_single) at its own points f180[0..4]; the copies of points 1 and 3 at
 * 0x2D8 / 0x2E0 only while f32C / f32E are not negative. Finally clears the 3 contact entries at 0x2E8. */
void St19_update_linked_part(u8 *part) {
    u8 i; /* narrow like the original's byte counter (andi 0xFF on every use) */
    StgPos *point;
    StgPos *point1_copy;
    StgPos *point3_copy;
    u8 *contacts;
    s32 *fix_words;
    SVECTOR *offset;
    u8 *linked;
    St19PartWork *sub;

    St19_step_part_damage((StgRec *)part);
    Chase_step_toward_player(((St19PartRec *)part)->part.chase, part);
    sub = &((St19PartRec *)part)->part;
    if (((StgRec *)part)->f03 == 0) {
        PS1_FN(StgRawFn, St19_linked_part_aim_handlers[*((u8 *)&((StgRec *)part)->sub.flags + 1)])(part);
    }
    if (!(*((u8 *)&((StgRec *)part)->sub.f4 + 1) & 8)) {
        PS1_FN(StgFn, St19_linked_part_turn_phases[((StgRec *)part)->f09])((StgRec *)part);
    }
    if (((StgRec *)part)->f03 == 0) {
        PS1_FN(St19Rec344Fn, St19_linked_part_volley_steps[((StgRec *)part)->sub.cnt])((St19Rec344 *)part);
    }
    point = (StgPos *)(part + 0x2D0); /* PS1-layout: working position */
    linked = Nearobj_lookup_id(((StgRec *)part)->f0C);
    ((StgRec *)part)->pos = *(StgPos *)&((StgRec *)linked)->f180[0];
    ((StgMove *)part)->fix.x = (u32)(s32)((StgRec *)part)->pos.x << 16;
    ((StgMove *)part)->fix.y = (u32)(s32)((StgRec *)part)->pos.y << 16;
    ((StgMove *)part)->fix.z = (u32)(s32)((StgRec *)part)->pos.z << 16;
    Actor_anim_step_pose(part);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x138)) = ((StgRec *)part)->f330;
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x148)) = *(u16 *)&((StgRec *)part)->f332; /* PS1-layout: read as a u16 */
    Actor_pose_build_yaw(part);
    *point = *(StgPos *)&((StgRec *)part)->f180[0];
    contacts = (u8 *)((St19PartRec *)part)->part.e;
    *(u16 *)&point->y -= 0xB8; /* unsigned view: the original loads the halfword with lhu */
    Nearobj_append_single((u8 *)point, 0x118, 0, 0x8000, ((StgRec *)part)->f01, contacts, (s8)((StgRec *)part)->f73 | 0x05080000, 0, 0x80);
    *point = *(StgPos *)&((StgRec *)part)->f180[1];
    fix_words = (s32 *)&((St19PartRec *)part)->part.fix;
    fix_words[0] = (u32)(s32)point->x << 16;
    fix_words[1] = (u32)(s32)point->y << 16;
    fix_words[2] = (u32)(s32)point->z << 16;
    Position_add_rotated_offset((s16 *)point, fix_words, (u16)((StgRec *)part)->f56 & 0xFFF, 0, 0x3C0, 0x3C0);
    Nearobj_append_single((u8 *)point, 0xB4, 0, 0x8000, ((StgRec *)part)->f01, contacts, (s8)((StgRec *)part)->f73 | 0x05080000, 0, 0x80);
    *point = *(StgPos *)&((StgRec *)part)->f180[3];
    fix_words[0] = (u32)(s32)point->x << 16;
    fix_words[1] = (u32)(s32)point->y << 16;
    fix_words[2] = (u32)(s32)point->z << 16;
    Position_add_rotated_offset((s16 *)point, fix_words, (u16)((StgRec *)part)->f56 & 0xFFF, 0, 0x3C0, -0x3C0);
    Nearobj_append_single((u8 *)point, 0xB4, 0, 0x8000, ((StgRec *)part)->f01, contacts, (s8)((StgRec *)part)->f73 | 0x05080000, 0, 0x80);
    offset = (SVECTOR *)&((St19PartRec *)part)->part.target_pos;
    offset->vx = 0;
    offset->vy = 0xC59;
    offset->vz = 0;
    ApplyMatrix((MATRIX *)(part + 0x228) /* PS1-layout */, offset, (VECTOR *)fix_words); /* the four words at 0x314 */
    point->x = ((StgRec *)part)->f180[2].vx + fix_words[0];
    point->y = ((StgRec *)part)->f180[2].vy + fix_words[1];
    point->z = ((StgRec *)part)->f180[2].vz + fix_words[2];
    Nearobj_append_single((u8 *)point, 0x118, 0, 0x8000, ((StgRec *)part)->f01, contacts, (s8)((StgRec *)part)->f73 | 0x05080000, 0, 0x80);
    offset->vx = 0;
    offset->vy = 0xC59;
    offset->vz = 0;
    ApplyMatrix((MATRIX *)(part + 0x268) /* PS1-layout */, offset, (VECTOR *)fix_words); /* the four words at 0x314 */
    point->x = ((StgRec *)part)->f180[4].vx + fix_words[0];
    point->y = ((StgRec *)part)->f180[4].vy + fix_words[1];
    point->z = ((StgRec *)part)->f180[4].vz + fix_words[2];
    Nearobj_append_single((u8 *)point, 0x118, 0, 0x8000, ((StgRec *)part)->f01, contacts, (s8)((StgRec *)part)->f73 | 0x05080000, 0, 0x80);
    point1_copy = &((St19PartRec *)part)->part.part_pos[0];
    *point1_copy = *(StgPos *)&((StgRec *)part)->f180[1];
    fix_words[0] = (u32)(s32)point1_copy->x << 16;
    fix_words[1] = (u32)(s32)point1_copy->y << 16;
    fix_words[2] = (u32)(s32)point1_copy->z << 16;
    Position_add_rotated_offset((s16 *)point1_copy, fix_words, (u16)((StgRec *)part)->f56 & 0xFFF, 0, -0xD40, -0x698);
    if ((s16)((StgRec *)part)->f32C >= 0) {
        Nearobj_append_single((u8 *)point1_copy, 0x8C, 0, 0x8000, ((StgRec *)part)->f01, (u8 *)&((St19PartRec *)part)->part.e[1], (s8)((StgRec *)part)->f73 | 0x05080000, 0, 0);
    }
    point3_copy = &((St19PartRec *)part)->part.part_pos[1];
    *point3_copy = *(StgPos *)&((StgRec *)part)->f180[3];
    fix_words[0] = (u32)(s32)point3_copy->x << 16;
    fix_words[1] = (u32)(s32)point3_copy->y << 16;
    fix_words[2] = (u32)(s32)point3_copy->z << 16;
    Position_add_rotated_offset((s16 *)point3_copy, fix_words, (u16)((StgRec *)part)->f56 & 0xFFF, 0, -0xD40, 0x698);
    if ((s16)((StgRec *)part)->f32E >= 0) {
        Nearobj_append_single((u8 *)point3_copy, 0x8C, 0, 0x8000, ((StgRec *)part)->f01, (u8 *)&((St19PartRec *)part)->part.e[2], (s8)((StgRec *)part)->f73 | 0x05080000, 0, 0);
    }
    i = 0;
    do {
        sub->e[i].f0 = 0;
        i++;
    } while (i < 3);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St19_defer_record_3C0_free_4104(u8 *rec) {
    Pool_defer_class20_free(rec);
}

typedef struct {
    u8 pad00[0x48];
    u32 child;
    u8 pad4C[0x1A];
    s16 pitch[3];
    s16 timer;
    u8 pad6E[0x13];
    u8 phase;
    u8 active;
    u8 pad83[2];
    u8 flags;
    u8 delay;
} St19BodyWork;
PS1_LAYOUT(St19BodyWork, 0x88);

/* FUNCTIONAL: aims a body part at the player, maintains its spawned child and releases it. */
#ifdef NON_MATCHING
void St19_step_aim_release_child(u8 *raw) {
    StgRec *rec = (StgRec *)raw; /* St19_linked_part_aim_handlers is dispatched through StgRawFn. */
    St19BodyWork *work = (St19BodyWork *)((u8 *)rec + 0x2C8 /* PS1-layout */);
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *child;
    u8 side;
    s32 turn;
    SVECTOR *joint;

    if (rec->f334 == 0) {
        work->flags |= 8;
        side = 4;
        if (!rec->f0B) side = 2;
        if (work->active == 0) {
            s32 spawn = rec->f0B != 0;
            if (!spawn) {
                turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x20);
                rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
                spawn = Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x800) != 0;
            }
            if (spawn && (child = (StgRec *)Pool_take_class60_actor()) != NULL) {
                work->child = PS1_A(child);
                child->f00 = 1; child->f02 = 2; child->f04 = 0; child->f03 = 0; child->f0D = 2;
                work->delay = 10;
                work->flags |= 1;
            }
        }
        if (!(work->flags & 1)) return;
        /* The child can overlap this record, so stores and calls can change its address. */
        child = PS1_P(StgRec, work->child);
        child->pos.x = side == 2 ? -0x400 : 0x400;
        child = PS1_P(StgRec, work->child);
        child->pos.y = 0x11E0;
        child = PS1_P(StgRec, work->child);
        child->pos.z = -0x160;
        child = PS1_P(StgRec, work->child);
        ApplyMatrix((MATRIX *)((u8 *)rec + 0x1E8 /* PS1-layout */ + side * 0x20), (SVECTOR *)&child->pos, (VECTOR *)((u8 *)child + 0x1C /* PS1-layout */));
        child = PS1_P(StgRec, work->child);
        child->pos.x = (s16)((u32)rec->f180[side].vx + (u32)child->f1C);
        child = PS1_P(StgRec, work->child);
        child->pos.y = (s16)((u32)rec->f180[side].vy + (u32)child->f20);
        child = PS1_P(StgRec, work->child);
        child->pos.z = (s16)((u32)rec->f180[side].vz + (u32)child->f24);
        child = PS1_P(StgRec, work->child);
        child->f1C = (u32)(s32)child->pos.x << 16;
        child = PS1_P(StgRec, work->child);
        child->f20 = (u32)(s32)child->pos.y << 16;
        child = PS1_P(StgRec, work->child);
        child->f24 = (u32)(s32)child->pos.z << 16;
        if (!work->active) {
            work->active = 1;
            return;
        }
        joint = &rec->f180[side];
        child = PS1_P(StgRec, work->child);
        turn = Bearing_between_svec(joint, (SVECTOR *)&child->pos);
        /* The real callee takes s16 here, even though the original caller passes a word. */
        turn = Bearing_step_yaw(joint, (SVECTOR *)&pl->pos, turn, 0x20);
        rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
        turn = Bearing_step_pitch(joint, (SVECTOR *)&pl->pos, work->pitch[side / 2], 0x20);
        if (work->pitch[side / 2] == 0 || work->pitch[side / 2] > 0xC00)
            work->pitch[side / 2] = ((u16)work->pitch[side / 2] + (u32)turn) & 0xFFF;
        child = PS1_P(StgRec, work->child);
        if (!child->f0C) return;
        if (work->delay) {
            work->delay--;
            return;
        }
        turn = Bearing_between_svec(joint, (SVECTOR *)&child->pos);
        child = PS1_P(StgRec, work->child);
        child->f64 = turn;
        child = PS1_P(StgRec, work->child);
        child->f0C = (u8)child->f0C - 0x80;
        work->active = 0;
        if (rec->f0B) {
            work->timer = 0x12C;
            work->phase = 1;
            rec->f0B = 0;
        } else {
            rec->f0B = 1;
            work->delay = 10;
        }
        work->flags &= 0xFE;
    } else {
        rec->f334--;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/near_actors_and_gun_foes", St19_step_aim_release_child);
#endif

/* The halfword at +0x330: when > 0x800 it becomes (v + 0x20) & 0xFFF, else it is cleared and mask
 * 0x01 of the byte at +0x34A is set. The same for the halfword at +0x332 with mask 0x02 of the
 * byte at +0x34A. When the byte at +0x34A is then 3 it is cleared and the byte at +0x349 is set to
 * 2. */
void St19_unwind_two_angles_then_mode_2(u8 *p) {
    s16 h330;
    s16 h332; /* kept as written (formlint: local `h332`: s16 -> s32 gives 6 differing lines, size 148 -> 144 B) */
    St19PartWork *base;

    h330 = ((St19PartRec *)p)->part.point2_pitch;
    base = &((St19PartRec *)p)->part;
    if (h330 >= 0x801) {
        ((St19PartRec *)p)->part.point2_pitch = (h330 + 0x20) & 0xFFF;
    } else {
        ((St19PartRec *)p)->part.point2_pitch = 0;
        ((St19PartRec *)p)->part.f82 = ((St19PartRec *)p)->part.f82 | 1;
    }
    h332 = base->point4_pitch;
    if (h332 >= 0x801) {
        base->point4_pitch = (h332 + 0x20) & 0xFFF;
    } else {
        base->point4_pitch = 0;
        base->f82 = base->f82 | 2;
    }
    if (base->f82 == 3) {
        base->f82 = 0;
        base->aim_phase = 2;
    }
}

/* St19_linked_part_aim_handlers[2]: copies the target's (Nearobj_lookup_id(f0C)) position to the saved point at +0x324 and its fixed-point words to
 * +0x314, moves the point 0xC00 along the target's heading (Position_add_rotated_offset), then turns f56 toward it with a nominal
 * step of 0x20 (Bearing_step_yaw; a residual below 0x40 is taken whole). A finished turn clears f349, f0D, state and
 * f34D bit 3 unless the target is in state f09 5. */
void St19_track_target_and_turn(u8 *owner_bytes) {
    StgRec *owner = (StgRec *)owner_bytes; /* table handler type */
    StgRec *target;
    StgPos *saved_position;
    s16 turn; /* NEEDED: s32 gives 3 lines off, 256 vs 260 B. */

    target = (StgRec *)Nearobj_lookup_id(owner->f0C);
    saved_position = &((St19PartRec *)owner)->part.target_pos;
    *saved_position = ((StgMove *)target)->pos;
    ((St19PartRec *)owner)->part.fix = ((StgMove *)target)->fix;
    Position_add_rotated_offset((s16 *)saved_position, (s32 *)&((St19PartRec *)owner)->part.fix, target->f56, 0xC00, 0, 0);
    turn = Bearing_step_yaw((SVECTOR *)&owner->pos, (SVECTOR *)saved_position, owner->f56, 0x20);
    if (turn == 0 && target->f09 != 5) {
        ((St19Rec344 *)owner)->aim_phase = 0;
        owner->f0D = 0;
        owner->state = 0;
        ((St19Rec344 *)owner)->flags &= 0xF7;
        return;
    }
    owner->f56 = (owner->f56 + turn) & 0xFFF;
}



/* When the halfword f344 is nonzero it is decremented and the function returns; otherwise, when
 * D_800B51C6[0] <= f16, sets f344 = 0, f34B = 1, f34F = 0 and sets mask 0x02 of f34D. */
void St19_countdown_then_wait_player_not_below(St19Rec344 *r) {
    u32 count;

    count = r->volley_timer;
    if (count != 0) {
        r->volley_timer = count - 1;
        return;
    }
    if (D_800B51C6[0] <= r->pos_y) {
        r->volley_timer = 0;
        r->volley_step = 1;
        r->volleys = 0;
        r->flags = r->flags | 2;
    }
}


typedef struct { s16 x, y, z; u16 ang; } StgSideRow; /* the table at St19_side_shot_rows: an offset and a heading per row */
PS1_LAYOUT(StgSideRow, 8);
extern StgSideRow St19_side_shot_rows[];

/* st19's sub-record at 0x2C8 (PS1-layout: offsets from 0x2C8 in the comments) */
typedef struct {
    u8 pad0[0x4C];
    VECTOR vec;     /* 0x4C */
    s16 pos[4];     /* 0x5C */
    s16 hp[2];      /* 0x64 */
    u8 pad68[0x14];
    u16 timer;      /* 0x7C: frames to the next volley */
    u8 pad7E[5];
    u8 volley_step;         /* 0x83 */
    u8 pad84[3];
    u8 volleys;     /* 0x87 */
} StgSt19Sub;
PS1_LAYOUT(StgSt19Sub, 0x88);
/* The same sub-record's vector as indexed words. */
typedef struct {
    u8 pad0[0x4C];
    StgPos32Arr vec;
    s16 pos[4];
} StgSt19MotionArr;
PS1_LAYOUT(StgSt19MotionArr, 0x64);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(StgSt19MotionArr, vec) == 0x4C, stgst19motionarr_vec);
STATIC_ASSERT(STG_OFF(StgSt19MotionArr, pos) == 0x5C, stgst19motionarr_pos);
#endif


/* Fires from each surviving side every six frames, mirroring the shot offset.
 * After the twelfth shot group, resets the timer to 0xB4.
 * The position and speed stores stay independent (2026-11-01 ruling). */
void St19_step_paired_shot_volley(St19Rec344 *obj) {
    StgRec *rec = (StgRec *)obj; /* table handler type */
    VECTOR offset; /* Offset_rotate_y writes all four words */
    StgSt19Sub *work = (StgSt19Sub *)((u8 *)rec + 0x2C8); /* PS1-layout */
    StgRec *shot;
    u32 slot = obj->volleys;
    s8 row; /* narrow like the original: the table index is scaled by (row << 24) >> 21 */
    s8 side; /* narrow like the original's byte counter (sll/sra 24 on every use) */
    s32 point;
    u32 angle;

    if (slot >= 6) {
        row = slot - 6;
    } else {
        row = slot;
    }
    if (work->timer == 0) {
        side = 1;
        Sound_queue_command_at(0x1B3, &rec->pos);
        do {
            if (work->hp[side] > 0) {
                shot = (StgRec *)Pool_take_class60_actor();
                if (shot != NULL) {
                    shot->f00 = 3;
                    shot->f02 = 1;
                    shot->f04 = 0;
                    shot->f0F = 4;
                    if (side == 0) {
                        angle = St19_side_shot_rows[row].ang;
                    } else {
                        angle = (0xFFF - St19_side_shot_rows[row].ang) & 0xFFF;
                    }
                    shot->f64 = (rec->f56 + angle) & 0xFFF;
                    point = 3;
                    if (side == 0) {
                        point = 1;
                    }
                    /* x, z, y, then the three fixed-point words (independent stores) */
                    shot->pos.x = rec->f180[point].vx;
                    shot->pos.z = rec->f180[point].vz;
                    shot->pos.y = rec->f180[point].vy;
                    ((StgMove *)shot)->fix.x = (u32)(s32)shot->pos.x << 16;
                    ((StgMove *)shot)->fix.y = (u32)(s32)shot->pos.y << 16;
                    ((StgMove *)shot)->fix.z = (u32)(s32)shot->pos.z << 16;
                    if (side == 0) { /* the call is repeated in both arms: the last argument is negated in one */
                        Position_add_rotated_offset((s16 *)&shot->pos, (s32 *)&((StgMove *)shot)->fix, rec->f56 & 0xFFF, St19_side_shot_rows[row].x, St19_side_shot_rows[row].y, St19_side_shot_rows[row].z);
                    } else {
                        Position_add_rotated_offset((s16 *)&shot->pos, (s32 *)&((StgMove *)shot)->fix, rec->f56 & 0xFFF, St19_side_shot_rows[row].x, St19_side_shot_rows[row].y, -St19_side_shot_rows[row].z);
                    }
                    Offset_rotate_y((s32 *)&offset, shot->f64, 0x600, 0, 0);
                    work->vec = offset;
                    Math_round_fixed_to_s16(((StgSt19MotionArr *)work)->vec.values, work->pos);
                    shot->vel_x = (u32)(u16)work->pos[0] << 8;
                    shot->vel_z = (u32)(u16)work->pos[2] << 8;
                    shot->vel_y = 0; /* after f48 (independent stores) */
                }
            }
            side--;
        } while (side >= 0);
        work->timer = 6;
        work->volleys = work->volleys + 1; /* reread below, not cached: a local copy gives 58 lines, 692 -> 696 B */
    }
    work->timer = work->timer - 1;
    if (work->volleys == 0xC) {
        work->timer = 0xB4;
        work->volley_step = 0;
    }
}

/* Four fixed-point words (x, y, z, w), copied whole. */
typedef struct {
    s32 w[4];
} St19Fix4;

extern u16 D_80117A44[];
extern s16 D_80117A50[];

/* State 0: when mask 0x04 of f0D is set: state++, halfwords at +0x33C = 0xC and +0x33E = 8, f334 =
 * 0, the first byte of sub = 0; otherwise copies the position and fixed words of the object
 * Nearobj_lookup_id(f0C) to +0x324 and +0x314, runs Position_add_rotated_offset on them and turns f56 toward it with
 * Bearing_step_yaw (step 0x20). Other states: only when mask 0x04 of f0D is set: f334++, advances the
 * first byte of sub (and reloads the halfword at +0x33C from D_80117A44) when f334 equals
 * D_80117A50[index] and the index is not 4, repeats the copy and turn (step = the halfword at
 * +0x33C), and when the object's f56 equals the new f56 clears f0D and state. */
void St19_step_linked_actor_turn(StgRec *r) {
    u8 *s = (u8 *)r + 0x2C8; /* PS1-layout: kept for +0x74 (+0x33C) read, which has only this one reader in st19 */
    StgRec *obj;

    if (r->state == 0) {
        if (r->f0D & 4) {
            r->state++;
            *(s16 *)((u8 *)r + 0x33C) = 0xC; /* PS1-layout: kept, +0x33C has only this one reader in st19 */
            *(s16 *)((u8 *)r + 0x33E) = 8; /* PS1-layout: kept, +0x33E has no reader in st19 */
            r->f334 = 0;
            *(u8 *)&r->sub = 0;
            return;
        }
        obj = (StgRec *)Nearobj_lookup_id(r->f0C);
        ((St19PartRec *)r)->part.target_pos = obj->pos;
        ((St19PartRec *)r)->part.fix = ((StgMove *)obj)->fix;
        Position_add_rotated_offset((s16 *)&((St19PartRec *)r)->part.target_pos, (s32 *)&((St19PartRec *)r)->part.fix, obj->f56, 0xC00, 0, 0);
        r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&((St19PartRec *)r)->part.target_pos, r->f56, 0x20)) & 0xFFF;
        return;
    }
    if (r->f0D & 4) {
        s32 i;
        s16 yaw; /* matching: kept narrow (an s32 local changes 1 line) */

        r->f334++;
        i = *(u8 *)&r->sub; /* matching: read again below, not cached (a cached local changes 41 lines and grows the function from 556 to 592 bytes) */
        if (i != 4) {
            if (r->f334 == D_80117A50[i]) {
                *(u16 *)((u8 *)r + 0x33C) = D_80117A44[i]; /* PS1-layout: kept, +0x33C has only this one reader in st19 */
                (*(u8 *)&r->sub)++;
            }
        }
        obj = (StgRec *)Nearobj_lookup_id(r->f0C);
        ((St19PartWork *)s)->target_pos = obj->pos;
        ((St19PartWork *)s)->fix = ((StgMove *)obj)->fix;
        Position_add_rotated_offset((s16 *)&((St19PartWork *)s)->target_pos, (s32 *)&((St19PartWork *)s)->fix, obj->f56, 0xC00, 0, 0);
        yaw = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&((St19PartWork *)s)->target_pos, r->f56, *(s16 *)(s + 0x74) /* PS1-layout: kept, +0x33C has only this one reader in st19 */)) & 0xFFF;
        r->f56 = yaw;
        if (obj->f56 == yaw) {
            r->f0D = 0;
            r->state = 0;
        }
    }
}

extern u8 St19_part_emitter_f0E;
extern u8 St19_part_emitter_f0F;
extern s16 St19_part_emitter_warmup_steps;
extern u32 St19_part_emitter_word_28;
u8 *Pool_take_small_effect(void);
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

/* st19's sub-record at 0x2C8 as the two parts use it (PS1-layout: offsets from 0x2C8 in the comments) */
typedef struct {
    u32 slot[2];      /* 0x00 (0x2C8): the marker object of each part */
    u8 pad08[8];
    StgPos pos[2];    /* 0x10 (0x2D8): the position of each part */
    struct {
        u32 timer;    /* low 24 bits: the damage taken this frame */
        u32 pad;
    } row[3];         /* 0x20 (0x2E8): row 0 is the body, rows 1 and 2 the parts */
    u8 pad38[0x2C];
    s16 hp[2];        /* 0x64 (0x32C): the hit points of each part */
} St19PartSub;
PS1_LAYOUT(St19PartSub, 0x68);

/* The damage step of the two parts of a stage-19 body (rows 1 and 2 of the sub-record at 0x2C8). The damage taken this frame (the low 24 bits of the row's timer word)
 * plays effect 0xA0 at the part's vector pair, lowers the part's hit points and sets the vector's brightness to 0x7FFF. Once the hit points are negative the part makes a
 * marker object (Stg_particle_emitter_spawn_warmed) and a kind-5 pool object (Pool_take_small_effect) at its position, or moves the marker there. */
void St19_step_part_damage(StgRec *rec) {
    St19PartSub *sub = (St19PartSub *)((u8 *)rec + 0x2C8); /* PS1-layout */
    StgFx *pool_obj;
    s32 damage;
    u8 part_index; /* stays u8: the asm narrows the counter (andi 0xff) on every use; s32 or u32 changes 72 differing lines */

    for (part_index = 1; part_index < 3; part_index++) {
        damage = sub->row[part_index].timer & 0x00FFFFFF; /* the damage in the low 24 bits (not an OT link) */
        if (damage != 0) {
            Sound_queue_command_at(0xA0, (StgPos *)&rec->f180[part_index * 2 - 1]);
            sub->hp[part_index - 1] = sub->hp[part_index - 1] - damage;
            rec->f180[part_index * 2 - 1].pad = 0x7FFF;
        }
        if (sub->hp[part_index - 1] < 0) {
            if (sub->slot[part_index - 1] == 0) {
                sub->slot[part_index - 1] = PS1_A(Stg_particle_emitter_spawn_warmed((u16 *)&sub->pos[part_index - 1], St19_part_emitter_f0E, St19_part_emitter_f0F, St19_part_emitter_warmup_steps, St19_part_emitter_word_28, 0));
                pool_obj = (StgFx *)Pool_take_small_effect();
                if (pool_obj != NULL) {
                    pool_obj->flag = 5;
                    pool_obj->kind = 0x80;
                    pool_obj->f3 = 0x40;
                    pool_obj->f0D = 1;
                    pool_obj->pos.x = sub->pos[part_index - 1].x;
                    pool_obj->pos.y = sub->pos[part_index - 1].y;
                    pool_obj->pos.z = sub->pos[part_index - 1].z;
                }
            } else {
                PS1_P(StgFx, sub->slot[part_index - 1])->f1C = sub->pos[part_index - 1].x;
                PS1_P(StgFx, sub->slot[part_index - 1])->f1E = sub->pos[part_index - 1].y;
                PS1_P(StgFx, sub->slot[part_index - 1])->f20 = sub->pos[part_index - 1].z;
            }
        }
    }
}

extern u32 St19_paired_actor_part_phases[];

/* Calls St19_step_part_damage and St19_paired_actor_part_phases[f09]; copies f180[1] and f180[3] into positions at 0x2D8 and
 * 0x2E0, sets the fixed words at 0x314 from each << 16 and runs Position_add_rotated_offset (f56 & 0xFFF, 0,
 * -0xD40, -0x698 for the first, +0x698 for the second); then Actor_anim_step_pose, f330 and f332 to
 * scratchpad 0x138 and 0x148, Actor_pose_build_yaw. */
void St19_step_paired_actor_parts(u8 *h) {
    StgRec *r = (StgRec *)h; /* table handler type */
    StgPos *a = &((St19PartRec *)r)->part.part_pos[0];
    StgPos *b = &((St19PartRec *)r)->part.part_pos[1];
    s32 *fix = (s32 *)&((St19PartRec *)r)->part.fix;

    St19_step_part_damage(r);
    PS1_FN(StgFn, St19_paired_actor_part_phases[r->f09])(r);
    *a = *(StgPos *)&r->f180[1];
    fix[0] = (u32)(s32)a->x << 16;
    fix[1] = (u32)(s32)a->y << 16;
    STG_SET_HALF_PAIR_WORD(r->f31C, r->f31E, (u32)(s32)a->z << 16);
    Position_add_rotated_offset((s16 *)a, fix, (u16)r->f56 & 0xFFF, 0, -0xD40, -0x698);
    *b = *(StgPos *)&r->f180[3];
    fix[0] = (u32)(s32)b->x << 16;
    fix[1] = (u32)(s32)b->y << 16;
    STG_SET_HALF_PAIR_WORD(r->f31C, r->f31E, (u32)(s32)b->z << 16);
    Position_add_rotated_offset((s16 *)b, fix, (u16)r->f56 & 0xFFF, 0, -0xD40, 0x698);
    Actor_anim_step_pose(r);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x138)) = r->f330;
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x148)) = *(u16 *)&r->f332; /* PS1-layout: read as a u16 */
    Actor_pose_build_yaw((u8 *)r);
}

/* st19's interpretation of the eight-byte state at record +0x348. */
typedef struct {
    u16 flags;
    u8 f2;
    u8 count;
    u8 f4;
    u8 release_flags;
    s16 f6;
} Stg19ReleaseState;
PS1_LAYOUT(Stg19ReleaseState, 8);

/* St19_paired_actor_part_phases[0]: starts clip 1 (fAC, Actor_anim_select_yaw_pose), advances f09 and plays sound 0x1B4 at the actor's position;
 * when bit 0 of the byte at +0x34D is set it also releases the linked record at +0x310 (Pool_defer_class60_free). */
void St19_start_clip_01_with_sound_1B4(StgRec *actor) {
    actor->anim_id = 1;
    Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
    actor->f09++;
    Sound_queue_command_at(0x1B4, &actor->pos);
    if (((Stg19ReleaseState *)((u8 *)actor + 0x348))->release_flags & 1) { /* PS1-layout */
        Pool_defer_class60_free(PS1_P(u8, *(u32 *)((u8 *)actor + 0x310))); /* PS1-layout */
    }
}

/* When mask 0x01 of fA6 is set: f46 = 0, f4E = 0x40, f09 += 1. */
void St19_reset_speed_y_on_fA6_mask_01(StgRec *r) {
    if (r->fA6 & 1) {
        r->vel_y = 0;
        r->accel_y = 0x40;
        r->f09 += 1;
    }
}

void Camera_set_shake_from_distance(s32, u32, u32, s16 *);
s32 Contact_move_actor(u8 *);

/* Fall step in St19_paired_actor_part_phases[2]. Moves the actor vertically and adds acceleration.
 * On vertical contact (mask 0x3000), plays the impact, starts clip 2, applies
 * the distance effect and advances the actor phase. */
void St19_step_actor_fall_and_impact(StgRec *actor) {
    StgPos *impact_pos;

    Actor_move_by_heading((u8 *)actor, 0, actor->vel_y, 0);
    actor->vel_y = ((u16) actor->vel_y + (u16) actor->accel_y);
    if (Contact_move_actor((u8 *)actor) & 0x3000) {
        impact_pos = &actor->pos;
        Sound_queue_command_at(0x1B5, impact_pos);
        actor->anim_id = 2;
        actor->f09++;
        Actor_anim_select_yaw_pose((u8 *)actor, 2, 0);
        Camera_set_shake_from_distance(0xF, 0x7D0, 0x1388, ((StgMotionArr *)actor)->pos.values);
        actor->f334 = 0;
        actor->pos.y = ((u16) actor->pos.y + 0x120);
    }
}

extern u8 D_80117A64[];
extern u8 D_80117A66[];

/* Only when fA7 == -1: when f334 is 0, takes index i = byte 0x346 & 7, copies a position from the
 * table D_80117A66 (stride 10) to +0x324, and, if Pool_take_small_effect returns a record, sets kind 5, f2
 * = 0x80, f3 = 0x40, f0D = byte 0x346 & 3 and f38 = f180[D_80117A64[i * 10]] plus f320.vz,
 * f320.pad and f328; then f334 = 4. Otherwise f334 -= 1. Then f09++ when Sce_flag_test(0x52) is
 * nonzero. */
void St19_emit_point_fx_until_flag_52(StgRec *r) {
    StgFx *fx;
    u32 slot;
    u8 i; /* narrow: widening it changes 12 lines and shrinks the function from 356 to 344 bytes (the table index is computed once) */
    s16 timer; /* narrow: widening it changes 13 lines and shrinks the function from 356 to 348 bytes */

    if (r->fA7 == -1) {
        timer = r->f334;
        if (timer == 0) {
            i = *(u8 *)((u8 *)r + 0x346) & 7; /* PS1-layout */
            slot = D_80117A64[i * 10];
            *(StgPos *)((u8 *)r + 0x324) = *(StgPos *)(D_80117A66 + (*(u8 *)((u8 *)r + 0x346) & 7) * 10); /* PS1-layout: the index is re-read, not taken from `i`: with `i` the compiler shares the multiply by 10 and the function is 12 bytes shorter */
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x40;
                fx->f0D = *(u8 *)((u8 *)r + 0x346) & 3; /* PS1-layout */
                fx->pos.x = r->f180[slot].vx + r->f320.vz;
                fx->pos.y = r->f180[slot].vy + r->f320.pad;
                fx->pos.z = r->f180[slot].vz + r->f328;
            }
            r->f334 = 4;
        } else {
            r->f334 = timer - 1;
        }
        if (Sce_flag_test(0x52) != 0) {
            r->f09++;
        }
    }
}

/* The paired part actor state table selects this empty callback.
 * St19_paired_actor_part_phases word 4. */
void St19_step_paired_part_actor_state_04_idle(StgRec *unused) {}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St19_kind_40_scene_actor_phases[];

/* Slot 1 of the class table St19_pool_20_kind_40_handlers. Runs the phase handler St19_kind_40_scene_actor_phases[f09], then saves the pose:
 * the 8 bytes at +0x14 to +0x2C, the words at +0x1C..0x28 to +0x34..0x40 and the 8 bytes at +0x54 to
 * +0x5C (pos, fix, rot into pos2, fix2, rot2). When (s8)f0D is 0 it ticks the animation
 * (Actor_anim_tick_b), else Actor_anim_unpack_pose and Actor_pose_build_yaw. Same asm as st14 Stg_actor_phase_update. */
void Stg_actor_phase_update(ObjHdr *h) {
    PS1_FN(StgFn, St19_kind_40_scene_actor_phases[((StgRec *)h)->f09])((StgRec *)h);
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2.x = ((StgMove *)h)->fix.x;
    ((StgMove *)h)->fix2.y = ((StgMove *)h)->fix.y;
    ((StgMove *)h)->fix2.z = ((StgMove *)h)->fix.z;
    ((StgMove *)h)->fix2.w = ((StgMove *)h)->fix.w;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    if ((s8)((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((u8 *)(StgRec *)h);
    } else {
        Actor_anim_unpack_pose((u8 *)(StgRec *)h);
        Actor_pose_build_yaw((u8 *)(StgRec *)h);
    }
}

/* Initializes the kind 0x40 actor's scale, colour, yaw and clip 8.
 * Scene cue 5 jumps straight to mode 4 and resets its state. */
void St19_init_kind_40_scene_actor(StgRec *actor) {
    if (actor->state == 0) {
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* the word store, then f15E on its own */
        actor->f15E = 0x4210;
        actor->f56 = 0x400;
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        Actor_anim_step_pose(actor);
        Actor_pose_build_yxz((u8 *)actor);
        actor->f0D = actor->f0D + 1;
        actor->state = actor->state + 1;
        if (D_800C4C50 == 5) {
            actor->f09 = 4;
            actor->state = 0;
        }
    }
}


/* Only when state is 0: pos.y = -0x82, Actor_anim_step_pose, Actor_pose_build_yxz, state += 1. */
void St19_pose_kind_40_actor_at_y_minus_82(StgRec *r) {
    if (r->state == 0) {
        r->pos.y = -0x82;
        Actor_anim_step_pose(r);
        Actor_pose_build_yxz((u8 *)r);
        r->state = r->state + 1;
    }
}

/* Only when state is 0: pos.y = 0x46, Actor_anim_step_pose, Actor_pose_build_yxz, state += 1. */
void St19_pose_kind_40_actor_at_y_46(StgRec *r) {
    if (r->state == 0) {
        r->pos.y = 0x46;
        Actor_anim_step_pose(r);
        Actor_pose_build_yxz((u8 *)r);
        r->state = r->state + 1;
    }
}

/* Step 3 of the kind-0x40 scene actor's table St19_kind_40_scene_actor_phases (after its two pose steps, before
 * St19_place_kind_40_actor_and_clear_f0D_at_count_2D). On its first call (state 0) clears f0D and
 * advances state; later calls change nothing. No calls. */
void St19_scene_actor_clear_f0D_once(StgRec *rec) {
    if (rec->state == 0) {
        rec->f0D = 0;
        rec->state = rec->state + 1;
    }
}

/* When state is 0: pos = (-0x6A4, -0x14, -0x9F6) and state += 1. Then, whatever the state, when
 * D_800C4C58 == 0x2D: f0D = 0. */
void St19_place_kind_40_actor_and_clear_f0D_at_count_2D(StgRec *r) {
    if (r->state == 0) {
        r->pos.x = -0x6A4;
        r->pos.y = -0x14;
        r->pos.z = -0x9F6;
        r->state += 1;
    }
    if (D_800C4C58 == 0x2D) {
        r->f0D = 0;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 9, 0), f0D += 1, state += 1. Then, whatever the state, when
 * D_800C4C58 == 5: f0D = 0.
 * Slot 5 of St19_kind_40_scene_actor_phases; same body as St19_start_anim_9_once_b (slot 5 of St19_kind_41_scene_actor_phases). */
void St19_start_anim_9_once_a(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 9, 0);
        *((u8 *)r + 0xD) += 1; /* PS1-layout */
        r->state += 1;
    }
    if (D_800C4C58 == 5) {
        *((u8 *)r + 0xD) = 0; /* PS1-layout */
    }
}

extern u32 St19_eight_point_actor_states[];

/* The handlers of St19_eight_point_actor_states take the record as a byte pointer. */
typedef void StgRawFn80117B38(u8 *);

/* Copies pos, fix and rot to pos2, fix2 and rot2, clears f15E, sets pad = 0x4210 in f180[0..7],
 * stores rand() in the halfword at +0x360, and calls St19_eight_point_actor_states[f08](rec). */
void St19_step_actor_with_eight_brightness_updates(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    s8 i; /* narrow like the original's byte counter: an s32 index changes 15 listing lines; asm: `sll v0,v1,24; sra v0,v0,24` narrows the counter (v1/v0) that an addiu steps */
    u8 *sub = (u8 *)r + 0x2E8; /* PS1-layout: st19's sub-record; its base is kept in a register for the match */

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->f15E = 0;
    for (i = 0; i < 8; i++) {
        r->f180[i].pad = 0x4210;
    }
    *(s16 *)(sub + 0x78) = rand(); /* PS1-layout */
    PS1_FN(StgRawFn80117B38, St19_eight_point_actor_states[r->f08])((u8 *)r);
}

void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
u8 *Pool_take_class20_actor(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);
extern u8 D_80117ACC[];

/* Clears f54 and f58, f00 |= 2 and 0x40, Table_lookup_entry_stage(rec, NULL), sets f158, f15C,
 * f64, f70, f74 and f78 (= D_80117ACC), calls Chase_init(rec + 0x334, 0, -0x60), copies bytes
 * 0xA, 8 (<< 6, to f6E, fB0 and fB2) and 0xB (<< 4, to f354.z and f354.w) of the descriptor
 * D_80098844[f02], sets f08 = 1, f09 = 0, f15E = 0, pad = 0x4210 in f180[0..7], fAC = fAD = 3,
 * calls Actor_anim_select_no_yaw_pose and Actor_pose_build_yaw, fills a record from Pool_take_class20_actor() when non-NULL
 * (position from f180[0], f56 copied, f0C of this record = its f01, read even when NULL), sets the
 * sub fields at +0x2E8 and calls Hud_row_take(rec, 0, 0, 0x60, 0x2C786060). */
/* Kind 0x41 in st19's scratchpad +0x58 dispatch table uses the 0x3C0-byte
 * pool. Its init and update (St19_init_eight_point_actor and St19_update_eight_point_actor) use this work
 * area at +0x2E8. St19_eight_point_muzzle_handlers dispatches the two firing steps. */
typedef struct {
    u32 state_words[3];
    VECTOR motion;
    StgPos pos;
    SVECTOR bounds;
    struct { s32 f0; s32 f4; } grp[4];
    u8 chase[0x10];
    u8 f5C[0xC];
    s16 muzzle_angles[2];
    u16 f6C[2];
    s16 shot_counts[2];
    u16 respawn_ticks;
    u8 f76[5];
    u8 flags;
    s8 fire_delay;
    u8 fire_step;
    s8 side;
    u8 waypoint_index;
    u8 direction;
    u8 direction_timer;
    u8 direction_mode;
} St19MuzzleWork;

typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    u8 reserved2C8[0x20];
    St19MuzzleWork muzzle;
} St19MuzzleRec;

PS1_LAYOUT(St19MuzzleWork, 0x84);
PS1_LAYOUT(St19MuzzleRec, 0x36C);
STATIC_ASSERT(STG_OFF(St19MuzzleRec, muzzle) == 0x2E8, st19_muzzle_work_off);
STATIC_ASSERT(STG_OFF(St19MuzzleRec, muzzle.muzzle_angles) == 0x350, st19_muzzle_angles_off);
STATIC_ASSERT(STG_OFF(St19MuzzleRec, muzzle.shot_counts) == 0x358, st19_muzzle_counts_off);
STATIC_ASSERT(STG_OFF(St19MuzzleRec, muzzle.fire_delay) == 0x364, st19_muzzle_delay_off);
STATIC_ASSERT(STG_OFF(St19MuzzleRec, muzzle.fire_step) == 0x365, st19_muzzle_step_off);
STATIC_ASSERT(STG_OFF(St19MuzzleRec, muzzle.side) == 0x366, st19_muzzle_side_off);

/* FAKEMATCH(volatile, edited body): volatile halfword stores preserve the two zero writes before the later 0xF0/0x68 writes (allowed volatile class). Removing them misses 2/1 lines. The assembly-derived fixture is retained. */
void St19_init_eight_point_actor(u8 *h) {
    StgRec *r = (StgRec *)h;
    St19MuzzleWork *sub;
    StgRec *child;
    s8 i; /* narrow loop index: the asm re-extends it (sll/sra 24) each pass (needed for the match) */
    s32 m; /* the value all three halfword stores take: reading f6E back for the later ones changes the code (needed for the match) */

    r->rot_x = 0;
    r->rot_z = 0;
    r->f00 |= 0x42;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->scale_xy = 0x02000200;
    /* Matching forms: the +0x15C and +0x64 words stay combined stores (named halfword stores change five listing lines and the size). */
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0); /* PS1-layout: a word over f64 and f66 */
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0); /* PS1-layout */
    r->f78 = PS1_A(D_80117ACC);
    Chase_init(((St19MuzzleRec *)r)->muzzle.chase, 0, -0x60); /* PS1-layout */
    sub = &((St19MuzzleRec *)r)->muzzle; /* PS1-layout: st19's sub-record */
    /* r->f02 read again for each descriptor byte, not kept: cached in a local, 29 differing lines (684 -> 672 B) */
    r->f73 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xA]; /* PS1-layout: descriptor byte 0xA, stored at +0x73 */
    m = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[8] << 6; /* PS1-layout: descriptor byte 8 */
    r->f6E = m;
    r->fB0 = m;
    r->fB2 = m;
    r->f354.z = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] << 4; /* PS1-layout: descriptor byte 0xB */
    r->f354.w = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] << 4; /* PS1-layout */
    r->f08 = 1;
    r->f09 = 0;
    r->f15E = 0; /* Matching form: the colour is cleared again here after the combined store above (deleting this store changes two lines and the size). */
    i = 0;
    do {
        r->f180[i].pad = 0x4210;
        i += 1;
    } while (i < 8);
    sub->flags = sub->flags | 4; /* PS1-layout */
    r->anim_id = 3;
    r->prev_anim_id = 3;
    Actor_anim_select_no_yaw_pose((u8 *)r, (u8)r->anim_id, 0);
    Actor_pose_build_yaw((u8 *)r);
    child = (StgRec *)Pool_take_class20_actor();
    if (child != NULL) {
        child->f00 = 1;
        child->f02 = 0x40;
        child->f03 = 0;
        child->f04 = 0;
        child->f05 = 0;
        child->f56 = r->f56;
        child->f0C = r->f01;
        child->f0D = 0;
        child->f0E = 0;
        child->f0F = 0;
        child->pos.x = r->f180[0].vx;
        child->pos.y = r->f180[0].vy;
        child->pos.z = r->f180[0].vz;
        child->f1C = (u32)(s32)child->pos.x << 16;
        child->f20 = (u32)(s32)child->pos.y << 16;
        child->f24 = (u32)(s32)child->pos.z << 16;
    }
    /* the asm reads f01 unchecked: a NULL child gives PS1 RAM byte 1 (PS1_LOW_IF_NULL) */
    r->f0C = PS1_LOW_IF_NULL(StgRec, child)->f01;
    r->f78 = PS1_A(D_80117ACC);
    sub->fire_delay = 0x14; /* PS1-layout */
    sub->direction = 0xC; /* PS1-layout */
    sub->direction_timer = 8; /* PS1-layout */
    *(volatile u16 *)&sub->f6C[0] = 0; /* Preserve the first assembly store before its later overwrite. */
    sub->muzzle_angles[0] = 0; /* PS1-layout */
    sub->f6C[0] = 0xF0; /* PS1-layout */
    sub->muzzle_angles[1] = 0; /* PS1-layout */
    sub->side = 0; /* PS1-layout */
    sub->direction_mode = 0; /* PS1-layout */
    *(volatile u16 *)&sub->f6C[1] = 0; /* PS1-layout */
    sub->waypoint_index = 0; /* PS1-layout */
    sub->grp[0].f0 = 0; /* PS1-layout */
    sub->grp[1].f0 = 0; /* PS1-layout */
    sub->grp[2].f0 = 0; /* PS1-layout */
    sub->fire_step = 0; /* PS1-layout */
    sub->grp[3].f0 = 0; /* PS1-layout */
    sub->state_words[2] = 0; /* PS1-layout */
    sub->state_words[0] = 0;
    sub->state_words[1] = 0; /* PS1-layout */
    sub->respawn_ticks = 0; /* PS1-layout */
    sub->f6C[1] = 0x68; /* PS1-layout */
    Hud_row_take((u8 *)r, 0, 0, 0x60, 0x2C786060);
}


extern u8 D_800A395F;
extern u32 St19_eight_point_muzzle_handlers[];
extern u32 St19_eight_point_actor_phases[];
void St19_apply_body_and_part_damage(StgRec *r);
void St19_damage_probed_hit_8000(StgMove *rec);

/* st19's sub-record at 0x2E8 of the stage record (PS1-layout: offsets from 0x2E8 in the comments) */
typedef struct {
    u8 pad0[0xC];
    s32 fix[3];     /* 0x0C, fixed-point words */
    u8 pad18[4];
    StgPos pos;     /* 0x1C, working position */
    u8 pad24[8];
    struct { s32 f0; s32 f4; } grp[4]; /* 0x2C, 0x34, 0x3C, 0x44: 8-byte groups handed to Nearobj_append_single */
    u8 pad4C[0x1C];
    s16 muzzle_angles0;        /* 0x68 (0x350) */
    s16 muzzle_angles1;        /* 0x6A (0x352) */
    u8 pad6C[4];
    s16 muzzle_hp0;        /* 0x70 (0x358) */
    s16 muzzle_hp1;        /* 0x72 (0x35A) */
    u8 pad74[7];
    u8 flags;         /* 0x7B (0x363), flags */
} St19Sub2E8;

s32 Sound_queue_command_at(s32, StgPos *);

/* Per frame: calls St19_apply_body_and_part_damage; when f08 is not 3: St19_damage_probed_hit_8000 when mask 0x04 of the byte at
 * +0x363, Chase_step_toward_player(rec + 0x334, rec), St19_eight_point_actor_phases[f09], St19_eight_point_muzzle_handlers[byte 0x365] when (s8)f366
 * != -1 and mask 0x04 of the byte at +0x363, Actor_anim_step_pose, scratchpad 0x14A/0x162 from the sub
 * halfwords, Actor_pose_build_yaw, then Nearobj_append_single calls at f180[0..7] (y offsets, two rotated by
 * Position_add_rotated_offset; f180[4] and f180[7] only when sub f70 / f72 > 0), and a sound/effect step on mask
 * 0x01 of fA6 or of sub f7B (Sound_queue_command_at(0x1B0), Camera_set_shake_from_distance). When f08 is 3 only
 * Actor_anim_step_pose and Actor_pose_build_yaw. Always: Shadow_queue_actor when mask 0x02 of f00, and clears the
 * first word of the four sub.grp entries. */
/* Dispatch the actor state and update its model.
 * Queue contacts from its eight model points and clear their transient results. */
void St19_update_eight_point_actor(u8 *record) {
    StgRec *actor = (StgRec *)record; /* table handler type */
    St19Sub2E8 *contact = (St19Sub2E8 *)((u8 *)actor + 0x2E8); /* PS1-layout */
    s32 flags;

    St19_apply_body_and_part_damage(actor);
    if (actor->f08 != 3) {
        if (((St19MuzzleRec *)actor)->muzzle.flags & 4) {
            St19_damage_probed_hit_8000((StgMove *)actor);
        }
        Chase_step_toward_player(((St19MuzzleRec *)actor)->muzzle.chase, (u8 *)actor);
        PS1_FN(StgFn, St19_eight_point_actor_phases[actor->f09])(actor);
        if (*(s8 *)&actor->f366 != -1 && (((St19MuzzleRec *)actor)->muzzle.flags & 4)) {
            PS1_FN(StgFn, St19_eight_point_muzzle_handlers[((St19MuzzleRec *)actor)->muzzle.fire_step])(actor);
        }
        Actor_anim_step_pose(actor);
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x14A)) = contact->muzzle_angles0;
        *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x162)) = *(u16 *)&contact->muzzle_angles1; /* read as a u16: a plain s16 read lets the scheduler hoist this load above the first store */
        Actor_pose_build_yaw((u8 *)actor);
        contact->pos = *(StgPos *)&actor->f180[0];
        contact->pos.y += 0x40;
        Nearobj_append_single((u8 *)&contact->pos, 0xB4, 0, 0x8000, actor->f01, (u8 *)&contact->grp[0], (s8)actor->f73 | 0x05080000, 0, 0);
        contact->pos = *(StgPos *)&actor->f180[1];
        contact->pos.y += 0x14;
        Nearobj_append_single((u8 *)&contact->pos, 0xA0, 0, 0x8000, actor->f01, (u8 *)&contact->grp[3], (s8)actor->f73 | 0x05080000, 0, 0x80);
        contact->pos = *(StgPos *)&actor->f180[2];
        contact->pos.y += 0x59;
        Nearobj_append_single((u8 *)&contact->pos, 0xA0, 0, 0x8000, actor->f01, (u8 *)&contact->grp[3], (s8)actor->f73 | 0x05080000, 0, 0x80);
        contact->pos = *(StgPos *)&actor->f180[5];
        contact->pos.y += 0x59;
        Nearobj_append_single((u8 *)&contact->pos, 0xA0, 0, 0x8000, actor->f01, (u8 *)&contact->grp[3], (s8)actor->f73 | 0x05080000, 0, 0x80);
        contact->pos = *(StgPos *)&actor->f180[3];
        contact->pos.y += 0xA0;
        contact->fix[0] = (u32)(s32)contact->pos.x << 16;
        contact->fix[2] = (u32)(s32)contact->pos.z << 16;
        contact->fix[1] = (u32)(s32)contact->pos.y << 16;
        Position_add_rotated_offset((s16 *)&contact->pos, contact->fix, (u16)actor->f56 & 0xFFF, 0x2C0, 0, 0);
        Nearobj_append_single((u8 *)&contact->pos, 0xA3, 0, 0x8000, actor->f01, (u8 *)&contact->grp[3], (s8)actor->f73 | 0x05080000, 0, 0x80);
        contact->pos = *(StgPos *)&actor->f180[6];
        contact->pos.y += 0xA0;
        contact->fix[0] = (u32)(s32)contact->pos.x << 16;
        contact->fix[2] = (u32)(s32)contact->pos.z << 16;
        contact->fix[1] = (u32)(s32)contact->pos.y << 16;
        Position_add_rotated_offset((s16 *)&contact->pos, contact->fix, (u16)actor->f56 & 0xFFF, 0x2C0, 0, 0);
        Nearobj_append_single((u8 *)&contact->pos, 0xA3, 0, 0x8000, actor->f01, (u8 *)&contact->grp[3], (s8)actor->f73 | 0x05080000, 0, 0x80);
        if (contact->muzzle_hp0 > 0) {
            contact->pos = *(StgPos *)&actor->f180[4];
            contact->pos.y -= 0x20;
            Nearobj_append_single((u8 *)&contact->pos, 0x24, 0, 0x8000, actor->f01, (u8 *)&contact->grp[1], (s8)actor->f73 | 0x04080000, 0, 0);
        }
        if (contact->muzzle_hp1 > 0) {
            contact->pos = *(StgPos *)&actor->f180[7];
            contact->pos.y -= 0x20;
            Nearobj_append_single((u8 *)&contact->pos, 0x24, 0, 0x8000, actor->f01, (u8 *)&contact->grp[2], (s8)actor->f73 | 0x04080000, 0, 0);
        }
        if ((u8)actor->fA6 & 1 || (contact->flags & 1)) {
            flags = contact->flags;
            contact->flags = flags & 0xFD;
            if (flags & 1) {
                if (D_800A395F == 0) {
                    Camera_set_shake_from_distance(0xF, 0x7D0, 0x1388, (s16 *)&actor->pos);
                }
            } else {
                Sound_queue_command_at(0x1B0, &actor->pos);
                Camera_set_shake_from_distance(0xF, 0x7D0, 0x1388, (s16 *)&actor->pos);
            }
            contact->flags |= 1;
        }
        if ((u8)actor->fA6 & 4) {
            contact->flags = (contact->flags & 0xFE) | 2;
        }
    } else {
        Actor_anim_step_pose(actor);
        Actor_pose_build_yaw((u8 *)actor);
    }
    if (actor->f00 & 2) {
        Shadow_queue_actor((u8 *)actor, 0x12C, 0x200, 1);
    }
    contact->grp[0].f0 = 0;
    contact->grp[1].f0 = 0;
    contact->grp[2].f0 = 0;
    contact->grp[3].f0 = 0;
}

/* Calls Pool_defer_class20_free(rec). */
void St19_defer_record_3C0_free_5E10(u8 *rec) {
    Pool_defer_class20_free(rec);
}


/* Only when the player's pos.y >= the halfword at +0x16 of Nearobj_lookup_id(f0C) and
 * Bearing_in_opposed_windows_vec(&+0x1C, f56, 0x400, &pl->fix, pl->rot.y, 0x800) is nonzero: k = 7 (4 when (s8)f366
 * is 0); turns the halfword at 0x350 + 2 * (s8)f366 toward f180[k] with Bearing_step_yaw (step 0xC)
 * when the halfword at 0x358 + 2 * (s8)f366 is > 0; then when (s8)f364 is 0: byte 0x365 += 1 if
 * that 0x358 halfword is <= 0, else (when (u32)f80 <= 0x7FFFFF) sets words 0x2F4..0x2FC from
 * f180[k] << 16 and does byte 0x365 += 1 if Bearing_in_opposed_windows_vec on them is nonzero; when (s8)f364 is not
 * 0 it is decremented. */
void St19_aim_muzzle_at_player(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    St19MuzzleWork *sub = &((St19MuzzleRec *)r)->muzzle;
    s32 k;
    s32 ang;

    if (pl->pos.y >= ((StgRec *)Nearobj_lookup_id(r->f0C))->pos.y
        && Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)r)->fix, r->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x800) != 0) {
        k = 7;
        if (*(s8 *)&r->f366 == 0) {
            k = 4;
        }
        if (sub->shot_counts[*(s8 *)&r->f366] > 0) {
            /* in an s32 local: passed straight to the s16 parameter the operands are narrowed to lhu loads */
            ang = (r->f56 + sub->muzzle_angles[*(s8 *)&r->f366]) & 0xFFF;
            sub->muzzle_angles[*(s8 *)&r->f366] = (sub->muzzle_angles[*(s8 *)&r->f366] + Bearing_step_yaw(&r->f180[k], (SVECTOR *)&pl->pos, ang, 0xC)) & 0xFFF;
        }
        if (*(s8 *)&r->f364 == 0) {
            if (sub->shot_counts[*(s8 *)&r->f366] <= 0) {
                ((St19MuzzleRec *)r)->muzzle.fire_step += 1;
            } else if ((u32)r->f80 <= 0x7FFFFFU) {
                ((St19MuzzleRec *)r)->muzzle.motion.vx = (u32)(s32)r->f180[k].vx << 16;
                ((St19MuzzleRec *)r)->muzzle.motion.vy = (u32)(s32)r->f180[k].vy << 16;
                ((St19MuzzleRec *)r)->muzzle.motion.vz = (u32)(s32)r->f180[k].vz << 16;
                if (Bearing_in_opposed_windows_vec(&((St19MuzzleRec *)r)->muzzle.motion, (r->f56 + sub->muzzle_angles[*(s8 *)&r->f366]) & 0xFFF, 0x10, (VECTOR *)&pl->fix, pl->rot.y, 0x800) != 0) {
                    ((St19MuzzleRec *)r)->muzzle.fire_step += 1;
                }
            }
        } else {
            *(s8 *)&r->f364 -= 1;
        }
    }
}

void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
s32 Math_distance_3s16_rec(u8 *, u8 *);

/* The muzzle piece uses the motion prefix in the allocator's 0x10C-byte slot. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 f10;
    StgPosArr pos;
    StgPos32Arr fix;
} St19MuzzlePiece;

PS1_LAYOUT(St19MuzzlePiece, 0x2C);
STATIC_ASSERT(STG_OFF(St19MuzzlePiece, pos) == 0x14, st19_muzzle_piece_pos_off);
STATIC_ASSERT(STG_OFF(St19MuzzlePiece, fix) == 0x1C, st19_muzzle_piece_fix_off);

/* Kind 0x41 fires from the selected muzzle while its shot count is positive. Reads the
 * actor's points and the player position; spawns a moving piece and an effect,
 * then advances the shot selector. If allocation fails, the effect still reads
 * the original low-RAM position through effect_origin. */
/* FAKEMATCH(D12, edited body): identical arms copy the player coordinates and aim the piece for either muzzle side (F2 ruling, 2026-11-18). */
void St19_fire_muzzle(StgRec *actor) {
    St19MuzzleWork *muzzle = &((St19MuzzleRec *)actor)->muzzle;
    PL_WORK *player = (PL_WORK *)Player_work;
    St19MuzzlePiece *piece;
    St19MuzzlePiece *effect_origin;
    StgFx *effect;
    s32 muzzle_index;
    s32 remaining;
    s32 muzzle_angle;

    /* NEEDED: separate selector reads, 22 lines, 552 vs 540 B when cached. */
    if (((St19MuzzleRec *)actor)->muzzle.side == 0) {
        remaining = ((St19MuzzleRec *)actor)->muzzle.shot_counts[0];
    } else if (((St19MuzzleRec *)actor)->muzzle.side == 1) {
        remaining = ((St19MuzzleRec *)actor)->muzzle.shot_counts[1];
    } else {
        return;
    }
    if (remaining <= 0) {
        ((St19MuzzleRec *)actor)->muzzle.fire_delay = 0x14;
        ((St19MuzzleRec *)actor)->muzzle.fire_step = 0;
        ((St19MuzzleRec *)actor)->muzzle.side ^= 1;
        return;
    }
    muzzle_index = 4;
    if (muzzle->side != 0) {
        muzzle_index = 7;
    }
    piece = (St19MuzzlePiece *)Pool_take_class60_actor();
    if (piece != NULL) {
        Sound_queue_command_at(0x1B1, &actor->pos);
        piece->f00 = 3;
        piece->f02 = 1;
        piece->f04 = 0;
        piece->f0F = 1;
        piece->pos.point.x = actor->f180[muzzle_index].vx;
        piece->pos.point.y = actor->f180[muzzle_index].vy - 0x20;
        piece->pos.point.z = actor->f180[muzzle_index].vz;
        piece->fix.point.x = (u32)(s32)piece->pos.point.x << 16;
        piece->fix.point.y = (u32)(s32)piece->pos.point.y << 16;
        piece->fix.point.z = (u32)(s32)piece->pos.point.z << 16;
        /* The selector is reloaded here (lb); it is 0 or 1 (checked above, the calls between do not write it): the angle halfword
         * is at +0x350 for muzzle 0 and +0x352 for muzzle 1 (lh). */
        muzzle_angle = muzzle->muzzle_angles[muzzle->side];
        Position_add_rotated_offset(piece->pos.values, piece->fix.values, (actor->f56 + muzzle_angle) & 0xFFF, 0x770, 0, 0); /* PS1-layout: three halfwords from 0x14, three words from 0x1C */
        Math_distance_3s16_rec((u8 *)&player->pos, (u8 *)&actor->f180[muzzle_index]);
        if (muzzle->side == 0) {
            player->fC4.x = player->pos.x;
            player->fC4.y = player->pos.y;
            player->fC4.z = player->pos.z;
            Effect_set_velocity_toward_point((u8 *)piece, &player->fC4, 0x62);
        } else {
            player->fC4.x = player->pos.x;
            player->fC4.y = player->pos.y;
            player->fC4.z = player->pos.z;
            Effect_set_velocity_toward_point((u8 *)piece, &player->fC4, 0x62);
        }
    }
    effect_origin = PS1_LOW_IF_NULL(St19MuzzlePiece, piece); /* the original reads the position through the piece address even when it is 0 */
    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        effect->flag = 3;
        effect->kind = 0xF;
        effect->f3 = 3;
        effect->f0C = 1;
        effect->f1C = effect_origin->pos.point.x;
        effect->f1E = effect_origin->pos.point.y;
        effect->f20 = effect_origin->pos.point.z;
    }
    muzzle->fire_delay = 0x14;
    muzzle->fire_step = 0;
    muzzle->side ^= 1;
    if (muzzle->shot_counts[0] <= 0 && muzzle->shot_counts[1] <= 0) {
        muzzle->side = -1;
    }
}

typedef struct {
    u8 pad00[0x0C];
    VECTOR motion;
    u8 pad1C[8];
    SVECTOR bounds;
    u8 pad2C[0x4F];
    u8 flags;
    u8 pad7C[3];
    u8 direction;
    u8 timer;
    u8 mode;
} St19DirectionWork;
PS1_LAYOUT(St19DirectionWork, 0x84);

/* The kind St19_choose_direction runs on: like StgProbeRec it holds a copy of its position at +0xC4, which
 * St19_choose_direction writes just before its probe call, and its direction work sits at +0x2E8 (m7-matchsweep3 measured
 * this view: no instruction changes). */
typedef struct St19DirKindRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;                 /* 0x0F */
    STG_REC_010
    StgPos probe;           /* 0xC4, a copy of pos */
    STG_REC_0CC
    STG_REC_180_GENERIC
    StgSaved06 f2C8;        /* 0x2C8 */
    u8 pad2E0[0x8];
    St19DirectionWork dir;  /* 0x2E8 */
} St19DirKindRec;
PS1_LAYOUT(St19DirKindRec, 0x36C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St19DirKindRec, probe) == 0xC4, st19dirkindrec_off_probe);
STATIC_ASSERT(STG_OFF(St19DirKindRec, dir) == 0x2E8, st19dirkindrec_off_dir);
#endif
extern u8 St19_direction_choices[];

/* Chooses the next st19 direction when the work flags contain mask 0x04. A bearing to the player
 * selects a row entry. A closed entry runs the direction probe. If entry[hit & 1] is closed,
 * the probe result selects entry[2 + bit4]. An open entry[hit & 1] forces the fallback search.
 * If the choice is still 0xFF, the search takes the first open entry in the row.
 * Stores the selected_direction (0xFF when all entries are closed), timer 12 and mode 8 in the direction work,
 * sets f44 to 0x7C and state f09 to 5, and clears work flag mask 0x01. Caller not traced. */
void St19_choose_direction(StgRec *rec) {
    St19DirectionWork *work = &((St19DirKindRec *)rec)->dir;
    s32 direction = 0;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 angle, yaw, hit;
    u8 first; /* NEEDED: widening the table byte gives 28 differing lines, 616 -> 612 B. */
    s16 selected_direction; /* NEEDED: widening gives 40 differing lines, 616 -> 608 B; values are table bytes or 0xFF. */

    if (!(work->flags & 4))
        return;
    /* NEEDED: caching rec->pos / pl->pos changes 37 / 38 lines (616 -> 648 / 656 B);
     * both copies below must follow the opaque bearing call. */
    angle = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos);
    /* NEEDED: removing the signed yaw truncation changes 16 lines, 616 -> 612 B. */
    yaw = (s16)angle;
    if (((yaw - 0x600) & 0xFFF) < 0x400)
        direction = ((yaw + 0x800) & 0xFFF) | 0x20000;
    else if (((yaw - 0x200) & 0xFFF) < 0x400)
        direction = ((yaw - 0x400) & 0xFFF) | 0x10000;
    else if (((yaw + 0x200) & 0xFFF) < 0x400)
        direction = (angle & 0xFFF) | 0x30000;
    else if (((yaw + 0x600) & 0xFFF) < 0x400)
        direction = (yaw + 0x400) & 0xFFF;
    first = St19_direction_choices[work->direction * 4 + (direction >> 16)];
    if (first == 0xFF) {
        work->bounds.vx = 2;
        work->bounds.vy = 9;
        work->bounds.vz = 2;
        ((St19DirKindRec *)rec)->probe = rec->pos;
        pl->fC4 = pl->pos;
        hit = Actor_probe_player_direction((u8 *)rec, (u8 *)pl, &work->bounds, &work->motion, 0x800);
        if (St19_direction_choices[work->direction * 4 + (hit & 1)] == 0xFF)
            selected_direction = St19_direction_choices[work->direction * 4 + 2 + (((u32)hit & 0x10) >> 4)];
        else
            selected_direction = 0xFF;
    } else {
        selected_direction = first;
    }
    rec->vel_x = 0x7C;
    work->timer = 0xC;
    work->mode = 8;
    if (selected_direction == 0xFF) {
        /* NEEDED: a hit ends the search by setting the reused selector to 4 (12 lines, 616/616 B). */
        direction = 0;
        do {
            selected_direction = St19_direction_choices[work->direction * 4 + direction];
            direction++;
            if (selected_direction != 0xFF)
                direction = 4;
        } while ((u32)direction < 4);
    }
    work->direction = selected_direction;
    rec->f09 = 5;
    work->flags &= 0xFE;
}

extern u8 D_800B5558[];

/* A state handler of this overlay's object table (the sibling of St19_respawn_breakaway_pieces): when the signed byte fA7 is -1 it sets the animation number fAC to 1 (Actor_anim_select_no_yaw_pose starts it, entry 0), fAD
 * to 0xFF, moves byte +9 on by one and plays sound 0x1B2 at the record's position. Then for each of two of its f180 vectors (the third vector of each group of three, y lowered by 0x50) it
 * allocates a record from the 0x10C-byte pool (Pool_take_class60_actor): type 5, flag 1, byte +2 = 0, address D_800B5558 in fB8, positioned at that vector, moved by Position_add_rotated_offset
 * using heading obj->f56 and movement arguments (0xA30, 0, +-0xB0), and given a random rotation (x 0..-0x3FF, y 0..0xFFF) in its matrix at +0x8C, scaled to 0x200 on every axis. A short effect record from the
 * other pool (Pool_take_small_effect, kind 3) is placed at the same spot. `scratch` is the group at +0x2E8 used as working storage for the SVECTOR at +0x30C and the VECTOR at +0x2F4. The object is not known, so the
 * function keeps its address name. */
void St19_spawn_breakaway_pieces(StgRec *obj) {
    StgRec *piece;
    StgFx *effect;
    s8 i; /* narrow like the original's byte counter (sll/sra 24 on every use) */
    St19MuzzleWork *scratch = &((St19MuzzleRec *)obj)->muzzle;

    if (obj->fA7 == -1) {
        obj->prev_anim_id = 0xFF;
        obj->anim_id = 1;
        obj->f09 = obj->f09 + 1;
        Actor_anim_select_no_yaw_pose((u8 *)obj, 1, 0);
        Sound_queue_command_at(0x1B2, &obj->pos);
        for (i = 0; i < 2; i++) {
            piece = (StgRec *)Pool_take_class60_actor();
            if (piece != NULL) {
                piece->f03 = 5;
                piece->f00 = 1;
                piece->f02 = 0;
                piece->fB8 = PS1_A(D_800B5558);
                piece->pos.x = obj->f180[i * 3 + 2].vx;
                piece->pos.y = obj->f180[i * 3 + 2].vy - 0x50;
                piece->pos.z = obj->f180[i * 3 + 2].vz;
                ((StgMove *)piece)->fix.x = (u32)(s32)piece->pos.x << 16;
                ((StgMove *)piece)->fix.y = (u32)(s32)piece->pos.y << 16;
                ((StgMove *)piece)->fix.z = (u32)(s32)piece->pos.z << 16;
                if (i == 0) { /* the call is repeated in both arms: the last argument is a constant in each */
                    Position_add_rotated_offset((s16 *)&piece->pos, (s32 *)&((StgMove *)piece)->fix, obj->f56 & 0xFFF, 0xA30, 0, 0xB0);
                } else {
                    Position_add_rotated_offset((s16 *)&piece->pos, (s32 *)&((StgMove *)piece)->fix, obj->f56 & 0xFFF, 0xA30, 0, -0xB0);
                }
                scratch->bounds.vz = 0;
                scratch->bounds.vx = -(rand() & 0x3FF);
                scratch->bounds.vy = rand() & 0xFFF;
                RotMatrixYXZ(&scratch->bounds, (MATRIX *)((u8 *)piece + 0x8C) /* PS1-layout */);
                scratch->motion.vz = 0x200;
                scratch->motion.vy = 0x200;
                scratch->motion.vx = 0x200;
                ScaleMatrix((MATRIX *)((u8 *)piece + 0x8C) /* PS1-layout */, &scratch->motion);
            }
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->flag = 3;
                effect->kind = 0xF;
                effect->f3 = 3;
                effect->f0C = 1;
                effect->f1C = piece->pos.x;
                effect->f1E = piece->pos.y;
                effect->f20 = piece->pos.z;
            }
        }
    }
}

extern u8 St19_waypoint_x[];
extern u8 St19_waypoint_z[];

/* Only when mask 0x02 of the byte at +0x363 is set: Actor_move_by_heading(rec, f44, 0, 0), f30C and f310
 * from St19_waypoint_x and St19_waypoint_z at index (byte 0x367) * 4, f30E = pos.y; when mask 0x08 of byte
 * 0x363 is set f344 = Math_distance_3s16_rec(&+0x14, &+0x30C) and the mask is cleared; saves f344 in the
 * word at +0x348, recomputes f344 with Math_distance_3s16_rec, and when the old value minus the new is
 * negative sets pos.x and pos.z from the table entries and f09 += 1. */
void St19_walk_and_snap_to_waypoint(StgRec *r) {
    s32 val;
    u32 tx;
    u32 tz;
    u32 n;
    u32 tw;

    if (((St19MuzzleRec *)r)->muzzle.flags & 2) {
        Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
        r->f30C = *(u16 *)(St19_waypoint_x + (((St19MuzzleRec *)r)->muzzle.waypoint_index << 2));
        tz = *(u16 *)(St19_waypoint_z + (((St19MuzzleRec *)r)->muzzle.waypoint_index << 2));
        r->f30E = ((StgMove *)r)->pos.y;
        r->f310 = tz;
        if (((St19MuzzleRec *)r)->muzzle.flags & 8) {
            r->f344 = Math_distance_3s16_rec((u8 *)&r->pos, (u8 *)&((St19MuzzleRec *)r)->muzzle.bounds);
            ((St19MuzzleRec *)r)->muzzle.flags = ((St19MuzzleRec *)r)->muzzle.flags & 0xF7;
        }
        *(s32 *)((u8 *)r + 0x348) = r->f344; /* PS1-layout: word +0x348 */
        val = Math_distance_3s16_rec((u8 *)&r->pos, (u8 *)&((St19MuzzleRec *)r)->muzzle.bounds);
        r->f344 = val;
        if ((*(s32 *)((u8 *)r + 0x348) - val) < 0) { /* PS1-layout: word +0x348 */
            tx = *(u16 *)(St19_waypoint_x + (((St19MuzzleRec *)r)->muzzle.waypoint_index << 2));
            ((StgMove *)r)->pos.x = tx;
            n = r->f09;
            tw = *(u16 *)(St19_waypoint_z + (((St19MuzzleRec *)r)->muzzle.waypoint_index << 2));
            r->f09 = n + 1;
            ((StgMove *)r)->pos.z = tw;
        }
    }
}

/* When mask 0x10 of fA6 is set: fAC = 5, Actor_anim_select_no_yaw_pose(rec, 5, 0), f09 += 1. Separately, when mask
 * 0x20 of fA6 is set: fAC = 4, Actor_anim_select_no_yaw_pose(rec, 4, 0), f09 += 1. */
void St19_start_clip_05_or_04_on_fA6_bits(StgRec *r) {
    if (r->fA6 & 0x10) {
        r->anim_id = 5;
        Actor_anim_select_no_yaw_pose((u8 *)r, 5, 0);
        r->f09 += 1;
    }
    if ((u8) r->fA6 & 0x20) {
        r->anim_id = 4;
        Actor_anim_select_no_yaw_pose((u8 *)r, 4, 0);
        r->f09 += 1;
    }
}

/* Only when mask 0x04 of the byte at +0x363 is set: f30C, f310 from St19_waypoint_x and St19_waypoint_z at
 * index (byte 0x367) * 4, f30E = pos.y, turn = Bearing_step_yaw(&pos, &+0x30C, f56, byte 0x368), f56
 * = (f56 + turn) & 0xFFF unless mask 0x10 of byte 0x363; when the s16 turn is nonzero and fAC !=
 * fAD sets both to 2 (turn > 0) or 3 and calls Actor_anim_select_no_yaw_pose(rec, fAC, 0); sets byte 0xD of
 * Nearobj_lookup_id(f0C) to 4 when mask 0x08 of fA6; steps the digit bytes at +0x369 and +0x368 (+= 8,
 * / 10 + 0xC, % 10); then on fA7 == -1 either (turn 0) f09 += 1 and byte 0x363 = (b | 8) & 0xEF,
 * or (turn nonzero) clears mask 0x10 of byte 0x363, calls Actor_anim_select_no_yaw_pose and resets the two digit
 * bytes (and returns). With turn nonzero and fA7 not -1, mask 0x40 of fA6 resets them and sets
 * mask 0x10. */
void St19_step_turn_to_waypoint(StgRec *r) {
    St19MuzzleWork *sub = &((St19MuzzleRec *)r)->muzzle; /* st19's sub-record; its base is kept in a register for the match */
    s32 turn;
    s16 turn16; /* narrow copy of the turn: the original tests the halfword, not the word, after the call (needed for the match) */
    u8 cnt;
    u32 flags;
    u32 tz; /* the 0x310 value is read before the 0x30E store (needed for the match) */

    if (((St19MuzzleRec *)r)->muzzle.flags & 4) {
        r->f30C = *(u16 *)(St19_waypoint_x + ((u32)((St19MuzzleRec *)r)->muzzle.waypoint_index << 2));
        tz = *(u16 *)(St19_waypoint_z + ((u32)((St19MuzzleRec *)r)->muzzle.waypoint_index << 2));
        r->f30E = ((StgMove *)r)->pos.y;
        r->f310 = tz;
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, &((St19MuzzleRec *)r)->muzzle.bounds, r->f56, ((St19MuzzleRec *)r)->muzzle.direction);
        turn16 = turn;
        if (!(((St19MuzzleRec *)r)->muzzle.flags & 0x10)) {
            r->f56 = ((u16)r->f56 + turn) & 0xFFF;
        }
        if ((turn16 != 0) && ((u8)r->anim_id != r->prev_anim_id)) {
            if (turn16 > 0) { /* both stores repeated in each arm: a shared value compiles differently */
                r->anim_id = 2;
                r->prev_anim_id = 2;
            } else {
                r->anim_id = 3;
                r->prev_anim_id = 3;
            }
            Actor_anim_select_no_yaw_pose((u8 *)r, (u8)r->anim_id, 0);
        }
        if ((u8)r->fA6 & 8) {
            ((StgRec *)Nearobj_lookup_id(r->f0C))->f0D = 4;
        }
        cnt = sub->direction_timer + 8;
        sub->direction_timer = cnt;
        sub->direction = cnt / 10 + 0xC;
        sub->direction_timer = sub->direction_timer % 10;
        if (turn16 == 0) {
            if (r->fA7 == -1) { /* kept as written (formlint: reread `r->fA7` x2 cached in a new local of the field's own type gives 11 differing lines, size 556 -> 564 B) */
                r->f09 = r->f09 + 1;
                sub->flags = (sub->flags | 8) & 0xEF;
            }
        } else {
            if (r->fA7 == -1) {
                sub->flags = sub->flags & 0xEF;
                Actor_anim_select_no_yaw_pose((u8 *)r, (u8)r->anim_id, 0);
                sub->direction = 0xC;
                sub->direction_timer = 8;
                return;
            }
            if ((u8)r->fA6 & 0x40) {
                sub->direction = 0xC;
                flags = sub->flags;
                sub->direction_timer = 8;
                sub->flags = flags | 0x10;
            }
        }
    }
}

/* When fA7 == -1: f09 = 1 if f09 is 6, otherwise f09 += 1. */
void St19_wrap_state_6_to_1_when_fA7_minus_1(StgRec *r) {
    u8 cur;

    if (r->fA7 == -1) {
        cur = r->f09;
        if ((cur & 0xFF) == 6) {
            r->f09 = 1;
        } else {
            r->f09 = cur + 1;
        }
    }
}

/* When fA7 == -1: f09 = 0. */
void St19_back_to_choose_direction_when_fA7_minus_1(StgRec *r) {
    if (r->fA7 == -1) {
        r->f09 = 0;
    }
}

/* Only when fA7 == -1: f09 = 0; when f35C is 0: Sound_queue_command_at(0x1B2, &pos) and twice (i = 0, 1)
 * fills a record from Pool_take_class60_actor() when non-NULL (pos from f180[i * 3 + 2] with y - 0x50, fix
 * from it << 16, Position_add_rotated_offset with +0xB0 or -0xB0, a random rotation matrix via rand() and
 * RotMatrixYXZ, ScaleMatrix by 0x200) and a record from Pool_take_small_effect() when non-NULL (kind 3, f2
 * = 0xF, f3 = 3, f0C = 1, f1C, f1E, f20 from the first record's pos, read even when it is NULL),
 * then the halfword at +0x35C = 0xB4 and return; otherwise f35C -= 1. */
void St19_respawn_breakaway_pieces(StgRec *r) {
    StgRec *e;
    StgFx *fx;
    s8 i; /* narrow like the original's byte counter (sll/sra 24 on every use) */
    St19MuzzleWork *sub = &((St19MuzzleRec *)r)->muzzle;

    if (r->fA7 == -1) {
        r->f09 = 0;
        if (r->f35C == 0) {
            Sound_queue_command_at(0x1B2, &r->pos);
            for (i = 0; i < 2; i++) {
                e = (StgRec *)Pool_take_class60_actor();
                if (e != NULL) {
                    e->f03 = 5;
                    e->f00 = 1;
                    e->f02 = 0;
                    e->fB8 = PS1_A(D_800B5558);
                    e->pos.x = r->f180[i * 3 + 2].vx;
                    e->pos.y = r->f180[i * 3 + 2].vy - 0x50;
                    e->pos.z = r->f180[i * 3 + 2].vz;
                    ((StgMove *)e)->fix.x = (u32)(s32)e->pos.x << 16;
                    ((StgMove *)e)->fix.y = (u32)(s32)e->pos.y << 16;
                    ((StgMove *)e)->fix.z = (u32)(s32)e->pos.z << 16;
                    if (i == 0) { /* the call is repeated in both arms: the last argument is a constant in each */
                        Position_add_rotated_offset((s16 *)&e->pos, (s32 *)&((StgMove *)e)->fix, r->f56 & 0xFFF, 0xA30, 0, 0xB0);
                    } else {
                        Position_add_rotated_offset((s16 *)&e->pos, (s32 *)&((StgMove *)e)->fix, r->f56 & 0xFFF, 0xA30, 0, -0xB0);
                    }
                    sub->bounds.vz = 0;
                    sub->bounds.vx = -(rand() & 0x3FF);
                    sub->bounds.vy = rand() & 0xFFF;
                    RotMatrixYXZ(&sub->bounds, (MATRIX *)((u8 *)e + 0x8C) /* PS1-layout */);
                    sub->motion.vz = 0x200;
                    sub->motion.vy = 0x200;
                    sub->motion.vx = 0x200;
                    ScaleMatrix((MATRIX *)((u8 *)e + 0x8C) /* PS1-layout */, &sub->motion);
                }
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 3;
                    fx->kind = 0xF;
                    fx->f3 = 3;
                    fx->f0C = 1;
                    fx->f1C = e->pos.x;
                    fx->f1E = e->pos.y;
                    fx->f20 = e->pos.z;
                }
            }
            sub->respawn_ticks = 0xB4;
            return;
        }
        r->f35C = r->f35C - 1;
    }
}

extern u8 St19_marker_emitter_f0E;
extern u8 St19_marker_emitter_f0F;
extern s16 St19_marker_emitter_warmup_steps;
extern u32 St19_marker_emitter_word_28;
/* Stg_particle_emitter_spawn_warmed has six parameters (awards_and_effects.c), but St19_apply_body_and_part_damage passes five: the sixth, `flag`, is the unwritten outgoing-argument word at the caller's sp+0x14, old stack content
 * with no constant value. The PS1 build calls it through a five-parameter type to get that code; the PC build makes the typed six-argument call with flag 0 (PC_HOOK(marker_make),
 * the native residue policy: not a proven PS1 value). */
typedef u8 *MakeMarkerFn5(u16 *, u8, u8, s16, u32);

/* The sub-record at +0x2E8 of the stage record: the two row objects, a third object and the per-row timers and counters. */
typedef struct {
    u32 slot[2];  /* +0x00 (0x2E8): an object per row */
    u32 obj;      /* +0x08 (0x2F0) */
    u8 pad0C[0x28];
    struct {
        u32 timer; /* +0x34 + 8 * i: low 24 bits */
        u32 pad;
    } row[2];
    u8 pad44[0x2C];
    s16 hp[2];    /* +0x70 */
} StgSub2E8;
PS1_LAYOUT(StgSub2E8, 0x74);

/* The damage step of a stage object with a body and two parts (rows 0 and 1 of the sub-record). The damage taken this frame is the low 24 bits of f314: it lowers the body's
 * hit points f6E, and while they stay non-negative the eight vectors' brightness is set to 0x7FFF, the owner object's byte +0xE is set and effect 0xA0 is played at the position. Once
 * f6E is negative the object goes to state 3 (animation 6, the owner told too) and makes (Stg_particle_emitter_spawn_warmed) or moves a marker object at the first vector f180[0]. Each row does the
 * same with its own timer and halfword: while the halfword is non-negative the timer lowers it; once negative the row makes a marker object at its vector f180[3 * row + 4] and
 * a kind-5 pool object (Pool_take_small_effect) 0x20 above it, or moves the marker there. Stg_particle_emitter_spawn_warmed is called with five arguments although it takes six (see its declaration; the PC build passes flag 0 through a hook). */
void St19_apply_body_and_part_damage(StgRec *r) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)r + 0x2E8); /* PS1-layout */
    StgRec *owner;
    StgFx *fx;
    s32 dmg;
    u8 row; /* asm: `andi v0,s5,0xff` narrows the counter (s5) that an addiu steps */
    s32 base;
    s32 slot;

    dmg = r->f314 & 0xFFFFFF;
    if (dmg != 0) {
        owner = (StgRec *)Nearobj_lookup_id(r->f0C);
        r->f6E = r->f6E - dmg;
        if (r->f6E < 0) {
            goto body;
        }
        for (row = 0; row < 8; row++) {
            r->f180[row].pad = 0x7FFF;
        }
        owner->f0E = 1;
        Sound_queue_command_at(0xA0, &r->pos);
    }
    if (r->f6E < 0) {
body:
        if (r->f08 != 3) {
            owner = (StgRec *)Nearobj_lookup_id(r->f0C);
            r->f08 = 3;
            r->f09 = 0;
            r->state = 0;
            owner->f08 = 3;
            owner->f09 = 0;
            owner->state = 0;
            r->anim_id = 6;
            Actor_anim_select_no_yaw_pose((u8 *)r, 6, 0);
        }
        if (sub->obj == 0) { /* NEEDED: `sub->obj` is read again at each of its 4 uses, as the original does: a local for it changes 10 differing lines, size 844 -> 840 B */
#ifdef VERSION_PC
            sub->obj = PS1_A(PC_HOOK(marker_make, &r->f180[0], St19_marker_emitter_f0E, St19_marker_emitter_f0F, St19_marker_emitter_warmup_steps, St19_marker_emitter_word_28));
#else
            sub->obj = PS1_A(((MakeMarkerFn5 *)Stg_particle_emitter_spawn_warmed)((u16 *)&r->f180[0], St19_marker_emitter_f0E, St19_marker_emitter_f0F, St19_marker_emitter_warmup_steps, St19_marker_emitter_word_28));
#endif
        } else {
            fx = PS1_P(StgFx, sub->obj);
            fx->f1C = r->f180[0].vx;
            PS1_P(StgFx, sub->obj)->f1E = r->f180[0].vy;
            PS1_P(StgFx, sub->obj)->f20 = r->f180[0].vz;
        }
    }
    for (row = 0; row < 2; row++) {
        dmg = sub->row[row].timer & 0xFFFFFF;
        if (dmg != 0) {
            if (sub->hp[row] >= 0) {
                Sound_queue_command_at(0xA0, (StgPos *)&r->f180[row * 2 + 4]);
                sub->hp[row] = sub->hp[row] - dmg;
                r->f180[row * 3 + 4].pad = 0x7FFF;
            }
        }
        if (sub->hp[row] < 0) {
            if (sub->slot[row] == 0) {
                base = row * 3;
#ifdef VERSION_PC
                sub->slot[row] = PS1_A(PC_HOOK(marker_make, &r->f180[base + 4], St19_marker_emitter_f0E, St19_marker_emitter_f0F, St19_marker_emitter_warmup_steps, St19_marker_emitter_word_28));
#else
                sub->slot[row] = PS1_A(((MakeMarkerFn5 *)Stg_particle_emitter_spawn_warmed)((u16 *)&r->f180[base + 4], St19_marker_emitter_f0E, St19_marker_emitter_f0F, St19_marker_emitter_warmup_steps, St19_marker_emitter_word_28));
#endif
                slot = base + 4;
                *((s8 *)r - (-(slot * 4)) + 0xFB) = -1; /* PS1-layout: byte +0xF of the 12-byte entry j + 1 at 0xFC; the negated index gives the operand order of the addu (permuter) */
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x40;
                    fx->f0D = 1;
                    fx->pos.x = r->f180[slot].vx;
                    fx->pos.y = r->f180[slot].vy - 0x20;
                    fx->pos.z = r->f180[slot].vz;
                }
            } else {
                PS1_P(StgFx, sub->slot[row])->f1C = r->f180[row * 3 + 4].vx;
                PS1_P(StgFx, sub->slot[row])->f1E = r->f180[row * 3 + 4].vy - 0x20;
                PS1_P(StgFx, sub->slot[row])->f20 = r->f180[row * 3 + 4].vz;
            }
        }
    }
}

void Stage_idx_damage_hit_mask(s32 a, s32 b);
s32 Stage_idx_hit_mask_hp(s32);
s32 Contact_probe_actor(u8 *);

/* Calls Contact_probe_actor(rec); when the result is nonzero calls Stage_idx_hit_mask_hp with the record and
 * Stage_idx_damage_hit_mask(result, 0x8000). */
void St19_damage_probed_hit_8000(StgMove *rec) {
    s32 hit;

    hit = Contact_probe_actor((u8 *)rec);
    if (hit != 0) {
        Stage_idx_hit_mask_hp(PS1_A(rec)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(hit, 0x8000);
    }
}

extern u32 St19_eight_point_pose_phases[];

/* Calls St19_apply_body_and_part_damage, St19_eight_point_pose_phases[f09], Actor_anim_step_pose and Actor_pose_build_yaw, then clears f314 and the
 * words at +0x31C, +0x324 and +0x32C. */
void St19_step_eight_point_actor_state_and_pose(u8 *h) {
    StgRec *r = (StgRec *)h;

    St19_apply_body_and_part_damage(r);
    PS1_FN(StgFn, St19_eight_point_pose_phases[r->f09])(r);
    Actor_anim_step_pose(r);
    Actor_pose_build_yaw(h);
    r->f314 = 0;
    STG_SET_HALF_PAIR(r->f31C, r->f31E, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vz, r->f320.pad, 0, 0);
    STG_SET_HALF_PAIR(r->f32C, r->f32E, 0, 0);
}

/* fAC = 6, Actor_anim_select_no_yaw_pose(rec, 6, 0), f09 += 1, Sound_queue_command_at(0x1B4, &pos). */
void St19_start_clip_06_with_sound_1B4(StgRec *r) {
    r->anim_id = 6;
    Actor_anim_select_no_yaw_pose((u8 *)r, 6, 0);
    r->f09 = r->f09 + 1;
    Sound_queue_command_at(0x1B4, &r->pos);
}

/* When mask 0x01 of fA6 is set: f44 = 0x4C and f09 += 1. */
void St19_eight_point_state_01_wait_fA6_bit_0(StgRec *r) {
    if (r->fA6 & 1) {
        r->vel_x = 0x4C;
        r->f09 = r->f09 + 1;
    }
}

void Hud_row_remove_object(void *);

/* When fA7 is not -1: f44 = 0x6C if mask 0x02 of fA6, then Position_add_rotated_offset(&+0x14, &+0x1C, (f56 +
 * 0x800) & 0xFFF, f44, 0, 0) and return; otherwise (fA7 == -1) f09 += 1, Hud_row_remove_object(rec) and
 * f35E = 0x78. */
void St19_step_move_reverse_heading(StgRec *r) {
    if (r->fA7 != -1) {
        if ((u8) r->fA6 & 2) {
            r->vel_x = 0x6C;
        }
        /* PS1-layout: the s16 position at r + 0x14 and the s32 one at r + 0x1C */
        Position_add_rotated_offset((s16 *)((u8 *)r + 0x14), (s32 *)((u8 *)r + 0x1C), (r->f56 + 0x800) & 0xFFF, r->vel_x, 0, 0);
        return;
    }
    r->f09 = r->f09 + 1;
    Hud_row_remove_object((u8 *)r);
    r->f35E = 0x78;
}

/* The point-effect work area of the record at +0x2E8: the copied row offset (+0x30C), the countdown (+0x35E), the
 * selector halfword (+0x360, its low byte & 7 picks the row) and the sound-played byte (+0x36A). */
typedef struct {
    u8 before_offset[0x24];
    StgPos offset;
    u8 before_countdown[0x76 - 0x2C];
    s16 countdown;
    s16 selector;
    u8 before_sound[8];
    u8 sound_played;
} PointEffectWork;
PS1_LAYOUT(PointEffectWork, 0x84);
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    u8 reserved2C8[0x20];
    PointEffectWork effect;
} St19PointEffectRecord;
PS1_LAYOUT(St19PointEffectRecord, 0x36C);
/* D_80117B84: eight 10-byte rows, the f180 point slot and the offset copied to the work area. */
typedef struct {
    u8 slot, pad;
    StgPos offset;
} PointEffectRow;
PS1_LAYOUT(PointEffectRow, 10);
extern PointEffectRow D_80117B84[8];
s32 Player_disable_hits_if_alive(void);

/* Runs only when fA7 is -1: plays sound 0x1B5 once (sound_played), then while the countdown runs spawns kind 5 effects
 * (Pool_take_small_effect) every 4th tick at the f180 point of row selector & 7 of D_80117B84 plus that row's offset. When it ends,
 * Player_disable_hits_if_alive decides: either Sce_flag_set(0x52), sound 0xA4 and f09 advances, or the countdown restarts.
 * The asm never loads or stores a byte for position_row. Functest st19_St19_step_point_fx_then_flag retained (selectors 0 and 7,
 * point slots 0, 10, 11, 255, a failed allocation, the end transition). */
/* FAKEMATCH(narrow-latch): register-only u8 position_row copy of the selector byte & 7, range 0..7 (P-Q1, 2026-11-29 09:4x). */
void St19_step_point_fx_then_flag(StgRec *r) {
    StgFx *fx;
    SVECTOR *point;
    PointEffectWork *work = &((St19PointEffectRecord *)r)->effect;
    u32 slot;
    u8 position_row; /* a u8, not u32/s32: the wide row forms are 12 B shorter (docs/hard/hard-m7-pointrow1.md) */
    s16 countdown;   /* s16, not s32: an s32 copy is 4 B shorter (formlint, 20 differing lines) */

    if (r->fA7 == -1) {
        if (work->sound_played == 0) {
            Sound_queue_command_at(0x1B5, &r->pos);
            work->sound_played = 1;
        }
        countdown = work->countdown;
        if (countdown != 0) {
            if ((countdown & 3) == 0) {
                slot = D_80117B84[(u8)work->selector & 7].slot;
                position_row = (u8)work->selector & 7;
                work->offset = D_80117B84[position_row].offset;
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x40;
                    fx->f0D = (u8)work->selector & 3;
                    point = PS1_P(SVECTOR, PS1_A(r) + slot * (sizeof(SVECTOR)) + 0x180u); /* PS1-layout: slot is a full unsigned byte, past f180[11] for slots 11..255 (as St1d_step_burst_then_fade) */
                    fx->pos.x = point->vx + work->offset.x;
                    fx->pos.y = point->vy + work->offset.y;
                    fx->pos.z = point->vz + work->offset.z;
                }
            }
            work->countdown--;
        } else if (Player_disable_hits_if_alive() != 0) {
            Sce_flag_set(0x52);
            Sound_queue_command_at(0xA4, &r->pos);
            r->f09++;
        } else {
            work->countdown = 0x78;
        }
    }
}

/* The eight point actor state table selects this empty callback.
 * St19_eight_point_pose_phases word 4. */
void St19_step_eight_point_actor_state_04_idle(StgRec *unused) {}

extern u32 St19_kind_41_scene_actor_phases[];

/* Slot 1 of the class table St19_pool_20_kind_41_handlers: Stg_actor_phase_update (above) with the phase table
 * St19_kind_41_scene_actor_phases. Runs St19_kind_41_scene_actor_phases[f09], saves pos, fix and rot into pos2, fix2 and rot2 (the same byte
 * copies), then when (s8)f0D is 0 ticks the animation (Actor_anim_tick_b), else Actor_anim_unpack_pose and
 * Actor_pose_build_yaw. */
void Stg_actor_phase_update_b(ObjHdr *h) {
    PS1_FN(StgFn, St19_kind_41_scene_actor_phases[((StgRec *)h)->f09])((StgRec *)h);
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2.x = ((StgMove *)h)->fix.x;
    ((StgMove *)h)->fix2.y = ((StgMove *)h)->fix.y;
    ((StgMove *)h)->fix2.z = ((StgMove *)h)->fix.z;
    ((StgMove *)h)->fix2.w = ((StgMove *)h)->fix.w;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    if ((s8)((StgRec *)h)->f0D == 0) {
        Actor_anim_tick_b((u8 *)(StgRec *)h);
    } else {
        Actor_anim_unpack_pose((u8 *)(StgRec *)h);
        Actor_pose_build_yaw((u8 *)(StgRec *)h);
    }
}

/* Initializes the kind 0x41 actor's scale, colour, yaw and clip 8.
 * Scene cue 5 jumps straight to mode 4 and resets its state. */
void St19_init_kind_41_scene_actor(StgRec *actor) {
    if (actor->state == 0) {
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0); /* the word store, then f15E on its own */
        actor->f15E = 0x4210;
        actor->f56 = 0x400;
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        Actor_anim_step_pose(actor);
        Actor_pose_build_yxz((u8 *)actor);
        actor->f0D = actor->f0D + 1;
        actor->state = actor->state + 1;
        if (D_800C4C50 == 5) {
            actor->f09 = 4;
            actor->state = 0;
        }
    }
}

/* Only when state is 0: pos.y = -0x50, Actor_anim_step_pose, Actor_pose_build_yxz, state += 1. */
void St19_pose_kind_41_actor_at_y_minus_50(StgRec *r) {
    if (r->state == 0) {
        r->pos.y = -0x50;
        Actor_anim_step_pose(r);
        Actor_pose_build_yxz((u8 *)r);
        r->state += 1;
    }
}

/* Only when state is 0: pos.y = 0, Actor_anim_step_pose, Actor_pose_build_yxz, state += 1. */
void St19_pose_kind_41_actor_at_y_0(StgRec *r) {
    if (r->state == 0) {
        r->pos.y = 0;
        Actor_anim_step_pose(r);
        Actor_pose_build_yxz((u8 *)r);
        r->state += 1;
    }
}

/* Step 3 of the kind-0x41 scene actor's table St19_kind_41_scene_actor_phases (after its two pose steps, before
 * St19_place_actor_clear_f0D_on_scene_word_2D). On its first call (state 0) clears f0D and
 * advances state; later calls change nothing. No calls. */
void St19_scene_actor_clear_f0D_once_b(StgRec *rec) {
    if (rec->state == 0) {
        rec->f0D = 0;
        rec->state = rec->state + 1;
    }
}

/* When state is 0: pos = (-0x6A4, 0, -0x9F6) and state += 1. Then, whatever the state, when
 * D_800C4C58 == 0x2D: f0D = 0. */
void St19_place_actor_clear_f0D_on_scene_word_2D(StgRec *r) {
    if (r->state == 0) {
        r->pos.x = -0x6A4;
        r->pos.y = 0;
        r->pos.z = -0x9F6;
        r->state += 1;
    }
    if (D_800C4C58 == 0x2D) {
        r->f0D = 0;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 9, 0), f0D += 1, state += 1. Then, whatever the state, when
 * D_800C4C58 == 5: f0D = 0.
 * Slot 5 of St19_kind_41_scene_actor_phases; same body as St19_start_anim_9_once_a (slot 5 of St19_kind_40_scene_actor_phases). */
void St19_start_anim_9_once_b(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 9, 0);
        *((u8 *)r + 0xD) += 1; /* PS1-layout */
        r->state += 1;
    }
    if (D_800C4C58 == 5) {
        *((u8 *)r + 0xD) = 0; /* PS1-layout */
    }
}

extern u32 St19_proximity_actor_states[];

/* Dispatches the proximity actor by its state byte f08.
 * Table St19_proximity_actor_states starts with St19_init_proximity_actor.
 * Each handler receives the same record. */
void St19_dispatch_proximity_actor(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(StgFn, St19_proximity_actor_states[r->f08])(r);
}

void St19_update_proximity_actor(StgRec *);
extern u8 D_80117BF6[];
extern u8 St19_proximity_script_rows[];
extern u8 D_80117EB0[];
extern u8 D_8011F494;

/* Game_work +0x78: a flag byte, and the word it starts, whose bytes 1..2 name a stage (Stage_spawn_entry_list compares them with Game_stage). */
typedef union {
    s8 active;  /* 0x00 */
    s32 word;   /* 0x00 */
} GameStageMark;
PS1_LAYOUT(GameStageMark, 4);
extern GameStageMark D_800C1B88;

/* This actor's record tail from +0x348 (PS1-layout: reached with a cast of the record, tagged at the site). */
typedef struct {
    StgPos spawnPos; /* 0x00, the record's pos at init */
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A */
    u32 script_table;         /* 0x0C (StgRec f354), address of an entry of St19_proximity_script_rows */
    u32 script_cur;        /* 0x10 (StgRec 0x358), address of D_80117BF6 */
    u8 flags;         /* 0x14 (StgRec f35C) */
    u8 hasFx;         /* 0x15 */
    s16 timer;        /* 0x16 (StgRec f35E) */
    s16 f18;        /* 0x18 (StgRec f360) */
    s16 f1A;        /* 0x1A (StgRec f362) */
    u8 pad1C[0x18];
    s16 f34;        /* 0x34 (StgRec f37C) */
    s16 f36;        /* 0x36 (StgRec f37E) */
    u8 pad38[0x8];
    u32 f40;        /* 0x40 (StgRec 0x388) */
    u32 f44;        /* 0x44 (StgRec 0x38C) */
} St19Tail348;
PS1_LAYOUT(St19Tail348, 0x48);

/* Sets the actor's spawn pose, motion state and tail tables.
 * Starts animation 0 and runs the proximity update. */
void St19_init_proximity_actor(StgRec *rec) {
    St19Tail348 *sub = (St19Tail348 *)((u8 *)rec + 0x348); /* PS1-layout */

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    sub->flags = 0;
    sub->timer = 0;
    STG_SET_HALF_PAIR(sub->f18, sub->f1A, 0, 0);
    sub->hasFx = 1;
    STG_SET_HALF_PAIR(sub->f34, sub->f36, 0, 0x480);
    sub->f40 = 0;
    sub->f44 = 0;
    sub->script_cur = PS1_A(D_80117BF6);
    sub->script_table = PS1_A(St19_proximity_script_rows + rec->f03 * 0x38);
    if (D_800C1B88.active != 0 && (D_800C1B88.word & 0xFFFF00) == 0x31900) {
        D_8011F494 = 1;
    }
    sub->spawnPos = rec->pos;
    sub->f8 = rec->f56;
    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->vel_x = 0;
    rec->vel_z = 0;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f78 = PS1_A(D_80117EB0);
    rec->f10 = 0;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->anim_id = 0;
    rec->f08++;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St19_update_proximity_actor(rec);
}
