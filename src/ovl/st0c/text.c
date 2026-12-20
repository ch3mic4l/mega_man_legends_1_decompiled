/* st0c (ST0C.BIN): STAGE_SOUTH_CARDON, the game's save label "South Cardon" (docs/stages.md). */
#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "movecheck.h"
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
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "ovl/st0c_decls.h"
#include "ovl/stgrect.h"
#include "stage_id.h"

extern u32 St0c_subgate_entry_scene_phases[];

/* Calls the handler St0c_subgate_entry_scene_phases[f04] (the byte at +4) with the record. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *rec) {
    PS1_FN(StgFn, St0c_subgate_entry_scene_phases[rec->f04])(rec);
}

void Scene_advance_script_record(void);
void Camera_init_scene_motion(s32, s32, s32);
u8 *Pool_take_class20_actor(void);
void Camera_reset_to_player(void);
void Camera_reset_behind_player(void);
extern u8 D_800A395C;
extern u16 D_800C0F96;
extern u32 D_800BC7F0;
extern u32 St0c_subgate_scene_lead_actor;
extern u8 St0c_subgate_scene_camera_commands[];
extern u8 St0c_subgate_scene_case7_camera_commands[];
extern u8 St0c_subgate_scene_cues[];
extern u8 St0c_subgate_scene_case7_cues[];

/* One entry (0x14 bytes) of the tables that set up the four objects Stg_step_subgate_entry_scene makes at each of its two spawn loops. */
typedef struct {
    u8 actor_byte_00;
    u8 pad01;
    u8 actor_byte_02;
    u8 actor_byte_03;
    u8 actor_byte_04;
    u8 actor_byte_05;
    u8 pad06;
    u8 yaw_div16;
    u8 actor_param_0;
    u8 actor_param_1;
    u8 actor_param_2;
    u8 actor_param_3;
    u16 x;
    u16 y;
    u16 z;
    u8 pad12[2];
} StgSpawnInit;
PS1_LAYOUT(StgSpawnInit, 0x14);
extern StgSpawnInit St0c_subgate_scene_actor_rows[4];
extern StgSpawnInit St0c_subgate_scene_lead_child_rows[4];

/* Step machine on the byte f05 (cases 0..11), then always Camera_step_scene_script() and Scene_step_script_record().
 * Afterwards, when Scene_check_skip_request() != 0 and f05 >= 2: Sound_queue_command_at(0x188, position of the record
 * at St0c_subgate_scene_lead_actor), Moji_stop_slot(0), D_800A395C = 1, Camera_reset_to_player(), f04 = 2, f05 = 0. Case 0 sets
 * D_800BC7F0 and fA4, clears the word at +0xC and, when Actor_end_check(player) != 0, creates a
 * record with Pool_take_class60_actor (its address goes to St0c_subgate_scene_lead_actor, position (-0x1AFF, -1, 0x21DF)) and
 * up to four records each from St0c_subgate_scene_lead_child_rows (addresses stored in the +0xCC slots) and St0c_subgate_scene_actor_rows via
 * Pool_take_class20_actor, then f05 += 1. Cases 2, 3, 4, 8 and 9 act only while mask 0x08000000 of
 * D_80098A58 is clear (case 4 also needs mask 0xFF clear, else f05 = 0 and f04 += 1); case 7 waits
 * for the player's pos.z < 0x1C20, case 10 counts f06 down, case 11 clears f00. */
/* Spawn the sub-gate scene actors and advance their dialogue.
 * Switch the scripted camera at the entrance trigger. */
void Stg_step_subgate_entry_scene(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *lead_actor;
    StgRec *spawned_actor;
    u32 *actor_slots;
    s8 spawn_index; /* s8: the asm sign-extends the counter with an sll/sra 0x18 pair before indexing (an s32 would shrink 1940 -> 1912 B) */

    switch (controller->f05) {
    case 0:
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St0c_subgate_scene_camera_commands);
        ((StgHdlRec *)controller)->script_record = PS1_A(St0c_subgate_scene_cues);
        STG_SET_BYTE_QUAD(controller->f0C, controller->f0D, controller->f0E, controller->f0F, 0, 0, 0, 0);
        if (Actor_end_check((u8 *)player) != 0) {
            spawn_index = 3;
            lead_actor = (StgRec *)Pool_take_class60_actor();
            actor_slots = (u32 *)((u8 *)lead_actor + 0xCC); /* PS1-layout */
            St0c_subgate_scene_lead_actor = PS1_A(lead_actor);
            lead_actor->f00 = 1;
            lead_actor->f02 = 0x11;
            lead_actor->f03 = 0;
            lead_actor->f04 = 0;
            lead_actor->f05 = 0;
            lead_actor->pos.x = -0x1AFF;
            lead_actor->pos.y = -1;
            lead_actor->pos.z = 0x21DF;
            lead_actor->f0C = 1;
            lead_actor->f0D = 0;
            lead_actor->f0E = 0;
            lead_actor->f0F = 0;
            lead_actor->f1C = (u32)(s32)lead_actor->pos.x << 16;
            lead_actor->f20 = (u32)(s32)lead_actor->pos.y << 16;
            lead_actor->f24 = (u32)(s32)lead_actor->pos.z << 16;
            do {
                spawned_actor = (StgRec *)Pool_take_class20_actor();
                if (spawned_actor != 0) {
                    spawned_actor->f00 = St0c_subgate_scene_lead_child_rows[spawn_index].actor_byte_00;
                    spawned_actor->f02 = St0c_subgate_scene_lead_child_rows[spawn_index].actor_byte_02;
                    spawned_actor->f03 = St0c_subgate_scene_lead_child_rows[spawn_index].actor_byte_03;
                    spawned_actor->f04 = St0c_subgate_scene_lead_child_rows[spawn_index].actor_byte_04;
                    spawned_actor->f05 = St0c_subgate_scene_lead_child_rows[spawn_index].actor_byte_05;
                    spawned_actor->f56 = St0c_subgate_scene_lead_child_rows[spawn_index].yaw_div16 * 0x10;
                    spawned_actor->f0C = St0c_subgate_scene_lead_child_rows[spawn_index].actor_param_0;
                    spawned_actor->f0D = St0c_subgate_scene_lead_child_rows[spawn_index].actor_param_1;
                    spawned_actor->f0E = St0c_subgate_scene_lead_child_rows[spawn_index].actor_param_2;
                    spawned_actor->f0F = St0c_subgate_scene_lead_child_rows[spawn_index].actor_param_3;
                    spawned_actor->pos.x = St0c_subgate_scene_lead_child_rows[spawn_index].x;
                    spawned_actor->pos.y = St0c_subgate_scene_lead_child_rows[spawn_index].y;
                    spawned_actor->pos.z = St0c_subgate_scene_lead_child_rows[spawn_index].z;
                    spawned_actor->f1C = (u32)(s32)spawned_actor->pos.x << 16;
                    spawned_actor->f20 = (u32)(s32)spawned_actor->pos.y << 16;
                    spawned_actor->f24 = (u32)(s32)spawned_actor->pos.z << 16;
                    *actor_slots = PS1_A(spawned_actor);
                }
                spawn_index = spawn_index - 1;
                actor_slots++;
            } while (spawn_index >= 0);
            spawn_index = 3;
            do {
                spawned_actor = (StgRec *)Pool_take_class20_actor();
                if (spawned_actor != 0) {
                    spawned_actor->f00 = St0c_subgate_scene_actor_rows[spawn_index].actor_byte_00;
                    spawned_actor->f02 = St0c_subgate_scene_actor_rows[spawn_index].actor_byte_02;
                    spawned_actor->f03 = St0c_subgate_scene_actor_rows[spawn_index].actor_byte_03;
                    spawned_actor->f04 = St0c_subgate_scene_actor_rows[spawn_index].actor_byte_04;
                    spawned_actor->f05 = St0c_subgate_scene_actor_rows[spawn_index].actor_byte_05;
                    spawned_actor->f56 = St0c_subgate_scene_actor_rows[spawn_index].yaw_div16 * 0x10;
                    spawned_actor->f0C = St0c_subgate_scene_actor_rows[spawn_index].actor_param_0;
                    spawned_actor->f0D = St0c_subgate_scene_actor_rows[spawn_index].actor_param_1;
                    spawned_actor->f0E = St0c_subgate_scene_actor_rows[spawn_index].actor_param_2;
                    spawned_actor->f0F = St0c_subgate_scene_actor_rows[spawn_index].actor_param_3;
                    spawned_actor->pos.x = St0c_subgate_scene_actor_rows[spawn_index].x;
                    spawned_actor->pos.y = St0c_subgate_scene_actor_rows[spawn_index].y;
                    spawned_actor->pos.z = St0c_subgate_scene_actor_rows[spawn_index].z;
                    spawned_actor->f1C = (u32)(s32)spawned_actor->pos.x << 16;
                    spawned_actor->f20 = (u32)(s32)spawned_actor->pos.y << 16;
                    spawned_actor->f24 = (u32)(s32)spawned_actor->pos.z << 16;
                }
                spawn_index = spawn_index - 1;
            } while (spawn_index >= 0);
            controller->f05 = controller->f05 + 1;
        }
        break;
    case 1:
        Pool_apply_flags(8, 1);
        controller->f05 = controller->f05 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 6);
            controller->f05 = controller->f05 + 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            D_800A395C = 1;
            Camera_reset_to_player();
            Moji_start_stage_message(0, 9);
            controller->f05 = controller->f05 + 1;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(D_80098A58 & 0xFF)) {
                controller->f05 = controller->f05 + 1;
                player->kind = 3;
                player->f09 = 1;
                player->savedPos.x = player->pos.x;
                player->fBD = player->fBD | 0x10;
                player->savedPos.y = player->pos.y;
                player->savedRot.x = 0;
                player->savedRot.y = 0;
                player->savedRot.z = 0;
                player->f448 = 0;
                player->savedPos.z = player->pos.z; /* pos.z is loaded here as in the original; caching it in a local changes 14 lines */
                player->savedFix.x = (u32)(s32)player->savedPos.x << 16;
                player->savedFix.y = (u32)(s32)player->savedPos.y << 16;
                player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
            } else {
                controller->f05 = 0;
                controller->f04 = controller->f04 + 1;
            }
        }
        break;
    case 5:
        controller->f05 = controller->f05 + 1;
        player->f09 = player->f09 + 1;
        break;
    case 6:
        player->fBD = player->fBD | 0x20;
        D_800C0F96 = player->btn_forward;
        controller->f05 = controller->f05 + 1;
        break;
    case 7:
        if (player->pos.z < 0x1C20) {
            D_800C0F96 = 0;
            PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f00 |= 6;
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St0c_subgate_scene_case7_camera_commands);
            ((StgHdlRec *)controller)->script_record = PS1_A(St0c_subgate_scene_case7_cues);
            STG_SET_BYTE_QUAD(controller->f0C, controller->f0D, controller->f0E, controller->f0F, 0, 0, 0, 0);
            controller->f06 = 0xF0;
            controller->f05 = controller->f05 + 1;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0xA);
            controller->f05 = controller->f05 + 1;
            player->savedPos.x = -0x188C;
            player->pos.x = -0x188C;
            player->pos.y = -1;
            player->savedPos.y = -1;
            player->pos.z = 0x18C0;
            player->savedPos.z = 0x18C0;
            player->savedRot.x = 0x400;
            player->savedRot.y = 0;
            player->savedRot.z = 0;
            player->savedFix.x = player->fix.x = (u32)(s32)player->savedPos.x << 16;
            player->savedFix.y = player->fix.y = (u32)(s32)player->savedPos.y << 16;
            player->savedFix.z = player->fix.z = (u32)(s32)player->savedPos.z << 16;
        }
        break;
    case 9:
        if (!(D_80098A58 & 0x08000000)) {
            PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f0C = 0;
            Sound_queue_command_at(0x17B, &PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos);
            controller->f05 = controller->f05 + 1;
            Scene_advance_script_record();
        }
        break;
    case 10:
        if (controller->f06 == 0) {
            controller->f05 = controller->f05 + 1;
        } else {
            controller->f06 = controller->f06 - 1;
        }
        break;
    case 11:
        Sound_queue_command_at(0x17D, &PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos);
        Actor_work_clear(Player_work); /* the address is formed again here, not taken from pl: passing pl adds a move and shrinks nothing (the original reloads it) */
        Pool_apply_flags(8, 2);
        D_800A395C = 1;
        Camera_reset_behind_player();
        controller->f00 = 0;
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
    if (Scene_check_skip_request() != 0 && controller->f05 >= 2) {
        Sound_queue_command_at(0x188, &PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos);
        Moji_stop_slot(0);
        D_800A395C = 1;
        Camera_reset_to_player();
        controller->f04 = 2;
        controller->f05 = 0;
    }
}

/* Row 1 of the Sub-Gate entry scene table St0c_subgate_entry_scene_phases, between Stg_step_subgate_entry_scene and the skip path's
 * Stg_finish_subgate_entry_scene; paused while D_80098A58 has mask 0x08000000. Requests fade 0xA (Fade_start_task), then fills
 * the entry request block (D_800C356C = 1, stage 3, entry 1) and Game_work +0x79/+0x7A; once the request reaches
 * state 2 and Fade_timer is clear it advances it, ends the scene record and returns control to the player (Actor_work_clear). */
void Stg_step_subgate_entry_scene_handoff(StgRec *scene) {
    if (!(D_80098A58 & 0x08000000)) {
        if (scene->f05 == 0) {
            Fade_start_task(0xA);
            scene->f05++;
        } else if (scene->f05 == 1) {
            D_800C356C = 1;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356D[0] = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            scene->f05++;
        } else if ((D_800C356C == 2) && (Fade_timer == 0)) {
            D_800C356C++;
            scene->f00 = 0;
            Actor_work_clear(Player_work);
        }
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* A one-shot setup step of a scene handler (st0c). It writes the camera words (Player_work_pos.. and the Player_work_saved_fix.. block) to a fixed
 * vantage, wakes the object whose address St0c_subgate_scene_lead_actor holds (flags |= 6, state 3, placed at a fixed position with its fixed-point copy
 * and an angle), calls Actor_work_clear on the player work and Pool_apply_flags(8, 2), then clears its own flag word f00 so the handler
 * ends. self: the handler's own record. The meaning of the camera words and of the woken object is not known yet, so the name stays. */
/* Restore gameplay state when the sub-gate entry scene is skipped. */
void Stg_finish_subgate_entry_scene(StgRec *controller) {
    StgRec *lead_actor = PS1_P(StgRec, St0c_subgate_scene_lead_actor);

    Player_work_pos[0] = -0x188C;
    D_800B51C6[0] = -1;
    Player_work_saved_pos = -0x188C;
    D_800B51C8[0] = 0x18C0;
    D_800B55EC = 0x18C0;
    Player_work_fix = 0xE7740000;
    Player_work_saved_fix = 0xE7740000;
    D_800B51D0 = 0xFFFF0000;
    D_800B55DC = 0xFFFF0000;
    D_800B51D4 = 0x18C00000;
    D_800B55E0 = 0x18C00000;
    D_800B55EA = -1;
    Player_work_saved_rot = 0x400;
    D_800B55F2 = 0;
    D_800B55F4 = 0;
    lead_actor->f00 |= 6;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f09 = 3;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f0C = 0;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos.x = -0x1ADA;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos.y = -1;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos.z = 0x149B;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->rot_x = 0;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f1C = (u32)(s32)PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos.x << 16;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f20 = (u32)(s32)PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos.y << 16;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f24 = (u32)(s32)PS1_P(StgRec, St0c_subgate_scene_lead_actor)->pos.z << 16;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->f56 = 0x5B;
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->rot_z = 0;
    *((u8 *)lead_actor + 0xEC) = 2; /* PS1-layout: the byte at the start of fEC */
    PS1_P(StgRec, St0c_subgate_scene_lead_actor)->vel_x = 0x140;
    Actor_work_clear(Player_work);
    Pool_apply_flags(8, 2);
    controller->f00 = 0;
}

/* Stores the addresses of St0c_pool_20_handler_rows, St0c_pool_40_handler_rows, St0c_pool_60_handlers, St0c_effect_kind_handlers, St0c_pool_C0_handlers and
 * St0c_pool_E0_handlers into the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void Stg_install_kind_handlers(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(St0c_pool_20_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(St0c_pool_40_handler_rows);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(St0c_pool_60_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(St0c_effect_kind_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(St0c_pool_C0_handlers);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(St0c_pool_E0_handlers);
}

extern u32 St0c_entry_backdrop_lists[], St0c_entry_spawn_lists[], St0c_entry_scratchpad50_words[], St0c_entry_environment_indices[];
extern u8 St0c_entry_environment_records[], St0c_environment_blocks[];
extern s8 St0c_entry_0_trigger_0_dest_stage;
extern s8 D_800B55FE[];

/* Draw set-up of the title entry D_800C1B61 selects (st0c's copy of the family in the st0b..st1e overlays): the list Backdrop_load_layers gets from St0c_entry_backdrop_lists, the entry's rectangle
 * (include/ovl/stgrect.h) to scratchpad 0x40..0x47 and its word to 0x48, STAGE_CLEAR_FIRST to 0x4C and a word of the entry's table to 0x50. In scene D_800C1B62 = 0 D_800B55FE becomes 1 when
 * flag 0x1A is set, else 0. In other scenes, entry 0's first trigger sends the player to st03 below scene 7 or st1b otherwise,
 * and the player's byte f44E becomes 1. Then the spawn list (Stage_spawn_entry_list), the block and record
 * (Scene_apply_environment), Map_overlay_select_stage_row(0) and the controller's next step Stg_entry_finish_tracking_and_flags. The player pointer is formed after the 0x48 store, before the scene branch (v1),
 * and used only in the nonzero-scene arm, which never calls Sce_flag_test (device class D7, see the marker below). */
/* FAKEMATCH(frame-pad, D7): `entry` is an unused local (frame-pad, refused 2026-11-02), and the player pointer pl is formed early, after the 0x48 store and before the scene branch, for its one use in the nonzero-scene arm (D7, refused 2026-10-26 / 11-02) */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    Backdrop_load_layers(PS1_P(u32, St0c_entry_backdrop_lists[D_800C1B61[0]]));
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
    /* NEEDED: rect_off's last read as an offset is on this line, so its reuse for the entry word is the allowed dead-variable reuse (user
     * 2026-10-24, mainrule1 2026-11-02); a separate `word` local measures MATCH too (tools/diff.py --nonmatching), so it is the form kept, not a device */
    rect_off = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    pl = (PL_WORK *)Player_work;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    if (D_800C1B62[0] == 0) {
        if (Sce_flag_test(0x1A) == 0) {
            D_800B55FE[0] = 0;
        } else {
            D_800B55FE[0] = 1;
        }
    } else {
        if (D_800C1B62[0] < 7) {
            St0c_entry_0_trigger_0_dest_stage = 3;
        } else {
            St0c_entry_0_trigger_0_dest_stage = 0x1B;
        }
        pl->f44E = 1;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = St0c_entry_scratchpad50_words[D_800C1B61[0]];
    Stage_spawn_entry_list(PS1_P(u8, St0c_entry_spawn_lists[D_800C1B61[0]]), D_800C356D[0]);
    rec = D_800C1B61[0];
    Scene_apply_environment(&St0c_environment_blocks[St0c_entry_environment_indices[rec] * 8], &St0c_entry_environment_records[rec * 40]);
    Map_overlay_select_stage_row(0);
    Stg_entry_finish_tracking_and_flags();
}

/* Scene_clear_spawned_actor_tracking(), then Scene_apply_area_lock_rows(St0c_scene_lock_slot_ids, &St0c_area_lock_flag_rows[D_800C1B62[0]]), then D_800989FC =
 * 0. */
void Stg_entry_finish_tracking_and_flags(void) {
    Scene_clear_spawned_actor_tracking();
    Scene_apply_area_lock_rows(St0c_scene_lock_slot_ids, (u8 *)&St0c_area_lock_flag_rows[D_800C1B62[0]]);
    D_800989FC = 0;
}

/* When Sce_flag_test(0x1FF) is 0: calls the handler St0c_entry_scene_handlers[D_800C1B61[0]] with the record at
 * D_800989F8. Then, tested again, when Sce_flag_test(0x1FF) is nonzero: calls the handler
 * St0c_area_handler_rows[D_800C1B62[0]][D_800C1B61[0]] with it. */
void Stg_area_handler_run(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        PS1_FN(StgFnR, St0c_entry_scene_handlers[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(StgFn, PS1_P(u32, St0c_area_handler_rows[D_800C1B62[0]])[D_800C1B61[0]])((StgRec *)D_800989F8);
    }
}

/* Area 0 handler of the South Cardon area table St0c_area0_entry_handlers (St0c_area_handler_rows[0]): on its first step (f04 = 0) spawns record
 * St0c_area0_spawn_record (Scene_spawn_record) and clears bit 0x20 of its byte +6, then swaps the IDX node of the map tile under the point
 * (0xB00, 0, 0x900) for the node keyed 0xE0100 (Stage_idx_swap_node) and marks the step 0xFF (done). */
void St0c_spawn_area_record_and_swap_tile_node(StgRec *area) {
    s16 point[3];
    StgRec *spawned;

    if (area->f04 == 0) {
        spawned = (StgRec *)Scene_spawn_record(St0c_area0_spawn_record);
        spawned->f06 &= 0xDF;
        point[0] = 0xB00;
        point[1] = 0;
        point[2] = 0x900;
        Stage_idx_swap_node(Map_cell_tile(point), 0xE0100);
        area->f04 = 0xFF;
    }
}

/* When f04 is 0: Scene_spawn_list(St0c_spawn_list_C7A8_C7B8), f04 = 0xFF. */
void St0c_spawn_list_set_FF_C7A8_0(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0c_spawn_list_C7A8_C7B8);
        rec->f04 = 0xFF;
    }
}

/* Area step table St0c_area1_entry_handlers selects this empty list handler in slot 1. */
void St0c_idle_area_entry_C7A8_1(StgRec *rec) {}

/* Once-only spawn: while the record's byte f04 (offset 0x04) is 0, spawns the objects of the list St0c_spawn_list_C7A8_C7B8 with Scene_spawn_list, then sets f04 to 0xFF so it does not run again. */
void St0c_spawn_list_set_FF_C7B8_0(StgRec *obj) {
    if (obj->f04 == 0) {
        Scene_spawn_list(St0c_spawn_list_C7A8_C7B8);
        obj->f04 = 0xFF;
    }
}

/* Area step table St0c_area2_entry_handlers selects this empty list handler in slot 1. */
void St0c_idle_area_entry_C7B8_1(StgRec *rec) {}

/* Starts transition 0x1E if flag 0x30 is clear. When the flag is
 * set, clears the count for IDX slot 0x19D and applies the scene flags. */
void Stg_step_subgate_flag_transition(StgRec *ctl) {
    s32 step = ctl->f04; /* signed: the asm compares with slti */

    if (step != 1) {
        /* the compare chain of a two-case switch without a jump table */
        if (step >= 2) {
            return;
        }
        if (step != 0) {
            return;
        }
        if (Sce_flag_test(0x30) == 0) {
            Scene_start_transition(0x1E);
            ctl->f04 = ctl->f04 + 1;
        } else {
            /* the increment is in both arms, as in the original (the load is repeated in each) */
            ctl->f04 = ctl->f04 + 1;
        }
    } else {
        if (Sce_flag_test(0x30) != 0) {
            Stage_idx_clear_hp(0x19D);
            Scene_apply_area_lock_rows(St0c_scene_lock_slot_ids, St0c_flag30_lock_flags);
            ctl->f04 = 0xFF;
        }
    }
}

/* Requests Sub-Gate transition 0x18 once story flag 0x28 is set. */
void St0c_step_flag_28_transition(StgRec *rec) {
    if (Sce_flag_test(0x28) != 0) {
        Scene_start_transition(0x18);
    }
}

/* When f04 is 0: Scene_spawn_list(St0c_scene_spawn_list_ab), Stage_idx_clear_hp(0x19D), f04 = 0xFF. */
void St0c_scene_spawn_list_once_a(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0c_scene_spawn_list_ab);
        Stage_idx_clear_hp(0x19D);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Scene_spawn_list(St0c_scene_spawn_list_ab), Stage_idx_clear_hp(0x19D), f04 = 0xFF. */
void St0c_scene_spawn_list_once_b(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0c_scene_spawn_list_ab);
        Stage_idx_clear_hp(0x19D);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Scene_spawn_list(St0c_scene_spawn_list_c), Stage_idx_clear_hp(0x19D), f04 = 0xFF. */
void St0c_scene_spawn_list_once_c(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0c_scene_spawn_list_c);
        Stage_idx_clear_hp(0x19D);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Scene_spawn_list(St0c_scene_spawn_list_d), Stage_idx_clear_hp(0x19D), f04 = 0xFF. */
void St0c_scene_spawn_list_once_d(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0c_scene_spawn_list_d);
        Stage_idx_clear_hp(0x19D);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Scene_spawn_list(St0c_scene_spawn_list_e), Stage_idx_clear_hp(0x19D), f04 = 0xFF. */
void St0c_scene_spawn_list_once_e(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0c_scene_spawn_list_e);
        Stage_idx_clear_hp(0x19D);
        rec->f04 = 0xFF;
    }
}

/* When f04 is 0: Scene_spawn_list(St0c_scene_spawn_list_f), Stage_idx_clear_hp(0x19D), f04 = 0xFF. */
void St0c_scene_spawn_list_once_f(StgRec *rec) {
    if (rec->f04 == 0) {
        Scene_spawn_list(St0c_scene_spawn_list_f);
        Stage_idx_clear_hp(0x19D);
        rec->f04 = 0xFF;
    }
}

u8 *Scene_spawn_preserving_slot(u8 *);
extern u8 St0c_flag_21B_spawn_record[];

/* Area 0 handler of the South Cardon flag table St0c_entry_scene_handlers, whose other areas are Stg_flag_1FF_set. When the byte at
 * D_800989FC is 0, scene flag 0x21B is set and 0x22A is clear, it spawns record St0c_flag_21B_spawn_record (Scene_spawn_preserving_slot). It always
 * sets flag 0x1FF and returns 0. */
s32 St0c_flag_1FF_set_with_flag_21B_spawn(StgRec *area) {
    if ((*(u8 *)&D_800989FC == 0) && (Sce_flag_test(0x21B) != 0) && (Sce_flag_test(0x22A) == 0)) {
        Scene_spawn_preserving_slot(St0c_flag_21B_spawn_record);
    }
    Sce_flag_set(0x1FF);
    return 0;
}

/* An area handler (TitleCtl): sets scene flag 0x1FF (Sce_flag_set), which switches Stg_area_handler_run to its second table, and returns 0. */
s32 Stg_flag_1FF_set(StgRec *h) {
    Sce_flag_set(0x1FF);
    return 0;
}

/* Requests entry point `entry` of the current stage (as st0b Stg_request_entry_in_current_stage; include/stgreq_ids.h):
 * D_800C356C = -1, Stage_request_entry = entry, D_800C356D[0] = 0, D_800C3571 = 0xFF, D_800C3570 = 0xFF
 * and Stage_request_stage = *Game_stage (the byte). */
void Stg_request_entry_in_current_stage(s32 entry) {
    D_800C356C = -1;
    Stage_request_entry = entry;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    Stage_request_stage = *Game_stage;
}

/* When f0D is 0: the byte at +0x448 = 0, f0D += 1. */
void Stg_cue_player_idle(StgRec *rec) {
    if (rec->f0D == 0) {
        ((PL_WORK *)rec)->f448 = 0;
        rec->f0D = rec->f0D + 1;
    }
}

/* Switch on f0D. Case 0: the byte at +0x448 = 0xD, f0E = 0, f0D += 1. Case 1: f0E += 1 and the
 * word at +0x430 += 0xFFFB0000; when f0E (as s8) reaches 0x1E: f0C = 0, f0D = 0. */
void Stg_cue_player_walk_neg_z_30_ticks(StgRec *rec) {
    s32 state;

    state = rec->f0D;
    switch (state) {
    case 0:
        ((PL_WORK *)rec)->f448 = 0xD;
        rec->f0E = 0;
        rec->f0D = rec->f0D + 1;
        return;
    case 1:
        /* matching form: `rec->f0E` read twice (cached in a local: 19 differing lines, 124 -> 128 B) */
        rec->f0E = rec->f0E + 1;
        ((PL_WORK *)rec)->savedFix.z = (s32) (((PL_WORK *)rec)->savedFix.z + 0xFFFB0000);
        if ((s8) rec->f0E == 0x1E) {
            rec->f0C = 0;
            rec->f0D = 0;
        }
        return;
    }
}

/* Switch on f0D. Case 0: the byte at +0x448 = 0xC, f0D += 1. Case 1: the word at +0x430 +=
 * 0x50000. */
void Stg_cue_player_walk_pos_z(StgRec *rec) {
    s32 state;

    state = rec->f0D;
    switch (state) {
    case 0:
        ((PL_WORK *)rec)->f448 = 0xC;
        rec->f0D = rec->f0D + 1;
        return;
    case 1:
        ((PL_WORK *)rec)->savedFix.z += 0x50000;
        return;
    }
}

/* When f0D is 0: the byte at +0x448 = 0x80, the bytes at +0x168 and +0x169 = 0, f0D += 1. */
void Stg_cue_player_clear_script_bytes(StgRec *rec) {
    if (rec->f0D == 0) {
        ((PL_WORK *)rec)->f448 = 0x80;
        ((PL_WORK *)rec)->f168 = 0;
        ((PL_WORK *)rec)->f169 = 0;
        rec->f0D = rec->f0D + 1;
    }
}

extern u32 St0c_scene_player_handlers[];

/* Player work: calls the handler St0c_scene_player_handlers[f0C (s8)] with it, then Math_round_fixed_to_s16 on (savedFix,
 * savedPos) and on (fix, pos). */
void Stg_cue_player_run(u8 *work) {
    PL_WORK *pl = (PL_WORK *)work;

    PS1_FN(StgFn, St0c_scene_player_handlers[*(s8 *)&pl->f0C])((StgRec *)pl);
    Math_round_fixed_to_s16(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
    Math_round_fixed_to_s16(((StgMotionArr *)pl)->fix.values, ((StgMotionArr *)pl)->pos.values);
}


/* On the player work (Player_work). When f10 is 0: if *Game_stage == STAGE_LAKE_JYUN, Stg_request_entry_in_current_stage(2) and
 * savedFix x and z = 0xFE000000, y = 0xFEFF0000; else Stg_request_entry_in_current_stage(0) and savedFix x =
 * 0x0C000000, z = 0x14000000, y = 0xFFFF0000; then in both cases savedRot.y = 0x800. When f10 is 0xA,
 * player f0C = 1 and f0D = 0. */
void Stg_cue_request_entry_place_player(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (rec->f10 == 0) {
        if (*Game_stage == STAGE_LAKE_JYUN) {
            Stg_request_entry_in_current_stage(2);
            pl->savedFix.x = 0xFE000000;
            pl->savedFix.z = 0xFE000000;
            pl->savedFix.y = 0xFEFF0000; /* stored in each arm: a shared temporary takes another register */
        } else {
            Stg_request_entry_in_current_stage(0);
            pl->savedFix.x = 0x0C000000;
            pl->savedFix.z = 0x14000000;
            pl->savedFix.y = 0xFFFF0000;
        }
        pl->savedRot.y = 0x800;
    }
    if (rec->f10 == 0xA) {
        pl->f0C = 1;
        pl->f0D = 0;
    }
}

/* By f10 of the record. 0: Stg_request_entry_in_current_stage(1) (6 when *Game_stage == STAGE_LAKE_JYUN) and mask 0x02 set in f00
 * of the record at f24. 5: fills a Pool_take_small_effect() record when it is not NULL (kind 1, f2 5, f0C
 * 5, f0E 2, f0D 0, f1C 0x85, f1E -0x16E, f20 -0xC8). 0x72: f09 = 1 and 0xAC: f09 = 0 in the record
 * at f24. */
void Stg_cue_request_entry_and_spawn_fx(StgHdlRec *h) {
    s32 stage_arg;
    StgFx *fx;
    StgRec *obj;

    if (((StgRec *)h)->f10 == 0) {
        stage_arg = 1;
        if (Game_stage[0] == STAGE_LAKE_JYUN) {
            stage_arg = 6;
        }
        Stg_request_entry_in_current_stage(stage_arg);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 5) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = 0x85;
            fx->f1E = -0x16E;
            fx->f0D = 0;
            fx->f20 = -0xC8;
        }
    }
    if (((StgRec *)h)->f10 == 0x72) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 1;
    }
    if (((StgRec *)h)->f10 == 0xAC) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 0;
    }
}

/* On the player work (Player_work), by f10 of the record. 0: Stg_request_entry_in_current_stage(2) when *Game_stage ==
 * 0xB, else Stg_request_entry_in_current_stage(0); mask 0x02 cleared in f00 of the record at f24; player f0C = 3, f0D =
 * 0. 1: mask 0x01 cleared in the player's f00. 0x14: mask 0x01 set in it. */
void Stg_cue_request_entry_clear_link(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((StgRec *)h)->f10 == 0) {
        if (Game_stage[0] == STAGE_LAKE_JYUN) {
            Stg_request_entry_in_current_stage(2);
        } else {
            Stg_request_entry_in_current_stage(0);
        }
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 &= 0xFD;
        pl->f0C = 3;
        pl->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 1) {
        pl->f00 &= 0xFE;
    }
    if (((StgRec *)h)->f10 == 0x14) {
        pl->f00 |= 1;
    }
}

/* By f10 of the record. 0: mask 0x02 set in f00 of the records at f28 and f2C, Stg_request_entry_in_current_stage(7) (2
 * unless *Game_stage == STAGE_LAKE_JYUN), player savedFix x, z, y = 0, player f0D = 0 and f0C = 0. 0xF: f09 +=
 * 1 in the records at f28 and f2C. 0x46: player f0C = 2, f0D = 0. */
void Stg_cue_request_entry_two_links(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (rec->f10 == 0) {
        PS1_P(StgRec, rec->f28)->f00 |= 2;
        PS1_P(StgRec, rec->f2C)->f00 |= 2;
        if (*Game_stage == STAGE_LAKE_JYUN) {
            Stg_request_entry_in_current_stage(7);
        } else {
            Stg_request_entry_in_current_stage(2);
        }
        pl->savedFix.x = 0; /* matching: the saved fixed-position clear in the order x, z, y (x, y, z order changes two listing lines) */
        pl->savedFix.z = 0;
        pl->savedFix.y = 0;
        pl->f0D = 0;
        pl->f0C = 0;
    }
    if (rec->f10 == 0xF) {
        PS1_P(StgRec, rec->f28)->f09 = PS1_P(StgRec, rec->f28)->f09 + 1;
        PS1_P(StgRec, rec->f2C)->f09 = PS1_P(StgRec, rec->f2C)->f09 + 1;
    }
    if (rec->f10 == 0x46) {
        pl->f0C = 2;
        pl->f0D = 0;
    }
}

extern u8 St0c_stage_start_spawn_records[10 * 0x14];
extern u8 St0c_stage_start_camera_commands[];
extern u8 St0c_stage_B_start_camera_commands[];
extern u8 St0c_stage_start_scene_cues[];

/* Step 3 of the stage-start scene: sets up its cue script. Camera_init_scene_motion(0, 0, 0), Pool_apply_flags(0x56, 0x80), the
 * camera stop-word address D_800BC7F0 = St0c_stage_B_start_camera_commands at Lake Jyun (stage 0xB), else St0c_stage_start_camera_commands; the cue script St0c_stage_start_scene_cues goes
 * into fA4 (run by the step handler each frame); Scene_spawn_record on the ten 0x14-byte spawn records at St0c_stage_start_spawn_records; then
 * the player's kind = 3, f09 = 1 and the word at +0x0C = 0. Copy: st0b (family 907). */
void Stg_stage_start_setup_cue_script(StgHdlRec *rec) {
    PL_WORK *pl;
    s32 i;
    u8 *p;

    Camera_init_scene_motion(0, 0, 0);
    Pool_apply_flags(0x56, 0x80);
    if (*Game_stage == STAGE_LAKE_JYUN) {
        D_800BC7F0 = PS1_A(St0c_stage_B_start_camera_commands);
    } else {
        D_800BC7F0 = PS1_A(St0c_stage_start_camera_commands);
    }
    rec->script_record = PS1_A(St0c_stage_start_scene_cues);
    i = 0;
    p = St0c_stage_start_spawn_records;
    do {
        Scene_spawn_record(p);
        i += 1;
        p += 0x14; /* PS1-layout: 0x14-byte spawn records */
    } while (i < 10);
    pl = (PL_WORK *)Player_work;
    pl->kind = 3;
    pl->f09 = 1;
    STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
}

/* When f08 != 0xFF: calls the code address in the word at +4 of the record whose address is in
 * fA4, with the record. */
void Stg_run_row_handler(StgHdlRec *rec) {
    if (rec->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, rec->script_record)[1])(rec);
    }
}

/* The step handler of the stage-start scene (the same function as st0b Stg_stage_start_step; the stage is 0xB or another, by Game_stage), on the step byte f04 of its record: 0 waits until
 * Actor_end_check lets the player be set, calls Sound_request_mix_fade (0x10) and Sound_key_off_voices_15_to_23 and queues the CD file 0x20010013 (stage 0xB) or 0x2000000E, 1 waits for Cd_is_reading and loads the
 * word at +0xC with 0x17, 2 counts it down to 0, 3 runs Stg_stage_start_setup_cue_script on the record, 4 waits until Fade_timer is 0 and the byte at the address in fA4 is 0xFF or Scene_check_skip_request reports
 * done, then calls Fade_start_task (10), 5 (also run every frame from 3 on) runs the handler of the table at fA4 (Stg_run_row_handler), Stg_cue_player_run on the player, copies the player's saved
 * position and rotation into the camera words D_800C3560.. while the camera mode D_800C356C is -1, runs Camera_step_scene_script and Scene_step_script_record and, in step 5 with Fade_timer and D_80098788 clear,
 * sets camera mode 2 with the stage's fixed camera (stage 0xB: 0x14, (0x100, -1, -0x7300), rotation 0; else 0xE, (-0xC6B, -0x181, 0xB00), rotation 0x400), clears the record's f00 (so it
 * stops), queues Cd_enqueue_2 (0, 1, 0), sets bit 0 of the player's first byte and calls Actor_work_clear. */
void Stg_stage_start_step(StgHdlRec *hdl) {
    s8 *mode; /* the byte's address is kept in a register (s1) across the case-5 code; D_800C356C used directly is re-formed at each access */
    switch (((StgRec *)hdl)->f04) {
    case 0:
        if (Actor_end_check((u8 *)Player_work) != 0) {
            Sound_request_mix_fade(0x10U);
            Sound_key_off_voices_15_to_23();
            if (Game_stage[0] == STAGE_LAKE_JYUN) {
                Cd_enqueue_4_id(0x20010013);
            } else {
                Cd_enqueue_4_id(0x2000000E);
            }
            ((StgRec *)hdl)->f04 += 1;
        }
        return;
    case 1:
        if (Cd_is_reading() != 0) {
            hdl->countdown = 0x17;
            ((StgRec *)hdl)->f04 += 1;
        }
        return;
    case 2:
        hdl->countdown -= 1;
        if (hdl->countdown == 0) {
            ((StgRec *)hdl)->f04 += 1;
        }
        return;
    case 3:
        Stg_stage_start_setup_cue_script(hdl);
        ((StgRec *)hdl)->f04 += 1;
        /* fallthrough */
    case 4:
        if (Fade_timer == 0 && (*PS1_P(u8, hdl->script_record) == 0xFF || Scene_check_skip_request() != 0)) {
            Fade_start_task(0xAU);
            ((StgRec *)hdl)->f04 += 1;
        }
        /* fallthrough */
    case 5:
        Stg_run_row_handler(hdl);
        Stg_cue_player_run((u8 *)Player_work);
        mode = &D_800C356C;
        if (*mode == -1) {
            /* the upper halves of the player's 16.16 savedFix words (the st0b copy Stg_stage_start_step's form) */
            D_800C3560 = ((PL_WORK *)Player_work)->savedFix.x >> 16;
            D_800C3562 = ((PL_WORK *)Player_work)->savedFix.y >> 16;
            D_800C3564 = ((PL_WORK *)Player_work)->savedFix.z >> 16;
            D_800C356A = ((PL_WORK *)Player_work)->savedRot.y;
        }
        Camera_step_scene_script();
        Scene_step_script_record();
        if (((StgRec *)hdl)->f04 == 5 && Fade_timer == 0 && D_80098788 == 0) {
            if (Game_stage[0] == STAGE_LAKE_JYUN) {
                *mode = 2;
                Stage_request_stage = 0x14;
                D_800C3560 = 0x100;
                D_800C3562 = -1;
                D_800C3564 = -0x7300;
                Stage_request_entry = 0;
                D_800C356A = 0;
                /* the three stores below are written in both arms (cross-jumped back); a shared tail loads the constants after the join */
                D_800C356D[0] = 0;
                D_800C3571 = 0xFF;
                D_800C3570 = 2;
            } else {
                *mode = 2;
                Stage_request_stage = 0xE;
                D_800C3560 = -0xC6B;
                D_800C3562 = -0x181;
                D_800C3564 = 0xB00;
                D_800C356A = 0x400;
                Stage_request_entry = 0;
                D_800C356D[0] = 0;
                D_800C3571 = 0xFF;
                D_800C3570 = 2;
            }
            ((StgRec *)hdl)->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)Player_work)->f00 |= 1;
            Actor_work_clear((u8 *)Player_work);
        }
        return;
    default:
        return;
    }
}

/* Calls St0c_hopper_handlers[f08] with the record, then clears the word at +0x35C. */
void Stg_run_state_clear_f35C(ObjHdr *hdr) {
    PS1_FN(StgU8Fn, St0c_hopper_handlers[((StgRec *)hdr)->f08])((u8 *)hdr);
    STG_SET_HALF_PAIR(((StgRec *)hdr)->f35C, ((StgRec *)hdr)->f35E, 0, 0);
}

/* The Stg_hopper_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st05, st06, st0a, st10, st11. */
/* Entry 0 of the mode table St0c_hopper_handlers: set-up of the object the throw makes (st05 Stg_step_companion_throw). Sets the scale words, colour, sub flags
 * 0x10E, f37E = 0x12C, f78 = St0c_hopper_collision_bounds and f6E/fB0/fB2 from byte 0x18 of its kind row, clears its work fields; f03 = 0, 1 or 2 sets mode 1
 * with f09 = 0, 2 or 3 and starts animation 0 (1 also clears flags mask 0x100). Then Stg_actor_shadow_step. Same asm: st05 Stg_hopper_init. */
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
        obj->f78 = PS1_A(St0c_hopper_collision_bounds);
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
extern u32 St0c_shadow_actor_mode_handlers[];
/* Saves the actor transform before its state handler runs each frame.
 * Advances animation, timers and collision, then draws the enabled effect
 * from a shadow position lowered by 0x28. The two effect words are callee state.
 * Slot 1 of st0c's shadow actor table (as st10's Stg_actor_shadow_step): the copy of Stg_actor_shadow_step. */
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
    PS1_FN(StgFn, St0c_shadow_actor_mode_handlers[actor->f09])(actor);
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

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0c_defer_record_3C0_free_2114(u8 *rec) {
    Pool_defer_class20_free(rec);
}

/* Switch on state; the record's tail at +0x348 is the sub-record. State 0: state += 1, fAC = 0,
 * falls through. State 1: when mask 0x10 of the sub flags is set or the sub word at +0x14 has a
 * nonzero mask 0x00FFFFFF, sets mask 0x01 in the sub flags. */
void Stg_hopper_wait_hit(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 state = obj->state; /* u8: a u32 or s32 local changes 4 lines, 108 -> 104 B (tools/formlint.py) */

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

/* The Stg_hopper_hop_short family (same asm, tools/families.py --extent; m7-extfam1 r1): also st05, st06, st0a, st10, st11. */
/* Switch on state with the sub-record at +0x348 (falls through 0 -> 1 -> 2). 0: state += 1, fAC =
 * 0x21, f44 = 0xD, f46 = -0x18, f110 = 7, sub f4 = 4, f8 = 0, mask 0x08 cleared in the sub flags.
 * Case 1: sub f4 -= 1; while it is >= 0 (as s16) the step returns, after Actor_move_by_heading and
 * Contact_move_actor when it is 0 or 1; once negative: f4 = 7, fAC = 0x22, state += 1. 2: f4 -= 1, f46
 * = (4 - f4) * 8, Actor_move_by_heading, Contact_move_actor; if the hit result has mask 0xF00 then f44 = 0;
 * with mask 0x1000 and f4 <= 0: f4 = 0x12, fAC = 0x23, state += 1. 3: f4 -= 1; when it is < 0:
 * f110 = 6 and mask 0x109 set in the sub flags. */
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

/* The one-shot step handler of a stage object that hops (the same handler as st05 St05_step_one_shot_hop; which object it is was not seen), on the state byte f0A with the
 * countdown sub->f4: 0 sets animation 0x25 and the velocity pair f44/f46 and falls into 1, which counts 4 frames down, moving the record each frame (Actor_move_by_heading,
 * Contact_move_actor); 2 (animation 0x26, 12 frames) is the arc: the vertical speed f46 grows by 8 a frame, a hit mask with bits 0xF00 (a wall) zeroes the horizontal speed f44,
 * and bit 0x1000 (the ground) once the countdown has run out starts state 3 (animation 0x27, 39 frames); 3 then 4 (animation 0x28, 18 frames) are plain waits, after which
 * the flags get 0x109 and f110 becomes 6 (the object is done). Any other state does nothing. */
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

/* The state handler of a stage object that launches itself and hops (the same function as st11 func_80100EA4; which object it is was not seen), on the state byte f0A with the
 * group at 0x348: state 4 spawns four effects (kind 3) at the vectors of obj->f180 that the row St0c_hopper_puff_points[f0B] names, one row each time the counter sub->f4 reaches
 * St0c_hopper_puff_frames[f0B] (while fewer than 3 hits are counted in sub->f34), and advances f0B modulo 4 and the counter modulo 0x40; when bit 0x20000000 of the group's word at 0x14 is set it
 * instead turns toward the bearing Bearing_turn_quadrant gives and falls into state 0 (animation 4, launch velocity (0x100, -0x300), sound 0xA2); states 1 and 2 move the record
 * (Actor_move_by_heading, vertical speed f46 += f4E), read the hit mask (Contact_move_actor): a wall (0xF00) half-turns the heading f56, the ground (0x1000) counts a hit once (sound 0xDA, Stage_pickup_drop_row
 * from the second landing on), sets the small hop velocity (0x60, -0x200) and goes to the next state; state 3 waits for the byte fA4 to clear, then sets animation 5. Every call sets
 * the colour word f15E = 0x190C. */
void Stg_hopper_bounce_drop(StgRec *obj) {
    StgSubHit *sub = (StgSubHit *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 i;
    s32 hit;
    s32 r;
    StgFx *fx;

    switch (obj->state) {
    case 4:
        if (!(sub->hit_word & 0x20000000)) {
            if (sub->puff_frame == St0c_hopper_puff_frames[obj->f0B]) {
                if (sub->drops < 3) {
                    i = 0;
                    do {
                        fx = (StgFx *)Pool_take_small_effect();
                        if (fx == NULL) {
                            break;
                        }
                        fx->flag = 3;
                        fx->kind = 0x83;
                        fx->f3 = 0;
                        fx->f1C = obj->f180[St0c_hopper_puff_points[obj->f0B][i]].vx;
                        fx->f1E = (u16)obj->f180[St0c_hopper_puff_points[obj->f0B][i]].vy - i * 0xC;
                        fx->f20 = obj->f180[St0c_hopper_puff_points[obj->f0B][i]].vz;
                        i++;
                    } while (i < 4);
                    obj->f0B = (obj->f0B + 1) & 3;
                }
            }
            sub->puff_frame = ((u16)sub->puff_frame + 1) & 0x3F;
            break;
        }
        r = Bearing_turn_quadrant(&obj->pos, (u8 *)sub + 0x1C /* PS1-layout */, obj->f56, 0);
        if (r & 0xFFFF0000) {
            obj->f56 = (r + 0x800) & 0xFFF;
        } else {
            obj->f56 = r;
        }
        /* Matching form: one halfword clear over state and f0B (the two byte stores change eight listing lines and the size): the
         * named pair macro (class A1, user 2026-11-08); case 0 below stores f0B again before any read or call. */
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* fall through */
    case 0:
        obj->anim_id = 4;
        /* Matching form: f44 and f46 are stored again below before they are read; the first pair is kept because removing it changes nine lines and the size. */
        obj->vel_x = -0x100;
        obj->vel_y = 0x300;
        obj->f0B = 0;
        obj->f110 = 7;
        obj->state++;
        sub->f8 = 0;
        sub->puff_frame = 0;
        sub->flags = (sub->flags | 0x20) & 0xFFB3;
        obj->vel_x = 0x100;
        obj->vel_y = -0x300;
        obj->accel_y = 0x80;
        Sound_queue_command_at(0xA2, &obj->pos);
        /* fall through */
    case 1:
    case 2:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
        obj->vel_y = (u16)obj->vel_y + (u16)obj->accel_y;
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->f56 = ((u16)obj->f56 + 0x800) & 0xFFF;
            }
            if (hit & 0x1000) {
                if (!(sub->flags & 0x40)) {
                    sub->flags |= 0x40;
                    if (sub->flags & 0x80) {
                        if (sub->drops < 3) {
                            sub->drops++;
                            Stage_pickup_drop_row((u8 *)obj, &obj->pos, 1);
                        }
                    }
                    sub->flags |= 0x80;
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

/* The Stg_hopper_chase_player family (same asm, tools/families.py --extent; m7-extfam1 r1): also st05, st06, st0a, st10, st11. */
/* Steering step (state 0 first sets f44 = 0xC0, f66 = 0x18, fAC = 9): turns f56 toward the player (Bearing_step_yaw), moves by f44 and sets
 * pos.y / f20 from the ground height (Record_height_probe). A wall hit (mask 0xF00) or a height change over 0x10 from pos2 restores pos and fix
 * and half-turns. When the low nine bits of the sub f2/cnt halfword are 0 it sets f09 = 1 and clears state and f0B. */
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s2 at entry (addiu s2, s1, 0x348) and keeps it across the four calls for its one
 * read (lhu 0x2(s2), the f2/cnt halfword: STG_GET_BYTE_PAIR_HALF, user 2026-11-10 question 31); tail is a real member's own type. */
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

/* The Stg_actor_shadow_take_hit family (same asm, tools/families.py --extent; m7-extfam1 r1): also st05, st06, st0a, st10, st11. */
/* Returns 1. Damage amount is the low 24 bits (mask 0x00FFFFFF) of the word at +0x35C; when it is nonzero:
 * if mask 0x38000000 of that word is set: fB2 = f6E, f6E -= amount (kept in a u16); if f6E
 * (as s16) is then <= 0: fB2 = f6E = -1, mask 0x0C cleared in the halfword at +0x348, amount = the
 * byte at +0x19 of the record whose address the table D_80098844 holds at f02, up to four
 * Pool_take_small_effect effect records (kind 1, f2 0x83, f3 3, f1C/f1E/f20 from f180[St0c_hopper_burst_points[i]]
 * vx/vy/vz with f1E lowered by i * 0xC; the loop stops when the call returns NULL), then f09 = 3
 * and the halfword at +0xA = 0. Next, still inside mask 0x38000000: when mask 0x08 of the halfword
 * at +0x348 is set: the halfword at +0x352 += amount and, when mask 0x20000000 of the word at +0x35C
 * is set or that halfword (as s16) >= the same +0x19 byte: Sound_queue_command_at(0xA2, &pos), r =
 * Bearing_turn_quadrant(...), f56 = r + 0x800, f09 = 1 if r has any of mask 0xFFFF0000 else 2, the +0x352
 * halfword = 0; then the halfword at +0xA = 0 regardless. When mask 0x08 is clear:
 * Sound_queue_command_at(0xA0, &pos). After either, f15E = 0x7FFF. When mask 0x38000000 is clear:
 * Sound_queue_command_at(0xA3, &pos). */
s32 Stg_actor_shadow_take_hit(StgRec *rec) {
    StgDamageTail *t = (StgDamageTail *)((u8 *)rec + 0x348); /* PS1-layout */
    s32 amount;
    s16 i; /* matching form: a narrow loop index (an s32 index changes 59 lines: sign extension and register allocation) */
    u16 nw;
    StgFx *fx;
    s32 r;

    amount = ((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & ((1u << 24) - 1);
    if (amount != 0) {
        if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */ & 0x38000000) {
            /* matching form: `rec->f6E` read twice (cached in a local: 13 differing lines, 600 -> 604 B) */
            rec->fB2 = rec->f6E;
            nw = rec->f6E - amount;
            rec->f6E = nw;
            if ((s16)nw <= 0) {
                rec->fB2 = -1;
                rec->f6E = -1;
                rec->sub.flags = rec->sub.flags & 0xFFF3;
                i = 0;
                amount = PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * 4))[0x19]; /* PS1-layout */
                do {
                    fx = (StgFx *)Pool_take_small_effect();
                    if (fx == NULL) {
                        break;
                    }
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 3;
                    fx->f1C = rec->f180[St0c_hopper_burst_points[i]].vx;
                    fx->f1E = rec->f180[St0c_hopper_burst_points[i]].vy - i * 0xC;
                    fx->f20 = rec->f180[St0c_hopper_burst_points[i]].vz;
                    i++;
                } while (i < 4);
                rec->f09 = 3;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            }
            if (((StgSub *)t)->flags & 8) {
                /* matching form: `t->fA` read twice (cached in a local: 7 differing lines, 600 -> 604 B) */
                t->flinch_damage = t->flinch_damage + amount;
                if ((*(u32 *)((u8 *)t + 0x14) /* PS1-layout */ & 0x20000000) || ((s16)t->flinch_damage >= PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * 4))[0x19] /* PS1-layout */)) {
                    Sound_queue_command_at(0xA2, &rec->pos);
                    r = Bearing_turn_quadrant(&rec->pos, (u8 *)t + 0x1C /* PS1-layout */, rec->f56, 0);
                    rec->f56 = r + 0x800;
                    if (r & 0xFFFF0000) {
                        rec->f09 = 1;
                    } else {
                        rec->f09 = 2;
                    }
                    t->flinch_damage = 0;
                }
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            } else {
                Sound_queue_command_at(0xA0, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St0c_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St0c_near_actor_handlers[obj->f08])(obj);
}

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
    actor->f10 = PS1_A(St0c_near_actor_reach_box);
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

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St0c_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St0c_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    s32 *shape = St0c_near_actor_draw_parameters[actor->f02];
    StgSub *sub = &actor->sub;
    s32 ground_y;

    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St0c_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            ground_y = Record_height_probe((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)(s32)actor->pos.y << 16;
        }
        if (actor->prev_anim_id != (u8)actor->anim_id) {
            Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        /* matching form: the call is written in each arm (one call with a conditional second argument changes six lines) */
        if (sub->flags & 2) {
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

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St0c_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_idle_state_handlers[obj->state])(obj);
}

/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * fAC = Stg_near_stand_anim(f02), f350 = St0c_idle_wait_delays[f0E & 3][rand() & 0xF], state += 1. */
void Stg_idle_wait_start(StgRec *rec) {
    u8 *row = St0c_idle_wait_delays[rec->f0E & 3];

    rec->anim_id = Stg_near_stand_anim(rec->f02);
    rec->f350 = row[rand() & 0xF];
    rec->state++;
}

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * f350 -= 1; when it reaches 0: f350 = 0x78 if f02 is 0x49, else 1; fAC = Stg_near_action_anim(f02);
 * state += 1. */
void Stg_idle_wait(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        if (rec->f02 == 0x49) {
            rec->f350 = 0x78;
        } else {
            rec->f350 = 1;
        }
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * Decrements f350 unless it is already 0; when it is or becomes 0 and fA7 < 0: if f02 is 0x49, fAC
 * = 9 and state += 1; else state = 0. */
void Stg_idle_action_end(StgRec *rec) {
    if (rec->f350 == 0 || --rec->f350 == 0) {
        if (rec->fA7 < 0) {
            if (rec->f02 == 0x49) {
                rec->anim_id = 9;
                rec->state++;
            } else {
                rec->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * When fA7 < 0: state = 0. */
void Stg_idle_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 0;
    }
}

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St0c_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_near_mode1_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * f35C = 0; f35E and f366 = f0E * 8; f44 = Stg_near_move_speed(rec, 1); f46 = 0; f48 = 0; state += 1. */
void Stg_near_mode1_begin(StgRec *rec) {
    rec->f35C = 0;
    rec->f35E = rec->f366 = rec->f0E * 8;
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->state++;
}

/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * Picks s = St0c_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)]. 0: fAC = Stg_near_walk_anim(f02), f44 =
 * Stg_near_move_speed(rec, 1). 1: fAC = Stg_near_stand_anim(f02) and the row St0c_near_mode1_delays[1]. Otherwise: if sub
 * f16 equals (s16) sub f1E, s = 0xFF; else fAC = Stg_near_walk_anim(f02), f64 = sub fA (when sub f14 !=
 * 0) or (fA + 0x800) & 0xFFF, row St0c_near_mode1_turn_delays. Always then sub f8 = row[rand() & 0xF] (row
 * St0c_near_mode1_delays[0] unless set above); unless s is 0xFF, state += s + 1. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St0c_near_mode1_delays[0];
    u8 *idx = St0c_near_mode1_action_choices + (rec->f0D & 0x30);
    /* matching form: u8 `s` (as u32 or s32: 14 differing lines, 356 -> 352 B) */
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    switch (s) {
    case 0:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        rec->vel_x = Stg_near_move_speed(rec, 1);
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St0c_near_mode1_delays[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* matching form: `t->fA` read twice (cached in a local: 19 differing lines, 356 -> 340 B) */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St0c_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Actor_move_by_heading(rec, f44, 0, 0); f35E -= 1; when it reaches 0: f64 = (f0F & 0xF when f35C != 0,
 * else f0F >> 4) << 8 and state = 5; otherwise f350 -= 1 and when that reaches 0: state = 1;
 * otherwise when Stg_player_in_front_box(rec, 0x40, 0x64) != 0: fAC = Stg_near_stand_anim(f02), f350 =
 * 0x3C, state = 9. */
void Stg_near_mode1_walk(StgRec *rec) {
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (--rec->f35E == 0) {
        rec->f64 = ((rec->f35C != 0) ? ((u8)rec->f0F & 0xF) : ((u8)rec->f0F >> 4)) << 8; /* matching: f0F read in each arm (cached in a local: 12 differing lines, 228 -> 216 B) */
        rec->state = 5;
    } else if (--rec->f350 == 0) {
        rec->state = 1;
    } else if (Stg_player_in_front_box(rec, 0x40, 0x64) != 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->f350 = 0x3C;
        rec->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0: state = 1, f35C = 1 - f35C, f35E = f366 -
 * f35E. Always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = 1;
        rec->f35C = 1 - rec->f35C;
        rec->f35E = rec->f366 - rec->f35E;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); when it is 0: f350 = 0x14, fAC = Stg_near_stand_anim(f02),
 * state += 1. Always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *rec) {
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    if (delta == 0) {
        rec->f350 = 0x14;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->state++;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * f350 -= 1; when it reaches 0: fAC = Stg_near_action_anim(f02), f350 = 0x46, state += 1. */
void Stg_near_mode1_action_start(StgRec *rec) {
    rec->f350--;
    if (rec->f350 == 0) {
        rec->anim_id = Stg_near_action_anim(rec->f02);
        rec->f350 = 0x46;
        rec->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 < 0 and f02 is not 0x49: fAC = Stg_near_stand_anim(f02). Then the sub f8 (= f350) -= 1; when
 * it reaches 0: if f02 is 0x49, fAC = 9 and state = 10; else fAC = Stg_near_walk_anim(f02) and state +=
 * 1; in both cases f64 = sub fA (when sub f14 != 0) or (fA + 0x800) & 0xFFF, and sub f16 = sub
 * f1E. */
void Stg_near_mode1_action_wait(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */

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
        /* matching form: `t->fA` read twice (cached in a local: 12 differing lines, 232 -> 216 B) */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); f56 = (f56 + delta) & 0xFFF; when delta is 0: state = 1;
 * if f35C != 0: pos = f354, fix x, y, z = pos << 16 and f56 = f352; then f35C = 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    /* matching form: s16 `delta` (as s32: 1 differing line, 188 -> 184 B) */
    s16 delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);

    rec->f56 = (rec->f56 + delta) & 0xFFF;
    if (delta == 0) {
        rec->state = 1;
        if (rec->f35C != 0) {
            rec->pos = rec->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            rec->f56 = rec->f352;
        }
        rec->f35C = 1 - rec->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * f350 -= 1; when it reaches 0: if Stg_player_in_front_box(rec, 0x40, 0x64) != 0: when f35E >=
 * f366 - 5, f350 = 0x3C; else fAC = Stg_near_walk_anim(f02), state = 4, f64 = (f56 + 0x800) & 0xFFF; if
 * the player is not in the box: state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            if (rec->f35E >= rec->f366 - 5) {
                rec->f350 = 0x3C;
            } else {
                rec->anim_id = Stg_near_walk_anim(rec->f02);
                rec->state = 4;
                rec->f64 = (rec->f56 + 0x800) & 0xFFF;
            }
        } else {
            rec->state = 1;
        }
    }
}

/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When fA7 < 0: state = 8, fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->state = 8;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
    }
}

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St0c_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * f35C, f35E, f362, f46, f48 = 0; state += 1; f366 and f360 = f0E << 3. */
void Stg_near_mode2_begin(StgRec *rec) {
    u32 state = rec->state;
    u32 e = rec->f0E;
    s32 v;
    rec->f35C = 0;
    rec->f35E = 0;
    rec->f362 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    state++;
    v = e << 3;
    rec->f366 = v;
    rec->f360 = v;
    rec->state = state;
}

/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * sel = St0c_near_mode2_action_choices[rand() & 0xF], default row St0c_near_mode2_delays[0]. 0: state += 1 when f35E is 0, else +=
 * 2; when mask 0x08 of f0D is set f44 = Stg_near_move_speed(rec, 2) and fAC = 2, else f44 =
 * Stg_near_move_speed(rec, 1) and fAC = Stg_near_walk_anim(f02). 1: fAC = Stg_near_stand_anim(f02), row
 * St0c_near_mode2_delays[1], state += 3. 2: fAC = Stg_near_walk_anim(f02), row St0c_near_mode2_delays[2], f364 = (f56 + 0x800)
 * & 0xFFF, state += 4. Other values of sel change nothing. Always then sub f8 (= f350) =
 * row[rand() & 0xF]. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    StgSubTail *t;
    /* device: row address held across rand() (D7), refused */
    u8 *row = St0c_near_mode2_delays[0];
    s32 sel = St0c_near_mode2_action_choices[rand() & 0xF];

    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    switch (sel) {
    case 0:
        if (rec->f35E == 0) {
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
        row = St0c_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St0c_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        row = St0c_near_mode2_delays[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    t->countdown = row[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * f350 is a countdown, f352 a heading, f354 a position. When f362 is 0: if f35C is 0 and f360 == f366,
 * f56 = f352, pos = f354, and the fixed-point x, y, z (f1C, f20, f24) = pos << 16; otherwise
 * that copy is skipped. When f362 is nonzero: if f35C is 0 and f360 == 1: f56 = (f352 + 0x800) &
 * 0xFFF, pos = f354 and the same fixed-point copy. Then always Actor_move_by_heading(rec, f44, 0, 0) and
 * f360 -= 1. When f360 reaches 0: f64 = (f56 + 0x800) & 0xFFF, f35E = 1 - f35E, state = 1.
 * Otherwise f350 -= 1: when it reaches 0, state = 1; else when Stg_player_in_front_box(rec, 0x40,
 * 0x64) != 0: fAC = Stg_near_stand_anim(f02), f350 = 0x3C, state = 6. */
void Stg_near_mode2_walk(StgRec *rec) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (rec->f362 == 0) {
        if ((rec->f35C == 0) && (rec->f360 == rec->f366)) {
            rec->f56 = rec->f352;
            rec->pos = rec->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as rec->f362, so this is always true here); rec->f362 compiles
         * differently (StgSubTail now declares f1A at +0x1A; raw tail + 0x1A form kept as-is) */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            rec->f56 = (tail->home_heading + 0x800) & 0xFFF;
            rec->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
            rec->f20 = (u32)(s32)rec->pos.y << 16; /* the position's y, between x and z */
            rec->f24 = (u32)(s32)rec->pos.z << 16;
        }
    }
step:
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        rec->f64 = (rec->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        rec->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            rec->state = 1;
        } else if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_stand_anim(rec->f02);
            tail->countdown = 0x3C;
            rec->state = 6;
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
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350) (as s16); when it is 0: f35C = 1 - f35C if f35E != 0,
 * state = 1, f362 = 1 - f362, f360 = f366 - f360 + 1. Always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->f364, rec->f56, rec->f350);

    if ((s16)delta == 0) {
        if (rec->f35E != 0) {
            rec->f35C = 1 - rec->f35C;
        }
        rec->state = 1;
        rec->f362 = 1 - rec->f362;
        rec->f360 = rec->f366 - rec->f360 + 1;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * f350 -= 1; when it reaches 0: if Stg_player_in_front_box(rec, 0x40, 0x64) != 0: fAC =
 * Stg_near_walk_anim(f02), f350 = 0x64, state = 5, f364 = (f56 + 0x800) & 0xFFF; else state = 1. */
void Stg_near_mode2_blocked_wait(StgRec *rec) {
    if (--rec->f350 == 0) {
        if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->f350 = 0x64;
            rec->state = 5;
            rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        } else {
            rec->state = 1;
        }
    }
}

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St0c_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * f44 = Stg_near_move_speed(rec, 1); f46 = f48 = 0; f35C = f0E * 0x10; f35E = f0F * 0x10; state += 1. */
void Stg_wander_init(StgRec *rec) {
    rec->vel_x = Stg_near_move_speed(rec, 1);
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f35C = rec->f0E * 0x10;
    rec->f35E = rec->f0F * 0x10;
    rec->state++;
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
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *rec) {
    StgSubBox *t = (StgSubBox *)((u8 *)rec + 0x348); /* PS1-layout */
    u8 *row;
    u8 *away;
    u8 *wait;
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 s;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (rec->f02 == 0x2A) {
        row = St0c_wander_kind_2A_action_choices;
        away = St0c_wander_kind_2A_fast_walk_choices;
        wait = St0c_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St0c_wander_action_choices;
        away = St0c_wander_fast_walk_choices;
        wait = St0c_wander_delays;
    }
    s = row[rand() & 0xF];
    switch (s) {
    case 0:
        if ((rec->f0D & 8) || away[rand() & 0xF] != 0) {
            rec->anim_id = 2;
            rec->vel_x = Stg_near_move_speed(rec, 2);
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->vel_x = Stg_near_move_speed(rec, 1);
        }
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        break;
    case 2:
        hx = t->box_extent_x;
        hz = t->box_extent_z;
        dx = rec->pos.x - t->pos.x + ((s16)hx >> 1);
        dz = rec->pos.z - t->pos.z + ((s16)hz >> 1);
        if (dx < (s16)hx && dz < (s16)hz) {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = 2;
        } else {
            s = 0xFF;
        }
        break;
    default:
        rec->f64 = rand() & 0xFFF;
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        t->state_after_turn = 1;
        break;
    }
    t->countdown = wait[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) != 0: if f02 is 0x2A, f360 = the old state, state
 * = 6, f362 = (u8)fAC; otherwise state = 1; returns either way. Else Actor_move_by_heading(rec, f44, 0,
 * 0), then each axis is clamped to a box around its centre. x: centre f354.x, half-width f35C;
 * when pos.x > centre + half it becomes centre + half, else when pos.x < centre - half it becomes
 * centre - half; in either clamp case state = 5, f366 = 2, f64 = 0x1000 - f56, f350 += 0xA. z: centre the
 * halfword at +0x358, half-width f35E; the same clamp, with state = 5, f64 = (0x800 - f56) &
 * 0xFFF, f366 = 2, f350 += 0xA. Then the fixed-point x, y, z (f1C, f20, f24) = pos << 16; f350 -=
 * 1 and when it reaches 0: state = 1. */
void Stg_wander_walk(StgRec *rec) {
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s32 cur;
    s16 lo2;   /* matching: s16 (s32 gives 18 differing lines, 416 -> 412 B) */
    s16 half2; /* matching: s16 (s32 gives 17 differing lines, 416 -> 412 B) */
    s32 cur2;

    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        if (rec->f02 == 0x2A) {
            u32 old = rec->state;

            rec->state = 6;
            rec->f360 = old;
            rec->f362 = (u8)rec->anim_id; /* matching: the (u8) cast (without it 10 differing lines, 416 -> 424 B) */
            return;
        }
        rec->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    lo = rec->f354.x;
    half = rec->f35C;
    cur = rec->pos.x;
    if ((lo + half) < cur) {
        rec->pos.x = lo + half;
        rec->state = 5;
        rec->f366 = 2;
        rec->f64 = 0x1000 - rec->f56; /* matching: read again, not cached in a local (cached: 11 differing lines, 416 -> 412 B) */
        rec->f350 = rec->f350 + 0xA;
    } else if (cur < (lo - half)) {
        rec->pos.x = lo - half;
        rec->state = 5;
        rec->f366 = 2;
        rec->f64 = 0x1000 - rec->f56;
        rec->f350 = rec->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = rec->pos.z;
    if ((lo2 + half2) < cur2) {
        rec->pos.z = lo2 + half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        rec->pos.z = lo2 - half2;
        rec->state = 5;
        rec->f64 = (0x800 - rec->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    if (--t->countdown == 0) {
        rec->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)(obj + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) != 0: f360 = state, f362 = (u8)fAC, state = 6, fAC
 * = Stg_near_stand_anim(f02). Otherwise: f350 -= 1 (state = 1 when it reaches 0), Actor_move_by_heading(rec,
 * f44, 0, 0), f56 = (f56 + 0x80) & 0xFFF. */
void Stg_wander_circle(StgRec *rec) {
    if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
        rec->f360 = rec->state;
        rec->f362 = (u8)rec->anim_id; /* matching: the (u8) cast (without it 9 differing lines, 168 -> 176 B) */
        rec->state = 6;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    } else {
        if (--rec->f350 == 0) {
            rec->state = 1;
        }
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        rec->f56 = (rec->f56 + 0x80) & 0xFFF;
    }
}

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = Bearing_step_toward_angle(f64, f56, 0x40) (as s16); when it is 0: state = f366. Always f56 = (f56 +
 * delta) & 0xFFF. */
void Stg_wander_turn(StgRec *rec) {
    s16 delta;

    delta = Bearing_step_toward_angle(rec->f64, rec->f56, 0x40);
    if (delta == 0) {
        rec->state = rec->f366;
    }
    rec->f56 = (rec->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * f64 = (f56 + 0x800) & 0xFFF; fAC = Stg_near_walk_anim(f02); f366 = 1; state = 5. */
void Stg_wander_turn_away(StgRec *rec) {
    rec->f64 = (rec->f56 + 0x800) & 0xFFF;
    rec->anim_id = Stg_near_walk_anim(rec->f02);
    rec->f366 = 1;
    rec->state = 5;
}

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0c_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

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

/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * f56 = (f56 + (s16)Bearing_step_yaw(&pos, the position at Player_work_pos, f56, sub f6)) & 0xFFF. When
 * fA7 < 0: fAC = Stg_near_stand_anim(f02) and sub cnt -= 1. Then, when D_800987B0[0] is 0: sub cnt = 3,
 * mask 0x0004 cleared in sub flags, fAC = Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        rec->sub.cnt = 3;
        rec->sub.flags &= 0xFFFB;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns a byte by sub f2. 1: returns 1 when state is 4 or 5 or is 8, else 0. 3: returns 1 when
 * state is 4 or 5, else 0. Any other sub f2: 0. */
u8 Stg_near_face_skip_turn_back(StgRec *rec) {
    s32 s;

    switch (rec->sub.f2) {
    case 1:
        /* matching form: `rec->state` read twice (cached in a local: 8 differing lines, 132 -> 124 B) */
        s = rec->state;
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
        s = rec->state;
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

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St0c_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_near_mode5_step_handlers[obj->sub.cnt])(obj);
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

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0c_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * sub f4 = f56; sub f2 = fAC; r = Stg_player_in_front_box(rec, 0xFA, 0xC8). When r is nonzero: fAC
 * = Stg_near_stand_anim(f02); sub f6 = the absolute value of the (s16) bearing Bearing_step_yaw(&pos,
 * &player pos, f56, 0x800), shifted right by 3; sub cnt += 1; k = f0C. Otherwise: g = 1 when the
 * (s16) bearing Bearing_step_yaw(&pos, &player pos, f56, 0x20) is > 0, else 0; sub f6 = g; fAC = 3 if
 * g else 4; sub cnt = 4; k = f0C + 1. Finally Player_post_request(&pos, 0, 0, (u8)k). */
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
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3); /* matching: the (s16) casts of the turn (without them 6 to 9 differing lines, 340 -> 336 or 332 B) */
        sub->cnt++;
        k = (u8)rec->f0C; /* matching: the (u8) cast (without it 1 differing line) */
    } else {
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x20) > 0; /* matching: the (s16) cast (without it 5 differing lines, 340 -> 336 B) */

        sub->f6 = g;
        rec->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)rec->f0C + 1;
    }
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)k);
}

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] is 0: mask 0x0004 cleared in sub flags; fAC = 5 if sub f6 != 0 else 6; sub
 * cnt += 1. */
void Stg_near_mode6_behind_wait(StgRec *rec) {
    StgSub *s = &rec->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            rec->anim_id = 5;
        } else {
            rec->anim_id = 6;
        }
        s->cnt++;
    }
}

/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When fA7 < 0: fAC = Stg_near_stand_anim(f02), then fAC = sub f2 (overwriting that result); mask 0x02
 * set in sub flags; f09 = f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *rec) {
    if (rec->fA7 < 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
}

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0c_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * sub f4 = f56; sub f2 = fAC; D_800B51B9 = 0x10; D_800B51BA = 0; mask 0x02 cleared in the player's
 * f00. Calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&copy of pos, &player pos),
 * D_800A396C + 0x6C) with v = {pos.x, pos.y - 0x30, pos.z, v[3] left unset}. Then fAC =
 * Stg_near_stand_anim(f02); sub f6 = the absolute value of the (s16) bearing Bearing_step_yaw(&pos, &player
 * pos, f56, 0x800), shifted right by 3; sub cnt += 1. */
void Stg_near_mode7_camera_begin(StgRec *rec) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    rec->sub.f4 = rec->f56;
    rec->sub.f2 = rec->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&rec->pos;
    v[0] = rec->pos.x;
    v[1] = rec->pos.y - 0x30;
    v[2] = rec->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    rec->anim_id = Stg_near_stand_anim(rec->f02);
    sub = &rec->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) < 0)
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3)
                  : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() == 0: Player_post_request(&pos, 0xD, 0, (u8)f0C) and sub cnt += 1. Always f56 =
 * (f56 + (s16)Bearing_step_yaw(&pos, &player pos, f56, sub f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&rec->pos), 0xD, 0, (u8)rec->f0C);
        rec->sub.cnt++;
    }
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->sub.f6)) & 0xFFF;
}

/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub f6)) & 0xFFF. Then when D_800987B0[0] is 0:
 * mask 0x0004 cleared in sub flags, sub cnt += 2, fAC = Stg_near_stand_anim(f02),
 * Camera_move_end_scene_restore(); else when Game_work == 6: sub cnt += 1. */
void Stg_near_mode7_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt += 2;
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work == 6) {
        rec->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work == 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC), sub cnt -= 1. */
void Stg_near_mode7_play_wait(StgRec *rec) {
    if (Game_work == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        rec->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub f4, f56, sub f6). When (s16)delta is 0 or mask 0x80 of f0D is set, and
 * Camera_is_blending() == 0: D_800B51B9 = 0, D_800B51BA = 0, mask 0x02 set in the player's f00, fAC =
 * sub f2, mask 0x02 set in sub flags, f09 = f0D & 7. Always f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *rec) {
    StgSub *sub = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, rec->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)rec->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            rec->anim_id = sub->f2;
            sub->flags |= 2;
            rec->f09 = (u8)rec->f0D & 7;
        }
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St0c_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St0c_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * old = fAC; fAC = 8; sub cnt += 1; sub f4 = f56; sub f2 = old; sub f6 = the absolute value of the
 * (s16) bearing Bearing_step_yaw(&pos, Player_work_pos, f56, 0x800), shifted right by 3;
 * Player_post_request(&pos, 0, 0, (u8)f0C). */
void Stg_near_mode8_face_begin(StgRec *rec) {
    StgSub *sub;
    /* matching form: u8 `old` (as u32 or s32: 1 differing line, same size) */
    u8 old = rec->anim_id;

    rec->anim_id = 8;
    rec->sub.cnt++;
    rec->sub.f4 = rec->f56;
    rec->sub.f2 = old;
    sub = &rec->sub;
    /* matching form: the three `(s16)` casts (without one: 3 to 7 differing lines, 232 -> 224 B) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&rec->pos), 0, 0, (u8)rec->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub f6)) & 0xFFF. Then when D_800987B0[0] is 0,
 * fAC = 9, mask 0x0004 cleared in sub flags and sub cnt += 1. */
void Stg_near_mode8_face_track(StgRec *rec) {
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        rec->anim_id = 9;
        rec->sub.flags &= 0xFFFB;
        rec->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub f4, f56, sub f6). When fA7 < 0 and (s16)delta is 0: fAC =
 * Stg_near_stand_anim(f02), then fAC = sub f2 (overwriting it); mask 0x02 set in sub flags; f09 = f0D &
 * 7. Always f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *rec) {
    s32 delta = Bearing_step_toward_angle(rec->sub.f4, rec->f56, rec->sub.f6);

    if (rec->fA7 < 0 && (s16)delta == 0) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        rec->anim_id = rec->sub.f2;
        rec->sub.flags |= 2;
        rec->f09 = rec->f0D & 7;
    }
    rec->f56 = (rec->f56 + (s16)delta) & 0xFFF;
}

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * When the record at D_800B5334 is this record: f09 = 6 if f02 is 0x34, 7 if 0x11, 8 if 0x49, else
 * 4; sub cnt = 0; mask 0x0004 set and mask 0x0002 cleared in sub flags. */
void Stg_near_selected_mode_set(StgRec *rec) {
    StgRec *obj;
    StgSub *sub;
    s32 kind;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &rec->sub;
    if (obj == rec) {
        kind = obj->f02;
        if (kind == 0x34) {
            obj->f09 = 6;
        } else if (kind == 0x11) {
            obj->f09 = 7;
        } else if (kind == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* The action animation of a near actor of kind f02, which the idle and other mode handlers play after a wait (stored in fAC).
 * Switch on the low byte of id: 0, 0x39, 0x50 return 0; 0x11 returns 1; 0x2A returns 9; 0x53
 * returns 8 or 9 ((rand() & 1) | 8); any other value returns 8. */
s32 Stg_near_action_anim(s32 id) {
    switch (id & 0xFF) {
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
 * Returns 0 when id is 0x39, 0x4C or 0x4D, else 1. */
s32 Stg_near_walk_anim(u8 id) {
    switch (id) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)mode is not 1: returns 0x40 when f02 is 0x2A, 0x140 when f02 is 5, else 0x180. When
 * (u8)mode is 1: returns St0c_near_walk_speeds[f02]. */
s16 Stg_near_move_speed(StgRec *rec, s32 mode) {
    if ((u8)mode != 1) {
        /* matching form: `rec->f02` read 3 times (cached in a local: 5 differing lines, same size) */
        if (rec->f02 == 0x2A) {
            return 0x40;
        }
        if (rec->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St0c_near_walk_speeds[rec->f02];
}

/* Whether the player is within a box in front of the object (the same function as st05's Stg_player_in_front_box): the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead`
 * position units along its heading f56 (the `<< 4` adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here
 * are the upper halves of its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (Player_work_pos, D_800B51C8), plus `margin`, are both below twice `margin`
 * (unsigned halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness). */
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

/* The Stg_actor_slot_run family (same asm, tools/families.py --extent; m7-extfam1 r1): also st00, st03, st05, st06, st08, st09, st0a, st0e, st10, st11, st12, st13, st14, st1a, st1b, st1d. */
/* Copies pos, fix and rot into pos2, fix2 and rot2, calls St0c_actor_slot_handlers[f03] with the record, then
 * when mask 0x02 of f00 is set: Shadow_queue_actor(rec, 0xC, 0x200, 0). */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St0c_actor_slot_handlers[rec->f03])(rec);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xC, 0x200, 0);
    }
}

extern u8 St0c_talk_npc_collision_bounds[];
/* The Stg_talk_npc_setup family (same asm, tools/families.py --extent; m7-extfam1 r1): also st03, st05, st06, st08, st0a, st10, st11, st12, st1b. */
/* Init of a stage object (not known): f54/f58 = 0, f64 = 0x40, mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour 0x4210,
 * f78 = St0c_talk_npc_collision_bounds; pos.y and the 16.16 f20 take the height Record_height_probe gives; f360 = 0xA, f44 = 0x80, f354.x = 0x80; the work fields (sub,
 * f350/f352, f362/f364, f6E, fB0, fB2, f10, f74, f46, f48, f09, f0C) are cleared. Same asm in st03, st0a, st0c and st10 (family F92). */
void Stg_talk_npc_setup(StgRec *rec) {
    s32 height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    rec->f64 = 0x40;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->f78 = PS1_A(St0c_talk_npc_collision_bounds);
    height = Record_height_probe((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)(s32)(s16)height << 0x10;
    rec->f360 = 0xA;
    rec->vel_x = 0x80;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = 0;
    rec->f362 = 0;
    rec->f364 = 0;
    rec->f74 = 0;
    STG_SET_HALF_BYTE_BYTE(rec->sub.flags, rec->sub.f2, rec->sub.cnt, 0, 0, 0);
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    rec->vel_y = 0;
    rec->vel_z = 0;
    STG_SET_HALF_PAIR(rec->f350, rec->f352, 0, 0);
    STG_SET_HALF_PAIR(rec->f354.x, rec->f354.y, 0x80, 0);
    rec->f09 = 0;
    rec->f0C = 0;
}
