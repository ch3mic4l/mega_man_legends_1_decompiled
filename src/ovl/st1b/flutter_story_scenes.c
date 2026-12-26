/* st1b (ST1B.BIN): STAGE_CARDON_FOREST_FLUTTER, the game's save label "Cardon Forest" (docs/stages.md). */
#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgreq_ids.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
#include "ovl/st1b_decls.h"
#include "ovl/stgrect.h"

/* Empty callback in the type-zero scene row at D_8010C560 + 4.
 * Its handler word is followed by the type-0xFF end row. */
void Flutter_idle_scene_row_00(void) {

}

/* Empty. */
void func_80100224(void) {

}

/* If f08 != 0xFF: calls (the table at the address in fA4)[1](rec). A copy of main Scene_run_takeoff_handler (user 2026-11-24
 * rule: a behaviour name); st1b's first copy by address (suffix rule). */
void Stg_run_row_handler(StgHdlRec *obj) {
    if (obj->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->script_record)[1])(obj);
    }
}

extern s16 Fade_timer;
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* After the scene transition is ready, sets story flag 0x22D and
 * submits the request for Uptown entry 1. */
void Flutter_finish_uptown_departure(StgRec *scene) {
    switch (scene->f04) {
    case 0:
        Fade_start_task(0xA);
        scene->f04 = scene->f04 + 1;
        return;
    case 1:
        if (Fade_timer == 0) {
            Sce_flag_set(0x22D);
            scene->f04 = scene->f04 + 1;
        }
        return;
    case 2:
        D_800C356C = 2; /* stored first: the 2 is then loaded before the stage bytes, as the original has it */
        Stage_request_stage = 8;
        Stage_request_entry = 1;
        D_800C3560 = -0x100;
        D_800C3562 = -1;
        D_800C3564 = 0x80;
        D_800C356A = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        scene->f00 = 0;
        break;
    }
}

extern s32 Camera_motion_pos_x, Camera_motion_pos_y, Camera_motion_pos_z, Camera_motion_angle_x, Camera_motion_angle_y, Camera_motion_angle_z;

/* Saves the player transform, locks player control and positions the
 * camera before advancing to the first Flutter dialogue state. */
void Flutter_begin_scene_dialogue(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 px, py, pz;

    if (Actor_end_check(Player_work) != 0) {
        player->kind = 3;
        player->f09 = 1;
        player->savedRot.y = 0xB2C;
        player->fBD |= 0x10; /* store order kept for the match: the read-modify-write sits before the two zero stores */
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        /* the (u16) casts keep the original lhu loads; plain signed loads change three lines */
        px = (u16)player->pos.x;
        player->savedPos.x = px;
        py = (u16)player->pos.y; /* (u16): the original lhu; a plain signed load changes one line */
        player->savedPos.y = py;
        pz = (u16)player->pos.z; /* (u16): the original lhu; a plain signed load changes one line */
        player->savedPos.z = pz;
        player->savedFix.x = (u32)px << 0x10;
        player->savedFix.y = (u32)py << 0x10;
        player->savedFix.z = (u32)pz << 0x10;
        Camera_init_scene_motion(0, 0, 0);
        Camera_motion_pos_x = 0xFFEE0000;
        PC_HOOK(interp_event, 35);
        Camera_motion_pos_y = 0xFF690000;
        Camera_motion_pos_z = 0xFFCC0000;
        Camera_motion_angle_x = 0x10000000;
        Camera_motion_angle_y = 0;
        Camera_motion_angle_z = 0;
        scene->f05 = 0;
        scene->f06 = 0;
        scene->f07 = 0;
        scene->f04 = scene->f04 + 1;
    }
}

void Camera_reset_to_player(void);
extern s8 D_800A395C;
extern u8 Camera_eye_object[]; /* an object record (PS1-layout) */
extern u8 Stage_request[];

/* The request record at Stage_request (PS1-layout, the same bytes as st0d's St0dReq). */
typedef struct {
    u8 pad00[0x8];
    s16 h08;     /* 0x08 */
    s16 h0A;     /* 0x0A */
    s16 h0C;     /* 0x0C */
    u8 pad0E[0x4];
    u16 ang;     /* 0x12, D_800C356A */
    s8 mode;     /* 0x14, D_800C356C */
    s8 b15;      /* 0x15, D_800C356D */
    u8 b16;      /* 0x16, Stage_request_stage */
    u8 b17;      /* 0x17, Stage_request_entry */
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St1bReq;
PS1_LAYOUT(St1bReq, 0x1A);

/* Runs the dialogue and camera movement for this Flutter scene.
 * Requests re-entry at Flutter entry 7, then plays the final message. */
void Flutter_step_scene_dialogue(StgRec *scene) {
    u8 *camera = Camera_eye_object; /* PS1-layout */
    St1bReq *request = (St1bReq *)Stage_request;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            Moji_start_stage_message(0, 0xA);
            scene->f05++;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            player->kind = 3;
            player->f09 = 1;
            player->f448 = 0x30;
            player->f168 = 0xC;
            player->f169 = 0xC;
            player->fBD |= 0x10;
            scene->f10 = 8;
            scene->f05++;
        }
        break;
    case 2:
        *(u32 *)(camera + 0x40) += 0xFF658000; /* PS1-layout */
        *(u32 *)(camera + 0x10) += 0xFFE74000; /* PS1-layout */
        *(u32 *)(camera + 0x14) += 0x52000; /* PS1-layout */
        *(u32 *)(camera + 0x18) += 0xFFF7A000; /* PS1-layout */
        if (--scene->f10 == 0) {
            *(u32 *)(camera + 0x10) = 0xFF280000; /* PS1-layout */
            *(u32 *)(camera + 0x14) = 0xFF920000; /* PS1-layout */
            *(u32 *)(camera + 0x18) = 0xFF890000; /* PS1-layout */
            *(u32 *)(camera + 0x40) = 0x0B2C0000; /* PS1-layout */
            Moji_start_stage_message(0, 0xB);
            scene->f05++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            request->mode = 1; /* stored first: the constant 1 then takes v1 ahead of the other constants (fixed store order) */
            request->b16 = 0x1B;
            request->b17 = 7;
            request->h08 = 0xC1;
            request->h0A = -1;
            request->h0C = -0x101;
            request->ang = 0;
            request->b15 = 0;
            request->b19 = 9;
            request->b18 = 1;
            scene->f05++;
        }
        break;
    case 4:
        if (request->mode == 2) {
            request->mode++;
            D_800A395C = 1;
            Camera_reset_to_player();
            scene->f05++;
        }
        break;
    case 5:
        if (request->mode == 0) {
            Moji_start_stage_message(0, 0x2D);
            player->f448 = 0;
            player->f168 = 0;
            player->f169 = 0;
            scene->f05++;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            scene->f05++;
        }
        break;
    case 7:
        scene->f05 = 0;
        scene->f04++;
        break;
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Actor_work_clear(u8 *);

/* Clears the player's actor work, queues the CD command
 * and clears the scene record's flags to end the dialogue. */
void Flutter_end_scene_dialogue(StgRec *scene) {
    Actor_work_clear(Player_work);
    Cd_enqueue_2(0, 1, 0);
    scene->f00 = 0;
}

extern u32 Flutter_scene_dialogue_handlers[];

/* Runs the handler of a stage record: calls the function that the table Flutter_scene_dialogue_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, Flutter_scene_dialogue_handlers[obj->f04])(obj);
}

/* Stores the addresses of Flutter_pool_20_handler_rows, Flutter_pool_40_handler_rows, St1b_pool_60_handlers, Flutter_stage_effect_kind_handlers, Flutter_pool_C0_handlers and St1b_pool_E0_handlers to the scratchpad words at +0x58, +0x5C, +0x60, +0x64, +0x68 and +0x6C; D_800B5320 = 0. */
void Stg_install_object_tables(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(Flutter_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(Flutter_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St1b_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(Flutter_stage_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(Flutter_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St1b_pool_E0_handlers);
    D_800B5320 = 0;
}

extern u32 Flutter_entry_backdrop_layers[];
extern u32 Flutter_entry_spawn_lists[];
extern u32 St1b_entry_scratchpad50_words[];
extern u8 Flutter_entry_environment_records[];
extern u8 Flutter_environment_blocks[];
extern u32 Flutter_entry_environment_block_indices[];
extern s8 D_800B55FE[];
extern s8 D_800B55FF[];

/* The set-up of the entry D_800C1B61 selects (the controller calls it once per entry, then its next step): the list Backdrop_load_layers gets from the overlay's table, the entry's row of the
 * rectangle table (include/ovl/stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50, then the spawn list
 * (Stage_spawn_entry_list, with the place D_800C356D), the block and record (Scene_apply_environment), Map_overlay_select_stage_row and the controller's next step (Stg_entry_finish_tracking_and_flags). Entry-specific: outside scene
 * D_800C1B62 == 0xB entries 0 and 2 set the player's f44E to 1, entry 1 also sets D_800C1B89 = 0x1B, D_800C1B8A = 1, D_800C1B8B = 0 first (the case falls into the next ones), any other
 * entry clears f44E; in scene 0xB it clears D_800C1B88, D_800C1B8B, D_800B55FE and D_800B55FF instead. */
void Stg_entry_setup(void) {
    s32 rect_off;
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    Backdrop_load_layers(PS1_P(u32, Flutter_entry_backdrop_layers[D_800C1B61[0]]));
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
    if (D_800C1B62[0] != 0xB) {
        switch (D_800C1B61[0]) {
        case 1:
            D_800C1B89[0] = 0x1B;
            D_800C1B8A[0] = 1;
            D_800C1B8B[0] = 0;
        case 0:
        case 2:
            pl->f44E = 1;
            break;
        default:
            pl->f44E = 0;
            break;
        }
    } else {
        D_800C1B88 = 0;
        D_800C1B8B[0] = 0;
        PS1_RAM_REF(s8, D_800B55FE[0]) = 0;
        D_800B55FF[0] = 0;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St1b_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, Flutter_entry_spawn_lists[D_800C1B61[0]]), D_800C356D);
    rec = D_800C1B61[0];
    Scene_apply_environment(&Flutter_environment_blocks[Flutter_entry_environment_block_indices[rec] * 8], &Flutter_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(0);
    Stg_entry_finish_tracking_and_flags();
}

/* Scene_clear_spawned_actor_tracking(); Scene_apply_area_lock_rows(Flutter_area_lock_ids, &Flutter_area_lock_flag_rows[D_800C1B62[0]]); D_800989FC = 0. */
void Stg_entry_finish_tracking_and_flags(void) {
    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows((u8 *)Flutter_area_lock_ids, (u8 *)&Flutter_area_lock_flag_rows[D_800C1B62[0]]);
    D_800989FC = 0;
}

/* If Sce_flag_test(0x1FF) == 0: if D_800C1B62[0] != 0xB: calls Flutter_area_scene_handlers[D_800C1B61[0]](D_800989F8); else Sce_flag_set(0x1FF). Then, if Sce_flag_test(0x1FF) != 0: calls (the table at the address in Flutter_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]](D_800989F8). */
void Stg_run_area_scene_handler(void) {
    if (Sce_flag_test(0x1FFU) == 0) {
        if (D_800C1B62[0] != 0xB) {
            PS1_FN(StgFnR, Flutter_area_scene_handlers[D_800C1B61[0]])((StgRec *)D_800989F8);
        } else {
            Sce_flag_set(0x1FFU);
        }
    }
    if (Sce_flag_test(0x1FFU) != 0) {
        PS1_FN(StgFn, PS1_P(u32, Flutter_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

/* If f04 == 0: Scene_spawn_list(Flutter_scene_04_0B_area_00_spawns), f04++. */
void St1b_spawn_list_D938_once(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_04_0B_area_00_spawns);
        obj->f04++;
    }
}

/* Starts scene 0x48 on the first area 1 story visit, then spawns the
 * actors for Roll's conversation. Starts scene 0x49 after her answer
 * sets flag 0x4E and the message gate clears. */
void Flutter_step_area_1_story(StgRec *entry) {

    switch (entry->f04) {
    case 0:
        if (Sce_flag_test(0x4DU) == 0) {
            Sce_flag_set(0x4DU);
            Scene_start_transition(0x48);
            return;
        }
        Scene_spawn_list(Flutter_story_area_1_spawns);
        if (Sce_flag_test(0x70U) == 0) {
            Sce_flag_set(0x70U);
            Fade_start_task(2);
        }
        entry->f04 = 1;
        return;
    case 1:
        if ((Sce_flag_test(0x4EU) != 0) && !(D_80098A58 & 0x08000000)) {
            Sce_flag_set(0x4EU);
            Scene_start_transition(0x49);
            entry->f04 = 0xFF;
        }
        break;
    }
}

/* Spawns the area 2 story list on entry. If flag 0x6F is clear,
 * releases the actors tracked in scene slots 0 through 2. */
void Flutter_setup_story_area_2(StgRec *entry) {
    if (entry->f04 == 0) {
        Scene_spawn_list(Flutter_story_area_2_spawns);
        if (Sce_flag_test(0x6F) == 0) {
            Scene_release_spawned_actor(0);
            Scene_release_spawned_actor(1);
            Scene_release_spawned_actor(2);
        }
        entry->f04++;
    }
}

/* The story area table selects this empty callback.
 * D_8010D1BC word 3. */
void Flutter_step_story_area_03_idle(StgRec *unused) {}

/* The story area table selects this empty callback.
 * D_8010D1BC word 4. */
void Flutter_step_story_area_04_idle(StgRec *unused) {}

/* The story area table selects this empty callback.
 * D_8010D1BC word 5. */
void Flutter_step_story_area_05_idle(StgRec *unused) {}

/* Starts scene 0x56 on area 6 entry when flag 0x21 is set
 * and the scene has yet to play. */
void Flutter_check_story_area_6_scene(StgRec *entry) {
    if (entry->f04 == 0) {
        if ((Sce_flag_test(0x33) == 0) && (Sce_flag_test(0x21) != 0)) {
            Scene_start_transition(0x56);
            Sce_flag_set(0x33U);
        }
        entry->f04 = 0xFF;
    }
}

/* The story area table selects this empty callback.
 * D_8010D1BC word 7. */
void Flutter_step_story_area_07_idle(StgRec *unused) {}

/* The story area table selects this empty callback.
 * D_8010D1BC word 8. */
void Flutter_step_story_area_08_idle(StgRec *unused) {}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_07_area_00_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D12C_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_07_area_00_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_07_area_01_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D12C_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_07_area_01_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_07_area_02_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D12C_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_07_area_02_spawns);
        obj->f04 = 0xFF;
    }
}

/* The area table selects this empty callback.
 * D_8010D12C word 5, D_8010D150 word 5, D_8010D198 word 5. */
void Flutter_step_area_05_idle(StgRec *unused) {}

/* Runs scene 0x56 once after flag 0x21. On other visits,
 * spawns the regular area 6 actors. */
void Flutter_setup_area_6_scene(StgRec *entry) {
    if (entry->f04 == 0) {
        if ((Sce_flag_test(0x33) == 0) && (Sce_flag_test(0x21) != 0)) {
            Scene_start_transition(0x56);
            Sce_flag_set(0x33);
        } else {
            Scene_spawn_list(Flutter_scene_07_area_05_spawns);
        }
        entry->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_07_area_07_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D12C_7(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_07_area_07_spawns);
        obj->f04 = 0xFF;
    }
}

/* The area table selects this empty callback.
 * D_8010D12C word 8, D_8010D150 word 8, D_8010D174 word 8, D_8010D198 word 8. */
void Flutter_step_area_08_idle(StgRec *unused) {}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_07_area_08_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D150_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_07_area_08_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_08_area_01_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D150_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_08_area_01_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_08_area_02_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D150_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_08_area_02_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_09_area_00_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D174_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_09_area_00_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_09_area_01_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D174_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_09_area_01_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_09_area_02_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D174_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_09_area_02_spawns);
        obj->f04 = 0xFF;
    }
}

/* Area step with nothing to spawn: while f04 is 0, sets f04 to 0xFF, the done mark that the spawn-once
 * steps (St<unit>_spawn_list_set_FF_*) set after Scene_spawn_list. Area step table: D_8010D174 slot 5. */
void Stg_area_step_mark_done(StgRec *obj) {
    if (obj->f04 == 0) {
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_07_area_07_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D174_7(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_07_area_07_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_0A_area_00_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D198_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_0A_area_00_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_0A_area_01_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D198_1(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_0A_area_01_spawns);
        obj->f04 = 0xFF;
    }
}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list Flutter_scene_0A_area_02_spawns with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St1b_spawn_list_set_FF_D198_2(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(Flutter_scene_0A_area_02_spawns);
        obj->f04 = 0xFF;
    }
}

/* Checks the departure and return flags on the first entry step.
 * Spawns the departure setup or starts scene 0x54. */
s32 Flutter_check_uptown_return_scene(StgRec *trigger) {
    if (trigger->f04 == 0) {
        if (Sce_flag_test(0x235U) != 0) {
            Sce_flag_set(0x7E2U);
            Sce_flag_set(0x7E3U);
            Sce_flag_set(0x7E4U);
            Sce_flag_set(0x7E8U);
        } else if (Sce_flag_test(0x22DU) == 0) {
            if ((Sce_flag_test(0x22CU) != 0) && (Sce_flag_test(0x22EU) == 0)) {
                Scene_spawn_preserving_slot(Flutter_timed_spawn_records);
            }
        } else if ((Sce_flag_test(0x22CU) != 0) && (Sce_flag_test(0x22EU) == 0)) {
            Scene_start_transition(0x54);
            trigger->f04 = 0xFFU;
        }
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

/* If f04 == 0 and Sce_flag_test(0x235) != 0: Sce_flag_set(0x7E2), (0x7E3), (0x7E4), (0x7E8). Then, whether or not that ran, Sce_flag_set(0x1FF); returns 0. */
s32 Stg_flag_1FF_set_with_flags_7E2_7E8_slot_1(StgRec *obj) {
    if (obj->f04 == 0 && Sce_flag_test(0x235) != 0) {
        Sce_flag_set(0x7E2);
        Sce_flag_set(0x7E3);
        Sce_flag_set(0x7E4);
        Sce_flag_set(0x7E8);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

/* If f04 == 0 and Sce_flag_test(0x235) != 0: Sce_flag_set(0x7E2), (0x7E3), (0x7E4), (0x7E8). Then, whether or not that ran, Sce_flag_set(0x1FF); returns 0. */
s32 Stg_flag_1FF_set_with_flags_7E2_7E8_slot_2(StgRec *obj) {
    if (obj->f04 == 0 && Sce_flag_test(0x235) != 0) {
        Sce_flag_set(0x7E2);
        Sce_flag_set(0x7E3);
        Sce_flag_set(0x7E4);
        Sce_flag_set(0x7E8);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

extern u8 Flutter_entry_7_flag_239_spawn[];
extern u8 Flutter_entry_7_flag_249_spawn[];

/* Queues entry 7 actor rows when the story flags advance. Sets
 * the area-handler flag and reports completion if already latched. */
s32 Flutter_check_entry_7_story(StgRec *entry) {
    switch (entry->f04) {
    case 0:
        if (Sce_flag_test(0x239U) != 0) {
            Stg_advance_flags_23A_23B_by_timer_and_spawn();
        }
        if ((Sce_flag_test(0x2AU) != 0) && (Sce_flag_test(0x249U) == 0)) {
            Scene_spawn_preserving_slot(Flutter_entry_7_flag_249_spawn);
            Sce_flag_set(0x249U);
            entry->f04 = 0xFFU;
        } else if ((Sce_flag_test(0x238U) != 0) && (Sce_flag_test(0x239U) == 0)) {
            Sce_flag_set(0x239U);
            Scene_spawn_preserving_slot(Flutter_entry_7_flag_239_spawn);
        }
        break;
    case 0xFF:
        return 1;
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

/* Uses the entry 8 story flags to clear the Uptown departure flag
 * or refresh the staged actor list. Then sets the area-handler flag. */
s32 Flutter_check_entry_8_story(StgRec *entry) {
    if (entry->f04 == 0) {
        if ((Sce_flag_test(0x2AU) != 0) && (Sce_flag_test(0x249U) == 0)) {
            Sce_flag_clear(0x22D);
        } else if (Sce_flag_test(0x239U) != 0) {
            Stg_advance_flags_23A_23B_by_timer_and_spawn();
        }
    }
    Sce_flag_set(0x1FFU);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (Sce_flag_set), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(StgRec *obj) {
    Sce_flag_set(0x1FF);
    return 0;
}

/* Scene-flag timer step (the st03 copy's twin). Scene flags 0x23B and 0x23A form a two-bit state; when the timer halfword
 * D_800C1B72 reaches 0xB, 0x15 or 0x1F (states 0, 1, 2) the state advances by one and the timer restarts. Then the first cnt
 * records (0x14 bytes each, from Flutter_timed_spawn_records, base 2, or 10 when D_800C1B61[0] is 8) of that state go to Scene_spawn_preserving_slot. */
void Stg_advance_flags_23A_23B_by_timer_and_spawn(void) {
    s32 hi;
    s32 sel;
    u8 *cnt;
    s32 base;
    u32 i;

    hi = Sce_flag_test(0x23BU);
    sel = (hi * 2) | Sce_flag_test(0x23AU);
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
        cnt = Flutter_entry_8_timed_spawn_counts + (sel & 0xFF);
        base = 0xA;
    } else {
        cnt = Flutter_timed_spawn_counts + (sel & 0xFF);
        base = 2;
    }
    i = 0;
    if (*cnt != 0) {
        do {
            Scene_spawn_preserving_slot(Flutter_timed_spawn_records + (((base & 0xFF) + (i & 0xFF)) * 0x14));
            i++;
        } while ((i & 0xFF) < *cnt);
    }
}

/* Advances and resets actor slot 2 at the scheduled scene ticks.
 * At tick 0, reproduces the low-RAM flag clear for the empty actor slot 5. */
void Flutter_cue_01_step_scene_48_actor_2(StgRec *scene) {
    u8 *slot_flags;
    StgRec *actor;
    StgRec *actor_to_advance;

    /* NEEDED (formlint plain variants): reread scene->f10 x3 cached in a new local of the
     * field's own type: 8 differing lines, size 140 -> 132 B.
     */
    if (scene->f10 == 0) {
        /* NEEDED (formlint plain variants): reread scene->f2C x3 cached in a new local of
         * the field's own type: 11 differing lines, size 140 -> 120 B.
         */
        actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 5;
        actor->state = 0;
        /* PS1_P_LOW: in scene 0x48 (chapter 11, area 1) no actor fills slot 5 (f38 is 0), so the PS1 clears bit 1 of the byte at address 0 (low RAM) */
        slot_flags = PS1_P_LOW(u8, ((TitleCtl *)scene)->slots[5]);
        *slot_flags &= 0xFD;
    }
    if (scene->f10 == 0xC8) {
        actor_to_advance = PS1_P(StgRec, scene->f2C);
        actor_to_advance->state = actor_to_advance->state + 1;
    }
    if (scene->f10 == 0x15F) {
        actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 0;
        actor->state = 0;
        actor->f20 = 0;
    }
}

/* Places actor slot 2 and selects mode 1 on the first
 * frame of scene 0x48 cue 2. */
void Flutter_cue_02_place_scene_48_actor_2(StgRec *scene) {
    StgRec *actor;

    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 1;
        actor->f1C = 0xF0420000;
        actor->state = 0;
        actor->f24 = 0xFF380000;
    }
}

/* Positions actor slot 2 in its next mode, then toggles slot 3's
 * cue bytes at the scripted frame counts. */
void Flutter_cue_03_update_scene_48_pair(StgRec *scene) {
    StgRec *actor;

    /* NEEDED (formlint plain variants): reread scene->f10 x6 cached in a new local of the
     * field's own type: 20 differing lines, size 196 -> 168 B.
     */
    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 2;
        actor->f1C = 0xF0920000;
        actor->state = 0;
        actor->f24 = 0xFD120000;
    }
    if (scene->f10 == 0x64) {
        /* NEEDED (formlint plain variants): reread scene->f30 x5 cached in a new local of
         * the field's own type: 29 differing lines, size 196 -> 168 B.
         */
        actor = PS1_P(StgRec, scene->f30);
        actor->f0D = 0;
    }
    if (scene->f10 == 0x19) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 1;
    }
    if (scene->f10 == 0x82) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 0;
    }
    if (scene->f10 == 0x8C) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 1;
    }
    if (scene->f10 == 0x13B) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 0;
    }
}

/* Sets actor slot 4's position and heading, and resets its
 * mode and state at the start of cue 4. */
void Flutter_cue_04_place_scene_48_actor_4(StgRec *scene) {
    StgRec *actor;

    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f34);
        actor->f56 = 0xA8C;
        actor->f1C = 0xEF980000;
        actor->f09 = 0;
        actor->state = 0;
        actor->f24 = 0xFCAE0000;
    }
}

/* Restarts actor slots 3 and 4 in mode 1 at frame 0x78. */
void Flutter_cue_05_set_scene_48_pair_mode(StgRec *scene) {
    StgRec *actor;

    if (scene->f10 == 0x78) {
        actor = PS1_P(StgRec, scene->f34);
        actor->f09 = 1;
        actor->state = 0;
        actor = PS1_P(StgRec, scene->f30);
        actor->f09 = 1;
        actor->state = 0;
    }
}

/* Places scene 0x48 slots 1 and 2, resets their state and sets
 * their headings and modes on the first frame of cue 6. */
void Flutter_cue_06_place_scene_48_pair(StgRec *scene) {
    StgRec *actor;

    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f28);
        actor->f1C = 0xF0920000;
        actor->f24 = 0xFD120000;
        actor->f09 = 0;
        actor->state = 0;
        actor->f56 = 0x320;
        actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 2;
        actor->f1C = 0xF0600000;
        actor->f24 = 0xFD440000;
        actor->state = 0;
        actor->f56 = 0x258;
    }
}

/* Puts slot 3 in mode 2 and toggles two of its cue bytes at
 * the scripted frame counts. */
void Flutter_cue_07_update_scene_48_actor(StgRec *scene) {
    StgRec *actor;

    /* NEEDED (formlint plain variants): reread scene->f10 x5 cached in a new local of the
     * field's own type: 14 differing lines, size 152 -> 132 B.
     */
    if (scene->f10 == 0) {
        /* NEEDED (formlint plain variants): reread scene->f30 x5 cached in a new local of
         * the field's own type: 14 differing lines, size 152 -> 124 B.
         */
        actor = PS1_P(StgRec, scene->f30);
        actor->f09 = 2;
        actor->state = 0;
    }
    if (scene->f10 == 0x22) {
        PS1_P(StgRec, scene->f30)->f0D = 1;
    }
    if (scene->f10 == 0x3C) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0D = 0;
    }
    if (scene->f10 == 0xF) {
        PS1_P(StgRec, scene->f30)->f0C = 1;
    }
    if (scene->f10 == 0x9F) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 0;
    }
}

/* Starts actor slot 4 in mode 2, changes its cue byte at frames
 * 0x19 and 0x37, and selects mode 4 at 0xC8. */
void Flutter_cue_0A_step_scene_48_actor_4(StgRec *scene) {
    StgRec *actor;
    StgRec *actor_on_cue;

    /* NEEDED (formlint plain variants): reread scene->f10 x4 cached in a new local of the
     * field's own type: 12 differing lines, size 128 -> 112 B.
     */
    if (scene->f10 == 0) {
        /* NEEDED (formlint plain variants): reread scene->f34 x4 cached in a new local of
         * the field's own type: 14 differing lines, size 128 -> 100 B.
         */
        actor = PS1_P(StgRec, scene->f34);
        actor->f09 = 2;
        actor->state = 0;
    }
    if (scene->f10 == 0x19) {
        PS1_P(StgRec, scene->f34)->f0D = 1;
    }
    if (scene->f10 == 0x37) {
        actor = PS1_P(StgRec, scene->f34);
        actor->f0D = 0;
    }
    if (scene->f10 == 0xC8) {
        actor_on_cue = PS1_P(StgRec, scene->f34);
        actor_on_cue->f09 = 4;
        actor_on_cue->state = 0;
    }
}

/* Starts actor slot 3 in mode 3 and sets its cue bytes. Clears
 * the f0C cue again at frame 0x55. */
void Flutter_cue_0B_step_scene_48_actor_3(StgRec *scene) {
    StgRec *actor;

    /* NEEDED (formlint plain variants): reread scene->f10 x2 cached in a new local of the
     * field's own type: 6 differing lines, size 92 -> 88 B.
     */
    if (scene->f10 == 0) {
        /* NEEDED (formlint plain variants): reread scene->f30 x3 cached in a new local of
         * the field's own type: 14 differing lines, size 92 -> 76 B.
         */
        actor = PS1_P(StgRec, scene->f30);
        actor->f09 = 3;
        actor->state = 0;
        actor->fFC = 0xC;
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 1;
        actor->f0E = 1;
    }
    if (scene->f10 == 0x55) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 0;
    }
}

/* Starts actor slot 1 in mode 1 and slot 2 in mode 3. */
void Flutter_cue_0D_set_scene_48_pair_modes(StgRec *scene) {
    StgRec *actor1;
    StgRec *actor2;

    if (scene->f10 == 0) {
        actor1 = PS1_P(StgRec, scene->f28);
        actor1->f09 = 1;
        actor1->state = 0;
        actor2 = PS1_P(StgRec, scene->f2C);
        actor2->f09 = 3;
        actor2->state = 0;
    }
}

/* Positions actor slots 1 and 2 and sets modes for slots 1–4 at the last cue of scene 0x48. */
void Flutter_cue_0E_place_scene_48_actors(StgRec *scene) {
    StgRec *actor1;
    StgRec *actor2;
    StgRec *actor4;
    StgRec *actor2_at_cue;
    StgRec *actor3;

    /* NEEDED (formlint plain variants): reread scene->f10 x4 cached in a new local of the
     * field's own type: 12 differing lines, size 208 -> 192 B.
     */
    if (scene->f10 == 0) {
        actor1 = PS1_P(StgRec, scene->f28);
        actor1->f09 = 2;
        actor1->f1C = 0xF0920000;
        actor1->f24 = 0xFCE00000;
        actor1->state = 0;
        actor1->f56 = 0x514;
        /* NEEDED (formlint plain variants): reread scene->f2C x2 cached in a new local of
         * the field's own type: 10 differing lines, size 208 -> 200 B.
         */
        actor2 = PS1_P(StgRec, scene->f2C);
        actor2->f1C = 0xF0C40000;
        actor2->f24 = 0xFD440000;
        actor2->f56 = 0x258;
        /* NEEDED (formlint plain variants): reread scene->f34 x2 cached in a new local of
         * the field's own type: 5 differing lines, size 208 -> 200 B.
         */
        actor4 = PS1_P(StgRec, scene->f34);
        actor4->f0D = 1;
        actor4->f09 = 3;
        actor4->state = 0;
    }
    if (scene->f10 == 5) {
        actor2_at_cue = PS1_P(StgRec, scene->f2C);
        actor2_at_cue->f09 = 4;
        actor2_at_cue->state = 0;
    }
    if (scene->f10 == 0x3C) {
        actor4 = PS1_P(StgRec, scene->f34);
        actor4->f0D = 0;
    }
    if (scene->f10 == 0x41) {
        actor3 = PS1_P(StgRec, scene->f30);
        actor3->f09 = 4;
        actor3->state = 0;
    }
}

/* Case 3 of the scene controller (its argument, unused here): starts the scene script and spawns its 7 scene records. Camera_init_scene_motion(0, 0, 0);
 * Scene_start_script(Flutter_post_maingate_script, Flutter_post_maingate_script_stop_word); then Scene_spawn_record(Flutter_post_maingate_spawn_records + i * 0x14) for i = 0 to 6. */
void Stg_start_scene_script_and_spawn_7(StgRec *scene) {
    u8 *table_entry;
    s32 entry_index;

    Camera_init_scene_motion(0, 0, 0);
    entry_index = 0;
    Scene_start_script(Flutter_post_maingate_script, Flutter_post_maingate_script_stop_word);
    table_entry = Flutter_post_maingate_spawn_records;
    do {
        Scene_spawn_record(table_entry);
        entry_index += 1;
        table_entry += 0x14;
    } while (entry_index < 7);
}

/* If f08 != 0xFF: calls (the table at the address in fA4)[1](rec). */
void Stg_run_row_handler_b(StgHdlRec *obj) {
    if (obj->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->script_record)[1])(obj);
    }
}

void Cd_enqueue_4_id(u32);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Hud_life_gauge_release_hold(void);

/* Places the player for the chapter 11 scene in the Flutter and queues the CD cue.
 * Starts the scene script after the countdown, then restores player control
 * and replenishes life when the scene releases the player. */
void Flutter_step_post_maingate_scene(StgRec *obj) {
    s32 countdown;

    switch (obj->f04) {
    case 0: {
        PL_WORK *pl = (PL_WORK *)Player_work;

        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = 0xF1C00000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0xFF790000;
            pl->savedPos.x = -0xE40;
            pl->savedPos.y = -1;
            pl->savedPos.z = -0x87;
            pl->savedRot.y = 0x800;
            pl->f00 &= 0xFD;
            Cd_enqueue_4_id(0x20010009);
            obj->f04++;
        }
        break;
    }
    case 1:
        ((StgStepHdl *)obj)->countdown = 0x32;
        obj->f04++;
        break;
    case 2:
        countdown = ((StgStepHdl *)obj)->countdown - 1;
        ((StgStepHdl *)obj)->countdown = countdown;
        if (countdown == 0) {
            Fade_start_task(2);
            obj->f04++;
        }
        break;
    case 3:
        Stg_start_scene_script_and_spawn_7(obj);
        obj->f04++;
        /* fall through */
    case 4:
        if (Fade_timer == 0) {
            if (*PS1_P(u8, ((StgHdlRec *)obj)->script_record) == 0xFF || Scene_check_skip_request() != 0) {
                Fade_start_task(0xA);
                obj->f04++;
            }
        }
        /* fall through */
    case 5:
        Stg_run_row_handler_b((StgHdlRec *)obj);
        Camera_step_scene_script();
        Scene_step_script_record();
        if ((obj->f04 == 5) && (Fade_timer == 0)) {
            PL_WORK *pl;

            Cd_enqueue_2(0, 1, 0);
            D_800A395C = 1;
            Camera_reset_to_player();
            pl = (PL_WORK *)Player_work;
            pl->f00 |= 2;
            Actor_work_clear((u8 *)pl);
            pl->life = pl->life_max;
            Hud_life_gauge_release_hold();
            Pool_apply_flags(0x56, 0x80);
            obj->f04++;
        }
        break;
    case 6:
        obj->f00 = 0;
        break;
    }
}

/* Switches scene 0x49 actor slot 3 to mode 6 and updates its cue
 * bytes during the scheduled frames. */
void Flutter_cue_01_step_scene_49_actor_3(StgRec *scene) {
    StgRec *actor;
    StgRec *actor_on_cue;

    /* NEEDED (formlint plain variants): reread scene->f10 x6 cached in a new local of the
     * field's own type: 20 differing lines, size 192 -> 164 B.
     */
    if (scene->f10 == 0) {
        /* NEEDED (formlint plain variants): reread scene->f30 x6 cached in a new local of
         * the field's own type: 20 differing lines, size 192 -> 148 B.
         */
        actor = PS1_P(StgRec, scene->f30);
        actor->f09 = 6;
        actor->state = 0;
        actor->f0D = 1;
    }
    if (scene->f10 == 0x64) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0D = 0;
    }
    if (scene->f10 == 0xA) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 1;
    }
    if (scene->f10 == 0x5A) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 0;
    }
    if (scene->f10 == 0x69) {
        actor_on_cue = PS1_P(StgRec, scene->f30);
        actor_on_cue->f0C = 1;
        actor_on_cue->f0E = 1;
    }
    if (scene->f10 == 0xA3) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 0;
    }
}

/* Sets the linked actor modes at tick 0, clears their timed cue bytes,
 * and starts request 0xA at tick 0xAF. */
void Flutter_cue_02_step_scene_49_actor_group(StgRec *scene) {
    StgRec *actor;

    /* NEEDED (formlint plain variants): reread scene->f10 x5 cached in a new local of the field's own
     * type: 15 differing lines, size 208 -> 188 B.
     */
    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f28);
        actor->f09 = 3;
        actor->state = 0;
        /* NEEDED (formlint plain variants): reread scene->f2C x2 cached in a new local of the field's
         * own type: 5 differing lines, size 208 -> 200 B.
         */
        actor = PS1_P(StgRec, scene->f2C);
        actor->f09 = 6;
        actor->state = 0;
        actor->f0D = 1;
        /* NEEDED (formlint plain variants): reread scene->f34 x2 cached in a new local of the field's
         * own type: 5 differing lines, size 208 -> 200 B.
         */
        actor = PS1_P(StgRec, scene->f34);
        actor->f09 = 5;
        actor->state = 0;
        actor->f0D = 1;
    }
    if (scene->f10 == 0x20) {
        actor = PS1_P(StgRec, scene->f2C);
        actor->f0D = 0;
    }
    if (scene->f10 == 0x34) {
        actor = PS1_P(StgRec, scene->f34);
        actor->f0D = 0;
    }
    if (scene->f10 == 0x6E) {
        actor = PS1_P(StgRec, ((TitleCtl *)scene)->slots[5]);
        actor->f09 = 1;
        actor->state = 0;
    }
    if (scene->f10 == 0xAF) {
        Fade_start_task(0xA);
    }
}

/* Starts request 2 and switches the active linked actors.
 * Advances actor slot 0 at tick 0x4B. */
void Flutter_cue_03_switch_scene_49_actor_group(StgRec *scene) {
    StgRec *actor_3;
    StgRec *actor_0;
    StgRec *actor_to_advance;

    if (scene->f10 == 0) {
        Fade_start_task(2);
        Pool_defer_class40_free(PS1_P(u8, scene->f28));
        Pool_defer_class40_free(PS1_P(u8, scene->f2C));
        Pool_defer_class20_free(PS1_P(u8, scene->f34));
        Pool_defer_class20_free(PS1_P(u8, ((TitleCtl *)scene)->slots[5]));
        actor_3 = PS1_P(StgRec, scene->f30);
        actor_3->f56 = 0x65E;
        actor_3->f09 = 7;
        actor_3->state = 0;
        /* NEEDED (formlint plain variants): reread scene->f24 x2 cached in a new local of
         * the field's own type: 17 differing lines, size 188 -> 184 B.
         */
        actor_0 = PS1_P(StgRec, scene->f24);
        actor_0->f09 = 1;
        actor_0->state = 0;
    }
    if (scene->f10 == 0x4B) {
        actor_to_advance = PS1_P(StgRec, scene->f24);
        actor_to_advance->state = (actor_to_advance->state + 1);
    }
}

/* Sets actor slot 3's cue bytes at frame 5 and clears its
 * f0C latch at frame 0x32. */
void Flutter_cue_04_set_scene_49_actor_bytes(StgRec *scene) {
    StgRec *actor;

    /* NEEDED (formlint plain variants): reread scene->f10 x2 cached in a new local of the
     * field's own type: 4 differing lines, size 68 -> 64 B.
     */
    if (scene->f10 == 5) {
        /* NEEDED (formlint plain variants): reread scene->f30 x2 cached in a new local of
         * the field's own type: 9 differing lines, size 68 -> 60 B.
         */
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 1;
        actor->f0E = 0;
    }
    if (scene->f10 == 0x32) {
        actor = PS1_P(StgRec, scene->f30);
        actor->f0C = 0;
    }
}

/* Advances actor slot 0 on the first frame of cue 5. */
void Flutter_cue_05_advance_scene_49_actor_0(StgRec *scene) {
    StgRec *actor;

    if (scene->f10 == 0) {
        actor = PS1_P(StgRec, scene->f24);
        actor->state += 1;
    }
}

/* Retires the previous scene's actors, starts the ending departure script and
 * spawns its six actors. Increments the clear count up to 0xFFFF, records the
 * play time, and sets the ending flag for a time of at most 0x4F19F or mode 2. */
void Flutter_begin_ending_departure(StgRec *unused) {
    s32 entry_index;
    u8 *table_entry;
    u16 *counter;

    Scene_release_spawned_actors();
    Camera_init_scene_motion(0, 0, 0);
    entry_index = 0;
    Scene_start_script(Flutter_ending_departure_script, Flutter_ending_departure_stop_word);
    table_entry = Flutter_ending_departure_spawn_records;
    do {
        Scene_spawn_record(table_entry);
        entry_index += 1;
        table_entry += 0x14;
    } while (entry_index < 6);
    counter = Game_clear_count;
    if (*counter != 0xFFFF) {
        *counter += 1;
    }
    Game_clear_frames = Game_play_frames;
    if (((u32) Game_play_frames <= 0x4F19FU) || (Game_stage_mode == 2)) {
        Game_ending_flag = 1;
    }
}

/* If f08 != 0xFF: calls (the table at the address in fA4)[1](rec). */
void Stg_run_row_handler_c(StgHdlRec *obj) {
    if (obj->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, obj->script_record)[1])(obj);
    }
}
