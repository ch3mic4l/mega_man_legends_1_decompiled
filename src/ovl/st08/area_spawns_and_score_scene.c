/* st08 (ST08.BIN): STAGE_UPTOWN, the game's save label "Uptown" (docs/stages.md). */
#include "common.h"
#include "nearobj.h"
#include "sndseq.h"
#include "stgqueue.h"
#include "gamehelpers.h"
#include "cdqueue.h"
#include "cornerrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"

#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "actorhelpers.h"
#include "ovl/stgrect.h"
#include "padstate.h"
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */

s32 Record_height_probe(u8 *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);

extern u16 Game_stage;

void Stg_leash_obj_hover(StgRec *);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work[];


void Stg_update_score_scene(void *record);

void Pool_defer_class60_free(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

extern u8 St08_pool_20_handler_rows[];
extern u8 St08_pool_40_handler_rows[];
extern u8 St08_pool_60_handlers[];
extern u8 St08_effect_kind_handlers[];
extern u8 St08_pool_C0_handlers[];
extern u8 St08_pool_E0_handlers[];
/* Stores the addresses of St08_pool_20_handler_rows, St08_pool_40_handler_rows, St08_pool_60_handlers, St08_effect_kind_handlers, St08_pool_C0_handlers and St08_pool_E0_handlers into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St08_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St08_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St08_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St08_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St08_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St08_pool_E0_handlers);
}

extern u32 St08_entry_backdrop_lists[], St08_entry_spawn_lists[], St08_entry_scratchpad50_words[], St08_entry_environment_indices[];
extern u8 St08_entry_environment_records[], St08_environment_blocks[];
extern s16 D_80112974[];
extern s8 D_800C1B62[];
extern s8 D_800C356D;
extern s8 D_800B55FE[];
extern u8 D_800B5320[], D_800B5321[];
void St08_setup_area_locks(void);

/* Draw set-up of the title entry D_800C1B61 selects (st08's copy of the family in the st0b..st1e overlays): the list Backdrop_load_layers gets from St08_entry_backdrop_lists, the entry's rectangle
 * (include/ovl/stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50. Entry 0 sets scene flag 0x31B, clears D_800B55FE and,
 * from scene D_800C1B62 = 5 on, hands Stage_idx_swap_node the slot Map_cell_tile makes of D_80112974 with the key 0x93300; entry 4 sets D_800B5321 to 1, D_800B5320 to 0 and D_800B55FE to -1; any other entry
 * clears the player's byte f44E. Then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step St08_setup_area_locks. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    Backdrop_load_layers(PS1_P(u32, St08_entry_backdrop_lists[D_800C1B61[0]]));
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
    case 0:
        Sce_flag_set(0x31B);
        PS1_RAM_REF(s8, D_800B55FE[0]) = 0;
        if (D_800C1B62[0] >= 5) {
            Stage_idx_swap_node(Map_cell_tile(D_80112974), 0x93300);
        }
        break;
    case 4:
        D_800B5321[0] = 1;
        D_800B5320[0] = 0;
        PS1_RAM_REF(s8, D_800B55FE[0]) = -1;
        break;
    default:
        pl->f44E = 0;
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St08_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St08_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment(&St08_environment_blocks[St08_entry_environment_indices[rec] * 8], &St08_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(0);
    St08_setup_area_locks();
}

void Sce_flag_clear(u32);
void Scene_clear_spawned_actor_tracking(void);
void Scene_update_paired_slot_flags(s32, s32, s32);
void Scene_apply_area_lock_rows(u8 *, u8 *);
s32 Sce_flag_test(u32 flag);
extern s32 D_800989FC;
extern s32 St08_scene_lock_slot_ids;
extern StgEnt8 St08_scene_lock_rows[];

/* The end of Stg_entry_setup, like st03's Stg_setup_area_locks: clears the spawned-actor tracking and scene flags 0x604/0x605, applies
 * the scene's lock row St08_scene_lock_rows[D_800C1B62] (Scene_apply_area_lock_rows) and, once flag 0x37 is set, unlocks slot 4, the museum door
 * (Scene_update_paired_slot_flags(4, 0, 0); docs in config/pc_play_museum_open.press). Clears D_800989FC. */
void St08_setup_area_locks(void) {
    Scene_clear_spawned_actor_tracking();
    Sce_flag_clear(0x604);
    Sce_flag_clear(0x605);
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St08_scene_lock_slot_ids), (u8 *)&St08_scene_lock_rows[D_800C1B62[0]]);
    if (Sce_flag_test(0x37U) != 0) {
        Scene_update_paired_slot_flags(4, 0, 0);
    }
    D_800989FC = 0;
}

extern u8 D_800989F8[];
extern u32 St08_area_handler_rows[];
extern u32 St08_area_handlers_flag_1FF_clear[];

/* The handlers of St08_area_handlers_flag_1FF_clear return 0 (the dispatcher drops it), so the table is called through a value-returning type. */
typedef s32 StgFnR(StgRec *);

/* Tests scene flag 0x1FF twice, in two separate ifs (so both handlers can run if the first one sets it). Scene flag 0x1FF clear: calls the handler St08_area_handlers_flag_1FF_clear[D_800C1B61[0]] with D_800989F8. Scene flag 0x1FF set: calls St08_area_handler_rows[D_800C1B62[0]][D_800C1B61[0]] with D_800989F8. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FFU) == 0) {
        PS1_FN(StgFnR, St08_area_handlers_flag_1FF_clear[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (Sce_flag_test(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, St08_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

/* Area 0 of the area table D_80112FC8: after one step it waits for scene flag 0x225 or 0x37, then unlocks slot 4, the museum door
 * (Scene_update_paired_slot_flags(4, 0, 0), as St08_setup_area_locks does on flag 0x37), and ends (f04 = 0xFF). */
void St08_unlock_museum_door_on_flag_225_or_37(StgRec *r) {
    s32 v;
    /* u8 kept: widening `next` to u32/s32 gives 5 differing lines (formlint) */
    u8 next;
    u8 f04 = r->f04;

    v = f04;
    if (v == 0) {
        next = f04 + 1;
    } else if (v == 1 && ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0))) {
        Scene_update_paired_slot_flags(4, 0, 0);
        next = 0xFF;
    } else {
        return;
    }
    r->f04 = next;
}

/* Area step with nothing to spawn: while f04 is 0, sets f04 to 0xFF, the done mark that the spawn-once
 * steps (St<unit>_spawn_list_set_FF_*) set after Scene_spawn_list. Area step table: D_80112FC8 slot 1. */
void Stg_area_step_mark_done(StgRec *r) {
    if (r->f04 == 0) {
        r->f04 = 0xFF;
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C3570;
extern s8 D_800C3571;

/* Writes a mode-2 stage request into the Stg_req record at Stage_request (collide_moji_hud.c layout): the given stage and entry, the
 * destination (x, y, z), angle 0, b19 = 0xA and b18 = 2. Stg_step_area_entry_requests calls it for Uptown entries 3 and 4 and for
 * stage 5 entry 0. */
void St08_set_stage_entry_request(s8 stage, s8 entry, s16 x, s16 y, u16 z) {
    D_800C356C = 2;
    Stage_request_stage = stage;
    Stage_request_entry = entry;
    D_800C3560 = x;
    D_800C3562 = y;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xA;
    D_800C3570 = 2;
    D_800C3564 = z;
}

extern u32 D_80098A58;
extern s8 D_800C1B88;
extern u8 St08_entry_request_spawn_list[];
void Scene_spawn_list(void *);

/* Spawns the area's actor list on entry. Then routes the three scene flags into
 * stage-entry requests while the message gate is clear, and mirrors the player's
 * mask 2 at f16B into scene flag 0x607. */
void Stg_step_area_entry_requests(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->f04) {
    case 0:
        Scene_spawn_list(St08_entry_request_spawn_list);
        controller->f04 = controller->f04 + 1;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            if (Sce_flag_test(0x604) != 0) {
                St08_set_stage_entry_request(8, 3, 0, 0, 0);
            } else if (Sce_flag_test(0x605) != 0) {
                St08_set_stage_entry_request(8, 4, 0, 0, 0);
            } else if (Sce_flag_test(0x606) != 0) {
                D_800C1B88 = 0;
                Sce_flag_set(0x200);
                St08_set_stage_entry_request(5, 0, 0x426, -1, 0x239F);
            }
            Sce_flag_clear(0x604);
            Sce_flag_clear(0x605);
        }
        if (player->f16B & 2) {
            Sce_flag_set(0x607);
        } else {
            Sce_flag_clear(0x607);
        }
        break;
    }
}

extern u8 St08_entry_transition_rows[];

/* Area 3 of the st08 area tables from D_80112FC8 on. Walks the request rows of St08_entry_transition_rows (flag halfword, transition byte; 0xFFFF
 * ends) and starts the transition of the first row whose scene flag is set (Scene_start_transition). With none set it starts transition 0x51
 * once (record byte 4). The twin St08_step_entry_requests_or_spawn_kind_33 spawns a kind-0x33 object instead. */
void St08_step_entry_requests_or_transition_51(StgRec *r) {
    StgRec *p = r;
    u8 *e; /* PS1-layout: request-row provenance remains unproven by subreclint. */
    u16 id; /* narrow: widening it to u32/s32 changes 3 lines and shrinks the function from 172 to 168 bytes */

    e = St08_entry_transition_rows;
    id = *(u16 *)e;
    if (id != 0xFFFF) {
        do {
            if (Sce_flag_test(id) != 0) {
                Scene_start_transition(e[2]);
                return;
            }
            e += 4;
            id = *(u16 *)e;
        } while (id != 0xFFFF);
    }
    if (p->f04 == 0) {
        Scene_start_transition(0x51);
        p->f04 = 0xFF;
    }
}

u8 *Pool_take_classE0_object(void);

/* Use the first enabled entry request, if any. Otherwise try the
 * class-E0 pool once and initialize a kind-0x33 record when a
 * slot is available. The original narrow flag load is retained. */
void St08_step_entry_requests_or_spawn_kind_33(StgRec *entry) {
    StgRec *entry_bytes = entry;
    u8 *row; /* PS1-layout: request-row provenance remains unproven by subreclint. */
    u16 flag_id; /* narrow, as in St08_step_entry_requests_or_transition_51 */
    StgRec *actor;

    row = St08_entry_transition_rows;
    flag_id = *(u16 *)row;
    if (flag_id != 0xFFFF) {
        do {
            if (Sce_flag_test(flag_id) != 0) {
                Scene_start_transition(row[2]);
                return;
            }
            row += 4;
            flag_id = *(u16 *)row;
        } while (flag_id != 0xFFFF);
    }
    if (entry_bytes->f04 == 0) {
        actor = (StgRec *)Pool_take_classE0_object();
        if (actor != NULL) {
            actor->f00 = 1;
            actor->f02 = 0x33;
        }
        entry_bytes->f04 = 0xFF;
    }
}

extern u8 St08_area_5_spawn_list[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St08_area_5_spawn_list with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St08_spawn_list_set_FF_2FC8_5(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St08_area_5_spawn_list);
        obj->f04 = 0xFF;
    }
}

void Scene_release_spawned_actor(s32 slot_index);
extern u8 St08_slot_4_unlock_spawn_list[];

/* State byte f04. 0: Scene_spawn_list(St08_slot_4_unlock_spawn_list); when scene flag 0x37 is set it calls Scene_release_spawned_actor(2) and Scene_release_spawned_actor(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls Scene_update_paired_slot_flags(4, 0, 0) and sets f04 = 0xFF. */
void St08_spawn_list_and_clear_slot_4_flags_2FE0(StgRec *r) {
    switch (r->f04) {
    case 0:
        Scene_spawn_list(St08_slot_4_unlock_spawn_list);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(2);
            Scene_release_spawned_actor(3);
        }
        r->f04 = r->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            Scene_update_paired_slot_flags(4, 0, 0);
            r->f04 = 0xFF;
        }
        break;
    }
}

extern u8 St08_area_1_spawn_list[];

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St08_area_1_spawn_list with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St08_spawn_list_set_FF_2FE0_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St08_area_1_spawn_list);
        obj->f04 = 0xFF;
    }
}

/* State byte f04. 0: Scene_spawn_list(St08_slot_4_unlock_spawn_list); when scene flag 0x37 is set it calls Scene_release_spawned_actor(2) and Scene_release_spawned_actor(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls Scene_update_paired_slot_flags(4, 0, 0) and sets f04 = 0xFF. */
void St08_spawn_list_and_clear_slot_4_flags_2FF8(StgRec *r) {
    switch (r->f04) {
    case 0:
        Scene_spawn_list(St08_slot_4_unlock_spawn_list);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(2);
            Scene_release_spawned_actor(3);
        }
        r->f04 = r->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            Scene_update_paired_slot_flags(4, 0, 0);
            r->f04 = 0xFF;
        }
        break;
    }
}

/* When f04 is 0 it calls Scene_spawn_list(St08_area_1_spawn_list) and sets f04 = 0xFF. */
void St08_spawn_list_set_FF_2FF8_1(StgRec *r) {
    if (r->f04 == 0) {
        Scene_spawn_list(St08_area_1_spawn_list);
        r->f04 = 0xFF;
    }
}

/* State byte f04. 0: Scene_spawn_list(St08_slot_4_unlock_spawn_list); when scene flag 0x37 is set it calls Scene_release_spawned_actor(2) and Scene_release_spawned_actor(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls Scene_update_paired_slot_flags(4, 0, 0) and sets f04 = 0xFF. */
void St08_spawn_list_and_clear_slot_4_flags_3010(StgRec *r) {
    switch (r->f04) {
    case 0:
        Scene_spawn_list(St08_slot_4_unlock_spawn_list);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(2);
            Scene_release_spawned_actor(3);
        }
        r->f04 = r->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            Scene_update_paired_slot_flags(4, 0, 0);
            r->f04 = 0xFF;
        }
        break;
    }
}

/* When f04 is 0 it calls Scene_spawn_list(St08_area_1_spawn_list) and sets f04 = 0xFF. */
void St08_spawn_list_set_FF_3010_1(StgRec *r) {
    if (r->f04 == 0) {
        Scene_spawn_list(St08_area_1_spawn_list);
        r->f04 = 0xFF;
    }
}

/* State byte f04. 0: Scene_spawn_list(St08_slot_4_unlock_spawn_list); when scene flag 0x37 is set it calls Scene_release_spawned_actor(2) and Scene_release_spawned_actor(3); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls Scene_update_paired_slot_flags(4, 0, 0) and sets f04 = 0xFF. */
void St08_spawn_list_and_clear_slot_4_flags_3028(StgRec *r) {
    switch (r->f04) {
    case 0:
        Scene_spawn_list(St08_slot_4_unlock_spawn_list);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(2);
            Scene_release_spawned_actor(3);
        }
        r->f04 = r->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            Scene_update_paired_slot_flags(4, 0, 0);
            r->f04 = 0xFF;
        }
        break;
    }
}

/* When f04 is 0 it calls Scene_spawn_list(St08_area_1_spawn_list) and sets f04 = 0xFF. */
void St08_spawn_list_set_FF_3028_1(StgRec *r) {
    if (r->f04 == 0) {
        Scene_spawn_list(St08_area_1_spawn_list);
        r->f04 = 0xFF;
    }
}

extern u8 St08_lock_4_spawn_list_ab[];

/* Slot 0 of the area handler table D_80113040; _b (D_80113058) and _c (D_80113070, list St08_lock_4_spawn_list_c) are the same function. */
/* State byte f04. 0: Scene_spawn_list(St08_lock_4_spawn_list_ab); when scene flag 0x37 is set it calls Scene_release_spawned_actor(5) and Scene_release_spawned_actor(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls Scene_update_paired_slot_flags(4, 0, 0) and sets f04 = 0xFF. */
void St08_spawn_area_list_then_clear_lock_4_a(StgRec *r) {
    u32 v;
    u32 next;

    v = r->f04;
    switch (v) {
    case 0:
        Scene_spawn_list(St08_lock_4_spawn_list_ab);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(5);
            Scene_release_spawned_actor(6);
        }
        next = r->f04 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x225U) == 0 && Sce_flag_test(0x37U) == 0) {
            return;
        }
        Scene_update_paired_slot_flags(4, 0, 0);
        next = 0xFF;
        break;
    default:
        return;
    }
    r->f04 = next;
}

/* Slot 0 of the area handler table D_80113058; the same function as St08_spawn_area_list_then_clear_lock_4_a and _c. */
/* State byte f04. 0: Scene_spawn_list(St08_lock_4_spawn_list_ab); when scene flag 0x37 is set it calls Scene_release_spawned_actor(5) and Scene_release_spawned_actor(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls Scene_update_paired_slot_flags(4, 0, 0) and sets f04 = 0xFF. */
void St08_spawn_area_list_then_clear_lock_4_b(StgRec *r) {
    u32 v;
    u32 next;

    v = r->f04;
    switch (v) {
    case 0:
        Scene_spawn_list(St08_lock_4_spawn_list_ab);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(5);
            Scene_release_spawned_actor(6);
        }
        next = r->f04 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x225U) == 0 && Sce_flag_test(0x37U) == 0) {
            return;
        }
        Scene_update_paired_slot_flags(4, 0, 0);
        next = 0xFF;
        break;
    default:
        return;
    }
    r->f04 = next;
}

extern u8 St08_lock_4_spawn_list_c[];
/* Slot 0 of the area handler table D_80113070; the same function as St08_spawn_area_list_then_clear_lock_4_a and _b. */
/* State byte f04. 0: Scene_spawn_list(St08_lock_4_spawn_list_c); when scene flag 0x37 is set it calls Scene_release_spawned_actor(5) and Scene_release_spawned_actor(6); f04 = 1. 1: when scene flag 0x225 or 0x37 is set it calls Scene_update_paired_slot_flags(4, 0, 0) and sets f04 = 0xFF. */
void St08_spawn_area_list_then_clear_lock_4_c(StgRec *r) {
    u32 v;
    u32 next;

    v = r->f04;
    switch (v) {
    case 0:
        Scene_spawn_list(St08_lock_4_spawn_list_c);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(5);
            Scene_release_spawned_actor(6);
        }
        next = r->f04 + 1;
        break;
    case 1:
        if (Sce_flag_test(0x225U) == 0 && Sce_flag_test(0x37U) == 0) {
            return;
        }
        Scene_update_paired_slot_flags(4, 0, 0);
        next = 0xFF;
        break;
    default:
        return;
    }
    r->f04 = next;
}

void Stg_bind_window_node_to_tile(void);
extern u8 St08_window_spawn_list_a[];

/* Area 0 of the area table D_80113088, state byte f04. Step 0: Stg_bind_window_node_to_tile(), spawns the list St08_window_spawn_list_a and, with scene flag
 * 0x37 set, releases spawned actors 5 and 6; f04 = 1. Step 1: once flag 0x225 or 0x37 is set, unlocks slot 4, the museum door
 * (Scene_update_paired_slot_flags(4, 0, 0), as St08_unlock_museum_door_on_flag_225_or_37), and ends (f04 = 0xFF). */
void St08_area_spawn_then_unlock_museum_door_a(StgRec *r) {
    u32 v;

    v = r->f04;
    switch (v) {
    case 0:
        Stg_bind_window_node_to_tile();
        Scene_spawn_list(&St08_window_spawn_list_a);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(5);
            Scene_release_spawned_actor(6);
        }
        r->f04 = r->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            Scene_update_paired_slot_flags(4, 0, 0);
            r->f04 = 0xFF;
        }
        break;
    }
}

extern u8 St08_window_spawn_list_b[];
/* Area 0 of the area table D_801130A0, state byte f04. Step 0: Stg_bind_window_node_to_tile(), spawns the list St08_window_spawn_list_b and, with scene flag
 * 0x37 set, releases spawned actors 5 and 6; f04 = 1. Step 1: once flag 0x225 or 0x37 is set, unlocks slot 4, the museum door
 * (Scene_update_paired_slot_flags(4, 0, 0), as St08_unlock_museum_door_on_flag_225_or_37), and ends (f04 = 0xFF). */
void St08_area_spawn_then_unlock_museum_door_b(StgRec *r) {
    u32 v;

    v = r->f04;
    switch (v) {
    case 0:
        Stg_bind_window_node_to_tile();
        Scene_spawn_list(&St08_window_spawn_list_b);
        if (Sce_flag_test(0x37U) != 0) {
            Scene_release_spawned_actor(5);
            Scene_release_spawned_actor(6);
        }
        r->f04 = r->f04 + 1;
        return;
    case 1:
        if ((Sce_flag_test(0x225U) != 0) || (Sce_flag_test(0x37U) != 0)) {
            Scene_update_paired_slot_flags(4, 0, 0);
            r->f04 = 0xFF;
        }
        break;
    }
}


/* Area 0 of the flag table St08_area_handlers_flag_1FF_clear (Stg_area_handler_run), the Stg_flag_1FF_set variant of this area: on its first step,
 * with scene flag 0x22E set and 0x22F clear, it sets 0x22F. It always sets 0x1FF and returns 0. */
s32 St08_flag_1FF_set_with_flag_22F(StgRec *r) {
    if ((r->f04 == 0) && (Sce_flag_test(0x22E) != 0) && (Sce_flag_test(0x22F) == 0)) {
        Sce_flag_set(0x22F);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

extern u8 St08_area_1_spawn_flags_22E_22F;
extern u8 St08_area_1_spawn_flag_55;
u8 *Scene_spawn_preserving_slot(u8 *);

/* Area 1 of the flag table St08_area_handlers_flag_1FF_clear, a Stg_flag_1FF_set variant. On its first step: before scene 8 it clears flag 0x22D; with
 * 0x22D set and 0x22E clear it starts transition 0x55; it spawns St08_area_1_spawn_flags_22E_22F (0x22E and 0x22F set) and St08_area_1_spawn_flag_55 (0x55 set,
 * 0x233 clear) through Scene_spawn_preserving_slot, and sets flag 0x7E6. It always sets 0x1FF and returns 0. */
s32 St08_flag_1FF_set_with_flag_7E6(StgRec *r) {
    if (r->f04 == 0) {
        if (D_800C1B62[0] < 8) {
            Sce_flag_clear(0x22DU);
        }
        if ((Sce_flag_test(0x22DU) != 0) && (Sce_flag_test(0x22EU) == 0)) {
            Scene_start_transition(0x55);
        }
        if ((Sce_flag_test(0x22EU) != 0) && (Sce_flag_test(0x22FU) != 0)) {
            Scene_spawn_preserving_slot(&PS1_RAM_REF(u8, St08_area_1_spawn_flags_22E_22F));
        }
        if ((Sce_flag_test(0x55U) != 0) && (Sce_flag_test(0x233U) == 0)) {
            Scene_spawn_preserving_slot(&PS1_RAM_REF(u8, St08_area_1_spawn_flag_55));
        }
        Sce_flag_set(0x7E6U);
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

void Scene_add_fade_step(s32);
extern u8 St08_area_5_spawn_flag_234_clear[];
extern u8 St08_area_5_spawn_flag_234_set[];
extern u8 St08_area_5_spawn_pair[];

/* Area 5 of the flag table St08_area_handlers_flag_1FF_clear, a Stg_flag_1FF_set variant: on its first step with scene flag 0x233 set it spawns
 * St08_area_5_spawn_flag_234_clear and calls Scene_add_fade_step(0xB) (flag 0x234 clear) or spawns St08_area_5_spawn_flag_234_set (0x234 set), then the two records at
 * St08_area_5_spawn_pair (Scene_spawn_preserving_slot). It always sets 0x1FF and returns 0. */
s32 St08_flag_1FF_set_with_flag_233_spawns(StgRec *r) {
    if ((r->f04 == 0) && (Sce_flag_test(0x233U) != 0)) {
        if (Sce_flag_test(0x234U) == 0) {
            Scene_spawn_preserving_slot(St08_area_5_spawn_flag_234_clear);
            Scene_add_fade_step(0xB);
        } else {
            Scene_spawn_preserving_slot(St08_area_5_spawn_flag_234_set);
        }
        Scene_spawn_preserving_slot(St08_area_5_spawn_pair);
        Scene_spawn_preserving_slot(St08_area_5_spawn_pair + 0x14);
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (Sce_flag_set), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(StgRec *r) {
    Sce_flag_set(0x1FF);
    return 0;
}

s32 Stage_idx_swap_node(s32 slot, s32 key);
s32 Map_cell_tile(s16 *point);
extern StgPos D_80100004;

/* Copies D_80100004 to a local StgPos and calls Stage_idx_swap_node(Map_cell_tile(&pos), PS1_STAGE_WINDOW). */
void Stg_bind_window_node_to_tile(void) {
    StgPos tmp = D_80100004;

    Stage_idx_swap_node(Map_cell_tile((s16 *)&tmp), (s32)PS1_STAGE_WINDOW);
}

extern s8 Player_work_kind;
extern s8 D_800B55F8;
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 D_800B5206[];
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 Player_work_saved_pos;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;

/* Places the player (Player_work) at a pose: its kind byte Player_work_kind = 3 and f09 D_800B51B9 = 1, the point x, y, z
 * into the saved position halfwords Player_work_saved_pos/EA/EC and, shifted left 16, the fixed position Player_work_saved_fix/DC/E0,
 * the heading into D_800B55F2; Player_work_saved_rot/F4/F8 cleared and mask 0x10 set in D_800B526D. Caller:
 * Stg_spawn_score_scene_objects (0, -1, -0xE0, heading 0x800). Copy: St08_place_player_at_saved_pose_b. */
void St08_place_player_at_saved_pose(s32 x, s32 y, s32 z, s32 heading) {
    Player_work_kind = 3;
    D_800B51B9 = 1;
    Player_work_saved_pos = x;
    D_800B55EA = y;
    D_800B55EC = z;
    Player_work_saved_fix = (u32)x << 0x10;
    D_800B55DC = (u32)y << 0x10;
    D_800B55E0 = (u32)z << 0x10;
    Player_work_saved_rot = 0;
    D_800B55F2 = heading;
    D_800B55F4 = 0;
    D_800B55F8 = 0;
    D_800B526D |= 0x10;
}

/* Inserts a score into the three-row ranking at ranks (D_800C1C24: 0x10-byte rows, a u32 score and four u16). The first row whose
 * score is <= score and the rows after it move down one (the last drops), the score goes into that row and its rank 0..2 is
 * returned; 3 when the score is below all three. Stg_update_score_scene state 7 calls it at the end of a round. */
s32 St08_insert_score_rank(u8 *ranks, u32 score) {
    s32 i;
    u8 *row;
    u8 *dst;
    u16 *src;
    u16 *out;
    s32 j;
    s32 lim; /* signed compare of the addresses (slt), as the original */

    /* PS1-layout: three 0x10-byte records (u32 score, four u16), shifted down to insert score */
    i = 0;
    row = ranks;
    do {
        if (score >= *(u32 *)row) {
            if (i < 2) {
                dst = ranks + 0x20; /* PS1-layout: row 2 of the ranking */
                lim = i * 0x10 + (s32)PS1_A(ranks);
                do {
                    j = 0;
                    src = (u16 *)(dst - 0x10);
                    out = (u16 *)dst;
                    *(u32 *)out = *(u32 *)src;
                    do {
                        out[2] = src[2];
                        src++;
                        out++;
                        j++;
                    } while (j < 4);
                    dst -= 0x10;
                } while (lim < (s32)PS1_A(dst));
            }
            *(u32 *)row = score;
            /* the original returns a u8 index: dropping the mask changes 1 line (the andi) */
            return i & 0xFF;
        }
        i++;
        row += 0x10;
    } while (i < 3);
    return 3;
}

/* Writes a mode-1 stage request into the Stg_req record at Stage_request: stage 8 (Uptown), entry 2, the given destination and
 * heading, b19 = 0xA and b18 = 2. The score scene (Stg_update_score_scene state 13) calls it to hand the player back. */
void St08_set_uptown_entry_request(s16 x, s16 y, s16 z, s16 heading) {
    D_800C356C = 1;
    Stage_request_stage = 8;
    Stage_request_entry = 2;
    D_800C3560 = x;
    D_800C3562 = y;
    D_800C3564 = z;
    D_800C356A = heading;
    D_800C356D = 0;
    D_800C3571 = 0xA;
    D_800C3570 = 2;
}

typedef struct {
    u8 flag; /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 kind; /* 0x02 */
    u8 f3;   /* 0x03 */
    u8 pad4[0x4];
    u8 mode; /* 0x08 */
} St08Obj;

extern s32 D_800C4C54[];
extern PadState Pad_state_port1; /* the first pad record (game.c declares it as an incomplete u8 array) */

u8 *Pool_take_class20_actor(void);

/* Runs the score round until frame 900, spawning a type-8 object on frames 300 and 600.
 * Applies the round's pad mask and disables movement beyond the horizontal limits. */
void Stg_step_score_round(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;
    St08Obj *slot;
    s32 frames;

    frames = (s32)((u32)D_800C4C54[0] + 1u);
    D_800C4C54[0] = frames;
    if (frames >= 0x384) {
        controller->f04 = 6;
        return;
    }
    if (frames == (frames / 300) * 300) {
        slot = (St08Obj *)Pool_take_class20_actor();
        if (slot != NULL) {
            slot->flag = 1;
            slot->kind = 8;
            slot->mode = 2;
        }
    }
    /* the four player masks are reread per use, as the asm loads them: a cached local is 384 B, not 404 */
    Pad_state_port1.edge.e.pressed &= player->btn_side_left | player->btn_side_right | (player->btn_normal_attack | player->btn_special_attack) | 9;
    Pad_state_port1.now &= player->btn_modifier | (player->btn_side_left | player->btn_side_right | (player->btn_normal_attack | player->btn_special_attack)) | 9;
    if (Player_work_pos[0] < -0xC8) {
        Pad_state_port1.now &= ~player->btn_side_left;
        Pad_state_port1.edge.e.pressed &= ~player->btn_side_left;
    }
    if (Player_work_pos[0] >= 0xC9) {
        Pad_state_port1.now &= ~player->btn_side_right;
        Pad_state_port1.edge.e.pressed &= ~player->btn_side_right;
    }
}

u8 *Pool_take_class60_actor(void);
void St08_place_player_at_saved_pose(s32, s32, s32, s32);

/* Sets up the scene objects on entry and restart: two indexed type-8 objects and
 * one each of types 0x21 and 0x1F. Finishes with the same scene setup call on either path. */
void Stg_spawn_score_scene_objects(void) {
    s32 index;
    St08Obj *round_object;
    St08Obj *scene_object;
    St08Obj *aux_object;

    for (index = 0; index < 2; index++) {
        round_object = (St08Obj *)Pool_take_class20_actor();
        if (round_object != NULL) {
            round_object->flag = 1;
            round_object->kind = 8;
            round_object->f3 = index;
        }
    }
    scene_object = (St08Obj *)Pool_take_class60_actor();
    if (scene_object != NULL) {
        scene_object->flag = 1;
        scene_object->kind = 0x21;
    }
    aux_object = (St08Obj *)Pool_take_classE0_object();
    if (aux_object != NULL) {
        aux_object->flag = 1;
        aux_object->kind = 0x1F;
        aux_object->f3 = 1;
    }
    St08_place_player_at_saved_pose(0, -1, -0xE0, 0x800);
}

void Moji_set_price(s32 value);
extern s32 D_800C1C30;
extern u8 D_800C4C52[];
extern s32 St08_round_prices[];
extern s32 St08_score_price_base;
extern u8 St08_score_price_reference;

/* Sets the number the next score-scene message prints (Moji_set_price -> Moji_current_price), like st05's St05_set_message_value_by_count:
 * by the round counter D_800C1C30, from the table St08_round_prices, or once it reaches 3 St08_score_price_base plus twice the square of the
 * score D_800C4C52 above St08_score_price_reference. Called from Stg_update_score_scene state 7, which passes its record (not read here). */
void St08_set_message_value_by_count(StgRec *controller) {
    s32 excess;
    s32 value;

    if (D_800C1C30 == 3) {
        s32 excess_sq;
        excess = D_800C4C52[0] - St08_score_price_reference;
        excess_sq = excess * excess;
        Moji_set_price(St08_score_price_base + excess_sq * 2);
    } else {
        value = St08_round_prices[D_800C1C30 * 2];
        Moji_set_price(value);
    }
}

void Camera_init_scene_motion(s32, s32, s32);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *actor);
s32 Actor_end_check(u8 *);
extern s16 Fade_timer;
extern u8 D_800A395C;
extern u8 Camera_eye_object[], St08_round_score_thresholds[];
/* The score ranking in Game_work (+0x114): three 0x10-byte rows. St08_insert_score_rank attests the layout: it moves each row's
 * score and four halfwords and leaves the row's last word. The first row's last word is the round counter, the word the file's
 * other functions reach as D_800C1C30. */
typedef struct { u32 score; u16 f4[4]; s32 round; } St08RankRow;
PS1_LAYOUT(St08RankRow, 0x10);
extern St08RankRow D_800C1C24[];
extern u8 D_80098788, St08_score_rank;
extern s8 D_800C1B93, D_800B55FB;
extern s16 D_800AD146;
extern s32 D_800C4C58;
void Moji_set_timer_value(s32);
void Moji_set_number_value(s32);
typedef struct {
    u8 pad0[0x10];
    u32 f10, f14, f18;
    u8 pad1C[0x24];
    u32 f40, f44, f48;
} St08SceneMotion;
PS1_LAYOUT(St08SceneMotion, 0x4C);
/* Byte-identical since m7-fablepass7 (140 differing lines before): the player record named at each use, state 7 testing the flag first
 * with the two plain-message cases as labels, the phase byte and the round counter through pointers, and the rank table reached from
 * the round counter's address. That last needs the St08RankRow view of the word the file's other functions reach as D_800C1C30
 * (St08_set_message_value_by_count matches only with the scalar): the symbol-view device, promoted by m7-fp7symview1 on the user's
 * ruling FP7-Q1 (b), docs/hard/hard-m7-fablepass7.md. Functest src/pc/functest/st08_Stg_update_score_scene.c. */
/* Run the score scene through motion, messages, ranking and reward states.
 * Read the player and scene gates, update motion and stage state, and call
 * the score display helpers every frame, including while waiting. */
/* FAKEMATCH(symbol-view, addr-across-call): D_800C1C30 reached as D_800C1C24[0].round (ruling FP7-Q1 2026-12-02); the addresses of that word (`round`, state 7) and of the phase byte (`phase`, state 14) are held across calls (refused 2026-11-09) */
void Stg_update_score_scene(void *record) {
    StgRec *controller = (StgRec *)record;
    St08SceneMotion *motion = (St08SceneMotion *)Camera_eye_object;
    switch (controller->f04) {
    case 0:
        if (Actor_end_check(Player_work)) {
            Sound_request_mix_fade(0x10); Stg_spawn_score_scene_objects();
            D_800C1B93 = 2; Actor_pad_masks_load((CornerRec *)Player_work, 0);
            D_800B55FB = 1; Camera_init_scene_motion(0, 0, 0);
            motion->f14 = (u32)-0x01000000; motion->f18 = 0x04900000;
            PC_HOOK(interp_event, 33);
            motion->f40 = 0x08000000; motion->f44 = 0x00700000;
            motion->f10 = 0; motion->f48 = 0x02000000;
            controller->f04 = 1;
        }
        break;
    case 1:
        if (Fade_timer == 0 && D_80098788 == 0) {
            Sound_queue_command(0x19, 1, 0); controller->f04 = 2;
        }
        break;
    case 2:
        if (controller->f05 == 0) {
            motion->f18 += 0xFFEE0000u;
            if ((s32)motion->f18 <= -0x020E0000) {
                motion->f18 = (u32)-0x020E0000; ++controller->f05;
            }
        } else {
            motion->f40 += 0xFFD30000u;
            if ((s32)motion->f40 <= 0) {
                motion->f40 = 0; Moji_start_stage_message(0, 0);
                controller->f04 = 3; controller->f05 = 0;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Sound_request_mix_fade(0x10); Moji_start_stage_message(0, (u32)D_800C1C24[0].round + 9);
            controller->f04 = 4;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
            Sound_queue_command_at(0x163, &((PL_WORK *)Player_work)->pos); D_800AD146 = 0x1E;
            Cd_enqueue_4_id(0x2001000F); D_800C4C52[0] = 0;
            D_800C4C58 = 0; D_800C4C54[0] = 0; Actor_work_clear(Player_work);
            Moji_start_stage_message(2, 0x1A); Moji_start_stage_message(1, 0x23);
            Moji_start_stage_message(3, (u32)D_800C1C24[0].round + 0x2D); controller->f04 = 5;
        }
        break;
    case 5: Stg_step_score_round(controller); break;
    case 6:
        if (Actor_end_check(Player_work)) {
            Sound_queue_command_at(0x163, &((PL_WORK *)Player_work)->pos); Sound_request_mix_fade(0x40);
            Moji_stop_slot(2); Moji_stop_slot(3); Moji_stop_slot(1);
            Moji_start_stage_message(0, 0x1F); controller->f04 = 7;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000) && D_80098788 == 0) {
            s32 *round = &D_800C1C24[0].round;
            if (D_800C4C52[0] < St08_round_score_thresholds[*round * 8]) {
                Sound_queue_command(0x1A, 1, 0); Moji_start_stage_message(0, 3); St08_score_rank = 0xFF;
            } else {
                St08_score_rank = St08_insert_score_rank((u8 *)D_800C1C24, D_800C4C52[0]);
                Scene_add_fade_step(7);
                if (Sce_flag_test(0x314) == 0) {
                    if (St08_score_rank == 0) {
                        if (*round != 3) goto first_plain;
                        Moji_set_call_index(100); Moji_start_stage_message(0, 7); Sce_flag_set(0x314);
                        Sound_queue_command(0x1C, 1, 0); Sound_queue_command_at(0x164, &((PL_WORK *)Player_work)->pos);
                    } else {
                        if (*round != 3) goto other_plain;
                        Moji_set_call_index(100); Sce_flag_set(0x314); Moji_start_stage_message(0, 5);
                        Sound_queue_command(0x1B, 1, 0);
                    }
                } else if (St08_score_rank == 0) {
                first_plain:
                    St08_set_message_value_by_count(controller); Moji_start_stage_message(0, 6);
                    Sound_queue_command(0x1C, 1, 0); Sound_queue_command_at(0x164, &((PL_WORK *)Player_work)->pos);
                } else {
                other_plain:
                    St08_set_message_value_by_count(controller); Moji_start_stage_message(0, 4);
                    Sound_queue_command(0x1B, 1, 0);
                }
                if ((u32)D_800C1C24[0].round < 3) ++D_800C1C24[0].round;
            }
            controller->f04 = 8;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            if (St08_score_rank < 3) {
                Moji_set_text_param(St08_score_rank + 9); Moji_start_stage_message(0, 0x1C);
            } else {
                Moji_start_stage_message(0, 0x1D);
            }
            controller->f04 = 9;
        }
        break;
    case 9:
        if (!(D_80098A58 & 0x08000000) && Sound_seq_slot_is_playing(0) == 0) {
            if ((u8)D_80098A58 == 0) { Fade_start_task(9); controller->f04 = 10; }
            else { Moji_start_stage_message(0, 8); controller->f04 = 13; }
        }
        break;
    case 10: if (Fade_timer == 0) controller->f04 = 11; break;
    case 11: Stg_spawn_score_scene_objects(); Fade_start_task(1); controller->f04 = 12; break;
    case 12: if (Fade_timer == 0) controller->f04 = 3; break;
    case 13:
        if (!(D_80098A58 & 0x08000000)) {
            St08_set_uptown_entry_request(-190, -65, 662, 0x800); controller->f04 = 14;
        }
        break;
    case 14:
        {
        s8 *phase = &D_800C356C;
        if (*phase == 2) {
            Sound_request_mix_fade(0xA0); D_800C1B93 = 0; *phase = (u8)*phase + 1;
            Actor_work_clear(Player_work); D_800A395C = 1; D_800B55FB = 0;
            Camera_reset_to_player(); D_800AD146 = 0x7F; Actor_pad_masks_load((CornerRec *)Player_work, Game_pad_mask_selection[0]);
            controller->f00 = 0;
        }
        }
        break;
    }
    Moji_set_timer_value(D_800C4C54[0]); Moji_set_number_value(D_800C4C52[0]);
}


/* One-call wrapper: Stg_update_score_scene(record). */
void St08_update_score_scene_1F84(void *record) {
    Stg_update_score_scene(record);
}

extern u32 St08_f04_handlers[];

/* Runs the handler of a stage record: calls the function that the table St08_f04_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St08_f04_handlers[obj->f04])(obj);
}

u8 *Scene_spawn_record(u8 *);
extern u32 D_800BC7F0;
extern u8 St08_scene_actor_spawn_record[];
extern u8 D_8011324C[];
extern u8 D_801132EC[];
void Scene_advance_script_record(void);

/* State byte f05. 0: Scene_spawn_record(St08_scene_actor_spawn_record) returns an object whose byte 6 has mask 0x20 cleared; Camera_init_scene_motion(0, 0, 0), D_800BC7F0 = address of D_8011324C, fA4 = address of D_801132EC, f05 = 1 and falls into case 1. 1: when Actor_end_check(player) is non-zero: player kind = 3, player f09 = 0, mask 2 cleared from player f00, f05 = f06 = f07 = 0, f04++ and Scene_advance_script_record(). */
void St08_step_scene_actor_setup(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *obj;

    switch (r->f05) {
    case 0:
        obj = (StgRec *)Scene_spawn_record(St08_scene_actor_spawn_record);
        obj->f06 &= 0xDF;
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(D_8011324C);
        ((StgHdlRec *)r)->script_record = PS1_A(D_801132EC);
        r->f05 = r->f05 + 1;
        /* fallthrough */
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f00 &= 0xFD;
            r->f05 = 0;
            r->f06 = 0;
            r->f07 = 0;
            r->f04 = r->f04 + 1;
            Scene_advance_script_record();
        }
        break;
    }
}

s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Fade_start_task(u32);

/* When f08 is not 0xFF it calls the handler fA4[1] with the record; when Scene_check_skip_request() is then non-zero: Fade_start_task(10), f05 = 0, f04 += 1. When f08 is 0xFF: f05 = 0, f04 += 2. Always ends with Camera_step_scene_script() and Scene_step_script_record(). */
void St08_step_scene_script_skippable(StgRec *r) {
    if (r->f08 != 0xFF) {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])(r);
        if (Scene_check_skip_request() != 0) {
            Fade_start_task(10);
            r->f05 = 0;
            r->f04 += 1;
        }
    } else {
        r->f05 = 0;
        r->f04 += 2;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* When f08 is not 0xFF it calls the handler fA4[1] with the record. When Fade_timer is 0 the byte at +4 is incremented. Ends with Camera_step_scene_script() and Scene_step_script_record(). */
void Stg_scene_run_until_fade_done(StgRec *h) {
    if (((StgHdlRec *)h)->first_selector != 0xFF) {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)h)->script_record)[1])(h);
    }
    if (Fade_timer == 0) {
        ((StgHdlRec *)h)->state = ((StgHdlRec *)h)->state + 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

void Fog_first_setup(void);

/* After the scene clears, resets the fog, player and camera, then requests
 * Uptown entry 1 at (-256, -1, 128). Sets story flag 0x22E and releases
 * the scene controller. */
void Stg_finish_uptown_reload_scene(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 state; /* to u32: 23 differing lines, 328 -> 308 B; to s32: 17 lines, 328 -> 324 B */

    state = scene->f05;
    switch (state) {
    case 0:
        scene->f05 = state + 1;
        break;
    case 1:
        if (Fade_timer == 0) {
            Fog_first_setup();
            Actor_work_clear((u8 *)player);
            D_800A395C = 1;
            Camera_reset_to_player();
            scene->f05 = scene->f05 + 1;
        }
        break;
    case 2:
        D_800C356C = 2; /* stored first (store order kept for the match): after D_800C3562 the li of 2 into a1 lands later than in the original */
        Stage_request_stage = 8;
        Stage_request_entry = 1;
        D_800C3560 = -0x100;
        D_800C3562 = -1;
        D_800C3564 = 0x80;
        D_800C356A = 0;
        D_800C356D = 0;
        *(u8 *)&D_800C3571 = 0xFF;
        D_800C3570 = 2;
        player->f00 |= 3;
        Sce_flag_set(0x22E);
        scene->f00 = 0;
        break;
    }
}

/* The first two rows in fade cue table D_801132EC share this empty callback. */
void St08_idle_fade_cue(StgRec *r) {}


/* State byte f06. 0: Fade_start_task(0xA), f06 = 1. 1: when Fade_timer is 0 it calls Scene_advance_script_record(). */
void St08_fade_and_advance_scene_script(StgRec *r) {
    u32 state;

    state = r->f06;
    switch (state) {
    case 0:
        Fade_start_task(0xA);
        r->f06 = r->f06 + 1;
        break;
    case 1:
        if (Fade_timer == 0) {
            Scene_advance_script_record();
        }
        break;
    }
}

extern s8 D_80118514;

/* Wait for the player to enter the painter scene.
 * Seed the scene camera from the player position and facing.
 * Clear the scene counters and advance to the painter sequence. */
void Stg_setup_painter_scene(StgRec *scene) {
    if (Actor_end_check(Player_work) != 0) {
        D_800B51B9 = 0x10;
        D_800B526D |= 0x10;
        Player_work_saved_rot = 0;
        D_800B55F4 = 0;
        D_800B51BA = 0;
        D_80118514 = 0;
        Player_work_saved_pos = *(u16 *)Player_work_pos;
        D_800B55EA = D_800B51C6[0];
        D_800B55EC = D_800B51C8[0];
        Player_work_saved_fix = (s32)((u32)*(u16 *)Player_work_pos << 16);
        D_800B55DC = (s32)((u32)(u16)D_800B51C6[0] << 16);
        D_800B55E0 = (s32)((u32)(u16)D_800B51C8[0] << 16);
        D_800B55F2 = D_800B5206[0];
        scene->f05 = 0;
        scene->f06 = 0;
        scene->f07 = 0;
        scene->f04 = scene->f04 + 1;
    }
}
