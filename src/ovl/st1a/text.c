/* st1a (ST1A.BIN): STAGE_MAIN_GATE, the game's save label "Main Gate" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/titlectl.h"
#include "ovl/stgrect.h"
#include "ovl/stgspawnpass.h"
#include "ovl/st1a_decls.h"

/* Stores the addresses of St1a_pool_20_handler_rows, St1a_pool_40_handler_rows, St1a_pool_60_handlers, St1a_effect_kind_handlers, St1a_pool_C0_handlers and
 * St1a_pool_E0_handlers into the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and +0x6C, then
 * sets D_800B5320 = 0. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St1a_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St1a_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St1a_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St1a_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St1a_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St1a_pool_E0_handlers);
    D_800B5320 = 0;
}

extern u32 St1a_entry_backdrop_lists[];
extern u32 St1a_entry_spawn_lists[];
extern u32 St1a_entry_scratchpad50_words[];
extern u8 St1a_entry_environment_records[];
extern u8 St1a_environment_blocks[];
extern u32 St1a_entry_environment_indices[];
extern u32 St1a_entry_map_rows[];

/* The stage's set-up of the entry D_800C1B61 selects (the controller calls it once per entry, then its next step; the same skeleton as the
 * Stg_entry_setup copies of the other overlays): the list Backdrop_load_layers gets from the entry's table, the entry's row of the rectangle
 * table (stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, then
 * the spawn list (Stage_spawn_entry_list, with the place D_800C356D), the block and record (Scene_apply_environment), Map_overlay_select_stage_row with the entry's word and
 * the controller's next step (Stg_clear_entry_word). Entry-specific: the player's f44E is 1, except in entries 2, 0xB and 0xF when both bytes of
 * the scene record (D_800C4C48, +1) are non-zero: then it is -1, f170 is cleared, f171 is 1 and the player's animation flags are reset
 * and set again (Actor_action_flags_reset, Actor_action_set_flag0). */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    Backdrop_load_layers(PS1_P(u32, St1a_entry_backdrop_lists[D_800C1B61[0]]));
    entry = D_800C1B61[0];
    rect_off = entry * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    pl = (PL_WORK *)Player_work;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    switch (entry) {
    case 2:
    case 0xB:
    case 0xF:
        if (D_800C4C48[0] != 0 && D_800C4C48[1] != 0) {
            *(s8 *)&pl->f44E = -1; /* as a u8 store the constant folds to 0xFF (li 0xff); the original loads -1 */
            pl->f170 = 0;
            pl->f171 = 1;
            Actor_action_flags_reset((u8 *)pl);
            Actor_action_set_flag0((u8 *)pl);
            break;
        }
    default:
        pl->f44E = 1;
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St1a_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St1a_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment(&St1a_environment_blocks[St1a_entry_environment_indices[rec] * 8], &St1a_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(St1a_entry_map_rows[D_800C1B61[0]]);
    Stg_clear_entry_word();
}

/* Sets D_800989FC = 0. */
/* Clears the shared entry word D_800989FC after entry setup. */
void Stg_clear_entry_word(void) {
    D_800989FC = 0;
}

/* The Stg_area_row_handler_run family (same asm, tools/families.py --extent; m7-extfam1 r1): also st07, st09, st0b, st0d, st0e, st14, st15, st16, st17, st18, st19, st1c, st1d. */
/* Calls the function at PS1_P(u32, St1a_area_handler_rows[(s8)D_800C1B62])[(s8)D_800C1B61] with D_800989F8
 * as its argument. */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St1a_area_handler_rows[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

/* In chapter 8, waits for the terminal's flag 0x56 before raising
 * the pending chapter. Flag 0x7B0 takes the scene path first. */
void MainGate_step_area_00_raise_pending_chapter(StgRec *area) {
    if (Sce_flag_test(0x7B0U) != 0) {
        Scene_start_transition(0);
        return;
    }
    switch (area->f04) {
    case 0:
        if (D_800C1B62[0] == 8) {
            area->f04 = 1;
        } else {
            area->f04 = 0xFF;
        }
        break;
    case 1:
        if (Sce_flag_test(0x56U) != 0) {
            Game_advance_pending_chapter();
            area->f04 = 0xFF;
        }
        break;
    }
}

/* Runs the Area 01 story cues. Applies the tile change when flag 0x35
 * is already set, or requests scene 0x43 when the entry trigger fires. */
void MainGate_step_area_01_scene(StgRec *area) {
    StgPosArr tile_point;

    tile_point.point = St1a_area_01_swap_tile_point;

    if (Sce_flag_test(0x7B0U) != 0) {
        Scene_start_transition(0);
        return;
    }
    switch (area->f04) {
    case 0:
        if (Sce_flag_test(0x35U) != 0) {
            Stage_idx_swap_node(Map_cell_tile(tile_point.values), 0x31500);
            area->f04 = 0xFF;
        } else {
            area->f04 = 1;
        }
        break;
    case 1:
        if (Sce_flag_test(0x604U) != 0) {
            Sce_flag_set(0x35U);
            Scene_start_transition(0x43);
            area->f04 = 0xFF;
        }
        break;
    }
}

/* Sets up the wall encounter on entry. After the player reaches
 * the wall and flag 0x57 is set, starts scene 0x44. */
void MainGate_step_area_02_intro(StgRec *area) {
    if (Sce_flag_test(0x7B0U) != 0) {
        Scene_start_transition(0);
        return;
    }
    switch (area->f04) {
    case 0:
        if (Sce_flag_test(0x57U) == 0) {
            Scene_spawn_list(&PS1_RAM_REF(s32, St1a_area_02_spawn_list));
            area->f04 = 1;
        } else {
            area->f04 = 0xFF;
        }
        return;
    case 1:
        if (Sce_flag_test(0x57U) != 0) {
            Sce_flag_set(0x57U);
            Scene_start_transition(0x44);
            area->f04 = 0xFF;
        }
        break;
    }
}

/* When Sce_flag_test(0x7B0) != 0, calls Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 4. */
void MainGate_step_area_04_idle(StgRec *unused) {}

/* When Sce_flag_test(0x7B0) != 0, calls Scene_start_transition(0). */
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *rec) {
    if (Sce_flag_test(0x7B0) != 0) {
        Scene_start_transition(0);
    }
}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 6. */
void MainGate_step_area_06_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 7. */
void MainGate_step_area_07_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 8. */
void MainGate_step_area_08_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 9. */
void MainGate_step_area_09_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 10. */
void MainGate_step_area_0A_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 11. */
void MainGate_step_area_0B_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 12. */
void MainGate_step_area_0C_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 13. */
void MainGate_step_area_0D_idle(StgRec *unused) {}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 14. */
void MainGate_step_area_0E_idle(StgRec *unused) {}

/* Selects the Area 15 boss phase from the saved flags on entry.
 * Starts scene 0x45 or 0x46 when the corresponding boss flag is set. */
void MainGate_step_area_15_boss_progress(StgRec *area) {
    switch (area->f04) {
    case 0:
        if (Sce_flag_test(0x58U) != 0) {
            if (Sce_flag_test(0x6CU) == 0) {
                area->f04 = 2;
            } else {
                area->f04 = 0xFF;
            }
        } else {
            area->f04 = 1;
        }
        return;
    case 1:
        if (Sce_flag_test(0x58U) != 0) {
            Sce_flag_set(0x58U);
            Scene_start_transition(0x45);
            area->f04 = 0xFF;
        }
        break;
    case 2:
        if (Sce_flag_test(0x6CU) != 0) {
            Sce_flag_set(0x6CU);
            Sound_request_mix_fade(0x10);
            Fade_start_task(0xEU);
            Scene_start_transition(0x46);
            area->f04 = 0xFF;
        }
        break;
    }
}

/* The area table selects this empty callback.
 * St1a_shared_area_scene_handlers word 16. */
void MainGate_step_area_10_idle(StgRec *unused) {}

/* Calls St1a_area_1_intro_phases[f04](rec). */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *rec) {
    PS1_FN(StgFn, St1a_area_1_intro_phases[rec->f04])(rec);
}

extern u8 St1a_area_1_intro_camera_commands[];
extern u8 St1a_area_1_intro_scene_cues[];
extern s16 St1a_area_1_intro_tile_point[4];
extern u16 St1a_area_1_intro_saved_tile_b;


/* Switches on f05. Case 0, when Actor_end_check(Player_work) != 0, calls Pool_apply_flags(0x15E,
 * 0x80), sets state = 0x80, St1a_area_1_intro_tile = Map_cell_tile(St1a_area_1_intro_tile_point), St1a_area_1_intro_saved_tile_b = the halfword
 * at STAGE_IDX + 2 + (s16)tile * 12, player kind = 3 and f09 = 0, and f05 += 1. Case 1 calls
 * Stage_queue_sound_entry(0xBC, 1, 1), does f05 += 1 and falls into case 2. Case 2 calls
 * Camera_init_scene_motion(0, 0, 0), sets D_800BC7F0, fA4 and the word at +0xC, sets the player's kind =
 * 3, f09 = 1, saved position, fix and rotation fields and f448 = 0x30, ORs fBD with 0x10,
 * calls Scene_spawn_record(St1a_area_1_intro_spawn_records), sets f04 = 1, f05, f06 and f07 = 0, and calls
 * Camera_step_scene_script() and Scene_step_script_record(). */
void MainGate_setup_area_1_intro(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 tile;

    switch (rec->f05) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Pool_apply_flags(0x15E, 0x80);
            rec->state = 0x80;
            tile = Map_cell_tile(St1a_area_1_intro_tile_point);
            St1a_area_1_intro_tile = tile;
            /* The halfword at +2 of the tile's 12-byte IDX row (IdxRecord b). Stored before the player's stores, which are written through the absolute
             * address here, not through pl: the original has the load first and the two player stores filling its delay (the other
             * order, or the stores through pl, schedule the load after them). */
            St1a_area_1_intro_saved_tile_b = *PS1_P(u16, STAGE_IDX + 2 + (s16)tile * 12);
            ((PL_WORK *)Player_work)->kind = 3;
            ((PL_WORK *)Player_work)->f09 = 0;
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 1:
        Stage_queue_sound_entry(0xBC, 1, 1);
        rec->f05 = rec->f05 + 1;
        /* fallthrough */
    case 2:
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St1a_area_1_intro_camera_commands);
        ((StgHdlRec *)rec)->script_record = PS1_A(St1a_area_1_intro_scene_cues);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        pl->kind = 3;
        pl->f09 = 1; /* stored second: written after savedRot.y it is scheduled three stores later than the original has it */
        pl->savedPos.y = -1;
        pl->savedFix.y = 0xFFFF0000;
        pl->savedRot.y = 0x800;
        pl->savedPos.x = 0;
        pl->savedPos.z = 0;
        pl->savedFix.x = 0;
        pl->savedFix.z = 0;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f448 = 0x30;
        pl->fBD |= 0x10;
        Scene_spawn_record(St1a_area_1_intro_spawn_records);
        rec->f04 = 1;
        rec->f05 = 0;
        rec->f06 = 0;
        rec->f07 = 0;
        Camera_step_scene_script();
        Scene_step_script_record();
        break;
    }
}

/* Steps the Area 1 intro callbacks and watches the skip button.
 * A latched skip queues fade 8 before the next controller mode. */
void MainGate_step_area_1_intro_input(StgRec *scene) {
    switch (scene->f05) {
    case 0:
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)scene)->script_record)[1])(scene);
        Camera_step_scene_script();
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)scene)->script_record)[1])(scene);
        if (!(scene->state & 0x80) && (scene->state & 1)) {
            Fade_start_task(8);
            scene->f04 = 2;
            scene->f05 = 0;
        }
        Camera_step_scene_script();
        break;
    case 3:
        /* case 1's body written out again: cc1 cross-jumps this copy into case 1's code (the asm branches back to it); with the
         * arms swapped (== 0xFF first) the function is 20 lines off */
        if (scene->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)scene)->script_record)[1])(scene);
            if (!(scene->state & 0x80) && (scene->state & 1)) {
                Fade_start_task(8);
                scene->f04 = 2;
                scene->f05 = 0;
            }
        } else {
            scene->f05 = 0;
            scene->f04++;
        }
        Camera_step_scene_script();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        scene->state |= 1;
    }
    Scene_step_script_record();
}

/* Initializes the player after the load flag clears, then
 * writes the area 1 camera settings and finishes the record. */
void MainGate_step_area_1_player_setup(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            Pool_apply_flags(0x156, 0x80);
            player->kind = 3;
            player->f09 = 1; /* stores kept in this source order (not the asm's): it makes cc1 load the 1 and 0x800 constants ahead of the first stores */
            player->savedPos.y = -1;
            player->savedPos.x = 0;
            player->savedPos.z = 0x800;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.x = 0;
            player->savedFix.z = 0x08000000;
            player->savedRot.z = 0;
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->f448 = 0;
            player->f168 = 0;
            player->f169 = 0;
            player->f00 |= 2;
            player->fBD |= 0x10;
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            Cd_enqueue_2(0, 1, 0);
            if (scene->state & 1) {
                PS1_P(IdxRecord, STAGE_IDX)[(s32)St1a_area_1_intro_tile].b = St1a_area_1_intro_saved_tile_b; /* PS1-layout */
                Stage_idx_swap_node(St1a_area_1_intro_tile, 0x31500);
            }
            Actor_work_clear((u8 *)player);
            scene->f05++;
        }
        break;
    case 1:
        D_800C356C = 2;
        Stage_request_stage = 0x1A;
        Stage_request_entry = 1; /* stored here, not in its asm position: it keeps the constant 1 loaded ahead of the other stores */
        D_800C3562 = -1;
        D_800C3564 = 0x800;
        D_800C356A = 0x800;
        D_800C3560 = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 1;
        Sound_queue_command(0x2D, 0, 0);
        scene->f00 = 0;
        break;
    }
}

/* Waits for the CD to become idle, then queues request 0x20000017
 * at frame 0x96. Advances the scene when Cd_is_reading is ready. */
void MainGate_cue_00_start_cd_sequence(StgRec *scene) {
    switch (scene->f06) {
    case 0:
        if (Cd_is_busy() == 0) {
            scene->f06 = scene->f06 + 1;
        }
        return;
    case 1:
        if (scene->f10 >= 0x96) {
            Cd_enqueue_4_id(0x20000017);
            scene->f06 = scene->f06 + 1;
        }
        return;
    case 2:
        if (Cd_is_reading() != 0) {
            scene->f05 = 1;
            scene->f06 = 0;
            scene->state = scene->state & 0x7F;
            Scene_advance_script_record();
        }
        break;
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 3. */
void MainGate_step_opening_cue_01_idle(StgRec *unused) {}

/* At entry, updates the tile at St1a_area_1_intro_tile and spawns
 * ten actors from the St1a_area_1_intro_spawn_records descriptor table. */
void MainGate_cue_02_set_tile_and_spawn_actors(StgRec *scene) {
    s8 next_index;
    s8 entry_index; /* NEEDED (formlint): local entry_index: s8 -> s32: 9 differing lines, size 136 -> 124 B. */

    entry_index = 1;
    if (scene->f10 == 0) {
        Stage_idx_swap_node(St1a_area_1_intro_tile, 0x70000);
        do {
            Scene_spawn_record(St1a_area_1_intro_spawn_records + entry_index * 0x14);
            next_index = entry_index + 1;
            entry_index = next_index;
        } while (next_index < 0xB);
    }
}

/* Clears player flag mask 0x02 on entry to opening cue 3. */
void MainGate_opening_cue_03_clear_player_flag(StgRec *scene) {
    if (scene->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 9. */
void MainGate_step_opening_cue_04_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 11. */
void MainGate_step_opening_cue_05_idle(StgRec *unused) {}

/* On entry, spawns the indexed kind-0x1C effects and three scene
 * actors. Clears mask 0x02 on the linked record at f30. */
void MainGate_cue_06_spawn_indexed_effects(StgRec *owner) {
    s8 effect_index; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    s8 actor_index; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    StgRec *effect;

    effect_index = 0;
    if (owner->f10 == 0) {
        do {
            effect = (StgRec *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->f00 = 1;
                effect->f02 = 0x1C;
                effect->f03 = 1;
                effect->f0C = 0;
                effect->f0D = effect_index;
            }
            effect_index++;
        } while (effect_index < 0x20);
        PS1_P(StgRec, owner->f30)->f00 &= 0xFD;
        actor_index = 0xB;
        do {
            Scene_spawn_record(St1a_area_1_intro_spawn_records + actor_index * 0x14);
            actor_index++;
        } while (actor_index < 0xE);
    }
}

/* Opening controller prefix. Scene_alloc_actor_for_slot publishes scene actors in
 * the word slots starting at D_800C4C48 + 0x24. */
typedef struct {
    u8 pad00[0x10];
    s32 record_frames;
    u8 pad14[0x10];
    u32 links[18];
} MainGateOpeningCtl;
PS1_LAYOUT(MainGateOpeningCtl, 0x6C);

/* On opening cue 07 entry, clears flag mask 0x02 on scene actors
 * in link slots 4 through 9. */
void MainGate_opening_cue_07_clear_linked_actor_flags(StgRec *scene) {
    MainGateOpeningCtl *controller = (MainGateOpeningCtl *)scene;
    s8 actor_index; /* asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    s32 mask;

    if (controller->record_frames == 0) {
        actor_index = 4;
        mask = ~2;
        do {
            u8 *actor_flags = PS1_P(u8, controller->links[actor_index]);

            actor_index++;
            *actor_flags &= mask;
        } while (actor_index < 0xA);
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 17. */
void MainGate_step_opening_cue_08_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 19. */
void MainGate_step_opening_cue_09_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 21. */
void MainGate_step_opening_cue_0A_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 23. */
void MainGate_step_opening_cue_0B_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 25. */
void MainGate_step_opening_cue_0C_idle(StgRec *unused) {}

/* Initializes the linked object on frame zero, then raises three objects and
 * their tile through timed phases. Phase 2 clears mask 0x02 and restores the tile.
 * The captured dispatch value is also that phase's mask (488/488 B, 0 lines;
 * spelling the mask ~2 instead changes five instructions). */
void MainGate_step_scene_raising_objects(StgRec *record) {
    TitleCtl *ctl = (TitleCtl *)record;
    StgMove *object;
    s32 phase;

    /* NEEDED: reloading frame f10 keeps 488/488 B, 0 lines; caching it is 476 B, 18 lines. */
    if (ctl->record_frames == 0) {
        object = PS1_P(StgMove, ctl->slots[11]);
        object->pos.y = -1;
        object->pos.z = -0xC0;
        object->fix.y = 0xFFFF0000;
        object->pos.x = 0;
        object->fix.x = 0;
        object->fix.z = 0xFF400000;
        object->rot.z = 0;
        object->rot.x = 0;
        object->rot.y = 0;
        ctl->f06 = 0;
    }
    phase = ctl->f06;
    switch (phase) {
    case 0:
        if (ctl->record_frames == 0x96) ctl->f06++;
        break;
    case 1:
        PS1_P(IdxRecord, STAGE_IDX)[(s32)St1a_area_1_intro_tile].b += 4; /* PS1-layout */
        /* NEEDED: keep each linked-record address reload (488/488 B, 0 lines).
         * Caching f28/f2c/f4c gives 480 B and 14/23/14 lines respectively. */
        PS1_P(StgRec, ctl->slots[1])->f38.y += 4;
        PS1_P(StgRec, ctl->slots[2])->f38.y += 4;
        PS1_P(StgRec, ctl->slots[10])->f38.y += 4; /* NEEDED: cached f4c is 14 lines off, 488 -> 480 B. */
        if (ctl->record_frames == 0x116) ctl->f06++;
        break;
    case 2:
        PS1_P(StgRec, ctl->slots[1])->f00 &= ~phase;
        PS1_P(StgRec, ctl->slots[2])->f00 &= ~phase;
        PS1_P(StgRec, ctl->slots[10])->f00 &= ~phase;
        PS1_P(IdxRecord, STAGE_IDX)[(s32)St1a_area_1_intro_tile].b = St1a_area_1_intro_saved_tile_b; /* PS1-layout */
        Stage_idx_swap_node(St1a_area_1_intro_tile, 0x31500);
        ctl->f06++;
        break;
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 29. */
void MainGate_step_opening_cue_0E_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 31. */
void MainGate_step_opening_cue_0F_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 33. */
void MainGate_step_opening_cue_10_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 35. */
void MainGate_step_opening_cue_11_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 37. */
void MainGate_step_opening_cue_12_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 39. */
void MainGate_step_opening_cue_13_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 41. */
void MainGate_step_opening_cue_14_idle(StgRec *unused) {}

/* On cue entry, places the linked actor at z = -0x200, sets its yaw to 0x800
 * and clears the scene step. */
void MainGate_cue_15_place_linked_actor(StgRec *rec) {
    StgRec *linked_record;

    if (rec->f10 == 0) {
        linked_record = PS1_P(StgRec, rec->f24);
        linked_record->pos.y = -1;
        linked_record->pos.z = -0x200;
        linked_record->f20 = 0xFFFF0000;
        linked_record->f24 = 0xFE000000;
        linked_record->pos.x = 0;
        linked_record->f1C = 0;
        linked_record->rot_z = 0;
        linked_record->rot_x = 0;
        linked_record->f56 = 0x800;
        rec->f06 = 0;
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 45. */
void MainGate_step_opening_cue_16_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 47. */
void MainGate_step_opening_cue_17_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 49. */
void MainGate_step_opening_cue_18_idle(StgRec *unused) {}

/* Places the opening scene's slot-11 actor at (0, -1, 0x400) on cue entry
 * and resets its fixed-point position and rotation. Then spawns the four
 * actors from St1a_area_1_intro_spawn_records entries 0xE through 0x11. */
void MainGate_cue_19_place_actor_and_spawn_group(StgRec *scene) {
    s8 next_index;
    s8 entry_index; /* NEEDED (formlint): local entry_index: s8 -> s32: 9 differing lines, size 176 -> 164 B. */
    StgMove *actor_motion;

    entry_index = 0xE;
    if (scene->f10 == 0) {
        actor_motion = PS1_P(StgMove, ((MainGateOpeningCtl *)scene)->links[11]);
        actor_motion->pos.y = -1;
        actor_motion->pos.z = 0x400;
        actor_motion->fix.y = -0x10000;
        actor_motion->pos.x = 0;
        actor_motion->fix.x = 0;
        actor_motion->fix.z = 0x04000000;
        actor_motion->rot.z = 0;
        actor_motion->rot.x = 0;
        actor_motion->rot.y = 0;
        do {
            Scene_spawn_record(St1a_area_1_intro_spawn_records + entry_index * 0x14);
            next_index = entry_index + 1;
            entry_index = next_index;
        } while (next_index < 0x12);
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 53. */
void MainGate_step_opening_cue_1A_idle(StgRec *unused) {}

/* On cue entry, spawns three kind-0x1C effects for each actor in slots 14 through 17.
 * Each effect stores its source actor's pool ID. Draws flash mode 0 from age five. */
void MainGate_cue_1B_spawn_linked_effects_and_flash(StgRec *scene) {
    u8 source_index; /* asm: andi v0,s0,0xff narrows s0; u32/s32: 43 lines, 308 vs 312 B. */
    StgFx *effect;
    ObjHdr *source_actor;

    if (scene->f10 == 0) {
        source_index = 0;
        do {
            source_actor = PS1_P(ObjHdr, ((MainGateOpeningCtl *)scene)->links[14 + (u32)source_index]);
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                ((ObjHdr *)effect)->flag = 1;
                ((ObjHdr *)effect)->kind = 0x1C;
                effect->f3 = 3;
                effect->f0C = source_actor->pool_id;
                effect->f0D = 0;
            }
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                ((ObjHdr *)effect)->flag = 1;
                ((ObjHdr *)effect)->kind = 0x1C;
                effect->f3 = 4;
                effect->f0C = source_actor->pool_id;
                effect->f0D = source_index;
                effect->f0E = 0;
            }
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                ((ObjHdr *)effect)->flag = 1;
                ((ObjHdr *)effect)->kind = 0x1C;
                effect->f3 = 4;
                effect->f0C = source_actor->pool_id;
                effect->f0D = source_index;
                effect->f0E = 1;
            }
            source_index++;
        } while (source_index < 4);
    }
    if (scene->f10 >= 5) {
        St1a_draw_screen_flash((s32)PS1_A(scene), 0);
    }
}

/* Draws flash mode zero beginning at age five. */
void MainGate_cue_1C_draw_delayed_flash(StgRec *rec) {
    if (rec->f10 >= 5) {
        St1a_draw_screen_flash((s32)PS1_A(rec), 0);
    }
}

/* Spawns a kind-0x1C effect linked to the actor at f24 on entry.
 * Draws screen flash mode 0 every tick. */
void MainGate_cue_1D_spawn_flash_actor(StgRec *scene) {
    StgFx *effect;
    StgRec *actor;

    if (scene->f10 == 0) {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            /* Carry Q2 (2026-11-11): scene and effect (the call result) may alias.
             * Keep the f24 value before effect stores; the study's pointer-free forms differ by 8 / 12 lines. */
            actor = PS1_P(StgRec, scene->f24);
            ((ObjHdr *)effect)->flag = 1;
            ((ObjHdr *)effect)->kind = 0x1C;
            effect->f3 = 2;
            /* Carry Q1: actor and effect may alias; store at the read. */
            effect->f0C = actor->f01;
            effect->f0D = 0;
        }
    }
    St1a_draw_screen_flash((s32)PS1_A(scene), 0);
}

/* Draws screen flash mode one on every cue update. */
void MainGate_cue_1E_draw_flash_mode_1(StgRec *scene) {
    St1a_draw_screen_flash(PS1_A(scene), 0x1);
}

/* Draws screen flash mode two on every cue update. */
void MainGate_cue_1F_draw_flash_mode_2(StgRec *scene) {
    St1a_draw_screen_flash(PS1_A(scene), 0x2);
}

/* Cue 0x20 spawns a kind-0x1C effect at age zero, using byte +1 of the linked actor.
 * Draws flash mode zero on every update. */
void MainGate_cue_20_spawn_flash_effect(StgRec *rec) {
    StgFx *fx;
    ObjHdr *source_actor;

    if (rec->f10 == 0) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            source_actor = PS1_P(ObjHdr, rec->f24);
            ((ObjHdr *)fx)->flag = 1;
            ((ObjHdr *)fx)->kind = 0x1C;
            fx->f3 = 2;
            fx->f0C = source_actor->pool_id;
            fx->f0D = 1;
        }
    }
    St1a_draw_screen_flash((s32)PS1_A(rec), 0);
}

/* Advances the actor at controller offset 0x50 by three units along Z.
 * Updates both the integer and fixed-point position. */
void MainGate_opening_cue_21_step_linked_actor_z(StgRec *scene) {
    TitleCtl *controller = (TitleCtl *)scene;
    /* NEEDED (formlint plain variants): local next_z u16 -> u32 or s32,
     * 1 differing line each. */
    u16 next_z;
    StgMove *linked_motion;

    linked_motion = PS1_P(StgMove, controller->slots[11]);
    next_z = linked_motion->pos.z + 3;
    linked_motion->pos.z = next_z;
    linked_motion->fix.z = (s32)((u32)next_z << 0x10);
}

/* Schedules the end of the scene's CD sequence and waits for it.
 * Once ready, clears the input lock and ends the scene's CD operation. */
void MainGate_cue_22_end_opening_load(StgRec *scene) {
    u8 next;

    if (scene->f10 == 0) {
        scene->f06 = 0;
    }
    switch (scene->f06) {
    case 0:
        Pool_apply_flags(0x156, 0x80);
        Cd_enqueue_2(0, 1, 0);
        next = scene->f06 + 1;
        scene->state = scene->state | 0x80;
        scene->f06 = next;
        return;
    case 1:
        Stage_queue_sound_entry(0xBD, 1, 1);
        scene->f05 = 2;
        scene->f06 = scene->f06 + 1;
        return;
    case 2:
        if (Cd_is_busy() != 0) {
            return;
        }
        scene->f06 = scene->f06 + 1;
        return;
    case 3:
        if (scene->f10 >= 0x78) {
            Cd_enqueue_4_id(0x20000018);
            scene->f06 = scene->f06 + 1;
        }
        return;
    case 4:
        if (Cd_is_reading() != 0) {
            scene->f05 = 3;
            scene->f06 = 0;
            scene->state = scene->state & 0x7F;
            Scene_advance_script_record();
        }
        break;
    }
}

extern u8 St1a_area_1_intro_group_1_spawn_records[];

/* On age one, cue group 1 spawns seven actors from the 0x14-byte rows at St1a_area_1_intro_group_1_spawn_records. */
void MainGate_cue_group1_00_spawn_actors(StgRec *rec) {
    s8 entry_index; /* matching: a signed-byte loop counter (widening the counter temporaries changes 16 lines and the size); asm: `sll v0,s0,24; sra v0,v0,24` narrows the counter (s0/v0) that an addiu steps */

    if (rec->f10 == 1) {
        entry_index = 0;
        do {
            Scene_spawn_record(St1a_area_1_intro_group_1_spawn_records + entry_index * 0x14);
            entry_index++;
        } while (entry_index < 7);
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 73. */
void MainGate_step_opening_cue_01_group_01_idle(StgRec *unused) {}

/* On cue entry, sets both linked actors' positions and fixed-point origins,
 * with yaw 0x9C8 for the first and zero for the second. */
void MainGate_cue_group1_02_place_linked_actors(StgRec *scene) {
    StgMove *linked_motion;

    if (scene->f10 == 0) {
        linked_motion = PS1_P(StgMove, scene->f28);
        linked_motion->pos.x = -0x1EA;
        linked_motion->pos.z = -0x99C;
        linked_motion->fix.x = 0xFE160000;
        linked_motion->fix.z = 0xF6640000;
        linked_motion->pos.y = -1;
        linked_motion->fix.y = 0xFFFF0000;
        linked_motion->rot.z = 0;
        linked_motion->rot.x = 0;
        linked_motion->rot.y = 0x9C8;
        linked_motion = PS1_P(StgMove, scene->f2C);
        linked_motion->pos.x = -0x19E;
        linked_motion->pos.z = -0x950;
        linked_motion->fix.x = 0xFE620000;
        linked_motion->pos.y = -1;
        linked_motion->fix.y = 0xFFFF0000;
        linked_motion->fix.z = 0xF6B00000;
        linked_motion->rot.z = 0;
        linked_motion->rot.x = 0;
        linked_motion->rot.y = 0;
    }
}

/* On opening group 1 cue 3 entry, makes up to three effects for
 * each of the four linked sources, then places the two linked actors.
 * Draws the screen flash on every cue tick. */
void MainGate_cue_group1_03_spawn_effects_and_place_actors(StgRec *scene) {
    /* andi s0 with 0xFF at 0x80101F38 narrows the increment before the loop test.
     * Widening to s32 changes 39 lines and reduces 424 B to 420 B. */
    u8 source_index;
    ObjHdr *source_actor;
    StgFx *effect;
    StgMove *motion;

    if (scene->f10 == 0) {
        for (source_index = 0; source_index < 4; source_index++) {
            source_actor = PS1_P(ObjHdr, ((MainGateOpeningCtl *)scene)->links[3 + source_index]);
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                ((ObjHdr *)effect)->flag = 1;
                effect->kind = 0x1C;
                effect->f3 = 3;
                effect->f0C = source_actor->pool_id;
                effect->f0D = 0;
            }
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                ((ObjHdr *)effect)->flag = 1;
                effect->kind = 0x1C;
                effect->f3 = 4;
                effect->f0C = source_actor->pool_id;
                effect->f0D = source_index;
                effect->f0E = 0;
            }
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                ((ObjHdr *)effect)->flag = 1;
                effect->kind = 0x1C;
                effect->f3 = 4;
                effect->f0C = source_actor->pool_id;
                effect->f0D = source_index;
                effect->f0E = 1;
            }
        }
        /* rotation stores in z, x, y order: swapping the two zero stores changes four lines across the two blocks */
        motion = PS1_P(StgMove, scene->f28);
        motion->pos.x = 0x227;
        motion->pos.z = -0x15A;
        motion->fix.x = 0x02270000;
        motion->fix.z = (s32)0xFEA60000;
        motion->pos.y = -1;
        motion->fix.y = (s32)0xFFFF0000;
        motion->rot.z = 0;
        motion->rot.x = 0;
        motion->rot.y = 0x4AA;
        /* the position and fixed-position stores interleave x, z, x, z, y, y and the rotation stores go z, x, y: normalising either changes six lines */
        motion = PS1_P(StgMove, scene->f2C);
        motion->pos.x = 0x182;
        motion->pos.z = -0x300;
        motion->fix.x = 0x01820000;
        motion->fix.z = (s32)0xFD000000;
        motion->pos.y = -1;
        motion->fix.y = (s32)0xFFFF0000;
        motion->rot.z = 0;
        motion->rot.x = 0;
        motion->rot.y = 0x400;
    }
    St1a_draw_screen_flash(PS1_A(scene), 1);
}

/* Draws flash mode one while the cue is younger than 0x55 frames. */
void MainGate_cue_group1_04_draw_screen_flash(StgRec *scene) {
    if (scene->f10 < 0x55) {
        St1a_draw_screen_flash((s32)PS1_A(scene), 1);
    }
}

/* On cue entry, places both linked actors at negative Z and sets their
 * fixed-point origins and yaws (0x300 and 0x500). */
void MainGate_cue_group1_05_place_linked_actors(StgRec *scene) {
    StgMove *linked_motion;

    if (scene->f10 == 0) {
        linked_motion = PS1_P(StgMove, scene->f28);
        linked_motion->pos.x = 0x300;
        linked_motion->pos.y = -1;
        linked_motion->pos.z = -0x100;
        linked_motion->fix.x = 0x3000000;
        linked_motion->fix.y = 0xFFFF0000;
        linked_motion->fix.z = -0x1000000;
        linked_motion->rot.z = 0;
        linked_motion->rot.x = 0;
        linked_motion->rot.y = 0x300;
        linked_motion = PS1_P(StgMove, scene->f2C);
        linked_motion->pos.x = 0x200;
        linked_motion->pos.y = -1;
        linked_motion->pos.z = -0x2C0;
        linked_motion->fix.x = 0x2000000;
        linked_motion->fix.y = 0xFFFF0000;
        linked_motion->fix.z = 0xFD400000;
        linked_motion->rot.z = 0;
        linked_motion->rot.x = 0;
        linked_motion->rot.y = 0x500;
    }
}

/* On entry to cue 29, places actors in link slots 1 and 2 at their opening marks.
 * Clears flag mask 0x02 on the actors in slots 3 through 6. */
void MainGate_opening_cue_29_position_linked_actors(StgRec *scene) {
    MainGateOpeningCtl *controller = (MainGateOpeningCtl *)scene;
    s8 slot; /* asm: `sll v0,a2,24; sra v0,v0,24` narrows the counter (a2/v0) that an addiu steps */
    StgRec *actor;
    s32 mask;

    if (controller->record_frames == 0) {
        slot = 3;
        mask = ~2; /* Matching form: the clear mask is kept in a register across the loop (*flags &= ~2 directly changes four listing lines). */
        actor = PS1_P(StgRec, controller->links[1]);
        actor->pos.x = -0xC0;
        actor->pos.z = -0x140;
        actor->f1C = 0xFF400000;
        actor->f24 = 0xFEC00000;
        actor->pos.y = -1;
        actor->f20 = 0xFFFF0000;
        actor->rot_z = 0;
        actor->rot_x = 0;
        actor->f56 = 0xE00;
        actor = PS1_P(StgRec, controller->links[2]);
        actor->pos.x = 0x3C;
        actor->pos.z = -0x200;
        actor->f1C = 0x3C0000;
        actor->f24 = 0xFE000000;
        actor->pos.y = -1;
        actor->f20 = 0xFFFF0000;
        actor->rot_z = 0;
        actor->rot_x = 0;
        actor->f56 = 0x800;
        do {
            u8 *flags = PS1_P(u8, controller->links[slot]);
            slot++;
            *flags &= mask;
        } while (slot < 7);
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 85. */
void MainGate_step_opening_cue_07_group_01_idle(StgRec *unused) {}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 87. */
void MainGate_step_opening_cue_08_group_01_idle(StgRec *unused) {}

/* On cue entry, places the linked actor at z = 0x200 and sets its yaw to 0x800. */
void MainGate_cue_group1_09_place_linked_actor(StgRec *rec) {
    StgRec *linked_record;

    if (rec->f10 == 0) {
        linked_record = PS1_P(StgRec, rec->f24);
        linked_record->pos.y = -1;
        linked_record->pos.z = 0x200;
        linked_record->f20 = 0xFFFF0000;
        linked_record->f24 = 0x02000000;
        linked_record->pos.x = 0;
        linked_record->f1C = 0;
        linked_record->rot_z = 0;
        linked_record->rot_x = 0;
        linked_record->f56 = 0x800;
    }
}

/* On cue entry, places the linked actors on opposite sides of X = 0
 * at the same depth, with yaw 0x800 on both. */
void MainGate_cue_group1_0A_place_linked_actors(StgRec *scene) {
    StgMove *linked_motion;

    if (scene->f10 == 0) {
        linked_motion = PS1_P(StgMove, scene->f28);
        linked_motion->pos.x = -0x1F;
        linked_motion->pos.y = -1;
        linked_motion->pos.z = -0x200;
        linked_motion->fix.x = 0xFFE10000;
        linked_motion->fix.y = 0xFFFF0000;
        linked_motion->fix.z = 0xFE000000;
        linked_motion->rot.z = 0;
        linked_motion->rot.x = 0;
        linked_motion->rot.y = 0x800;
        linked_motion = PS1_P(StgMove, scene->f2C);
        linked_motion->pos.x = 0x1F;
        linked_motion->pos.y = -1;
        linked_motion->pos.z = -0x200;
        linked_motion->fix.x = 0x1F0000;
        linked_motion->fix.y = 0xFFFF0000;
        linked_motion->fix.z = 0xFE000000;
        linked_motion->rot.z = 0;
        linked_motion->rot.x = 0;
        linked_motion->rot.y = 0x800;
    }
}

/* The opening cue table selects this empty callback.
 * St1a_area_1_intro_scene_cues word 93. */
void MainGate_step_opening_cue_0B_group_01_idle(StgRec *unused) {}

/* Requests fade 0x0A and sets mask 0x80 in the scene state at age 0xDC. */
void MainGate_cue_group1_0C_start_fade(StgRec *rec) {
    if (rec->f10 == 0xDC) {
        Fade_start_task(0xA);
        rec->state = rec->state | 0x80;
    }
}

/* Draws a full-screen grey flash from St1a_screen_flash_shade_rows's selected shade/mode byte.
 * The flat table has stride 7 and a random offset 0..7, so offset 7 overlaps
 * the next row. A nonzero byte emits a tile and draw-mode packet into the
 * current buffer's ordering table and advances the scratch primitive cursor. */
void St1a_draw_screen_flash(s32 unused, s32 row_index) {
    u32 random_value = rand();
    /* Original a0 holds the table address after rand, with no intervening call
     * before its use. Set once here; u8 *const stays 6 lines (130), 348 B,
     * while this named non-const pointer MATCHES at 348 B. */
    u8 *shade_table = St1a_screen_flash_shade_rows;
    u8 *shade_row = shade_table + row_index * 7;
    TILE *tile;
    DR_MODE *draw_mode; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u32 *next_primitive;
    u32 *ordering_table;
    u32 shade_mode; /* Byte-valued shade/mode table: asm lbu at 0x80102318. */
    u32 mode;
    /* Byte channel derived from the original lbu at 0x80102318 and mask 0x7F.
     * NEEDED: u32 or s32 grey is 16 differing lines, 348 vs 348 B. */
    u8 grey;

    shade_mode = shade_row[random_value & 7];
    if (shade_mode != 0) {
        next_primitive = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        grey = shade_mode & 0x7F;
        mode = (((shade_mode >> 7) + 1) << 5) | 0xF;
        tile = PS1_P(TILE, *next_primitive);
        setlen(tile, 3);
        setcode(tile, 0x60);
        tile->w = 0x140;
        tile->y0 = 0;
        tile->x0 = 0;
        tile->h = 0xF0;
        tile->b0 = grey;
        tile->g0 = grey;
        tile->r0 = grey;
        setcode(tile, getcode(tile) | 2);
        draw_mode = PS1_P(DR_MODE, *next_primitive + 0x28);
        *next_primitive = PS1_A(draw_mode);
        SetDrawMode(draw_mode, 0, 0, mode, NULL);
        *next_primitive += 0x28;
        ordering_table = &PS1_P(StgDB, D_80098934[0])->ot;
        addPrim(ordering_table, tile);
        addPrim(ordering_table, draw_mode);
    }
}

/* Zeroes St1a_sequence_pair_first_position_9700, St1a_sequence_pair_first_previous_value_9700 and St1a_sequence_pair_cursor_9700 and sets St1a_sequence_pair_first_script_9700 = St1a_sequence_pair_first_scripts_9700[sequence_index]. */
void Stg_sequence_pair_select_first_9700(s32 sequence_index) {
    u32 *entry = &St1a_sequence_pair_first_scripts_9700[sequence_index];

    St1a_sequence_pair_first_position_9700 = 0;
    St1a_sequence_pair_first_previous_value_9700 = 0;
    St1a_sequence_pair_cursor_9700 = 0;
    St1a_sequence_pair_first_script_9700 = *entry;
}

/* Zeroes St1a_sequence_pair_second_position_9700, St1a_sequence_pair_second_previous_value_9700 and St1a_sequence_pair_second_value_9700 and sets St1a_sequence_pair_second_script_9700 = St1a_sequence_pair_second_scripts_9700[sequence_index]. */
void Stg_sequence_pair_select_second_9700(s32 sequence_index) {
    u32 *entry = &St1a_sequence_pair_second_scripts_9700[sequence_index];

    St1a_sequence_pair_second_position_9700 = 0;
    St1a_sequence_pair_second_previous_value_9700 = 0;
    St1a_sequence_pair_second_value_9700 = 0;
    St1a_sequence_pair_second_script_9700 = *entry;
}

/* The two byte-script cursors at 0x80122B88 (PS1-layout view over D_80122B88..D_80122B94): current bytes, the two index bytes (2 and 5) and the script addresses (8 and 0xC). */
typedef struct {
    u8 first_value;
    u8 f1;
    s8 idx0;
    u8 second_value;
    u8 f4;
    s8 idx1;
    u8 pad[2];
    u32 script0;
    u32 script1;
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);
/* The same function as st17's Stg_sequence_pair_step_player (identical asm: tools/families.py), the step
 * that goes with Stg_sequence_pair_select_first_9700 / _second_9700: steps the two byte-sequence cursors
 * in St1a_sequence_pair_cursor_9700 (0x7E holds, 0x7F restarts) and copies their current bytes to player f168 and f169. */
void Stg_sequence_pair_step_player(void) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* PS1-layout: St1a_sequence_pair_cursor_9700 is the first byte of the 0x10-byte cursor block (declared as one u8, so the block is reached through its PS1
     * address, as the st17/st19 copies do: a plain cast reads past the u8 object, UBSan object-size; m7-sanplay1) */
    StgScriptCur *cursors = PS1_P(StgScriptCur, PS1_A(&St1a_sequence_pair_cursor_9700));
    s8 next_byte; /* matching: next_byte stays a signed byte (widening it changes twenty listing lines, including load/store scheduling, and shrinks the function from 232 to 224 bytes) */
    s32 current_byte;

    next_byte = PS1_P(s8, St1a_sequence_pair_first_script_9700)[(s8)St1a_sequence_pair_first_position_9700 + 1];
    if (next_byte != 0x7E) {
        if (next_byte == 0x7F) {
            St1a_sequence_pair_first_position_9700 = 0;
        } else {
            St1a_sequence_pair_first_position_9700 = St1a_sequence_pair_first_position_9700 + 1;
        }
    }
    cursors->first_value = PS1_P(u8, cursors->script0)[cursors->idx0];
    cursors->f1 = cursors->first_value;
    /* `cursors->script1` is read 2 times: cached in a local it gives 9 differing lines (232 -> 228 B) (formlint) */
    next_byte = PS1_P(s8, cursors->script1)[cursors->idx1 + 1];
    if (next_byte != 0x7E) {
        if (next_byte == 0x7F) {
            cursors->idx1 = 0;
        } else {
            cursors->idx1 = cursors->idx1 + 1;
        }
    }
    current_byte = PS1_P(u8, cursors->script1)[cursors->idx1];
    cursors->second_value = current_byte;
    player->f168 = cursors->first_value;
    cursors->f4 = current_byte;
    player->f169 = cursors->second_value; /* matching form: f3 is read back from memory after the stores (the plain `current_byte` changes the register use) */
}

/* Requests a Main Gate entry with the supplied event index and zeroes the request
 * state halfwords and the spawn selector. */
void MainGate_set_stage1A_entry_request(s32 event_index) {
    D_800C356C = -1;
    Stage_request_stage = 0x1A;
    Stage_request_entry = event_index;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* Queues a 24-triangle translucent red fan and its draw mode.
 * The centre is red and the rim is black. */
void MainGate_draw_red_fan(s16 x, s16 y, s16 radius, s16 red) {
    s32 segment = 0;
    s32 angle;
    s32 next_angle;
    POLY_G3 *triangle;
    DR_MODE *draw_mode;
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 *prim_ptr2; /* a second pointer to the same scratchpad word: one shared pointer takes another register and reload order */
    StgDB *db;
    u32 *ordering_table; /* the loop's own local for the table head: sharing db with the tail changes the register and load order */

    do {
        triangle = PS1_P(POLY_G3, *prim_ptr);
        setlen(triangle, 6);
        setcode(triangle, 0x30);
        SetSemiTrans(triangle, 1);
        angle = segment * 0xAA;
        triangle->x0 = x;
        triangle->y0 = y;
        triangle->x1 = x + ((radius * rcos(angle)) >> 0xC);
        triangle->y1 = y + ((radius * rsin(angle)) >> 0xC);
        next_angle = (segment + 1) * 0xAA;
        triangle->x2 = x + ((radius * rcos(next_angle)) >> 0xC);
        triangle->y2 = y + ((radius * rsin(next_angle)) >> 0xC);
        triangle->r0 = red;
        triangle->r1 = 0;
        triangle->r2 = 0;
        triangle->g0 = 0;
        triangle->g1 = 0;
        triangle->g2 = 0;
        triangle->b0 = 0;
        triangle->b1 = 0;
        triangle->b2 = 0;
        *prim_ptr += 0x1C;
        ordering_table = &PS1_P(StgDB, D_80098934[0])->ot;
        addPrim(ordering_table, triangle);
        segment += 1;
    } while (segment < 0x18);
    prim_ptr2 = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    draw_mode = PS1_P(DR_MODE, *prim_ptr2);
    SetDrawMode(draw_mode, 0, 0, 0x2F, NULL);
    *prim_ptr2 += 0xC;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, draw_mode);
}

/* Allocates a kind-0x20 arena effect with the supplied variant and sets mask 0x20.
 * Stores a successful allocation in the scene record at fA0. */
void MainGate_spawn_arena_effect(StgRec *rec, s32 effect_variant) {
    StgFx *effect;

    effect = (StgFx *)Pool_take_small_effect();
    if (effect != NULL) {
        ((ObjHdr *)effect)->flag = 1;
        ((ObjHdr *)effect)->kind = 0x20;
        effect->f3 = effect_variant;
        ((ObjHdr *)effect)->mask = ((ObjHdr *)effect)->mask | 0x20;
        rec->fA0 = PS1_A(effect);
    }
}

/* Schedules the opening CD requests and tracks the load flag.
 * At frame 0xB4, queues resource 0x2001001F and waits for completion. */
void MainGate_arena_cue_00_load_scene_data(StgRec *scene) {
    switch (scene->f06) {
    case 0:
        Cd_enqueue_6(0x13);
        St1a_arena_intro_flags |= 0x80;
        scene->f05 = scene->f05 + 1;
        scene->f06 = scene->f06 + 1;
        return;
    case 1:
        if (Cd_is_busy() == 0) {
            St1a_arena_intro_flags &= ~0x80;
            scene->f05 = scene->f05 + 1;
            scene->f06 = scene->f06 + 1;
        }
        return;
    case 2:
        if (scene->f10 >= 0xB4) {
            Cd_enqueue_4_id(0x2001001F);
            St1a_arena_intro_flags |= 0x80;
            scene->f05 = scene->f05 - 1;
            scene->f06 = scene->f06 + 1;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            St1a_arena_intro_flags &= ~0x80;
            scene->f06 = 0;
            scene->f05 = scene->f05 + 1;
            Scene_advance_script_record();
        }
        break;
    }
}

/* Resets the linked actor's cue on entry and advances it
 * on frames 0x1E and 0x28. */
void MainGate_arena_cue_01_advance_linked_actor(StgRec *scene) {
    switch (scene->f10) {
    case 0x0:
        PS1_P(StgRec, scene->f24)->f09 = 0; /* NEEDED (formlint): reread scene->f24 x2 cached in a new local of the field's own type: 11 differing lines, size 104 -> 96 B. */
        return;
    case 0x1E:
    case 0x28:
        PS1_P(StgRec, scene->f24)->f09++;
        return;
    }
}

/* Resets the linked actor's cue on entry and advances it
 * on frame 0x78. */
void MainGate_arena_cue_02_advance_linked_actor(StgRec *scene) {
    switch (scene->f10) {
    case 0x0:
        PS1_P(StgRec, scene->f24)->f09 = 0; /* NEEDED (formlint): reread scene->f24 x2 cached in a new local of the field's own type: 9 differing lines, size 76 -> 68 B. */
        return;
    case 0x78:
        PS1_P(StgRec, scene->f24)->f09++;
        return;
    }
}

/* Places the player and two kind-0x37 effects for the arena intro.
 * Switches the player's cue and sequence at frame 0x50. */
void MainGate_arena_cue_03_place_player_and_effects(StgRec *scene) {
    PL_WORK *player;
    s32 slot;
    StgRec *effect;

    player = (PL_WORK *)Player_work;
    switch (scene->f10) {
    case 0x0:
        slot = 0;
        do {
            effect = (StgRec *)Pool_take_classE0_object();
            if (effect != NULL) {
                effect->f02 = 0x37;
                effect->f03 = slot + 4;
                effect->f38.x = slot * 0x400 - 0x200;
                effect->f38.y = -0xC0;
                effect->f38.z = -0x300;
                effect->f00 |= 1;
            }
            slot += 1;
        } while (slot < 2);
        player->kind = 3;
        player->f09 = 1;
        player->savedPos.y = -0xC1;
        player->savedPos.z = 0x898;
        player->savedRot.y = 0x800;
        player->f448 = 0x84;
        player->savedPos.x = 0;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->carry = 0;
        player->f74 = 0;
        player->f00 |= 3;
        player->fBD |= 0x10;
        player->savedFix.x = (s32)((u32)player->savedPos.x << 0x10);
        player->savedFix.y = (s32)((u32)player->savedPos.y << 0x10);
        player->savedFix.z = (s32)((u32)player->savedPos.z << 0x10);
        Stg_sequence_pair_select_second_9700(0);
        Stg_sequence_pair_select_first_9700(0);
        break;
    case 0x50:
        Stg_sequence_pair_select_first_9700(3);
        player->f448 = 0x85;
        break;
    }
    Stg_sequence_pair_step_player();
}

/* Resets the linked actor's cue and selects the two tracks at entry.
 * Later frames advance the actor's cue and replace its second track. */
void MainGate_arena_cue_04_step_actor_and_tracks(StgRec *scene) {
    s32 frame;
    StgRec *actor;

    frame = scene->f10;
    switch (frame) {
    case 0x0:
        PS1_P(StgRec, scene->f24)->f09 = 0;
        Stg_sequence_pair_select_second_9700(1);
        Stg_sequence_pair_select_first_9700(1);
        break;
    case 0x3C:
        actor = PS1_P(StgRec, scene->f24);
        actor->f09 = actor->f09 + 1;
        break;
    case 0x64:
        Stg_sequence_pair_select_first_9700(4);
        break;
    }
    Stg_sequence_pair_step_player();
}

/* Resets the linked actor's cue when arena cue 5 begins. */
void MainGate_arena_cue_05_reset_linked_actor_cue(StgRec *scene) {
    if (scene->f10 == 0) {
        PS1_P(StgRec, scene->f24)->f09 = 0;
    }
}

/* Sets the intro's display controls and releases the scene objects.
 * After setup, decreases D_800BBA98 on each frame below 0x168. */
void MainGate_arena_cue_06_advance_display_value(StgRec *scene) {
    if (scene->f10 == 0) {
        MainGate_set_stage1A_entry_request(0xE);
        D_800BBA90[0] = 3;
        D_800BBA9E = 0xE0;
        D_800BBA9C = 0;
        D_800BBA94 = 0;
        D_800BBA98 = 0xE00000;
        MainGate_spawn_arena_effect(scene, 0);
        ((StgRec *)Scene_spawn_record(St1a_arena_cue_06_spawn_record))->rot_z = 0x140;
        /* signed byte views: the original keeps the mask -3 in a register (matching form) */
        *(s8 *)PS1_P(u8, scene->f24) &= ~2;
        *(s8 *)&((PL_WORK *)Player_work)->f00 &= ~2;
        return;
    }
    if (scene->f10 < 0x168) {
        D_800BBA98 = D_800BBA98 + -43690.88512;
    }
}

/* Initializes the linked object at frame zero, then draws the circular fade.
 * Releases fA0, starts mode 1 and clears the first title-record flag on entry;
 * frames 1..31 brighten, 32..63 hold, 64..95 dim, and later frames are black. */
void MainGate_arena_cue_07_draw_red_fan(StgRec *scene) {
    s16 brightness; /* NEEDED: s32 is 4 differing lines, 176 B versus the 180 B original. */
    s32 frame = scene->f10;

    if (frame == 0) {
        Pool_release_small_effect(PS1_P(u8, scene->fA0));
        MainGate_spawn_arena_effect(scene, 1);
        PS1_P(StgRec, scene->f28)->f56 = 0x80;
        D_800BBA90[0] = 0;
        brightness = 0;
    } else {
        brightness = (u32)frame * 8;
        if (frame >= 0x20) {
            brightness = 0xFF;
            if (frame >= 0x40) {
                if (frame < 0x60) {
                    brightness = 0xFF - (frame - 0x40) * 8;
                } else {
                    brightness = 0;
                }
            }
        }
    }
    MainGate_draw_red_fan(0xAA, 0x6C, 0x1E, brightness);
}

/* Starts effect mode 2 and spawns a record linked to the actor
 * at f28 on entry. Later frames rotate the object at f2C. */
void MainGate_arena_cue_08_place_rotating_record(StgRec *scene) {
    StgRec *spawned_record;
    StgRec *linked_record;
    u32 linked_id;

    if (scene->f10 == 0) {
        Pool_release_small_effect(PS1_P(u8, scene->fA0));
        MainGate_spawn_arena_effect(scene, 2);
        PS1_P(StgMove, scene->f28)->rot.y = 0x800;
        spawned_record = (StgRec *)Scene_spawn_record(St1a_arena_cue_08_spawn_record);
        linked_id = PS1_P(StgRec, scene->f28)->f01;
        ((StgMove *)spawned_record)->ang.y = 0;
        spawned_record->f0C = linked_id;
    } else {
        linked_record = PS1_P(StgRec, scene->f2C);
        ((StgMove *)linked_record)->ang.y += 0x10;
    }
}

/* When f10 == 0, calls Pool_defer_class20_free(the object at f28), Pool_defer_classE0_free(the object at f2C),
 * Pool_release_small_effect(the object at fA0) and MainGate_spawn_arena_effect(rec, 3), calls Scene_spawn_record(St1a_arena_cue_09_spawn_record)
 * and sets its f09 = 1 and the word at +0x48 = 0, sets D_800BBAC8 = 3 and zeroes D_800BBAD4,
 * D_800BBAD6, D_800BBACC and D_800BBAD0, and returns. Otherwise adds 0x30 to the word at +0x48
 * of the object at f28. */
void MainGate_arena_cue_09_step_linked_effect(StgRec *rec) {
    StgRec *linked_record;
    StgRec *spawned_record;

    if (rec->f10 == 0) {
        Pool_defer_class20_free(PS1_P(u8, rec->f28));
        Pool_defer_classE0_free(PS1_P(u8, rec->f2C));
        Pool_release_small_effect(PS1_P(u8, rec->fA0));
        MainGate_spawn_arena_effect(rec, 3);
        spawned_record = (StgRec *)Scene_spawn_record(St1a_arena_cue_09_spawn_record);
        spawned_record->f09 = 1;
        STG_SET_HALF_PAIR(spawned_record->vel_z, spawned_record->f4A, 0, 0);
        D_800BBAC8 = 3;
        D_800BBAD4 = 0;
        D_800BBAD6 = 0;
        D_800BBACC = 0;
        D_800BBAD0 = 0;
        return;
    }
    linked_record = PS1_P(StgRec, rec->f28);
    *(u32 *)((u8 *)linked_record + 0x48) = *(u32 *)((u8 *)linked_record + 0x48) + 0x30; /* PS1-layout: a word over f48 and f4A */
}

/* When f10 == 0, calls Pool_defer_classE0_free(the object at f28) and Pool_release_small_effect(the object at fA0),
 * calls Scene_spawn_record(St1a_arena_cue_0A_spawn_record) and sets its f09 = 2 and the word at +0x48 = 0, sets
 * D_800BBAC8 = 0, D_800BBB00 = 3 and zeroes D_800BBB0C, D_800BBB0E, D_800BBB04 and D_800BBB08,
 * and returns. Otherwise adds 8 to the word at +0x48 of the object at f28. */
void MainGate_arena_cue_0A_step_linked_effect(StgRec *rec) {
    StgRec *spawned_record;
    StgRec *linked_record;

    if (rec->f10 == 0) {
        Pool_defer_classE0_free(PS1_P(u8, rec->f28));
        Pool_release_small_effect(PS1_P(u8, rec->fA0));
        spawned_record = (StgRec *)Scene_spawn_record(St1a_arena_cue_0A_spawn_record);
        spawned_record->f09 = 2;
        STG_SET_HALF_PAIR(spawned_record->vel_z, spawned_record->f4A, 0, 0);
        D_800BBAC8 = 0;
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        return;
    }
    linked_record = PS1_P(StgRec, rec->f28);
    *(u32 *)((u8 *)linked_record + 0x48) = *(u32 *)((u8 *)linked_record + 0x48) + 8; /* PS1-layout: a word over f48 and f4A */
}

/* At age zero, marks the linked actor for deferred release, clears D_800BBB00
 * and requests Main Gate entry 0x0A. */
void MainGate_arena_cue_0B_request_entry(StgRec *rec) {
    if (rec->f10 == 0) {
        Pool_defer_classE0_free(PS1_P(u8, rec->f28));
        D_800BBB00 = 0;
        MainGate_set_stage1A_entry_request(0xA);
    }
}

/* Starts event 0x0D and spawns seven actors at entry.
 * Sets the last spawn's cue byte to 3. */
void MainGate_arena_cue_0C_spawn_seven_actors(StgRec *scene) {
    if (scene->f10 == 0) {
        MainGate_set_stage1A_entry_request(0xD);
        D_800BBB38 = 3;
        Scene_spawn_record(&St1a_arena_cue_0C_spawn_records[0x00]);
        Scene_spawn_record(&St1a_arena_cue_0C_spawn_records[0x14]);
        Scene_spawn_record(&St1a_arena_cue_0C_spawn_records[0x28]);
        Scene_spawn_record(&St1a_arena_cue_0C_spawn_records[0x3C]);
        Scene_spawn_record(&St1a_arena_cue_0C_spawn_records[0x50]);
        Scene_spawn_record(&St1a_arena_cue_0C_spawn_records[0x64]);
        Scene_spawn_record(&St1a_arena_cue_0C_spawn_records[0x78])[9] = 3;
    }
}

/* Marks the actor at f40 for deferred release on entry. Requests fade 8 at age 0x78. */
void MainGate_arena_cue_0D_release_actor_and_fade(StgRec *rec) {
    if (rec->f10 == 0) {
        Pool_defer_classE0_free(PS1_P(u8, rec->f40));
    } else if (rec->f10 == 0x78) {
        Fade_start_task(8);
    }
}

extern u8 D_800B526D;
extern u16 D_800B55EA; /* u16 as in text_80105278.c (st1a_decls.h no longer declares it); the -1 store below goes through an s16 view */

/* A handler of the st1a scene-script table (rec->f10 is the step: 0 or 1; other values do nothing). Step 0 clears D_800BBB38, releases the six objects
 * whose addresses the record keeps at +0x28..+0x3C (Pool_defer_class20_free each), runs MainGate_set_stage1A_entry_request(0xF), then marks the object at +0x24 (flag bit 1 set, its
 * byte +9 cleared, its y position -0x15) and calls Fade_start_task(2). Step 1 loads the camera / light words Player_work_saved_fix..D_800B55F8 and Player_work_kind/9 with
 * fixed values and sets bit 4 of D_800B526D. What the scene is is not read yet. */
void MainGate_arena_cue_0E_release_actors_and_reset_view(StgRec *rec) {
    StgRec *cam_obj;

    switch (rec->f10) {
    case 0:
        D_800BBB38 = 0;
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)rec + 0x28))); /* PS1-layout */
        Pool_defer_class20_free(PS1_P(u8, rec->f2C));
        Pool_defer_class20_free(PS1_P(u8, rec->f30));
        Pool_defer_class20_free(PS1_P(u8, rec->f34));
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)&rec->f38));
        Pool_defer_class20_free(PS1_P(u8, *((u32 *)&rec->f38 + 1)));
        MainGate_set_stage1A_entry_request(0xF);
        /* rec->f24 is read again for each of the three stores, only the first goes through a local: caching all three changes 23 lines and the size */
        cam_obj = PS1_P(StgRec, rec->f24);
        cam_obj->f00 = cam_obj->f00 | 2;
        PS1_P(StgRec, rec->f24)->f09 = 0;
        PS1_P(StgRec, rec->f24)->pos.y = -0x15;
        Fade_start_task(2);
        break;
    case 1:
        Player_work_kind = 3;
        D_800B51B9 = 1;
        *(s16 *)&D_800B55EA = -1; /* PS1-layout */
        D_800B55EC = 0x898;
        D_800B55DC = 0xFFFF0000;
        D_800B55E0 = 0x08980000;
        D_800B55F2 = 0x800;
        Player_work_saved_pos = 0;
        Player_work_saved_fix = 0;
        Player_work_saved_rot = 0;
        D_800B55F4 = 0;
        D_800B55F8 = 0x30;
        D_800B526D |= 0x10;
        break;
    }
}

/* Selects player tracks on frames 0, 0x78, 0xF0 and 0x127.
 * Steps the cursors that fill the player's f168 and f169 each tick. */
void MainGate_arena_cue_0F_select_player_tracks(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f10) {
    case 0:
        player->f00 |= 2;
        Stg_sequence_pair_select_second_9700(2);
        Stg_sequence_pair_select_first_9700(2);
        PS1_P(StgRec, scene->f24)->f09 = 0;
        break;
    case 0x78:
        Stg_sequence_pair_select_first_9700(5);
        break;
    case 0xF0:
        Stg_sequence_pair_select_second_9700(3);
        break;
    case 0x127:
        Stg_sequence_pair_select_first_9700(5);
        Stg_sequence_pair_select_second_9700(2);
        break;
    }
    Stg_sequence_pair_step_player();
}

/* Resets the linked actor's cue on entry and advances it
 * on frame 0x1E. */
void MainGate_arena_cue_10_advance_linked_actor(StgRec *scene) {
    switch (scene->f10) {
    case 0x0:
        PS1_P(StgRec, scene->f24)->f09 = 0; /* NEEDED (formlint): reread scene->f24 x2 cached in a new local of the field's own type: 9 differing lines, size 76 -> 68 B. */
        return;
    case 0x1E:
        PS1_P(StgRec, scene->f24)->f09++;
        return;
    }
}

/* Installs the arena intro callbacks and waits for player readiness.
 * Clears the controller timers and advances to its input handler. */
void MainGate_setup_arena_intro(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record; /* PS1-layout: the title controller record */
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->sub) {
    case 0:
        Sound_queue_command(0x2E, 1, 0);
        player->f00 &= 0xFD;
        Pool_apply_flags(0x17E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        MainGate_set_stage1A_entry_request(2);
        Scene_reset_script_counters();
        D_800BC7F0 = PS1_A(St1a_arena_intro_camera_commands);
        controller->script_record = PS1_A(St1a_arena_intro_scene_cues);
        controller->countdown = 0;
        Scene_spawn_record(St1a_arena_intro_spawn_record);
        controller->sub++;
        break;
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            Pool_apply_flags(0x100, 0x80);
            controller->sub++;
        }
        break;
    case 2:
        St1a_arena_intro_flags = 0;
        controller->sub = 0;
        controller->f06 = 0;
        *((u8 *)controller + 7) = 0; /* PS1-layout: the byte after f06 */
        controller->state++;
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* The step of an object driven by its handler table (the address at +0xA4, handler 1), like MainGate_step_area_1_intro_input but using the word at St1a_arena_intro_flags.
 * State 0 runs the handler; when mask 0x80 of that word is clear and mask 0x01 is set, it sets mask 0x02, calls Fade_start_task(8) and goes to
 * state 0 of the next mode (f04 + 1); Camera_step_scene_script runs either way. State 1 only runs the handler, then Camera_step_scene_script. State 2: while f08 is
 * not 0xFF it runs the handler and makes the same test and mode change (without setting mask 0x02); once f08 is 0xFF it goes to the next mode
 * at once; Camera_step_scene_script runs either way. After the switch a nonzero Scene_check_skip_request() sets mask 0x01 of the word, then Scene_step_script_record runs. */
void MainGate_step_arena_intro_input(StgRec *scene) {
    switch (scene->f05) {
    case 0:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)scene)->script_record)[1])(scene);
        if (!(St1a_arena_intro_flags & 0x80) && (St1a_arena_intro_flags & 1)) {
            St1a_arena_intro_flags |= 2;
            Fade_start_task(8);
            scene->f05 = 0;
            scene->f04++;
        }
        Camera_step_scene_script();
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)scene)->script_record)[1])(scene);
        Camera_step_scene_script();
        break;
    case 2:
        /* the fade and mode step written out in each arm: cc1 cross-jumps the copies into one tail (the asm branches into it) */
        if (scene->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)scene)->script_record)[1])(scene);
            if (!(St1a_arena_intro_flags & 0x80) && (St1a_arena_intro_flags & 1)) {
                Fade_start_task(8);
                scene->f05 = 0;
                scene->f04++;
            }
        } else {
            scene->f05 = 0;
            scene->f04++;
        }
        Camera_step_scene_script();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        St1a_arena_intro_flags |= 1;
    }
    Scene_step_script_record();
}

/* Resets the player's saved pose, starts the CD operation and waits
 * when needed. Sets up the fade and area 0x0F request, initializes
 * the arena actor, then clears the scene record. */
void MainGate_step_arena_start(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            player->kind = 3;
            player->f09 = 1;
            player->savedPos.y = -1;
            player->savedFix.y = 0xFFFF0000;
            D_800BBA90[0] = 0;
            D_800BBAC8 = 0;
            D_800BBB00 = 0;
            D_800BBB38 = 0;
            player->savedPos.x = 0;
            player->savedPos.z = 0;
            player->savedFix.x = 0;
            player->savedFix.z = 0;
            player->savedRot.z = 0;
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->f448 = 0;
            player->f168 = 0;
            player->f169 = 0;
            player->fBD |= 0x10;
            Cd_enqueue_2(0, 1, 0);
            if (St1a_arena_intro_flags & 2) {
                Pool_apply_flags(0x17E, 0x80);
                Cd_enqueue_6(0x13);
            }
            scene->f05 = scene->f05 + 1;
        }
        return;
    case 1:
        if (St1a_arena_intro_flags & 2) {
            scene->f05 = 2;
            return;
        }
        scene->f05 = 3;
        return;
    case 2:
        if (Cd_is_busy() == 0) {
            scene->f05 = scene->f05 + 1;
        }
        break;
    case 3:
        player->f00 |= 3;
        if (!(St1a_arena_intro_flags & 2)) {
            Pool_apply_flags(0x17E, 0x80);
        }
        Fog_first_setup();
        D_800A395C = 1;
        Camera_reset_to_player();
        if (St1a_arena_intro_flags != 0) {
            Fade_start_task(0);
        }
        D_800C356C = -1;
        D_800C3570 = 0xFF; /* stored here, not in its asm position: it keeps the 0xFF load ahead of the other stores */
        Stage_request_stage = 0x1A;
        Stage_request_entry = 0xF;
        D_800C3562 = -1;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356A = 0x800;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        MainGate_spawn_kind_13_actor();
        Actor_work_clear((u8 *)player);
        scene->f00 = 0;
        break;
    }
}

/* Runs the handler of a stage record: calls the function that the table St1a_arena_intro_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St1a_arena_intro_phases[obj->f04])(obj);
}

/* Zeroes St1a_sequence_pair_first_position_9714, St1a_sequence_pair_first_previous_value_9714 and St1a_sequence_pair_cursor_9714 and sets St1a_sequence_pair_first_script_9714 = St1a_sequence_pair_first_scripts_9714[sequence_index]. */
void Stg_sequence_pair_select_first_9714(s32 sequence_index) {
    u32 *entry = &St1a_sequence_pair_first_scripts_9714[sequence_index];

    St1a_sequence_pair_first_position_9714 = 0;
    St1a_sequence_pair_first_previous_value_9714 = 0;
    St1a_sequence_pair_cursor_9714 = 0;
    St1a_sequence_pair_first_script_9714 = *entry;
}

/* Zeroes St1a_sequence_pair_second_position_9714, St1a_sequence_pair_second_previous_value_9714 and St1a_sequence_pair_second_value_9714 and sets St1a_sequence_pair_second_script_9714 = St1a_sequence_pair_second_scripts_9714[sequence_index]. */
void Stg_sequence_pair_select_second_9714(s32 sequence_index) {
    u32 *entry = &St1a_sequence_pair_second_scripts_9714[sequence_index];

    St1a_sequence_pair_second_position_9714 = 0;
    St1a_sequence_pair_second_previous_value_9714 = 0;
    St1a_sequence_pair_second_value_9714 = 0;
    St1a_sequence_pair_second_script_9714 = *entry;
}

/* The second st1a copy of Stg_sequence_pair_step_player (suffix rule), the step that goes with
 * Stg_sequence_pair_select_first_9714 / _second_9714: the same code over the block St1a_sequence_pair_cursor_9714 (index
 * St1a_sequence_pair_first_position_9714 through the script at St1a_sequence_pair_first_script_9714, 0x7E holds, 0x7F restarts; the second cursor at +5 / +0xC),
 * then the +0 and +3 bytes go to the player's f168 and f169. */
void Stg_sequence_pair_step_player_b(void) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* PS1-layout: the second channel's 0x10-byte StgScriptCur block, reached through the PS1 address of the one-byte symbol as in
     * Stg_sequence_pair_step_player. The index bytes +2 and +5 stay raw u8 views: the original reads them as u8 (cast to s8 at the
     * index) and stores them as u8, while StgScriptCur declares idx0 / idx1 s8 (subreclint cast-sign). */
    StgScriptCur *cursors = PS1_P(StgScriptCur, PS1_A(&St1a_sequence_pair_cursor_9714));
    s8 first_cursor; /* NEEDED (formlint): local first_cursor: s8 -> s32: 13 differing lines, size 232 -> 228 B. */
    s8 second_cursor; /* NEEDED (formlint): local second_cursor: s8 -> s32: 13 differing lines, size 232 -> 224 B. */
    u32 current_byte;

    first_cursor = St1a_sequence_pair_first_position_9714;
    if (PS1_P(s8, St1a_sequence_pair_first_script_9714)[first_cursor + 1] != 0x7E) {
        if (PS1_P(s8, St1a_sequence_pair_first_script_9714)[first_cursor + 1] == 0x7F) {
            St1a_sequence_pair_first_position_9714 = 0;
        } else {
            St1a_sequence_pair_first_position_9714 = first_cursor + 1;
        }
    }
    cursors->first_value = PS1_P(u8, cursors->script0)[(s8)*(u8 *)((u8 *)cursors + 2)]; /* PS1-layout: idx0 read as u8 */
    cursors->f1 = cursors->first_value; /* NEEDED (formlint): reread cursors->f0 x2 cached in a new local of the field's own type: 26 differing lines. */
    second_cursor = *(u8 *)((u8 *)cursors + 5); /* PS1-layout: idx1 read as u8 */
    /* NEEDED (formlint): reread cursors->script1 x3 cached in a new local of the field's own type: 9 differing lines, size 232 -> 228 B. */
    if (PS1_P(s8, cursors->script1)[second_cursor + 1] != 0x7E) {
        if (PS1_P(s8, cursors->script1)[second_cursor + 1] == 0x7F) {
            *(u8 *)((u8 *)cursors + 5) = 0; /* PS1-layout: idx1 stored as u8 */
        } else {
            *(u8 *)((u8 *)cursors + 5) = second_cursor + 1; /* PS1-layout: idx1 stored as u8 */
        }
    }
    current_byte = PS1_P(u8, cursors->script1)[(s8)*(u8 *)((u8 *)cursors + 5)]; /* PS1-layout: idx1 read as u8 */
    cursors->second_value = current_byte;
    player->f168 = cursors->first_value;
    cursors->f4 = current_byte;
    player->f169 = cursors->second_value;
}

/* Sets D_800C356C = -1, Stage_request_stage = 0x1A, Stage_request_entry = event_index, D_800C3560 = field_3560, D_800C3562 =
 * field_3562, D_800C3564 = field_3564, D_800C356A = field_356a, D_800C356D = 0 and D_800C3571 and D_800C3570 =
 * 0xFF. */
void MainGate_set_stage1A_entry_request_at(s8 event_index, s16 field_3560, s16 field_3562, s16 field_3564, u16 field_356a) {
    D_800C356C = -1;
    Stage_request_stage = 0x1A;
    Stage_request_entry = event_index;
    D_800C3560 = field_3560;
    D_800C3562 = field_3562;
    D_800C3564 = field_3564;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C356A = field_356a;
}

/* Adds a grey, semi-transparent fullscreen tile and its draw mode
 * to the active ordering table. The caller supplies the shade. */
void MainGate_draw_grey_screen_tile(s8 shade) {
    u32 *packet_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile;
    DR_MODE *draw_mode;
    StgDB *draw_buffer;

    tile = PS1_P(TILE, *packet_cursor);
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->r0 = shade;
    tile->g0 = shade;
    tile->b0 = shade;
    tile->code |= 2;
    draw_mode = PS1_P(DR_MODE, *packet_cursor + 0x10);
    *packet_cursor = PS1_A(draw_mode);
    SetDrawMode(draw_mode, 0, 0, 0x4F, 0);
    *packet_cursor += 0xC;
    draw_buffer = PS1_P(StgDB, D_80098934[0]);
    addPrim(&draw_buffer->ot, tile);
    addPrim(&draw_buffer->ot, draw_mode);
}
