/* st12 (ST12.BIN): STAGE_OLD_CITY_SOUTH_GATE, the game's save label "Main Gate" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"

#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "scene.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
#include "ovl/stgrect.h"

void Stg_leash_obj_hover(StgRec *);

extern u8 St12_transition_33_spawn_list[];

void Scene_spawn_list(void *);
extern u8 St12_scene_spawn_list_a[];

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;

void Pool_defer_class60_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

void Pool_release_small_effect(u8 *rec);

extern u8 St12_pool_20_handler_rows[];
extern u8 St12_pool_40_handler_rows[];
extern u8 St12_pool_60_handlers[];
extern u8 St12_stage_effect_kind_handlers[];
extern u8 St12_pool_C0_handlers[];
extern u8 St12_pool_E0_handlers[];
/* Stores the addresses of St12_pool_20_handler_rows, St12_pool_40_handler_rows, St12_pool_60_handlers, St12_stage_effect_kind_handlers, St12_pool_C0_handlers, St12_pool_E0_handlers in the scratchpad words 0x58, 0x5C, 0x60, 0x64, 0x68, 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St12_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St12_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St12_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St12_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St12_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St12_pool_E0_handlers);
}

void Stg_clear_entry_word(void);
void Sce_flag_set(u32 n);
extern u32 St12_entry_backdrop_lists[], St12_entry_spawn_lists[], St12_entry_scratchpad50_words[], St12_entry_environment_block_indices[];
extern u8 St12_entry_environment_records[], St12_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C356D[];

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. Entry 0 also sets scene flag 0x31F (Sce_flag_set) and D_800B55FE is cleared.
 * Then the spawn list (Stage_spawn_entry_list) and the block and record the entry's tables name (Scene_apply_environment) are started and Map_overlay_select_stage_row(0) runs and the controller's next step Stg_clear_entry_word follows. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry, entry2;
    Backdrop_load_layers(PS1_P(u32, St12_entry_backdrop_lists[D_800C1B61[0]]));
    entry = D_800C1B61[0];
    off = entry * 8;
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
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    if (entry == 0) {
        Sce_flag_set(0x31F);
    }
    D_800B55FE[0] = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St12_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St12_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry2 = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St12_environment_blocks[St12_entry_environment_block_indices[entry2] * 8], &St12_entry_environment_records[entry2 * 40]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}

extern u32 D_800989FC;
/* D_800989FC = 0. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

/* The handlers of St12_entry_scene_handlers return 0 (the dispatcher drops it), so that table is called through a value-returning type. */
typedef s32 StgArgFnR(StgRec *);
extern s8 D_800C1B62[];
extern u8 D_800989F8[]; /* the controller block (extent unknown) */
extern u32 St12_area_handler_rows[];
extern u32 St12_entry_scene_handlers[];

/* The title controller's per-frame dispatch for the entry D_800C1B61 selects: while scene flag 0x1FF is clear, calls the entry's handler from the table St12_entry_scene_handlers with the controller
 * block D_800989F8; while it is set, calls the handler the entry picks in the table row St12_area_handler_rows[D_800C1B62]. (The same function exists in st0f.) */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(StgArgFnR, St12_entry_scene_handlers[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(StgFn, PS1_P(u32, St12_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

/* When f04 is 0: Scene_spawn_list(St12_scene_spawn_list_a); f04++. */
void St12_spawn_list_8798_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St12_scene_spawn_list_a);
        obj->f04++;
    }
}

/* When f04 is 0: Scene_spawn_list(St12_transition_33_spawn_list); f04++. */
void St12_spawn_list_87A0_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St12_transition_33_spawn_list);
        obj->f04++;
    }
}

s32 Sce_flag_test(u32 flag);
void Scene_start_transition(s32 mode);
void Scene_release_spawned_actor(s32);

/* Spawns the scene actors on entry. When flag 0x21 is set and 0x6A is clear,
 * releases actor slot 0, starts transition 0x33 and sets flag 0x6A. */
void St12_step_transition_33(StgRec *scene) {
    s32 step = scene->f04;

    if (step != 1) {
        if (step >= 2) {
            return;
        }
        if (step != 0) {
            return;
        }
        Scene_spawn_list(St12_transition_33_spawn_list);
        scene->f04++;
        return;
    }
    if (Sce_flag_test(0x21) != 0 && Sce_flag_test(0x6A) == 0) {
        Scene_release_spawned_actor(0);
        Scene_start_transition(0x33);
        scene->f04++;
        Sce_flag_set(0x6A);
    }
}

extern u8 St12_entry_tiles_a_spawns[];
extern s16 St12_entry_tile_points[];
extern s32 St12_entry_tile_nodes[];

/* Applies the four entry tile values on the first step.
 * Starts the corresponding scene data and advances the entry state. */
void Stg_apply_entry_tiles_A(StgRec *controller) {
    s32 tile_index;

    if (controller->f04 == 0) {
        for (tile_index = 0; tile_index < 4; tile_index++) {
            Stage_idx_swap_node(Map_cell_tile(&St12_entry_tile_points[tile_index * 4]), St12_entry_tile_nodes[tile_index]);
        }
        Scene_spawn_list(St12_entry_tiles_a_spawns);
        controller->f04++;
    }
}

extern u8 St12_entry_tiles_b_spawns[];
/* Applies the four entry tile values on the first step.
 * Starts the corresponding scene data and advances the entry state. */
void Stg_apply_entry_tiles_B(StgRec *controller) {
    s32 tile_index;

    if (controller->f04 == 0) {
        for (tile_index = 0; tile_index < 4; tile_index++) {
            Stage_idx_swap_node(Map_cell_tile(&St12_entry_tile_points[tile_index * 4]), St12_entry_tile_nodes[tile_index]);
        }
        Scene_spawn_list(St12_entry_tiles_b_spawns);
        controller->f04++;
    }
}

extern u8 St12_entry_tiles_c_spawns[];
/* Applies the four entry tile values on the first step.
 * Starts the corresponding scene data and advances the entry state. */
void Stg_apply_entry_tiles_C(StgRec *controller) {
    s32 tile_index;

    if (controller->f04 == 0) {
        for (tile_index = 0; tile_index < 4; tile_index++) {
            Stage_idx_swap_node(Map_cell_tile(&St12_entry_tile_points[tile_index * 4]), St12_entry_tile_nodes[tile_index]);
        }
        Scene_spawn_list(St12_entry_tiles_c_spawns);
        controller->f04++;
    }
}

u8 *Scene_spawn_preserving_slot(u8 *);
extern u8 St12_flag_gated_entry_record[];

/* Spawns the entry record when the scene flags and area permit it.
 * Sets flag 0x1FF after either outcome, closing the entry handler gate. */
s32 St12_spawn_flag_gated_entry_record(StgRec *controller) { /* called through St12_entry_scene_handlers with the controller block D_800989F8; controller */
    if (((Sce_flag_test(0x21) == 0) || (Sce_flag_test(0x6A) != 0) || (D_800C1B62[0] != 7)) && (Sce_flag_test(0x238) == 0)) {
        Scene_spawn_preserving_slot(St12_flag_gated_entry_record);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C[];

/* D_800C356C[0] = -1; Stage_request_stage = 0xC; Stage_request_entry = mode; D_800C3564[0], D_800C3562[0], D_800C3560[0], D_800C356A[0], D_800C356D[0] = 0. */
void St12_set_stage0C_entry_request(s8 mode) {
    D_800C356C[0] = -1;
    Stage_request_stage = 0xC;
    Stage_request_entry = mode;
    D_800C3564[0] = 0;
    D_800C3562[0] = 0;
    D_800C3560[0] = 0;
    D_800C356A[0] = 0;
    D_800C356D[0] = 0;
}

/* The linked group cue table St12_entry_scene_cues uses this empty callback in row 0. */
void St12_idle_linked_group_cue_0(StgHdlRec *unused) {}

/* Queues entry request 1 at the start of the cue.
 * Allocates a kind 1 effect at tick 0xB. */
void Stg_request_1_and_spawn_kind_1_effect(StgHdlRec *controller) {
    StgFx *fx;

    if (((StgRec *)controller)->f10 == 0) {
        St12_set_stage0C_entry_request(1);
    }
    if (((StgRec *)controller)->f10 == 0xB) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1E = -0x14D;
            fx->f0D = 0;
            fx->f1C = 0;
            fx->f20 = -0x370;
        }
    }
}

/* When f10 is 0: St12_set_stage0C_entry_request(2); f00 |= 6 on the records whose pointers are the words at 0x2C, 0x30, 0x34, 0x38, 0x44, 0x40, 0x3C. When f10 is 0x1E: f09 = 1 and state = 0 on the same records. */
void Stg_step_request_2_linked_group(StgHdlRec *obj) {
    StgRec *c;

    if (((StgRec *)obj)->f10 == 0) {
        St12_set_stage0C_entry_request(2);
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x2C)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, obj->slots[3]);
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x34)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x38)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x44)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x40)); /* PS1-layout */
        c->f00 |= 6;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x3C)); /* PS1-layout */
        c->f00 |= 6;
    }
    if (((StgRec *)obj)->f10 == 0x1E) {
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x2C)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, obj->slots[3]);
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x34)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x38)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x44)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x40)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
        c = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x3C)); /* PS1-layout */
        c->f09 = 1;
        c->state = 0;
    }
}

/* The linked group cue table St12_entry_scene_cues uses this empty callback in row 3. */
void St12_idle_linked_group_cue_3(StgHdlRec *unused) {}

/* The linked group cue table St12_entry_scene_cues uses this empty callback in row 4. */
void St12_idle_linked_group_cue_4(StgHdlRec *unused) {}

/* Queues entry request 3 and clears the seven-actor group. On the entry
 * tick, starts phase 1 and state 0xA on the two leading scene actors. */
void St12_request_3_and_switch_to_linked_pair(StgHdlRec *handler) {
    TitleCtl *scene = (TitleCtl *)handler;
    StgRec *actor;

    if (scene->record_frames == 0) {
        St12_set_stage0C_entry_request(3);
        actor = PS1_P(StgRec, scene->slots[2]);
        actor->f00 = 0;
        actor = PS1_P(StgRec, scene->slots[3]);
        actor->f00 = 0;
        actor = PS1_P(StgRec, scene->slots[4]);
        actor->f00 = 0;
        actor = PS1_P(StgRec, scene->slots[5]);
        actor->f00 = 0;
        actor = PS1_P(StgRec, scene->slots[8]);
        actor->f00 = 0;
        actor = PS1_P(StgRec, scene->slots[7]);
        actor->f00 = 0;
        actor = PS1_P(StgRec, scene->slots[6]);
        actor->f00 = 0;
        if (scene->record_frames == 0) {
            actor = PS1_P(StgRec, scene->slots[0]);
            actor->f09 = 1;
            actor->state = 0xA;
            actor->f00 |= 6;
            actor = PS1_P(StgRec, scene->slots[1]);
            actor->f09 = 1;
            actor->state = 0xA;
            actor->f00 |= 6;
        }
    }
}

s32 Map_tile_in_stage_rect(s32, s16 *);
extern s16 St12_reset_tile_points[];
extern s32 St12_reset_tile_nodes[];

/* Clears the first byte of each linked record and applies four tile values.
 * Queues entry request 0 on the first tick. */
void Stg_reset_linked_pair_and_request_0(StgRec *controller) {
    u32 tile_index;

    if (controller->f10 == 0) {
        *PS1_P(u8, controller->f24) = 0;
        *PS1_P(u8, controller->f28) = 0;
        for (tile_index = 0; tile_index < 4; tile_index++) {
            Stage_idx_swap_node(Map_tile_in_stage_rect(0, St12_reset_tile_points + tile_index * 4), St12_reset_tile_nodes[tile_index]);
        }
        St12_set_stage0C_entry_request(0);
    }
}

/* Queues entry request 4 and enables the actors in scene slots 9 to 11. */
void St12_request_4_and_enable_linked_trio(StgHdlRec *handler) {
    TitleCtl *scene = (TitleCtl *)handler;
    StgRec *actor;

    if (scene->record_frames == 0) {
        St12_set_stage0C_entry_request(4);
        actor = PS1_P(StgRec, scene->slots[9]);
        actor->f00 |= 6;
        actor = PS1_P(StgRec, scene->slots[10]);
        actor->f00 |= 6;
        actor = PS1_P(StgRec, scene->slots[11]);
        actor->f00 |= 6;
    }
}

/* At tick ten, sets phase 1 and the individual states 0x14 through 0x16
 * on the three linked actors enabled by the previous cue. */
void St12_set_request_4_linked_trio_states(StgHdlRec *handler) {
    TitleCtl *scene = (TitleCtl *)handler;
    StgRec *actor;

    if (scene->record_frames == 0xA) {
        actor = PS1_P(StgRec, scene->slots[9]);
        actor->f09 = 1;
        actor->state = 0x14;
        actor = PS1_P(StgRec, scene->slots[10]);
        actor->f09 = 1;
        actor->state = 0x15;
        actor = PS1_P(StgRec, scene->slots[11]);
        actor->f09 = 1;
        actor->state = 0x16;
    }
}

void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *spawn_record);
extern u32 D_800BC7F0;
extern u8 St12_entry_scene_spawn_records[];
extern u8 St12_entry_scene_camera_commands[];
extern u8 St12_entry_scene_cues[];

/* Camera_init_scene_motion(0, 0, 0); D_800BC7F0 = PS1_A(St12_entry_scene_camera_commands); fA4 = PS1_A(St12_entry_scene_cues); then Scene_spawn_record on each of the 12 entries of St12_entry_scene_spawn_records (stride 0x14). */
void St12_init_entry_scene_records(StgHdlRec *controller) {
    u8 *entry;
    s32 i;

    Camera_init_scene_motion(0, 0, 0);
    i = 0;
    entry = St12_entry_scene_spawn_records;
    D_800BC7F0 = PS1_A(St12_entry_scene_camera_commands);
    controller->script_record = PS1_A(St12_entry_scene_cues);
    do {
        Scene_spawn_record(entry);
        i += 1;
        entry += 0x14;
    } while (i < 0xC);
}

/* When f08 is not 0xFF: calls the function in word 1 of the table at fA4 with obj. */
void Stg_run_row_handler(StgHdlRec *obj) {
    if (obj->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->script_record)[1])(obj);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32);
void Fade_start_task(u32);
void Sound_key_off_voices_15_to_23(void);
void Sound_stop_used_slots(void);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
extern s16 Fade_timer;
extern s8 D_800C3570[];
extern u8 D_800C3571[];

/* Loads and runs the entry scene after the player is ready. On
 * completion, sets the next player position and facing and
 * resets the player actor work. */
void St12_step_entry_scene(TitleCtl *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    switch (scene->state) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->fBD |= 0x10;
            Camera_init_scene_motion(0, 0, 0);
            scene->state++;
            player->f00 ^= 2;
        }
        break;

    case 1:
        Sound_stop_used_slots();
        Sound_key_off_voices_15_to_23();
        Cd_enqueue_4_id(0x20010015);
        scene->state++;
        break;

    case 2:
        if (Cd_is_reading() != 0) {
            scene->countdown = 5;
            scene->state++;
        }
        break;

    case 3:
        /* Rereading the timer preserves the match. Caching changes three instructions. */
        scene->countdown = scene->countdown - 1u;
        if (scene->countdown == 0) {
            scene->state++;
        }
        break;

    case 4:
        Fade_start_task(3);
        scene->state++;
        /* fallthrough */
    case 5:
        St12_init_entry_scene_records((StgHdlRec *)scene);
        scene->state++;
        /* fallthrough */
    case 6:
        if (Fade_timer == 0 && (*PS1_P(u8, scene->script_record) == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(0xA);
            scene->state = 0xA;
        }
        /* fallthrough */
    case 10:
        Stg_run_row_handler((StgHdlRec *)scene);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (scene->state == 0xA && Fade_timer == 0) {
            D_800C356C[0] = 2; /* stored first: the original loads the constant 2 before 0x13 (fixed store order) */
            Stage_request_stage = 0x13;
            D_800C3560[0] = 0x100;
            D_800C3562[0] = -0x61;
            D_800C3564[0] = 0x80;
            D_800C356A[0] = 0x800;
            D_800C3571[0] = 0xFF;
            Stage_request_entry = 2;
            D_800C356D[0] = 0;
            D_800C3570[0] = 2;
            scene->active = 0;
            player->savedFix.x = 0xFE0000;
            player->savedFix.y = 0xFF9F0000;
            player->savedFix.z = 0xBF0000;
            player->f00 |= 3;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout: complete saved vectors */
            player->savedRot.x = 0;
            player->savedRot.y = 0x804;
            player->savedRot.z = 0;
            Cd_enqueue_2(0, 1, 0);
            Actor_work_clear(Player_work);
        }
        break;
    }
}

extern u32 St12_colour_pulse_fx_handlers[];
extern u32 St12_colour_pulse_source_handlers[];

typedef void Fn8(u8 *);

/* Index: when the byte at 0xD is 0, St12_colour_pulse_source_handlers[byte 3], else St12_colour_pulse_fx_handlers[byte 8]; calls that function with obj. */
void StgFx_dispatch_source_or_child(ObjHdr *obj) {
    u32 fn;

    if (*(s8 *)((u8 *)obj + 0xD) == 0) { /* PS1-layout */
        fn = St12_colour_pulse_source_handlers[((StgFx *)obj)->f3];
    } else {
        fn = St12_colour_pulse_fx_handlers[((StgFx *)obj)->f08];
    }
    PS1_FN(Fn8, fn)((u8 *)obj);
}

/* When (f0B & 0xF) is 0: n = Pool_take_small_effect(); n: kind = 3, f2 = f0C, f3 = f3, f0C = f0C, f0D = 1, f0E, f1C, f1E and f20 copied from obj_bytes; f14 = 0x3D48000E when (s8)f0E is 7, else 0x3D48002E; f18 = 0x2E000000; f22 = 0xA0, f23 = 0x60, f24 = 0x10; f0B = 0x4E when n's f3 is 0, else 0xF0. Then when f0B >= 0x10: Pool_release_small_effect(obj_bytes). Finally f0B++. */
void Stg_colour_pulse_emit_step(u8 *obj_bytes) {
    StgFx *a = (StgFx *)obj_bytes;
    StgFx *n;

    if (!(a->f0B & 0xF)) {
        n = (StgFx *)Pool_take_small_effect();
        n->flag = 3;
        /* NEEDED (formlint plain variants): reread a->f0C x2 cached in a new local of the field's
         * own type: 7 differing lines, size 292 -> 284 B.
         */
        n->kind = a->f0C;
        n->f3 = a->f3;
        n->f0C = a->f0C;
        n->f0D = 1;
        n->f0E = a->f0E;
        n->f1C = a->f1C;
        n->f1E = a->f1E;
        n->f20 = a->f20;
        if ((s8)n->f0E == 7) {
            n->f14 = 0x3D48000E;
        } else {
            n->f14 = 0x3D48002E;
        }
        n->f18 = 0x2E000000;
        n->f22 = 0xA0;
        n->f23 = 0x60;
        n->f24 = 0x10;
        if (n->f3 == 0) {
            n->f0B = 0x4E;
        } else {
            n->f0B = 0xF0;
        }
    }
    if (a->f0B >= 0x10) {
        Pool_release_small_effect((u8 *)a);
    }
    a->f0B++;
}

extern s32 St12_colour_pulse_fade_steps[];

/* Switch on f3. 0: when f0B < 0x3F: when f0B < 0x21: f18 -= St12_colour_pulse_fade_steps[(s8)f0E] * 4; when f0B >= 0x3F: f18 += St12_colour_pulse_fade_steps[(s8)f0E] * 8. 1: when f0B >= 0xE1: f18 += St12_colour_pulse_fade_steps[(s8)f0E] * 8. Then f0B--; when it reaches 0: f08++. */
void Stg_colour_pulse_step(u8 *obj_bytes) {
    StgFx *fx = (StgFx *)obj_bytes;
    /* NEEDED (formlint plain variants): local timer: u8 -> u32: 3 differing lines, size 212 -> 204
     * B. local timer: u8 -> s32: 3 differing lines, size 212 -> 204 B.
     */
    u8 timer;

    switch (fx->f3) {
    case 0:
        /* NEEDED (formlint plain variants): reread fx->f0B x4 cached in a new local of the field's
         * own type: 22 differing lines, size 212 -> 188 B.
         */
        if (fx->f0B < 0x3FU) {
            if (fx->f0B < 0x21U) {
                /* NEEDED (formlint plain variants): reread fx->f0E x3 cached in a new local of the
                 * field's own type: 13 differing lines, size 212 -> 200 B.
                 */
                fx->f18 -= St12_colour_pulse_fade_steps[(s8)fx->f0E] * 4;
            }
        } else {
            fx->f18 += St12_colour_pulse_fade_steps[(s8)fx->f0E] * 8;
        }
        break;
    case 1:
        if (fx->f0B >= 0xE1U) {
            fx->f18 += St12_colour_pulse_fade_steps[(s8)fx->f0E] * 8;
        }
        break;
    }
    timer = fx->f0B - 1;
    fx->f0B = timer;
    if (timer == 0) {
        fx->f08 = fx->f08 + 1;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St12_defer_record_48_free_1298(u8 *rec) {
    Pool_release_small_effect(rec);
}

extern u32 St12_tile_cube_handlers[];

/* Dispatch the tile cube by f08. The state table waits on the event flag
 * and switches between the flattened and restored tile shapes. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St12_tile_cube_handlers[obj->f08])(obj);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (Model_table_entry on the model at +0x14) that receives eight words of (u, v) pairs (the UV rows, not colours) picked by the byte at +3. */
typedef struct {
    u8 flag;
    u8 pad01[2];
    u8 variant;
    u8 pad04[4];
    u8 mode;
    u8 pad09[3];
    s8 yaw_quarters;
    u8 pad0D[7];
    u32 model;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 uv_rows;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->uv_rows + (n)) = (v))
void Table_lookup_entry_stage(u8 *, u8 *);
u8 *Model_table_entry(u32, u32);
/* f00 |= 6; Table_lookup_entry_stage(obj, obj + 3); the words m[0..4] = 0x1000, 0, 0x1000, 0, 0x1000; RotMatrixY(f0C << 10, m); f40 = 0x808080; f08++; f44 = PS1_A(Model_table_entry(f14, 0x10000)). Switch on f03 (0..3): stores eight words at offsets 0x0, 0x4, 0xC, 0x10, 0x18, 0x1C, 0x24, 0x28 (relative to the address held in f44), with a different constant set for each case.
 * Slot 0 of the tile cube's seven-entry handler table St12_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *obj) {
    St05Cube *o = (St05Cube *)obj;

    o->flag |= 6;
    Table_lookup_entry_stage((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->yaw_quarters << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->mode = o->mode + 1;
    o->uv_rows = PS1_A(Model_table_entry(o->model, 0x10000));
    switch (o->variant) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

/* When Map_cell_tile(&f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is non-zero: f0B = 0x18, f08++.
 * Slot 1 of the tile cube's handler table St12_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *obj) {
    s32 a = Map_cell_tile((s16 *)&obj->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        obj->f0B = 0x18;
        obj->f08 = obj->f08 + 1;
    }
}

extern u8 St12_tile_vertex_0_v_offsets[];
extern u8 St12_tile_vertex_1_v_offsets[];
extern u8 St12_tile_vertex_2_v_offsets[];
extern u8 St12_tile_vertex_3_v_offsets[];

/* When f0B is non-zero: f0B--; the matrix at 0x18 is set by word stores (0x1C, 0x24 = 0; 0x18, 0x20, 0x28 = 0x1000), f20 = (f0B << 0xC) / 24, then RotMatrixY(signed byte at 0xC << 0xA, matrix at 0x18); then for i in 0..3, with prim = the word at 0x44 as a pointer + 0xC * i: prim[1], prim[3], prim[5] and prim[7] += St12_tile_vertex_0_v_offsets[4i], St12_tile_vertex_1_v_offsets[4i], St12_tile_vertex_2_v_offsets[4i] and St12_tile_vertex_3_v_offsets[4i]. When f0B is 0: f08++.
 * Slot 2 of the tile cube's handler table St12_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *obj) {
    StgFx *fx = (StgFx *)obj;
    s32 i;
    s32 tbl_off;
    s32 prim_off;
    u8 *prim;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger */

    if (fx->f0B != 0) {
        fx->f0B--;
        /* the matrix is initialised by word stores over pairs of halfwords (+0x18 .. +0x28); splitting the +0x18 word into its two matrix halfword stores changes 15 lines and the size */
        ((St05Cube *)obj)->m[1] = 0;
        obj->f24 = 0;
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        fx->f20 = (s32)((u32)fx->f0B << 0xC) / 24; /* the outer signed cast keeps the original signed division sequence; an all-unsigned division changes the code */
        RotMatrixY(((u32)(s32)obj->f0C) << 0xA, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout: matrix starts at +0x18 */
        /* separate offset counters (tbl_off = 4 * i, prim_off = 0xC * i) kept as the original computes them; offsets derived from i change 32 lines and the size */
        i = 0;
        tbl_off = 0;
        prim_off = 0;
        do {
            prim = PS1_P(u8, ((St05Cube *)obj)->uv_rows) + prim_off;
            prim[1] += St12_tile_vertex_0_v_offsets[tbl_off]; /* PS1-layout */
            i++;
            prim[3] += St12_tile_vertex_1_v_offsets[tbl_off]; /* PS1-layout */
            prim_off += 0xC;
            prim[5] += St12_tile_vertex_2_v_offsets[tbl_off]; /* PS1-layout */
            prim[7] += St12_tile_vertex_3_v_offsets[tbl_off]; /* PS1-layout */
            tbl_off += 4;
        } while (i < 4);
        return;
    }
    obj->f08++;
}

/* When Map_cell_tile(&f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is 0: f0B = 0, f08++.
 * Slot 3 of the tile cube's handler table St12_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *obj) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&obj->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        obj->f0B = 0;
        obj->f08 = obj->f08 + 1;
    }
}

/* When f0B < 0x18: f0B++; the matrix at 0x18 is set by word stores (0x1C, 0x24 = 0; 0x18, 0x20, 0x28 = 0x1000), f20 = (f0B << 0xC) / 24, then RotMatrixY(signed byte at 0xC << 0xA, matrix at 0x18); then for i in 0..3, with prim = the word at 0x44 as a pointer + 0xC * i: prim[1], prim[3], prim[5] and prim[7] -= St12_tile_vertex_0_v_offsets[4i], St12_tile_vertex_1_v_offsets[4i], St12_tile_vertex_2_v_offsets[4i] and St12_tile_vertex_3_v_offsets[4i]. Otherwise: f08 = 1.
 * Slot 4 of the tile cube's handler table St12_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *obj) {
    StgFx *fx = (StgFx *)obj;
    s32 i;
    s32 tbl_off;
    s32 prim_off;
    u8 *prim;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger */

    if (fx->f0B < 0x18U) {
        fx->f0B++;
        /* the matrix is initialised by word stores over pairs of halfwords (+0x18 .. +0x28); splitting the +0x18 word into its two matrix halfword stores changes 15 lines and the size */
        ((St05Cube *)obj)->m[1] = 0;
        obj->f24 = 0;
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        obj->f20 = 0x1000;
        obj->f28 = 0x1000;
        fx->f20 = (s32)((u32)fx->f0B << 0xC) / 24; /* the outer signed cast keeps the original signed division sequence; an all-unsigned division changes the code */
        RotMatrixY(((u32)(s32)obj->f0C) << 0xA, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout: matrix starts at +0x18 */
        /* separate offset counters (tbl_off = 4 * i, prim_off = 0xC * i) kept as the original computes them; an indexed for loop gets a pointer cursor */
        i = 0;
        tbl_off = 0;
        prim_off = 0;
        do {
            prim = PS1_P(u8, ((St05Cube *)obj)->uv_rows) + prim_off;
            prim[1] -= St12_tile_vertex_0_v_offsets[tbl_off]; /* PS1-layout */
            i++;
            prim[3] -= St12_tile_vertex_1_v_offsets[tbl_off]; /* PS1-layout */
            prim_off += 0xC;
            prim[5] -= St12_tile_vertex_2_v_offsets[tbl_off]; /* PS1-layout */
            prim[7] -= St12_tile_vertex_3_v_offsets[tbl_off]; /* PS1-layout */
            tbl_off += 4;
        } while (i < 4);
        return;
    }
    ((u8 *)obj)[8] = 1; /* PS1-layout */ /* through the byte pointer: via fx the store takes a0 instead of s0 */
}

/* Slot 5 of the tile cube table St12_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_5(StgRec *unused) {}

/* Slot 6 of the tile cube table St12_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_6(StgRec *unused) {}

/* Slot 0 of the model axes table St12_model_axes_handlers returns without updating the record. */
void St12_idle_model_axes_0(StgRec *unused) {}
