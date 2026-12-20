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

extern s16 D_800B55EA;
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st1a_decls.h"

/* Steps the staged transition through music, owner release and disc readiness.
 * Spawns one of fourteen owner points every fourth frame after age 200.
 * The point copy is one whole StgPos assignment: the effect is a 0x48-byte record
 * of the pool at Pool_class80_records (Pool_take_small_effect) and the owner f24 a 0x5A4-byte record
 * of the pool at Pool_class40_records (Pool_defer_class40_free releases it in case 2), two distinct
 * arrays, so the source and destination never overlap (m7-ubmisc1) when the owner
 * is populated. As noted in m7-ubmisc1fix, f24 is the scene's actor slot 0
 * (Scene_slot_actors[0], set nonzero only by Scene_alloc_actor_for_slot for a spawned slot-0 actor, and
 * zeroed by Scene_start_transition's 16-word scene clear, +0x60 down through +0x24); a zero
 * f24 when this runs is not ruled out, and PS1_P rejects the low-RAM point it would read. */
/* PS1EXACT(P5/RB3): case 2 defers the free of slot zero without checking that it holds a live actor. */
void Stg_transition_step(StgRec *record) {
    u16 frame;
    /* NEEDED (formlint): local `slot`: u8 -> u32 or s32: 6 differing lines. */
    u8 slot; /* the owner point picked, 0..13 */
    StgFx *effect;
    u32 source_address;

    switch (record->f06) {
    case 1:
        Fade_start_task(0xF);
        St1a_title_flags |= 0x80;
        record->f06++;
        return;
    case 2:
        if (Fade_timer == 0) {
            Pool_defer_class40_free((u8 *)PS1_P(StgRec, record->f24));
            Pool_apply_flags(0x60, 0x80);
            record->state = 0x3C;
            record->f06++;
            return;
        }
    case 0:
        if (record->f10 >= 0xC9) {
            frame = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
            if ((frame & 3) == 0) {
                source_address = record->f24;
                slot = (frame >> 2) % 14;
                effect = (StgFx *)Pool_take_small_effect();
                if (effect != NULL) {
                    effect->flag = 5;
                    effect->kind = 0x80;
                    effect->f3 = 2;
                    effect->f0D = 3;
                    effect->f0C = 0;
                    effect->f0E = 0;
                    /* PS1-layout: the owner's fourteen 8-byte points at +0x180 */
                    effect->pos = *PS1_P(StgPos, source_address + 0x180 + slot * 8);
                }
            }
        }
        return;
    case 3:
        record->state--;
        if (record->state == 0) {
            record->f06++;
        }
        return;
    case 4:
        Cd_enqueue_6(0xBF);
        record->f05++;
        record->f06++;
        return;
    case 5:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010022);
            record->f06++;
        }
        return;
    case 6:
        if (Cd_is_reading() != 0) {
            Fade_start_task(7);
            Scene_advance_script_record();
            record->f06 = 0;
        }
        return;
    }
}

/* The stage intro's step: initializes the saved player pose and
 * three linked effects, then advances the stage intro state. Frame events
 * emit bursts, advance a linked effect and release it at frame 90. Calls the
 * intro helpers; the scene and effect identities remain unconfirmed. */
void Stg_intro_effect_step(StgRec *obj) {
    PL_WORK *player;
    s16 effectPos[3]; /* signed: the asm reuses the -193 and 1500 of savedPos (an unsigned array zero-extends -193 and -150) */
    u32 frame;

    player = (PL_WORK *)Player_work;
    switch (obj->f06) {
    case 0:
        player->kind = 3;
        player->f09 = 1;
        player->savedPos.x = 0;
        player->savedPos.y = -193;
        player->savedPos.z = 1500;
        player->savedFix.x = 0;
        player->savedFix.y = 0xFF3F0000;
        player->savedFix.z = 0x05DC0000;
        player->savedRot.x = 0;
        player->savedRot.y = 0x800;
        player->savedRot.z = 0;
        player->f448 = 0x80;
        player->carry = 0;
        player->f74 = 0;
        player->f00 |= 3;
        player->fBD |= 0x10;
        Stg_sequence_pair_select_second_9714(0);
        Stg_sequence_pair_select_first_9714(0);
        effectPos[0] = 150;
        effectPos[1] = -193;
        effectPos[2] = 1500;
        obj->fA0 = PS1_A(MainGate_spawn_warmed_particle_emitter((u16 *)effectPos, 10, 1, 20, -3, 1, 1));
        effectPos[0] = 0;
        effectPos[1] = -193;
        effectPos[2] = 2200;
        obj->f9C = PS1_A(MainGate_spawn_warmed_particle_emitter((u16 *)effectPos, 4, 2, 20, -3, 1, 0));
        effectPos[0] = -150;
        effectPos[1] = -193;
        effectPos[2] = 2400;
        obj->f98 = PS1_A(MainGate_spawn_warmed_particle_emitter((u16 *)effectPos, 10, 1, 20, -3, 1, 0));
        obj->f06++;
        break;
    case 1:
        player->f00 &= ~1;
        obj->f06++;
        break;
    case 2:
        if (Fade_timer == 0) {
            Stg_sequence_pair_select_first_9714(4);
            obj->f05++;
            St1a_title_flags &= ~0x80;
            obj->f06++;
        }
        break;
    }
    Stg_sequence_pair_step_player_b();
    switch (obj->f10) {
    case 30:
        MainGate_spawn_spinning_particle(0, 80, 0, 15, 128, 3);
        break;
    case 40:
        MainGate_spawn_spinning_particle(0, 40, 3, 20, 96, 4);
        break;
    case 45:
        MainGate_spawn_spinning_particle(0, 80, 2, 20, 128, 4);
        /* fall through: frame 45 emits both effects. */
    case 65:
        MainGate_spawn_spinning_particle(0, 50, 1, 20, 128, 6);
        break;
    }
    frame = obj->f10;
    if (frame - 31 < 59) {
        PS1_P(StgFx, obj->fA0)->f0D++;
    } else if (frame == 90) {
        Pool_release_small_effect(PS1_P(u8, obj->fA0));
    }
}

/* Starts both player script tracks on entry and changes one at
 * frame 15. Advances the cursors and updates the player each tick. */
void MainGate_title_cue_02_start_player_tracks(StgRec *scene) {
    switch (scene->f10) {
    case 0:
        scene->f06 = 0;
        ((PL_WORK *)Player_work)->f00 |= 1;
        Stg_sequence_pair_select_second_9714(4);
        Stg_sequence_pair_select_first_9714(1);
        break;
    case 15:
        Stg_sequence_pair_select_second_9714(1);
        break;
    }
    Stg_sequence_pair_step_player_b();
}

/* Starts the scene cue and advances two linked effects each frame.
 * Releases both effects at frame 0x40. */
void MainGate_title_cue_03_step_effect_pair(StgRec *scene) {
    StgFx *effect;

    if (scene->f10 == 0) {
        MainGate_set_stage1A_entry_request_at(2, 0, 0, 0, 0U);
        Scene_spawn_record(St1a_title_cue_03_spawn_record);
        return;
    }
    if (scene->f10 < 0x40) {
        effect = PS1_P(StgFx, scene->f9C);
        effect->f0D = effect->f0D + 1;
        effect = PS1_P(StgFx, scene->f98);
        effect->f0D = effect->f0D + 1;
    } else if (scene->f10 == 0x40) {
        Pool_release_small_effect(PS1_P(u8, scene->f9C));
        Pool_release_small_effect(PS1_P(u8, scene->f98));
    }
}

/* The title cue table selects this empty callback.
 * St1a_title_after_load_cues word 9. */
void MainGate_step_title_cue_04_idle(StgRec *unused) {}

/* Title actor linked in scene slot 0. The title cues use its current
 * position, fixed-point position, and local motion and model fields. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 pad0F[5];
    StgPos pos;
    StgPos32 fix;
    u8 pad2C[0x18];
    s16 vel_x;
    s16 vel_y;
    u8 pad48[0xB3];
    s8 fFB;
    u8 padFC[7];
    s8 f103;
    u8 pad104[3];
    s8 f107;
} MainGateTitleActor;
PS1_LAYOUT(MainGateTitleActor, 0x108);
STATIC_ASSERT(STG_OFF(MainGateTitleActor, pos) == 0x14, maingate_title_actor_pos);
STATIC_ASSERT(STG_OFF(MainGateTitleActor, fix) == 0x1C, maingate_title_actor_fix);
STATIC_ASSERT(STG_OFF(MainGateTitleActor, vel_x) == 0x44, maingate_title_actor_motion);
STATIC_ASSERT(STG_OFF(MainGateTitleActor, fFB) == 0xFB, maingate_title_actor_fb);
STATIC_ASSERT(STG_OFF(MainGateTitleActor, f107) == 0x107, maingate_title_actor_f107);

/* Places the linked track actor and starts its vertical motion
 * on cue entry. Queues scene event 0x0B and spawns the effect in slot 1. */
void MainGate_title_cue_05_start_actor_motion(StgRec *scene) {
    MainGateTitleActor *actor;

    actor = PS1_P(MainGateTitleActor, scene->f24);
    if (scene->f10 == 0) {
        MainGate_set_stage1A_entry_request_at(0xB, 0, 0, 0, 0U);
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        Scene_spawn_record(St1a_title_cue_05_spawn_record);
        actor->pos.y = -0x64;
        actor->pos.x = 0;
        actor->pos.z = -0xC8;
        actor->vel_y = -0x18;
        actor->fix.x = (s32)((u32)actor->pos.x << 16);
        actor->fix.y = (s32)((u32)actor->pos.y << 16);
        actor->fix.z = (s32)((u32)actor->pos.z << 16);
    }
}

/* Starts the entry camera, moves it by ten units per tick in
 * phase 1 and advances the linked sequence at frame 0x28.
 * The height uses wrapping fixed-point arithmetic and a signed halfword load.
 * Child and player fields retain the original callback-visible store order. */
void MainGate_step_camera_entry(StgRec *scene) {
    PL_WORK *player=(PL_WORK *)Player_work;
    u32 camera_height;
    /* The asm holds ~2 in its own register for both masked stores (user ruling 2026-11-03, lock_clear mask local). */
    s32 lock_clear = ~2;

    switch (scene->f06) {
    case 0:
        *PS1_P(u8, scene->f28) &= lock_clear;
        /* f24 is read twice: one cached local is 26 differing lines, 528 B (formlint). */
        *PS1_P(u8, scene->f24) &= lock_clear;
        PS1_P(StgRec, scene->f24)->vel_y = 0;
        MainGate_set_stage1A_entry_request_at(2, 0, -0xC1, 0x780, 0x800U);
        Player_work_kind = 3;
        D_800B51B9 = 1;
        D_800B55EA = -0xC1;
        D_800B55EC = 0x780;
        D_800B55DC = 0xFF3F0000;
        D_800B55E0 = 0x07800000;
        D_800B55F2 = 0x800;
        Player_work_saved_pos = 0;
        Player_work_saved_fix = 0;
        Player_work_saved_rot = 0;
        D_800B55F4 = 0;
        D_800B55F8 = 0x81;
        Player_work_carry = 0;
        D_800B5224 = 0;
        player->f00 |= 3;
        player->fBD |= 0x10;
        Stg_sequence_pair_select_second_9714(2);
        Stg_sequence_pair_select_first_9714(2);
        scene->f06 = scene->f06 + 1;
        break;
    case 1:
        player->fBD |= 0x10;
        camera_height = D_800B55EC + 0xA;
        D_800B55EC = camera_height;
        D_800B55E0 = (u32)camera_height << 0x10;

        /* f10 is read at each test: one cached local is 16 differing lines, 524 B (formlint). */
        if (scene->f10 == 0x10) {
            D_800B55F8 = 0x82;
        } else if (scene->f10 == 0x1C) {
            scene->f06 = scene->f06 + 1;
        }
        break;
    case 2:
        if (scene->f10 == 0x28) {
            Stg_sequence_pair_select_first_9714(5);
        }
        break;
    }
    Stg_sequence_pair_step_player_b();
}

/* Places the linked actor and starts one motion component on entry. Clears
 * that component at frame 0x50 and sets the other one at frame 0x6E. */
void MainGate_title_cue_07_step_actor_motion(StgRec *scene) {
    MainGateTitleActor *actor;

    actor = PS1_P(MainGateTitleActor, scene->f24);
    switch (scene->f10) {
    case 0:
        scene->f06 = 0;
        MainGate_set_stage1A_entry_request_at(0xB, 0, 0, 0, 0U);
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        *PS1_P(u8, scene->f28) |= 2;
        actor->pos.y = -0x12C;
        actor->pos.z = -0x96;
        actor->vel_y = -0x18;
        actor->pos.x = 0;
        actor->vel_x = 0;
        actor->f00 |= 2;
        actor->fix.x = (s32)((u32)actor->pos.x << 16);
        actor->fix.y = (s32)((u32)actor->pos.y << 16);
        actor->fix.z = (s32)((u32)actor->pos.z << 16);
        return;
    case 0x6E:
        actor->vel_x = -0x18;
    case 0x50:
        actor->vel_y = 0;
        return;
    }
}

/* Places the linked actor at the cue starting position and sets its motion.
 * Clears the motion component at frame 30. */
void MainGate_title_cue_08_place_actor(StgRec *scene) {
    MainGateTitleActor *actor;

    actor = PS1_P(MainGateTitleActor, scene->f24);
    switch (scene->f10) {
    case 0:
        actor->pos.y = -0x190;
        actor->pos.z = -0x50;
        actor->fFB = -1;
        actor->f103 = -1;
        actor->f107 = -1;
        actor->vel_y = 4;
        actor->pos.x = 0;
        actor->vel_x = 0;
        actor->f00 |= 2;
        actor->fix.x = (s32)((u32)actor->pos.x << 16);
        actor->fix.y = (s32)((u32)actor->pos.y << 16);
        actor->fix.z = (s32)((u32)actor->pos.z << 16);
        break;
    case 30:
        actor->vel_y = 0;
        break;
    }
}

extern u8 St1a_title_cue_09_spawn_record[];

/* Clears the linked actors and starts the next title scene step.
 * For 150 frames, lowers the left tile and raises the right tile. */
void MainGate_title_cue_09_shift_tiles(StgRec *scene) {
    s16 tile_pos[3];
    s32 tile_index;

    switch (scene->f06) {
    case 0:
        Pool_defer_classE0_free(PS1_P(u8, scene->f28));
        Pool_defer_class20_free(PS1_P(u8, scene->f24));
        Scene_spawn_record(St1a_title_cue_09_spawn_record);
        scene->f06 = scene->f06 + 1;
        return;
    case 1:
        if (scene->f10 < 0x96) {
            tile_pos[0] = -0xF9;
            tile_pos[1] = -1;
            tile_pos[2] = -0x12;
            tile_index = Map_cell_tile(tile_pos);
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[tile_index].a -= 2;
            tile_pos[0] = 0xF9;
            tile_pos[1] = -1;
            tile_pos[2] = -0x12;
            tile_index = Map_cell_tile(tile_pos);
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[tile_index].a += 2;
            return;
        }
        scene->f06 = scene->f06 + 1;
        return;
    }
}

/* Resets the scene step on entry. At frame 0x96, updates the
 * linked actor's motion fields and sets its countdown. */
void MainGate_title_cue_0A_set_actor_motion(StgRec *scene) {
    s32 frame = scene->f10;
    StgRec *actor = PS1_P(StgRec, scene->f24);

    switch (frame) {
    case 0x0:
        scene->f06 = 0;
        return;
    case 0x96:
        actor->vel_x = 0x50;
        actor->f0C = 1;
        actor->f0D = 0x15;
        return;
    }
}

/* Sets the player and camera pose on cue entry and advances the
 * sequence on frame 0x3C. Services the scene camera each tick. */
void MainGate_cue_0B_place_player_and_camera(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f10) {
    case 0:
        PS1_P(StgRec, scene->f24)->f00 &= 0xFD;
        MainGate_set_stage1A_entry_request_at(2, 0, -0xC1, 0x898, 0x800U);
        Player_work_kind = 3;
        D_800B51B9 = 1;
        D_800B55EA = -0xC1;
        D_800B55EC = 0x898;
        D_800B55DC = 0xFF3F0000;
        D_800B55E0 = 0x08980000;
        D_800B55F2 = 0x800;
        Player_work_saved_pos = 0;
        Player_work_saved_fix = 0;
        Player_work_saved_rot = 0;
        D_800B55F4 = 0;
        D_800B55F8 = 0x83;
        Player_work_carry = 0;
        D_800B5224 = 0;
        player->f00 |= 3;
        ((PL_WORK *)Player_work)->fBD |= 0x10;
        Stg_sequence_pair_select_second_9714(3);
        Stg_sequence_pair_select_first_9714(3);
        break;
    case 0x3C:
        Stg_sequence_pair_select_first_9714(6);
        break;
    }
    Stg_sequence_pair_step_player_b();
    MainGate_draw_grey_screen_tile(0x50);
}

/* Places the linked actor at cue entry and starts its local motion. Raises
 * the tile on the left and lowers the tile on the right each frame. */
void MainGate_title_cue_0C_place_actor_and_shift_tiles(StgRec *scene) {
    s16 tile_pos[3];
    MainGateTitleActor *actor;
    s32 left_tile;
    s32 right_tile;

    actor = PS1_P(MainGateTitleActor, scene->f24);
    if (scene->f10 == 0) {
        MainGate_set_stage1A_entry_request_at(0xB, 0, 0, 0, 0U);
        actor->pos.y = -1;
        actor->pos.z = -0x15E;
        actor->f0C = 1;
        actor->f0D = 0x14;
        actor->pos.x = 0;
        actor->vel_x = 0;
        actor->f00 |= 2;
        actor->fix.x = (s32)((u32)actor->pos.x << 16);
        actor->fix.y = (s32)((u32)actor->pos.y << 16);
        actor->fix.z = (s32)((u32)actor->pos.z << 16);
    }
    tile_pos[0] = -0xF9;
    tile_pos[1] = -1;
    tile_pos[2] = -0x12;
    left_tile = Map_cell_tile(tile_pos);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[left_tile].a += 3;
    tile_pos[0] = 0xF9;
    tile_pos[1] = -1;
    tile_pos[2] = -0x12;
    right_tile = Map_cell_tile(tile_pos);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[right_tile].a -= 3;
}

extern u8 St1a_title_spawn_record[];
extern u8 St1a_title_camera_commands[];
extern u8 St1a_title_scene_cues[];

/* Installs the title controller callback and sets up the scene.
 * After the player is ready, queues the CD operation and advances
 * the controller to its input step. */
void MainGate_begin_title_sequence(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record; /* PS1-layout: the title controller record */
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->sub) {
    case 0:
        D_800B5320 = 0;
        player->f00 &= 0xFD;
        Pool_apply_flags(0x7E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        MainGate_set_stage1A_entry_request_at(0xF, 0, 0, 0, 0U);
        D_800BC7F0 = PS1_A(St1a_title_camera_commands);
        controller->script_record = PS1_A(St1a_title_scene_cues);
        controller->countdown = 0;
        Scene_spawn_record(St1a_title_spawn_record);
        controller->sub++;
        break;
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            controller->sub++;
        }
        break;
    case 2:
        St1a_title_flags = 0;
        Cd_enqueue_4_id(0x20010021U);
        controller->sub = 0;
        controller->f06 = 0;
        record->f07 = 0;
        controller->state++;
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u8 St1a_title_after_load_camera_commands[];
extern u8 St1a_title_after_load_cues[];

/* Sets up the screen callback and polls controller input.
 * Uses the flags in St1a_title_flags to advance the controller. */
void MainGate_step_title_input(StgRec *record) {
    TitleCtl *ctl = (TitleCtl *)record; /* PS1-layout: the title controller record */

    switch (ctl->sub) {
    case 0:
        Camera_step_scene_script();
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St1a_title_after_load_camera_commands);
            St1a_title_flags &= ~0x80;
            ctl->script_record = PS1_A(St1a_title_after_load_cues);
            ctl->sub++;
        }
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ctl->script_record)[1])((StgRec *)ctl);
        if (!(St1a_title_flags & 0x80) && (St1a_title_flags & 1)) {
            St1a_title_flags |= 2;
            Fade_start_task(8);
            Pool_apply_flags(0x17E, 0x80);
            ctl->sub = 0;
            ctl->state++;
        }
        Camera_step_scene_script();
        break;
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ctl->script_record)[1])((StgRec *)ctl);
        Camera_step_scene_script();
        break;
    case 3:
        if (ctl->first_selector != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ctl->script_record)[1])((StgRec *)ctl);
            if (!(St1a_title_flags & 0x80) && (St1a_title_flags & 1)) {
                Fade_start_task(8);
                Pool_apply_flags(0x17E, 0x80);
                ctl->sub = 0;
                ctl->state++;
            }
        } else {
            ctl->sub = 0;
            ctl->state++;
        }
        Camera_step_scene_script();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        St1a_title_flags |= 1;
    }
    Scene_step_script_record();
}

extern u8 D_800B526D;
extern s8 D_800B5318;
extern s8 D_800B5319;
s32 Map_tile_in_stage_rect(s32, s16 *);
StgRec *MainGate_spawn_kind_16_hud_actor(void);

/* Resets the player pose and waits for the CD when the scene requests it.
 * Sets up the paired effects, stage 0x1A area 0x0F request bytes and the
 * kind-0x16 actor before clearing the scene record. */
void MainGate_step_arena_entry_setup(StgRec *scene) {
    s16 effect_pos[3];
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            Player_work_kind = 3;
            D_800B51B9 = 1;
            D_800B55EA = -1;
            D_800B55DC = -0x10000;
            Player_work_saved_pos = 0;
            D_800B55EC = 0;
            Player_work_saved_fix = 0;
            D_800B55E0 = 0;
            D_800B55F4 = 0;
            Player_work_saved_rot = 0;
            D_800B55F2 = 0x800;
            D_800B55F8 = 0;
            D_800B5318 = 0;
            D_800B5319 = 0;
            player->f00 |= 3;
            D_800B526D |= 0x10;
            Cd_enqueue_2(0, 1, 0);
            if (St1a_title_flags & 2) {
                Cd_enqueue_6(0xBF);
            }
            scene->f05++;
        }
        return;
    case 1:
        if (St1a_title_flags & 2) {
            scene->f05 = 2;
            return;
        }
        scene->f05 = 3;
        return;
    case 2:
        if (Cd_is_busy() == 0) {
            scene->f05++;
        }
        break;
    case 3:
        if (!(St1a_title_flags & 2)) {
            Pool_apply_flags(0x17E, 0x80);
        }
        Fog_first_setup();
        D_800A395C = 1;
        Camera_reset_to_player();
        if (St1a_title_flags != 0) {
            Fade_start_task(0);
        }
        effect_pos[0] = -0x100;
        effect_pos[1] = 0;
        effect_pos[2] = 0xB00;
        Stage_idx_swap_node(Map_tile_in_stage_rect(2, effect_pos), 0x40A00);
        Stage_idx_swap_node(Map_tile_in_stage_rect(0xF, effect_pos), 0x40A00);
        effect_pos[0] = 0x100;
        effect_pos[1] = 0;
        effect_pos[2] = 0xB00;
        Stage_idx_swap_node(Map_tile_in_stage_rect(2, effect_pos), 0x40B00);
        Stage_idx_swap_node(Map_tile_in_stage_rect(0xF, effect_pos), 0x40B00);
        D_800C356C = -1;
        Stage_request_stage = 0x1A;
        Stage_request_entry = 0xF;
        D_800C3562 = -1;
        D_800C356A = 0x800;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        scene->fA0 = PS1_A(MainGate_spawn_kind_16_hud_actor());
        Sound_queue_command(0x2F, 1, 0);
        Actor_work_clear((u8 *)player);
        scene->f00 = 0;
        break;
    }
}

/* Runs the handler of a stage record: calls the function that the table St1a_title_sequence_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_c(StgRec *obj) {
    PS1_FN(StgFn, St1a_title_sequence_phases[obj->f04])(obj);
}

/* Runs the handler of a stage record: calls the function that the table St1a_finale_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_d(StgRec *obj) {
    PS1_FN(StgFn, St1a_finale_scene_phases[obj->f04])(obj);
}
