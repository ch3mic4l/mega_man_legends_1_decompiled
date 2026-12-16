/* st04 (ST04.BIN): STAGE_APPLE_MARKET, the game's save label "Apple Market" (docs/stages.md). */
/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "ovl/stgrect.h"
#include "stage_id.h"

void Stg_spawn_list_by_index(s32 arg0);

void Camera_step_scene_script(void);
void Scene_step_script_record(void);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;


void func_800318D8(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 St04_pool_20_handler_rows[];
extern u8 St04_pool_40_handler_rows[];
extern u8 St04_pool_60_handlers[];
extern u8 St04_effect_kind_handlers[];
extern u8 St04_pool_C0_handlers[];
extern u8 St04_pool_E0_handlers[];
/* Stores the addresses of St04_pool_20_handler_rows, St04_pool_40_handler_rows, St04_pool_60_handlers, St04_effect_kind_handlers, St04_pool_C0_handlers and St04_pool_E0_handlers in the six
 * scratchpad words at offsets 0x58 to 0x6C (in that order). */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St04_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St04_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St04_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St04_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St04_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St04_pool_E0_handlers);
}

extern u32 St04_entry_backdrop_lists[], St04_entry_spawn_lists[], St04_entry_scratchpad50_words[], St04_entry_environment_indices[];
extern u8 St04_entry_environment_records[], St04_environment_blocks[];
extern u8 St04_entry_0_trigger_0_dest_stage, St04_entry_0_trigger_1_dest_entry;
extern s8 D_800C356D;
extern s8 D_800C1B62[];
void St04_setup_area_locks(void);

/* Draw set-up of the title entry D_800C1B61 selects (st04's copy of the family in the st0b..st1e overlays): the list Backdrop_load_layers gets from St04_entry_backdrop_lists, the entry's rectangle
 * (include/ovl/stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, the player's byte f44E cleared; entry 0 also
 * sets St04_entry_0_trigger_1_dest_entry (1 when flag 6 is set and flag 0x2C is clear, else 0) and St04_entry_0_trigger_0_dest_stage (3 below scene D_800C1B62 = 7, else 0x1B). Then the spawn list (func_8002EA50), the block and
 * record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step St04_setup_area_locks. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    Backdrop_load_layers(PS1_P(u32, St04_entry_backdrop_lists[D_800C1B61[0]]));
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
    pl = (PL_WORK *)D_800B51B0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    if (entry == 0) {
        if (Sce_flag_test(6) != 0 && Sce_flag_test(0x2C) == 0) {
            St04_entry_0_trigger_1_dest_entry = 1;
        } else {
            St04_entry_0_trigger_1_dest_entry = 0;
        }
        if (D_800C1B62[0] < 7) {
            St04_entry_0_trigger_0_dest_stage = 3;
        } else {
            St04_entry_0_trigger_0_dest_stage = 0x1B;
        }
    }
    pl->f44E = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St04_entry_scratchpad50_words[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, St04_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment(&St04_environment_blocks[St04_entry_environment_indices[rec] * 8], &St04_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(0);
    St04_setup_area_locks();
}

s32 Sce_flag_test(u32 arg0);
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);
extern u32 St04_area_lock_ids;
extern StgEnt8 St04_area_lock_flag_rows[];
extern s32 D_800989FC;

/* The end of Stg_entry_setup, like st03's Stg_setup_area_locks: applies the scene's lock row of St04_area_lock_flag_rows (Scene_apply_area_lock_rows); in
 * scene 0 flag 2 (else flag 0x46) applies the override row 13 (else 12). Clears D_800989FC. */
void St04_setup_area_locks(void) {
    StgEnt8 *entry;

    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(u32, St04_area_lock_ids), (u8 *)&St04_area_lock_flag_rows[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (Sce_flag_test(2) != 0) {
            entry = &St04_area_lock_flag_rows[13];
            Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(u32, St04_area_lock_ids), (u8 *)entry);
        } else if (Sce_flag_test(0x46) != 0) {
            entry = &St04_area_lock_flag_rows[12];
            Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(u32, St04_area_lock_ids), (u8 *)entry);
        }
    }
    D_800989FC = 0;
}

extern s8 D_800C1B61[];
extern u32 St04_area_handler_rows[];
extern u32 St04_flag_1FF_clear_entry_handlers[];
extern u8 D_800989F8[];

/* The handlers of St04_flag_1FF_clear_entry_handlers return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);

/* When Sce_flag_test(0x1FF) == 0: calls the handler St04_flag_1FF_clear_entry_handlers[(s8)D_800C1B61] with D_800989F8. Then, tested again
 * afterwards, when Sce_flag_test(0x1FF) != 0: calls the handler at index (s8)D_800C1B61 of the table
 * St04_area_handler_rows[D_800C1B62[0]] with D_800989F8. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FFU) == 0) {
        PS1_FN(StgFnR, St04_flag_1FF_clear_entry_handlers[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
    }
    if (Sce_flag_test(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, St04_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
    }
}

u8 *Scene_spawn_preserving_slot(u8 *);
s32 func_80042238(u8 *);
void Stg_spawn_queue_run_slot(s8);
extern u8 St04_z_trigger_spawn_records[0x50];

/* Switch on f04. Case 0: calls func_8001DA8C(0xD) and Sce_flag_clear(0x16), and func_8001DA8C for 0x609 to 0x60D if
 * Sce_flag_test(0xC); then the first matching Sce_flag_test picks Stg_spawn_list_by_index(N) and f04 = 0xFF (flag 9 returns
 * early after also calling Stg_spawn_queue_run_slot(1); 0xF gives 4, 6 gives 3, 1 gives 0x21, 0x20 gives 0x22 plus
 * Stg_spawn_queue_run_slot(2) and (3); 0x46 gives 2 and then f04 = 0xFF if flag 0x20 else Scene_spawn_preserving_slot on St04_z_trigger_spawn_records, +0x14,
 * +0x28, +0x3C, copying the first one's pos to the +0xC4 of the second and third, f04 = 0xA; none gives 1 if flag
 * 0xC else 0, f04 = 0xFF). Case 10: when pl->pos.z < 0xE00 sets f04 = 0xB and f05 = (pl->f09 != 1). Case 11: when
 * func_80042238(pl) != 0 sets pl kind 3, f09 0, f448 0x30, the word at +0xC to 0, calls func_8001DA8C(0x60F if f05
 * == 0 else 0x610), f04 = 0xC. Case 12: if both Sce_flag_test(0x60F) and (0x610) are 0 sets f04 = 0xA and f05 = 0;
 * else if Sce_flag_test(0x20): Stg_spawn_queue_run_slot(2) and (3), Stg_spawn_list_by_index(0x1C), f04 = 0xFF. Case 0xFF does nothing. */
void St04_spawn_area_list_by_flags_z_trigger(StgRec *obj) {
    u8 *a;
    u8 *b;
    u32 flag;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f04) {
    case 0:
        func_8001DA8C(0xD);
        Sce_flag_clear(0x16);
        if (Sce_flag_test(0xC) != 0) {
            func_8001DA8C(0x609);
            func_8001DA8C(0x60A);
            func_8001DA8C(0x60B);
            func_8001DA8C(0x60C);
            func_8001DA8C(0x60D);
        }
        if (Sce_flag_test(9) != 0) {
            Stg_spawn_list_by_index(4);
            obj->f04 = 0xFF;
            Stg_spawn_queue_run_slot(1);
            return;
        }
        if (Sce_flag_test(0xF) != 0) {
            Stg_spawn_list_by_index(4);
            obj->f04 = 0xFF;
        } else if (Sce_flag_test(6) != 0) {
            Stg_spawn_list_by_index(3);
            obj->f04 = 0xFF;
        } else if (Sce_flag_test(1) != 0) {
            Stg_spawn_list_by_index(0x21);
            obj->f04 = 0xFF;
        } else if (Sce_flag_test(0x20) != 0) {
            Stg_spawn_list_by_index(0x22);
            Stg_spawn_queue_run_slot(2);
            Stg_spawn_queue_run_slot(3);
            obj->f04 = 0xFF;
        } else if (Sce_flag_test(0x46) != 0) {
            Stg_spawn_list_by_index(2);
            if (Sce_flag_test(0x20) != 0) {
                obj->f04 = 0xFF;
            } else {
                a = Scene_spawn_preserving_slot(St04_z_trigger_spawn_records);
                b = Scene_spawn_preserving_slot(St04_z_trigger_spawn_records + 0x14);
                *(StgPos *)(b + 0xC4) = ((StgMove *)a)->pos; /* PS1-layout */
                b = Scene_spawn_preserving_slot(St04_z_trigger_spawn_records + 0x28);
                *(StgPos *)(b + 0xC4) = ((StgMove *)a)->pos; /* PS1-layout */
                Scene_spawn_preserving_slot(St04_z_trigger_spawn_records + 0x3C);
                obj->f04 = 0xA;
            }
        } else {
            if (Sce_flag_test(0xC) != 0) {
                Stg_spawn_list_by_index(1);
            } else {
                Stg_spawn_list_by_index(0);
            }
            obj->f04 = 0xFF;
        }
        return;
    case 10:
        if (pl->pos.z < 0xE00) {
            obj->f04 = 0xB;
            obj->f05 = pl->f09 != 1;
        }
        break;
    case 11:
        if (func_80042238(D_800B51B0) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            flag = 0x610; /* set first, then overwritten: the plain if/else swaps the two li */
            if (obj->f05 == 0) {
                flag = 0x60F;
            }
            func_8001DA8C(flag);
            obj->f04 = 0xC;
        }
        break;
    case 12:
        if (Sce_flag_test(0x60F) == 0 && Sce_flag_test(0x610) == 0) {
            obj->f04 = 0xA;
            obj->f05 = 0;
        } else if (Sce_flag_test(0x20) != 0) {
            Stg_spawn_queue_run_slot(2);
            Stg_spawn_queue_run_slot(3);
            Stg_spawn_list_by_index(0x1C);
            obj->f04 = 0xFF;
        }
        break;
    case 0xFF: /* the finished state does nothing; the label is kept: with only four cases cc1 balances the tree differently */
        break;
    }
}

/* Spawn the Junk Shop's actors once, choosing the list by story flags.
 * Flag 1 also dispatches slots 1 and 2. Flag 0x22 adds list 0x36. */
void Stg_setup_junk_shop_area(StgRec *area) {
    s32 spawn_list;

    if (area->f04 == 0) {
        if (Sce_flag_test(1) != 0) {
            Stg_spawn_list_by_index(7);
            Stg_spawn_queue_run_slot(1);
            Stg_spawn_queue_run_slot(2);
        } else {
            if (Sce_flag_test(0x46) != 0) {
                spawn_list = 7;
            } else if (Sce_flag_test(0xC) != 0) {
                spawn_list = 6;
            } else {
                spawn_list = 5;
            }
            Stg_spawn_list_by_index(spawn_list);
        }
        if (Sce_flag_test(0x22) != 0) {
            Stg_spawn_list_by_index(0x36);
        }
        area->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x18), then sets f04 to 0xFF. */
void Stg_area_spawn_list_18_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x18);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0xb), then sets f04 to 0xFF. Slot 3 of the area step table St04_chapter_0_area_handlers. */
void St04_spawn_actor_list_0B_ADB4_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xb);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0xc), then sets f04 to 0xFF. Slot 4 of the area step table St04_chapter_0_area_handlers. */
void St04_spawn_actor_list_0C_ADB4_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xc);
        obj->f04 = 0xFF;
    }
}

/* Area 5 handler of the Apple Market area table St04_chapter_0_area_handlers (St04_area_handler_rows[0]): on its first step (f04 = 0) spawns list
 * 0x2F through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_2F(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x2f);
        area->f04 = 0xFF;
    }
}

/* Area 0 handler of the Apple Market area table St04_chapter_1_area_handlers (St04_area_handler_rows[1]): on its first step (f04 = 0) spawns list
 * 0x8 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_08(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(8);
        area->f04 = 0xFF;
    }
}

/* Area 1 handler of the Apple Market area table St04_chapter_1_area_handlers (St04_area_handler_rows[1]): on its first step (f04 = 0) spawns list
 * 0xD through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_0D(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0xd);
        area->f04 = 0xFF;
    }
}

/* Area step with nothing to spawn: while f04 is 0, sets f04 to 0xFF, the done mark that the spawn-once
 * steps (St<unit>_spawn_list_set_FF_*) set after Scene_spawn_list. Area step table: St04_chapter_1_area_handlers slot 2. */
void Stg_area_step_mark_done(StgRec *obj) {
    if (obj->f04 == 0) {
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x20), then sets f04 to 0xFF. */
void Stg_area_spawn_list_20_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x20);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0xc), then sets f04 to 0xFF. Slot 4 of the area step table St04_chapter_1_area_handlers. */
void St04_spawn_actor_list_0C_ADCC_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xc);
        obj->f04 = 0xFF;
    }
}

/* Area 0 handler of the Apple Market area table St04_chapter_2_area_handlers (St04_area_handler_rows[2]): on its first step (f04 = 0) spawns list
 * 0x9 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_09(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(9);
        area->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0xe), then sets f04 to 0xFF. Slot 1 of the area step table St04_chapter_2_area_handlers. */
void St04_spawn_actor_list_0E_ADE4_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xe);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 2 of the area table St04_chapter_2_area_handlers. On its first step (f04 = 0) spawns list 0x19 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_19_4FC4_2`, st04 `St04_spawn_actor_list_19_ADFC_2`. */
void St04_spawn_actor_list_19_ADE4_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x19);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x10), then sets f04 to 0xFF. Slot 3 of the area step table St04_chapter_2_area_handlers. */
void St04_spawn_actor_list_10_ADE4_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x10);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 4 of the area table St04_chapter_2_area_handlers. On its first step (f04 = 0) spawns list 0x13 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_13_4FE8_1`, st04 `St04_spawn_actor_list_13_ADFC_4`. */
void St04_spawn_actor_list_13_ADE4_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x13);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 5 of the area table St04_chapter_2_area_handlers. On its first step (f04 = 0) spawns list 0x30 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_30_ADFC_5`. */
void St04_spawn_actor_list_30_ADE4_5(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x30);
        obj->f04 = 0xFF;
    }
}

/* Area 0 handler of the Apple Market area table St04_chapter_3_area_handlers (St04_area_handler_rows[3]): on its first step (f04 = 0) spawns list 9
 * through Stg_spawn_list_by_index, then advances to step 1 (not 0xFF), where it does nothing more. */
void St04_spawn_area_list_09_to_step_1(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(9);
        area->f04 = area->f04 + 1;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0xe), then sets f04 to 0xFF. Slot 1 of the area step table St04_chapter_3_area_handlers. */
void St04_spawn_actor_list_0E_ADFC_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xe);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 2 of the area table St04_chapter_3_area_handlers. On its first step (f04 = 0) spawns list 0x19 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_19_4FC4_2`, st04 `St04_spawn_actor_list_19_ADE4_2`. */
void St04_spawn_actor_list_19_ADFC_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x19);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x10), then sets f04 to 0xFF. Slot 3 of the area step table St04_chapter_3_area_handlers. */
void St04_spawn_actor_list_10_ADFC_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x10);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 4 of the area table St04_chapter_3_area_handlers. On its first step (f04 = 0) spawns list 0x13 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_13_4FE8_1`, st04 `St04_spawn_actor_list_13_ADE4_4`. */
void St04_spawn_actor_list_13_ADFC_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x13);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 5 of the area table St04_chapter_3_area_handlers. On its first step (f04 = 0) spawns list 0x30 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_30_ADE4_5`. */
void St04_spawn_actor_list_30_ADFC_5(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x30);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 0 of the area table St04_chapter_4_area_handlers. On its first step (f04 = 0) spawns list 0x0A through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_0A_AE2C_0`. */
void St04_spawn_actor_list_0A_AE14_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xa);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St04_chapter_4_area_handlers. On its first step (f04 = 0) spawns lists 0x0F and 0x37 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF. Same family (2 copies, 76 B): St04_spawn_actor_list_0F_37_AE2C_1. */
void St04_spawn_actor_list_0F_37_AE14_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xF);
        Stg_spawn_list_by_index(0x37);
        obj->f04 = 0xFFU;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x1A), then sets f04 to 0xFF. */
void St04_spawn_actor_list_1A_AE14_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x1A);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 3 of the area table St04_chapter_4_area_handlers. On its first step (f04 = 0) spawns list 0x11 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_11_AE2C_3`. */
void St04_spawn_actor_list_11_AE14_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x11);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x14), then sets f04 to 0xFF. Slot 4 of the area step table St04_chapter_4_area_handlers. */
void St04_spawn_actor_list_14_AE14_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x14);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 5 of the area table St04_chapter_4_area_handlers. On its first step (f04 = 0) spawns list 0x31 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_31_AE2C_5`. */
void St04_spawn_actor_list_31_AE14_5(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x31);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 0 of the area table St04_chapter_5_area_handlers. On its first step (f04 = 0) spawns list 0x0A through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_0A_AE14_0`. */
void St04_spawn_actor_list_0A_AE2C_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xa);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St04_chapter_5_area_handlers. On its first step (f04 = 0) spawns lists 0x0F and 0x37 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF. Same family (2 copies, 76 B): St04_spawn_actor_list_0F_37_AE14_1. */
void St04_spawn_actor_list_0F_37_AE2C_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0xF);
        Stg_spawn_list_by_index(0x37);
        obj->f04 = 0xFFU;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x1A), then sets f04 to 0xFF. */
void St04_spawn_actor_list_1A_AE2C_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x1A);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 3 of the area table St04_chapter_5_area_handlers. On its first step (f04 = 0) spawns list 0x11 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_11_AE14_3`. */
void St04_spawn_actor_list_11_AE2C_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x11);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x14), then sets f04 to 0xFF. Slot 4 of the area step table St04_chapter_5_area_handlers. */
void St04_spawn_actor_list_14_AE2C_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x14);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 5 of the area table St04_chapter_5_area_handlers. On its first step (f04 = 0) spawns list 0x31 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_31_AE14_5`. */
void St04_spawn_actor_list_31_AE2C_5(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x31);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x15), then sets f04 to 0xFF. */
void St04_spawn_actor_list_15_AE44_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x15);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St04_chapter_6_area_handlers. On its first step (f04 = 0) spawns list 0x17 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_17_4FC4_0`, st04 `St04_spawn_actor_list_17_AE5C_1`. */
void St04_spawn_actor_list_17_AE44_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x17);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x1b), then sets f04 to 0xFF. */
void St04_spawn_actor_list_1B_AE44_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x1b);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x12), then sets f04 to 0xFF. */
void St04_spawn_actor_list_12_AE44_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x12);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 4 of the area table St04_chapter_6_area_handlers. On its first step (f04 = 0) spawns list 0x16 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_16_4F58_0`, st04 `St04_spawn_actor_list_16_AE5C_4`. */
void St04_spawn_actor_list_16_AE44_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x16);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 5 of the area table St04_chapter_6_area_handlers. On its first step (f04 = 0) spawns list 0x32 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_32_AE5C_5`. */
void St04_spawn_actor_list_32_AE44_5(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x32);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x15), then sets f04 to 0xFF. */
void St04_spawn_actor_list_15_AE5C_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x15);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St04_chapter_7_area_handlers. On its first step (f04 = 0) spawns list 0x17 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_17_4FC4_0`, st04 `St04_spawn_actor_list_17_AE44_1`. */
void St04_spawn_actor_list_17_AE5C_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x17);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x1b), then sets f04 to 0xFF. */
void St04_spawn_actor_list_1B_AE5C_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x1b);
        obj->f04 = 0xFF;
    }
}

/* when f04 == 0: calls Stg_spawn_list_by_index(0x12), then sets f04 to 0xFF. */
void St04_spawn_actor_list_12_AE5C_3(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x12);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 4 of the area table St04_chapter_7_area_handlers. On its first step (f04 = 0) spawns list 0x16 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_16_4F58_0`, st04 `St04_spawn_actor_list_16_AE44_4`. */
void St04_spawn_actor_list_16_AE5C_4(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x16);
        obj->f04 = 0xFF;
    }
}

/* Area step: slot 5 of the area table St04_chapter_7_area_handlers. On its first step (f04 = 0) spawns list 0x32 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (2 copies, 68 B): st04 `St04_spawn_actor_list_32_AE44_5`. */
void St04_spawn_actor_list_32_AE5C_5(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x32);
        obj->f04 = 0xFF;
    }
}

void func_8001DA8C(u32 n);

/* Area 0 handler of the Apple Market area table St04_chapter_8_area_handlers (St04_area_handler_rows[8]): on its first step (f04 = 0) spawns list
 * 0x1D through Stg_spawn_list_by_index; with scene flag 0x22E set it also runs the pending record of slot 3 (Stg_spawn_queue_run_slot).
 * Then it marks the step 0xFF (done). */
void St04_spawn_area_list_1D_and_run_slot_3(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x1D);
        if (Sce_flag_test(0x22E) != 0) {
            Stg_spawn_queue_run_slot(3);
        }
        area->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St04_chapter_8_area_handlers. On its first step (f04 = 0) spawns list 0x23 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_23_509C_1`, st03 `St03_spawn_actor_list_23_5078_1`. */
void St04_spawn_actor_list_23_AE74_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x23);
        obj->f04 = 0xFF;
    }
}

/* Area 2 handler of the Apple Market area table St04_chapter_8_area_handlers (St04_area_handler_rows[8]): on its first step (f04 = 0) spawns list
 * 0x26 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_26(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x26);
        area->f04 = 0xFF;
    }
}

/* Area 3 handler of the Apple Market area table St04_chapter_8_area_handlers (St04_area_handler_rows[8]): on its first step (f04 = 0) spawns list
 * 0x29 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_29(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x29);
        area->f04 = 0xFF;
    }
}

/* Area 4 handler of the Apple Market area table St04_chapter_8_area_handlers (St04_area_handler_rows[8]): on its first step (f04 = 0) spawns list
 * 0x2C through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_2C(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x2c);
        area->f04 = 0xFF;
    }
}

/* Area 5 handler of the Apple Market area table St04_chapter_8_area_handlers (St04_area_handler_rows[8]): on its first step (f04 = 0) spawns list
 * 0x33 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_33(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x33);
        area->f04 = 0xFF;
    }
}

/* Area 0 handler of the Apple Market area table St04_chapter_9_area_handlers (St04_area_handler_rows[9]): on its first step (f04 = 0) spawns list
 * 0x1E through Stg_spawn_list_by_index; with scene flag 0x22E set it also runs the pending record of slot 3 (Stg_spawn_queue_run_slot).
 * Then it marks the step 0xFF (done). */
void St04_spawn_area_list_1E_and_run_slot_3(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x1E);
        if (Sce_flag_test(0x22E) != 0) {
            Stg_spawn_queue_run_slot(3);
        }
        area->f04 = 0xFF;
    }
}

/* Area step: slot 1 of the area table St04_chapter_9_area_handlers. On its first step (f04 = 0) spawns list 0x24 through
 * Stg_spawn_list_by_index, then parks the step at f04 = 0xFF.
 * Same family (3 copies, 68 B): st03 `St03_spawn_actor_list_24_5078_2`, st03 `St03_spawn_actor_list_24_509C_2`. */
void St04_spawn_actor_list_24_AE8C_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Stg_spawn_list_by_index(0x24);
        obj->f04 = 0xFF;
    }
}

/* Area 2 handler of the Apple Market area table St04_chapter_9_area_handlers (St04_area_handler_rows[9]): on its first step (f04 = 0) spawns list
 * 0x27 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_27(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x27);
        area->f04 = 0xFF;
    }
}

/* Area 3 handler of the Apple Market area table St04_chapter_9_area_handlers (St04_area_handler_rows[9]): on its first step (f04 = 0) spawns list
 * 0x2A through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_2A(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x2a);
        area->f04 = 0xFF;
    }
}

/* Area 4 handler of the Apple Market area table St04_chapter_9_area_handlers (St04_area_handler_rows[9]): on its first step (f04 = 0) spawns list
 * 0x2D through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_2D(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x2d);
        area->f04 = 0xFF;
    }
}

/* Area 5 handler of the Apple Market area table St04_chapter_9_area_handlers (St04_area_handler_rows[9]): on its first step (f04 = 0) spawns list
 * 0x34 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_34(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x34);
        area->f04 = 0xFF;
    }
}

/* Area 0 handler of the Apple Market area table St04_chapter_10_area_handlers (St04_area_handler_rows[10]): on its first step (f04 = 0) spawns list
 * 0x1F through Stg_spawn_list_by_index; with scene flag 0x22E set it also runs the pending record of slot 3 (Stg_spawn_queue_run_slot).
 * Then it marks the step 0xFF (done). */
void St04_spawn_area_list_1F_and_run_slot_3(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x1F);
        if (Sce_flag_test(0x22E) != 0) {
            Stg_spawn_queue_run_slot(3);
        }
        area->f04 = 0xFF;
    }
}

/* Area 1 handler of the Apple Market area table St04_chapter_10_area_handlers (St04_area_handler_rows[10]): on its first step (f04 = 0) spawns list
 * 0x25 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_25(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x25);
        area->f04 = 0xFF;
    }
}

/* Area 2 handler of the Apple Market area table St04_chapter_10_area_handlers (St04_area_handler_rows[10]): on its first step (f04 = 0) spawns list
 * 0x28 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_28(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x28);
        area->f04 = 0xFF;
    }
}

/* Area 3 handler of the Apple Market area table St04_chapter_10_area_handlers (St04_area_handler_rows[10]): on its first step (f04 = 0) spawns list
 * 0x2B through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_2B(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x2b);
        area->f04 = 0xFF;
    }
}

/* Area 4 handler of the Apple Market area table St04_chapter_10_area_handlers (St04_area_handler_rows[10]): on its first step (f04 = 0) spawns list
 * 0x2E through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_2E(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x2e);
        area->f04 = 0xFF;
    }
}

/* Area 5 handler of the Apple Market area table St04_chapter_10_area_handlers (St04_area_handler_rows[10]): on its first step (f04 = 0) spawns list
 * 0x35 through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_35(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x35);
        area->f04 = 0xFF;
    }
}

/* Area 0 handler of the Apple Market area table St04_chapter_11_area_handlers (St04_area_handler_rows[11]): on its first step (f04 = 0) spawns list 0x38
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_38(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x38);
        area->f04 = 0xFF;
    }
}

/* Area 1 handler of the Apple Market area table St04_chapter_11_area_handlers (St04_area_handler_rows[11]): on its first step (f04 = 0) spawns list 0x39
 * through Stg_spawn_list_by_index, then marks the step 0xFF (done). */
void St04_spawn_area_list_39(StgRec *area) {
    if (area->f04 == 0) {
        Stg_spawn_list_by_index(0x39);
        area->f04 = 0xFF;
    }
}

/* Area 0 handler of the Apple Market flag table St04_flag_1FF_clear_entry_handlers, whose other areas are Stg_flag_1FF_set. With scene flag 0x235
 * set it first sets flags 0x7E2 to 0x7E7 (func_8001DA8C); it always sets flag 0x1FF and returns 0. */
s32 St04_flag_1FF_set_with_flags_7E2_7E7(StgRec *area) {
    if (Sce_flag_test(0x235U) != 0) {
        func_8001DA8C(0x7E2U);
        func_8001DA8C(0x7E3U);
        func_8001DA8C(0x7E4U);
        func_8001DA8C(0x7E5U);
        func_8001DA8C(0x7E6U);
        func_8001DA8C(0x7E7U);
    }
    func_8001DA8C(0x1FFU);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (func_8001DA8C), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(StgRec *h) {
    func_8001DA8C(0x1FF);
    return 0;
}

extern u32 St04_player_message_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St04_player_message_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St04_player_message_scene_phases[obj->f04])(obj);
}

void Camera_init_scene_motion(s32 arg0, s32 arg1, s32 arg2);
void Scene_reset_script_counters(void);
extern u32 D_800BC7F0;
extern u8 St04_script_table_scene_cues[];
extern u8 St04_script_table_camera_commands[];

/* Scene-script step: on the first call (byte 6 is 0) starts the script (St04_script_table_camera_commands is its stop word, St04_script_table_scene_cues the handler table at 0xA4),
 * then calls the current table entry's handler (word 1) unless the entry's first byte is the 0xFF terminator. */
void St04_step_scene_script_table(StgRec *obj) {
    StgCueEnt *entry;

    if (obj->f06 == 0) {
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St04_script_table_camera_commands);
        ((StgHdlRec *)obj)->fA4 = PS1_A(St04_script_table_scene_cues);
        obj->f06 += 1;
    }
    entry = PS1_P(StgCueEnt, ((StgHdlRec *)obj)->fA4);
    if (entry->flag != 0xFF) {
        PS1_FN(StgHdlFn, entry->handler)((StgHdlRec *)obj);
    }
}

extern s8 D_800A395C;
extern u8 St04_player_message_scene_cues[];
extern u8 St04_player_message_camera_commands[];
extern u32 D_80098A58;
extern u8 D_800B51B9;
void func_80042314(u8 *);

/* Switch on f06. Case 0, when func_80042238(pl) != 0: calls Scene_reset_script_counters and Camera_init_scene_motion(0, 0, 0), sets
 * D_800BC7F0 and fA4 to table addresses, sets pl kind 3, f09 1, savedFix x/y/z to constants, ORs mask 0x10 into
 * pl->fBD, calls func_80030150(&savedFix, &savedPos), zeroes savedRot, sets pl->f448 = 0x30, the word at +0xC to
 * 0xA, f06++ and calls func_80053A08(1, 0). Case 1: decrements the word at +0xC; when it is below 0 sets pl->f448
 * = 0x32 and f06++. Case 2: when pl->fA7 < 0 sets the word at +0xC to (rand() & 0x1F) + 0x10 and f06--. In cases 1
 * and 2, when (s32)D_80098A58 >= 0: sets D_800A395C = 1, f00 = 0 and calls func_80042314(pl). After the switch,
 * when f06 != 0, calls the handler address stored at +4 of the entry at fA4, unless that entry's first byte is
 * 0xFF. */
/* FUNCTIONAL: D16 cast-wide stores at +0x0C; naming must not retain the refused device as MATCHING.
 * Original matching C retained verbatim; the PS1 build compiles it under its PS1EXACT marker ([P21]). */
#ifdef NON_MATCHING
void St04_step_player_message_scene(StgRec *rec) {
    u8 *entry;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* kept in a register for the three calls; the address written out each time reloads it (a0 = lui/addiu) */

    switch (rec->f06) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            Scene_reset_script_counters();
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St04_player_message_camera_commands);
            ((StgHdlRec *)rec)->fA4 = PS1_A(St04_player_message_scene_cues);
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = 0xFFE00000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x01300000;
            pl->fBD |= 0x10;
            func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
            pl->savedRot.x = 0;
            pl->savedRot.y = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0xa, 0, 0, 0);
            rec->f06 += 1;
            func_80053A08(1, 0);
        }
        break;
    case 1:
        *(s32 *)((u8 *)rec + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)((u8 *)rec + 0xC) < 0) { /* PS1-layout */
            pl->f448 = 0x32;
            rec->f06 += 1;
        }
        /* the same release test ends states 1 and 2; written in both arms (the original shares one tail, which cc1 merges) */
        if ((s32)D_80098A58 >= 0) {
            D_800A395C = 1;
            rec->f00 = 0;
            func_80042314((u8 *)pl);
        }
        break;
    case 2:
        if (pl->fA7 < 0) {
            *(s32 *)((u8 *)rec + 0xC) = (rand() & 0x1F) + 0x10; /* PS1-layout */
            rec->f06 -= 1;
        }
        if ((s32)D_80098A58 >= 0) {
            D_800A395C = 1;
            rec->f00 = 0;
            func_80042314((u8 *)pl);
        }
        break;
    }
    if (rec->f06 != 0) {
        entry = PS1_P(u8, ((StgHdlRec *)rec)->fA4);
        /* PS1-layout: a table entry is 8 bytes, its kind byte at 0 (0xFF ends the table) and the handler address at 4 */
        if (entry[0] != 0xFF) {
            PS1_FN(StgHdlFn, *(u32 *)(entry + 4))((StgHdlRec *)rec); /* PS1-layout */
        }
    }
}
#else
/* PS1EXACT(P5/M11/M34): the original matching C: cast-wide s32 accesses at +0x0C over the byte fields (D16) */
void St04_step_player_message_scene(StgRec *rec) {
    u8 *entry;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* kept in a register for the three calls; the address written out each time reloads it (a0 = lui/addiu) */

    switch (rec->f06) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            Scene_reset_script_counters();
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St04_player_message_camera_commands);
            ((StgHdlRec *)rec)->fA4 = PS1_A(St04_player_message_scene_cues);
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = 0xFFE00000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x01300000;
            pl->fBD |= 0x10;
            func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
            pl->savedRot.x = 0;
            pl->savedRot.y = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0xa, 0, 0, 0);
            rec->f06 += 1;
            func_80053A08(1, 0);
        }
        break;
    case 1:
        *(s32 *)((u8 *)rec + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)((u8 *)rec + 0xC) < 0) { /* PS1-layout */
            pl->f448 = 0x32;
            rec->f06 += 1;
        }
        /* the same release test ends states 1 and 2; written in both arms (the original shares one tail, which cc1 merges) */
        if ((s32)D_80098A58 >= 0) {
            D_800A395C = 1;
            rec->f00 = 0;
            func_80042314((u8 *)pl);
        }
        break;
    case 2:
        if (pl->fA7 < 0) {
            *(s32 *)((u8 *)rec + 0xC) = (rand() & 0x1F) + 0x10; /* PS1-layout */
            rec->f06 -= 1;
        }
        if ((s32)D_80098A58 >= 0) {
            D_800A395C = 1;
            rec->f00 = 0;
            func_80042314((u8 *)pl);
        }
        break;
    }
    if (rec->f06 != 0) {
        entry = PS1_P(u8, ((StgHdlRec *)rec)->fA4);
        /* PS1-layout: a table entry is 8 bytes, its kind byte at 0 (0xFF ends the table) and the handler address at 4 */
        if (entry[0] != 0xFF) {
            PS1_FN(StgHdlFn, *(u32 *)(entry + 4))((StgHdlRec *)rec); /* PS1-layout */
        }
    }
}
#endif

/* Calls Camera_step_scene_script(), then Scene_step_script_record(). */
void Stg_step_camera_and_scene_scripts(void) {
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern StgEnt8 St04_spawn_lists[];
extern s32 St04_spawned_slot_mask;
u8 *Scene_spawn_record(u8 *arg0);
extern u32 St04_spawned_slot_actors[];
extern u32 Scene_slot_actors[];
/* Sets St04_spawned_slot_mask to 0. With e = &St04_spawn_lists[(s8)list_index], when e->f0 != 0 loops e->f0 times over the 20-byte entries
 * at e->f4: for each one reads its first byte idx, calls Scene_spawn_record on the entry, copies Scene_slot_actors[idx] into
 * St04_spawned_slot_actors[idx], clears mask 0x20 in byte 6 of that record, and ORs (0x80000000 >> idx) into St04_spawned_slot_mask. */
void Stg_spawn_list_by_index(s32 list_index) {
    /* NEEDED (formlint): cast `(s8)` removed (expression): 9 differing lines, size 240 -> 236 B. */
    StgEnt8 *e = &St04_spawn_lists[(s8)list_index];
    /* NEEDED (formlint): local `i`: s16 -> s32: 41 differing lines, size 240 -> 224 B. */
    s16 i; /* asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    s32 idx;
    u32 rec;
    St04_spawned_slot_mask = 0;
    i = 0;
    if (e->f0 != 0) {
        do {
            u8 *p = PS1_P(u8, i * 20 + e->f4);
            idx = *p;
            Scene_spawn_record(p);
            i++;
            rec = St04_spawned_slot_actors[idx] = Scene_slot_actors[idx];
            PS1_P(u8, rec)[6] &= 0xDF;
            St04_spawned_slot_mask |= (1u << 31) >> idx;
        } while ((u32)i < e->f0);
    }
}

s32 Pool_class_of_id(u32 arg0);

/* Runs the queued stage objects: each set bit of the queue mask (St04_spawned_slot_mask, bit 31 first) names a record in St04_spawned_slot_actors; class 0x20 records call a handler from the two-level table at scratchpad +0x58 (by kind, then sub), class 0x60 from the table at +0x60 (by kind). The state byte (+8) is set to 2 before the call and the bit is cleared afterwards. */
void Stg_run_queued_obj_handlers(void) {
    s32 i = 0;

    if (St04_spawned_slot_mask != 0) {
        do {
            if (St04_spawned_slot_mask & ((1u << 31) >> i)) {
                StgRec *p = PS1_P(StgRec, St04_spawned_slot_actors[i]);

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
                St04_spawned_slot_mask &= ~((1u << 31) >> i);
            }
            i++;
        } while (St04_spawned_slot_mask != 0);
    }
}

/* When St04_spawned_slot_mask has the mask (0x80000000 >> (s8)slot) set: takes the record St04_spawned_slot_actors[(s8)slot] and calls
 * Pool_class_of_id on its byte at +1; if the result is 0x20 or 0x60, sets the record's f08 to 2 and calls the handler
 * found through the scratchpad table at 0x58 indexed by f02 and then f04, passing the record. Then clears that
 * mask from St04_spawned_slot_mask. */
void Stg_spawn_queue_run_slot(s8 slot) {
    StgRec *obj;
    s32 kind_flags;

    if (St04_spawned_slot_mask & ((1U << 31) >> (s8) slot)) {
        obj = PS1_P(StgRec, St04_spawned_slot_actors[(s8) slot]);
        kind_flags = Pool_class_of_id(obj->f01);
        if ((kind_flags == 0x20) || (kind_flags == 0x60)) {
            obj->f08 = 2;
            {
                u32 *t1 = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)));
                u32 *t2 = PS1_P(u32, t1[obj->f02]);
                PS1_FN(ObjCall, t2[obj->f04])((ObjHdr *)obj); /* the table is main's, called with the record's ObjHdr */
            }
        }
        St04_spawned_slot_mask &= ~((1U << 31) >> slot);
    }
}

extern u32 St04_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St04_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St04_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 f2;          /* 0x02 (StgRec sub.f2) */
    u8 cnt;         /* 0x03 (StgRec sub.cnt) */
    s16 f4;         /* 0x04 (StgRec sub.f4) */
    s16 f6;         /* 0x06 (StgRec sub.f6) */
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 f20;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
void func_8002F9C4(u8 *, u8 *);
extern u8 St04_near_actor_reach_box[];
void func_800322A8(u8 *, s32, s32);
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with func_8002F9C4 (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (func_800322A8) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        func_8002F9C4((u8 *)actor, &actor->f03);
    } else {
        func_8002F9C4((u8 *)actor, 0);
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
    /* matching form: f0D is read twice, not cached; caching it in a local changes 16 listing lines (448 -> 444 B) */
    if (actor->f0D & 0x10) {
        sub->f20 = 0x2710;
    } else {
        sub->f20 = 0x1388;
    }
    sub->pos = actor->pos;
    sub->fA = actor->f56;
    actor->f10 = PS1_A(St04_near_actor_reach_box);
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
    func_800322A8((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

extern u32 St04_near_actor_draw_parameters[][3];
extern u32 St04_near_actor_mode_handlers[];
void Stg_near_selected_mode_set(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032488(void *rec);
void func_80051B68(u8 *, s32, s32, u32);
s32 func_80048E6C(u8 *);

/* An actor's per-frame step while the player is near (state 1 of the table St04_near_actor_handlers; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St04_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (func_80048E6C) unless bit 0x20 of f0D is set, starts the new animation (func_800322A8) when fAC
 * changed or else steps the current one (func_80032488), draws with the three words of the row St04_near_actor_draw_parameters[f02] (func_8002C8CC) when flag 2 of byte f00 is set, and
 * queues the collision test (func_80051B68) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. Two calls with the two kinds, not a
 * conditional kind: the single call with a ternary or a variable for the kind is 5 differing lines, 440 B vs 444 B. */
void Stg_near_actor_step(StgRec *actor) {
    u32 *shape;
    StgSub *sub = &actor->sub;
    u8 anim; /* u32 or s32: 2 differing lines */
    s32 ground_y;

    shape = St04_near_actor_draw_parameters[actor->f02];
    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St04_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            ground_y = func_80048E6C((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)ground_y << 0x10;
        }
        anim = actor->anim_id;
        if (actor->prev_anim_id != anim) {
            func_800322A8((u8 *)actor, anim, 0);
        } else {
            func_80032488(actor);
        }
        if (actor->f00 & 2) {
            func_8002C8CC((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            func_80051B68((u8 *)actor, 1, -1, 0);
        } else {
            func_80051B68((u8 *)actor, 3, -1, 0);
        }
    }
}

/* State 2 of the near-actor record (the table of Stg_near_actor_run): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_near_actor_release(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern u32 St04_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St04_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St04_idle_state_handlers[obj->state])(obj);
}

extern u8 St04_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC = Stg_near_stand_anim(f02) and f350 to a random byte of the row St04_idle_wait_delays[f0E & 3] (index rand() & 0xF),
 * then state++. */
void Stg_idle_wait_start(StgRec *obj) {
    u8 *row = St04_idle_wait_delays[obj->f0E & 3];

    obj->anim_id = Stg_near_stand_anim(obj->f02);
    obj->f350 = row[rand() & 0xF];
    obj->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Decrements f350; when it reaches 0 sets f350 to 0x78 if f02 == 0x49 else 1, sets fAC = Stg_near_action_anim(f02) and
 * state++. */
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
 * When f350 == 0, or when decrementing f350 gives 0: if fA7 < 0 (s8), then if f02 == 0x49 sets fAC = 9 and
 * state++, else sets state = 0. */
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
 * When fA7 < 0 (s8) sets state = 0. */
void Stg_idle_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 0;
    }
}

extern u32 St04_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St04_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St04_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E and f366 both to f0E * 8, f44 = Stg_near_move_speed(obj, 1), f46 = 0 and f48 = 0, then state++. */
void Stg_near_mode1_begin(StgRec *obj) {
    obj->f35C = 0;
    obj->f35E = obj->f366 = obj->f0E * 8;
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->state++;
}

extern u8 St04_near_mode1_delays[][16];
extern u8 St04_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St04_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s = St04_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)] and switches on it. Case 0: fAC = Stg_near_walk_anim(f02), f44 =
 * Stg_near_move_speed(obj, 1). Case 1: fAC = Stg_near_stand_anim(f02) and selects the row St04_near_mode1_delays[1]. Otherwise: if f35E
 * == (s16)f366 sets s = 0xFF; else fAC = Stg_near_walk_anim(f02), f64 = f352 if f35C != 0 else (f352 + 0x800) & 0xFFF,
 * and selects the row St04_near_mode1_turn_delays. Then always sets f350 to a random byte of the selected row (default
 * St04_near_mode1_delays[0]); when s != 0xFF sets state = state + 1 + s. */
void Stg_near_mode1_pick(StgRec *obj) {
    StgSubTail *t;
    u8 *row = St04_near_mode1_delays[0];
    u8 *idx = St04_near_mode1_action_choices + ((u8)obj->f0D & 0x30);
    /* NEEDED (formlint): local `s`: u8 -> u32: 14 differing lines, size 356 -> 352 B; local `s`: u8 -> s32: 14 differing lines, size 356 -> 352 B. */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&obj->sub;
    switch (s) {
    case 0:
        obj->anim_id = Stg_near_walk_anim(obj->f02);
        obj->vel_x = Stg_near_move_speed(obj, 1);
        break;
    case 1:
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        row = St04_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        obj->anim_id = Stg_near_walk_anim(obj->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        obj->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = St04_near_mode1_turn_delays;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = obj->state + 1;

        obj->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls func_8002FEA4(obj, f44, 0, 0). Then if --f35E == 0: sets f64 to (f0F & 0xF if f35C != 0 else f0F >> 4) <<
 * 8 and state = 5; else if --f350 == 0: state = 1; else if Stg_player_in_front_box(obj, 0x40, 0x64) != 0: fAC =
 * Stg_near_stand_anim(f02), f350 = 0x3C and state = 9. */
void Stg_near_mode1_walk(StgRec *obj) {
    func_8002FEA4((u8 *)obj, obj->vel_x, 0, 0);
    if (--obj->f35E == 0) {
        /* NEEDED (formlint): reread `obj->f0F` x2 cached in a new local of the field's own type: 12 differing
         * lines, size 228 -> 216 B. */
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
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 func_80031D5C(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * Gets delta = func_80031D5C(f64, f56, 0x40) (as s16). When delta == 0 sets state = 1, f35C = 1 - f35C and f35E =
 * f366 - f35E. Always then sets f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *obj) {
    /* NEEDED (formlint): local `delta`: s16 -> s32: 2 differing lines, size 124 -> 120 B. */
    s16 delta;

    delta = func_80031D5C(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = 1;
        obj->f35C = 1 - obj->f35C;
        obj->f35E = obj->f366 - obj->f35E;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * Gets delta = func_80031D5C(f64, f56, 0x40) (as s16). When delta == 0 sets f350 = 0x14, fAC = Stg_near_stand_anim(f02)
 * and state++. Always then sets f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *obj) {
    /* NEEDED (formlint): local `delta`: s16 -> s32: 3 differing lines, size 124 -> 120 B. */
    s16 delta = func_80031D5C(obj->f64, obj->f56, 0x40);

    if (delta == 0) {
        obj->f350 = 0x14;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->state++;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * Decrements f350; when it reaches 0 sets fAC = Stg_near_action_anim(f02), f350 = 0x46 and state++. */
void Stg_near_mode1_action_start(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->f350 = 0x46;
        obj->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 < 0 and f02 != 0x49 sets fAC = Stg_near_stand_anim(f02). Then when --f350 == 0: if f02 == 0x49 sets fAC = 9
 * and state = 10, else fAC = Stg_near_walk_anim(f02) and state++; in both cases also sets f64 = f352 if f35C != 0 else
 * (f352 + 0x800) & 0xFFF, and f35E = f366. */
void Stg_near_mode1_action_wait(StgRec *obj) {
    StgSubTail *t = (StgSubTail *)&obj->sub;

    if (obj->fA7 < 0 && obj->f02 != 0x49) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
    if (--t->f8 == 0) {
        if (obj->f02 == 0x49) {
            obj->anim_id = 9;
            obj->state = 10;
        } else {
            obj->anim_id = Stg_near_walk_anim(obj->f02);
            obj->state++;
        }
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 12 differing lines, size 232 -> 216 B. */
        obj->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * Gets delta = func_80031D5C(f64, f56, 0x40) (as s16) and sets f56 = (f56 + delta) & 0xFFF. When delta == 0: sets
 * state = 1; if f35C != 0 copies f354 into pos, sets fix.x/y/z to pos.x/y/z << 16 and f56 = f352; then sets f35C =
 * 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
    s16 delta = func_80031D5C(obj->f64, obj->f56, 0x40);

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
 * Decrements f350; when it reaches 0, a nonzero Stg_player_in_front_box(obj, 0x40, 0x64) either reloads f350 with 0x3C
 * (when f35E >= f366 - 5) or sets fAC = Stg_near_walk_anim(f02), state 4 and f64 = (f56 + 0x800) & 0xFFF; a zero result
 * sets state 1. */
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
 * When the signed byte fA7 is negative, sets state to 8 and fAC to Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 8;
        obj->anim_id = Stg_near_walk_anim(obj->f02);
    }
}

extern u32 St04_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St04_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St04_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Clears f35C, f35E, f362, f46 and f48, sets f366 and f360 to f0E << 3 (as an s16) and advances state by 1. */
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

extern u8 St04_near_mode2_delays[][16];
extern u8 St04_near_mode2_action_choices[];
/* Tail fields used by the random action chooser (PS1-layout, offsets from record +0x348). */
typedef struct {
    u8 pad0[8];
    s16 countdown; /* +0x08: countdown, record +0x350 */
    u8 padA[12];
    s16 f16;     /* +0x16: record +0x35E */
    u8 pad18[4];
    s16 heading;  /* +0x1C: heading, record +0x364 */
} StgChoiceTail;
PS1_LAYOUT(StgChoiceTail, 0x1E);

/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Chooses a state action from St04_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected St04_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = St04_near_mode2_delays[0];
    s32 action = St04_near_mode2_action_choices[rand() & 0xF];

    tail = (StgChoiceTail *)((u8 *)rec + 0x348); /* PS1-layout: f16, heading and countdown are distinct fields (D7 ruling). */
    switch (action) {
    case 0:
        if (tail->f16 == 0) {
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
        countdowns = St04_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St04_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St04_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

void func_8002FEA4(u8 *, s32, s32, s32);
/* Snaps f56 and pos (plus the fix-point f1C/f20/f24 = pos << 16) when f362 == 0, f35C == 0 and f360 == f366 (f56 =
 * f352, pos = f354), or when f362 != 0, f35C == 0 and f360 == 1 (f56 = (f352 + 0x800) & 0xFFF, pos = f354). Then
 * calls func_8002FEA4(obj, f44, 0, 0) and decrements f360; at 0 it sets f64 = (f56 + 0x800) & 0xFFF, f35E = 1 -
 * f35E and state 1; otherwise it decrements f350 and at 0 sets state 1, else a nonzero Stg_player_in_front_box(obj, 0x40,
 * 0x64) sets fAC = Stg_near_stand_anim(f02), f350 = 0x3C and state 6. */
void Stg_near_mode2_walk(StgRec *obj) {
    StgSubTail *sub = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */

    if (obj->f362 == 0) {
        if (obj->f35C == 0 && obj->f360 == obj->f366) {
            obj->f56 = obj->f352;
            obj->pos = obj->f354;
            goto set_fix; /* goto: the original shares the fix-up code of both arms (inline copies cost 32 bytes) */
        }
        if (*(s16 *)((u8 *)sub + 0x1A) != 0) { /* PS1-layout: the halfword f362 (the padding of StgSubTail) */
            goto test_b; /* goto: the second test is entered both from the f362 != 0 side and from here (the original rereads f362 through the sub pointer) */
        }
    } else {
test_b:
        if (sub->f14 == 0 && sub->f18 == 1) {
            obj->f56 = (sub->fA + 0x800) & 0xFFF;
            obj->pos = *(StgPos *)((u8 *)sub + 0xC); /* PS1-layout */
set_fix:
            obj->f1C = (u32)obj->pos.x << 16;
            obj->f20 = (u32)obj->pos.y << 16;
            obj->f24 = (u32)obj->pos.z << 16;
        }
    }
    func_8002FEA4((u8 *)obj, obj->vel_x, 0, 0);
    if (--sub->f18 == 0) {
        obj->f64 = (obj->f56 + 0x800) & 0xFFF;
        sub->f16 = 1 - sub->f16;
        obj->state = 1;
    } else if (--sub->f8 == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        sub->f8 = 0x3C;
        obj->state = 6;
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = func_80031D5C(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->f8 == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->vel_x, 0, 0);
}

/* State 4 of near-actor mode 2 (the table of Stg_near_mode2_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode2_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = func_80031D5C(f364, f56, f350); when (s16)delta == 0 it toggles f35C (1 - f35C, only if f35E != 0) and
 * f362 (1 - f362), sets state 1 and f360 = f366 - f360 + 1. In every case f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *obj) {
    s32 delta = func_80031D5C(obj->f364, obj->f56, obj->f350);

    /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines, size 168 -> 164 B. */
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
 * Decrements f350; when it reaches 0, a nonzero Stg_player_in_front_box(obj, 0x40, 0x64) sets fAC = Stg_near_walk_anim(f02),
 * f350 = 0x64, state 5 and f364 = (f56 + 0x800) & 0xFFF; a zero result sets state 1. */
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

extern u32 St04_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St04_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St04_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(obj, 1), clears f46 and f48, sets f35C = f0E * 0x10 and f35E = f0F * 0x10, and
 * advances state by 1. */
void Stg_wander_init(StgRec *obj) {
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f35C = obj->f0E * 0x10;
    obj->f35E = obj->f0F * 0x10;
    obj->state++;
}

/* The tail at 0x348 of the record as func_8010E73C sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box width / depth at +0x14 / +0x16 (f35C / f35E; inside means |pos - home| < size / 2), the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 f8;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 f14;        /* 0x14 (StgRec f35C) */
    u16 f16;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 f1E;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 St04_wander_kind_2A_action_choices[];
extern u8 St04_wander_kind_2A_fast_walk_choices[];
extern u8 St04_wander_action_choices[];
extern u8 St04_wander_fast_walk_choices[];
extern u8 St04_wander_delays[];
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
        row = St04_wander_kind_2A_action_choices;
        away = St04_wander_kind_2A_fast_walk_choices;
        pause_row = St04_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St04_wander_action_choices;
        away = St04_wander_fast_walk_choices;
        pause_row = St04_wander_delays;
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
        box_w = box->f14;
        box_d = box->f16;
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
        box->f1E = 1;
        break;
    }
    box->f8 = pause_row[rand() & 0xF];
    if (action != 0xFF) {
        s32 next = enemy->state + 1;

        enemy->state = action + next;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(obj, 0x40, 0x64) is nonzero it returns after either (f02 == 0x2A) saving state in f360 and
 * (u8)fAC in f362 and setting state 6, or setting state 1. Otherwise it calls func_8002FEA4(obj, f44, 0, 0) and
 * clamps pos.x to f354.x +/- f35C and pos.z to f354.z +/- f35E; each clamp sets state 5, f366 = 2, f350 += 0xA and
 * f64 = 0x1000 - f56 for x or (0x800 - f56) & 0xFFF for z. It then rebuilds f1C/f20/f24 as pos << 16, decrements
 * f350 and sets state 1 when it reaches 0. */
void Stg_wander_walk(StgRec *obj) {
    StgSubTail *t = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    /* NEEDED (formlint): local `lo`: s16 -> s32: 19 differing lines, size 416 -> 412 B. */
    s16 lo;
    /* NEEDED (formlint): local `half`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        if (obj->f02 == 0x2A) {
            u32 old = obj->state;

            obj->state = 6;
            obj->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            obj->f362 = (u8)obj->anim_id;
            return;
        }
        obj->state = 1;
        return;
    }
    func_8002FEA4((u8 *)obj, obj->vel_x, 0, 0);
    lo = obj->f354.x;
    half = obj->f35C;
    cur = obj->pos.x;
    if ((lo + half) < cur) {
        obj->pos.x = lo + half;
        obj->state = 5;
        obj->f366 = 2;
        /* NEEDED (formlint): reread `obj->f56` x4 cached in a new local of the field's own type: 11 differing
         * lines, size 416 -> 412 B. */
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
        t->f8 = t->f8 + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        obj->pos.z = lo2 - half2;
        obj->state = 5;
        obj->f64 = (0x800 - obj->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    }
    obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f24 = (u32)(s32)obj->pos.z << 16;
    if (--t->f8 == 0) {
        obj->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(obj, 0x40, 0x64) is nonzero, saves state in f360 and (u8)fAC in f362, sets state 6 and fAC =
 * Stg_near_stand_anim(f02). Otherwise it decrements f350 (state 1 at 0), calls func_8002FEA4(obj, f44, 0, 0) and adds
 * 0x80 to f56 (mod 0x1000). */
void Stg_wander_circle(StgRec *obj) {
    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->f360 = obj->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        obj->f362 = (u8)obj->anim_id;
        obj->state = 6;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    } else {
        if (--obj->f350 == 0) {
            obj->state = 1;
        }
        func_8002FEA4((u8 *)obj, obj->vel_x, 0, 0);
        obj->f56 = (obj->f56 + 0x80) & 0xFFF;
    }
}

s32 func_80031D5C(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step func_80031D5C(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = func_80031D5C(f64, f56, 0x40) as an s16; when it is 0, state = f366. In every case f56 = (f56 + delta) &
 * 0xFFF. */
void Stg_wander_turn(StgRec *obj) {
    /* NEEDED (formlint): local `delta`: s16 -> s32: 2 differing lines, size 100 -> 96 B. */
    s16 delta;

    delta = func_80031D5C(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = obj->f366;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state 5. */
void Stg_wander_turn_away(StgRec *obj) {
    obj->f64 = (obj->f56 + 0x800) & 0xFFF;
    obj->anim_id = Stg_near_walk_anim(obj->f02);
    obj->f366 = 1;
    obj->state = 5;
}

extern u32 St04_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St04_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St04_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

void func_80063BC8(s32, s32, s32, s32);
/*
 * State 0 of near-actor mode 4 (the table of Stg_near_mode4_run): saves heading and animation, starts the turn to face the player.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void Stg_near_mode4_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern s8 D_800987B0[];
/*
 * State 1 of near-actor mode 4 (also state 1 of mode 6): faces the player until the window flag, then the animation wait.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 4 copy, also state 1 of mode 6; the mode 5 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void Stg_near_mode4_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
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
 * Adds the (s16) result of func_80031BEC(&pos, D_800B51C4, f56, sub.f6) to f56 (mod 0x1000). When the signed byte
 * fA7 is negative, sets fAC = Stg_near_stand_anim(f02) and decrements sub.cnt. Then, when D_800987B0[0] == 0, sets
 * sub.cnt = 3, clears mask 0x0004 of sub.flags and sets fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *obj) {
    obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, obj->sub.f6)) & 0xFFF;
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
 * Returns by sub.f2 (1 or 3; anything else gives 0). For 1 the result is 1 when state is 4, 5 or 8; for 3 it is 1
 * when state is 4 or 5; otherwise 0. */
u8 Stg_near_face_skip_turn_back(StgRec *obj) {
    s32 s;

    switch (obj->sub.f2) {
    case 1:
        /* NEEDED (formlint): reread `obj->state` x2 cached in a new local of the field's own type: 8 differing
         * lines, size 132 -> 124 B. */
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
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (the mode 4 copy, also state 3 of mode 6; the mode 5 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode4_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St04_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St04_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St04_near_mode5_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 5 (the table of Stg_near_mode5_run): the same code as Stg_near_mode4_face_begin.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void Stg_near_mode5_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 5: the same code as Stg_near_mode4_face_track; here sub.cnt + 1 is the turn back.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void Stg_near_mode5_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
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
 * Last sub-state (sub.cnt 2 in mode 5) of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode5_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St04_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St04_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St04_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Sets sub.f4 = f56 and sub.f2 = fAC. When Stg_player_in_front_box(obj, 0xFA, 0xC8) is nonzero it sets fAC =
 * Stg_near_stand_anim(f02), sub.f6 = |bearing| >> 3 (bearing = (s16)func_80031BEC(&pos, player position, f56, 0x800))
 * and sub.cnt++, then calls func_80063BC8(&pos, 0, 0, f0C). Otherwise sub.f6 = 1 when (s16)func_80031BEC(..., f56,
 * 0x20) > 0 else 0, fAC = 3 when sub.f6 is 1 else 4, sub.cnt = 4, and func_80063BC8(&pos, 0, 0, f0C + 1). */
void Stg_near_mode6_begin(StgRec *obj) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 k;

    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    r = Stg_player_in_front_box(obj, 0xFA, 0xC8);
    sub = &obj->sub;
    if (r) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 340 -> 332 B; cast `(s16)` removed: 6 differing lines, size 340 -> 336 B. */
        sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3)
                                                                      /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 340 -> 332 B. */
                                                                      : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3);
        sub->cnt++;
        /* NEEDED (formlint): cast `(u8)` removed: 1 differing line. */
        k = (u8)obj->f0C;
    } else {
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 340 -> 336 B. */
        s32 g = (s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20) > 0;

        sub->f6 = g;
        obj->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)obj->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] == 0, clears mask 0x0004 of sub.flags, sets fAC = 5 if sub.f6 != 0 else 6, and increments
 * sub.cnt. */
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
 * When the signed byte fA7 is negative, calls Stg_near_stand_anim(f02) (its result is overwritten), sets fAC = sub.f2,
 * sets mask 0x0002 of sub.flags and f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
}

extern u32 St04_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St04_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St04_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Sets sub.f4 = f56, sub.f2 = fAC, D_800B51B9 = 0x10, D_800B51BA = 0 and clears mask 0x02 of the player's f00.
 * Calls Camera_move_start_scene_hold with a vector (pos.x, pos.y - 0x30, pos.z), 0x100, Bearing_between_svec(copy of pos,
 * player pos) and D_800A396C + 0x6C. Then sets fAC = Stg_near_stand_anim(f02), sub.f6 = |(s16)func_80031BEC(&pos, player
 * pos, f56, 0x800)| >> 3 and increments sub.cnt. */
void Stg_near_mode7_camera_begin(StgRec *obj) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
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
    /* NEEDED (formlint): cast `(s16)` removed: 8 differing lines, size 352 -> 344 B. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0)
                  /* NEEDED (formlint): cast `(s16)` removed: 4 differing lines, size 352 -> 344 B. */
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3)
                  /* NEEDED (formlint): cast `(s16)` removed: 6 differing lines, size 352 -> 344 B. */
                  : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once func_8003A13C is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When func_8003A13C() == 0, calls func_80063BC8(&pos, 0xD, 0, f0C) and increments sub.cnt. In every case adds the
 * (s16) result of func_80031BEC(&pos, player position, f56, sub.f6) to f56 (mod 0x1000). */
void Stg_near_mode7_request_post(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&obj->pos), 0xD, 0, (u8)obj->f0C);
        obj->sub.cnt++;
    }
    obj->f56 = (obj->f56 +  func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * Adds the result of func_80031BEC(&pos, D_800B51C4, f56, sub.f6) to f56 (mod 0x1000). When D_800987B0[0] == 0,
 * clears mask 0x0004 of sub.flags, adds 2 to sub.cnt, sets fAC = Stg_near_stand_anim(f02) and calls
 * Camera_move_end_scene_restore(); otherwise, when D_800C1B10 == 6, increments sub.cnt. */
void Stg_near_mode7_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt += 2;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        Camera_move_end_scene_restore();
    } else if (D_800C1B10 == 6) {
        obj->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When D_800C1B10 == 3, calls Moji_work_stop_all() and func_80053A08(0, 0xDC) and decrements sub.cnt. */
void Stg_near_mode7_play_wait(StgRec *obj) {
    if (D_800C1B10 == 3) {
        Moji_work_stop_all();
        func_80053A08(0, 0xDC);
        obj->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = func_80031D5C(sub.f4, f56, sub.f6). When (s16)delta == 0 or mask 0x80 of f0D is set, and func_8003A13C()
 * == 0, it clears D_800B51B9 and D_800B51BA, sets mask 0x02 of the player's f00, sets fAC = sub.f2, sets mask
 * 0x0002 of sub.flags and f09 = f0D & 7. In every case f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
    if ((s16)(s16)delta == 0 || ((u8)obj->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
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

extern u32 St04_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St04_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St04_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Sets fAC = 8, increments sub.cnt, sets sub.f4 = f56, sub.f2 = the old fAC and sub.f6 = |(s16)func_80031BEC(&pos,
 * D_800B51C4, f56, 0x800)| >> 3, then calls func_80063BC8(&pos, 0, 0, f0C). */
void Stg_near_mode8_face_begin(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `old`: u8 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `old`: u8 -> s32: 1 differing line. */
    u8 old = obj->anim_id;

    obj->anim_id = 8;
    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = old;
    sub = &obj->sub;
    /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 232 -> 224 B. */
    /* NEEDED (formlint): cast `(s16)` removed: 3 differing lines, size 232 -> 224 B. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines,
                                                               * size 232 -> 224 B. */
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * Adds the result of func_80031BEC(&pos, D_800B51C4, f56, sub.f6) to f56 (mod 0x1000). When D_800987B0[0] == 0,
 * sets fAC = 9, clears mask 0x0004 of sub.flags and increments sub.cnt. */
void Stg_near_mode8_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->anim_id = 9;
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = func_80031D5C(sub.f4, f56, sub.f6). When the signed byte fA7 is negative and (s16)delta == 0, calls
 * Stg_near_stand_anim(f02) (its result is overwritten), sets fAC = sub.f2, sets mask 0x0002 of sub.flags and f09 = f0D &
 * 7. In every case f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *obj) {
    s32 delta = func_80031D5C(obj->sub.f4, obj->f56, obj->sub.f6);

    if (obj->fA7 < 0 && (s16)(s16)delta == 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * When the record D_800B5334 is record itself, sets its f09 from f02 (0x34 gives 6, 0x11 gives 7, 0x49 gives 8,
 * anything else 4), sub.cnt = 0, and sub.flags = (sub.flags | 0x0004) & 0xFFFD. */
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
 * Switch on the low byte of kind returning 0 for 0, 0x39 and 0x50, 1 for 0x11, 9 for 0x2A, (rand() & 1) | 8 for
 * 0x53, and 8 otherwise. */
s32 Stg_near_action_anim(s32 kind) {
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 6 differing lines, size 160 -> 156 B. */
    switch (kind & 0xFF) {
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
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines, size 16 -> 12 B. */
    return (kind & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 for kind equal to 0x39, 0x4C or 0x4D, and 1 otherwise. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St04_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When the low byte of mode is 1, returns St04_near_walk_speeds[f02]; otherwise returns 0x40 for f02 == 0x2A, 0x140 for f02
 * == 5 and 0x180 for any other value. */
s16 Stg_near_move_speed(StgRec *obj, s32 mode) {
    /* NEEDED (formlint): cast `(u8)` removed (expression): 5 differing lines, size 80 -> 76 B. */
    if ((u8)mode != 1) {
        /* NEEDED (formlint): reread `obj->f02` x3 cached in a new local of the field's own type: 5 differing
         * lines. */
        if (obj->f02 == 0x2A) {
            return 0x40;
        }
        if (obj->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St04_near_walk_speeds[obj->f02];
}

s32 *Offset_rotate_y(s32 *out, s32 yaw, s16 forward, s16 up, s16 side);
/* Whether the player is within a box in front of the object: the centre is the object's x and z (pos) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player, plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness). */
u8 Stg_player_in_front_box(StgRec *obj, s32 ahead, s32 margin) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* Required for matching: s32 changes 4 lines, u32 changes 5; either shrinks 168 to 164 bytes. */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - pl->pos.x);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)pl->pos.z);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

extern u32 St04_scene_mark_walker_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St04_scene_mark_walker_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St04_dispatch_scene_mark_walker(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St04_scene_mark_walker_handlers[obj->f08])(obj);
}

void St04_step_scene_mark_walker(StgRec *arg0);

/* The sub-record at +0x368 of the object St04_init_scene_mark_walker starts (PS1-layout; the layout of st05 St05_init_mode_object's St05Sub368, with
 * StgRec's byte fields at +0x36E/+0x36F): a flag halfword, a halfword and two bytes cleared together, and a position at +0xC. */
typedef struct {
    u16 flags;      /* 0x0 (StgRec 0x368) */
    u8 pad2[2];
    u16 f4;         /* 0x4 (0x36C) */
    u8 f6;          /* 0x6 (0x36E) */
    u8 f7;          /* 0x7 (0x36F) */
    u8 pad8[4];
    StgPos pos;     /* 0xC (0x374) */
} St04Sub368;
PS1_LAYOUT(St04Sub368, 0x14);

/* Init (St04_scene_mark_walker_handlers[0]) of the scene-mark walker: an actor that walks to a position stored in its +0x368 sub-record
 * (mode table St04_scene_mark_walker_mode_handlers, whose one entry is St04_step_walk_to_scene_mark) and is freed once it arrives. Twin of st05
 * func_8010FE4C. Sets mask 0x02 of f00, func_8002F9C4 (key f03 when nonzero),
 * the scale words and colour 0x4210, sub-record +0x368 cleared with its position at (-0xDFC, 0, 0xB90), the motion words cleared,
 * f08 = 1, f09 = 0, animation 2, func_8001DA8C(0xF) and one frame (St04_step_scene_mark_walker). The dead copy of fix is the original's. */
void St04_init_scene_mark_walker(StgRec *obj) {
    St04Sub368 *sub = (St04Sub368 *)((u8 *)obj + 0x368); /* PS1-layout */
    StgPos32 unused_fix;

    obj->f00 |= 2;
    if (obj->f03 != 0) {
        func_8002F9C4((u8 *)obj, &obj->f03);
    } else {
        func_8002F9C4((u8 *)obj, 0);
    }
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    sub->flags = 0;
    STG_SET_HALF_BYTE_BYTE(sub->f4, sub->f6, sub->f7, 0, 0, 0);
    unused_fix = ((StgMove *)obj)->fix; /* an unused read, the original's dead copy of the 16-byte position: the asm loads it and nothing reads it */
    sub->pos.x = -0xDFC;
    sub->pos.z = 0xB90;
    sub->pos.y = 0;
    obj->rot_x = 0;
    obj->rot_z = 0;
    ((StgMove *)obj)->ang.x = 0;
    ((StgMove *)obj)->ang.y = 0;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f78 = 0;
    obj->f10 = 0;
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    func_800322A8((u8 *)obj, 2, 0);
    func_8001DA8C(0xF);
    St04_step_scene_mark_walker(obj);
}

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
extern u32 St04_scene_mark_walker_mode_handlers[];

/* Per-frame step (St04_scene_mark_walker_handlers[1]) of the scene-mark walker St04_init_scene_mark_walker sets up: it runs the walk mode
 * and releases the actor once the mode sets the arrival bit 0x0001 of f368. In detail: sets fAD = fAC, copies pos, fix and rot into pos2, fix2 and rot2, sets f15E = 0x4210 and f36A =
 * rand(), then calls St04_scene_mark_walker_mode_handlers[f09](obj). When mask 0x0001 of f368 is set, calls func_80031824(obj), zeroes the
 * halfword over state and f0B and clears that mask. Then func_800322A8(obj, fAC, 0) if fAC differs from fAD, else
 * func_80032488(obj); func_8002C8CC(obj, 0x30, 0x200, 0) when mask 0x02 of f00 is set; finally
 * func_80051B68(obj, 1, -1, 0x01000000). */
void St04_step_scene_mark_walker(StgRec *obj) {
    u8 anim;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->f36A, obj->f36B, rand());
    PS1_FN(StgFn, St04_scene_mark_walker_mode_handlers[obj->f09])(obj);
    if (obj->f368 & 1) {
        func_80031824((u8 *)obj);
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->f368 = obj->f368 & 0xFFFE;
    }
    anim = obj->anim_id;
    if (obj->prev_anim_id != anim) {
        func_800322A8((u8 *)obj, anim, 0);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)obj, 1, -1, 0x01000000);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St04_defer_record_3C0_free_4E08(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* Actor callback St04_scene_mark_walker_mode_handlers[0]. Walk the actor to its stored scene mark,
 * then signal its wrapper to release it. The player cue requests message
 * 0 in slot 0 once. */
void St04_step_walk_to_scene_mark(StgRec *obj) {
    St04Sub368 *walk = (St04Sub368 *)((u8 *)obj + 0x368); /* PS1-layout */
    s32 dx;
    s32 dz;

    switch (obj->state) {
    case 0:
        obj->state++;
        obj->vel_x = 0x1C0;
        func_80063BC8((s32)PS1_A(&obj->pos), 2, 0, obj->f0C);
        /* fall through */
    case 1:
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&walk->pos, obj->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)obj, obj->vel_x, 0, 0);
        dx = obj->pos.x - walk->pos.x;
        dz = obj->pos.z - walk->pos.z;
        if (dx * dx + dz * dz < 0x800) {
            walk->flags |= 1;
        }
        break;
    }
    if (obj->fA6 == 1) {
        Sound_queue_command(0x112, 0, 0);
    }
    if (((PL_WORK *)D_800B51B0)->f71 < 0) {
        if (!(walk->flags & 2)) {
            walk->flags |= 2;
            func_80053A08(0, 0);
        }
    }
}

extern u32 St04_talk_npc_subtype_handlers[];

/* Per frame: copies pos, fix and rot into pos2, fix2 and rot2, calls St04_talk_npc_subtype_handlers[f03](h), calls func_8002C8CC(h,
 * 0x30, 0x200, 0) when mask 0x02 of f00 is set, and then calls func_80032488(h) if f09 != 0, else increments f09. */
void Stg_kind_dispatch_frame_update_a(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St04_talk_npc_subtype_handlers[((StgRec *)h)->f03])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        func_80032488(h);
    } else {
        ((StgRec *)h)->f09++;
    }
}

void St04_init_talk_npc(StgRec *arg0);
s32 Stg_talk_npc_wait_select(StgRec *arg0);
s32 St04_select_talk_message(void);
/* Switch on f08, then always func_80051B68(obj, 1, -1, 0). Case 0 calls St04_init_talk_npc and advances f08; case 1
 * advances f08 when Stg_talk_npc_wait_select(obj) is nonzero; case 2 turns f56 toward the player by (s16)func_80031BEC(&pos,
 * player pos, f56, f64) and, once that turn is 0 and func_8003A13C() == 0, calls func_80063BC8(&pos, 3, 0,
 * St04_select_talk_message()) and func_800322A8(obj, 8, 0), sets f09 = 0 and advances f08; case 3 waits for D_800987B0[0] ==
 * 0, then calls Camera_move_end_scene_restore() and advances f08; case 4 waits for func_8003A13C() == 0, then
 * clears mask 0x40 of the player's fBD, sets mask 0x02 of the player's f00 and sets f08 = 1. */
void Stg_talk_npc_step_via_request(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f08) {
    case 0:
        St04_init_talk_npc(obj);
        obj->f08++;
        break;
    case 1:
        if (Stg_talk_npc_wait_select(obj) != 0) {
            obj->f08++;
        }
        break;
    case 2: {
        /* NEEDED (formlint): local `turn`: s16 -> s32: 11 differing lines, size 384 -> 380 B. */
        s16 turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64); /* s16: the original narrows the turn (sll/sra) before the sum and test; s32 changes 11 lines and shrinks the function from 384 to 380 B */
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if (turn == 0) {
            if (func_8003A13C() == 0) {
                func_80063BC8((s32)PS1_A(&obj->pos), 3, 0, St04_select_talk_message());
                func_800322A8((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08++;
            }
        }
        break;
    }
    case 3:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            obj->f08++;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)obj, 1, -1, 0);
}

void func_8002F9C4(u8 *, u8 *);
extern u8 St04_talk_npc_reach_box[];

/* Case 0 of Stg_talk_npc_step_via_request: sets up the talking NPC: turn step f64 = 0x80, mask 0x02 of f00, the model
 * (func_8002F9C4 with &f03), scale and colour 0x4210, stands it on the floor (func_80048E6C into pos.y and the fixed-point
 * f20), f10 = St04_talk_npc_reach_box, then animation 0 and f09 = 0. Same family as St04_init_north_gate_actor, which sets f10 =
 * St04_north_gate_actor_reach_box (relocation-masked match). */
void St04_init_talk_npc(StgRec *obj) {
    s32 floor_height;

    obj->f64 = 0x80;
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, &obj->f03);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    floor_height = func_80048E6C((u8 *)obj);
    obj->pos.y = floor_height;
    obj->f20 = (u32)floor_height << 0x10;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = (s32)PS1_A(St04_talk_npc_reach_box);
    func_800322A8((u8 *)obj, 0, 0);
    obj->f09 = 0;
}

extern s32 St04_talk_camera_target[4];

/* Returns 1 when D_800B5334 is the address of obj, else 0. In the 1 case it sets f64 = |(s16)func_80031BEC(&pos,
 * player pos, f56, 0x800)| >> 3, the player's f184 = 0, clears mask 0x02 of the player's f00 and sets mask 0x40 of
 * its fBD, fills St04_talk_camera_target from f180[0] (vy - 0x20) and calls Camera_move_start_scene_hold(St04_talk_camera_target, 0x100,
 * Bearing_between_svec(player pos, &pos) + 0x800, D_800A396C).
 * The same function as st03's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
s32 Stg_talk_npc_wait_select(StgRec *obj) {
    PL_WORK *pl = PS1_P(PL_WORK, PS1_A(D_800B51B0));
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(obj)) {
        pos = (SVECTOR *)&obj->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 304 -> 300 B. */
        /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines, size 304 -> 296 B. */
        obj->f64 = ((s16)func_80031BEC(pos, ppos, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(pos, ppos, obj->f56, 0x800) >> 3)
                                                                     /* NEEDED (formlint): cast `(s16)` removed: 11 differing lines,
                                                                      * size 304 -> 296 B. */
                                                                     : ((s16)func_80031BEC(pos, ppos, obj->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St04_talk_camera_target[0] = obj->f180[0].vx;
        St04_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St04_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St04_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* The message Stg_talk_npc_step_via_request (its only caller) posts with func_80063BC8(&pos, 3, 0, code), by the current scene (the Game_work byte
 * D_800C1B62): scene 0 answers 0x40 when the scene flag 0x20 is set, else 0x3F when 0x60E is,
 * else 0x3E; scene 3 answers 0 when the flag 0x211 is set, else, when 0x20B is set, sets 0x20C and answers 0x20, else 0; every other scene 0. */
s32 St04_select_talk_message(void) {
    s32 code;

    code = 0;
    switch (D_800C1B62[0]) {
    case 0:
        if (Sce_flag_test(0x20) == 0) {
            if (Sce_flag_test(0x60E) != 0) {
                code = 0x3F;
            } else {
                code = 0x3E;
            }
        } else {
            code = 0x40;
        }
        break;
    case 1:
    case 2:
        break;
    case 3:
        if (Sce_flag_test(0x211) == 0) {
            if (Sce_flag_test(0x20B) != 0) {
                code = 0x20;
                func_8001DA8C(0x20C);
            } else {
                code = 0; /* matching: the repeated zero stores of both arms (the original re-stores s0 after each test; without them 10 lines differ, 184 -> 176 B) */
            }
        } else {
            code = 0; /* matching: see above */
        }
        break;
    case 4:
    case 5:
        break;
    }
    return code;
}

extern u32 St04_watcher_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St04_watcher_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St04_dispatch_watcher(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St04_watcher_handlers[obj->f08])(obj);
}

void Stg_watcher_frame_update(StgRec *);
extern u8 St04_watcher_reach_box[];

/* Set-up of the watcher kind (slot 0 of its kind table St04_watcher_handlers): mask 0x02 of f00, the model (func_8002F9C4), scale and colour
 * 0x4210, sub-record flags 2 and the home point at +0x354 set 0x100 ahead along f56 (Position_add_rotated_offset); f10 = St04_watcher_reach_box, mode 1, the
 * work fields cleared; then animation 0 and the first frame (Stg_watcher_frame_update, slot 1). Same family as st10's Stg_watcher_init
 * (relocation-masked match). */
void Stg_watcher_init(StgRec *obj) {
    StgSub348 *sub = (StgSub348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgPos32 fix;

    obj->f00 |= 2;
    if (obj->f03 != 0) {
        func_8002F9C4((u8 *)obj, &obj->f03);
    } else {
        func_8002F9C4((u8 *)obj, 0);
    }
    obj->scale_xy = 0x2000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    sub->flags = 2;
    STG_SET_HALF_PAIR(sub->f4, sub->f6, 0, 0);
    STG_SET_HALF_PAIR(sub->f8, sub->fA, 0, 0);
    fix = ((StgMove *)obj)->fix;
    sub->pos = obj->pos;
    Position_add_rotated_offset((s16 *)&sub->pos, (s32 *)&fix, obj->f56, 0x100, 0, 0);
    obj->f6E = 0x80;
    obj->fB0 = 0x80;
    obj->fB2 = 0x80;
    obj->f10 = PS1_A(St04_watcher_reach_box);
    obj->f78 = 0;
    obj->vel_x = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    func_800322A8((u8 *)obj, 0, 0);
    Stg_watcher_frame_update(obj);
}

extern u32 St04_watcher_mode_handlers[];
s32 Stg_watcher_clear_player_selection(s32 arg0);

/* Slot 1 of the watcher's kind table St04_watcher_handlers (after Stg_watcher_init), every frame: snapshots pos/fix/rot, sets colour 0x4210
 * and a rand() seed over sub.f2/sub.cnt, calls Stg_watcher_clear_player_selection on sub mask 0x0002, then the state handler St04_watcher_mode_handlers[f09] (0
 * Stg_watch_turn_to_home_facing, 1 Stg_watch_player_fidget); sub mask 0x0001 resets f09 (when below 2), state and f0B. Then the animation restart
 * or step, func_8002C8CC on f00 mask 0x02, func_80051B68 on f00 mask 0x01. Same family as st10's copy (relocation-masked match). */
void Stg_watcher_frame_update(StgRec *obj) {
    /* NEEDED (formlint): local `anim`: u8 -> u32: 2 differing lines. */
    /* NEEDED (formlint): local `anim`: u8 -> s32: 2 differing lines. */
    u8 anim; /* u8 -> u32 or s32 changes 2 lines */
    s32 mode; /* signed: the original tests the byte against 2 and 0 in two separate branches (nested ifs; one && folds to a single sltiu) */
    StgSub *sub;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt, rand()); /* the halfword over f2 and cnt */
    sub = &obj->sub;
    if (sub->flags & 2) {
        Stg_watcher_clear_player_selection((s32)PS1_A(obj));
    }
    /* NEEDED (formlint): reread `obj->f09` x2 cached in a new local of the field's own type: 20 differing lines,
     * size 420 -> 416 B. */
    PS1_FN(StgFn, St04_watcher_mode_handlers[obj->f09])(obj); /* f09 is read again below after the call: caching it in a local changes 20 lines and shrinks the function from 420 to 416 B */
    if (sub->flags & 1) {
        mode = obj->f09;
        if (mode < 2) {
            if (mode >= 0) {
                obj->f09 = 0;
            }
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        sub->flags &= 0xFFFE;
    }
    anim = obj->anim_id;
    if (obj->prev_anim_id != anim) {
        func_800322A8((u8 *)obj, anim, 0);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    if (obj->f00 & 1) {
        func_80051B68((u8 *)obj, 1, -1, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St04_defer_record_3C0_free_5794(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* Does nothing when state is 2 or more. In state 0 it advances state, clears fAC, sets f64 = |func_80031BEC(&pos,
 * &f354, f56, 0x800)| >> 3 and stores 0x1E in the halfword at +0x34C. For states 0 and 1 it then adds
 * func_80031BEC(&pos, the vector at +0x354, f56, f64) to f56 (mod 0x1000) and, when the low halfword of that turn
 * is 0, sets mask 0x0002 of the halfword at +0x348 and advances state. */
void Stg_watch_turn_to_home_facing(StgRec *obj) {
    u32 turn;
    s32 phase = obj->state;
    u8 *grp = (u8 *)obj + 0x348; /* PS1-layout: the flag group, the vector sits at +0xC */

    if (phase != 1) {
        if (phase >= 2) {
            return;
        }
        if (phase != 0) {
            return;
        }
        obj->state++;
        obj->anim_id = 0;
        /* the call is repeated in both arms: a shared call compiles to a different branch layout */
        if (func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&obj->f354, obj->f56, 0x800) < 0) {
            turn = -func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&obj->f354, obj->f56, 0x800);
        } else {
            turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&obj->f354, obj->f56, 0x800);
        }
        obj->f64 = turn >> 3;
        ((StgSub *)grp)->f4 = 0x1E;
    }
    {
        s32 d = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)(grp + 0xC), obj->f56, obj->f64); /* PS1-layout */
        obj->f56 = (obj->f56 + d) & 0xFFF;
        if (((u32)d << 16) == 0) { /* the halfword turn result is zero */
            ((StgSub *)grp)->flags |= 2;
            obj->state++;
        }
    }
}

extern u8 D_800C4C48[]; /* main's scene record */

/* Mode 1 of an object that watches the player (slot 1 of St04_watcher_mode_handlers): state 0 sets the turn step f64 to |angle to the player| / 8
 * and the sub-record timer +0x34C to 8 + (its halfword +0x34A & 0x3F); state 1 turns toward the player (func_80031BEC) on animation 0 until the
 * timer runs out, then state 2 keeps turning on animation 8 until it ends (fA7 < 0) and goes back with a new timer.
 * In states 1 and 2 a zero first byte of Scene_work sets sub-record flag 0x01. */
void Stg_watch_player_fidget(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    s32 angle;

    switch (rec->state) {
    case 0:
        pos = (SVECTOR *)&rec->pos;
        rec->state++;
        rec->anim_id = 0;
        /* |angle|: the call is repeated in each arm and the test, as the original does (a shared call compiles differently) */
        if (func_80031BEC(pos, (SVECTOR *)&player->pos, rec->f56, 0x800) < 0) {
            angle = -func_80031BEC(pos, (SVECTOR *)&player->pos, rec->f56, 0x800);
        } else {
            angle = func_80031BEC(pos, (SVECTOR *)&player->pos, rec->f56, 0x800);
        }
        rec->f64 = (u32)angle >> 3;
        sub->f4 = (STG_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0x3F) + 8;
        return;
    case 1:
        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f64)) & 0xFFF;
        if (--sub->f4 < 0) {
            rec->anim_id = 8;
            rec->state++;
        }
        if (D_800C4C48[0] == 0) {
            sub->flags |= 1;
        }
        return;
    case 2:
        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f64)) & 0xFFF;
        if (rec->fA7 < 0) {
            rec->anim_id = 0;
            rec->state--;
            sub->f4 = (STG_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0x3F) + 8;
        }
        if (D_800C4C48[0] == 0) {
            sub->flags |= 1;
        }
        return;
    }
}

extern s8 Game_stage[];

/* Always returns 1. When D_800B5334 equals record_address, sets that record's f09 = 1, zeroes its halfword over state and
 * f0B, clears mask 0x0002 of its halfword at +0x348 and sets D_800B5334 = 0; then if Game_stage[0] == STAGE_APPLE_MARKET calls
 * Scene_start_transition(9) and sets SCENE_STATE_BYTE = 1, otherwise calls Scene_start_transition(0x1D) and sets SCENE_STATE_BYTE =
 * 0. */
s32 Stg_watcher_clear_player_selection(s32 record_address) {
    StgRec *obj;

    obj = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == record_address) {
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* PS1-layout: the flags halfword at +0x348 read through a raw view, not obj->sub.flags: through the named field cc1 hoists the D_800B5334 store above it */
        *(u16 *)((u8 *)obj + 0x348) &= 0xFFFD;
        D_800B5334 = 0;
        if (Game_stage[0] == STAGE_APPLE_MARKET) {
            Scene_start_transition(9);
            SCENE_STATE_BYTE = 1;
        } else {
            Scene_start_transition(0x1D);
            SCENE_STATE_BYTE = 0;
        }
    }
    return 1;
}

extern u32 St04_north_gate_actor_subtype_handlers[];

/* Per frame: copies pos, fix and rot into pos2, fix2 and rot2, calls St04_north_gate_actor_subtype_handlers[f03](h), calls func_8002C8CC(h,
 * 0x30, 0x200, 0) when mask 0x02 of f00 is set, and then calls func_80032488(h) if f09 != 0, else increments f09. */
void Stg_kind_dispatch_frame_update_b(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St04_north_gate_actor_subtype_handlers[((StgRec *)h)->f03])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        func_80032488(h);
    } else {
        ((StgRec *)h)->f09++;
    }
}

s32 func_8001A050(s32 arg0, StgPos *arg1);
void St04_init_north_gate_actor(StgRec *arg0);

/* First sets f08 = 0x1A when Sce_flag_test(0x618) is nonzero, then switches on f08. Case 0 runs St04_init_north_gate_actor and
 * advances f08; case 1 on Sce_flag_test(0x610) starts a Camera_move_start_scene_hold toward fixed coordinates and
 * sets f08 = 10, or on Sce_flag_test(0x60F) stores a target at +0xC4 and sets f08 = 0x14. Cases 10 and 12 turn f56
 * toward a point (fixed, or the one at +0xC4) and once the turn is 0 and func_8003A13C() == 0 advance (10 also
 * sets savedPos/savedFix, 12 returns to f08 = 1); case 11 waits on mask 0x08000000 of D_80098A58 to clear; cases
 * 20 to 23 wait on flags 0x612 and 0x614 or D_800987B0[0] == 0 and set flags 0x613 and 0x615; case 24 (flag 0x20)
 * turns f56 toward the point at +0xC4 and, once the turn is 0,
 * sets state 0x28 and f44 = 0x140, case 25 counts state down while stepping the animation, and case 26 calls
 * func_80031824(actor). */
/* Run the north-gate actor's scripted camera and dialogue beats.
 * Respond to scene flags, then turn toward the stored point and walk away
 * when story flag 0x20 is set. */
void Stg_step_north_gate_actor(StgRec *actor) {
    SVECTOR target;
    s32 camera_target[4];
    s32 turn_delta;
    PL_WORK *player = (PL_WORK *)D_800B51B0;

    if (Sce_flag_test(0x618U) != 0) {
        actor->f08 = 0x1A;
    }
    switch (actor->f08) {
    case 0:
        St04_init_north_gate_actor(actor);
        actor->f08++;
        break;
    case 1:
        if (Sce_flag_test(0x610U) != 0) {
            camera_target[0] = actor->f180[0].vx;
            camera_target[1] = actor->f180[0].vy - 0x20;
            camera_target[2] = actor->f180[0].vz;
            target.vx = -0xE10;
            target.vy = -1;
            target.vz = 0xE10;
            PS1_RESIDUE(camera_target[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
            Camera_move_start_scene_hold(camera_target, 0x100, Bearing_between_svec(&target, (SVECTOR *)&actor->pos) + 0x800, D_800A396C);
            player->f00 &= 0xFD;
            actor->f08 = 0xA;
        } else if (Sce_flag_test(0x60FU) != 0) {
            /* PS1-layout: three halfwords of the target position at 0xC4 (StgRec has a word fC4 here) */
            *(s16 *)((u8 *)actor + 0xC4) = -0xE80; /* PS1-layout */
            *(s16 *)((u8 *)actor + 0xC6) = -1; /* PS1-layout */
            *(s16 *)((u8 *)actor + 0xC8) = 0x111D; /* PS1-layout */
            actor->f08 = 0x14;
        }
        break;
    case 10:
        target.vx = -0xE10;
        target.vy = -1;
        target.vz = 0x10CC;
        turn_delta = func_80031BEC((SVECTOR *)&actor->pos, &target, actor->f56, actor->f64);
        actor->f56 = ((u16)actor->f56 + turn_delta) & 0xFFF;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 42 differing lines, size 1088 -> 1084 B. */
        if ((s16)turn_delta == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x4E);
            func_800322A8((u8 *)actor, 8, 0);
            player->savedPos.x = -0xE10;
            player->savedPos.y = -1;
            player->savedPos.z = 0xE10;
            player->f184 = 0;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 0x10;
            player->savedFix.y = (u32)(s32)player->savedPos.y << 0x10;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 0x10;
            actor->f09 = 1;
            actor->f08++;
        }
        break;
    case 11:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            player->f00 |= 2;
            actor->f08++;
        }
        break;
    case 12:
        turn_delta = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)((u8 *)actor + 0xC4) /* PS1-layout */, actor->f56, actor->f64);
        actor->f56 = ((u16)actor->f56 + turn_delta) & 0xFFF;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 39 differing lines, size 1088 -> 1084 B. */
        if ((s16)turn_delta == 0 && func_8003A13C() == 0) {
            func_80042314((u8 *)player);
            Sce_flag_clear(0x610U);
            func_8001DA8C(0x60EU);
            actor->f08 = 1;
        }
        break;
    case 20:
        if (Sce_flag_test(0x612U) != 0) {
            func_80063BC8((s32)PS1_A(&actor->pos), 2, 0, 0x4A);
            func_800322A8((u8 *)actor, 8, 0);
            actor->f09 = 1;
            actor->f08++;
        }
        break;
    case 21:
        if (D_800987B0[0] == 0) {
            func_8001DA8C(0x613U);
            actor->f08++;
        }
        break;
    case 22:
        if (Sce_flag_test(0x614U) != 0) {
            func_80063BC8((s32)PS1_A(&actor->pos), 2, 0, 0x4C);
            func_800322A8((u8 *)actor, 8, 0);
            actor->f09 = 1;
            actor->f08++;
        }
        break;
    case 23:
        if (D_800987B0[0] == 0) {
            func_8001DA8C(0x615U);
            actor->f08++;
        }
        break;
    case 24:
        if (Sce_flag_test(0x20U) != 0) {
            turn_delta = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)((u8 *)actor + 0xC4) /* PS1-layout */, actor->f56, actor->f64);
            actor->f56 = ((u16)actor->f56 + turn_delta) & 0xFFF;
            /* NEEDED (formlint): cast `(s16)` removed (expression): 32 differing lines, size 1088 -> 1084 B. */
            if ((s16)turn_delta == 0) {
                func_800322A8((u8 *)actor, 2, 0);
                actor->vel_x = 0x140;
                actor->f09 = 1;
                actor->state = 0x28;
                actor->f08++;
            }
        }
        break;
    case 25:
        if (--actor->state == 0) {
            actor->f08++;
        } else {
            s32 animation_frame; /* fA4, read once (the plain form matches) */

            func_8002FEA4((u8 *)actor, actor->vel_x, 0, 0);
            animation_frame = actor->fA4;
            if (animation_frame == 3 || animation_frame == 0xA) {
                func_8001A050(0x10C, &actor->pos);
            }
        }
        break;
    case 26:
        func_80031824((u8 *)actor);
        break;
    }
}

extern u8 St04_north_gate_actor_reach_box[];
/* Case 0 of Stg_step_north_gate_actor: the set-up of St04_init_talk_npc (turn step, model, scale and colour, standing on the
 * floor through func_80048E6C, animation 0, f09 = 0) with f10 = St04_north_gate_actor_reach_box. Same family as St04_init_talk_npc
 * (relocation-masked match). */
void St04_init_north_gate_actor(StgRec *obj) {
    s32 floor_height;

    obj->f64 = 0x80;
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, &obj->f03);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = 0;
    floor_height = func_80048E6C((u8 *)obj);
    obj->pos.y = floor_height;
    obj->f20 = (u32)floor_height << 0x10;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = (s32)PS1_A(St04_north_gate_actor_reach_box);
    func_800322A8((u8 *)obj, 0, 0);
    obj->f09 = 0;
}

extern u32 St04_north_gate_camera_subtype_handlers[];

/* Per frame: copies pos, fix and rot into pos2, fix2 and rot2, calls St04_north_gate_camera_subtype_handlers[f03](h), calls func_8002C8CC(h,
 * 0x30, 0x200, 0) when mask 0x02 of f00 is set, and then calls func_80032488(h) if f09 != 0, else increments f09. */
void Stg_kind_dispatch_frame_update_c(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St04_north_gate_camera_subtype_handlers[((StgRec *)h)->f03])((StgRec *)h);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        func_80032488(h);
    } else {
        ((StgRec *)h)->f09++;
    }
}
