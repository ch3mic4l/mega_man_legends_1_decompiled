/* st15 (ST15.BIN): STAGE_EPILOGUE, the game's save label "STAGE15" (docs/stages.md). */
#include "common.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "plwork.h"

#include "ps1ptr.h"
#include "memmap.h"
#include "scene.h"
#include "stgmove.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
#include "ovl/stgrect.h"
void Math_round_fixed_to_s16(s32 *, s16 *);
void Actor_anim_tick_b(void *);

extern u32 St15_vertex_track_11_12_script_cursor;
extern s16 St15_vertex_track_11_12_elapsed_ticks;
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern u32 St15_vertex_track_0F_10_script_cursor;
extern s16 St15_vertex_track_0F_10_elapsed_ticks;

void St15_init_actor_model_b(StgRec *r);
void Stg_actor_run_step_and_animate_b(StgRec *);

void St15_init_actor_model_a(StgRec *r);
void Stg_actor_run_step_and_animate_a(StgRec *);

void St15_init_object_vertex_schedules_10_13(StgRec *r);
void Stg_step_scheduled_animation_b(StgRec *);

void Stg_init_vertex_schedules(StgRec *);
void Stg_step_scheduled_animation(StgRec *);

void Actor_anim_select_yaw_pose(u8 *, s32, s32);

extern u8 St15_pool_20_handler_rows[];
extern u8 St15_pool_40_handler_rows[];
extern u8 St15_pool_60_handlers[];
extern u8 St15_effect_kind_handlers[];
extern u8 St15_pool_C0_handlers[];
extern u8 St15_pool_E0_handlers[];
/* Stores the addresses of St15_pool_20_handler_rows, St15_pool_40_handler_rows, St15_pool_60_handlers, St15_effect_kind_handlers, St15_pool_C0_handlers, St15_pool_E0_handlers at scratchpad +0x58, +0x5C, +0x60, +0x64, +0x68, +0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St15_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St15_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St15_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St15_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St15_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St15_pool_E0_handlers);
}

void Stg_clear_entry_word(void);
extern u32 St15_entry_backdrop_lists[], St15_entry_spawn_lists[], St15_entry_scratchpad50_words[], St15_entry_environment_indices[];
extern u8 St15_entry_environment_records[], St15_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D[];
void Backdrop_load_layers(u32 *tab);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st15's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list;
 * D_800B55FE is cleared; then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step Stg_clear_entry_word follow. */
/* FAKEMATCH(F354): the table word's address is taken early, before the 0x48 store, and read once after it (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, St15_entry_backdrop_lists[D_800C1B61[0]]));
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
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &St15_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St15_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St15_environment_blocks[St15_entry_environment_indices[entry] * 8], &St15_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}

extern s32 D_800989FC;

/* D_800989FC = 0. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 St15_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls the function at St15_area_handler_rows[D_800C1B62[0]] (a table) indexed by the signed byte D_800C1B61, with D_800989F8.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St15_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void Scene_start_transition(s32 mode);

/* If f04 == 0: Scene_start_transition(0x4A), f04++. */
void St15_start_scene_4A(StgRec *r) {
    if (r->f04 == 0) {
        Scene_start_transition(0x4A);
        r->f04 = r->f04 + 1;
    }
}

/* The area table selects this empty callback.
 * St15_area11_entry_handlers word 1. */
void St15_step_area_01_idle(StgRec *unused) {}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];

/* D_800C356C[0] = -1, Stage_request_stage = 0x15, Stage_request_entry = value, D_800C3564[0], D_800C3562[0], D_800C3560[0], D_800C356A[0], D_800C356D[0] = 0, D_800C3571[0] = D_800C3570[0] = 0xFF. */
void St15_set_stage15_entry_request(s8 value) {
    D_800C356C[0] = -1;
    Stage_request_stage = 0x15;
    Stage_request_entry = value;
    D_800C3564[0] = 0;
    D_800C3562[0] = 0;
    D_800C3560[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
}

/* At entry, posts epilogue request 1 and sets flag 0x02 on the
 * actors in link slots 4, 2 and 5. */
void St15_cue_request_1_and_enable_actor_trio(StgRec *record) {
    TitleCtl *scene = (TitleCtl *)record;

    if (scene->record_frames == 0) {
        St15_set_stage15_entry_request(1);
        *PS1_P(u8, scene->slots[4]) |= 2;
        *PS1_P(u8, scene->slots[2]) |= 2;
        *PS1_P(u8, scene->slots[5]) |= 2;
    }
}

/* At entry, selects request 0, places the first linked actor and switches the enabled actor group. At tick 0x96, starts phase 1 on the placed actor. */
void St15_cue_place_and_enable_actors(StgHdlRec *handler_record) {
    /* child (the f34/f2C/f38/obj2 children) and linked_obj (obj, f28) name the sub-objects the asm addresses through their own
     * registers (user 2026-11-03, retry10b); clear_lock is the 11-03 non-const mask local */
    StgRec *linked_obj;
    StgRec *child;
    s32 clear_lock = ~2; /* one mask shared by the three child unlocks */
    TitleCtl *scene = (TitleCtl *)handler_record; /* the handler table's record type viewed once as the scene control record */

    if (scene->record_frames == 0) {
        St15_set_stage15_entry_request(0);
        child = PS1_P(StgRec, scene->slots[4]);
        child->f00 &= clear_lock;
        child = PS1_P(StgRec, scene->slots[2]);
        child->f00 &= clear_lock;
        child = PS1_P(StgRec, scene->slots[5]);
        child->f09 = 1;
        child->f00 &= clear_lock;
        /* kept as written: reread `scene->obj` x2 cached in a local changes 23 lines */
        linked_obj = PS1_P(StgRec, scene->slots[0]);
        linked_obj->f1C = 0xFF380000;
        linked_obj->f09 = 0;
        linked_obj->state = 0;
        linked_obj->f24 = 0xFF9C0000;
        linked_obj->f00 |= 2;
        linked_obj = PS1_P(StgRec, scene->slots[1]);
        linked_obj->f00 |= 2;
        child = PS1_P(StgRec, scene->slots[3]);
        child->f00 |= 2;
    }
    if (scene->record_frames == 0x96) {
        linked_obj = PS1_P(StgRec, scene->slots[0]);
        linked_obj->f09 = 1;
        linked_obj->state = 0;
    }
}

/* At entry, resets the f28 actor's phase and state. At tick 0xD2, resets the f30 actor and sets its f110 to 9. */
void St15_cue_reset_two_actor_phases(StgRec *scene) {
    StgRec *linked_28;
    StgRec *linked_30;

    /* Reread f10. Caching it changes four instructions and shrinks the body from 76 to 72 bytes. */
    if (scene->f10 == 0) {
        linked_28 = PS1_P(StgRec, scene->f28);
        linked_28->f09 = 0;
        linked_28->state = 0;
    }
    if (scene->f10 == 0xD2) {
        linked_30 = PS1_P(StgRec, scene->f30);
        linked_30->f09 = 0;
        linked_30->state = 0;
        linked_30->f110 = 9;
    }
}

/* Starts phase 2 for the actor in link slot 0 at entry.
 * At tick 0x29, resets its substate and starts phase 3. */
void St15_cue_step_first_actor_phases_2_and_3(StgRec *scene) {
    StgRec *actor;

    /* Caching f10 changes 6 instruction lines (72 -> 68 B).
     * Caching f24 changes 7 instruction lines (72 -> 64 B). */
    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f24);
        actor->f09 = 2;
        actor->state = 0;
    }
    if (scene->f10 == 0x29) {
        actor = PS1_P(StgRec, scene->f24);
        actor->f09 = 3;
        actor->state = 0;
    }
}

/* On f10 == 0: record at f24 gets f09 = 4, state = 0. */
void St15_cue_first_actor_phase_4(StgRec *r) {
    StgRec *rec24;

    if (r->f10 == 0) {
        rec24 = PS1_P(StgRec, r->f24);
        rec24->f09 = 4;
        rec24->state = 0;
    }
}

/* At entry, selects request 1, disables three linked records and enables the f34 and f2C pair. */
void St15_cue_switch_to_request_1(StgRec *scene) {
    /* signed byte view: the original keeps the mask -3 in a register (a u8 view folds it to andi 0xFD); one pointer local reloaded per flag byte (matching form) */
    s8 *linked_flags;

    if (scene->f10 == 0) {
        St15_set_stage15_entry_request(1);
        linked_flags = (s8 *)PS1_P(u8, scene->f24);
        *linked_flags &= ~2;
        linked_flags = (s8 *)PS1_P(u8, scene->f28);
        *linked_flags &= ~2;
        linked_flags = (s8 *)PS1_P(u8, scene->f30);
        *linked_flags &= ~2;
        linked_flags = (s8 *)PS1_P(u8, scene->f34);
        *linked_flags |= 2;
        linked_flags = (s8 *)PS1_P(u8, scene->f2C);
        *linked_flags |= 2;
    }
}

/* Selects request 0 and starts actor phase 5 with yaw 0xA28. Ticks 0x46, 0x73 and 0xAA select phases 6, 7 and 8. */
void St15_cue_actor_phases_5_to_8(StgRec *scene) {
    StgRec *linked_actor;
    s8 *linked_flags; /* signed byte view: the original keeps the mask -3 in a register (a u8 view folds it to andi 0xFD) */

    if (scene->f10 == 0) {
        St15_set_stage15_entry_request(0);
        linked_actor = PS1_P(StgRec, scene->f24);
        linked_actor->f09 = 5;
        linked_actor->state = 0;
        linked_actor->f56 = 0xA28;
        *(u8 *)linked_actor |= 2;
        linked_actor = PS1_P(StgRec, scene->f28);
        *(u8 *)linked_actor |= 2;
        linked_actor = PS1_P(StgRec, scene->f30);
        *(u8 *)linked_actor |= 2;
        linked_flags = (s8 *)PS1_P(u8, scene->f34);
        *linked_flags &= ~2;
        linked_flags = (s8 *)PS1_P(u8, scene->f2C);
        *linked_flags &= ~2;
    }
    if (scene->f10 == 0x46) {
        /* f24 is read again in each block: caching it in a local changes 19 lines and shrinks the function from 328 to 324 bytes */
        linked_actor = PS1_P(StgRec, scene->f24);
        linked_actor->f09 = 6;
        linked_actor->state = 0;
        *(u8 *)linked_actor |= 2;
    }
    if (scene->f10 == 0x73) {
        linked_actor = PS1_P(StgRec, scene->f24);
        linked_actor->f09 = 7;
        linked_actor->state = 0;
        *(u8 *)linked_actor |= 2;
    }
    if (scene->f10 == 0xAA) {
        linked_actor = PS1_P(StgRec, scene->f24);
        linked_actor->f09 = 8;
        linked_actor->state = 0;
        *(u8 *)linked_actor |= 2;
    }
}

/* Starts phase 1 on the f28 actor and clears bit 1 on the f30 actor. The f28 actor's f0D is set for the first ten ticks. */
void St15_cue_actor_phase_1_and_clear_timer_flag(StgRec *scene) {
    u8 *flags30;
    StgRec *linked_28;

    /* Reread f10 and f28. Caching them changes six and seven instructions and shrinks the body from 96 to 92 and 84 bytes, respectively. */
    if (scene->f10 == 0) {
        linked_28 = PS1_P(StgRec, scene->f28);
        linked_28->f09 = 1;
        linked_28->state = 0;
        linked_28->f0D = 1;
        flags30 = PS1_P(u8, scene->f30);
        *flags30 &= 0xFD;
    }
    if (scene->f10 == 0xA) {
        linked_28 = PS1_P(StgRec, scene->f28);
        linked_28->f0D = 0;
    }
}

/* On f10 == 0: record at f28 gets f09 = 2, state = 0. */
void St15_cue_second_actor_phase_2(StgRec *r) {
    StgRec *rec28;

    if (r->f10 == 0) {
        rec28 = PS1_P(StgRec, r->f28);
        rec28->f09 = 2;
        rec28->state = 0;
    }
}

void Fade_start_task(u32);

/* Selects request 1 and enables the second actor group. At tick 0x352, sends transition request 0xB. */
void St15_cue_switch_actors_and_transition(StgRec *scene) {
    /* signed byte view: the original keeps the mask -3 in a register (a u8 view folds it to andi 0xFD); one pointer local reloaded per flag byte (matching form) */
    s8 *linked_flags;
    StgRec *linked_actor;
    s32 next_state; /* the original loads state before the flag byte and stores the flag first; `c->state += 1` in either order swaps those (8 and 12 differing lines) */

    if (scene->f10 == 0) {
        St15_set_stage15_entry_request(1);
        linked_flags = (s8 *)PS1_P(u8, scene->f24);
        *linked_flags &= ~2;
        linked_flags = (s8 *)PS1_P(u8, scene->f28);
        *linked_flags &= ~2;
        linked_flags = (s8 *)PS1_P(u8, scene->f30);
        *linked_flags &= ~2;
        linked_actor = PS1_P(StgRec, scene->f34);
        next_state = linked_actor->state + 1;
        *(u8 *)linked_actor |= 2;
        linked_actor->state = next_state;
        linked_actor = PS1_P(StgRec, scene->f2C);
        next_state = linked_actor->state + 1;
        *(u8 *)linked_actor |= 2;
        linked_actor->state = next_state;
    }
    if (scene->f10 == 0x352) {
        Fade_start_task(0xB);
    }
}

void Pool_apply_flags(s32, s32);
s32 Moji_start_slot_message(s32, u32, s32);
void Moji_work_stop_all(void);
void Moji_format_clear_time(void);
extern s16 Fade_timer;
extern u32 D_8008CE90;
extern u8 D_800BBA90[];
extern u8 D_800BBAC8;
extern u8 D_800BBB00;
extern u16 Pad_state_port1_edge;

/* Switches the title records between transitions. The final wait ends
 * on its timer or the skip input, and the scene advances once the last
 * transition clears. */
void St15_step_timed_epilogue_transitions(StgRec *record) {
    TitleCtl *scene = (TitleCtl *)record;

    switch (scene->sub) {
    case 0:
        if (Fade_timer == 0) {
            D_800BBA90[0] &= 0xFC;
            PS1_RAM_REF(u8, D_800BBAC8) |= 3;
            Pool_apply_flags(0x56, 0x80);
            Fade_start_task(2);
            scene->countdown = 0;
            scene->sub++;
        }
        break;
    case 1:
        if (scene->countdown == 0x12C) {
            Fade_start_task(0xA);
            scene->sub++;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            u8 *flags = D_800BBA90 + 0x38; /* the title record D_800BBAC8; kept as a pointer: the plain `D_800BBAC8 &= 0xFC` reloads the address for the store */

            *flags &= 0xFC;
            D_800BBB00 |= 3;
            Fade_start_task(2);
            scene->countdown = 0;
            scene->sub++;
            PC_HOOK(clear_time_screen);
            Moji_format_clear_time();
            Moji_start_slot_message(0, D_8008CE90, -1);
        }
        break;
    case 3:
        if (scene->countdown == 0x12C) {
            scene->sub++;
        }
        break;
    case 4:
        if (scene->countdown == 0x5DC || (Pad_state_port1_edge & 8)) {
            Fade_start_task(0xB);
            scene->sub++;
        }
        break;
    case 5:
        if (Fade_timer == 0) {
            scene->state++;
            Moji_work_stop_all();
        }
        break;
    }
    scene->countdown = scene->countdown + 1u;
}

void Camera_init_scene_motion(s32, s32, s32);
void Scene_start_script(u8 *, u8 *);
u8 *Scene_spawn_record(u8 *);
extern u8 St15_scene_script_stop_word[];
extern u8 St15_scene_spawn_records[];
extern u8 St15_scene_script[];

/* Case 3 of the scene controller (its argument, unused here): starts the scene script and spawns its 7 scene records. Camera_init_scene_motion(0, 0, 0),
 * Scene_start_script(St15_scene_script, St15_scene_script_stop_word), then Scene_spawn_record on each of the 7 entries (0x14 bytes apart) from St15_scene_spawn_records. */
void Stg_start_scene_script_and_spawn_7(StgRec *scene) {
    u8 *rec;
    s32 i;

    Camera_init_scene_motion(0, 0, 0);
    i = 0;
    Scene_start_script(St15_scene_script, St15_scene_script_stop_word);
    rec = St15_scene_spawn_records;
    do {
        Scene_spawn_record(rec);
        i += 1;
        rec += 0x14;
    } while (i < 7);
}

/* If f08 != 0xFF: calls the function at word 1 of the table at fA4, with h. */
void Stg_run_row_handler(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}

s32 Cd_is_reading(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
void Camera_reset_to_player(void);
void Thread_request_reopen(void (*)(void));
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Title_run_task(void);
extern s32 Title_task_rec;
extern u8 D_800A395C;
extern u8 D_800C1B92[];

/* Starts the epilogue exit after the player work is ready. Waits
 * for the CD request and title transition, then clears the scene
 * and installs the exit callback. */
void St15_step_epilogue_exit(TitleCtl *scene) {
    switch (scene->state) {
    case 0:
        if (Actor_end_check(Player_work) == 0) {
            return;
        }
        ((PL_WORK *)Player_work)->f00 &= 0xFC;
        Cd_enqueue_4_id(0x2001000A);
        scene->state++;
        return;
    case 1:
        if (Cd_is_reading() == 0) {
            return;
        }
        scene->countdown = 1;
        scene->state++;
        return;
    case 2:
        /* Rereading the timer preserves the match. Caching changes three instructions. */
        scene->countdown = scene->countdown - 1u;
        if (scene->countdown != 0) {
            return;
        }
        Fade_start_task(2);
        scene->state++;
        return;
    case 3:
        Stg_start_scene_script_and_spawn_7((StgRec *)scene);
        scene->state++;
        /* fall through */
    case 4:
    case 5:
        Stg_run_row_handler((StgHdlRec *)scene);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (scene->state == 5 && Fade_timer == 0) {
            Cd_enqueue_2(0, 1, 0);
            scene->active = 0;
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear(Player_work);
            D_800A395C = 1;
            Camera_reset_to_player();
            Title_task_rec = 0;
            D_800C1B92[0] &= 0x7F;
            Thread_request_reopen(Title_run_task);
        }
        break;
    }
}

/* St15_vertex_track_0F_10_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x10000F, Math_pack_divmod_scaled(byte at St15_vertex_track_0F_10_script_cursor, 0x33, 0x37, 5)). */
void Stg_restart_track_0F_10(StgRec *rec) {
    St15_vertex_track_0F_10_elapsed_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x10000f, Math_pack_divmod_scaled(*PS1_P(u8, St15_vertex_track_0F_10_script_cursor), 0x33, 0x37, 5));
}

/* St15_vertex_track_11_12_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x120011, Math_pack_divmod_scaled(byte at St15_vertex_track_11_12_script_cursor, 0x33, 0x37, 5)). */
void Stg_restart_track_11_12(StgRec *rec) {
    St15_vertex_track_11_12_elapsed_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x120011, Math_pack_divmod_scaled(*PS1_P(u8, St15_vertex_track_11_12_script_cursor), 0x33, 0x37, 5));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void St15_step_vertex_scripts_0F_12(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines, size 296 -> 288 B (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, St15_vertex_track_0F_10_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St15_vertex_track_0F_10_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St15_vertex_track_0F_10_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_0F_10(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St15_vertex_track_0F_10_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St15_vertex_track_0F_10_script_cursor)[1]) { /* PS1-layout: duration halfword */
                St15_vertex_track_0F_10_script_cursor += 4;
                Stg_restart_track_0F_10(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, St15_vertex_track_11_12_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St15_vertex_track_11_12_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St15_vertex_track_11_12_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_11_12(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St15_vertex_track_11_12_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St15_vertex_track_11_12_script_cursor)[1]) { /* PS1-layout: duration halfword */
                St15_vertex_track_11_12_script_cursor += 4;
                Stg_restart_track_11_12(record);
            }
        }
    }
}

extern u8 D_800C4C48[];
extern s32 Scene_script_second_selector_frames;
extern u32 St15_vertex_schedule_0F_10, St15_vertex_schedule_11_12;
extern u32 St15_vertex_track_0F_10_scripts[], St15_vertex_track_11_12_scripts[];
void St15_step_vertex_scripts_0F_12(StgRec *record);

/* One entry of the two trigger schedules (St15_vertex_schedule_0F_10 and St15_vertex_schedule_11_12 point into them; the stage sets them): scene_key's low byte is 0xFF at the end.
 * The trigger matches scene_key against Scene_work +0x08 and scene_word_key against its word at +0x1C.
 * script_index selects the table word to hand to the handler. */
typedef struct {
    u16 scene_key;
    u16 scene_word_key;
    u16 script_index;
} SceneEnt;
PS1_LAYOUT(SceneEnt, 6);

/* Fires the entry the first cursor points at when its key equals the scene key (the halfword at the scene record's +8, then Scene_script_second_selector_frames) and the entry of the second when its key equals the
 * scene record's +8 and +0x1C, each with its own table and handler, and moves that cursor on by one entry (6 bytes); then runs St15_step_vertex_scripts_0F_12. */
void St15_trigger_vertex_scripts_0F_12(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, St15_vertex_schedule_0F_10);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout: byte 0 of scene_key, the scene record's key halfword (+8, +9) */
        St15_vertex_track_0F_10_script_cursor = St15_vertex_track_0F_10_scripts[entry->script_index];
        Stg_restart_track_0F_10(rec);
        St15_vertex_schedule_0F_10 += 6;
    }
    entry = PS1_P(SceneEnt, St15_vertex_schedule_11_12);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)&scene_rec[8]) && ((s32)entry->scene_word_key == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        St15_vertex_track_11_12_script_cursor = St15_vertex_track_11_12_scripts[entry->script_index];
        Stg_restart_track_11_12(rec);
        St15_vertex_schedule_11_12 += 6;
    }
    St15_step_vertex_scripts_0F_12(rec);
}

void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 St15_vertex_schedule_0F_10_entries[], St15_vertex_schedule_11_12_entries[];

/* Init handler: clears the record's scratch state (Table_lookup_entry_stage), sets scale x, y and z to 0x200 and the colour to 0x4210 (the
 * StgScale halfwords at +0x158), points the stage's two schedule cursors (St15_vertex_schedule_0F_10, St15_vertex_schedule_11_12) at their first entries and
 * advances f08. Called once (f08 == 0) by the object-loop handler Stg_init_and_run_object; the st18/st1e copies share the body. */
void Stg_init_vertex_schedules(StgRec *rec) {
    StgScale *scale;

    Table_lookup_entry_stage((u8 *)rec, NULL);
    scale = (StgScale *)((u8 *)rec + 0x158); /* PS1-layout */
    STG_SET_HALF_PAIR(scale->x, scale->y, 0x200, 0x200);
    STG_SET_HALF_PAIR(scale->z, scale->colour, 0x200, 0x4210);
    St15_vertex_schedule_0F_10 = PS1_A(St15_vertex_schedule_0F_10_entries);
    St15_vertex_schedule_11_12 = PS1_A(St15_vertex_schedule_11_12_entries);
    rec->f08++;
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 1, 0), state++. */
void Stg_start_animation_1_a(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 2, 0), state++ (slot 1 of St15_scheduled_animation_a_phases: animation 2 once). */
void Stg_start_animation_2_a(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state++;
    }
}

/* The copy of st18 Stg_start_animation_3: animation 0x3 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 3, 0), state++. */
void Stg_start_animation_3(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        rec->state++;
    }
}

void St15_trigger_vertex_scripts_0F_12(StgRec *);
extern u32 St15_scheduled_animation_a_phases[];

/* The Stg_step_scheduled_animation family (same asm, tools/families.py --extent; m7-extfam3 r1): also st18. The first of the two st15 copies (the suffix rule, docs/naming.md). */
/* Calls St15_scheduled_animation_a_phases[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14), Actor_anim_tick_b(rec). Then St15_trigger_vertex_scripts_0F_12(rec). */
void Stg_step_scheduled_animation(StgRec *rec) {
    PS1_FN(StgFn, St15_scheduled_animation_a_phases[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        Actor_anim_tick_b(rec);
    }
    St15_trigger_vertex_scripts_0F_12(rec);
}

/* An object-loop handler (St15_pool_40_handler_rows[9][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Stg_init_vertex_schedules((StgRec *)header);
    }
    Stg_step_scheduled_animation((StgRec *)header);
}

extern s16 St15_vertex_track_10_11_elapsed_ticks;
extern u32 St15_vertex_track_10_11_script_cursor;
/* St15_vertex_track_10_11_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x110010, Math_pack_divmod_scaled(byte at St15_vertex_track_10_11_script_cursor, 0x2A, 0x40, 6)). */
void Stg_restart_track_10_11(StgRec *rec) {
    St15_vertex_track_10_11_elapsed_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled(*PS1_P(u8, St15_vertex_track_10_11_script_cursor), 0x2A, 0x40, 6));
}

extern s16 St15_vertex_track_12_13_elapsed_ticks;
extern u32 St15_vertex_track_12_13_script_cursor;
/* St15_vertex_track_12_13_elapsed_ticks = 0; Model_rows_copy_with_delta(f88, 0x130012, Math_pack_divmod_scaled(byte at St15_vertex_track_12_13_script_cursor, 0x2A, 0x40, 6)). */
void Stg_restart_track_12_13(StgRec *rec) {
    St15_vertex_track_12_13_elapsed_ticks = 0;
    Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled(*PS1_P(u8, St15_vertex_track_12_13_script_cursor), 0x2A, 0x40, 6));
}

/* Step two four-byte script streams: zero duration holds, negative duration jumps,
 * and positive duration advances after its counter expires. Each advance reapplies the pair.
 * Unscheduled cursors are zero; PS1_P_LOW preserves the original low-RAM halfword read
 * (m7-stagefix2 / m7-lowcur1: address 2 is zero on Redux). */
void St15_step_vertex_scripts_10_13(StgRec *record) {
    s32 duration;
    /* s16 kept: widening `count` to s32 gives 13 differing lines, size 296 -> 288 B (formlint) */
    s16 count;

    duration = PS1_P_LOW(s16, St15_vertex_track_10_11_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St15_vertex_track_10_11_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St15_vertex_track_10_11_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_10_11(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St15_vertex_track_10_11_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St15_vertex_track_10_11_script_cursor)[1]) { /* PS1-layout: duration halfword */
                St15_vertex_track_10_11_script_cursor += 4;
                Stg_restart_track_10_11(record);
            }
        }
    }
    duration = PS1_P_LOW(s16, St15_vertex_track_12_13_script_cursor)[1]; /* PS1-layout: duration halfword of the 4-byte entry */
    if (duration != 0) {
        if (duration < 0) {
            u32 *cursor_address = &St15_vertex_track_12_13_script_cursor; /* read-modify-write through the global's address, as the original does (plain `St15_vertex_track_12_13_script_cursor += ...` is cached) */

            *cursor_address += duration * 4;
            Stg_restart_track_12_13(record); /* the call is written in each arm: cc1 cross-jumps the tails */
        } else {
            s16 *counter = &St15_vertex_track_12_13_elapsed_ticks; /* through the counter's address, as the original */

            count = *counter + 1;
            *counter = count;
            if (count == PS1_P_LOW(s16, St15_vertex_track_12_13_script_cursor)[1]) { /* PS1-layout: duration halfword */
                St15_vertex_track_12_13_script_cursor += 4;
                Stg_restart_track_12_13(record);
            }
        }
    }
}

extern u32 St15_vertex_schedule_10_11, St15_vertex_schedule_12_13;
extern u32 St15_vertex_tracks_10_13_scripts[];
void St15_step_vertex_scripts_10_13(StgRec *record);

/* The same two schedules as St15_trigger_vertex_scripts_0F_12 with the other pair of handlers (Stg_restart_track_10_11, Stg_restart_track_12_13) and their one table, St15_vertex_tracks_10_13_scripts. */
void St15_trigger_vertex_scripts_10_13(StgRec *rec) {
    u8 *scene_rec;
    SceneEnt *entry;

    scene_rec = D_800C4C48;
    entry = PS1_P(SceneEnt, St15_vertex_schedule_10_11);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)(D_800C4C48 + 8)) && ((s32)entry->scene_word_key == Scene_script_second_selector_frames)) { /* PS1-layout: byte 0 of scene_key, the scene record's key halfword (+8, +9) */
        St15_vertex_track_10_11_script_cursor = St15_vertex_tracks_10_13_scripts[entry->script_index];
        Stg_restart_track_10_11(rec);
        St15_vertex_schedule_10_11 += 6;
    }
    entry = PS1_P(SceneEnt, St15_vertex_schedule_12_13);
    if ((*(u8 *)&entry->scene_key != 0xFF) && (entry->scene_key == *(u16 *)&scene_rec[8]) && ((s32)entry->scene_word_key == *(s32 *)&scene_rec[0x1C])) { /* PS1-layout */
        St15_vertex_track_12_13_script_cursor = St15_vertex_tracks_10_13_scripts[entry->script_index];
        Stg_restart_track_12_13(rec);
        St15_vertex_schedule_12_13 += 6;
    }
    St15_step_vertex_scripts_10_13(rec);
}

extern u8 St15_vertex_schedules_10_13_entries[];

/* Table_lookup_entry_stage(rec, 0); f158 = 0x02000200, the word at f15C = 0x42100200; St15_vertex_schedule_10_11 = St15_vertex_schedule_12_13 = the address of St15_vertex_schedules_10_13_entries; Actor_anim_select_yaw_pose(rec, 0, 0); f08++. */
void St15_init_object_vertex_schedules_10_13(StgRec *r) {
    Table_lookup_entry_stage((u8 *)r, (u8 *)0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    St15_vertex_schedule_10_11 = PS1_A(St15_vertex_schedules_10_13_entries);
    St15_vertex_schedule_12_13 = PS1_A(St15_vertex_schedules_10_13_entries);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->f08 += 1;
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 1, 0), state++. */
void Stg_start_animation_1_b(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        r->state++;
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 2, 0), state++ (slot 1 of St15_scheduled_animation_b_phases: animation 2 once). */
void Stg_start_animation_2_b(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
        r->state++;
    }
}

void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);

/* Starts clip 3 on entry and steps the actor forward.
 * Advances to the next phase after 24 movement ticks. */
void St15_step_clip_03_for_24_ticks(StgRec *actor) {
    u32 elapsed;
    u32 phase;

    phase = actor->state;
    switch (phase) {
    case 0:
        actor->f0C = 0;
        Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
        actor->state++;
        break;
    case 1:
        elapsed = *(u8 *)&actor->f0C + 1;
        actor->f0C = elapsed;
        if ((s8)elapsed == 0x18) {
            actor->state++;
        }
        Actor_move_by_heading((u8 *)actor, 0x1A, 0, 0);
        break;
    }
}

/* The copy of st18 Stg_start_animation_4: animation 0x4 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 4, 0), state++. */
void Stg_start_animation_4(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 4, 0);
        r->state++;
    }
}

/* The copy of st18 Stg_start_animation_5: animation 0x5 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 5, 0), state++. */
void Stg_start_animation_5(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 5, 0);
        r->state++;
    }
}

/* The copy of st18 Stg_start_animation_6: animation 0x6 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 6, 0), state++. */
void Stg_start_animation_6(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 6, 0);
        r->state++;
    }
}

/* The copy of st18 Stg_start_animation_7: animation 0x7 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 7, 0), state++. */
void Stg_start_animation_7(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 7, 0);
        r->state++;
    }
}

/* Starts clip 8 and switches to clip 9 when the animation entry byte reaches 4. */
void St15_chain_actor_clips_08_09(StgRec *actor) {
    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->state = actor->state + 1;
        break;
    case 1:
        if (*PS1_P(u8, actor->f98) == 4) {
            Actor_anim_select_yaw_pose((u8 *)actor, 9, 0);
            actor->state = actor->state + 1;
        }
        break;
    }
}

/* Starts clip 0xA and switches to clip 0xB when the animation entry byte reaches 0x1F. */
void St15_chain_actor_clips_0A_0B(StgRec *actor) {
    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xA, 0);
        actor->state = actor->state + 1;
        break;
    case 1:
        if (*PS1_P(u8, actor->f98) == 0x1F) {
            Actor_anim_select_yaw_pose((u8 *)actor, 0xB, 0);
            actor->state = actor->state + 1;
        }
        break;
    }
}

void St15_trigger_vertex_scripts_10_13(StgRec *);
extern u32 St15_scheduled_animation_b_phases[];

/* The Stg_step_scheduled_animation family (same asm, tools/families.py --extent; m7-extfam3 r1): also st18. The second copy in st15 (the suffix rule, docs/naming.md). */
/* Calls St15_scheduled_animation_b_phases[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14), Actor_anim_tick_b(rec). Then St15_trigger_vertex_scripts_10_13(rec). */
void Stg_step_scheduled_animation_b(StgRec *rec) {
    PS1_FN(StgFn, St15_scheduled_animation_b_phases[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        Actor_anim_tick_b(rec);
    }
    St15_trigger_vertex_scripts_10_13(rec);
}

/* An object-loop handler (St15_pool_40_handler_rows[11][0], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object_b(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        St15_init_object_vertex_schedules_10_13((StgRec *)header);
    }
    Stg_step_scheduled_animation_b((StgRec *)header);
}

/* State-0 init, run by the object-loop handler Stg_init_and_run_object_c (St15_pool_20_handler_rows[0]) while f08 is 0: the model
 * set-up Table_lookup_entry_stage(rec, 0), scale 0x200 (f158 = 0x02000200, scale z 0x200), colour 0x4210, f08++.
 * St15_init_actor_model_b is the same code for Stg_init_and_run_object_d. */
void St15_init_actor_model_a(StgRec *r) {
    Table_lookup_entry_stage((u8 *)r, (u8 *)0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    r->f08 = r->f08 + 1;
}

/* The copy of st18 Stg_start_animation_10: animation 0x10 once at state 0.
 * If state == 0: Actor_anim_select_yaw_pose(rec, 0x10, 0), state++. */
void Stg_start_animation_10(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0x10, 0);
        r->state++;
    }
}

/* If state == 0: Actor_anim_select_yaw_pose(rec, 0, 0), state++. */
void Stg_start_animation_0(StgRec *r) {
    if (r->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
        r->state++;
    }
}

extern u32 St15_epilogue_animation_a_phases[];

/* Calls St15_epilogue_animation_a_phases[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14), Actor_anim_tick_b(rec). */
void Stg_actor_run_step_and_animate_a(StgRec *rec) {
    PS1_FN(StgFn, St15_epilogue_animation_a_phases[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        Actor_anim_tick_b(rec);
    }
}

/* An object-loop handler (St15_pool_20_handler_rows[0][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object_c(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        St15_init_actor_model_a((StgRec *)header);
    }
    Stg_actor_run_step_and_animate_a((StgRec *)header);
}

/* Actor_move_by_heading(rec, 0x100, 0, 0). */
void Stg_actor_move_forward_fast(StgRec *r) {
    Actor_move_by_heading((u8 *)r, 0x100, 0, 0);
}

/* The epilogue actor mode table selects this empty callback.
 * St15_kind_0A_epilogue_phases word 1. */
void St15_step_epilogue_actor_mode_01_idle(StgRec *unused) {}

extern u32 St15_kind_0A_epilogue_phases[];

/* Initializes epilogue actor kind 0x0A with scale 0xC8 and clip 0.
 * Runs its phase handler, copies fixed-point position into the visible
 * position and ticks animation each frame. */
void Stg_step_kind_0a_epilogue_actor(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        Table_lookup_entry_stage((u8 *)header, 0);
        ((StgRec *)header)->scale_xy = 0xC800C8;
        STG_SET_SCALEZ_COLOUR((StgRec *)header, 0xC8, 0x4210);
        Actor_anim_select_yaw_pose((u8 *)header, 0, 0);
        ((StgRec *)header)->f08++;
    }
    PS1_FN(StgFn, St15_kind_0A_epilogue_phases[((StgRec *)header)->f09])((StgRec *)header);
    Math_round_fixed_to_s16(((StgMotionArr *)header)->fix.values, ((StgMotionArr *)header)->pos.values);
    Actor_anim_tick_b(header);
}

/* State-0 init, run by the object-loop handler Stg_init_and_run_object_d (St15_pool_20_handler_rows[95]) while f08 is 0: the same
 * code as St15_init_actor_model_a (model set-up, scale 0x200, colour 0x4210, f08++). */
void St15_init_actor_model_b(StgRec *r) {
    Table_lookup_entry_stage((u8 *)r, (u8 *)0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0x4210);
    r->f08 = r->f08 + 1;
}

/* Starts clip 1 on entry, adds sine-driven height motion each
 * tick and moves the actor back in phase 2. */
void St15_step_clip_01_bobbing_actor(StgRec *actor) {
    u8 angle_tick; /* The byte-to-angle step needs this width: widening it changes one disassembly line. */

    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        actor->state++;
        break;
    case 1:
        break;
    case 2:
        actor->f24 += 0xFFFF0000;
        break;
    }
    angle_tick = actor->f0C + 1;
    actor->f0C = angle_tick;
    actor->f20 = rsin((s32)((u32)angle_tick << 0x18) >> 0x13) * 0xA0;
}

extern u32 St15_epilogue_animation_b_phases[];

/* Calls St15_epilogue_animation_b_phases[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14), Actor_anim_tick_b(rec). */
void Stg_actor_run_step_and_animate_b(StgRec *rec) {
    PS1_FN(StgFn, St15_epilogue_animation_b_phases[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        Actor_anim_tick_b(rec);
    }
}

/* An object-loop handler (St15_pool_20_handler_rows[95][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_init_and_run_object_d(ObjHdr *header) {
    if (((StgRec *)header)->f08 == 0) {
        St15_init_actor_model_b((StgRec *)header);
    }
    Stg_actor_run_step_and_animate_b((StgRec *)header);
}

/* Initializes the spinning actor's model, clip, scale and six grey pads. Clears the yaw accumulator used by the per-frame step. */
void St15_init_spinning_actor(StgRec *actor) {
    s32 entry;

    Table_lookup_entry_stage((u8 *)actor, (u8 *)0);
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    {
        /* The fill brightness (0x4210: 16,16,16 in 5:5:5); the asm holds it in its own register ahead of the loop
         * (11-01 named-constant ruling, as st0b St0b_step_bobbing_lake_actor). Not const: const folds it into the loop and breaks the match. */
        u32 bright = 0x4210;
        for (entry = 5; entry >= 0; entry--) {
            actor->f180[entry].pad = bright;
        }
    }
    STG_SET_BYTE_PAIR(actor->f0E, actor->f0F, 0, 0);
    actor->f180[3].pad |= 0x8000;
    actor->f08++;
}

/* Starts clip 0 and applies a sine-driven height offset each tick.
 * Phase 2 also subtracts one unit from the actor's fixed-point Z. */
void St15_step_clip_00_bobbing_actor(StgRec *actor) {
    u32 angle_tick;

    switch (actor->state) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->state++;
        break;
    case 1:
        break;
    case 2:
        actor->f24 += 0xFFFF0000;
        break;
    }
    angle_tick = *(u8 *)&actor->f0C + 1;
    actor->f0C = angle_tick;
    actor->f20 = rsin((s8)angle_tick * 32) * 0xA0;
}

extern u32 St15_epilogue_animation_c_phases[];

/* Calls St15_epilogue_animation_c_phases[f09](rec). If f0D == 0: Math_round_fixed_to_s16(rec + 0x1C, rec + 0x14), Actor_anim_tick_b(rec). */
void Stg_actor_run_step_and_animate_c(StgRec *rec) {
    PS1_FN(StgFn, St15_epilogue_animation_c_phases[rec->f09])(rec);
    if (rec->f0D == 0) {
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        Actor_anim_tick_b(rec);
    }
}

typedef union {
    MATRIX matrix;
    u32 words[8]; /* The original initializes the matrix and its padding with eight words. */
} St15SpinMatrix;
PS1_LAYOUT(St15SpinMatrix, 0x20);

typedef struct {
    u8 pad0[0xE];
    u16 angle;
} St15SpinAngle;
PS1_LAYOUT(St15SpinAngle, 0x10);
STATIC_ASSERT(STG_OFF(St15SpinAngle, angle) == 0xE, st15_spin_angle_off);

/* Initialize the epilogue actor on entry and dispatch its current phase.
 * Advance the yaw by four and apply the resulting rotation to two
 * joint matrices in the actor's pose. */
void St15_step_spinning_actor(ObjHdr *h) {
    St15SpinMatrix m;
    MATRIX m2;

    if (((StgRec *)h)->f08 == 0) {
        St15_init_spinning_actor((StgRec *)h);
    }
    Stg_actor_run_step_and_animate_c((StgRec *)h);
    ((St15SpinAngle *)h)->angle += 4;
    /* identity written as word stores, as the original (halfword stores of the typed MATRIX change the code) */
    m.words[0] = 0x1000;
    m.words[1] = 0;
    m.words[2] = 0x1000;
    m.words[3] = 0;
    m.words[4] = 0x1000;
    m.words[5] = 0;
    m.words[6] = 0;
    m.words[7] = 0;
    RotMatrixY((s16)((St15SpinAngle *)h)->angle, &m.matrix);
    m2 = m.matrix;
    MulMatrix((MATRIX *)((u8 *)h + 0x248), &m2); /* PS1-layout */
    MulMatrix((MATRIX *)((u8 *)h + 0x288), &m.matrix); /* PS1-layout */
}

extern u32 St15_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St15_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St15_anim_handlers[obj->f08])(obj);
}

extern u32 St15_anim_scripts[];
extern u8 D_800AD168[];
s32 Stg_anim_advance(StgAnim *a);
void Pool_defer_classC0_free(u8 *);

/* f20 and f1C = St15_anim_scripts[f03] (a script address). f0C = byte 2 of the script at f20 and f0D = 0.
 * The word at +0x1C is then replaced by D_800AD168 + (byte 0 + (byte 1 << 8)) * 2, with both bytes
 * read from the address that word held (the script's first entry). When Stg_anim_advance(rec) is
 * nonzero, Pool_defer_classC0_free(rec). Finally f08 = 1, regardless. */
void Stg_anim_start(StgRec *r) {
    u32 scr;
    s32 dur;
    s32 hi;
    s32 lo;

    scr = St15_anim_scripts[r->f03];
    r->f20 = scr;
    r->f1C = scr;
    dur = PS1_P(u8, r->f20)[2];
    r->f0D = 0;
    r->f0C = dur;
    hi = PS1_P(u8, ((StgAnim *)r)->script)[1];
    lo = PS1_P(u8, ((StgAnim *)r)->script)[0];
    *(u32 *)&r->pos.z = PS1_A(D_800AD168) + (((u32)lo + ((u32)hi << 8)) * 2); /* PS1-layout */
    if (Stg_anim_advance((StgAnim *)r) != 0) {
        Pool_defer_classC0_free((u8 *)r);
    }
    r->f08 = 1;
}

void Stg_anim_palette_step(StgRec *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * f0D++. If f0C < (s8)f0D: Stg_anim_advance(rec) and, when it returns nonzero, Pool_defer_classC0_free(rec). Then Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *r) {
    r->f0D++;
    if (r->f0C < (s8)r->f0D) {
        if (Stg_anim_advance((StgAnim *)r)) {
            Pool_defer_classC0_free((u8 *)r);
        }
    }
    Stg_anim_palette_step(r);
}

extern u16 St15_anim_palette_bases[];
extern u16 St15_anim_palette_counts[];
extern u16 St15_anim_palette_fades[];

/* With k = f03 * 3, base = St15_anim_palette_bases[k] and count = St15_anim_palette_counts[k] (halfwords). When St15_anim_palette_fades[k]
 * is nonzero and count is nonzero: for i < count, each of the three 5-bit channels (masks 0x1F,
 * 0x3E0, 0x7C00) of the halfwords prev_image[i] (c0) and cur_image[i] (c1) is blended as c0 + (c1
 * - c0) * f0D / f0C (signed division), and the result is stored with mask 0x8000 set in the
 * halfword D_800AD168[base + i]. When St15_anim_palette_fades[k] is 0 instead: only if f0D == 0,
 * Memory_copy_blocks32(prev_image, D_800AD168 + base, count / 16). */
/* FAKEMATCH(frame-pad): the unused frame local gives the original's 48 B frame (ra at sp+40, nothing else live in it); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_anim_palette_step(StgRec *rec) {
    s32 k = rec->f03 * 3;
    s32 base = St15_anim_palette_bases[k];
    s32 count = St15_anim_palette_counts[k];
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[6]; /* matching form: unused frame filler, the original frame is larger */
    s32 i;
    s32 c0, c1;
    s32 duration;
    s32 r, g, b;

    if (St15_anim_palette_fades[k] != 0) {
        if (count != 0) {
            i = 0;
            do {
                c0 = PS1_P(u16, ((StgAnim *)rec)->prev_image)[i];
                c1 = PS1_P(u16, ((StgAnim *)rec)->cur_image)[i];
                duration = rec->f0C;
                /* f0D is read again in each channel term: caching it changes 43 lines and the size from 500 to 496 B */
                r = (c0 & 0x1F) + ((((c1 & 0x1F) - (c0 & 0x1F)) * rec->f0D) / duration);
                g = ((c0 & 0x3E0) >> 5) + (((((c1 & 0x3E0) >> 5) - ((c0 & 0x3E0) >> 5)) * rec->f0D) / duration);
                b = ((c0 & 0x7C00) >> 10) + (((((c1 & 0x7C00) >> 10) - ((c0 & 0x7C00) >> 10)) * rec->f0D) / duration);
                ((u16 *)D_800AD168)[base + i] = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)b << 10); /* the (s32) keeps the -0x8000 constant signed (an unsigned or folds into ori) */
                i++;
            } while (i < count);
        }
    } else {
        if (rec->f0D == 0) {
            Memory_copy_blocks32(PS1_P(u16, ((StgAnim *)rec)->prev_image), (u16 *)D_800AD168 + base, count / 16);
        }
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Steps an animation script. prev_image = cur_image. With ctl the signed control byte of the current entry:
 * ctl == -1: returns -1 when entry_ticks == ticks_shown (else the entry stays); other negative ctl: entry = script + (ctl & 0x7F) * 4; ctl >= 0: entry += 4.
 * Then entry_ticks = the new entry's duration, ticks_shown = 0, cur_image = D_800AD168 + (lo + hi * 0x100) * 2. Returns 0. */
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
