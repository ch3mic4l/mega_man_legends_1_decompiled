/* st03 (ST03.BIN): STAGE_CARDON_FOREST, the game's save label "Cardon Forest" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "bearing.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "ovl/stgrect.h"
#include "objhdr.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"

void Stg_spawn_list_by_index(s32);
void Stg_run_queued_obj_handlers(void);
u8 *Scene_spawn_record(u8 *spawn_record);

s32 Chase_step_toward_player(void *, u8 *);

void St03_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);

void Stg_particle_fade_step(StgRec *);

void Camera_step_scene_script(void);
void Scene_step_script_record(void);

void Stg_leash_obj_hover(StgRec *);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;


void Pool_defer_class60_free(u8 *rec);

void Pool_release_small_effect(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

extern u8 St03_pool_20_handler_rows[];
extern u8 St03_pool_40_handler_rows[];
extern u8 St03_pool_60_handlers[];
extern u8 St03_effect_kind_handlers[];
extern u8 St03_pool_C0_handlers[];
extern u8 St03_pool_E0_handlers[];
/* Stores the PS1 addresses of St03_pool_20_handler_rows, St03_pool_40_handler_rows, St03_pool_60_handlers, St03_effect_kind_handlers, St03_pool_C0_handlers and St03_pool_E0_handlers in the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and +0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St03_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St03_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St03_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St03_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St03_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St03_pool_E0_handlers);
}

extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern s8 D_800C356D[], D_800B55FE[];
extern u32 St03_entry_backdrop_lists[], St03_entry_spawn_lists[], St03_entry_scratchpad50_words[], St03_entry_environment_indices[];
extern u32 St03_entry_environment_records[], St03_environment_blocks[]; /* 40-byte and 8-byte records, passed on by address */
s32 Sce_flag_test(u32);
void Stg_setup_area_locks(void);

/* Draw set-up of the title entry D_800C1B61 selects (the st03 copy of the Stg_entry_setup family, docs/naming.md; it ends in Stg_setup_area_locks, the controller's next step; the rectangle table is addressed as the constant it is, include/ovl/stgrect.h: the
 * operand order of the original's `addu at,index,at`). The entry's rectangle goes to scratchpad 0x40..0x47, its word to 0x48, 0x8015C000 at 0x4C and a table word at 0x50. Then, with
 * D_800C1B62 zero: entry 1 asks flag 0x1A (set: Game_work 0x89..0x8B = 3, 1, 0 and D_800B55FE = 1; clear and flag 3 clear: D_800B55FE = 0 and the player's byte 0 |= 3), entries 0 and 2
 * store whether flag 0x1A is set in the player's byte 0x44E (which is D_800B55FE, the same byte), the others 0; with D_800C1B62 nonzero no flag is asked: entry 1 sets the three
 * Game_work bytes and byte 0x44E = 1, entries 0 and 2 byte 0x44E = 1, the others 0. The entry byte is reloaded after the branch for the table words and the spawn list, and again
 * after Stage_spawn_entry_list for the block and the record. Equivalence test kept: src/pc/functest/st03_Stg_entry_setup.c. */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    u32 rect_word;
    PL_WORK *pl = (PL_WORK *)Player_work;
    Backdrop_load_layers(PS1_P(void, St03_entry_backdrop_lists[D_800C1B61[0]]));
    rect_off = D_800C1B61[0] * 8;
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
    rect_word = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_word;
    if (D_800C1B62[0] == 0) {
        switch (D_800C1B61[0]) {
        case 0:
        case 2:
            if (Sce_flag_test(0x1A) == 0) {
                pl->f44E = 0;
            } else {
                pl->f44E = 1;
            }
            break;
        case 1:
            if (Sce_flag_test(0x1A) != 0) {
                D_800C1B89[0] = 3;
                D_800C1B8A[0] = 1;
                D_800C1B8B[0] = 0;
                PS1_RAM_REF(s8, D_800B55FE[0]) = 1;
            } else if (Sce_flag_test(3) == 0) {
                PS1_RAM_REF(s8, D_800B55FE[0]) = 0;
                pl->f00 |= 3;
            }
            break;
        default:
            pl->f44E = 0;
            break;
        }
    } else {
        switch (D_800C1B61[0]) {
        case 1:
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            D_800C1B8B[0] = 0;
            /* fall through */
        case 0:
        case 2:
            pl->f44E = 1;
            break;
        default:
            pl->f44E = 0;
            break;
        }
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St03_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St03_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    Scene_apply_environment((u8 *)&St03_environment_blocks[St03_entry_environment_indices[D_800C1B61[0]] * 2], (u8 *)&St03_entry_environment_records[D_800C1B61[0] * 10]);
    Map_overlay_select_stage_row(0);
    Stg_setup_area_locks();
}

extern s32 St03_landing_effects_spawned;
extern StgEnt8 St03_area_lock_ids[]; /* the 8-byte table Scene_apply_area_lock_rows reads, ahead of St03_area_lock_flag_rows */
extern StgEnt8 St03_area_lock_flag_rows[];
extern s32 D_800989FC;
void Scene_clear_spawned_actor_tracking(void);
void St03_set_forest_landing_effects_state_2(void);

/* Applies the area's lock table at the end of Stg_entry_setup.
 * Area 0 also applies the first story override for flags 2, 0xE and 0, in that order.
 * Runs the deferred landing-effect step when St03_landing_effects_spawned is set to 1. */
void Stg_setup_area_locks(void) {
    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows((u8 *)St03_area_lock_ids, (u8 *)&St03_area_lock_flag_rows[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (Sce_flag_test(2) != 0) {
            Scene_apply_area_lock_rows((u8 *)St03_area_lock_ids, (u8 *)&St03_area_lock_flag_rows[14]);
        } else if (Sce_flag_test(0xE) != 0) {
            Scene_apply_area_lock_rows((u8 *)St03_area_lock_ids, (u8 *)&St03_area_lock_flag_rows[13]);
        } else if (Sce_flag_test(0) != 0) {
            Scene_apply_area_lock_rows((u8 *)St03_area_lock_ids, (u8 *)&St03_area_lock_flag_rows[12]);
        }
    }
    D_800989FC = 0;
    if (St03_landing_effects_spawned == 1) {
        St03_set_forest_landing_effects_state_2();
    }
    St03_landing_effects_spawned = 0;
}


extern TitleCtl D_800989F8;
extern u32 St03_area_handler_rows[];
extern u32 St03_entry_scene_handlers[];

/* The handlers of St03_entry_scene_handlers return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

/* When Sce_flag_test(0x1FF) is zero, calls the handler St03_entry_scene_handlers[D_800C1B61[0]] with D_800989F8. When it is non-zero (re-tested after the first call), calls handler
 * D_800C1B61[0] of the table that St03_area_handler_rows[D_800C1B62[0]] points to, with D_800989F8. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(TitleFnR, St03_entry_scene_handlers[D_800C1B61[0]])(&D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, St03_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}


/* Area 0 handler of the Cardon Forest area table St03_chapter_0_area_handlers (St03_area_handler_rows[0]): on its first step (f04 = 0), while scene
 * flag 2 is clear, spawns list 0x11 through Stg_spawn_list_by_index and marks the step 0xFF (done). With flag 2 set it does nothing. */
void St03_spawn_area_list_11_unless_flag_2(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0 && Sce_flag_test(2) == 0) {
        Stg_spawn_list_by_index(0x11);
        area->f04 = 0xFF;
    }
}

void Sce_flag_clear(u32 id);
extern s8 St03_forest_landing_cell_origin_x, St03_forest_landing_cell_origin_z;
extern u8 St03_forest_landing_cell_extent_x, St03_forest_landing_cell_extent_z;
void Stg_spawn_forest_landing_effects(s32);

/* Set up the landing area from story flags. The police-car scene
 * starts when the player enters its trigger cell. Flag 0x604 then
 * starts the scene by the Flutter. */
void Stg_step_forest_landing_area(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        if (Sce_flag_test(0xC) != 0) {
            Stg_spawn_list_by_index(5);
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0xE) != 0) {
            Stg_spawn_list_by_index(4);
            ctl->state = 0xFF;
            Stg_spawn_forest_landing_effects(1);
        } else if (Sce_flag_test(0xD) != 0) {
            Stg_spawn_list_by_index(3);
            ctl->state = 0xFF;
            Stg_spawn_forest_landing_effects(1);
        } else if (Sce_flag_test(0) != 0) {
            Stg_spawn_list_by_index(2);
            ctl->state = 0xFF;
            Stg_spawn_forest_landing_effects(0);
        } else if (Sce_flag_test(4) != 0) {
            Stg_spawn_list_by_index(1);
            ctl->state = 2;
            Stg_spawn_forest_landing_effects(0);
        } else if (Sce_flag_test(3) != 0) {
            Stg_spawn_list_by_index(0);
            ctl->state = 1;
            Stg_spawn_forest_landing_effects(0);
        } else {
            Stg_spawn_list_by_index(0);
            Scene_start_transition(8);
            SCENE_STATE_BYTE = 0;
            ctl->state = 1;
            Stg_spawn_forest_landing_effects(0);
        }
        break;
    case 1:
        if (Sce_flag_test(3) != 0) {
            if (Sce_flag_test(4) != 0) {
                goto adv;
            }
            if (Sce_flag_test(0x605) == 0) {
                s32 cell_x = ((s16) * (u16 *)Player_work_pos >> 9) - St03_forest_landing_cell_origin_x;
                s32 cell_z = ((s16) * (u16 *)D_800B51C8 >> 9) - St03_forest_landing_cell_origin_z;
                if ((u32)cell_x < St03_forest_landing_cell_extent_x && (u32)cell_z < St03_forest_landing_cell_extent_z) {
                    Scene_start_transition(8);
                    SCENE_STATE_BYTE = 1;
                    Sce_flag_set(0x605);
                }
            }
        }
        break;
    case 2:
        if (Sce_flag_test(0) != 0) {
            goto adv;
        }
        if (Sce_flag_test(0x604) != 0) {
            Sce_flag_clear(0x604);
            Scene_start_transition(8);
            SCENE_STATE_BYTE = 2;
        }
        break;
    }
    return;
adv:
    ctl->state++;
}

extern u32 Scene_slot_actors[];

/* State machine of a scene controller on ctl->state. State 0 tests scene flags (func_8001DA58) in a fixed order and calls Stg_spawn_list_by_index
 * with a number chosen by the first flag that is set (the branch needing flags 1 and 2 calls Scene_start_transition(8) and sets SCENE_STATE_BYTE to
 * 3 instead; the flag 0xC branch also calls Stg_run_queued_obj_slot(0) and Scene_spawn_record when flag 0x22 is set and flag 0x45 is clear), then sets the
 * state to 2 or 0xFF (the last three branches call Sce_flag_set(0x60A) first). State 2 sets 0xFF on flag 6, or on flag 0x604 clears it,
 * calls Scene_start_transition(8) and sets SCENE_STATE_BYTE to 4. State 3 acts on flag 0x1A (Moji_start_stage_message, Stg_run_queued_obj_handlers, Stg_spawn_list_by_index(0xA), state
 * 0xFF). State 4 keeps Scene_slot_actors[0] across Scene_start_transition(0x60) and goes to state 5. State 5, on flag 0x45, calls Pool_defer_class20_free on the
 * record that slot points to when its first byte is nonzero, calls Scene_start_transition(0x61), Sce_flag_set(0x46) and goes to state 0xFF. State
 * 0xFF does nothing. */
#ifdef NON_MATCHING
/* FUNCTIONAL: title-controller state handler. Direct literal tail calls and a typed
 * actor used for its flag and free call reduce the strict diff from 68 to 37 lines.
 * The C is 728 B against 724 B: register allocation, the actor-slot base reload and
 * delay-slot scheduling still differ. Equivalence: src/pc/functest/st03_St03_step_area_2_scene_select.c.
 * m7-fablepass10: the original passes a zero to Stg_run_queued_obj_handlers, which takes no argument, and keeps
 * state 4's slot word and the spawned record in one register; the forms that reach it need that refused argument
 * (docs/hard/hard-m7-fablepass10.md), so this body stays.
 * m7-fbxarg1 (FBURN-Q1 (a), 2026-12-08): ruling admitted, not closed: the zero argument is admitted (PS1_CALL_EXTRA_ARG), but
 * the admitted symbol-view Scene_work.f24 keeps slot 0's address in a register across Scene_start_transition (50 lines with
 * the macro); only the refused scalar extern gives the original's lui/lw reloads (docs/hard/hard-m7-fbxarg1.md). */
void Stg_run_queued_obj_slot(s8);
void Sce_flag_set(u32 n);
extern u8 St03_area_2_spawn_record[];

void St03_step_area_2_scene_select(TitleCtl *ctl) {
    u8 *spawned; /* the object Scene_spawn_record returns for the table at St03_area_2_spawn_record */
    ObjHdr *actor;
    u32 val; /* the first actor slot saved across the scene change in state 4 */

    switch (ctl->state) {
    case 0:
        if (Sce_flag_test(6) != 0) {
            Stg_spawn_list_by_index(0x10);
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0x17) != 0) {
            Stg_spawn_list_by_index(0xC);
            ctl->state = 2;
        } else if (Sce_flag_test(1) != 0 && Sce_flag_test(2) != 0) {
            ctl->state = 2;
            Scene_start_transition(8);
            SCENE_STATE_BYTE = 3;
        } else if (Sce_flag_test(0x1A) != 0) {
            Stg_spawn_list_by_index(0xA);
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0xC) != 0) {
            Stg_spawn_list_by_index(9);
            if (Sce_flag_test(0x22) != 0 && Sce_flag_test(0x45) == 0) {
                Stg_run_queued_obj_slot(0);
                spawned = Scene_spawn_record(St03_area_2_spawn_record);
                spawned[6] &= 0xDF; /* PS1-layout */
            }
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0xE) != 0) {
            Stg_spawn_list_by_index(8);
            ctl->state = 0xFF;
        } else {
            if (Sce_flag_test(0xD) != 0) {
                Stg_spawn_list_by_index(7);
                Sce_flag_set(0x60A);
                ctl->state = 0xFF;
                break;
            }
            if (Sce_flag_test(4) != 0) {
                Stg_spawn_list_by_index(6);
                Sce_flag_set(0x60A);
                ctl->state = 0xFF;
                break;
            }
            Stg_spawn_list_by_index(6);
            Sce_flag_set(0x60A);
            ctl->state = 0xFF;
            break;
        }
        break;
    case 2:
        if (Sce_flag_test(6) != 0) {
            ctl->state = 0xFF;
        } else if (Sce_flag_test(0x604) != 0) {
            Sce_flag_clear(0x604);
            Scene_start_transition(8);
            SCENE_STATE_BYTE = 4;
        }
        break;
    case 3:
        if (Sce_flag_test(0x1A) != 0) {
            Moji_start_stage_message(0, 0x67);
            Stg_run_queued_obj_handlers();
            Stg_spawn_list_by_index(0xA);
            ctl->state = 0xFF;
        }
        break;
    case 4:
        val = Scene_slot_actors[0];
        Scene_start_transition(0x60);
        Scene_slot_actors[0] = val;
        ctl->state = 5;
        break;
    case 5:
        if (Sce_flag_test(0x45) != 0) {
            actor = PS1_P(ObjHdr, Scene_slot_actors[0]);
            if (actor->flag != 0) {
                Pool_defer_class20_free((u8 *)actor);
            }
            Scene_start_transition(0x61);
            Sce_flag_set(0x46);
            ctl->state = 0xFF;
        }
        break;
    case 0xFF:
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/area_spawns_and_forest_scenes", St03_step_area_2_scene_select);
#endif

/* Area step: slot 0 of the area table St03_chapter_1_area_handlers. On its first step (f04 = 0) spawns list 0x16 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st04 `St04_spawn_actor_list_16_AE5C_4`, st04 `St04_spawn_actor_list_16_AE44_4`. */
void St03_spawn_actor_list_16_4F58_0(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x16);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x12), then f04 = 0xFF. */
void St03_spawn_actor_list_12_4F58_1(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x12);
        rec->f04 = 0xFF;
    }
}

extern s8 St03_forest_trigger_cell_origin_x;
extern s8 St03_forest_trigger_cell_origin_z;
extern u8 St03_forest_trigger_cell_extent_x;
extern u8 St03_forest_trigger_cell_extent_z;
void Scene_start_transition(s32 mode);
void Sce_flag_set(u32 n);

/* Chapter 1, Forest area 2. Loads object list 0x14 on entry. With
 * flag 0x2C set and 0x2D, 0x26 and 0x2E clear, waits for the player
 * to stand inside the trigger rectangle, then starts scene 0x1C and sets 0x2E. */
void Stg_check_forest_scene_trigger(TitleCtl *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 state = ((StgRec *)controller)->f04; /* signed: the range test is slti */
    s32 dx;
    s32 dz;

    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        Stg_spawn_list_by_index(0x14);
        ((StgRec *)controller)->f04 = 1;
    }
    if (Sce_flag_test(0x2C) != 0 && Sce_flag_test(0x2D) == 0 && Sce_flag_test(0x26) == 0 && Sce_flag_test(0x2E) == 0) {
        /* the halfwords read unsigned and sign-extended by the shift (lhu; sll 16; sra 24): a plain s16 read becomes lh; sra 8 */
        dx = ((s32)((u32)*(u16 *)&player->pos.x << 16) >> 24) - St03_forest_trigger_cell_origin_x;
        dz = ((s32)((u32)*(u16 *)&player->pos.z << 16) >> 24) - St03_forest_trigger_cell_origin_z;
        if ((u32)dx < St03_forest_trigger_cell_extent_x && (u32)dz < St03_forest_trigger_cell_extent_z) {
            Scene_start_transition(0x1C);
            Sce_flag_set(0x2E);
        }
    } else {
        ((StgRec *)controller)->f04 = 0xFF;
    }
}

u8 *Pool_take_class20_actor(void);

/* Slot 0 of the area handler table St03_chapter_2_area_handlers (slots 1 and 2: St03_spawn_actor_lists_13_25_4F7C_1,
 * St03_spawn_actor_list_15_4F7C_2). When f04 is 0: takes a class-0x20 actor slot (Pool_take_class20_actor) and,
 * when it got one, marks it in use (byte 0 = 1) as kind 9 (byte 2) with byte 4 = 2. Then f04 = 0xFF. */
void St03_spawn_kind_09_actor_4F7C_0(TitleCtl *h) {
    StgRec *obj;

    if (((StgRec *)h)->f04 == 0) {
        obj = (StgRec *)Pool_take_class20_actor();
        if (obj != NULL) {
            obj->f00 = 1;
            obj->f02 = 9;
            obj->f04 = 2;
        }
        ((StgRec *)h)->f04 = 0xFF;
    }
}

/* Slot 1 of the area handler table St03_chapter_2_area_handlers (St03_spawn_actor_lists_13_25_4FA0_1 is the same function).
 * When state is 0: Stg_spawn_list_by_index(0x13), Stg_spawn_list_by_index(0x25), state = 0xFF. */
void St03_spawn_actor_lists_13_25_4F7C_1(TitleCtl *ctl) {
    if (ctl->state == 0) {
        Stg_spawn_list_by_index(0x13);
        Stg_spawn_list_by_index(0x25);
        ctl->state = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x15), then f04 = 0xFF. */
void St03_spawn_actor_list_15_4F7C_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x15);
        rec->f04 = 0xFF;
    }
}

/* Area step table St03_chapter_3_area_handlers selects this empty list handler in slot 0. */
void St03_idle_area_entry_4FA0_0(TitleCtl *ctl) {}

/* Slot 1 of the area handler table St03_chapter_3_area_handlers, also listed in D_8011C69C. When state is 0: Stg_spawn_list_by_index(0x13),
 * Stg_spawn_list_by_index(0x25), state = 0xFF (the same body as St03_spawn_actor_lists_13_25_4F7C_1). */
void St03_spawn_actor_lists_13_25_4FA0_1(TitleCtl *ctl) {
    if (ctl->state == 0) {
        Stg_spawn_list_by_index(0x13);
        Stg_spawn_list_by_index(0x25);
        ctl->state = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x15), then f04 = 0xFF. */
void St03_spawn_actor_list_15_4FA0_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x15);
        rec->f04 = 0xFF;
    }
}

/* Area step: slot 0 of the area table St03_chapter_4_area_handlers. On its first step (f04 = 0) spawns list 0x17 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st04 `St04_spawn_actor_list_17_AE44_1`, st04 `St04_spawn_actor_list_17_AE5C_1`. */
void St03_spawn_actor_list_17_4FC4_0(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x17);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x18), then f04 = 0xFF. */
void Stg_area_spawn_list_18_once(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x18);
        rec->f04 = 0xFF;
    }
}

/* Area step: slot 2 of the area table St03_chapter_4_area_handlers. On its first step (f04 = 0) spawns list 0x19 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st04 `St04_spawn_actor_list_19_ADFC_2`, st04 `St04_spawn_actor_list_19_ADE4_2`. */
void St03_spawn_actor_list_19_4FC4_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x19);
        rec->f04 = 0xFF;
    }
}

/* Area step table St03_chapter_5_area_handlers selects this empty list handler in slot 0. */
void St03_idle_area_entry_4FE8_0(TitleCtl *ctl) {}

/* Area step: slot 1 of the area table St03_chapter_5_area_handlers. On its first step (f04 = 0) spawns list 0x13 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st04 `St04_spawn_actor_list_13_ADFC_4`, st04 `St04_spawn_actor_list_13_ADE4_4`. */
void St03_spawn_actor_list_13_4FE8_1(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x13);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x15), then f04 = 0xFF. */
void St03_spawn_actor_list_15_4FE8_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x15);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x1A), then f04 = 0xFF. */
void St03_spawn_actor_list_1A_500C_0(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x1A);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x1B), then f04 = 0xFF. */
void St03_spawn_actor_list_1B_500C_1(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x1b);
        rec->f04 = 0xFF;
    }
}

/* St03_chapter_6_area_handlers[2] (after St03_spawn_actor_list_1B_500C_1): when f04 is 0, Stg_spawn_list_by_index(0x1C), then f04 = 0xFF. */
void St03_spawn_actor_list_1C_500C_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x1c);
        rec->f04 = 0xFF;
    }
}

/* Area 6 handler of the Cardon Forest area table St03_chapter_7_area_handlers (St03_area_handler_rows[7]): on its first step (f04 = 0) spawns list 0x1D
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St03_spawn_area_list_1D(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x1d);
        area->f04 = 0xFF;
    }
}

/* Area 7 handler of the Cardon Forest area table St03_chapter_7_area_handlers (St03_area_handler_rows[7]): on its first step (f04 = 0) spawns list 0x1E
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St03_spawn_area_list_1E(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x1e);
        area->f04 = 0xFF;
    }
}

/* Area 0 handler of the Cardon Forest area table St03_chapter_8_area_handlers (St03_area_handler_rows[8]): on its first step (f04 = 0) spawns list 0x1F
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St03_spawn_area_list_1F(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x1f);
        area->f04 = 0xFF;
    }
}

/* When f04 is 0: Stg_spawn_list_by_index(0x20), then f04 = 0xFF. */
void Stg_area_spawn_list_20_once(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x20);
        rec->f04 = 0xFF;
    }
}

/* Area 2 handler of the Cardon Forest area table St03_chapter_8_area_handlers (St03_area_handler_rows[8]): on its first step (f04 = 0) spawns list 0x21
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St03_spawn_area_list_21(TitleCtl *ctl) {
    StgRec *area = (StgRec *)ctl;
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x21);
        area->f04 = 0xFF;
    }
}

/* Area 0 of the Cardon Forest area table St03_chapter_9_area_handlers (St03_area_handler_rows[9]): on its first step (f04 = 0) spawns list 0x22
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). Same family as St03_spawn_area_list_22_b. */
void St03_spawn_area_list_22_a(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x22);
        rec->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St03_chapter_9_area_handlers. On its first step (f04 = 0) spawns list 0x23 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_23_509C_1`, st04 `St04_spawn_actor_list_23_AE74_1`. */
void St03_spawn_actor_list_23_5078_1(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x23);
        rec->f04 = 0xFF;
    }
}

/* Area step: slot 2 of the area table St03_chapter_9_area_handlers. On its first step (f04 = 0) spawns list 0x24 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_24_509C_2`, st04 `St04_spawn_actor_list_24_AE8C_1`. */
void St03_spawn_actor_list_24_5078_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x24);
        rec->f04 = 0xFF;
    }
}

/* Area 0 of the Cardon Forest area table St03_chapter_A_area_handlers (St03_area_handler_rows[10]): on its first step (f04 = 0) spawns list 0x22
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). Same family as St03_spawn_area_list_22_a. */
void St03_spawn_area_list_22_b(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x22);
        rec->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St03_chapter_A_area_handlers. On its first step (f04 = 0) spawns list 0x23 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_23_5078_1`, st04 `St04_spawn_actor_list_23_AE74_1`. */
void St03_spawn_actor_list_23_509C_1(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x23);
        rec->f04 = 0xFF;
    }
}

/* Area step: slot 2 of the area table St03_chapter_A_area_handlers. On its first step (f04 = 0) spawns list 0x24 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_24_5078_2`, st04 `St04_spawn_actor_list_24_AE8C_1`. */
void St03_spawn_actor_list_24_509C_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0) {
        Stg_spawn_list_by_index(0x24);
        rec->f04 = 0xFF;
    }
}

/* Area 0 of the flag table St03_entry_scene_handlers (Stg_area_handler_run), a Stg_flag_1FF_set variant: on its first step, with scene flag
 * 0x235 set, it sets flags 0x7E2, 0x7E3, 0x7E4 and 0x7E8. A record held at f04 = 0xFF returns 1 without touching flag 0x1FF
 * (it stays as it was, set or clear); at any other f04 it sets 0x1FF and returns 0. */
s32 St03_flag_1FF_set_with_flags_7E2_7E8_unless_held(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;

    switch (rec->f04) {
    case 0:
        if (Sce_flag_test(0x235U) != 0) {
            Sce_flag_set(0x7E2U);
            Sce_flag_set(0x7E3U);
            Sce_flag_set(0x7E4U);
            Sce_flag_set(0x7E8U);
        }
        break;
    case 0xFF:
        return 1;
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

/* When f04 is 0 and Sce_flag_test(0x235) is non-zero: Sce_flag_set(0x7E2, 0x7E3, 0x7E4, 0x7E8) in turn. Then Sce_flag_set(0x1FF); returns 0. */
s32 Stg_flag_1FF_set_with_flags_7E2_7E8_slot_1(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0 && Sce_flag_test(0x235) != 0) {
        Sce_flag_set(0x7E2);
        Sce_flag_set(0x7E3);
        Sce_flag_set(0x7E4);
        Sce_flag_set(0x7E8);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

/* The same body as Stg_flag_1FF_set_with_flags_7E2_7E8_slot_1: when f04 is 0 and Sce_flag_test(0x235) is non-zero: Sce_flag_set(0x7E2, 0x7E3, 0x7E4, 0x7E8) in turn; then Sce_flag_set(0x1FF); returns 0. */
s32 Stg_flag_1FF_set_with_flags_7E2_7E8_slot_2(TitleCtl *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f04 == 0 && Sce_flag_test(0x235) != 0) {
        Sce_flag_set(0x7E2);
        Sce_flag_set(0x7E3);
        Sce_flag_set(0x7E4);
        Sce_flag_set(0x7E8);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

void Stg_advance_flags_23A_23B_by_timer_and_spawn(void);
u8 *Scene_spawn_preserving_slot(u8 *);
extern u8 St03_flag_phase_spawn_records[];
/* When f04 is 0 and Sce_flag_test(0x238) is non-zero: if Sce_flag_test(0x239) is non-zero, Stg_advance_flags_23A_23B_by_timer_and_spawn(); else Sce_flag_set(0x239), Scene_spawn_preserving_slot(St03_flag_phase_spawn_records).
 * Then Sce_flag_set(0x1FF); returns 0. */
s32 Stg_flag_1FF_set_with_flag_238_spawn(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x238) != 0)) {
        if (Sce_flag_test(0x239) != 0) {
            Stg_advance_flags_23A_23B_by_timer_and_spawn();
        } else {
            Sce_flag_set(0x239);
            Scene_spawn_preserving_slot(St03_flag_phase_spawn_records);
        }
    }
    Sce_flag_set(0x1FF);
    return 0;
}

/* When f04 is 0 and Sce_flag_test(0x239) is non-zero: Stg_advance_flags_23A_23B_by_timer_and_spawn(). Then Sce_flag_set(0x1FF); returns 0. */
s32 Stg_flag_1FF_set_with_flag_239_step(TitleCtl *h) {
    if ((((StgRec *)h)->f04 == 0) && (Sce_flag_test(0x239) != 0)) {
        Stg_advance_flags_23A_23B_by_timer_and_spawn();
    }
    Sce_flag_set(0x1FF);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (Sce_flag_set), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(TitleCtl *h) {
    Sce_flag_set(0x1FF);
    return 0;
}

extern u32 St03_landing_effect_handles[];

extern u16 St03_landing_effect_position_0[], St03_landing_effect_position_1[];
extern u8 St03_landing_0_0_byte_0E, St03_landing_0_0_byte_0F;
extern s16 St03_landing_0_0_warmup_steps;
extern u32 St03_landing_0_0_word_28;
extern u8 St03_landing_0_1_byte_0E, St03_landing_0_1_byte_0F;
extern s16 St03_landing_0_1_warmup_steps;
extern u32 St03_landing_0_1_word_28;
extern u8 St03_landing_0_2_byte_0E, St03_landing_0_2_byte_0F;
extern s16 St03_landing_0_2_warmup_steps;
extern u32 St03_landing_0_2_word_28;
extern u8 St03_landing_0_3_byte_0E, St03_landing_0_3_byte_0F;
extern s16 St03_landing_0_3_warmup_steps;
extern u32 St03_landing_0_3_word_28;
extern u8 St03_landing_1_0_byte_0E, St03_landing_1_0_byte_0F;
extern s16 St03_landing_1_0_warmup_steps;
extern u32 St03_landing_1_0_word_28;
extern u8 St03_landing_1_1_byte_0E, St03_landing_1_1_byte_0F;
extern s16 St03_landing_1_1_warmup_steps;
extern u32 St03_landing_1_1_word_28;
extern u8 St03_landing_1_2_byte_0E, St03_landing_1_2_byte_0F;
extern s16 St03_landing_1_2_warmup_steps;
extern u32 St03_landing_1_2_word_28;
extern u8 St03_landing_1_3_byte_0E, St03_landing_1_3_byte_0F;
extern s16 St03_landing_1_3_warmup_steps;
extern u32 St03_landing_1_3_word_28;
u8 *Stg_particle_emitter_spawn_warmed(u16 *, u8, u8, s16, u32, u8);

/* Spawn four effects from the landing area's selected layout.
 * Keep the handles in St03_landing_effect_handles for the later state change. */
void Stg_spawn_forest_landing_effects(s32 variant) {
    u16 *spawn_entry;
    St03_landing_effects_spawned = 1;
    switch (variant) {
    case 0:
        spawn_entry = St03_landing_effect_position_0;
        St03_landing_effect_handles[0] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_0_0_byte_0E, St03_landing_0_0_byte_0F, St03_landing_0_0_warmup_steps, St03_landing_0_0_word_28, 0));
        spawn_entry += 8;
        St03_landing_effect_handles[1] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_0_1_byte_0E, St03_landing_0_1_byte_0F, St03_landing_0_1_warmup_steps, St03_landing_0_1_word_28, 0));
        spawn_entry += 8;
        St03_landing_effect_handles[2] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_0_2_byte_0E, St03_landing_0_2_byte_0F, St03_landing_0_2_warmup_steps, St03_landing_0_2_word_28, 0));
        spawn_entry += 8;
        St03_landing_effect_handles[3] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_0_3_byte_0E, St03_landing_0_3_byte_0F, St03_landing_0_3_warmup_steps, St03_landing_0_3_word_28, 0));
        break;
    case 1:
        spawn_entry = St03_landing_effect_position_1;
        St03_landing_effect_handles[0] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_1_0_byte_0E, St03_landing_1_0_byte_0F, St03_landing_1_0_warmup_steps, St03_landing_1_0_word_28, 0));
        spawn_entry += 8;
        St03_landing_effect_handles[1] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_1_1_byte_0E, St03_landing_1_1_byte_0F, St03_landing_1_1_warmup_steps, St03_landing_1_1_word_28, 0));
        spawn_entry += 8;
        St03_landing_effect_handles[2] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_1_2_byte_0E, St03_landing_1_2_byte_0F, St03_landing_1_2_warmup_steps, St03_landing_1_2_word_28, 0));
        spawn_entry += 8;
        St03_landing_effect_handles[3] = PS1_A(Stg_particle_emitter_spawn_warmed(spawn_entry, St03_landing_1_3_byte_0E, St03_landing_1_3_byte_0F, St03_landing_1_3_warmup_steps, St03_landing_1_3_word_28, 0));
    }
}

/* For i in 0..3: the record whose PS1 address is St03_landing_effect_handles[i] gets f08 = 2. */
void St03_set_forest_landing_effects_state_2(void) {
    s16 i = 0; /* asm: `sll v1,v1,16; sra v1,v1,16` narrows the counter (v1/v1) that an addiu steps */

    do {
        PS1_P(StgRec, St03_landing_effect_handles[i])->f08 = 2;
        i++;
    } while (i < 4);
}

extern u16 D_800C1B72[];
extern u8 St03_timed_spawn_counts[];
extern u8 St03_entry_8_timed_spawn_counts[];
extern u8 St03_timed_spawn_records[];

/* Scene-flag timer step. The scene flags 0x23B and 0x23A form a two-bit state (sel). When the timer halfword at D_800C1B72 reaches 0xB (state 0), 0x15 (state 1)
 * or 0x1F (state 2), the state advances (0 -> 1, 1 -> 2, 2 -> 3) by setting or clearing the two flags, and the timer restarts. Then the first cnt entries of a record
 * table (base 2, or 10 when D_800C1B61[0] is 8) selected by the state are handed to Scene_spawn_preserving_slot, one record of 0x14 bytes each. */
void Stg_advance_flags_23A_23B_by_timer_and_spawn(void) {
    s32 flag_hi;
    s32 sel;
    u8 *cnt;
    s32 base;
    u32 i;

    flag_hi = Sce_flag_test(0x23BU);
    sel = (flag_hi * 2) | Sce_flag_test(0x23AU);
    /* matching form: each arm takes its own pointer to the timer and the reset tail is written in each arm (one shared pointer or a goto tail moves the registers) */
    switch (sel & 0xFF) {
    case 0: {
        u16 *t = D_800C1B72;
        if (*t >= 0xBU) {
            Sce_flag_set(0x23AU);
            Sce_flag_clear(0x23BU);
            *t = 0;
        }
        break;
    }
    case 1: {
        u16 *t = D_800C1B72;
        if (*t >= 0x15U) {
            Sce_flag_clear(0x23AU);
            Sce_flag_set(0x23BU);
            *t = 0;
        }
        break;
    }
    case 2: {
        u16 *t = D_800C1B72;
        if (*t >= 0x1FU) {
            Sce_flag_set(0x23AU);
            Sce_flag_set(0x23BU);
            *t = 0;
        }
        break;
    }
    }
    if (D_800C1B61[0] == 8) {
        cnt = St03_entry_8_timed_spawn_counts + (sel & 0xFF);
        base = 0xA;
    } else {
        cnt = St03_timed_spawn_counts + (sel & 0xFF);
        base = 2;
    }
    i = 0;
    if (*cnt != 0) {
        do {
            Scene_spawn_preserving_slot(St03_timed_spawn_records + (((base & 0xFF) + (i & 0xFF)) * 0x14));
            i++;
        } while ((i & 0xFF) < *cnt);
    }
}

extern u32 St03_dispatch_f04_handlers[];

/* Runs the handler of a stage record: calls the function that the table St03_dispatch_f04_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St03_dispatch_f04_handlers[obj->f04])(obj);
}

extern u8 St03_forest_arrival_cues_a[], St03_forest_arrival_a_camera_commands[], St03_forest_arrival_cues_b[], St03_forest_arrival_b_camera_commands[];
extern u32 D_800BC7F0, D_80098A58, St03_spawned_slot_actors[];
extern u8 D_800A395C;
extern s8 D_800C1B11;
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Scene_reset_script_counters(void);
void Camera_init_scene_motion(s32, s32, s32);
void Sound_queue_command(u16, s32, s32);
void Scene_advance_script_record(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
s32 Scene_check_skip_request(void);
void Player_clear_request(void);
void Cd_enqueue_2(s32, s32, s32);
void Sound_key_off_voices_15_to_23(void);

/* The title controller's state handler (St03_dispatch_f04_handlers): state f06 counts up through the switch (cases 0 to 11, most fall into the next); the callback record at
 * cb (byte 0 = 0xFF: none, byte 1 = its answer, the word at 4 its per-frame code) runs after it in states 2 and up, and in states 3 to 10 a finished CD read
 * (Scene_check_skip_request) restarts the sequence at state 11 with the player record's draw vector set again. */
/* Place the player and the actors for the area 1 arrival scene.
 * Advance through the callback records and handle a CD-driven skip. */
void Stg_step_forest_arrival_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor;

    switch (controller->f06) {
    case 0:
        controller->f06++;
    case 1:
        if (Actor_end_check((u8 *)player) == 0) {
            break;
        }
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St03_forest_arrival_a_camera_commands);
        controller->script_record = PS1_A(St03_forest_arrival_cues_a);
        controller->f06++;
    case 2: {
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0xEE180000;
        player->savedFix.y = 0xFFFF0000;
        player->fBD |= 0x10;
        player->savedFix.z = 0x05970000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->f448 = 0x30;
        player->savedRot.x = 0;
        player->savedRot.y = 0;
        player->savedRot.z = 0;
        actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
        actor->f04 = 2;
        actor->f08 = 0;
        actor->f56 = 0xE77;
        actor = PS1_P(StgRec, St03_spawned_slot_actors[1]);
        actor->f04 = 1;
        actor->f08 = 0;
        actor->f56 = 0xECE;
        controller->f06++;
        break;
    }
    case 3:
        if (D_800C1B11 != 2) {
            break;
        }
        ((TitleScn *)controller)->frame_counter = 1; /* the frame counter at 7, unnamed in TitleCtl */
        controller->f06++;
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St03_forest_arrival_b_camera_commands);
        controller->script_record = PS1_A(St03_forest_arrival_cues_b);
    case 4:
        if (PS1_P(u8, controller->script_record)[1] != 1) {
            break;
        }
        controller->f06++;
        player->savedFix.x = 0xEE180000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x05970000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x4E7;
        controller->countdown = 0xF;
        break;
    case 5:
        controller->countdown--;
        if (controller->countdown >= 0) {
            break;
        }
        Moji_start_stage_message(0, 1);
        controller->f06++;
        actor = PS1_P(StgRec, St03_spawned_slot_actors[1]);
        actor->f09 = 3;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        break;
    case 6:
        if (D_80098A58 & 0x08000000) {
            goto wait_cb;
        }
        Moji_start_stage_message(0, 2);
        controller->f06++;
        actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
        actor->f09 = 1;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_actors[1]);
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    case 7:
        if (D_80098A58 & 0x08000000) {
            goto wait_cb;
        }
        Scene_advance_script_record();
        Moji_start_stage_message(0, 3);
        controller->f06++;
        actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_actors[1]);
        actor->f09 = 3;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    case 8:
        if (D_80098A58 & 0x08000000) {
            goto wait_cb;
        }
        Scene_advance_script_record();
        controller->f06++;
        actor = PS1_P(StgRec, St03_spawned_slot_actors[1]);
        actor->f09 = 4;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
    case 9:
    wait_cb:
        if (PS1_P(u8, controller->script_record)[0] != 0xFF) {
            break;
        }
        Moji_start_stage_message(0, 4);
        controller->f06++;
        break;
    case 10:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->countdown = 8;
        controller->f06++;
        break;
    case 11:
        controller->countdown--;
        if (controller->countdown != 0) {
            break;
        }
        Actor_work_clear((u8 *)player);
        controller->active = 0;
        D_800A395C = 1;
        Sce_flag_set(3);
        Stg_run_queued_obj_handlers();
        Stg_spawn_list_by_index(0);
        break;
    }
    if (controller->f06 >= 2 && PS1_P(u8, controller->script_record)[0] != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, controller->script_record)[1])(controller);
    }
    if ((u8)(controller->f06 - 3) < 8 && Scene_check_skip_request() != 0) {
        Moji_work_stop_all();
        Player_clear_request();
        Cd_enqueue_2(0, 1, 0);
        Sound_key_off_voices_15_to_23();
        Sound_queue_command(0x108, 0, 0);
        controller->f06 = 0xB;
        controller->countdown = 1;
        Sce_flag_set(0xA);
        player->savedFix.x = 0xEE180000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x05970000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x4E7;
    }
}

extern u8 St03_police_car_scene_cues[], St03_police_car_scene_camera_commands[], St03_police_car_turn_target[];
extern u32 St03_spawned_slot_3_actor[]; /* the asm names the fourth word of St03_spawned_slot_actors on its own; read as an array it is reloaded after each store (a plain scalar or its CSE'd loads change the code) */

/* A title controller's intro scene handler (the same record as func_80103578; f06 is the state, f07 a frame counter, cb the callback record): states 0 and 1 wait
 * for the player record to be free (Actor_end_check), save its position and angles and skip to state 2; state 2 counts f07 down, waits for the player to stand on
 * the ground (Record_height_probe) and turns the player toward St03_police_car_turn_target by up to 0x20 a frame; state 3 sets the draw vector and the callback, places the player at a
 * fixed spot and starts the scene object; state 4 waits for the callback to finish (or counts f07, turning the player); 5 and 6 set the scene up for the
 * sequel; 7 ends the controller. A finished CD read (Scene_check_skip_request) in states 2 to 5 jumps ahead (to 6, or to 5 from 4 and 5) with the player placed again. */
/* Turn the player toward the police-car scene and start its actor and dialogue.
 * Set story flag 4 when the sequence finishes. */
void Stg_step_police_car_scene(StgRec *record) {
    TitleScn *controller = (TitleScn *)record;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 player_y;
    s32 turn_delta;

    switch (controller->scene_state) {
    case 0:
    case 1:
        if (Actor_end_check((u8 *)player) == 0) {
            break;
        }
        controller->frame_counter = 0xA;
        controller->scene_state += 2;
        player->kind = 3;
        player->f09 = 1;
        player->fBD |= 0x10;
        player->savedPos = player->pos;
        player->savedFix = player->fix;
        player->savedRot = player->rot;
        player->f448 = 0x30;
    case 2:
        if (controller->frame_counter != 0) {
            controller->frame_counter--;
            break;
        }
        player_y = player->pos.y;
        if (player_y != Record_height_probe((u8 *)player)) {
            break;
        }
        turn_delta = Bearing_step_yaw((SVECTOR *)&player->pos, (SVECTOR *)St03_police_car_turn_target, player->rot.y, 0x20); /* PS1-layout */
        if (((u32)turn_delta << 16) == 0) {
            player->f448 = 0x30;
            controller->scene_state++;
            Moji_start_stage_message(0, 0x1F);
        } else {
            player->f448 = 0xD;
            player->savedRot.y = (player->savedRot.y + turn_delta) & 0xFFF;
        }
        break;
    case 3:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        Sound_queue_command(0x10E, 0, 0);
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St03_police_car_scene_camera_commands);
        controller->cb = PS1_A(St03_police_car_scene_cues);
        player->savedFix.x = 0xF6400000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x13C90000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
        player->savedRot.y = 0x8C0;
        PS1_P(StgRec, St03_spawned_slot_3_actor[0])->f09 = 1;
        *(s16 *)(PS1_P(u8, St03_spawned_slot_3_actor[0]) + 0xA) = 0; /* PS1-layout: the state byte and f0B cleared together */
        PS1_P(StgRec, St03_spawned_slot_3_actor[0])->f56 = 0x600;
        controller->frame_counter = 0xA;
        controller->scene_state++;
        break;
    case 4:
        if (PS1_P(u8, controller->cb)[1] == 1) {
            if (controller->frame_counter == 0) {
                player->savedRot.y = (player->savedRot.y + 0x20) & 0xFFF;
            } else {
                controller->frame_counter--;
            }
        } else if (PS1_P(u8, controller->cb)[0] == 0xFF) {
            controller->scene_state++;
            Moji_start_stage_message(0, 0x20);
        }
        break;
    case 5:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->scene_state += 2;
        player->savedRot.y = 0;
        D_800A395C = 1;
        Sce_flag_set(4);
        Stg_run_queued_obj_handlers();
        Stg_spawn_list_by_index(1);
        break;
    case 6:
        controller->scene_state++;
        player->savedRot.y = 0;
        Sce_flag_set(4);
        Stg_run_queued_obj_handlers();
        Stg_spawn_list_by_index(1);
        break;
    case 7:
        controller->f00 = 0;
        Actor_work_clear((u8 *)player);
        break;
    }
    if (controller->scene_state == 4 && PS1_P(u8, controller->cb)[0] != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, controller->cb)[1])((StgHdlRec *)controller);
    }
    if ((u32)(controller->scene_state - 2) < 4 && Scene_check_skip_request() != 0) {
        Moji_work_stop_all();
        Player_clear_request();
        Cd_enqueue_2(0, 1, 0);
        Sound_key_off_voices_15_to_23();
        Sound_queue_command(0x108, 0, 0);
        if (controller->scene_state < 4) {
            controller->scene_state = 6;
        } else {
            controller->scene_state = 5;
        }
        player->savedFix.x = 0xF6400000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x13C90000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
    }
}

extern u32 St03_spawned_slot_1_actor[], St03_spawned_slot_4_actor[], St03_spawned_slot_5_actor[]; /* arrays for the same reason as St03_spawned_slot_3_actor: each access loads the pointer again */
extern u8 St03_city_gate_unlock_scene_cues[], St03_city_gate_unlock_scene_camera_commands[];
u32 Camera_is_blending(void);
void Camera_start_player(void);
void Camera_move_start(s32 *, s32, s32, s32);
void Camera_reset_to_player(void);
extern s32 D_800A396C;

/* A title controller's second scene handler (the same record as Stg_step_police_car_scene; f06 is the state 0..12, f0C a counter, cb the callback record): state 0 aims the
 * camera helper Camera_move_start at the first actor St03_spawned_slot_1_actor, 1 waits for Camera_is_blending, 2 sets the player and the draw vector up and starts the three actors
 * St03_spawned_slot_3_actor, St03_spawned_slot_4_actor and St03_spawned_slot_1_actor (byte 4 = 1, byte 8 = 0), 3 to 7 step each actor's mode (bytes 9, 0xA, 0xC, 0xD) as the sound cues 0x2F..0x33 and the
 * script flag 0x606 allow, 8 counts f0C down from 200 and starts the second and the third actor at 0x8C and 0x50, 9 and 10 place the player and the fifth actor
 * St03_spawned_slot_5_actor and count 0xB4 frames, 11 and 12 end the controller. In states 3 to 10 the callback runs; a finished CD read (Scene_check_skip_request) before state 11 jumps to
 * 11 or 12 with the player placed again. The actor pointer is one local reloaded per record (one local for all records: a local per record gets v1 where the original has a2). */
/* Play the officer-triggered scene that unlocks the city gate.
 * Move the camera, time the actor cues and set story flag 0 on exit. */
void Stg_step_city_gate_unlock_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 camera_target[4]; /* Camera_move_start copies four words */
    SVECTOR actor_pos;
    StgRec *actor;

    switch (controller->f06) {
    case 0:
        actor = PS1_P(StgRec, St03_spawned_slot_1_actor[0]);
        actor_pos = *(SVECTOR *)&actor->pos;
        camera_target[0] = actor->pos.x;
        camera_target[1] = actor->pos.y - 0x50;
        camera_target[2] = actor->pos.z;
        PS1_RESIDUE(camera_target[3]); /* the fourth word is stack residue on the PS1; Camera_move_start copies it, so it is zero on the host */
        Camera_move_start(camera_target, 0x12C, Bearing_between_svec(&actor_pos, (SVECTOR *)&player->pos) + 0x20, D_800A396C + 0x61);
        player->fBD |= 0x40;
        player->f00 &= 0xFD;
        controller->f06++;
        break;
    case 1:
        if (Camera_is_blending() != 0) {
            break;
        }
        controller->f06++;
        Moji_start_stage_message(0, 0x2D);
        break;
    case 2:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (Actor_end_check((u8 *)player) == 0) {
            break;
        }
        Camera_start_player();
        player->fBD &= 0xBF;
        controller->f06++;
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St03_city_gate_unlock_scene_camera_commands);
        controller->script_record = PS1_A(St03_city_gate_unlock_scene_cues);
        Moji_start_stage_message(0, 0x2E);
        player->kind = 3;
        player->savedFix.x = 0xF4940000;
        player->savedFix.y = 0xFFFF0000;
        player->f09 = 1;
        player->savedFix.z = 0x048C0000;
        player->fBD |= 0x10;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x82C;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        Stg_run_queued_obj_handlers();
        Stg_spawn_list_by_index(1);
        Sce_flag_clear(0x606);
        Sce_flag_clear(0x607);
        actor = PS1_P(StgRec, St03_spawned_slot_3_actor[0]);
        actor->f04 = 1;
        actor->f08 = 0;
        actor = PS1_P(StgRec, St03_spawned_slot_4_actor[0]);
        actor->f04 = 1;
        actor->f08 = 0;
        actor = PS1_P(StgRec, St03_spawned_slot_1_actor[0]);
        actor->f04 = 1;
        actor->f08 = 0;
        break;
    case 3:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        player->f00 |= 2;
        Scene_advance_script_record();
        actor = PS1_P(StgRec, St03_spawned_slot_3_actor[0]);
        actor->f09 = 1;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_1_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor->f0C = PS1_P(StgRec, St03_spawned_slot_3_actor[0])->f01;
        break;
    case 4:
        if (Sce_flag_test(0x606) == 0) {
            break;
        }
        Sce_flag_clear(0x606);
        controller->f06++;
        Moji_start_stage_message(0, 0x2F);
        actor = PS1_P(StgRec, St03_spawned_slot_3_actor[0]);
        actor->f09 = 3;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_1_actor[0]);
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        break;
    case 5:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        Moji_start_stage_message(0, 0x31);
        actor = PS1_P(StgRec, St03_spawned_slot_3_actor[0]);
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_4_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        break;
    case 6:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        Moji_start_stage_message(0, 0x33);
        actor = PS1_P(StgRec, St03_spawned_slot_3_actor[0]);
        actor->f09 = 3;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_4_actor[0]);
        actor->f09 = 0;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        break;
    case 7:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        controller->f06++;
        actor = PS1_P(StgRec, St03_spawned_slot_3_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor->f0C = PS1_P(StgRec, St03_spawned_slot_4_actor[0])->f01;
        actor->f0D = PS1_P(StgRec, St03_spawned_slot_5_actor[0])->f01;
        controller->countdown = 200;
        break;
    case 8:
        if (--controller->countdown == 0x8C) {
            actor = PS1_P(StgRec, St03_spawned_slot_1_actor[0]);
            actor->f09 = 1;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            actor->f0C = PS1_P(StgRec, St03_spawned_slot_5_actor[0])->f01;
        }
        if (controller->countdown == 0x50) {
            controller->f06++;
            actor = PS1_P(StgRec, St03_spawned_slot_4_actor[0]);
            actor->f09 = 1;
            STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
            actor->f0C = PS1_P(StgRec, St03_spawned_slot_5_actor[0])->f01;
        }
        break;
    case 9:
        if (--controller->countdown >= 0) {
            break;
        }
        Scene_advance_script_record();
        controller->f06++;
        player->savedFix.x = 0xF5D70000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x04540000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->rot.y = 0x6CC;
        Stg_run_queued_obj_slot(3);
        Stg_run_queued_obj_slot(4);
        Stg_run_queued_obj_slot(1);
        controller->countdown = 0xB4;
        Sound_queue_command(0x10F, 0, 0);
        PS1_P(StgRec, St03_spawned_slot_5_actor[0])->f56 = 0x800;
        PS1_P(u8, St03_spawned_slot_5_actor[0])[0xF] |= 0x40;
        PS1_P(u8, St03_spawned_slot_5_actor[0])[9] = 1;
        PS1_P(u8, St03_spawned_slot_5_actor[0])[0xA] = 0;
        PS1_P(u8, St03_spawned_slot_5_actor[0])[0xB] = 0;
        break;
    case 10:
        if (--controller->countdown >= 0) {
            break;
        }
        player->savedRot.y = 0x800;
        controller->f06++;
        break;
    case 11:
        Actor_work_clear((u8 *)player);
        D_800A395C = 1;
        Camera_reset_to_player();
        Stg_run_queued_obj_slot(5);
        controller->active = 0;
        Sce_flag_set(0);
        break;
    case 12:
        Camera_start_player();
        Actor_work_clear((u8 *)player);
        controller->active = 0;
        Sce_flag_set(0);
        player->fBD &= 0xBF;
        player->f00 |= 2;
        break;
    }
    if ((u32)(controller->f06 - 3) < 8 && PS1_P(u8, controller->script_record)[0] != 0xFF) { /* c->cb is read twice, as the original does: cached in a local, the code differs in 13 lines (1920 -> 1912 B) */
        PS1_FN(StgHdlFn, PS1_P(u32, controller->script_record)[1])((StgHdlRec *)controller);
    }
    if (controller->f06 < 0xB && Scene_check_skip_request() != 0) {
        Stg_run_queued_obj_slot(3);
        Stg_run_queued_obj_slot(4);
        Stg_run_queued_obj_slot(1);
        Stg_run_queued_obj_slot(5);
        Moji_work_stop_all();
        Player_clear_request();
        Cd_enqueue_2(0, 1, 0);
        Sound_key_off_voices_15_to_23();
        Sound_queue_command(0x108, 0, 0);
        if (controller->f06 < 2) {
            controller->f06 = 0xC;
        } else {
            controller->f06 = 0xB;
        }
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0xF5D70000;
        player->savedFix.y = 0xFFFF0000;
        player->fBD |= 0x10;
        player->savedFix.z = 0x04540000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.x = 0;
        player->savedRot.y = 0x800;
        player->savedRot.z = 0;
        player->f448 = 0;
    }
}

s32 Sound_queue_command_at(s32, StgPos *);
extern u8 St03_citizens_card_scene_cues[], St03_citizens_card_scene_camera_commands[], St03_citizens_card_sound_cues[];
extern u32 St03_citizens_card_sound_cue_cursor;
extern s16 St03_citizens_card_turn_delta;
extern u32 St03_spawned_slot_2_actor[];

/* Per frame: a switch on f06 (cases 0 to 17) that steps a scripted sequence. It starts a camera
 * move (Camera_move_start), sets the player record's saved position and rotation, issues sound
 * and message calls (Sound_queue_command, Sce_flag_set, Moji_start_stage_message), counts f0C down, and waits on
 * Sce_flag_test(0x607) or on D_80098A58 mask 0x08000000. After the switch, when f06 - 3 is below
 * 0xD as an unsigned value and the byte at c->cb is not 0xFF, calls the handler stored in the
 * word at +4 of that record with c. Then, when f06 is below 0x10 and Scene_check_skip_request() is nonzero,
 * stops sounds and Moji, sets f06 to 0x11 (when f06 < 2) or 0x10, and resets the player's saved
 * position and rotation. */
/* Play the Citizen's Card scene after the officer interaction.
 * Coordinate the camera, timed cues and dialogue, then set flags 6 and 0xB. */
void Stg_step_citizens_card_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 camera_target[4]; /* Camera_move_start copies four words */
    SVECTOR actor_pos;
    StgRec *first_actor; /* the first actor St03_spawned_slot_actors (states 0 and 15); a separate local from actor, a shared one takes other registers (25 lines differ) */
    StgRec *actor;
    s16 *sound_cue;
    s32 turn_delta;

    switch (controller->f06) {
    case 0:
        first_actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
        actor_pos = *(SVECTOR *)&first_actor->pos;
        camera_target[0] = first_actor->pos.x;
        camera_target[1] = first_actor->pos.y - 0x80;
        camera_target[2] = first_actor->pos.z;
        PS1_RESIDUE(camera_target[3]); /* the fourth word is stack residue on the PS1; Camera_move_start copies it, so it is zero on the host */
        Camera_move_start(camera_target, 0x140, Bearing_between_svec(&actor_pos, (SVECTOR *)&player->pos), D_800A396C - 0x30);
        player->fBD |= 0x40;
        player->f00 &= 0xFD;
        controller->f06++;
        break;
    case 1:
        if (Camera_is_blending() != 0) {
            break;
        }
        controller->f06++;
        Moji_start_stage_message(0, 0x5F);
        break;
    case 2:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (Actor_end_check((u8 *)player) == 0) {
            break;
        }
        Camera_start_player();
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St03_citizens_card_scene_camera_commands);
        controller->script_record = PS1_A(St03_citizens_card_scene_cues);
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x18BD0000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x50290000;
        player->f00 |= 2;
        player->fBD |= 0x10;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0xDE8;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        Stg_run_queued_obj_handlers();
        Stg_spawn_list_by_index(0xD);
        controller->f06++;
        break;
    case 3:
        actor = PS1_P(StgRec, St03_spawned_slot_1_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        Sound_queue_command(0x150, 0, 0);
        controller->countdown = 0x5A;
        controller->f06++;
        /* fall through */
    case 4:
        if (--controller->countdown >= 0) {
            break;
        }
        Sound_queue_command(0x150, 0, 0);
        controller->countdown = 0x28;
        controller->f06++;
        break;
    case 5:
        if (--controller->countdown >= 0) {
            break;
        }
        actor = PS1_P(StgRec, St03_spawned_slot_2_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        Sce_flag_set(0x609);
        controller->countdown = 0x14;
        controller->f06++;
        break;
    case 6:
        if (--controller->countdown >= 0) {
            break;
        }
        Moji_start_stage_message(0, 0x35);
        controller->f06++;
        break;
    case 7:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        player->savedFix.x = 0x18220000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0x4F7C0000;
        player->f00 &= 0xFD;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x9B2;
        Scene_advance_script_record();
        Sound_queue_command(0x150, 0, 0);
        Sound_queue_command(0x150, 0, 0);
        Stg_run_queued_obj_handlers();
        Stg_spawn_list_by_index(0xE);
        controller->f06++;
        break;
    case 8:
        actor = PS1_P(StgRec, St03_spawned_slot_1_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_2_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        actor = PS1_P(StgRec, St03_spawned_slot_3_actor[0]);
        actor->f09 = 2;
        STG_SET_BYTE_PAIR(actor->state, actor->f0B, 0, 0);
        controller->countdown = 0x14;
        controller->f06++;
        break;
    case 9:
        if (--controller->countdown >= 0) {
            break;
        }
        Sce_flag_set(0x609);
        controller->countdown = 0x168;
        controller->f06++;
        St03_citizens_card_sound_cue_cursor = PS1_A(St03_citizens_card_sound_cues);
        break;
    case 10:
        if (controller->countdown != 0) {
            controller->countdown--;
            if (controller->countdown != 0) {
                sound_cue = PS1_P(s16, St03_citizens_card_sound_cue_cursor);
                if (controller->countdown == sound_cue[0]) { /* PS1-layout: {s16 frame; s16 id} */
                    Sound_queue_command_at(sound_cue[1], &player->pos);
                    St03_citizens_card_sound_cue_cursor += 4;
                }
            }
        }
        if (controller->countdown == 0x96) {
            Moji_start_stage_message(0, 0x36);
            Sce_flag_set(0x609);
            Sound_queue_command(0x15, 0, 0);
        }
        if (controller->countdown < 0x5B && !(D_80098A58 & 0x08000000)) {
            controller->f06++;
            Sce_flag_set(0x609);
        }
        break;
    case 11:
        if (Sce_flag_test(0x607) == 0) {
            break;
        }
        Sce_flag_clear(0x607);
        Moji_start_stage_message(0, 0x37);
        controller->f06++;
        break;
    case 12:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        Scene_advance_script_record();
        Stg_run_queued_obj_handlers();
        Stg_spawn_list_by_index(0xF);
        controller->countdown = 0x1E;
        controller->f06++;
        player->f00 |= 2;
        break;
    case 13:
        if (--controller->countdown >= 0) {
            break;
        }
        Sce_flag_set(0x609);
        controller->countdown = 0x14;
        controller->f06++;
        break;
    case 14:
        if (--controller->countdown >= 0) {
            break;
        }
        player->f448 = 1;
        controller->countdown = 0xC;
        controller->f06++;
        break;
    case 15:
        first_actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
        turn_delta = Bearing_step_yaw((SVECTOR *)&player->savedPos, (SVECTOR *)&first_actor->pos, player->savedRot.y, 0x50);
        St03_citizens_card_turn_delta = turn_delta;
        player->savedRot.y = (player->savedRot.y + turn_delta) & 0xFFF;
        Player_move_saved_position(player, 0x200, 0, 0);
        if (--controller->countdown >= 0) {
            break;
        }
        Moji_start_stage_message(0, 0x39);
        player->f448 = 0x32;
        player->savedRot.y = 0x800;
        controller->f06++;
        break;
    case 16:
        if (Sce_flag_test(0x607) == 0) {
            break;
        }
        Sce_flag_clear(0x607);
        Actor_work_clear((u8 *)player);
        controller->active = 0;
        D_800A395C = 1;
        Camera_reset_to_player();
        Stg_run_queued_obj_handlers();
        Sce_flag_set(6);
        Sce_flag_set(0xB);
        Stg_spawn_list_by_index(0x10);
        break;
    case 17:
        if (Sce_flag_test(0x607) == 0) {
            break;
        }
        Sce_flag_clear(0x607);
        Camera_start_player();
        Actor_work_clear((u8 *)player);
        controller->active = 0;
        Stg_run_queued_obj_handlers();
        Sce_flag_set(6);
        Sce_flag_set(0xB);
        Stg_spawn_list_by_index(0x10);
        break;
    }
    if ((u32)(controller->f06 - 3) < 0xD && PS1_P(u8, controller->script_record)[0] != 0xFF) { /* c->cb is read twice, as the original does: cached in a local, the code differs in 64 lines (1980 -> 1968 B) */
        PS1_FN(StgHdlFn, PS1_P(u32, controller->script_record)[1])((StgHdlRec *)controller);
    }
    if (controller->f06 < 0x10 && Scene_check_skip_request() != 0) {
        Sce_flag_set(0x607);
        Moji_work_stop_all();
        Player_clear_request();
        Cd_enqueue_2(0, 1, 0);
        Sound_key_off_voices_15_to_23();
        Sound_queue_command(0x108, 0, 0);
        if (controller->f06 < 2) {
            controller->f06 = 0x11;
        } else {
            controller->f06 = 0x10;
        }
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x18820000;
        player->savedFix.y = 0xFFFF0000;
        player->fBD |= 0x10;
        player->savedFix.z = 0x510A0000;
        Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.x = 0;
        player->savedRot.y = 0x800;
        player->savedRot.z = 0;
    }
}

extern u8 St03_officer_scene_cues[], St03_officer_scene_camera_commands[], St03_officer_scene_flag_16_camera_commands[];

/* A title controller's state handler (the same record as func_80101D54: f06 is the state, f0C a counter, cb the callback record whose byte 0 is 0xFF
 * when it is finished and whose word at 4 is its per-frame code): a sequence of 8 states (0 to 7, most fall into the next) that sets the player record's
 * draw vector for the stage's variant (Sce_flag_test(0x16)) and turns the player to the first object; the callback runs after it in states 1 to 4, and a
 * finished CD read (Scene_check_skip_request) in states 1 to 6 jumps to state 7 with the draw vector set again. */
/* Start the area 2 officer scene at the current stage variant's position.
 * Turn the player toward the actor and mark the scene complete with flag 0x17. */
void Stg_step_officer_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record;
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
    StgRec *first_actor = PS1_P(StgRec, St03_spawned_slot_actors[0]); /* a second load of the same word: cc1 turns it into a copy of r, which the original keeps for state 3 */
    s32 turn_delta;

    switch (controller->f06) {
    case 0:
        if (Actor_end_check((u8 *)player) == 0) {
            break;
        }
        Stg_spawn_list_by_index(0xB);
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        if (Sce_flag_test(0x16) != 0) {
            D_800BC7F0 = PS1_A(St03_officer_scene_flag_16_camera_commands);
        } else {
            D_800BC7F0 = PS1_A(St03_officer_scene_camera_commands);
        }
        controller->script_record = PS1_A(St03_officer_scene_cues);
        controller->f06++;
        Moji_start_stage_message(0, 0x5E);
    case 1:
        player->kind = 3;
        player->f09 = 1;
        player->fBD |= 0x10;
        if (Sce_flag_test(0x16) != 0) {
            player->savedFix.x = 0x1CDC0000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x50400000;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
            player->savedRot.y = 0x59C;
            /* the stores below are repeated in each arm: with a shared tail the constants get another register */
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            controller->countdown = 0xA;
        } else {
            player->savedFix.x = 0x170B0000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x5E9F0000;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
            player->savedRot.y = 0x1D1;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            controller->countdown = 0xC;
        }
        player->f448 = 0x30;
        controller->f06++;
        break;
    case 2:
        if (D_800C1B11 != 2) {
            break;
        }
        controller->f06++;
        player->f448 = 1;
    case 3:
        Player_move_saved_position(player, 0x200, 0, 0);
        if (controller->countdown == 5) {
            Scene_advance_script_record();
            first_actor->f09 = 3;
            STG_SET_BYTE_PAIR(first_actor->state, first_actor->f0B, 0, 0);
        }
        controller->countdown--;
        if (controller->countdown == 0) {
            player->f448 = 0x30;
            controller->f06++;
        }
        break;
    case 4:
        if (PS1_P(u8, controller->script_record)[0] == 0xFF) {
            Moji_start_stage_message(0, 0x47);
            Stg_run_queued_obj_handlers();
            Stg_spawn_list_by_index(0xC);
            actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0xBB8;
            } else {
                actor->f56 = 0x767;
            }
            actor = PS1_P(StgRec, St03_spawned_slot_actors[1]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0x800;
            } else {
                actor->f56 = 0x727;
            }
            D_800A395C = 1;
            controller->countdown = 0x1E;
            controller->f06++;
        }
        break;
    case 5:
        controller->countdown--;
        if (controller->countdown == 0) {
            player->f448 = 0xD;
            controller->f06++;
        }
        break;
    case 6:
        turn_delta = Bearing_step_yaw((SVECTOR *)&player->savedPos, (SVECTOR *)&actor->pos, player->savedRot.y, 0x20);
        player->savedRot.y = (player->savedRot.y + turn_delta) & 0xFFF;
        if (((u32)turn_delta << 16) == 0) {
            player->f448 = 0x31;
            controller->countdown = 0x1E;
            controller->f06++;
        }
        break;
    case 7:
        if ((controller->countdown == 0 || --controller->countdown == 0) && !(D_80098A58 & 0x08000000)) {
            Actor_work_clear((u8 *)player);
            controller->active = 0;
            Sce_flag_set(0x17);
        }
        break;
    }
    if (controller->f06 != 0) {
        if (controller->f06 < 5 && PS1_P(u8, controller->script_record)[0] != 0xFF) {
            PS1_FN(TitleFn, PS1_P(u32, controller->script_record)[1])(controller);
        }
        if (controller->f06 != 0 && controller->f06 < 7 && Scene_check_skip_request() != 0) {
            if (controller->f06 < 5) {
                D_800A395C = 1;
            }
            Moji_work_stop_all();
            Player_clear_request();
            Cd_enqueue_2(0, 1, 0);
            Sound_key_off_voices_15_to_23();
            Sound_queue_command(0x108, 0, 0);
            controller->f06 = 7;
            controller->countdown = 0;
            player->kind = 3;
            player->f09 = 1;
            player->fBD |= 0x10;
            if (Sce_flag_test(0x16) != 0) {
                player->savedFix.x = 0x1BDA0000;
                player->savedFix.y = 0xFFFF0000;
                player->savedFix.z = 0x50FD0000;
                Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
                player->savedRot.y = 0x315;
            } else {
                player->savedFix.x = 0x16100000;
                player->savedFix.y = 0xFFFF0000;
                player->savedFix.z = 0x5D7D0000;
                Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values); /* PS1-layout */
                player->savedRot.y = 0xFCF;
            }
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            Stg_run_queued_obj_handlers();
            Stg_spawn_list_by_index(0xC);
            actor = PS1_P(StgRec, St03_spawned_slot_actors[0]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0xBB8;
            } else {
                actor->f56 = 0x767;
            }
            actor = PS1_P(StgRec, St03_spawned_slot_actors[1]);
            if (Sce_flag_test(0x16) != 0) {
                actor->f56 = 0x800;
            } else {
                actor->f56 = 0x727;
            }
        }
    }
}

/* Calls Camera_step_scene_script() then Scene_step_script_record(); the argument is not used. */
void Stg_step_camera_and_scene_scripts(StgHdlRec *scene) {
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern StgEnt8 St03_spawn_lists[];
extern u32 St03_spawned_slot_mask;

/* St03_spawned_slot_mask = 0. With e = St03_spawn_lists[(s8)arg0]: for i in 0..e->f0 - 1, p = the byte record at e->f4 + i * 20 (PS1 address), idx = *p; Scene_spawn_record(p);
 * St03_spawned_slot_actors[idx] = Scene_slot_actors[idx]; mask 0x20 of byte 6 of that record is cleared; St03_spawned_slot_mask |= 0x80000000 >> idx. */
void Stg_spawn_list_by_index(s32 entry_index) {
    StgEnt8 *e = &St03_spawn_lists[(s8)entry_index];
    s16 i; /* asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    s32 idx;
    u32 rec;
    St03_spawned_slot_mask = 0;
    i = 0;
    if (e->f0 != 0) {
        do {
            u8 *p = PS1_P(u8, i * 20 + e->f4);
            idx = *p;
            Scene_spawn_record(p);
            i++;
            rec = St03_spawned_slot_actors[idx] = Scene_slot_actors[idx];
            PS1_P(u8, rec)[6] &= 0xDF;
            St03_spawned_slot_mask |= (1u << 31) >> idx;
        } while ((u32)i < e->f0);
    }
}

s32 Pool_class_of_id(u32 id);

/* Runs the handlers of the objects queued in the bit set St03_spawned_slot_mask (bit 31 - n for the record St03_spawned_slot_actors[n]) and clears each bit: the class of the record
 * (Pool_class_of_id of the byte +1) 0x20 picks the handler from the scratchpad table at +0x58 by the bytes +2 and +4, 0x60 from the one at +0x60 by the byte +2;
 * either sets the byte +8 to 2 and calls the handler with the record. Any other class only clears the bit. */
void Stg_run_queued_obj_handlers(void) {
    s32 i = 0;

    if (St03_spawned_slot_mask != 0) {
        do {
            if (St03_spawned_slot_mask & ((1u << 31) >> i)) {
                /* a stage object record: f01 (class), f02 (kind), f04 (sub), f08 (state) */
                StgRec *p = PS1_P(StgRec, St03_spawned_slot_actors[i]);

                switch (Pool_class_of_id(p->f01)) {
                case 0x20:
                    p->f08 = 2;
                    PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[p->f02])[p->f04])((ObjHdr *)p);
                    break;
                case 0x60:
                    p->f08 = 2;
                    PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[p->f02])((ObjHdr *)p);
                    break;
                }
                St03_spawned_slot_mask &= ~((1u << 31) >> i);
            }
            i++;
        } while (St03_spawned_slot_mask != 0);
    }
}

/* Runs the handler of the one object record St03_spawned_slot_actors[n] if its bit (31 - n) is set in St03_spawned_slot_mask, the way Stg_run_queued_obj_handlers does for every set bit,
 * and clears the bit. */
/* Required for matching: the narrow s8 parameter (changing n to s32 changes 13 listing lines and shrinks the function from 256 to 248 bytes). */
void Stg_run_queued_obj_slot(s8 n) {
    if (St03_spawned_slot_mask & ((1u << 31) >> n)) {
        StgRec *p = PS1_P(StgRec, St03_spawned_slot_actors[n]);

        /* a stage object record: f01 (class), f02 (kind), f04 (sub), f08 (state) */
        switch (Pool_class_of_id(p->f01)) {
        case 0x20:
            p->f08 = 2;
            PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[p->f02])[p->f04])((ObjHdr *)p);
            break;
        case 0x60:
            p->f08 = 2;
            PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[p->f02])((ObjHdr *)p);
            break;
        }
        St03_spawned_slot_mask &= ~((1u << 31) >> n);
    }
}

extern s16 D_800C0F9A;
extern u16 D_800C0F96[];
extern s8 St03_forest_turn_scene_skipped;

/* Start the first St03_dispatch_f04_b_handlers phase once the player record is free.
 * Spawn the scene actor and clear its turn input and skip flag. */
void Stg_setup_forest_turn_scene(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor;

    if (Actor_end_check((u8 *)player) != 0) {
        actor = (StgRec *)Pool_take_class20_actor();
        if (actor != NULL) {
            actor->f00 = 1;
            actor->f02 = 0x24;
            actor->f04 = 4;
            actor->pos.x = 0x1884;
            actor->pos.y = -1;
            actor->pos.z = 0x5CDF;
            actor->f03 = 0;
            actor->f56 = 0;
            actor->f0E = 0;
            actor->f1C = (s32)((u32)actor->pos.x << 16);
            actor->f20 = (s32)((u32)actor->pos.y << 16);
            actor->f24 = (s32)((u32)actor->pos.z << 16);
            ((TitleCtl *)rec)->slots[0] = PS1_A(actor);
        }
        D_800C0F9A = 0;
        D_800C0F96[0] = 0;
        St03_forest_turn_scene_skipped = 0;
        player->fBD = (player->fBD | 0x20) & 0xBF;
        ((TitleCtl *)rec)->sub = 0;
        ((TitleCtl *)rec)->f06 = 0;
        ((TitleScn *)rec)->frame_counter = 0; /* the frame counter at 7, unnamed in TitleCtl */
        ((TitleCtl *)rec)->state++;
    }
}

extern u8 Camera_eye_object[]; /* an object record (PS1-layout) */
void Moji_stop_slot(s32);

/* Run the middle St03_dispatch_f04_b_handlers phase. Show 0x6D, turn the player
 * and move the actor, then save the new pose and show 0x68.
 * The skip input instead sets St03_forest_turn_scene_skipped and advances to cleanup. */
void Stg_step_forest_turn_scene(StgRec *rec) {
    TitleCtl *ctl = (TitleCtl *)rec;
    u8 *scene_obj = Camera_eye_object; /* PS1-layout */
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor;

    switch (ctl->sub) {
    case 0:
        Moji_start_stage_message(0, 0x6D);
        ctl->sub++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            /* Caching ctl->obj changes 79 lines and shrinks this handler from 780 to 728 bytes. */
            PS1_P(StgRec, ctl->slots[0])->vel_x = 0x320;
            PS1_P(StgRec, ctl->slots[0])->f0D = 1;
            PS1_P(StgRec, ctl->slots[0])->f0E = 2;
            /* Caching the yaw across its reads changes 23 lines and shrinks the handler from 780 to 776 bytes. */
            if (player->rot.y < 0x800) {
                D_800C0F96[0] = player->btn_turn_right;
            } else {
                D_800C0F96[0] = player->btn_turn_left;
            }
            ctl->sub++;
        }
        break;
    case 2:
        actor = PS1_P(StgRec, ctl->slots[0]);
        if (actor->pos.z < 0x4588) {
            actor->vel_x = 0;
        }
        if (D_800C0F96[0] & player->btn_turn_left) {
            if (player->rot.y < 0x801) {
                D_800C0F96[0] = 0;
            }
        } else if (player->rot.y >= 0x800) {
            D_800C0F96[0] = 0;
        }
        if (D_800C0F96[0] == 0) {
            actor = PS1_P(StgRec, ctl->slots[0]);
            if (actor->vel_x == 0) {
                actor->f0D = 1;
                PS1_P(StgRec, ctl->slots[0])->f0E = 0;
                ctl->sub++;
            }
        }
        break;
    case 3:
        player->kind = 3;
        player->savedPos.x = 0x1884;
        player->savedPos.y = -1;
        player->savedPos.z = 0x407E;
        player->savedRot.y = 0x800;
        player->f448 = 0x30;
        player->f09 = 1;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->fBD |= 0x10;
        player->savedFix.x = (u32)(s32)player->savedPos.x << 16;
        player->savedFix.y = (u32)(s32)player->savedPos.y << 16;
        player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
        PS1_P(StgRec, ctl->slots[0])->f0D = 1;
        PS1_P(StgRec, ctl->slots[0])->f0E = 8;
        PS1_P(StgRec, ctl->slots[0])->pos.z = 0x413C;
        PS1_P(StgRec, ctl->slots[0])->f24 = 0x413C0000;
        Camera_init_scene_motion(0, 0, 0);
        *(u32 *)(scene_obj + 0x10) = 0x19A10000; /* PS1-layout */
        PC_HOOK(interp_event, 24);
        *(u32 *)(scene_obj + 0x14) = 0xFF740000; /* PS1-layout */
        *(u32 *)(scene_obj + 0x18) = 0x41B20000; /* PS1-layout */
        *(u32 *)(scene_obj + 0x40) = 0x0A8E0000; /* PS1-layout */
        *(u32 *)(scene_obj + 0x44) = 0x00400000; /* PS1-layout */
        *(u32 *)(scene_obj + 0x48) = 0; /* PS1-layout */
        Moji_start_stage_message(0, 0x68);
        ctl->sub++;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            ctl->sub = 0;
            ctl->state++;
        }
        break;
    }
    if (Scene_check_skip_request() != 0 && ctl->state == 1) {
        Moji_stop_slot(0);
        St03_forest_turn_scene_skipped = 1;
        ctl->sub = 0;
        ctl->state++;
    }
}


/* Finish the St03_dispatch_f04_b_handlers scene. Restore the saved pose on a skip,
 * clear the actor mode and turn input, then reset the player. */
void Stg_finish_forest_turn_scene(StgRec *rec) {
    TitleCtl *ctl = (TitleCtl *)rec;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (ctl->sub) {
    case 0:
        if (*(u8 *)&St03_forest_turn_scene_skipped != 0) { /* the original reads the flag unsigned (lbu); the file declares it s8 for Stg_setup_forest_turn_scene */
            player->savedPos.x = 0x1884;
            player->savedPos.y = -1;
            player->savedPos.z = 0x407E;
            player->savedFix.x = 0x18840000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x407E0000;
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->savedRot.z = 0;
            player->fBD |= 0x10;
            /* ctl->obj is reread at every store (the original reloads 0x24(s0) each time): caching it in a local changes 31 lines
             * and shrinks the function from 352 to 316 bytes (formlint) */
            PS1_P(StgRec, ctl->slots[0])->pos.z = 0x413C;
            PS1_P(StgRec, ctl->slots[0])->f24 = 0x413C0000;
        }
        PS1_P(StgRec, ctl->slots[0])->f0C = 0x69;
        PS1_P(StgRec, ctl->slots[0])->f0D = 0;
        PS1_P(StgRec, ctl->slots[0])->f08 = 0;
        PS1_P(StgRec, ctl->slots[0])->f04 = 0;
        D_800C0F9A = 0;
        D_800C0F96[0] = 0;
        ctl->sub++;
        break;
    case 1:
        Actor_work_clear((u8 *)player);
        D_800A395C = 1;
        Camera_reset_to_player();
        ctl->active = 0;
        break;
    }
}

extern u32 St03_dispatch_f04_b_handlers[];

/* Runs the handler of a stage record: calls the function that the table St03_dispatch_f04_b_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St03_dispatch_f04_b_handlers[obj->f04])(obj);
}

/* One 0x3C0-byte slot of the 16-slot object pool at D_8009F108 (PS1-layout): the signed byte at 0 (zero when the slot is free), the
 * kind byte at 2 and the byte at 4; the rest is not understood yet. */
typedef struct {
    s8 occupancy;
    u8 f1;
    u8 kind;
    u8 f3;
    u8 f4;
    u8 pad5[0x3BB];
} StgPoolSlot0;
PS1_LAYOUT(StgPoolSlot0, 0x3C0);

extern StgPoolSlot0 D_8009F108[];
extern s32 Camera_motion_pos_x, Camera_motion_pos_y, Camera_motion_pos_z, Camera_motion_angle_x, Camera_motion_angle_y, Camera_motion_angle_z;
extern s8 St03_forest_north_scene_skipped;

/* Set up Cardon Forest scene 0x1F. Find the live kind-9 actor,
 * clear the skip flag and save the player's pose before advancing. */
void Stg_setup_forest_north_scene(StgRec *rec) {
    TitleCtl *ctl = (TitleCtl *)rec;
    StgPoolSlot0 *slot;
    s32 slot_index;
    u16 x, y, z; /* narrow copies as the original keeps them: widening any one of them to s32 or u32 changes one listing line */

    /* The player's fields are spelled through the record's address each time: a `pl` local is kept in a saved
     * register across the call and the loop by cc1 and the fields become register-relative; the original addresses
     * each field absolutely. */
    if (Actor_end_check(Player_work) != 0) {
        slot = D_8009F108;
        for (slot_index = 0; slot_index < 16; slot_index++, slot++) {
            if (slot->occupancy != 0 && slot->kind == 9 && slot->f4 == 2) {
                break;
            }
        }
        ctl->slots[0] = PS1_A(slot);
        ((PL_WORK *)Player_work)->fBD |= 0x10;
        x = ((PL_WORK *)Player_work)->pos.x;
        y = ((PL_WORK *)Player_work)->pos.y;
        z = ((PL_WORK *)Player_work)->pos.z;
        ((PL_WORK *)Player_work)->savedRot.x = 0;
        ((PL_WORK *)Player_work)->savedRot.z = 0;
        St03_forest_north_scene_skipped = 0;
        ((PL_WORK *)Player_work)->savedPos.x = x;
        ((PL_WORK *)Player_work)->savedPos.y = y;
        ((PL_WORK *)Player_work)->savedPos.z = z;
        ((PL_WORK *)Player_work)->savedFix.x = (u32)x << 0x10;
        ((PL_WORK *)Player_work)->savedFix.y = (u32)y << 0x10;
        ((PL_WORK *)Player_work)->savedFix.z = (u32)z << 0x10;
        ((PL_WORK *)Player_work)->savedRot.y = ((PL_WORK *)Player_work)->rot.y;
        ctl->sub = 0;
        ctl->f06 = 0;
        ((TitleScn *)ctl)->frame_counter = 0; /* the frame counter at 7, unnamed in TitleCtl */
        ctl->state++;
    }
}

/* Play line 0x70 and run the north-end actor movement. Turn the
 * player toward the actor and advance when the actor leaves or the
 * player skips the scene. */
void Stg_step_forest_north_scene(StgRec *rec) {
    TitleCtl *ctl = (TitleCtl *)rec;
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *actor;
    StgRec *reloaded_actor;

    switch (ctl->sub) {
    case 0:
        Moji_start_stage_message(0, 0x70);
        PS1_P(StgRec, ctl->slots[0])->f0D = 1;
        PS1_P(StgRec, ctl->slots[0])->f0E = 8;
        player->savedPos.x = -0xB12;
        player->savedPos.y = -1;
        player->savedPos.z = -0x5289;
        player->savedFix.x = 0xF4EE0000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0xAD770000;
        player->savedRot.x = 0;
        player->fBD |= 0x10;
        player->savedRot.y = Bearing_between_svec((SVECTOR *)&player->savedPos, (SVECTOR *)&PS1_P(StgRec, ctl->slots[0])->pos);
        player->savedRot.z = 0;
        Camera_init_scene_motion(0, 0, 0);
        Camera_motion_pos_x = 0xF6400000;
        PC_HOOK(interp_event, 25);
        Camera_motion_pos_y = 0xFF7C0000;
        Camera_motion_pos_z = 0xAEB90000;
        Camera_motion_angle_x = 0x08000000;
        Camera_motion_angle_y = 0;
        Camera_motion_angle_z = 0;
        player->f00 &= 0xFD;
        ctl->sub++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            player->f00 |= 2;
            PS1_P(StgRec, ctl->slots[0])->f0D = 1;
            PS1_P(StgRec, ctl->slots[0])->f0E = 2;
            *(s16 *)(PS1_P(u8, ctl->slots[0]) + 0x44) = 0x320; /* PS1-layout: StgRec f44 as a plain access, so it stays ordered before the global store */
            D_800A395C = 1;
            Camera_reset_to_player();
            ctl->sub++;
        }
        break;
    case 2:
        actor = PS1_P(StgRec, ctl->slots[0]);
        if (actor->f56 == 0x800) {
            player->fBD |= 0x10;
            player->savedRot.y = Bearing_between_svec((SVECTOR *)&player->pos, (SVECTOR *)&PS1_P(StgRec, ctl->slots[0])->pos);
            reloaded_actor = PS1_P(StgRec, ctl->slots[0]); /* Reload to v1, as the original does. Reusing actor would keep it in a0. */
            if (reloaded_actor->pos.z >= -0x3B23) {
                reloaded_actor->f56 = 0xC00;
            }
        } else if (actor->pos.x >= 0x12D) {
            Pool_defer_class20_free((u8 *)actor);
        }
        if ((s8)PS1_P(StgRec, ctl->slots[0])->f00 == 0) {
            ctl->sub = 0;
            ctl->state++;
        }
        break;
    }
    if (Scene_check_skip_request() != 0 && ctl->state == 1) {
        St03_forest_north_scene_skipped = 1;
        Moji_stop_slot(0);
        ctl->sub = 0;
        ctl->state++;
    }
}

void Game_advance_pending_chapter(void);

/* Restore the north-end pose on a skip, then reset the player,
 * advance the story chapter and release the scene controller. */
void Stg_finish_forest_north_scene(StgRec *rec) {
    TitleCtl *ctl = (TitleCtl *)rec;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (ctl->sub) {
    case 0:
        if (*(u8 *)&St03_forest_north_scene_skipped != 0) { /* The original tests this flag with lbu. */
            player->savedPos.x = -0xB12;
            player->savedPos.y = -1;
            player->savedPos.z = -0x5289;
            player->savedFix.x = 0xF4EE0000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0xAD770000;
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->savedRot.z = 0;
            player->f00 |= 2;
            player->fBD |= 0x10;
            Pool_defer_class20_free(PS1_P(u8, ctl->slots[0]));
            D_800A395C = 1;
            Camera_reset_to_player();
        }
        ctl->sub++;
        break;
    case 1:
        Actor_work_clear((u8 *)player);
        Game_advance_pending_chapter();
        ctl->active = 0;
        break;
    }
}

extern u32 St03_dispatch_f04_c_handlers[];

/* Runs the handler of a stage record: calls the function that the table St03_dispatch_f04_c_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_c(StgRec *obj) {
    PS1_FN(StgFn, St03_dispatch_f04_c_handlers[obj->f04])(obj);
}

/* St03_step_skippable_scene_end_flag_45 installs St03_flag_45_scene_cues through its scene initializer. Its four cue rows share this empty callback. */
void St03_idle_flag_45_scene_cue(StgHdlRec *scene) {}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/area_spawns_and_forest_scenes", St03_forest_approach_turn_target);
