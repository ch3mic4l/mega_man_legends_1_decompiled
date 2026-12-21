/* st16 (ST16.BIN): STAGE_FLUTTER_FLIGHT, the game's save label "STAGE16" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "ovl/stgrect.h"

void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);

void StgFx_step_growing_fade(StgFx *);

void StgFx_step_radial_fall(StgRec *);

void Pool_defer_class20_free(u8 *rec);

extern u8 St16_pool_20_handler_rows[];
extern u8 St16_pool_40_handler_rows[];
extern u8 St16_pool_60_handlers[];
extern u8 St16_effect_kind_handlers[];
extern u8 St16_pool_C0_handlers[];
extern u8 St16_pool_E0_handlers[];
extern s8 D_800B5320;
/* Stores the addresses of St16_pool_20_handler_rows, St16_pool_40_handler_rows, St16_pool_60_handlers, St16_effect_kind_handlers, St16_pool_C0_handlers and
 * St16_pool_E0_handlers, in that order, in the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and
 * +0x6C; then D_800B5320 = 0 (byte). */
/* Installs the six object-table addresses in scratchpad 0x58..0x6C
 * and clears D_800B5320. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St16_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St16_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St16_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St16_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St16_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St16_pool_E0_handlers);
    D_800B5320 = 0;
}

void Stg_clear_entry_word(void);
extern u32 St16_entry_backdrop_lists[], St16_entry_spawn_lists[], St16_entry_scratchpad50_words[], St16_entry_environment_indices[];
extern u8 St16_entry_environment_records[], St16_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356C, D_800C356D;
void Backdrop_load_layers(u32 *tab);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st16's copy of the family; the form of st15:Stg_entry_setup): the entry's rectangle goes to scratchpad 0x40..0x47 and its word to 0x48,
 * STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list; D_800B55FE is cleared; then Stage_spawn_entry_list, Scene_apply_environment, Map_overlay_select_stage_row(0) and
 * Stg_clear_entry_word follow. */
/* FAKEMATCH(F354): the table word's address is taken early, before the 0x48 store, and read once after it (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, St16_entry_backdrop_lists[D_800C1B61[0]]));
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
    extra = &St16_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St16_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St16_environment_blocks[St16_entry_environment_indices[entry] * 8], &St16_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    Stg_clear_entry_word();
}

extern s32 D_800989FC;

/* Sets the word D_800989FC to 0. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern u32 St16_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls the handler whose address is the word at index (s8)D_800C1B61[0] of the table at address
 * St16_area_handler_rows[(s8)D_800C1B62[0]], with D_800989F8 as the record. */
/* Proposed Stg_dispatch_entry: selects the stage/entry table by D_800C1B62/D_800C1B61 and dispatches
 * D_800989F8. Other overlay copies defer the family rename.

 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St16_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

void Scene_start_transition(s32 mode);

/* When f04 == 0: Scene_start_transition(0x31) and f04++. */
/* Starts transition mode 0x31 once for this entry handler, then advances f04.
 * Scene_start_transition initializes Scene_work when the player is alive. */
void Stg_begin_transition_31(StgRec *r) {
    if (r->f04 == 0) {
        Scene_start_transition(0x31);
        r->f04 = r->f04 + 1;
    }
}

/* The area table selects this empty callback.
 * St16_shared_area_scene_handlers word 1. */
void St16_step_area_01_idle(StgRec *unused) {}

/* When f04 == 0: Scene_start_transition(0x32) and f04++. */
/* Starts transition mode 0x32 once for this entry handler, then advances f04.
 * Scene_start_transition initializes Scene_work when the player is alive. */
void Stg_begin_transition_32(StgRec *r) {
    if (r->f04 == 0) {
        Scene_start_transition(0x32);
        r->f04 = r->f04 + 1;
    }
}

extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern u8 D_800C3570, D_800C3571;

/* Sets the request globals: D_800C356C = -1 (s8), Stage_request_stage = 0x10 (u8), Stage_request_entry = id (u8);
 * the halfwords D_800C3564, D_800C3562, D_800C3560 and D_800C356A = 0; D_800C356D = 0 (s8); the
 * bytes D_800C3571 and D_800C3570 = 0xFF. */
/* Queues request code 0x10 with id for the linked-record entry handlers.
 * Resets the D_800C356x request position, rotation and option fields; no calls. */
void Stg_request_10(s8 id) {
    D_800C356C = -1;
    Stage_request_stage = 0x10;
    Stage_request_entry = id;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* At f10 zero, clears mask 0x02 through f28 and puts the record at f24 in
 * state zero, phase one. Both flag stores address the same f28 byte;
 * the two links remain unidentified. */
void St16_cue_clear_flag_and_start_link_phase_1(StgStepHdl *h) {
    StgRec *rec = (StgRec *)h;

    if (rec->f10 == 0) {
        u8 *flags = PS1_P(u8, rec->f28);
        s32 cleared = *flags & -3;
        *flags = cleared;
        rec = PS1_P(StgRec, rec->f24);
        *flags = cleared & -3;
        rec->f09 = 1;
        rec->state = 0;
    }
}

/* At tick zero, posts request 1, clears two flags on one linked record and starts phase 1 on the other. */
void Stg_cue_flight_request_1(StgStepHdl *step) {
    StgRec *linked_24;
    StgRec *linked_28;

    if (((StgRec *)step)->f10 == 0) {
        Stg_request_10(1);
        linked_24 = PS1_P(StgRec, ((StgRec *)step)->f24);
        linked_24->f00 = linked_24->f00 & 0xFC;
        linked_28 = PS1_P(StgRec, ((StgRec *)step)->f28);
        linked_28->f09 = 1;
        linked_28->state = 1;
        linked_28->f00 = linked_28->f00 | 2;
    }
}

/* At tick eight, starts phase 2 and enables the linked f28 actor. */
void Stg_cue_linked_flight_phase_2(StgStepHdl *step) {
    StgRec *actor = (StgRec *)step;
    StgRec *linked;

    if (actor->f10 == 8) {
        linked = PS1_P(StgRec, actor->f28);
        linked->f09 = 2;
        linked->state = 1;
        linked->f00 = linked->f00 | 2;
    }
}

/* At tick zero, posts request 0, clears the linked f28 and f2C flags and starts phase 1 on the f24 record. */
void Stg_cue_flight_request_0(StgStepHdl *step) {
    StgRec *linked_bytes;
    u8 *flags_28;

    if (((StgRec *)step)->f10 == 0) {
        Stg_request_10(0);
        flags_28 = PS1_P(u8, ((StgRec *)step)->f28);
        *flags_28 &= 0xFC;
        linked_bytes = PS1_P(StgRec, ((StgRec *)step)->f2C);
        linked_bytes->f00 &= 0xFD;
        linked_bytes = PS1_P(StgRec, ((StgRec *)step)->f24);
        linked_bytes->f08 = 2;
        linked_bytes->f09 = 1;
        linked_bytes->state = 2;
        linked_bytes->f00 = linked_bytes->f00 | 3;
    }
}

void Fade_start_task(u32);
extern s16 Fade_timer[];

/* When the scene wait clears, posts request 2 and starts state 2, phase 1 on the f24 record. */
void Stg_cue_flight_request_2(StgStepHdl *step) {
    StgRec *linked_24;

    if ((((StgRec *)step)->f05 == 0) && (Fade_timer[0] == 0)) {
        Fade_start_task((u32)3);
        Stg_request_10(2);
        linked_24 = PS1_P(StgRec, ((StgRec *)step)->f24);
        linked_24->f08 = 2;
        linked_24->f09 = 1;
        linked_24->state = 5;
        ((StgRec *)step)->f05 = ((StgRec *)step)->f05 + 1;
    }
}

void Camera_init_scene_motion(s32 offset_x, s32 offset_y, s32 offset_z);
u8 *Scene_spawn_record(u8 *rec);
extern u32 D_800BC7F0;
extern u8 St16_first_flight_spawn_records[];
extern u8 St16_first_flight_camera_commands[];
extern u8 St16_first_flight_scene_cues[];

/* Camera_init_scene_motion(0, 0, 0); D_800BC7F0 = the address of St16_first_flight_camera_commands and fA4 = the address of
 * St16_first_flight_scene_cues; then three times Scene_spawn_record(rec) with rec starting at St16_first_flight_spawn_records and advancing by
 * 0x14 each time. */
void St16_start_camera_script_and_spawn_3_records(StgStepHdl *h) {
    s32 i;
    u8 *rec;

    Camera_init_scene_motion(0, 0, 0);
    i = 0;
    rec = St16_first_flight_spawn_records;
    D_800BC7F0 = PS1_A(&St16_first_flight_camera_commands);
    h->script_record = PS1_A(&St16_first_flight_scene_cues);
    do {
        Scene_spawn_record(rec);
        i += 1;
        rec += 0x14;
    } while (i < 3);
}

/* When f08 != 0xFF: calls the handler whose address is word 1 of the table at the address in fA4,
 * with the record. */
/* Proposed Stg_dispatch_entry_A_step: dispatches word 1 of the table at fA4 when f08 is not 0xFF.
 * Other overlay copies defer the family rename.
 */
void Stg_run_row_handler(StgStepHdl *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgStepFn, PS1_P(u32, h->script_record)[1])(h);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32 id);
void Sound_stop_used_slots(void);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Sce_flag_set(u32 n);
extern s8 D_800C1B8B;
extern u8 D_800C4C48[]; /* main's scene record */
extern s16 St16_first_flight_cd_load_pick;

/* Step machine on f04: waits for Actor_end_check on the player, picks one of the CD loads 0x20010010..12 by rand()
 * (pick in St16_first_flight_cd_load_pick; pick 2 sets the scene byte +0xA to 0xFF), waits for Cd_is_reading, counts two frames, then
 * each frame runs Stg_run_row_handler and the main updates; in state 0xA with Fade_timer clear it fills the D_800C356x
 * request block, clears f00 and calls Cd_enqueue_2(0, 1, 0). */
void Stg_step_first_flight_scene_transition(StgStepHdl *h) {
    u8 *scene = D_800C4C48;

    switch (h->state) {
    case 0:
        if (Actor_end_check((u8 *)&Player_work) == 0) {
            return;
        }
        Camera_init_scene_motion(0, 0, 0);
        h->state += 1;
        return;
    case 1:
        Sound_stop_used_slots();
        St16_first_flight_cd_load_pick = (rand() >> 8) & 3;
        scene[0xA] = 0;
        switch (St16_first_flight_cd_load_pick) {
        case 0:
            Cd_enqueue_4_id(0x20010010);
            break;
        case 1:
            Cd_enqueue_4_id(0x20010011);
            break;
        case 2:
            scene[0xA] = 0xFF;
            Cd_enqueue_4_id(0x20010012);
            break;
        case 3:
            Cd_enqueue_4_id(0x20010011);
            break;
        }
        h->state += 1;
        return;
    case 2:
        if (Cd_is_reading() == 0) {
            return;
        }
        h->countdown = 2;
        h->state += 1;
        return;
    case 3:
        *(u32 *)&h->countdown -= 1u; /* addiu wraps the counter's low word */
        if (h->countdown != 0) {
            return;
        }
        h->state += 1;
        return;
    case 4:
        Fade_start_task(2);
        h->state += 1;
    case 5:
        St16_start_camera_script_and_spawn_3_records(h);
        h->state += 1;
    case 6:
        if (Fade_timer[0] == 0) {
            if (*PS1_P(u8, h->script_record) == 0xFF || Scene_check_skip_request() != 0) {
                Fade_start_task(0xA);
                h->state = 0xA;
                Sce_flag_set(0x25);
            }
        }
    case 10:
        Stg_run_row_handler(h);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (h->state == 0xA && Fade_timer[0] == 0) {
            D_800C356C = 2;
            Stage_request_stage = 0x13;
            Stage_request_entry = 0xB;
            D_800C3560 = -0x40;
            D_800C3562 = -1;
            D_800C3564 = 0xC0;
            D_800C356A = 0x800;
            D_800C3571 = 0xFF;
            D_800C356D = 0;
            D_800C3570 = 2;
            h->active = 0;
            D_800C1B8B = 1;
            Cd_enqueue_2(0, 1, 0);
            Actor_work_clear((u8 *)&Player_work);
        }
        break;
    }
}

/* Sets the request globals as Stg_request_10 does, but with Stage_request_stage = 0xA: D_800C356C = -1,
 * Stage_request_entry = id, the halfwords D_800C3564, D_800C3562, D_800C3560 and D_800C356A = 0,
 * D_800C356D = 0, and the bytes D_800C3571 and D_800C3570 = 0xFF. */
void Stg_request_0A(s8 id) {
    D_800C356C = -1;
    Stage_request_stage = 0xA;
    Stage_request_entry = id;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* On the first tick, enables the linked actor and starts its phase 1. */
void Stg_cue_enable_second_flight_link(StgStepHdl *step) {
    StgRec *scene = (StgRec *)step;
    StgRec *linked;

    if (scene->f10 == 0) {
        linked = PS1_P(StgRec, scene->f24);
        linked->f09 = 1;
        linked->state = 0;
        linked->f00 = linked->f00 | 3;
    }
}

/* At entry, queues request 0x0A with id 1 and switches the two link
 * flags: clears bits 0 and 1 on the first and sets bit 1 on the second. */
void St16_cue_request_0A_and_switch_actor_flags(StgStepHdl *step) {
    StgRec *first;
    StgRec *second;

    if (((StgRec *)step)->f10 == 0) {
        Stg_request_0A(1);
        first = PS1_P(StgRec, ((StgRec *)step)->f24);
        first->f00 = first->f00 & 0xFC;
        second = PS1_P(StgRec, ((StgRec *)step)->f28);
        second->f00 = second->f00 | 2;
    }
}

/* The flight link cue table selects this empty callback.
 * St16_second_flight_scene_cues word 5. */
void St16_step_flight_link_cue_01_group_01_idle(StgStepHdl *unused) {}

/* Gate on f10 == 0: the records at f24/f28/f2C: f24 gets f09 = 2, state 0 and flags 3, f28/f2C lose flag 2; then the player's flag 1 is cleared.
 * Native fixture: src/pc/functest/st16_Stg_switch_linked_records.c. */
/* FAKEMATCH(D7, carry-temp, edited body): the Player_work pointer is formed at the top and used once after Stg_request_0A (D7, refused 2026-11-03), and t carries the f00 read across the f09 / state stores (carry-temp, refused 2026-11-02); functest st16_Stg_switch_linked_records */
void Stg_switch_linked_records(StgStepHdl *h) {
    StgRec *rec = (StgRec *)h;
    StgRec *a;
    StgRec *second;
    u32 t;
    s32 lock_clear = ~2; /* The original holds -3 across both flag clears (2026-11-03). */
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (rec->f10 == 0) {
        Stg_request_0A(2);
        a = PS1_P(StgRec, rec->f24);
        t = a->f00;
        a->f09 = 2;
        a->state = 0;
        t |= 3;
        a->f00 = t;
        second = PS1_P(StgRec, rec->f28);
        second->f00 &= lock_clear;
        a = PS1_P(StgRec, rec->f2C);
        a->f00 &= lock_clear;
        pl->f00 &= 0xFE;
    }
}

s32 Sce_flag_test(u32 n);

/* Starts phase 3 on the linked actor once the scene wait clears. In chapter 7 with flag 0x21 set, marks the script complete instead. */
void Stg_cue_linked_flight_phase_3(StgStepHdl *step) {
    StgRec *actor = (StgRec *)step;
    StgRec *linked;

    if (actor->f05 == 0) {
        if ((D_800C1B62[0] == 7) && (Sce_flag_test(0x21) != 0)) {
            *PS1_P(u8, step->script_record) = 0xFF;
            return;
        }
        if (Fade_timer[0] == 0) {
            Fade_start_task(3);
            Stg_request_0A(0);
            linked = PS1_P(StgRec, actor->f24);
            linked->f09 = 3;
            linked->state = 0;
            linked->f00 = linked->f00 | 3;
            actor->f05 = actor->f05 + 1;
        }
    }
}

extern u8 St16_second_flight_spawn_records[];
extern u8 St16_second_flight_camera_commands[];
extern u8 St16_second_flight_scene_cues[];

/* Selects the second flight scene's record and cue tables.
 * Loads the three scene records from St16_second_flight_spawn_records. */
void Stg_load_second_flight_scene_records(StgStepHdl *scene) {
    s32 index;
    u8 *script_record;

    index = 0;
    script_record = St16_second_flight_spawn_records;
    D_800BC7F0 = PS1_A(St16_second_flight_camera_commands);
    scene->script_record = PS1_A(St16_second_flight_scene_cues);
    do {
        Scene_spawn_record(script_record);
        index++;
        script_record += 0x14;
    } while (index < 3);
}

/* When f08 != 0xFF: calls the handler whose address is word 1 of the table at the address in fA4,
 * with the record. */
/* Proposed Stg_dispatch_entry_B_step: dispatches word 1 of the table at fA4 when f08 is not 0xFF.
 * Other overlay copies defer the family rename.
 */
void Stg_run_row_handler_b(StgStepHdl *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgStepFn, PS1_P(u32, h->script_record)[1])(h);
    }
}
