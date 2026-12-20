/* st14 (ST14.BIN): STAGE_LAKE_RUINS, the game's save label "Lake Ruins" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "plwork.h"
#include "ovl/stgrect.h"

s32 Chase_step_toward_player(void *, u8 *);
s32 Moji_start_stage_message(s32 slot, s32 entry);

void Stg_actor_reaction_turn_quarter(StgRec *arg0);


void St14_boss_enter_state_1(StgRec *arg0);

void Pool_defer_classC0_free(u8 *arg0);

void Pool_defer_class60_free(u8 *arg0);

void Pool_defer_class20_free(u8 *arg0);

void Pool_release_small_effect(u8 *arg0);

void Pool_defer_classE0_free(u8 *arg0);

extern u8 St14_pool_20_handler_rows[];
extern u8 St14_pool_40_handler_rows[];
extern u8 St14_pool_60_handlers[];
extern u8 St14_stage_effect_kind_handlers[];
extern u8 St14_pool_C0_handlers[];
extern u8 St14_pool_E0_handlers[];
/* Scratchpad words 0x58, 0x5C, 0x60, 0x64, 0x68, 0x6C = PS1_A(St14_pool_20_handler_rows), PS1_A(St14_pool_40_handler_rows), PS1_A(St14_pool_60_handlers), PS1_A(St14_stage_effect_kind_handlers), PS1_A(St14_pool_C0_handlers), PS1_A(St14_pool_E0_handlers). */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St14_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St14_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St14_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St14_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St14_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St14_pool_E0_handlers);
}

void Stg_apply_scene_area_locks(void);
extern u32 St14_entry_spawn_lists[], St14_entry_scratchpad50_words[], St14_entry_environment_block_indices[], St14_entry_map_rows[];
extern u8 St14_entry_environment_records[], St14_environment_blocks[];
extern s8 D_800C356D[], D_800B55FE[];
void Map_overlay_select_stage_row(s32);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50. D_800B55FE is set to 1 first.
 * Then the spawn list (Stage_spawn_entry_list) and the block and record the entry's tables name (Scene_apply_environment) are started and Map_overlay_select_stage_row(a table word (St14_entry_map_rows[entry])) runs and the controller's next step Stg_apply_scene_area_locks follows. */
/* FAKEMATCH(F354): the table word's address is taken early, before the 0x48 store, and read once after it (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;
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
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    D_800B55FE[0] = 1;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    /* device: early table pointer (F354), refused 2026-11-03 */
    extra = &St14_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St14_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St14_environment_blocks[St14_entry_environment_block_indices[entry] * 8], &St14_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(St14_entry_map_rows[D_800C1B61[0]]);
    Stg_apply_scene_area_locks();
}

extern u8 St14_scene_lock_slot_ids[];
extern u8 St14_area_lock_flag_rows[];
extern s8 D_800C1B62[];
extern s32 D_800989FC;
/* Scene_apply_area_lock_rows(St14_scene_lock_slot_ids, St14_area_lock_flag_rows + D_800C1B62[0] * 8); D_800989FC = 0. */
void Stg_apply_scene_area_locks(void) {
    Scene_apply_area_lock_rows(St14_scene_lock_slot_ids, St14_area_lock_flag_rows + D_800C1B62[0] * 8);
    D_800989FC = 0;
}

extern s8 D_800C1B61[];
extern u32 St14_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls the function in word (s8)D_800C1B61 of the table St14_area_handler_rows[D_800C1B62[0]] with D_800989F8.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St14_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

extern s16 D_800C1CA4[];

/* Entry 0 clears the Lake Ruins work halfword on its first step.
 * Starts transition mode 0 once scenario flag 0x7B0 is set. */
void St14_step_entry_0_flag_7B0_transition(StgRec *scene) {
    switch (scene->f04) {
    case 0:
        D_800C1CA4[0] = 0;
        scene->f04 = (scene->f04 + 1);
        break;
    case 1:
        if (Sce_flag_test(0x7B0) != 0) {
            Scene_start_transition(0);
        }
        break;
    }
}

/* When Sce_flag_test(0x7B0) != 0: Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* When Sce_flag_test(0x7B0) != 0: Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* Entry 3 clears the Lake Ruins work halfword on its first step.
 * Starts transition mode 0 once scenario flag 0x7B0 is set. */
void St14_step_entry_3_flag_7B0_transition(StgRec *scene) {
    switch (scene->f04) {
    case 0:
        D_800C1CA4[0] = 0;
        scene->f04 = (scene->f04 + 1);
        break;
    case 1:
        if (Sce_flag_test(0x7B0) != 0) {
            Scene_start_transition(0);
        }
        break;
    }
}

extern u8 St14_scene28_player_cell_box[];
extern u8 St14_scene28_lock_flags[];
extern u8 St14_flag50_lock_flags[];
extern u8 St14_scenes25_28_spawn_record[];
s32 St14_test_player_in_cell_box(u8 *);
u8 *Scene_spawn_record(u8 *rec);

/* Starts the scene record and waits for the two stage events that enter scenes 0x25 and 0x28.
 * Opens message 0x10 after flag 0x50 and advances to the finished state. */
void St14_step_scenes_25_and_28(StgRec *scene) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
        return;
    }
    switch (scene->f04) {
    case 0:
        if (Sce_flag_test(0x50) == 0) {
            Scene_spawn_record(St14_scenes25_28_spawn_record);
            scene->f04 += 1;
        } else {
            scene->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x27) != 0) {
            Scene_start_transition(0x25);
            scene->f04 += 1;
        }
        break;
    case 2:
        if (St14_test_player_in_cell_box(St14_scene28_player_cell_box) != 0) {
            Sce_flag_set(0x41);
            Scene_start_transition(0x28);
            Scene_apply_area_lock_rows(St14_scene_lock_slot_ids, St14_scene28_lock_flags);
            scene->f04 += 1;
        }
        break;
    case 3:
        if (Sce_flag_test(0x50) != 0) {
            Moji_start_stage_message(4, 0x10);
            Scene_apply_area_lock_rows(St14_scene_lock_slot_ids, St14_flag50_lock_flags);
            scene->f04 = 0xFF;
        }
        break;
    case 0xFF:
        break;
    }
}

/* A position halfword seen as a 512-unit cell index (the top 7 bits, signed) over the offset inside the cell (PS1-layout: the original
 * reads it as this signed bitfield, lhu then sll 16 / sra 25). */
typedef struct {
    s16 sub : 9;
    s16 cell : 7;
} StgCellCoord;
PS1_LAYOUT(StgCellCoord, 2);

/* Is the player inside the box of cells (bytes x, z as signed origin, then width and depth) that box points to? */
s32 St14_test_player_in_cell_box(u8 *box) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgCellCoord *px = (StgCellCoord *)((u8 *)pl + 0x14); /* PS1-layout: pl->pos.x */
    StgCellCoord *pz = (StgCellCoord *)((u8 *)pl + 0x18); /* PS1-layout: pl->pos.z */

    /* PS1-layout: box is a 4-byte record: s8 x, s8 z (the origin cell), u8 width, u8 depth */
    if ((u16)(px->cell - (s8)box[0]) < box[2] && (u16)(pz->cell - (s8)box[1]) < box[3]) {
        return 1;
    }
    return 0;
}

extern u32 St14_scene_25_phases[];

/* Runs the handler of a stage record: calls the function that the table St14_scene_25_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St14_scene_25_phases[obj->f04])(obj);
}

void Cd_enqueue_4_id(u32 id);
void Cd_enqueue_2(s32, s32, s32);
void Fade_start_task(u32);
void Sound_request_mix_fade(u8);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
void Pool_apply_flags(s32 a, s32 b);
s32 Actor_end_check(u8 *);
extern u8 D_80098788;
extern s16 Fade_timer[];
extern u32 D_800BC7F0;
extern u8 St14_scene_25_spawn_records[];
extern u8 St14_scene_25_camera_commands[];
extern u8 St14_scene_25_second_camera_commands[];
extern u8 St14_scene_25_scene_cues[];
extern u8 St14_scene_25_second_scene_cues[];

/* Switch on f05. 0: when Actor_end_check(Player_work) != 0: Sound_request_mix_fade(0x10), f05++. 1: when D_80098788 is 0: player f00 &= 0xFC; Pool_apply_flags(0x56, 5); Pool_apply_flags(0x28, 0x80); Camera_init_scene_motion(0, 0, 0); state = 2; word 0xC = 0; D_800BC7F0 = PS1_A(St14_scene_25_camera_commands); fA4 = PS1_A(St14_scene_25_scene_cues); Scene_spawn_record(St14_scene_25_spawn_records); Scene_spawn_record(St14_scene_25_spawn_records + 0x14); Camera_step_scene_script(); Scene_step_script_record(); f05++. 2: when Fade_timer[0] is 0: f05++; then Camera_step_scene_script(); Scene_step_script_record(). 3: Cd_enqueue_4_id(0x2001000C); Fade_start_task(1); Camera_step_scene_script(); Scene_step_script_record(); f05++. 4: when Cd_is_reading() != 0 and Fade_timer[0] is 0: Scene_reset_script_counters(); D_800BC7F0 = PS1_A(St14_scene_25_second_camera_commands); fA4 = PS1_A(St14_scene_25_second_scene_cues); f05 = 0; state &= 3; f04++; then Camera_step_scene_script(); Scene_step_script_record(). After the switch: when Scene_check_skip_request() != 0: state |= 1. */
void St14_start_scene_25(StgRec *rec) {
    u8 step; /* the f04 increment is read before the table stores and written last; the plain `f04 += 1` loads it after them */

    switch (rec->f05) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Sound_request_mix_fade(0x10);
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 1:
        if (D_80098788 == 0) {
            ((PL_WORK *)Player_work)->f00 &= 0xFC;
            Pool_apply_flags(0x56, 5);
            Pool_apply_flags(0x28, 0x80);
            Camera_init_scene_motion(0, 0, 0);
            rec->state = 2;
            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
            D_800BC7F0 = PS1_A(St14_scene_25_camera_commands);
            ((StgHdlRec *)rec)->script_record = PS1_A(St14_scene_25_scene_cues);
            Scene_spawn_record(St14_scene_25_spawn_records);
            Scene_spawn_record(St14_scene_25_spawn_records + 0x14);
            Camera_step_scene_script();
            Scene_step_script_record();
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 2:
        if (Fade_timer[0] == 0) {
            rec->f05 = rec->f05 + 1;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    case 3:
        Cd_enqueue_4_id(0x2001000C);
        Fade_start_task(1);
        Camera_step_scene_script();
        Scene_step_script_record();
        rec->f05 = rec->f05 + 1;
        break;
    case 4:
        if ((Cd_is_reading() != 0) && (Fade_timer[0] == 0)) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St14_scene_25_second_camera_commands);
            step = rec->f04 + 1;
            ((StgHdlRec *)rec)->script_record = PS1_A(St14_scene_25_second_scene_cues);
            rec->f05 = 0;
            rec->state = rec->state & 3;
            rec->f04 = step;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        rec->state = rec->state | 1;
    }
}

/* A phase of a title-style controller (f04 the phase, f05 the step, fA4 the callback record): with f08 0xFF it plays
 * Fade_start_task with 0xA and moves to the next phase; otherwise it calls the callback (second word of the fA4 record) and,
 * when state is 3, or when Scene_check_skip_request reports an input (setting the linked object f28's f08 to 2 if state bit 2 is set),
 * plays Fade_start_task with 8 and moves to the next phase. Ends with Camera_step_scene_script and Scene_step_script_record. */
void St14_run_scene_25_script(StgRec *ctl) {
    if (ctl->f08 == 0xFF) {
        Fade_start_task(0xA);
        ctl->f05 = 0;
        ctl->f04 = ctl->f04 + 1;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)ctl)->script_record)[1])((StgHdlRec *)ctl);
        if (ctl->state == 3) {
            PS1_P(StgRec, ctl->f28)->f08 = 2;
            Fade_start_task(8);
            ctl->f05 = 0;
            ctl->f04 = ctl->f04 + 1;
        } else if (Scene_check_skip_request() != 0) {
            if (ctl->state & 2) {
                PS1_P(StgRec, ctl->f28)->f08 = 2;
            }
            Fade_start_task(8);
            ctl->f05 = 0;
            ctl->f04 = ctl->f04 + 1;
        }
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

void Scene_add_fade_step(s32);
void Pool_defer_class40_free(u8 *arg0);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern u8 D_800A395C;

/* When Fade_timer[0] is 0, switch on f05. 0: Pool_defer_class40_free(the record at f24); f05++. 1: Cd_enqueue_2(0, 1, 0); Fog_first_setup(); D_800A395C = 1; Camera_reset_to_player(); Actor_work_clear(Player_work); player f00 |= 3; f05++. 2: Pool_apply_flags(0x56, 0xA); Sce_flag_set(0x529); Scene_add_fade_step(0xE); Sound_request_mix_fade(0x20); f00 = 0; Fade_start_task(2). Then, when state is non-zero: Camera_step_scene_script(); Scene_step_script_record(). */
void St14_finish_scene_25_and_set_flag_529(StgRec *rec) {
    s32 step;

    if (Fade_timer[0] == 0) {
        step = rec->f05;
        switch (step) {
        case 0:
            Pool_defer_class40_free(PS1_P(u8, rec->f24));
            rec->f05 = rec->f05 + 1;
            break;
        case 1:
            Cd_enqueue_2(0, 1, 0);
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            Actor_work_clear(Player_work);
            ((PL_WORK *)Player_work)->f00 |= 3;
            rec->f05 = rec->f05 + 1;
            break;
        case 2:
            Pool_apply_flags(0x56, 0xA);
            Sce_flag_set(0x529U);
            Scene_add_fade_step(0xE);
            Sound_request_mix_fade(0x20);
            rec->f00 = 0;
            Fade_start_task(2);
            break;
        }
    }
    if (rec->state != 0) {
        Camera_step_scene_script();
        Scene_step_script_record();
    }
}

/* Switch on f10. 0x5: on the record at f24: f09 = 1, state = 0. 0x43: the same with f09 = 2. 0x8D: the same with f09 = 3. 0xCD: state &= 1; the record at f28: f08 = 2. 0x39, 0x55, 0x48, 0x9, 0x19, 0x29: Sound_queue_command_at(0x90, &pos of the record at f24). */
void Stg_cue_linked_actor_phases_1_to_3(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *obj;

    switch (rec->f10) {
    case 0x5:
        obj = PS1_P(StgRec, rec->f24); /* rec->f24 is read 4 times, as the asm loads it: one cached local changes 20 differing lines, size 268 -> 264 B (formlint NEEDED) */
        obj->f09 = 1;
        obj->state = 0;
        return;
    case 0x43:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 2;
        obj->state = 0;
        return;
    case 0x8D:
        obj = PS1_P(StgRec, rec->f24);
        obj->f09 = 3;
        obj->state = 0;
        return;
    case 0xCD:
        rec->state = rec->state & 1;
        PS1_P(StgRec, rec->f28)->f08 = 2;
        return;
    case 0x39:
    case 0x55:
    case 0x48:
    case 0x9:
    case 0x19:
    case 0x29:
        obj = PS1_P(StgRec, rec->f24);
        Sound_queue_command_at(0x90, &obj->pos);
        return;
    }
}

/* St14_scene_25_second_scene_cues row 1 (word 3); St14_start_scene_25 installs the row table. This slot returns without changing the record. */
void St14_idle_scene_25_cue_01(StgHdlRec *unused) {}

/* When f10 is 0x1E: on the record at f24: f09 = 4, state = 0. */
void Stg_cue_linked_actor_phase_4(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *child;

    if (rec->f10 == 0x1E) {
        child = PS1_P(StgRec, rec->f24);
        child->f09 = 4;
        child->state = 0;
    }
}

extern u32 St14_scene_1B_phases[];

/* Runs the handler of a stage record: calls the function that the table St14_scene_1B_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St14_scene_1B_phases[obj->f04])(obj);
}
