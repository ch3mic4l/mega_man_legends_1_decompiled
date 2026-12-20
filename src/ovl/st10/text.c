/* st10 (ST10.BIN): STAGE_YASS_PLATEAU, the game's save label "Yass Plateau" (docs/stages.md). */
#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "objhdr.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "ovl/stgrect.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "stage_id.h"

extern s8 Game_stage[];
typedef struct { u8 b[0x18]; } StgBlob24; /* alignment 1: the copy is a lwl/lwr/swl/swr pair per word */
extern u16 D_800C1B72;
extern s8 D_800C356D;

void Camera_step_scene_script(void);
void Scene_step_script_record(void);

void Stg_leash_obj_hover(StgRec *);

extern u8 St10_spawn_list_0054[];

extern u8 St10_spawn_list_0084[];

void Scene_spawn_list(void *);
extern u8 St10_spawn_list_005C[];

void Pool_release_small_effect(u8 *arg0);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;


void Stg_fx_spawn_kind5_at_pos(void *arg0);

void Pool_defer_class20_free(u8 *arg0);

extern u8 St10_pool_20_handler_rows[];
extern u8 St10_pool_40_handler_rows[];
extern u8 St10_pool_60_handlers[];
extern u8 St10_effect_kind_handlers[];
extern u8 St10_pool_C0_handlers[];
extern u8 St10_pool_E0_handlers[];
/* Stores the addresses of St10_pool_20_handler_rows, St10_pool_40_handler_rows, St10_pool_60_handlers, St10_effect_kind_handlers, St10_pool_C0_handlers and
 * St10_pool_E0_handlers into the six scratchpad words 0x58..0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St10_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St10_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St10_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St10_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St10_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St10_pool_E0_handlers);
}

extern u32 St10_entry_backdrop_lists[];
extern u32 St10_entry_spawn_lists[];
extern u32 St10_entry_scratchpad50_words[];
extern u8 St10_entry_environment_records[];
extern u8 St10_environment_blocks[];
extern u32 St10_entry_environment_indices[];
extern StgBlob24 St10_entry_0_swap_block;
extern StgBlob24 St10_flag_218_swap_block;
extern StgBlob24 St10_flag_21B_swap_block;
extern s16 St10_entry_0_swap_cell[];
void Stg_reset_tracking_and_set_yass_entry_flags(void);

/* The set-up of the entry D_800C1B61 selects (the family skeleton, see st1b Stg_entry_setup): the list Backdrop_load_layers gets from St10_entry_backdrop_lists, the
 * entry's row of the rectangle table to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and St10_entry_scratchpad50_words's word to 0x50, then
 * the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the next step Stg_reset_tracking_and_set_yass_entry_flags. The entry-specific part:
 * scene flags 0x21B and 0x218 are set once the earlier flag 0x21A / 0x217 is set and the scene D_800C1B72 is 0xB or later; in entry 0 the player's
 * f44E becomes 1 (other entries 0) and, when flag 0x21B (else 0x218) is set, the 24 bytes St10_flag_21B_swap_block (else St10_flag_218_swap_block) are copied to St10_entry_0_swap_block
 * and Stage_idx_swap_node gets Map_cell_tile(St10_entry_0_swap_cell) with 0x180300 (else 0x180200). */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    Backdrop_load_layers(PS1_P(u32, St10_entry_backdrop_lists[D_800C1B61[0]]));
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
    if (Sce_flag_test(0x21B) == 0 && Sce_flag_test(0x21A) != 0 && D_800C1B72 >= 0xB) {
        Sce_flag_set(0x21B);
    }
    if (Sce_flag_test(0x218) == 0 && Sce_flag_test(0x217) != 0 && D_800C1B72 >= 0xB) {
        Sce_flag_set(0x218);
    }
    if (D_800C1B61[0] == 0) {
        if (Sce_flag_test(0x21B) != 0) {
            St10_entry_0_swap_block = St10_flag_21B_swap_block;
            Stage_idx_swap_node(Map_cell_tile(St10_entry_0_swap_cell), 0x180300);
        } else if (Sce_flag_test(0x218) != 0) {
            St10_entry_0_swap_block = St10_flag_218_swap_block;
            Stage_idx_swap_node(Map_cell_tile(St10_entry_0_swap_cell), 0x180200);
        }
        pl->f44E = 1;
    } else {
        pl->f44E = 0;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St10_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St10_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment(&St10_environment_blocks[St10_entry_environment_indices[rec] * 8], &St10_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(0);
    Stg_reset_tracking_and_set_yass_entry_flags();
}

void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern u8 St10_scene_lock_slot_ids[];
extern u8 St10_area_lock_flag_rows[];

/* Clears the scene actor tracking state and applies the current
 * Yass entry's eight-byte flag row. */
void Stg_reset_tracking_and_set_yass_entry_flags(void) {
    D_800989FC = 0;
    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows(St10_scene_lock_slot_ids, St10_area_lock_flag_rows + D_800C1B62[0] * 8);
}

extern TitleCtl D_800989F8[];
extern u32 St10_area_handler_rows[];
extern u32 St10_entry_scene_handlers[];
typedef s32 TitleFnR(TitleCtl *); /* the handlers of St10_entry_scene_handlers return a value (the dispatcher drops it) */

/* The title-style screen dispatch (the family of st03 Stg_area_handler_run): when the scene flag 0x1FF is clear, the handler St10_entry_scene_handlers[stage] runs on the title controller;
 * when it is set, the handler at index stage of the row St10_area_handler_rows[sub-stage] does. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(TitleFnR, St10_entry_scene_handlers[D_800C1B61[0]])(D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, St10_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])(D_800989F8);
    }
}

u8 *Scene_spawn_record(u8 *rec);
extern u8 St10_yass_entry_spawn_list[];
extern u8 St10_yass_later_visit_spawn_record[];

/* Spawns the entry actor list and runs cue 0x63 if flag 0x48 is clear.
 * On later visits, spawns the alternate record and clears its flag bit 5. */
void Stg_setup_yass_entry_flag_48(TitleCtl *entry) {
    StgRec *controller = (StgRec *)entry;
    StgRec *actor;

    if (controller->f04 == 0) {
        Scene_spawn_list(St10_yass_entry_spawn_list);
        if (Sce_flag_test(0x48U) == 0) {
            Scene_start_transition(0x63);
            Sce_flag_set(0x48U);
        } else {
            actor = (StgRec *)Scene_spawn_record(St10_yass_later_visit_spawn_record);
            actor->f06 = actor->f06 & 0xDF;
        }
        controller->f04 = controller->f04 + 1;
    }
}

/* The Yass area tables reuse this empty handler in slots 1 through 3 of St10_area1_entry_handlers and its sibling tables. */
void St10_idle_yass_area_entry(TitleCtl *record) {}

/* While f04 == 0: Scene_spawn_list(St10_spawn_list_005C), f04 += 1. */
void St10_spawn_list_005C_once(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_005C);
        obj->f04++;
    }
}

/* While f04 == 0: Scene_spawn_list(St10_spawn_list_0084), f04 += 1. */
void St10_spawn_list_0084_once(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_0084);
        obj->f04++;
    }
}

/* While f04 == 0: Scene_spawn_list(St10_spawn_list_0054), f04 += 1. */
void St10_spawn_list_0054_once(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_0054);
        obj->f04++;
    }
}

/* Slot 4 of St10_area2_entry_handlers and St10_area3_entry_handlers selects this second empty Yass area handler. */
void St10_idle_yass_area_entry_b(TitleCtl *record) {}

extern u8 St10_spawn_list_F98C_0[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St10_spawn_list_F98C_0 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St10_spawn_list_set_FF_F98C_0(TitleCtl *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_F98C_0);
        obj->f04 = 0xFF;
    }
}

extern u8 St10_spawn_list_F98C_4[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St10_spawn_list_F98C_4 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St10_spawn_list_set_FF_F98C_4(TitleCtl *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_F98C_4);
        obj->f04 = 0xFF;
    }
}

extern u8 St10_spawn_list_F9A4_0[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St10_spawn_list_F9A4_0 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St10_spawn_list_set_FF_F9A4_0(TitleCtl *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_F9A4_0);
        obj->f04 = 0xFF;
    }
}

/* Area step with nothing to spawn: while f04 is 0, sets f04 to 0xFF, the done mark that the spawn-once
 * steps (St<unit>_spawn_list_set_FF_*) set after Scene_spawn_list. Area step table: slot 4 of St10_area8_entry_handlers, St10_area9_entry_handlers and St10_area10_entry_handlers. */
void Stg_area_step_mark_done(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        obj->f04 = 0xFF;
    }
}

extern u8 St10_spawn_list_F9BC_0[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St10_spawn_list_F9BC_0 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St10_spawn_list_set_FF_F9BC_0(TitleCtl *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_F9BC_0);
        obj->f04 = 0xFF;
    }
}

extern u8 St10_spawn_list_F9D4_0[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St10_spawn_list_F9D4_0 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St10_spawn_list_set_FF_F9D4_0(TitleCtl *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f04 == 0) {
        Scene_spawn_list(St10_spawn_list_F9D4_0);
        obj->f04 = 0xFF;
    }
}

u8 *Scene_spawn_preserving_slot(u8 *);
extern u8 St10_flag_21B_spawn_record[];

/* When the low byte of D_800989FC is 0, scene flag 0x21B is set and flag 0x229 is clear:
 * Scene_spawn_preserving_slot(St10_flag_21B_spawn_record). Always sets scene flag 0x1FF, returns 0. */
s32 St10_flag_1FF_set_with_flag_21B_spawn(TitleCtl *h) {
    if ((*(u8 *)&D_800989FC == 0) && (Sce_flag_test(0x21BU) != 0) && (Sce_flag_test(0x229U) == 0)) {
        Scene_spawn_preserving_slot(St10_flag_21B_spawn_record);
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

extern u8 St10_yass_flag_1E_spawn_records[];

/* Spawns the three Yass entry records if scene flag 0x1E is set.
 * Always sets the entry-dispatched flag 0x1FF and returns zero. */
s32 Stg_spawn_yass_flag_1E_records(TitleCtl *unused) {
    if (Sce_flag_test(0x1EU) != 0) {
        Scene_spawn_preserving_slot(St10_yass_flag_1E_spawn_records);
        Scene_spawn_preserving_slot(St10_yass_flag_1E_spawn_records + 0x14);
        Scene_spawn_preserving_slot(St10_yass_flag_1E_spawn_records + 0x28);
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

/* The area handler in slots 2 and 3 of St10_entry_scene_handlers (Stg_area_handler_run, by area D_800C1B61[0]): sets scene flag 0x1FF
 * (the flag that switches Stg_area_handler_run to its second table) and returns 0. Same code as the other slot pair. */
s32 Stg_flag_1FF_set_areas_2_3(TitleCtl *h) {
    Sce_flag_set(0x1FF);
    return 0;
}

/* The area handler in slots 4 and 5 of St10_entry_scene_handlers (Stg_area_handler_run, by area D_800C1B61[0]): sets scene flag 0x1FF
 * (the flag that switches Stg_area_handler_run to its second table) and returns 0. Same code as the other slot pair. */
s32 Stg_flag_1FF_set_areas_4_5(TitleCtl *h) {
    Sce_flag_set(0x1FF);
    return 0;
}

extern u32 St10_scene_f04_handlers[];

/* Runs the handler of a stage record: calls the function that the table St10_scene_f04_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St10_scene_f04_handlers[obj->f04])(obj);
}

void Scene_reset_script_counters(void);
void Camera_init_scene_motion(s32, s32, s32);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
extern u8 D_800B51B9;
extern u8 D_800A395C;
extern u32 D_800BC7F0;
extern u32 D_80098A58;
extern u8 St10_message_scene_cues[];
extern u8 St10_message_scene_camera_commands[];

/* Switch on f06. 0: once Actor_end_check(player) is non-zero, sets up the player (kind 3, f09 =
 * 1, saved fixed position and rotation, f448 = 0x30), points D_800BC7F0 and the word at +0xA4
 * at St10_message_scene_camera_commands / St10_message_scene_cues, word +0xC = 0xA, f06 = 1, Moji_start_stage_message(1, 0). 1: counts the word
 * +0xC down; below 0 f448 = 0x32, f06 = 2. 2: when player fA7 < 0 reloads word +0xC with
 * (rand() & 0x1F) + 0x10, f06 = 1. Cases 1 and 2 also, when (s32) D_80098A58 >= 0: D_800A395C =
 * 1, f00 = 0, Actor_work_clear(player). Then while f06 != 0 and the first byte of the table at
 * +0xA4 is not 0xFF, calls the handler at +4 of that table with the record. */
/* FAKEMATCH(ps1-split, edited body): R1 (2026-11-19) splits the countdown and cue-table address into their underlying bytes on PC. StgCueEnt names the flag byte and handler word at their original offsets. */
void St10_step_message_scene_player_cues(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f06) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            u32 table_address;

            Scene_reset_script_counters();
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St10_message_scene_camera_commands);
            table_address = PS1_A(St10_message_scene_cues);
            PS1_SET_BYTE_QUAD_WORD(rec->fA4, rec->fA5, rec->fA6, rec->fA7, table_address);
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = -0x1000000; /* the saved 16.16 X coordinate: -0x100 */
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0xFEDD0000;
            pl->fBD |= 0x10;
            Math_round_fixed_to_s16(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0xa, 0, 0, 0); /* word store over f0C..f0F */
            rec->f06++;
            Moji_start_stage_message(1, 0);
        }
        break;
    case 1: {
        /* The original subtract wraps before the signed branch. */
        u32 remaining = PS1_GET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F) - 1u;

        PS1_SET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, remaining);
        if ((s32)remaining < 0) {
            pl->f448 = 0x32;
            rec->f06++;
        }
        if ((s32)D_80098A58 >= 0) {
            D_800A395C = 1;
            rec->f00 = 0;
            Actor_work_clear((u8 *)pl);
        }
        break;
    }
    case 2:
        if (pl->fA7 < 0) {
            u32 countdown = (rand() & 0x1F) + 0x10;

            PS1_SET_BYTE_QUAD_WORD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, countdown);
            rec->f06--;
        }
        if ((s32)D_80098A58 >= 0) {
            D_800A395C = 1;
            rec->f00 = 0;
            Actor_work_clear((u8 *)pl);
        }
        break;
    }
    if (rec->f06 != 0) {
        StgCueEnt *tab = PS1_P(StgCueEnt, PS1_GET_BYTE_QUAD_WORD(rec->fA4, rec->fA5, rec->fA6, rec->fA7));

        /* Byte zero is the terminator flag, even when the upper bytes are nonzero. */
        if (tab->flag != 0xFF) {
            PS1_FN(StgHdlFn, tab->handler)((StgHdlRec *)rec);
        }
    }
}

/* Calls Camera_step_scene_script() and Scene_step_script_record(). */
void Stg_step_camera_and_scene_scripts(StgHdlRec *obj) {
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* Stg_init_yass_scene_controller installs St10_yass_scene_cues. Its first two cue rows share this empty callback. */
void St10_idle_yass_scene_cue(StgHdlRec *unused) {}

void Scene_advance_script_record(void);
void Pool_defer_class60_free(u8 *);
extern s16 Fade_timer;
extern u32 Scene_slot_actors[]; /* main's table of actor addresses */

/* First-visit Yass player cue. Restores the scripted position and heading, then opens
 * message entries 6, 7 and 8 in order and waits for the close flag after each.
 * After an effect slot is available, places it at the scene actor with Y offset -0x64,
 * queues that actor for release, and advances the scene script on the next state. */
void Stg_step_yass_player_cue_sequence(StgRec *record) {
    PL_WORK *player = (PL_WORK *)record; /* the cue table takes StgRec *; this entry receives player work */
    StgRec *scene_actor;
    StgFx *effect;

    scene_actor = PS1_P(StgRec, Scene_slot_actors[0]);
    switch ((s8)player->f0D) { /* lb: the state byte is loaded signed */
    case 0:
        player->savedPos.x = -0x220C;
        player->savedPos.y = -0x201;
        player->savedPos.z = -0x15B0;
        player->savedRot.y = 0x800;
        player->f448 = 0x30;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f184 = 0;
        player->f00 &= 0xFD;
        player->savedFix.x = (u32)player->savedPos.x << 16;
        player->f0D++;
        player->savedFix.y = (u32)player->savedPos.y << 16;
        player->savedFix.z = (u32)player->savedPos.z << 16;
        return;
    case 1:
        if (Fade_timer == 0) {
            Moji_start_stage_message(0, 6);
            player->f0D++;
        }
        return;
    case 2:
        if (D_80098A58 & 0x08000000) {
            return;
        }
        player->f0D++;
        return;
    case 3:
        Moji_start_stage_message(0, 7);
        player->f0D++;
        return;
    case 4:
        if (D_80098A58 & 0x08000000) {
            return;
        }
        player->f0D++;
        return;
    case 5:
        Moji_start_stage_message(0, 8);
        player->f0D++;
        return;
    case 6:
        if (D_80098A58 & 0x08000000) {
            return;
        }
        player->f0D++;
        return;
    case 7:
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x80;
            effect->f3 = 0x41;
            effect->pos = scene_actor->pos;
            effect->pos.y = scene_actor->pos.y - 0x64;
            Pool_defer_class60_free((u8 *)scene_actor);
            player->f0D++;
        }
        return;
    case 8:
        player->f0D++;
        Scene_advance_script_record();
        return;
    }
}

extern u32 St10_scene_player_handlers[];

/* Calls the handler St10_scene_player_handlers[f0C] with the record, then Math_round_fixed_to_s16 with the words at +0x428 and
 * the halfwords at +0x438, and again with the words at +0x1C and pos. */
void Stg_cue_player_run(StgRec *rec) {
    PS1_FN(StgFn, St10_scene_player_handlers[rec->f0C])(rec);
    Math_round_fixed_to_s16(((PlSavedMotionArr *)rec)->savedFix.values, ((PlSavedMotionArr *)rec)->savedPos.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
}

extern s32 D_800B51BC;
extern u8 St10_yass_scene_camera_commands[];
extern u8 St10_yass_scene_spawn_records[];
extern u8 St10_yass_scene_cues[];

/* Camera_init_scene_motion(0, 0, 0), D_800BC7F0 = the address of St10_yass_scene_camera_commands, the word at +0xA4 = the address
 * of St10_yass_scene_cues; clears mask 0x20 of byte +6 of the records Scene_spawn_record returns for St10_yass_scene_spawn_records
 * and St10_yass_scene_spawn_records + 0x14; player kind = 3, f09 = 0, D_800B51BC = 0. */
void Stg_init_yass_scene_controller(void *obj) {
    u8 *base;
    StgRec *linked_record;

    Camera_init_scene_motion(0, 0, 0);
    base = St10_yass_scene_spawn_records;
    D_800BC7F0 = PS1_A(St10_yass_scene_camera_commands);
    PS1_SET_BYTE_QUAD_WORD(((StgRec *)obj)->fA4, ((StgRec *)obj)->fA5, ((StgRec *)obj)->fA6, ((StgRec *)obj)->fA7, PS1_A(St10_yass_scene_cues));
    linked_record = (StgRec *)Scene_spawn_record(base);
    linked_record->f06 &= 0xDF;
    linked_record = (StgRec *)Scene_spawn_record(base + 0x14); /* PS1-layout: the second 0x14-byte entry of the spawn-record table */
    linked_record->f06 &= 0xDF;
    ((PL_WORK *)Player_work)->kind = 3;
    ((PL_WORK *)Player_work)->f09 = 0;
    D_800B51BC = 0;
}

/* When f08 != 0xFF, calls the handler held at word +4 of the table at fA4 with the record. */
void Stg_run_row_handler(StgHdlRec *obj) {
    if (obj->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->script_record)[1])(obj);
    }
}

void Cd_enqueue_2(s32, s32, s32);
s32 Scene_check_skip_request(void);
void Camera_reset_to_player(void);
void Camera_reset_behind_player(void);
void Moji_stop_slot(s32);

/* Switch on f04. 0: once Actor_end_check(player) is nonzero, Stg_init_yass_scene_controller, Camera_step_scene_script, f04 += 1.
 * Case 1: f04 += 1 when the first byte of the table at fA4 is 0xFF; f04 = 0xA when Scene_check_skip_request() is
 * nonzero; falls through to 2. 2: Stg_run_row_handler, Stg_cue_player_run(player), Camera_step_scene_script,
 * Scene_step_script_record; if f04 is still 2 it becomes 0xB. 10: Moji_stop_slot(0), Cd_enqueue_2(0, 1, 0),
 * D_800A395C = 1, Camera_reset_to_player, Pool_defer_class60_free on the object at f24, f04 += 1. 11:
 * Actor_work_clear(player), D_800A395C = 1, sets mask 0x02 of the player f00, Camera_reset_behind_player, then the
 * record's own f00 = 0. */
void St10_step_yass_scene_controller(StgRec *r) {
    switch (r->f04) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Stg_init_yass_scene_controller(r);
            Camera_step_scene_script();
            r->f04 += 1;
        }
        break;
    case 1:
        if (PS1_P(u8, ((StgHdlRec *)r)->script_record)[0] == 0xFF) { /* PS1-layout: the table-address view of the record */
            r->f04 += 1;
        }
        if (Scene_check_skip_request() != 0) {
            r->f04 = 0xA;
        }
        /* fallthrough */
    case 2:
        Stg_run_row_handler((StgHdlRec *)r);
        Stg_cue_player_run((StgRec *)Player_work);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (r->f04 == 2) {
            r->f04 = 0xB;
        }
        break;
    case 10:
        Moji_stop_slot(0);
        Cd_enqueue_2(0, 1, 0);
        D_800A395C = 1;
        Camera_reset_to_player();
        Pool_defer_class60_free(PS1_P(u8, r->f24));
        r->f04 += 1;
        break;
    case 11:
        Actor_work_clear(Player_work);
        D_800A395C = 1;
        ((PL_WORK *)Player_work)->f00 |= 2;
        Camera_reset_behind_player();
        r->f00 = 0;
        break;
    }
}

extern u32 St10_hopper_handlers[];
typedef void StgBytesFn(u8 *);

/* Calls the handler St10_hopper_handlers[f08] with the record, then clears the word at +0x35C. */
void Stg_run_state_clear_f35C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    PS1_FN(StgBytesFn, St10_hopper_handlers[obj->f08])((u8 *)obj);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
}


void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St10_hopper_collision_bounds[]; /* data whose address goes to +0x78 */
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_actor_shadow_step(u8 *obj);
/* Entry 0 of the mode table St10_hopper_handlers: set-up of the object the throw makes (st05 Stg_step_companion_throw). Sets the scale words, colour, sub flags
 * 0x10E, f37E = 0x12C, f78 = St10_hopper_collision_bounds and f6E/fB0/fB2 from byte 0x18 of its kind row, clears its work fields; f03 = 0, 1 or 2 sets mode 1
 * with f09 = 0, 2 or 3 and starts animation 0 (1 also clears flags mask 0x100). Then Stg_actor_shadow_step. Same asm: st05 Stg_hopper_init.
 * Slot 0 of the hopping actor's three-entry state table St10_hopper_handlers (slot 1 its shadow step, which runs the five-entry mode table). */
void Stg_hopper_init(u8 *hdr) {
    StgRec *obj = (StgRec *)hdr;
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
        obj->f78 = PS1_A(St10_hopper_collision_bounds);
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
extern u32 St10_shadow_actor_mode_handlers[];
/* Saves the actor transform before its state handler runs each frame.
 * Advances animation, timers and collision, then draws the enabled effect
 * from a shadow position lowered by 0x28. The two effect words are callee state. */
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
    PS1_FN(StgFn, St10_shadow_actor_mode_handlers[actor->f09])(actor);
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

/* State 2 of the shadow actor's table (slot 1 Stg_actor_shadow_step): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_actor_shadow_release(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* Case 0 sets state = 1 and fAC = 0 and falls into case 1. Case 1: sets mask 0x01 of the flags at
 * +0x348 when its mask 0x10 is set or the word at +0x35C has a nonzero low 24 bits.
 * Mode 0 of the hopping actor's mode table St10_shadow_actor_mode_handlers: waits for a hit (or damage taken this frame), then sets the flag that sends it to mode 4. */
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

/* Steps through states 0-3 on the sub counter f4. 0 sets fAC = 0x21, f110 = 7, f4 = 4 and falls
 * into 1: f4 counts down, returns while >= 0 (Actor_move_by_heading and Contact_move_actor run only at 0 and
 * 1), at < 0 sets f4 = 7, fAC = 0x22 and falls into 2: f46 = (4 - f4) * 8, Actor_move_by_heading, then
 * Contact_move_actor; hit mask 0xF00 zeroes f44, mask 0x1000 with f4 <= 0 sets f4 = 0x12, fAC = 0x23,
 * state 3. 3 counts f4 down and at < 0 sets f110 = 6 and flags |= 0x109.
 * Mode 1 of the hopping actor's five-entry mode table St10_shadow_actor_mode_handlers: a short, flat hop forward, landing on a hit (mask 0x1000). */
void Stg_hopper_hop_short(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown; /* matching: countdown stays u16 (widening it turns the two countdown loads from lhu into lh) */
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

/* Same shape as Stg_hopper_hop_short with states 0-4: 0 sets fAC = 0x25, f44 = -0xB, f110 = 7, f4 = 4; 1
 * waits on f4 (Actor_move_by_heading/Contact_move_actor only at 0 and 1), then f4 = 0xB, fAC = 0x26; 2 sets f46
 * = (8 - f4) * 8, steps and tests (mask 0xF00 zeroes f44; mask 0x1000 with f4 <= 0 sets f4 = 0x26,
 * fAC = 0x27); 3 waits on f4, then f4 = 0x11, fAC = 0x28; 4 waits on f4, then flags |= 0x109, f110
 * = 6. */
void Stg_hopper_hop_back(StgRec *obj) {
    StgTail348 *sub;
    s32 hit;
    s32 rise;
    s32 next_countdown;
    /* NEEDED (formlint plain variants): local countdown: u16 -> u32: 3 differing lines; u16 ->
     * s32: 3 differing lines.
     */
    u16 countdown;

    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    switch (obj->state) {
    case 0:
        obj->anim_id = 0x25;
        obj->vel_x = -0xB;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        obj->state++;
        sub->timer = 4;
        sub->f8 = 0;
        sub->flags &= 0xFFF7;
        /* fall through */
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
        sub->timer = 0xB;
        obj->anim_id = 0x26;
        obj->state++;
        /* fall through */
    case 2:
        next_countdown = (u16)sub->timer - 1; /* unsigned load into an int: the plain u16 local masks the subtract */
        rise = 8 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 0x13) >> 0xC, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x26;
                obj->anim_id = 0x27;
                obj->state++;
            }
        }
        return;
    case 3:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            return;
        }
        sub->timer = 0x11;
        obj->anim_id = 0x28;
        obj->state++;
        /* fall through */
    case 4:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            sub->flags |= 0x109;
            obj->f110 = 6;
        }
        return;
    }
}

extern u8 St10_hopper_puff_frames[4];
extern u8 St10_hopper_puff_points[4][4];
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);

/* The block at 0x348 of the record as this handler keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub.flags,
 * sub.f4, f350, the word at 0x35C and the halfword at 0x37C). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x2];
    s16 puff_frame;         /* 0x04 */
    u8 pad6[0x2];
    s16 f8;         /* 0x08 (StgRec f350) */
    u8 padA[0xA];
    u32 hit_word;        /* 0x14 (StgRec f35C, a word over f35C and f35E) */
    u8 pad18[0x1C];
    s16 drops;        /* 0x34 (StgRec f37C) */
    u8 pad36[0x2];
} St10Tail348b;
PS1_LAYOUT(St10Tail348b, 0x38);

/* Switch on state, then f15E = 0x190C after every case. 4: while mask 0x20000000 of the sub
 * word at +0x14 is clear: when sub f4 == St10_hopper_puff_frames[f0B] and f34 < 3 it
 * spawns up to four StgFx (Pool_take_small_effect) from f180 rows St10_hopper_puff_points[f0B] and f0B = (f0B + 1) &
 * 3; then, compared or not, sub f4 = (f4 + 1) & 0x3F. With that mask set it turns f56 by Bearing_turn_quadrant, clears state
 * and f0B and enters case 0,
 * which falls into 1/2. 0: fAC = 4, f110 = 7, f0B = 0, state++, sub f8 and f4 = 0, sub flags = (flags | 0x20) &
 * 0xFFB3, f44 = 0x100, f46 = -0x300, f4E = 0x80, plays
 * Sound_queue_command_at(0xA2). 1/2: Actor_move_by_heading, f46 += f4E, Contact_move_actor; a hit mask 0xF00 adds 0x800 to f56; a
 * hit mask 0x1000 plays 0xDA, sets f44 = 0x60, f46 = -0x200 and state++, and only when sub flags mask 0x40 is clear it
 * also
 * sets that mask and, when mask 0x80 was already set and f34 < 3, does f34++ and Stage_pickup_drop_row, then sets mask 0x80.
 * Case 3: when fA4 is 0, f0B = 0, fAC = 5, state++.
 * Mode 3 of the hopping actor's mode table St10_shadow_actor_mode_handlers: bounces high (f46 -0x300), dropping a pickup (Stage_pickup_drop_row) on landings, up to three. */
void Stg_hopper_bounce_drop(StgRec *obj) {
    St10Tail348b *t = (St10Tail348b *)((u8 *)obj + 0x348); /* PS1-layout */
    StgFx *fx;
    s32 i;
    s32 r;

    switch (obj->state) {
    case 4:
        if (!(t->hit_word & 0x20000000)) {
            if (t->puff_frame == St10_hopper_puff_frames[obj->f0B]) {
                if (t->drops < 3) {
                    i = 0;
                    do {
                        fx = (StgFx *)Pool_take_small_effect();
                        if (fx == NULL) {
                            break;
                        }
                        fx->flag = 3;
                        fx->kind = 0x83;
                        fx->f3 = 0;
                        fx->f1C = obj->f180[St10_hopper_puff_points[obj->f0B][i]].vx;
                        fx->f1E = obj->f180[St10_hopper_puff_points[obj->f0B][i]].vy - i * 0xC;
                        fx->f20 = obj->f180[St10_hopper_puff_points[obj->f0B][i]].vz;
                        i++;
                    } while (i < 4);
                    obj->f0B = (obj->f0B + 1) & 3;
                }
            }
            t->puff_frame = (t->puff_frame + 1) & 0x3F;
        } else {
            r = Bearing_turn_quadrant(&obj->pos, (u8 *)t + 0x1C /* PS1-layout */, obj->f56, 0);
            if (r & 0xFFFF0000) {
                obj->f56 = (r + 0x800) & 0xFFF;
            } else {
                obj->f56 = r;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0); /* state and f0B in one halfword store (class A1, user 2026-11-08); case 0 stores f0B again before any read or call */
            goto enter_fall;
        }
        break;
    case 0:
enter_fall:
        obj->anim_id = 4;
        obj->vel_x = -0x100;
        obj->vel_y = 0x300;
        obj->f0B = 0;
        obj->f110 = 7;
        obj->state++;
        t->f8 = 0;
        t->puff_frame = 0;
        t->flags = (t->flags | 0x20) & 0xFFB3;
        obj->vel_x = 0x100;
        obj->vel_y = -0x300;
        obj->accel_y = 0x80;
        Sound_queue_command_at(0xA2, &obj->pos);
        /* fall through */
    case 1:
    case 2:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
        obj->vel_y = obj->vel_y + obj->accel_y;
        r = Contact_move_actor((u8 *)obj);
        if (r != 0) {
            if (r & 0xF00) {
                obj->f56 = (obj->f56 + 0x800) & 0xFFF;
            }
            if (r & 0x1000) {
                if (!(t->flags & 0x40)) {
                    t->flags = t->flags | 0x40;
                    if (t->flags & 0x80) {
                        if (t->drops < 3) {
                            t->drops = t->drops + 1;
                            Stage_pickup_drop_row(obj, &obj->pos, 1);
                        }
                    }
                    t->flags = t->flags | 0x80;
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

/* Steering step (state 0 first sets f44 = 0xC0, f66 = 0x18, fAC = 9): turns f56 toward the player (Bearing_step_yaw), moves by f44 and sets
 * pos.y / f20 from the ground height (Record_height_probe). A wall hit (mask 0xF00) or a height change over 0x10 from pos2 restores pos and fix
 * and half-turns. When the low nine bits of the sub f2/cnt halfword are 0 it sets f09 = 1 and clears state and f0B. */
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s2 at entry (addiu s2, s1, 0x348) and keeps it across the four calls for its one
 * read (lhu 0x2(s2), the f2/cnt halfword: STG_GET_BYTE_PAIR_HALF, user 2026-11-10 question 31); tail is a real member's own type.
 * Mode 4 of the hopping actor's mode table St10_shadow_actor_mode_handlers: chases the player on the ground (speed 0xC0), turning back off walls and ledges, until mode 1. */
/* FAKEMATCH(D7): the real member &rec->sub is formed at entry and read once (the f2/cnt halfword) after four calls; D7 R2 covers exactly one call (D7, refused 2026-11-02; R2 scope 2026-11-11 11:25) */
void Stg_hopper_chase_player(StgRec *rec) {
    s32 hit;
    s32 height;
    StgSub *tail = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->vel_x = 0xC0;
        rec->f66 = 0x18;
        rec->anim_id = 9;
        /* fallthrough */
    case 1:
        rec->f56 = ((u16)rec->f56 + Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos, rec->f56, 0x18)) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        hit = Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        rec->f20 = (u32)height << 16;
        /* pos.y is read again at each use, as the asm does (lh after the store); a local copy: 10 lines off, 388 -> 392 B (formlint) */
        if ((hit & 0xF00) != 0
            || (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y
                                                            : ((StgMove *)rec)->pos2.y - rec->pos.y) >= 0x11) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f56 = ((u16)rec->f56 + 0x800) & 0xFFF;
        }
        if ((STG_GET_BYTE_PAIR_HALF(tail->f2, tail->cnt) & 0x1FF) == 0) {
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        break;
    }
}

extern u8 St10_hopper_burst_points[4];

/* Damage handler of the shadow actor, called by its per-frame step when the sub flags have both bits of mask 0x104;
 * always returns 1. The damage is the low 24 bits of the word at +0x35C. With word mask 0x38000000 it moves f6E to fB2,
 * subtracts the damage and, when (s16)f6E <= 0, sets f6E = fB2 = -1, spawns up to four kind-1 effects, sets f09 = 3 and
 * takes byte 0x19 of the kind's record (the fA limit) as the amount. With sub flags mask 8 it adds the amount to fA and,
 * on word mask 0x20000000 or fA >= that limit, plays 0xA2 and turns f56 away (f09 = 1 or 2). Else sound 0xA0 (no mask 8)
 * or 0xA3 (no mask 0x38000000). */
s32 Stg_actor_shadow_take_hit(StgRec *obj) {
    StgDamageTail *tail = (StgDamageTail *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 amount;
    s16 i; /* matching form: a narrow loop index (an s32 index changes the sign extension and register allocation) */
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
                    fx->f1C = obj->f180[St10_hopper_burst_points[i]].vx;
                    fx->f1E = (u16)obj->f180[St10_hopper_burst_points[i]].vy - i * 0xC;
                    fx->f20 = obj->f180[St10_hopper_burst_points[i]].vz;
                    i++;
                } while (i < 4);
                obj->f09 = 3;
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

extern u32 St10_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St10_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St10_near_actor_handlers[obj->f08])(obj);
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
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 St10_near_actor_reach_box[];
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
    actor->f10 = PS1_A(St10_near_actor_reach_box);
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

extern u32 St10_near_actor_draw_parameters[];
extern u32 St10_near_actor_mode_handlers[];

u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_selected_mode_set(StgRec *);
void Hit_queue_test(u8 *, s32, s32, u32);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St10_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St10_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgSub *sub = &actor->sub; /* taken before the call: the original computes it in the delay slot of the first test */
    u32 *shape;
    s32 ground_y;
    /* u8 kept: widening `anim` to s32/u32 gives 2 differing lines (formlint) */
    u8 anim;

    shape = St10_near_actor_draw_parameters + actor->f02 * 3;
    if (Stg_player_in_front_box(actor, 0, actor->f368) != 0) {
            actor->prev_anim_id = *(u8 *)&actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (actor->sub.flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St10_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            ground_y = Record_height_probe((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)(s32)ground_y << 16;
        }
        anim = *(u8 *)&actor->anim_id;
        if (actor->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)actor, anim, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) { /* matching form: the call is repeated in both arms (one call with a selected argument changes the code) */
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

extern u32 St10_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St10_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St10_idle_state_handlers[obj->state])(obj);
}

extern u8 St10_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * Sets fAC = Stg_near_stand_anim(f02), f350 = a random byte of St10_idle_wait_delays[f0E & 3] (index rand() & 0xF)
 * and advances state. */
void Stg_idle_wait_start(StgRec *obj) {
    u8 *row = St10_idle_wait_delays[obj->f0E & 3];

    obj->anim_id = Stg_near_stand_anim(obj->f02);
    obj->f350 = row[rand() & 0xF];
    obj->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * Counts f350 down; at 0 sets f350 = 0x78 when f02 == 0x49, else 1, sets fAC = Stg_near_action_anim(f02)
 * and advances state. */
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
 * When f350 is 0, or decrements to 0 (it is only decremented when non-zero), and fA7 < 0: for f02
 * == 0x49 sets fAC = 9 and advances state, otherwise sets state = 0. */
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
 * Sets state = 0 when fA7 < 0. */
void Stg_idle_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 0;
    }
}

extern u32 St10_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St10_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St10_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * Sets f35C = 0, f35E = f366 = f0E * 8, f44 = Stg_near_move_speed(obj, 1), f46 = 0, f48 = 0 and
 * advances state. */
void Stg_near_mode1_begin(StgRec *obj) {
    obj->f35C = 0;
    obj->f35E = obj->f366 = obj->f0E * 8;
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->state++;
}

extern u8 St10_near_mode1_delays[][16];
extern u8 St10_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St10_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s = St10_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)]. 0: fAC = Stg_near_walk_anim(f02), f44 =
 * Stg_near_move_speed(rec, 1). 1: fAC = Stg_near_stand_anim(f02) and takes row St10_near_mode1_delays[1]. Other: when sub
 * f16 == f1E (as s16) s = 0xFF, else fAC = Stg_near_walk_anim(f02), f64 = fA (or (fA + 0x800) & 0xFFF
 * when f14 is 0), row St10_near_mode1_turn_delays. Then sub f8 = a random byte of the row (St10_near_mode1_delays[0] by
 * default); unless s == 0xFF, state += s + 1. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St10_near_mode1_delays[0];
    u8 *idx = St10_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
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
        row = St10_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED (formlint): reread `t->fA` x2 cached in a new local of the field's own type: 19 differing lines, size 356 -> 340 B. */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St10_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Calls Actor_move_by_heading(obj, f44, 0, 0), then: when --f35E reaches 0 sets f64 = (low or high nibble
 * of f0F, by f35C != 0 or not) << 8 and state = 5; else when --f350 reaches 0 sets state = 1; else
 * when Stg_player_in_front_box(obj, 0x40, 0x64) is non-zero sets fAC = Stg_near_stand_anim(f02), f350 = 0x3C,
 * state = 9. */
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
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0 sets state = 1, f35C = 1 - f35C, f35E = f366
 * - f35E. Always f56 = (f56 + delta) & 0xFFF. */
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
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0 sets f350 = 0x14, fAC = Stg_near_stand_anim(f02)
 * and advances state. Always f56 = (f56 + delta) & 0xFFF. */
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
 * Counts f350 down; at 0 sets fAC = Stg_near_action_anim(f02), f350 = 0x46 and advances state. */
void Stg_near_mode1_action_start(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->f350 = 0x46;
        obj->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 < 0 and f02 != 0x49 sets fAC = Stg_near_stand_anim(f02). Then, when the sub f8 counted down
 * reaches 0: for f02 == 0x49 sets fAC = 9 and state = 10, else fAC = Stg_near_walk_anim(f02) and
 * advances state; in both cases f64 = sub fA (or (fA + 0x800) & 0xFFF when sub f14 is 0) and sub
 * f16 = f1E. */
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
 * delta = (s16) Bearing_step_toward_angle(f64, f56, 0x40); always f56 = (f56 + delta) & 0xFFF. When delta is
 * zero, state = 1; when f35C is non-zero pos = f354, fix x/y/z = pos << 16 and f56 = f352; then f35C
 * = 1 - f35C. */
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
 * Counts f350 down; at 0, when Stg_player_in_front_box(obj, 0x40, 0x64) is non-zero: if f35E >= f366 - 5
 * sets f350 = 0x3C, else fAC = Stg_near_walk_anim(f02), state = 4, f64 = (f56 + 0x800) & 0xFFF; when it
 * is zero sets state = 1. */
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
 * When fA7 < 0 sets state = 8 and fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 8;
        obj->anim_id = Stg_near_walk_anim(obj->f02);
    }
}

extern u32 St10_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St10_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St10_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * Sets f35C, f35E, f362, f46 and f48 to 0, f360 = f366 = f0E << 3 (halfword) and advances state. */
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

extern u8 St10_near_mode2_delays[][16];
extern u8 St10_near_mode2_action_choices[];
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
 * Chooses a state action from St10_near_mode2_action_choices, updating the actor's animation and turn target.
 * Case 0 uses f35E and mask 0x08 of f0D; case 2 stores the opposite heading.
 * A second random draw from the selected St10_near_mode2_delays row sets the countdown.
 * The actor and table meanings are unknown, so their address names remain. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgChoiceTail *tail;
    u8 *countdowns = St10_near_mode2_delays[0];
    s32 action = St10_near_mode2_action_choices[rand() & 0xF];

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
        countdowns = St10_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        countdowns = St10_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        countdowns = St10_near_mode2_delays[2];
        tail->heading = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = countdowns[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * When f362 is 0 and f35C is 0 with f360 == f366, or when f362 is non-zero with sub f14 == 0 and
 * f18 == 1, it sets the position (f354 or the tail's +0xC) and f56 (f352 or (fA + 0x800) & 0xFFF)
 * and refreshes f1C/f20/f24 = pos << 16. Then Actor_move_by_heading(obj, f44, 0, 0) and f18--: at 0 sets
 * f64 = (f56 + 0x800) & 0xFFF, f16 = 1 - f16, state = 1; else f8--: at 0 state = 1, else when
 * Stg_player_in_front_box(obj, 0x40, 0x64) is non-zero sets fAC = Stg_near_stand_anim(f02), f8 = 0x3C, state = 6. */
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
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = (s16) Bearing_step_toward_angle(f364, f56, f350). When delta is 0: f35C = 1 - f35C only when f35E is
 * non-zero, state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. Always f56 = (f56 + delta) &
 * 0xFFF. */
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
 * Counts f350 down; at 0, when Stg_player_in_front_box(obj, 0x40, 0x64) is non-zero sets fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5, f364 = (f56 + 0x800) & 0xFFF; when it is zero sets
 * state = 1. */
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

extern u32 St10_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St10_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St10_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * Sets f44 = Stg_near_move_speed(obj, 1), f46 = 0, f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and
 * advances state. */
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
extern u8 St10_wander_kind_2A_action_choices[];
extern u8 St10_wander_kind_2A_fast_walk_choices[];
extern u8 St10_wander_action_choices[];
extern u8 St10_wander_fast_walk_choices[];
extern u8 St10_wander_delays[];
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
        row = St10_wander_kind_2A_action_choices;
        away = St10_wander_kind_2A_fast_walk_choices;
        wait = St10_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St10_wander_action_choices;
        away = St10_wander_fast_walk_choices;
        wait = St10_wander_delays;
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
 * When Stg_player_in_front_box(obj, 0x40, 0x64) is non-zero: for f02 == 0x2A saves state in f360 and the
 * low byte of fAC in f362 and sets state = 6, else state = 1; returns. Otherwise Actor_move_by_heading
 * steps, then pos.x and pos.z are clamped to f354 +- f35C / f35E. Either clamp sets state = 5,
 * f366 = 2, f350 += 0xA and f64 = 0x1000 - f56 (x) or (0x800 - f56) & 0xFFF (z). Then
 * f1C/f20/f24 = pos << 16, and --f350 reaching 0 sets state = 1. */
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
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(obj, 0x40, 0x64) is non-zero: f360 = state, f362 = low byte of fAC, state =
 * 6, fAC = Stg_near_stand_anim(f02). Otherwise f350 counts down (at 0 state = 1), then
 * Actor_move_by_heading(obj, f44, 0, 0) and f56 = (f56 + 0x80) & 0xFFF. */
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
 * delta = (s16) Bearing_step_toward_angle(f64, f56, 0x40); when it is 0 sets state = f366. Always f56 = (f56 +
 * delta) & 0xFFF. */
void Stg_wander_turn(StgRec *obj) {
    s16 delta;

    delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = obj->f366;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * Sets f64 = (f56 + 0x800) & 0xFFF, fAC = Stg_near_walk_anim(f02), f366 = 1 and state = 5. */
void Stg_wander_turn_away(StgRec *obj) {
    obj->f64 = (obj->f56 + 0x800) & 0xFFF;
    obj->anim_id = Stg_near_walk_anim(obj->f02);
    obj->f366 = 1;
    obj->state = 5;
}

extern u32 St10_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St10_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St10_near_mode4_step_handlers[obj->sub.cnt])(obj);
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
 * f56 = (f56 + (s16) Bearing_step_yaw(pos, Player_work_pos, f56, sub f6)) & 0xFFF. When fA7 < 0: fAC =
 * Stg_near_stand_anim(f02) and sub cnt--. Separately, when D_800987B0[0] is 0: sub cnt = 3, sub flags &=
 * 0xFFFB and fAC = Stg_near_stand_anim(f02). */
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
 * Switch on sub f2: for 1 returns 1 when state is 4, 5 or 8; for 3 returns 1 when state is 4 or 5;
 * otherwise returns 0. */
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

extern u32 St10_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St10_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St10_near_mode5_step_handlers[obj->sub.cnt])(obj);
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

extern u32 St10_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St10_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St10_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * Sets sub f4 = f56 and sub f2 = fAC. When Stg_player_in_front_box(rec, 0xFA, 0xC8) is non-zero: fAC =
 * Stg_near_stand_anim(f02), sub f6 = |(s16) Bearing_step_yaw(pos, player pos, f56, 0x800)| >> 3, sub
 * cnt++, last argument (u8) f0C. Otherwise sub f6 = 1 when (s16) Bearing_step_yaw(..., 0x20) is
 * positive (else 0), fAC = 3 if so else 4, sub cnt = 4, last argument (u8) (f0C + 1). Always
 * ends with Player_post_request(pos, 0, 0, that argument). */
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
 * When D_800987B0[0] is 0: sub flags &= 0xFFFB, fAC = 5 if sub f6 is non-zero else 6, sub cnt++. */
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
 * When fA7 < 0: fAC = Stg_near_stand_anim(f02), then fAC = sub f2 (overwriting it), sub flags |= 2 and
 * f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
}

extern u32 St10_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St10_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St10_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * Sets sub f4 = f56, sub f2 = fAC, D_800B51B9 = 0x10, D_800B51BA = 0 and clears mask 0x02 of the
 * player's f00. Calls Camera_move_start_scene_hold with (pos x, y - 0x30, z), 0x100,
 * Bearing_between_svec(pos, player pos) and D_800A396C + 0x6C. Then fAC = Stg_near_stand_anim(f02), sub f6 =
 * |Bearing_step_yaw(pos, player pos, f56, 0x800)| >> 3 and sub cnt++. */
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
 * When Camera_is_blending() is 0: Player_post_request(pos, 0xD, 0, (u8) f0C) and sub cnt++. Always f56 = (f56
 * + (s16) Bearing_step_yaw(pos, player pos, f56, sub f6)) & 0xFFF. */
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
 * f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, sub f6)) & 0xFFF. When D_800987B0[0] is 0: sub
 * flags &= 0xFFFB, sub cnt += 2, fAC = Stg_near_stand_anim(f02) and Camera_move_end_scene_restore();
 * otherwise, when Game_work is 6, sub cnt++. */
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
 * When Game_work is 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC) and sub cnt--. */
void Stg_near_mode7_play_wait(StgRec *obj) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        obj->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub f4, f56, sub f6). When (s16) delta is 0 or f0D has mask 0x80, and
 * Camera_is_blending() is 0: D_800B51B9 = D_800B51BA = 0, sets mask 0x02 in the player's f00, fAC = sub
 * f2, sub flags |= 2 and f09 = f0D & 7. Always f56 = (f56 + (s16) delta) & 0xFFF. */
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

extern u32 St10_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St10_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St10_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * Saves fAC in sub f2, sets fAC = 8, sub cnt++, sub f4 = f56 and sub f6 = |(s16)
 * Bearing_step_yaw(pos, Player_work_pos, f56, 0x800)| >> 3, then calls Player_post_request(pos, 0, 0, (u8) f0C). */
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
 * f56 = (f56 + Bearing_step_yaw(pos, Player_work_pos, f56, sub f6)) & 0xFFF. When D_800987B0[0] is 0: fAC
 * = 9, sub flags &= 0xFFFB and sub cnt++. */
void Stg_near_mode8_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->anim_id = 9;
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub f4, f56, sub f6). When fA7 < 0 and (s16) delta is 0: fAC =
 * Stg_near_stand_anim(f02), then fAC = sub f2 (overwriting it), sub flags |= 2 and f09 = f0D & 7. Always
 * f56 = (f56 + (s16) delta) & 0xFFF. */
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
 * Only when the record in D_800B5334 is record itself: f09 = 6 for f02 0x34, 7 for 0x11, 8 for 0x49,
 * else 4; then sub cnt = 0 and sub flags = (flags | 4) & 0xFFFD. */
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
 * Maps the low byte of value: 0, 0x39 and 0x50 give 0; 0x11 gives 1; 0x2A gives 9; 0x53 gives 8 |
 * (rand() & 1); anything else gives 8. */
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
 * Returns 0 when value is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 value) {
    switch (value) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St10_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When the low byte of mode is 1 returns the byte St10_near_walk_speeds[f02]; otherwise returns 0x40 for f02
 * 0x2A, 0x140 for f02 5, else 0x180. */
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
    return St10_near_walk_speeds[obj->f02];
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

extern u32 St10_watcher_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St10_watcher_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St10_dispatch_watcher(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St10_watcher_handlers[obj->f08])(obj);
}

extern u8 St10_watcher_reach_box[];
void Stg_watcher_frame_update(StgRec *arg0);
/* Set-up of the watcher kind (slot 0 of its kind table St10_watcher_handlers): mask 0x02 of f00, the model (Table_lookup_entry_stage), scale and colour
 * 0x4210, sub-record flags 2 and the home point at +0x354 set 0x100 ahead along f56 (Position_add_rotated_offset); f10 = St10_watcher_reach_box, mode 1, the
 * work fields cleared; then animation 0 and the first frame (Stg_watcher_frame_update, slot 1). Same family as st04's Stg_watcher_init
 * (relocation-masked match). */
void Stg_watcher_init(StgRec *obj) {
    StgSub348 *sub = (StgSub348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgPos32 fix;

    obj->f00 |= 2;
    if (obj->f03 != 0) {
        Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    } else {
        Table_lookup_entry_stage((u8 *)obj, 0);
    }
    obj->scale_xy = 0x2000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    sub->flags = 2;
    STG_SET_HALF_PAIR(sub->f4, sub->f6, 0, 0);
    STG_SET_HALF_PAIR(sub->f8, sub->home_heading, 0, 0);
    fix = ((StgMove *)obj)->fix;
    sub->pos = obj->pos;
    Position_add_rotated_offset((s16 *)&sub->pos, (s32 *)&fix, obj->f56, 0x100, 0, 0);
    obj->f6E = 0x80;
    obj->fB0 = 0x80;
    obj->fB2 = 0x80;
    obj->f10 = PS1_A(St10_watcher_reach_box);
    obj->f78 = 0;
    obj->vel_x = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    Stg_watcher_frame_update(obj);
}

s32 Stg_watcher_clear_player_selection(StgRec *arg0);
extern u32 St10_watcher_mode_handlers[];

/* Slot 1 of the watcher's kind table St10_watcher_handlers (after Stg_watcher_init), every frame: snapshots pos/fix/rot, sets colour 0x4210
 * and a rand() seed over sub.f2/sub.cnt, calls Stg_watcher_clear_player_selection on sub mask 0x0002, then the state handler St10_watcher_mode_handlers[f09] (0
 * Stg_watch_turn_to_home_facing, 1 Stg_watch_player_fidget); sub mask 0x0001 resets f09 (when below 2), state and f0B. Then the animation restart
 * or step, Shadow_queue_actor on f00 mask 0x02, Hit_queue_test on f00 mask 0x01. Same family as st04's copy (relocation-masked match). */
void Stg_watcher_frame_update(StgRec *obj) {
    StgSub *sub = &obj->sub; /* kept in a register for the last flags update: the original reaches it through this pointer */
    u8 animation;
    s32 mode;

    obj->prev_anim_id = *(u8 *)&obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt, rand());
    if (obj->sub.flags & 2) {
        Stg_watcher_clear_player_selection(obj);
    }
    PS1_FN(StgFn, St10_watcher_mode_handlers[obj->f09])(obj);
    if (obj->sub.flags & 1) {
        mode = obj->f09;
        /* nested tests on an s32 copy: the two-sided range test as one && folds to an unsigned compare */
        if (mode < 2) {
            if (mode >= 0) {
                obj->f09 = 0;
            }
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0); /* state and f0B cleared by one halfword store */
        sub->flags &= 0xFFFE;
    }
    animation = *(u8 *)&obj->anim_id;
    if (obj->prev_anim_id != animation) {
        Actor_anim_select_yaw_pose((u8 *)obj, animation, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if (obj->f00 & 1) {
        Hit_queue_test((u8 *)obj, 1, -1, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St10_defer_record_3C0_free_5068(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Runs for state 0 and 1 only. State 0: state++, fAC = 0, f64 = |Bearing_step_yaw(pos, f354, f56,
 * 0x800)| >> 3, sub f4 = 0x1E, then falls into the common part. For both: d = Bearing_step_yaw(pos,
 * f354, f56, f64), f56 = (f56 + d) & 0xFFF; when the low halfword of d is 0 sets mask 0x02 in the
 * sub flags and state++. */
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
        if (Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&obj->f354, obj->f56, 0x800) < 0) {
            turn = -Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&obj->f354, obj->f56, 0x800);
        } else {
            turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&obj->f354, obj->f56, 0x800);
        }
        obj->f64 = turn >> 3;
        *(s16 *)(grp + 4) = 0x1E; /* PS1-layout */
    }
    {
        s32 d = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)(grp + 0xC), obj->f56, obj->f64); /* PS1-layout */
        obj->f56 = (obj->f56 + d) & 0xFFF;
        if (((u32)d << 16) == 0) { /* the halfword turn result is zero */
            *(u16 *)grp |= 2;
            obj->state++;
        }
    }
}

/* Mode 1 of an object that watches the player (slot 1 of St10_watcher_mode_handlers): state 0 sets the turn step f64 to |angle to the player| / 8
 * and the sub-record timer +0x34C to 8 + (its halfword +0x34A & 0x3F); state 1 turns toward the player (Bearing_step_yaw) on animation 0 until the
 * timer runs out, then state 2 keeps turning on animation 8 until it ends (fA7 < 0) and goes back with a new timer.
 * In states 1 and 2 a zero first byte of Scene_work sets sub-record flag 0x01. */
void Stg_watch_player_fidget(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *player = (PL_WORK *)Player_work;
    SVECTOR *pos;
    s32 d;

    switch (rec->state) {
    case 0:
        pos = (SVECTOR *)&rec->pos;
        rec->state++;
        rec->anim_id = 0;
        /* |angle|: the call is repeated in each arm and the test, as the original does (a shared call compiles differently) */
        if (Bearing_step_yaw(pos, (SVECTOR *)&player->pos, rec->f56, 0x800) < 0) {
            d = -Bearing_step_yaw(pos, (SVECTOR *)&player->pos, rec->f56, 0x800);
        } else {
            d = Bearing_step_yaw(pos, (SVECTOR *)&player->pos, rec->f56, 0x800);
        }
        rec->f64 = (u32)d >> 3;
        sub->f4 = (STG_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0x3F) + 8; /* the halfword over f2 and cnt (lhu) */
        return;
    case 1:
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f64)) & 0xFFF;
        if (--sub->f4 < 0) {
            rec->anim_id = 8;
            rec->state++;
        }
        if (Scene_work.active == 0) {
            sub->flags |= 1;
        }
        return;
    case 2:
        rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&player->pos, rec->f56, rec->f64)) & 0xFFF;
        if (rec->fA7 < 0) {
            rec->anim_id = 0;
            rec->state--;
            sub->f4 = (STG_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0x3F) + 8;
        }
        if (Scene_work.active == 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Always returns 1. When the player's f184 holds record's address: f09 = 1, clears the halfword over
 * state and f0B, clears mask 0x0002 of the halfword at +0x348, f184 = 0; then for
 * Game_stage == STAGE_APPLE_MARKET calls Scene_start_transition(9) and sets SCENE_STATE_BYTE = 1, else Scene_start_transition(0x1D)
 * and SCENE_STATE_BYTE = 0. */
s32 Stg_watcher_clear_player_selection(StgRec *record) {
    StgRec *obj;

    obj = PS1_P(StgRec, ((PL_WORK *)Player_work)->f184);
    if (((PL_WORK *)Player_work)->f184 == PS1_A(record)) {
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* PS1-layout: the flags halfword at +0x348 read through a raw view, not obj->sub.flags: through the named field cc1 hoists the player's f184 store above it */
        *(u16 *)((u8 *)obj + 0x348) &= 0xFFFD;
        ((PL_WORK *)Player_work)->f184 = 0;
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

extern u32 St10_actor_slot_handlers[];

/* pos2/fix2/rot2 = pos/fix/rot, calls St10_actor_slot_handlers[f03](obj), and when f00 has mask 0x02 calls
 * Shadow_queue_actor(obj, 0xC, 0x200, 0).
 * Entry of the kind table St10_pool_20_kind_10_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *m = (StgMove *)obj;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, St10_actor_slot_handlers[obj->f03])(obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
}

extern u8 St10_talk_npc_collision_bounds[];

/* Init of a stage object (not known): f54/f58 = 0, f64 = 0x40, mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour 0x4210,
 * f78 = St10_talk_npc_collision_bounds; pos.y and the 16.16 f20 take the height Record_height_probe gives; f360 = 0xA, f44 = 0x80, f354.x = 0x80; the work fields (sub,
 * f350/f352, f362/f364, f6E, fB0, fB2, f10, f74, f46, f48, f09, f0C) are cleared. Same asm in st03, st0a, st0c and st10 (family F92).
 * Called by Stg_talk_npc_step (f08 0) and the overlay's other NPC states: the talking NPC's shared set-up (ground height, scale, colour, f78 row). */
void Stg_talk_npc_setup(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    s32 height;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(St10_talk_npc_collision_bounds);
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
