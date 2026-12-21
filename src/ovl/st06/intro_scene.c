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

/* Entry 0 of St06_city_hall_intro_phases, the set-up of the City Hall intro (entries 1 and 2 are St06_step_intro_cues_until_skip and
 * Stg_finish_city_hall_intro): places the player, queues CD id 0xB000A, waits for Cd_is_reading, then f04 += 1.
 * Switch on f05, then always Camera_step_scene_script() and Scene_step_script_record(). Case 0: Camera_init_scene_motion(0, 0,
 * 0), sets D_800BC7F0 and fA4 to addresses of St06_city_hall_intro_camera_commands and St06_city_hall_intro_scene_cues, clears the word at +0xC
 * and state, f05 += 1 and falls into 1. Case 1: when Actor_end_check(player) is nonzero, sets
 * player kind = 3, f09 = 1, saved position (0, -1, -0x2580), saved rot.y = 0x800, f448 = 0x30,
 * D_800C0F96[0] = 0, fBD |= 0x10, the saved fix from the saved position << 16, calls
 * Scene_spawn_record(&St06_city_hall_intro_spawn_record), f05 += 1. Case 2: player f09 += 1, f05 += 1. Case 3: D_800AD146 =
 * 0x6E, player fBD |= 0x20, Cd_enqueue_4_id(0xB000A), f05 += 1. Case 4: when Cd_is_reading() is
 * nonzero: Scene_reset_script_counters(), D_800BC7F0 and fA4 to St06_city_hall_intro_after_load_camera_commands and St06_city_hall_intro_after_load_scene_cues, f05 = 0, f04 += 1. */
void St06_setup_city_hall_intro(StgRec *r) {
    PL_WORK *pl;

    pl = (PL_WORK *)Player_work;
    switch (r->f05) {
    case 0:
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(&St06_city_hall_intro_camera_commands);
        ((StgHdlRec *)r)->script_record = PS1_A(&St06_city_hall_intro_scene_cues);
        STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
        r->state = 0;
        r->f05 += 1;
        /* fall through */
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.y = -1;
            pl->savedPos.z = -0x2580;
            pl->savedRot.y = 0x800;
            pl->savedPos.x = 0;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            D_800C0F96[0] = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
            Scene_spawn_record((u8 *)&St06_city_hall_intro_spawn_record);
            r->f05 += 1;
        }
        break;
    case 2:
        pl->f09 += 1;
        r->f05 += 1;
        break;
    case 3:
        D_800AD146 = 0x6E;
        pl->fBD |= 0x20;
        Cd_enqueue_4_id(0xB000A);
        r->f05 += 1;
        break;
    case 4:
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(&St06_city_hall_intro_after_load_camera_commands);
            ((StgHdlRec *)r)->script_record = PS1_A(&St06_city_hall_intro_after_load_scene_cues);
            r->f05 = 0;
            r->f04 += 1;
        }
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* If r->f08 (+0x08) is not 0xFF: when Scene_check_skip_request() is non-zero sets state (+0x0A) = 1, f05 = 0 and steps f04 (+0x04);
 * then calls the handler whose address is word 1 of the table at fA4 (+0xA4). If f08 is 0xFF: f05 = 1 and f04 steps.
 * Always ends with Scene_step_script_record(). */
void St06_step_intro_cues_until_skip(StgRec *r) {
    if (r->f08 != 0xFF) {
        if (Scene_check_skip_request() != 0) {
            r->state = 1;
            r->f05 = 0;
            r->f04 += 1;
        }
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])((StgHdlRec *)r);
    } else {
        r->f05 = 1;
        r->f04 += 1;
    }
    Scene_step_script_record();
}

/* Restores the player's saved pose, then queues a CD request and dialogue 0xB.
 * Releases the controller once the message and audio handoff finish. */
void Stg_finish_city_hall_intro(StgRec *scene) {
    switch (scene->f05) {
    case 0:
        Fog_first_setup();
        ((PL_WORK *)Player_work)->kind = 3;
        ((PL_WORK *)Player_work)->f09 = 1;
        ((PL_WORK *)Player_work)->savedPos.x = -0x72D;
        ((PL_WORK *)Player_work)->savedPos.y = -0x301;
        ((PL_WORK *)Player_work)->savedPos.z = 0x9D;
        ((PL_WORK *)Player_work)->savedFix.x = 0xF8D30000;
        ((PL_WORK *)Player_work)->savedFix.y = 0xFCFF0000;
        ((PL_WORK *)Player_work)->savedFix.z = 0x9D0000;
        ((PL_WORK *)Player_work)->savedRot.x = 0;
        ((PL_WORK *)Player_work)->savedRot.y = 0xA08;
        ((PL_WORK *)Player_work)->savedRot.z = 0;
        ((PL_WORK *)Player_work)->f448 = 0;
        ((PL_WORK *)Player_work)->fBD |= 0x10;
        scene->f05 += 1;
        return;
    case 1:
        Cd_enqueue_2(0, 1, 0);
        Pool_defer_class20_free(PS1_P(u8, scene->f24));
        Actor_work_clear(Player_work);
        if (scene->state != 0) {
            D_800A395C = 1;
            Camera_reset_to_player();
        }
        scene->f05 += 1;
        return;
    case 2:
        if (D_80098788 == 0) {
            Moji_start_stage_message(0, 0xB);
            scene->f05 += 1;
        }
        return;
    default:
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Sound_queue_command(9, 0, 0);
            scene->f05 += 1;
        }
        break;
    case 4:
        scene->f00 = 0;
        break;
    }
}

/* Calls Camera_step_scene_script(); h is unused. */
void St06_step_scene_camera_script_2878(StgHdlRec *h) {
    Camera_step_scene_script();
}

/* Calls Camera_step_scene_script(); h is unused. */
void St06_step_scene_camera_script_2898(StgHdlRec *h) {
    Camera_step_scene_script();
}

/* Sets D_800C0F96[0] to 0, or to Player_work_btn_forward once h->f10 (+0x10) is 0x131 or more; then calls Camera_step_scene_script(). */
void St06_step_camera_feed_input_from_131(StgHdlRec *h) {
    D_800C0F96[0] = 0;
    if (((StgRec *)h)->f10 >= 0x131) {
        D_800C0F96[0] = Player_work_btn_forward;
    }
    Camera_step_scene_script();
}

/* Places the player on frame zero and starts the actor on frame one.
 * Mirrors held buttons through frame 0x77, with pressed edges
 * included on frames 0x69 through 0x75. */
void Stg_step_intro_player_input(StgHdlRec *hdr) {
    PL_WORK *player;
    StgRec *scene;
    u16 keys; /* narrow: a u32 or s32 local changes 1 line (the OR takes the other operand order) */

    player = (PL_WORK *)Player_work;
    scene = (StgRec *)hdr;
    if (scene->f10 == 0) {
        player->savedPos.x = -0x804;
        player->savedPos.y = -1;
        player->savedPos.z = -0xE20;
        player->savedFix.x = (s32)((u32)player->savedPos.x << 0x10);
        player->savedFix.y = (s32)((u32)player->savedPos.y << 0x10);
        player->savedFix.z = (s32)((u32)player->savedPos.z << 0x10);
        player->savedRot.x = 0;
        player->savedRot.y = 0x800;
        player->savedRot.z = 0;
        player->fBD |= 0x10;
    } else if (scene->f10 == 1) {
        D_800A395C = 1;
        Camera_reset_to_player();
    }
    D_800C0F96[0] = 0;
    if (scene->f10 < 0x78) {
        keys = player->btn_forward; /* read once: re-reading player->btn_forward for the OR changes 6 lines and grows the function from 300 to 304 bytes */
        D_800C0F96[0] = keys;
        if ((u32)(scene->f10 - 0x69) < 0xD) {
            D_800C0F96[0] = keys | player->btn_turn_right;
        }
    }
}

/* Calls the function St06_city_hall_scene_phases[r->f04] (f04 at +0x04) with r. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *rec) {
    PS1_FN(StgFn, St06_city_hall_scene_phases[rec->f04])(rec);
}

/* Wait until the player ends the preceding action, then choose the
 * City Hall script branch from flags 0x622–0x626. Flag 0x626 sends
 * the scene straight to step 4. */
void St06_select_city_hall_scene_branch(StgRec *scene) {
    if (Actor_end_check(Player_work) != 0) {
        if (Sce_flag_test(0x626U) != 0) {
            scene->f0B = 4;
            scene->f04 = 4;
        } else {
            if ((Sce_flag_test(0x622U) != 0) && (Sce_flag_test(0x62AU) == 0)) {
                Sce_flag_set(0x62AU);
                scene->f0B = 0;
            } else {
                if (Sce_flag_test(0x623U) != 0) {
                    scene->f0B = 1;
                }
                if (Sce_flag_test(0x624U) != 0) {
                    scene->f0B = 2;
                }
                if (Sce_flag_test(0x625U) != 0) {
                    scene->f0B = 3;
                }
            }
            scene->f04 = 1;
        }
        scene->f05 = 0;
    }
}

extern u32 St06_variant_scene_camera_commands[];
extern u32 St06_variant_scene_cues[];
extern u32 St06_variant_scene_cd_chunks[];

/* Step 0 queues the CD chunk St06_variant_scene_cd_chunks[f0B] (0x000B0004..7); step 1 waits for the drive, then installs the
 * variant's script (D_800BC7F0 = St06_variant_scene_camera_commands[f0B]) and handler table (fA4 = St06_variant_scene_cues[f0B]), clears f0C..f0F and
 * the state byte, puts the player in kind 3, and advances f04. */
void St06_step_load_variant_scene_script(StgRec *r) {
    PL_WORK *pl;

    pl = (PL_WORK *)Player_work;
    switch (r->f05) {
    case 0:
        Cd_enqueue_4_id(St06_variant_scene_cd_chunks[r->f0B]);
        r->f05 += 1;
        break;
    case 1:
        if (Cd_is_reading() != 0) {
            Camera_init_scene_motion(0, 0, 0);
            D_800BC7F0 = St06_variant_scene_camera_commands[r->f0B];
            ((StgHdlRec *)r)->script_record = St06_variant_scene_cues[r->f0B];
            STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
            pl->kind = 3;
            pl->f09 = 0;
            pl->f00 &= ~2;
            r->state = 0;
            Camera_step_scene_script();
            Scene_step_script_record();
            r->f05 = 0;
            r->f04 += 1;
        }
        break;
    }
}

/* When Scene_check_skip_request() is non-zero sets mask 0x01 of state (+0x0A). When f08 (+0x08) is 0xFF, or state has mask 0x01 set and mask
 * 0x80 clear: f05 = 0 and f04 steps. Always calls Camera_step_scene_script() and Scene_step_script_record(). */
void St06_step_skippable_cutscene(StgRec *r) {
    if (Scene_check_skip_request() != 0) {
        r->state |= 1;
    }
    if ((r->f08 == 0xFF) || (((r->state & 1) != 0) && !(r->state & 0x80))) { /* formlint: reread `r->state` x2 cached in a new local of the field's own type would give 9 differing lines, 140 -> 128 B */
        r->f05 = 0;
        r->f04 += 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* End the initial City Hall script after its branch plays.
 * Reset the disc mode, restore the player, clear flag 0x621
 * and retire the controller. */
void St06_finish_city_hall_initial_scene(StgRec *scene) {
    Cd_enqueue_2(0, 1, 0);
    Fog_first_setup();
    Actor_work_clear(Player_work);
    D_800A395C = 1;
    Camera_reset_to_player();
    Sce_flag_clear(0x621);
    scene->f00 = 0;
}

void Stage_queue_sound_entry(s16 a, s32 b, s32 c);
extern u8 St06_city_hall_scene_spawn_record[];

/* Set up the branch selected for the City Hall scene.
 * Select its camera and callback table, set the saved player pose,
 * start the scene effect and sound, and advance to the next phase. */
void St06_setup_city_hall_scene_script(StgRec *scene) {
    PL_WORK *player;

    player = (PL_WORK *)Player_work;
    Pool_apply_flags(0x1A, 0x80);
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = St06_variant_scene_camera_commands[scene->f0B]; /* f0B is read again for the next table, not cached: a local changes 23 lines and shrinks the function from 356 to 344 bytes */
    ((StgHdlRec *)scene)->script_record = St06_variant_scene_cues[scene->f0B]; /* before the f0C clear: the other order moves this store after the player stores */
    STG_SET_BYTE_QUAD(scene->f0C, scene->f0D, scene->f0E, scene->f0F, 0, 0, 0, 0);
    player->kind = 3;
    player->f09 = 1;
    player->savedPos.x = 0x200;
    player->savedPos.y = -1;
    player->savedFix.x = 0x02000000;
    player->savedFix.y = -0x10000;
    player->savedPos.z = 0;
    player->savedFix.z = 0;
    player->savedRot.x = 0;
    player->savedRot.y = 0x800;
    player->savedRot.z = 0;
    player->f448 = 0;
    player->f00 &= ~2;
    player->fBD |= 0x10;
    Scene_spawn_record(St06_city_hall_scene_spawn_record);
    scene->state = 0x80;
    Stage_queue_sound_entry(0x60, 0, 1);
    scene->f05 = 0;
    scene->f04 += 1;
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* When Scene_check_skip_request() is non-zero sets mask 0x01 of state (+0x0A). If f08 (+0x08) is 0xFF: f05 = 0 and f04 steps. Otherwise
 * calls the handler at word 1 of the table at fA4 (+0xA4) and, when state has mask 0x01 set and mask 0x80 clear, f05 = 0 and
 * f04 steps. Ends with Camera_step_scene_script() and Scene_step_script_record(). */
void St06_step_city_hall_scene_script(StgRec *r) {
    if (Scene_check_skip_request() != 0) {
        r->state |= 1;
    }
    if (r->f08 == 0xFF) {
        r->f05 = 0;
        r->f04 += 1;
    } else {
        u8 state; /* the state byte, read once after the handler (formlint: as s32 or u32, 6 differing lines, size 164 -> 156 B) */

        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])((StgHdlRec *)r);
        state = r->state;
        if ((state & 1) != 0 && (state & 0x80) == 0) {
            r->f05 = 0;
            r->f04 += 1;
        }
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* Finish the City Hall scene after its branch steps. Reset the CD
 * mode, restore the player and camera, then clear flag 0x621 and
 * release the actor linked through f24. */
void St06_finish_city_hall_scene(StgRec *scene) {
    StgRec *actor;

    actor = PS1_P(StgRec, scene->f24);
    Cd_enqueue_2(0, 1, 0);
    Fog_first_setup();
    D_800A395C = 1;
    if (scene->state & 1) {
        ((PL_WORK *)Player_work)->f00 |= 2;
        actor->pos.x = 0x200;
        actor->pos.y = -0x4B0;
        actor->pos.z = 0x800;
        actor->f56 = 0;
        actor->f1C = (s32)((u32)actor->pos.x << 0x10);
        actor->f20 = (s32)((u32)actor->pos.y << 0x10);
        actor->f24 = (s32)((u32)actor->pos.z << 0x10);
        Camera_reset_to_player();
    } else {
        Camera_reset_behind_player();
    }
    Actor_work_clear(Player_work);
    Sce_flag_clear(0x621U);
    St06_spawn_class_0D_at_actor(actor);
    Pool_defer_class40_free((u8 *)actor);
    scene->f00 = 0;
}

s32 Cd_is_busy(void);

/* City Hall script cue St06_variant_4_scene_cues[0]. Plays sound 0xA, queues CD
 * request 0x20000013 from frame 0x65 once the drive is idle, then
 * advances the script when the request is ready. */
void St06_step_city_hall_scene_cd_cue(StgRec *scene) {
    switch (scene->f06) {
    case 0:
        if (D_80098788 == 0) {
            Sound_queue_command(0xA, 0, 0);
            scene->f06 += 1;
        }
        break;
    case 1:
        if (Cd_is_busy() == 0 && scene->f10 >= 0x65) {
            Cd_enqueue_4_id(0x20000013U);
            scene->f06 += 1;
        }
        break;
    case 2:
        if (Cd_is_reading() != 0) {
            scene->f06 = 0;
            Scene_advance_script_record();
        }
        break;
    }
}

/* Clears mask 0x80 of state (+0x0A) when f10 (+0x10) is 2. */
void St06_enable_scene_skip_at_frame_2(StgRec *r) {
    if (r->f10 == 2) {
        r->state = r->state & 0x7F;
    }
}

/* When f10 (+0x10) is 0, puts the record at f24 (+0x24) at position (-0x6E0, -0x640, 0x20D0) with rot.y = 0xF80 and the
 * 16.16 copies of the position. */
void St06_place_cue_actor_at_start(StgRec *r) {
    StgMove *c;

    if (r->f10 == 0) {
        c = PS1_P(StgMove, r->f24);
        c->pos.x = -0x6E0;
        c->pos.y = -0x640;
        c->pos.z = 0x20D0;
        c->rot.y = 0xF80;
        c->fix.x = (s32)((u32)c->pos.x << 16);
        c->fix.y = (s32)((u32)c->pos.y << 16);
        c->fix.z = (s32)((u32)c->pos.z << 16);
    }
}

/* When f10 (+0x10) is 0, sets mask 0x02 of Player_work f00 and puts the record at f24 (+0x24) at position (0x200, -0x708,
 * 0x800) with rot.y = 0 and the 16.16 copies of the position. */
void St06_place_city_hall_linked_actor(StgRec *r) {
    StgMove *c;

    if (r->f10 == 0) {
        ((PL_WORK *)Player_work)->f00 |= 2;
        c = PS1_P(StgMove, r->f24);
        c->pos.x = 0x200;
        c->pos.y = -0x708;
        c->pos.z = 0x800;
        c->rot.y = 0;
        c->fix.x = (s32)((u32)c->pos.x << 16);
        c->fix.y = (s32)((u32)c->pos.y << 16);
        c->fix.z = (s32)((u32)c->pos.z << 16);
    }
}

/* The city hall actor cue table selects this empty callback.
 * St06_intro_scene_cues word 1. */
void St06_step_city_hall_actor_cue_00_idle(StgHdlRec *unused) {}

/* Sets f08 (+0x08) of the record at f24 (+0x24) to 2 when f10 (+0x10) is 0, and to 1 when f10 is 0x59. */
void St06_step_city_hall_actor_mode_2_then_1(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x59) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 1;
    }
}

/* Cue the two linked actors at frames 0xF, 0x1E and 0x37.
 * At frame 0x3B, switch both actors to their next modes. */
void St06_step_city_hall_linked_actor_modes(StgHdlRec *scene) {
    if (((StgRec *)scene)->f10 == 0xF) {
        PS1_P(StgRec, ((StgRec *)scene)->f2C)->f08 = 2;
    }
    if (((StgRec *)scene)->f10 == 0x1E) {
        PS1_P(StgRec, ((StgRec *)scene)->f28)->f08 = 5;
    }
    if (((StgRec *)scene)->f10 == 0x37) {
        PS1_P(StgRec, ((StgRec *)scene)->f28)->f08 = 3;
    }
    if (((StgRec *)scene)->f10 == 0x3B) {
        PS1_P(StgRec, ((StgRec *)scene)->f2C)->f08 = 1;
        PS1_P(StgRec, ((StgRec *)scene)->f28)->f08 = 4;
    }
}

/* Cue the linked City Hall actors when the scene begins, request screen fade
 * 0xA at frame 0x3B and cue the first actor again at frame 0x59. */
void St06_step_city_hall_actor_cues(StgHdlRec *scene) {
    if (((StgRec *)scene)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)scene)->f24)->f08 = 4;
        PS1_P(StgRec, ((StgRec *)scene)->f28)->f08 = 2;
    }
    if (((StgRec *)scene)->f10 == 0x3B) {
        Fade_start_task(0xA);
    }
    if (((StgRec *)scene)->f10 == 0x59) {
        PS1_P(StgRec, ((StgRec *)scene)->f24)->f08 = 1;
    }
}

/* Empty: the body does nothing. */
void func_80103384(void) {}

/* Camera_init_scene_motion(0, 0, 0), D_800BC7F0 = St06_intro_camera_commands, fA4 (+0xA4) = St06_intro_scene_cues, clears f0B, state (+0x0A) and the word at
 * +0x0C (f0C..f0F), then Pool_apply_flags(0x56, 0x80). */
void St06_setup_intro_scene_cues(StgRec *r) {
    Camera_init_scene_motion(0, 0, 0);
    D_800BC7F0 = PS1_A(St06_intro_camera_commands);
    ((StgHdlRec *)r)->script_record = PS1_A(St06_intro_scene_cues);
    r->f0B = 0;
    r->state = 0;
    STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
    r->state = 0;
    Pool_apply_flags(0x56, 0x80);
}

/* When f08 (+0x08) is not 0xFF, calls the handler at word 1 of the table at fA4 (+0xA4) with h. */
void Stg_run_row_handler(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}
