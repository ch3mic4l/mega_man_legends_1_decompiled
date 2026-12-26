/* st0d (ST0D.BIN): STAGE_BOAT_SHOP, the game's save label "Boat Shop" (docs/stages.md). */
#include "common.h"
#include "ovl/stage_request.h"
#include "cdqueue.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "ovl/stgrect.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
#include "cdqueue.h"
#include "stage_id.h"

void Scene_clear_spawned_actor_tracking(void);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St0d_scene_lock_slot_ids;
extern StgEnt8 St0d_area_lock_flag_rows[];

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;

void Pool_release_small_effect(u8 *rec);

void Pool_defer_class20_free(u8 *rec);

void Fade_start_task(u32);
s32 Sce_flag_test(u32 flag);
void Sce_flag_set(u32);
void Scene_spawn_list(void *);
void Sce_flag_select_in_group(u32);

extern u8 St0d_pool_20_handler_rows[];
extern u8 St0d_pool_40_handler_rows[];
extern u8 St0d_pool_60_handlers[];
extern u8 St0d_effect_kind_handlers[];
extern u8 St0d_pool_C0_handlers[];
extern u8 St0d_pool_E0_handlers[];
/* Stores the addresses of St0d_pool_20_handler_rows, St0d_pool_40_handler_rows, St0d_pool_60_handlers, St0d_effect_kind_handlers, St0d_pool_C0_handlers and
 * St0d_pool_E0_handlers into the scratchpad words at offsets 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St0d_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St0d_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St0d_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St0d_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St0d_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St0d_pool_E0_handlers);
}

void Stg_entry_finish_tracking_and_flags(void);
extern u32 St0d_entry_backdrop_lists[], St0d_entry_spawn_lists[], St0d_entry_scratchpad50_words[], St0d_entry_environment_indices[];
extern u8 St0d_entry_environment_records[], St0d_environment_blocks[];
extern s8 D_800B55FE[];
extern s8 D_800C1B61[];
extern s8 D_800C356D;
void Backdrop_load_layers(u32 *tab);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);

/* Draw set-up of the title entry D_800C1B61 selects (st0d's copy of the family in the st0f..st1e overlays; the form is the one in st1e:Stg_entry_setup without the x byte pointer): the entry's
 * rectangle (include/ovl/stgrect.h) goes to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, after Backdrop_load_layers on the entry's list;
 * D_800B55FE is set to 0; then the spawn list (Stage_spawn_entry_list), the block and record (Scene_apply_environment), Map_overlay_select_stage_row(0) (the scene word D_800989FC is cleared in place) and the controller's next step Stg_entry_finish_tracking_and_flags follow. */
/* FAKEMATCH(F354): the table word's address is taken early, before the 0x48 store, and read once after it (the F354 early pointer, refused 2026-11-03) */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;

    Backdrop_load_layers(PS1_P(u32, St0d_entry_backdrop_lists[D_800C1B61[0]]));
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
    extra = &St0d_entry_scratchpad50_words[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    Stage_spawn_entry_list(PS1_P(u8, St0d_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    Scene_apply_environment((u8 *)&St0d_environment_blocks[St0d_entry_environment_indices[entry] * 8], &St0d_entry_environment_records[entry * 40]);
    Map_overlay_select_stage_row(0);
    D_800989FC = 0;
    Stg_entry_finish_tracking_and_flags();
}

/* Calls Scene_clear_spawned_actor_tracking(), then Scene_apply_area_lock_rows(&St0d_scene_lock_slot_ids, &St0d_area_lock_flag_rows[D_800C1B62[0]]), then sets
 * D_800989FC to 0. */
void Stg_entry_finish_tracking_and_flags(void) {
    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows((u8 *)&PS1_RAM_REF(s32, St0d_scene_lock_slot_ids), (u8 *)&St0d_area_lock_flag_rows[D_800C1B62[0]]);
    D_800989FC = 0;
}

extern u32 St0d_area_handler_rows[];
extern u8 D_800989F8[];
/* Calls the function at PS1_P(u32, St0d_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61] with D_800989F8
 * as its argument.
 * The same function as st0e's Stg_area_row_handler_run (identical asm: tools/families.py). */
void Stg_area_row_handler_run(void) {
    PS1_FN(StgFn, PS1_P(u32, St0d_area_handler_rows[D_800C1B62[0]])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

extern u8 St0d_boat_shop_mode_0_spawn_list[];
void Stg_configure_boat_shop_tile(s32);

/* Slot 0 of the area handler table St0d_area2_entry_handlers (slot 0 of St0d_area3_entry_handlers is the copy St0d_spawn_area_list_and_boat_shop_mode_0_once_b, identical asm). */
/* When f04 is 0 - Scene_spawn_list(St0d_boat_shop_mode_0_spawn_list), Stg_configure_boat_shop_tile(0), f04 += 1. */
void St0d_spawn_area_list_and_boat_shop_mode_0_once_a(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0d_boat_shop_mode_0_spawn_list);
        Stg_configure_boat_shop_tile(0);
        rec->f04++;
    }
}

extern u8 St0d_flags_7E1_7E3_spawn_list[];

/* When f05 is 0 - Scene_spawn_list(&St0d_flags_7E1_7E3_spawn_list); then, as two independent tests, Sce_flag_set(0x7E1)
 * when Sce_flag_test(0x31) is 0 and Sce_flag_set(0x7E3) when Sce_flag_test(0x32) is 0; then f05
 * += 1. */
void St0d_spawn_list_and_set_flags_7E1_7E3_C30C(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(&St0d_flags_7E1_7E3_spawn_list);
        if (Sce_flag_test(0x31U) == 0) {
            Sce_flag_set(0x7E1U);
        }
        if (Sce_flag_test(0x32U) == 0) {
            Sce_flag_set(0x7E3U);
        }
        rec->f05 =  (rec->f05 + 1);
    }
}

/* Slot 0 of the area handler table St0d_area3_entry_handlers; the same function as St0d_spawn_area_list_and_boat_shop_mode_0_once_a. */
/* When f04 is 0 - Scene_spawn_list(St0d_boat_shop_mode_0_spawn_list), Stg_configure_boat_shop_tile(0), f04 += 1. */
void St0d_spawn_area_list_and_boat_shop_mode_0_once_b(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0d_boat_shop_mode_0_spawn_list);
        Stg_configure_boat_shop_tile(0);
        rec->f04++;
    }
}

/* When f05 is 0 - Scene_spawn_list(&St0d_flags_7E1_7E3_spawn_list); then, as two independent tests, Sce_flag_set(0x7E1)
 * when Sce_flag_test(0x31) is 0 and Sce_flag_set(0x7E3) when Sce_flag_test(0x32) is 0; then f05
 * += 1. */
void St0d_spawn_list_and_set_flags_7E1_7E3_C324(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(&St0d_flags_7E1_7E3_spawn_list);
        if (Sce_flag_test(0x31U) == 0) {
            Sce_flag_set(0x7E1U);
        }
        if (Sce_flag_test(0x32U) == 0) {
            Sce_flag_set(0x7E3U);
        }
        rec->f05 =  (rec->f05 + 1);
    }
}

void Sce_flag_clear(u32 id);
void St0d_set_stage_entry_request(s8, s8);
extern s32 St0d_flag_606_spawn_list;
extern u32 D_80098A58;

/* Install the Boat Shop entry data and pose. When flag 0x606 is set
 * and mask 0x08000000 is clear, consume the flag and stage
 * the transition to entry (0xD, 4). */
void St0d_step_entry_flag_606_transition(StgRec *scene) {
    switch (scene->f04) {
    case 0:
        Scene_spawn_list(&PS1_RAM_REF(s32, St0d_flag_606_spawn_list));
        Stg_configure_boat_shop_tile(1);
        scene->f04++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000) && Sce_flag_test(0x606) != 0) {
            Sce_flag_clear(0x606);
            St0d_set_stage_entry_request(0xD, 4);
            scene->f04++;
        }
        break;
    }
}

/* When f05 is 0 - Scene_spawn_list(&St0d_flags_7E1_7E3_spawn_list); then, as two independent tests, Sce_flag_set(0x7E1)
 * when Sce_flag_test(0x31) is 0 and Sce_flag_set(0x7E3) when Sce_flag_test(0x32) is 0; then f05
 * += 1. */
void St0d_spawn_list_and_set_flags_7E1_7E3_C33C(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(&St0d_flags_7E1_7E3_spawn_list);
        if (Sce_flag_test(0x31U) == 0) {
            Sce_flag_set(0x7E1U);
        }
        if (Sce_flag_test(0x32U) == 0) {
            Sce_flag_set(0x7E3U);
        }
        rec->f05 =  (rec->f05 + 1);
    }
}

/* Area 4 handler of the Boat Shop area table St0d_area4_entry_handlers. On the first visit (scene flag 0x11 clear) sets flag 0x11, starts
 * transition 0x20 (Scene_start_transition) and selects flag 0x2EA of the 0x2E0..0x2EB group (Sce_flag_select_in_group). */
void St0d_step_first_visit_flag_11_transition(StgRec *area) {
    if (Sce_flag_test(0x11) == 0) {
        Sce_flag_set(0x11);
        Scene_start_transition(0x20);
        Sce_flag_select_in_group(0x2EA);
    }
}

extern u32 St0d_flag_605_spawn_list[2]; /* a scene descriptor: the count word, the PS1 address word */

/* Area 0 handler of the Boat Shop area table St0d_area5_entry_handlers. Step 0 spawns list St0d_flag_605_spawn_list (Scene_spawn_list) and sets up entry
 * mode 2 (Stg_configure_boat_shop_tile); step 1 waits for scene flag 0x605, then starts transition 0x22 and marks the step 0xFF (done). */
void St0d_step_entry_flag_605_transition(StgRec *area) {
    switch (area->f04) {
    case 0:
        Scene_spawn_list(St0d_flag_605_spawn_list);
        Stg_configure_boat_shop_tile(2);
        area->f04 = 1;
        return;
    case 1:
        if (Sce_flag_test(0x605U) != 0) {
            Scene_start_transition(0x22);
            area->f04 = 0xFF;
        }
        break;
    }
}

extern u8 St0d_area5_flags_7E1_7E3_spawn_list[];
/* When f05 is 0 - Scene_spawn_list(&St0d_area5_flags_7E1_7E3_spawn_list); then, as two independent tests, Sce_flag_set(0x7E1)
 * when Sce_flag_test(0x31) is 0 and Sce_flag_set(0x7E3) when Sce_flag_test(0x32) is 0; then f05
 * += 1. */
void St0d_spawn_list_and_set_flags_7E1_7E3_C354(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(&St0d_area5_flags_7E1_7E3_spawn_list);
        if (Sce_flag_test(0x31U) == 0) {
            Sce_flag_set(0x7E1U);
        }
        if (Sce_flag_test(0x32U) == 0) {
            Sce_flag_set(0x7E3U);
        }
        rec->f05 =  (rec->f05 + 1);
    }
}

extern u8 St0d_boat_shop_mode_3_spawn_list[];

/* When f04 is 0 - Scene_spawn_list(St0d_boat_shop_mode_3_spawn_list), Stg_configure_boat_shop_tile(3), f04 += 1. */
void St0d_spawn_list_and_tile_mode_3_C36C(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0d_boat_shop_mode_3_spawn_list);
        Stg_configure_boat_shop_tile(3);
        rec->f04++;
    }
}

extern u8 St0d_area6_area7_once_spawn_list[];

/* When f05 is 0 - Scene_spawn_list(St0d_area6_area7_once_spawn_list), f05 += 1. */
void St0d_spawn_list_once_C36C(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(St0d_area6_area7_once_spawn_list);
        rec->f05++;
    }
}

/* When f04 is 0 - Scene_spawn_list(St0d_boat_shop_mode_3_spawn_list), Stg_configure_boat_shop_tile(3), f04 += 1. */
void St0d_spawn_list_and_tile_mode_3_C384(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0d_boat_shop_mode_3_spawn_list);
        Stg_configure_boat_shop_tile(3);
        rec->f04++;
    }
}

/* When f05 is 0 - Scene_spawn_list(St0d_area6_area7_once_spawn_list), f05 += 1. */
void St0d_spawn_list_once_C384(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(St0d_area6_area7_once_spawn_list);
        rec->f05++;
    }
}

extern u8 St0d_area8_tile_mode_3_spawn_list[];
/* When f04 is 0 - Scene_spawn_list(St0d_area8_tile_mode_3_spawn_list), Stg_configure_boat_shop_tile(3), f04 += 1. */
void St0d_spawn_list_and_tile_mode_3_C39C(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0d_area8_tile_mode_3_spawn_list);
        Stg_configure_boat_shop_tile(3);
        rec->f04++;
    }
}

extern u8 St0d_area8_once_spawn_list[];
/* When f05 is 0 - Scene_spawn_list(St0d_area8_once_spawn_list), f05 += 1. */
void St0d_spawn_list_once_C39C(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(St0d_area8_once_spawn_list);
        rec->f05++;
    }
}

extern u8 St0d_area9_tile_mode_3_spawn_list[];
/* When f04 is 0 - Scene_spawn_list(St0d_area9_tile_mode_3_spawn_list), Stg_configure_boat_shop_tile(3), f04 += 1. */
void St0d_spawn_list_and_tile_mode_3_C3B4(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0d_area9_tile_mode_3_spawn_list);
        Stg_configure_boat_shop_tile(3);
        rec->f04++;
    }
}

extern u8 St0d_area9_once_spawn_list[];
/* When f05 is 0 - Scene_spawn_list(St0d_area9_once_spawn_list), f05 += 1. */
void St0d_spawn_list_once_C3B4(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(St0d_area9_once_spawn_list);
        rec->f05++;
    }
}

extern u8 St0d_area10_tile_mode_3_spawn_list[];
/* When f04 is 0 - Scene_spawn_list(St0d_area10_tile_mode_3_spawn_list), Stg_configure_boat_shop_tile(3), f04 += 1. */
void St0d_spawn_list_and_tile_mode_3_C3CC(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0d_area10_tile_mode_3_spawn_list);
        Stg_configure_boat_shop_tile(3);
        rec->f04++;
    }
}

extern u8 St0d_area10_once_spawn_list[];
/* When f05 is 0 - Scene_spawn_list(St0d_area10_once_spawn_list), f05 += 1. */
void St0d_spawn_list_once_C3CC(StgRec *rec) {
    if (rec->f05 == 0) {
        Scene_spawn_list(St0d_area10_once_spawn_list);
        rec->f05++;
    }
}

extern StgPos St0d_boat_shop_tile_pos;

/* Sets key to 0x1100 and copies St0d_boat_shop_tile_pos into a local StgPos. Switch on mode: cases 0 and 1 do
 * nothing. Case 2 sets key to 0x1200 and calls Pool_take_class60_actor(); when it returns non-NULL the
 * record gets f00 = 1, f02 = 0x12, f03 = 3, pos (0x700, -1, -0x4AA), f54, f58, f56 and f0C = 0,
 * f1C, f20 and f24 = pos x, y and z shifted left 16, and f0D = 0 when Sce_flag_test(0x12) is
 * nonzero, else 1. Case 3 is the same except there is no flag test and f0D = 2. After the switch,
 * always Stage_idx_swap_node(Map_cell_tile(local pos), key). */
void Stg_configure_boat_shop_tile(s32 mode) {
    StgPos pos;
    s32 key;
    StgRec *r;

    key = 0x1100;
    pos = St0d_boat_shop_tile_pos;
    switch (mode) {
    case 0:
        break;
    case 1:
        break;
    case 2:
        key = 0x1200;
        r = (StgRec *)Pool_take_class60_actor();
        if (r != NULL) {
            r->f00 = 1;
            r->f02 = 0x12;
            r->f03 = 3;
            r->pos.x = 0x700;
            r->pos.y = -1;
            r->pos.z = -0x4AA;
            r->rot_z = 0;
            r->rot_x = 0;
            r->f0C = 0;
            r->f1C = (u32)(s32)r->pos.x << 16;
            r->f20 = (u32)(s32)r->pos.y << 16;
            r->f24 = (u32)(s32)r->pos.z << 16;
            if (Sce_flag_test(0x12U) != 0) {
                r->f0D = 0;
            } else {
                r->f0D = 1;
            }
            r->f56 = 0;
        }
        break;
    case 3:
        key = 0x1200;
        r = (StgRec *)Pool_take_class60_actor();
        if (r != NULL) {
            r->f00 = 1;
            r->f02 = 0x12;
            r->f03 = 3;
            r->pos.x = 0x700;
            r->pos.y = -1;
            r->pos.z = -0x4AA;
            r->rot_z = 0;
            r->rot_x = 0;
            r->f56 = 0;
            r->f0C = 0;
            r->f0D = 2;
            r->f1C = (u32)(s32)r->pos.x << 16;
            r->f20 = (u32)(s32)r->pos.y << 16;
            r->f24 = (u32)(s32)r->pos.z << 16;
        }
        break;
    }
    Stage_idx_swap_node(Map_cell_tile((s16 *)&pos), key);
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Fills the stage request (Stg_req at Stage_request) for a stage entry: mode 2, the given stage and entry, destination and
 * angle 0, b15 = 0, branch bytes b19 = 0xA and b18 = 2. St0d_step_entry_flag_606_transition passes (0xD, 4). */
void St0d_set_stage_entry_request(s8 stage, s8 entry) {
    D_800C356C = 2;
    Stage_request_stage = stage;
    Stage_request_entry = entry;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xA;
    D_800C3570 = 2;
}

extern u32 St0d_boat_repair_state_handlers[];

/* Runs the handler of a stage record: calls the function that the table St0d_boat_repair_state_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St0d_boat_repair_state_handlers[obj->f04])(obj);
}

void Cd_enqueue_4_id(u32);
void Sound_request_mix_fade(u8);
void Camera_init_scene_motion(s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Actor_end_check(u8 *);
extern u32 D_800BC7F0;
extern u8 St0d_boat_repair_spawn_pair[0x28]; /* two 0x14-byte scene records */
extern s32 St0d_boat_repair_camera_script[0x13]; /* the script words */
extern u32 St0d_boat_repair_cue_table[4]; /* the handler table */
extern s8 Player_work_kind;
extern u8 D_800B51B9;
u8 *Scene_spawn_record(u8 *spawn_record);

/* Switch on f05. Case 0 calls Camera_init_scene_motion(0, 0, 0), sets D_800BC7F0 to the address of St0d_boat_repair_camera_script
 * and fA4 to the address of St0d_boat_repair_cue_table, clears the word at +0x0C, calls Scene_spawn_record(St0d_boat_repair_spawn_pair)
 * and Scene_spawn_record(St0d_boat_repair_spawn_pair + 0x14), calls Sound_request_mix_fade(0x10), does f05 += 1 and falls into
 * case 1. Case 1, when Actor_end_check(Player_work) is nonzero, sets Player_work_kind to 3, D_800B51B9 to
 * 0, clears mask 0x02 of the first byte of Player_work, clears state, calls
 * Cd_enqueue_4_id(0x20000012), sets f05 to 0 and does f04 += 1. After the switch, on every call,
 * Camera_step_scene_script() then Scene_step_script_record(). */
void St0d_step_boat_repair_scene_start(StgRec *rec) {
    u32 phase;

    phase = rec->f05;
    switch (phase) {
    case 0:
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St0d_boat_repair_camera_script);
        ((StgHdlRec *)rec)->script_record = PS1_A(St0d_boat_repair_cue_table);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        Scene_spawn_record(St0d_boat_repair_spawn_pair);
        Scene_spawn_record(St0d_boat_repair_spawn_pair + 0x14);
        Sound_request_mix_fade(0x10);
        rec->f05 = rec->f05 + 1;
        /* fallthrough */
    case 1:
        if (Actor_end_check(Player_work) != 0) {
            Player_work_kind = 3;
            D_800B51B9 = 0;
            ((PL_WORK *)Player_work)->f00 &= 0xFD;
            rec->state = 0;
            Cd_enqueue_4_id(0x20000012);
            rec->f05 = 0U;
            rec->f04 = rec->f04 + 1;
        }
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Scene_reset_script_counters(void);
void St0d_set_boat_shop_entry_request(s32, s32);
extern u8 D_80098788;
extern s16 Fade_timer;
extern s32 St0d_boat_shop_entry_camera_script[];
extern u32 St0d_boat_shop_entry_cue_table[];

/* Waits for scene readiness before installing the callback table.
 * Runs the callback each frame until the input gate or the immediate
 * advance sentinel moves the controller to the next phase. */
void St0d_step_scene_callback_until_input(StgRec *ctl) {
    u32 flags;
    u32 step;

    step = ctl->f05;
    switch (step) {
    case 0:
        Camera_step_scene_script();
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St0d_boat_shop_entry_camera_script);
            ((StgHdlRec *)ctl)->script_record = PS1_A(St0d_boat_shop_entry_cue_table);
            ctl->f05 = ctl->f05 + 1;
        }
        break;
    case 1:
        if (ctl->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)ctl)->script_record)[1])(ctl);
            if (Scene_check_skip_request() != 0) {
                flags = ctl->state;
                if (!(flags & 0x80) && (D_80098788 == 0) && (Fade_timer == 0)) {
                    ctl->state = flags | 1;
                    St0d_set_boat_shop_entry_request(1, 0);
                    ctl->f05 = 0;
                    ctl->f04++;
                }
            }
        } else {
            ctl->f05 = 0;
            ctl->f04++;
        }
        Camera_step_scene_script();
        break;
    }
    Scene_step_script_record();
}

void Cd_enqueue_2(s32, s32, s32);
void Game_advance_pending_chapter(void);
void Pool_apply_flags(s32 a, s32 b);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *);
extern s8 D_800A395C;

/* Start the Boat Shop repair exit. Once the stage request reaches phase 2, hand back player control,
 * end the scene record and advance the request to phase 3. */
void Stg_finish_boat_shop_repair(StgRec *scene) {
    s8 *phase_ptr;
    u32 step;

    step = scene->f05;
    switch (step) {
    case 0:
        Pool_apply_flags(0x56, 0x80);
        Fog_first_setup();
        Cd_enqueue_2(0, 1, 0);
        scene->f05++;
        break;
    case 1:
        phase_ptr = &D_800C356C;
        if (*phase_ptr == 2) {
            Actor_work_clear(Player_work);
            D_800A395C = 1;
            Camera_reset_to_player();
            Game_advance_pending_chapter();
            scene->f00 = 0;
            (*phase_ptr)++;
        }
        break;
    }
}

/* Row 0 of script 0 (cue header 0x00AA0000) in the Boat Shop entry scene table St0d_boat_shop_entry_cue_table, which
 * St0d_step_scene_callback_until_input installs and runs each frame: the scene's opening hold, changing
 * nothing; St0d_cue_place_pair_and_set_entry is the next row. */
void St0d_step_boat_shop_entry_cue_00_idle(StgRec *rec) {}


/* When f10 is 0 - the f24 record gets pos (0xAE, -0x18A, -0x105), the 16.16 copy at +0x1C
 * (0xAE0000, 0xFE760000, 0xFEFB0000) and f56 = 0x400; the f28 record gets pos (0x56, -0x1DD,
 * -0x14B), the copy (0x560000, 0xFE230000, 0xFEB50000) and f56 = 0x400; then St0d_set_boat_shop_entry_request(0, 2). */
void St0d_cue_place_pair_and_set_entry(StgRec *rec) {
    StgRec *t;

    if (rec->f10 == 0) {
        t = PS1_P(StgRec, rec->f24);
        t->pos.x = 0xAE;
        t->pos.y = -0x18A;
        t->pos.z = -0x105;
        ((StgMove *)t)->fix.x = 0xAE0000;
        ((StgMove *)t)->fix.y = 0xFE760000;
        ((StgMove *)t)->fix.z = 0xFEFB0000;
        t->f56 = 0x400;
        t = PS1_P(StgRec, rec->f28);
        t->pos.x = 0x56;
        t->pos.y = -0x1DD;
        t->pos.z = -0x14B;
        ((StgMove *)t)->fix.x = 0x560000;
        ((StgMove *)t)->fix.y = 0xFE230000;
        ((StgMove *)t)->fix.z = 0xFEB50000;
        t->f56 = 0x400;
        St0d_set_boat_shop_entry_request(0, 2);
    }
}

/* Row 2 of script 0 (cue header 0x003C0200) in the Boat Shop entry scene table St0d_boat_shop_entry_cue_table, after
 * St0d_cue_place_pair_and_set_entry: a hold that changes nothing. */
void St0d_step_boat_shop_entry_cue_02_idle(StgRec *rec) {}

/* Row 3 of script 0 (cue header 0x01680300) in St0d_boat_shop_entry_cue_table, before St0d_cue_place_boat_shop_actor: a second hold,
 * a separate function with the same empty body. */
void St0d_step_boat_shop_entry_cue_03_idle(StgRec *rec) {}

extern u8 St0d_boat_shop_actor_cue_0_spawn_record;
extern u8 St0d_boat_shop_actor_cue_5A_spawn_record;

/* When f10 is 0 - the f24 record gets pos (0x84, -0x1DD, -0x104), the 16.16 copy at +0x1C
 * (0x840000, 0xFE230000, 0xFEFC0000) and f56 = 0x5C7, then Scene_spawn_record(&St0d_boat_shop_actor_cue_0_spawn_record). Separately,
 * when f10 is 0x5A - Scene_spawn_record(&St0d_boat_shop_actor_cue_5A_spawn_record). */
void St0d_cue_place_boat_shop_actor(StgRec *rec) {
    StgRec *t;

    if (rec->f10 == 0) {
        t = PS1_P(StgRec, rec->f24);
        t->pos.x = 0x84;
        t->pos.y = -0x1DD;
        t->pos.z = -0x104;
        ((StgMove *)t)->fix.x = 0x840000;
        ((StgMove *)t)->fix.y = 0xFE230000;
        ((StgMove *)t)->fix.z = 0xFEFC0000;
        t->f56 = 0x5C7;
        Scene_spawn_record(&PS1_RAM_REF(u8, St0d_boat_shop_actor_cue_0_spawn_record));
    }
    if (rec->f10 == 0x5A) {
        Scene_spawn_record(&PS1_RAM_REF(u8, St0d_boat_shop_actor_cue_5A_spawn_record));
    }
}

/* When f10 is 0 - Pool_defer_class20_free(PS1_P(u8, f34)). */
void St0d_step_cue_free_actor(StgRec *rec) {
    if (rec->f10 == 0) {
        Pool_defer_class20_free(PS1_P(u8, rec->f34));
    }
}

/* When f10 is 0x1E - state |= 0x80, Fade_start_task(0xA). */
void St0d_step_boat_shop_cue_fade(StgRec *rec) {
    if (rec->f10 == 0x1E) {
        rec->state |= 0x80;
        Fade_start_task(0xA);
    }
}

extern s32 St0d_boat_shop_spawn_cue_record;

/* Submit the Boat Shop spawn record and start motion group 2
 * on the cue's first frame. Clear the scene state high bit
 * once the motion gate is clear. */
void St0d_step_boat_shop_spawn_cue(StgRec *scene) {
    if (scene->f10 == 0) {
        Scene_spawn_record((u8 *)&PS1_RAM_REF(s32, St0d_boat_shop_spawn_cue_record));
        Fade_start_task(2U);
    }
    if (Fade_timer == 0) {
        scene->state &= 0x7F;
    }
}

void Pool_defer_class60_free(u8 *rec);

/* Row 1 of script 1 in the Boat Shop entry scene table St0d_boat_shop_entry_cue_table (cue header 0x02440101). On the row's first tick it sets
 * the position, 16.16 position and heading f56 of the scene's f24, f28 and f2C actors and defers the free of its f30 actor
 * (Pool_defer_class60_free); at tick 0x82 it moves the f28 actor again. */
void St0d_place_boat_shop_entry_actors(StgRec *scene) {
    StgRec *actor;

    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f24);
        actor->pos.x = 0x30;
        actor->pos.z = -0x122;
        actor->f1C = 0x300000;
        actor->f24 = 0xFEDE0000;
        actor->pos.y = -0x1DD;
        actor->f20 = 0xFE230000;
        actor->f56 = 0x4E3;
        actor = PS1_P(StgRec, scene->f28);
        actor->pos.y = -0x17D;
        actor->pos.z = -0xA0;
        actor->f20 = 0xFE830000;
        actor->f24 = 0xFF600000;
        actor->pos.x = 0;
        actor->f1C = 0;
        actor->f56 = 0xC00;
        actor = PS1_P(StgRec, scene->f2C);
        actor->pos.x = -0x16;
        actor->pos.z = -0x14C;
        actor->f1C = 0xFFEA0000;
        actor->f24 = 0xFEB40000;
        actor->pos.y = -0x1DD;
        actor->f20 = 0xFE230000;
        actor->f56 = 0x7D0;
        Pool_defer_class60_free(PS1_P(u8, scene->f30));
    }
    if (scene->f10 == 0x82) {
        actor = PS1_P(StgRec, scene->f28);
        actor->pos.y = -0x1DD;
        actor->pos.z = -0x7A;
        actor->f20 = 0xFE230000;
        actor->pos.x = 0;
        actor->f1C = 0;
        actor->f24 = 0xFF860000;
        actor->f56 = 0;
    }
}

/* When f10 is 0 - clears mask 0x02 of the first byte of the f28 record and sets f56 of the f2C
 * record to 0x872. */
void St0d_cue_clear_flag_2_and_turn_actor(StgRec *rec) {
    u8 *flags;

    if (rec->f10 == 0) {
        flags = PS1_P(u8, rec->f28);
        *flags &= 0xFD;
        PS1_P(StgRec, rec->f2C)->f56 = 0x872;
    }
}

/* When f10 is 0 - sets mask 0x02 in the first byte of the f28 record and clears mask 0x02 in the
 * first byte of the f2C record. */
void St0d_cue_swap_actor_flag_2(StgRec *rec) {
    u8 *flags28;
    u8 *flags2C;

    if (rec->f10 == 0) {
        flags28 = PS1_P(u8, rec->f28);
        *flags28 |= 2;
        flags2C = PS1_P(u8, rec->f2C);
        *flags2C &= 0xFD;
    }
}


/* When f10 is 0 - clears mask 0x02 of the first byte of the f28 record. Separately, when f10 is
 * 0x3C - St0d_set_boat_shop_entry_request(2, 0). */
void St0d_cue_clear_flag_2_and_set_entry(StgRec *rec) {
    u8 *flags;

    /* matching form: `rec->f10` read twice (cached in a local: 6 differing lines, 88 -> 84 B) */
    if (rec->f10 == 0) {
        flags = PS1_P(u8, rec->f28);
        *flags &= 0xFD;
    }
    if (rec->f10 == 0x3C) {
        St0d_set_boat_shop_entry_request(2, 0);
    }
}

/* Populate the Boat Shop entry request with its fixed position
 * and the given entry. The scene mode selects the three
 * branch-control bytes. */
void St0d_set_boat_shop_entry_request(s32 mode, s32 entry) {
    St0dReq *request = &Stage_request;

    switch (mode) {
    case 0:
        D_800C356C = -1;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        break;
    case 1:
        D_800C356C = 1;
        D_800C3571 = 8;
        D_800C3570 = 2;
        break;
    case 2:
        D_800C356C = 1;
        D_800C3571 = 0xA;
        D_800C3570 = 2;
        break;
    }
    request->b16 = 0xD;
    request->dst[0] = 0x708;
    request->dst[1] = -0x81;
    request->b17 = entry;
    request->dst[2] = -0x28;
    request->ang = 0;
    request->b15 = 0;
}

extern u32 St0d_boat_shop_opening_states[];

/* Runs the handler of a stage record: calls the function that the table St0d_boat_shop_opening_states holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St0d_boat_shop_opening_states[obj->f04])(obj);
}

extern u8 St0d_boat_shop_opening_init_spawn_record[];
extern u8 St0d_boat_shop_opening_spawn_pair[0x28]; /* two 0x14-byte scene records */
extern s32 St0d_boat_shop_first_visit_intro_camera_script[];
extern s32 St0d_boat_shop_opening_intro_cue_table[];
extern s32 St0d_boat_shop_first_visit_camera_script[];
extern s32 St0d_boat_shop_first_visit_cue_table[];
extern s32 St0d_boat_shop_repeat_visit_intro_camera_script[];
extern s32 St0d_boat_shop_repeat_visit_camera_script[];
extern s32 St0d_boat_shop_repeat_visit_cue_table[];
void St0d_load_boat_shop_stage_request(s8 entry);

/* Row 0 of St0d_boat_shop_opening_states: the Boat Shop's opening (docs/stages.md): branches on the first-visit flag 0x12, places the player and
 * loads the scene rows, then waits for their CD reads.
 * The start-up state machine of an st0d record (state byte f05). State 0 asks for sound 0x10 and goes on; state 1 waits for Actor_end_check on the player block,
 * then sets the player kind to 3. State 2 plays sound 0x56, sets f0B by whether flag 0x12 was already set (and sets it if not), and queues the scene records.
 * State 3 places the player at (0x700, -0x25C, -0x4AA) with its fixed-point copy, picks the two record lists by f0B, and queues CD command 0x8A on the first
 * visit. State 4 waits for the CD (Cd_is_busy) and queues CD id 0x20000014 / 0x20000015. State 5 waits for Cd_is_reading, picks the next record lists by f0B
 * and hands over to the next f04 step (f05..f07 cleared). */
void Stg_step_boat_shop_opening(StgRec *rec) {
    PL_WORK *pl;
    u32 id;

    pl = (PL_WORK *)Player_work;
    switch (rec->f05) {
    case 0:
        Sound_request_mix_fade(0x10);
        rec->f05 = rec->f05 + 1;
        /* fallthrough */
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 2:
        Pool_apply_flags(0x56, 0x80);
        rec->state = 0x80;
        if (Sce_flag_test(0x12) == 0) {
            rec->f0B = 0;
            Sce_flag_set(0x12);
        } else {
            rec->f0B = 1;
        }
        Sce_flag_clear(0x604);
        Scene_spawn_record(St0d_boat_shop_opening_init_spawn_record);
        St0d_load_boat_shop_stage_request(5);
        rec->f05 = rec->f05 + 1;
        break;
    case 3:
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.x = 0x700;
        pl->savedPos.y = -0x25C;
        pl->savedPos.z = -0x4AA;
        pl->carry = 1;
        pl->savedRot.x = 0;
        pl->savedRot.y = 0;
        pl->savedRot.z = 0;
        pl->f448 = 0;
        pl->f74 = 0;
        pl->fBD |= 0x10;
        pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        pl->carry_addr = rec->f24;
        Camera_init_scene_motion(0, 0, 0);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        if (rec->f0B == 0) {
            D_800BC7F0 = PS1_A(St0d_boat_shop_first_visit_intro_camera_script);
            ((StgHdlRec *)rec)->script_record = PS1_A(St0d_boat_shop_opening_intro_cue_table);
            Scene_spawn_record(St0d_boat_shop_opening_spawn_pair);
            Scene_spawn_record(St0d_boat_shop_opening_spawn_pair + 0x14);
            Cd_enqueue_6(0x8A);
        } else {
            D_800BC7F0 = PS1_A(St0d_boat_shop_repeat_visit_intro_camera_script);
            ((StgHdlRec *)rec)->script_record = PS1_A(St0d_boat_shop_opening_intro_cue_table);
        }
        Fade_start_task(2);
        Camera_step_scene_script();
        Scene_step_script_record();
        rec->f05 = rec->f05 + 1;
        break;
    case 4:
        if (Scene_check_skip_request() != 0) {
            rec->state |= 1;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        if (rec->f0B == 0) {
            if (Fade_timer == 0 && Cd_is_busy() == 0) {
                id = 0x20000014;
                Cd_enqueue_4_id(id);
                rec->f05 = rec->f05 + 1;
            }
        } else if (Fade_timer == 0) {
            id = 0x20000015;
            Cd_enqueue_4_id(id);
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 5:
        if (Scene_check_skip_request() != 0) {
            rec->state |= 1;
        }
        pl->fBD |= 0x20;
        Camera_step_scene_script();
        Scene_step_script_record();
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            if (rec->f0B == 0) {
                D_800BC7F0 = PS1_A(St0d_boat_shop_first_visit_camera_script);
                ((StgHdlRec *)rec)->script_record = PS1_A(St0d_boat_shop_first_visit_cue_table);
            } else {
                D_800BC7F0 = PS1_A(St0d_boat_shop_repeat_visit_camera_script);
                ((StgHdlRec *)rec)->script_record = PS1_A(St0d_boat_shop_repeat_visit_cue_table);
            }
            rec->f05 = 0;
            rec->f06 = 0;
            rec->f07 = 0;
            rec->state &= 0x7F;
            rec->f04++;
        }
        break;
    }
}

/* The next phase of the same st0d controller: sets state bit 1 when Scene_check_skip_request reports an input; while f08 is not 0xFF it
 * calls the callback (second word of the fA4 record) and, once state bit 1 is set and bit 0x80 is clear, plays Fade_start_task
 * with 8 and moves to the next phase (f05 0, f04 + 1); with f08 0xFF it moves on at once. Ends with Camera_step_scene_script and
 * Scene_step_script_record. */
void St0d_step_boat_shop_opening_skippable(StgRec *ctl) {
    u8 flags; /* a u8 local: as a u32 or an s32, 6 differing lines, size 172 -> 164 B (formlint) */

    if (Scene_check_skip_request() != 0) {
        ctl->state |= 1;
    }
    if (ctl->f08 != 0xFF) {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)ctl)->script_record)[1])(ctl);
        flags = ctl->state;
        if ((flags & 1) && !(flags & 0x80)) {
            Fade_start_task(8);
            ctl->f05 = 0;
            ctl->f04++;
        }
    } else {
        ctl->f05 = 0;
        ctl->f04++;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* Retire scene actors and queue the CD stop, then wait for the transition gates.
 * Restore the player before requesting Lake Jyun entry 2 at the scripted pose. */
void St0d_step_boat_shop_lake_departure(StgRec *rec) {
    switch (rec->f05) {
    case 0:
        Pool_apply_flags(0x56, 0x80);
        Cd_enqueue_2(0, 1, 0);
        if (rec->state & 1) {
            Fog_first_setup();
        }
        rec->f05 = rec->f05 + 1;
        break;
    case 1:
        if (D_80098788 == 0 && Fade_timer == 0) {
            Actor_work_clear(Player_work);
            D_800A395C = 1;
            Camera_reset_to_player();
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 2:
        /* D_800C356C is stored first: in the original order (after 356E/3560/3562) the 2 for it is
         * loaded after the 0xB instead of in the branch delay slot */
        D_800C356C = 2;
        Stage_request_stage = 0xB;
        D_800C3560 = 0x3200;
        D_800C3562 = -0x262;
        Stage_request_entry = 2;
        D_800C3564 = 0x400;
        D_800C356A = 0x400;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        ((PL_WORK *)Player_work)->carry = 0;
        ((PL_WORK *)Player_work)->f00 &= 0xFC;
        rec->f00 = 0;
        break;
    }
}

/* Row 0 of script 0 (cue header 0x00960000) in St0d_boat_shop_first_visit_cue_table, the cue table Stg_step_boat_shop_opening installs when
 * f0B is 0 (scene flag 0x12 was clear and it set it: the first visit); a hold that changes nothing before
 * St0d_cue_free_actors_and_load_3. */
void St0d_step_boat_shop_first_visit_cue_00_idle(StgRec *rec) {}

extern s32 St0d_boat_shop_load_3_spawn_record;

/* When f10 is 0 - clears mask 0x02 of the first byte of Player_work, calls Pool_defer_class20_free on the f2C
 * record and on the f30 record, Scene_spawn_record(&St0d_boat_shop_load_3_spawn_record), St0d_load_boat_shop_stage_request(3). */
void St0d_cue_free_actors_and_load_3(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        Pool_defer_class20_free(PS1_P(u8, rec->f2C));
        Pool_defer_class20_free(PS1_P(u8, rec->f30));
        Scene_spawn_record((u8 *)&PS1_RAM_REF(s32, St0d_boat_shop_load_3_spawn_record));
        St0d_load_boat_shop_stage_request(3);
    }
}

void Pool_defer_class40_free(u8 *);

extern u8 St0d_boat_shop_fade_tick_0_spawn_pair[];
extern u8 St0d_boat_shop_fade_tick_5A_spawn_pair[];

/* When f10 is 0 - sets mask 0x02 in the first byte of Player_work, calls Pool_defer_class40_free on the f28
 * record, Scene_spawn_record(St0d_boat_shop_fade_tick_0_spawn_pair) and Scene_spawn_record(St0d_boat_shop_fade_tick_0_spawn_pair + 0x14), sets f09 of the f24
 * record to 1, calls St0d_load_boat_shop_stage_request(5). Else when f10 is 0x5A - Scene_spawn_record(St0d_boat_shop_fade_tick_5A_spawn_pair) and
 * Scene_spawn_record(St0d_boat_shop_fade_tick_5A_spawn_pair + 0x14). Else when f10 is 0xFE - state |= 0x80, Fade_start_task(0xA). */
void St0d_step_boat_shop_entry_fade(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 |= 2;
        Pool_defer_class40_free(PS1_P(u8, rec->f28));
        Scene_spawn_record(St0d_boat_shop_fade_tick_0_spawn_pair);
        Scene_spawn_record(St0d_boat_shop_fade_tick_0_spawn_pair + 0x14);
        PS1_P(StgRec, rec->f24)->f09 = 1;
        St0d_load_boat_shop_stage_request(5);
    } else if (rec->f10 == 0x5A) {
        Scene_spawn_record(St0d_boat_shop_fade_tick_5A_spawn_pair);
        Scene_spawn_record(St0d_boat_shop_fade_tick_5A_spawn_pair + 0x14);
    } else if (rec->f10 == 0xFE) {
        rec->state |= 0x80;
        Fade_start_task(0xA);
    }
}

extern u8 St0d_boat_shop_fade_tick_0_spawn_pair[];
extern u8 St0d_boat_shop_fade_tick_5A_spawn_pair[];

/* The same as St0d_step_boat_shop_entry_fade except there is no Pool_defer_class40_free call, byte [9] of the f24 record is
 * set to 1, and the last branch triggers when f10 is 0xDD. */
void St0d_step_boat_shop_entry_short_fade(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 |= 2;
        Scene_spawn_record(St0d_boat_shop_fade_tick_0_spawn_pair);
        Scene_spawn_record(St0d_boat_shop_fade_tick_0_spawn_pair + 0x14);
        PS1_P(u8, rec->f24)[9] = 1;
        St0d_load_boat_shop_stage_request(5);
    } else if (rec->f10 == 0x5A) {
        Scene_spawn_record(St0d_boat_shop_fade_tick_5A_spawn_pair);
        Scene_spawn_record(St0d_boat_shop_fade_tick_5A_spawn_pair + 0x14);
    } else if (rec->f10 == 0xDD) {
        rec->state |= 0x80;
        Fade_start_task(0xA);
    }
}

/* Fills the stage request (Stg_req at Stage_request) for a placed return to the Boat Shop: mode -1 (as St19_load_stage_request
 * writes it), stage 0xD, destination (0x700, -0x25C, -0x4AA), angle 0, the given entry, and branch bytes b18/b19 = 0xFF.
 * The Boat Shop scene callbacks pass entries 3 and 5. */
void St0d_load_boat_shop_stage_request(s8 entry) {
    D_800C356C = -1;
    Stage_request_stage = 0xD;
    D_800C3560 = 0x700;
    D_800C3562 = -0x25C;
    D_800C3564 = -0x4AA;
    Stage_request_entry = entry;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

extern s8 Player_work_kind;
extern u8 D_800B51B9;
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern s8 D_800B55F8;

/* Sets the player's scripted pose for the preview, including the saved
 * position and heading. Requests animation 0 and sets the player's
 * 0x10 flag. */
void St0d_set_preview_player_pose(void) {
    u32 player_flags;

    player_flags = D_800B526D;
    Player_work_kind = 3;
    D_800B51B9 = 1;
    Player_work_saved_pos = -0x19F;
    D_800B55EA = -0x81;
    D_800B55EC = -0xED;
    Player_work_saved_fix = 0xFE610000;
    D_800B55DC = 0xFF7F0000;
    D_800B55E0 = 0xFF130000;
    Player_work_saved_rot = 0;
    D_800B55F2 = 0x400;
    D_800B55F4 = 0;
    D_800B55F8 = 0;
    D_800B526D = player_flags | 0x10;
}

u8 *Pool_take_class20_actor(void);
extern s32 Camera_motion_pos_x;
extern s32 Camera_motion_pos_y;
extern s32 Camera_motion_pos_z;
extern s32 Camera_motion_angle_x;
extern s32 Camera_motion_angle_y;
extern s32 Camera_motion_angle_z;

/* Waits for the player and camera cues, then allocates the kind 0x55
 * preview actor if a slot is available and sets the camera and player state. */
void St0d_animation_preview_setup(StgRec *ctl) {
    u8 *preview;

    switch (ctl->f04) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            Fade_start_task(9U);
            ctl->f04 = ctl->f04 + 1;
        }
        break;
    case 1:
        if (Fade_timer == 0) {
            preview = Pool_take_class20_actor();
            if (preview != NULL) {
                /* PS1-layout: in-use flag at +0 and actor kind at +2. */
                preview[0] = 1;
                preview[2] = 0x55;
            }
            St0d_set_preview_player_pose();
            Camera_init_scene_motion(0, 0, 0);
            Camera_motion_pos_x = 0xFE610000;
            PC_HOOK(interp_event, 34);
            Camera_motion_pos_y = 0xFEE90000;
            Camera_motion_pos_z = 0xFF130000;
            Camera_motion_angle_x = 0x0C000000;
            Camera_motion_angle_y = 0x01500000;
            Camera_motion_angle_z = 0x02000000;
            Fade_start_task(1U);
            ctl->f04 = ctl->f04 + 1;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            ctl->f04 = ctl->f04 + 1;
        }
        break;
    }
}

void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Stg_step_model_row_script_pair_7E(u8 *rec, void *cur);
extern u32 St0d_scene_model_script_states[];
extern u8 D_800C4C48[];
typedef void StgFnInit(StgRec *, s32, StgInitA *);

/* Per frame: copies pos, fix and rot to pos2, fix2 and rot2, sets fAD = fAC, then calls
 * St0d_scene_model_script_states[f08](rec, address of D_800C4C48, sub-record at +0x4E0) and Stg_step_model_row_script_pair_7E(rec, sub).
 * If fAC now differs from fAD, calls Actor_anim_select_yaw_pose(rec, fAC, the halfword at +0x4E2) and returns;
 * otherwise calls Actor_anim_tick_b(obj).
 */
/* FAKEMATCH(D7): the +0x4E0 cursor is a raw u8 * + K view held across the handler call and Stg_step_model_row_script_pair_7E and read after them; not a real member, so the 11-08 two-call rule does not cover it (D7, refused 2026-11-02) */
void Stg_step_scene_model_scripts_and_animation(ObjHdr *obj) {
    /* The init cursor supplies f02 and the typed handler argument (D7, 2026-11-02). */
    u32 animation;
    StgInitA *init;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->prev_anim_id = ((StgRec *)obj)->anim_id;
    init = (StgInitA *)((u8 *)obj + 0x4E0); /* PS1-layout: sub-record at +0x4E0 */
    PS1_FN(StgFnInit, St0d_scene_model_script_states[((StgRec *)obj)->f08])((StgRec *)obj, (s32)PS1_A(D_800C4C48), init);
    Stg_step_model_row_script_pair_7E((u8 *)obj, init);
    animation = (u8)((StgRec *)obj)->anim_id; /* NEEDED: unsigned animation byte; without the cast, 1 differing line (lb instead of lbu). */
    if (animation != ((StgRec *)obj)->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)animation, (s32)init->anim_entry);
        return;
    }
    Actor_anim_tick_b(obj);
}

void Table_lookup_entry_stage(u8 *rec, u8 *key);

void Stg_start_first_script_cursor(void *unused, StgInitA *init, s32 index);
void Stg_start_second_script_cursor(void *unused, StgInitB *init, s32 index);

/* Sets mask 0x02 in f00, calls Table_lookup_entry_stage(rec, 0), sets f158 to 0x02000200, the word over f15C
 * and f15E to 0x200, then f15E to 0x4210, fAC to 0x10, f78 to 0, fAD to 0xFF and arg2->f02 to 0;
 * calls Stg_start_first_script_cursor(rec, arg2, 0) and Stg_start_second_script_cursor(rec, arg2, 0), then f09 = 0 and f08 += 1. */
void St0d_init_boat_shop_actor_scripts(StgRec *rec, s32 scene, StgInitA *init) {
    rec->f00 = rec->f00 | 2;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->anim_id = 0x10;
    rec->f78 = 0;
    rec->prev_anim_id = 0xFF;
    init->anim_entry = 0;
    Stg_start_first_script_cursor(rec, init, 0);
    Stg_start_second_script_cursor(rec, (StgInitB *)init, 0);
    rec->f09 = 0;
    rec->f08 = rec->f08 + 1;
}

/* Follows the scene phases to move the actor, select animations and start either script cursor.
 * Moves forward during the final cue and advances the actor to the next scene handler. */
void St0d_step_boat_shop_actor_motion_cues(StgRec *rec, s32 scene, StgInitA *init) {
    /* The scene record is re-translated with PS1_P at each access: a `u8 *` local for it changes the prologue's register save order. */
    switch (rec->f09) {
    case 0:
        rec->prev_anim_id = 0xFF;
        if (*(u16 *)(PS1_P(u8, scene) + 4) != 0x101) { /* PS1-layout */
            return;
        }
        rec->f09++;
        return;
    case 1:
        Actor_move_by_heading((u8 *)rec, 0, -0x24, 0);
        if (PS1_P(SceneRec, scene)->second_selector == 1 && PS1_P(SceneRec, scene)->record_frames == 1) {
            rec->anim_id = 0x11;
            init->anim_entry = 0;
            rec->f09++;
        }
        return;
    case 2:
        if (rec->fA4 < 0x37U) {
            Actor_move_by_heading((u8 *)rec, 8, -0x18, 0);
        }
        if (PS1_P(SceneRec, scene)->second_selector == 1) {
            s32 scene_tick = PS1_P(SceneRec, scene)->record_frames;
            if (scene_tick == 0x4B) {
                Stg_start_first_script_cursor(rec, init, 8);
                return;
            }
            if (scene_tick == 0xAA) {
                Stg_start_first_script_cursor(rec, init, 9);
                Stg_start_second_script_cursor(rec, (StgInitB *)init, 1);
                rec->anim_id = 0x12;
                init->anim_entry = 0;
                rec->f09++;
                return;
            }
        }
        break;
    case 3:
        if (PS1_P(SceneRec, scene)->second_selector == 3 && PS1_P(SceneRec, scene)->record_frames == 0x2D) {
            Stg_start_first_script_cursor(rec, init, 2);
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 2);
            rec->anim_id = 0x13;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 4:
        if (PS1_P(SceneRec, scene)->second_selector == 3) {
            s32 scene_tick = PS1_P(SceneRec, scene)->record_frames;
            if (scene_tick == 0x55) {
                Stg_start_second_script_cursor(rec, (StgInitB *)init, 6);
            } else if (scene_tick == 0xB4) {
                Stg_start_first_script_cursor(rec, init, 0xA);
                Stg_start_second_script_cursor(rec, (StgInitB *)init, 2);
            }
        }
        if (PS1_P(SceneRec, scene)->second_selector == 4 && PS1_P(SceneRec, scene)->record_frames == 1) {
            Stg_start_first_script_cursor(rec, init, 0xB);
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 9);
            rec->anim_id = 0x14;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 5:
        if (rec->fA4 == 0x19) {
            rec->anim_id = 0x14;
            rec->prev_anim_id = 0xFF;
            init->anim_entry = 0x19;
            rec->f09++;
        }
        break;
    case 6:
        rec->prev_anim_id = 0xFF;
        init->anim_entry = 0x19;
        if (PS1_P(SceneRec, scene)->second_selector == 4 && PS1_P(SceneRec, scene)->record_frames == 0x28) {
            Stg_start_first_script_cursor(rec, init, 3);
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 8);
            rec->f09++;
        }
        break;
    case 7:
        if (PS1_P(SceneRec, scene)->second_selector == 4 && PS1_P(SceneRec, scene)->record_frames == 0x46) {
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 3);
            return;
        }
        if (PS1_P(SceneRec, scene)->second_selector == 5 && PS1_P(SceneRec, scene)->record_frames == 1) {
            Stg_start_first_script_cursor(rec, init, 1);
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 4);
            rec->anim_id = 0x15;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 8:
        if (PS1_P(SceneRec, scene)->second_selector == 5 && PS1_P(SceneRec, scene)->record_frames == 0x14) {
            Stg_start_first_script_cursor(rec, init, 0xC);
            return;
        }
        if (PS1_P(SceneRec, scene)->second_selector == 6 && PS1_P(SceneRec, scene)->record_frames == 2) {
            rec->anim_id = 0;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 9:
        if (PS1_P(SceneRec, scene)->second_selector == 6 && PS1_P(SceneRec, scene)->record_frames == 0xA) {
            rec->anim_id = 2;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 10:
        Actor_move_by_heading((u8 *)rec, 0x30, 0, 0);
        if (PS1_P(SceneRec, scene)->first_selector == 1) {
            Stg_start_first_script_cursor(rec, init, 0);
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 0);
            rec->anim_id = 0x16;
            rec->f09 = 0;
            rec->f08++;
        }
        break;
    }
}

/* Changes the actor's animation and starts either script cursor at selected scene phases and
 * ticks. Holds the middle pose until its animation cue and keeps the pose selected until the
 * later scene cues. */
void St0d_step_boat_shop_actor_scene_cues(StgRec *rec, s32 scene, StgInitA *init) {
    SceneRec *scene_state = PS1_P(SceneRec, scene);

    switch (rec->f09) {
    case 0:
        rec->f09 = rec->f09 + 1;
        return;
    case 1:
        if ((scene_state->second_selector == 2) && (scene_state->record_frames == 1)) {
            Stg_start_first_script_cursor(rec, init, 5);
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 5);
            rec->anim_id = 0x17;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 2:
        if ((scene_state->second_selector == 3) && (scene_state->record_frames == 0x14)) {
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 0xB);
            rec->anim_id = 0x18;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 3:
        if (rec->fA4 == 0xB) {
            rec->anim_id = 0x18;
            rec->prev_anim_id = 0xFF;
            init->anim_entry = 0xB;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 4:
        rec->prev_anim_id = 0xFF;
        init->anim_entry = 0xB;
        if (scene_state->second_selector == 3) {
            if (scene_state->record_frames == 0x50) {
                Stg_start_second_script_cursor(rec, (StgInitB *)init, 5);
            } else if (scene_state->record_frames == 0x64) {
                Stg_start_first_script_cursor(rec, init, 0xD);
                rec->f09 = rec->f09 + 1;
            }
        }
        break;
    case 5:
        if ((scene_state->second_selector == 3) && (scene_state->record_frames == 0xA0)) {
            rec->anim_id = 0x1A;
            init->anim_entry = 0;
            Stg_start_first_script_cursor(rec, init, 0xD);
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 6:
        if ((scene_state->second_selector == 4) && (scene_state->record_frames == 1)) {
            Stg_start_first_script_cursor(rec, init, 7);
            Stg_start_second_script_cursor(rec, (StgInitB *)init, 4);
            rec->anim_id = 0x19;
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 7:
        break;
    }
}

extern u32 St0d_first_script_cursor_scripts[];
/* Starts a script on the first cursor of init by setting fE and fC to 0, fD to -1 and the word f04
 * to St0d_first_script_cursor_scripts[index]. The first parameter is unused. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor(void *unused, StgInitA *init, s32 index) {
    init->first_index = 0;
    init->first_value = 0;
    init->first_previous = -1;
    init->first_script = St0d_first_script_cursor_scripts[index];
}

extern u32 St0d_second_script_cursor_scripts[];
/* Starts a script on the second cursor of init by setting f11 and fF to 0, f10 to -1 and the word
 * f08 to St0d_second_script_cursor_scripts[index]. The first parameter is unused. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor(void *unused, StgInitB *init, s32 index) {
    init->second_index = 0;
    init->second_value = 0;
    init->second_previous = -1;
    init->second_script = St0d_second_script_cursor_scripts[index];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 first_script;        /* 0x04 */
    u32 second_script;        /* 0x08 */
    u8 first_value;          /* 0x0C */
    s8 first_previous;          /* 0x0D */
    s8 first_index;          /* 0x0E */
    u8 second_value;          /* 0x0F */
    s8 second_previous;         /* 0x10 */
    s8 second_index;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);

void Model_rows_copy_with_delta(u32 model_addr, u32 keys, s32 delta);
s32 Math_pack_divmod_scaled(u32 value, s32 remainder_scale, s32 quotient_scale, u32 divisor);

/* Steps the two script cursors of cur (StgScriptCur). For the first, with the script at the word
 * f04 and the index in fE, it reads the byte at index + 1; when that byte is not 0x7E it sets fE
 * to 0 if the byte is 0x7F and to index + 1 otherwise. It stores the byte at the new index in fC,
 * and when (s8)fC differs from fD calls Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled((s8)fC,
 * 0x2A, 0x33, 6)); fD is then set to (s8)fC in every case. The second cursor does the same with
 * the script at f08, index f11, current byte fF, last byte f10 and the id 0x130012, with the same
 * Math_pack_divmod_scaled arguments (0x2A, 0x33, 6). */
void Stg_step_model_row_script_pair_7E(u8 *rec, void *cur) {
    StgRec *obj = (StgRec *)rec;
    StgScriptCur *scripts = (StgScriptCur *)cur;
    s8 idx; /* NEEDED: s32 gives 16 differing lines (formlint) */
    s8 idx2; /* NEEDED: s32 gives 18 differing lines, 328 -> 320 B (formlint) */

    idx = scripts->first_index;
    if (PS1_P(s8, scripts->first_script)[idx + 1] != 0x7E) { /* NEEDED: the scripts->f04 rereads (one cached local: 8 differing lines, 328 -> 324 B) */
        if (PS1_P(s8, scripts->first_script)[idx + 1] == 0x7F) {
            scripts->first_index = 0;
        } else {
            scripts->first_index = idx + 1;
        }
    }
    scripts->first_value = PS1_P(u8, scripts->first_script)[scripts->first_index];
    if ((s8)scripts->first_value != scripts->first_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x110010, Math_pack_divmod_scaled((s8)scripts->first_value, 0x2A, 0x33, 6));
    }
    scripts->first_previous = scripts->first_value;
    idx2 = scripts->second_index;
    if (PS1_P(s8, scripts->second_script)[idx2 + 1] != 0x7E) { /* NEEDED: the scripts->f08 rereads (one cached local: 7 differing lines, 328 -> 324 B) */
        if (PS1_P(s8, scripts->second_script)[idx2 + 1] == 0x7F) {
            scripts->second_index = 0;
        } else {
            scripts->second_index = idx2 + 1;
        }
    }
    scripts->second_value = PS1_P(u8, scripts->second_script)[scripts->second_index];
    if ((s8)scripts->second_value != scripts->second_previous) {
        Model_rows_copy_with_delta(obj->f88, 0x130012, Math_pack_divmod_scaled((s8)scripts->second_value, 0x2A, 0x33, 6));
    }
    scripts->second_previous = scripts->second_value;
}

void Stg_step_model_row_script_pair_3F(StgRec *, StgInitA *);
extern u32 St0d_boat_shop_actor_kind_handlers[];

typedef void StgFn3(StgRec *, s32 *, StgInitA *);

/* Per frame. Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC, then calls the
 * handler St0d_boat_shop_actor_kind_handlers[f03](rec, D_800C4C48, the sub-record at +0x4E0) and Stg_step_model_row_script_pair_3F(rec, that
 * sub-record). When fAC now differs from fAD, calls Actor_anim_select_yaw_pose(rec, fAC, the halfword at
 * +0x4E2, StgInitA f02) and returns; otherwise calls Actor_anim_tick_b(h). */
void St0d_run_boat_shop_script_actor(ObjHdr *h) {
    u32 animation;
    StgInitA *init; /* the two-cursor sub-record f4E0, passed unchanged to the handler and to Stg_step_model_row_script_pair_3F (2026-11-08 ruling) */

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->prev_anim_id = ((StgRec *)h)->anim_id;
    init = (StgInitA *)((StgRec *)h)->f4E0;
    PS1_FN(StgFn3, St0d_boat_shop_actor_kind_handlers[((StgRec *)h)->f03])((StgRec *)h, (s32 *)D_800C4C48, init);
    Stg_step_model_row_script_pair_3F((StgRec *)h, init);
    animation = (u8)((StgRec *)h)->anim_id; /* matching form: the `(u8)` cast (without it: 1 differing line) */
    if (animation != ((StgRec *)h)->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)h, (s32)animation, init->anim_entry);
        return;
    }
    Actor_anim_tick_b(h);
}

extern u32 St0d_boat_shop_actor_state_handlers[];
/* Calls the handler St0d_boat_shop_actor_state_handlers[f08](rec, D_800C4C48, init). */
void St0d_dispatch_boat_shop_actor_state(StgRec *rec, s32 *unused, StgInitA *init) {
    PS1_FN(StgFn3, St0d_boat_shop_actor_state_handlers[rec->f08])(rec, (s32 *)D_800C4C48, init);
}

void Stg_start_first_script_cursor_b(void *unused, StgInitA *init, s32 index);
void Stg_start_second_script_cursor_b(void *unused, StgInitA *init, s32 index);

/* The kind of St0d_init_boat_shop_script_actor (state table St0d_boat_shop_actor_state_handlers): its record from 0x180 holds 20 eight-byte vertices, whose pad halfword is a
 * brightness (St0d_init_boat_shop_script_actor sets slots 0..19). No handler of the kind (St0d_step_boat_shop_timed_actor_cues, St0d_step_boat_shop_actor_walk_cues) touches 0x180..0x2C7, so
 * 0x220..0x2C7 stays opaque here; the generic StgRec keeps f180[11] and pad1E0. */
typedef struct St0dVertexRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F */
    STG_REC_010
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    SVECTOR vtx[20]; /* 0x180..0x21F */
    u8 pad220[0xA8]; /* 0x220..0x2C7, opaque in this kind */
    STG_REC_2C8
    STG_REC_308
} St0dVertexRec;
PS1_LAYOUT(St0dVertexRec, 0x350);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St0dVertexRec, vtx) == 0x180, st0dvertexrec_off_vtx);
STATIC_ASSERT(STG_OFF(St0dVertexRec, f2C8) == 0x2C8, st0dvertexrec_off_f2c8);
#endif

/* State 0 of the boat shop script actor (St0d_boat_shop_actor_state_handlers[0], run by St0d_dispatch_boat_shop_actor_state; then St0d_step_boat_shop_timed_actor_cues):
 * rec is the record, scene the scene-work pointer the table passes (unused here), init the script record. Sets
 * flag bit 1, runs Table_lookup_entry_stage, sets the colour words at +0x158..+0x15E, fills the halfword at +6 of the 20 eight-byte entries from +0x180 with
 * 0x4210 (the 20th with 0xC210), starts animation 1, clears the two halfwords at the start of the init record, starts its two script cursors
 * (Stg_start_first_script_cursor_b, Stg_start_second_script_cursor_b) and moves on to the next state (f08 + 1, f09 = 0). */
void St0d_init_boat_shop_script_actor(StgRec *rec, s32 *scene, StgInitA *init) {
    s8 i; /* signed byte counter (D9): the asm sign-extends it every pass (`sll v0,v0,24; sra v0,v0,24` before `slti v0,v0,0x12`, and `sll`/`sra 21` for the entry offset); an int counter drops these and is 24 B short */

    rec->f00 = rec->f00 | 2;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0;
    for (i = 0; i < 18; i++) {
        ((St0dVertexRec *)rec)->vtx[i].pad = 0x4210;
    }
    ((St0dVertexRec *)rec)->vtx[18].pad = 0x4210;
    ((St0dVertexRec *)rec)->vtx[19].pad = -0x3DF0;
    rec->anim_id = 1;
    rec->f78 = 0;
    rec->prev_anim_id = 0xFF;
    init->anim_entry = 0;
    init->frame = 0;
    Stg_start_first_script_cursor_b(rec, init, 0);
    Stg_start_second_script_cursor_b(rec, init, 0);
    rec->f09 = 0;
    rec->f08 = rec->f08 + 1;
}

/* Applies the Boat Shop scene animation, model and movement cues.
 * Advances to the walk handler after the scene releases this phase. */
void St0d_step_boat_shop_timed_actor_cues(StgRec *rec, s32 *scene, StgInitA *init) {
    SceneRec *scene_cue = (SceneRec *)scene;

    switch (rec->f09) {
    case 0:
        rec->prev_anim_id = 0xFF;
        if (*(u16 *)((u8 *)scene_cue + 4) == 0x101) { /* PS1-layout */
            rec->f09++;
        }
        break;
    case 1:
        rec->prev_anim_id = 0xFF;
        if (scene_cue->second_selector == 1) {
            switch (scene_cue->record_frames) {
            case 1:
                Stg_start_first_script_cursor_b(rec, init, 4);
                break;
            case 10:
                Stg_start_second_script_cursor_b(rec, init, 7);
                break;
            case 0x28:
                Stg_start_second_script_cursor_b(rec, init, 0);
                break;
            case 0x32:
                Stg_start_second_script_cursor_b(rec, init, 7);
                rec->f09++;
                break;
            }
        }
        break;
    case 2:
        if (scene_cue->second_selector == 1) {
            switch (scene_cue->record_frames) {
            case 0x6E:
                Stg_start_second_script_cursor_b(rec, init, 0);
                break;
            case 0x78:
                Stg_start_first_script_cursor_b(rec, init, 1);
                Stg_start_second_script_cursor_b(rec, init, 2);
                break;
            case 0x96:
                rec->anim_id = 2;
                init->anim_entry = 0;
                rec->f09++;
                break;
            }
        }
        break;
    case 3:
        if (rec->fA7 == -1) {
            rec->vel_x = 0;
            rec->vel_z = 0;
            rec->anim_id = 3;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 4:
        if (rec->fA4 == 4) {
            Stg_start_first_script_cursor_b(rec, init, 0);
            Stg_start_second_script_cursor_b(rec, init, 7);
            rec->anim_id = 3;
            rec->prev_anim_id = 0xFF;
            init->anim_entry = 4;
            rec->f09++;
        }
        break;
    case 5:
        rec->prev_anim_id = 0xFF;
        init->anim_entry = 4;
        if (scene_cue->second_selector == 1) {
            if (scene_cue->record_frames == 0xAF) {
                Stg_start_second_script_cursor_b(rec, init, 0);
            }
        } else if (scene_cue->second_selector == 3) {
            if (scene_cue->record_frames == 1) {
                Stg_start_second_script_cursor_b(rec, init, 0);
            } else if (scene_cue->record_frames == 10) {
                Stg_start_first_script_cursor_b(rec, init, 5);
                rec->f09++;
            }
        }
        break;
    case 6:
        if (rec->fA4 == 5) {
            rec->vel_x = 0x56;
            rec->vel_z = -0x6B;
        } else if (rec->fA4 == 0x14) {
            rec->vel_x = 0;
            rec->vel_z = 0;
        } else if (rec->fA4 == 0x34) {
            rec->vel_x = 0;
            rec->vel_z = -0x80;
        } else if (rec->fA7 == -1) {
            rec->f143 = -1;
            rec->f147 = -1;
            rec->f00 &= 0xFD;
            rec->f09++;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, rec->vel_z);
        break;
    case 7:
        if (*(u16 *)((u8 *)scene_cue + 8) == 1) { /* PS1-layout */
            rec->anim_id = 5;
            rec->f00 |= 2;
            init->anim_entry = 0;
            Stg_start_first_script_cursor_b(rec, init, 2);
            Stg_start_second_script_cursor_b(rec, init, 3);
            rec->f09 = 0;
            rec->f08++;
        }
        break;
    }
}


/* Walks the actor into position, including a fixed-stride segment that lasts 0x26 ticks. Starts
 * animation and script changes on the scene's later phase and tick cues. */
void St0d_step_boat_shop_actor_walk_cues(StgRec *rec, s32 *scene, StgInitA *init) {
    switch (rec->f09) {
    case 0:
        rec->prev_anim_id = 0xFF;
        if ((((StgRec *)scene)->f09 == 1) && (((StgRec *)scene)->f10 == 1)) {
            rec->f09++;
        }
        break;
    case 1:
        if ((rec->fA4 >= 0x11) && (rec->fA7 != -1)) {
            ((StgMove *)rec)->pos.z--;
            ((StgMove *)rec)->fix.z = (u32)((StgMove *)rec)->pos.z << 16;
        }
        if (((StgRec *)scene)->f09 == 1) {
            switch (((StgRec *)scene)->f10) {
            case 0x5:
                Stg_start_second_script_cursor_b(rec, init, 8);
                break;
            case 0x28:
                Stg_start_second_script_cursor_b(rec, init, 6);
                break;
            case 0x32:
                Stg_start_first_script_cursor_b(rec, init, 6);
                Stg_start_second_script_cursor_b(rec, init, 9);
                break;
            case 0x82:
                Stg_start_first_script_cursor_b(rec, init, 3);
                Stg_start_second_script_cursor_b(rec, init, 4);
                rec->anim_id = 6;
                init->anim_entry = 9;
                init->frame = 0;
                rec->f09++;
                break;
            }
        }
        break;
    case 2:
        if (init->frame < 0x26) {
            Actor_move_by_heading((u8 *)rec, 0x21, 0, 0);
            init->frame++;
            return;
        }
        rec->anim_id = 7;
        init->anim_entry = 0;
        init->frame = 0;
        rec->f09++;
        break;
    case 3:
        if ((((StgRec *)scene)->f09 == 1) && (((StgRec *)scene)->f10 == 0xD7)) {
            rec->anim_id = 8;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 4:
        if ((((StgRec *)scene)->f09 == 1) && (((StgRec *)scene)->f10 == 0x19A)) {
            rec->anim_id = 9;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 5:
        if (rec->fA4 == 0xA) {
            Stg_start_first_script_cursor_b(rec, init, 7);
            rec->anim_id = 9;
            rec->prev_anim_id = 0xFF;
            init->anim_entry = 0xA;
            rec->f09++;
        }
        break;
    case 6:
        rec->prev_anim_id = 0xFF;
        init->anim_entry = 0xA;
        if ((((StgRec *)scene)->f09 == 1) && (((StgRec *)scene)->f10 == 0x1C7)) {
            Stg_start_first_script_cursor_b(rec, init, 7);
            rec->f09++;
        }
        break;
    case 7:
        if (((StgRec *)scene)->f09 == 1) {
            if ((((StgRec *)scene)->f10 == 0x203) || (((StgRec *)scene)->f10 == 0x230)) {
                Stg_start_first_script_cursor_b(rec, init, 7);
            }
        }
        if ((((StgRec *)scene)->f09 == 2) && (((StgRec *)scene)->f10 == 1)) {
            Stg_start_first_script_cursor_b(rec, init, 2);
            Stg_start_second_script_cursor_b(rec, init, 3);
            rec->anim_id = 0xA;
            init->anim_entry = 0;
            rec->f09++;
        }
        break;
    case 8:
        rec->prev_anim_id = 0xFF;
        if ((((StgRec *)scene)->f09 == 3) && (((StgRec *)scene)->f10 == 0x64)) {
            Stg_start_first_script_cursor_b(rec, init, 8);
            rec->f09++;
        }
        break;
    case 9:
        if (((StgRec *)scene)->f10 == 0x78) {
            Stg_start_second_script_cursor_b(rec, init, 0xA);
        }
        if (rec->fA4 == 0x23) {
            rec->anim_id = 0xA;
            rec->prev_anim_id = 0xFF;
            init->anim_entry = 0x23;
            rec->f09++;
        }
        break;
    case 10:
        rec->prev_anim_id = 0xFF;
        init->anim_entry = 0x23;
        if (((StgRec *)scene)->f09 == 3) {
            switch (((StgRec *)scene)->f10) {
            case 0xA5:
                Stg_start_first_script_cursor_b(rec, init, 8);
                break;
            case 0x9B:
                Stg_start_second_script_cursor_b(rec, init, 3);
                break;
            case 0xAF:
                rec->f09++;
                break;
            }
        }
        break;
    case 11:
        switch (((StgRec *)scene)->f10) {
        /* the cases with equal bodies stay apart, in this order: the block order of the original */
        case 0xB4:
            Stg_start_second_script_cursor_b(rec, init, 0xA);
            break;
        case 0xFF:
            Stg_start_second_script_cursor_b(rec, init, 0xA);
            break;
        case 0x145:
            Stg_start_first_script_cursor_b(rec, init, 8);
            break;
        case 0x140:
            Stg_start_second_script_cursor_b(rec, init, 0xA);
            break;
        case 0x12C:
        case 0xF5:
        case 0x159:
            Stg_start_second_script_cursor_b(rec, init, 3);
            break;
        }
        break;
    }
}

/* Initializes the actor's animation and two script cursors. Switches animation once the intro
 * finishes and starts script entries when the scene counter reaches their cues. */
void St0d_step_boat_shop_timed_actor(StgRec *rec, s32 *scene, StgInitA *init) {
    switch (rec->f08) {
    case 0:
        rec->f00 = rec->f00 | 2;
        Table_lookup_entry_stage((u8 *)rec, (u8 *)0);
        rec->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
        rec->f15E = 0x4210;
        rec->anim_id = 1;
        rec->f78 = 0;
        init->anim_entry = 0;
        rec->prev_anim_id = 0xFF;
        Stg_start_first_script_cursor_b(rec, init, 9);
        Stg_start_second_script_cursor_b(rec, init, 0xB);
        rec->f08 = rec->f08 + 1;
        break;
    case 1:
        if (rec->fA7 == -1) {
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 2:
        rec->anim_id = 2;
        init->anim_entry = 0;
        rec->f08 = rec->f08 + 1;
        break;
    }
    switch (((StgRec *)scene)->f10) {
    case 0x14:
        Stg_start_second_script_cursor_b(rec, init, 0xE);
        break;
    case 0x23:
        Stg_start_second_script_cursor_b(rec, init, 0xB);
        break;
    case 0x32:
        Stg_start_second_script_cursor_b(rec, init, 0xE);
        break;
    case 0x4B:
        Stg_start_second_script_cursor_b(rec, init, 0xB);
        break;
    case 0x4D:
        Stg_start_first_script_cursor_b(rec, init, 0xB);
        break;
    case 0x78:
        Stg_start_first_script_cursor_b(rec, init, 0xC);
        Stg_start_second_script_cursor_b(rec, init, 0xF);
        break;
    case 0x82:
        Stg_start_second_script_cursor_b(rec, init, 0xD);
        break;
    }
}

extern u32 St0d_first_script_cursor_scripts_b[];
/* Starts a script on the first cursor of init by setting fE and fC to 0, fD to -1 and the word f04
 * to St0d_first_script_cursor_scripts_b[index]. The first parameter is unused. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_b(void *unused, StgInitA *init, s32 index) {
    init->first_index = 0;
    init->first_value = 0;
    init->first_previous = -1;
    init->first_script = St0d_first_script_cursor_scripts_b[index];
}

extern u32 St0d_second_script_cursor_scripts_b[];
/* Starts a script on the second cursor of init by setting f11 and fF to 0, f10 to -1 and the word
 * f08 to St0d_second_script_cursor_scripts_b[index]. The first parameter is unused. */
/* Starts the second script cursor: clear f11 and fF, set f10 to -1, and select the indexed script word for f08. */
void Stg_start_second_script_cursor_b(void *unused, StgInitA *init, s32 index) {
    init->second_index = 0;
    init->second_value = 0;
    init->second_previous = -1;
    init->second_script = St0d_second_script_cursor_scripts_b[index];
}


/* Steps two script cursors of cur. For the first, with the script at the word f04 and the index
 * in fE, it reads the byte at index + 1; when that byte is not 0x3F it sets fE to 0 if the byte is
 * 0x7F and to index + 1 otherwise. It stores the byte at the new index in fC, and when (s8)fC
 * differs from fD calls Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled((s8)fC, 0x33, 0x37, 5));
 * fD is then set to (s8)fC in every case. The second cursor does the same with the script at f08,
 * index f11, current byte fF, last byte f10 and the id 0x130012, with the same Math_pack_divmod_scaled
 * arguments (0x33, 0x37, 5). */
void Stg_step_model_row_script_pair_3F(StgRec *rec, StgInitA *cur) {
    s8 idx; /* narrow: the asm sign-extends the index (s32: 12 differing lines) */
    s32 next;
    u32 b;
    s8 idx2; /* second cursor in its own locals: sharing idx/next/b with the first changes the load scheduling; narrow as idx (s32: 17 differing lines, 328 -> 320 B) */
    s32 next2;
    u32 b2;

    idx = cur->first_index;
    next = (s8)PS1_P(u8, cur->first_script)[idx + 1]; /* matching form: the `(s8)` cast (without it: 1 differing line) */
    if (next != 0x3F) {
        if (next == 0x7F) {
            cur->first_index = 0;
        } else {
            cur->first_index = idx + 1;
        }
    }
    b = PS1_P(u8, cur->first_script)[(s8)cur->first_index];
    cur->first_value = b;
    if ((s8)b != cur->first_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x110010, Math_pack_divmod_scaled((s8)b, 0x33, 0x37, 5));
    }
    cur->first_previous = cur->first_value;
    idx2 = cur->second_index;
    next2 = (s8)PS1_P(u8, cur->second_script)[idx2 + 1]; /* matching form: the `(s8)` cast (without it: 1 differing line) */
    if (next2 != 0x3F) {
        if (next2 == 0x7F) {
            cur->second_index = 0;
        } else {
            cur->second_index = idx2 + 1;
        }
    }
    b2 = PS1_P(u8, cur->second_script)[(s8)cur->second_index];
    cur->second_value = b2;
    if ((s8)b2 != cur->second_previous) {
        Model_rows_copy_with_delta(rec->f88, 0x130012, Math_pack_divmod_scaled((s8)b2, 0x33, 0x37, 5));
    }
    cur->second_previous = cur->second_value;
}

void Stg_step_scene_animation(StgRec *, s32, StgInitA *);
void St0d_step_model_row_script_7E(StgRec *, StgInitA *);

/* The handler at D_8010BC94 (the one-cursor twin of St0d_run_boat_shop_script_actor at D_8010BC90).
 * Per frame. Copies pos, fix and rot to pos2, fix2 and rot2 and sets fAD = fAC, then calls
 * Stg_step_scene_animation(rec, the address of D_800C4C48, the sub-record at +0x4E0) and St0d_step_model_row_script_7E(rec,
 * that sub-record). When fAC now differs from fAD, calls Actor_anim_select_yaw_pose(rec, fAC, 0) and returns;
 * otherwise calls Actor_anim_tick_b(obj).
 */
void St0d_run_scene_animation_actor(ObjHdr *obj) {
    u32 animation;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->prev_anim_id = ((StgRec *)obj)->anim_id;
    Stg_step_scene_animation((StgRec *)obj, (s32)PS1_A(D_800C4C48), (StgInitA *)((StgRec *)obj)->f4E0);
    St0d_step_model_row_script_7E((StgRec *)obj, (StgInitA *)((StgRec *)obj)->f4E0);
    animation = (u8)((StgRec *)obj)->anim_id; /* NEEDED: unsigned animation byte; without the cast, 1 differing line (lb instead of lbu). */
    if (animation != ((StgRec *)obj)->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32)animation, 0);
        return;
    }
    Actor_anim_tick_b(obj);
}

void Stg_start_first_script_cursor_c(void *unused, StgInitA *init, s32 index);

/* Steps the object's animation script from the scene phase/tick, moving or turning it and selecting scripts as f08 advances. */
void Stg_step_scene_animation(StgRec *rec, s32 scene, StgInitA *init) {
    StgPos32Arr fixed_step;
    StgPosArr position_step;

    switch (rec->f08) {
    case 0:
        rec->f00 |= 2;
        Table_lookup_entry_stage((u8 *)rec, NULL);
        rec->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
        rec->f15E = 0x4210;
        rec->anim_id = 1;
        rec->f78 = 0;
        rec->prev_anim_id = 0xFF;
        Stg_start_first_script_cursor_c(rec, init, 0);
        rec->f08 = rec->f08 + 1;
        break;
    case 1:
        Actor_move_by_heading((u8 *)rec, 0x2E, 0, 0);
        if (PS1_P(SceneRec, scene)->record_frames >= 0xD) {
            rec->f56 = rec->f56 - 0x16;
        }
        if (PS1_P(SceneRec, scene)->record_frames == 0x20) {
            rec->anim_id = 2;
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 2:
        if (rec->fA4 < 0x11U) {
            Offset_rotate_y(fixed_step.values, rec->f56 - 0x1B8, 0x2E, 0, 0);
            Math_round_fixed_to_s16(fixed_step.values, position_step.values);
            rec->pos.x = rec->pos.x + position_step.point.x;
            rec->pos.z = rec->pos.z + position_step.point.z;
            ((StgMove *)rec)->fix.x += fixed_step.point.x;
            ((StgMove *)rec)->fix.z += fixed_step.point.z;
        }
        if (PS1_P(SceneRec, scene)->second_selector == 4) {
            s32 scene_tick = PS1_P(SceneRec, scene)->record_frames;
            if (scene_tick == 0x69) {
                Stg_start_first_script_cursor_c(rec, init, 1);
                return;
            }
            if (scene_tick == 0xB4) {
                rec->anim_id = 3;
                rec->f08 = rec->f08 + 1;
            }
        }
        break;
    case 3: {
        SceneRec *scene_rec;

        if (rec->fA4 == 0x19) {
            Stg_start_first_script_cursor_c(rec, init, 2);
        } else if (rec->fA4 == 0x1A) {
            Stg_start_first_script_cursor_c(rec, init, 3);
        }
        scene_rec = PS1_P(SceneRec, scene);
        if (STG_GET_BYTE_PAIR_HALF(scene_rec->first_selector, scene_rec->second_selector) == 1) {
            rec->f08 = rec->f08 + 1;
        }
        break;
    }
    case 4:
        if (PS1_P(SceneRec, scene)->second_selector == 1) {
            switch (PS1_P(SceneRec, scene)->record_frames) {
            case 0x78:
            case 0xB4:
            case 0x10E:
                Stg_start_first_script_cursor_c(rec, init, 4);
                return;
            case 0x118:
                rec->f08 = rec->f08 + 1;
                break;
            }
        }
        break;
    case 5:
        if ((PS1_P(SceneRec, scene)->second_selector == 2) && (PS1_P(SceneRec, scene)->record_frames == 1)) {
            rec->anim_id = 6;
            init->anim_entry = 0;
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 6:
        rec->prev_anim_id = 0xFF;
        if (PS1_P(SceneRec, scene)->second_selector == 2) {
            s32 scene_tick = PS1_P(SceneRec, scene)->record_frames;
            if ((scene_tick == 0x23) || (scene_tick == 0x46)) {
                Stg_start_first_script_cursor_c(rec, init, 4);
                return;
            }
            if (scene_tick == 0x96) {
                rec->f08 = rec->f08 + 1;
            }
        }
        break;
    case 7:
        if ((PS1_P(SceneRec, scene)->second_selector == 2) && (PS1_P(SceneRec, scene)->record_frames == 0xE6)) {
            rec->anim_id = 4;
            init->anim_entry = 0;
            Stg_start_first_script_cursor_c(rec, init, 5);
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 8:
        if (rec->fA7 == -1) {
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 9:
        Stg_start_first_script_cursor_c(rec, init, 5);
        rec->f08 = rec->f08 + 1;
        break;
    case 10:
        break;
    }
}

extern u32 St0d_first_script_cursor_scripts_c[];
/* Starts a script on init by setting fE and fC to 0, fD to -1 and the word f04 to
 * St0d_first_script_cursor_scripts_c[index]. The first parameter is unused. */
/* Starts the first script cursor: clear fE and fC, set fD to -1, and select the indexed script word for f04. */
void Stg_start_first_script_cursor_c(void *unused, StgInitA *init, s32 index) {
    init->first_index = 0;
    init->first_value = 0;
    init->first_previous = -1;
    init->first_script = St0d_first_script_cursor_scripts_c[index];
}


/* Steps one script cursor of sub, with the script at the word f04 and the index in fE. It reads
 * the byte at index + 1; when that byte is not 0x7E it sets fE to 0 if the byte is 0x7F and to
 * index + 1 otherwise. It stores the byte at the new index in fC, and when (s8)fC differs from fD
 * calls Model_rows_copy_with_delta(rec->f88, 0xC000B, Math_pack_divmod_scaled((s8)fC, 0x1F, 0x21, 8)); fD is then set to
 * (s8)fC in every case. */
void St0d_step_model_row_script_7E(StgRec *rec, StgInitA *sub) {
    s8 idx;
    s32 next;
    u32 b;

    idx = sub->first_index;
    /* matching form: `sub->f04` read twice (cached in a local: 7 differing lines, 188 -> 184 B) */
    next = (s8)PS1_P(u8, sub->first_script)[idx + 1];
    if (next != 0x7E) {
        if (next == 0x7F) {
            sub->first_index = 0;
        } else {
            sub->first_index = idx + 1;
        }
    }
    b = PS1_P(u8, sub->first_script)[(s8)sub->first_index];
    sub->first_value = b;
    if ((s8)b != sub->first_previous) {
        Model_rows_copy_with_delta(rec->f88, 0xC000B, Math_pack_divmod_scaled((s8)b, 0x1F, 0x21, 8));
    }
    sub->first_previous = sub->first_value;
}

extern u32 St0d_bob_variant_frame_updates[];
/* ObjCallR handler (objhdr.h): no result. */
void Stg_variant_dispatch(ObjHdr *h) {
    /* PS1-layout: the second argument is the record's bytes from +0xCC on */
    PS1_FN(StgFn2, St0d_bob_variant_frame_updates[((StgRec *)h)->f03])((StgRec *)h, (s32 *)((u8 *)(StgRec *)h + 0xCC));
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern VECTOR St0d_shared_actor_scale;
extern u32 St0d_bob_accelerate_state_handlers[];

/* Saves pos, fix and rot into pos2, fix2 and rot2, calls the handler St0d_bob_accelerate_state_handlers[f08](rec, sub),
 * builds the matrix at +0x8C with RotMatrixYXZ from rot and scales it with ScaleMatrix by the
 * vector copied from St0d_shared_actor_scale, copies 8 bytes from +0x14 to +0xAC and calls Hit_queue_test(rec,
 * 1, -1, 0). */
void Stg_bob_accelerate_frame_update(StgRec *rec, s32 *sub) {
    StgMove *m = (StgMove *)rec;
    VECTOR scale;
    MATRIX *mtx;

    scale = St0d_shared_actor_scale;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    PS1_FN(StgFn2, St0d_bob_accelerate_state_handlers[rec->f08])(rec, sub);
    mtx = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&m->rot, mtx);
    ScaleMatrix(mtx, &scale);
    *(Bytes8 *)((u8 *)rec + 0xAC) /* PS1-layout */ = *(Bytes8 *)((u8 *)rec + 0x14) /* PS1-layout */;
    Hit_queue_test((u8 *)rec, 1, -1, 0U);
}

extern s8 Game_stage[];
void Table_lookup_entry_alt(u8 *, u8 *);
/* Sets the bobbing record up (base height = pos.y) and takes two effect records; the same function as the st0b copy
 * (identical asm: tools/families.py). */
void Stg_bob_init_spawn_fx_pair(StgRec *rec, s32 *sub) {
    StgFx *fx;
    u16 *halves = (u16 *)sub; /* the table's StgFn2 passes the record's sub-record as s32 *; its first two halfwords are used here */

    rec->f00 |= 6;
    if (Game_stage[0] == STAGE_BOAT_SHOP) {
        Table_lookup_entry_alt((u8 *)rec, NULL);
    } else {
        Table_lookup_entry_stage((u8 *)rec, NULL);
    }
    rec->fB4 = 0x808080;
    rec->f10 = 0;
    halves[0] = 0;
    halves[1] = rec->pos.y;
    rec->vel_x = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 0;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
        fx->f0D = 0;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 1;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    rec->f08++;
}

extern s16 D_800BBCF8[];
/* Switch on f09 of the record, with h an array of halfwords and the scene word at +0x10 of
 * D_800C4C48 read as an s32. Case 0 sets pos.y to h[1] plus ((D_800BBCF8[h[0] & 0x3F] * 5) >> 12),
 * does h[0] += 1 and sets fix.y to pos.y << 16. Case 1 sets f0C = 1, pos.y = h[1] and fix.y = h[1]
 * << 16 and does f09 += 1, then falls through into case 2. Case 2, when f44 < 0x190, adds 8 to
 * f44; then when the scene word minus 0x14 is below 0x64 as an unsigned value it adds 8 to f56,
 * and otherwise when the scene word is 0x78 does f09 += 1. Case 3, when f44 < 0x300, adds 0x10 to
 * f44. After the switch, on every call, it calls Actor_move_by_heading(rec, f44, 0, 0) and
 * Math_round_fixed_to_s16(fix, pos). */
void Stg_bob_accelerate_step(StgRec *r, s32 *h) {
    SceneRec *scene = (SceneRec *)D_800C4C48; /* the scene counter word f10 is read as an s32 */
    u32 base_y;

    switch (r->f09) {
    case 0:
        ((StgMove *)r)->pos.y = ((u16 *)h)[1] + ((D_800BBCF8[((u16 *)h)[0] & 0x3F] * 5) >> 12);
        ((u16 *)h)[0] = ((u16 *)h)[0] + 1;
        ((StgMove *)r)->fix.y = (u32)((StgMove *)r)->pos.y << 16;
        break;
    case 1:
        r->f0C = 1;
        base_y = ((u16 *)h)[1];
        ((StgMove *)r)->pos.y = base_y;
        ((StgMove *)r)->fix.y = (u32)base_y << 16;
        r->f09++;
        /* fall through */
    case 2:
        if (r->vel_x < 0x190) {
            r->vel_x += 8;
        }
        if ((u32)(scene->record_frames - 0x14) < 0x64) {
            r->f56 += 8;
        } else if (scene->record_frames == 0x78) {
            r->f09++;
        }
        break;
    case 3:
        if (r->vel_x < 0x300) {
            r->vel_x += 0x10;
        }
        break;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
}

void Stg_actor_queue_near_pair(StgRec *rec, s32 *sub_words);
extern u32 St0d_aim_state_handlers[];

/* Saves pos, fix and rot into pos2, fix2 and rot2, calls the handler St0d_aim_state_handlers[f08](rec, the
 * sub-record at +0xCC), builds the matrix at +0x8C with RotMatrixYXZ from rot and scales it with
 * ScaleMatrix by the vector copied from St0d_shared_actor_scale, copies 8 bytes from +0x14 to +0xAC and calls
 * Hit_queue_test(rec, 1, -1, 0). It then calls Stg_actor_queue_near_pair(rec, the sub-record) and sets the word
 * at fBC and the field fC4 to 0. */
void Stg_aim_frame_update(StgRec *rec, s32 *unused) {
    StgMove *m = (StgMove *)rec;
    VECTOR scale;
    MATRIX *mtx;
    s32 *sub;

    scale = St0d_shared_actor_scale;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    sub = (s32 *)((u8 *)rec + 0xCC); /* PS1-layout */
    PS1_FN(StgFn2, St0d_aim_state_handlers[rec->f08])(rec, sub);
    mtx = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&m->rot, mtx);
    ScaleMatrix(mtx, &scale);
    *(Bytes8 *)((u8 *)rec + 0xAC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    Hit_queue_test((u8 *)rec, 1, -1, 0U);
    Stg_actor_queue_near_pair(rec, sub);
    *(u32 *)&rec->fBC = 0; /* PS1-layout */
    rec->fC4 = 0;
}

/* The four halfwords an aim record copies from the table entry it points to (PS1-layout, entry offsets 2..0xB). */
typedef struct {
    s16 warp;        /* 0x00 */
    s16 x;        /* 0x02 */
    s16 z;        /* 0x04 */
    u16 yaw;        /* 0x06 */
    u16 frames;        /* 0x08 */
    u16 link;        /* 0x0A */
} StgAimSrc;
PS1_LAYOUT(StgAimSrc, 0xC);
/* The sub-record at +0xCC of a record, as the aim step sees it: the halfword copies at 4..0xC, the per-step deltas at 0x18, 0x1C and 0x24, the entry address at 0x2C (PS1-layout). */
typedef struct {
    u8 pad0[0x4];
    u16 frames_left;        /* 0x04 */
    s16 target_vel_x;        /* 0x06 */
    s16 target_vel_z;        /* 0x08 */
    s16 target_yaw;        /* 0x0A */
    s16 link;        /* 0x0C */
    u8 pad0E[0x2];
    s32 vel_x_fix;        /* 0x10 */
    s32 vel_z_fix;        /* 0x14 */
    s32 vel_x_step;        /* 0x18 */
    s32 vel_z_step;        /* 0x1C */
    s32 yaw_fix;        /* 0x20 */
    s32 yaw_step;        /* 0x24 */
    u32 rowtab;        /* 0x28, address of a record (PS1_P) */
    u32 path_entry;        /* 0x2C */
} StgAimRec;
PS1_LAYOUT(StgAimRec, 0x30);
#define HIT_DAMAGE_MASK 0xFFFFFF /* the damage: the low 24 bits of a hit word, not an OT link */
extern StgAimSrc St0d_aim_second_path[];
extern s32 Player_work_fix[]; /* Player_work + 0x1C: [0] fix.x, [2] fix.z, [6] fix2.x, [8] fix2.z */
void Stg_aim_load_path_step(StgRec *rec, StgAimRec *aim);
extern u8 St0d_aim_path_variant1[];
extern u8 St0d_aim_path_default[];
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word);
#ifdef NON_MATCHING
/* Starts the aim state (state 0): sets mask 6 in f00, runs Table_lookup_entry_stage(rec, 0), sets f44 = 0x100, the colour 0x808080, clears f10 f46 f48, and gives
 * the aim record (aim) the start position f44/f48/f56 * 0x10000 and the entry table that f03 picks (1: St0d_aim_path_variant1, else St0d_aim_path_default). Stg_aim_load_path_step loads
 * the first entry. The two effect slots (Pool_take_small_effect) get kind 1, f2 0x15, f3 0/1 and the owner's f01, and Stg_rowtab_create makes the row table
 * on the position at +0x14. The state counter f08 advances. */
void Stg_aim_state_start(StgRec *rec, s32 *sub) {
    StgAimRec *aim = (StgAimRec *)sub; /* the table calls it with an s32 * */
    StgFx *fx;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->vel_x = 0x100;
    rec->fB4 = 0x808080;
    rec->f10 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    aim->vel_x_fix = rec->vel_x * 0x10000;
    aim->vel_z_fix = rec->vel_z * 0x10000;
    aim->yaw_fix = rec->f56 * 0x10000;
    if (rec->f03 == 1) {
        aim->path_entry = PS1_A(St0d_aim_path_variant1);
    } else {
        aim->path_entry = PS1_A(St0d_aim_path_default);
    }
    Stg_aim_load_path_step(rec, aim);
    *(u32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout */
    rec->fC0 = 0;
    rec->fC4 = 0;
    *(u32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 0;
        fx->f0D = 0;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->kind = 0x15;
        fx->flag = 1;
        fx->f3 = 1;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    aim->rowtab = PS1_A(Stg_rowtab_create(rec, 2, PS1_A(&rec->pos)));
    rec->f09 = 0;
    rec->f08++;
}
#else
/* PS1EXACT(M37 R2): Save the same position address in both stack words before creating the row table. */
void Stg_aim_state_start(StgRec *rec, s32 *sub) {
    StgAimRec *aim = (StgAimRec *)sub; /* the table calls it with an s32 * */
    StgFx *fx;
    s32 row_pos[2];

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->vel_x = 0x100;
    rec->fB4 = 0x808080;
    rec->f10 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    aim->vel_x_fix = rec->vel_x * 0x10000;
    aim->vel_z_fix = rec->vel_z * 0x10000;
    aim->yaw_fix = (u32)(s32)rec->f56 << 16;
    if (rec->f03 == 1) {
        aim->path_entry = PS1_A(St0d_aim_path_variant1);
    } else {
        aim->path_entry = PS1_A(St0d_aim_path_default);
    }
    Stg_aim_load_path_step(rec, aim);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout */
    rec->fC0 = 0;
    rec->fC4 = 0;
    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 0;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
        fx->f0D = 0;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 1;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    row_pos[1] = PS1_A(&rec->pos);
    row_pos[0] = row_pos[1];
    aim->rowtab = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
    rec->f09 = 0;
    rec->f08++;
}
#endif

extern u8 St0d_aim_second_path_trigger_pos[];
s32 Math_horizontal_distance(s16 *, s16 *);
extern u16 St0d_aim_second_path_initial_f04;
extern u16 D_800C1C84;
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);
extern s16 D_800C1B6C;
extern u16 D_800C1B6E;
/* State 1 of the aim object (table St0d_aim_state_handlers; state 0 Stg_aim_state_start): follows its path table and carries the player.
 * One step of an aim record: the countdown f04 runs out and the record takes the next table entry (its target position and angle: Stg_aim_load_path_step sets
 * the per-step deltas); an entry whose first halfword is set also moves the record and the player by the difference to the entry's position. The
 * deltas then advance the aim position and the record's position and heading, which Actor_move_by_heading applies. The record's first step from its start
 * (f09 == 0) near St0d_aim_second_path_trigger_pos starts the table. A hit on either damage word (a 24-bit amount with a hit flag in 0x1C000000) takes the larger from the
 * health D_800C1B6C, outside the pause (D_800C1C84), and sets bit 0 of byte +0xC of the record at f28 once health is down to half the maximum.
 * The same function as st0b's Stg_aim_state_follow_path (identical asm: tools/families.py). */
void Stg_aim_state_follow_path(StgRec *rec, s32 *sub) {
    StgAimRec *aim = (StgAimRec *)sub; /* the table calls it with an s32 * */
    StgAimSrc *entry;
    StgAimSrc *first;
    s16 next; /* s16 needed: s32 is 37 differing lines, 956 -> 952 B */
    s32 dmg;
    s32 dx;
    s32 dz;
    s32 hitA;
    s32 hitB;

    hitA = 0;
    aim->frames_left = aim->frames_left - 1;
    hitB = 0;
    /* f04 is re-read (u16 field, tested as s16): cached in a local, 20 differing lines, 956 -> 952 B */
    if ((s16)aim->frames_left <= 0) {
        if ((s16)aim->frames_left == 0) {
            aim->vel_x_fix = (u32)(s32)aim->target_vel_x << 16;
            aim->vel_z_fix = (u32)(s32)aim->target_vel_z << 16;
            aim->yaw_fix = (u32)(s32)aim->target_yaw << 16;
            next = aim->link;
            if (next < 0) {
                if (next != -1) {
                    aim->path_entry = PS1_A(St0d_aim_second_path) + (next & 0x7F) * 0xC;
                }
            } else {
                aim->path_entry += 0xC;
            }
        }
        entry = PS1_P(StgAimSrc, aim->path_entry);
        if (entry->warp != 0) {
            dx = (entry->x - rec->pos.x) << 16;
            dz = (entry->z - rec->pos.z) << 16;
            ((StgMove *)rec)->fix.x += dx;
            ((StgMove *)rec)->fix.z += dz;
            ((StgMove *)rec)->fix2.x += dx;
            ((StgMove *)rec)->fix2.z += dz;
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
            Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
            Player_work_fix[0] += dx;
            Player_work_fix[2] += dz;
            Player_work_fix[6] += dx;
            Player_work_fix[8] += dz;
            Math_round_fixed_to_s16(PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->fix.values, PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->pos.values); /* Player_work base from the PS1 address of its fix field. */
            Math_round_fixed_to_s16(PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->fix2.values, PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->pos2.values);
            aim->path_entry += 0xC;
        }
        Stg_aim_load_path_step(rec, aim);
    }
    aim->vel_x_fix += aim->vel_x_step;
    rec->vel_x = aim->vel_x_fix >> 16;
    aim->vel_z_fix += aim->vel_z_step;
    rec->vel_z = aim->vel_z_fix >> 16;
    aim->yaw_fix += aim->yaw_step;
    rec->f56 = aim->yaw_fix >> 16;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, rec->vel_z);
    if (rec->f09 == 0 && (u32)Math_horizontal_distance(&rec->pos.x, (s16 *)St0d_aim_second_path_trigger_pos) < 0x40) {
        first = St0d_aim_second_path;
        aim->path_entry = PS1_A(first);
        if (first->warp != 0) {
            aim->frames_left = St0d_aim_second_path_initial_f04;
        } else {
            Stg_aim_load_path_step(rec, aim);
        }
        rec->f09++;
    }
    /* fBC is re-read, not cached in a local: the local puts the mask constant after the load, 42 differing lines, 956 -> 964 B */
    if ((*(s32 *)((u8 *)rec + 0xBC) & HIT_DAMAGE_MASK) != 0 && (*(s32 *)((u8 *)rec + 0xBC) & 0x1C000000)) { /* PS1-layout: the hit word at +0xBC */
        hitA = *(s32 *)((u8 *)rec + 0xBC) & HIT_DAMAGE_MASK; /* PS1-layout */
    }
    dmg = rec->fC4;
    if ((dmg & HIT_DAMAGE_MASK) != 0 && (dmg & 0x1C000000)) {
        hitB = dmg & HIT_DAMAGE_MASK;
    }
    if (hitA < hitB) {
        hitA = hitB;
    }
    if (hitA != 0 && D_800C1C84 == 0) {
        Camera_set_shake_from_distance(0x1E, 0x400, 0x2800, &rec->pos.x);
        D_800C1B6C -= hitA;
        if (D_800C1B6C < 0) {
            D_800C1B6C = 0;
        }
        if (((s16)D_800C1B6E / 2) >= D_800C1B6C) {
            *(u8 *)(PS1_P(u8, aim->rowtab) + 0xC) |= 1; /* PS1-layout: byte +0xC of the record at f28 */
        }
    }
}

/* Loads the aim path entry at aim->f2C: its frame count into f04, its target x, z and angle into f06, f08 and f0A, and its link
 * halfword into f0C. Then sets the 16.16 per-frame deltas toward the target over f04 frames: f18 (x), f1C (z) and f24 (the
 * angle difference wrapped to a signed 12-bit turn). Called by Stg_aim_state_start and Stg_aim_state_follow_path. */
void Stg_aim_load_path_step(StgRec *rec, StgAimRec *aim) {
    StgAimSrc *src;
    s32 a;

    src = PS1_P(StgAimSrc, aim->path_entry);
    aim->frames_left = src->frames;
    aim->target_vel_x = src->x;
    aim->target_vel_z = src->z;
    aim->target_yaw = src->yaw;
    aim->link = src->link;
    /* f04 is re-read and divided by as s16 (a u16 field): cached in a local, 21 differing lines, 332 -> 320 B */
    aim->vel_x_step = (s32)((u32)(aim->target_vel_x - rec->vel_x) << 0x10) / (s16)aim->frames_left;
    aim->vel_z_step = (s32)((u32)(aim->target_vel_z - rec->vel_z) << 0x10) / (s16)aim->frames_left;
    a = (aim->target_yaw - rec->f56) & 0xFFF;
    if (a >= 0x801) {
        a -= 0x1000;
    }
    if (a < -0x800) {
        a = 0x1000 - a;
    }
    aim->yaw_step = (s32)((u32)a << 0x10) / (s16)aim->frames_left;
}

/* When mask 0x01 of f00 is set, copies pos (at +0x14) to sub+0x38 and then sub+0x38 to sub+0x30,
 * subtracts 0x280 from the y of sub+0x38, and calls Nearobj_append_single(sub+0x30, 0x100, 0, 0, f01,
 * rec+0xBC, 0x02000000, 0, 0) and Nearobj_append_single(sub+0x38, 0x60, 0, 0, f01, rec+0xC4, 0x02000000,
 * 0, 0). */
void Stg_actor_queue_near_pair(StgRec *rec, s32 *sub_words) {
    u8 *sub = (u8 *)sub_words;

    if (rec->f00 & 1) {
        *(StgPos *)(sub + 0x38) = rec->pos; /* PS1-layout: the second point at sub+0x38 */
        *(StgPos *)(sub + 0x30) = *(StgPos *)(sub + 0x38); /* PS1-layout */
        ((StgPos *)(sub + 0x38))->y -= 0x280;
        Nearobj_append_single(sub + 0x30 /* PS1-layout */, 0x100, 0, 0, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */, 0x02000000, 0, 0); /* PS1-layout */
        Nearobj_append_single(sub + 0x38 /* PS1-layout */, 0x60, 0, 0, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, 0x02000000, 0, 0); /* PS1-layout */
    }
}

extern u32 St0d_hover_bob_state_handlers[];

/* Per-frame step of a hovering stage object (slot 3 of the variant table St0d_bob_variant_frame_updates; the st0b copy's code): saves the previous position, fixed-point position and rotation,
 * runs the state handler St0d_hover_bob_state_handlers[f08] with the block bob, then sets the y position to bob's second halfword plus a sway
 * taken from D_800BBCF8 indexed by the 6-bit counter in bob's first halfword (times 5, shifted right 12), counts that counter
 * up, rebuilds the fixed-point position, builds the matrix at +0x8C from the rotation scaled by St0d_shared_actor_scale, copies 8 bytes
 * from +0x14 to +0xAC and calls Hit_queue_test (1, -1, 0), which queues a hit test only when bit 0 or 1 of the
 * object's first byte is set. */
void Stg_hover_bob_frame_update(StgRec *obj, s32 *bob) {
    StgMove *m = (StgMove *)obj;
    VECTOR scale;
    MATRIX *mat;

    scale = St0d_shared_actor_scale;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    PS1_FN(StgFn2, St0d_hover_bob_state_handlers[obj->f08])(obj, bob);
    m->pos.y = ((u16 *)bob)[1] + ((D_800BBCF8[((u16 *)bob)[0] & 0x3F] * 5) >> 12);
    ((u16 *)bob)[0] = ((u16 *)bob)[0] + 1;
    mat = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    m->fix.x = (u32)m->pos.x << 16;
    m->fix.y = (u32)m->pos.y << 16;
    m->fix.z = (u32)m->pos.z << 16;
    RotMatrixYXZ((SVECTOR *)&m->rot, mat);
    ScaleMatrix(mat, &scale);
    *(Bytes8 *)((u8 *)obj + 0xAC) /* PS1-layout */ = *(Bytes8 *)((u8 *)obj + 0x14) /* PS1-layout */;
    Hit_queue_test((u8 *)obj, 1, -1, 0U);
}

extern u8 St0d_hover_bob_reach_box[];
/* Sets mask 0x06 in f00, then calls Table_lookup_entry_alt(rec, 0) when Game_stage[0] == STAGE_BOAT_SHOP and
 * Table_lookup_entry_stage(rec, 0) otherwise. Sets fB4 = 0x808080, f10 to the PS1 address of St0d_hover_bob_reach_box, f0C
 * = 0 and f0E = 1, the halfwords h[0] = 0 and h[1] = pos.y, f44, f46 and f48 = 0 and f09 = 0, and
 * does f08 += 1. */
void Stg_hover_bob_init(StgRec *rec, s32 *h) {
    s16 *halves = (s16 *)h;
    rec->f00 |= 6;
    if (Game_stage[0] == STAGE_BOAT_SHOP) {
        Table_lookup_entry_alt((u8 *)rec, 0);
    } else {
        Table_lookup_entry_stage((u8 *)rec, NULL);
    }
    rec->fB4 = 0x808080;
    rec->f10 = (s32)PS1_A(&St0d_hover_bob_reach_box);
    rec->f0C = 0;
    rec->f0E = 1;
    halves[0] = 0;
    halves[1] = rec->pos.y;
    rec->vel_x = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f09 = 0;
    rec->f08++;
}

INCLUDE_RODATA("asm/us/ovl/st0d/nonmatchings/boat_shop_scenes", St0d_shared_actor_scale);
