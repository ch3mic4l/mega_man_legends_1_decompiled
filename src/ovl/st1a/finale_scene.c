#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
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
#include "gte.h"
#include "ovl/st1a_decls.h"

/* Waits for the player and CD loads, then sets the saved pose
 * and installs the finale's timed scene callback. */
void MainGate_setup_finale_scene(StgRec *record) {
    TitleCtl *controller = (TitleCtl *)record; /* PS1-layout: the title controller record */
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (controller->sub) {
    case 0:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 0;
            controller->sub++;
        }
        break;
    case 1:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            Stage_queue_sound_entry(0xC0, 1, 1);
            Hud_rows_clear();
            controller->f0A = 0x80;
            controller->sub++;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x2000001F);
            controller->sub++;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = PS1_A(St1a_finale_camera_commands);
            controller->script_record = PS1_A(St1a_finale_scene_cues);
            controller->countdown = 0;
            player->kind = 3;
            player->f09 = 1;
            player->savedPos.x = 0x80;
            player->savedPos.y = -1;
            player->savedPos.z = 0x580;
            player->savedFix.x = 0x800000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x05800000;
            player->savedRot.y = 0x800;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->f448 = 0x30;
            player->f170 = 0;
            player->fBD |= 0x10;
            Stg_sequence_pair_select_first(0);
            Stg_sequence_pair_select_second(0);
            Camera_step_scene_script();
            Scene_step_script_record();
            controller->sub++;
        }
        break;
    case 4:
        Fade_start_task(6);
        Stg_sequence_pair_step();
        Camera_step_scene_script();
        Scene_step_script_record();
        controller->state = 1;
        controller->sub = 0;
        controller->f06 = 0;
        controller->f07 = 0;
        break;
    }
    if (Scene_check_skip_request() != 0) {
        controller->f0A |= 1;
    }
}

/* Advances the finale callback and reads the skip button.
 * Steps the shared sequence pair and services the display each tick. */
void MainGate_step_finale_input(StgRec *record) {
    TitleCtl *ctl = (TitleCtl *)record; /* PS1-layout: the title controller record */
    u8 flags; /* a u8 local: as a u32 or an s32, 10 differing lines, size 272 -> 264 B (formlint) */

    switch (ctl->sub) {
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ctl->script_record)[1])((StgRec *)ctl);
        break;
    case 2:
        if (ctl->first_selector == 0xFF) {
            ctl->state = 2;
            ctl->sub = 0;
            break;
        }
        /* fall through */
    case 0:
        /* the callback word is read in both arms: cached in a local, 9 differing lines, size 272 -> 264 B (formlint) */
        PS1_FN(StgFn, PS1_P(u32, ctl->script_record)[1])((StgRec *)ctl);
        flags = ctl->f0A;
        if (!(flags & 0x80) && (flags & 1)) {
            Fade_start_task(8);
            ctl->state = 2;
            ctl->sub = 0;
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        ctl->f0A |= 1;
    }
    Stg_sequence_pair_step();
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern s8 D_800B525C;
extern s8 D_800B5318;
extern s8 D_800B5319;
extern s16 D_800AD144[];

/* Waits for the load flag to clear and prepares the player.
 * Advances the pending chapter and transfers to the Flutter. */
void MainGate_finish_finale_scene(StgRec *event) {
    switch (event->f05) {
    case 0:
        if (Fade_timer == 0) {
            Pool_apply_flags(0x156, 0x80);
            Actor_work_clear(Player_work);
            D_800B525C = 0;
            D_800B5318 = 0;
            D_800B5319 = 0;
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            Cd_enqueue_2(0, 1, 0);
            D_800AD144[0] = 0x7F;
            event->f05 = event->f05 + 1;
        }
        break;
    case 1:
        D_800C356C = 2;
        Stage_request_stage = 0x1B;
        Stage_request_entry = 1;
        D_800C3560 = 0;
        D_800C3562 = 0;
        D_800C3564 = 0;
        D_800C356A = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        Game_advance_pending_chapter();
        event->f00 = 0;
        break;
    }
}

/* Waits for loading to finish, then selects the first player track
 * at frame 0x5A and starts the actor list at frame 0x78. */
void MainGate_cue_00_start_intro_actors(StgRec *scene) {
    switch (scene->f06) {
    case 0:
        if (Fade_timer == 0) {
            scene->state &= 0x7F;
            scene->f06++;
        }
        break;
    case 1:
        if (scene->f10 == 0x5A) {
            Stg_sequence_pair_select_first(0xD);
        }
        if (scene->f10 >= 0x78) {
            Scene_spawn_record(St1a_finale_spawn_records);
            scene->f06 = 0;
            Scene_advance_script_record();
        }
        break;
    }
}

/* The finale cue table selects this empty callback.
 * St1a_finale_scene_cues word 3. */
void MainGate_step_finale_cue_01_idle(StgRec *unused) {}

/* The finale cue table selects this empty callback.
 * St1a_finale_scene_cues word 5. */
void MainGate_step_finale_cue_02_idle(StgRec *unused) {}

/* At entry, clears mask 0x02 in the player and linked actor,
 * spawns one actor and starts event 0x0D. Draws fade mode 3 each tick. */
void MainGate_cue_03_spawn_actor_and_fade(StgRec *scene) {
    s32 mask;
    u8 *linked_flags;

    mask = ~2;
    if (scene->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 &= mask;
        linked_flags = PS1_P(u8, scene->f24);
        *linked_flags &= mask;
        Scene_spawn_record(St1a_finale_second_spawn_records);
        D_800BBB38 = 3;
        MainGate_set_stage17_entry_request(0xD);
    }
    MainGate_draw_screen_fade(3);
}

/* Spawns nine actors on entry. Draws fade mode 0 until it
 * finishes, then draws fade mode 1. */
void MainGate_cue_04_spawn_fade_actors(StgRec *scene) {
    s8 next_index;
    s8 entry_index; /* NEEDED (formlint): local entry_index: s8 -> s32: 14 differing lines, size 224 -> 212 B. */

    if (scene->f10 == 0) {
        *PS1_P(u8, scene->f28) &= 0xFD;
        entry_index = 2;
        do {
            Scene_spawn_record(St1a_finale_spawn_records + (entry_index * 0x14));
            next_index = entry_index + 1;
            entry_index = next_index;
        } while (next_index < 0xB);
        St1a_screen_fade_frames = 0;
        scene->f06 = 0;
    }
    if (scene->f06 == 0) {
        if (MainGate_draw_screen_fade(0) != 0) {
            scene->f06 = scene->f06 + 1;
        }
    } else {
        MainGate_draw_screen_fade(1);
    }
}

/* Cue 5 draws screen fade mode one. */
void MainGate_cue_05_draw_screen_fade(StgRec *unused) {
    MainGate_draw_screen_fade(0x1);
}

/* St1a_finale_scene_cues's controller holds thirteen record addresses. MainGate_cue_14_replace_scene_actor
 * releases and clears the links at +0x24 through +0x54. */
typedef struct {
    u8 pad00[0x10];
    s32 age;
    u8 pad14[0x10];
    u32 links[13];
} MainGateCueCtl;
PS1_LAYOUT(MainGateCueCtl, 0x58);
STATIC_ASSERT(STG_OFF(MainGateCueCtl, links) == 0x24, maingate_cue_links_off);

/* Cue 0x06 clears mask 0x02 in nine linked flag bytes at age zero,
 * spawns the actor described by St1a_finale_cue_06_spawn_record and requests stage 17 entry 0xC. */
void MainGate_cue_06_spawn_actor_and_request_scene(StgRec *scene) {
    s8 link_index; /* asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    MainGateCueCtl *controller;
    s32 clear_mask;

    controller = (MainGateCueCtl *)scene;
    if (controller->age == 0) {
        link_index = 2;
        clear_mask = -3;
        do {
            *PS1_P(u8, controller->links[link_index]) &= clear_mask;
            link_index++;
        } while (link_index < 0xB);
        D_800BBB38 = 0;
        Scene_spawn_record(St1a_finale_cue_06_spawn_record);
        MainGate_set_stage17_entry_request(0xC);
    }
}

/* Cue 0x07 clears mask 0x02 in the +0x50 link, sets it in the player
 * and f24 link, and requests stage 17 entry 0xF at age zero. */
void MainGate_cue_07_set_actor_flags_and_request_scene(StgRec *scene) {
    if (scene->f10 == 0) {
        *PS1_P(u8, ((MainGateCueCtl *)scene)->links[11]) &= 0xFD;
        ((PL_WORK *)Player_work)->f00 |= 2;
        *PS1_P(u8, scene->f24) |= 2;
        MainGate_set_stage17_entry_request(0xF);
    }
}

/* Sets the player's saved pose and places the linked actor at entry.
 * Later frames update the player cue byte and switch the sequence pair. */
void MainGate_cue_08_place_player_and_actor(StgRec *scene) {
    PL_WORK *player;
    StgRec *actor;

    switch (scene->f10) {
    case 0:
        player = (PL_WORK *)Player_work;
        player->kind = 3;
        player->f09 = 1;
        ((PL_WORK *)Player_work)->savedPos.x = 0x80; /* store order kept for the match: the 0x80 and 0x800000 constants are loaded at the first use */
        ((PL_WORK *)Player_work)->savedPos.y = -1;
        ((PL_WORK *)Player_work)->savedPos.z = 0x6C0;
        ((PL_WORK *)Player_work)->savedFix.x = 0x800000;
        ((PL_WORK *)Player_work)->savedFix.y = -0x10000;
        ((PL_WORK *)Player_work)->savedFix.z = 0x06C00000;
        ((PL_WORK *)Player_work)->savedRot.x = 0;
        ((PL_WORK *)Player_work)->savedRot.y = 0x800;
        ((PL_WORK *)Player_work)->savedRot.z = 0;
        player->fBD |= 0x10;
        Stg_sequence_pair_select_first(0);
        Stg_sequence_pair_select_second(1);
        actor = PS1_P(StgRec, scene->f24);
        actor->pos.y = 8;
        actor->pos.z = 0x740;
        actor->f20 = 0x80000;
        actor->f24 = 0x07400000;
        actor->pos.x = 0x80;
        actor->f1C = 0x800000;
        actor->rot_z = 0;
        actor->rot_x = 0;
        actor->f56 = 0xCE0;
        break;
    case 10:
        ((PL_WORK *)Player_work)->f448 = 0x80;
        Stg_sequence_pair_select_first(1);
        Stg_sequence_pair_select_second(0xB);
        break;
    case 30:
        ((PL_WORK *)Player_work)->f448 = 0x81;
        Stg_sequence_pair_select_second(0xB);
        break;
    case 25:
        Stg_sequence_pair_select_second(1);
        break;
    case 60:
        Stg_sequence_pair_select_second(1);
        break;
    }
}

/* The finale cue table selects this empty callback.
 * St1a_finale_scene_cues word 19. */
void MainGate_step_finale_cue_09_idle(StgRec *unused) {}

/* Main Gate cue 0x0A clears mask 0x02 in the player flag byte at age zero. */
void MainGate_cue_0A_clear_player_flag(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
    }
}

/* Cue 0x0B sets mask 0x02 in the player flag byte on entry. */
void MainGate_cue_0B_set_player_flag(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 |= 2;
    }
}

/* Selects one or both player sequences on the cue's timed frames. */
void MainGate_cue_0C_select_player_sequences(StgRec *scene) {
    switch (scene->f10) {
    case 0x0:
        Stg_sequence_pair_select_first(0);
        Stg_sequence_pair_select_second(0);
        ((PL_WORK *)Player_work)->f448 = 0x82;
        break;
    case 0x32:
        ((PL_WORK *)Player_work)->f448 = 0x83;
        Stg_sequence_pair_select_first(0xE);
        Stg_sequence_pair_select_second(0xC);
        break;
    case 0x15E:
    case 0xBE:
        Stg_sequence_pair_select_first(0xF);
        break;
    case 0x1F4:
        ((PL_WORK *)Player_work)->f448 = 0x84;
        Stg_sequence_pair_select_first(3);
        Stg_sequence_pair_select_second(0xD);
        break;
    case 0x208:
        Stg_sequence_pair_select_second(0xD);
        break;
    case 0x1FE:
    case 0x21E:
        Stg_sequence_pair_select_second(3);
        break;
    }
}

/* Main Gate cue 0x0D sets D_800B55F8 and selects both shared sequences
 * at ages 0x32 and 0x78. */
void MainGate_cue_0D_select_timed_sequences(StgRec *rec) {
    switch (rec->f10) {                            /* irregular */
    case 0x32:
        D_800B55F8 = 0x85;
        Stg_sequence_pair_select_first(0x16);
        Stg_sequence_pair_select_second(0xE);
        return;
    case 0x78:
        D_800B55F8 = 0x86;
        Stg_sequence_pair_select_first(0x17);
        Stg_sequence_pair_select_second(0x14);
        return;
    }
}

/* Cue 0x0E of the MainGate cue table St1a_finale_scene_cues: at age zero, spawns the record St1a_finale_cue_0E_spawn_record through Scene_spawn_record. */
void MainGate_cue_0E_spawn_record(StgRec *rec) {
    if (rec->f10 == 0) {
        Scene_spawn_record(St1a_finale_cue_0E_spawn_record);
    }
}

/* The 13 record addresses (PS1 words) a stage-event record of this file holds at +0x24..+0x57, over StgRec f24..f50 and the
 * f54/f56 halfwords (MainGate_cue_14_replace_scene_actor frees all 13 and clears them). */
typedef struct {
    u32 rec[13]; /* 0x00 (StgRec +0x24): address of a StgRec */
} StgEventLinks;
PS1_LAYOUT(StgEventLinks, 0x34);

/* At entry, sets the player cue byte, changes mask 0x02 in the
 * player and two linked actors, and starts event 0x0D. Draws fade mode 3 each tick. */
void MainGate_cue_0F_set_actor_flags_and_fade(StgRec *scene) {
    PL_WORK *player;
    StgEventLinks *links = (StgEventLinks *)((u8 *)scene + 0x24); /* PS1-layout */
    /* The asm holds ~2 in its own register for both masked stores; `const` folds it back to andi (user ruling 2026-11-03,
     * lock_clear mask local). */
    s32 lock_clear = ~2;

    if (scene->f10 == 0) {
        player = (PL_WORK *)Player_work;
        player->f448 = 0x30;
        player->f00 &= lock_clear;
        *PS1_P(u8, links->rec[12]) &= lock_clear;
        *PS1_P(u8, links->rec[1]) |= 2;
        D_800BBB38 = 3;
        MainGate_set_stage17_entry_request(0xD);
    }
    MainGate_draw_screen_fade(3);
}

/* Cue 0x10 sets mask 0x02 in nine linked bytes and resets the fade
 * counter and phase at age zero. Runs mode 2 until completion advances f06. */
void MainGate_cue_10_set_actor_flags_and_fade(StgRec *scene) {
    s8 next_index;
    s8 link_index; /* NEEDED (formlint): local link_index: s8 -> s32: 17 differing lines, size 168 -> 164 B. */
    u8 *linked_flags;

    if (scene->f10 == 0) {
        link_index = 2;
        do {
            linked_flags = PS1_P(u8, ((MainGateCueCtl *)scene)->links[link_index]);
            next_index = link_index + 1;
            link_index = next_index;
            *linked_flags |= 2;
        } while (next_index < 0xB);
        St1a_screen_fade_frames = 0;
        scene->f06 = 0;
    }
    if ((scene->f06 == 0) && (MainGate_draw_screen_fade(2) != 0)) {
        scene->f06 = scene->f06 + 1;
    }
}

/* Main Gate cue 0x11 resets the fade counter and phase at age zero.
 * Runs fade mode 2 until completion advances f06. */
void MainGate_cue_11_run_screen_fade(StgRec *rec) {
    if (rec->f10 == 0) {
        St1a_screen_fade_frames = 0;
        rec->f06 = 0U;
    }
    if ((rec->f06 == 0) && (MainGate_draw_screen_fade(2) != 0)) {
        rec->f06 = rec->f06 + 1;
    }
}

/* Cue 0x12 of the cue table St1a_finale_scene_cues (after MainGate_cue_11_run_screen_fade): at age zero (f10 == 0) clears
 * mask 0x02 in the flag bytes of the ten linked actors at +0x28..+0x4C (the bit that cues 0x0F and 0x10 set),
 * sets it in the actor linked at +0x50, clears D_800BBB38 and requests event 0x0C through
 * MainGate_set_stage17_entry_request. Later ticks do nothing. */
void MainGate_cue_12_clear_actor_flags_and_request_event(StgRec *rec) {
    s8 i; /* narrow on purpose: widening it changes 18 lines and shrinks the function from 136 to 120 bytes; asm: `sll v0,a1,24; sra v0,v0,24` narrows the counter (a1/v0) that an addiu steps */
    u8 *rec_bytes;
    u8 *last_flag;
    s32 mask; /* the -3 held in a register: the plain `&= ~2` compiles to andi 0xFD (5 lines differ) */

    rec_bytes = (u8 *)rec;
    if (rec->f10 == 0) {
        i = 1;
        mask = -3;
        do {
            *PS1_P(u8, *(u32 *)(rec_bytes + 0x24 + 4 * i)) &= mask; /* PS1-layout */
            i++;
        } while (i < 0xB);
        D_800BBB38 = 0;
        last_flag = PS1_P(u8, *(u32 *)(rec_bytes + 0x50)); /* PS1-layout */
        *last_flag |= 2;
        MainGate_set_stage17_entry_request(0xC);
    }
}

/* The finale cue table selects this empty callback.
 * St1a_finale_scene_cues word 39. */
void MainGate_step_finale_cue_13_idle(StgRec *unused) {}

/* Releases linked records and initializes a replacement through
 * Scene_spawn_record at age zero. Moves its +0x48 word on later calls and advances
 * CD requests by age and readiness; the owning event is unknown. */
void MainGate_cue_14_replace_scene_actor(StgRec *rec) {
    s8 i; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */

    if (rec->f10 == 0) {
        Pool_defer_class20_free(PS1_P(u8, rec->f24));
        Pool_defer_classE0_free(PS1_P(u8, rec->f28));
        Pool_defer_class20_free(PS1_P(u8, rec->f2C));
        Pool_defer_class20_free(PS1_P(u8, rec->f30));
        i = 4;
        do {
            Pool_defer_class60_free(PS1_P(u8, *(u32 *)((u8 *)rec + 0x24 + 4 * i))); /* PS1-layout */
            i++;
        } while (i < 10);
        i = 0;
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)rec + 0x4C))); /* PS1-layout */
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)rec + 0x50))); /* PS1-layout */
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)rec + 0x54))); /* PS1-layout */
        do {
            *(u32 *)((u8 *)rec + 0x24 + 4 * i) = 0; /* PS1-layout */
            i++;
        } while (i < 13);
        Scene_spawn_record(St1a_finale_cue_14_spawn_record);
        PS1_P(StgRec, rec->f24)->f09 = 2;
        *(u32 *)&PS1_P(StgRec, rec->f24)->vel_z = 0x500; /* PS1-layout */
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        Cd_enqueue_2(0, 1, 0);
        rec->f06 = 0;
        rec->state |= 0x80;
        MainGate_set_stage17_entry_request(0xE);
    } else {
        *(s32 *)&PS1_P(StgRec, rec->f24)->vel_z -= 8; /* PS1-layout */
    }
    switch (rec->f06) {
    case 0:
        if (rec->f10 == 0xA) {
            Cd_enqueue_6(0xC1);
            rec->f05 = 1;
            rec->f06++;
        }
        return;
    case 1:
        if (Cd_is_busy() != 0) {
            return;
        }
        rec->f06++;
        return;
    case 2:
        if (rec->f10 >= 0xA0) {
            Cd_enqueue_4_id(0x20000021);
            rec->f06++;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            rec->f05 = 2;
            rec->f06 = 0;
            Scene_advance_script_record();
        }
        break;
    }
}

extern u8 St1a_finale_cue_15_spawn_record[0x14]; /* a 0x14-byte spawn record */

/* At entry, resets the saved player pose and starts sequence pair 4.
 * Later frames select the first or second sequence independently. */
void MainGate_cue_15_reset_player_sequence(StgRec *scene) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (scene->f10) {
    case 1:
        scene->state &= 0x7F;
        Pool_defer_classE0_free(PS1_P(u8, scene->f24));
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.x = 0x80;
        pl->savedPos.y = -1;
        pl->savedPos.z = 0x640;
        pl->savedFix.x = 0x800000;
        pl->savedFix.y = -0x10000;
        D_800BBB00 = 0;
        pl->savedFix.z = 0x06400000;
        pl->savedRot.x = 0;
        pl->savedRot.y = 0;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
        pl->fBD |= 0x10;
        Stg_sequence_pair_select_first(4);
        Stg_sequence_pair_select_second(4);
        pl->f448 = 0x87;
        Scene_spawn_record(St1a_finale_cue_15_spawn_record);
        MainGate_set_stage17_entry_request(0xF);
        break;
    case 0x2D:
        Stg_sequence_pair_select_second(0xF);
        break;
    case 0x37:
        Stg_sequence_pair_select_second(4);
        break;
    case 0x78:
        Stg_sequence_pair_select_first(0x10);
        break;
    }
}

/* Selects the shared sequences on the cue frames. Sets D_800B55F8
 * to 0x88 at frame 0x46. */
void MainGate_cue_16_select_player_sequences(StgRec *scene) {
    s32 sequence_index;

    switch (scene->f10) {                            /* irregular */
    case 0x0:
        Stg_sequence_pair_select_first(4);
        sequence_index = 4;
        break;
    case 0x1E:
        Stg_sequence_pair_select_first(0x10);
        return;
    case 0x2D:
        sequence_index = 0xF;
        break;
    case 0x46:
        D_800B55F8 = 0x88;
        return;
    case 0x5F:
        sequence_index = 4;
        break;
    default:
        return;
    }
    Stg_sequence_pair_select_second(sequence_index);
}

/* Cue 0x17 clears mask 0x02 in the player flag byte on entry. */
void MainGate_cue_17_clear_player_flag(StgRec *rec) {
    if (rec->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
    }
}

/* Sets the player flag on entry and selects the shared sequences
 * on the cue frames. Sets D_800B55F8 to 0x89 on the last cue. */
void MainGate_cue_18_select_player_sequences(StgRec *scene) {
    s32 sequence_index;
    PL_WORK *player;

    player = (PL_WORK *)Player_work;
    switch (scene->f10) {
    case 0x0:
        player->f00 |= 2;
        Stg_sequence_pair_select_first(4);
        sequence_index = 4;
        break;
    case 0x136:
    case 0x1EA:
    case 0x78:
        Stg_sequence_pair_select_first(0x10);
        return;
    case 0x262:
        D_800B55F8 = 0x89;
        Stg_sequence_pair_select_first(0x11);
        sequence_index = 0x10;
        break;
    default:
        return;
    }
    Stg_sequence_pair_select_second(sequence_index);
}

/* Selects the shared sequences on frames 0, 15 and 20. Sets
 * D_800B55F8 to 0x8A at frame 15. */
void MainGate_cue_19_select_player_sequences(StgRec *scene) {
    switch (scene->f10) {
    case 0:
        Stg_sequence_pair_select_first(5);
        Stg_sequence_pair_select_second(5);
        return;
    case 15:
        D_800B55F8 = 0x8A;
        Stg_sequence_pair_select_first(0x12);
        return;
    case 20:
        Stg_sequence_pair_select_first(0xC);
        Stg_sequence_pair_select_second(6);
        return;
    }
}

/* The finale cue table selects this empty callback.
 * St1a_finale_scene_cues word 53. */
void MainGate_step_finale_cue_1A_idle(StgRec *unused) {}

/* At entry, clears mask 0x02 in the player and linked actor,
 * spawns two actors and starts event 0x10. */
void MainGate_cue_1B_spawn_two_actors(StgRec *scene) {
    u8 *linked_flags;
    s32 mask;

    mask = ~2;
    if (scene->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 &= mask;
        linked_flags = PS1_P(u8, scene->f24);
        *linked_flags &= mask;
        Scene_spawn_record(&St1a_finale_cue_1B_spawn_records[0]);
        Scene_spawn_record(&St1a_finale_cue_1B_spawn_records[0x14]);
        MainGate_set_stage17_entry_request(0x10);
    }
}

/* Updates player and child placement on the cutscene age milestones.
 * Initializes their saved positions and rotation at age zero.
 * Calls the two track helpers and changes the player pose at later ages.
 * The child address is reloaded after the initial track calls. */
/* FAKEMATCH(F1, edited body): the one-statement boundary around the age-zero Stg_sequence_pair_select_second(7) call keeps the f448 = 0x80 constant ahead of the request argument (without it: 2 lines, score 20); functest st1a_Stg_cutscene_player_track_step */
void Stg_cutscene_player_track_step(StgRec *record) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgMove *child;

    switch (record->f10) {
    case 0: {
        s32 hide_mask = ~2; /* the asm holds ~2 in a1 for both masked stores (the non-const mask local, user 2026-11-03); the literal form: 36 lines, score 680 */
        *PS1_P(u8, record->f28) &= hide_mask;
        *PS1_P(u8, record->f2C) &= hide_mask;
        player->kind = 3;
        player->f09 = 1;
        player->savedPos.z = 0x640;
        player->savedPos.x = 0x80;
        player->savedPos.y = -0xC1; /* PS1-layout: saved signed y halfword. */
        player->savedFix.x = 0x800000;
        player->savedFix.y = -0xC10000;
        player->savedFix.z = 0x06400000;
        player->savedRot.x = 0;
        player->savedRot.y = 0;
        player->savedRot.z = 0;
        player->f00 |= 2;
        player->fBD |= 0x10;
        Stg_sequence_pair_select_first(6);
        do { Stg_sequence_pair_select_second(7); } while (0);
        player->f448 = 0x80;
        child = PS1_P(StgMove, record->f24);
        child->pos.z = 0x5C0;
        child->fix.z = 0x05C00000;
        child->pos.x = 0x80;
        child->pos.y = -0xC1;
        child->fix.x = 0x800000;
        child->fix.y = 0xFF3F0000;
        child->rot.z = 0;
        child->rot.x = 0;
        child->rot.y = 0x800;
        child->flags |= 2;
        MainGate_set_stage17_entry_request(2);
        break;
    }
    case 0xB4:
    case 0x46:
        Stg_sequence_pair_select_first(0x13);
        break;
    case 0xFA:
        player->f448 = 0x8B;
        break;
    case 0xFE:
        Stg_sequence_pair_select_first(7);
        break;
    case 0x104:
        Stg_sequence_pair_select_first(8);
        break;
    case 0x124:
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x13B:
        Stg_sequence_pair_select_second(7);
        break;
    case 0x14A:
        Stg_sequence_pair_select_first(0x14);
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x159:
        Stg_sequence_pair_select_second(7);
        break;
    case 0x168:
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x186:
        Stg_sequence_pair_select_second(7);
        break;
    }
}

/* At entry, clears mask 0x02 in the player and first linked actor,
 * sets it in the next two actors and starts event 0x10. */
void MainGate_cue_1D_set_player_and_actor_flags(StgRec *scene) {
    PL_WORK *player;
    /* The asm holds ~2 in its own register for both masked stores; `const` folds it back to andi (user ruling 2026-11-03,
     * lock_clear mask local). */
    s32 lock_clear = ~2;

    if (scene->f10 == 0) {
        player = (PL_WORK *)Player_work;
        player->f00 &= lock_clear;
        *PS1_P(u8, scene->f24) &= lock_clear;
        *PS1_P(u8, scene->f28) |= 2;
        *PS1_P(u8, scene->f2C) |= 2;
        MainGate_set_stage17_entry_request(0x10);
    }
}

/* Releases two linked actors and starts the player sequence pair.
 * Later cue frames change the two sequence slots. */
void MainGate_cue_1E_release_linked_actors(StgRec *scene) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (scene->f10) {
    case 0:
        Pool_defer_class40_free(PS1_P(u8, scene->f28));
        Pool_defer_class20_free(PS1_P(u8, scene->f2C));
        scene->f28 = 0;
        scene->f2C = 0;
        pl->f00 |= 2;
        Stg_sequence_pair_select_first(6);
        Stg_sequence_pair_select_second(8);
        pl->f448 = 0x80;
        *PS1_P(u8, scene->f24) |= 2;
        MainGate_set_stage17_entry_request(2);
        break;
    case 0x2D:
    case 0x4B:
        Stg_sequence_pair_select_second(0x11);
        break;
    case 0x3C:
    case 0x5F:
        Stg_sequence_pair_select_second(8);
        break;
    case 0x69:
        Stg_sequence_pair_select_first(0x13);
        break;
    }
}

/* Main Gate cue 0x1F selects both shared sequences and sets player f448
 * at age 1. It changes f448 again at age 0x14. */
void MainGate_cue_1F_select_sequences_and_set_player_cue(StgRec *rec) {
    switch (rec->f10) {
    case 1:
        Stg_sequence_pair_select_first(9);
        Stg_sequence_pair_select_second(9);
        ((PL_WORK *)Player_work)->f448 = 0x80;
        break;
    case 0x14:
        ((PL_WORK *)Player_work)->f448 = 0x8C;
        break;
    }
}

/* At entry, clears the player's mask 0x02 and sets the linked
 * actor's position, rotation and mask 0x02. */
void MainGate_cue_20_place_linked_actor(StgRec *scene) {
    StgMove *actor;

    if (scene->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 &= ~2;
        actor = PS1_P(StgMove, scene->f24);
        actor->pos.y = -0xC1;
        actor->pos.z = 0x620;
        actor->fix.y = (s32)0xFF3F0000;
        actor->fix.z = 0x06200000;
        actor->pos.x = 0;
        actor->fix.x = 0;
        actor->rot.z = 0;
        actor->rot.x = 0;
        actor->rot.y = 0x800;
        actor->flags |= 2;
    }
}

/* Sets the saved player pose and starts timed sequence cues.
 * From frame 0xA9, moves the player and linked actor along -Z. */
void MainGate_cue_21_move_player_and_actor(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgMove *actor;

    switch (scene->f10) {
    case 0:
        /* the stores keep the original's order (the match needs it): savedPos.y, .z, savedFix.y, savedPos.x, savedFix.x, .z */
        player->kind = 3;
        player->f09 = 1;
        player->savedPos.y = -0xC1;
        player->savedPos.z = 0x640;
        player->savedFix.y = -0xC10000;
        player->savedPos.x = 0;
        player->savedFix.x = 0;
        player->savedFix.z = 0x06400000;
        player->savedRot.x = 0;
        player->savedRot.y = 0;
        player->savedRot.z = 0;
        player->f00 |= 2;
        player->fBD |= 0x10;
        scene->f06 = 0;
        break;
    case 0xB:
        player->f448 = 0x8D;
        break;
    case 0x14:
        Stg_sequence_pair_select_first(0x14);
        Stg_sequence_pair_select_second(0x12);
        break;
    case 0x1E:
        Stg_sequence_pair_select_first(0xA);
        Stg_sequence_pair_select_second(0xA);
        break;
    case 0x3E:
        player->f448 = 0x8E;
        break;
    case 0x50:
        Stg_sequence_pair_select_first(0x15);
        break;
    case 0x8C:
        Stg_sequence_pair_select_first(0x15);
        Stg_sequence_pair_select_second(0x13);
        break;
    case 0x98:
        Stg_sequence_pair_select_second(0xA);
        break;
    case 0xA4:
        Stg_sequence_pair_select_first(0xB);
        player->f448 = 0x8F;
        break;
    case 0xA9:
        scene->f06 = 1;
        break;
    }
    if (scene->f06 == 1) {
        player->savedPos.z -= 0x10;
        player->savedFix.z = (u32)(s32)player->savedPos.z << 16;
        actor = PS1_P(StgMove, scene->f24);
        actor->pos.z -= 0x10;
        actor->fix.z = (u32)(s32)actor->pos.z << 16;
    }
}

extern u16 St1a_finale_cue_22_y_offsets[];

/* Moves the player and linked actor along -Z, with a table for the
 * actor's height. Reduces D_800AD144[0] to zero after frame 0x5A. */
void MainGate_cue_22_advance_player_and_actor(StgRec *scene) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *obj = PS1_P(StgRec, scene->f24);

    if (scene->f10 == 2) {
        D_800B55F8 = 1;
    }
    if (scene->f10 == 0x5A) {
        Fade_start_task(0xA);
        scene->state |= 0x80;
    }
    if (scene->f10 >= 0x5A) {
        s16 *p = D_800AD144; /* the original keeps the global's address in a register: read, store and clear all go through it; plain D_800AD144 reloads the address with lui at before each store */
        s16 v = *p; /* s16: an s32 local changes 19 lines and shrinks the function from 284 to 272 bytes */
        if (v > 0) {
            v -= 5;
            *p = v;
            if (v < 0) {
                *p = 0;
            }
        }
    }
    pl->savedPos.z -= 0x10;
    pl->savedFix.z = (u32)pl->savedPos.z << 16;
    obj->pos.y = St1a_finale_cue_22_y_offsets[(scene->f10 - 2) & 0xF] - 0xC1;
    obj->f20 = (u32)obj->pos.y << 16;
    obj->pos.z -= 0x10;
    obj->f24 = (u32)obj->pos.z << 16;
}

extern u16 D_800B55EA; /* u16 here (lhu); the stage init in title_sequence.c stores -1 through an s16 view */

/* Called by event handlers to request an entry in stage 0x17.
 * Stores event_index and fixed control bytes at D_800C356C..D_800C3571,
 * and copies the halfwords Player_work_saved_pos, D_800B55EA, D_800B55EC
 * and D_800B55F2 into the request. Makes no calls. */
void MainGate_set_stage17_entry_request(s8 event_index) {
    Stage_request_entry = event_index;
    D_800C356C = -1;
    Stage_request_stage = 0x17;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C3560 = Player_work_saved_pos;
    D_800C3562 = D_800B55EA;
    D_800C3564 = D_800B55EC;
    D_800C356A = D_800B55F2;
}

/* Selects the first SeqPair byte sequence by table index and clears
 * its cursor and two output bytes. Called by the title and event handlers. */
void Stg_sequence_pair_select_first(s32 sequence_index) {
    u32 *entry = &St1a_sequence_pair_first_scripts[sequence_index];

    St1a_sequence_pair_cursors.first_index = 0;
    St1a_sequence_pair_cursors.first_previous = 0;
    St1a_sequence_pair_cursors.first_value = 0;
    St1a_sequence_pair_cursors.first_script = *entry;
}

/* Selects the second SeqPair byte sequence by table index and clears
 * its cursor and two output bytes. Called by the title and event handlers. */
void Stg_sequence_pair_select_second(s32 sequence_index) {
    u32 *entry = &St1a_sequence_pair_second_scripts[sequence_index];

    St1a_sequence_pair_cursors.second_index = 0;
    St1a_sequence_pair_cursors.second_previous = 0;
    St1a_sequence_pair_cursors.second_value = 0;
    St1a_sequence_pair_cursors.second_script = *entry;
}

extern s8 D_800B5318;
extern s8 D_800B5319;

/* Steps both SeqPair cursors: next-byte marker 0x7E holds and 0x7F
 * wraps to zero. Copies each current byte to its pair outputs and the player
 * bytes D_800B5318 / D_800B5319; called by title-controller steps. */
void Stg_sequence_pair_step(void) {
    SeqPair *pair = &St1a_sequence_pair_cursors;
    s8 next_byte; /* narrow: an s32 local changes 20 lines and shrinks the function from 228 to 224 bytes */
    s32 current_byte;

    /* pair->data0 is read twice, as the original does: caching it in a local changes 8 lines and shrinks the function from 228 to 224 bytes */
    next_byte = *PS1_P(s8, pair->first_index + pair->first_script + 1);
    if (next_byte != 0x7E) {
        if (next_byte == 0x7F) {
            pair->first_index = 0;
        } else {
            pair->first_index = pair->first_index + 1;
        }
    }
    pair->first_previous = pair->first_value = *PS1_P(u8, pair->first_script + pair->first_index);
    /* pair->data1 read twice, as the original does: caching it changes 7 lines and shrinks the function from 228 to 224 bytes */
    next_byte = *PS1_P(s8, pair->second_index + pair->second_script + 1);
    if (next_byte != 0x7E) {
        if (next_byte == 0x7F) {
            pair->second_index = 0;
        } else {
            pair->second_index = pair->second_index + 1;
        }
    }
    current_byte = *PS1_P(u8, pair->second_script + pair->second_index);
    pair->second_value = current_byte;
    D_800B5318 = pair->first_value;
    pair->second_previous = current_byte;
    D_800B5319 = pair->second_value;
}

/* Queues a full-screen translucent tile and its draw mode.
 * The mode selects a 25-frame ramp or a fixed grey level. */
s32 MainGate_draw_screen_fade(s32 mode) {
    TILE *tile;
    DR_MODE *draw_mode;
    StgDB *display;
    s32 done;
    s32 level;

    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->code |= 2;
    done = 0;
    switch (mode) {
    case 0:
        if ((u8)St1a_screen_fade_frames < 0x19) {
            level = (u8)St1a_screen_fade_frames * 2;
        } else {
            done = 1;
            level = 0x32;
        }
        tile->b0 = level;
        tile->g0 = level;
        tile->r0 = level;
        if ((u8)St1a_screen_fade_frames < 0xFF) {
            St1a_screen_fade_frames = (u8)St1a_screen_fade_frames + 1;
        }
        break;
    case 1:
        tile->b0 = 0x32;
        tile->g0 = 0x32;
        tile->r0 = 0x32;
        break;
    case 2:
        if ((u8)St1a_screen_fade_frames < 0x19) {
            level = 0x32 - (u8)St1a_screen_fade_frames * 2;
            tile->b0 = level;
            tile->g0 = level;
            tile->r0 = level;
        } else {
            done = 1;
            tile->b0 = 0;
            tile->g0 = 0;
            tile->r0 = 0;
        }
        if ((u8)St1a_screen_fade_frames < 0xFF) {
            St1a_screen_fade_frames = (u8)St1a_screen_fade_frames + 1;
        }
        break;
    case 3:
        tile->b0 = 0x30;
        tile->g0 = 0x30;
        tile->r0 = 0x30;
        break;
    default:
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    draw_mode = PS1_P(DR_MODE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    if (mode != 3) {
        SetDrawMode(draw_mode, 0, 0, 0x4F, 0);
    } else {
        SetDrawMode(draw_mode, 0, 0, 0x2F, 0);
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    display = PS1_P(StgDB, D_80098934[0]);
    addPrim(&display->ot, tile);
    addPrim(&display->ot, draw_mode);
    return done;
}

extern u32 St1a_actor_frame_handlers[];

/* The per-frame step (ObjCall) of the hopping +0x328 actor: copies fAC to fAD and pos, fix and rot to their previous copies,
 * sets the colour f15E = 0x4210 and a random f32A (rand()), runs the outer handler st1a St1a_actor_frame_handlers[f08] (init, modes, ...), then restarts
 * the animation (Actor_anim_select_yaw_pose) when fAC changed, else steps it (Actor_anim_tick_b). With f00 mask 2 it draws (Shadow_queue_actor, 0x30,
 * 0x200); with f00 mask 1 and group flag 4 it copies the 8 bytes at +0x180 to +0x334 and calls Nearobj_append_single (0x50) from there.
 * The hit word +0x33C is cleared every frame. */
void Stg_actor_frame_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgGrp328 *grp;
    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f32A = rand();
    PS1_FN(StgFn, St1a_actor_frame_handlers[obj->f08])(obj);
    grp = (StgGrp328 *)((u8 *)obj + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (obj->prev_anim_id != *(u8 *)&obj->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (grp->f00 & 4)) {
        *(SVECTOR *)((u8 *)grp + 0xC) = obj->f180[0]; /* PS1-layout */
        Nearobj_append_single((u8 *)grp + 0xC /* PS1-layout */, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x14 /* PS1-layout */, (u16)grp->f08 | 0x4880000, 0x800000, 0);
    }
    grp->f14 = 0;
}

/* Outer handler 0 (init) of the hopping +0x328 actor: clears the motion words and the group, sets the size words 0x200, group
 * flags 0 (f03 mask 0x20) or 0xE, the kind index +0x32E = 1 when f0C has mask 0x10, the contact record +0x34C (Chase_init,
 * byte 0xF of the kind row), the HP f6E = fB0 = fB2 = (byte 8 of the kind row << 4) * ((f0F & 0x7F) + 1) and f78 = st1a St1a_hopping_actor_ground_probe_vector (a data row; its use is not read here).
 * Then f08 = 1 (Stg_actor_mode_update) with, for f03 mask 0x40, mode 8 (Stg_actor_hops_forward), pos.y += 0x20 (0x20 lower,
 * negative Y is up) and animation 0xC; else mode 0 (Stg_actor_wait_or_wake) on the ground (Record_height_probe) with animation 0. */
void Stg_actor_setup(StgRec *rec) {
    StgGrp328 *group;
    s32 type_value;
    s32 height;

    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (rec->f03 & 0x20) {
        group->f00 = 0;
    } else {
        group->f00 = 0xE;
    }
    STG_SET_HALF_PAIR(group->f04, group->f06, 0, 0);
    if (rec->f0C & 0x10) {
        group->f06 = 1;
    }
    STG_SET_HALF_PAIR(group->f08, group->f0A, 0, 0);
    group->f14 = 0;
    group->f18 = 0;
    /* NEEDED (formlint): reread rec->f02 x2 cached in a new local of the field's own type: 74 differing lines; reread group->f06 x2 cached in a new local of the field's own type: 78 differing lines, size 496 -> 500 B. */
    Chase_init((u8 *)group + 0x24 /* PS1-layout: the address of +0x24 of the sub-record at +0x328 passed to Chase_init as a byte pointer */, PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 0xF], -0x60);
    group->f34 = 0;
    group->f36 = 0;
    group->f38 = 4;
    group->f3A = rec->pos.w;
    group->f40 = 0;
    group->f44 = 0;
    group->f48 = 0;
    type_value = (PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[group->f06 * 16 + 8] << 4) * ((rec->f0F & 0x7F) + 1);
    rec->f10 = 0;
    rec->f78 = PS1_A(St1a_hopping_actor_ground_probe_vector);
    rec->f6E = type_value;
    rec->fB0 = type_value;
    rec->fB2 = type_value;
    if (rec->f03 & 0x40) {
        rec->f08 = 1;
        rec->f09 = 8;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        ((StgMove *)rec)->pos.y += 0x20;
        ((StgMove *)rec)->fix.y = ((u32)((StgMove *)rec)->pos.y) << 16;
        Actor_anim_select_yaw_pose((u8 *)rec, 0xC, 0);
    } else {
        height = Record_height_probe((u8 *)rec);
        ((StgMove *)rec)->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        rec->f08 = 1;
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    }
    rec->f15E = 0x4210;
}

/* The mode wrapper of the hopping +0x328 actor (outer handler f08 = 1): group flag 0x10 = Chase_step_toward_player finds the +0x34C record in
 * contact (never with f03 mask 0x20); group flag 2 runs Stg_actor_take_hit; then the mode st1a St1a_actor_mode_handlers[f09]. When the mode sets group
 * flag 1 ("done"): mode 1 returns to f0E; mode 6 goes to 5 (Stg_bounce_update) when f6E < 0x33; else mode 9 with flag 0x10, or
 * Stg_turn_pick_weighted. Counts +0x35C, +0x35E and +0x332 down to 0; with group flag 0x40 counts +0x360 and, below 0, starts an
 * effect (Pool_take_small_effect, kind 5, at pos), calls Pool_defer_class20_free and Stage_pickup_drop_row (with +0x32E) and plays sound 0xA1 (the death
 * path: Stg_actor_take_hit sets flag 0x40 when f6E <= 0). */
void Stg_actor_mode_update(StgRec *rec) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    StgFx *fx;

    if (!(rec->f03 & 0x20) && Chase_step_toward_player((u8 *)rec + 0x34C, (u8 *)rec) != 0) { /* PS1-layout */
        rec->f328 |= 0x10;
    } else {
        group->f00 &= 0xFFEF;
    }
    if (group->f00 & 2) {
        Stg_actor_take_hit(rec);
    }
    PS1_FN(StgFn, St1a_actor_mode_handlers[rec->f09])(rec); /* NEEDED (formlint): reread rec->f09 x2 cached in a new local of the field's own type: 24 differing lines. */
    if (group->f00 & 1) {
        switch (rec->f09) {
        case 1:
            rec->f09 = rec->f0E;
            break;
        case 6:
            if (rec->f6E < 0x33) {
                rec->f09 = 5;
            } else if (group->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        default:
            if (group->f00 & 0x10) {
                rec->f09 = 9;
            } else {
                Stg_turn_pick_weighted(rec);
            }
            break;
        }
        ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: state and the byte after it */
        rec->f03 &= 0xBF;
        group->f00 &= 0xFFFE;
    }
    if (group->f34 != 0) {
        group->f34 -= 1;
    }
    if (group->f36 != 0) {
        group->f36 -= 1;
    }
    if ((s16)group->f0A != 0) {
        group->f0A -= 1;
    }
    if (group->f00 & 0x40) {
        group->f38 -= 1;
        if ((s16)group->f38 < 0) {
            fx = (StgFx *)Pool_take_small_effect();
            group->f40 = PS1_A(fx);
            if (fx != 0) {
                fx->flag = 5;
                PS1_P(StgFx, group->f40)->kind = 0x80; /* NEEDED (formlint): reread group->f40 x3 cached in a new local of the field's own type: 8 differing lines, size 612 -> 604 B. */
                PS1_P(StgFx, group->f40)->f3 = 0x41;
                PS1_P(StgFx, group->f40)->pos = rec->pos;
            }
            Pool_defer_class20_free((u8 *)rec);
            Stage_pickup_drop_row(rec, (u8 *)&rec->f180[0], group->f06);
            Sound_queue_command_at(0xA1, (StgPos *)&rec->f180[0]);
        }
    }
}

/* Passes the record to Pool_defer_class20_free for release.
 * The owning object is unknown. */
void St1a_defer_record_3C0_free_7930(StgRec *header) {
    u8 *record = (u8 *)header;
    Pool_defer_class20_free(record);
}

/* Initializes a wait or scene/proximity test selected by mask 0x80.
 * Counts down the group timer or selects f09 = 3 when the checks allow it;
 * the actor identity is unknown. */
void Stg_actor_wait_or_wake(StgRec *rec) {
    s32 test_result;
    /* u16 kept: widening `remaining` to u32/s32 gives 1 differing line (formlint) */
    u16 remaining;
    StgGrp328 *group;

    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (rec->f03 & 0x80) {
            rec->state = 2;
        }
        rec->anim_id = 0;
        rec->f32C = 0x1E;
        rec->f330 = 0;
        rec->f03 = (rec->f03 & 0x7F);
        /* fallthrough */
    case 1:
        remaining = group->f04 - 1;
        group->f04 = remaining;
        if ((s16)remaining < 0) {
            group->f00 |= 1;
            return;
        }
        return;
    case 2:
        rec->f328 |= 0x20;
        if (rec->f03 & 0x20) {
            test_result = Sce_flag_test((u32)(u16)rec->f362);
            goto block_15;
        }
        if ((u32)rec->f80 > 0x31FFFFU) {
            test_result = rec->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (test_result != 0) {
                goto block_16;
            }
        } else {
block_16:
            rec->f09 = 3;
            ((StgStateHw *)rec)->state_f0B = 0;
        }
        break;
    }
}

/* Mode 1 of the hopping +0x328 actor (entry 1 of its f09 table st1a St1a_actor_mode_handlers): turns to face the player. State 0 sets the turn limit
 * f66 = |Bearing_step_yaw(pos, player, f56, 0x800)| >> 3 (an eighth of the angle to the player) and the counter +0x32C = 8; each
 * frame then turns f56 toward the player by at most f66 (the step kept at +0x36C) and counts down, setting group flag 1
 * ("mode done") once the counter is below 0. Wander walk and the approach send here after a wall or a height step. */
void Stg_actor_turn_to_player(StgRec *rec) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 step;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        rec->f66 = (u32)(Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800) < 0 ? -Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)
                                                                                      : Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x800)) >> 3;
        grp->f04 = 8;
        grp->f08 = 0;
    case 1:
        grp->f04 -= 1;
        if ((s16)(u16)grp->f04 < 0) {
            grp->f00 |= 1;
        }
        step = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, rec->f66);
        grp->f44 = step;
        rec->f56 = (rec->f56 + step) & 0xFFF;
        break;
    }
}

/* Turns and moves the record, queries collision and ground height,
 * and restores the previous pose on a large height change. Collision or
 * group flags select the next handler; the actor identity is unknown. */
void Stg_actor_wander_walk(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 height;
    s32 y;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
    case 1:
        if (rec->fA6 == 1) {
            Sound_queue_command_at(0xB0, &rec->pos);
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(group + 0x48) = Contact_move_actor((u8 *)rec); /* PS1-layout */
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(s32 *)(group + 0x48) & 0xF00) { /* PS1-layout; the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(u16 *)group & 0x10) {
            *(u16 *)group |= 1;
        }
        break;
    }
}
