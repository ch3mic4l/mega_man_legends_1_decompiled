/* st06 (ST06.BIN): STAGE_CITY_HALL, the game's save label "City Hall" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgrect.h"
#include "stgqueue.h"
#include "ovl/st06_decls.h"
#include "ovl/stgrect.h"

/* Stores the addresses of St06_pool_20_handler_rows, St06_pool_40_handler_rows, St06_pool_60_handlers, St06_effect_kind_handlers, St06_pool_C0_handlers and
 * St06_pool_E0_handlers into the six scratchpad words at offsets 0x58 through 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St06_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St06_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St06_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St06_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St06_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St06_pool_E0_handlers);
}

extern u32 St06_entry_backdrop_lists[], St06_entry_spawn_lists[], St06_entry_scratchpad50_words[], St06_entry_environment_indices[];
extern u8 St06_entry_environment_records[], St06_environment_blocks[];
extern s8 D_800B55FE[];
void St06_setup_area_locks(void);

/* The draw set-up of the entry D_800C1B61 selects (the family skeleton, see st10 Stg_entry_setup). The entry-specific part: D_800B55FE becomes 1 for entry 2 of
 * scene D_800C1B62 == 0, else 0. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry, rec;
    Backdrop_load_layers(PS1_P(u32, St06_entry_backdrop_lists[D_800C1B61[0]]));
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
    off = STAGE_RECT_WORD(off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    if (D_800C1B62[0] == 0 && entry == 2) {
        D_800B55FE[0] = 1;
    } else {
        D_800B55FE[0] = 0;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St06_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St06_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment(&St06_environment_blocks[St06_entry_environment_indices[rec] * 8], &St06_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(0);
    St06_setup_area_locks();
}

void Scene_clear_spawned_actor_tracking(void);
void Scene_apply_area_lock_rows(u8 *tab_a, u8 *tab_b);
extern u8 St06_area_lock_ids[];
extern u8 St06_area_lock_flag_rows[];

/* The end of Stg_entry_setup, like st03's Stg_setup_area_locks: clears the spawned-actor tracking and applies the scene's lock row
 * of St06_area_lock_flag_rows (Scene_apply_area_lock_rows); in scene 0 flag 1 (else flag 2) applies the override row 13 (else 12). Clears D_800989FC. */
void St06_setup_area_locks(void) {
    u8 *keys = St06_area_lock_ids;  /* the original keeps the table and the byte's address in registers across the calls, the table first */
    s8 *sel = D_800C1B62;

    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows(keys, *sel * 8 + St06_area_lock_flag_rows);
    if (*sel == 0) {
        if (Sce_flag_test(1U) != 0) {
            Scene_apply_area_lock_rows(keys, St06_area_lock_flag_rows + 0x68);
        } else if (Sce_flag_test(2U) != 0) {
            Scene_apply_area_lock_rows(keys, St06_area_lock_flag_rows + 0x60);
        }
    }
    D_800989FC = 0;
}

/* When Sce_flag_test(0x1FF) is 0, calls St06_flag_1FF_clear_entry_handlers[D_800C1B61[0]](&D_800989F8). When it is nonzero, calls the handler St06_area_handler_rows[D_800C1B62[0]][D_800C1B61[0]](&D_800989F8). */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FFU) == 0) {
        PS1_FN(TitleFnR, St06_flag_1FF_clear_entry_handlers[D_800C1B61[0]])(&D_800989F8);
    }
    if (Sce_flag_test(0x1FFU) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, St06_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}

/* Switch on f04. Case 0: Sce_flag_test(0x47) set: St06_spawn_list_into_slots(1), f04 = 0xFF; else Sce_flag_test(2) set: Scene_start_transition(0x62), Sce_flag_set(0x47), f04 = 0xFF; else St06_spawn_list_into_slots(0), f04 = 1. Case 1: for the two records St06_spawned_slot_3_actor (f03 = 1) and St06_spawned_slot_4_actor (f03 = 0): f04 = 3 and the words at +0x8 and +0xC cleared; f04 = 2. Case 2: when Sce_flag_test(0x605) is set, Scene_start_transition(0xD), SCENE_STATE_BYTE = 0, f04 = 3. */
/* Select the opening scene setup by story progress, then wait for event
 * 0x605 to start scene 0. */
void Stg_city_hall_step_opening_scene_trigger(TitleCtl *controller) {
    StgRec *stage = (StgRec *)controller;
    StgRec *actor;

    switch (stage->f04) {
    case 0:
        if (Sce_flag_test(0x47) != 0) {
            St06_spawn_list_into_slots(1);
            stage->f04 = 0xFF;
        } else if (Sce_flag_test(2) != 0) {
            Scene_start_transition(0x62);
            Sce_flag_set(0x47);
            stage->f04 = 0xFF;
        } else {
            St06_spawn_list_into_slots(0);
            stage->f04 = 1;
        }
        break;
    case 1:
        actor = PS1_P(StgRec, St06_spawned_slot_3_actor);
        actor->f03 = 1;
        actor->f04 = 3;
        STG_SET_BYTE_QUAD(actor->f08, actor->f09, actor->state, actor->f0B, 0, 0, 0, 0); /* a word over f08..f0B */
        STG_SET_BYTE_QUAD(actor->f0C, actor->f0D, actor->f0E, actor->f0F, 0, 0, 0, 0); /* a word over f0C..f0F */
        actor = PS1_P(StgRec, St06_spawned_slot_4_actor);
        actor->f04 = 3;
        actor->f03 = 0;
        STG_SET_BYTE_QUAD(actor->f08, actor->f09, actor->state, actor->f0B, 0, 0, 0, 0); /* a word over f08..f0B */
        STG_SET_BYTE_QUAD(actor->f0C, actor->f0D, actor->f0E, actor->f0F, 0, 0, 0, 0); /* a word over f0C..f0F */
        stage->f04 = 2;
        break;
    case 2:
        if (Sce_flag_test(0x605) != 0) {
            Scene_start_transition(0xD);
            SCENE_STATE_BYTE = 0;
            stage->f04 = 3;
        }
        break;
    }
}

/* When f04 is 0: if Sce_flag_test(0x2C) is clear, then with Sce_flag_test(2) set calls St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records), else Sce_flag_set(2) and Scene_start_transition(0xB). Then f04 = 0xFF. */
void St06_spawn_pair_or_start_scene_B_once(TitleCtl *h) {
    StgRec *stg = (StgRec *)h;
    if (stg->f04 == 0) {
        if (Sce_flag_test(0x2CU) == 0) {
            if (Sce_flag_test(2U) != 0) {
                St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records);
            } else {
                Sce_flag_set(2U);
                Scene_start_transition(0xB);
            }
        }
        stg->f04 = 0xFF;
    }
}

void Scene_update_paired_slot_flags(s32 slot, s32 enable_primary, s32 enable_secondary);
u8 *Pool_take_classC0_object(void);

/* Switch on f04. Case 0: when Sce_flag_test(0x641) is set, f04 = 2; else Scene_update_paired_slot_flags(5, 1, 0), Scene_update_paired_slot_flags(0, 1, 0), Sce_flag_set(0x620), Scene_start_transition(0xF), o = Pool_take_classC0_object(), when o is not NULL then o->f00 = 1, o->f02 = 8; f04 = 1. Case 1: Sce_flag_test(0x621) set: Scene_start_transition(0x10); else when Sce_flag_test(0x640) is set: if Sce_flag_test(0x630) is clear, Sce_flag_set(0x641) and Scene_start_transition(0x11); f04 = 2. Case 2: Scene_start_transition(0x13), f04 = 0xFF. */
/* Queue the City Hall raid intro and advance its scenes on the raid flags.
 * Finish with scene 0x13 in the Mayor's office. */
void Stg_city_hall_step_raid_scenes(TitleCtl *controller) {
    StgRec *stage = (StgRec *)controller;
    StgRec *raid_actor;

    switch (stage->f04) {
    case 0:
        if (Sce_flag_test(0x641) != 0) {
            stage->f04 = 2;
            return;
        }
        Scene_update_paired_slot_flags(5, 1, 0);
        Scene_update_paired_slot_flags(0, 1, 0);
        Sce_flag_set(0x620);
        Scene_start_transition(0xF);
        raid_actor = (StgRec *)Pool_take_classC0_object();
        if (raid_actor != NULL) {
            raid_actor->f00 = 1;
            raid_actor->f02 = 8;
        }
        stage->f04 = 1;
        break;
    case 1:
        if (Sce_flag_test(0x621) != 0) {
            Scene_start_transition(0x10);
            return;
        }
        if (Sce_flag_test(0x640) != 0) {
            if (Sce_flag_test(0x630) == 0) {
                Sce_flag_set(0x641);
                Scene_start_transition(0x11);
            }
            stage->f04 = 2;
        }
        break;
    case 2:
        Scene_start_transition(0x13);
        stage->f04 = 0xFF;
        break;
    }
}

/* When f04 is 0: if Sce_flag_test(0x630) is clear, Sce_flag_set(0x630) and Scene_start_transition(0x12). Then f04 = 0xFF. */
void St06_start_scene_12_once_by_flag_630(TitleCtl *h) {
    if (((StgRec *)h)->f04 == 0) {
        if (Sce_flag_test(0x630) == 0) {
            Sce_flag_set(0x630);
            Scene_start_transition(0x12);
        }
        ((StgRec *)h)->f04 = 0xFF;
    }
}

/* Area 0 handler of the City Hall area table St06_chapter_1_area_handlers (St06_area_handler_rows[1]): on its first step (f04 = 0) spawns list 2
 * through St06_spawn_list_into_slots and marks the step 0xFF (done), then starts slot actor 3 when the map cell under point St06_slot_probe_point_a
 * has attribute 0x4B (Map_cell_tile_attr), else slot 2. Starting a slot (Stg_run_queued_obj_slot) sets its actor's f08 to 2 and runs its
 * class handler. */
void St06_spawn_area_list_02_and_start_slot_actor(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        St06_spawn_list_into_slots(2);
        area->f04 = 0xFF;
        Stg_run_queued_obj_slot(Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_a)) == 0x4B ? 3 : 2);
    }
}

/* Slot 1 of the area handler table St06_chapter_1_area_handlers (slot 4 is the copy St06_start_scene_1A_or_spawn_pair_once_b, identical asm). */
/* When f04 is 0: if Sce_flag_test(0x13) is clear: with Sce_flag_test(0x10) set, Sce_flag_set(0x13) and Scene_start_transition(0x1A); else with Sce_flag_test(0x2C) set, St06_spawn_actor_pair_from_sources(St06_cutscene_spawn_records + 0x50), else St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records). If Sce_flag_test(0x13) is set, St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records). Then f04 = 0xFF. */
void St06_start_scene_1A_or_spawn_pair_once_a(TitleCtl *h) {
    StgRec *stg = (StgRec *)h;

    if (stg->f04 == 0) {
        if (Sce_flag_test(0x13U) == 0) {
            if (Sce_flag_test(0x10U) != 0) {
                Sce_flag_set(0x13U);
                Scene_start_transition(0x1A);
            } else {
                if (Sce_flag_test(0x2CU) != 0) {
                    St06_spawn_actor_pair_from_sources(St06_cutscene_spawn_records + 0x50); /* PS1-layout: spawn record 4 of 0x14 bytes */
                } else {
                    goto title_default;
                }
            }
        } else {
title_default:
            St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records);
        }
        stg->f04 = 0xFF;
    }
}

/* Slot 4 of the area handler table St06_chapter_1_area_handlers (slot 1 is St06_start_scene_1A_or_spawn_pair_once_a). */
/* Same body as St06_start_scene_1A_or_spawn_pair_once_a: when f04 is 0: if Sce_flag_test(0x13) is clear: with Sce_flag_test(0x10) set, Sce_flag_set(0x13) and Scene_start_transition(0x1A); else with Sce_flag_test(0x2C) set, St06_spawn_actor_pair_from_sources(St06_cutscene_spawn_records + 0x50), else St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records). If Sce_flag_test(0x13) is set, St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records). Then f04 = 0xFF. */
void St06_start_scene_1A_or_spawn_pair_once_b(TitleCtl *h) {
    StgRec *stg = (StgRec *)h;

    if (stg->f04 == 0) {
        if (Sce_flag_test(0x13U) == 0) {
            if (Sce_flag_test(0x10U) != 0) {
                Sce_flag_set(0x13U);
                Scene_start_transition(0x1A);
            } else {
                if (Sce_flag_test(0x2CU) != 0) {
                    St06_spawn_actor_pair_from_sources(St06_cutscene_spawn_records + 0x50); /* PS1-layout: spawn record 4 of 0x14 bytes */
                } else {
                    goto title_default;
                }
            }
        } else {
title_default:
            St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records);
        }
        stg->f04 = 0xFF;
    }
}

/* Area 0 handler of the City Hall area tables St06_chapter_2_area_handlers, St06_chapter_3_area_handlers, St06_chapter_4_area_handlers and St06_chapter_5_area_handlers (St06_area_handler_rows[2 to 5]):
 * on its first step (f04 = 0) spawns list 3 through St06_spawn_list_into_slots, then starts slot actor 3 when the map cell under point
 * St06_slot_probe_point_a has attribute 0x4B (Map_cell_tile_attr), else slot 2; slot 5 also starts unless the cell under St06_slot_probe_point_b is 0x4B.
 * Starting a slot (Stg_run_queued_obj_slot) sets its actor's f08 to 2 and runs its class handler. Then it marks the step 0xFF. */
void St06_spawn_area_list_03_and_start_slot_actors(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        St06_spawn_list_into_slots(3);
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_a)) == 0x4B) {
            Stg_run_queued_obj_slot(3);
        } else {
            Stg_run_queued_obj_slot(2);
        }
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_b)) != 0x4B) {
            Stg_run_queued_obj_slot(5);
        }
        area->f04 = 0xFFU;
    }
}

/* Area step with nothing to spawn: while f04 is 0, sets f04 to 0xFF, the done mark that the spawn-once
 * steps (St<unit>_spawn_list_set_FF_*) set after Scene_spawn_list. Area step tables: St06_chapter_2_area_handlers and its seven siblings to St06_chapter_10_area_handlers, slots 1 and 4. */
void Stg_area_step_mark_done(TitleCtl *h) {
    StgRec *stg = (StgRec *)h;
    if (stg->f04 == 0) {
        stg->f04 = 0xFF;
    }
}

/* Area 0 handler of the City Hall area table St06_chapter_6_area_handlers (St06_area_handler_rows[6 and 7]): on its first step (f04 = 0) spawns list 4 through St06_spawn_list_into_slots,
 * then starts slot actor 5 when the map cell under point St06_slot_probe_point_a has attribute 0x4B (Map_cell_tile_attr), else slot 1;
 * slot 3 also starts unless the cell under St06_slot_probe_point_c is 0x4B. Starting a slot (Stg_run_queued_obj_slot) sets its actor's f08 to 2
 * and runs its class handler. Then it marks the step 0xFF (done). */
void St06_spawn_area_list_04_and_start_slot_actors(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        St06_spawn_list_into_slots(4);
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_a)) == 0x4B) {
            Stg_run_queued_obj_slot(5);
        } else {
            Stg_run_queued_obj_slot(1);
        }
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_c)) != 0x4B) {
            Stg_run_queued_obj_slot(3);
        }
        area->f04 = 0xFFU;
    }
}

/* Area 0 handler of the City Hall area table St06_chapter_8_area_handlers (St06_area_handler_rows[8]): on its first step (f04 = 0) spawns list 5 through St06_spawn_list_into_slots,
 * then starts slot actor 5 when the map cell under point St06_slot_probe_point_a has attribute 0x4B (Map_cell_tile_attr), else slot 1;
 * slot 3 also starts unless the cell under St06_slot_probe_point_c is 0x4B. Starting a slot (Stg_run_queued_obj_slot) sets its actor's f08 to 2
 * and runs its class handler. Then it marks the step 0xFF (done). */
void St06_spawn_area_list_05_and_start_slot_actors(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        St06_spawn_list_into_slots(5);
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_a)) == 0x4B) {
            Stg_run_queued_obj_slot(5);
        } else {
            Stg_run_queued_obj_slot(1);
        }
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_c)) != 0x4B) {
            Stg_run_queued_obj_slot(3);
        }
        area->f04 = 0xFFU;
    }
}

/* Area 0 handler of the City Hall area table St06_chapter_9_area_handlers (St06_area_handler_rows[9]): on its first step (f04 = 0) spawns list 6 through St06_spawn_list_into_slots,
 * then starts slot actor 5 when the map cell under point St06_slot_probe_point_a has attribute 0x4B (Map_cell_tile_attr), else slot 1;
 * slot 3 also starts unless the cell under St06_slot_probe_point_c is 0x4B. Starting a slot (Stg_run_queued_obj_slot) sets its actor's f08 to 2
 * and runs its class handler. Then it marks the step 0xFF (done). */
void St06_spawn_area_list_06_and_start_slot_actors(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        St06_spawn_list_into_slots(6);
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_a)) == 0x4B) {
            Stg_run_queued_obj_slot(5);
        } else {
            Stg_run_queued_obj_slot(1);
        }
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_c)) != 0x4B) {
            Stg_run_queued_obj_slot(3);
        }
        area->f04 = 0xFFU;
    }
}

/* Area 0 handler of the City Hall area table St06_chapter_10_area_handlers (St06_area_handler_rows[10]): on its first step (f04 = 0) spawns list 7 through St06_spawn_list_into_slots,
 * then starts slot actor 5 when the map cell under point St06_slot_probe_point_a has attribute 0x4B (Map_cell_tile_attr), else slot 1;
 * slot 3 also starts unless the cell under St06_slot_probe_point_c is 0x4B. Starting a slot (Stg_run_queued_obj_slot) sets its actor's f08 to 2
 * and runs its class handler. Then it marks the step 0xFF (done). */
void St06_spawn_area_list_07_and_start_slot_actors(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        St06_spawn_list_into_slots(7);
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_a)) == 0x4B) {
            Stg_run_queued_obj_slot(5);
        } else {
            Stg_run_queued_obj_slot(1);
        }
        if (Map_cell_tile_attr(&PS1_RAM_REF(s32, St06_slot_probe_point_c)) != 0x4B) {
            Stg_run_queued_obj_slot(3);
        }
        area->f04 = 0xFFU;
    }
}

/* Area 0 of the City Hall flag table St06_flag_1FF_clear_entry_handlers (Stg_area_handler_run), a Stg_flag_1FF_set variant: on its first step, with scene
 * flag 0x236 set it sets flags 0x7E1, 0x7E3, 0x7E4 and 0x7E5, and with 0x243, 0x244 or 0x245 set before scene 0xB it starts
 * transition 0x59. It always sets 0x1FF and returns 0. */
s32 St06_flag_1FF_set_with_flags_7E1_7E5(TitleCtl *h) {
    StgRec *stg = (StgRec *)h;
    if (stg->f04 == 0) {
        if (Sce_flag_test(0x236U) != 0) {
            Sce_flag_set(0x7E1U);
            Sce_flag_set(0x7E3U);
            Sce_flag_set(0x7E4U);
            Sce_flag_set(0x7E5U);
        }
        if (((Sce_flag_test(0x245U) != 0) || (Sce_flag_test(0x243U) != 0) || (Sce_flag_test(0x244U) != 0)) && (D_800C1B62[0] < 0xB)) {
            Scene_start_transition(0x59);
        }
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

/* On-disc source record St06_scene_2_spawn_source (0x1C bytes). */
typedef struct {
    u8 pad0;
    u8 kind;
    u8 sub;
    u8 pad3;
    u8 f04;
    u8 pad5[3];
    u32 f08;
    StgPos pos;
    u8 tail[8];
} St06SpawnSource;
PS1_LAYOUT(St06SpawnSource, 0x1C);
STATIC_ASSERT(STG_OFF(St06SpawnSource, f08) == 0x8, st06_spawn_source_off_f08);
STATIC_ASSERT(STG_OFF(St06SpawnSource, pos) == 0xC, st06_spawn_source_off_pos);
extern St06SpawnSource St06_scene_2_spawn_source;
void St06_spawn_actor_from_source(St06SpawnSource *);

/* Areas 1 and 4 of the flag table St06_flag_1FF_clear_entry_handlers, a Stg_flag_1FF_set variant: from scene 2 on it spawns the actor of the source
 * record St06_scene_2_spawn_source (St06_spawn_actor_from_source). It always sets 0x1FF and returns 0. */
s32 St06_flag_1FF_set_with_scene_2_spawn(TitleCtl *ctl) {
    if (D_800C1B62[0] >= 2) {
        St06_spawn_actor_from_source(&St06_scene_2_spawn_source);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (Sce_flag_set), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(TitleCtl *ctl) {
    Sce_flag_set(0x1FF);
    return 0;
}

typedef struct {
    u8 pad00, kind, sub, pad03[5];
    u32 f08;
    StgPos pos;
} St06SpawnPairSource;
PS1_LAYOUT(St06SpawnPairSource, 0x14);
STATIC_ASSERT(STG_OFF(St06SpawnPairSource, pos) == 0xC, st06_spawn_pair_pos_offset);

/* Allocates up to two actors, using one 0x14-byte source record and one slot per attempt. */
/* FAKEMATCH(ps1-split, edited body): registered packed position read and byte-quad store reproduce the original widths (2026-11-19). */
void St06_spawn_actor_pair_from_sources(u8 *base) {
    s32 i;
    St06SpawnPairSource *src;
    StgRec *d;
    StgMove *m;
    StgPos *p;

    src = (St06SpawnPairSource *)base;
    for (i = 0; i < 2; i++) {
        d = (StgRec *)Pool_take_class20_actor();
        if (d != NULL) {
            m = (StgMove *)d;
            p = &src->pos;
            St06_actor_pair[i] = PS1_A(d);
            d->f00 = 1;
            d->f02 = src->kind;
            d->f04 = src->sub;
            d->f03 = 1;
            STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y));
            PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, src->f08);
            d->pos.z = p->z;
            m->rot.y = p->w;
            m->fix.x = (s32)((u32)p->x << 16);
            m->fix.y = (s32)((u32)p->y << 16);
            m->fix.z = (s32)((u32)p->z << 16); /* p->z is read again here: caching it in a local changes 27 lines and shrinks the function from 244 to 232 bytes */
        }
        src++;
    }
}

/* Like one pass of St06_spawn_actor_pair_from_sources on the source record arg0, without the slot store: d = Pool_take_class20_actor(); when not NULL, f00 = 1, f02 = src f01, f04 = src f02, f03 = src f04, the word at d+0x14 = the word at src+0xC, the word at d+0xC = the word at src+0x8, pos.z = the u16 z of the StgPos at src+0xC, rot.y = its w, fix.x/y/z = the StgPos x/y/z << 16. */
/* FAKEMATCH(ps1-split, edited body): packed position load and byte-quad store use defined PC field accesses (split-store ruling 2026-11-19); linked comparison and the assembly-derived st06_St06_spawn_actor_from_source fixture cover allocation, overlap and shifts. */
void St06_spawn_actor_from_source(St06SpawnSource *src_ptr) {
    StgRec *d;
    StgMove *m;
    StgPos *p;
    u32 packed;

    d = (StgRec *)Pool_take_class20_actor();
    if (d != NULL) {
        m = (StgMove *)d;
        p = &src_ptr->pos;
        d->f00 = 1;
        d->f02 = src_ptr->kind;
        d->f04 = src_ptr->sub;
        d->f03 = src_ptr->f04;
        STG_SET_HALF_PAIR_WORD(d->pos.x, d->pos.y, PS1_GET_HALF_PAIR_WORD(p->x, p->y));
        packed = src_ptr->f08;
        PS1_SET_BYTE_QUAD_WORD(d->f0C, d->f0D, d->f0E, d->f0F, packed);
        /* NEEDED: Caching the source Z coordinate changes 18 lines (188 -> 176 B). */
        d->pos.z = p->z;
        m->rot.y = p->w;
        m->fix.x = (s32)((u32)p->x << 16);
        m->fix.y = (s32)((u32)p->y << 16);
        m->fix.z = (s32)((u32)p->z << 16);
    }
}

/* Pool_defer_class20_free on both records stored in St06_actor_pair. */
void St06_release_record_pair(void) {
    Pool_defer_class20_free(PS1_P(u8, St06_actor_pair[0]));
    Pool_defer_class20_free(PS1_P(u8, St06_actor_pair[1]));
}

/* When f04 is 0, Stg_city_hall_setup_sprite_dialogue(r); otherwise Stg_city_hall_step_sprite_dialogue(r). */
void St06_setup_or_step_sprite_dialogue(StgRec *r) {
    if (r->f04 == 0) {
        Stg_city_hall_setup_sprite_dialogue(r);
        return;
    }
    Stg_city_hall_step_sprite_dialogue((TitleCtl *)r);
}

extern u8 St06_sprite_dialogue_start_scene_cues[];
extern u32 St06_sprite_dialogue_camera_list_0;

/* The handler of the title record's first scene (states f05 0 and 1): state 0 resets the request lists and the animation set, keeps the record's objects f24 and f28
 * for St06_release_record_pair and starts state 1, which waits for Actor_end_check on the player and then places it (kind 3, saved position (0, -1, -0x8C), saved heading 0x800,
 * velocity bit 0x10) and moves the record on to f04 + 1. The rest of the frame is Camera_step_scene_script and Scene_step_script_record.
 * Matching form: the words +0xA4, +0x24 and +0x28 of the record are reached through a byte-offset cast, not the struct members: cc1 then does not move the stores
 * across the global stores around them (the member form hoists the +0xA4 store and loads both words first, 12 differing lines). */
/* Prepare the dialogue and its two sprite references, then stage the player.
 * The byte-offset accesses at +0xA4, +0x24 and +0x28 preserve the load and
 * store order around the globals (the member form differs by 12 lines). */
void Stg_city_hall_setup_sprite_dialogue(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->f05) {
    case 0:
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = St06_sprite_dialogue_camera_list_0;
        *(u32 *)((u8 *)controller + 0xA4) = PS1_A(St06_sprite_dialogue_start_scene_cues); /* PS1-layout */
        Scene_spawn_record(St06_actor_pair_spawn_records);
        Scene_spawn_record(St06_actor_pair_spawn_records + 0x14);
        St06_actor_pair[0] = *(u32 *)((u8 *)controller + 0x24); /* PS1-layout */
        St06_actor_pair[1] = *(u32 *)((u8 *)controller + 0x28); /* PS1-layout */
        controller->state = 0;
        controller->f0B = 0;
        STG_SET_BYTE_QUAD(controller->f0C, controller->f0D, controller->f0E, controller->f0F, 0, 0, 0, 0); /* a word over f0C..f0F */
        controller->f05 += 1;
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->savedPos.y = -1;
            player->savedPos.z = -0x8C;
            player->savedRot.y = 0x800;
            player->f448 = 0x30;
            player->savedPos.x = 0;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->fBD |= 0x10;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 16;
            player->savedFix.y = (u32)(s32)player->savedPos.y << 16;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
            controller->f05 = 0;
            controller->f04 += 1;
        }
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u8 St06_sprite_dialogue_scene_cues[];
extern u32 St06_sprite_dialogue_camera_list_1;
extern u32 St06_sprite_dialogue_camera_list_2;
extern u32 St06_sprite_dialogue_camera_list_3;

/* The state machine of an opening scene controlled by TitleCtl `h` (two sprite objects, h->obj and h->f28; the step number is h->sub, 0..22; the scene is not
 * identified). Steps 0, 1, 4, 7, 14 and 17 run word 1 of the current callback record h->cb on the controller; step 0 moves on when D_800C1B11 is 2 and both sprite objects
 * have started (f08), the others when the record's first byte is 0xFF (step 4 clears bit 1 of the player's f00, step 7 sets it). Steps 3, 6, 13 and 16 wait for pad bit 27 of
 * D_80098A58 to clear and then, like step 0, call Scene_reset_script_counters and select a new D_800BC7F0 value and the record St06_sprite_dialogue_scene_cues (step 16 also clears the player byte +0x448); steps 9 and
 * 11 only wait for the pad bit. Steps 2, 5, 8, 10, 12, 15 and 18 start one of the sounds Moji_start_stage_message(0, 0xC..0x12) and note which sprite object (h->f0A, 1 or 2) speaks.
 * Step 19 sets f0B bit 7 and, when the pad bit is clear, goes to 21; step 20 waits for Fade_timer to reach 0, calls Fade_start_task(1) and goes on; step 21 waits for it again;
 * step 22 shuts the scene down (frees both sprite objects, runs St06_spawn_actor_pair_from_sources, clears h->f00). Pad bit 21 sets the speaking object's animation (fAC = 8, fAD = 0xFF), and an event
 * (Scene_check_skip_request) with f0B bit 7 clear jumps to step 20 and sets f0B |= 0x81. */
void Stg_city_hall_step_sprite_dialogue(TitleCtl *h) {
    switch (h->sub) {
    case 0:
        PS1_FN(TitleFn, PS1_P(StgCueEnt, h->script_record)->handler)(h);
        if ((D_800C1B11 == 2) && (PS1_P(StgRec, h->slots[0])->f08 != 0) && (PS1_P(StgRec, h->slots[1])->f08 != 0)) {
            Scene_reset_script_counters();
            D_800BC7F0 = St06_sprite_dialogue_camera_list_0;
            h->script_record = PS1_A(St06_sprite_dialogue_scene_cues);
            h->sub += 1;
        }
        break;
    case 1:
        PS1_FN(TitleFn, PS1_P(StgCueEnt, h->script_record)->handler)(h);
        if (PS1_P(StgCueEnt, h->script_record)->flag == 0xFF) {
            h->sub += 1;
        }
        break;
    case 2:
        Moji_start_stage_message(0, 0xC);
        h->f0A = 1;
        h->sub += 1;
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_reset_script_counters();
            D_800BC7F0 = St06_sprite_dialogue_camera_list_1;
            h->script_record = PS1_A(St06_sprite_dialogue_scene_cues);
            h->sub += 1;
        }
        break;
    case 4:
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        PS1_FN(TitleFn, PS1_P(StgCueEnt, h->script_record)->handler)(h);
        if (PS1_P(StgCueEnt, h->script_record)->flag == 0xFF) {
            h->sub += 1;
        }
        break;
    case 5:
        Moji_start_stage_message(0, 0xD);
        h->f0A = 2;
        h->sub += 1;
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_reset_script_counters();
            D_800BC7F0 = St06_sprite_dialogue_camera_list_2;
            h->script_record = PS1_A(St06_sprite_dialogue_scene_cues);
            h->sub += 1;
        }
        break;
    case 7:
        ((PL_WORK *)Player_work)->f00 |= 2;
        PS1_FN(TitleFn, PS1_P(StgCueEnt, h->script_record)->handler)(h);
        if (PS1_P(StgCueEnt, h->script_record)->flag == 0xFF) {
            h->sub += 1;
        }
        break;
    case 8:
        Moji_start_stage_message(0, 0xE);
        h->f0A = 1;
        h->sub += 1;
        break;
    case 9:
        if (!(D_80098A58 & 0x08000000)) {
            h->sub += 1;
        }
        break;
    case 10:
        Moji_start_stage_message(0, 0xF);
        h->f0A = 2;
        h->sub += 1;
        break;
    case 11:
        if (!(D_80098A58 & 0x08000000)) {
            h->sub += 1;
        }
        break;
    case 12:
        Moji_start_stage_message(0, 0x10);
        h->f0A = 1;
        h->sub += 1;
        break;
    case 13:
        if (!(D_80098A58 & 0x08000000)) {
            Scene_reset_script_counters();
            D_800BC7F0 = St06_sprite_dialogue_camera_list_3;
            h->script_record = PS1_A(St06_sprite_dialogue_scene_cues);
            h->sub += 1;
        }
        break;
    case 14:
        PS1_FN(TitleFn, PS1_P(StgCueEnt, h->script_record)->handler)(h);
        if (PS1_P(StgCueEnt, h->script_record)->flag == 0xFF) {
            h->sub += 1;
        }
        break;
    case 15:
        Moji_start_stage_message(0, 0x11);
        h->f0A = 2;
        h->sub += 1;
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000)) {
            ((PL_WORK *)Player_work)->f448 = 0;
            Scene_reset_script_counters();
            D_800BC7F0 = St06_sprite_dialogue_camera_list_0;
            h->script_record = PS1_A(St06_sprite_dialogue_scene_cues);
            h->sub += 1;
        }
        break;
    case 17:
        PS1_FN(TitleFn, PS1_P(StgCueEnt, h->script_record)->handler)(h);
        if (PS1_P(StgCueEnt, h->script_record)->flag == 0xFF) {
            h->sub += 1;
        }
        break;
    case 18:
        Moji_start_stage_message(0, 0x12);
        h->f0A = 1;
        h->sub += 1;
        break;
    case 19:
        h->f0B |= 0x80;
        if (!(D_80098A58 & 0x08000000)) {
            h->sub = 0x15;
        }
        break;
    case 20:
        if (Fade_timer == 0) {
            Fade_start_task(1);
            h->sub += 1;
        }
        break;
    case 21:
        if (Fade_timer == 0) {
            h->sub += 1;
        }
        break;
    case 22:
        Actor_work_clear(Player_work);
        Fog_first_setup();
        D_800A395C = 1;
        Camera_reset_to_player();
        Pool_defer_class20_free(PS1_P(u8, h->slots[0]));
        Pool_defer_class20_free(PS1_P(u8, h->slots[1]));
        St06_spawn_actor_pair_from_sources(St06_actor_pair_spawn_records);
        h->active = 0;
        break;
    }
    if (D_80098A58 & 0x200000) {
        u32 speaker = h->f0A;

        if (speaker == 1) {
            PS1_P(StgRec, h->slots[0])->anim_id = 8;
            PS1_P(StgRec, h->slots[0])->prev_anim_id = 0xFF;
        } else if (speaker == 2) {
            PS1_P(StgRec, h->slots[1])->anim_id = 8;
            PS1_P(StgRec, h->slots[1])->prev_anim_id = 0xFF;
        }
    }
    if ((Scene_check_skip_request() != 0) && !(h->f0B & 0x80)) {
        Fade_start_task(9);
        if (D_80098A58 & 0x08000000) {
            Moji_stop_slot(0);
            Cd_enqueue_2(0, 1, 0);
        }
        h->sub = 0x14;
        h->f0B |= 0x81;
    }
}

/* Camera_step_scene_script(), Scene_step_script_record(). h is unused. */
void Stg_step_camera_and_scene_scripts(StgHdlRec *h) {
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u32 St06_scene_step_handlers[];
typedef void ObjSlotFn(ObjSlot *);

/* Runs the stage handler of the record's kind byte, then every live object slot's per-frame code. */
void St06_step_scene_and_object_slots(StgHdlRec *h) {
    ObjSlot *s;

    s = (ObjSlot *)St06_scene_slots; /* PS1-layout: the byte table viewed as its 8 slots of 12 bytes */
    PS1_FN(StgHdlFn, St06_scene_step_handlers[((StgRec *)h)->f04])(h);
    while (s < (ObjSlot *)St06_scene_slots + 8) {
        if (s->flags & 1) {
            PS1_FN(ObjSlotFn, s->fn)(s);
        }
        s++;
    }
}

/* Switch on f06 (pl = Player_work). Case 0: when Actor_end_check(pl) is nonzero: Scene_reset_script_counters(), Camera_init_scene_motion(0, 0, 0), D_800BC7F0 = St06_three_actor_scene_camera_commands, fA4 = St06_three_actor_scene_cues, Moji_start_stage_message(0, 0xA), Sce_flag_clear on 0x607, 0x608, 0x609 and 0x604, Stg_scene_slots_reset(), Stg_scene_slot_start(i, i) for i = 0..2, f06 += 1. Case 1: when D_80098A58 has no 0x08000000, Sce_flag_set(0x608), f06 += 1. Case 2: when Sce_flag_test(0x604) is set, Sce_flag_clear(0x604), Fade_start_task(0xA), f06 += 1. Case 3: when Fade_timer is 0: Stg_scene_slot_stop(i) for i = 0..2, St06_set_spawned_actors_state_2(), sets D_800C356C = 2, Stage_request_stage = 6, Stage_request_entry = 1, clears D_800C3560/62/64/6A/6D, sets D_800C3571 = 0xFF, D_800C3570 = 2, D_800A395C = 1, Actor_work_clear(pl), f00 = 0. While f06 is nonzero: when the byte at the descriptor fA4 is not 0xFF, calls the handler word at descriptor +4 with h; then when f06 is 1 or 2 and Scene_check_skip_request() is nonzero: Moji_work_stop_all(), Player_clear_request(), Cd_enqueue_2(0, 1, 0), Sound_key_off_voices_15_to_23(), Sce_flag_set(0x604), f06 = 2. */
/* Open the scene and spawn three actors after the player is staged.
 * Handle dialogue or skip, then release the slots and restore player control. */
void Stg_city_hall_step_three_actor_scene(StgHdlRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (((StgRec *)controller)->f06) {
    case 0:
        if (Actor_end_check((u8 *)player) != 0) {
            Scene_reset_script_counters();
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St06_three_actor_scene_camera_commands);
            controller->script_record = PS1_A(St06_three_actor_scene_cues);
            Moji_start_stage_message(0, 0xA);
            Sce_flag_clear(0x607U);
            Sce_flag_clear(0x608U);
            Sce_flag_clear(0x609U);
            Sce_flag_clear(0x604U);
            Stg_scene_slots_reset();
            Stg_scene_slot_start(0, 0);
            Stg_scene_slot_start(1, 1);
            Stg_scene_slot_start(2, 2);
            ((StgRec *)controller)->f06 += 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Sce_flag_set(0x608U);
            ((StgRec *)controller)->f06 += 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x604U) != 0) {
            Sce_flag_clear(0x604U);
            Fade_start_task(0xA);
            ((StgRec *)controller)->f06 += 1;
        }
        break;
    case 3:
        if (Fade_timer == 0) {
            Stg_scene_slot_stop(0);
            Stg_scene_slot_stop(1);
            Stg_scene_slot_stop(2);
            St06_set_spawned_actors_state_2();
            D_800C356C = 2; /* stored first in the source (the constant 2 gets its register before 6) */
            Stage_request_stage = 6;
            Stage_request_entry = 1;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800A395C = 1;
            Actor_work_clear((u8 *)player);
            ((StgRec *)controller)->f00 = 0;
        }
        break;
    }
    if (((StgRec *)controller)->f06 != 0) {
        u32 scene_desc = controller->script_record;

        if (PS1_P(StgCueEnt, scene_desc)->flag != 0xFF) {
            PS1_FN(StgHdlFn, PS1_P(StgCueEnt, scene_desc)->handler)(controller);
        }
        if ((((StgRec *)controller)->f06 != 0) && (((StgRec *)controller)->f06 < 3U) && (Scene_check_skip_request() != 0)) {
            Moji_work_stop_all();
            Player_clear_request();
            Cd_enqueue_2(0, 1, 0);
            Sound_key_off_voices_15_to_23();
            Sce_flag_set(0x604U);
            ((StgRec *)controller)->f06 = 2;
        }
    }
}
