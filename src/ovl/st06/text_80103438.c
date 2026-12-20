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
extern u8 St06_intro_spawn_records[];
extern u8 St06_intro_delayed_spawn_record[];
void Hud_rows_clear(void);

/* Steps the intro by rec->f04, setting up the player, running scene cues and requesting stage 6, entry 5.
 * State 6 advances the player step (+0x09), masks the flags (+0x00) and clears +0x76 (unknown).
 * PLW_U8 keeps these accesses relative to +0x09. A PL_WORK pointer changes the generated addressing
 * (docs/hard/hard-m7-hardhand5.md, S5). */
void St06_step_intro(StgRec *rec) {
    PL_WORK *player = (PL_WORK *)Player_work;
    switch (rec->f04) {
    case 0:
        St06_setup_intro_scene_cues(rec);
        rec->f04++;
        break;
    case 1:
        if (Actor_end_check((u8 *)player)) {
            ((PL_WORK *)Player_work)->kind = 3;
            ((PL_WORK *)Player_work)->f09 = 0;
            player->f448 = 0;
            Scene_spawn_record(St06_intro_spawn_records);
            Scene_spawn_record(PS1_P(u8, PS1_A(St06_intro_spawn_records) + 0x28));
            Cd_enqueue_4_id(0x2000000B);
            rec->f04++;
        }
        break;
    case 2:
        if (Cd_is_reading()) {
            rec->state |= 1;
            Hud_rows_clear();
            ((StgHdlRec *)rec)->countdown = 0;
            rec->f04++;
        }
        break;
    case 3: /* The row handler word at +0x0C counts up to 32 here. */
        ((StgHdlRec *)rec)->countdown += 1u;
        if (((StgHdlRec *)rec)->countdown == 0x20) {
            rec->f04++;
            ((PL_WORK *)Player_work)->f00 ^= 2;
            Scene_spawn_record(St06_intro_delayed_spawn_record);
        }
        break;
    case 4:
        if (((StgHdlRec *)rec)->first_selector == 0xFF) {
            rec->f04++;
        } else if (Scene_check_skip_request() && rec->state == 1 && !Fade_timer && !D_80098788) {
            Fade_start_task(10);
            rec->f04++;
        } else {
            Stg_run_row_handler((StgHdlRec *)rec);
            Camera_step_scene_script();
            Scene_step_script_record();
        }
        break;
    case 5:
        if (!Fade_timer && !D_80098788) {
            D_800A395C = 1;
            Camera_reset_to_player();
            rec->f04++;
            if (!Sce_flag_test(0x629)) Scene_add_fade_step(0x12);
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            Cd_enqueue_2(0, 1, 0);
            PLW_U8(0x09)++; /* f09: player step */
            Camera_reset_to_player();
            Pool_apply_flags(0x56, 0x80);
            D_800C356C = -1;
            Stage_request_stage = 6;
            Stage_request_entry = 5;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            PLW_U8(0x00) &= 0xFC; /* f00: player flags */
            PLW_U8(0x76) = 0; /* f76: unknown */
            rec->f00 = 0;
        }
        break;
    }
}

/* Runs the handler of a stage record: calls the function that the table St06_dispatch_f04_c_handlers holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void Stg_dispatch_f04_c(StgRec *obj) {
    PS1_FN(StgFn, St06_dispatch_f04_c_handlers[obj->f04])(obj);
}

void Cd_enqueue_6(s32);
s32 Cd_is_busy(void);
extern u8 St06_cd_load_scene_spawn_record[];
extern u8 St06_cd_load_scene_camera_commands[];
extern u8 St06_cd_load_scene_after_load_camera_commands[];
extern u8 St06_cd_load_scene_cues[];
extern u8 St06_cd_load_scene_after_load_cues[];
extern u8 St06_cd_load_scene_layer0_init[6]; /* byte, halfword at +2, halfword at +4 */

/* Four-step sequence on f05: step 0 initialises (Camera_init_scene_motion, Scene_spawn_record, the St06_cd_load_scene_camera_commands/St06_cd_load_scene_cues tables, St06_cd_load_scene_layer0_init copied
 * to D_800BBA90/D_800BBAB0/D_800BBAB2); steps 1 and 2 queue CD requests (Cd_enqueue_6, then Cd_enqueue_4_id once Cd_is_busy and
 * Fade_timer are 0); step 3 waits for Cd_is_reading, switches to the St06_cd_load_scene_after_load_camera_commands/St06_cd_load_scene_after_load_cues tables and advances f04. Each call also
 * sets state mask 0x01 when Scene_check_skip_request is not 0 and calls Camera_step_scene_script and Scene_step_script_record. */
void St06_setup_scene_with_cd_loads(StgRec *r) {
    StgHdlRec *h = (StgHdlRec *)r;
    u8 next; /* u8 as in the original: a u32/s32 local differs in 5 lines */

    switch (r->f05) {
    case 0:
        Camera_init_scene_motion(0, 0, 0);
        r->state = 0x80;
        STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
        D_800BC7F0 = PS1_A(St06_cd_load_scene_camera_commands);
        h->script_record = PS1_A(St06_cd_load_scene_cues);
        Scene_spawn_record(St06_cd_load_scene_spawn_record);
        D_800BBA90[0] = St06_cd_load_scene_layer0_init[0];
        *(u16 *)D_800BBAB0 = *(u16 *)(St06_cd_load_scene_layer0_init + 2);
        *(u16 *)D_800BBAB2 = *(u16 *)(St06_cd_load_scene_layer0_init + 4);
        r->f05 = r->f05 + 1;
        break;
    case 1:
        Fade_start_task(3);
        Cd_enqueue_6(0x62);
        r->f05 = r->f05 + 1;
        break;
    case 2:
        if (Fade_timer == 0 && Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20000007);
            r->f05 = r->f05 + 1;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St06_cd_load_scene_after_load_camera_commands);
            next = r->f04 + 1; /* read before the fA4 store, as the original does; the plain increment after the stores loads f04 later (3 lines differ) */
            h->script_record = PS1_A(St06_cd_load_scene_after_load_cues);
            r->f05 = 0;
            r->state = r->state & 1;
            r->f04 = next;
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        r->state = r->state | 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* If f08 (+0x08) is 0xFF: Fade_start_task(0x14), f05 = 0 and f04 (+0x04) steps. Otherwise calls the handler at word 1 of the
 * table at fA4 (+0xA4); when Scene_check_skip_request() is non-zero or state (+0x0A) is 1, Fade_start_task(8), f05 = 0 and f04 steps.
 * Ends with Camera_step_scene_script() and Scene_step_script_record(). */
void Stg_run_scene_script(StgRec *r) {
    u32 code;

    if (r->f08 == 0xFF) {
        code = 0x14;
    } else {
        PS1_FN(StgHdlFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])((StgHdlRec *)r);
        if (Scene_check_skip_request() == 0 && r->state != 1) {
            goto skip_reset;
        }
        code = 8;
    }
    Fade_start_task(code);
    r->f05 = 0;
    r->f04 = r->f04 + 1;
skip_reset:
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* While Fade_timer is zero, switches on f05 (+0x05). Step 0: Cd_enqueue_2(0, 1, 0), Pool_apply_flags(0x7E, 0x80),
 * Fog_first_setup(), D_800A395C = 1, Camera_reset_to_player(), St06_set_stage_6_entry_request(2), D_800C356C = 2 and f05 += 1. Step 1: ORs 3 into
 * D_800BBA90[0] and sets f00 = 0. Regardless of Fade_timer, when state (+0x0A) is non-zero calls Camera_step_scene_script()
 * and Scene_step_script_record(). */
void St06_finish_cd_scene(StgRec *r) {
    u32 step;

    if (Fade_timer == 0) {
        step = r->f05;
        switch (step) {
        case 0:
            Cd_enqueue_2(0, 1, 0);
            Pool_apply_flags(0x7E, 0x80);
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            St06_set_stage_6_entry_request(2);
            D_800C356C = 2;
            r->f05 = r->f05 + 1;
            break;
        case 1:
            D_800BBA90[0] |= 3;
            r->f00 = 0;
            break;
        }
    }
    if (r->state != 0) {
        Camera_step_scene_script();
        Scene_step_script_record();
    }
}

/* The scene actor mode cue table selects this empty callback.
 * St06_cd_load_scene_after_load_cues word 1. */
void St06_step_scene_actor_mode_cue_00_idle(StgHdlRec *unused) {}

/* At tick zero release the f24 actor and spawn the St06_actor_mode_1_spawn_record record.
 * On the next tick start mode 1 on the f28 actor. */
void St06_start_scene_actor_mode_1(StgHdlRec *handler) {
    StgRec *actor;

    if (((StgRec *)handler)->f10 == 0) {
        D_800BBA90[0] = 0;
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)handler)->f24));
        Scene_spawn_record(St06_actor_mode_1_spawn_record);
        St06_set_stage_6_entry_request(3);
    }
    if (((StgRec *)handler)->f10 == 1) {
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f09 = 1;
        actor->state = 0;
    }
}

/* Advance the linked actor through modes 2, 3 and 4 at the scheduled frames. */
void St06_step_scene_actor_modes_2_to_4(StgHdlRec *handler) {
    StgRec *actor;

    if (((StgRec *)handler)->f10 == 0) {
        ((StgRec *)handler)->f05 = 0;
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f09 = 2;
        actor->state = 0;
    }
    if (((StgRec *)handler)->f10 == 0x32) {
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f0D = 0;
    }
    if (((StgRec *)handler)->f10 == 0x78) {
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f09 = 3;
        actor->state = 0;
        actor->f0D = 0;
    }
    if (((StgRec *)handler)->f10 == 0x1C2) {
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f09 = 4;
        actor->state = 0;
        actor->f0D = 0;
    }
}

/* Timed script on f10 (+0x10), acting on the record at f28 (+0x28): 0x00: f09 = 5, state (+0x0A) = 0; 0x1E: f0D = 0. */
void St06_step_scene_actor_mode_5_cue(StgHdlRec *h) {
    StgRec *rec28;

    if (((StgRec *)h)->f10 == 0) {
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f09 = 5;
        rec28->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f0D = 0;
    }
}

/* The scene actor mode cue table selects this empty callback.
 * St06_cd_load_scene_after_load_cues word 9. */
void St06_step_scene_actor_mode_cue_03_group_01_idle(StgHdlRec *unused) {}

/* Timed script on f10 (+0x10), acting on the record at f28 (+0x28): 0x00: f09 = 6, state = 0, f0D = 0; 0x1E: f09 = 7,
 * state = 0, f0D = 0. */
void St06_step_scene_actor_modes_6_and_7(StgHdlRec *h) {
    StgRec *rec28;

    if (((StgRec *)h)->f10 == 0) {
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f09 = 6;
        rec28->state = 0;
        rec28->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f09 = 7;
        rec28->state = 0;
        rec28->f0D = 0;
    }
}

/* At f10 (+0x10) == 0: Scene_spawn_record(St06_entries_1_to_4_spawn_record); sets f09 = 8 and state = 0 on the record at f28 (+0x28); then for the
 * four 0x38-byte entries 1..4 of D_800BBA90 copies a byte and two halfwords (at +0x20 and +0x22, from D_800BBAB0 and
 * D_800BBAB2) from the 6-byte table St06_entries_1_to_4_defaults. */
void St06_cue_spawn_and_set_entries_1_to_4(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    s32 idx;
    s32 n;
    u8 *src;
    StgRec *obj;

    if (stg->f10 == 0) {
        Scene_spawn_record(&PS1_RAM_REF(u8, St06_entries_1_to_4_spawn_record));
        n = 1;
        src = St06_entries_1_to_4_defaults;
        idx = 0x38;
        obj = PS1_P(StgRec, stg->f28);
        obj->f09 = 8;
        obj->state = 0;
        do {
            D_800BBA90[idx] = src[0];
            *(u16 *)(&PS1_RAM_REF(u8, D_800BBAB0[0]) + idx) = *(u16 *)(src + 2);
            n += 1;
            *(u16 *)(D_800BBAB2 + idx) = *(u16 *)(src + 4);
            idx += 0x38;
        } while (n < 5);
    }
}

/* Release the outgoing scene object and clear backdrop layers 1 through 4.
 * Advance the linked actor through modes 9 to 0xB at the scheduled frames. */
void St06_step_scene_actor_mode_cues(StgHdlRec *handler) {
    s32 layer;
    s32 layer_offset;
    StgRec *actor;

    if (((StgRec *)handler)->f10 == 0) {
        Pool_defer_class20_free(PS1_P(u8, ((StgRec *)handler)->f2C));
        layer = 1;
        layer_offset = 0x38;
        do {
            D_800BBA90[layer_offset] = 0;
            layer += 1;
            layer_offset += 0x38;
        } while (layer < 5);
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f09 = 9;
        actor->state = 0;
        *(u8 *)&actor->f0D = *(u8 *)&actor->f0D + 1;
    }
    if (((StgRec *)handler)->f10 == 0x6E) {
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f0D = 0;
    }
    if (((StgRec *)handler)->f10 == 0xBE) {
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f09 = 0xA;
        actor->state = 0;
        actor->f0D = 0;
    }
    if (((StgRec *)handler)->f10 == 0xFA) {
        actor = PS1_P(StgRec, ((StgRec *)handler)->f28);
        actor->f09 = 0xB;
        actor->state = 0;
        actor->f0D = 0;
    }
}

/* The scene actor mode cue table selects this empty callback.
 * St06_cd_load_scene_after_load_cues word 17. */
void St06_step_scene_actor_mode_cue_07_group_01_idle(StgHdlRec *unused) {}

/* At f10 (+0x10) == 0: on the record at f28 (+0x28) sets f09 = 0xC, state = 0, f0D = 0. */
void St06_start_scene_actor_mode_C(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    StgRec *obj;

    if (stg->f10 == 0) {
        obj = PS1_P(StgRec, stg->f28);
        obj->f09 = 0xC;
        obj->state = 0;
        obj->f0D = 0;
    }
}

/* At f10 (+0x10) == 0: on the record at f28 (+0x28) sets f09 = 0xD, state = 0, f0D = 0. */
void St06_start_scene_actor_mode_D(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    StgRec *obj;

    if (stg->f10 == 0) {
        obj = PS1_P(StgRec, stg->f28);
        obj->f09 = 0xD;
        obj->state = 0;
        obj->f0D = 0;
    }
}

/* Timed script on f10 (+0x10): at 0x00, 0x168, 0x190 and 0x1E0 sets f09 of the record at f28 (+0x28) to 0xE, 0xF, 0x10
 * and 0x11 and clears its state and f0D. */
void St06_step_scene_actor_modes_E_to_11(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    s32 mode;
    StgRec *obj;

    switch (stg->f10) {
    case 0x0:
        obj = PS1_P(StgRec, stg->f28); /* formlint: reread `stg->f28` x4 cached in a new local of the field's own type would give 7 differing lines, 132 -> 128 B */
        mode = 0xE;
        break;
    case 0x168:
        obj = PS1_P(StgRec, stg->f28);
        mode = 0xF;
        break;
    case 0x190:
        obj = PS1_P(StgRec, stg->f28);
        mode = 0x10;
        break;
    case 0x1E0:
        obj = PS1_P(StgRec, stg->f28);
        mode = 0x11;
        break;
    default:
        return;
    }
    obj->f09 = mode;
    obj->state = 0;
    obj->f0D = 0;
}

/* At f10 (+0x10) == 0x50: on the record at f28 (+0x28) sets f09 = 0x12, state = 0, f0D = 0. */
void St06_start_scene_actor_mode_12_at_50(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    StgRec *obj;

    if (stg->f10 == 0x50) {
        obj = PS1_P(StgRec, stg->f28);
        obj->f09 = 0x12;
        obj->state = 0;
        obj->f0D = 0;
    }
}

/* Resets the D_800C356x block: D_800C356C = -1, Stage_request_stage = 6, Stage_request_entry = value, D_800C3560/62/64/6A/6D = 0 and
 * D_800C3570/71 = 0xFF. */
void St06_set_stage_6_entry_request(s8 value) {
    D_800C356C = -1;
    Stage_request_stage = 6;
    Stage_request_entry = value;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* The message scene a cue table selects this empty callback.
 * St06_flag_629_clear_scene_cues word 1. */
void St06_step_message_scene_a_cue_00_idle(StgHdlRec *unused) {}

/* Timed script on f10 (+0x10): at 1 calls Moji_start_stage_message(0, 1) and sets D_800B55F8 = 0x35; whenever mask 0x08000000 of
 * D_80098A58 is clear calls Scene_advance_script_record(). */
void St06_cue_message_01_then_advance_script(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    if (stg->f10 == 1) {
        Moji_start_stage_message(0, 1);
        D_800B55F8 = 0x35;
    }
    if (!(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 0x1F calls Moji_start_stage_message(0, 5); at 0x29 sets D_800B55F8 = 0x2D; from 0x34 on calls
 * Scene_advance_script_record(). */
void St06_cue_message_05_then_advance_script(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        Moji_start_stage_message(0, 5);
    }
    if (((StgRec *)h)->f10 == 0x29) {
        D_800B55F8 = 0x2D;
    }
    if (((StgRec *)h)->f10 >= 0x34) {
        Scene_advance_script_record();
    }
}

/* At f10 (+0x10) == 0x1E: Scene_spawn_record(St06_cutscene_spawn_records), then on the record at f24 (+0x24) sets f03 = 0, f0E = 0, f0D = 1 and
 * f56 (+0x56) = 0x800, and calls Scene_advance_script_record(). */
void St06_cue_spawn_and_face_actor_800_a(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;

    if (r->f10 == 0x1E) {
        Scene_spawn_record(St06_cutscene_spawn_records);
        PS1_P(StgRec, r->f24)->f03 = 0; /* r->f24 is reloaded for each store, as the asm does: one cached local changes 11 lines, 120 -> 100 B (formlint NEEDED) */
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        Scene_advance_script_record();
    }
}

/* Cue 0 of scene 1 in St06_flag_629_clear_scene_cues; the same 376 B code as St06_cue_walk_actor_then_place_actor_and_player_b (cue 0 of scene 0xB in St06_flag_629_set_scene_cues). */
/* Timed script on f10 (+0x10), acting on the record at f24 (+0x24). At 1: f44 = 0x140, f0E = 2, f0D = 1, f08 = 2. At 0x5B:
 * f44 = 0. From 0x5B on, once mask 0x08000000 of D_80098A58 is clear: sets the Player_work saved position to (0x329, -0x301,
 * 0x498) with its 16.16 copy, saved rot.y = 0x4F6 and f448 = 0x30; puts the f24 record at (0x2CE, -0x301, 0x4C0) with its
 * 16.16 copies, f56 = 0xCF6, f0E = 0, f0D = 1, f44 = 0; calls Scene_advance_script_record(). */
void St06_cue_walk_actor_then_place_actor_and_player_a(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    if (((StgRec *)h)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->vel_x = 0x140;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 2;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x5B) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->vel_x = 0;
    }
    if (((StgRec *)h)->f10 >= 0x5B && !(D_80098A58 & 0x08000000)) {
        pl->savedPos.x = 0x329;
        pl->savedPos.y = -0x301;
        pl->savedPos.z = 0x498;
        pl->savedFix.x = 0x03290000;
        pl->savedFix.y = 0xFCFF0000;
        pl->savedFix.z = 0x04980000;
        pl->savedRot.y = 0x4F6;
        pl->f448 = 0x30;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.x = 0x2CE;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.z = 0x4C0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f1C = 0x02CE0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f24 = 0x04C00000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 = 0xCF6;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->vel_x = 0;
        Scene_advance_script_record();
    }
}

/* Starts message 6 and readies the linked actor at the first cue.
 * After the next cue, places the player and actor once the message
 * hold clears, then advances the scene. */
void St06_step_message_06_actor_placement(StgHdlRec *ctl) {
    PL_WORK *player = (PL_WORK *)Player_work;
    if (((StgRec *)ctl)->f10 == 0x1F) {
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0D = 1;
        Moji_start_stage_message(0, 6U);
    }
    if (((StgRec *)ctl)->f10 >= 0x33 && !(D_80098A58 & 0x08000000)) {
        player->savedPos.x = 0x269;
        player->savedPos.y = -0x301;
        player->savedPos.z = 0x382;
        player->savedFix.x = 0x02690000;
        player->savedFix.y = 0xFCFF0000;
        player->savedFix.z = 0x03820000;
        player->savedRot.y = 0x800;
        player->f448 = 0xC;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->pos.x = 0x1A1;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->pos.z = 0x385;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f1C = 0x01A10000;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f24 = 0x03850000;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f56 = 0x800;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0D = 1;
        Scene_advance_script_record();
    }
}

/* Moves the player's saved position 5 units along z each frame (16.16 copy and integer copy); sets f44 of the
 * linked record on frame 1 and on frame 0x96 requests stage 6, entry 1 and resets the handler. The request stores
 * follow the order St06_step_intro and St06_set_stage_6_entry_request use (St06_set_city_hall_entry_request orders them differently); the unsigned addition
 * keeps the wrapping position update defined. */
void Stg_advance_player_entry1(StgHdlRec *hdr) {
    PL_WORK *player = (PL_WORK *)Player_work;

    if (((StgRec *)hdr)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)hdr)->f24)->vel_x = 0x40;
    }
    player->savedFix.z = (u32)player->savedFix.z + 0x50000u;
    player->savedPos.z = player->savedFix.z >> 16; /* integer copy read back from the stored 16.16 field */
    if (((StgRec *)hdr)->f10 == 0x96) {
        D_800C356C = 1;
        Stage_request_stage = 6;
        Stage_request_entry = 1;
        D_800C356D = 0;
        D_800C3571 = 0xA;
        D_800C3570 = 0xFF;
        ((StgRec *)hdr)->f0B = 1;
        ((StgRec *)hdr)->state = 0;
        Scene_advance_script_record();
    }
}

/* The message scene a cue table selects this empty callback.
 * St06_flag_629_clear_scene_cues word 15. */
void St06_step_message_scene_a_cue_03_group_01_idle(StgHdlRec *unused) {}

/* At f10 (+0x10) == 0: sets the Player_work saved position to (-0x4E, -1, -0x51) with its 16.16 copy, saved rot.y = 0x800
 * and f448 = 0x30; calls Scene_spawn_record(St06_cutscene_spawn_records); sets up the record at f24 (+0x24) (f03 = 0,
 * position (0x51, -1, -0x51) with its 16.16 copies, f56 = 0x800, f0E = 0, f0D = 1, f44 = 0); calls Scene_spawn_record on the
 * three 0x14-byte records after St06_cutscene_spawn_records; then sets f56 and f44 on the records at f28, f2C (both 0) and f30
 * (f56 = 0x800, f44 = 0). */
void St06_start_scene_place_player_and_spawn_4_a(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (r->f10 == 0) {
        pl->savedPos.x = -0x4E;
        pl->savedPos.y = -1; /* store order kept for the match: with savedFix.x right after savedPos.x the -1/-0x51 constants load after the first store */
        pl->savedPos.z = -0x51;
        pl->savedFix.x = -0x4E0000;
        pl->savedFix.y = -0x10000;
        pl->savedFix.z = -0x510000;
        pl->savedRot.y = 0x800;
        pl->f448 = 0x30;
        Scene_spawn_record(St06_cutscene_spawn_records);
        PS1_P(StgRec, r->f24)->f03 = 0; /* r->f24 is reloaded for each store, as the asm does: one cached local changes 38 lines, 432 -> 364 B (formlint NEEDED) */
        PS1_P(StgRec, r->f24)->pos.x = 0x51;
        PS1_P(StgRec, r->f24)->pos.y = -1;
        PS1_P(StgRec, r->f24)->pos.z = -0x51;
        PS1_P(StgRec, r->f24)->f1C = 0x510000;
        PS1_P(StgRec, r->f24)->f20 = 0xFFFF0000;
        PS1_P(StgRec, r->f24)->f24 = 0xFFAF0000;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->vel_x = 0;
        Scene_spawn_record(St06_cutscene_spawn_records + 0x14); /* PS1-layout: spawn record 1 of 0x14 bytes */
        Scene_spawn_record(St06_cutscene_spawn_records + 0x28); /* PS1-layout: spawn record 2 of 0x14 bytes */
        Scene_spawn_record(St06_cutscene_spawn_records + 0x3C); /* PS1-layout: spawn record 3 of 0x14 bytes */
        PS1_P(StgRec, r->f28)->f56 = 0; /* r->f28 reloaded too: a local changes 2 lines, 432 -> 424 B (formlint NEEDED) */
        PS1_P(StgRec, r->f28)->vel_x = 0;
        PS1_P(StgRec, r->f2C)->f56 = 0; /* likewise r->f2C: 2 lines, 432 -> 424 B (formlint NEEDED) */
        PS1_P(StgRec, r->f2C)->vel_x = 0;
        PS1_P(StgRec, r->f30)->f56 = 0x800; /* likewise r->f30: 2 lines, 432 -> 424 B (formlint NEEDED) */
        PS1_P(StgRec, r->f30)->vel_x = 0;
    }
}

/* Both message scene cue tables select this empty callback: cue 1 of scene 2 in St06_flag_629_clear_scene_cues (message scene a, word 19)
 * and cue 1 of scene 0xC in St06_flag_629_set_scene_cues (message scene b, word 23). */
void St06_step_shared_message_scene_cue_idle(StgHdlRec *unused) {}

/* Cue 2 of scene 2 in St06_flag_629_clear_scene_cues and of scene 0xC in St06_flag_629_set_scene_cues; the same function as St06_step_linked_actors_state_2_cue_b (identical asm). */
/* When the f28 (+0x28) record has f08 == 1, sets f08 = 2 on the f28, f2C and f30 records. At f10 (+0x10) == 0x3D calls
 * Scene_advance_script_record() and clears mask 0x02 in Player_work f00 and in byte 0 of the f24 record. */
void St06_step_linked_actors_state_2_cue_a(StgHdlRec *h) {
    StgRec *rec28;
    u8 *byte_ptr;
    s32 mask = ~2;

    rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
    if (rec28->f08 == 1) {
        rec28->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        Scene_advance_script_record();
        ((PL_WORK *)Player_work)->f00 &= mask;
        byte_ptr = PS1_P(u8, ((StgRec *)h)->f24);
        *byte_ptr &= mask;
    }
}

/* Cue 3 of scene 2 in St06_flag_629_clear_scene_cues and of scene 0xC in St06_flag_629_set_scene_cues; the same function as St06_step_message_37_actor_cue_b (identical asm). */
/* Timed script on f10 (+0x10): at 0x1F sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls Moji_start_stage_message(0,
 * 0x37); from 0x33 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_37_actor_cue_a(StgHdlRec *h) {
    StgRec *rec28;

    if (((StgRec *)h)->f10 == 0x1F) {
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f0E = 8;
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f0D = 1;
        Moji_start_stage_message(0, 0x37);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 1 ORs 2 into byte 0 of the record at f24 (+0x24); at 0x10 sets f0E = 8 and f0D = 1
 * on that record and calls Moji_start_stage_message(0, 0x38); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls
 * Scene_advance_script_record(). */
void St06_step_message_38_actor_cue_a(StgHdlRec *h) {
    StgRec *obj;

    if (((StgRec *)h)->f10 == 1) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f00 = obj->f00 | 2;
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        Moji_start_stage_message(0, 0x38);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Set the player flag at frame 1, then cue the linked actor and open message 0x39.
 * Advance the scene after the message hold clears. */
void St06_step_message_39_actor_cue(StgHdlRec *handler) {
    if (((StgRec *)handler)->f10 == 1) {
        ((PL_WORK *)Player_work)->f00 |= 2;
    }
    if (((StgRec *)handler)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)handler)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)handler)->f2C)->f0D = 1;
        Moji_start_stage_message(0, 0x39U);
    }
    if ((((StgRec *)handler)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Cue the linked actor and open message 0x3A at frame 0x10.
 * Advance the scene after the message hold clears. */
void St06_step_message_3A_actor_cue(StgHdlRec *handler) {
    if (((StgRec *)handler)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)handler)->f28)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)handler)->f28)->f0D = 1;
        Moji_start_stage_message(0, 0x3AU);
    }
    if ((((StgRec *)handler)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Cue the linked actor and open message 0x3B at frame 0x10.
 * Advance the scene after the message hold clears. */
void St06_step_message_3B_actor_cue(StgHdlRec *handler) {
    if (((StgRec *)handler)->f10 == 0x10) {
        PS1_P(StgInitA, ((StgRec *)handler)->f2C)->first_index = 8;
        PS1_P(StgInitA, ((StgRec *)handler)->f2C)->first_previous = 1;
        Moji_start_stage_message(0, 0x3BU);
    }
    if ((((StgRec *)handler)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Cue 8 of scene 2 in St06_flag_629_clear_scene_cues and of scene 0xC in St06_flag_629_set_scene_cues; the same function as St06_step_message_3C_turn_cue_b (identical asm). */
/* Timed script on f10 (+0x10). At 0x10: Sound_queue_command(0x18C, 0, 0). At 0x1F: Sound_queue_command(0x18D, 0, 0), f0E = 8 and f0D =
 * 1 on the record at f30 (+0x30), Moji_start_stage_message(0, 0x3C), f0E = 1 and f0D = 1 on the f24 record, Player_work f448 = 0xC.
 * For f10 in 0x20..0x3E each call adds 0x40 to the Player_work saved rot.y (D_800B55F2) and subtracts 0x40 from f56 of
 * the f24 record. At 0x3F: f24 record f0E = 0, f0D = 1, Player_work f448 = 0x30. From 0x4A on, once mask 0x08000000 of
 * D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_3C_turn_cue_a(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((StgRec *)h)->f10 == 0x10) {
        Sound_queue_command(0x18C, 0, 0);
    }
    if (((StgRec *)h)->f10 == 0x1F) {
        Sound_queue_command(0x18D, 0, 0);
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        Moji_start_stage_message(0, 0x3C);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0xC;
    }
    if ((u32)(((StgRec *)h)->f10 - 0x20) < 0x1FU) {
        /* matching: kept as the Player_work alias symbol (savedRot.y, u16 view of the s16): the original holds the symbol address in a register across the add, any PL_WORK-based form (field, pointer, StgPos view) folds it into lui/%lo and changes 17 lines */
        *(u16 *)&D_800B55F2 += 0x40;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 -= 0x40;
    }
    if (((StgRec *)h)->f10 == 0x3F) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0x30;
    }
    if ((((StgRec *)h)->f10 >= 0x4A) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Cue 9 of scene 2 in St06_flag_629_clear_scene_cues and of scene 0xC in St06_flag_629_set_scene_cues; the same function as St06_step_message_3D_actor_cue_b (identical asm). */
/* Timed script on f10 (+0x10), acting on the record at f30 (+0x30): at 0x10 f0E = 1, f0D = 1, f44 = 0x3C and
 * Moji_start_stage_message(0, 0x3D); from 0x56 on f0E = 0, f0D = 1, f44 = 0; from 0x57 on, once mask 0x08000000 of D_80098A58 is clear,
 * Scene_advance_script_record(). */
void St06_step_message_3D_actor_cue_a(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->vel_x = 0x3C;
        Moji_start_stage_message(0, 0x3D);
    }
    if (((StgRec *)h)->f10 >= 0x56) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->vel_x = 0;
    }
    if ((((StgRec *)h)->f10 >= 0x57) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Cue 10 of scene 2 in St06_flag_629_clear_scene_cues and of scene 0xC in St06_flag_629_set_scene_cues; the same function as St06_step_message_3E_actor_cue_b (identical asm). */
/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls Moji_start_stage_message(0,
 * 0x3E); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_3E_actor_cue_a(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        Moji_start_stage_message(0, 0x3E);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Cue 11 of scene 2 in St06_flag_629_clear_scene_cues and of scene 0xC in St06_flag_629_set_scene_cues; the same function as St06_step_message_3F_actor_cue_b (identical asm). */
/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls Moji_start_stage_message(0,
 * 0x3F); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, clears mask 0x02 in Player_work f00 and calls
 * Scene_advance_script_record(). */
void St06_step_message_3F_actor_cue_a(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 1;
        Moji_start_stage_message(0, 0x3F);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        Scene_advance_script_record();
    }
}

/* Cue 12 of scene 2 in St06_flag_629_clear_scene_cues and of scene 0xC in St06_flag_629_set_scene_cues; the same function as St06_step_message_40_actor_cue_b (identical asm). */
/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls Moji_start_stage_message(0,
 * 0x40); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_40_actor_cue_a(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        Moji_start_stage_message(0, 0x40);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* The message scene b cue table selects this empty callback.
 * St06_flag_629_set_scene_cues word 1. */
void St06_step_message_scene_b_cue_00_group_0A_idle(StgHdlRec *unused) {}

/* At f10 (+0x10) == 1 sets D_800B55F8 = 0x82 and calls Moji_start_stage_message(0, 2); whenever mask 0x08000000 of D_80098A58 is
 * clear calls Scene_advance_script_record(). */
void St06_cue_message_02_then_advance_script(StgHdlRec *h) {
    StgRec *stg = (StgRec *)h;
    if (stg->f10 == 1) {
        D_800B55F8 = 0x82;
        Moji_start_stage_message(0, 2);
    }
    if (!(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 0x1F calls Moji_start_stage_message(0, 7); at 0x29 sets D_800B55F8 = 0x2D; from 0x34 on calls
 * Scene_advance_script_record(). */
void St06_cue_message_07_then_advance_script(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        Moji_start_stage_message(0, 7);
    }
    if (((StgRec *)h)->f10 == 0x29) {
        D_800B55F8 = 0x2D;
    }
    if (((StgRec *)h)->f10 >= 0x34) {
        Scene_advance_script_record();
    }
}

/* At f10 (+0x10) == 0x1E: Scene_spawn_record(St06_cutscene_spawn_records), then on the record at f24 (+0x24) sets f03 = 0, f0E = 0, f0D = 1 and
 * f56 (+0x56) = 0x800, and calls Scene_advance_script_record(). */
void St06_cue_spawn_and_face_actor_800_b(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;

    if (r->f10 == 0x1E) {
        Scene_spawn_record(St06_cutscene_spawn_records);
        PS1_P(StgRec, r->f24)->f03 = 0; /* r->f24 is reloaded for each store, as the asm does: one cached local changes 11 lines, 120 -> 100 B (formlint NEEDED) */
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        Scene_advance_script_record();
    }
}

/* Cue 0 of scene 0xB in St06_flag_629_set_scene_cues; the same 376 B code as St06_cue_walk_actor_then_place_actor_and_player_a (cue 0 of scene 1 in St06_flag_629_clear_scene_cues). */
/* Timed script on f10 (+0x10), acting on the record at f24 (+0x24). At 1: f44 = 0x140, f0E = 2, f0D = 1, f08 = 2. At 0x5B:
 * f44 = 0. From 0x5B on, once mask 0x08000000 of D_80098A58 is clear: sets the Player_work saved position to (0x329, -0x301,
 * 0x498) with its 16.16 copy, saved rot.y = 0x4F6 and f448 = 0x30; puts the f24 record at (0x2CE, -0x301, 0x4C0) with its
 * 16.16 copies, f56 = 0xCF6, f0E = 0, f0D = 1, f44 = 0; calls Scene_advance_script_record(). */
void St06_cue_walk_actor_then_place_actor_and_player_b(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    if (((StgRec *)h)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->vel_x = 0x140;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 2;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x5B) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->vel_x = 0;
    }
    if (((StgRec *)h)->f10 >= 0x5B && !(D_80098A58 & 0x08000000)) {
        pl->savedPos.x = 0x329;
        pl->savedPos.y = -0x301;
        pl->savedPos.z = 0x498;
        pl->savedFix.x = 0x03290000;
        pl->savedFix.y = 0xFCFF0000;
        pl->savedFix.z = 0x04980000;
        pl->savedRot.y = 0x4F6;
        pl->f448 = 0x30;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.x = 0x2CE;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)h)->f24)->pos.z = 0x4C0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f1C = 0x02CE0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f24 = 0x04C00000;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 = 0xCF6;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->vel_x = 0;
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 0x1F sets fE = 8 and fD = 1 on the record at f24 (+0x24) and calls Moji_start_stage_message(0, 8);
 * from 0x33 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_cue_message_then_advance_script(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x1F) {
        PS1_P(StgInitA, ((StgRec *)h)->f24)->first_index = 8;
        PS1_P(StgInitA, ((StgRec *)h)->f24)->first_previous = 1;
        Moji_start_stage_message(0, 8U);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Set the player action byte and open message 9 at frame 0x1F.
 * Advance the scene once the message hold clears and the frame reaches 0x33. */
void St06_step_message_09_cue(StgHdlRec *handler) {
    StgRec *scene = (StgRec *)handler;
    if (scene->f10 == 0x1F) {
        D_800B55F8 = 0x32;
        Moji_start_stage_message(0, 9U);
    }
    if ((scene->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Starts message 0xA and readies the linked actor at the first cue.
 * At the placement cue, sets the saved player pose and linked actor
 * pose once the message hold clears, then advances the scene. */
void St06_step_message_0A_actor_placement(StgHdlRec *ctl) {
    PL_WORK *player = (PL_WORK *)Player_work;
    if (((StgRec *)ctl)->f10 == 0x1F) {
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0E = 0x12;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0D = 1;
        Moji_start_stage_message(0, 0xA);
    }
    if (((StgRec *)ctl)->f10 >= 0x33 && !(D_80098A58 & 0x08000000)) {
        player->savedPos.x = 0x269;
        player->savedPos.y = -0x301;
        player->savedPos.z = 0x382;
        player->savedFix.x = 0x02690000;
        player->savedFix.y = 0xFCFF0000;
        player->savedFix.z = 0x03820000;
        player->savedRot.y = 0x800;
        player->f448 = 0xC;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->pos.x = 0x1A1;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->pos.y = -0x301;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->pos.z = 0x385;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f1C = 0x01A10000;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f20 = 0xFCFF0000;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f24 = 0x03850000;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f56 = 0x800;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)ctl)->f24)->f0D = 1;
        Scene_advance_script_record();
    }
}

/* Twin of Stg_advance_player_entry1 that requests entry 4: moves the player's saved position 5 units along z
 * each frame, sets f44 of the linked record on frame 1 and on frame 0x96 requests stage 6, entry 4. */
void Stg_advance_player_entry4(StgHdlRec *hdr) {
    PL_WORK *player = (PL_WORK *)Player_work;

    if (((StgRec *)hdr)->f10 == 1) {
        PS1_P(StgRec, ((StgRec *)hdr)->f24)->vel_x = 0x40;
    }
    player->savedFix.z = (u32)player->savedFix.z + 0x50000u;
    player->savedPos.z = player->savedFix.z >> 16; /* integer copy read back from the stored 16.16 field */
    if (((StgRec *)hdr)->f10 == 0x96) {
        D_800C356C = 1;
        Stage_request_stage = 6;
        Stage_request_entry = 4;
        D_800C356D = 0;
        D_800C3571 = 0xA;
        D_800C3570 = 0xFF;
        ((StgRec *)hdr)->f0B = 1;
        ((StgRec *)hdr)->state = 0;
        Scene_advance_script_record();
    }
}

/* The message scene b cue table selects this empty callback.
 * St06_flag_629_set_scene_cues word 19. */
void St06_step_message_scene_b_cue_05_group_0B_idle(StgHdlRec *unused) {}

/* At f10 (+0x10) == 0: sets the Player_work saved position to (-0x4E, -1, -0x51) with its 16.16 copy, saved rot.y = 0x800
 * and f448 = 0x30; calls Scene_spawn_record(St06_cutscene_spawn_records); sets up the record at f24 (+0x24) (f03 = 0,
 * position (0x51, -1, -0x51) with its 16.16 copies, f56 = 0x800, f0E = 0, f0D = 1, f44 = 0); calls Scene_spawn_record on the
 * three 0x14-byte records after St06_cutscene_spawn_records; then sets f56 and f44 on the records at f28, f2C (both 0) and f30
 * (f56 = 0x800, f44 = 0). */
void St06_start_scene_place_player_and_spawn_4_b(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (r->f10 == 0) {
        pl->savedPos.x = -0x4E;
        pl->savedPos.y = -1; /* store order kept for the match: with savedFix.x right after savedPos.x the -1/-0x51 constants load after the first store */
        pl->savedPos.z = -0x51;
        pl->savedFix.x = -0x4E0000;
        pl->savedFix.y = -0x10000;
        pl->savedFix.z = -0x510000;
        pl->savedRot.y = 0x800;
        pl->f448 = 0x30;
        Scene_spawn_record(St06_cutscene_spawn_records);
        PS1_P(StgRec, r->f24)->f03 = 0; /* r->f24 is reloaded for each store, as the asm does: one cached local changes 38 lines, 432 -> 364 B (formlint NEEDED) */
        PS1_P(StgRec, r->f24)->pos.x = 0x51;
        PS1_P(StgRec, r->f24)->pos.y = -1;
        PS1_P(StgRec, r->f24)->pos.z = -0x51;
        PS1_P(StgRec, r->f24)->f1C = 0x510000;
        PS1_P(StgRec, r->f24)->f20 = 0xFFFF0000;
        PS1_P(StgRec, r->f24)->f24 = 0xFFAF0000;
        PS1_P(StgRec, r->f24)->f56 = 0x800;
        PS1_P(StgRec, r->f24)->f0E = 0;
        PS1_P(StgRec, r->f24)->f0D = 1;
        PS1_P(StgRec, r->f24)->vel_x = 0;
        Scene_spawn_record(St06_cutscene_spawn_records + 0x14); /* PS1-layout: spawn record 1 of 0x14 bytes */
        Scene_spawn_record(St06_cutscene_spawn_records + 0x28); /* PS1-layout: spawn record 2 of 0x14 bytes */
        Scene_spawn_record(St06_cutscene_spawn_records + 0x3C); /* PS1-layout: spawn record 3 of 0x14 bytes */
        PS1_P(StgRec, r->f28)->f56 = 0; /* r->f28 reloaded too: a local changes 2 lines, 432 -> 424 B (formlint NEEDED) */
        PS1_P(StgRec, r->f28)->vel_x = 0;
        PS1_P(StgRec, r->f2C)->f56 = 0; /* likewise r->f2C: 2 lines, 432 -> 424 B (formlint NEEDED) */
        PS1_P(StgRec, r->f2C)->vel_x = 0;
        PS1_P(StgRec, r->f30)->f56 = 0x800; /* likewise r->f30: 2 lines, 432 -> 424 B (formlint NEEDED) */
        PS1_P(StgRec, r->f30)->vel_x = 0;
    }
}

/* Empty: the body does nothing. */
void func_801054A0(void) {}

/* The same function as St06_step_linked_actors_state_2_cue_a (identical asm); no table or call in st06 refers to this copy. */
/* When the f28 (+0x28) record has f08 == 1, sets f08 = 2 on the f28, f2C and f30 records. At f10 (+0x10) == 0x3D calls
 * Scene_advance_script_record() and clears mask 0x02 in Player_work f00 and in byte 0 of the f24 record. */
void St06_step_linked_actors_state_2_cue_b(StgHdlRec *h) {
    StgRec *rec28;
    u8 *byte_ptr;
    s32 mask = ~2;

    rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
    if (rec28->f08 == 1) {
        rec28->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f08 = 2;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f08 = 2;
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        Scene_advance_script_record();
        ((PL_WORK *)Player_work)->f00 &= mask;
        byte_ptr = PS1_P(u8, ((StgRec *)h)->f24);
        *byte_ptr &= mask;
    }
}

/* The same function as St06_step_message_37_actor_cue_a (identical asm); no table or call in st06 refers to this copy. */
/* Timed script on f10 (+0x10): at 0x1F sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls Moji_start_stage_message(0,
 * 0x37); from 0x33 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_37_actor_cue_b(StgHdlRec *h) {
    StgRec *rec28;

    if (((StgRec *)h)->f10 == 0x1F) {
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f0E = 8;
        rec28 = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec28->f0D = 1;
        Moji_start_stage_message(0, 0x37);
    }
    if ((((StgRec *)h)->f10 >= 0x33) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 1 ORs 2 into byte 0 of the record at f24 (+0x24); at 0x10 sets f0E = 8 and f0D = 1 on
 * that record and calls Moji_start_stage_message(0, 0x38); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls
 * Scene_advance_script_record(). */
void St06_step_message_38_actor_cue_b(StgHdlRec *h) {
    StgRec *obj;

    if (((StgRec *)h)->f10 == 1) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f00 = obj->f00 | 2;
    }
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        Moji_start_stage_message(0, 0x38);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 1 ORs 2 into Player_work f00; at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C
 * (+0x2C) and calls Moji_start_stage_message(0, 0x41); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls
 * Scene_advance_script_record(). */
void St06_step_message_41_cue(StgRec *r) {
    if (r->f10 == 1) {
        ((PL_WORK *)Player_work)->f00 |= 2;
    }
    if (r->f10 == 0x10) {
        PS1_P(StgRec, r->f2C)->f0E = 8; /* formlint: reread `r->f2C` x2 cached in a new local of the field's own type would give 7 differing lines, 176 -> 172 B */
        PS1_P(StgRec, r->f2C)->f0D = 1;
        Moji_start_stage_message(0, 0x41U);
    }
    if ((r->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets fE = 8 and fD = 1 on the record at f28 (+0x28) and calls Moji_start_stage_message(0,
 * 0x42); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_cue_actor_text_wait_window(StgRec *r) {
    if (r->f10 == 0x10) {
        PS1_P(StgInitA, r->f28)->first_index = 8; /* formlint: reread `r->f28` x2 cached in a new local of the field's own type would give 7 differing lines, 136 -> 132 B */
        PS1_P(StgInitA, r->f28)->first_previous = 1;
        Moji_start_stage_message(0, 0x42U);
    }
    if ((r->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Timed script on f10 (+0x10): at 0x10 sets fE = 8 and fD = 1 on the record at f2C (+0x2C) and calls Moji_start_stage_message(0,
 * 0x43); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_cue_message_43_then_advance_script(StgRec *r) {
    if (r->f10 == 0x10) {
        PS1_P(StgInitA, r->f2C)->first_index = 8; /* formlint: reread `r->f2C` x2 cached in a new local of the field's own type would give 7 differing lines, 136 -> 132 B */
        PS1_P(StgInitA, r->f2C)->first_previous = 1;
        Moji_start_stage_message(0, 0x43U);
    }
    if ((r->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* The same function as St06_step_message_3C_turn_cue_a (identical asm); no table or call in st06 refers to this copy. */
/* Timed script on f10 (+0x10). At 0x10: Sound_queue_command(0x18C, 0, 0). At 0x1F: Sound_queue_command(0x18D, 0, 0), f0E = 8 and f0D =
 * 1 on the record at f30 (+0x30), Moji_start_stage_message(0, 0x3C), f0E = 1 and f0D = 1 on the f24 record, Player_work f448 = 0xC.
 * For f10 in 0x20..0x3E each call adds 0x40 to the Player_work saved rot.y (D_800B55F2) and subtracts 0x40 from f56 of
 * the f24 record. At 0x3F: f24 record f0E = 0, f0D = 1, Player_work f448 = 0x30. From 0x4A on, once mask 0x08000000 of
 * D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_3C_turn_cue_b(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (((StgRec *)h)->f10 == 0x10) {
        Sound_queue_command(0x18C, 0, 0);
    }
    if (((StgRec *)h)->f10 == 0x1F) {
        Sound_queue_command(0x18D, 0, 0);
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        Moji_start_stage_message(0, 0x3C);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0xC;
    }
    if ((u32)(((StgRec *)h)->f10 - 0x20) < 0x1FU) {
        /* matching: kept as the Player_work alias symbol (savedRot.y, u16 view of the s16): the original holds the symbol address in a register across the add, any PL_WORK-based form (field, pointer, StgPos view) folds it into lui/%lo and changes 17 lines */
        *(u16 *)&D_800B55F2 += 0x40;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f56 -= 0x40;
    }
    if (((StgRec *)h)->f10 == 0x3F) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
        pl->f448 = 0x30;
    }
    if ((((StgRec *)h)->f10 >= 0x4A) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* The same function as St06_step_message_3D_actor_cue_a (identical asm); no table or call in st06 refers to this copy. */
/* Timed script on f10 (+0x10), acting on the record at f30 (+0x30): at 0x10 f0E = 1, f0D = 1, f44 = 0x3C and
 * Moji_start_stage_message(0, 0x3D); from 0x56 on f0E = 0, f0D = 1, f44 = 0; from 0x57 on, once mask 0x08000000 of D_80098A58 is clear,
 * Scene_advance_script_record(). */
void St06_step_message_3D_actor_cue_b(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->vel_x = 0x3C;
        Moji_start_stage_message(0, 0x3D);
    }
    if (((StgRec *)h)->f10 >= 0x56) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0E = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f0D = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->vel_x = 0;
    }
    if ((((StgRec *)h)->f10 >= 0x57) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* The same function as St06_step_message_3E_actor_cue_a (identical asm); no table or call in st06 refers to this copy. */
/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls Moji_start_stage_message(0,
 * 0x3E); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_3E_actor_cue_b(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        Moji_start_stage_message(0, 0x3E);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* The same function as St06_step_message_3F_actor_cue_a (identical asm); no table or call in st06 refers to this copy. */
/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f28 (+0x28) and calls Moji_start_stage_message(0,
 * 0x3F); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, clears mask 0x02 in Player_work f00 and calls
 * Scene_advance_script_record(). */
void St06_step_message_3F_actor_cue_b(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f0D = 1;
        Moji_start_stage_message(0, 0x3F);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        Scene_advance_script_record();
    }
}

/* The same function as St06_step_message_40_actor_cue_a (identical asm); no table or call in st06 refers to this copy. */
/* Timed script on f10 (+0x10): at 0x10 sets f0E = 8 and f0D = 1 on the record at f2C (+0x2C) and calls Moji_start_stage_message(0,
 * 0x40); from 0x20 on, once mask 0x08000000 of D_80098A58 is clear, calls Scene_advance_script_record(). */
void St06_step_message_40_actor_cue_b(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0x10) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f0D = 1;
        Moji_start_stage_message(0, 0x40);
    }
    if ((((StgRec *)h)->f10 >= 0x20) && !(D_80098A58 & 0x08000000)) {
        Scene_advance_script_record();
    }
}

/* Calls Scene_advance_script_record(). */
void St06_advance_scene_script_record_5C14(void) {
    Scene_advance_script_record();
}

/* Empty: the body does nothing. */
void func_80105C34(void) {}

/* Calls Camera_init_scene_motion(0, 0, 0). If Sce_flag_test(0x629) is set, D_800BC7F0 = &St06_flag_629_set_camera_commands, the handler-table pointer fA4
 * (+0xA4) = &St06_flag_629_set_scene_cues and Sce_flag_select_in_group(0x2E1) is called; otherwise D_800BC7F0 = &St06_flag_629_clear_camera_commands and fA4 = &St06_flag_629_clear_scene_cues.
 * Then clears f0B, the state byte (+0x0A) and the word at +0x0C, and calls Sce_flag_set(0x52C). */
void St06_select_scene_script_by_flag_629(StgRec *r) {
    Camera_init_scene_motion(0, 0, 0);
    if (Sce_flag_test(0x629U) != 0) {
        D_800BC7F0 = PS1_A(&St06_flag_629_set_camera_commands);
        ((StgHdlRec *)r)->script_record = PS1_A(&St06_flag_629_set_scene_cues);
        Sce_flag_select_in_group(0x2E1);
    } else {
        D_800BC7F0 = PS1_A(&St06_flag_629_clear_camera_commands);
        ((StgHdlRec *)r)->script_record = PS1_A(&St06_flag_629_clear_scene_cues);
    }
    r->f0B = 0;
    r->state = 0;
    STG_SET_BYTE_QUAD(r->f0C, r->f0D, r->f0E, r->f0F, 0, 0, 0, 0);
    r->f0B = 0;
    r->state = 0;
    Sce_flag_set(0x52CU);
}

/* Unless f08 (+0x08) is 0xFF, calls the handler stored as word 1 of the table at fA4 (+0xA4) with the record. */
void Stg_run_row_handler_b(StgHdlRec *h) {
    if (h->first_selector != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, h->script_record)[1])(h);
    }
}
