#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
/* A scripted scene step on the player record (r is the player, so its Player_work fields are reached through a cast of r itself: a separate PL_WORK local
 * gets its own register and 15 lines differ). Step +0xD: 0 sets mode 0x30; 1 waits for the scene byte +9 to be 1; 2 sets mode 0xC and clears the timer +0xE; 3 counts the timer
 * to 0x3C while moving the saved position z on by 0x50000; 4 turns the saved heading to 0x700, mode 0x30 and nudges x by 0x64; 5 waits for the scene byte +9 to be 5 and sets heading 0x800. */
/* Drive the player's scripted movement from the City Hall scene phase.
 * Wait for the scene cues, then update the control mode, position and heading. */
void Stg_city_hall_step_scene_player(StgRec *player) {
    SceneRec *scene = (SceneRec *)D_800C4C48;

    switch ((s8)((PL_WORK *)player)->f0D) {
    case 0:
        ((PL_WORK *)player)->f448 = 0x30;
        ((PL_WORK *)player)->f0D++;
        break;
    case 1:
        /* NEEDED: caching the two scene->f09 reads changes 7 assembly lines. */
        if (scene->second_selector == 1) {
            ((PL_WORK *)player)->f0D++;
        }
        break;
    case 2:
        ((PL_WORK *)player)->f448 = 0xC;
        player->f0E = 0;
        ((PL_WORK *)player)->f0D++;
        break;
    case 3:
        player->f0E++;
        ((PL_WORK *)player)->savedFix.z += 0x50000;
        if ((s8)player->f0E == 0x3C) {
            ((PL_WORK *)player)->f0D++;
        }
        break;
    case 4:
        ((PL_WORK *)player)->savedRot.y = 0x700;
        ((PL_WORK *)player)->f448 = 0x30;
        ((PL_WORK *)player)->savedFix.x += 0x64;
        ((PL_WORK *)player)->f0D++;
        break;
    case 5:
        if (scene->second_selector == 5) {
            ((PL_WORK *)player)->savedRot.y = 0x800;
            ((PL_WORK *)player)->f0D++;
        }
        break;
    case 6:
        break;
    }
}

extern u32 St06_city_hall_scene_player_handlers[];

/* Calls the function St06_city_hall_scene_player_handlers[f0C] (f0C at +0x0C) with the record, then Math_round_fixed_to_s16 with the address of the record's
 * s32 at +0x428 and of its s16 at +0x438, and again with the addresses of its fix and pos fields. */
void Stg_cue_player_run(u8 *player) {
    PS1_FN(StgFn, St06_city_hall_scene_player_handlers[((StgRec *)player)->f0C])((StgRec *)player);
    Math_round_fixed_to_s16(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
    Math_round_fixed_to_s16(((StgMotionArr *)player)->fix.values, ((StgMotionArr *)player)->pos.values);
}

/* Set the player's saved position and heading on the first frame of the license scene. */
void St06_place_player_for_license_scene(StgHdlRec *handler) {
    StgRec *scene = (StgRec *)handler;
    if (scene->f10 == 0) {
        D_800B55E0 = 0xFE3E0000;
        Player_work_saved_fix = 0;
        D_800B55DC = 0;
        D_800B55F2 = 0x800;
    }
}

/* The license scene cue table selects this empty callback.
 * St06_two_actor_scene_cues word 7. */
void St06_step_license_scene_cue_03_idle(StgHdlRec *unused) {}

/* The license scene cue table selects this empty callback.
 * St06_two_actor_scene_cues word 3, St06_two_actor_scene_cues word 5, St06_two_actor_scene_cues word 9, St06_two_actor_scene_cues word 11, St06_two_actor_scene_cues word 13. */
void St06_step_shared_license_scene_cue_idle(StgHdlRec *unused) {}

extern u8 St06_two_actor_spawn_records[];
extern u8 St06_two_actor_scene_camera_commands[];
extern u8 St06_two_actor_scene_cues[];

/* Step 0 of the st06 scene handler: Camera_init_scene_motion(0, 0, 0), D_800BC7F0 = St06_two_actor_scene_camera_commands, handler table fA4 = St06_two_actor_scene_cues; spawns
 * the actors of the two 0x14-byte records at St06_two_actor_spawn_records, clears flag 0x20 in byte 6 of each, then sets Player_work +8/+9/+0xC.
 * The loop is a goto (ruling 2026-11-01): that spelling gives the matching loop, while the C omits the asm's final record
 * step (a delay-slot increment, never read after the loop); for/while/do forms are 3 to 8 lines off. */
void St06_setup_scene_spawn_two_actors(StgHdlRec *h) {
    s32 pass;
    u8 *spawn_rec;

    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St06_two_actor_scene_camera_commands);
    h->script_record = PS1_A(St06_two_actor_scene_cues);
    pass = 0;
    spawn_rec = St06_two_actor_spawn_records;
next:
    Scene_spawn_record(spawn_rec)[6] &= 0xDF;
    pass++;
    if (pass < 2) {
        spawn_rec += 0x14;
        goto next;
    }
    Player_work_kind = 3;
    D_800B51B9 = 1;
    D_800B51BC = 0;
}

/* Unless f08 (+0x08) is 0xFF, calls the handler stored as word 1 of the table at fA4 (+0xA4) with the record. A copy of main
 * Scene_run_takeoff_handler (user 2026-11-24 rule: a behaviour name); st06's third copy by address (suffix rule). */
void Stg_run_row_handler_c(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}

/* Scene mode 0x1A (main Scene_mode_handlers[0x1A]), the City Hall license scene, stepped by the scene record's step byte +4.
 * Waits for Actor_end_check on the player, sets the scene up (St06_setup_scene_spawn_two_actors), then runs the script rows and the player's script
 * until the rows end (to step 11) or Scene_check_skip_request reports input (step 10: stops message 0, queues Cd_enqueue_2, sets flag
 * 0x52B). Step 11 restores the player and camera and calls Game_advance_pending_chapter (chapter 1 -> 2). */
void St06_step_license_scene(StgHdlRec *scene) {
    switch (scene->state) {
    case 0:
        if (Actor_end_check(Player_work) != 0) {
            St06_setup_scene_spawn_two_actors(scene);
            Camera_step_scene_script();
            scene->state += 1;
        }
        break;
    case 1:
    case 2:
        scene->state += 1;
        break;
    case 3:
        if (*PS1_P(u8, scene->script_record) == 0xFF) {
            scene->state += 1;
        }
        if (Scene_check_skip_request() != 0) {
            scene->state = 0xA;
        }
        /* fallthrough */
    case 4:
        Stg_run_row_handler_c(scene);
        Stg_cue_player_run(Player_work);
        Camera_step_scene_script();
        Scene_step_script_record();
        if (scene->state == 4) {
            scene->state = 0xB;
        }
        break;
    case 10:
        Moji_stop_slot(0);
        Cd_enqueue_2(0, 1, 0);
        D_800A395C = 1;
        Camera_reset_to_player();
        Sce_flag_set(0x52BU);
        scene->state += 1;
        break;
    case 11:
        Actor_work_clear(Player_work);
        D_800A395C = 1;
        Camera_reset_behind_player();
        D_800989FD = 1;
        scene->active = 0;
        Scene_add_fade_step(0x16);
        Game_advance_pending_chapter();
        break;
    }
}

/* Writes a mode-1 stage request into the Stg_req record at Stage_request: stage 6 (City Hall), entry 0, the given destination
 * and heading, b19 = 0xA and b18 = 2. Called by Stg_city_hall_step_scene (state 3) and St06_step_scene_player_restore
 * (state 0); st08's twin is func_8010159C. */
void St06_set_city_hall_entry_request(s16 x, s16 y, s16 z, s16 heading) {
    D_800C356C = 1;
    Stage_request_stage = 6;
    D_800C3571 = 0xA;
    Stage_request_entry = 0;
    D_800C3560 = x;
    D_800C3562 = y;
    D_800C3564 = z;
    D_800C356A = heading;
    D_800C356D = 0;
    D_800C3570 = 2;
}

extern u8 D_8009F108[];
extern s8 D_800C1B88;

/* When Actor_end_check(Player_work) is non-zero: scans the 16 slots of D_8009F108 (0x3C0 bytes each) for the first with a
 * non-zero first byte and byte 2 == 5 and stores the slot's address in f24 (+0x24) (the address past the 16th slot if none
 * matches). Then D_800C1B88 = 1, D_800C1B89[0] = 6, D_800C1B8A[0] = 0, ORs 0x20 into D_800B526D and clears 0x40, calls
 * Sce_flag_set with 0x318, 0x319 and 0x31A, sets St06_scene_camera_moved = 0, clears f05, f06 and f07 and steps f04. */
void St06_setup_city_hall_scene(StgRec *r) {
    s32 i;
    u8 *slot;

    if (Actor_end_check(Player_work) != 0) {
        i = 0;
        slot = D_8009F108;
        for (; i < 16; i++) {
            if (*(s8 *)slot != 0 && slot[2] == 5) {
                break;
            }
            slot += 0x3C0;
        }
        /* Raw store instead of arg0->f24 = ...: the field store is scheduled after the load of D_800B526D (4 differing lines); the raw one stays first. */
        *(u32 *)((u8 *)r + 0x24) = PS1_A(slot); /* PS1-layout */
        D_800C1B88 = 1;
        D_800C1B89[0] = 6;
        D_800C1B8A[0] = 0;
        D_800B526D = (D_800B526D | 0x20) & 0xBF;
        Sce_flag_set(0x318);
        Sce_flag_set(0x319);
        Sce_flag_set(0x31A);
        St06_scene_camera_moved = 0;
        r->f05 = 0;
        r->f06 = 0;
        r->f07 = 0;
        r->f04 += 1;
    }
}

extern u8 Camera_eye_object[]; /* an object record (PS1-layout) */
void Camera_move_start(s32 *, s32, s32, s32);

/* A view of the camera object Camera_eye_object: the eye words at 0x10..0x18 and the target words at 0x40..0x48. */
typedef struct {
    u8 pad00[0x10];
    s32 eye[3];   /* 0x10 */
    u8 pad1C[0x24];
    s32 at[3];    /* 0x40 */
} StgCamObj;
PS1_LAYOUT(StgCamObj, 0x4C);

/* The scripted scene with the object at r->f24 (rec) and the one at r->f28 (step +5 = r->f05, phase +4 = r->f04): camera moves
 * and messages (Moji_start_stage_message) in turn, the object made at step 5 (it becomes r->f24), the two objects of step 7 (stored at +0x28 and
 * +0x2C), the player placed beside rec at step 8, rec turning to the other object, then the player turned and walked off; phase 1 ends
 * with Moji_stop_slot and Cd_enqueue_2 once the scene and the messages are idle. */
/* Step the City Hall scene's camera, dialogue and actors.
 * Place the player next to the lead actor before the scripted exit. */
void Stg_city_hall_step_scene(StgRec *scene) {
    StgRec *lead_actor = PS1_P(StgRec, scene->f24);
    PL_WORK *player = (PL_WORK *)Player_work;
    StgCamObj *camera = (StgCamObj *)Camera_eye_object; /* PS1-layout */
    StgMove *spawned_actor;
    StgRec *second_actor;
    s32 target[4]; /* the point Camera_move_start turns to; it copies four words (x, y, z and a pad word: Camera_work +0x88..+0x94) */
    s8 *cue_counter;
    u8 *actor_slots;
    SVECTOR *from_pos;
    SVECTOR *to_pos;
    s32 slot;
    s32 spawn_x;
    s32 turn_to_player;
    s16 turn; /* stays s16: widening it to s32 gives 40 differing lines and 2172 bytes, not 2176 */

    switch (scene->f05) {
    case 0:
        Moji_start_stage_message(0, 0x15);
        scene->f05++;
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            target[0] = lead_actor->pos.x;
            target[1] = lead_actor->pos.y - 0x80;
            target[2] = lead_actor->pos.z - 0x102;
            /* m7-winproof1: the fourth word is stack residue on the PS1 and was read past a three-word array on the host (an
             * out-of-bounds read the caller sweep found; route-attack's Camera_work +0x94 difference came from st05's paprika camera); zero there */
            PS1_RESIDUE(target[3]);
            Camera_move_start(target, 0, 0, 0);
            St06_scene_camera_moved = 1;
            scene->f05++;
        }
        break;
    case 2:
        if (Camera_is_blending() == 0) {
            lead_actor->f0E = 8;
            lead_actor->f0D = 1;
            Moji_start_stage_message(0, 0x16);
            scene->f05++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            St06_set_city_hall_entry_request(0x200, -0x300, 0x9E1, 0);
            scene->f05++;
        }
        break;
    case 4:
        cue_counter = &D_800C356C; /* read and written through its address: the plain `D_800C356C` form makes the function 2180 bytes, not 2176 */
        if (*cue_counter == 2) {
            *cue_counter += 1;
            Camera_start_player();
            St06_scene_camera_moved = 0;
            scene->f05++;
        }
        break;
    case 5:
        if (D_800C356C == 0) {
            lead_actor = (StgRec *)Pool_take_class20_actor();
            if (lead_actor != NULL) {
                lead_actor->f00 = 1;
                lead_actor->f02 = 5;
                lead_actor->f04 = 5;
                lead_actor->f03 = 0;
                lead_actor->f0E = 0;
                lead_actor->pos.x = 0x2C2;
                lead_actor->pos.y = -0x301;
                lead_actor->pos.z = 0x7D0;
                lead_actor->f56 = 0x800;
                ((StgMove *)lead_actor)->fix.x = (u32)(s32)lead_actor->pos.x << 0x10;
                ((StgMove *)lead_actor)->fix.y = (u32)(s32)lead_actor->pos.y << 0x10;
                ((StgMove *)lead_actor)->fix.z = (u32)(s32)lead_actor->pos.z << 0x10;
                scene->f24 = PS1_A(lead_actor);
            }
            Camera_init_scene_motion(0, 0, 0);
            /* the camera is aimed at the new object even when none was made: the original then reads through the null result, i.e. low RAM,
             * which PS1_P_LOW maps on the PC (the allocation-success guard above stays) */
            camera->eye[0] = (u32)(s32)PS1_P_LOW(StgRec, PS1_A(lead_actor))->pos.x << 0x10;
            camera->eye[1] = (u32)(PS1_P_LOW(StgRec, PS1_A(lead_actor))->pos.y - 0x84) << 0x10;
            camera->eye[2] = (u32)(PS1_P_LOW(StgRec, PS1_A(lead_actor))->pos.z + 0x120) << 0x10;
            camera->at[0] = 0x08000000;
            camera->at[1] = 0;
            camera->at[2] = 0xFFE00000;
            scene->f05++;
        }
        break;
    case 6:
        if (Fade_timer == 0) {
            lead_actor->f0E = 8;
            lead_actor->f0D = 1;
            Moji_start_stage_message(0, 0x6C);
            scene->f05++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            slot = 0;
            actor_slots = (u8 *)scene;
            spawn_x = 0x1DDF;
            camera->eye[0] = 0x09300000;
            PC_HOOK(interp_event, 19);
            camera->eye[1] = 0xF8EB0000;
            camera->eye[2] = 0x06DB0000;
            camera->at[0] = 0x06100000;
            camera->at[1] = 0x01540000;
            camera->at[2] = 0xFFE00000;
            do {
                spawned_actor = (StgMove *)Pool_take_class60_actor();
                if (spawned_actor != NULL) {
                    spawned_actor->pos.x = spawn_x;
                    ((StgRec *)spawned_actor)->f00 = 1;
                    ((StgRec *)spawned_actor)->f02 = 0x29;
                    spawned_actor->pos.y = -0x301;
                    spawned_actor->pos.z = -0x3E8;
                    ((StgRec *)spawned_actor)->f56 = 0x400;
                    ((StgRec *)spawned_actor)->vel_x = 0x500;
                    spawned_actor->fix.x = (u32)(s32)spawned_actor->pos.x << 0x10;
                    spawned_actor->fix.y = (u32)(s32)spawned_actor->pos.y << 0x10;
                    spawned_actor->fix.z = (u32)(s32)spawned_actor->pos.z << 0x10;
                    *(u32 *)(actor_slots + 0x28) = PS1_A(spawned_actor); /* PS1-layout: the words at 0x28 and 0x2C */
                }
                actor_slots += 4;
                slot++;
                spawn_x += 0x35C;
            } while (slot < 2);
            lead_actor->f0E = 0;
            lead_actor->f0D = 1;
            Sound_queue_command(0x18E, 1, 0);
            scene->f05++;
        }
        break;
    case 8:
        second_actor = PS1_P(StgRec, scene->f28);
        if (second_actor->pos.x < 0xBB8) {
            camera->eye[0] = 0x02FA0000;
            PC_HOOK(interp_event, 20);
            camera->eye[1] = 0xFC720000;
            camera->eye[2] = 0x08C60000;
            camera->at[0] = 0x08D00000;
            camera->at[1] = 0x00340000;
            camera->at[2] = 0xFFE00000;
            player->kind = 3;
            player->f09 = 1;
            player->fBD |= 0x10;
            player->savedPos.x = lead_actor->pos.x - 0x64;
            player->savedPos.y = player->pos.y;
            player->savedPos.z = lead_actor->pos.z + 0x64;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 0x10;
            player->savedFix.y = (u32)(s32)player->savedPos.y << 0x10;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 0x10;
            player->savedRot.x = 0;
            player->savedRot.y = Bearing_between_svec((SVECTOR *)&player->savedPos, (SVECTOR *)&lead_actor->pos);
            player->savedRot.z = 0;
            player->f448 = 0x30;
            Sound_queue_command(0x18F, 1, 0);
            PS1_P(StgRec, scene->f24)->f56 = 0;
            scene->f05++;
        }
        break;
    case 9:
        from_pos = (SVECTOR *)&lead_actor->pos;
        to_pos = (SVECTOR *)&PS1_P(StgRec, scene->f28)->pos;
        Bearing_step_yaw(from_pos, to_pos, lead_actor->f56, 0x40); /* the first turn step's result is not used (two calls in the original) */
        if (lead_actor->f56 < 0x200) {
            turn = Bearing_step_yaw(from_pos, to_pos, lead_actor->f56, 0x40);
            if (turn > 0) {
                lead_actor->f56 += turn;
            }
        } else {
            Moji_start_stage_message(0, 0x6D);
            scene->f05++;
        }
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            scene->f10 = 0x10;
            scene->f05++;
        }
        break;
    case 11:
        if (scene->f10 != 0) {
            scene->f10--;
            camera->eye[0] += 880640.0; /* double arithmetic, as the original (__floatsidf/__adddf3/__fixdfsi) */
            camera->eye[2] += -802816.0;
            camera->at[0] += 3223552.0;
            camera->at[1] += 0x20000;
        }
        turn_to_player = Bearing_step_yaw((SVECTOR *)&lead_actor->pos, (SVECTOR *)&player->pos, lead_actor->f56, 0x40);
        lead_actor->f56 += turn_to_player;
        if (scene->f10 == 0 && (s16)turn_to_player == 0) {
            Moji_start_stage_message(0, 0x6E);
            player->f448 = 0x32;
            scene->f05++;
        }
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x6F);
            lead_actor->f0E = 8;
            lead_actor->f0D = 1;
            scene->f05++;
        }
        break;
    case 13:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x70);
            player->f448 = 0x32;
            scene->f05++;
        }
        break;
    case 14:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x71);
            lead_actor->f0E = 8;
            lead_actor->f0D = 1;
            scene->f05++;
        }
        break;
    case 15:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x72);
            player->f448 = 0x32;
            scene->f05++;
        }
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000)) {
            player->f448 = 0xD;
            scene->f10 = 0x10;
            scene->f05++;
        }
        break;
    case 17:
        if (scene->f10 != 0) {
            scene->f10--;
            player->savedRot.y += 0x80;
        } else {
            player->f448 = 1;
            scene->f10 = 0x1E;
            scene->f05++;
        }
        break;
    case 18:
        if (scene->f10 != 0) {
            scene->f10--;
            player->fBD |= 0x10;
            player->savedPos.x -= 0x14;
            player->savedPos.z += 0x14;
            player->savedFix.x = (u32)(s32)player->savedPos.x << 0x10;
            player->savedFix.z = (u32)(s32)player->savedPos.z << 0x10;
        } else {
            scene->f05 = 0;
            scene->f04++;
        }
        break;
    }
    if (Scene_check_skip_request() != 0 && D_800C356C == 0 && Fade_timer == 0 && scene->f04 == 1) {
        Moji_stop_slot(0);
        Cd_enqueue_2(0, 1, 0);
        scene->f05 = 0;
        scene->f04++;
    }
}

/* Stage the player pose through St06_set_city_hall_entry_request. Once the pose
 * transition reaches 2, restore player control and optionally start
 * the player camera, then retire the scene record. */
void St06_step_scene_player_restore(StgRec *scene) {
    s8 *transition;

    switch (scene->f05) {
    case 0:
        St06_set_city_hall_entry_request(0x1A9, -0x301, 0x1940, 0x800);
        scene->f05 = scene->f05 + 1;
        break;
    case 1:
        transition = &D_800C356C;
        if (*transition == 2) {
            if (St06_scene_camera_moved != 0) {
                Camera_start_player();
            }
            *transition = *transition + 1;
            Actor_work_clear(Player_work);
            D_800A395C = 1;
            Camera_reset_to_player();
            scene->f00 = 0;
        }
        break;
    }
}

/* Runs the handler of a stage record: calls the function that the table St06_player_restore_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_d(StgRec *obj) {
    PS1_FN(StgFn, St06_player_restore_scene_phases[obj->f04])(obj);
}

/* At f10 (+0x10) == 0: Sce_flag_clear(f06 + 0x243) and Moji_start_stage_message(0, 0x49). Once mask 0x08000000 of D_80098A58 is clear:
 * Fade_start_task(9), clears the state byte (+0x0A) and calls Scene_advance_script_record(). */
void St06_cue_message_49_then_advance(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        Sce_flag_clear(((StgRec *)h)->f06 + 0x243);
        Moji_start_stage_message(0, 0x49);
    }
    if (!(D_80098A58 & 0x08000000)) {
        Fade_start_task(9);
        ((StgRec *)h)->state = 0;
        Scene_advance_script_record();
    }
}

/* When Fade_timer is 0: Scene_spawn_record(St06_selection_scene_spawn_records + f06 * 0x14); loads Player_work_saved_pos/EA/EC from the 0x10-byte entry f06 of
 * the tables at St06_selection_scene_player_x/St06_selection_scene_player_y/St06_selection_scene_player_z, Player_work_saved_fix/DC/E0 from the same words shifted left 16, and D_800B55F2 from
 * the entry in St06_selection_scene_player_yaw. Then f07 = 1, Camera_init_scene_motion(0, 0, 0), D_800BC7F0 = St06_selection_scene_camera_commands[f06], Fade_start_task(1) and
 * Scene_advance_script_record(). */
/* Load the scene entry selected by the controller.
 * Use its spawn coordinates, heading and camera before advancing the script. */
void Stg_city_hall_load_scene_entry(StgHdlRec *controller) {
    if (Fade_timer == 0) {
        Scene_spawn_record(St06_selection_scene_spawn_records + ((StgRec *)controller)->f06 * 0x14);
        Player_work_saved_pos = *(s32 *)(St06_selection_scene_player_x + (((StgRec *)controller)->f06 << 4)); /* PS1-layout: 0x10-byte entries indexed by f06, x/y/z/heading words at +0/+4/+8/+0xC (St06_selection_scene_player_x..St06_selection_scene_player_yaw) */
        D_800B55EA = *(s32 *)(St06_selection_scene_player_y + (((StgRec *)controller)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        D_800B55EC = *(s32 *)(St06_selection_scene_player_z + (((StgRec *)controller)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        Player_work_saved_fix = (s32)((u32)*(s32 *)(St06_selection_scene_player_x + (((StgRec *)controller)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55DC = (s32)((u32)*(s32 *)(St06_selection_scene_player_y + (((StgRec *)controller)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55E0 = (s32)((u32)*(s32 *)(St06_selection_scene_player_z + (((StgRec *)controller)->f06 << 4)) << 16); /* PS1-layout: same 0x10-byte entries */
        D_800B55F2 = *(s32 *)(St06_selection_scene_player_yaw + (((StgRec *)controller)->f06 << 4)); /* PS1-layout: same 0x10-byte entries */
        ((StgRec *)controller)->f07 = 1;
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = St06_selection_scene_camera_commands[((StgRec *)controller)->f06];
        Fade_start_task(1U);
        Scene_advance_script_record();
    }
}

/* When Fade_timer is 0 sets the state byte (+0x0A) = 1 and calls Scene_advance_script_record(). State 1 lets phase 3 of
 * St06_step_scene_selection_script end the scene on a skip press (Scene_check_skip_request). */
void Stg_scene_cue_arm_skip_after_fade(StgHdlRec *h) {
    if (Fade_timer == 0) {
        ((StgRec *)h)->state = 1;
        Scene_advance_script_record();
    }
}

/* At f10 (+0x10) == 1: Moji_start_stage_message(0, 0x4A) and f0E = 8, f0D = 1 on the record whose pointer is word f06 of the table at
 * +0x24. At f10 == 0x3D calls Scene_advance_script_record(). */
void St06_cue_actor_text_at_start(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 1) {
        Moji_start_stage_message(0, 0x4A);
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0E = 8; /* PS1-layout */
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))->f0D = 1; /* PS1-layout */
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        Scene_advance_script_record();
    }
}

/* From f10 (+0x10) >= 0xB6 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_wait_message_from_B6_then_advance_script(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    if (!(D_80098A58 & 0x08000000) && (stg->f10 >= 0xB6)) {
        Scene_advance_script_record();
    }
}

/* At f10 (+0x10) == 1: if (s8)St06_find_set_flag_243_to_245() is not -1, Moji_start_stage_message(0, 0x4B) and f0E = 8, f0D = 1 on the record whose
 * pointer is word f06 of the table at +0x24; otherwise Fade_start_task(9), state byte (+0x0A) = 0 and f04 = 4. At any other
 * f10, once mask 0x08000000 of D_80098A58 is clear: Fade_start_task(9), state byte = 0 and Scene_advance_script_record(). */
void St06_step_message_4B_cue(StgHdlRec *h) {
    u8 *rec;

    rec = (u8 *)(StgRec *)h; /* PS1-layout: rec[6] indexes the word table at 0x24 */
    if (((StgRec *)h)->f10 == 1) {
        if ((s8)St06_find_set_flag_243_to_245() != -1) { /* formlint: cast `(s8)` removed would give 6 differing lines, 212 -> 204 B */
            Moji_start_stage_message(0, 0x4B);
            PS1_P(StgRec, *(u32 *)((((StgRec *)h)->f06 * 4) + rec + 0x24))->f0E = 8; /* PS1-layout: the word table at 0x24, indexed by f06 */
            PS1_P(StgRec, *(u32 *)((((StgRec *)h)->f06 * 4) + rec + 0x24))->f0D = 1; /* PS1-layout: the word table at 0x24, indexed by f06 */
            return;
        }
        Fade_start_task(9);
        ((StgRec *)h)->state = 0;
        ((StgRec *)h)->f04 = 4;
        return;
    }
    if (!(D_80098A58 & 0x08000000)) {
        Fade_start_task(9);
        ((StgRec *)h)->state = 0;
        Scene_advance_script_record();
    }
}

/* Stg_city_hall_start_selected_scene, the step (3, 1) entry of the scene script St06_selection_next_scene_cues (its last entry): the selection f06
 * is the index of the set flag among 0x243..0x245 (St06_find_set_flag_243_to_245); the step installs that entry's stage recipe,
 * spawn position, heading and camera, re-arms the script at fA4 and sets cue 0x243 + selection. */
/* When Fade_timer is 0: Pool_defer_class20_free on the record whose pointer is word f06 of the table at +0x24; f06 = St06_find_set_flag_243_to_245();
 * Scene_spawn_record(St06_selection_scene_spawn_records + f06 * 0x14); loads Player_work_saved_pos/EA/EC, Player_work_saved_fix/DC/E0 and D_800B55F2 from entry f06 of the
 * tables at St06_selection_scene_player_x..St06_selection_scene_player_yaw as in func_801075A0; calls Scene_reset_script_counters(), Camera_init_scene_motion(0, 0, 0), sets
 * D_800BC7F0 = St06_selection_scene_camera_commands[f06], Fade_start_task(1); f04 = 3, f08 = 1, f10 = 0, f09 = 0, fA4 (+0xA4) = &St06_selection_next_scene_cues and
 * Sce_flag_clear(f06 + 0x243). */
void Stg_city_hall_start_selected_scene(StgHdlRec *h) {
    u32 sel;

    if (Fade_timer == 0) {
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)h + 0x24 + ((StgRec *)h)->f06 * 4))); /* PS1-layout */
        sel = St06_find_set_flag_243_to_245();
        ((StgRec *)h)->f06 = sel;
        Scene_spawn_record(St06_selection_scene_spawn_records + (sel & 0xFF) * 0x14);
        Player_work_saved_pos = *(s32 *)(St06_selection_scene_player_x + (((StgRec *)h)->f06 << 4));
        D_800B55EA = *(s32 *)(St06_selection_scene_player_y + (((StgRec *)h)->f06 << 4));
        D_800B55EC = *(s32 *)(St06_selection_scene_player_z + (((StgRec *)h)->f06 << 4));
        Player_work_saved_fix = (s32)((u32)*(s32 *)(St06_selection_scene_player_x + (((StgRec *)h)->f06 << 4)) << 16);
        D_800B55DC = (s32)((u32)*(s32 *)(St06_selection_scene_player_y + (((StgRec *)h)->f06 << 4)) << 16);
        D_800B55E0 = (s32)((u32)*(s32 *)(St06_selection_scene_player_z + (((StgRec *)h)->f06 << 4)) << 16);
        D_800B55F2 = *(s32 *)(St06_selection_scene_player_yaw + (((StgRec *)h)->f06 << 4));
        Scene_reset_script_counters();
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = St06_selection_scene_camera_commands[((StgRec *)h)->f06];
        Fade_start_task(1U);
        ((StgRec *)h)->f04 = 3;
        ((StgRec *)h)->f08 = 1;
        ((StgRec *)h)->f10 = 0;
        ((StgRec *)h)->f09 = 0;
        ((StgHdlRec *)h)->script_record = PS1_A(St06_selection_next_scene_cues);
        Sce_flag_clear(((StgRec *)h)->f06 + 0x243);
    }
}

/* Empty: the body does nothing. */
void func_80107AE8(void) {}

/* Sets fA4 (+0xA4) = &St06_selection_scene_cues, clears f0B, the state byte (+0x0A), the word at +0x0C and f07, calls Pool_apply_flags(0x56,
 * 5), f06 = St06_find_set_flag_243_to_245() and St06_collect_flags_243_to_245_mask(record). */
void St06_init_scene_selection_cues(StgRec *r) {
    ((StgHdlRec *)r)->script_record = PS1_A(St06_selection_scene_cues);
    r->f0B = 0;
    r->state = 0;
    STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
    r->f07 = 0;
    r->state = 0;
    Pool_apply_flags(0x56, 5);
    r->f06 = St06_find_set_flag_243_to_245();
    St06_collect_flags_243_to_245_mask(r);
}

/* Unless f08 (+0x08) is 0xFF, calls the handler stored as word 1 of the table at fA4 (+0xA4) with the record. */
void Stg_run_row_handler_d(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}
